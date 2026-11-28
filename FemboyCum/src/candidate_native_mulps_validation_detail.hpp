// Included inside candidate_native_fp_state.cpp's private namespace.
// MULPS28/ADDPS29/SUBPS30 and scalar MAXSS31/MINSS32 share this protocol.
// Scalar MIN/MAX retain destination bits127:32 and can detect only IE/DE.
// Numerical values
// and newly detected causes belong to the one-op backend.
bool same_mulps_origin(const CandidateNativeFpInstructionOrigin& a,
    const CandidateNativeFpInstructionOrigin& b) {
    return a.evidence_instruction == b.evidence_instruction &&
        a.virtual_instruction == b.virtual_instruction && a.code_selector == b.code_selector &&
        a.memory_token == b.memory_token && a.data_selector == b.data_selector &&
        a.x87_opcode == b.x87_opcode;
}

U mulps_word(const Bytes& value) {
    if (value.size != 4) unsupported("MULPS requires an exact MXCSR word");
    U result = 0;
    for (U i = 0; i < 4; ++i) result |= U(value.bytes[i]) << (8 * i);
    return result;
}

void validate_packed_arithmetic_effects(const CandidateNativeFpInstruction& instruction,
    const CandidateNativeFpInstructionEffects& effects, const CandidateNativeFpReadView& before) {
    if (effects.writeback != Writeback::None || effects.result_destination != Destination::None ||
        effects.result.size != 0 || effects.conditions.known_mask || effects.conditions.value ||
        effects.conditions.undefined_mask || effects.unbound_environment_count ||
        effects.detected_x87_causes || effects.pending_x87_causes_after)
        unsupported("packed arithmetic has no external, integer-condition or x87 effect");

    const bool advanced = effects.completion == Completion::Advanced;
    const bool scalar = instruction.opcode == Op::Maxss || instruction.opcode == Op::Minss || instruction.opcode == Op::CmpNeqSs || instruction.opcode == Op::CmpLeSs;
    const U destination_width = scalar ? 4u : 16u;
    const U allowed_causes = scalar || instruction.opcode == Op::CmpEqPs || instruction.opcode == Op::CmpLePs ? 3u : 0x3Bu;
    const CandidateNativeFpFieldWrite* mxcsr = nullptr;
    const CandidateNativeFpFieldWrite* destination = nullptr;
    for (std::size_t i = 0; i < effects.write_count; ++i) {
        const auto& write = effects.writes[i];
        if (write.field == Key{Field::Mxcsr, 0} && write.offset == 0 && write.captured.size == 4 && !mxcsr)
            mxcsr = &write;
        else if (advanced && write.field == Key{Field::XmmRegister, instruction.xmm_destination} &&
            write.offset == 0 && write.captured.size == destination_width && !destination)
            destination = &write;
        else unsupported("packed arithmetic requires whole MXCSR and whole destination fields only");
    }
    if (!mxcsr || effects.write_count != (advanced ? 2u : 1u) || (advanced && !destination))
        unsupported("packed arithmetic omitted its atomic full-width field delta");

    const U old_status = mulps_word(before.read_field({Field::Mxcsr, 0}, 0, 4));
    const U new_status = mulps_word(mxcsr->captured);
    if (((old_status ^ new_status) & ~0x3Fu) != 0 || ((old_status & 0x3Fu) & ~new_status) != 0 ||
        ((new_status & ~old_status) & ~allowed_causes) != 0)
        unsupported("SSE arithmetic changed controls, cleared sticky flags or introduced an impossible cause");

    if (advanced) {
        // An old unmasked sticky flag is not a newly detected SIMD exception.
        if (((new_status & ~old_status) & 0x3Fu & ~(old_status >> 7)) != 0)
            unsupported("normal packed arithmetic newly sets an unmasked exception flag");
        return;
    }

    if (!effects.delivery) unsupported("delivered packed arithmetic omitted its mapped delivery");
    const auto& delivery = *effects.delivery;
    if (delivery.native_vector != 19 || delivery.x87_status != 0 || delivery.mxcsr_status != new_status ||
        delivery.unmasked_causes == 0 || (delivery.unmasked_causes & ~allowed_causes) != 0 ||
        (delivery.unmasked_causes & new_status & ~(new_status >> 7)) != delivery.unmasked_causes ||
        !same_mulps_origin(delivery.delivery_origin, instruction.origin) ||
        (delivery.detection_origin && !same_mulps_origin(*delivery.detection_origin, instruction.origin)))
        unsupported("packed arithmetic delivery has inconsistent status, causes or reached origin");
}
