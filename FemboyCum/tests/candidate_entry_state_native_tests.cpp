#include "candidate_entry_state_native_fixture.hpp"
#include "candidate_entry_state_native_constant_seeds.hpp"

namespace fc_native_state_tests {
void adjustment(const fc::CandidateNativeCallBoundary&,std::uint32_t,fc::CandidateNativeAbiState&,fc::CandidateEntryCollectionEffects&);
void basis(const fc::CandidateNativeCallBoundary&,std::uint32_t,fc::CandidateNativeAbiState&,fc::CandidateEntryCollectionEffects&,std::array<std::uint32_t,32>&);
void tiny(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,std::array<std::uint32_t,32>&,bool);
}

namespace {
using Abi=fc::CandidateNativeAbiState;using Reg=fc::CandidateNativeRegister;
using Word=fc::CandidateNativeDeferredWord;using Entry=fc::CandidateNativePrimitiveEntry;
using Boundary=fc::CandidateNativeCallBoundary;
struct NativeCase :Case,fc::CandidateNativeAbiInputs,fc::CandidateNativeLeafEffects,fc::CandidateEntryStateNativeData {
    static constexpr U stack_begin=0x9000000u,stack_size=0x20000u,S=0x9001000u,P=S+0x158u;
    static constexpr U saved_bx=0xB0B0B0B0u,saved_si=0x51515151u,saved_di=0xD1D1D1D1u,saved_bp=0xB5B5B5B5u,entry_fs=0xF0001234u;
    struct Snapshot {
        Boundary call;std::array<Word,8> gp;std::vector<std::uint8_t> stack;U fs;
        Snapshot(Abi& abi,Boundary c,U pop,std::vector<std::uint8_t> bytes)
            :call(c),gp{abi.reg(Reg::Ebx),abi.reg(Reg::Esi),abi.reg(Reg::Edi),abi.reg(Reg::Ebp),
                abi.reg(Reg::Esp),abi.reg(Reg::Eax),abi.reg(Reg::Ecx),abi.reg(Reg::Edx)},stack(std::move(bytes)),fs(0xF5000000u+U(c.phase.ordinal)){
            gp[4]=c.pre_call_esp+pop;
        }
    };
    Abi* active{};std::map<std::uint64_t,std::unique_ptr<Snapshot>> phases;
    std::vector<U> actual_sites,tls_sites;std::vector<std::pair<U,Reg>> gp_reads;std::vector<std::string> format_text;
    std::vector<std::array<U,3>> stack_reads;std::vector<std::pair<U,U>> live_reads;
    std::function<void(const Entry&)> before_actual;
    std::function<void(Snapshot&)> after_phase;
    std::function<void(Abi&)> on_exit,on_failure;
    std::function<void(U)> before_frame;
    std::optional<U> missing_stack,short_stack,missing_read,short_read;
    std::optional<std::pair<U,Reg>> missing_gp;
    bool allow_native_math=true,error_returns{};unsigned legacy_math{},legacy_abi_math{},error_calls{};
    U last_eax{},last_esp{},last_fs{};
    NativeCase(){seed_native_constants(*this);map(0x8300000u,0x100);map(0x8310000u,0x100);put(0x8300000u+28u,0x8310000u);put(0x8310008u,0);}
    std::span<const std::uint8_t> read_bytes(U token,U count)override{
        live_reads.emplace_back(token,count);
        if(missing_read&&std::uint64_t(token)<=*missing_read&&*missing_read<std::uint64_t(token)+count)
            throw fc::UnsupportedCandidateEntryStatePath("native fixture missing directional bytes");
        const auto bytes=Case::bind_bytes(token,count);
        return short_read&&token==*short_read?bytes.first(count-1u):bytes;
    }
    void write_bytes(U token,std::span<const std::uint8_t> captured)override{
        const auto target=Case::bind_bytes(token,U(captured.size()));std::memmove(target.data(),captured.data(),captured.size());
    }
    Frame frame_for_call(U callee,U site,U parent)override{
        frame_calls.push_back({callee,site,parent});if(before_frame)before_frame(callee);
        return{active->reg(Reg::Esp).read(),callee==0x41574070u?0u:active->reg(Reg::Ebp).read()};
    }
    U tls_array_word_for_fs2c_load(U site)override{tls_sites.push_back(site);return 0x8300000u;}
    U exception_chain_head_at_entry()override{return entry_fs;}
    U exception_chain_head_after_call(fc::CandidateNativeCallPhase phase)override{return phases.at(phase.ordinal)->fs;}
    U register_after_call(fc::CandidateNativeCallPhase phase,Reg reg)override{
        auto& snap=*phases.at(phase.ordinal);gp_reads.emplace_back(snap.call.instruction,reg);
        if(missing_gp==std::pair{snap.call.instruction,reg})throw fc::UnsupportedCandidateNativeAbiPath("missing actual returned GP");
        return snap.gp[static_cast<unsigned>(reg)].read();
    }
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase phase,U token,U count)override{
        auto& snap=*phases.at(phase.ordinal);stack_reads.push_back({snap.call.instruction,token,count});
        if(token<stack_begin||std::uint64_t(token)+count>std::uint64_t(stack_begin)+stack_size)
            throw fc::UnsupportedCandidateNativeAbiPath("captured stack outside fixture");
        if(missing_stack&&std::uint64_t(token)<=*missing_stack&&*missing_stack<std::uint64_t(token)+count)
            throw fc::UnsupportedCandidateNativeAbiPath("missing actual phase stack bytes");
        return std::span(snap.stack).subspan(token-stack_begin,count-(short_stack&&token==*short_stack?1u:0u));
    }
    U word(const Entry& entry,U token){const auto bytes=entry.stack_bytes(token,4);U value;std::memcpy(&value,bytes.data(),4);return value;}
    U arg(const Entry& entry,U index_value){return word(entry,entry.reg(Reg::Esp).read()+4u+index_value*4u);}
    void start(const Entry& entry){
        actual_sites.push_back(entry.native().call.instruction);
        check(word(entry,entry.reg(Reg::Esp).read())==entry.native().call.return_eip,"source CALL return word precedes actual primitive");
        check(&entry.native().storage==&active->storage(),"actual primitive uses checked shared aliases");
        if(before_actual)before_actual(entry);
    }
    void finish(const Entry& entry,U pop=0,std::optional<U> eax={}){
        const auto call=entry.native().call;
        auto snap=std::make_unique<Snapshot>(*active,call,pop,regions.at(stack_begin));
        if(eax)snap->gp[5]=*eax;
        if(after_phase)after_phase(*snap);
        phases.emplace(call.phase.ordinal,std::move(snap));
    }
    U integer_virtual34_from_target(const Entry& entry,U table_value,U target)override{
        start(entry);check(table_value==table&&target==get(table+0x34u),"captured actual convar table and target");
        check(entry.reg(Reg::Ecx).read()==engine,"actual convar incoming ECX");finish(entry,0,convar_result);return convar_result;
    }
    U actor_index_virtual28_from_target_with_native_entry(const Entry& entry,U table_value,U target)override{
        start(entry);virtuals.push_back({entry.reg(Reg::Ecx).read(),table_value,target});++index_calls;
        check(table_value==0x820000u&&target==0xABCDEF12u,"captured actual actor vtable and target");
        if(on_index)on_index();finish(entry,0,index);return index;
    }
    void format_41bc0660_with_native_entry(const Entry& entry)override{
        start(entry);format_calls.push_back({arg(entry,0),arg(entry,1),arg(entry,2),arg(entry,3)});
        const auto format=entry.native().storage.read_bytes(format_calls.back()[0],16);
        format_text.emplace_back(reinterpret_cast<const char*>(format.data()));
        if(on_format)on_format();finish(entry);
    }
    U native_math(const Entry& entry,bool cosine){
        if(!allow_native_math)return cosine?fc::CandidateEntryStateEffects::cos_42030390_binary32_with_native_entry(entry):
            fc::CandidateEntryStateEffects::sin_420338d0_binary32_with_native_entry(entry);
        start(entry);const auto bytes=entry.stack_bytes(entry.reg(Reg::Esp).read()+4u,8);double angle;
        std::memcpy(&angle,bytes.data(),8);trig_calls.emplace_back(cosine?'c':'s',angle);
        if(on_trig)on_trig();finish(entry,0,0xEA000000u+U(entry.native().call.phase.ordinal));
        return bits(static_cast<float>(cosine?std::cos(angle):std::sin(angle)));
    }
    U sin_420338d0_binary32_with_native_entry(const Entry& entry)override{return native_math(entry,false);}
    U cos_42030390_binary32_with_native_entry(const Entry& entry)override{return native_math(entry,true);}
    U sin_420338d0_binary32(double)override{++legacy_math;throw Failure{};}
    U cos_42030390_binary32(double)override{++legacy_math;throw Failure{};}
    U sin_420338d0_binary32_with_abi(double,const fc::CandidateNativePrimitiveCallContext&)override{++legacy_abi_math;throw Failure{};}
    U cos_42030390_binary32_with_abi(double,const fc::CandidateNativePrimitiveCallContext&)override{++legacy_abi_math;throw Failure{};}
    void index_error_41da8d0d_with_native_entry(const Entry& entry)override{
        start(entry);++error_calls;check(arg(entry,0)==0x42178811u,"complete failure3 pushes exact message token");
        if(!error_returns)throw Failure{};finish(entry);
    }
    U run(U call_site=0x41478D08u,U initial_sp=P+12u,U matrix_token=matrices,U mask=0x7FF00u,U state_token=state){
        Abi abi(*this,{stack_begin,std::uint64_t(stack_begin)+stack_size,"authored complete State/client CPU stack"},*this,0x53544154u);active=&abi;
        abi.define_register(Reg::Ebx,saved_bx);abi.define_register(Reg::Esi,saved_si);abi.define_register(Reg::Edi,saved_di);
        abi.define_register(Reg::Ebp,saved_bp);abi.define_register(Reg::Ecx,actor);abi.define_register(Reg::Esp,initial_sp);
        abi.push_word(state_token);abi.push_word(mask);abi.push_word(matrix_token);const auto call=abi.begin_call(call_site,5);
        try{fc::process_candidate_entry_matrices_with_abi_ordinary(call,0xCC000000u,abi,*this,*this,*this,*this);}
        catch(...){if(on_failure)on_failure(abi);active=nullptr;throw;}
        last_eax=abi.reg(Reg::Eax).read();last_esp=abi.reg(Reg::Esp).read();last_fs=abi.exception_chain_head();
        if(on_exit)on_exit(abi);active=nullptr;return last_eax;
    }
};

void baseline_and_matrix_domains(){
    for(U site:{0x41478D08u,0x41478E04u}){
        NativeCase c;c.process_inputs();c.on_exit=[&](Abi& abi){
            check(abi.reg(Reg::Ebx).read()==NativeCase::saved_bx&&abi.reg(Reg::Esi).read()==NativeCase::saved_si&&
                abi.reg(Reg::Edi).read()==NativeCase::saved_di&&abi.reg(Reg::Ebp).read()==NativeCase::saved_bp,"actual State POPs consume original saved cells");
        };
        check(c.run(site)==1&&c.last_esp==NativeCase::P+12u&&c.last_fs==NativeCase::entry_fs,"State source EAX/RET0C/virtual FS0");
        for(U i=0;i<3;++i)check(c.get(Case::matrices+i*48u+0x2Cu)==bits(float(10+i*10)-14),"independent analytic14-unit correction");
        check(c.trig_calls.size()==6&&c.index_calls==1&&c.tls_sites==std::vector<U>{0x41B6D1D4u}&&c.epochs==0,
            "complete native State consumes only actual per-load TLS and entry-aware primitives");
        check(c.legacy_math==0&&c.legacy_abi_math==0&&c.engine_calls==0,"native graph has no legacy CRT or constructor-only engine route");
        check(c.get(NativeCase::S+0x128u)==NativeCase::S+0x150u&&c.get(NativeCase::S+0x12Cu)==NativeCase::S&&
            c.get(NativeCase::S+0x134u)==0x41B74930u&&c.get(NativeCase::S+0x130u)==NativeCase::entry_fs,"literal aligned State source frame data");
    }
    for(U count:{0u,0xFFFFFFFFu,0x80000000u,1u,3u,64u,129u,256u}){
        NativeCase native;Case ordinary;native.process_inputs(count);ordinary.process_inputs(count);
        const U result=native.run();check(result==ordinary.process(),"native signed count domain retains raw ordinary result");
        check(native.snapshot(Case::matrices,0x3000)==ordinary.snapshot(Case::matrices,0x3000),"native raw matrices match separately retained ordinary graph");
    }
    NativeCase masked;masked.process_inputs();masked.put(Case::masks+4u,0);const auto before=masked.snapshot(Case::matrices+48u,48);
    masked.run();check(masked.snapshot(Case::matrices+48u,48)==before,"native masked record has no numeric store");
    NativeCase high;high.process_inputs(129);high.putb(Case::state,1);high.put(Case::masks+128u*4u,0);
    check((high.run()&255u)==1&&high.error_calls==0,"native index128 masked bypass does not invoke terminal");
    NativeCase interpolation;Case ordinary;interpolation.process_inputs();ordinary.process_inputs();
    for(Case* c:{static_cast<Case*>(&interpolation),&ordinary}){c->putb(Case::state,1);c->put(0x424B34D4u,1);c->put(0x424B34D8u,2);c->put(0x424B34E0u,7);}
    interpolation.run();ordinary.process();check(interpolation.snapshot(Case::matrices,144)==ordinary.snapshot(Case::matrices,144),"native flagged interpolation retains binary32 source operation order");
}

void setup_client(Case& c,bool second=false){
    c.process_inputs();c.matrix(0,0,0,0);c.matrix(1,1,1,0);c.matrix(2,2,0,0);
    c.put(Case::state+0x20,bits(3));c.putb(Case::state,1);c.put(0x424B34D4u,second?3u:2u);c.put(0x424B34D8u,second?2u:3u);
    c.put(Case::model+0x11C,1);c.put(Case::model+0x120,0x200);c.put(Case::model+0x20C,0x40);
    c.put(Case::model+0x240,0);c.put(Case::model+0x25C,1);c.put(Case::model+0x278,2);
}
void real_client_bodies_and_alignment(){
    for(bool second:{false,true})for(U low:{0u,4u,8u,12u}){
        NativeCase native;Case ordinary;setup_client(native,second);setup_client(ordinary,second);
        const U sp=NativeCase::P+12u+low;
        check(native.run(0x41478D08u,sp)==ordinary.process(),"real complete native client tail retains raw EAX upper bits");
        check(native.snapshot(Case::matrices,144)==ordinary.snapshot(Case::matrices,144),"native solver/basis/sqrt/abs graph matches retained finite ordinary fixture");
        check(std::count_if(native.frame_calls.begin(),native.frame_calls.end(),[](auto f){return f[0]==0x107E7560u;})==1&&
            std::count_if(native.frame_calls.begin(),native.frame_calls.end(),[](auto f){return f[0]==0x107E7780u;})==1,"actual adjustment and solver prefixes bind after source writes");
        const auto basis=std::find_if(native.frame_calls.begin(),native.frame_calls.end(),[](auto f){return f[0]==0x107E73A0u;});
        check(basis!=native.frame_calls.end(),"complete source basis is reached with real nested CALL and RET8");
        check(native.last_esp==sp,"State parent stack survives every aligned native child prefix");
    }
}

void suppression_tls_diagnostics_and_targets(){
    NativeCase early;early.put(0x42508430u,Case::engine);early.put(Case::table+0x34u,0xAABBCCDDu);early.convar_result=0xFF000000u;
    early.missing_gp=std::pair{0x41B8AD9Cu,Reg::Edx};check(early.run()==0&&early.tls_sites.empty()&&early.trig_calls.empty(),"suppression full nonzero EAX exits before unused bindings");
    check(std::none_of(early.gp_reads.begin(),early.gp_reads.end(),[](auto q){return q.second==Reg::Edx;}),"unused incoming/returned EDX stays unbound on early exit");
    NativeCase null;null.put(0x424F4AE8u,0x180);null.put(Case::actor+0x180,0);check(null.run()==0&&null.actual_sites.empty(),"null metadata early source exit needs no actual primitive");
    NativeCase cold;cold.put(0x424B03A8u,1);caught<fc::UnsupportedCandidateEntryStatePath>([&]{cold.run();});
    check(cold.tls_sites.size()==1&&cold.actual_sites.empty()&&cold.get(NativeCase::S+0x138u)==0xFFFFFFFFu,"cold TLS failure retains source prefix and pointer MOVs");
    NativeCase diagnostic;diagnostic.process_inputs();diagnostic.put(0x424F4AE8u,0);
    diagnostic.on_format=[&]{diagnostic.put(0x424F4AE8u,0x180);};diagnostic.run();
    check(diagnostic.format_calls.size()==1&&diagnostic.actual_sites.front()==0x41B6D50Au,"native full diagnostic sequence reaches actual formatter");
    check(diagnostic.format_text.front()=="%s %s %s is 0\n","source diagnostic literal decode and PUSH argument order");
    NativeCase captured;captured.process_inputs();captured.before_actual=[&](const Entry& entry){
        if(entry.native().call.instruction==0x41B6D541u){const auto word=std::bit_cast<std::array<std::uint8_t,4>>(0xDEADBEEFu);entry.native().storage.write_bytes(0x820028u,word);}
    };captured.run();check(captured.virtuals.back()[2]==0xABCDEF12u&&captured.get(0x820028u)==0xDEADBEEFu,"actor target stays captured across later aliased primitive write");
}

void precise_failures_and_source_terminals(){
    NativeCase index;index.process_inputs();index.index=65;const auto before=index.snapshot(Case::matrices,144);
    caught<fc::UnsupportedCandidateEntryStatePath>([&]{index.run();});check(index.snapshot(Case::matrices,144)==before&&index.trig_calls.empty(),"actor65 selected boundary precedes all correction stores");
    NativeCase count;count.process_inputs(257);caught<fc::UnsupportedCandidateEntryStatePath>([&]{count.run();});check(count.trig_calls.size()==6,"count257 boundary retains angle prefix");
    NativeCase terminal;terminal.process_inputs(129);terminal.putb(Case::state,1);
    terminal.on_failure=[&](Abi& abi){caught<fc::UnsupportedCandidateNativeAbiPath>([&]{(void)abi.reg(Reg::Esp).read();});};
    caught<Failure>([&]{terminal.run();});check(terminal.error_calls==1&&terminal.get(Case::matrices+127u*48u+0x2Cu)==bits(1266)&&
        terminal.get(Case::matrices+128u*48u+0x2Cu)==bits(1290),"complete index failure3 runs after128 actual earlier stores");
    NativeCase returned;returned.process_inputs(129);returned.putb(Case::state,1);returned.error_returns=true;
    caught<fc::UnsupportedCandidateEntryStatePath>([&]{returned.run();});check(returned.error_calls==1&&returned.phases.size()==8,"normally returning actual error completes phase then reaches source INT3");
    NativeCase missing;missing.process_inputs();missing.allow_native_math=false;
    caught<std::runtime_error>([&]{missing.run();});check(missing.legacy_math==0&&missing.legacy_abi_math==0&&missing.actual_sites==std::vector<U>{0x41B6D541u},"missing new CRT binding fails explicitly without legacy fallback");
    NativeCase thrower;thrower.process_inputs();thrower.on_trig=[&]{if(thrower.trig_calls.size()==3)throw Failure{};};
    const auto original=thrower.snapshot(Case::matrices,144);thrower.on_failure=[&](Abi& abi){caught<fc::UnsupportedCandidateNativeAbiPath>([&]{(void)abi.exception_chain_head();});};
    caught<Failure>([&]{thrower.run();});check(thrower.trig_calls.size()==3&&thrower.snapshot(Case::matrices,144)==original,"opaque third-CRT throw keeps prefix and poisons state without cleanup");
    NativeCase signature;setup_client(signature);signature.operands.erase(0x41B6DBE5u);
    caught<fc::UnsupportedCandidateEntryStatePath>([&]{signature.run();});check(signature.get(Case::matrices+0x2Cu)==bits(-1)&&
        std::none_of(signature.frame_calls.begin(),signature.frame_calls.end(),[](auto f){return f[0]==0x107E7560u;}),"missing actual signature token retains earlier corrections and no helper fallback");
}

void actual_returned_registers_and_stack_aliases(){
    NativeCase redirected;redirected.process_inputs();redirected.put(0x42508430u,Case::engine);redirected.put(Case::table+0x34u,0xAABBCCDDu);
    redirected.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x41B8AD9Cu){
        phase.gp[0]=Case::other;redirected.put(Case::other+0x180u,0);
    }};
    check(redirected.run()==0&&redirected.index_calls==0,"metadata lookup uses actual changed post-suppression EBX");
    NativeCase exit;exit.put(0x42508430u,Case::engine);exit.put(Case::table+0x34u,0xAABBCCDDu);exit.convar_result=1;
    const U frame=NativeCase::S+0x400u,bp=NativeCase::S+0x700u;
    exit.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==0x41B8AD9Cu){
        const auto put=[&](U a,U x){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(x);entry.native().storage.write_bytes(a,bytes);};
        put(frame+0x130u,0xFA123456u);put(bp-12u,0x11111111u);put(bp-8u,0x22222222u);put(bp-4u,0x33333333u);
        put(bp,0x44444444u);put(bp+4u,0x41478D0Du);put(NativeCase::S+0x800u,0x41B6D1C1u);
    }};
    exit.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x41B8AD9Cu){phase.gp[1]=frame;phase.gp[3]=bp;phase.gp[4]=NativeCase::S+0x800u;}};
    exit.on_exit=[&](Abi& abi){check(abi.reg(Reg::Esi).read()==0x11111111u&&abi.reg(Reg::Edi).read()==0x22222222u&&abi.reg(Reg::Ebx).read()==0x33333333u&&
        abi.reg(Reg::Ebp).read()==0x44444444u,"dynamic EBP-directed POPs use actual aliased cells");};
    check(exit.run()==0&&exit.last_fs==0xFA123456u&&exit.last_esp==bp+20u,"dynamic frame and formal BP are independent of actual returned ESP");
    NativeCase wrong;wrong.put(0x42508430u,Case::engine);wrong.put(Case::table+0x34u,0xAABBCCDDu);wrong.convar_result=1;
    wrong.before_actual=[&](const Entry& entry){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(0xBAD0BAD0u);entry.native().storage.write_bytes(NativeCase::S+0x154u,bytes);};
    bool saw=false;wrong.on_failure=[&](Abi& abi){saw=true;check(abi.reg(Reg::Esi).read()==NativeCase::saved_si&&abi.exception_chain_head()==NativeCase::entry_fs,"closed RET mismatch occurs after FS0 restore and completed POPs");};
    caught<fc::UnsupportedCandidateNativeAbiPath>([&]{wrong.run();});check(saw,"wrong closed RET failure exposes retained source prefix");
    NativeCase delayed;delayed.process_inputs();delayed.missing_gp=std::pair{0x41B6D541u,Reg::Esi};
    caught<fc::UnsupportedCandidateNativeAbiPath>([&]{delayed.run();});check(delayed.trig_calls.empty()&&delayed.gp_reads.back()==*delayed.missing_gp,"missing actual ESI fails only at first post-index frame store");
    NativeCase short_bytes;short_bytes.process_inputs();short_bytes.short_stack=NativeCase::S+0x130u;
    caught<fc::UnsupportedCandidateNativeAbiPath>([&]{short_bytes.run();});check(short_bytes.get(Case::matrices+0x2Cu)==bits(-4),"short final FS0 snapshot fails after completed matrix corrections");
}

template<class F>void run_simple(NativeCase& c,U initial_sp,F body,U bp=NativeCase::saved_bp){
    Abi abi(c,{NativeCase::stack_begin,std::uint64_t(NativeCase::stack_begin)+NativeCase::stack_size,"direct closed-helper fixture stack"},c,0x434C4945u);c.active=&abi;
    abi.define_register(Reg::Ebx,NativeCase::saved_bx);abi.define_register(Reg::Esi,NativeCase::saved_si);abi.define_register(Reg::Edi,NativeCase::saved_di);
    abi.define_register(Reg::Ebp,bp);abi.define_register(Reg::Esp,initial_sp);
    try{body(abi);}catch(...){if(c.on_failure)c.on_failure(abi);c.active=nullptr;throw;}
    c.last_esp=abi.reg(Reg::Esp).read();if(c.on_exit)c.on_exit(abi);c.active=nullptr;
}
U run_adjustment(NativeCase& c,U target=Case::actor+0x200u,U initial_sp=NativeCase::S+0x600u){
    run_simple(c,initial_sp,[&](Abi& abi){
        abi.define_register(Reg::Ecx,0);abi.define_register(Reg::Edx,1);abi.push_word(Case::matrices);abi.push_word(target);abi.push_word(2);
        const auto call=abi.begin_call(0x41B6DC24u,2);fc_native_state_tests::adjustment(call,initial_sp,abi,c);c.last_eax=abi.reg(Reg::Eax).read();
    });
    return c.last_eax;
}
float distance(Case& c,U a,U b){
    double square=0;for(U axis=0;axis<3;++axis){const double difference=double(number(c.get(Case::matrices+a*48u+12u+axis*16u)))-number(c.get(Case::matrices+b*48u+12u+axis*16u));square+=difference*difference;}
    return static_cast<float>(std::sqrt(square));
}
void direct_client_numeric_and_live_aliases(){
    for(U permutation=0;permutation<3;++permutation)for(float scale:{0.25f,1.0f,4.0f})for(float reach:{1.0f,1.5f}){
        NativeCase c;const std::array<float,3> origin{3,-5,7};
        const std::array<std::array<float,3>,3> points{{{0,0,0},{1,1,0},{2,0,0}}};
        for(U index_value=0;index_value<3;++index_value){
            std::array<float,3> p{};for(U n=0;n<3;++n)p[(n+permutation)%3u]=points[index_value][n];
            for(U n=0;n<3;++n)p[n]=p[n]*scale+origin[n];c.matrix(index_value,p[0],p[1],p[2]);
            for(U row=0;row<3;++row)for(U column=0;column<3;++column)c.put(Case::matrices+index_value*48u+row*16u+column*4u,bits(row==(column+permutation)%3u?1.0f:0.0f));
        }
        std::array<float,3> target=origin;target[permutation]+=reach*scale;c.xyz(Case::actor+0x200u,target[0],target[1],target[2]);
        check((run_adjustment(c)&255u)==1,"native translated/scaled/permuted closed-client chain succeeds");
        check(std::abs(distance(c,0,1)-scale*std::sqrt(2.0f))<0.002f*scale&&std::abs(distance(c,1,2)-scale*std::sqrt(2.0f))<0.002f*scale,
            "independent analytic lengths survive complete native solver and basis");
        for(U n=0;n<3;++n){check(std::abs(number(c.get(Case::matrices+96u+12u+n*16u))-target[n])<0.00001f*scale,"native client reaches independently supplied target");
            check(c.get(Case::matrices+12u+n*16u)==bits(origin[n]),"native client retains root translation");}
        check(c.last_esp==NativeCase::S+0x600u-12u&&c.actual_sites.empty(),"plain client RET leaves its actual arguments without opaque math");
    }
    NativeCase alias;alias.matrix(0,0,0,0);alias.matrix(1,1,1,0);alias.matrix(2,2,0,0);
    check((run_adjustment(alias,Case::matrices+12u)&255u)==1,"native target overlaps matrix basis storage");
    check(alias.get(Case::matrices+96u+12u)==bits(0)&&alias.get(Case::matrices+96u+28u)==bits(0)&&alias.get(Case::matrices+96u+44u)==bits(1),"target loads precede overlapping native basis writes");
    NativeCase early;early.matrix(0,0,0,0);early.matrix(1,1,0,0);early.matrix(2,2,0,0);early.xyz(Case::actor+0x200u,1,0,0);
    const auto original=early.snapshot(Case::matrices,144);check((run_adjustment(early)&255u)==0&&early.snapshot(Case::matrices,144)==original,"native binary64 triangle rejection keeps all matrix bytes");
    const U sp=NativeCase::S+0x600u,pre_call=sp-12u,bp=(pre_call-16u)&~15u;
    check(early.get(bp+4u)==0x41B6DC26u&&early.get(pre_call-8u)==NativeCase::saved_bx,"client prefix copies real return word independently of original EBX argument base");
    check(early.get(pre_call)==2&&early.get(pre_call+4u)==Case::actor+0x200u&&early.get(pre_call+8u)==Case::matrices,"no typed argument overlay relocates original EBX argument cells");
    NativeCase copied;copied.matrix(0,0,0,0);copied.matrix(1,1,1,0);copied.matrix(2,2,0,0);copied.xyz(bp+4u,1,0,0);
    (void)run_adjustment(copied,bp+4u);
    check(copied.get(bp+4u)==0x41B6DC26u,"actual prologue return-copy mutates live target input before solver source loads it");
}

void direct_basis_simd_and_stack_cells(){
    for(bool alias:{false,true}){
        NativeCase c;const U output=Case::model,vector0=alias?output+0x20u:Case::actor+0x200u,vector1=Case::actor+0x210u;
        c.xyz(vector0,1,0,0);c.xyz(vector1,0,1,0);std::array<U,32> lanes{};
        for(U n=0;n<32;++n)lanes[n]=0xA0000000u+n;const auto before=lanes;
        run_simple(c,NativeCase::S+0x600u,[&](Abi& abi){abi.define_register(Reg::Ecx,output);abi.push_word(vector1);abi.push_word(vector0);
            const auto call=abi.begin_call(0x107E7B5Du,5);fc_native_state_tests::basis(call,NativeCase::S+0x600u,abi,c,lanes);});
        for(U n=20;n<32;++n)check(lanes[n]==before[n],"basis preserves every caller XMM5/6/7 raw lane");
        const double first=alias?1/std::sqrt(3.0):1;
        check(std::abs(number(c.get(output))-first)<0.000001,"basis output reflects ordered input/output alias normalization");
        if(alias)check(std::abs(number(c.get(output+12u))-first)<0.000001&&std::abs(number(c.get(output+24u))-first)<0.000001,
            "literal MOV stores overwrite later vector input components before those source loads");
        else for(U row=0;row<3;++row)for(U column=0;column<3;++column)check(c.get(output+row*12u+column*4u)==bits(row==column?1.0f:0.0f),"independent orthogonal unit-vector basis");
        check(c.last_esp==NativeCase::S+0x600u,"basis owns actual RET8");
        check(c.get(NativeCase::S+0x600u-20u)==0x107E749Cu,"basis second tiny SQRT source CALL cell remains observable below actual BP");
    }
    NativeCase tiny;std::array<U,32> lanes{};for(U n=0;n<32;++n)lanes[n]=0xBA000000u+n;
    lanes[0]=bits(4);const auto before=lanes;const U sp=NativeCase::S+0x604u;
    run_simple(tiny,sp,[&](Abi& abi){const auto call=abi.begin_call(0x107E7716u,5);fc_native_state_tests::tiny(call,abi,lanes,false);});
    check(lanes[0]==bits(2),"native SQRT helper transforms only actual XMM0 low lane");
    for(U n=1;n<32;++n)check(lanes[n]==before[n],"SQRT retains every other raw SIMD lane");
    check(tiny.get(sp-4u)==0x107E771Bu&&tiny.get(sp-8u)==NativeCase::saved_bp&&tiny.last_esp==sp,"SQRT owns PUSHBP/alignment/MOVSP/POPBP/RET and source CALL cell");
    NativeCase absolute;lanes=before;lanes[0]=0x80000000u;lanes[1]=0xBF800000u;lanes[2]=0xFFC12345u;lanes[3]=0x80000001u;const auto abs_before=lanes;
    run_simple(absolute,sp,[&](Abi& abi){const auto call=abi.begin_call(0x107E7A69u,5);fc_native_state_tests::tiny(call,abi,lanes,true);});
    for(U n=0;n<32;++n)check(lanes[n]==(n<4?abs_before[n]&0x7FFFFFFFu:abs_before[n]),"native abs packed mask and untouched XMM1..7");
    NativeCase overwritten;const U initial=NativeCase::S+0x600u,bp=initial-16u,output=bp-0x24u;
    overwritten.xyz(Case::actor+0x200u,1,0,0);overwritten.xyz(Case::actor+0x210u,0,1,0);
    overwritten.on_failure=[&](Abi& abi){check(abi.reg(Reg::Ebp).read()==bits(1),"basis POPBP consumes saved-cell alias changed by output normalization");};
    caught<fc::UnsupportedCandidateNativeAbiPath>([&]{run_simple(overwritten,initial,[&](Abi& abi){abi.define_register(Reg::Ecx,output);
        abi.push_word(Case::actor+0x210u);abi.push_word(Case::actor+0x200u);const auto call=abi.begin_call(0x107E7B5Du,5);
        fc_native_state_tests::basis(call,initial,abi,overwritten,lanes);});});
    check(overwritten.get(bp)==bits(1)&&overwritten.get(bp+4u)==0&&overwritten.get(bp-4u)==bits(1),"basis final output overwrites actual saved/RET and earlier tiny-CALL cells in literal source order");
}

void run_angle(NativeCase& c){
    run_simple(c,NativeCase::S+0x600u,[&](Abi& abi){
        abi.push_word(Case::out+0x20u);abi.push_word(Case::out+0x10u);abi.push_word(Case::out);abi.push_word(Case::actor+0x200u);
        const auto call=abi.begin_call(0x41B6D662u,5);
        fc::candidate_entry_angle_vectors_with_native_entry_ordinary(call,NativeCase::S+0x600u,abi,c,c);
    });
}
void live_constant_inputs_and_failure_prefixes(){
    for(bool short_value:{false,true}){
        NativeCase state;state.process_inputs();const auto original=state.snapshot(Case::matrices,144);
        if(short_value)state.short_read=0x4205A9FCu;else state.missing_read=0x4205A9FCu;
        caught<std::runtime_error>([&]{state.run();});
        check(state.index_calls==1&&state.trig_calls.empty()&&state.snapshot(Case::matrices,144)==original&&
            state.get(NativeCase::S+0x2Cu)==Case::model&&state.get(NativeCase::S+0xDCu)==0xC7C7C7C7u,"State4-byte constant failure retains reached actor/frame prefix and no matrix writes");
        check(state.live_reads.back()==std::pair{0x4205A9FCu,4u},"State constant consumes exact directional scalar extent");
        NativeCase scalar;scalar.xyz(Case::actor+0x200u,90,0,0);
        if(short_value)scalar.short_read=0x4206D040u;else scalar.missing_read=0x4206D040u;
        caught<std::runtime_error>([&]{run_angle(scalar);});
        check(scalar.trig_calls.empty()&&scalar.get(Case::out)==0xA6A6A6A6u&&scalar.live_reads.back()==std::pair{0x4206D040u,4u},
            "Angle scalar input fails after owned prefix before first CRT or output store");
        NativeCase pair;pair.matrix(0,0,0,0);pair.matrix(1,1,1,0);pair.matrix(2,2,0,0);pair.xyz(Case::actor+0x200u,1,0,0);
        const auto before=pair.snapshot(Case::matrices,144);
        if(short_value)pair.short_read=0x10D2E4E8u;else pair.missing_read=0x10D2E4E8u+4u;
        caught<std::runtime_error>([&]{run_adjustment(pair);});
        check(pair.snapshot(Case::matrices,144)==before&&pair.live_reads.back()==std::pair{0x10D2E4E8u,8u},
            "client8-byte threshold constant fails at MULSD with earlier frame stores and no outputs");
        const U pre_call=NativeCase::S+0x600u-12u,bp=(pre_call-16u)&~15u;
        check(pair.get(bp+4u)==0x41B6DC26u,"missing8-byte constant preserves source return-copy alias write");
        NativeCase vector;std::array<U,32> lanes{};lanes[0]=0xBF800000u;
        if(short_value)vector.short_read=0x10D2F780u;else vector.missing_read=0x10D2F780u+12u;
        const U sp=NativeCase::S+0x604u;
        vector.on_failure=[&](Abi& abi){check(abi.reg(Reg::Ebp).read()==sp-8u&&abi.reg(Reg::Esp).read()==((sp-8u)&~7u),
            "tiny abs16-byte failure retains reached PUSHBP/MOVBP/alignedESP prefix");};
        caught<std::runtime_error>([&]{run_simple(vector,sp,[&](Abi& abi){const auto call=abi.begin_call(0x107E7A69u,5);fc_native_state_tests::tiny(call,abi,lanes,true);});});
        check(vector.live_reads.back()==std::pair{0x10D2F780u,16u}&&vector.get(sp-4u)==0x107E7A6Eu&&vector.get(sp-8u)==NativeCase::saved_bp,
            "tiny abs aligned16-byte mask failure leaves real CALL and saved BP data");
        NativeCase angle;angle.xyz(Case::actor+0x200u,0,0,0);
        if(short_value)angle.short_read=0x4205A560u;else angle.missing_read=0x4205A560u;
        caught<std::runtime_error>([&]{run_angle(angle);});
        check(angle.trig_calls.size()==6&&angle.get(Case::out)==bits(1)&&angle.get(Case::out+4u)==bits(0)&&angle.get(Case::out+8u)==0xA6A6A6A6u&&
            angle.live_reads.back()==std::pair{0x4205A560u,16u},"Angle aligned16-byte sign-mask failure follows actual XY store and preserves unreached Z/other vectors");
    }
    NativeCase vector;vector.process_inputs();const auto before=vector.snapshot(Case::matrices,144);vector.missing_read=0x4205A540u;
    caught<std::runtime_error>([&]{vector.run();});
    check(vector.trig_calls.size()==6&&vector.snapshot(Case::matrices,144)==before&&vector.live_reads.back()==std::pair{0x4205A540u,16u},
        "State aligned packed-mask read fails after full angle prefix before correction stores");
    NativeCase changed;changed.process_inputs();changed.before_actual=[&](const Entry& entry){
        if(entry.native().call.instruction==0x4157416Cu){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(bits(-8));entry.native().storage.write_bytes(0x4206DA70u,bytes);}
    };changed.run();
    for(U i=0;i<3;++i)check(changed.get(Case::matrices+i*48u+0x2Cu)==bits(float(10+i*10)-18),"State scalar constant observes checked mutation by an earlier actual CRT call");
    NativeCase radians;radians.xyz(Case::actor+0x200u,90,90,0);radians.before_actual=[&](const Entry& entry){
        if(entry.native().call.instruction==0x415740AFu){const std::array<std::uint8_t,4> zero{};entry.native().storage.write_bytes(0x4206D040u,zero);}
    };run_angle(radians);
    check(radians.trig_calls[0].second>1.5&&radians.trig_calls[2].second==0&&number(radians.get(Case::out+4u))==0,
        "Angle rereads actual degree multiplier after first CRT mutation while retaining already widened pitch");
    NativeCase threshold;threshold.matrix(0,0,0,0);threshold.matrix(1,1,1,0);threshold.matrix(2,2,0,0);threshold.xyz(Case::actor+0x200u,1,0,0);
    threshold.put(0x10D2E4E8u,0);threshold.put(0x10D2E4ECu,0);const auto retained=threshold.snapshot(Case::matrices,144);
    check((run_adjustment(threshold)&255u)==0&&threshold.snapshot(Case::matrices,144)==retained,"mutable actual8-byte triangle threshold rejects positive length against zero");
    NativeCase mask;mask.put(0x10D2F780u,0xFFFFFFFFu);std::array<U,32> lanes{};lanes[0]=0x80000000u;lanes[1]=0xBF800000u;
    run_simple(mask,NativeCase::S+0x604u,[&](Abi& abi){const auto call=abi.begin_call(0x107E7A69u,5);fc_native_state_tests::tiny(call,abi,lanes,true);});
    check(lanes[0]==0x80000000u&&lanes[1]==bits(1),"tiny abs uses each actual aligned mask lane instead of a literal replacement");
}
}

int main(){try{
    check(std::fegetround()==FE_TONEAREST,"nearest/even required");check((_mm_getcsr()&0xFFC0u)==0x1F80u,"strict masked SSE2/gradual underflow required");
    baseline_and_matrix_domains();real_client_bodies_and_alignment();suppression_tls_diagnostics_and_targets();
    precise_failures_and_source_terminals();actual_returned_registers_and_stack_aliases();
    direct_client_numeric_and_live_aliases();direct_basis_simd_and_stack_cells();
    live_constant_inputs_and_failure_prefixes();
    std::cout<<"candidate entry State native: "<<checks<<" checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"candidate entry State native after "<<checks<<": "<<e.what()<<'\n';return 1;}
catch(...){std::cerr<<"candidate entry State native after "<<checks<<": unexpected actual failure\n";return 1;}}
