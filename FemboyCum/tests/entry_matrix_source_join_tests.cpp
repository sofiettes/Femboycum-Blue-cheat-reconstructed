// Reuse the complete authored Matrix FP and exact primitive provider. Its
// standalone suite is compiled but is not run by this connected fixture.
#pragma push_macro("main")
#undef main
#define main unused_entry_matrix_standalone_suite
#include "candidate_matrix_processor_shared_native_tests.cpp"
#pragma pop_macro("main")
#include "fc/candidate_entry_test_shared_native.hpp"
#include "fc/candidate_entry_collection.hpp"
namespace entry_matrix_join_fixture {
using namespace matrix_shared_fixture;
struct Common final:fc::CandidateEntryCollectionEffects {
 U frame_calls{};fc::CandidateCollectionCallFrame frame_for_call(U,U,U)override{throw Failure{};}U thread_epoch(U)override{throw Failure{};}U peb_object()override{++frame_calls;return 0x20000;}
 U actor_index_virtual28(U)override{throw Failure{};}U integer_virtual34(U)override{throw Failure{};}U float_virtual30_return_bits(U)override{throw Failure{};}U context_41343b20(U)override{throw Failure{};}U history_index_413341e0(U,U)override{throw Failure{};}U history_4135f0e0(U,U)override{throw Failure{};}U fallback_414f2d80_eax()override{throw Failure{};}void format_41bc0660(U,U,U,U)override{throw Failure{};}void fill_4200cf20(U,std::uint8_t,U)override{throw Failure{};}
};
struct Bindings final:fc::WrapperInstructionOperands {
 std::vector<U> sites;U instruction_operand_word(U a)override{sites.push_back(a);if(a!=0x41400188)throw Failure("unexpected EntryTest/index wrapper operand");return 0x50000;}
};
struct IndexEffects final:fc::CandidateHistoryIndexSharedNativeEffects {
 void engine_virtual30_from_target(const Entry&,const View&,U,U)override{throw Failure("cached index source must not call engine virtual30");}
};
struct Joined;
enum class EntryPrimitive {Entity,Player,Actor,Lookup,Copy};
struct EntryEffects final:fc::CandidateEntryTestSharedNativeEffects,fc::CandidateResourceCrtNativeEffects {
 Joined& c;explicit EntryEffects(Joined& value):c(value){};
 void method(EntryPrimitive,const Entry&,const View&,U table=0,U target=0);
 void adjust_history_index_413341e0(const Entry&,const View&)override{throw Failure("whole index callback must not complete recovered source");}
 void process_matrices_41b6d170(const Entry&,const View&)override{throw Failure("whole Matrix callback must not complete recovered source");}
 void find_history_4135f0e0(const Entry& e,const View& v)override{method(EntryPrimitive::Lookup,e,v);}
 void copy_4200c9a0(const Entry& e,const View& v)override{method(EntryPrimitive::Copy,e,v);}
 void entity_list_virtual0c_from_target(const Entry& e,const View& v,U t,U p)override{method(EntryPrimitive::Entity,e,v,t,p);}
 void actor_virtual278_from_target(const Entry& e,const View& v,U t,U p)override{method(EntryPrimitive::Player,e,v,t,p);}
 void actor_index_virtual28_from_target(const Entry& e,const View& v,U t,U p)override{method(EntryPrimitive::Actor,e,v,t,p);}
 void time_414f2d80(const Entry&,const View&)override{throw Failure("caller option byte supplies elapsed time");}
 void formatter_41bc0660(const Entry&,const View&)override{throw Failure("EntryTest diagnostic cache is warm");}
 void register_atexit_41da7e9b(const Entry&,const View&)override{throw Failure("EntryTest property cache is warm");}
 void integer_virtual34_from_target(const Entry&,const View&,U,U)override{throw Failure("EntryTest integer gate is absent");}
 void thread_header_41da7c6a(const Entry&,const View&)override{throw Failure("EntryTest CRT guards are warm");}
 void thread_footer_41da7ce4(const Entry&,const View&)override{throw Failure("EntryTest CRT guards are warm");}
};
struct Joined {
 static constexpr U record=0x500000,context=0x600000,history=0x620000,ring=0x630000;
 Case matrix;Common common;Bindings bindings;IndexEffects index_effects;EntryEffects effects;
 fc::CandidateEntryTestSharedNativeComponents entry;fc::CandidateHistoryIndexSharedNativeComponents index;
 fc::CandidateEntryTestSourceNativeComponents source;fc::CandidateEntryTestMatrixNativeComponents all;
 fc::CandidateNativeCallBoundary parent;U q,frame,last_copy_phase{};std::vector<U> calls;std::vector<std::array<U,4>> copies,processes;
 std::function<void(EntryPrimitive,const Entry&,Phase&,FpPhase&)> on_return;
 std::function<void(Primitive,const Entry&,Phase&,FpPhase&)> on_matrix_return;
 explicit Joined(U top=0x6000):matrix(false),effects(*this),entry{common,matrix.data,effects,effects,bindings,matrix.numeric},index{common,index_effects,bindings},source{entry,index},all{source,matrix.components},q(top),frame(((top-20)&~15u)-0x100){
  auto& m=matrix.m;m.map(0x20000,0x1000);m.map(0x48000,0x100);m.map(0x50000,0x100);m.map(0x51000,0x100);m.map(0x60000,0x1000);m.map(0x840000,0x300);m.map(record,0xF100);m.map(context,0x12000);m.map(history,0x1000);m.map(ring,0x100);m.map(0x7FFE0000,0x1000);
  for(U n=0;n<8;++n)matrix.cpu.define_register(R(n),0x11111111u*(n+1));matrix.cpu.define_register(R::Ecx,record);matrix.cpu.define_register(R::Esp,q);matrix.cpu.define_exception_chain_head(Case::fs);m.put(q,bits(1));m.put(q+4,0xAABBCC01);parent=matrix.cpu.begin_call(0x413F3B50,5);
  m.put(0x200A8,0x20);m.put(0x424B004C,context);m.put(0x424F45B0,context);m.put(0x424B1C98,0x60000);m.raw(0x60008,1)[0]=1;m.raw(0x60009,1)[0]=1;m.put(0x424B1C74,10);m.put(0x424F4B7C,0);m.put(context+0x4C,9);m.put(context+0xA4,ring);m.put(context+0xA8,2);m.put(context+0xAC,3);m.put(ring+4,history);
  m.put(0x50000,0x51000);m.put(0x5100C,0xE17C000C);m.put(Case::actor,0x840000);m.put(0x840278,0xA278);m.put(0x4223CA04,0x48000);m.put(0x48018,64);m.put(0x48020,bits(.25f));m.put(0x42501CA4,0);m.put(0x42241C4C,0);
  m.put(record+0x3C,0);m.put(record+0xB4,0x7FFFFFFF);m.put(record+0xB8,0xBADC0FFE);m.put(record+0xB0,0xE0);m.put(0x42500674,0);m.put(0x42500650,0x150);m.put(Case::actor+0x158,0);
  matrix.index=1;constexpr U metadata=0x424B34C8+72;m.raw(metadata,1)[0]=1;m.put(metadata+4,0);m.put(metadata+0xC,0);m.put(metadata+0x10,1);
  for(U bank=0;bank<5;++bank)for(U n=0;n<3;++n){const U a=record+0xC0+bank*0x1800+n*48;for(U k=0;k<48;++k)m.raw(a+k,1)[0]=0;m.put(a,bits(1));m.put(a+0x14,bits(1));m.put(a+0x28,bits(1));m.put(a+0x2C,bits(float(10+n*10)));}
  matrix.on_return=[this](Primitive kind,const Entry& e,Phase& p,FpPhase& numerical){
   if(kind==Primitive::Actor){const U bp=e.reg(R::Ebp).read(),state=word(e.stack_bytes(bp+16,4));processes.push_back({word(e.stack_bytes(bp+4,4)),word(e.stack_bytes(bp+8,4)),word(e.stack_bytes(bp+12,4)),state});check(state==frame+0x90,"Matrix acquires EntryTest's actual inline state pointer from its own physical frame");for(U n=0;n<12;++n)check(word(e.stack_bytes(state+n*4,4))==(n==1?bits(1):0),"all twelve current inline state words retain independent authored values");check(word(e.stack_bytes(e.reg(R::Esi).read()+0x130,4))==0xE0000000u+last_copy_phase,"Matrix saves the actual preceding copy phase FS0");}
   if(on_matrix_return)on_matrix_return(kind,e,p,numerical);
  };
  m.reads.clear();m.writes.clear();
 }
 void run(){fc::candidate_entry_test_with_abi_baseline_ordinary(parent,matrix.cpu,matrix.fp,matrix.flags,all);}
 void normal(){check(matrix.cpu.reg(R::Esp).read()==q+8&&matrix.cpu.reg(R::Ebp).read()==0x44444444&&matrix.cpu.reg(R::Ebx).read()==0x11111111&&matrix.cpu.reg(R::Esi).read()==0x22222222&&matrix.cpu.reg(R::Edi).read()==0x33333333,"connected EntryTest restores physical saves and RET8 across five Matrix RET12 children");check(matrix.cpu.exception_chain_head()==Case::fs,"nested Matrix frames preserve EntryTest saved FS0");}
};
void EntryEffects::method(EntryPrimitive kind,const Entry& e,const View& before,U table,U target){
 const auto call=e.native().call;c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"EntryTest primitives own their actual physical CALL continuation");U eax=0xDEAD0000u|U(call.phase.ordinal),cleanup=0;
 switch(kind){
 case EntryPrimitive::Entity:check(e.reg(R::Ecx).read()==0x50000&&table==0x51000&&target==0xE17C000C,"EntryTest captures entity target from the live wrapper operand");eax=Case::actor;cleanup=4;break;
 case EntryPrimitive::Player:check(e.reg(R::Ecx).read()==Case::actor&&table==0x840000&&target==0xA278,"EntryTest receives the current player virtual278 target");eax=0xABCD0001;break;
 case EntryPrimitive::Actor:check(e.reg(R::Ecx).read()==Case::actor+8&&table==0x830000&&target==0xA028,"EntryTest captures current actor index target");eax=1;break;
 case EntryPrimitive::Lookup:check(e.reg(R::Ecx).read()==Joined::context&&arg(e,0)==1,"real index result supplies the actual lookup physical formal");eax=Joined::history;cleanup=4;break;
 case EntryPrimitive::Copy:{const U to=arg(e,0),from=arg(e,1),count=arg(e,2);check(count<=0x1800,"authored physical memcpy extent is bounded");const auto b=e.native().storage.read_bytes(from,count);const std::vector<std::uint8_t> image(b.begin(),b.end());e.native().storage.write_bytes(to,image);c.copies.push_back({call.instruction,to,from,count});c.last_copy_phase=U(call.phase.ordinal);break;}
 }
 Phase returned;for(U n=0;n<8;++n)returned.gp[n]=e.reg(R(n)).read();returned.gp[U(R::Esp)]=call.entry_esp+4+cleanup;returned.gp[U(R::Eax)]=eax;returned.fs=0xE0000000u+U(call.phase.ordinal);returned.site=call.instruction;
 FpPhase numerical=c.matrix.fpin.initial;for(auto key:keys())if(index(key)<20)numerical.fields[index(key)]=before.read_field(key,0,width(key));if(c.on_return)c.on_return(kind,e,returned,numerical);returned.stack=c.matrix.m.regions.at(0x1000);c.matrix.inputs.phases.emplace(call.phase.ordinal,std::move(returned));c.matrix.fpin.phases.emplace(call.phase.ordinal,std::move(numerical));
}
void connected(){
 for(U residue=0;residue<16;++residue){Joined c(0x6000+residue);c.run();c.normal();check(c.matrix.cpu.reg(R::Eax).read_masked(0xFF)==1,"true AL survives five source children");check(c.matrix.m.peek(Joined::record+0xB4)==10&&c.matrix.m.peek(Joined::record+0xB8)==9,"real index and matrix graph preserves generation publication");check(c.copies.size()==5&&std::count(c.matrix.calls.begin(),c.matrix.calls.end(),0x41B6D541u)==5,"every physical bank enters Matrix source and its exact actor primitive");check(c.bindings.sites==std::vector<U>{0x41400188}&&c.matrix.operands.sites.empty()&&c.matrix.clients.empty(),"unflagged live state leaves unused client signatures unavailable");
  constexpr std::array<U,5> sites{0x4140086B,0x414008BB,0x414008ED,0x4140092C,0x4140096E};
  constexpr std::array<U,5> returns{0x41400897,0x414008D7,0x4140090C,0x4140094B,0x41400985};
  for(U bank=0;bank<5;++bank){const U from=Joined::record+0xC0+bank*0x1800,to=Joined::record+0x78C0+bank*0x1800;check(c.copies[bank]==std::array<U,4>{sites[bank],to,from,144},"literal copy sites retain bank addresses and model count times48");check(c.processes[bank]==std::array<U,4>{returns[bank],to,0x7FF00,c.frame+0x90},"all five Matrix entries retain exact caller continuations and physical bank/mask/state formals");for(U n=0;n<3;++n){check(c.matrix.m.peek(from+n*48+0x2C)==bits(float(10+n*10)),"source bank retains its independent translation");check(c.matrix.m.peek(to+n*48+0x2C)==bits(float(10+n*10)-14),"five recovered Matrix children apply the literal fourteen-unit correction");for(U axis=0;axis<3;++axis)check(c.matrix.m.peek(to+n*48+axis*0x14)==bits(1),"each corrected bank retains the three literal identity basis entries");}}
 }
}
void current_state_and_failures(){
 {Joined c;c.matrix.inputs.missing_stack=c.q+5;c.run();c.normal();check(c.processes.size()==5,"EntryTest's option load leaves unavailable high bytes lazy through real Matrix calls");}
 {Joined c;U shifted_trig{};c.on_matrix_return=[&](Primitive kind,const Entry& e,Phase& p,FpPhase&){if(kind==Primitive::Actor&&c.processes.size()==1)p.gp[U(R::Esp)]=0x8000;if((kind==Primitive::Sin||kind==Primitive::Cos)&&c.processes.size()==1){++shifted_trig;check(e.native().call.entry_esp>0x7F00,"angle primitive stack follows the actual returned Matrix ESP");}};c.run();c.normal();check(shifted_trig==6&&c.processes.size()==5,"redirected primitive ESP feeds all six real angle calls before Matrix RET12 rejoins EntryTest");}
 {Joined c;bool shifted{};c.on_matrix_return=[&](Primitive kind,const Entry& e,Phase& p,FpPhase&){if(kind!=Primitive::Actor||shifted)return;shifted=true;const U frame=e.reg(R::Esi).read();const auto b=e.native().storage.read_bytes(frame,0x140);const std::vector<std::uint8_t> image(b.begin(),b.end());e.native().storage.write_bytes(0x7400,image);store(e,0x7530,0xCAFEBABE);p.gp[U(R::Esi)]=0x7400;p.gp[U(R::Esp)]=0x7300;};c.run();c.normal();check(shifted&&c.processes.size()==5&&c.matrix.m.peek(Joined::record+0x78C0+0x2C)==bits(-4),"returned Matrix ESI redirects real locals and saved FS0 before the physical return restores EntryTest ESI");}
 {Joined c;bool shifted{};c.on_matrix_return=[&](Primitive kind,const Entry& e,Phase& p,FpPhase&){if(kind!=Primitive::Actor||shifted)return;shifted=true;const U bp=e.reg(R::Ebp).read();for(U n=0;n<8;++n)store(e,0x7400-12+n*4,word(e.stack_bytes(bp-12+n*4,4)));p.gp[U(R::Ebp)]=0x7400;p.gp[U(R::Esp)]=0x7300;};c.run();c.normal();check(shifted&&c.processes.size()==5,"current Matrix EBP owns saved registers, three formals and RET12 into subsequent EntryTest calls");check(c.processes[4][1]==Joined::record+0xD8C0,"changed returned child ESP keeps the final physical bank argument");}
 {Joined c;c.on_matrix_return=[&](Primitive kind,const Entry& e,Phase&,FpPhase&){if(kind==Primitive::Actor&&c.processes.size()==1)store(e,Joined::record+0xB0,0);};c.run();c.normal();check(c.copies.size()==1&&c.processes.size()==1&&c.matrix.m.peek(Joined::record+0x90C0)==0,"live bank flags changed by an actual Matrix primitive stop the remaining four calls");}
 {Joined c;c.on_matrix_return=[](Primitive kind,const Entry&,Phase&,FpPhase& phase){if(kind==Primitive::Actor)put(phase,{Field::Mxcsr,0},0x3F80);};c.run();c.normal();const auto csr=c.matrix.fp.read_field({Field::Mxcsr,0},0,4);check((word({csr.bytes.data(),4})&0x6000)==0x2000,"actual Matrix-returned FP rounding controls survive angle calls and subsequent EntryTest copies");}
 for(U site:{0x41B6D541u,0x415740AFu}){Joined c;c.matrix.throw_site=site;rejected([&]{c.run();},"nested Matrix exact primitive failure propagates after its actual prefix");check(c.copies.size()==1&&c.matrix.calls.back()==site&&c.matrix.m.peek(Case::actor+0xBC)==0x76543210,"failing nested Matrix primitive retains its mutation and only the first completed copy");check(c.matrix.m.peek(Joined::record+0xB4)==10&&c.matrix.m.peek(Joined::record+0x78C0+0x2C)==bits(10)&&c.matrix.m.peek(Joined::record+0x90C0)==0,"failure preserves generation publication and unprocessed copied data while leaving later banks untouched");rejected([&]{(void)c.matrix.cpu.reg(R::Esp).read();},"failed nested primitive poisons GP without an outer completed-source callback");rejected([&]{(void)c.matrix.fp.read_field({Field::XmmRegister,0},0,4);},"failed nested primitive poisons FP at its own exact boundary");}
}
}
int main(){try{entry_matrix_join_fixture::connected();entry_matrix_join_fixture::current_state_and_failures();std::cout<<"entry/matrix source join: "<<matrix_shared_fixture::checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"entry/matrix source join: "<<e.what()<<" after "<<matrix_shared_fixture::checks<<" checks\n";return 1;}}
