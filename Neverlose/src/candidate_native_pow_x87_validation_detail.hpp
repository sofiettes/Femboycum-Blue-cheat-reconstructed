// Included after the existing raw80/fmod helpers in the private state namespace.
// Intel SDM093 Vol2A (253666) selected FLD1/FCOM/FCOMP/FCOMPP/FUCOMPP/
// FUCOMIP/FSUBR/F2XM1/FYL2X forms; Vol1 (253665) sections8.3.12 and8.5.
// Only instruction effects are validated here. Numeric arithmetic is the
// individual-instruction backend's responsibility, never a whole pow callback.
void validate_pow_x87_effects(const CandidateNativeFpInstruction& instruction,
    const CandidateNativeFpInstructionEffects& effects,const CandidateNativeFpReadView& before) {
    const Op op=instruction.opcode;
    const bool load=op==Op::Fld1;
    const bool flags_compare=op==Op::FucomipSt;
    const bool compare=flags_compare||op==Op::FcomSt||op==Op::FcompSt||
        op==Op::Fcompp||op==Op::Fucompp;
    const U pops=(op==Op::Fcompp||op==Op::Fucompp)?2u:
        (op==Op::FcompSt||flags_compare||op==Op::Fyl2x)?1u:0u;
    const Key sw{Field::X87StatusWord,0},tw{Field::X87TagWord,0},cw{Field::X87ControlWord,0};
    if(!flags_compare&&(effects.conditions.known_mask||effects.conditions.undefined_mask||effects.conditions.value))
        unsupported("power x87 form must preserve integer conditions");
    if(effects.writeback!=Writeback::None||effects.result_destination!=Destination::None||effects.result.size)
        unsupported("power register/constant x87 form has no external writeback");
    const CandidateNativeFpFieldWrite* status_write=nullptr;
    const CandidateNativeFpFieldWrite* raw_write=nullptr;
    std::array<std::optional<U>,2> tag_output{};
    std::array<bool,3> origins{};
    for(U n=0;n<effects.write_count;++n) {
        const auto& write=effects.writes[n];
        if(environment(write.field)) {
            const U slot=fmod_x87_environment_slot(write.field);
            const auto mapped=fmod_x87_mapped(instruction.origin,write.field);
            if(effects.completion!=Completion::Advanced||slot>=3||!mapped||write.offset||
                write.captured.size!=field_width(write.field)||fmod_x87_word(write.captured)!=*mapped||
                (slot==0&&*mapped>0x7FFu))
                unsupported("power x87 code origin needs its exact genuine mapping; data origin is preserved");
            origins[slot]=true;
        } else if(write.field==sw&&!status_write&&!write.offset&&write.captured.size==2) {
            status_write=&write;
        } else if(write.field==tw&&write.captured.size&&write.offset+write.captured.size<=2) {
            for(U byte=0;byte<write.captured.size;++byte)tag_output[write.offset+byte]=write.captured.bytes[byte];
        } else if(!compare&&write.field.field==Field::X87PhysicalRegister&&!raw_write&&
            !write.offset&&write.captured.size==10) {
            raw_write=&write;
        } else unsupported("power x87 delta changes an unrelated field or omits a full numeric destination");
    }
    for(U n=0;n<effects.unbound_environment_count;++n) {
        const Key key=effects.unbound_environment_fields[n];
        const U slot=fmod_x87_environment_slot(key);
        if(effects.completion!=Completion::Advanced||slot>=3||fmod_x87_mapped(instruction.origin,key))
            unsupported("power x87 must preserve data origin and use any available genuine code mapping");
        origins[slot]=true;
    }
    const U old_status=fmod_x87_word(before.read_field(sw,0,2));
    std::optional<U> control;
    const auto read_control=[&]()->U {
        if(!control)control=fmod_x87_word(before.read_field(cw,0,2));
        return *control;
    };
    const U old_pending=(old_status&0x3Fu)?old_status&~read_control()&0x3Fu:0u;
    if(effects.completion==Completion::ExceptionDelivered) {
        if(!old_pending||!effects.delivery||raw_write||tag_output[0]||tag_output[1]||
            (status_write&&fmod_x87_word(status_write->captured)!=old_status)||
            effects.conditions.known_mask||effects.conditions.undefined_mask||effects.conditions.value||
            effects.detected_x87_causes!=std::optional<std::uint16_t>{std::uint16_t{0}}||
            effects.pending_x87_causes_after!=std::optional<std::uint16_t>{std::uint16_t(old_pending)}||
            effects.delivery->native_vector!=16||effects.delivery->x87_status!=old_status||
            effects.delivery->mxcsr_status||effects.delivery->unmasked_causes!=old_pending||
            !fmod_x87_same_origin(effects.delivery->delivery_origin,instruction.origin))
            unsupported("waiting power x87 form must preserve state and expose the actual prior pending envelope");
        // Optional detector metadata describes the preceding instruction, not
        // this waiter. Verify any supplied actual fields without inventing a PC
        // from its static evidence address or consuming absent numeric operands.
        if(effects.delivery->detection_origin) {
            for(Field field:{Field::X87Opcode,Field::X87InstructionPointer,Field::X87InstructionSelector,
                             Field::X87DataPointer,Field::X87DataSelector}) {
                const Key key{field,0};
                const auto mapped=fmod_x87_mapped(*effects.delivery->detection_origin,key);
                if(mapped&&((field==Field::X87Opcode&&*mapped>0x7FFu)||
                    fmod_x87_word(before.read_field(key,0,field_width(key)))!=*mapped))
                    unsupported("power x87 prior detector metadata does not match the retained environment");
            }
        }
        return;
    }
    if(old_pending||(old_status&0x8080u)||effects.delivery||!status_write||
        !effects.detected_x87_causes||!effects.pending_x87_causes_after)
        unsupported("advanced power x87 form needs coherent prior status and an exact cause audit");
    for(bool origin:origins)if(!origin)unsupported("power x87 omitted its code-origin update without explicit unbinding");
    const bool observed_amd=instruction.x87_compare_status_profile==
        CandidateNativeFpX87CompareStatusProfile::ObservedAmdFamily26Model68Stepping0MicrosoftHv;
    if(observed_amd&&(read_control()&0x3Fu)!=0x3Fu)
        unsupported("observed reported-AMD Microsoft Hv FUCOMIP profile requires all six exception masks");
    const U top=(old_status>>11)&7u,other=(top+1u)&7u,pushed=(top+7u)&7u;
    FmodX87Tags tags{before};
    bool stack_fault=load?tags.slot(pushed)!=3u:tags.slot(top)==3u;
    if(!load&&op!=Op::F2xm1&&!stack_fault)stack_fault=tags.slot(other)==3u;
    const U detected=*effects.detected_x87_causes;
    const U allowed=load?1u:flags_compare?(observed_amd?3u:1u):compare?3u:op==Op::F2xm1?0x33u:
        op==Op::Fyl2x?0x3Fu:0x3Bu;
    if((detected&~allowed)||(stack_fault&&detected!=1u)||(!stack_fault&&load&&detected)||
        ((detected&1u)&&detected!=1u))
        unsupported("power x87 instruction has an impossible cause class or priority");
    const U pending=((old_status|detected)&0x3Fu)?(old_status|detected)&~read_control()&0x3Fu:0u;
    // I/D/Z are pre-computation exceptions. Register O/U/P still commit their
    // adjusted/rounded result and the associated pop, leaving a pending cause.
    const bool suppressed=detected&&(detected&~read_control()&7u);
    const U wanted_top=suppressed?top:load?pushed:(top+pops)&7u;
    U wanted_status=(old_status&~(0x3800u|0x8080u|0x3Fu))|
        ((old_status|detected)&0x3Fu)|(wanted_top<<11);
    if(stack_fault)wanted_status|=0x40u;
    if(pending)wanted_status|=0x8080u;
    const U after=fmod_x87_word(status_write->captured);
    if(((after^wanted_status)&~0x4700u)||*effects.pending_x87_causes_after!=pending)
        unsupported("power x87 changed sticky causes, SF, TOP or the pending relationship");
    const bool ordered_compare=op==Op::FcomSt||op==Op::FcompSt||op==Op::Fcompp;
    if(load&&((after&0x200u)!=(stack_fault?0x200u:0u)))
        unsupported("FLD1 must set C1 only for a push overflow");
    if((ordered_compare||(!load&&stack_fault))&&(after&0x200u))
        unsupported("ordered comparison or stack underflow must clear C1");
    if(flags_compare) {
        const U c1=observed_amd&&!stack_fault?(old_status&0x200u):0u;
        if((after&0x200u)!=c1||((after^old_status)&0x4500u))
            unsupported("FUCOMIP status violates the declared C1 profile or preserved comparison bits");
        const auto flags_out=effects.conditions;
        if(flags_out.undefined_mask||flags_out.known_mask!=(suppressed?0x890u:0x8D5u)||
            (suppressed?flags_out.value!=0u:
                flags_out.value!=0u&&flags_out.value!=1u&&flags_out.value!=0x40u&&flags_out.value!=0x45u)||
            (!suppressed&&(detected&1u)&&flags_out.value!=0x45u))
            unsupported("FUCOMIP requires its exact completed or newly-unmasked-invalid integer flags");
    } else if(compare) {
        const U comparison=after&0x4500u;
        if(suppressed?((after^old_status)&0x4500u)!=0u:
            (comparison!=0u&&comparison!=0x100u&&comparison!=0x4000u&&comparison!=0x4500u)||
                ((detected&1u)&&comparison!=0x4500u))
            unsupported("power x87 comparison has incomplete, invalid or prematurely overwritten condition codes");
    }
    if(suppressed) {
        if(raw_write||tag_output[0]||tag_output[1])
            unsupported("unmasked pre-computation cause must suppress the numeric destination and every pop");
        return;
    }
    std::array<U,2> tag_masks{},tag_values{};
    const auto set_tag=[&](U physical,U value) {
        const U byte=physical/4u,shift=(physical%4u)*2u,mask=3u<<shift;
        tag_masks[byte]|=mask;
        tag_values[byte]=(tag_values[byte]&~mask)|(value<<shift);
    };
    if(!compare) {
        const U destination=load?pushed:(op==Op::FsubrSt||op==Op::Fyl2x)?other:top;
        if(!raw_write||raw_write->field.index!=destination)
            unsupported("power x87 omitted or redirected its full physical numeric result");
        const auto& result=raw_write->captured;
        if(stack_fault) {
            if(!raw80_equal(result,raw80_indefinite()))
                unsupported("masked power x87 stack fault must produce indefinite");
        } else if(load) {
            Bytes one{};one.size=10;one.bytes[7]=0x80u;one.bytes[8]=0xFFu;one.bytes[9]=0x3Fu;
            if(!raw80_equal(result,one))unsupported("FLD1 must push exact positive extended one");
        }
        set_tag(destination,raw80_tag(result));
    }
    for(U pop=0;pop<pops;++pop)set_tag((top+pop)&7u,3u);
    for(U byte=0;byte<2;++byte) {
        if(tag_masks[byte]) {
            const U old=tags.byte(byte),wanted=(old&~tag_masks[byte])|tag_values[byte];
            if(tag_output[byte]?*tag_output[byte]!=wanted:wanted!=old)
                unsupported("power x87 result/pop tags omitted or changed unrelated physical slots");
        } else if(tag_output[byte]&&*tag_output[byte]!=tags.byte(byte))
            unsupported("power x87 changed an unrelated tag byte");
    }
}
