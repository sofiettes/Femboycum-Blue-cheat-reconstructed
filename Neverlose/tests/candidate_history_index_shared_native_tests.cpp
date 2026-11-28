// Reuse checked storage and issued-call captures, without running History's suite.
#define main unused_history_index_fixture_suite
#include "candidate_history_shared_native_tests.cpp"
#undef main
#include "fc/candidate_history_index_shared_native.hpp"
namespace index_shared_fixture {
using namespace history_shared_fixture;
std::set<U> index_rows;
struct IndexCase;
struct Bindings final:fc::WrapperInstructionOperands {
    U calls{};bool missing{};
    U instruction_operand_word(U a)override {++calls;check(a==0x4133428C,"index consumes its exact surviving interface operand");if(missing)throw Failure{};return 0x50000;}
};
struct Effects final:fc::CandidateHistoryIndexSharedNativeEffects {
    IndexCase& c;explicit Effects(IndexCase& c):c(c){}
    void engine_virtual30_from_target(const Entry&,const View&,U,U)override;
};
void traced_index(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,
    fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::CandidateHistoryIndexSharedNativeComponents&);
struct IndexCase {
    static constexpr U owner=0x300100,cookie=0x13572468;
    Case h;Bindings operands;Effects effects;fc::CandidateHistoryIndexSharedNativeComponents components;
    fc::CandidateNativeCallBoundary call;
    U q,frame,initial=9,target=3,raw=3,calls{};
    bool trace,fail{};std::function<void(const Entry&,Phase&)> on_return;
    IndexCase(bool trace,U q=0x6000,U target=3):h(false),effects(*this),components{h.common,effects,operands},q(q),frame(q-32),target(target),trace(trace) {
        h.cpu.define_register(R::Esp,q-8);h.m.put(q-8,initial);h.m.put(q-4,target);call=h.cpu.begin_call(0x414002A4,5);
        h.m.put(0x42262700,cookie);h.m.put(0x424B1C98,owner);h.m.put(0x50000,0x51000);h.m.put(0x51030,0xA030);
        h.m.raw(owner+target*68+8,1)[0]=0;h.m.raw(owner+target*68+9,1)[0]=0;
    }
    void cached(U flag) {h.m.raw(owner+target*68+8,1)[0]=1;h.m.raw(owner+target*68+9,1)[0]=std::uint8_t(flag);}
    void run() {if(trace)traced_index(call,h.cpu,h.fp,h.flags,components);else fc::adjust_candidate_history_index_with_abi_baseline_ordinary(call,h.cpu,h.fp,h.flags,components);}
    void normal(U expected) {
        check(h.cpu.reg(R::Eax).read()==expected&&h.cpu.reg(R::Esp).read()==q-8,"index returns actual adjusted value and leaves two caller-owned formals");
        check(h.cpu.reg(R::Esi).read()==0x22222222&&h.cpu.reg(R::Edi).read()==0x33333333,"index restores physical saved ESI/EDI");
        check(h.m.peek(frame+8)==(cookie^frame),"index saves cookie against actual frame ESP");
    }
};
void Effects::engine_virtual30_from_target(const Entry& e,const View&,U table,U target) {
    ++c.calls;const auto call=e.native().call;
    check(call.instruction==0x413342B8&&call.return_eip==0x413342BB&&table==0x51000&&target==0xA030&&e.reg(R::Ecx).read()==0x50000,"index captures native virtual target and exact three-byte CALL");
    check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip&&c.h.flags.read(0x8D5)==0x44,"actual CALL preserves the successful guard's literal CMP flags");
    if(c.fail){put(e,Case::record+0xB8,0xBADF00D);throw Failure{};}
    Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=call.entry_esp+4;p.gp[U(R::Eax)]=c.raw;p.fs=0xABCD1234;p.site=call.instruction;
    if(c.on_return)c.on_return(e,p);p.stack=c.h.m.regions.at(0x1000);
    c.h.inputs.phases.emplace(call.phase.ordinal,std::move(p));c.h.fpin.phases.emplace(call.phase.ordinal,U(call.phase.ordinal));
}
}
#define FC_HISTORY_INDEX_SHARED_NATIVE_TRACE(va,cpu,fp,flags) (::index_shared_fixture::index_rows.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define adjust_candidate_history_index_with_abi_baseline_ordinary history_index_shared_traced
#include "../src/candidate_history_index_shared_native.cpp"
#undef adjust_candidate_history_index_with_abi_baseline_ordinary
#undef FC_HISTORY_INDEX_SHARED_NATIVE_TRACE
namespace index_shared_fixture {
void traced_index(const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,
    fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::CandidateHistoryIndexSharedNativeComponents& c) {fc::history_index_shared_traced(call,cpu,fp,flags,c);}
void paths(bool trace) {
    for(U residue=0;residue<16;++residue){IndexCase c(trace,0x6000+residue);c.run();c.normal(8);check(c.calls==1&&c.operands.calls==1&&c.h.common.count==1,"uncached index consumes one PEB/runtime/actual virtual path");check(c.h.cpu.exception_chain_head()==0xABCD1234&&c.h.fpin.acquisitions==0,"source leaves actual returned FS0 and lazy FP state");}
    for(U flag:{0u,1u,2u,0xFFu}){IndexCase c(trace);c.cached(flag);c.run();c.normal(flag?9u:8u);check(c.calls==0&&c.operands.calls==0&&c.h.common.count==0&&c.h.fpin.acquisitions==0,"cached byte route avoids all primitives, PEB, wrapper and FP reads");}
    for(U target:{0u,3u,0x7FFFFFFFu,0x80000000u,0xFFFFFFFFu})for(U raw:{0u,3u,0x7FFFFFFFu,0x80000000u,0xFFFFFFFFu}){IndexCase c(trace,0x6000,target);c.raw=raw;c.run();const U expected=9-U(std::bit_cast<std::int32_t>(raw)>=std::bit_cast<std::int32_t>(target));c.normal(expected);}
    {IndexCase c(trace);c.on_return=[](const Entry&,Phase& p){p.gp[U(R::Esi)]=0;p.gp[U(R::Edi)]=0xFFFFFFFF;p.gp[U(R::Ebx)].reset();};c.run();c.normal(0xFFFFFFFF);check(std::none_of(c.h.inputs.reads.begin(),c.h.inputs.reads.end(),[](const auto& r){return r[1]==U(R::Ebx);}),"unconsumed returned EBX stays lazy through the index epilogue");}
    {IndexCase c(trace);c.on_return=[&](const Entry& e,Phase& p){const U sp=0x7000;put(e,sp+8,IndexCase::cookie^sp);put(e,sp+12,0x11223344);put(e,sp+16,0x55667788);put(e,sp+20,c.call.return_eip);p.gp[U(R::Esp)]=sp;p.gp[U(R::Esi)]=20;p.gp[U(R::Edi)]=0;};c.run();check(c.h.cpu.reg(R::Eax).read()==19&&c.h.cpu.reg(R::Esp).read()==0x7018&&c.h.cpu.reg(R::Esi).read()==0x11223344&&c.h.cpu.reg(R::Edi).read()==0x55667788,"current returned ESP/ESI/EDI and physical cookie/save/return cells govern completion");}
}
void failures(bool trace) {
    {IndexCase c(trace);c.h.m.put(0x200A8,0x21);rejected([&]{c.run();},"index PEB guard rejects exact alternative");check(c.operands.calls==0&&c.calls==0&&c.h.m.peek(c.frame)==0x20&&c.h.flags.read(0x8D5)==0x95,"guard rejection retains folded literal and actual unequal CMP flags");}
    {IndexCase c(trace);c.operands.missing=true;rejected([&]{c.run();},"missing runtime operand rejects at surviving MOV");check(c.calls==0&&c.h.m.peek(c.frame)==0x20,"operand failure retains completed guard prefix");}
    {IndexCase c(trace);c.h.m.short_at=0x51030;rejected([&]{c.run();},"short implicit target rejects before actual CALL");check(c.calls==0&&c.h.m.peek(c.frame+4)==0x50000,"implicit operand failure retains physical local interface word");}
    {IndexCase c(trace);c.fail=true;rejected([&]{c.run();},"actual index virtual failure escapes");check(c.h.m.peek(Case::record+0xB8)==0xBADF00D,"failed primitive retains checked write prefix");rejected([&]{(void)c.h.cpu.reg(R::Eax).read();},"failed primitive poisons CPU");rejected([&]{(void)c.h.fp.read_field({F::XmmRegister,0},0,4);},"failed primitive poisons FP");rejected([&]{(void)c.h.flags.read(1);},"failed primitive poisons flags");}
    {IndexCase c(trace);c.on_return=[&](const Entry& e,Phase&){put(e,c.frame+8,0);};rejected([&]{c.run();},"real cookie source rejects changed physical saved cookie");check(c.calls==1,"cookie failure follows actual virtual return");}
    {IndexCase c(trace);c.h.m.failed=c.frame+8;c.h.m.prefix=2;rejected([&]{c.run();},"initial cookie save supports checked partial failure");check(c.calls==0&&c.h.m.raw(c.frame+8,2)[0]==std::uint8_t(IndexCase::cookie^c.frame),"partial save keeps produced bytes before any primitive");}
}
}
int main(){using namespace index_shared_fixture;try{for(bool trace:{false,true}){paths(trace);index_shared_fixture::failures(trace);}check(index_rows.size()==79,"all 79 effective index source rows reached");std::ofstream out("history-index-shared-native-coverage.txt");for(U a:index_rows)out<<std::hex<<a<<'\n';std::cout<<"shared history index: "<<checks<<" checks passed; "<<index_rows.size()<<" rows\n";return 0;}catch(const std::exception& e){std::cerr<<"shared history index after "<<checks<<": "<<e.what()<<'\n';return 1;}}
