// Reuse authored numerical phases and exact generator primitives. The included
// standalone suite is not run; lookup enters the real generator source here.
#pragma push_macro("main")
#undef main
#define main unused_lookup_generator_standalone_suite
#include "candidate_history_generator_shared_native_tests.cpp"
#pragma pop_macro("main")
#include "fc/candidate_history_lookup_shared_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/wrapper_instruction_operands.hpp"
namespace lookup_generator_join_fixture {
using namespace generator_shared_fixture;
struct Common final:fc::CandidateEntryCollectionEffects {
 U frame_calls{};fc::CandidateCollectionCallFrame frame_for_call(U,U,U)override{throw Failure{};}U thread_epoch(U)override{throw Failure{};}U peb_object()override{++frame_calls;return 0x20000;}
 U actor_index_virtual28(U)override{throw Failure{};}U integer_virtual34(U)override{throw Failure{};}U float_virtual30_return_bits(U)override{throw Failure{};}U context_41343b20(U)override{throw Failure{};}U history_index_413341e0(U,U)override{throw Failure{};}U history_4135f0e0(U,U)override{throw Failure{};}U fallback_414f2d80_eax()override{throw Failure{};}void format_41bc0660(U,U,U,U)override{throw Failure{};}void fill_4200cf20(U,std::uint8_t,U)override{throw Failure{};}
};
struct Bindings final:fc::WrapperInstructionOperands {
 std::vector<U> sites;U instruction_operand_word(U a)override{sites.push_back(a);if(a!=0x4135F366)throw Failure("unexpected lookup interface operand");return 0x50000;}
};
struct Joined;
enum class LookupPrimitive {Entity,Player,Network};
struct LookupEffects final:fc::CandidateHistoryLookupSharedNativeEffects {
 Joined& j;explicit LookupEffects(Joined& value):j(value){}
 void method(LookupPrimitive,const Entry&,const View&,U,U);
 void entity_list_virtual0c_from_target(const Entry& e,const View& v,U t,U p)override{method(LookupPrimitive::Entity,e,v,t,p);}
 void actor_virtual278_from_target(const Entry& e,const View& v,U t,U p)override{method(LookupPrimitive::Player,e,v,t,p);}
 void actor_network_virtual28_from_target(const Entry& e,const View& v,U t,U p)override{method(LookupPrimitive::Network,e,v,t,p);}
 void generate_history_41343200(const Entry&,const View&)override{throw Failure("complete generator callback must not substitute for recovered source");}
};
struct Joined {
 static constexpr U context=Case::owner-0xCE0,actor=0x60000,cookie=0xC37A519D;
 Case g;Common common;Bindings bindings;LookupEffects effects;
 fc::CandidateHistoryLookupSharedNativeComponents lookup;fc::CandidateHistoryLookupSourceNativeComponents source;
 fc::CandidateNativeCallBoundary parent;U q,lookup_frame,expected_count=2;std::vector<U> calls;
 std::function<void(Primitive,const Entry&,Phase&,FpPhase&)> on_return;
 explicit Joined(U top=0x6000,bool copied=true):g(false),effects(*this),lookup{common,effects,bindings},source{lookup,g.components},q(top),lookup_frame(top-36){
  auto& m=g.m;m.map(context,0xCE0);m.map(0x20000,0x1000);m.map(0x50000,0x100);m.map(0x51000,0x100);m.map(actor,0x1000);m.map(0x820000,0x300);m.map(0x830000,0x100);m.map(0x7FFE0000,0x1000);
  g.phase(copied);g.frame=lookup_frame-0x84;for(U n=0;n<8;++n)g.cpu.define_register(R(n),0x11111111u*(n+1));g.cpu.define_register(R::Ecx,context);g.cpu.define_register(R::Esp,q);g.cpu.define_exception_chain_head(Case::fs);m.put(q,2);parent=g.cpu.begin_call(0x414002B8,5);
  m.put(0x200A8,0x20);m.put(0x42262700,cookie);m.put(Case::time+0x18,64);m.put(context+4,3);m.put(context+0xEE4,0xD3D3D3D3);m.put(0x50000,0x51000);m.put(0x5100C,0xE17C000C);m.put(actor,0x820000);m.put(0x820278,0xA278);m.put(actor+8,0x830000);m.put(0x830028,0xA028);
  g.on_return=[this](Primitive kind,const Entry& e,Phase& p,FpPhase& numerical){
   check(word(e.stack_bytes(g.frame+0x7C,4))==0x4135F49A&&word(e.stack_bytes(g.frame+0x80,4))==expected_count,"generator owns the real lookup five-byte CALL and completed-segment count formal");check(e.reg(R::Esi).read()==Case::owner&&Case::owner==context+0xCE0,"generator's real receiver is lookup context plusCE0");check(word(e.stack_bytes(g.frame+0x6C,4))==expected_count&&word(e.stack_bytes(lookup_frame,4))==context,"generator saves lookup's segment-total ESI while lookup retains the context in its own physical local");if(on_return)on_return(kind,e,p,numerical);
  };m.reads.clear();m.writes.clear();
 }
 void run(){fc::find_candidate_history_with_abi_baseline_ordinary(parent,g.cpu,g.fp,g.flags,source);}
 void normal(U expected){check(g.cpu.reg(R::Esp).read()==q+4&&g.cpu.reg(R::Ebp).read()==0x44444444&&g.cpu.reg(R::Ebx).read()==0x11111111&&g.cpu.reg(R::Esi).read()==0x22222222&&g.cpu.reg(R::Edi).read()==0x33333333,"generator RET4 restores lookup's own frame before its physical saves and RET4");check(g.cpu.reg(R::Eax).read()==expected,"lookup scans the actual source-generated descriptor and records");check(g.cpu.exception_chain_head()==0xF0000000u+g.last_phase,"both recovered bodies retain the actual final native primitive FS0 phase");}
};
void LookupEffects::method(LookupPrimitive kind,const Entry& e,const View& before,U table,U target){
 const auto call=e.native().call;j.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"lookup primitive owns its physical native CALL continuation");U eax=0,cleanup=0;
 switch(kind){
 case LookupPrimitive::Entity:check(e.reg(R::Ecx).read()==0x50000&&table==0x51000&&target==0xE17C000C&&arg(e,0)==3&&call.return_eip==0x4135F396,"lookup entity receives current actor-index formal and three-byte captured target");eax=Joined::actor;cleanup=4;break;
 case LookupPrimitive::Player:check(e.reg(R::Ecx).read()==Joined::actor&&table==0x820000&&target==0xA278&&call.return_eip==0x4135F3D4,"lookup player predicate retains its exact six-byte virtual CALL");eax=0xABCD0080;break;
 case LookupPrimitive::Network:check(e.reg(R::Ecx).read()==Joined::actor+8&&table==0x830000&&target==0xA028&&call.return_eip==0x4135F3E8,"lookup network index retains the actual actor+8 receiver");eax=3;break;
 }
 Phase returned;for(U n=0;n<8;++n)returned.gp[n]=e.reg(R(n)).read();returned.gp[U(R::Esp)]=call.entry_esp+4+cleanup;returned.gp[U(R::Eax)]=eax;returned.fs=0xE0000000u+U(call.phase.ordinal);returned.site=call.instruction;
 FpPhase numerical=j.g.fpin.initial;for(auto key:keys())if(index(key)<20)numerical.fields[index(key)]=before.read_field(key,0,width(key));returned.stack=j.g.m.regions.at(0x1000);j.g.inputs.phases.emplace(call.phase.ordinal,std::move(returned));j.g.fpin.phases.emplace(call.phase.ordinal,std::move(numerical));
}
void connected(){
 for(U residue=0;residue<16;++residue){Joined j(0x6000+residue);j.run();j.normal(Case::bank+56);check(j.calls==std::vector<U>{0x4135F393,0x4135F3CE,0x4135F3E5}&&j.bindings.sites==std::vector<U>{0x4135F366},"connected lookup uses only its actual virtuals and surviving interface operand");check(j.g.fill_count==1&&j.g.grow_count==0&&j.g.fmod_args==std::vector<double>{195,175},"required generator executes fill, direct classifiers and both actual phase normalizations");check(j.g.m.peek(Joined::context+0xEE4)==Joined::actor&&j.g.m.peek(Joined::context+0xF40)==Case::bank+112,"accepted actor and real descriptor extent are published before the resulting scan");for(U n=0;n<2;++n){const std::array<U,14> expected{0x00000131,0x3F000004,0x3F000008,0x3F00000C,0x3F000010,0x3F000014,0x3F000018,bits(10+float(n+1)*.015625f),0x3F000020,0x3F000024,bits(n?-165.f:25.f),0x3F00002C,0x3F000030,0x3F000034};for(U k=0;k<14;++k)check(j.g.m.peek(Case::bank+n*56+k*4)==expected[k],"all source-generated record words match independent payload/time/phase values");}}
 {Joined j(0x6000,false);j.run();j.normal(Case::bank+56);check(j.g.move_count==2&&j.g.fmod_args==std::vector<double>{195,175},"live generator route executes two real movement calls and both normalizations");for(U n=0;n<2;++n)check(j.g.m.peek(Case::bank+n*56+4)==bits(float(n+1)*.15625f),"actual movement effects become the records selected by recovered lookup");}
 {Joined j;j.g.m.put(Case::owner+0x25C,0);j.g.m.put(Case::owner+0x260,0);j.g.m.put(Case::owner+0x264,0);j.run();j.normal(Case::new_bank+56);check(j.g.grow_count==1&&j.g.fill_count==0&&j.g.m.peek(Joined::context+0xF3C)==Case::new_bank&&j.g.m.peek(Joined::context+0xF40)==Case::new_bank+112,"native growth RET8 and generator source publication feed lookup's current descriptor scan");}
 {Joined j;j.expected_count=6;j.g.m.put(j.q,8);j.g.m.put(Case::owner,3);j.g.m.put(Case::owner+4,2);j.g.m.put(Case::owner+8,1);j.g.m.put(Case::owner+0x2C,3);j.g.m.put(Case::owner+0x38,3);j.run();j.normal(Case::bank+5*56);check(j.g.fill_count==1&&j.g.m.peek(Joined::context+0xF40)==Case::bank+6*56,"lookup's independent3/2/1 segment budget sends six completed steps for request8 and scans the generated sixth record");check(j.g.m.peek(Case::bank+5*56+0x1C)==bits(10.09375f),"six-step generated timestamp follows six exact interval additions");}
}
void current_and_failures(){
 {Joined j;bool redirected{},cookie_read{};j.g.m.before_read=[&](U a,U n){if(!redirected||cookie_read||a!=0x7090)return;cookie_read=true;check(n==4&&j.g.m.peek(a)==(Joined::cookie^0x7084),"lookup consumes the saved cookie belonging to its actual redirected postgenerator stack");};j.on_return=[&](Primitive kind,const Entry& e,Phase& p,FpPhase&){if(kind!=Primitive::Fmod||redirected)return;const auto b=e.native().storage.read_bytes(j.g.frame,0xAC);const std::vector<std::uint8_t> image(b.begin(),b.end());e.native().storage.write_bytes(0x7000,image);store(e,0x7090,Joined::cookie^0x7084);j.g.frame=0x7000;j.lookup_frame=0x7084;p.gp[U(R::Esp)]=0x7000;redirected=true;};j.run();check(cookie_read&&j.g.cpu.reg(R::Esp).read()==0x70AC&&j.g.cpu.reg(R::Eax).read()==Case::bank+56,"fmod's actual returned ESP owns generator locals, both physical RET4 frames and the resulting lookup scan");check(j.g.cpu.reg(R::Esi).read()==0x22222222&&j.g.cpu.reg(R::Ebp).read()==0x44444444&&j.g.fmod_args==std::vector<double>{195,175},"both source bodies consume current stack saves without assuming their original frame");}
 {Joined j;j.on_return=[](Primitive kind,const Entry&,Phase& p,FpPhase&){if(kind==Primitive::Fill){p.gp[U(R::Ebx)]=Case::bank+56;p.gp[U(R::Eax)].reset();p.gp[U(R::Edx)].reset();}};j.run();j.normal(Case::bank+56);check(j.g.m.peek(Joined::context+0xF40)==Case::bank+168,"actual post-fill EBX owns descriptor end while unused returned GP words remain lazy");}
 {Joined j;j.on_return=[](Primitive kind,const Entry&,Phase&,FpPhase& p){if(kind==Primitive::Fmod)put(p,{Field::Mxcsr,0},0x3F80);};j.run();j.normal(Case::bank+56);const auto csr=j.g.fp.read_field({Field::Mxcsr,0},0,4);check((word({csr.bytes.data(),4})&0x6000)==0x2000,"actual generator numerical return controls survive source arithmetic and lookup's integer scan");}
 for(U prefix=0;prefix<4;++prefix){Joined j;j.g.m.failed=j.g.frame+0x48;j.g.m.prefix=prefix;rejected([&]{j.run();},"partial generator FSTP write escapes lookup before a completed child return");const auto expected=bytes(bits(195));for(U n=0;n<4;++n)check(j.g.m.raw(j.g.frame+0x48+n,1)[0]==(n<prefix?expected[n]:0xA5),"failed native FSTP exposes exactly its directional memory prefix");const auto sw=j.g.fp.read_field({Field::X87StatusWord,0},0,2);check((U(sw.bytes[0])|(U(sw.bytes[1])<<8))==0x3800,"failed FSTP retains returned ST0 and TOP before numerical transaction commit");check(j.g.m.peek(Joined::context+0xEE4)==Joined::actor&&j.g.m.peek(Joined::context+0xF40)==Case::bank+112&&j.g.m.peek(Case::bank)==0,"source store failure retains actor and extent publication before the first record header");}
 {Joined j;j.g.m.failed=Case::bank+4;j.g.m.prefix=5;rejected([&]{j.run();},"partial generated record write fails before lookup can scan the published extent");check((j.g.m.peek(Case::bank)&0xFFFF)==0x131&&j.g.m.peek(Joined::context+0xF40)==Case::bank+112,"record failure retains preceding native header and descriptor publication");constexpr std::array<std::uint8_t,16> expected{4,0,0,0x3F,8,0,0,0,0,0,0,0,0,0,0,0};for(U n=0;n<16;++n)check(j.g.m.raw(Case::bank+4+n,1)[0]==expected[n],"partial packed record store exposes only its first five captured bytes");check(j.g.cpu.reg(R::Esp).read()==j.g.frame&&j.g.fmod_args==std::vector<double>{195},"ordinary record-store failure retains source GP and the first completed native normalization");}
 for(U site:{0x413432ACu,0x413432CCu,0x41343753u,0x41343483u,0x413438F1u}){Joined j(0x6000,site!=0x41343753&&site!=0x413438F1);if(site==0x413432AC){j.g.m.put(Case::owner+0x25C,0);j.g.m.put(Case::owner+0x260,0);j.g.m.put(Case::owner+0x264,0);}j.g.throw_site=site;rejected([&]{j.run();},"exact generator primitive failure propagates through source lookup");check(j.g.calls.back()==site&&j.g.m.peek(Case::owner+0x1F0)==0x76543210&&j.g.m.peek(Joined::context+0xEE4)==Joined::actor,"actual generator failure retains its mutation and prior accepted-actor cache");rejected([&]{(void)j.g.cpu.reg(R::Esp).read();},"failed generator primitive poisons shared GP at its own exact boundary");rejected([&]{(void)j.g.fp.read_field({Field::XmmRegister,0},0,4);},"failed generator primitive poisons matching FP without an outer source completion");rejected([&]{(void)j.g.flags.read(1);},"failed generator primitive poisons matching integer conditions");}
}
}
int main(){try{lookup_generator_join_fixture::connected();lookup_generator_join_fixture::current_and_failures();std::cout<<"lookup/generator source join: "<<generator_shared_fixture::checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"lookup/generator source join: "<<e.what()<<" after "<<generator_shared_fixture::checks<<" checks\n";return 1;}}
