// Reuse authored sparse storage/physical phases, not completed trace policy.
#pragma push_macro("main")
#undef main
#define main scalar_ordinary_fixture_main
#include "point_scalar_native_tests.cpp"
#undef main
#pragma pop_macro("main")
#include "fc/scalar_primary_trace_native.hpp"
#include "fc/scalar_without_target_trace_native.hpp"
#include "native_rsqrtps_fixture.hpp"
#include "native_cmple_fixture.hpp"
namespace scalar_trace_source_fixture {
using namespace scalar_native_fixture;
struct Joined;
struct Numeric final:fc::CandidateNativeFpInstructionBackend {
 Case& c;NativeRsqrtpsFixture rsqrt;NativeCmpLeFixture le;
 explicit Numeric(Case& c):c(c){}
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{
  if(r.opcode==Op::Rsqrtps)return rsqrt.prepare_instruction(r,v);
  if(r.opcode==Op::CmpLePs||r.opcode==Op::CmpLeSs)return le.prepare_instruction(r,v);
  return c.backend.prepare_instruction(r,v);
 }
};
struct Bindings final:fc::WrapperInstructionOperands {
 Case& c;std::vector<U> sites;std::optional<U> missing;
 explicit Bindings(Case& c):c(c){}
 U instruction_operand_word(U a)override{
  sites.push_back(a);if(missing==a)throw Failure("missing required trace operand");
  if(a==0x413700B2)return 0x350000;
  if(a==0x4136F566)return 0x260000;
  if(a==0x4136FC30)return 0x2A0000;
  return c.operands.instruction_operand_word(a);
 }
};
enum class Child {List,Class,Index,Network,Body,Filter,Clip};
struct Algorithms final:fc::PointScalarNativeEffects,fc::ScalarPrimaryTraceNativeEffects,fc::ScalarWithoutTargetTraceNativeEffects {
 Joined& j;explicit Algorithms(Joined& j):j(j){}
 void trace_primary_4136ffa0(const Entry&,const View&)override{throw Failure("completed Primary callback forbidden");}
 void trace_without_target_4136f1d0(const Entry&,const View&)override{throw Failure("completed WithoutTarget callback forbidden");}
 void engine_virtual14_from_target(const Entry&,const View&,U,U)override;
 void child(Child,const Entry&,const View&,U=0,U=0);
 void entity_list_virtual0c_from_target(const Entry& e,const View& v,U t,U p)override{child(Child::List,e,v,t,p);}
 void entity_virtual278_from_target(const Entry& e,const View& v,U t,U p)override{child(Child::Class,e,v,t,p);}
 void entity_index_virtual28_from_target(const Entry& e,const View& v,U t,U p)override{child(Child::Index,e,v,t,p);}
 void entity_network_virtual24_from_target(const Entry& e,const View& v,U t,U p)override{child(Child::Network,e,v,t,p);}
 void body_check_41b6ff10(const Entry& e,const View& v)override{child(Child::Body,e,v);}
 void filter_virtual00_from_target(const Entry& e,const View& v,U t,U p)override{child(Child::Filter,e,v,t,p);}
 void engine_virtual0c_from_target(const Entry& e,const View& v,U t,U p)override{child(Child::Clip,e,v,t,p);}
 void target_gate_413724b0(const Entry&,const View&)override;
 void loss_41371d00(const Entry& e,const View& v)override;
 void factor_41370710(const Entry& e,const View& v)override;
 void pow_42032780(const Entry& e,const View& v)override;
 void actor_virtual28_from_target(const Entry& e,const View& v,U t,U p)override;
 void surface_virtual14_from_target(const Entry& e,const View& v,U t,U p)override;
 void trace_virtual0c_from_target(const Entry& e,const View& v,U t,U p)override;
 void diagnostic_formatter_41bc0660(const Entry&,const View&)override{throw Failure("unreached trace formatter");}
 void register_atexit_41da7e9b(const Entry&,const View&)override{throw Failure("unreached trace atexit");}
};
struct Joined {
 Case c;Numeric numeric;Bindings bindings;Algorithms algorithms;
 fc::PointScalarNativeComponents common;fc::ScalarPrimaryTraceNativeComponents primary;
 fc::PointScalarSourceNativeComponents source;fc::ScalarWithoutTargetTraceNativeComponents without;
 fc::PointScalarTraceNativeComponents components;
 U primary_count{},clip_count{},list_count{},child_bp{},child_frame{},saved_fs{},fraction=0x3E800000,throw_site{};bool expect_publish=true;
 std::vector<U> child_calls;std::function<void(const Entry&,Phase&,FpPhase&)> on_clip;
 explicit Joined(U q=0x6000):c(false,q),numeric(c),bindings(c),algorithms(*this),
  common{c.common,c.tls,c.effects,algorithms,c.effects,bindings,numeric},
  primary{c.common,algorithms,bindings,numeric},source{common,primary},
  without{c.common,c.tls,c.effects,algorithms,bindings,numeric},components{source,without}{
  c.m.byte(Case::context+0x1B,0);c.m.put(Case::context+0x28,0);
  c.m.put(0x350000,0x351000);c.m.put(0x351014,0x351114);c.m.put(0x42262700,0xA1B2C3D4);
  c.m.put(0x260000,0x261000);c.m.put(0x26100C,0x26110C);
  c.m.put(Case::actor+0x300,bits(20));c.m.put(Case::actor+0x304,0);c.m.put(Case::actor+0x308,0);
  c.m.put(0x230278,0x230378);c.m.put(Case::filter,0x290000);c.m.put(0x290000,0x290100);
  c.m.put(0x2A0000,0x2A1000);c.m.put(0x2A100C,0x2A110C);c.m.put(0x250018,1);
  for(U n=0;n<0x300;++n)c.m.byte(0x7FFE0000+n,0);
  for(U n=0;n<4;++n){c.m.put(0x4205A540+n*4,0x7FFFFFFF);c.m.put(0x4206CE60+n*4,0xBF000000);c.m.put(0x4206CE70+n*4,0xC0400000);c.m.put(0x4206CE80+n*4,0x00800000);}
 }
 void finish(const Entry& e,const View& before,U cleanup=0,std::optional<U> eax={},bool clip=false){
  const auto call=e.native().call;child_calls.push_back(call.instruction);
  check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"joined primitive has issued physical CALL word");
  if(call.instruction==throw_site){c.store(e,Case::actor+0x480,0x76543210);throw Failure("authored joined trace failure");}
  Phase phase;for(U n=0;n<8;++n)phase.gp[n]=e.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4+cleanup;phase.fs=0xABCD0000+U(call.phase.ordinal);if(eax)phase.gp[U(R::Eax)]=*eax;
  FpPhase fp=c.fpin.initial;for(auto k:keys())if(index(k)<20)fp.fields[index(k)]=before.read_field(k,0,width(k));
  if(clip&&on_clip)on_clip(e,phase,fp);phase.stack=c.m.cells;c.input.phases.emplace(call.phase.ordinal,std::move(phase));c.fpin.phases.emplace(call.phase.ordinal,std::move(fp));
 }
 void run(bool traced=false){if(traced)fc::fixture_scalar_baseline_native(c.parent,c.cpu,c.fp,c.flags,components,c.origins);else fc::calculate_point_scalar_4136df20_with_abi_baseline_ordinary(c.parent,c.cpu,c.fp,c.flags,components,c.origins);}
};
void Algorithms::engine_virtual14_from_target(const Entry& e,const View& v,U table,U target){
 auto& c=j.c;const U ray=c.arg(e,0),out=c.arg(e,3);++j.primary_count;
 check(e.native().call.instruction==0x413700E6&&table==0x351000&&target==0x351114&&e.reg(R::Ecx).read()==0x350000,"joined Primary enters exact captured engine14");
 check(out==Case::context+0x44&&c.arg(e,1)==0x4600400B&&c.arg(e,2)==Case::filter,"Primary receives actual Scalar formals");
 check(word(e.stack_bytes(e.reg(R::Ebp).read()+4,4))==0x4136E0A3&&e.native().storage.read_bytes(ray+0x44,1)[0]==1,"real Primary owns frame/return and source-created Ray");
 c.store(e,out+0xC,bits(40));c.store(e,out+0x10,0);c.store(e,out+0x14,0);c.store(e,out+0x2C,bits(0.5f));c.store(e,out+0x30,0);c.store(e,out+0x4C,0);j.finish(e,v,16,0xAABBCCDD);
}
void Algorithms::child(Child which,const Entry& e,const View& v,U table,U target){
 auto& c=j.c;const auto call=e.native().call;U cleanup=0;std::optional<U> eax;
 switch(which){
 case Child::List:{++j.list_count;j.child_bp=e.reg(R::Ebp).read();j.child_frame=e.reg(R::Esi).read();j.saved_fs=word(e.stack_bytes(j.child_frame+0x160,4));
  check(call.instruction==0x4136F591&&table==0x261000&&target==0x26110C&&e.reg(R::Ecx).read()==0x260000&&c.arg(e,0)==1,"real Without enumerates exact first physical index");
  check(word(e.stack_bytes(j.child_bp+4,4))==0x4136EA8C&&word(e.stack_bytes(j.child_bp+8,4))==Case::context+0x2C&&word(e.stack_bytes(j.child_bp+12,4))==c.frame+0x10,"Without owns actual Scalar continuation and start/end arguments");
  check(word(e.stack_bytes(j.child_bp+16,4))==0x4600400B&&word(e.stack_bytes(j.child_bp+20,4))==Case::filter&&word(e.stack_bytes(j.child_bp+24,4))==Case::context+0x44,"Without retains exact mask/filter/output stack words");eax=Case::actor;cleanup=4;break;}
 case Child::Class:check(table==0x230000&&target==0x230378&&e.reg(R::Ecx).read()==Case::actor,"real entity class target");eax=0xCAFE0001;break;
 case Child::Index:check(table==0x240000&&target==0x240128&&e.reg(R::Ecx).read()==Case::actor+8,"real entity index target");eax=1;break;
 case Child::Network:check(table==0x240000&&target==0x240124,"real entity network target");eax=0xCAFE0000;break;
 case Child::Body:eax=0xBEEF0001;break;
 case Child::Filter:check(table==0x290000&&target==0x290100&&c.arg(e,0)==Case::actor&&c.arg(e,1)==0x4600400B,"real filter receives current physical entity/mask");eax=0xFEED0001;cleanup=8;break;
 case Child::Clip:{++j.clip_count;const U ray=c.arg(e,0),out=c.arg(e,3);
  check(call.instruction==0x4136FC6F&&call.return_eip==0x4136FC72&&table==0x2A1000&&target==0x2A110C&&e.reg(R::Ecx).read()==0x2A0000,"real Without owns captured clip target and three-byte CALL");
  check(ray==j.child_frame+0xF0&&out==j.child_frame+0x10&&c.arg(e,2)==Case::actor&&c.arg(e,1)==0x4600400B,"clip receives current child Ray/scratch aliases");
  check(word(e.stack_bytes(ray+0x10,4))==word(e.stack_bytes(c.frame+0x10,4))&&e.native().storage.read_bytes(ray+0x45,1)[0]==1,"Without computes live extended endpoint into a swept Ray");
  for(U n=0;n<0x54;++n){const std::array<std::uint8_t,1>b{std::uint8_t(n+17)};e.native().storage.write_bytes(out+n,b);}c.store(e,out+0x2C,j.fraction);c.store(e,out+0x30,0);c.store(e,out+0x4C,0);cleanup=16;break;}
 }
 j.finish(e,v,cleanup,eax,which==Child::Clip);
}
void Algorithms::target_gate_413724b0(const Entry& e,const View& v){
 check(e.native().call.entry_esp+36==j.child_bp+28,"Without plainRET then Scalar ADDESP14 restore the physical outgoing stack");
 if(j.expect_publish)for(U n=0;n<0x54;++n){U expected=std::uint8_t(n+17);if(n>=0x2C&&n<0x30)expected=(j.fraction>>((n-0x2C)*8))&255;if((n>=0x30&&n<0x34)||(n>=0x4C&&n<0x50))expected=0;check(e.native().storage.read_bytes(Case::context+0x44+n,1)[0]==expected,"every one of84 raw published bytes reaches Scalar before its next primitive");}
 else check(j.c.m.peek(Case::context+0x70)==bits(0.5f)&&j.c.m.peek(Case::context+0x44)==0,"nonimproving actual child leaves the prior Primary publication intact");
 j.c.effects.target_gate_413724b0(e,v);
}
void Algorithms::loss_41371d00(const Entry& e,const View& v){j.c.effects.loss_41371d00(e,v);}
void Algorithms::factor_41370710(const Entry& e,const View& v){j.c.effects.factor_41370710(e,v);}
void Algorithms::pow_42032780(const Entry& e,const View& v){j.c.effects.pow_42032780(e,v);}
void Algorithms::actor_virtual28_from_target(const Entry& e,const View& v,U t,U p){j.c.effects.actor_virtual28_from_target(e,v,t,p);}
void Algorithms::surface_virtual14_from_target(const Entry& e,const View& v,U t,U p){j.c.effects.surface_virtual14_from_target(e,v,t,p);}
void Algorithms::trace_virtual0c_from_target(const Entry& e,const View& v,U t,U p){j.c.effects.trace_virtual0c_from_target(e,v,t,p);}
void joined(){
 for(bool traced:{false,true}){Joined j;j.run(traced);j.c.normal();check(j.primary_count==1&&j.list_count==1&&j.clip_count==1&&j.c.gates==1&&j.c.result()==bits(100),"Scalar resumes after both real trace bodies and returns its own x87 scalar");check(j.c.m.peek(Case::context+0x70)==j.fraction&&j.c.m.peek(Case::context+0x44)==0x14131211,"actual child publishes raw trace words before Scalar continuation");check(j.c.primaries==0&&std::find(j.c.calls.begin(),j.c.calls.end(),0x4136EA87u)==j.c.calls.end(),"completed Primary and Without callbacks never run");}
 check(coverage.contains(0x4136EA87)&&coverage.contains(0x4136EA8C)&&coverage.contains(0x4136F168),"traced parent executes child CALL, caller cleanup and RET20");
 for(U site:{0x413700E6u,0x4136F591u,0x4136FC6Fu}){Joined j;j.throw_site=site;rejected([&]{j.run();},"actual child primitive failure propagates through source Scalar");check(j.c.m.peek(Case::actor+0x480)==0x76543210&&j.c.gates==0,"failure prefix survives without Scalar gate/return");rejected([&]{(void)j.c.cpu.reg(R::Esp).read();},"failed child physical phase poisons shared CPU");rejected([&]{(void)j.c.fp.read_field({Field::Mxcsr,0},0,4);},"failed child poisons matching FP phase");}
 {Joined j;j.bindings.missing=0x4136F566;rejected([&]{j.run();},"missing required Without operand cannot fall back");check(j.primary_count==1&&j.list_count==0&&j.c.gates==0,"unavailable operand fails lazily after real Primary and Without frame prefix");}
 for(U residue=0;residue<16;++residue){Joined j(0x6000+residue);j.run();j.c.normal();check(j.clip_count==1&&j.c.gates==1,"both real aligned child frames work at every caller residue");}
 for(U fraction:{0x3F000000u,0x3F400000u,0x7FC12345u}){Joined j;j.fraction=fraction;j.expect_publish=false;j.run();j.c.normal();check(j.clip_count==1&&j.c.gates==1,"equal/worse/unordered child fraction preserves current Primary trace");}
 {Joined j;j.on_clip=[&](const Entry& e,Phase& p,FpPhase&){const auto old=e.native().storage.read_bytes(j.child_frame,0x170);const std::vector<std::uint8_t> copy(old.begin(),old.end());e.native().storage.write_bytes(0x7000,copy);j.c.store(e,0x7160,0x55667788);p.gp[U(R::Esi)]=0x7000;for(R r:{R::Eax,R::Ecx,R::Edx,R::Esp})p.gp[U(r)].reset();};j.run();j.c.normal();check(j.c.m.reads[0x703C]==1&&j.c.m.reads[0x7160]==1&&j.c.gates==1,"Without consumes current returned ESI/FS0 backing while unused GP/ESP remain unavailable, then restores caller saves");}
 {Joined j;j.on_clip=[](const Entry&,Phase& p,FpPhase&){p.gp[U(R::Esi)].reset();};rejected([&]{j.run();},"unavailable current child ESI fails on first postclip source operand");check(j.clip_count==1&&j.c.gates==0&&j.c.m.peek(Case::context+0x70)==bits(0.5f),"missing returned frame retains engine prefix and prior Primary trace without Scalar continuation");}
 {Joined j;j.c.m.failed_address=Case::context+0x68;j.c.m.prefix=2;rejected([&]{j.run();},"source publication short write propagates before Scalar continuation");check(j.c.gates==0&&j.c.m.peek(Case::context+0x6C)==0x3C3B3A39&&j.c.m.peek(Case::context+0x68)==0x3635,"word28 publication precedes partial word24 store in the live Scalar output");}
}
}
int main(){using namespace scalar_trace_source_fixture;try{joined();std::cout<<"Scalar real trace joins: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Scalar trace joins after "<<checks<<": "<<e.what()<<'\n';return 1;}}
