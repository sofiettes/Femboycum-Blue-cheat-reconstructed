// Included inside candidate_native_fp_state.cpp's private namespace.
// Arithmetic values belong to the exact one-instruction backend. This validates
// field widths, controls/sticky flags, immediate delivery and atomic publication.
void validate_double_sse_effects(const CandidateNativeFpInstruction& instruction,
    const CandidateNativeFpInstructionEffects& effects,const CandidateNativeFpReadView& before) {
    if(effects.conditions.known_mask||effects.conditions.undefined_mask||effects.conditions.value||
        effects.unbound_environment_count||effects.detected_x87_causes||effects.pending_x87_causes_after)
        unsupported("double SSE cannot change integer conditions or x87 state");
    const bool exact=instruction.opcode==Op::Cvtdq2pd;
    const bool gp=instruction.opcode==Op::Cvtsd2si32;
    const bool advanced=effects.completion==Completion::Advanced;
    const bool packed=instruction.opcode==Op::Addpd||instruction.opcode==Op::Mulpd||exact;
    const U width=packed?16u:8u;
    if(exact){
        if(!advanced||effects.writeback!=Writeback::None||effects.result_destination!=Destination::None||effects.result.size||
            effects.write_count!=1||effects.writes[0].field!=Key{Field::XmmRegister,instruction.xmm_destination}||
            effects.writes[0].offset||effects.writes[0].captured.size!=16)
            unsupported("exact CVTDQ2PD requires one full XMM result and no MXCSR dependency or delta");
        return;
    }
    if(advanced&&gp){
        if(effects.writeback!=Writeback::Produced||effects.result_destination!=Destination::FullGp32||effects.result.size!=4)
            unsupported("CVTSD2SI32 requires exact produced GP32 output");
    }else if(effects.writeback!=Writeback::None||effects.result_destination!=Destination::None||effects.result.size)
        unsupported("double SSE XMM results are field deltas and delivered faults suppress every destination");
    const CandidateNativeFpFieldWrite* mxcsr=nullptr;
    const CandidateNativeFpFieldWrite* destination=nullptr;
    for(std::size_t n=0;n<effects.write_count;++n){
        const auto& write=effects.writes[n];
        if(write.field==Key{Field::Mxcsr,0}&&!write.offset&&write.captured.size==4&&!mxcsr)mxcsr=&write;
        else if(advanced&&!gp&&write.field==Key{Field::XmmRegister,instruction.xmm_destination}&&
            !write.offset&&write.captured.size==width&&!destination)destination=&write;
        else unsupported("double SSE overwrites an unrelated field or a preserved scalar lane");
    }
    const U expected_destination=advanced&&!gp?1u:0u;
    if(!mxcsr||effects.write_count!=1u+expected_destination||(expected_destination&&!destination))
        unsupported("double SSE omitted its complete atomic destination/MXCSR delta");
    const U previous=mulps_word(before.read_field({Field::Mxcsr,0},0,4));
    const U current=mulps_word(mxcsr->captured);
    const U allowed=gp?0x21u:instruction.opcode==Op::Divsd?0x3Fu:0x3Bu;
    if((previous|current)&~0xFFFFu)
        unsupported("double SSE MXCSR is outside the supported low16 control profile");
    if(((previous^current)&~0x3Fu)||((previous&0x3Fu)&~current)||((current&~previous)&~allowed))
        unsupported("double SSE changed controls, cleared sticky flags or introduced an impossible cause");
    if(advanced){
        // Previously set unmasked sticky flags alone do not deliver SIMD faults.
        if((current&~previous&0x3Fu&~(previous>>7))!=0)
            unsupported("normal double SSE newly detects an unmasked exception");
        return;
    }
    if(!effects.delivery)unsupported("delivered double SSE omitted immediate SIMD delivery");
    const auto& delivery=*effects.delivery;
    if(delivery.native_vector!=19||delivery.x87_status||delivery.mxcsr_status!=current||
        !delivery.unmasked_causes||(delivery.unmasked_causes&~allowed)||
        (delivery.unmasked_causes&current&~(current>>7))!=delivery.unmasked_causes||
        !same_mulps_origin(delivery.delivery_origin,instruction.origin)||
        (delivery.detection_origin&&!same_mulps_origin(*delivery.detection_origin,instruction.origin)))
        unsupported("double SSE delivery has inconsistent immediate status, causes or current origin");
}
