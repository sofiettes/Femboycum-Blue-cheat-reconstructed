// Included inside candidate_native_fp_state.cpp's private namespace.
// Integer-only validation of one FLD m32 effect; never a host float conversion.
U fld32_word(const Bytes& b) {
    U v = 0; for (U n = 0; n < b.size && n < 4; ++n) v |= U(b.bytes[n]) << (n * 8); return v;
}
struct Fld32Value { std::array<std::uint8_t,10> raw{}; U tag = 0; };
Fld32Value fld32_value(U bits, bool stack_overflow) {
    Fld32Value value{};
    const U exponent = (bits >> 23) & 255, fraction = bits & 0x7FFFFF;
    U extended_exponent = (bits >> 16) & 0x8000;
    W significand = 0;
    if (stack_overflow) {
        significand = W{0xC0000000} << 32; extended_exponent = 0xFFFF; value.tag = 2;
    } else if (exponent == 255) {
        significand = W(0x800000 | fraction | (fraction ? 0x400000u : 0u)) << 40;
        extended_exponent |= 0x7FFF; value.tag = 2;
    } else if (exponent != 0) {
        significand = W(0x800000 | fraction) << 40; extended_exponent |= exponent + 16256;
    } else if (fraction != 0) {
        U high = 0; for (U n = fraction; n >>= 1;) ++high;
        significand = W(fraction) << (63 - high); extended_exponent |= high + 16234;
    } else value.tag = 1;
    for (U n = 0; n < 8; ++n) value.raw[n] = static_cast<std::uint8_t>(significand >> (n * 8));
    value.raw[8] = static_cast<std::uint8_t>(extended_exponent);
    value.raw[9] = static_cast<std::uint8_t>(extended_exponent >> 8);
    return value;
}
void validate_fld32_effects(const CandidateNativeFpInstruction& instruction,
    const CandidateNativeFpInstructionEffects& effects, const CandidateNativeFpReadView& before) {
    const Key control_key{Field::X87ControlWord,0}, status_key{Field::X87StatusWord,0}, tag_key{Field::X87TagWord,0};
    if (effects.writeback != Writeback::None || effects.result_destination != Destination::None || effects.result.size != 0 ||
        effects.conditions.known_mask || effects.conditions.undefined_mask || effects.conditions.value)
        unsupported("FLD32 has no external result or integer condition effect");
    const CandidateNativeFpFieldWrite* status_write = nullptr;
    const CandidateNativeFpFieldWrite* tag_write = nullptr;
    const CandidateNativeFpFieldWrite* raw_write = nullptr;
    for (std::size_t n = 0; n < effects.write_count; ++n) {
        const auto& w = effects.writes[n];
        if (environment(w.field)) {
            std::optional<U> mapped;
            switch (w.field.field) {
            case Field::X87InstructionPointer: mapped = instruction.origin.virtual_instruction; break;
            case Field::X87InstructionSelector: if (instruction.origin.code_selector) mapped = *instruction.origin.code_selector; break;
            case Field::X87DataPointer: mapped = instruction.origin.memory_token; break;
            case Field::X87DataSelector: if (instruction.origin.data_selector) mapped = *instruction.origin.data_selector; break;
            case Field::X87Opcode: if (instruction.origin.x87_opcode) mapped = *instruction.origin.x87_opcode; break;
            default: break;
            }
            if (!mapped || w.offset != 0 || w.captured.size != field_width(w.field) ||
                fld32_word(w.captured) != *mapped || (w.field.field == Field::X87Opcode && *mapped > 0x7FF))
                unsupported("FLD32 environment output lacks exact genuine full-width origin mapping");
        } else if (w.field == status_key && !status_write && w.offset == 0 && w.captured.size == 2) status_write = &w;
        else if (w.field == tag_key && !tag_write && w.offset == 0 && w.captured.size == 2) tag_write = &w;
        else if (w.field.field == Field::X87PhysicalRegister && !raw_write && w.offset == 0 && w.captured.size == 10) raw_write = &w;
        else unsupported("FLD32 delta changes unrelated numeric state or has a partial/duplicate field");
    }
    const U control = fld32_word(before.read_field(control_key,0,2));
    const U old_status = fld32_word(before.read_field(status_key,0,2));
    const U old_pending = old_status & ~control & 0x3F;
    if (effects.completion == Completion::ExceptionDelivered) {
        if (!effects.delivery || tag_write || raw_write || !old_pending ||
            (status_write && fld32_word(status_write->captured) != old_status) ||
            effects.detected_x87_causes != std::optional<std::uint16_t>{std::uint16_t{0}} ||
            effects.pending_x87_causes_after != std::optional<std::uint16_t>{static_cast<std::uint16_t>(old_pending)} ||
            effects.delivery->native_vector != 16 || effects.delivery->x87_status != old_status ||
            effects.delivery->mxcsr_status != 0 || effects.delivery->unmasked_causes != old_pending)
            unsupported("FLD32 delivery requires the actual preexisting pending envelope and no push");
        const auto& a = effects.delivery->delivery_origin; const auto& b = instruction.origin;
        if (a.evidence_instruction != b.evidence_instruction || a.virtual_instruction != b.virtual_instruction ||
            a.code_selector != b.code_selector || a.memory_token != b.memory_token ||
            a.data_selector != b.data_selector || a.x87_opcode != b.x87_opcode)
            unsupported("FLD32 delivery origin is not the reached instruction");
        return;
    }
    if (old_pending || (old_status & 0x8080))
        unsupported("advanced FLD32 requires a coherent before-status without preexisting pending delivery");
    const U old_tags = fld32_word(before.read_field(tag_key,0,2));
    const U old_top = (old_status >> 11) & 7, target = (old_top + 7) & 7;
    const bool occupied = ((old_tags >> (target * 2)) & 3) != 3;
    const U bits = fld32_word(instruction.captured_operand), exponent = (bits >> 23) & 255, fraction = bits & 0x7FFFFF;
    const bool signaling = exponent == 255 && fraction && !(fraction & 0x400000);
    const U detected = occupied || signaling ? 1u : (exponent == 0 && fraction ? 2u : 0u);
    const bool suppressed_invalid = detected == 1 && !(control & 1);
    if (!status_write || effects.detected_x87_causes != std::optional<std::uint16_t>{static_cast<std::uint16_t>(detected)})
        unsupported("FLD32 omitted full status or misreported detected cause priority");
    const U new_status = fld32_word(status_write->captured);
    const U pending = (old_status | detected) & ~control & 0x3F;
    U expected_status = (old_status & ~0x3A80u) | detected;
    expected_status |= (suppressed_invalid ? old_top : target) << 11;
    if (occupied) expected_status |= 0x240; // SF and C1; old SF otherwise remains sticky.
    if (pending) expected_status |= 0x8080;
    // C0/C2/C3 are architecturally undefined for FLD; no fixed observation here.
    if (((new_status ^ expected_status) & ~0x4500u) ||
        effects.pending_x87_causes_after != std::optional<std::uint16_t>{static_cast<std::uint16_t>(pending)})
        unsupported("FLD32 status changed sticky causes, defined C1/SF/TOP or pending relationship");
    if (suppressed_invalid) {
        if (tag_write || raw_write) unsupported("unmasked FLD32 invalid exposed a suppressed destination");
        return;
    }
    const auto expected = fld32_value(bits,occupied);
    const U expected_tags = (old_tags & ~(3u << (target * 2))) | (expected.tag << (target * 2));
    if (!tag_write || fld32_word(tag_write->captured) != expected_tags || !raw_write || raw_write->field.index != target ||
        !std::equal(expected.raw.begin(),expected.raw.end(),raw_write->captured.bytes.begin()))
        unsupported("FLD32 push omitted exact target raw80/full tags or modified another tag");
}
