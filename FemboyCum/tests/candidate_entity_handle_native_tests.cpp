#include "fc/candidate_entity_handle_native.hpp"
#include "candidate_feedback_query_native_fixture.hpp"
#include <set>
namespace entity_fixture {
using namespace query_fixture;
std::set<U> coverage;
template<class Fn>void reject(Fn&& fn,const char* reason){bool hit=false;try{fn();}catch(const Failure&){hit=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}catch(const fc::UnsupportedCandidateContextGeneratorPath&){hit=true;}check(hit,reason);}
struct Operands final:fc::WrapperInstructionOperands {
    std::vector<U> calls;bool missing{};U value=0x60000;
    U instruction_operand_word(U address)override{calls.push_back(address);if(missing)throw Failure{};check(address==0x41313165u,"entity consumes only actual interface operand");return value;}
};
struct EntityCase;
struct Effects final:fc::CandidateEntityHandleNativeEffects {
    EntityCase& c;explicit Effects(EntityCase& owner):c(owner){}
    void virtual10_from_target(const Entry&,const FpView&,U,U)override;
};
struct EntityCase {
    static constexpr U cell=0x40000,engine=0x60000,table=0x70000,target=0x10ABCDEF;
    static constexpr U cookie=0xC39A6271,handle=0x12345678,old_bp=0xB0B0B0B0,old_si=0x51525354;
    Backing m;CpuInputs inputs;FpInputs fp_inputs;fc::CandidateNativeAbiState cpu;
    fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Common common;Operands operands;Effects effects;
    fc::CandidateNativeCallBoundary parent;U q,bp,expected_handle=handle,expected_target=target;
    bool trace,throw_virtual=false,missing_result=false;U callbacks{};std::optional<fc::CandidateNativeDeferredWord> held_eax;
    std::function<void(EntityCase&,const Entry&,Phase&)> on_return;
    EntityCase(bool tracing,U stack=0x6000,bool wrap=false):inputs(m),fp_inputs(inputs),
      cpu(m,wrap?fc::CandidateNativeStackBounds{0,W(1)<<32,"authored complete sparse entity stack"}:fc::CandidateNativeStackBounds{0x1000,0x9000,"authored entity stack and relocated frame"},inputs,760),
      fp(fp_inputs,760),flags(760),effects(*this),q(stack),bp(stack-8),trace(tracing){
        for(U n=0;n<8;++n)cpu.define_register(R(n),0xA0000000u+n);
        cpu.define_register(R::Esp,q);cpu.define_register(R::Ebp,old_bp);cpu.define_register(R::Esi,old_si);cpu.define_register(R::Ecx,cell);
        parent=cpu.begin_call(0x413FEAF0,5);m.put(0x42262700,cookie);m.put(cell,handle);m.put(engine,table);m.put(table+0x10,target);
        m.put(common.page+0xA8,0x20);for(U offset:{0xA4u,0xB8u,0xBCu,0x64u})m.put(common.page+offset,0);
        flags.apply({All,0x895,0});m.clear();
    }
    void run();
    void normal(U result=0x87654321){
        check(cpu.reg(R::Esp).read()==q,"entity plain RET preserves caller argument area");
        check(cpu.reg(R::Ebp).read()==old_bp&&cpu.reg(R::Esi).read()==old_si,"entity physical saved BP/SI restored");
        check(cpu.reg(R::Eax).read()==result,"full entity result comes from actual returned EAX phase");
        check(common.calls==1&&common.other==0&&operands.calls==std::vector<U>{0x41313165u},"only reached PEB and interface bindings acquired");
        check(callbacks==1,"one real virtual10 call");check(flags.read(All)==0x44,"successful shared cookie comparison leaves literal native return flags");
        check(inputs.fs_reads.empty(),"entity source acquires no unused entry or returned FS0");
        const auto after=fp.read_field({Field::XmmRegister,0},0,4);check(word({after.bytes.data(),4})==0xD1D2D3D4u,"actual returned FP phase replaces incoming XMM bytes");
    }
};
void Effects::virtual10_from_target(const Entry& entry,const FpView& incoming,U captured_table,U captured_target){
    const auto call=entry.native().call;++c.callbacks;
    check(call.instruction==0x41313198u&&call.return_eip==0x4131319Bu,"exact virtual10 issued boundary");
    check(captured_table==EntityCase::table&&captured_target==c.expected_target&&entry.reg(R::Ecx).read()==EntityCase::engine,"entity table/target/current receiver");
    check(word(entry.stack_bytes(call.entry_esp,4))==call.return_eip&&word(entry.stack_bytes(call.entry_esp+4,4))==c.expected_handle,"entity real CALL and replaced pushed argument");
    check(c.flags.read(All)==0x44,"runtime binding and NOPs retain actual successful CMP flags");
    const auto before=incoming.read_field({Field::XmmRegister,0},0,4);check(word({before.bytes.data(),4})==c.fp_inputs.initial,"immutable entry FP is the actual preceding phase");
    c.held_eax.emplace(entry.reg(R::Eax));
    Phase returned;for(U n=0;n<8;++n)returned.gp[n]=entry.reg(R(n)).read();
    returned.gp[U(R::Esp)]=call.entry_esp+8;returned.gp[U(R::Eax)]=0x87654321;
    returned.fs=0xABCD1234;returned.fp_word=0xD1D2D3D4;
    if(c.missing_result)returned.gp[U(R::Eax)].reset();
    if(c.on_return)c.on_return(c,entry,returned);
    if(c.throw_virtual){checked_put(entry,EntityCase::cell,0xFEEDFACE);throw Failure{};}
    returned.image=c.m.regions;c.inputs.phases.emplace(call.phase.ordinal,std::move(returned));
}
}
#define FC_ENTITY_HANDLE_NATIVE_TRACE(va,cpu,fp,flags) (::entity_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define query_candidate_entity_handle_with_shared_fp_baseline_ordinary query_candidate_entity_handle_test_trace
#include "../src/candidate_entity_handle_native.cpp"
#undef query_candidate_entity_handle_with_shared_fp_baseline_ordinary
#undef FC_ENTITY_HANDLE_NATIVE_TRACE
namespace entity_fixture {
void EntityCase::run(){if(trace)fc::query_candidate_entity_handle_test_trace(parent,cpu,fp,flags,common,effects,operands);
 else fc::query_candidate_entity_handle_with_shared_fp_baseline_ordinary(parent,cpu,fp,flags,common,effects,operands);}
U xmm_word(const fc::CandidateNativeFpReadView& fp){const auto b=fp.read_field({Field::XmmRegister,0},0,4);return word({b.bytes.data(),4});}
}
int main(){using namespace entity_fixture;try{
 for(bool trace:{false,true}){
    for(U residue=0;residue<16;++residue){EntityCase c(trace,0x6000+residue);c.run();c.normal();check(c.m.get(c.bp-8)==(EntityCase::cookie^c.bp)&&c.m.get(c.bp-0x10)==0x20,"native cookie/folded guard cells retain actual source writes");}
    {EntityCase c(trace,8,true);c.run();c.normal();}
    {EntityCase c(trace);c.cpu.define_register(R::Ecx,c.bp-0x14);c.expected_handle=EntityCase::engine;c.run();c.normal();check(c.m.get(c.bp-0x14)==0x413131A7u,"later physical cookie CALL reuses the pushed argument cell");}
    {EntityCase c(trace);c.missing_result=true;c.run();reject([&]{(void)c.cpu.reg(R::Eax).read();},"unused returned EAX remains lazily unbound through copies and RET");}
    {EntityCase c(trace);c.m.put(c.common.page+0xA8,0x21);reject([&]{c.run();},"PEB guard rejects its actual unsupported alternative");check(c.flags.read(All)==0x95&&c.operands.calls.empty()&&c.callbacks==0,"actual unequal CMP flags precede runtime binding and virtual call");check(c.fp_inputs.reads.empty(),"failed guard consumes no FP state");}
    {EntityCase c(trace);c.operands.missing=true;reject([&]{c.run();},"missing interface operand rejects after guard prefix");check(c.m.get(c.bp-0x10)==0x20&&c.callbacks==0,"operand failure retains actual stack cells without virtual call");}
    {EntityCase c(trace);c.throw_virtual=true;reject([&]{c.run();},"actual virtual algorithm failure escapes");check(c.m.get(EntityCase::cell)==0xFEEDFACE,"virtual failure retains checked storage effects");reject([&]{(void)c.cpu.reg(R::Eax).read();},"virtual failure jointly poisons CPU");reject([&]{(void)xmm_word(c.fp);},"virtual failure jointly poisons FP");reject([&]{(void)c.flags.read(All);},"virtual failure jointly poisons conditions");}
    {EntityCase c(trace);c.on_return=[](EntityCase& f,const Entry& e,Phase& p){const U b=0x8000;checked_put(e,b-8,EntityCase::cookie^b);checked_put(e,b-4,0x55667788);checked_put(e,b,0x11223344);checked_put(e,b+4,f.parent.return_eip);p.gp[U(R::Ebp)]=b;p.gp[U(R::Esp)]=0x8800;};c.run();check(c.cpu.reg(R::Esp).read()==0x8008&&c.cpu.reg(R::Ebp).read()==0x11223344&&c.cpu.reg(R::Esi).read()==0x55667788,"current returned BP/SP and relocated physical POP/RET cells govern epilogue");}
    {EntityCase c(trace);c.on_return=[](EntityCase& f,const Entry& e,Phase&){checked_put(e,f.bp-8,0);};reject([&]{c.run();},"actual child cookie comparator rejects changed saved cookie");check(c.callbacks==1,"cookie check follows actual virtual return");}
    {EntityCase c(trace);c.m.short_read=std::pair{EntityCase::table+0x10,1u};c.m.short_count=3;reject([&]{c.run();},"short target operand rejects before actual CALL");check(c.callbacks==0&&c.m.get(c.bp-0x14)==EntityCase::handle,"completed pushed-argument replacement retained before missing target");}
    {EntityCase c(trace);c.run();check(c.held_eax->read()==EntityCase::engine,"immutable entry metadata keeps actual incoming engine after later result");reject([&]{c.run();},"closed entity entry cannot be reused");}
 }
 check(coverage.size()==76,"all76 selected wrapper-effective source rows reached");std::ofstream out("entity-handle-shared-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';
 std::cout<<"entity handle shared: "<<checks<<" checks passed; "<<coverage.size()<<" rows\n";return 0;
}catch(const std::exception& e){std::cerr<<"entity handle shared after "<<checks<<": "<<e.what()<<'\n';return 1;}}
