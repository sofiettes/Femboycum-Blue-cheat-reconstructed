// Included after raw80/fmod/pow helpers in the private state namespace.
// Intel SDM093 Vol2A: FUCOM pp.3-402/403, FCOM pp.3-324/325,
// FMUL pp.3-360/361, FIST pp.3-347/348, FDIVR pp.3-336/337,
// and load constants p.3-354; Vol1 sections4.9.1.6 and8.5.
// Validates individual effects, not a reporter algorithm. Arithmetic and
// ordinary integer conversion values belong to the numeric backend. PI and
// masked integer/stack indefinite values are checked here.
void validate_report_x87_effects(const CandidateNativeFpInstruction& instruction,
    const CandidateNativeFpInstructionEffects& effects,const CandidateNativeFpReadView& before) {
    const Op op=instruction.opcode;
    const bool load=op==Op::Fldpi,compare=op==Op::FucompSt,store=op==Op::Fistp32;
    const bool arithmetic=op==Op::FmulpSt||op==Op::FdivrpSt;
    const Key sw{Field::X87StatusWord,0},tw{Field::X87TagWord,0},cw{Field::X87ControlWord,0};
    if(effects.conditions.known_mask||effects.conditions.undefined_mask||effects.conditions.value)
        unsupported("report x87 forms preserve integer conditions");
    if(!store&&(effects.writeback!=Writeback::None||effects.result_destination!=Destination::None||effects.result.size))
        unsupported("report register/constant x87 form has no external result");
    const CandidateNativeFpFieldWrite* status_write=nullptr;
    const CandidateNativeFpFieldWrite* raw_write=nullptr;
    std::array<std::optional<U>,2> tag_output{};
    std::array<bool,5> origins{};
    for(U n=0;n<effects.write_count;++n) {
        const auto& write=effects.writes[n];
        if(environment(write.field)) {
            const U slot=fmod_x87_environment_slot(write.field);
            const auto mapped=fmod_x87_mapped(instruction.origin,write.field);
            if(effects.completion!=Completion::Advanced||(!store&&slot>=3)||!mapped||write.offset||
                write.captured.size!=field_width(write.field)||fmod_x87_word(write.captured)!=*mapped||
                (slot==0&&*mapped>0x7FFu))
                unsupported("report x87 origin needs its genuine mapping and must preserve unrelated data metadata");
            origins[slot]=true;
        } else if(write.field==sw&&!status_write&&!write.offset&&write.captured.size==2) {
            status_write=&write;
        } else if(write.field==tw&&write.captured.size&&write.offset+write.captured.size<=2) {
            for(U byte=0;byte<write.captured.size;++byte)tag_output[write.offset+byte]=write.captured.bytes[byte];
        } else if((load||arithmetic)&&write.field.field==Field::X87PhysicalRegister&&!raw_write&&
            !write.offset&&write.captured.size==10) {
            raw_write=&write;
        } else unsupported("report x87 delta changes an unrelated field or has an incomplete result");
    }
    for(U n=0;n<effects.unbound_environment_count;++n) {
        const Key key=effects.unbound_environment_fields[n];
        const U slot=fmod_x87_environment_slot(key);
        if(effects.completion!=Completion::Advanced||(!store&&slot>=3)||fmod_x87_mapped(instruction.origin,key))
            unsupported("report x87 must use available genuine origins and preserve unrelated data metadata");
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
            effects.writeback!=Writeback::None||effects.result_destination!=Destination::None||effects.result.size||
            effects.detected_x87_causes!=std::optional<std::uint16_t>{std::uint16_t{0}}||
            effects.pending_x87_causes_after!=std::optional<std::uint16_t>{std::uint16_t(old_pending)}||
            effects.delivery->native_vector!=16||effects.delivery->x87_status!=old_status||
            effects.delivery->mxcsr_status||effects.delivery->unmasked_causes!=old_pending||
            !fmod_x87_same_origin(effects.delivery->delivery_origin,instruction.origin))
            unsupported("waiting report x87 form must retain its actual prior pending envelope without execution");
        // Optional detector fields describe the retained preceding instruction.
        // Absent fields cause no read; no evidence VA becomes a runtime PC.
        if(effects.delivery->detection_origin) {
            for(Field field:{Field::X87Opcode,Field::X87InstructionPointer,Field::X87InstructionSelector,
                             Field::X87DataPointer,Field::X87DataSelector}) {
                const Key key{field,0};
                const auto mapped=fmod_x87_mapped(*effects.delivery->detection_origin,key);
                if(mapped&&((field==Field::X87Opcode&&*mapped>0x7FFu)||
                    fmod_x87_word(before.read_field(key,0,field_width(key)))!=*mapped))
                    unsupported("report x87 detector metadata differs from the retained environment");
            }
        }
        return;
    }
    if(old_pending||(old_status&0x8080u)||effects.delivery||!status_write||
        !effects.detected_x87_causes||!effects.pending_x87_causes_after)
        unsupported("advanced report x87 form requires coherent status and an exact cause audit");
    for(U n=0;n<(store?5u:3u);++n)
        if(!origins[n])unsupported("report x87 omitted a reached origin update without explicit unbinding");
    const U top=(old_status>>11)&7u,other=(top+1u)&7u,pushed=(top+7u)&7u;
    FmodX87Tags tags{before};
    bool stack_fault=load?tags.slot(pushed)!=3u:tags.slot(top)==3u;
    if((compare||arithmetic)&&!stack_fault)stack_fault=tags.slot(other)==3u;
    const U detected=*effects.detected_x87_causes;
    const U allowed=load?1u:compare?3u:store?0x21u:op==Op::FdivrpSt?0x3Fu:0x3Bu;
    if((detected&~allowed)||(stack_fault&&detected!=1u)||(!stack_fault&&load&&detected)||
        ((detected&1u)&&detected!=1u))
        unsupported("report x87 instruction has an impossible cause class or invalid priority");
    const U pending=((old_status|detected)&0x3Fu)?(old_status|detected)&~read_control()&0x3Fu:0u;
    // I/D/Z suppress pre-computation destinations and pops. Register O/U/P
    // commit adjusted/rounded results. Integer P also stores and pops with PM
    // clear; integer invalid suppresses the store and pop when IM is clear.
    const bool suppressed=detected&&(detected&~read_control()&7u);
    const U wanted_top=suppressed?top:load?pushed:other;
    U wanted_status=(old_status&~(0x3800u|0x8080u|0x3Fu))|
        ((old_status|detected)&0x3Fu)|(wanted_top<<11);
    if(stack_fault)wanted_status|=0x40u;
    if(pending)wanted_status|=0x8080u;
    const U after=fmod_x87_word(status_write->captured);
    if(((after^wanted_status)&~0x4700u)||*effects.pending_x87_causes_after!=pending)
        unsupported("report x87 changed sticky causes, SF, TOP or the pending relationship");
    if(load&&((after&0x200u)!=(stack_fault?0x200u:0u)))
        unsupported("FLDPI sets C1 only for a push overflow, never for constant rounding");
    // Inference: FUCOM's same-operations/only-NaN-invalid-difference wording
    // carries FCOM's explicit C1=0 rule (SDM093 pp.3-324/325 and3-402).
    // The FUCOM table itself explicitly states only the underflow case.
    if((compare||(!load&&stack_fault)||(store&&!(detected&0x20u)))&&(after&0x200u))
        unsupported("report x87 comparison, stack underflow or exact/invalid integer store must clear C1");
    if(compare) {
        const U comparison=after&0x4500u;
        if(suppressed?((after^old_status)&0x4500u)!=0u:
            (comparison!=0u&&comparison!=0x100u&&comparison!=0x4000u&&comparison!=0x4500u)||
                ((detected&1u)&&comparison!=0x4500u))
            unsupported("FUCOMP changed suppressed conditions or omitted a complete comparison result");
    }
    if(suppressed) {
        if(raw_write||tag_output[0]||tag_output[1])
            unsupported("unmasked report x87 pre-computation cause suppresses every destination and pop");
        if(store&&(effects.writeback!=Writeback::Suppressed||effects.result.size||
            (effects.result_destination!=Destination::None&&effects.result_destination!=Destination::MemoryOperand)))
            unsupported("unmasked FISTP invalid must suppress its four-byte memory store");
        return;
    }
    std::array<U,2> tag_masks{},tag_values{};
    const auto set_tag=[&](U physical,U value) {
        const U byte=physical/4u,shift=(physical%4u)*2u,mask=3u<<shift;
        tag_masks[byte]|=mask;
        tag_values[byte]=(tag_values[byte]&~mask)|(value<<shift);
    };
    if(load||arithmetic) {
        const U destination=load?pushed:other;
        if(!raw_write||raw_write->field.index!=destination)
            unsupported("report x87 omitted or redirected its full physical result");
        const auto& result=raw_write->captured;
        if(stack_fault) {
            if(!raw80_equal(result,raw80_indefinite()))
                unsupported("masked report x87 stack fault must produce raw80 indefinite");
        } else if(load) {
            const U rc=(read_control()>>10)&3u;
            const W significand=rc==1u||rc==3u?0xC90FDAA22168C234ull:0xC90FDAA22168C235ull;
            Bytes pi{};pi.size=10;
            for(U n=0;n<8;++n)pi.bytes[n]=static_cast<std::uint8_t>(significand>>(8*n));
            pi.bytes[9]=0x40u;
            if(!raw80_equal(result,pi))
                unsupported("FLDPI must use the current RC-dependent extended constant, independently of PC");
        }
        set_tag(destination,raw80_tag(result));
    }
    if(!load)set_tag(top,3u);
    for(U byte=0;byte<2;++byte) {
        if(tag_masks[byte]) {
            const U old=tags.byte(byte),wanted=(old&~tag_masks[byte])|tag_values[byte];
            if(tag_output[byte]?*tag_output[byte]!=wanted:wanted!=old)
                unsupported("report x87 result/pop tags omitted or changed unrelated physical slots");
        } else if(tag_output[byte]&&*tag_output[byte]!=tags.byte(byte))
            unsupported("report x87 changed an unrelated tag byte");
    }
    if(store) {
        if(effects.writeback!=Writeback::Produced||effects.result_destination!=Destination::MemoryOperand||effects.result.size!=4)
            unsupported("completed FISTP must produce exactly four memory bytes before its pop commits");
        if((detected&1u)&&fmod_x87_word(effects.result)!=0x80000000u)
            unsupported("masked FISTP invalid must store signed32 integer indefinite");
    }
}
