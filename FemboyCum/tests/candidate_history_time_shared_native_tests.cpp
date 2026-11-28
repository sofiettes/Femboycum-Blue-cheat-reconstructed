// Reuse authored storage and actual call-phase capture fixtures. The standalone
// History suite is not run by this executable.
#define main unused_history_shared_suite
#include "candidate_history_shared_native_tests.cpp"
#undef main
#include "fc/candidate_history_time_shared_native.hpp"

namespace time_shared_fixture {
using namespace history_shared_fixture;
std::set<U> time_rows;
struct TimeCase;
struct TimeEffects final:fc::CandidateHistoryTimeSharedNativeEffects,
    fc::CandidateResourceCrtNativeEffects,fc::CandidateEntityHandleNativeEffects {
    TimeCase& t;
    explicit TimeEffects(TimeCase& t):t(t) {}
    void start(const Entry&);
    void finish(const Entry&,std::optional<U>,U=0);
    void controller_414f2a50(const Entry&,const View&)override;
    void register_atexit_41da7e9b(const Entry&,const View&)override;
    void thread_header_41da7c6a(const Entry&,const View&)override;
    void thread_footer_41da7ce4(const Entry&,const View&)override;
    void virtual10_from_target(const Entry&,const View&,U,U)override;
};
struct Bindings final:fc::WrapperInstructionOperands {
    U calls{};
    U instruction_operand_word(U a)override {++calls;check(a==0x41313165,"time enters actual entity interface operand");return 0x52000;}
};
void traced_time(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,
    fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::CandidateHistoryTimeSharedNativeComponents&);
struct TimeCase {
    Case h;
    Bindings operands;
    TimeEffects effects;
    fc::CandidateHistoryTimeSharedNativeComponents components;
    fc::CandidateNativeCallBoundary call;
    U q,bp,result=0x76543210,property=0x100,throw_site{},entity_result=0x91000,expected_handle=0x12345678;
    bool trace,skip_header{},skip_shared_header{},repopulate=true,missing_result{};
    std::vector<U> calls;
    std::function<void(const Entry&,Phase&)> on_return;
    explicit TimeCase(bool trace,U q=0x6000):h(false),effects(*this),
        components{h.common,h.data,effects,effects,effects,operands},q(q),bp(q-8),trace(trace) {
        h.cpu.define_register(R::Esp,q);
        h.cpu.define_exception_chain_head(Case::fs);
        call=h.cpu.begin_call(0x413F3EB5,5);
        h.m.put(0x424AFD68,0x50000);h.m.put(0x50000,Case::actor);
        h.m.put(0x424B0020,property);h.m.put(Case::actor+property,0x12345678);
        h.m.put(0x424FD7A8,0);h.m.put(0x424B1C50,0);
        h.m.put(0x52000,0x51000);h.m.put(0x51010,0xA010);
        h.m.put(0x42262700,0xCAFEBABE);
        seed();
    }
    void seed(const Entry* entry=nullptr) {
        const auto write=[&](U a,U v){if(entry)put(*entry,a,v);else h.m.put(a,v);};
        h.seed(entry?&entry->native().storage:nullptr);
        write(0x90000,0xBC62981A);write(0x91000,0xDD6C43F);write(0x9502C,property);
    }
    void cold(bool shared=false) {h.m.put(0x424FD7A8,1);if(shared)h.m.put(0x424B1C50,1);}
    void run() {if(trace)traced_time(call,h.cpu,h.fp,h.flags,components);else fc::candidate_history_time_with_abi_baseline_ordinary(call,h.cpu,h.fp,h.flags,components);}
    void normal() {
        check(h.cpu.reg(R::Esp).read()==q&&h.cpu.reg(R::Eax).read()==result,"time preserves actual controller EAX and owns plain RET");
        check(h.cpu.reg(R::Ebp).read()==0x44444444&&h.cpu.reg(R::Ebx).read()==0x11111111&&h.cpu.reg(R::Esi).read()==0x22222222&&h.cpu.reg(R::Edi).read()==0x33333333,"time restores exact physical saved registers");
        check(h.cpu.exception_chain_head()==Case::fs,"time restores physical saved FS0 after actual callbacks");
        check(h.fpin.acquisitions==0,"time integer and bit routes consume no floating-point input");
    }
};
void TimeEffects::start(const Entry& e) {
    const auto call=e.native().call;t.calls.push_back(call.instruction);
    check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"time primitive receives physical continuation");
    if(t.throw_site==call.instruction){put(e,Case::record+0xB8,0xABCDEF01);throw Failure{};}
}
void TimeEffects::finish(const Entry& e,std::optional<U> eax,U cleanup) {
    const auto call=e.native().call;Phase p;
    for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();
    p.gp[U(R::Esp)]=call.entry_esp+4+cleanup;p.gp[U(R::Eax)]=eax;
    p.fs=0xF0000000u+U(call.phase.ordinal);p.site=call.instruction;
    if(t.on_return)t.on_return(e,p);
    p.stack=t.h.m.regions.at(0x1000);
    t.h.inputs.phases.emplace(call.phase.ordinal,std::move(p));
    t.h.fpin.phases.emplace(call.phase.ordinal,U(call.phase.ordinal));
}
void TimeEffects::virtual10_from_target(const Entry& e,const View&,U table,U target) {
    start(e);check(e.native().call.instruction==0x41313198&&table==0x51000&&target==0xA010&&arg(e,0)==t.expected_handle,"time uses real entity source with exact virtual target and handle formal");
    finish(e,t.entity_result,4);
}
void TimeEffects::controller_414f2a50(const Entry& e,const View&) {
    start(e);check(e.native().call.instruction==0x414F2E2A&&arg(e,0)==t.entity_result,"controller gets actual recovered entity result");
    check(arg(e,1)==0x414F2E26,"reserved controller word retains actual earlier entity continuation");
    finish(e,t.missing_result?std::optional<U>{}:std::optional<U>{t.result});
}
void TimeEffects::thread_header_41da7c6a(const Entry& e,const View&) {
    start(e);const U guard=arg(e,0);check(guard==0x424FD7A8||guard==0x424B1C50,"time header gets exact physical guard");
    put(e,guard,(t.skip_header||(guard==0x424B1C50&&t.skip_shared_header))?0u:0xFFFFFFFFu);finish(e,0x12340000);
}
void TimeEffects::thread_footer_41da7ce4(const Entry& e,const View&) {
    start(e);const U guard=arg(e,0);check(guard==0x424FD7A8||guard==0x424B1C50,"time footer gets exact physical guard");
    put(e,guard,0);if(guard==0x424B1C50&&t.repopulate)t.seed(&e);finish(e,0x56780000);
}
void TimeEffects::register_atexit_41da7e9b(const Entry& e,const View&) {
    start(e);check(arg(e,0)==0x412E8B30,"time shared registration passes physical destructor");finish(e,0xA7E81700);
}
}
#define FC_HISTORY_TIME_SHARED_NATIVE_TRACE(va,cpu,fp,flags) (::time_shared_fixture::time_rows.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define candidate_history_time_with_abi_baseline_ordinary history_time_shared_traced
#include "../src/candidate_history_time_shared_native.cpp"
#undef candidate_history_time_with_abi_baseline_ordinary
#undef FC_HISTORY_TIME_SHARED_NATIVE_TRACE
namespace time_shared_fixture {
void traced_time(const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,
    fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::CandidateHistoryTimeSharedNativeComponents& c) {fc::history_time_shared_traced(call,cpu,fp,flags,c);}
void paths(bool trace) {
    for(U residue=0;residue<16;++residue){TimeCase t(trace,0x6000+residue);t.run();t.normal();check(t.calls==std::vector<U>({0x41313198,0x414F2E2A}),"warm time invokes only actual entity primitive and controller");}
    {TimeCase t(trace);t.h.m.put(0x50000,0);t.h.m.put(0x424B0020,0x60000);t.h.m.map(0x60000,4);t.h.m.put(0x60000,0x12345678);t.run();t.normal();}
    for(bool shared:{false,true})for(bool skip:{false,true}){TimeCase t(trace);t.cold(shared);t.skip_header=skip;t.run();t.normal();check(t.h.m.peek(0x424B0020)==t.property,"cold time publishes exact property result");}
    {TimeCase t(trace);t.cold(true);t.skip_shared_header=true;t.run();t.normal();check(std::count(t.calls.begin(),t.calls.end(),0x414F2EE8u)==1&&std::count(t.calls.begin(),t.calls.end(),0x414F2F1Cu)==0,"shared header skip rejoins property without zeroing or registration");}
    {TimeCase t(trace);t.cold(true);t.repopulate=false;t.expected_handle=t.h.m.peek(Case::actor);t.run();t.normal();check(t.h.m.peek(0x424B0020)==0&&t.h.m.peek(0x424F4B04)==0&&t.h.m.peek(0x424F4B08)==0,"unpopulated shared initializer uses real empty property lookup and zero offset");}
    {TimeCase t(trace);t.missing_result=true;t.run();check(t.h.cpu.reg(R::Esp).read()==t.q,"unused controller result remains lazy through time RET");rejected([&]{(void)t.h.cpu.reg(R::Eax).read();},"missing returned EAX fails only at consumption");}
}
void guards_and_failures(bool trace) {
    for(U local:{1u,0x3FFFFu}){TimeCase t(trace);t.h.m.put(0x50000,local);rejected([&]{t.run();},"small local pointer rejects at actual opaque branch");check(t.calls.empty()&&t.h.m.peek(t.bp-0x18)==Case::fs&&t.h.cpu.exception_chain_head()==t.bp-0x18,"local guard preserves completed frame and FS0 prefix");}
    for(U property:{0u,1u,0x12000u}){TimeCase t(trace);t.property=property;t.seed();t.cold();if(property>=0x1000)t.h.m.map(Case::actor+property,4);t.h.m.put(Case::actor+property,0x12345678);t.run();t.normal();}
    for(U property:{0x12001u,0xFFFFFEFFu}){TimeCase t(trace);t.property=property;t.seed();t.cold();rejected([&]{t.run();},"time property guard rejects unsupported offset interval");check(t.h.m.peek(0x424B0020)==0x100&&t.calls==std::vector<U>{0x414F2E49},"failed property guard retains previous offset and skips footer");}
    const std::vector<U> primitives{0x414F2E49,0x414F2EE8,0x414F2F1C,0x414F2F29,0x414F2ED3,0x41313198,0x414F2E2A};
    for(U site:primitives){TimeCase t(trace);t.cold(true);t.throw_site=site;rejected([&]{t.run();},"actual time primitive failure escapes");check(t.calls.back()==site&&t.h.m.peek(Case::record+0xB8)==0xABCDEF01,"failed primitive retains reached call and checked write");rejected([&]{(void)t.h.cpu.reg(R::Eax).read();},"failed primitive jointly poisons CPU");rejected([&]{(void)t.h.fp.read_field({F::XmmRegister,0},0,4);},"failed primitive jointly poisons FP");rejected([&]{(void)t.h.flags.read(1);},"failed primitive jointly poisons conditions");}
    {TimeCase t(trace);t.h.m.short_at=0x51010;rejected([&]{t.run();},"short actual entity target rejects before CALL");check(t.calls.empty(),"short target preserves source prefix without primitive");}
    {TimeCase t(trace);t.h.m.failed=0x424B0020;t.h.m.prefix=2;t.cold();t.property=0x1234;t.seed();rejected([&]{t.run();},"checked property publication can fail partially");check(t.h.m.peek(0x424B0020)==0x1234&&t.calls==std::vector<U>{0x414F2E49},"partial publication retains prefix and skips footer");}
    {TimeCase t(trace);t.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction!=0x414F2E2A)return;const U sp=0x8000,bp=0x9000;put(e,bp-0x18,0xFACE1234);put(e,sp+0x1C,0x01020304);put(e,sp+0x20,0x11223344);put(e,sp+0x24,0x55667788);put(e,sp+0x28,0x99AABBCC);put(e,sp+0x2C,t.call.return_eip);p.gp[U(R::Esp)]=sp;p.gp[U(R::Ebp)]=bp;};t.run();check(t.h.cpu.reg(R::Esp).read()==0x8030&&t.h.cpu.reg(R::Ebp).read()==0x99AABBCC&&t.h.cpu.reg(R::Esi).read()==0x01020304&&t.h.cpu.exception_chain_head()==0xFACE1234,"current returned ESP/BP and physical cells govern time epilogue");}
}
}
int main(){using namespace time_shared_fixture;try{for(bool trace:{false,true}){paths(trace);guards_and_failures(trace);}check(time_rows.size()==83,"all 83 ordinary time source rows reached");std::ofstream out("time-shared-native-coverage.txt");for(U a:time_rows)out<<std::hex<<a<<'\n';std::cout<<"shared time native: "<<checks<<" checks passed; "<<time_rows.size()<<" rows\n";return 0;}catch(const std::exception& e){std::cerr<<"shared time after "<<checks<<": "<<e.what()<<'\n';return 1;}}
