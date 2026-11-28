// Reusable SourceCase for the Cache/Reader integration suite. Existing ordinary
// parent-policy cases retain their own explicit legacy-boundary API.
#pragma push_macro("main")
#undef main
#define main update_ordinary_fixture_main
#include "target_feedback_update_native_tests.cpp"
#undef main
#pragma pop_macro("main")
#include "fc/candidate_feedback_bounds_native.hpp"
#include "fc/candidate_history_shared_native.hpp"
#include "fc/candidate_vector_rotation_native.hpp"
#include "fc/point_scalar_armor_native.hpp"
#include "native_fld32_fixture.hpp"
#include "native_cmpneqss_fixture.hpp"
#include "native_rsqrtss_fixture.hpp"
namespace update_source_native_fixture {
using namespace update_native_fixture;
struct SourceCase;
struct Numeric final:fc::CandidateNativeFpInstructionBackend {
 Case& c;NativeFld32Fixture fld;NativeCmpNeqSsFixture neq;NativeRsqrtssFixture rsqrt;std::vector<Request> requests;
 explicit Numeric(Case& c):c(c){}
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{requests.push_back(r);if(r.opcode==Op::Fld32)return fld.prepare_instruction(r,v);if(r.opcode==Op::CmpNeqSs)return neq.prepare_instruction(r,v);if(r.opcode==Op::Rsqrtss)return rsqrt.prepare_instruction(r,v);return c.backend.prepare_instruction(r,v);}
};
struct Bindings final:fc::WrapperInstructionOperands {std::vector<U> sites;U instruction_operand_word(U a)override{sites.push_back(a);check(a==0x412F701E,"real bounds reaches only model-info operand in this fixture");return 0x302000;}};
struct Algorithms final:fc::CandidateFeedbackBoundsNativeEffects,fc::CandidateVectorRotationNativeEffects,fc::CandidateHistorySharedNativeEffects,fc::PointScalarNativeEffects,fc::PointScalarArmorNativeEffects {
 SourceCase& s;explicit Algorithms(SourceCase& s):s(s){}
 void finish(const Entry&,const View&,U eax,U cleanup=0);
 void object_virtual14_from_target(const Entry&,const View&,U,U)override;
 void model_virtual20_from_target(const Entry&,const View&,U,U)override;
 void model_info_virtual80_from_target(const Entry&,const View&,U,U)override;
 void trace_primary_4136ffa0(const Entry&,const View&)override;
 void target_gate_413724b0(const Entry&,const View&)override;
 void sin_420338d0(const Entry&,const View&)override{throw Failure("unreached rotation sine");}
 void cos_42030390(const Entry&,const View&)override{throw Failure("unreached rotation cosine");}
 void entry_test_413ffe80(const Entry&,const View&)override{throw Failure("History source must take its real sentinel return");}
 void time_414f2d80(const Entry&,const View&)override{throw Failure{};}
 void construct_state_41b65ac0(const Entry&,const View&)override{throw Failure{};}
 void process_matrices_41b6d170(const Entry&,const View&)override{throw Failure{};}
 void formatter_41bc0660(const Entry&,const View&)override{throw Failure{};}
 void copy_4200c9a0(const Entry&,const View&)override{throw Failure{};}
 void register_atexit_41da7e9b(const Entry&,const View&)override{throw Failure{};}
 void entity_list_virtual0c_from_target(const Entry&,const View&,U,U)override{throw Failure{};}
 void actor_virtual278_from_target(const Entry&,const View&,U,U)override{throw Failure{};}
 void actor_index_virtual28_from_target(const Entry&,const View&,U,U)override{throw Failure{};}
 void trace_without_target_4136f1d0(const Entry&,const View&)override{throw Failure{};}
 void loss_41371d00(const Entry&,const View&)override{throw Failure{};}
 void factor_41370710(const Entry&,const View&)override{throw Failure{};}
 void pow_42032780(const Entry&,const View&)override{throw Failure{};}
 void actor_virtual28_from_target(const Entry&,const View&,U,U)override{throw Failure{};}
 void surface_virtual14_from_target(const Entry&,const View&,U,U)override{throw Failure{};}
 void trace_virtual0c_from_target(const Entry&,const View&,U,U)override{throw Failure{};}
 void diagnostic_formatter_41bc0660(const Entry&,const View&)override{throw Failure{};}
 void actor_virtual24_from_target(const Entry&,const View&,U,U)override{throw Failure{};}
};
struct ParentEffects final:fc::TargetFeedbackUpdateNativeEffects {
 Case& c;explicit ParentEffects(Case& c):c(c){}
 void history_413f3ac0(const Entry&,const View&)override{throw Failure("completed History callback forbidden on modern Update");}
 void bounds_412f6f30(const Entry&,const View&)override{throw Failure("completed Bounds callback forbidden on modern Update");}
 void scalar_4136df20(const Entry&,const View&)override{throw Failure("completed Scalar callback forbidden on modern Update");}
 void resource_41b68fe0(const Entry&,const View&)override{throw Failure("completed actor-resource callback forbidden on modern Update");}
 void trace_virtual14_from_target(const Entry& e,const View& v,U t,U p)override{c.effects.trace_virtual14_from_target(e,v,t,p);}
 void fmod_42031040(const Entry& e,const View& v)override{c.effects.fmod_42031040(e,v);}
};
struct SourceCase {
 static constexpr U receiver=0x310000,model=0x320000,header=0x330000,record=header+0x500,scalar_data=0x340000;
 Case& c;Numeric numeric;Bindings bindings;Algorithms algorithms;ParentEffects parent_effects;
 fc::CandidateVectorRotationNativeComponents rotation;fc::CandidateFeedbackBoundsNativeComponents bounds;
 fc::CandidateHistorySharedNativeComponents history;fc::PointScalarNativeComponents scalar;
 fc::TargetFeedbackUpdateNativeComponents common;fc::TargetFeedbackUpdateSourceNativeComponents components;
 U model_result=model,gate_count{},primary_count{};std::vector<U> child_calls,bounds_parents;U throw_site{};bool positive;
 explicit SourceCase(Case& c,bool positive=true):c(c),numeric(c),algorithms(*this),parent_effects(c),rotation{algorithms,numeric,{}},bounds{c.common,c.resource_data,c.effects,algorithms,algorithms,rotation,bindings,numeric},history{c.common,c.resource_data,c.effects,c.effects,algorithms,bindings,numeric},scalar{c.common,c.resource_data,c.effects,algorithms,algorithms,bindings,numeric},common{c.common,parent_effects,c.effects,c.transform,c.operands,numeric,c.resource_components},components{common,bounds,history,scalar,{}},positive(positive){
  c.backend.observer={};c.resource_valid=scalar_data;c.m.put(Case::entry+0xB4,0x7FFFFFFF);
  c.m.put(Case::object,0x301000);c.m.put(0x301014,0x301114);c.m.put(receiver,0x311000);c.m.put(0x311020,0x311120);c.m.put(0x302000,0x303000);c.m.put(0x303080,0x303180);
  c.m.put(0x424F46DC,0);c.m.put(0x424F4ABC,0x200);c.m.put(Case::object+0x200,0);
  c.m.put(header+0xAC,1);c.m.put(header+0xB0,0x400);c.m.put(header+0x404,1);c.m.put(header+0x408,0x100);
  for(U n=0;n<0x44;++n)c.m.byte(record+n,0);c.m.put(record+0x30,0);for(U n=0;n<3;++n){c.m.put(record+8+n*4,bits(-float(n+1)));c.m.put(record+0x14+n*4,bits(float(n+1)));}
  for(U n=0;n<0x180;++n)c.m.byte(scalar_data+n,0);c.m.put(scalar_data+0xF0,positive?10:0);c.m.put(scalar_data+0x10C,bits(100));c.m.put(scalar_data+0x110,bits(1));c.m.put(0x4205ABC0,bits(-1));
  for(U call=0;call<2;++call)for(U site=0;site<5;++site){auto& o=components.scalar_origins[call].memory_instructions[site];o.virtual_instruction=0x74300000+call*0x100+site*0x10;o.code_selector=std::uint16_t(0x43+call);o.data_selector=std::uint16_t(0x3B+call);o.x87_opcode=std::uint16_t(0x170+site);}
 }
 void run(){fc::update_target_feedback_413fd8f0_with_abi_baseline_ordinary(c.parent,c.cpu,c.fp,c.flags,components,c.origins);}
};
void Algorithms::finish(const Entry& e,const View& before,U eax,U cleanup){
 auto& c=s.c;const auto call=e.native().call;s.child_calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"recovered helper reaches exact named physical CALL");
 if(call.instruction==s.throw_site){c.store(e,SourceCase::scalar_data+0x140,0x76543210);throw Failure("authored connected helper failure");}
 Phase phase;for(U n=0;n<8;++n)phase.gp[n]=e.reg(R(n)).read();phase.gp[U(R::Eax)]=eax;phase.gp[U(R::Esp)]=call.entry_esp+4+cleanup;phase.fs=0xABCD0000+U(call.phase.ordinal);
 FpPhase numeric=c.fpin.initial;for(auto key:keys())if(index(key)<20)numeric.fields[index(key)]=before.read_field(key,0,width(key));phase.stack=c.m.cells;c.input.phases.emplace(call.phase.ordinal,std::move(phase));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
}
void Algorithms::object_virtual14_from_target(const Entry& e,const View& v,U table,U target){auto& c=s.c;check(table==0x301000&&target==0x301114&&e.reg(R::Ecx).read()==Case::object,"Bounds actual object virtual14 input");const U return_word=word(e.stack_bytes(e.reg(R::Ebp).read()+4,4));s.bounds_parents.push_back(return_word);if(s.bounds_parents.size()==1){check(return_word==0x413FD9EB,"first Bounds source owns actual parent continuation");c.frame=e.reg(R::Ebx).read()-0x210;c.bp=word(e.stack_bytes(e.reg(R::Ebp).read(),4));}finish(e,v,SourceCase::receiver);}
void Algorithms::model_virtual20_from_target(const Entry& e,const View& v,U table,U target){check(table==0x311000&&target==0x311120&&e.reg(R::Ecx).read()==SourceCase::receiver,"Bounds actual model virtual20 input");finish(e,v,s.model_result);}
void Algorithms::model_info_virtual80_from_target(const Entry& e,const View& v,U table,U target){check(table==0x303000&&target==0x303180&&e.reg(R::Ecx).read()==0x302000&&s.c.arg(e,0)==SourceCase::model,"Bounds actual model-info captured target and physical model");finish(e,v,SourceCase::header,4);}
void Algorithms::trace_primary_4136ffa0(const Entry& e,const View& v){auto& c=s.c;++s.primary_count;const U context=c.arg(e,4)-0x44;check(context==c.frame+0xD0&&c.arg(e,0)==context+0x2C&&c.arg(e,2)==0x0600400B,"real Scalar source issues physical primary trace from Update inline context");c.store(e,context+0x90,0);c.store(e,context+0x70,bits(0.5f));finish(e,v,0);}
void Algorithms::target_gate_413724b0(const Entry& e,const View& v){auto& c=s.c;++s.gate_count;check(e.reg(R::Ecx).read()==c.frame+0xD0,"real Scalar gate owns current inline context");c.store(e,SourceCase::scalar_data+0xF0,0);finish(e,v,1,32);}
void connected(){
 for(bool positive:{false,true}){Case c(false);SourceCase source(c,positive);source.run();c.normal();check(c.scalar_count==0&&c.bounds_count==0&&c.calls.front()==0x41B690E9,"whole Scalar/Bounds/History callbacks remain unused");check(source.bounds_parents.size()>=2&&source.gate_count==U(positive)&&source.primary_count==U(positive),"real helpers perform source decisions from actual current resource data");check(c.m.peek(Case::entry+0x48)==(positive?2u:1u),"actual scalar10 then0 or both0 produces literal final update action");std::vector<Request> loads;for(const auto& r:source.numeric.requests)if(r.origin.evidence_instruction==0x4136F15B)loads.push_back(r);check(loads.size()==2,"both actual Scalar entries return through genuine FLD32");for(U n=0;n<2;++n)check(loads[n].origin.virtual_instruction==0x74300040+n*0x100&&loads[n].origin.code_selector==std::uint16_t(0x43+n)&&loads[n].origin.data_selector==std::uint16_t(0x3B+n),"two scalar children retain distinct genuine metadata");}
 {Case c(false);SourceCase source(c);source.throw_site=0x412F6FA1;rejected([&]{source.run();},"real child primitive failure propagates through modern parent");check(c.m.peek(SourceCase::scalar_data+0x140)==0x76543210&&c.m.peek(Case::entry+0x48)==0,"child failure retains physical prefix without completing Update");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"failed child joint poisons shared CPU");}
}
}
int main(){using namespace update_source_native_fixture;try{connected();std::cout<<"Update recovered source joins: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Update recovered source joins after "<<checks<<": "<<e.what()<<'\n';return 1;}}
