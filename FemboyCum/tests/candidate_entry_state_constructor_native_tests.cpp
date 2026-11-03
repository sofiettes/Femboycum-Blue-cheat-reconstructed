#include "candidate_entry_state_constructor_native_fixture.hpp"

namespace {
struct ConstructorFixture final:NativeCase,fc::CandidateEntryStateConstructorNativeEffects {
    static constexpr U ctor_S=NativeCase::S,ctor_BP=ctor_S+0xC0u,caller_sp=ctor_S+0xD4u;
    unsigned native_engine_calls{},frames_forbidden{};
    U expected_table=Case::table,expected_target=0x12345678u;
    std::vector<std::array<U,3>> engine_entries;
    std::vector<std::pair<U,U>> all_reads;
    std::vector<std::pair<U,std::vector<std::uint8_t>>> all_writes;
    std::optional<U> fail_write,deny_read_byte;
    std::optional<std::pair<U,U>> missing_extent,short_extent;
    std::optional<U> fail_tls,supplied_peb;
    std::map<U,U> tls_bindings;
    bool write_only_output{},throw_engine{},missing_peb{};
    U output_token=Case::out;
    std::uint64_t stack_end=std::uint64_t(stack_begin)+stack_size;
    std::span<const std::uint8_t> read_bytes(U token,U count)override{
        all_reads.emplace_back(token,count);
        if(missing_extent==std::pair{token,count})throw std::runtime_error("missing exact native read extent");
        if(write_only_output&&std::uint64_t(token)<std::uint64_t(output_token)+0x30u&&std::uint64_t(token)+count>output_token)
            throw std::runtime_error("source read write-only constructor output");
        if(deny_read_byte&&std::uint64_t(token)<=*deny_read_byte&&*deny_read_byte<std::uint64_t(token)+count)
            throw std::runtime_error("source read forbidden constructor input byte");
        const auto bytes=NativeCase::read_bytes(token,count);
        return short_extent==std::pair{token,count}?bytes.first(count-1u):bytes;
    }
    void write_bytes(U token,std::span<const std::uint8_t> bytes)override{
        all_writes.emplace_back(token,std::vector<std::uint8_t>(bytes.begin(),bytes.end()));
        if(fail_write&&std::uint64_t(token)<=*fail_write&&*fail_write<std::uint64_t(token)+bytes.size())throw Failure{};
        NativeCase::write_bytes(token,bytes);
    }
    Frame frame_for_call(U,U,U)override{++frames_forbidden;throw Failure{};}
    U peb_object()override{if(missing_peb)throw Failure{};if(supplied_peb){++peb_reads;return *supplied_peb;}return Case::peb_object();}
    U tls_array_word_for_fs2c_load(U site)override{
        tls_sites.push_back(site);if(fail_tls==site)throw Failure{};
        const auto selected=tls_bindings.find(site);return selected==tls_bindings.end()?0x8300000u:selected->second;
    }
    std::uint8_t engine_virtual174_al_from_target(const Entry& entry,U table_value,U target)override{
        start(entry);++native_engine_calls;engine_entries.push_back({entry.reg(Reg::Ecx).read(),table_value,target});
        check(table_value==expected_table&&target==expected_target&&entry.native().call.return_eip==0x41B664EAu,
            "actual six-byte engine CALL captures source table and target before own return store");
        if(throw_engine)throw Failure{};finish(entry);return engine_result;
    }
    void local(bool state_nonzero=false){put(Case::local_cell,Case::actor);put(Case::actor+0x170u,state_nonzero?1u:0u);}
    U run_constructor(U actor_word=Case::actor,U time_bits=0x3F800000u,U option=1u,
        U output=Case::out,U initial_sp=caller_sp,std::function<void(Boundary&,Abi&)> alter={}){
        output_token=output;
        Abi abi(*this,{stack_begin,stack_end,"authored complete constructor CPU stack including redirects"},*this,0x434F4E53u);active=&abi;
        abi.define_register(Reg::Ebx,saved_bx);abi.define_register(Reg::Esi,saved_si);abi.define_register(Reg::Edi,saved_di);
        abi.define_register(Reg::Ebp,saved_bp);abi.define_register(Reg::Ecx,output);abi.define_register(Reg::Esp,initial_sp);
        // Actual History557 argument data layout: SUBSP0C, MOVSD[SP+4], MOV[SP].
        abi.reg(Reg::Esp)-=12u;const U p=abi.reg(Reg::Esp).read();
        std::array<U,2> time_option{time_bits,option};const auto packed=std::bit_cast<std::array<std::uint8_t,8>>(time_option);abi.write_stack_bytes(p+4u,packed);
        const auto actor_bytes=std::bit_cast<std::array<std::uint8_t,4>>(actor_word);abi.write_stack_bytes(p,actor_bytes);
        auto call=abi.begin_call(0x413F3EF2u,5);if(alter)alter(call,abi);
        try{fc::construct_candidate_entry_state_with_abi_baseline_ordinary(call,abi,*this,*this,*this,*this);}
        catch(...){if(on_failure)on_failure(abi);active=nullptr;throw;}
        last_eax=abi.reg(Reg::Eax).read();last_esp=abi.reg(Reg::Esp).read();last_fs=abi.exception_chain_head();
        if(on_exit)on_exit(abi);active=nullptr;return last_eax;
    }
};

void analytic_fields_raw_bits_and_entry(){
    for(U low:{0u,4u,8u,12u}){
        ConstructorFixture c;c.write_only_output=true;c.on_exit=[&](Abi& abi){
            check(abi.reg(Reg::Ebp).read()==NativeCase::saved_bp&&abi.reg(Reg::Ebx).read()==NativeCase::saved_bx&&
                abi.reg(Reg::Esi).read()==NativeCase::saved_si&&abi.reg(Reg::Edi).read()==NativeCase::saved_di,"native constructor POPs consume actual saved words");};
        check(c.run_constructor(Case::actor,bits(1),1,Case::out,ConstructorFixture::caller_sp+low)==Case::out,"native constructor EAX retains output before POPBX");
        const std::array<float,11> values{1,3,4,5,6,7,8,9,10,11,12};
        for(U i=0;i<values.size();++i)check(c.get(Case::out+4u+i*4u)==bits(values[i]),"independent constructor field provenance");
        check(c.getb(Case::out)==1&&c.getb(Case::out+1u)==0xA6&&c.getb(Case::out+2u)==0xA6&&c.getb(Case::out+3u)==0xA6,
            "explicit source output stores retain three padding bytes");
        check(c.last_esp==ConstructorFixture::caller_sp+low&&c.last_fs==NativeCase::entry_fs&&c.frames_forbidden==0&&c.epochs==0,
            "owned alignment/FS0/RET0C needs no frame provider or logical epoch callback");
        check(c.actual_sites.empty()&&c.tls_sites==std::vector<U>{0x41B65B29u,0x41B65B72u,0x41B65E65u,0x41B6613Bu,0x41B663FAu},
            "warm nonlocal constructor consumes only five actual TLS occurrences and no engine/formatter");
        check(std::none_of(c.gp_reads.begin(),c.gp_reads.end(),[](auto q){return q.second==Reg::Eax||q.second==Reg::Edx;}),"unneeded incoming EAX/EDX stay unbound");
    }
    for(U option:{0u,0x12340000u,1u,0xAABBCC02u}){
        ConstructorFixture c;c.run_constructor(Case::actor,0x7F801234u,option);
        check(c.get(Case::out+4u)==((option&255u)?0x7F801234u:bits(2)),"only raw option low byte selects exact unquieted time bits");
    }
    for(U raw:{0x80000000u,1u,0x80000001u,0x7F801234u,0xFFC12345u}){
        ConstructorFixture c;c.put(Case::actor+0x150u,raw);c.run_constructor(Case::actor,raw,1);
        check(c.get(Case::out+4u)==raw&&c.get(Case::out+0x24u)==raw,"MOVSS copies signed-zero/subnormal/NaN payload bits without FP arithmetic");
    }
    for(bool forged:{false,true}){
        ConstructorFixture c;std::vector<std::uint8_t> before;std::size_t count{};
        c.on_failure=[&](Abi&){check(c.snapshot(NativeCase::stack_begin,NativeCase::stack_size)==before&&c.all_writes.size()==count&&c.actual_sites.empty(),
            "wrong ESP or forged call fails before any constructor source effect");};
        caught<std::runtime_error>([&]{c.run_constructor(Case::actor,bits(1),1,Case::out,ConstructorFixture::caller_sp,[&](Boundary& call,Abi& abi){
            if(forged)++call.return_eip;else abi.reg(Reg::Esp)+=4u;before=c.snapshot(NativeCase::stack_begin,NativeCase::stack_size);count=c.all_writes.size();
        });});
    }
}

void output_argument_cache_aliases_and_directional_prefixes(){
    ConstructorFixture time;time.run_constructor(Case::actor,bits(99),1,ConstructorFixture::ctor_BP+8u);
    check(time.get(ConstructorFixture::ctor_BP+12u)==bits(2),"initial output vector stores clear live option/time cells so source selects actual clock bits");
    // The first output vector overlaps the actor word and clears it to0;
    // the later actor load reads those live bytes.
    ConstructorFixture actor;actor.put(0x424F6398u,Case::actor+0x100u);
    actor.missing_read=0x424B03C0u;
    actor.on_failure=[&](Abi& abi){check(abi.reg(Reg::Edi).read()==0,"actor read occurs after aliased initial16-byte zero store");};
    caught<std::runtime_error>([&]{actor.run_constructor(Case::actor,bits(7),1,ConstructorFixture::ctor_BP+4u);});
    check(actor.get(ConstructorFixture::ctor_BP+8u)==bits(2)&&actor.get(ConstructorFixture::ctor_BP+12u)==0,
        "initial stores and flag update mutate aliased actor/time argument cells without a later typed overlay");
    ConstructorFixture cached;const U alias=0x425006F4u;
    caught<fc::UnsupportedCandidateEntryStatePath>([&]{cached.run_constructor(Case::actor,bits(1),1,alias);});
    check(cached.get(alias+8u)==bits(3)&&cached.get(alias+12u)==0&&cached.actual_sites.empty(),"output/cache alias changes later real signed epoch guard after partial field stores");
    for(U failure:{Case::out,Case::out+4u,Case::out+0x14u,Case::out+0x2Cu}){
        ConstructorFixture c;c.fail_write=failure;c.on_failure=[&](Abi& abi){check(abi.exception_chain_head()==NativeCase::S+0xA0u,"write failure leaves installed native virtual FS0 without cleanup");};
        caught<Failure>([&]{c.run_constructor();});
        if(failure!=Case::out)check(c.getb(Case::out)==0,"earlier byte initializer survives a later vector-write failure");
        if(failure>Case::out+4u)check(c.get(Case::out+4u)==0,"earlier first vector initialization survives later output failure");
        if(failure==Case::out+0x2Cu)check(c.get(Case::out+0x14u)==0&&c.get(Case::out+0x24u)==0xA6A6A6A6u,"failed final overlapping16-byte store preserves completed preceding extent");
    }
    ConstructorFixture option;option.deny_read_byte=ConstructorFixture::ctor_BP+0x11u;option.run_constructor(Case::actor,bits(4),0xAABBCC02u);
    check(option.get(Case::out+4u)==bits(4),"constructor never reads high option bytes");
}

void all_epoch_and_tls_occurrences(){
    const std::array<U,9> epochs{0x424B0408u,0x424B03C0u,0x425006FCu,0x4250070Cu,0x424FD7ACu,0x424FDDA0u,0x42506C90u,0x42500674u,0x425008C4u};
    for(U epoch:epochs){
        ConstructorFixture c;if(epoch==0x42506C90u||epoch==0x425008C4u)c.local();if(epoch==0x425008C4u)c.engine_result=0;
        c.put(epoch,1);caught<fc::UnsupportedCandidateEntryStatePath>([&]{c.run_constructor();});
        check(c.getb(Case::out)==(epoch==0x424B0408u?0:1)&&c.epochs==0,"each cold guard retains exact flag prefix and no epoch-result callback");
        if(epoch==0x425008C4u)check(c.native_engine_calls==1&&c.get(Case::out+0x24u)==0,"alternative cold guard follows actual AL0 return before orientation stores");
    }
    ConstructorFixture cached;cached.local(true);cached.missing_peb=true;cached.operands.clear();cached.run_constructor();
    check(cached.tls_sites.back()==0x41B6642Eu&&cached.native_engine_calls==0&&cached.peb_reads==0,"cached local-state route consumes its distinct sixth TLS load without PEB/engine/operand");
    ConstructorFixture actual;actual.local();actual.run_constructor();
    check(actual.tls_sites.back()==0x41B664F0u&&actual.tls_sites.size()==6&&actual.native_engine_calls==1,"engine route owns its different sixth TLS load");
    ConstructorFixture high;high.put(0x424B0408u,0x80000000u);high.put(0x8310008u,0x7FFFFFFFu);high.run_constructor();
    check(high.get(Case::out+4u)==bits(1),"warm guard compares actual epochs with signed32 overflow semantics");
    for(U pointer:{1u,0xFFFu}){ConstructorFixture c;c.put(Case::local_cell,pointer);caught<fc::UnsupportedCandidateEntryStatePath>([&]{c.run_constructor();});
        check(c.get(Case::out+0x20u)==bits(9)&&c.get(Case::out+0x24u)==0,"small nonnull local actor fails after prior state scalar prefix");}
}

void diagnostics_and_actual_returned_GP(){
    constexpr std::array<std::array<U,3>,4> routes{{{0x42500658u,0x110u,0x41B65E49u},{0x425008D0u,0x114u,0x41B6611Fu},
        {0x425006E8u,0x130u,0x41B663A5u},{0x424FDD7Cu,0x160u,0x41B66771u}}};
    for(const auto& route:routes){
        ConstructorFixture c;if(route[2]==0x41B66771u){c.local();c.engine_result=0;}c.put(route[0],0);
        c.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==route[2]){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(route[1]);entry.native().storage.write_bytes(route[0],bytes);}};
        c.run_constructor();check(c.format_text==std::vector<std::string>{"%s %s %s is 0\n"}&&c.frames_forbidden==0,"each complete inline diagnostic decodes actual text and lazily passes its four pointers after CALL");
        check(std::count(c.actual_sites.begin(),c.actual_sites.end(),route[2])==1&&c.get(Case::out+0x20u)==bits(9),"real formatter call repairs property and source reload continues fields");
    }
    ConstructorFixture all;all.local();all.engine_result=0;for(auto route:routes)all.put(route[0],0);
    all.before_actual=[&](const Entry& entry){for(auto route:routes)if(entry.native().call.instruction==route[2]){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(route[1]);entry.native().storage.write_bytes(route[0],bytes);}};
    all.run_constructor();
    check(all.actual_sites==std::vector<U>{0x41B65E49u,0x41B6611Fu,0x41B663A5u,0x41B664E4u,0x41B66771u}&&all.format_text.size()==4,"all five literal call routes run in complete source order");
    check(all.get(Case::out+0x24u)==bits(13)&&all.get(Case::out+0x2Cu)==bits(15)&&all.engine_calls==0,"AL0 selects actual alternate property without legacy engine callback");
    ConstructorFixture returned;returned.put(0x42500658u,0);
    returned.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==0x41B65E49u){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(0x110u);entry.native().storage.write_bytes(0x42500658u,bytes);
        const auto actor_bytes=std::bit_cast<std::array<std::uint8_t,4>>(Case::actor);entry.native().storage.write_bytes(ConstructorFixture::ctor_BP+8u,actor_bytes);}};
    returned.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x41B65E49u)phase.gp[2]=Case::other;};
    returned.run_constructor();check(returned.get(Case::out+12u)==bits(40)&&returned.get(Case::out+16u)==bits(50),"post-formatter EDI is actual returned actor, independent of pre-CALL actor-cell reload");
    ConstructorFixture reloaded;reloaded.put(0x42500658u,0);reloaded.put(0x425008D0u,0);
    reloaded.before_actual=[&](const Entry& entry){
        const auto put=[&](U token,U value){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(value);entry.native().storage.write_bytes(token,bytes);};
        if(entry.native().call.instruction==0x41B65E49u){put(0x42500658u,0x110u);put(ConstructorFixture::ctor_BP+8u,Case::other);}
        if(entry.native().call.instruction==0x41B6611Fu){check(entry.reg(Reg::Edi).read()==Case::other,"next diagnostic reloads actor from actual changed argument cell before CALL");
            put(0x425008D0u,0x114u);put(ConstructorFixture::ctor_BP+8u,Case::actor);}
    };
    reloaded.run_constructor();check(reloaded.get(Case::out+12u)==bits(4)&&reloaded.get(Case::out+16u)==bits(50)&&
        reloaded.get(ConstructorFixture::ctor_BP+8u)==Case::actor,"actual pre-CALL EDI snapshots survive later argument-cell writes while subsequent diagnostics reread the cell");
    ConstructorFixture failed;failed.put(0x42500658u,0);failed.on_format=[]{throw Failure{};};failed.on_failure=[&](Abi& abi){caught<fc::UnsupportedCandidateNativeAbiPath>([&]{(void)abi.reg(Reg::Ebp).read();});};
    caught<Failure>([&]{failed.run_constructor();});
    check(failed.get(Case::out+8u)==bits(3)&&failed.get(Case::out+12u)==0&&failed.get(NativeCase::S-20u)==0x41B65E4Eu,"actual formatter throw retains output/argument/CALL prefix and poisons uncertain ABI");
}

void PEB_operand_engine_and_aliases(){
    ConstructorFixture lazy;lazy.missing_peb=true;lazy.operands.clear();lazy.run_constructor();check(lazy.peb_reads==0&&lazy.native_engine_calls==0,"nonlocal ordinary branch leaves wrapper PEB/interface/engine bindings lazy");
    ConstructorFixture bad;bad.local();bad.put(Case::peb+0xA8u,0x21u);
    caught<fc::UnsupportedCandidateEntryStatePath>([&]{bad.run_constructor();});
    check(bad.get(NativeCase::S)==0x20u&&bad.get(NativeCase::S+0xA8u)==0xFFFFFFFFu&&bad.native_engine_calls==0&&bad.get(Case::out+0x20u)==bits(9),"bad actual PEB sum fails after literal source fold/frame writes before interface/engine");
    ConstructorFixture missing;missing.local();missing.operands.erase(0x41B664BCu);
    caught<fc::UnsupportedCandidateEntryStatePath>([&]{missing.run_constructor();});check(missing.get(NativeCase::S)==0x20u&&missing.native_engine_calls==0,"missing surviving operand fails at MOV without captured engine address fallback");
    ConstructorFixture word;word.local();word.missing_read=Case::peb+0xBCu;caught<std::runtime_error>([&]{word.run_constructor();});
    check(word.peb_reads==1&&word.native_engine_calls==0&&word.get(Case::out+0x20u)==bits(9),"missing PEB DWORD fails at its actual read with output prefix retained");
    for(std::uint8_t al:{std::uint8_t(0),std::uint8_t(1),std::uint8_t(0x80)}){
        ConstructorFixture c;c.local();c.engine_result=al;c.missing_gp=std::pair{0x41B664E4u,Reg::Eax};c.run_constructor();
        check(c.get(Case::out+0x24u)==bits(al?10.0f:13.0f)&&c.engine_calls==0,"actual AL-only return selects orientation without whole returned EAX acquisition");
        check(std::none_of(c.gp_reads.begin(),c.gp_reads.end(),[](auto q){return q.first==0x41B664E4u&&(q.second==Reg::Eax||q.second==Reg::Ecx||q.second==Reg::Edx);}),"engine EAX upper and overwritten returned ECX/EDX are never queried");
    }
    ConstructorFixture target;target.local();target.expected_table=NativeCase::S-0x178u;target.put(Case::engine,target.expected_table);target.put(NativeCase::S-4u,target.expected_target);
    target.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==0x41B664E4u){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(0xBAD0BAD0u);entry.native().storage.write_bytes(NativeCase::S-4u,bytes);}};
    target.run_constructor();check(target.engine_entries[0][2]==target.expected_target&&target.get(NativeCase::S-4u)==0xBAD0BAD0u,"engine target capture precedes aliased six-byte CALL word and opaque return permits changed primitive RET cell");
    ConstructorFixture absent;absent.local();absent.throw_engine=true;absent.on_failure=[&](Abi& abi){caught<fc::UnsupportedCandidateNativeAbiPath>([&]{(void)abi.exception_chain_head();});};
    caught<Failure>([&]{absent.run_constructor();});check(absent.get(Case::out+0x20u)==bits(9)&&absent.get(Case::out+0x24u)==0,"actual engine failure preserves scalar prefix and no invented orientation/cleanup");
}

void current_GP_stack_failure_and_return_cells(){
    ConstructorFixture redirected;redirected.local();redirected.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x41B664E4u){phase.gp[0]=Case::other;phase.gp[2]=Case::other;}};
    redirected.run_constructor();check(redirected.get(Case::out+0x20u)==bits(9)&&redirected.get(Case::out+0x24u)==0&&redirected.get(Case::other+0x24u)==bits(100)&&redirected.last_eax==Case::other,
        "actual post-engine EBX output and EDI actor redirect only subsequent orientation and final EAX");
    ConstructorFixture no_esp;no_esp.local();no_esp.missing_gp=std::pair{0x41B664E4u,Reg::Esp};no_esp.run_constructor();
    check(no_esp.get(Case::out+0x24u)==bits(10),"direct engine orientation path overwrites ESP from actual BP without demanding returned ESP");
    ConstructorFixture missing;missing.local();missing.engine_result=0;missing.put(0x424FDD7Cu,0);missing.missing_gp=std::pair{0x41B664E4u,Reg::Esp};
    caught<fc::UnsupportedCandidateNativeAbiPath>([&]{missing.run_constructor();});
    check(missing.native_engine_calls==1&&missing.format_calls.empty()&&missing.get(Case::out+0x24u)==0,"later alternative diagnostic consumes missing engine ESP only at first source PUSH after packed preparation");
    ConstructorFixture shifted;shifted.local();shifted.engine_result=0;shifted.put(0x424FDD7Cu,0);
    shifted.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==0x41B66771u){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(0x160u);entry.native().storage.write_bytes(0x424FDD7Cu,bytes);}};
    shifted.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x41B664E4u)phase.gp[4]=NativeCase::S+0x100u;};
    shifted.run_constructor();check(shifted.format_calls.size()==1&&shifted.get(NativeCase::S+0xECu)==0x41B66776u&&shifted.get(Case::out+0x24u)==bits(13)&&shifted.last_esp==ConstructorFixture::caller_sp,
        "actual engine ESP redirects formatter PUSH/CALL cells while current BP still owns constructor exit");
    ConstructorFixture alias;bool saw=false;const U output=ConstructorFixture::ctor_BP-0x28u;
    alias.on_failure=[&](Abi& abi){saw=true;check(abi.reg(Reg::Ebx).read()==bits(10)&&abi.reg(Reg::Ebp).read()==bits(11)&&abi.reg(Reg::Eax).read()==output&&abi.exception_chain_head()==bits(3),
        "output/frame/saved-cell aliases change POPs and saved FS0 while source EAX precedes POPBX");};
    caught<fc::UnsupportedCandidateNativeAbiPath>([&]{alias.run_constructor(Case::actor,bits(1),1,output);});check(saw&&alias.get(ConstructorFixture::ctor_BP+4u)==bits(12),"wrong closed RET fails after completed orientation/FS0/POPs");
    ConstructorFixture bounds;bounds.local();bounds.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x41B664E4u)phase.gp[3]=0x800000u;};
    caught<fc::UnsupportedCandidateNativeAbiPath>([&]{bounds.run_constructor();});check(bounds.get(Case::out+0x2Cu)==bits(12),"redirected BP outside actual stack envelope fails at POP after completed orientation writes");
    ConstructorFixture short_ret;short_ret.local();short_ret.short_stack=ConstructorFixture::ctor_BP+4u;
    caught<fc::UnsupportedCandidateNativeAbiPath>([&]{short_ret.run_constructor();});check(short_ret.get(Case::out+0x2Cu)==bits(12),"short actual closed RET bytes fail after source prefix rather than using entry seed");
}

void exact_directional_reads_TLS_and_PEB_aliases(){
    for(bool short_value:{false,true}){
        for(U extent:{1u,4u,16u}){
            ConstructorFixture c;U token{};
            if(extent==1)token=Case::actor+0x100u;
            else if(extent==4)token=Case::actor+0x150u;
            else{token=NativeCase::S+0x60u;c.put(0x42500658u,0);}
            if(short_value)c.short_extent=std::pair{token,extent};else c.missing_extent=std::pair{token,extent};
            caught<std::runtime_error>([&]{c.run_constructor();});
            check(c.all_reads.back()==std::pair{token,extent}&&c.actual_sites.empty(),"missing/short1/4/16-byte directional input fails at exact source extent before any unneeded primitive");
            if(extent==1)check(c.getb(Case::out)==0&&c.get(Case::out+4u)==0,"flag byte failure follows source initialization before flag/time fields");
            if(extent==4)check(c.get(Case::out+0x20u)==bits(9)&&c.get(Case::out+0x24u)==0,"orientation DWORD failure preserves earlier scalar prefix");
            if(extent==16)check(c.get(Case::out+8u)==bits(3)&&c.get(Case::out+12u)==0&&c.get(NativeCase::S+0x70u)==NativeCase::S,
                "diagnostic packed16-byte failure retains preceding key/pointer frame stores without formatter fallback");
        }
    }
    constexpr std::array<U,7> sites{0x41B65B29u,0x41B65B72u,0x41B65E65u,0x41B6613Bu,0x41B663FAu,0x41B6642Eu,0x41B664F0u};
    for(U site:sites){
        ConstructorFixture c;if(site==0x41B6642Eu)c.local(true);if(site==0x41B664F0u)c.local();c.fail_tls=site;
        caught<Failure>([&]{c.run_constructor();});check(c.tls_sites.back()==site&&c.epochs==0,"each actual FS2C load has its own lazy failing source-data boundary");
        if(site==0x41B664F0u)check(c.native_engine_calls==1&&c.get(Case::out+0x24u)==0,"last TLS failure follows actual engine return before AL branch/orientation stores");
    }
    ConstructorFixture arrays;arrays.map(0x8320000u,0x100);arrays.map(0x8330000u,0x100);
    arrays.put(0x832001Cu,0x8330000u);arrays.put(0x8330008u,1);arrays.put(0x4250070Cu,1);arrays.tls_bindings[0x41B65E65u]=0x8320000u;
    arrays.run_constructor();check(arrays.get(Case::out+16u)==bits(5)&&arrays.get(Case::out+0x24u)==bits(10),"per-load actual TLS-array pointer changes one epoch comparison and later loads remain separate");
    ConstructorFixture wrapped;wrapped.local();wrapped.put(Case::peb+0xA8u,0xFFFFFFFFu);wrapped.put(Case::peb+0xA4u,0x21u);wrapped.run_constructor();
    check(wrapped.native_engine_calls==1&&wrapped.get(Case::out+0x24u)==bits(10),"fake-PEB five-DWORD sum wraps in native32-bit GP arithmetic");
    ConstructorFixture frame;frame.local();frame.supplied_peb=NativeCase::S-0xA8u;
    frame.put(NativeCase::S,0x20);frame.put(NativeCase::S-4u,0);frame.put(NativeCase::S+0x10u,0);frame.put(NativeCase::S+0x14u,0);frame.put(NativeCase::S-0x44u,0);
    frame.run_constructor();check(frame.native_engine_calls==1&&frame.get(NativeCase::S)==Case::engine&&frame.get(NativeCase::S-4u)==0x41B664EAu,
        "PEB/frame aliases read actual sum before later folded/interface/CALL stores change those same cells");
    ConstructorFixture receiver;receiver.local();receiver.operands[0x41B664BCu]=NativeCase::S;receiver.expected_table=NativeCase::S;
    receiver.put(NativeCase::S+0x174u,receiver.expected_target);receiver.run_constructor();
    check(receiver.engine_entries.front()==std::array<U,3>{NativeCase::S,NativeCase::S,receiver.expected_target},
        "source frame token store precedes aliased receiver-vtable load, rather than retaining pre-store table20");
}

void valid_frame_redirects_and_each_lazy_GP_failure(){
    ConstructorFixture valid;valid.local();const U frame=NativeCase::S+0x400u,bp=NativeCase::S+0x700u;
    valid.put(frame+0xA0u,0xFA123456u);valid.put(bp-12u,0x11111111u);valid.put(bp-8u,0x22222222u);valid.put(bp-4u,0x33333333u);
    valid.put(bp,0x44444444u);valid.put(bp+4u,0x413F3EF7u);
    valid.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x41B664E4u){phase.gp[1]=frame;phase.gp[3]=bp;phase.gp[4]=NativeCase::S+0x800u;}};
    valid.on_exit=[&](Abi& abi){check(abi.reg(Reg::Esi).read()==0x11111111u&&abi.reg(Reg::Edi).read()==0x22222222u&&
        abi.reg(Reg::Ebx).read()==0x33333333u&&abi.reg(Reg::Ebp).read()==0x44444444u,"valid redirected constructor BP consumes actual changed saved words");};
    valid.run_constructor();check(valid.last_esp==bp+20u&&valid.last_fs==0xFA123456u&&valid.last_eax==Case::out,"actual returned ESI frame/BP exit operate independently of returned ESP and entry frame");
    for(Reg reg:{Reg::Edi,Reg::Ebx,Reg::Esi,Reg::Ebp}){
        ConstructorFixture c;c.local();c.missing_gp=std::pair{0x41B664E4u,reg};
        c.on_failure=[&](Abi& abi){if(reg==Reg::Ebp)check(abi.exception_chain_head()==NativeCase::entry_fs,"missing exit BP is consumed only after actual saved FS0 restoration");};
        caught<fc::UnsupportedCandidateNativeAbiPath>([&]{c.run_constructor();});
        check(c.gp_reads.back()==*c.missing_gp&&c.native_engine_calls==1,"each required returned engine GP is acquired lazily from exact actual call phase");
        check(c.get(Case::out+0x2Cu)==((reg==Reg::Esi||reg==Reg::Ebp)?bits(12):0u),"lazy GP failure retains the exact before/after orientation store prefix");
    }
    ConstructorFixture unaligned;unaligned.local();unaligned.engine_result=0;unaligned.put(0x424FDD7Cu,0);
    unaligned.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x41B664E4u)phase.gp[1]=NativeCase::S+2u;};
    caught<fc::UnsupportedCandidateEntryStatePath>([&]{unaligned.run_constructor();});
    check(unaligned.native_engine_calls==1&&unaligned.format_calls.empty()&&unaligned.get(Case::out+0x24u)==0,"changed unaligned ESI fails at actual MOVAPS packed diagnostic input, before another CALL");
    ConstructorFixture stack;stack.put(0x42500658u,0);
    stack.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==0x41B65E49u){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(0x110u);entry.native().storage.write_bytes(0x42500658u,bytes);}};
    stack.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x41B65E49u)phase.gp[4]=NativeCase::S+0x100u;};
    stack.run_constructor();check(stack.last_esp==ConstructorFixture::caller_sp&&stack.get(Case::out+12u)==bits(4),"formatter actual returned ESP drives ADD16 while ESI remains distinct frame origin and BP owns RET0C");
}
}
int main(){try{
    analytic_fields_raw_bits_and_entry();output_argument_cache_aliases_and_directional_prefixes();all_epoch_and_tls_occurrences();
    diagnostics_and_actual_returned_GP();PEB_operand_engine_and_aliases();current_GP_stack_failure_and_return_cells();
    exact_directional_reads_TLS_and_PEB_aliases();valid_frame_redirects_and_each_lazy_GP_failure();
    std::cout<<"candidate entry constructor native: "<<checks<<" checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"candidate entry constructor native after "<<checks<<": "<<e.what()<<'\n';return 1;}
catch(...){std::cerr<<"candidate entry constructor native after "<<checks<<": unexpected actual failure\n";return 1;}}
