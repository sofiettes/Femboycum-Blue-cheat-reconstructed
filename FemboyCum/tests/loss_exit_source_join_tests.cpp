// Reuse sparse CPU/FP fixture types; this Case issues a fresh actual Loss CALL.
#pragma push_macro("main")
#undef main
#define main full_scalar_join_fixture_main
#include "point_scalar_connected_source_join_tests.cpp"
#undef main
#pragma pop_macro("main")
namespace loss_exit_source_fixture {
using namespace scalar_native_fixture;
struct Case;
struct Bindings final:fc::WrapperInstructionOperands {
 std::vector<U> sites;std::optional<U> missing;
 U instruction_operand_word(U a)override{sites.push_back(a);if(missing==a)throw Failure("missing reached joined Exit operand");switch(a){case 0x4137176A:case 0x413720BD:return 0x380000;case 0x413700B2:return 0x350000;case 0x413721AD:return 0x360000;case 0x413719A3:return 0x390000;case 0x41371B08:return 0x4A0001;case 0x41371B4B:return 0x4A0002;case 0x41371BD0:return 0x4A0003;default:throw Failure("unexpected joined Exit operand");}}
};
struct Effects final:fc::PointScalarLossSharedNativeEffects,fc::PointScalarExitSharedNativeEffects,fc::ScalarPrimaryTraceNativeEffects {
 Case& c;explicit Effects(Case& c):c(c){}
 void finish(const Entry&,const View&,U,std::optional<U> eax = {});
 void find_exit_413715b0(const Entry&,const View&)override{throw Failure("completed Exit callback forbidden on required source route");}
 void relation_41b70a30(const Entry&,const View&)override{throw Failure("unreached joined relation");}
 void float_virtual30_from_target(const Entry&,const View&,U,U)override{throw Failure("unreached joined convar");}
 void trace_virtual00_from_target(const Entry&,const View&,U,U)override;
 void surface_virtual14_from_target(const Entry&,const View&,U,U)override;
 void contents_virtual00_from_target(const Entry&,const View&,U,U)override;
 void entity_list_virtual0c_from_target(const Entry&,const View&,U,U)override;
 void class_virtual08_from_target(const Entry&,const View&,U,U)override;
 void client_check_from_target(const Entry&,const View&,U)override;
 void engine_virtual14_from_target(const Entry&,const View&,U,U)override;
};
struct Case {
 static constexpr U context=0x80000,actor=0x90000,weapon=0xA0000,surface=0xC0000,cookie=0xA1B2C3D4,fs=0x12349876;
 Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
 Common common;Bindings bindings;Backend numeric;Effects effects;fc::ScalarPrimaryTraceNativeComponents primary;fc::PointScalarExitSharedNativeComponents exit;
 fc::PointScalarLossSharedNativeComponents loss;scalar_connected_fixture::UnreachedRelation relation_unavailable;fc::CandidateRelationSharedNativeComponents relation;fc::PointScalarLossSourceNativeComponents components;fc::PointScalarLossSharedNativeOrigins origins;fc::CandidateNativeCallBoundary parent;
 U q,frame,exit_frame{},last_phase{},contents_count{},engine_count{},surface_count{},class_count{},loss_contents_count{},contents_value{},loss_contents_value{},fraction=0x3F000000,throw_site{},expected_index=0xFFFFFFF9,contents_table=0x381000,contents_target=0x381100;
 bool write_index=true,write_endpoint=true,alias_observed{},capture_x87=true;std::vector<U> calls;std::vector<std::array<U,3>> points;
 std::function<void(const Entry&,Phase&,FpPhase&)> on_engine;
 explicit Case(U top=0x6000):cpu(m,{0x1000,0x10000,"authored Loss/Exit nested physical stack"},inputs,505532),fp(fpin,505532),flags(505532),effects(*this),primary{common,effects,bindings,numeric},exit{common,effects,bindings,numeric,primary},loss{common,effects,bindings,numeric},relation{common,relation_unavailable,relation_unavailable,relation_unavailable,bindings},components{loss,exit,relation},q(top),frame(top-0x8C){
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Ecx,context);cpu.define_register(R::Esp,q);cpu.define_exception_chain_head(fs);m.put(q,surface);parent=cpu.begin_call(0x4136E36F,5);
  for(U a=q-0x1000;a<q-4;++a)m.byte(a,0xA5);for(U a:{context,actor,weapon,surface})for(U n=0;n<0x200;++n)m.byte(a+n,0);
  m.put(context,actor);m.put(context+8,weapon);m.put(context+0x10,4);m.put(context+0x20,bits(100));m.put(context+0x38,bits(1));m.put(context+0x84,0xFFF9);m.put(weapon+0x100,bits(3));m.put(surface+0x58,bits(1));
  common.page=0x200000;m.put(common.page+0xA8,0x20);for(U d:{0xA4u,0xB8u,0xBCu,0x64u})m.put(common.page+d,0);m.put(0x42262700,cookie);
  m.put(0x380000,contents_table);m.put(contents_table,contents_target);m.put(0x350000,0x351000);m.put(0x351014,0x351114);m.put(0x360000,0x361000);m.put(0x361014,0x361114);m.put(0x390000,0x391000);m.put(0x39100C,0x39110C);
  m.put(actor+8,0x400000);m.put(0x400008,0x400108);m.put(0x410008,0x410100);m.put(0x410100,0x65724243);m.put(0x410107,0x53656C62);
  for(const auto& row:std::array<std::pair<U,U>,14>{{{0x4205A518,bits(.5f)},{0x4205A534,bits(-3)},{0x4205A554,bits(1)},{0x4205A580,bits(4)},{0x4205A9F8,bits(2)},{0x4205AEB0,bits(3)},{0x4206CF04,bits(90)},{0x4206CDF4,bits(.25f)},{0x4206DB90,0x3D4CCCCD},{0x4206DB94,0x3E23D70A},{0x4206DB98,bits(3.75f)},{0x4206DB9C,bits(24)},{0x4206DBA0,0x3D2AAAAB},{0x4205A5D0,bits(1)}}})m.put(row.first,row.second);
  for(U n=0;n<4;++n){m.put(0x4206DB80+n*4,bits(4));if(n)m.put(0x4205A5D0+n*4,0);}
  for(U n=0;n<4;++n){auto& o=origins.result_stores[n];o.virtual_instruction=0x75600010+n*0x10;o.code_selector=std::uint16_t(0x43+n*8);o.data_selector=std::uint16_t(0x3B+n*8);o.x87_opcode=std::uint16_t(0x160+n);}
  flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
 void store(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
 void run(){fc::apply_point_scalar_loss_41371d00_with_abi_ordinary(parent,cpu,fp,flags,components,origins);}
 void normal(U eax){check(cpu.reg(R::Esp).read()==q+4,"real Exit RET16 leaves Loss stack intact for its own RET4");check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Edi).read()==0x33333333,"nested source children restore all four physical Loss saves");check(cpu.reg(R::Eax).read()==eax&&cpu.exception_chain_head()==(last_phase?0xABCD0000+last_phase:fs),"Loss returns raw native EAX and preserves actual current returned FS0");}
};
void Effects::finish(const Entry& e,const View& before,U cleanup,std::optional<U> eax){
 const auto call=e.native().call;c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"joined primitive owns actual issued physical return word");if(call.instruction==c.throw_site){c.store(e,Case::context+0xF0,0x76543210);throw Failure("authored Loss/Exit native primitive failure");}
 Phase phase;for(U n=0;n<8;++n)phase.gp[n]=e.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4+cleanup;phase.fs=0xABCD0000+U(call.phase.ordinal);if(eax)phase.gp[U(R::Eax)]=*eax;
 FpPhase numeric=c.fpin.initial;for(auto key:keys())if(index(key)<20&&(c.capture_x87||index(key)>=11))numeric.fields[index(key)]=before.read_field(key,0,width(key));if(call.instruction==0x413700E6&&c.on_engine)c.on_engine(e,phase,numeric);phase.stack=c.m.cells;c.inputs.phases.emplace(call.phase.ordinal,std::move(phase));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));c.last_phase=U(call.phase.ordinal);
}
void Effects::contents_virtual00_from_target(const Entry& e,const View& v,U table,U target){
 const U current=e.native().call.entry_esp+16;if(c.contents_count==0)c.exit_frame=current;check(current==c.exit_frame&&table==c.contents_table&&target==c.contents_target&&e.reg(R::Ecx).read()==0x380000&&c.arg(e,1)==0x4600400B&&c.arg(e,2)==0,"real Exit contents owns exact captured target and physical mask/null formals");if(table==e.native().call.entry_esp){check(word(e.stack_bytes(table,4))==0x413717A3,"contents target is captured before physical CALL aliases its cell");c.alias_observed=true;}check(word(e.stack_bytes(c.exit_frame+0x74,4))==0x4137202E&&word(e.stack_bytes(c.exit_frame+0x78,4))==Case::context+0x50&&word(e.stack_bytes(c.exit_frame+0x7C,4))==Case::context+0x38&&word(e.stack_bytes(c.exit_frame+0x80,4))==c.frame+0x20,"Exit owns actual Loss continuation and all three physical pointer formals");std::array<U,3> point{};for(U n=0;n<3;++n)point[n]=word(e.native().storage.read_bytes(c.arg(e,0)+n*4,4));c.points.push_back(point);++c.contents_count;finish(e,v,12,c.contents_value);
}
void Effects::engine_virtual14_from_target(const Entry& e,const View& v,U table,U target){
 ++c.engine_count;const U out=c.arg(e,3),ray=c.arg(e,0);check(table==0x351000&&target==0x351114&&out==c.frame+0x20&&word(e.stack_bytes(e.reg(R::Ebp).read()+4,4))==0x41371841,"actual Exit Primary owns its native continuation and raw Loss output pointer");check(word(e.native().storage.read_bytes(c.arg(e,2),4))==0x4206D2C4&&word(e.native().storage.read_bytes(c.arg(e,2)+4,4))==Case::actor,"Exit enters real Filter11 source before issuing actual Primary call");check(word(e.native().storage.read_bytes(ray,4))==bits(4)&&word(e.native().storage.read_bytes(ray+0x10,4))==bits(-4),"real Exit stepping and Primary source produce actual reverse four-unit point Ray");check(word(e.native().storage.read_bytes(out+0x40,4))==0xA5A5A5A5,"Loss/Exit/Primary leave the caller-supplied surface WORD uninitialized before actual engine output");
 if(c.write_endpoint)for(U n=0;n<3;++n)c.store(e,out+0xC+n*4,bits(float(n+1)));for(U n=0;n<3;++n)c.store(e,out+0x18+n*4,0);c.store(e,out+0x2C,c.fraction);c.store(e,out+0x4C,0);const std::array<std::uint8_t,2> zero{},index{0xF9,0xFF};e.native().storage.write_bytes(out+0x36,zero);e.native().storage.write_bytes(out+0x42,zero);if(c.write_index)e.native().storage.write_bytes(out+0x40,index);finish(e,v,16);
}
void Effects::surface_virtual14_from_target(const Entry& e,const View& v,U table,U target){++c.surface_count;check(e.native().call.instruction==0x413721DF&&table==0x361000&&target==0x361114&&c.arg(e,0)==c.expected_index,"Loss consumes the exact supplied/published signed WORD after real Exit return");check(e.native().call.entry_esp+8==c.frame&&word(e.stack_bytes(c.exit_frame-4,4))==0x41371C54,"real Exit cookie/RET16 restore the Loss outgoing stack before its actual surface CALL");finish(e,v,4,Case::surface);}
void Effects::trace_virtual00_from_target(const Entry& e,const View& v,U table,U target){++c.loss_contents_count;check(e.native().call.instruction==0x41372111&&table==0x381000&&target==0x381100,"false Exit returns to actual Loss contents fallback");finish(e,v,12,c.loss_contents_value);}
void Effects::entity_list_virtual0c_from_target(const Entry& e,const View& v,U table,U target){check(table==0x391000&&target==0x39110C&&c.arg(e,0)==0,"Exit fallback owns actual captured entity-list index0");finish(e,v,4,0);}
void Effects::class_virtual08_from_target(const Entry& e,const View& v,U table,U target){++c.class_count;check(e.reg(R::Ecx).read()==Case::actor+8&&table==0x400000&&target==0x400108,"Exit fallback class query retains actual current receiver and target");finish(e,v,0,0x410000);}
void Effects::client_check_from_target(const Entry&,const View&,U){throw Failure("unreached joined client algorithm");}
void joined(){
 {Case c;c.run();c.normal(1);check(c.contents_count==1&&c.engine_count==1&&c.surface_count==1&&c.m.peek(Case::context+0x20)==0x429F5555&&c.m.peek(Case::context+0x10)==3,"real Loss→Exit→Filter→Primary/cookies produces native numeric79.666664 and decremented pass count");for(U n=0;n<3;++n)check(c.m.peek(Case::context+0x2C+n*4)==bits(float(n+1)),"Loss publishes exact actual engine endpoint through required Exit source");}
 {Case c;c.write_index=false;c.expected_index=0xFFFFA5A5;c.run();c.normal(1);check((c.m.peek(c.frame+0x60)&0xFFFF)==0xA5A5,"normal Exit path does not invent the raw uninitialized signed surface-index WORD");}
 {Case c;c.fraction=bits(1);c.write_endpoint=false;c.write_index=false;c.m.put(Case::context+0x90,Case::actor);c.run();c.normal(1);check(c.class_count==1&&(c.m.peek(c.frame+0x60)&0xFFFF)==0xFFF9&&c.m.peek(Case::context+0x2C)==bits(1)&&c.m.peek(Case::context+0x30)==0&&c.m.peek(Case::context+0x34)==0,"recognized fallback source publishes live start+direction and only its actual index WORD before Loss surface lookup");}
 {Case c;c.contents_value=1;c.run();c.normal(0);check(c.contents_count==12&&c.engine_count==0&&c.loss_contents_count==0&&c.surface_count==0&&c.m.peek(c.frame+0x60)==0xA5A5A5A5,"full native stepped scan returns false without trace/index initialization and Loss rejects its sub90 bound");check(c.points.front()[0]==bits(4)&&c.points.back()[0]==bits(48),"native scan retains inclusive cached four-unit progression");}
 {Case c;c.contents_value=1;c.m.put(Case::context+0x20,bits(10000));c.run();c.normal(0);check(c.contents_count==23&&c.engine_count==0&&c.loss_contents_count==1&&c.surface_count==0&&c.m.peek(c.frame+0x60)==0xA5A5A5A5,"native capped90 stepped scan returns to the actual Loss contents fallback without inventing output/index data");}
 for(U residue=0;residue<16;++residue){Case c(0x6000+residue);c.run();c.normal(1);check(c.surface_count==1&&c.m.peek(Case::context+0x20)==0x429F5555,"required Loss/Exit source preserves numerical and physical returns at every caller residue");}
 for(U site:{0x413717A1u,0x413700E6u,0x413721DFu}){Case c;c.throw_site=site;rejected([&]{c.run();},"actual nested native primitive failure propagates through both sources");check(c.calls.back()==site&&c.m.peek(Case::context+0xF0)==0x76543210&&c.m.peek(Case::context+0x10)==4,"failed primitive retains its exact prefix without completing Loss policy");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"failed nested joint poisons shared CPU");rejected([&]{(void)c.fp.read_field({Field::Mxcsr,0},0,4);},"failed nested joint poisons matching FP phase");}
 for(U site:{0x4137176Au,0x413700B2u}){Case c;c.bindings.missing=site;rejected([&]{c.run();},"required Exit/Primary operand has no completed-child fallback");check(c.engine_count==0&&c.surface_count==0&&c.m.peek(c.frame+0x60)==0xA5A5A5A5,"missing live operand preserves reached raw output prefix only");}
 {Case c;c.contents_table=c.frame-0x98;c.contents_target=0xA0B0C0D0;c.m.put(0x380000,c.contents_table);c.m.put(c.contents_table,c.contents_target);c.run();c.normal(1);check(c.alias_observed,"indirect target/CALL alias was checked inside its exact issued phase");}
 {Case c;c.on_engine=[&](const Entry& e,Phase& p,FpPhase&){c.store(e,0x7068,Case::cookie^e.reg(R::Ebp).read());p.gp[U(R::Esp)]=0x7000;};c.run();c.normal(1);check(c.m.reads[0x7068]==1&&c.surface_count==1,"Primary consumes current returned ESP for its own cookie then restores Exit and Loss frames");}
 {Case c;c.on_engine=[&](const Entry& e,Phase&,FpPhase&){const U changed=Case::cookie^1,primary_frame=e.native().call.entry_esp+0x14;c.store(e,0x42262700,changed);c.store(e,primary_frame+0x68,changed^e.reg(R::Ebp).read());c.store(e,c.exit_frame+0x60,changed^c.exit_frame);c.store(e,c.frame+0x74,changed^c.frame);};c.run();c.normal(1);check(c.m.peek(0x42262700)==(Case::cookie^1)&&c.surface_count==1,"three real nested cookie entries consume their independently updated physical saved cells");}
 {Case c;U primary_frame{};c.on_engine=[&](const Entry& e,Phase&,FpPhase&){primary_frame=e.native().call.entry_esp+0x14;c.store(e,0x42262700,Case::cookie^1);};rejected([&]{c.run();},"current engine cookie mutation reaches real Primary failure");check(c.cpu.reg(R::Esp).read()==primary_frame-4&&c.m.peek(primary_frame-4)==0x413700F4&&c.surface_count==0&&c.m.peek(Case::context+0x2C)==0,"cookie failure retains actual CALL and trace prefix without completing either parent");}
 {Case c;c.on_engine=[](const Entry&,Phase& p,FpPhase&){for(R r:{R::Eax,R::Ebx,R::Ecx,R::Edx,R::Esi,R::Edi})p.gp[U(r)].reset();};c.run();c.normal(1);check(c.surface_count==1,"source-defined restores and later instructions leave unused returned GP values lazy");}
 {Case c;c.on_engine=[](const Entry&,Phase& p,FpPhase&){p.gp[U(R::Ebp)].reset();};rejected([&]{c.run();},"unavailable current Primary EBP fails only after actual engine output");check(c.engine_count==1&&c.surface_count==0&&c.m.peek(c.frame+0x2C)==bits(1)&&c.m.peek(Case::context+0x10)==4,"unavailable current frame retains its output prefix without a fabricated return");}
 {Case c;c.m.failed_address=Case::context+0x2C;c.m.prefix=6;rejected([&]{c.run();},"partial final Loss endpoint write propagates after real Exit and numerical scalar store");check(c.m.peek(Case::context+0x20)==0x429F5555&&c.m.peek(Case::context+0x2C)==bits(1)&&c.m.peek(Case::context+0x30)==0&&c.m.peek(Case::context+0x10)==4,"Loss preserves exact scalar/endpoint prefix and leaves pass count unchanged on partial publication");}
 {Case c;c.capture_x87=false;for(U n=0;n<11;++n)c.fpin.initial.fields[n].size=0;for(U n=20;n<25;++n)c.fpin.initial.fields[n].size=0;c.run();c.normal(1);check(c.engine_count==1&&c.surface_count==1,"SSE-only Loss/Exit corridor does not acquire unavailable x87 registers or environment");}
}
}
int main(){using namespace loss_exit_source_fixture;try{joined();std::cout<<"Loss/Exit recovered source joins: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Loss/Exit join after "<<checks<<": "<<e.what()<<'\n';return 1;}}
