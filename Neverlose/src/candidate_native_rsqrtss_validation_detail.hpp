// Included inside candidate_native_fp_state.cpp's private namespace.
// Legacy RSQRTSS has no SIMD FP exceptions or control-dependent rounding.
// Its unary low32 output is the only architectural delta. In particular, a
// destination's upper96 and all MXCSR fields remain lazy and unchanged.
// Intel SDM090 Vol2B, RSQRTSS (4-596/597):
// https://cdrdv2-public.intel.com/874240/325462-090-sdm-vol-1-2abcd-3abcd-4.pdf
void validate_rsqrtss_effects(const CandidateNativeFpInstruction& instruction,
    const CandidateNativeFpInstructionEffects& effects){
    if(effects.completion!=Completion::Advanced||effects.delivery||
        effects.writeback!=Writeback::None||effects.result_destination!=Destination::None||effects.result.size||
        effects.conditions.known_mask||effects.conditions.value||effects.conditions.undefined_mask||
        effects.unbound_environment_count||effects.detected_x87_causes||effects.pending_x87_causes_after||
        effects.write_count!=1)
        unsupported("RSQRTSS requires one advanced low32 output and unchanged other native state");
    const auto& w=effects.writes[0];
    if(w.field!=Key{Field::XmmRegister,instruction.xmm_destination}||w.offset||w.captured.size!=4)
        unsupported("RSQRTSS must preserve destination upper96 and all MXCSR fields");
}
