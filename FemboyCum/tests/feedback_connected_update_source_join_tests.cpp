// Reuse authored Cache/Reader/Update data; no included standalone suite runs.
#define main unused_feedback_connected_update_fixture
#include "feedback_update_source_join_tests.cpp"
#undef main
#include "connected_feedback_policy_fixture.hpp"
#include "fc/candidate_feedback_native.hpp"
namespace feedback_connected_update_fixture {
using namespace update_join_fixture;
struct Query final:fc::CandidateFeedbackQueryNativeEffects,fc::PointPrescreenNativeEffects {
 Case& c;Algorithms& primitives;U calls{};Query(Case& c,Algorithms& p):c(c),primitives(p){}
 void virtual28_from_target(const Entry& e,const View& v,U table,U target)override{++calls;check(e.native().call.instruction==0x41B72AC8&&table==0x433000&&target==0x434000&&e.reg(R::Ecx).read()==Case::object+8,"outer Feedback query owns its actual object index virtual call");primitives.phase(e,v,3,0);}
 void virtual20_from_target(const Entry& e,const View& v,U table,U target)override{++calls;check(e.native().call.instruction==0x41B72AD1&&table==0x431000&&target==0x432000&&c.arg(e,0)==3,"outer query captures the current engine target and physical actor index");const std::array<std::uint8_t,1> zero{};e.native().storage.write_bytes(c.arg(e,1)+0x13C,zero);primitives.phase(e,v,0,8);}
 void runtime_pow_42032780(const Entry&,const View&)override{throw Failure("zero qualification mask must keep prescreen pow unavailable");}
};
struct QueryBinding final:fc::WrapperInstructionOperands {
 U count{};U instruction_operand_word(U a)override{++count;check(a==0x41B72A98,"outer Feedback query acquires its separate exact runtime operand");return 0x430000;}
};
void connected(){
 for(U residue=0;residue<16;++residue)connected_update_using([](Case& c,update_source_native_fixture::SourceCase& child,fc::CandidateFeedbackCachePolicyNativeComponents& prior){
  connected_feedback_policy_fixture::Policy source(prior);
  connected_feedback_policy_fixture::enable_real_target_gate(child,source.unused,source.gate);
  fc::read_target_feedback_cached_with_abi_baseline_ordinary(c.parent,c.cpu,c.fp,c.flags,source.cache);
  c.normal();
  check(c.cpu.reg(R::Esp).read()==c.q+12&&c.cpu.reg(R::Eax).read()==2,"connected cache returns literal2 through physical RET12 after real Scalar/Gate");
  check(c.m.peek(Case::entry+0x48)==2&&c.m.peek(Case::entry+0x8C)==2&&c.m.peek(Case::entry+0x4C)==1000&&c.m.peek(Case::entry+0x58)==5,"real Gate decision reaches actual update result/reason/current stamp publication");
  check(child.primary_count==1&&child.gate_count==0&&c.scalar_count==0&&c.bounds_count==0,"required Scalar/Gate source never invokes whole-calculation callbacks");
  check(std::count_if(child.numeric.requests.begin(),child.numeric.requests.end(),[](const Request& r){return r.origin.evidence_instruction==0x413725F6;})==1&&source.unused.gate_pow_calls==1,"cache-owned update reaches actual Gate pow and genuine FSTP source");
  check(c.cpu.exception_chain_head()==0x12349876,"cache reader restores the physical saved FS0 after real Gate source");
  return false;
 },0x6000+residue);
 connected_update_using([](Case& c,update_source_native_fixture::SourceCase& child,fc::CandidateFeedbackCachePolicyNativeComponents& prior){
  connected_feedback_policy_fixture::Policy source(prior);child.throw_site=0x413700E6;
  connected_feedback_policy_fixture::enable_real_target_gate(child,source.unused,source.gate);
  rejected([&]{fc::read_target_feedback_cached_with_abi_baseline_ordinary(c.parent,c.cpu,c.fp,c.flags,source.cache);},"Primary primitive failure escapes Update, Reader and Cache source");
  check(child.primary_count==1&&child.gate_count==0&&c.m.peek(Case::entry+0x4C)==999,"failed nested source retains its prefix without publishing the current cache stamp");
  rejected([&]{(void)c.cpu.reg(R::Esp).read();},"nested native failure poisons CPU through all outer source callers");
  rejected([&]{(void)c.fp.read_field({Field::Mxcsr,0},0,4);},"nested native failure poisons FP through all outer callers");
  rejected([&]{(void)c.flags.read(1);},"nested native failure poisons conditions through all outer callers");
  return false;
 });
 for(U residue=0;residue<16;++residue)connected_update_using([](Case& c,update_source_native_fixture::SourceCase& child,fc::CandidateFeedbackCachePolicyNativeComponents& prior){
  connected_feedback_policy_fixture::Policy source(prior);QueryBinding binding;
  connected_feedback_policy_fixture::enable_real_target_gate(child,source.unused,source.gate);
  // The reusable fixture constructs this concrete primitive provider itself.
  Query query(c,static_cast<Algorithms&>(prior.common.reader_effects));
  constexpr U candidate=0x280000;
  for(U n=0;n<0x100;++n)c.m.byte(candidate+n,0);
  c.m.put(candidate,Case::object);c.m.put(candidate+4,Case::entry);c.m.put(candidate+0x4C,3);c.m.put(candidate+0x58,0);
  c.m.put(Case::object+8,0x433000);c.m.put(0x433028,0x434000);c.m.put(0x430000,0x431000);c.m.put(0x431020,0x432000);
  c.cpu.define_register(R::Esp,c.q);c.cpu.define_register(R::Ecx,candidate);c.m.put(c.q,Case::reference);
  const auto parent=c.cpu.begin_call(0x41400000,5);
  fc::prepare_candidate_feedback_with_abi_baseline_ordinary(parent,c.cpu,c.fp,c.flags,c.common,query,prior.common.data,prior.common.crt,prior.common.property_effects,query,source.cache,binding,c.backend);
  check(c.cpu.reg(R::Esp).read()==c.q+4&&c.cpu.reg(R::Ebp).read()==0x44444444&&c.cpu.reg(R::Ebx).read()==0x11111111&&c.cpu.reg(R::Esi).read()==0x22222222&&c.cpu.reg(R::Edi).read()==0x33333333,"outer Feedback owns physical saves and RET4 after both connected cache paths");
  check(c.m.peek(candidate+0xE0)==0&&c.m.peek(candidate+0xDC)==2&&c.m.peek(candidate+0xE4)==5,"full Feedback publishes literal compact zero, update result2 and reason5");
  check(c.m.peek(Case::entry+0x48)==2&&c.m.peek(Case::entry+0x8C)==2&&c.m.peek(Case::entry+0x4C)==1000,"full connected route publishes the actual update decision and current cache stamp");
  check(query.calls==2&&binding.count==1&&child.primary_count==1&&child.gate_count==0&&c.scalar_count==0&&c.bounds_count==0,"outer Feedback enters real query, bounds and Scalar/Primary/Gate without completed calculation callbacks");
  check(std::count_if(child.numeric.requests.begin(),child.numeric.requests.end(),[](const Request& r){return r.origin.evidence_instruction==0x413725F6;})==1&&source.unused.gate_pow_calls==1,"full Feedback reaches actual Gate pow and genuine FSTP source");
  check(c.cpu.exception_chain_head()==0xABCD1234,"full Feedback preserves actual query-returned FS0 through all recovered nested frames");
  return false;
 },0x6000+residue);
}
}
int main(){try{feedback_connected_update_fixture::connected();std::cout<<"Feedback connected Update source: "<<update_native_fixture::checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Feedback connected Update source: "<<e.what()<<'\n';return 1;}}
