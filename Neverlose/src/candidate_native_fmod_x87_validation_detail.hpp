// Included in candidate_native_fp_state.cpp's private namespace. This checks
// field roles, stack/tag/status transitions and genuine origin mappings of
// individual x87 instructions. Numeric arithmetic remains the one-instruction
// backend's contract; no host fmod/pow result or floating expression is used.
// Intel SDM Vol2A 253666-086: FABS/FCHS/FLD/FPREM/FSCALE/FXAM/FCOMP/FADDP;
// Vol1 253665-086 sections8.3.12 and8.5 (waiting and register O/U/P results).
U fmod_x87_word(const Bytes& b){U n=0;for(U k=0;k<b.size&&k<4;++k)n|=U(b.bytes[k])<<(8*k);return n;}
struct FmodX87Tags {
    const CandidateNativeFpReadView& before;
    std::array<std::optional<U>,2> cached{};
    U byte(U n){if(!cached[n])cached[n]=fmod_x87_word(before.read_field({Field::X87TagWord,0},n,1));return *cached[n];}
    U slot(U n){return (byte(n/4)>>((n%4)*2))&3u;}
};
bool fmod_x87_same_origin(const CandidateNativeFpInstructionOrigin& a,const CandidateNativeFpInstructionOrigin& b){
    return a.evidence_instruction==b.evidence_instruction&&a.virtual_instruction==b.virtual_instruction&&
        a.code_selector==b.code_selector&&a.memory_token==b.memory_token&&a.data_selector==b.data_selector&&a.x87_opcode==b.x87_opcode;
}
std::optional<U> fmod_x87_mapped(const CandidateNativeFpInstructionOrigin& origin,Key key){
    switch(key.field){
    case Field::X87Opcode:if(origin.x87_opcode)return *origin.x87_opcode;break;
    case Field::X87InstructionPointer:return origin.virtual_instruction;
    case Field::X87InstructionSelector:if(origin.code_selector)return *origin.code_selector;break;
    case Field::X87DataPointer:return origin.memory_token;
    case Field::X87DataSelector:if(origin.data_selector)return *origin.data_selector;break;
    default:break;
    }return {};
}
U fmod_x87_environment_slot(Key key){
    if(key.index)unsupported("x87 environment field index is not zero");
    switch(key.field){case Field::X87Opcode:return 0;case Field::X87InstructionPointer:return 1;
    case Field::X87InstructionSelector:return 2;case Field::X87DataPointer:return 3;
    case Field::X87DataSelector:return 4;default:unsupported("x87 unrelated environment field");}
}
U fmod_x87_fxam_class(const Bytes& raw){
    W sig=0;for(U n=0;n<8;++n)sig|=W(raw.bytes[n])<<(8*n);
    const U exponent=(U(raw.bytes[8])|(U(raw.bytes[9])<<8))&0x7FFFu;
    if(!exponent)return sig?0x4400u:0x4000u;
    if(!(sig>>63))return 0;
    if(exponent==0x7FFFu)return (sig&0x7FFFFFFFFFFFFFFFull)?0x100u:0x500u;
    return 0x400u;
}
void validate_fmod_x87_effects(const CandidateNativeFpInstruction& instruction,
    const CandidateNativeFpInstructionEffects& effects,const CandidateNativeFpReadView& before){
    const Op op=instruction.opcode;
    const Key sw{Field::X87StatusWord,0},tw{Field::X87TagWord,0},cw{Field::X87ControlWord,0};
    if(effects.conditions.known_mask||effects.conditions.undefined_mask||effects.conditions.value)
        unsupported("x87 instruction preserves integer conditions");
    if(op==Op::FnstswMemory16){
        if(effects.completion!=Completion::Advanced||effects.write_count||effects.unbound_environment_count||effects.delivery||
            effects.detected_x87_causes||effects.pending_x87_causes_after||effects.writeback!=Writeback::Produced||
            effects.result_destination!=Destination::MemoryOperand||effects.result.size!=2||
            !raw80_equal(effects.result,before.read_field(sw,0,2)))
            unsupported("FNSTSW m16 must produce only the current status word without waiting");
        return;
    }
    if(effects.writeback!=Writeback::None||effects.result_destination!=Destination::None||effects.result.size)
        unsupported("register x87 instruction has no external result bytes");
    const bool memory=op==Op::Fcomp64||op==Op::Fmul64;
    const CandidateNativeFpFieldWrite* status_write=nullptr;
    std::array<std::optional<U>,2> tag_output{};
    std::array<const CandidateNativeFpFieldWrite*,12> raw_writes{};
    U raw_count=0;
    std::array<bool,5> origins{};
    for(U n=0;n<effects.write_count;++n){const auto& w=effects.writes[n];
        if(environment(w.field)){
            const U slot=fmod_x87_environment_slot(w.field);const auto mapped=fmod_x87_mapped(instruction.origin,w.field);
            if(effects.completion!=Completion::Advanced||(!memory&&slot>=3)||!mapped||w.offset||
                w.captured.size!=field_width(w.field)||fmod_x87_word(w.captured)!=*mapped||
                (slot==0&&*mapped>0x7FFu))unsupported("x87 environment output lacks its exact genuine mapping");
            origins[slot]=true;
        }else if(w.field==sw&&!status_write&&!w.offset&&w.captured.size==2)status_write=&w;
        else if(w.field==tw&&w.captured.size&&w.offset+w.captured.size<=2){
            for(U b=0;b<w.captured.size;++b)tag_output[w.offset+b]=w.captured.bytes[b];
        }else if(w.field.field==Field::X87PhysicalRegister&&w.field.index<8&&w.captured.size&&w.offset+w.captured.size<=10)
            raw_writes[raw_count++]=&w;
        else unsupported("x87 delta changes unrelated state or has an invalid field extent");
    }
    for(U n=0;n<effects.unbound_environment_count;++n){const auto key=effects.unbound_environment_fields[n];const U slot=fmod_x87_environment_slot(key);
        if(effects.completion!=Completion::Advanced||(!memory&&slot>=3)||fmod_x87_mapped(instruction.origin,key))
            unsupported("x87 must preserve unrelated environment or use the available genuine mapping");
        origins[slot]=true;
    }
    const U old_status=fmod_x87_word(before.read_field(sw,0,2));
    std::optional<U> control;
    const auto read_control=[&]()->U{if(!control)control=fmod_x87_word(before.read_field(cw,0,2));return *control;};
    const U old_pending=(old_status&0x3Fu)?(old_status&~read_control()&0x3Fu):0;
    if(effects.completion==Completion::ExceptionDelivered){
        if(!old_pending||!effects.delivery||raw_count||tag_output[0]||tag_output[1]||
            (status_write&&fmod_x87_word(status_write->captured)!=old_status)||
            effects.detected_x87_causes!=std::optional<std::uint16_t>{std::uint16_t{0}}||
            effects.pending_x87_causes_after!=std::optional<std::uint16_t>{std::uint16_t(old_pending)}||
            effects.delivery->native_vector!=16||effects.delivery->x87_status!=old_status||
            effects.delivery->mxcsr_status||effects.delivery->unmasked_causes!=old_pending||
            !fmod_x87_same_origin(effects.delivery->delivery_origin,instruction.origin))
            unsupported("x87 delivery must expose only the actual preexisting pending envelope");
        return;
    }
    if(old_pending||(old_status&0x8080u)||effects.delivery||!status_write||!effects.detected_x87_causes||!effects.pending_x87_causes_after)
        unsupported("advanced x87 instruction needs coherent prior status and exact cause audit");
    for(U n=0;n<(memory?5u:3u);++n)if(!origins[n])unsupported("x87 computational origin update was omitted without unbinding");
    const U top=(old_status>>11)&7u,new_top=(top+7u)&7u,other=(top+instruction.logical_st_index)&7u;
    FmodX87Tags tags{before};
    const bool load=op==Op::FldSt||op==Op::Fldz;
    const bool pop=op==Op::Fcomp64||op==Op::FaddpSt;
    const bool sign=op==Op::Fabs||op==Op::Fchs;
    // FLD ST samples its old source before pushing. If that source is empty,
    // underflow C1=0 takes priority even when the new TOP is also occupied.
    const bool source_empty=op==Op::FldSt&&tags.slot(other)==3;
    const bool push_collision=load&&tags.slot(new_top)!=3;
    const bool overflow=push_collision&&!source_empty;
    bool stack_fault=push_collision||source_empty;
    if(!load&&op!=Op::Fxam){stack_fault=tags.slot(top)==3;
        if(op==Op::Fscale||op==Op::Fprem)stack_fault=stack_fault||tags.slot((top+1u)&7u)==3;
        if(op==Op::FaddpSt)stack_fault=stack_fault||tags.slot(other)==3;
    }
    const U detected=*effects.detected_x87_causes;
    const U allowed=(load||sign)?1u:op==Op::Fxam?0u:op==Op::Fcomp64?3u:op==Op::Fprem?0x13u:0x3Bu;
    if((detected&~allowed)||(stack_fault&&detected!=1u)||(!stack_fault&&(load||sign)&&detected)||
        ((detected&1u)&&detected!=1u))unsupported("x87 instruction has an impossible cause class or priority");
    const U pending=((old_status|detected)&0x3Fu)?((old_status|detected)&~read_control()&0x3Fu):0;
    // Register O/U/P exceptions commit their adjusted/rounded result. Only
    // pre-computation unmasked IE/DE suppresses these normal register updates.
    const bool suppressed=detected&&(detected&~read_control()&3u);
    const U wanted_top=suppressed?top:load?new_top:pop?(top+1u)&7u:top;
    U wanted_status=(old_status&~(0x3800u|0x8080u|0x3Fu))|((old_status|detected)&0x3Fu)|(wanted_top<<11);
    if(stack_fault)wanted_status|=0x40u;if(pending)wanted_status|=0x8080u;
    const U after=fmod_x87_word(status_write->captured);
    if(((after^wanted_status)&~0x4700u)||*effects.pending_x87_causes_after!=pending)
        unsupported("x87 status changed sticky causes, SF, TOP or pending relationship");
    if((load||sign||op==Op::Fcomp64)&&((after&0x200u)!=(overflow?0x200u:0u)))
        unsupported("x87 transfer/sign/compare has incorrect C1");
    if(stack_fault&&!overflow&&(after&0x200u))unsupported("x87 stack underflow must clear C1");
    if(op==Op::Fxam){
        const U physical=top;U result;
        if(tags.slot(physical)==3){const auto byte=before.read_field({Field::X87PhysicalRegister,std::uint8_t(physical)},9,1);result=0x4100u|((byte.bytes[0]&0x80u)?0x200u:0u);}
        else{const auto raw=before.read_field({Field::X87PhysicalRegister,std::uint8_t(physical)},0,10);result=fmod_x87_fxam_class(raw)|((raw.bytes[9]&0x80u)?0x200u:0u);}
        if((after&0x4700u)!=result||raw_count||tag_output[0]||tag_output[1])unsupported("FXAM must only classify current ST0 and its actual sign");
        return;
    }
    if(suppressed){
        if(raw_count||tag_output[0]||tag_output[1])unsupported("unmasked pre-computation x87 cause exposed a suppressed destination or pop");
        if(op==Op::Fcomp64&&((after^old_status)&0x4500u))unsupported("unmasked FCOMP must preserve comparison condition codes");
        return;
    }
    std::array<U,2> tag_masks{},tag_values{};
    const auto set_tag=[&](U physical,U value){const U byte=physical/4,shift=(physical%4)*2,mask=3u<<shift;tag_masks[byte]|=mask;tag_values[byte]=(tag_values[byte]&~mask)|(value<<shift);};
    const U destination=load?new_top:op==Op::FaddpSt?other:top;
    if(op==Op::Fcomp64){
        if(raw_count)unsupported("FCOMP has no numeric register destination");
        const U comparison=after&0x4500u;
        if(comparison!=0&&comparison!=0x100u&&comparison!=0x4000u&&comparison!=0x4500u)
            unsupported("FCOMP omitted complete ordered comparison condition codes");
        if((detected&1u)&&comparison!=0x4500u)unsupported("masked FCOMP invalid must report unordered");
        set_tag(top,3);
    }else if(sign&&!stack_fault){
        if(tag_output[0]||tag_output[1])unsupported("normal sign operation must preserve tags");
        bool sign_written=false;
        for(U n=0;n<raw_count;++n){const auto& w=*raw_writes[n];if(w.field.index!=top)unsupported("sign operation writes another physical register");
            const auto old=before.read_field(w.field,w.offset,w.captured.size);
            for(U b=0;b<w.captured.size;++b){const U offset=w.offset+b;U wanted=old.bytes[b];
                if(offset==9){wanted=op==Op::Fabs?wanted&0x7Fu:wanted^0x80u;sign_written=true;}
                if(w.captured.bytes[b]!=wanted)unsupported("sign operation changed magnitude or incorrect sign");
            }
        }
        if(!sign_written)unsupported("sign operation omitted its current sign byte");
        return;
    }else{
        if(raw_count!=1||raw_writes[0]->field.index!=destination||raw_writes[0]->offset||raw_writes[0]->captured.size!=10)
            unsupported("x87 numeric result requires exactly its full current physical destination");
        const auto& result=raw_writes[0]->captured;
        if(stack_fault){if(!raw80_equal(result,raw80_indefinite()))unsupported("masked stack fault must produce actual indefinite");}
        else if(op==Op::FldSt){if(!raw80_equal(result,before.read_field({Field::X87PhysicalRegister,std::uint8_t(other)},0,10)))unsupported("FLD ST must duplicate its pre-push source encoding");}
        else if(op==Op::Fldz){Bytes zero{};zero.size=10;if(!raw80_equal(result,zero))unsupported("FLDZ must push positive extended zero");}
        set_tag(destination,raw80_tag(result));
        if(pop)set_tag(top,3);
    }
    for(U n=0;n<2;++n){
        if(tag_masks[n]){
            const U old=tags.byte(n),wanted=(old&~tag_masks[n])|tag_values[n];
            if(tag_output[n]?*tag_output[n]!=wanted:wanted!=old)unsupported("x87 destination/pop tags omitted or changed unrelated slots");
        }else if(tag_output[n]&&*tag_output[n]!=tags.byte(n))unsupported("x87 changed an unrelated tag byte");
    }
}
