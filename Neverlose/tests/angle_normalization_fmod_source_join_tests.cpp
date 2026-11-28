#pragma push_macro("main")
#undef main
#define main normalization_boundary_fixture_main
#include "candidate_angle_normalization_native_tests.cpp"
#undef main
#pragma pop_macro("main")
#include "native_fmod_source_join_fixture.hpp"
#include "native_fmod_x87_fixture.hpp"
namespace normalization_fmod_join {
using namespace normalization_native_fixture;
struct Joined;
struct Forbidden final:fc::CandidateAngleNormalizationNativeEffects{void fmod_42031040(const Entry&,const View&)override{throw Failure("completed normalization fmod callback forbidden");}};
struct Numeric final:fc::CandidateNativeFpInstructionBackend{
 Joined& j;NativeFmodX87Fixture actual;std::vector<Request> requests;explicit Numeric(Joined& j):j(j){}
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request&,const View&)override;
};
struct Effects final:fc::NativeFmodSharedNativeEffects{
 Joined& j;explicit Effects(Joined& j):j(j){}
 void guard_check_from_target(const Entry&,const View&,U,U)override;
 void report_42051423(const Entry&,const View&)override{throw Failure("unreached joined fmod reporter");}
};
struct Joined{
 Case c;Forbidden forbidden;Numeric numeric;Effects effects;native_fmod_join_fixture::Origins origins;
 fc::NativeFmodSharedNativeComponents fmod;fc::CandidateAngleNormalizationNativeComponents parent;
 U guards{},last_phase{},throw_occurrence{},parent_stores{};std::vector<U> callers;std::vector<std::array<W,2>> arguments;
 std::function<void(const Entry&,Phase&,FpPhase&)> action;
 explicit Joined(U top=0x6000):c(false,top),numeric(*this),effects(*this),fmod{effects,numeric,origins},parent{forbidden,numeric,c.components.origins}{
  for(auto& origin:parent.origins.result_stores)origin.x87_opcode=std::uint16_t{0x15C};
  for(U a=c.frame-0x800;a<c.frame;++a)c.m.byte(a,0xA5);
  native_fmod_join_fixture::seed(c.m);c.m.reads.clear();c.m.writes.clear();
 }
 void run(){fc::normalize_candidate_angles_with_abi_ordinary(c.parent,c.cpu,c.fp,c.flags,parent,fmod);}
 void normal(U object=Case::angles){check(c.cpu.reg(R::Esp).read()==c.q&&c.cpu.reg(R::Eax).read()==object,"real fmod plain RET retains fixed outgoing area and normalization physical return");check(c.cpu.reg(R::Esi).read()==0x22222222&&c.cpu.reg(R::Edi).read()==0x33333333,"normalization physical saves restored after actual nested fmod frames");check(callers==std::vector<U>{0x415737A7,0x41573859}&&guards==2&&parent_stores==2,"both normalization calls enter real fmod loader/dispatcher and return before each parent FSTP32");check(c.cpu.exception_chain_head()==0xFA000000+last_phase,"normalization retains actual guard-returned FS0 through fmod/source classifier/cookie");check(std::all_of(arguments.begin(),arguments.end(),[](auto a){return a[1]==0x4076800000000000ull;}),"real fmod guard observes both exact binary64 modulus360 cells");}
};
fc::CandidateNativeFpInstructionEffects Numeric::prepare_instruction(const Request& r,const View& v){
 requests.push_back(r);const bool parent=r.origin.evidence_instruction==0x415737A7||r.origin.evidence_instruction==0x41573859;
 if(parent){const U n=r.origin.evidence_instruction==0x415737A7?0u:1u;++j.parent_stores;const auto& expected=j.parent.origins.result_stores[n];check(r.opcode==Op::Fstp32&&r.origin.virtual_instruction==expected.virtual_instruction&&r.origin.code_selector==expected.code_selector&&r.origin.data_selector==expected.data_selector&&r.origin.x87_opcode==expected.x87_opcode&&r.origin.memory_token==j.c.cpu.reg(R::Esp).read()+(n?0x14u:0x18u),"parent two genuine narrowing origins remain distinct from child46 mappings and use current ESP");}
 else if(std::find_if(native_fmod_join_fixture::origin_sites.begin(),native_fmod_join_fixture::origin_sites.end(),[&](auto s){return s.evidence==r.origin.evidence_instruction;})!=native_fmod_join_fixture::origin_sites.end()){
  const auto expected=j.origins.value(r.origin.evidence_instruction);check(r.origin.virtual_instruction==expected.virtual_instruction&&r.origin.code_selector==expected.code_selector&&r.origin.data_selector==expected.data_selector&&r.origin.x87_opcode==expected.x87_opcode,"each reached fmod computation retains its separate genuine code origin/FOP");}
 if(native_fmod_join_fixture::handles_x87(r.opcode))return actual.prepare_instruction(r,v);
 return j.c.backend.prepare_instruction(r,v);
}
void Effects::guard_check_from_target(const Entry& e,const View& before,U checker,U checked){
 auto& c=j.c;const auto call=e.native().call;++j.guards;check(call.instruction==0x420507B4&&checker==0x41DA96E0&&(checked==0x420498D0||checked==0x420507F0),"only actual target-aware guard primitive remains inside recovered fmod");check(word(e.stack_bytes(call.entry_esp,4))==0x420507BA,"actual internal guard has its own physical return word");const U bp=e.reg(R::Ebp).read();j.callers.push_back(word(e.stack_bytes(bp+4,4)));std::array<W,2> args{};for(U n=0;n<2;++n){const auto b=e.stack_bytes(bp+8+n*8,8);for(U k=0;k<8;++k)args[n]|=W(b[k])<<(k*8);}j.arguments.push_back(args);check(bp==c.frame-8&&j.callers.back()==(j.guards==1?0x415737A7u:0x41573859u),"nested fmod owns EBP/local frame below the same current normalization argument area");
 if(j.throw_occurrence==j.guards){const auto b=bytes(0x76543210);e.native().storage.write_bytes(Case::other,b);throw Failure("actual guard failure");}
 Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=call.entry_esp+4;p.fs=0xFA000000+U(call.phase.ordinal);
 FpPhase fp;for(auto key:keys())fp.fields[index(key)]=before.read_field(key,0,width(key));if(j.action)j.action(e,p,fp);p.stack=c.m.cells;j.last_phase=U(call.phase.ordinal);c.inputs.phases.emplace(call.phase.ordinal,std::move(p));c.fpin.phases.emplace(call.phase.ordinal,std::move(fp));
}
void cases(){
 struct Row{U p,y,r,po,yo,ro;};constexpr Row rows[]{{0,0,0,0,0,0},{0x43BE0000,0xC3BE0000,0x42C80000,0x41A00000,0xC1A00000,0x42340000},{0xC3BE0000,0x43BE0000,0xC2C80000,0xC1A00000,0x41A00000,0xC2340000},{0xC3340000,0x43340000,0x80000000,0xC2B20000,0x43340000,0x80000000},{0x7FC12345,0x7F800000,0x7F812345,0,0,0xC2340000}};
 for(auto row:rows){Joined j;j.c.m.put(Case::angles,row.p);j.c.m.put(Case::angles+4,row.y);j.c.m.put(Case::angles+8,row.r);j.run();j.normal();check(j.c.m.peek(Case::angles)==row.po&&j.c.m.peek(Case::angles+4)==row.yo&&j.c.m.peek(Case::angles+8)==row.ro,"real fmod normalization retains independent literal sign/wrap/clamp results");check(!j.origins.queries.empty()&&j.numeric.actual.last_host_restored,"real child source requests genuine origins and isolated numeric instructions restore host");}
 for(U residue=0;residue<16;++residue){Joined j(0x6000+residue);j.c.m.put(Case::angles,0x43BE0000);j.c.m.put(Case::angles+4,0xC3BE0000);j.run();j.normal();check(j.c.m.peek(Case::angles)==0x41A00000&&j.c.m.peek(Case::angles+4)==0xC1A00000,"both source children and fixed argument cells preserve all16 caller residues");}
 {Joined j;j.c.m.put(Case::angles+4,bits(380));j.c.m.put(Case::other,bits(370));j.c.m.put(Case::other+8,bits(100));j.action=[&](const Entry&,Phase& p,FpPhase&){if(j.guards==1)p.gp[U(R::Esi)]=Case::other;};j.run();j.normal(Case::other);check(j.c.m.peek(Case::angles+4)==bits(380)&&j.c.m.peek(Case::other+4)==bits(20)&&j.c.m.peek(Case::other)==bits(10)&&j.c.m.peek(Case::other+8)==bits(45)&&j.arguments[1][0]==std::bit_cast<W>(370.0),"actual checker returned ESI directs fresh second input, publication and returned object");}
 {Joined j;j.c.m.put(Case::angles,bits(30));j.c.m.put(Case::angles+4,bits(380));j.action=[&](const Entry&,Phase&,FpPhase&){if(j.guards==1)j.c.m.missing=Case::angles;};rejected([&]{j.run();},"missing later pitch follows completed first real fmod");check(j.guards==1&&j.parent_stores==1&&j.c.m.peek(Case::angles+4)==bits(20)&&j.c.m.peek(Case::angles)==bits(30),"late unavailable input retains actual yaw publication and untouched pitch");}
 for(U n:{1u,2u}){Joined j;j.throw_occurrence=n;rejected([&]{j.run();},"actual nested guard failure propagates without completed fmod substitution");check(j.guards==n&&j.parent_stores==n-1&&j.c.m.peek(Case::other)==0x76543210,"guard failure preserves exact earlier narrowing prefix and native mutation");rejected([&]{(void)j.c.cpu.reg(R::Esp).read();},"failed guard poisons shared CPU");rejected([&]{(void)j.c.fp.read_field({Field::Mxcsr,0},0,4);},"failed guard poisons shared FP");}
 {Joined j;j.action=[&](const Entry&,Phase&,FpPhase&){if(j.guards==2)j.origins.missing=0x4204885A;};rejected([&]{j.run();},"late absent child origin stops before its reached numerical store");check(j.guards==2&&j.parent_stores==1,"late missing origin preserves first parent store without second narrowing");}
 {Joined j;j.c.m.put(Case::angles+4,bits(380));j.action=[&](const Entry&,Phase&,FpPhase&){if(j.guards==1){j.c.m.failed_address=j.c.frame+0x18;j.c.m.prefix=2;}};rejected([&]{j.run();},"partial parent FSTP store rejects after complete recovered child return");check(j.c.m.peek(j.c.frame+0x18)==0xA5A50000&&j.parent_stores==1,"partial store preserves written bytes before suppressed parent pop");const auto b=j.c.fp.read_field({Field::X87StatusWord,0},0,2);check(((U(b.bytes[0])|(U(b.bytes[1])<<8))&0x3800)==0x3800,"failed parent memory publication does not commit its x87 pop");}
}
}
int main(){using namespace normalization_fmod_join;try{cases();std::cout<<"Normalization/fmod source joins: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Normalization/fmod join after "<<checks<<": "<<e.what()<<'\n';return 1;}}
