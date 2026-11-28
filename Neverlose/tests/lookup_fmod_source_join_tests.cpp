// Reuse only authored checked storage and existing approved source components.
// Included legacy suites are compiled for their fixtures, never executed here.
#pragma push_macro("main")
#undef main
#define main unused_lookup_fmod_connected_entry_suite
#include "entry_connected_source_join_tests.cpp"
#undef main
#pragma pop_macro("main")
#include "fc/native_fmod_shared_native.hpp"
#include "native_fmod_source_join_fixture.hpp"
#include "native_fmod_x87_fixture.hpp"

namespace lookup_fmod_join_fixture {
using namespace entry_connected_join_fixture;
struct Required;
struct Numeric final:fc::CandidateNativeFpInstructionBackend {
 Required& owner;NativeFmodX87Fixture x87;std::vector<Request> requests;
 explicit Numeric(Required& value):owner(value){}
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request&,const View&)override;
};
struct GeneratorEffects final:fc::CandidateHistoryGeneratorSharedNativeEffects {
 Required& owner;explicit GeneratorEffects(Required& value):owner(value){}
 void grow_history_4134e3e0(const Entry&,const View&)override{throw Failure("whole growth callback forbidden");}
 void fill_4200cf20(const Entry&,const View&)override;
 void movement_4146b2e0(const Entry&,const View&)override{throw Failure("copied generator route acquired named movement");}
 void fmod_42031040(const Entry&,const View&)override{throw Failure("whole fmod callback forbidden");}
};
struct MathEffects final:fc::NativeFmodSharedNativeEffects {
 Required& owner;explicit MathEffects(Required& value):owner(value){}
 void guard_check_from_target(const Entry&,const View&,U,U)override;
 void report_42051423(const Entry&,const View&)override{throw Failure("ordinary finite route acquired error reporter");}
};
struct Required {
 static constexpr U owner_address=Joined::context+0xCE0;
 Connected c;native_fmod_join_fixture::Origins origins;Numeric numeric;
 GeneratorEffects generator_effects;MathEffects math_effects;
 fc::CandidateHistoryGeneratorSharedNativeComponents generator_common;
 fc::CandidateHistoryGeneratorSourceNativeComponents generator;
 fc::CandidateHistoryLookupSourceNativeComponents lookup;
 fc::CandidateEntryTestConnectedNativeComponents entry;
 fc::NativeFmodSharedNativeComponents fmod;
 U generator_frame{},checker_calls{},throw_checker{};std::vector<U> parent_stores,stored_values;
 explicit Required(U top=0x6000):c(top),numeric(*this),generator_effects(*this),math_effects(*this),
  generator_common{generator_effects,numeric,{}},generator{generator_common,c.growth},
  lookup{c.lookup_common,generator},entry{c.matrix,lookup},fmod{math_effects,numeric,origins}{
  auto& m=c.base.matrix.m;m.map(0x42160000,0x10000);native_fmod_join_fixture::seed(m);
  c.generator_effects.allow_fill=true;
  m.put(owner_address,1);m.put(owner_address+0x2C,1);m.put(owner_address+0x38,1);
  m.put(owner_address+0x7C,1);m.raw(owner_address+0x94,1)[0]=1;m.raw(owner_address+0x84,1)[0]=1;
  m.put(owner_address+0x3C,bits(555));m.put(owner_address+0x24C,0);m.put(owner_address+0x88,0);
  m.put(owner_address+0x224,0x0100);m.put(owner_address+0x260,Joined::history);
  m.put(owner_address+0x264,Joined::history+16*56);m.put(0x4223DC24,64);
  m.put(0x4206CDC8,0);m.put(0x4206CDCC,0x40768000);
  m.put(0x4206CDD0,0xC3B40000);m.put(0x4206CDD4,0x43340000);
  m.put(0x4206CDD8,0x43B40000);m.put(0x4206CDDC,0xC3340000);
  for(U n=0;n<2;++n){auto& origin=generator_common.origins.result_stores[n];
   origin.virtual_instruction=0x74420000+n*16;origin.code_selector=std::uint16_t(0x51+n);
   origin.data_selector=std::uint16_t(0x61+n);origin.x87_opcode=std::uint16_t(0x15C);
  }
 }
 void generated(){
  auto& m=c.base.matrix.m;
  check(checker_calls==1&&parent_stores==std::vector<U>{0x41343488}&&stored_values==std::vector<U>{bits(195)},"actual generated phase enters checker, FPREM and the genuine parent FSTP32");
  check(std::count_if(numeric.requests.begin(),numeric.requests.end(),[](const Request& r){return r.opcode==Op::Fprem;})==1,"source remainder uses an actual instruction rather than a completed fmod callback");
  check(m.peek(owner_address+0x88)==bits(-165)&&m.peek(Joined::context+0xF40)==Joined::history+56,"real remainder normalization and descriptor publication survive all nested source returns");
  check(c.generator_effects.fills==1&&m.peek(Joined::history)==0x0100&&m.peek(Joined::history+0x1C)==bits(.25f),"source generates a valid literal header and timestamp before lookup scans it");
  check(m.reads[Joined::history+1]>0,"lookup consumes the valid byte of the actual generated record");
 }
};
fc::CandidateNativeFpInstructionEffects Numeric::prepare_instruction(const Request& request,const View& before){
 requests.push_back(request);const U site=request.origin.evidence_instruction;
 if(native_fmod_join_fixture::handles_x87(request.opcode)){
  const bool parent=site==0x41343488||site==0x413438F6;
  if(parent){
   const U n=site==0x41343488?0u:1u;const auto& origin=owner.generator_common.origins.result_stores[n];
   check(request.opcode==Op::Fstp32&&request.origin.virtual_instruction==origin.virtual_instruction&&request.origin.code_selector==origin.code_selector&&request.origin.data_selector==origin.data_selector&&request.origin.x87_opcode==0x15C,"generator result uses independent genuine FOP and execution metadata");
   check(request.origin.memory_token==owner.c.base.matrix.cpu.reg(R::Esp).read()+(n?0x44u:0x48u),"generator FSTP follows the actual current returned physical ESP");
   owner.parent_stores.push_back(site);
  }else if(request.opcode!=Op::Wait&&request.opcode!=Op::Fnstcw&&request.opcode!=Op::FnstswAx&&request.opcode!=Op::FnstswMemory16&&request.opcode!=Op::Fldcw){
   const auto origin=owner.origins.value(site);
   check(request.origin.virtual_instruction==origin.virtual_instruction&&request.origin.code_selector==origin.code_selector&&request.origin.data_selector==origin.data_selector&&request.origin.x87_opcode==origin.x87_opcode,"child numerical source retains its own execution-origin provider");
  }
  auto result=x87.prepare_instruction(request,before);
  if(parent&&result.writeback==fc::CandidateNativeFpWriteback::Produced)owner.stored_values.push_back(word({result.result.bytes.data(),result.result.size}));
  return result;
 }
 return owner.c.base.matrix.numeric.prepare_instruction(request,before);
}
void GeneratorEffects::fill_4200cf20(const Entry& entry,const View& before){
 owner.generator_frame=entry.native().call.pre_call_esp;
 owner.c.generator_effects.fill_4200cf20(entry,before);
}
void MathEffects::guard_check_from_target(const Entry& entry,const View& before,U checker,U target){
 auto& state=owner.c.base.matrix;const auto call=entry.native().call;const U bp=entry.reg(R::Ebp).read();++owner.checker_calls;
 check(call.instruction==0x420507B4&&call.return_eip==0x420507BA&&word(entry.stack_bytes(call.entry_esp,4))==0x420507BA,"nested checker receives its exact source CALL and physical return word");
 check(bp==owner.generator_frame-8&&word(entry.stack_bytes(bp+4,4))==0x41343488,"fmod's real frame belongs to the reached generator CALL");
 check(checker==0x41DA96E0&&target==0x420498D0&&entry.reg(R::Ecx).read()==target,"finite source dispatch captures the actual checker and current handler");
 auto real=[&](U offset){const auto bytes=entry.stack_bytes(bp+offset,8);W value=0;for(U n=0;n<8;++n)value|=W(bytes[n])<<(8*n);return std::bit_cast<double>(value);};
 check(real(8)==555&&real(16)==360,"actual binary64 formals retain the independently seeded angle and modulus");
 if(owner.throw_checker){store(entry,Joined::context+0xEFC,0x76543210);throw Failure("authored exact checker failure");}
 Phase phase;for(U n=0;n<8;++n)phase.gp[n]=entry.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4;
 phase.fs=0xB0000000u+U(call.phase.ordinal);phase.site=call.instruction;
 FpPhase numerical=state.fpin.initial;for(auto key:keys())numerical.fields[index(key)]=before.read_field(key,0,width(key));
 phase.stack=state.m.regions.at(0x1000);state.inputs.phases.emplace(call.phase.ordinal,std::move(phase));state.fpin.phases.emplace(call.phase.ordinal,std::move(numerical));
}
void lookup_cases(){
 for(U residue=0;residue<16;++residue){
  Required r(0x6000+residue);auto& state=r.c.base.matrix;const U q=0x6000+residue;
  state.cpu.define_register(R::Ecx,Joined::context);state.cpu.define_register(R::Esp,q);state.m.put(q,1);
  const auto call=state.cpu.begin_call(0x414002B8,5);
  fc::find_candidate_history_with_abi_baseline_ordinary(call,state.cpu,state.fp,state.flags,r.lookup,r.fmod);
  r.generated();check(state.cpu.reg(R::Esp).read()==q+4&&state.cpu.reg(R::Eax).read()==Joined::history,"real generated lookup owns its own RET4 and selected record result");
  for(auto [reg,value]:std::array<std::pair<R,U>,4>{{{R::Ebp,0x44444444},{R::Ebx,0x11111111},{R::Esi,0x22222222},{R::Edi,0x33333333}}})check(state.cpu.reg(reg).read()==value,"nested source calls preserve the actual lookup saved GP cells");
 }
 for(bool checker_failure:{false,true}){
  Required r;auto& state=r.c.base.matrix;r.throw_checker=checker_failure?1u:0u;
  if(!checker_failure)r.origins.missing=0x4204885A;
  state.cpu.define_register(R::Ecx,Joined::context);state.cpu.define_register(R::Esp,0x6000);state.m.put(0x6000,1);const auto call=state.cpu.begin_call(0x414002B8,5);
  rejected([&]{fc::find_candidate_history_with_abi_baseline_ordinary(call,state.cpu,state.fp,state.flags,r.lookup,r.fmod);},"late reached child failure escapes the real lookup/generator source frames");
  check(r.checker_calls==1&&r.parent_stores.empty()&&state.m.peek(Joined::context+0xEE4)==Case::actor&&state.m.peek(Joined::context+0xF40)==Joined::history+56,"late failure retains accepted actor and descriptor extent before any parent result store");
  if(!checker_failure)check(std::count_if(r.numeric.requests.begin(),r.numeric.requests.end(),[](const Request& request){return request.opcode==Op::Fprem;})==1,"missing post-remainder child origin follows a real completed remainder instruction");
 }
}
}
int main(){using namespace lookup_fmod_join_fixture;try{lookup_cases();std::cout<<"Lookup/fmod source join: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Lookup/fmod source join after "<<checks<<": "<<e.what()<<'\n';return 1;}}
