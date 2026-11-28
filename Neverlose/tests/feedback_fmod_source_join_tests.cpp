#define FC_CACHE_FMOD_JOIN_NO_MAIN
#include "cache_fmod_source_join_tests.cpp"
#undef FC_CACHE_FMOD_JOIN_NO_MAIN
#include "fc/candidate_feedback_native.hpp"

namespace feedback_fmod_join {
using namespace cache_fmod_join;
struct Query final:fc::CandidateFeedbackQueryNativeEffects,fc::PointPrescreenNativeEffects {
 Cached& c;U calls{},last_fs{};explicit Query(Cached& value):c(value){}
 void virtual28_from_target(const Entry& e,const View& before,U table,U target)override{
  ++calls;rf::check(e.native().call.instruction==0x41B72AC8&&table==0x60500000&&target==0x60510028&&e.reg(R::Ecx).read()==::Effects::object+8,"outer Feedback query captures the actual object-index virtual target");
  c.j.publish(e,before,0,c.j.f.e.target);
 }
 void virtual20_from_target(const Entry& e,const View& before,U table,U target)override{
  ++calls;rf::check(e.native().call.instruction==0x41B72AD1&&table==0x60010000&&target==0x60112233&&c.j.f.get_stack(e,4)==c.j.f.e.target,"outer Feedback query receives its current engine target and physical index");
  const U output=c.j.f.get_stack(e,8);const std::array<std::uint8_t,1> zero{};e.native().storage.write_bytes(output+0x13C,zero);
  c.j.publish(e,before,8,0);last_fs=0xF0000000u+U(e.native().call.phase.ordinal);
 }
 void runtime_pow_42032780(const Entry&,const View&)override{throw std::runtime_error("zero query qualification mask acquired prescreen pow");}
};
struct Binding final:fc::WrapperInstructionOperands {
 U calls{};U instruction_operand_word(U site)override{++calls;rf::check(site==0x41B72A98,"Feedback query uses its separate exact runtime operand");return 0x60000000;}
};
struct Feedback {
 static constexpr U candidate=0x280000;
 Cached c;Query query;Binding binding;
 explicit Feedback(bool compact,U top=0x6000):c(compact,top),query(c){
  auto& e=c.j.f.e;e.fill(candidate,0x100);e.put(candidate,::Effects::object);e.put(candidate+4,::Effects::entry);e.put(candidate+0x4C,e.target);e.put(candidate+0x58,0);
  e.put(::Effects::object+8,0x60500000);e.put(0x60500028,0x60510028);
 }
 void run(){
  auto& cpu=c.j.f.cpu;auto& e=c.j.f.e;
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,c.top);cpu.define_register(R::Ecx,candidate);cpu.define_exception_chain_head(Fixture::entry_fs);
  e.put(c.top,e.worker);const auto call=cpu.begin_call(0x41400000,5);
  fc::prepare_candidate_feedback_with_abi_baseline_ordinary(call,cpu,c.j.fp,c.j.f.flags,c.j.f.common,query,c.j.f.data,c.j.effects,c.j.effects,query,c.components,binding,c.j.numeric,c.j.math);
 }
 void normal(U compact_result=0,U reader_result=0,U reason=0){
  auto& cpu=c.j.f.cpu;auto& e=c.j.f.e;
  rf::check(cpu.reg(R::Esp).read()==c.top+4&&cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Edi).read()==0x33333333,"full Feedback owns physical saves and RET4 after actual cache/math children");
  rf::check(e.get(candidate+0xE0)==compact_result&&e.get(candidate+0xDC)==reader_result&&e.get(candidate+0xE4)==reason,"Feedback publishes literal compact result, Reader result and current reason");
  rf::check(query.calls==2&&binding.calls==1&&e.getb(candidate+0x19)==0,"real query controls qualification while both exact cache CALLs still execute");
  rf::check(cpu.exception_chain_head()==query.last_fs,"actual query returned FS0 survives recovered cache and math frames");
  rf::check(e.mods.empty()&&e.collection_count==0,"full outer route never consumes completed fmod or collection callbacks");
 }
};
void cases(){
 for(bool compact:{true,false})for(U residue=0;residue<16;++residue){
  Feedback f(compact,0x6000+residue);f.run();f.normal(0,0,compact?0u:4u);
  rf::check(f.c.j.guards>=3&&std::count_if(f.c.j.numeric.requests.begin(),f.c.j.numeric.requests.end(),[](const rf::Request& r){return r.opcode==Op::Fprem;})>0,"Feedback miss reaches actual nested remainder source instructions");
  if(compact)rf::check(f.c.j.callers==std::vector<U>{0x414C398D,0x414C3A48,0x414C3B01},"actual Feedback compact-cache CALL forwards math through compact and collector");
  else rf::check(reader_math(f.c),"actual Feedback larger-cache CALL forwards math through active Reader policy");
  rf::check(f.c.j.f.e.get(::Effects::entry+(compact?0x54u:0x4Cu))==f.c.stamp,"completed nested work publishes current cache stamp before outer candidate result");
 }
 for(bool compact:{true,false}){
  Feedback f(compact);f.c.j.f.e.put(::Effects::entry+(compact?0x54u:0x4Cu),f.c.stamp);f.c.j.origins.missing=0x42048A01;
  f.run();f.normal(compact?0x11223344u:0u,compact?0u:0x55667788u,compact?0u:0x99AABBCCu);
  rf::check(f.c.j.guards==0&&f.c.j.origins.queries.empty(),"outer cache hit leaves every required math origin and primitive lazy");
 }
 for(bool compact:{true,false}){
  Feedback f(compact);f.c.j.fail_site=0x414C3B01;
  rf::rejected([&]{f.run();},"late exact math primitive failure escapes Feedback and all real nested callers");
  auto& e=f.c.j.f.e;
  rf::check(f.query.calls==2&&f.c.j.guards==3&&e.get(0x42500800)==0x76543210,"failure follows actual query and two earlier real remainders");
  rf::check(e.get(::Effects::entry+(compact?0x54u:0x4Cu))==f.c.stamp-1,"failed numerical child cannot stamp the unfinished cache as current");
  rf::check(e.get(Feedback::candidate+0xE0)==0&&e.get(Feedback::candidate+0xDC)==0&&e.get(Feedback::candidate+0xE4)==0,"outer failure retains initial candidate publications without a manufactured final result");
  const auto writes=std::count_if(f.c.j.f.memory.writes.begin(),f.c.j.f.memory.writes.end(),[](const auto& write){return write.first==Feedback::candidate+0xE0;});
  rf::check(writes==(compact?1:2),"prefix distinguishes unfinished compact call from completed compact-zero before Reader failure");
  rf::rejected([&]{(void)f.c.j.f.cpu.reg(R::Esp).read();},"unresolved exact primitive poisons shared CPU through outer Feedback");
  rf::rejected([&]{(void)f.c.j.fp.read_field({Field::Mxcsr,0},0,4);},"unresolved exact primitive poisons the same outer FP state");
 }
 {
  Feedback f(false);f.c.j.fail_site=0x413FF4F7;
  rf::rejected([&]{f.run();},"late Reader-owned math failure escapes Feedback through the required larger cache");
  rf::check(f.c.j.guards==7&&f.c.j.last_site==0x413FF4F7&&f.query.calls==2,"outer late failure follows actual query and earlier collector/preference/geometry math");
  rf::check(f.c.j.f.e.get(::Effects::entry+0x4C)==f.c.stamp-1&&f.c.j.f.e.get(::Effects::entry+0x8C)==0x55667788,"outer failure leaves the unfinished larger cache unstamped");
  rf::check(f.c.j.f.e.get(Feedback::candidate+0xE0)==0&&f.c.j.f.e.get(Feedback::candidate+0xDC)==0&&f.c.j.f.e.get(Feedback::candidate+0xE4)==0,"completed compact zero precedes late failure without final Feedback result/reason publication");
 }
}
}
int main(){try{feedback_fmod_join::cases();std::cout<<"Feedback/fmod source joins: "<<reader_fmod_join::checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Feedback/fmod join after "<<reader_fmod_join::checks<<": "<<e.what()<<'\n';return 1;}}
