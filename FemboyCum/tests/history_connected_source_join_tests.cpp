// Reuse authored source-connected EntryTest and Matrix primitive data.
#define main unused_history_connected_entry_fixture
#include "entry_connected_source_join_tests.cpp"
#undef main
#include "fc/candidate_history_shared_native.hpp"
namespace history_connected_join_fixture {
using namespace entry_connected_join_fixture;
struct HistoryEffects final:fc::CandidateHistorySharedNativeEffects {
 [[noreturn]]static void unused(){throw Failure("connected History reached a complete-child callback");}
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
 Connected& c;U time_calls{};explicit EntryEffects(Connected& value):c(value){}
 void adjust_history_index_413341e0(const Entry& e,const View& v)override{c.effects.adjust_history_index_413341e0(e,v);}
 void find_history_4135f0e0(const Entry& e,const View& v)override{c.effects.find_history_4135f0e0(e,v);}
 void process_matrices_41b6d170(const Entry& e,const View& v)override{c.effects.process_matrices_41b6d170(e,v);}
 void formatter_41bc0660(const Entry& e,const View& v)override{c.effects.formatter_41bc0660(e,v);}
 void copy_4200c9a0(const Entry& e,const View& v)override{c.effects.copy_4200c9a0(e,v);}
 void register_atexit_41da7e9b(const Entry& e,const View& v)override{c.effects.register_atexit_41da7e9b(e,v);}
 void entity_list_virtual0c_from_target(const Entry& e,const View& v,U t,U p)override{c.effects.entity_list_virtual0c_from_target(e,v,t,p);}
 void actor_virtual278_from_target(const Entry& e,const View& v,U t,U p)override{c.effects.actor_virtual278_from_target(e,v,t,p);}
 void actor_index_virtual28_from_target(const Entry& e,const View& v,U t,U p)override{c.effects.actor_index_virtual28_from_target(e,v,t,p);}
 void integer_virtual34_from_target(const Entry& e,const View& v,U t,U p)override{c.effects.integer_virtual34_from_target(e,v,t,p);}
 void time_414f2d80(const Entry& e,const View& before)override{
  ++time_calls;const auto call=e.native().call;
  check(call.instruction==0x41400390&&word(e.stack_bytes(call.entry_esp,4))==0x41400395,"History clears the actual option byte before EntryTest's named time CALL");
  Phase out;for(U n=0;n<8;++n)out.gp[n]=e.reg(R(n)).read();out.gp[U(R::Esp)]=call.entry_esp+4;out.gp[U(R::Eax)]=4;out.fs=0xC0000000u+U(call.phase.ordinal);out.site=call.instruction;
  FpPhase numerical=c.base.matrix.fpin.initial;for(auto key:keys())if(index(key)<20)numerical.fields[index(key)]=before.read_field(key,0,width(key));out.stack=c.base.matrix.m.regions.at(0x1000);c.base.matrix.inputs.phases.emplace(call.phase.ordinal,std::move(out));c.base.matrix.fpin.phases.emplace(call.phase.ordinal,std::move(numerical));
 }
};
void connected(){
 for(U scenario=0;scenario<17;++scenario){
  const U q=0x6000+(scenario<16?scenario:0);Connected c(q);EntryEffects effects(c);HistoryEffects unused;
  auto& matrix=c.base.matrix;auto& m=matrix.m;const U frame=((q-20)&~15u)-0x110;
  c.base.frame=frame-0x120;m.put(Joined::record+0xB4,0xFFFFFFFF);m.put(0x42508430,0);m.put(frame+0xF0,bits(1));m.put(frame+0xF4,0xAABBCC7F);
  matrix.cpu.define_register(R::Ecx,Joined::record);matrix.cpu.define_register(R::Esp,q);m.put(q,bits(1));m.put(q+4,0x11223344);
  const auto call=matrix.cpu.begin_call(0x413FD942,5);
  fc::CandidateEntryTestSharedNativeComponents entry_common{c.base.common,matrix.data,c.base.effects,effects,c.base.bindings,matrix.numeric};
  fc::CandidateEntryTestSourceNativeComponents index_entry{entry_common,c.base.index};
  fc::CandidateEntryTestMatrixNativeComponents matrix_entry{index_entry,matrix.components};
  fc::CandidateEntryTestConnectedNativeComponents entry{matrix_entry,c.lookup};
  fc::CandidateHistorySharedNativeComponents common{c.base.common,matrix.data,c.base.effects,matrix.effects,unused,c.base.bindings,matrix.numeric};
  fc::CandidateHistoryConnectedNativeComponents history{common,entry};
  if(scenario==16){c.throw_site=0x4135F3E5;rejected([&]{fc::prepare_candidate_history_entry_with_abi_baseline_ordinary(call,matrix.cpu,matrix.fp,matrix.flags,history);},"native lookup failure escapes both recovered ancestors");check(m.peek(Joined::context+0xEFC)==0x76543210&&c.base.processes.empty(),"nested lookup failure retains its publication prefix before any matrix child");rejected([&]{(void)matrix.cpu.reg(R::Esp).read();},"nested lookup failure poisons shared CPU");rejected([&]{(void)matrix.fp.read_field({Field::Mxcsr,0},0,4);},"nested lookup failure poisons shared FP");rejected([&]{(void)matrix.flags.read(1);},"nested lookup failure poisons shared conditions");continue;}
  fc::prepare_candidate_history_entry_with_abi_baseline_ordinary(call,matrix.cpu,matrix.fp,matrix.flags,history);
  check(matrix.cpu.reg(R::Esp).read()==q+8&&matrix.cpu.reg(R::Ebp).read()==0x44444444&&matrix.cpu.reg(R::Ebx).read()==0x11111111&&matrix.cpu.reg(R::Esi).read()==0x22222222&&matrix.cpu.reg(R::Edi).read()==0x33333333,"History physical saves and RET8 survive the nested source graph");
  check(matrix.cpu.reg(R::Eax).read()==Case::fs&&matrix.cpu.exception_chain_head()==Case::fs,"History restores its actual saved FS0 after all nested returns");
  check(m.peek(frame+0xF4)==0xAABBCC00&&m.peek(frame+0xF0)==bits(1)&&effects.time_calls==1,"only History's low option byte changes before its real entry child");
  check(c.calls==std::vector<U>{0x4135F393,0x4135F3CE,0x4135F3E5}&&c.base.processes.size()==5&&c.base.copies.size()==5,"History source reaches real index, lookup and all five matrix children");
  for(U bank=0;bank<5;++bank)for(U n=0;n<3;++n)check(m.peek(Joined::record+0x78C0+bank*0x1800+n*48+0x2C)==bits(float(10+n*10)-14),"nested source graph produces literal corrected matrix banks");
 }
}
}
int main(){try{history_connected_join_fixture::connected();std::cout<<"History connected source join: "<<matrix_shared_fixture::checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"History connected source join: "<<e.what()<<" after "<<matrix_shared_fixture::checks<<" checks\n";return 1;}}
