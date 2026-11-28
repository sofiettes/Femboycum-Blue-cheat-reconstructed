// Included inside candidate_native_fp_state.cpp's private namespace.
// FLD/FSTP m80 are transfers of the complete extended encoding, without the
// narrowing/quieting/denormal conversion of the m32/m64 forms. Intel SDM Vol2A
//253666-089, FLD and FST/FSTP. Memory faults are handled by the source's checked
//10-byte read/store, with the produced store preceding the shared-state commit.
U raw80_integer(const Bytes& b){U out=0;for(U n=0;n<b.size&&n<4;++n)out|=U(b.bytes[n])<<(8*n);return out;}
U raw80_tag(const Bytes& b){W sig=0;for(U n=0;n<8;++n)sig|=W(b.bytes[n])<<(8*n);
    const U exponent=(U(b.bytes[8])|(U(b.bytes[9])<<8))&0x7FFF;
    if(!exponent&&!sig)return 1;return !exponent||exponent==0x7FFF||!(sig>>63)?2u:0u;}
Bytes raw80_indefinite(){Bytes b{};b.size=10;b.bytes[7]=0xC0;b.bytes[8]=0xFF;b.bytes[9]=0xFF;return b;}
bool raw80_equal(const Bytes& a,const Bytes& b){return a.size==b.size&&std::equal(a.bytes.begin(),a.bytes.begin()+a.size,b.bytes.begin());}
void validate_raw80_effects(const CandidateNativeFpInstruction& instruction,
    const CandidateNativeFpInstructionEffects& effects,const CandidateNativeFpReadView& before){
    const bool loading=instruction.opcode==Op::Fld80;
    const Key cw{Field::X87ControlWord,0},sw{Field::X87StatusWord,0},tw{Field::X87TagWord,0};
    const U control=raw80_integer(before.read_field(cw,0,2)),status=raw80_integer(before.read_field(sw,0,2));
    const U pending=status&~control&0x3F;
    const CandidateNativeFpFieldWrite *status_write=nullptr,*tags_write=nullptr,*raw_write=nullptr;
    std::array<bool,5> environment_outputs{};
    const auto environment_slot=[](Key key)->std::size_t{switch(key.field){case Field::X87Opcode:return 0;case Field::X87InstructionPointer:return 1;case Field::X87InstructionSelector:return 2;case Field::X87DataPointer:return 3;case Field::X87DataSelector:return 4;default:unsupported("raw80 unrelated environment field");}};
    for(U n=0;n<effects.write_count;++n){const auto& w=effects.writes[n];
        if(environment(w.field)){
            if(effects.completion==Completion::ExceptionDelivered)unsupported("raw80 pending delivery must preserve previous environment");
            std::optional<U> mapped;switch(w.field.field){case Field::X87Opcode:if(instruction.origin.x87_opcode)mapped=*instruction.origin.x87_opcode;break;
            case Field::X87InstructionPointer:mapped=instruction.origin.virtual_instruction;break;case Field::X87InstructionSelector:if(instruction.origin.code_selector)mapped=*instruction.origin.code_selector;break;
            case Field::X87DataPointer:mapped=instruction.origin.memory_token;break;case Field::X87DataSelector:if(instruction.origin.data_selector)mapped=*instruction.origin.data_selector;break;default:break;}
            if(!mapped||w.offset||w.captured.size!=field_width(w.field)||raw80_integer(w.captured)!=*mapped||(w.field.field==Field::X87Opcode&&*mapped>0x7FF))unsupported("raw80 environment needs exact genuine origin mapping");
            environment_outputs[environment_slot(w.field)]=true;
        }else if(w.field==sw&&!status_write&&!w.offset&&w.captured.size==2)status_write=&w;
        else if(w.field==tw&&!tags_write&&!w.offset&&w.captured.size==2)tags_write=&w;
        else if(loading&&w.field.field==Field::X87PhysicalRegister&&!raw_write&&!w.offset&&w.captured.size==10)raw_write=&w;
        else unsupported("raw80 changes unrelated state or incorrect field extent");
    }
    for(U n=0;n<effects.unbound_environment_count;++n){if(effects.completion==Completion::ExceptionDelivered)unsupported("raw80 pending delivery unbinds previous environment");environment_outputs[environment_slot(effects.unbound_environment_fields[n])]=true;}
    if(effects.conditions.known_mask||effects.conditions.undefined_mask||effects.conditions.value)unsupported("raw80 must preserve integer conditions");
    if(effects.completion==Completion::ExceptionDelivered){
        if(!pending||!effects.delivery||tags_write||raw_write||(status_write&&raw80_integer(status_write->captured)!=status)||
            effects.detected_x87_causes!=std::optional<std::uint16_t>{std::uint16_t{0}}||effects.pending_x87_causes_after!=std::optional<std::uint16_t>{std::uint16_t(pending)}||
            effects.delivery->native_vector!=16||effects.delivery->x87_status!=status||effects.delivery->mxcsr_status||effects.delivery->unmasked_causes!=pending)
            unsupported("raw80 delivery lacks exact preexisting pending envelope");
        const auto& a=effects.delivery->delivery_origin;const auto& b=instruction.origin;
        if(a.evidence_instruction!=b.evidence_instruction||a.virtual_instruction!=b.virtual_instruction||a.code_selector!=b.code_selector||a.memory_token!=b.memory_token||a.data_selector!=b.data_selector||a.x87_opcode!=b.x87_opcode)
            unsupported("raw80 delivery has a different actual execution origin");return;
    }
    if(pending||(status&0x8080))unsupported("advanced raw80 transfer has incoherent preexisting pending state");
    if(!std::all_of(environment_outputs.begin(),environment_outputs.end(),[](bool b){return b;}))unsupported("raw80 transfer omitted updated environment without explicit unbinding");
    const U tags=raw80_integer(before.read_field(tw,0,2)),top=(status>>11)&7,target=(top+7)&7;
    const bool stack_fault=loading?((tags>>(target*2))&3)!=3:((tags>>(top*2))&3)==3;
    const U cause=stack_fault?1u:0u,new_pending=(status|cause)&~control&0x3F;
    const bool suppress=stack_fault&&!(control&1);
    U expected_status=(status&~0x3A80u)|cause;
    expected_status|=(suppress?top:loading?target:(top+1)&7)<<11;
    if(stack_fault)expected_status|=loading?0x240u:0x40u;
    if(new_pending)expected_status|=0x8080;
    if(!status_write||((raw80_integer(status_write->captured)^expected_status)&~0x4500u)||
        effects.detected_x87_causes!=std::optional<std::uint16_t>{std::uint16_t(cause)}||effects.pending_x87_causes_after!=std::optional<std::uint16_t>{std::uint16_t(new_pending)})
        unsupported("raw80 status omitted exact causes/C1/SF/TOP/pending relationship");
    if(suppress){if(tags_write||raw_write||effects.result.size||effects.writeback!=(loading?Writeback::None:Writeback::Suppressed))unsupported("raw80 unmasked invalid exposed a suppressed push/store/pop");return;}
    if(!tags_write)unsupported("raw80 advanced transfer omitted complete full tag word");
    if(loading){const auto wanted=stack_fault?raw80_indefinite():instruction.captured_operand;
        const U expected_tags=(tags&~(3u<<(target*2)))|(raw80_tag(wanted)<<(target*2));
        if(raw80_integer(tags_write->captured)!=expected_tags||!raw_write||raw_write->field.index!=target||!raw80_equal(raw_write->captured,wanted)||effects.writeback!=Writeback::None)
            unsupported("FLD80 must push complete unmodified encoding and its exact full tag");
    }else{const U expected_tags=tags|(3u<<(top*2));const auto wanted=stack_fault?raw80_indefinite():before.read_field({Field::X87PhysicalRegister,std::uint8_t(top)},0,10);
        if(raw80_integer(tags_write->captured)!=expected_tags||effects.writeback!=Writeback::Produced||effects.result_destination!=Destination::MemoryOperand||!raw80_equal(effects.result,wanted))
            unsupported("FSTP80 must store exact10 unchanged bytes and pop only current TOP");
    }
}
