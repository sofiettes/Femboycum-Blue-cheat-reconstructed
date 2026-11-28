// Reuse the authored five-bank harness and complete Matrix FP provider. Neither
// included standalone suite runs here; all lookup/index/matrix work is source.
#pragma push_macro("main")
#undef main
#define main unused_entry_connected_matrix_suite
#include "entry_matrix_source_join_tests.cpp"
#pragma pop_macro("main")
#include "fc/candidate_history_lookup_shared_native.hpp"
#include "fc/candidate_history_generator_shared_native.hpp"
#include "fc/candidate_history_growth_shared_native.hpp"
namespace entry_connected_join_fixture {
using namespace entry_matrix_join_fixture;
struct EntryEffects final:fc::CandidateEntryTestSharedNativeEffects {
 Joined& c;explicit EntryEffects(Joined& value):c(value){}
 void adjust_history_index_413341e0(const Entry&,const View&)override{throw Failure("connected index must enter recovered source");}
 void find_history_4135f0e0(const Entry&,const View&)override{throw Failure("connected lookup must enter recovered source");}
 void process_matrices_41b6d170(const Entry&,const View&)override{throw Failure("connected Matrix must enter recovered source");}
 void time_414f2d80(const Entry& e,const View& v)override{c.effects.time_414f2d80(e,v);}
 void formatter_41bc0660(const Entry& e,const View& v)override{c.effects.formatter_41bc0660(e,v);}
 void copy_4200c9a0(const Entry& e,const View& v)override{c.effects.copy_4200c9a0(e,v);}
 void register_atexit_41da7e9b(const Entry& e,const View& v)override{c.effects.register_atexit_41da7e9b(e,v);}
 void entity_list_virtual0c_from_target(const Entry& e,const View& v,U t,U p)override{c.effects.entity_list_virtual0c_from_target(e,v,t,p);}
 void actor_virtual278_from_target(const Entry& e,const View& v,U t,U p)override{c.effects.actor_virtual278_from_target(e,v,t,p);}
 void actor_index_virtual28_from_target(const Entry& e,const View& v,U t,U p)override{c.effects.actor_index_virtual28_from_target(e,v,t,p);}
 void integer_virtual34_from_target(const Entry& e,const View& v,U t,U p)override{c.effects.integer_virtual34_from_target(e,v,t,p);}
};
struct Bindings final:fc::WrapperInstructionOperands {
 std::vector<U> sites;U table=0x51000,target=0xE17C000C;bool missing{};
 U instruction_operand_word(U a)override{sites.push_back(a);if(a!=0x4135F366||missing)throw Failure("missing exact lookup interface operand");return 0x50000;}
};
struct Connected;
struct GeneratorEffects final:fc::CandidateHistoryGeneratorSharedNativeEffects,fc::CandidateHistoryGrowthSharedNativeEffects {
 Joined& c;bool allow_fill{};U fills{};explicit GeneratorEffects(Joined& value):c(value){}
 void grow_history_4134e3e0(const Entry&,const View&)override{throw Failure("unreached connected generator growth");}
 void fill_4200cf20(const Entry&,const View&)override;
 void movement_4146b2e0(const Entry&,const View&)override{throw Failure("unreached connected generator movement");}
 void fmod_42031040(const Entry&,const View&)override{throw Failure("unreached connected generator fmod");}
 void allocate_41da7b7c(const Entry&,const View&)override{throw Failure("unreached connected growth allocation");}
 void copy_4200c9a0(const Entry&,const View&)override{throw Failure("unreached connected growth copy");}
 void dispose_41da7be5(const Entry&,const View&)override{throw Failure("unreached connected growth dispose");}
 void terminal_runtime_412a24c0(const Entry&,const View&)override{throw Failure("unreached connected growth length error");}
 void terminal_runtime_412a3500(const Entry&,const View&)override{throw Failure("unreached connected growth allocation error");}
 void terminal_runtime_42028cef(const Entry&,const View&)override{throw Failure("unreached connected growth header error");}
};
enum class LookupPrimitive {Entity,Player,Network};
struct LookupEffects final:fc::CandidateHistoryLookupSharedNativeEffects {
 Connected& c;explicit LookupEffects(Connected& value):c(value){}
 void method(LookupPrimitive,const Entry&,const View&,U,U);
 void entity_list_virtual0c_from_target(const Entry& e,const View& v,U t,U p)override{method(LookupPrimitive::Entity,e,v,t,p);}
 void actor_virtual278_from_target(const Entry& e,const View& v,U t,U p)override{method(LookupPrimitive::Player,e,v,t,p);}
 void actor_network_virtual28_from_target(const Entry& e,const View& v,U t,U p)override{method(LookupPrimitive::Network,e,v,t,p);}
 void generate_history_41343200(const Entry&,const View&)override{throw Failure("completed generator callback forbidden on required connected route");}
};
struct Connected {
 static constexpr U cookie=0xC37A519D;
 Joined base;EntryEffects effects;Bindings operands;LookupEffects lookup_effects;GeneratorEffects generator_effects;
 fc::CandidateEntryTestSharedNativeComponents entry;fc::CandidateEntryTestSourceNativeComponents index;
 fc::CandidateEntryTestMatrixNativeComponents matrix;fc::CandidateHistoryLookupSharedNativeComponents lookup_common;
 fc::CandidateHistoryGeneratorSharedNativeComponents generator_common;
 fc::CandidateHistoryGrowthSharedNativeComponents growth;
 fc::CandidateHistoryGeneratorSourceNativeComponents generator;fc::CandidateHistoryLookupSourceNativeComponents lookup;
 fc::CandidateEntryTestConnectedNativeComponents all;
 std::vector<U> calls;U lookup_frame{},throw_site{},player_result=0xABCD0080,network_result=1,entity_result=Case::actor;
 std::function<void(LookupPrimitive,const Entry&,Phase&,FpPhase&)> on_return;
 explicit Connected(U top=0x6000):base(top),effects(base),lookup_effects(*this),generator_effects(base),entry{base.common,base.matrix.data,base.effects,effects,base.bindings,base.matrix.numeric},index{entry,base.index},matrix{index,base.matrix.components},lookup_common{base.common,lookup_effects,operands},generator_common{generator_effects,base.matrix.numeric,{}},growth{generator_effects},generator{generator_common,growth},lookup{lookup_common,generator},all{matrix,lookup}{
  auto& m=base.matrix.m;m.put(0x42262700,cookie);m.put(Joined::context+4,1);m.put(Joined::context+0xD0C,3);m.put(Joined::context+0xCE0,3);m.put(Joined::context+0xCE4,2);m.put(Joined::context+0xCE8,1);m.put(Joined::context+0xEE4,0xD3D3D3D3);m.put(Joined::context+0xF3C,Joined::history);m.put(Joined::context+0xF40,Joined::history+5*56);m.raw(Joined::history+1,1)[0]=0x80;
 }
 void run(){fc::candidate_entry_test_with_abi_baseline_ordinary(base.parent,base.matrix.cpu,base.matrix.fp,base.matrix.flags,all);}
 void normal(){base.normal();check(base.matrix.cpu.reg(R::Eax).read_masked(0xFF)==1&&base.copies.size()==5&&base.processes.size()==5,"connected lookup RET4 rejoins EntryTest's five recovered Matrix RET12 children and true RET8");}
};
void GeneratorEffects::fill_4200cf20(const Entry& e,const View& before){
 if(!allow_fill)throw Failure("cached lookup acquired an unreached exact generator fill");
 const auto call=e.native().call;const U frame=call.entry_esp+4;
 check(call.instruction==0x413432CC&&call.return_eip==0x413432D1&&word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"real generated parent route reaches the exact native fill CALL");
 check(e.reg(R::Esi).read()==Joined::context+0xCE0&&word(e.stack_bytes(frame+0x7C,4))==0x4135F49A&&word(e.stack_bytes(frame+0x80,4))==1,"generator source owns the physical lookup count and context+CE0 receiver");
 check(arg(e,0)==Joined::history&&arg(e,1)==0&&arg(e,2)==56,"native fill consumes the actual history-bank destination, zero and one-record extent");
 const std::vector<std::uint8_t> image(56,0);e.native().storage.write_bytes(arg(e,0),image);++fills;
 Phase returned;for(U n=0;n<8;++n)returned.gp[n]=e.reg(R(n)).read();returned.gp[U(R::Esp)]=call.entry_esp+4;returned.gp[U(R::Eax)]=Joined::history;returned.fs=0xB0000000u+U(call.phase.ordinal);returned.site=call.instruction;
 FpPhase numerical=c.matrix.fpin.initial;for(auto key:keys())if(index(key)<20)numerical.fields[index(key)]=before.read_field(key,0,width(key));returned.stack=c.matrix.m.regions.at(0x1000);c.matrix.inputs.phases.emplace(call.phase.ordinal,std::move(returned));c.matrix.fpin.phases.emplace(call.phase.ordinal,std::move(numerical));
}
void LookupEffects::method(LookupPrimitive kind,const Entry& e,const View& before,U table,U target){
 const auto call=e.native().call;c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"lookup exact primitive owns its native CALL continuation");if(c.throw_site==call.instruction){store(e,Joined::context+0xEFC,0x76543210);throw Failure{};}
 U cleanup=0,eax=0;
 switch(kind){
 case LookupPrimitive::Entity:{c.lookup_frame=call.entry_esp+8;check(word(e.stack_bytes(c.lookup_frame+0x20,4))==0x414002BD&&word(e.stack_bytes(c.lookup_frame+0x24,4))==1,"lookup source receives EntryTest's actual five-byte CALL return and real index formal");check(word(e.stack_bytes(c.lookup_frame+0xC,4))==(Connected::cookie^c.lookup_frame),"lookup saved cookie uses its actual nested ESP");check(e.reg(R::Ecx).read()==0x50000&&table==c.operands.table&&target==c.operands.target&&arg(e,0)==1&&call.return_eip==0x4135F396,"lookup entity call captures current table/target, actor-index formal and three-byte continuation");U sum=0;for(U off:{0x270u,0x26Cu,0x30u,0x2E8u,0x2BCu,0x23Cu})sum+=c.base.matrix.m.peek(0x7FFE0000+off);for(U off=0x274;off<=0x2B0;off+=4){const U v=c.base.matrix.m.peek(0x7FFE0000+off);for(U n=0;n<4;++n)sum+=(v>>(n*8))&255;}const auto xmm=before.read_field({Field::XmmRegister,1},0,4);check(word({xmm.bytes.data(),4})==sum,"lookup's inline SIMD reduction retains its independent fixed-page byte-sum result");eax=c.entity_result;cleanup=4;break;}
 case LookupPrimitive::Player:check(e.reg(R::Ecx).read()==Case::actor&&table==0x840000&&target==0xA278&&call.return_eip==0x4135F3D4,"lookup player predicate owns the actual captured six-byte CALL");eax=c.player_result;break;
 case LookupPrimitive::Network:check(e.reg(R::Ecx).read()==Case::actor+8&&table==0x830000&&target==0xA028&&call.return_eip==0x4135F3E8,"lookup network query owns its current actor+8 receiver and three-byte CALL");eax=c.network_result;break;
 }
 Phase returned;for(U n=0;n<8;++n)returned.gp[n]=e.reg(R(n)).read();returned.gp[U(R::Esp)]=call.entry_esp+4+cleanup;returned.gp[U(R::Eax)]=eax;returned.fs=0xD0000000u+U(call.phase.ordinal);returned.site=call.instruction;
 FpPhase numerical=c.base.matrix.fpin.initial;for(auto key:keys())if(index(key)<20)numerical.fields[index(key)]=before.read_field(key,0,width(key));if(c.on_return)c.on_return(kind,e,returned,numerical);returned.stack=c.base.matrix.m.regions.at(0x1000);c.base.matrix.inputs.phases.emplace(call.phase.ordinal,std::move(returned));c.base.matrix.fpin.phases.emplace(call.phase.ordinal,std::move(numerical));
}
void connected(){
 for(U residue=0;residue<16;++residue){Connected c(0x6000+residue);c.run();c.normal();check(c.calls==std::vector<U>{0x4135F393,0x4135F3CE,0x4135F3E5},"cached real lookup issues exactly its three native virtual calls");check(c.operands.sites==std::vector<U>{0x4135F366}&&c.base.bindings.sites==std::vector<U>{0x41400188},"required lookup and EntryTest retain separate exact wrapper operands");check(c.base.matrix.m.peek(Joined::context+0xEE4)==Case::actor&&c.base.matrix.m.peek(Joined::record+0xB4)==10&&c.base.matrix.m.peek(Joined::record+0xB8)==9,"source lookup publishes accepted actor before EntryTest publishes current generations");check(std::count(c.base.calls.begin(),c.base.calls.end(),0x414002B8u)==0,"the complete lookup callback remains unavailable on the required connected route");for(U bank=0;bank<5;++bank)for(U n=0;n<3;++n)check(c.base.matrix.m.peek(Joined::record+0x78C0+bank*0x1800+n*48+0x2C)==bits(float(10+n*10)-14),"real lookup supplies state to all five independent fourteen-unit Matrix corrections");}
}
void generated_parent(){
 Connected c;c.generator_effects.allow_fill=true;auto& m=c.base.matrix.m;constexpr U owner=Joined::context+0xCE0;
 m.put(owner,1);m.put(owner+0x2C,1);m.put(owner+0x38,4);m.put(owner+0x7C,1);m.raw(owner+0x94,1)[0]=1;
 m.put(owner+0x224,0x0100);m.put(owner+0x260,Joined::history);m.put(owner+0x264,Joined::history+16*56);m.put(0x4223DC24,64);
 c.run();c.normal();check(c.generator_effects.fills==1&&m.peek(Joined::context+0xF40)==Joined::history+56,"EntryConnected's required lookup enters real generator work and rescans its source-published extent");
 check(m.peek(Joined::history)==0x0100&&m.peek(Joined::history+0x1C)==bits(.25f)&&m.reads[Joined::history+1]>0,"real generated valid header and timestamp feed the subsequent lookup scan");
 check(m.peek(Joined::record+0xB4)==10&&m.peek(Joined::record+0xB8)==9,"actual generated record is accepted before EntryTest publishes current generations");
 for(U bank=0;bank<5;++bank)for(U n=0;n<3;++n)check(m.peek(Joined::record+0x78C0+bank*0x1800+n*48+0x2C)==bits(float(10+n*10)-14),"source-generated history state reaches all five real Matrix corrections");
}
void current_state_and_failures(){
 for(U accepted:{1u,2u}){Connected c;const U selected=Joined::history+accepted*56;c.base.matrix.m.raw(selected+1,1)[0]=0x80;c.on_return=[](LookupPrimitive kind,const Entry&,Phase& p,FpPhase&){if(kind==LookupPrimitive::Network)p.gp[U(R::Ebp)]=3;};c.run();c.normal();check(c.base.matrix.m.reads[selected+0x24]>0&&c.base.matrix.m.reads[Joined::history+0x24]==0,"current returned lookup limit and literal56-byte scan select the real history record consumed by EntryTest");check(c.base.matrix.m.reads[Joined::history+2*56+1]>0,"reverse scan tests the actual third record's valid byte before choosing its current predecessor");}
 {Connected c;bool cookie_read{};c.base.matrix.m.before_read=[&](U a,U n){if(a!=0x700C||cookie_read)return;cookie_read=true;check(n==4&&c.base.matrix.m.peek(a)==(Connected::cookie^0x7000),"direct lookup cookie consumes the actual redirected saved word before later stack reuse");};c.on_return=[&](LookupPrimitive kind,const Entry& e,Phase& p,FpPhase&){if(kind!=LookupPrimitive::Network)return;const auto b=e.native().storage.read_bytes(c.lookup_frame,0x28);const std::vector<std::uint8_t> image(b.begin(),b.end());e.native().storage.write_bytes(0x7000,image);store(e,0x700C,Connected::cookie^0x7000);p.gp[U(R::Esp)]=0x7000;};c.run();c.normal();check(cookie_read&&c.base.processes.size()==5,"returned lookup ESP owns its copied saved cells, direct cookie and RET4 before EntryTest issues real matrix children");}
 for(bool push_alias:{false,true}){Connected c;const U frame=c.base.frame-40,cell=frame-(push_alias?4u:8u);c.operands.table=cell-0xC;c.operands.target=push_alias?1:0xBEEF1234;c.base.on_return=[&](EntryPrimitive kind,const Entry& e,Phase&,FpPhase&){if(kind!=EntryPrimitive::Actor)return;store(e,0x50000,c.operands.table);store(e,cell,0xBEEF1234);};c.on_return=[&](LookupPrimitive kind,const Entry&,Phase&,FpPhase&){if(kind==LookupPrimitive::Entity)check(c.base.matrix.m.peek(cell)==(push_alias?1u:0x4135F396u),"implicit target capture occurs after argument PUSH and before its own aliased CALL return store");};c.run();c.normal();check(c.calls.size()==3,"lookup dispatch keeps the captured virtual target through physical stack aliasing");}
 {Connected c;c.on_return=[](LookupPrimitive kind,const Entry&,Phase&,FpPhase& p){if(kind==LookupPrimitive::Network)put(p,{Field::Mxcsr,0},0x3F80);};c.run();c.normal();const auto csr=c.base.matrix.fp.read_field({Field::Mxcsr,0},0,4);check((word({csr.bytes.data(),4})&0x6000)==0x2000,"actual lookup-returned FP controls survive EntryTest arithmetic, five Matrix children and native copies");}
 {Connected c;c.base.matrix.m.raw(Joined::history+1,1)[0]=0;c.run();c.base.normal();check(c.base.matrix.cpu.reg(R::Eax).read()==0&&c.base.copies.empty()&&c.base.processes.empty(),"source lookup's empty valid-record scan produces actual false EAX before matrix work");check(c.base.matrix.m.peek(Joined::context+0xEE4)==Case::actor&&c.base.matrix.m.peek(Joined::record+0xB4)==0x7FFFFFFF,"lookup actor publication precedes an empty scan while EntryTest generations remain unpublished");}
 {Connected c;c.operands.missing=true;rejected([&]{c.run();},"missing reached lookup operand fails before any lookup virtual CALL");check(c.calls.empty()&&c.base.copies.empty()&&c.base.matrix.m.peek(Joined::record+0xB4)==0x7FFFFFFF,"unavailable lookup operand retains actual EntryTest/index prefix before generation publication");}
 {Connected c;c.base.matrix.m.missing=Joined::history+0x24;rejected([&]{c.run();},"source EntryTest reads the actual lookup record rather than a completed typed result");check(c.calls.size()==3&&c.base.copies.empty()&&c.base.matrix.cpu.reg(R::Eax).read()==Joined::history,"post-lookup operand failure retains returned record and completed source GP state");check(c.base.matrix.m.peek(Joined::context+0xEE4)==Case::actor&&c.base.matrix.m.peek(Joined::record+0xB4)==10,"operand failure occurs after lookup actor cache and native EntryTest generation stores");}
 {Connected c;c.on_return=[&](LookupPrimitive kind,const Entry& e,Phase&,FpPhase&){if(kind==LookupPrimitive::Network)store(e,c.lookup_frame+0xC,0);};rejected([&]{c.run();},"real nested lookup cookie rejects a changed saved word");check(c.base.matrix.cpu.reg(R::Esp).read()==c.lookup_frame-4&&c.base.matrix.m.peek(c.lookup_frame-4)==0x4135F4ED,"cookie failure retains its actual nested source CALL before physical POPs and RET4");check(c.base.copies.empty()&&c.base.matrix.m.peek(Joined::context+0xEE4)==Case::actor&&c.base.matrix.m.peek(Joined::record+0xB4)==0x7FFFFFFF,"cookie failure preserves lookup actor publication before EntryTest generation writes");}
 for(U site:{0x4135F393u,0x4135F3CEu,0x4135F3E5u}){Connected c;c.throw_site=site;rejected([&]{c.run();},"lookup exact native primitive failure propagates through the required source route");check(c.calls.back()==site&&c.base.matrix.m.peek(Joined::context+0xEFC)==0x76543210&&c.base.copies.empty(),"lookup primitive failure retains mutation and prevents all later matrix work");check(c.base.matrix.m.peek(Joined::record+0xB4)==0x7FFFFFFF&&c.base.matrix.m.peek(Joined::context+0xEE4)==0xD3D3D3D3,"failed virtual primitive precedes source actor-cache and generation publication");rejected([&]{(void)c.base.matrix.cpu.reg(R::Esp).read();},"failed lookup primitive poisons its unresolved GP phase");rejected([&]{(void)c.base.matrix.fp.read_field({Field::XmmRegister,0},0,4);},"failed lookup primitive poisons its unresolved FP phase");rejected([&]{(void)c.base.matrix.flags.read(1);},"failed lookup primitive poisons its unresolved conditions");}
}
}
int main(){try{entry_connected_join_fixture::connected();entry_connected_join_fixture::generated_parent();entry_connected_join_fixture::current_state_and_failures();std::cout<<"entry connected source join: "<<matrix_shared_fixture::checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"entry connected source join: "<<e.what()<<" after "<<matrix_shared_fixture::checks<<" checks\n";return 1;}}
