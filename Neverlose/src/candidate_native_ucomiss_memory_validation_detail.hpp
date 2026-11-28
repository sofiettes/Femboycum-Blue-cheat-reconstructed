// Private memory21-only validation. The supplied before-view MUST be the same
// existing lazy snapshot retained across backend and validator callbacks.
U ucomiss_memory_word(const Bytes& b) {
    if (b.size != 4) unsupported("memory UCOMISS requires exact current four bytes");
    U value = 0; for (U n = 0; n < 4; ++n) value |= U(b.bytes[n]) << (8 * n); return value;
}
bool ucomiss_memory_same_origin(const CandidateNativeFpInstructionOrigin& a,
    const CandidateNativeFpInstructionOrigin& b) {
    return a.evidence_instruction == b.evidence_instruction && a.virtual_instruction == b.virtual_instruction &&
        a.code_selector == b.code_selector && a.memory_token == b.memory_token &&
        a.data_selector == b.data_selector && a.x87_opcode == b.x87_opcode;
}
void validate_ucomiss_memory_effects(const CandidateNativeFpInstruction& i,
    const CandidateNativeFpInstructionEffects& e, const CandidateNativeFpReadView& before) {
    if (e.write_count != 1 || e.writes[0].field != Key{Field::Mxcsr,0} || e.writes[0].offset != 0 ||
        e.writes[0].captured.size != 4 || e.unbound_environment_count || e.detected_x87_causes || e.pending_x87_causes_after ||
        e.writeback != Writeback::None || e.result_destination != Destination::None || e.result.size)
        unsupported("memory UCOMISS requires only one full MXCSR delta and no numeric result");
    const U control = ucomiss_memory_word(before.read_field({Field::Mxcsr,0},0,4));
    if (control & 0xFFFF0000u) unsupported("memory UCOMISS has unsupported reserved MXCSR bits");
    const U captured_left = ucomiss_memory_word(before.read_field({Field::XmmRegister,i.xmm_destination},0,4));
    const U captured_right = ucomiss_memory_word(i.captured_operand);
    const auto nan = [](U value) { return (value & 0x7F800000) == 0x7F800000 && (value & 0x7FFFFF) != 0; };
    const auto signaling = [&](U value) { return nan(value) && !(value & 0x400000); };
    const auto denormal = [](U value) { return (value & 0x7F800000) == 0 && (value & 0x7FFFFF) != 0; };
    const bool unordered = nan(captured_left) || nan(captured_right);
    const U detected = signaling(captured_left) || signaling(captured_right) ? 1u :
        (!unordered && !(control & 0x40) && (denormal(captured_left) || denormal(captured_right)) ? 2u : 0u);
    U left = captured_left, right = captured_right;
    if (control & 0x40) {
        if (denormal(left)) left &= 0x80000000u;
        if (denormal(right)) right &= 0x80000000u;
    }
    U comparison = 0;
    if (unordered) comparison = 0x45;
    else if (left == right || ((left | right) & 0x7FFFFFFF) == 0) comparison = 0x40;
    else {
        const bool opposite_sign = ((left ^ right) & 0x80000000u) != 0;
        const bool negative = (left & 0x80000000u) != 0;
        const bool less = opposite_sign ? negative : (negative ? left > right : left < right);
        comparison = less ? 1u : 0u;
    }
    const U expected_status = control | detected;
    if (ucomiss_memory_word(e.writes[0].captured) != expected_status)
        unsupported("memory UCOMISS changed sticky/control bits or misreported IE/DE priority");
    const U unmasked = detected & ~(control >> 7) & 3;
    if (unmasked) {
        if (e.completion != Completion::ExceptionDelivered || !e.delivery ||
            e.conditions.known_mask || e.conditions.undefined_mask || e.conditions.value ||
            e.delivery->native_vector != 19 || e.delivery->x87_status || e.delivery->mxcsr_status != expected_status ||
            e.delivery->unmasked_causes != unmasked || !ucomiss_memory_same_origin(e.delivery->delivery_origin,i.origin) ||
            (e.delivery->detection_origin && !ucomiss_memory_same_origin(*e.delivery->detection_origin,i.origin)))
            unsupported("memory UCOMISS delivery does not match newly detected unmasked cause/current origin");
    } else if (e.completion != Completion::Advanced || e.delivery || e.conditions.known_mask != flags ||
        e.conditions.undefined_mask || e.conditions.value != comparison) {
        unsupported("memory UCOMISS normal flags/completion do not match its captured operands");
    }
}
