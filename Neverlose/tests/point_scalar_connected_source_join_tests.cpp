// Shared sparse physical fixture; all policy children enter production source.
#pragma push_macro("main")
#undef main
#define main scalar_trace_source_fixture_main
#include "point_scalar_trace_source_join_tests.cpp"
#undef main
#pragma pop_macro("main")
#include "fc/point_scalar_target_gate_shared_native.hpp"
#include "fc/point_scalar_factor_shared_native.hpp"
#include "fc/point_scalar_loss_shared_native.hpp"
#include "fc/point_scalar_exit_shared_native.hpp"
#include "fc/candidate_relation_shared_native.hpp"
namespace scalar_connected_fixture {
using namespace scalar_trace_source_fixture;
struct UnreachedRelation final:fc::CandidateRelationSharedNativeEffects,fc::CandidateEntryStateNativeData,fc::CandidateResourceCrtNativeEffects {
 [[noreturn]]static void unused(){throw Failure("unreached required relation dependency");}
 U tls_array_word_for_fs2c_load(U)override{unused();}
 void integer_virtual34_from_target(const Entry&,const View&,U,U)override{unused();}
 void network_virtual24_from_target(const Entry&,const View&,U,U)override{unused();}
 void index_virtual28_from_target(const Entry&,const View&,U,U)override{unused();}
 void find_variable_virtual40_from_target(const Entry&,const View&,U,U)override{unused();}
 void diagnostic_formatter_41bc0660(const Entry&,const View&)override{unused();}
 void register_atexit_41da7e9b(const Entry&,const View&)override{unused();}
 void thread_header_41da7c6a(const Entry&,const View&)override{unused();}
 void thread_footer_41da7ce4(const Entry&,const View&)override{unused();}
};
struct Connected;
struct Numeric final:fc::CandidateNativeFpInstructionBackend {
 Connected& s;fc::RuntimeMathFixtureFp ordinary;NativeFld32Fixture fld;std::vector<Request> requests;
 explicit Numeric(Connected& s):s(s){}
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request&,const View&)override;
};
struct Bindings final:fc::WrapperInstructionOperands {
 Joined& j;std::vector<U> sites;std::optional<U> missing;
 explicit Bindings(Joined& j):j(j){}
 U instruction_operand_word(U a)override{sites.push_back(a);if(missing==a)throw Failure("missing connected helper operand");switch(a){case 0x4137080F:return 0x120000;case 0x413708A9:return 0x130000;case 0x41370991:return 0x140000;case 0x41370A26:return 0x150000;case 0x413721AD:return 0x360000;case 0x413720BD:case 0x4137176A:return 0x380000;case 0x413719A3:return 0x390000;case 0x41371B08:return 0x4A0001;case 0x41371B4B:return 0x4A0002;case 0x41371BD0:return 0x4A0003;case 0x41371E9C:case 0x41372313:return 0x170000;default:return j.bindings.instruction_operand_word(a);}}
};
struct Primitives final:fc::PointScalarNativeEffects,fc::ScalarPrimaryTraceNativeEffects,fc::ScalarWithoutTargetTraceNativeEffects,fc::PointScalarTargetGateSharedNativeEffects,fc::PointScalarFactorSharedNativeEffects,fc::PointScalarLossSharedNativeEffects,fc::PointScalarExitSharedNativeEffects {
 Connected& s;explicit Primitives(Connected& s):s(s){}
 void finish(const Entry&,const View&,U=0,std::optional<U> eax = {},std::optional<U> result = {});
 void trace_primary_4136ffa0(const Entry&,const View&)override{throw Failure("completed Primary forbidden");}
 void trace_without_target_4136f1d0(const Entry&,const View&)override{throw Failure("completed WithoutTarget forbidden");}
 void target_gate_413724b0(const Entry&,const View&)override{throw Failure("completed Gate forbidden");}
 void factor_41370710(const Entry&,const View&)override{throw Failure("completed Factor forbidden");}
 void loss_41371d00(const Entry&,const View&)override{throw Failure("completed Loss forbidden");}
 void engine_virtual14_from_target(const Entry&,const View&,U,U)override;
 void engine_virtual0c_from_target(const Entry&,const View&,U,U)override;
 void pow_42032780(const Entry&,const View&)override;
 void integer_virtual34_from_target(const Entry&,const View&,U,U)override;
 void float_virtual30_from_target(const Entry&,const View&,U,U)override;
 void relation_41b70a30(const Entry&,const View&)override;
 void find_exit_413715b0(const Entry&,const View&)override;
 void trace_virtual00_from_target(const Entry&,const View&,U,U)override;
 void contents_virtual00_from_target(const Entry&,const View&,U,U)override;
 void class_virtual08_from_target(const Entry&,const View&,U,U)override;
 void client_check_from_target(const Entry&,const View&,U)override;
 void surface_virtual14_from_target(const Entry&,const View&,U,U)override;
 void actor_virtual28_from_target(const Entry&,const View&,U,U)override;
 void trace_virtual0c_from_target(const Entry&,const View&,U,U)override;
 void diagnostic_formatter_41bc0660(const Entry&,const View&)override{throw Failure("unreached connected formatter");}
 void register_atexit_41da7e9b(const Entry&,const View&)override{throw Failure("unreached connected atexit");}
 void entity_list_virtual0c_from_target(const Entry&,const View&,U,U)override;
 void entity_virtual278_from_target(const Entry&,const View&,U,U)override;
 void entity_index_virtual28_from_target(const Entry&,const View&,U,U)override;
 void entity_network_virtual24_from_target(const Entry&,const View&,U,U)override;
 void body_check_41b6ff10(const Entry&,const View&)override;
 void filter_virtual00_from_target(const Entry&,const View&,U,U)override;
};
struct Connected {
 Joined j;Numeric numeric;Bindings bindings;Primitives primitives;
 fc::PointScalarNativeComponents scalar;fc::ScalarPrimaryTraceNativeComponents primary;fc::PointScalarSourceNativeComponents primary_source;
 fc::ScalarWithoutTargetTraceNativeComponents without;fc::PointScalarTraceNativeComponents trace;
 fc::PointScalarTargetGateSharedNativeComponents gate;fc::PointScalarFactorSharedNativeComponents factor;fc::ScalarPrimaryTraceNativeComponents exit_primary;fc::PointScalarExitSharedNativeComponents exit;fc::PointScalarLossSharedNativeComponents loss;UnreachedRelation relation_unavailable;fc::CandidateRelationSharedNativeComponents relation;fc::PointScalarLossSourceNativeComponents loss_source;
 fc::PointScalarConnectedNativeComponents components;
 U primary_hit{},primary_fraction=0x3F000000,gate_factor=0x3F000000,factor_value=0x40800000,loss_frame{},gate_pow_count{},outer_pow_count{},factor_count{},exit_count{},exit_engine_count{},surface_count{},throw_site{};
 bool all_children{},origin_checks=true;std::vector<U> calls;
 std::function<void(const Entry&,Phase&,FpPhase&)> on_gate_pow;
 explicit Connected(U top=0x6000):j(top),numeric(*this),bindings(j),primitives(*this),
  scalar{j.c.common,j.c.tls,j.c.effects,primitives,j.c.effects,bindings,numeric},primary{j.c.common,primitives,bindings,numeric},primary_source{scalar,primary},without{j.c.common,j.c.tls,j.c.effects,primitives,bindings,numeric},trace{primary_source,without},gate{primitives,numeric,{}},factor{j.c.common,j.c.tls,j.c.effects,primitives,bindings,numeric},exit_primary{j.c.common,primitives,bindings,numeric},exit{j.c.common,primitives,bindings,numeric,exit_primary},loss{j.c.common,primitives,bindings,numeric},relation{j.c.common,relation_unavailable,relation_unavailable,relation_unavailable,bindings},loss_source{loss,exit,relation},components{trace,gate,factor,{},loss_source,{}}{
  auto& c=j.c;c.ray_fraction=0x3F400000;c.m.put(Case::context,Case::actor);c.m.put(Case::context+0xD4,Case::filter);c.m.put(Case::context+0x84,0x8123);c.m.put(0x360000,0x361000);c.m.put(0x361014,0x361114);c.m.put(0x380000,0x381000);c.m.put(0x381000,0x381100);c.m.put(0x390000,0x391000);c.m.put(0x39100C,0x39110C);
  c.m.put(0x4206CDF4,bits(0.25f));for(U n=0;n<4;++n)c.m.put(0x4206DB80+n*4,bits(4));
  c.m.put(0x42500A10,0);c.m.put(0x424FDD98,0);c.m.put(0x42500884,0);c.m.put(0x424FDDBC,0x200);c.m.put(0x42500850,0x400);c.m.put(Case::actor+0x200,3);c.m.byte(Case::actor+0x400,0);
  for(U receiver:{0x120000u,0x130000u,0x140000u,0x150000u,0x170000u}){c.m.put(receiver,receiver+0x1000);c.m.put(receiver+0x1030,receiver+0x1130);}
  for(const auto& row:std::array<std::pair<U,U>,10>{{{0x4206DB58,bits(0.75f)},{0x4206DB5C,bits(1.25f)},{0x4205A9F8,bits(2)},{0x4205AEB0,bits(3)},{0x4206CF04,bits(90)},{0x4206DB90,0x3D4CCCCD},{0x4206DB94,0x3E23D70A},{0x4206DB98,bits(3.75f)},{0x4206DB9C,bits(24)},{0x4206DBA0,0x3D2AAAAB}}})c.m.put(row.first,row.second);
  auto seed=[](fc::CandidateNativeFpInstructionOrigin& o,U pc,U n){o.virtual_instruction=pc;o.code_selector=std::uint16_t(0x43+n*8);o.data_selector=std::uint16_t(0x3B+n*8);o.x87_opcode=std::uint16_t(0x150+n);};seed(gate.origins.result_store,0x75300010,0);seed(components.factor_origins.body_result_store,0x75400010,1);seed(components.factor_origins.head_result_store,0x75400020,2);seed(components.factor_origins.result_load,0x75400030,3);for(U n=0;n<4;++n)seed(components.loss_origins.result_stores[n],0x75500010+n*0x10,4+n);
 }
 void run(bool traced=false){auto& c=j.c;if(traced)fc::fixture_scalar_baseline_native(c.parent,c.cpu,c.fp,c.flags,components,c.origins);else fc::calculate_point_scalar_4136df20_with_abi_baseline_ordinary(c.parent,c.cpu,c.fp,c.flags,components,c.origins);}
 bool requested(U site)const{return std::any_of(numeric.requests.begin(),numeric.requests.end(),[&](const Request& r){return r.origin.evidence_instruction==site;});}
 void prepare_loss(bool success){auto& c=j.c;c.m.put(Case::context+0x24,0);c.m.put(Case::context+0x28,0);c.m.byte(Case::context+0x19,1);c.m.put(Case::data+0x100,bits(3));c.m.put(Case::surface+0x58,bits(1));c.m.put(Case::surface+0x60,0);if(!success)c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Surface)c.store(e,Case::context+0x10,0);};}
};
fc::CandidateNativeFpInstructionEffects Numeric::prepare_instruction(const Request& r,const View& v){
 requests.push_back(r);const U site=r.origin.evidence_instruction;auto& c=s.j.c;
 if(r.opcode==Op::Fstp32||r.opcode==Op::Fld32){const fc::CandidateNativeFpInstructionOrigin* expected=nullptr;U token=0;
  if(site==0x413725F6){expected=&s.gate.origins.result_store;token=c.cpu.reg(R::Esp).read()+0x10;}
  else if(site==0x413708DD){expected=&s.components.factor_origins.body_result_store;token=c.cpu.reg(R::Ebp).read()-0x30;}
  else if(site==0x41370A53){expected=&s.components.factor_origins.head_result_store;token=c.cpu.reg(R::Ebp).read()-0x2C;}
  else if(site==0x41370AA6){expected=&s.components.factor_origins.result_load;token=c.cpu.reg(R::Ebp).read()-0x28;}
  else{constexpr std::array<U,4> sites{0x41371ECB,0x41371EFE,0x41372342,0x41372392};const auto it=std::find(sites.begin(),sites.end(),site);if(it!=sites.end()){const U n=U(it-sites.begin());expected=&s.components.loss_origins.result_stores[n];token=c.cpu.reg(R::Esp).read()+0x18-n*4;}}
  if(expected){if(s.origin_checks)check(r.origin.virtual_instruction==expected->virtual_instruction&&r.origin.code_selector==expected->code_selector&&r.origin.data_selector==expected->data_selector&&r.origin.x87_opcode==expected->x87_opcode&&r.origin.memory_token==token,"real connected child retains only its own genuine x87 origin and current token");return r.opcode==Op::Fld32?fld.prepare_instruction(r,v):ordinary.prepare_instruction(r,v);}
 }
 return s.j.numeric.prepare_instruction(r,v);
}
void Primitives::finish(const Entry& e,const View& before,U cleanup,std::optional<U> eax,std::optional<U> result){
 auto& c=s.j.c;const auto call=e.native().call;s.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"connected named primitive owns exact issued CALL word");
 if(call.instruction==s.throw_site){c.store(e,Case::context+0xD0,0x76543210);throw Failure("authored connected scalar primitive failure");}
 Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=call.entry_esp+4+cleanup;p.fs=0xABCD0000+U(call.phase.ordinal);if(eax)p.gp[U(R::Eax)]=*eax;
 FpPhase fp=c.fpin.initial;for(auto key:keys())if(index(key)<20)fp.fields[index(key)]=before.read_field(key,0,width(key));if(result)return_float(fp,*result);
 if(call.instruction==0x413725F1&&s.on_gate_pow)s.on_gate_pow(e,p,fp);p.stack=c.m.cells;c.input.phases.emplace(call.phase.ordinal,std::move(p));c.fpin.phases.emplace(call.phase.ordinal,std::move(fp));
}
void Primitives::engine_virtual14_from_target(const Entry& e,const View& v,U table,U target){
 const U parent_return=word(e.stack_bytes(e.reg(R::Ebp).read()+4,4));
 if(parent_return==0x41371841||parent_return==0x413718D2){auto& c=s.j.c;const U out=c.arg(e,3),ray=c.arg(e,0);++s.exit_engine_count;check(table==0x351000&&target==0x351114&&out==s.loss_frame+0x20,"Exit enters its own real Primary engine with actual Loss scratch output");check(word(e.native().storage.read_bytes(c.arg(e,2),4))==0x4206D2C4&&word(e.native().storage.read_bytes(c.arg(e,2)+4,4))==Case::actor,"Exit's actual Filter11 source publishes native vtable and actor before Primary");check(e.native().storage.read_bytes(ray+0x44,1)[0]==1,"Exit Primary constructs its own current point Ray");for(U n=0;n<3;++n){c.store(e,out+0xC+n*4,bits(float(n+1)));c.store(e,out+0x18+n*4,0);}c.store(e,out+0x2C,bits(0.5f));c.store(e,out+0x4C,0);const std::array<std::uint8_t,2> zero{},index{0xF9,0xFF};e.native().storage.write_bytes(out+0x36,zero);e.native().storage.write_bytes(out+0x42,zero);e.native().storage.write_bytes(out+0x40,index);finish(e,v,16);return;}
 auto& j=s.j;auto& c=j.c;++j.primary_count;const U out=c.arg(e,3),ray=c.arg(e,0);check(e.native().call.instruction==0x413700E6&&table==0x351000&&target==0x351114&&out==Case::context+0x44,"actual Primary engine receives current table/trace output");check(word(e.stack_bytes(e.reg(R::Ebp).read()+4,4))==0x4136E0A3&&e.native().storage.read_bytes(ray+0x44,1)[0]==1,"real Primary owns its physical Scalar continuation and Ray");
 if(s.all_children&&j.primary_count==2){s.primary_hit=Case::actor;j.fraction=0x3F400000;}
 c.store(e,out+0xC,bits(40));c.store(e,out+0x10,0);c.store(e,out+0x14,0);c.store(e,out+0x2C,s.primary_fraction);c.store(e,out+0x30,0);c.store(e,out+0x40,0x8123);c.store(e,out+0x44,1);c.store(e,out+0x4C,s.primary_hit);finish(e,v,16,0xAABBCCDD);
}
void Primitives::engine_virtual0c_from_target(const Entry& e,const View& v,U table,U target){
 auto& j=s.j;auto& c=j.c;++j.clip_count;const U out=c.arg(e,3),ray=c.arg(e,0);check(e.native().call.instruction==0x4136FC6F&&table==0x2A1000&&target==0x2A110C&&ray==j.child_frame+0xF0&&out==j.child_frame+0x10&&c.arg(e,2)==Case::actor,"actual Without engine receives source-owned current frame aliases");check(e.native().storage.read_bytes(ray+0x44,1)[0]==1,"Without source establishes actual point-Ray flag");
 for(U n=0;n<0x54;++n){const std::array<std::uint8_t,1>b{};e.native().storage.write_bytes(out+n,b);}c.store(e,out+0x2C,j.fraction);c.store(e,out+0x40,0x8123);c.store(e,out+0x44,1);finish(e,v,16);
}
void Primitives::pow_42032780(const Entry& e,const View& v){
 const bool gate=e.native().call.instruction==0x413725F1;if(gate){++s.gate_pow_count;check(word(e.stack_bytes(e.native().call.entry_esp+4,4))==0&&word(e.stack_bytes(e.native().call.entry_esp+8,4))==0x3FF00000,"real Gate separately widens base1 into actual double formal");check(word(e.stack_bytes(e.native().call.entry_esp+0x1C,4))==0x4136E159,"Gate pow retains Scalar continuation below its own actual scratch");}else{++s.outer_pow_count;check(e.native().call.instruction==0x4136E1AB||e.native().call.instruction==0x4136F034,"outer attenuation stays an exact named pow primitive");}finish(e,v,0,0xAABBCCDD,gate?s.gate_factor:bits(1));
}
void Primitives::integer_virtual34_from_target(const Entry&,const View&,U,U){throw Failure("unreached factor integer guard");}
void Primitives::float_virtual30_from_target(const Entry& e,const View& v,U table,U target){const auto site=e.native().call.instruction;auto& c=s.j.c;if(site==0x413708DA||site==0x41370A50){++s.factor_count;const U receiver=e.reg(R::Ecx).read();check(table==receiver+0x1000&&target==receiver+0x1130,"real Factor selects actual captured convar30 target");check(word(e.stack_bytes(e.reg(R::Ebp).read()+4,4))==0x4136F0F2,"Factor retains actual Scalar CALL return and caller-owned12bytes");finish(e,v,0,{},site==0x413708DA?bits(2):s.factor_value);}else{check(site==0x41371EC8||site==0x41371EFB||site==0x4137233F||site==0x4137237F,"Loss float primitive has one of four actual native CALLs");check(table==0x171000&&target==0x171130&&e.reg(R::Ecx).read()==0x170000,"Loss convar uses captured exact receiver/table/target");finish(e,v,0,{},bits(1));}(void)c;}
void Primitives::find_exit_413715b0(const Entry&,const View&){throw Failure("completed Exit forbidden");}
void Primitives::contents_virtual00_from_target(const Entry& e,const View& v,U table,U target){auto& c=s.j.c;const U exit_frame=e.native().call.entry_esp+16;const U out=word(e.stack_bytes(exit_frame+0x80,4));s.loss_frame=out-0x20;++s.exit_count;check(e.native().call.instruction==0x413717A1&&e.reg(R::Ecx).read()==0x380000&&table==0x381000&&target==0x381100&&c.arg(e,1)==0x4600400B&&c.arg(e,2)==0,"real Exit issues exact captured contents CALL and current mask/null formals");check(word(e.stack_bytes(exit_frame+0x74,4))==0x4137202E&&word(e.stack_bytes(exit_frame+0x78,4))==Case::context+0x50&&word(e.stack_bytes(exit_frame+0x7C,4))==Case::context+0x38,"Exit owns real Loss continuation and start/direction caller formals");check(word(e.stack_bytes(s.loss_frame+0x88,4))==0x4136E374,"Loss retains its real Scalar continuation below source-owned Exit frame");finish(e,v,12,0);}
void Primitives::class_virtual08_from_target(const Entry&,const View&,U,U){throw Failure("unreached connected Exit class");}
void Primitives::client_check_from_target(const Entry&,const View&,U){throw Failure("unreached connected Exit client");}
void Primitives::surface_virtual14_from_target(const Entry& e,const View& v,U table,U target){auto& c=s.j.c;if(e.native().call.instruction==0x4136E325){if(c.arg(e,0)!=0xFFFF8123u)throw Failure("connected parent surface index "+std::to_string(c.arg(e,0))+" after Primary "+std::to_string(s.j.primary_count));c.effects.surface_virtual14_from_target(e,v,table,target);return;}++s.surface_count;check(e.native().call.instruction==0x413721DF&&table==0x361000&&target==0x361114&&e.reg(R::Ecx).read()==0x360000&&c.arg(e,0)==0xFFFFFFF9,"real Loss sign-extends authored exit WORD into actual surface formal");finish(e,v,4,Case::surface);}
void Primitives::relation_41b70a30(const Entry&,const View&){throw Failure("unreached connected relation");}
void Primitives::trace_virtual00_from_target(const Entry&,const View&,U,U){throw Failure("unreached connected contents");}
void Primitives::actor_virtual28_from_target(const Entry& e,const View& v,U t,U p){s.j.c.effects.actor_virtual28_from_target(e,v,t,p);}
void Primitives::trace_virtual0c_from_target(const Entry& e,const View& v,U t,U p){s.j.c.effects.trace_virtual0c_from_target(e,v,t,p);}
void Primitives::entity_list_virtual0c_from_target(const Entry& e,const View& v,U t,U p){if(e.native().call.instruction==0x413719D1){check(t==0x391000&&p==0x39110C&&s.j.c.arg(e,0)==0,"Exit fallback entity lookup retains actual zero index");finish(e,v,4,0);return;}s.j.algorithms.entity_list_virtual0c_from_target(e,v,t,p);}
void Primitives::entity_virtual278_from_target(const Entry& e,const View& v,U t,U p){s.j.algorithms.entity_virtual278_from_target(e,v,t,p);}
void Primitives::entity_index_virtual28_from_target(const Entry& e,const View& v,U t,U p){s.j.algorithms.entity_index_virtual28_from_target(e,v,t,p);}
void Primitives::entity_network_virtual24_from_target(const Entry& e,const View& v,U t,U p){s.j.algorithms.entity_network_virtual24_from_target(e,v,t,p);}
void Primitives::body_check_41b6ff10(const Entry& e,const View& v){s.j.algorithms.body_check_41b6ff10(e,v);}
void Primitives::filter_virtual00_from_target(const Entry& e,const View& v,U t,U p){s.j.algorithms.filter_virtual00_from_target(e,v,t,p);}
void connected(){
 for(bool traced:{false,true}){
  {Connected s;s.j.c.m.byte(Case::context+0x1B,1);s.run(traced);s.j.c.normal();check(s.gate_pow_count==1&&s.requested(0x413725F6)&&s.j.c.result()==bits(50),"real Gate pow/FSTP changes scalar100 to50 and parent consumes native AL/RET32");check(s.j.c.m.peek(Case::context+0x20)==bits(50)&&s.j.primary_count==1&&s.j.clip_count==0,"active route enters real Primary and Gate without a completed decision callback");}
  {Connected s;s.primary_fraction=bits(1);s.j.fraction=bits(1);s.run(traced);s.j.c.normal();check(s.gate_pow_count==0&&s.requested(0x4136F15B)&&s.j.c.result()==bits(-1),"real fallback Gate stores literal failure when tracefraction equals1");}
  {Connected s;auto& c=s.j.c;c.m.byte(Case::context+0x1A,1);c.m.put(Case::context+4,Case::actor);s.primary_hit=Case::actor;s.j.fraction=0x3F400000;s.run(traced);c.normal();check(s.factor_count==2&&s.requested(0x41370AA6)&&c.result()==bits(400),"real Factor head4 returns ST0 through Scalar callerFSTP and direct multiplication100*4");check(s.requested(0x4136F0F5)&&s.requested(0x4137118C),"parent factor result and following actual adjustment retain separate source FLDs/FSTPs");}
  {Connected s;s.prepare_loss(false);s.run(traced);s.j.c.normal();check(s.requested(0x41371D18)&&s.exit_count==0&&s.j.c.result()==bits(-1),"real Loss passcount0 returns false through direct cookie/RET4 and Scalar literal failure");}
  {Connected s;s.prepare_loss(true);s.run(traced);s.j.c.normal();check(s.exit_count==1&&s.surface_count==1&&s.j.c.m.peek(Case::context+0x10)==3&&s.j.c.result()==0x429F5555,"real Loss numeric exit/surface policy writes79.666664 and Scalar honors returned AL/RET4");check(s.j.c.m.peek(Case::context+0x2C)==bits(1)&&s.j.c.m.peek(Case::context+0x30)==bits(2)&&s.j.c.m.peek(Case::context+0x34)==bits(3),"actual Loss publishes all three supplied endpoint words");}
  {Connected s;s.prepare_loss(true);s.all_children=true;auto& c=s.j.c;c.m.byte(Case::context+0x19,0);c.m.byte(Case::context+0x1A,1);c.m.put(Case::context+4,Case::actor);s.run(traced);c.normal();check(s.j.primary_count==2&&s.exit_count==1&&s.factor_count==2&&c.m.peek(c.frame+0x148)==bits(4)&&c.result()==c.m.peek(Case::context+0x20)&&number(c.result())>1,"combined path preserves live scalar policy and actual factor result through both iterations");check(s.requested(0x41371D18)&&s.requested(0x41370AA6),"one real Scalar path runs Gate, numeric Loss, second Primary/Without, Factor and actual adjustment before returning");}
 }
 check(coverage.contains(0x4136E154)&&coverage.contains(0x4136F0ED)&&coverage.contains(0x4136E36F)&&coverage.contains(0x4136F168),"connected parent reaches all three child CALLs and its physical RET20");
 for(U residue=0;residue<16;++residue){Connected s(0x6000+residue);s.prepare_loss(true);s.run();s.j.c.normal();check(s.exit_count==1&&s.j.c.result()==0x429F5555,"nested Loss physical cleanup and Scalar return survive every caller residue");}
 {Connected s;s.j.c.m.byte(Case::context+0x1B,1);s.on_gate_pow=[&](const Entry& e,Phase&,FpPhase&){s.j.c.store(e,Case::context+0x20,bits(80));};s.run();s.j.c.normal();check(s.j.c.result()==bits(40),"real Gate reads current pow-mutated scalar80 before multiplying and Scalar returns40");}
 {Connected s;s.j.c.m.byte(Case::context+0x1B,1);s.on_gate_pow=[](const Entry&,Phase&,FpPhase& p){put(p,{Field::X87ControlWord,0},0xB7F);const U top=(get(p,{Field::X87StatusWord,0})>>11)&7;auto& raw=p.fields[index({Field::X87PhysicalRegister,std::uint8_t(top)})];const W exact=0x8000008000000000ull;for(U n=0;n<8;++n)raw.bytes[n]=std::uint8_t(exact>>(n*8));raw.bytes[8]=0xFF;raw.bytes[9]=0x3F;};s.run();s.j.c.normal();check(s.j.c.result()==0x42C80002,"current exact extended pow return and x87 upward rounding flow through real Gate FSTP and Scalar FLD");}
 for(U site:{0x413725F1u,0x413708DAu,0x413717A1u,0x413721DFu}){Connected s;if(site==0x413725F1)s.j.c.m.byte(Case::context+0x1B,1);else if(site==0x413708DA){s.j.c.m.byte(Case::context+0x1A,1);s.j.c.m.put(Case::context+4,Case::actor);s.primary_hit=Case::actor;s.j.fraction=0x3F400000;}else s.prepare_loss(true);s.throw_site=site;rejected([&]{s.run();},"real child primitive failure propagates through connected Scalar");check(s.calls.back()==site&&s.j.c.m.peek(Case::context+0xD0)==0x76543210&&!s.requested(0x4136F15B),"actual failing child retains its prefix without Scalar final FLD/return");rejected([&]{(void)s.j.c.cpu.reg(R::Esp).read();},"failed child joint poisons shared CPU");rejected([&]{(void)s.j.c.fp.read_field({Field::Mxcsr,0},0,4);},"failed child joint poisons matching FP phase");if(site==0x413721DF)check(s.j.c.m.peek(s.loss_frame+0x2C)==bits(1)&&s.j.c.m.peek(Case::context+0x2C)==0,"exit scratch prefix survives without final endpoint publication");}
 for(U site:{0x41370991u,0x413721ADu}){Connected s;if(site==0x41370991){s.j.c.m.byte(Case::context+0x1A,1);s.j.c.m.put(Case::context+4,Case::actor);s.primary_hit=Case::actor;s.j.fraction=0x3F400000;}else s.prepare_loss(true);s.bindings.missing=site;rejected([&]{s.run();},"required child live operand has no whole-helper fallback");check(!s.requested(0x4136F15B)&&(site==0x41370991?s.factor_count==1:s.exit_count==1&&s.surface_count==0),"unavailable helper operand fails only after its reached native prefix");}
}
}
int main(){using namespace scalar_connected_fixture;try{connected();std::cout<<"Scalar complete helper joins: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Scalar connected after "<<checks<<": "<<e.what()<<'\n';return 1;}}
