#pragma push_macro("main")
#undef main
#define main loss_exit_join_fixture_main
#include "loss_exit_source_join_tests.cpp"
#undef main
#pragma pop_macro("main")
#include "fc/candidate_relation_shared_native.hpp"
namespace loss_relation_source_fixture {
using namespace scalar_native_fixture;
using BaseCase=loss_exit_source_fixture::Case;
struct Joined;
struct Bindings final:fc::WrapperInstructionOperands {
 BaseCase& c;U mode_reads{},missing_mode_occurrence{};explicit Bindings(BaseCase& c):c(c){}
 U instruction_operand_word(U a)override{if(a==0x41B70B14){if(++mode_reads==missing_mode_occurrence)throw Failure("missing actual joined relation mode operand");return 0x120000;}if(a==0x41371E9C||a==0x41372313)return 0x170000;return c.bindings.instruction_operand_word(a);}
};
struct Effects final:fc::CandidateRelationSharedNativeEffects,fc::PointScalarLossSharedNativeEffects,fc::CandidateResourceCrtNativeEffects,fc::CandidateEntryStateNativeData {
 Joined& s;explicit Effects(Joined& s):s(s){}
 void finish(const Entry&,const View&,std::optional<U> eax = {},std::optional<U> result = {});
 void relation_41b70a30(const Entry&,const View&)override{throw Failure("completed Relation callback forbidden");}
 void find_exit_413715b0(const Entry&,const View&)override{throw Failure("completed Exit callback forbidden");}
 void integer_virtual34_from_target(const Entry&,const View&,U,U)override;
 void network_virtual24_from_target(const Entry&,const View&,U,U)override;
 void index_virtual28_from_target(const Entry&,const View&,U,U)override{throw Failure("unreached joined relation array index");}
 void find_variable_virtual40_from_target(const Entry&,const View&,U,U)override{throw Failure("unreached joined convar lookup");}
 void diagnostic_formatter_41bc0660(const Entry&,const View&)override{throw Failure("unreached joined relation formatter");}
 void register_atexit_41da7e9b(const Entry&,const View&)override{throw Failure("unreached joined relation atexit");}
 void thread_header_41da7c6a(const Entry&,const View&)override{throw Failure("unreached joined relation header");}
 void thread_footer_41da7ce4(const Entry&,const View&)override{throw Failure("unreached joined relation footer");}
 U tls_array_word_for_fs2c_load(U)override{return 0x44000;}
 void float_virtual30_from_target(const Entry&,const View&,U,U)override;
 void trace_virtual00_from_target(const Entry& e,const View& v,U t,U p)override;
 void surface_virtual14_from_target(const Entry& e,const View& v,U t,U p)override;
};
struct Joined {
 static constexpr U other=0x92000;
 BaseCase c;Bindings bindings;Effects effects;fc::CandidateRelationSharedNativeComponents relation;fc::PointScalarLossSharedNativeComponents loss;fc::PointScalarLossSourceNativeComponents components;
 U mode=6,network{},final_integer{},mode_count{},network_count{},final_count{},convar_count{},throw_site{},throw_parent{},current_parent{},relation_saved_fs{};bool return_high{},unknown_high{};
 std::vector<U> relation_parents,convar_parents,own_calls;
 explicit Joined(U top=0x6000):c(top),bindings(c),effects(*this),relation{c.common,effects,effects,effects,bindings},loss{c.common,effects,bindings,c.numeric},components{loss,c.exit,relation}{
  c.m.put(BaseCase::surface+0x60,70);c.m.put(BaseCase::context+0x90,other);for(U n=0;n<0x800;++n)c.m.byte(other+n,0);
  c.m.put(0x120000,0x121000);c.m.put(0x121034,0x121134);c.m.put(0x170000,0x171000);c.m.put(0x171030,0x171130);c.m.put(0x180000,0x181000);c.m.put(0x181030,0x181130);c.m.put(0x42500A1C,0x180000);
  c.m.put(BaseCase::actor+8,0x400000);c.m.put(0x400024,0x400124);c.m.put(0x400028,0x400128);c.m.put(other+8,0x420000);c.m.put(0x420028,0x420128);c.m.put(0x160000,0x161000);c.m.put(0x161034,0x161134);
  c.m.put(0x42518540,3);c.m.put(0x4400C,0x45000);c.m.put(0x45008,0);c.m.put(0x42515D90,0);c.m.put(0x42515DB0,0x500);c.m.put(0x424FDD98,0);c.m.put(0x424FDDBC,0x600);c.m.put(0x42515D68,0);c.m.put(0x42515D80,0);for(U who:{BaseCase::actor,other}){c.m.put(who+0x500,11);c.m.put(who+0x600,7);}
  c.numeric.observer=[&](const Request& r){if(r.opcode!=Op::Fstp32)return;constexpr std::array<U,4> sites{0x41371ECB,0x41371EFE,0x41372342,0x41372392};const auto it=std::find(sites.begin(),sites.end(),r.origin.evidence_instruction);check(it!=sites.end(),"joined Loss retains only its four actual FSTP sites");const U n=U(it-sites.begin());const auto& expected=c.origins.result_stores[n];check(r.origin.virtual_instruction==expected.virtual_instruction&&r.origin.code_selector==expected.code_selector&&r.origin.data_selector==expected.data_selector&&r.origin.x87_opcode==expected.x87_opcode&&r.origin.memory_token==c.cpu.reg(R::Esp).read()+0x18-n*4,"Relation/Exit source calls preserve independently supplied Loss origins and actual returned ESP");};
 }
 void run(){fc::apply_point_scalar_loss_41371d00_with_abi_ordinary(c.parent,c.cpu,c.fp,c.flags,components,c.origins);}
 void normal(U result_bits){check(c.cpu.reg(R::Esp).read()==c.q+4&&c.cpu.reg(R::Eax).read()==1,"Loss retains its native RET4/raw success after both real RelationRET4/TESTAL pairs");check(c.cpu.reg(R::Ebp).read()==0x44444444&&c.cpu.reg(R::Ebx).read()==0x11111111&&c.cpu.reg(R::Esi).read()==0x22222222&&c.cpu.reg(R::Edi).read()==0x33333333,"all source-owned relation/exit/loss frames restore physical outer saves");check(c.m.peek(BaseCase::context+0x20)==result_bits&&c.m.peek(BaseCase::context+0x10)==3,"actual Loss numerical policy follows real relation AL and decrements one pass");const U last=own_calls.empty()?0:own_calls.back();const bool relation_last=last==0x41B70B3C||last==0x41B70BB2||last==0x41B71232;check(c.cpu.exception_chain_head()==(relation_last?relation_saved_fs:0xABCD0000+c.last_phase),"Relation restores its own saved FS0 while later native phases stay current");}
};
void Effects::finish(const Entry& e,const View& before,std::optional<U> eax,std::optional<U> result){
 auto& c=s.c;const auto call=e.native().call;s.own_calls.push_back(call.instruction);c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"joined native primitive owns exact issued CALL word");if(call.instruction==s.throw_site&&(!s.throw_parent||s.throw_parent==s.current_parent)){c.store(e,BaseCase::context+0xF0,0x76543210);throw Failure("authored joined relation native failure");}
 Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=call.entry_esp+4;p.fs=0xABCD0000+U(call.phase.ordinal);if(eax)p.gp[U(R::Eax)]=*eax;
 if(call.instruction==0x41B70B3C&&s.return_high)p.gp[U(R::Ebx)]=0xAABBCCFE;if(call.instruction==0x41B71232){if(s.return_high)p.gp[U(R::Ebx)]=0xAABBCCFE;if(s.unknown_high)p.gp[U(R::Ebx)].reset();}
 FpPhase fp=c.fpin.initial;for(auto key:keys())if(index(key)<20)fp.fields[index(key)]=before.read_field(key,0,width(key));if(result)return_float(fp,*result);p.stack=c.m.cells;c.inputs.phases.emplace(call.phase.ordinal,std::move(p));c.fpin.phases.emplace(call.phase.ordinal,std::move(fp));c.last_phase=U(call.phase.ordinal);
}
void Effects::integer_virtual34_from_target(const Entry& e,const View& v,U table,U target){if(e.native().call.instruction==0x41B70B3C){++s.mode_count;s.current_parent=word(e.stack_bytes(e.reg(R::Ebp).read()+4,4));s.relation_parents.push_back(s.current_parent);s.relation_saved_fs=word(e.stack_bytes(e.reg(R::Esi).read()+0xA0,4));check((s.current_parent==0x41371E02||s.current_parent==0x41372277)&&word(e.stack_bytes(e.reg(R::Ebp).read()+8,4))==Joined::other&&word(e.stack_bytes(e.reg(R::Esi).read()+0xA4,4))==0x41B70A20,"both Loss CALLs enter actual Relation prologue/FS0 and exact other formal");check(e.reg(R::Ecx).read()==0x120000&&table==0x121000&&target==0x121134,"actual game_type virtual34 stays a named native primitive");finish(e,v,s.mode);}else{++s.final_count;check(e.native().call.instruction==0x41B71232&&table==0x161000&&target==0x161134&&e.reg(R::Ecx).read()==0x160000,"real Relation captures its final convar register target");finish(e,v,s.final_integer);}}
void Effects::network_virtual24_from_target(const Entry& e,const View& v,U table,U target){++s.network_count;check(e.reg(R::Ecx).read()==BaseCase::actor+8&&table==0x400000&&target==0x400124,"real Relation network24 owns current actor+8 target");finish(e,v,0xCAFE0000|s.network);}
void Effects::float_virtual30_from_target(const Entry& e,const View& v,U table,U target){auto& c=s.c;++s.convar_count;const U site=e.native().call.instruction,receiver=e.reg(R::Ecx).read();check((receiver==0x170000||receiver==0x180000)&&table==receiver+0x1000&&target==receiver+0x1130,"Loss actual convar30 captures selected primary/secondary target");if(site==0x41371EC8||site==0x4137233F){const U parent=site==0x41371EC8?0x41371E02u:0x41372277u;s.convar_parents.push_back(word(e.stack_bytes(c.frame-8,4)));const U relation_frame=((c.frame-0x18)&~15u)-0xB0;check(s.convar_parents.back()==parent&&word(e.stack_bytes(relation_frame+0xA4,4))==0x41B70A20&&e.native().call.entry_esp+4==c.frame,"real Relation RET4 restores actual Loss stack before TESTAL selects its convar branch");}finish(e,v,{},receiver==0x170000?bits(1):bits(2));}
void Effects::trace_virtual00_from_target(const Entry& e,const View& v,U t,U p){s.c.effects.trace_virtual00_from_target(e,v,t,p);}
void Effects::surface_virtual14_from_target(const Entry& e,const View& v,U t,U p){s.c.effects.surface_virtual14_from_target(e,v,t,p);}
void joined(){
 {Joined s;s.c.m.put(BaseCase::context+0x90,BaseCase::actor);s.bindings.missing_mode_occurrence=1;s.run();s.normal(0x42A3AAAB);check(s.mode_count==0&&s.convar_count==4&&s.convar_parents==std::vector<U>{0x41371E02,0x41372277},"both actual identity relations return ALtrue without any otherwise-unused mode binding");}
 {Joined s;s.c.m.put(BaseCase::context+0x90,0);s.bindings.missing_mode_occurrence=1;s.run();s.normal(0x429F5555);check(s.mode_count==0&&s.convar_count==0,"null-other native relation returns ALfalse without mode acquisition or completed callback");}
 for(bool equal:{false,true}){Joined s;if(!equal){s.c.m.put(BaseCase::actor+0x500,99);s.return_high=true;}s.run();s.normal(equal?0x42A3AAAB:0x429F5555);check(s.relation_parents==std::vector<U>{0x41371E02,0x41372277}&&s.convar_count==U(equal?4:0),"both actual Relation mode6 comparisons select Loss policy through AL with raw nonzero highEBX");}
 for(bool equal:{false,true}){Joined s;s.mode=0;if(!equal)s.c.m.put(BaseCase::actor+0x600,99);s.run();s.normal(equal?0x42A3AAAB:0x429F5555);check(s.network_count==2&&s.convar_count==U(equal?4:0),"both real Relation network/direct-team paths select native Loss coefficients");}
 {Joined s;s.mode=0;s.return_high=true;s.final_integer=1;s.c.m.put(0x42515D80,0x160000);s.run();s.normal(0x429F5555);check(s.final_count==2&&s.convar_count==0,"Loss TESTAL ignores nonzero raw Relation EAX high24 when native SETE gives ALfalse");}
 {Joined s;s.mode=0;s.unknown_high=true;s.c.m.put(0x42515D80,0x160000);s.run();s.normal(0x42A3AAAB);check(s.final_count==2&&s.convar_count==4,"Loss consumes known AL only while real Relation leaves raw EAX high24 unavailable");}
 for(U residue=0;residue<16;++residue){Joined s(0x6000+residue);s.run();s.normal(0x42A3AAAB);check(s.mode_count==2&&s.c.engine_count==1&&s.c.surface_count==1,"both relation entries and real Exit/Primary return correctly at all Loss caller residues");}
 for(U occurrence:{1u,2u}){Joined s;s.bindings.missing_mode_occurrence=occurrence;rejected([&]{s.run();},"missing actual relation operand rejects at its reached source prefix");check(s.mode_count==occurrence-1&&s.c.m.peek(BaseCase::context+0x10)==4&&s.convar_count==(occurrence==1?0u:2u),"unavailable binding preserves exact earlier Loss/Exit numerical and memory prefixes");}
 for(U site:{0x41B70B3Cu,0x41B70BB2u,0x41B71232u})for(bool late:{false,true}){Joined s;s.throw_site=site;s.throw_parent=late?0x41372277:0x41371E02;if(site!=0x41B70B3C)s.mode=0;if(site==0x41B71232)s.c.m.put(0x42515D80,0x160000);rejected([&]{s.run();},"native Relation primitive failure propagates through actual early/late Loss call");check(s.own_calls.back()==site&&s.c.m.peek(BaseCase::context+0xF0)==0x76543210&&s.c.m.peek(BaseCase::context+0x10)==4&&s.c.engine_count==U(late),"early/late failure retains its completed native prefix without Loss endpoint/pass publication");rejected([&]{(void)s.c.cpu.reg(R::Esp).read();},"failed Relation joint poisons shared CPU");rejected([&]{(void)s.c.fp.read_field({Field::Mxcsr,0},0,4);},"failed Relation joint poisons matching FP");rejected([&]{(void)s.c.flags.read(1);},"failed Relation joint poisons matching conditions");}
}
}
int main(){using namespace loss_relation_source_fixture;try{joined();std::cout<<"Loss/Relation recovered source joins: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Loss/Relation join after "<<checks<<": "<<e.what()<<'\n';return 1;}}
