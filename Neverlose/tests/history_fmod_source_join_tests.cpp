#pragma push_macro("main")
#undef main
#define main unused_history_fmod_entry_suite
#include "entry_fmod_source_join_tests.cpp"
#undef main
#pragma pop_macro("main")
#include "fc/candidate_history_shared_native.hpp"

namespace history_fmod_join_fixture {
using namespace lookup_fmod_join_fixture;
struct HistoryEffects final:fc::CandidateHistorySharedNativeEffects {
 [[noreturn]]static void unused(){throw Failure("whole History child callback forbidden");}
 void entry_test_413ffe80(const Entry&,const View&)override{unused();}
 void time_414f2d80(const Entry&,const View&)override{unused();}
 void construct_state_41b65ac0(const Entry&,const View&)override{unused();}
 void process_matrices_41b6d170(const Entry&,const View&)override{unused();}
 void formatter_41bc0660(const Entry&,const View&)override{unused();}
 void copy_4200c9a0(const Entry&,const View&)override{unused();}
 void register_atexit_41da7e9b(const Entry&,const View&)override{unused();}
 void entity_list_virtual0c_from_target(const Entry&,const View&,U,U)override{unused();}
 void actor_virtual278_from_target(const Entry&,const View&,U,U)override{unused();}
 void actor_index_virtual28_from_target(const Entry&,const View&,U,U)override{unused();}
};
struct EntryEffects final:fc::CandidateEntryTestSharedNativeEffects {
 Required& r;U time_calls{};explicit EntryEffects(Required& value):r(value){}
 void adjust_history_index_413341e0(const Entry& e,const View& v)override{r.c.effects.adjust_history_index_413341e0(e,v);}
 void find_history_4135f0e0(const Entry& e,const View& v)override{r.c.effects.find_history_4135f0e0(e,v);}
 void process_matrices_41b6d170(const Entry& e,const View& v)override{r.c.effects.process_matrices_41b6d170(e,v);}
 void formatter_41bc0660(const Entry& e,const View& v)override{r.c.effects.formatter_41bc0660(e,v);}
 void copy_4200c9a0(const Entry& e,const View& v)override{r.c.effects.copy_4200c9a0(e,v);}
 void register_atexit_41da7e9b(const Entry& e,const View& v)override{r.c.effects.register_atexit_41da7e9b(e,v);}
 void entity_list_virtual0c_from_target(const Entry& e,const View& v,U t,U p)override{r.c.effects.entity_list_virtual0c_from_target(e,v,t,p);}
 void actor_virtual278_from_target(const Entry& e,const View& v,U t,U p)override{r.c.effects.actor_virtual278_from_target(e,v,t,p);}
 void actor_index_virtual28_from_target(const Entry& e,const View& v,U t,U p)override{r.c.effects.actor_index_virtual28_from_target(e,v,t,p);}
 void integer_virtual34_from_target(const Entry& e,const View& v,U t,U p)override{r.c.effects.integer_virtual34_from_target(e,v,t,p);}
 void time_414f2d80(const Entry& e,const View& before)override{
  // An exact named returned phase only; no Time body is linked or adopted.
  ++time_calls;const auto call=e.native().call;auto& state=r.c.base.matrix;
  check(call.instruction==0x41400390&&word(e.stack_bytes(call.entry_esp,4))==0x41400395,"History's low option-byte clear reaches EntryTest's actual named time CALL");
  Phase phase;for(U n=0;n<8;++n)phase.gp[n]=e.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4;phase.gp[U(R::Eax)]=4;
  phase.fs=0xC0000000u+U(call.phase.ordinal);phase.site=call.instruction;
  FpPhase numerical=state.fpin.initial;for(auto key:keys())numerical.fields[index(key)]=before.read_field(key,0,width(key));
  phase.stack=state.m.regions.at(0x1000);state.inputs.phases.emplace(call.phase.ordinal,std::move(phase));state.fpin.phases.emplace(call.phase.ordinal,std::move(numerical));
 }
};
void history_cases(){
 for(U scenario=0;scenario<19;++scenario){
  const U q=0x6000+(scenario<16?scenario:0);Required r(q);EntryEffects effects(r);HistoryEffects unused;
  auto& state=r.c.base.matrix;auto& m=state.m;const U frame=((q-20)&~15u)-0x110;
  r.c.base.frame=frame-0x120;m.put(Joined::record+0xB4,0xFFFFFFFF);m.put(0x42508430,0);
  m.put(frame+0xF0,bits(1));m.put(frame+0xF4,0xAABBCC7F);
  state.cpu.define_register(R::Ecx,Joined::record);state.cpu.define_register(R::Esp,q);m.put(q,bits(1));m.put(q+4,0x11223344);
  const auto call=state.cpu.begin_call(0x413FD942,5);
  fc::CandidateEntryTestSharedNativeComponents entry_common{r.c.base.common,state.data,r.c.base.effects,effects,r.c.base.bindings,state.numeric};
  fc::CandidateEntryTestSourceNativeComponents index_entry{entry_common,r.c.base.index};
  fc::CandidateEntryTestMatrixNativeComponents matrix_entry{index_entry,state.components};
  fc::CandidateEntryTestConnectedNativeComponents entry{matrix_entry,r.lookup};
  fc::CandidateHistorySharedNativeComponents common{r.c.base.common,state.data,r.c.base.effects,state.effects,unused,r.c.base.bindings,state.numeric};
  fc::CandidateHistoryConnectedNativeComponents history{common,entry};
  if(scenario==16)r.origins.missing=0x4204885A;
  if(scenario==17)r.throw_checker=1;
  if(scenario==18)m.missing=Joined::history+0x24;
  if(scenario>=16){
   rejected([&]{fc::prepare_candidate_history_entry_with_abi_baseline_ordinary(call,state.cpu,state.fp,state.flags,history,r.fmod);},"reached late child failure escapes every required History ancestor");
   check(r.checker_calls==1&&m.peek(Joined::context+0xEE4)==Case::actor&&m.peek(Joined::context+0xF40)==Joined::history+56,"History retains real nested actor and generated descriptor prefixes");
   check(r.c.base.processes.empty()&&r.c.base.copies.empty(),"failed source chain never invokes whole-child substitutes or later matrices");
   if(scenario==18){r.generated();check(m.peek(Joined::record+0xB4)==10,"late record input follows the completed remainder and generation stores");}
   else check(r.parent_stores.empty()&&m.peek(Joined::record+0xB4)==0xFFFFFFFF,"failed child precedes parent result and generation publication");
   continue;
  }
  fc::prepare_candidate_history_entry_with_abi_baseline_ordinary(call,state.cpu,state.fp,state.flags,history,r.fmod);
  r.generated();
  check(state.cpu.reg(R::Esp).read()==q+8&&state.cpu.reg(R::Ebp).read()==0x44444444&&state.cpu.reg(R::Ebx).read()==0x11111111&&state.cpu.reg(R::Esi).read()==0x22222222&&state.cpu.reg(R::Edi).read()==0x33333333,"real child RETs return to History's physical saves and RET8");
  check(state.cpu.exception_chain_head()==Case::fs&&state.cpu.reg(R::Eax).read()==Case::fs,"History restores its saved FS0 after the actual generated math chain");
  check(m.peek(frame+0xF4)==0xAABBCC00&&effects.time_calls==1,"only the real low option byte changes before the authored named time phase");
  check(r.c.base.processes.size()==5&&r.c.base.copies.size()==5,"required History route retains real index, lookup and five matrix bodies");
 }
}
}
int main(){using namespace history_fmod_join_fixture;try{history_cases();std::cout<<"History/fmod source join: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"History/fmod source join after "<<checks<<": "<<e.what()<<'\n';return 1;}}
