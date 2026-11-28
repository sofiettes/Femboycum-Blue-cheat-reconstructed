// Included inside candidate_native_fp_state.cpp's private namespace.
// Legacy quiet equality is four independent binary32 comparisons; its result
// lanes are complete masks. Only IE/DE may be newly sticky. Other protocol
// guarantees (atomic full XMM/MXCSR writes, unchanged integer/x87 state,
// controls, old sticky flags and mapped #XM destination suppression) are shared
// with the existing packed arithmetic validation.
void validate_cmpeqps_effects(const CandidateNativeFpInstruction& instruction,
    const CandidateNativeFpInstructionEffects& effects,const CandidateNativeFpReadView& before){
    validate_packed_arithmetic_effects(instruction,effects,before);
    const CandidateNativeFpFieldWrite* csr=nullptr;const CandidateNativeFpFieldWrite* masks=nullptr;
    for(U n=0;n<effects.write_count;++n){const auto& w=effects.writes[n];if(w.field==Key{Field::Mxcsr,0})csr=&w;else masks=&w;}
    const U old_status=mulps_word(before.read_field({Field::Mxcsr,0},0,4));
    if(!csr||((mulps_word(csr->captured)&~old_status)&~3u)||(effects.delivery&&(effects.delivery->unmasked_causes&~3u)))unsupported("CMPEQPS can detect only invalid or denormal operand");
    if(masks)for(U lane=0;lane<4;++lane){U value=0;for(U n=0;n<4;++n)value|=U(masks->captured.bytes[lane*4+n])<<(n*8);if(value!=0&&value!=0xFFFFFFFFu)unsupported("CMPEQPS requires four complete boolean lane masks");}
}
