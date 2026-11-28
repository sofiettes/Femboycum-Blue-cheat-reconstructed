#pragma push_macro("main")
#undef main
#define main generator_boundary_fixture_main
#include "candidate_history_generator_shared_native_tests.cpp"
#undef main
#pragma pop_macro("main")
#include "fc/candidate_history_growth_shared_native.hpp"
#include "fc/native_fmod_shared_native.hpp"
#include "native_fmod_x87_fixture.hpp"
#include "native_fmod_source_join_fixture.hpp"
namespace generator_fmod_join_fixture {
using namespace generator_shared_fixture;
struct UnreachedGrowth final:fc::CandidateHistoryGrowthSharedNativeEffects {
 void allocate_41da7b7c(const Entry&,const View&)override{throw Failure("unreached source growth allocation");}
 void fill_4200cf20(const Entry&,const View&)override{throw Failure("unreached source growth fill");}
 void copy_4200c9a0(const Entry&,const View&)override{throw Failure("unreached source growth copy");}
 void dispose_41da7be5(const Entry&,const View&)override{throw Failure("unreached source growth release");}
 void terminal_runtime_412a24c0(const Entry&,const View&)override{throw Failure("unreached growth terminal");}
 void terminal_runtime_412a3500(const Entry&,const View&)override{throw Failure("unreached growth terminal");}
 void terminal_runtime_42028cef(const Entry&,const View&)override{throw Failure("unreached growth terminal");}
};
struct Joined;
struct StoreSnapshot {
 U site{},token{},top{};
 std::array<std::uint8_t,4> memory{};
 Bytes status,tag,instruction,opcode,code_selector,data_pointer,data_selector,value;
};
bool same_bytes(const Bytes& a,const Bytes& b){return a.size==b.size&&std::equal(a.bytes.begin(),a.bytes.begin()+a.size,b.bytes.begin());}
U small_field(fc::CandidateNativeFpState& state,Key key){const auto bytes=state.read_field(key,0,width(key));U result=0;for(U n=0;n<bytes.size;++n)result|=U(bytes.bytes[n])<<(8*n);return result;}
struct Numeric final:fc::CandidateNativeFpInstructionBackend {
 Joined& s;NativeFmodX87Fixture x87;std::vector<Request> requests;std::vector<StoreSnapshot> parent_stores;
 explicit Numeric(Joined& s):s(s){}
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request&,const View&)override;
};
struct Effects final:fc::CandidateHistoryGeneratorSharedNativeEffects,fc::NativeFmodSharedNativeEffects {
 Joined& s;explicit Effects(Joined& s):s(s){}
 void grow_history_4134e3e0(const Entry&,const View&)override{throw Failure("completed growth callback forbidden");}
 void fill_4200cf20(const Entry&,const View&)override;
 void movement_4146b2e0(const Entry&,const View&)override;
 void fmod_42031040(const Entry&,const View&)override{throw Failure("completed fmod callback forbidden");}
 void guard_check_from_target(const Entry&,const View&,U,U)override;
 void report_42051423(const Entry&,const View&)override{throw Failure("unreached ordinary fmod reporter");}
};
struct Joined {
 Case c;UnreachedGrowth unused;native_fmod_join_fixture::Origins origins;Numeric numeric;Effects effects;
 fc::CandidateHistoryGrowthSharedNativeComponents growth;
 fc::CandidateHistoryGeneratorSharedNativeComponents common;
 fc::CandidateHistoryGeneratorSourceNativeComponents source;
 fc::NativeFmodSharedNativeComponents fmod;
 bool copied;std::vector<U> parents,stores;std::vector<double> arguments;std::vector<U> results;U throw_check_ordinal{};
 std::function<void(const Entry&,Phase&,FpPhase&)> on_check;
 explicit Joined(U top=0x6000,bool use_copied=true):c(false,2,top),numeric(*this),effects(*this),growth{unused},common{effects,numeric,c.components.origins},source{common,growth},fmod{effects,numeric,origins},copied(use_copied){
  c.m.map(0x42160000,0x10000);c.m.map(0x42520000,0x10000);native_fmod_join_fixture::seed(c.m);c.phase(copied);c.m.put(Case::owner+0x3C,bits(890));c.m.put(Case::owner+0x40,bits(550));
  // Both D9 5C stores have FOP 0x15C. Their supplied execution mappings
  // remain separate from one another and from the child's origin provider.
  for(auto& origin:common.origins.result_stores)origin.x87_opcode=std::uint16_t(0x15C);
 }
 void run(bool observed=false){if(observed)fc::history_generator_shared_trace_entry(c.parent,c.cpu,c.fp,c.flags,source,fmod);else fc::generate_candidate_context_history_with_abi_ordinary(c.parent,c.cpu,c.fp,c.flags,source,fmod);}
 void normal(){
  c.normal();const U continuation=copied?0x41343488u:0x413438F6u;
  check(parents==std::vector<U>{continuation,continuation},"selected generator fmod CALL repeats with its exact physical continuation");
  check(arguments==std::vector<double>{555,895}&&results==std::vector<U>{bits(195),bits(175)},"real remainder instructions reduce both widened arguments before parent FSTP32");
  check(c.m.peek(Case::owner+0x88)==bits(175)&&c.m.peek(Case::owner+0x260)==Case::bank+112,"generator publishes actual normalized phase and two real record extents");
  check(c.fill_count==1&&c.move_count==(copied?0u:2u)&&c.grow_count==0,"selected corridor uses only its reached fill and authored movement phases");
  check(stores==std::vector<U>{continuation,continuation},"selected parent FSTP site consumes both actual child ST0 returns");
  const auto& origin=common.origins.result_stores[copied?0:1];
  check(small_field(c.fp,{Field::X87ControlWord,0})==0x37F&&small_field(c.fp,{Field::X87TagWord,0})==0xFFFF&&(small_field(c.fp,{Field::X87StatusWord,0})&0x3800)==0,"both genuine child ST0 returns are popped and the caller control word is restored");
  check(small_field(c.fp,{Field::X87InstructionPointer,0})==origin.virtual_instruction&&small_field(c.fp,{Field::X87InstructionSelector,0})==origin.code_selector&&small_field(c.fp,{Field::X87Opcode,0})==0x15C,"final FP instruction metadata belongs to the actual parent result store");
  check(small_field(c.fp,{Field::X87DataPointer,0})==numeric.parent_stores.back().token&&small_field(c.fp,{Field::X87DataSelector,0})==origin.data_selector,"final FP data metadata uses the current parent store cell");
  check(std::none_of(origins.queries.begin(),origins.queries.end(),[](U site){return site==0x41343488||site==0x413438F6;}),"child origin provider is never substituted for either parent FSTP mapping");
 }
};
fc::CandidateNativeFpInstructionEffects Numeric::prepare_instruction(const Request& r,const View& v){
 requests.push_back(r);const U site=r.origin.evidence_instruction;
 if(native_fmod_join_fixture::handles_x87(r.opcode)){
  if(site==0x41343488||site==0x413438F6){
   const U n=site==0x41343488?0u:1u;const auto& o=s.common.origins.result_stores[n];
   check(r.origin.virtual_instruction==o.virtual_instruction&&r.origin.code_selector==o.code_selector&&r.origin.data_selector==o.data_selector&&r.origin.x87_opcode==0x15C,"parent FSTP origins retain their own genuine encoding and execution mapping");
   check(r.origin.memory_token==s.c.cpu.reg(R::Esp).read()+(n?0x44u:0x48u),"parent FSTP consumes its actual current returned ESP destination");
   StoreSnapshot before;before.site=site;before.token=*r.origin.memory_token;
   const auto memory=s.c.m.raw(before.token,4);std::copy(memory.begin(),memory.end(),before.memory.begin());
   before.status=v.read_field({Field::X87StatusWord,0},0,2);before.tag=v.read_field({Field::X87TagWord,0},0,2);
   before.top=((U(before.status.bytes[0])|(U(before.status.bytes[1])<<8))>>11)&7;
   before.instruction=v.read_field({Field::X87InstructionPointer,0},0,4);before.opcode=v.read_field({Field::X87Opcode,0},0,2);before.code_selector=v.read_field({Field::X87InstructionSelector,0},0,2);
   before.data_pointer=v.read_field({Field::X87DataPointer,0},0,4);before.data_selector=v.read_field({Field::X87DataSelector,0},0,2);before.value=v.read_field({Field::X87PhysicalRegister,std::uint8_t(before.top)},0,10);
   parent_stores.push_back(before);s.stores.push_back(site);
  }
  else if(r.opcode!=Op::Wait&&r.opcode!=Op::Fnstcw&&r.opcode!=Op::FnstswAx&&r.opcode!=Op::FnstswMemory16&&r.opcode!=Op::Fldcw){const auto o=s.origins.value(site);check(r.origin.virtual_instruction==o.virtual_instruction&&r.origin.code_selector==o.code_selector&&r.origin.data_selector==o.data_selector&&r.origin.x87_opcode==o.x87_opcode,"child source requests retain their separate genuine site mappings");}
  auto result=x87.prepare_instruction(r,v);
  if((site==0x41343488||site==0x413438F6)&&result.writeback==fc::CandidateNativeFpWriteback::Produced)s.results.push_back(word({result.result.bytes.data(),result.result.size}));
  return result;
 }
 return s.c.numeric.prepare_instruction(r,v);
}
void Effects::fill_4200cf20(const Entry& e,const View& v){s.c.effects.method(Primitive::Fill,e,v);}
void Effects::movement_4146b2e0(const Entry& e,const View& v){
 // This is only the published fixture's authored opaque returned phase. No
 // movement implementation is linked or recovered by the fmod source join.
 s.c.effects.method(Primitive::Movement,e,v);
}
void Effects::guard_check_from_target(const Entry& e,const View& v,U checker,U checked){
 auto& c=s.c;const auto call=e.native().call;const U bp=e.reg(R::Ebp).read(),parent=word(e.stack_bytes(bp+4,4));
 check(call.instruction==0x420507B4&&call.return_eip==0x420507BA&&word(e.stack_bytes(call.entry_esp,4))==0x420507BA&&checker==0x41DA96E0,"child enters actual captured checker CALL after real helper frames");
 check((parent==0x41343488||parent==0x413438F6)&&bp==c.frame-8&&e.reg(R::Ecx).read()==checked,"checker uses the actual generator frame minus its CALL and saved EBP words");
 check(checked==0x420498D0||checked==0x420507F0,"ordinary finite operands select a pinned source remainder or signed-zero handler");
 const auto first=e.stack_bytes(bp+8,8);W x=0;for(U n=0;n<8;++n)x|=W(first[n])<<(8*n);const auto second=e.stack_bytes(bp+16,8);W y=0;for(U n=0;n<8;++n)y|=W(second[n])<<(8*n);check(std::bit_cast<double>(y)==360,"actual second binary64 formal remains modulus360");s.arguments.push_back(std::bit_cast<double>(x));s.parents.push_back(parent);
 if(s.parents.size()==s.throw_check_ordinal){store(e,Case::owner+0x1F0,0x76543210);throw Failure("actual nested checker failure");}
 Phase phase;for(U n=0;n<8;++n)phase.gp[n]=e.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4;phase.fs=0xF0000000u+U(call.phase.ordinal);phase.site=call.instruction;FpPhase numerical=c.fpin.initial;for(auto key:keys())numerical.fields[index(key)]=v.read_field(key,0,width(key));if(s.on_check)s.on_check(e,phase,numerical);phase.stack=c.m.regions.at(0x1000);c.inputs.phases.emplace(call.phase.ordinal,std::move(phase));c.fpin.phases.emplace(call.phase.ordinal,std::move(numerical));c.last_phase=U(call.phase.ordinal);
}
void joined(){
 for(bool copied:{true,false})for(bool observed:{false,true}){Joined s(0x6000,copied);s.run(observed);s.normal();check(std::count_if(s.numeric.requests.begin(),s.numeric.requests.end(),[](const Request& r){return r.opcode==Op::Fprem;})==2,"both child computations use actual FPREM instructions without a host fmod callback");}
 for(bool copied:{true,false})for(U residue=0;residue<16;++residue){Joined s(0x6000+residue,copied);s.run();s.normal();check(s.c.cpu.reg(R::Esp).read()==0x6004+residue,"child plain RET retains outgoing area while parent owns physical RET4");}
 for(bool copied:{true,false})for(U ordinal:{1u,2u}){Joined s(0x6000,copied);s.throw_check_ordinal=ordinal;rejected([&]{s.run();},"early/late actual checker failure escapes both source frames");check(s.c.m.peek(Case::owner+0x1F0)==0x76543210&&s.parents.back()==(copied?0x41343488u:0x413438F6u)&&s.results.size()==ordinal-1,"nested failure keeps only earlier child results and actual native prefix");rejected([&]{(void)s.c.cpu.reg(R::Esp).read();},"nested checker failure poisons shared CPU");rejected([&]{(void)s.c.fp.read_field({Field::X87StatusWord,0},0,2);},"nested checker failure poisons shared FP");rejected([&]{(void)s.c.flags.read(1);},"nested checker failure poisons conditions");}
 for(bool copied:{true,false}){
  Joined s(0x6000,copied);s.origins.missing=0x42048A01;
  rejected([&]{s.run();},"required child origin has no whole-fmod fallback");
  check(s.parents.empty()&&s.results.empty()&&s.c.fill_count==1,"missing child mapping retains reached fill before actual checker or parent FSTP");
 }
 for(bool copied:{true,false}){
  Joined s(0x6000,copied);s.on_check=[&](const Entry&,Phase&,FpPhase&){if(s.parents.size()==1)s.origins.missing=0x42048A01;};
  rejected([&]{s.run();},"second child missing origin follows the first real remainder/store");
  check(s.parents.size()==1&&s.results==std::vector<U>{bits(195)},"late unavailable mapping retains actual first child result only");
 }
 for(bool copied:{true,false})for(U ordinal:{1u,2u}){
  Joined s(0x6000,copied);
  if(ordinal==1)s.c.m.missing=0x42529000;
  else s.on_check=[&](const Entry&,Phase&,FpPhase&){if(s.parents.size()==1)s.c.m.missing=0x42529000;};
  rejected([&]{s.run();},"unavailable current checker operand rejects at the child's actual read");
  check(s.parents.size()==ordinal-1&&s.results.size()==ordinal-1,"missing checker operand preserves only earlier completed child/store phases");
 }
 for(bool copied:{true,false})for(U ordinal:{1u,2u})for(U prefix=0;prefix<4;++prefix){
  Joined s(0x6000,copied);
  s.on_check=[&](const Entry&,Phase&,FpPhase&){if(s.parents.size()==ordinal){s.c.m.failed=s.c.frame+(copied?0x48u:0x44u);s.c.m.prefix=prefix;}};
  rejected([&]{s.run();},"parent partial FSTP store rejects after child source returned normally");
  check(s.numeric.parent_stores.size()==ordinal&&s.parents.size()==ordinal,"partial parent publication cannot invoke the next child");
  const auto& before=s.numeric.parent_stores.back();const auto expected=bytes(bits(ordinal==1?195.0f:175.0f));
  for(U n=0;n<4;++n)check(s.c.m.raw(before.token+n,1)[0]==(n<prefix?expected[n]:before.memory[n]),"parent result publishes exactly its little-endian byte prefix");
  check(same_bytes(s.c.fp.read_field({Field::X87StatusWord,0},0,2),before.status)&&same_bytes(s.c.fp.read_field({Field::X87TagWord,0},0,2),before.tag),"failed parent FSTP leaves the pre-store TOP and tags intact");
  check(same_bytes(s.c.fp.read_field({Field::X87PhysicalRegister,std::uint8_t(before.top)},0,10),before.value),"failed parent FSTP retains the actual returned extended ST0 value");
  check(same_bytes(s.c.fp.read_field({Field::X87InstructionPointer,0},0,4),before.instruction)&&same_bytes(s.c.fp.read_field({Field::X87Opcode,0},0,2),before.opcode)&&same_bytes(s.c.fp.read_field({Field::X87InstructionSelector,0},0,2),before.code_selector),"failed memory publication cannot commit prepared parent instruction metadata");
  check(same_bytes(s.c.fp.read_field({Field::X87DataPointer,0},0,4),before.data_pointer)&&same_bytes(s.c.fp.read_field({Field::X87DataSelector,0},0,2),before.data_selector),"failed memory publication cannot commit prepared parent data metadata");
 }
 for(bool copied:{true,false}){
  Joined s(0x6000,copied);
  s.on_check=[&](const Entry& e,Phase& phase,FpPhase&){
   if(s.parents.size()!=1)return;
   constexpr U delta=0x1000;const U low=e.reg(R::Ebp).read()-0x320,high=s.c.q+8;
   const auto old=e.stack_bytes(low,high-low);const std::vector<std::uint8_t> image(old.begin(),old.end());
   e.native().storage.write_bytes(low+delta,image);phase.gp[U(R::Esp)]=e.native().call.entry_esp+4+delta;phase.gp[U(R::Ebp)]=e.reg(R::Ebp).read()+delta;s.c.q+=delta;s.c.frame+=delta;
  };
  s.run();s.normal();check(s.c.cpu.reg(R::Esp).read()==0x7004,"current child checker frame redirects parent locals, genuine FSTP cells and physical return");
 }
}
}
int main(){using namespace generator_fmod_join_fixture;try{joined();std::cout<<"Generator/fmod recovered source join: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Generator/fmod join after "<<checks<<": "<<e.what()<<'\n';return 1;}}
