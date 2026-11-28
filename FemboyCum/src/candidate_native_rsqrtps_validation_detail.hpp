// Included in candidate_native_fp_state.cpp's private namespace.
// Legacy RSQRTPS is unary, overwrites128 destination bits and has no SIMD FP
// exceptions. It consumes neither old destination nor MXCSR/environment fields.
// Intel SDM090, Vol2B RSQRTPS:
// https://cdrdv2-public.intel.com/874240/325462-090-sdm-vol-1-2abcd-3abcd-4.pdf
void validate_rsqrtps_effects(const CandidateNativeFpInstruction& instruction,
    const CandidateNativeFpInstructionEffects& effects){
    if(effects.completion!=Completion::Advanced||effects.delivery||
        effects.writeback!=Writeback::None||effects.result_destination!=Destination::None||effects.result.size||
        effects.conditions.known_mask||effects.conditions.value||effects.conditions.undefined_mask||
        effects.unbound_environment_count||effects.detected_x87_causes||effects.pending_x87_causes_after||
        effects.write_count!=1)
        unsupported("RSQRTPS requires one advanced128-bit output and unchanged other native state");
    const auto& w=effects.writes[0];
    if(w.field!=Key{Field::XmmRegister,instruction.xmm_destination}||w.offset||w.captured.size!=16)
        unsupported("RSQRTPS must replace exactly its full128-bit destination and preserve MXCSR");
}
