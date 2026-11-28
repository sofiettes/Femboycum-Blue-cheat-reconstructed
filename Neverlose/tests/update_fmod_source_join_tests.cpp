#pragma push_macro("main")
#undef main
#define main update_connected_compatibility_fixture_main
#include "target_feedback_update_source_native_tests.cpp"
#include "connected_feedback_policy_fixture.hpp"
#undef main
#pragma pop_macro("main")
#include "native_fmod_source_join_fixture.hpp"
#include "native_fmod_x87_fixture.hpp"

namespace update_fmod_join {
using namespace update_source_native_fixture;
struct Joined;
struct Numeric final:fc::CandidateNativeFpInstructionBackend {
 Joined& j;NativeFmodX87Fixture native;std::vector<Request> requests;
 explicit Numeric(Joined& j):j(j){}
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request&,const View&)override;
};
struct Parent final:fc::TargetFeedbackUpdateNativeEffects {
 Case& c;explicit Parent(Case& c):c(c){}
 void history_413f3ac0(const Entry&,const View&)override{throw Failure("completed History callback forbidden");}
 void bounds_412f6f30(const Entry&,const View&)override{throw Failure("completed Bounds callback forbidden");}
 void resource_41b68fe0(const Entry&,const View&)override{throw Failure("completed Resource callback forbidden");}
 void scalar_4136df20(const Entry&,const View&)override{throw Failure("completed Scalar callback forbidden");}
 void trace_virtual14_from_target(const Entry& e,const View& v,U t,U p)override{c.effects.trace_virtual14_from_target(e,v,t,p);}
 void fmod_42031040(const Entry&,const View&)override{throw Failure("completed Update remainder callback forbidden");}
};
struct Effects final:fc::NativeFmodSharedNativeEffects {
 Joined& j;explicit Effects(Joined& j):j(j){}
 void guard_check_from_target(const Entry&,const View&,U,U)override;
 void report_42051423(const Entry&,const View&)override{throw Failure("unreached Update math reporter");}
};
constexpr std::array<U,4> sites{0x413FDCDD,0x413FDE2D,0x413FE5AD,0x413FE675};
constexpr std::array<U,4> offsets{0x2C,0x28,0x24,0x20};
struct Store {U site{},token{};std::array<std::uint8_t,4> memory{},result{};FpPhase fp;};
bool same(const Bytes& a,const Bytes& b){return a.size==b.size&&std::equal(a.bytes.begin(),a.bytes.begin()+a.size,b.bytes.begin());}
struct Joined {
 Case c;SourceCase source;Numeric numeric;Parent parent;Effects effects;
 native_fmod_join_fixture::Origins origins;fc::NativeFmodSharedNativeComponents math;
 std::vector<U> callers;std::vector<std::array<W,2>> arguments;std::map<U,U> outgoing;std::vector<Store> stores;
 U throw_check{},failure_prefix{};std::optional<U> fail_store;
 std::function<void(const Entry&,Phase&,FpPhase&)> on_check;
 explicit Joined(bool resource=true,bool positive=false,U top=0x6000):c(false,resource,top),source(c,positive),numeric(*this),parent(c),effects(*this),math{effects,numeric,origins}{
  native_fmod_join_fixture::seed(c.m);
  for(auto& o:c.origins.result_stores)o.x87_opcode=std::uint16_t{0x15C};
  for(auto& o:c.transform.origins.result_stores)o.x87_opcode=std::uint16_t{0x15C};
  c.m.reads.clear();c.m.writes.clear();
 }
 void run(bool observed=false){
  connected_feedback_policy_fixture::Unreached unused;
  fc::CandidateDirectionAnglesNativeComponents direction{c.effects,numeric,c.transform.origins};
  fc::TargetFeedbackUpdateNativeComponents common{c.common,parent,c.effects,direction,c.operands,numeric,c.resource_components};
  fc::CandidateAngleVectorsNativeComponents angles{unused,source.numeric,{}};
  fc::CandidateMatrixProcessorSharedNativeComponents matrices{c.resource_data,c.effects,unused,c.effects,angles,source.bindings,source.numeric};
  fc::CandidateEntryTestMatrixNativeComponents matrix_entry{source.entry,matrices};
  fc::CandidateHistoryLookupSharedNativeComponents lookup_common{c.common,unused,source.bindings};
  fc::CandidateHistoryGeneratorSharedNativeComponents generator_common{unused,source.numeric,{}};
  fc::CandidateHistoryGrowthSharedNativeComponents growth{unused};
  fc::CandidateHistoryGeneratorSourceNativeComponents generator{generator_common,growth};
  fc::CandidateHistoryLookupSourceNativeComponents lookup{lookup_common,generator};
  fc::CandidateEntryTestConnectedNativeComponents entry{matrix_entry,lookup};
  fc::CandidateHistoryConnectedNativeComponents history{source.history_common,entry};
  fc::ScalarWithoutTargetTraceNativeComponents without{c.common,c.resource_data,c.effects,unused,source.bindings,source.numeric};
  fc::PointScalarTraceNativeComponents traces{source.scalar,without};
  connected_feedback_policy_fixture::GateNumeric gate_numeric(source.numeric);
  fc::PointScalarTargetGateSharedNativeComponents gate{unused,gate_numeric,{}};
  fc::PointScalarFactorSharedNativeComponents factor{c.common,c.resource_data,c.effects,unused,source.bindings,source.numeric};
  fc::PointScalarLossSharedNativeComponents loss_common{c.common,unused,source.bindings,source.numeric};
  fc::PointScalarExitSharedNativeComponents exit{c.common,unused,source.bindings,gate_numeric,source.primary};
  fc::CandidateRelationSharedNativeComponents relation{c.common,c.resource_data,c.effects,unused,source.bindings};
  fc::PointScalarLossSourceNativeComponents loss{loss_common,exit,relation};
  fc::PointScalarConnectedNativeComponents scalar{traces,gate,factor,{},loss,{}};
  fc::TargetFeedbackUpdateConnectedNativeComponents components{common,source.bounds,history,scalar,source.components.scalar_origins};
  source.bindings.missing_primary=!source.positive;
  connected_feedback_policy_fixture::enable_real_target_gate(source,unused,gate);
  if(observed)fc::fixture_update_baseline_native(c.parent,c.cpu,c.fp,c.flags,components,math,c.origins);
  else fc::update_target_feedback_413fd8f0_with_abi_baseline_ordinary(c.parent,c.cpu,c.fp,c.flags,components,math,c.origins);
 }
 void normal(U action){c.normal();check(c.m.peek(Case::entry+0x48)==action,"actual child returns retain the literal final Update action");
  if(stores.empty())return;
  auto field=[&](Field f){const auto bytes=c.fp.read_field({f,0},0,width({f,0}));U value=0;for(U n=0;n<bytes.size;++n)value|=U(bytes.bytes[n])<<(n*8);return value;};
  check(field(Field::X87ControlWord)==0x37F&&field(Field::X87TagWord)==0xFFFF&&(field(Field::X87StatusWord)&0x3800u)==0,"nested math returns are popped while the actual caller control word and empty tags survive");
  const auto& o=c.origins.result_stores[3];check(field(Field::X87Opcode)==0x15C&&field(Field::X87InstructionPointer)==o.virtual_instruction&&field(Field::X87InstructionSelector)==o.code_selector&&field(Field::X87DataPointer)==stores.back().token&&field(Field::X87DataSelector)==o.data_selector,"final x87 environment belongs to the current final parent narrowing cell");
 }
};
fc::CandidateNativeFpInstructionEffects Numeric::prepare_instruction(const Request& r,const View& before){
 requests.push_back(r);const U pc=r.origin.evidence_instruction;
 const auto parent_site=std::find(sites.begin(),sites.end(),pc);
 if(parent_site!=sites.end()){
  const U n=U(parent_site-sites.begin());const auto& o=j.c.origins.result_stores[n];
  check(r.opcode==Op::Fstp32&&r.origin.virtual_instruction==o.virtual_instruction&&r.origin.code_selector==o.code_selector&&r.origin.data_selector==o.data_selector&&r.origin.x87_opcode==0x15C&&r.origin.memory_token==j.c.cpu.reg(R::Esp).read()+offsets[n],"four Update narrowing sites retain exact FOP and independent origins/current ESP destinations");
  if(n>=2){const U caller=n==2?0x413FE5AAu:0x413FE672u;
   check(j.c.cpu.reg(R::Esp).read()==j.outgoing.at(caller)+16u,"Update owns ADD ESP10 after child plain RET before its direct narrowing");
   Store store;store.site=pc;store.token=*r.origin.memory_token;for(U k=0;k<4;++k)store.memory[k]=j.c.m.cells.at(store.token+k);
   for(auto key:keys())store.fp.fields[index(key)]=before.read_field(key,0,width(key));
   auto result=native.prepare_instruction(r,before);check(result.result.size==4,"parent FSTP prepares exactly four bytes");std::copy_n(result.result.bytes.begin(),4,store.result.begin());j.stores.push_back(store);
   if(j.fail_store==pc){j.c.m.failed_address=store.token;j.c.m.prefix=j.failure_prefix;}
   return result;
  }
 }else if(pc==0x415751DBu||pc==0x41575256u){const U n=pc==0x415751DBu?0u:1u;const auto& o=j.c.transform.origins.result_stores[n];
  check(r.origin.x87_opcode==0x15C&&r.origin.virtual_instruction==o.virtual_instruction&&r.origin.memory_token==j.c.cpu.reg(R::Esp).read()+(n?0x10u:0x14u),"Direction child keeps its own genuine narrowing origin and current frame");
 }else if(std::any_of(native_fmod_join_fixture::origin_sites.begin(),native_fmod_join_fixture::origin_sites.end(),[&](auto row){return row.evidence==pc;})){
  const auto o=j.origins.value(pc);check(r.origin.virtual_instruction==o.virtual_instruction&&r.origin.code_selector==o.code_selector&&r.origin.data_selector==o.data_selector&&r.origin.x87_opcode==o.x87_opcode,"child computational origins stay independent from Update and Direction mappings");
 }
 if(native_fmod_join_fixture::handles_x87(r.opcode))return native.prepare_instruction(r,before);
 return j.source.numeric.prepare_instruction(r,before);
}
void Effects::guard_check_from_target(const Entry& e,const View& before,U checker,U checked){
 const auto call=e.native().call;const U bp=e.reg(R::Ebp).read(),caller=word(e.stack_bytes(bp+4,4));
 check(call.instruction==0x420507B4&&call.return_eip==0x420507BA&&word(e.stack_bytes(call.entry_esp,4))==0x420507BA&&checker==0x41DA96E0,"actual math checker owns its native CALL and captured target");
 check(e.reg(R::Ecx).read()==checked&&(checked==0x420498D0||checked==0x420507F0),"finite actual formals select recovered remainder or signed-zero handler");
 check(caller==(j.callers.empty()?0x413FE5AAu:0x413FE672u),"both direct Update calls retain their actual physical return continuations");
 j.callers.push_back(caller);j.outgoing[caller]=bp+8;std::array<W,2> values{};
 for(U n=0;n<2;++n){const auto bytes=e.stack_bytes(bp+8+n*8,8);for(U k=0;k<8;++k)values[n]|=W(bytes[k])<<(k*8);}
 j.arguments.push_back(values);check(values[1]==0x4076800000000000ull,"both actual binary64 divisors remain modulus360");
 if(j.throw_check==j.callers.size()){j.c.store(e,Case::entry+0x1F0,0x76543210);throw Failure("actual Update nested checker failed");}
 Phase phase;for(U n=0;n<8;++n)phase.gp[n]=e.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4;phase.fs=0xFA000000u+U(call.phase.ordinal);
 FpPhase fp;for(auto key:keys())fp.fields[index(key)]=before.read_field(key,0,width(key));if(j.on_check)j.on_check(e,phase,fp);
 phase.stack=j.c.m.cells;j.c.input.phases.emplace(call.phase.ordinal,std::move(phase));j.c.fpin.phases.emplace(call.phase.ordinal,std::move(fp));
}
void cases(){
 for(bool observed:{false,true}){Joined j;j.run(observed);j.normal(1);check(j.callers==std::vector<U>{0x413FE5AA,0x413FE672}&&j.stores.size()==2,"both actual direct math calls return before Update publishes their results");
  check(j.numeric.native.last_host_restored,"each isolated instruction restores host FP state");
  check(j.arguments[0][0]==0&&j.arguments[1][0]==0xC066800000000000ull&&word(j.stores[0].result)==0&&word(j.stores[1].result)==bits(-180),"ordinary physical input doubles and genuine child ST0 returns match independent zero/negative literals");
 }
 {Joined j;j.c.m.put(Case::entry+0x74,bits(-90));j.c.m.put(Case::entry+0x78,bits(90));j.run();j.normal(2);}
 for(U residue=0;residue<16;++residue){Joined j(true,false,0x6000+residue);j.run();j.normal(1);}
 for(bool positive:{false,true}){Joined j(true,positive);j.run();j.normal(positive?2u:1u);check(j.c.scalar_count==0&&j.c.bounds_count==0,"required modern Update never enters completed child calculation callbacks");}
 {Joined j;j.c.m.put(Case::entry+0x74,bits(555));j.c.m.put(Case::entry+0x78,bits(895));j.run();j.normal(2);
  check(j.arguments[0][0]==std::bit_cast<W>(465.0)&&j.arguments[1][0]==std::bit_cast<W>(805.0)&&word(j.stores[0].result)==bits(105)&&word(j.stores[1].result)==bits(85),"two nonzero widened arguments reduce through real remainder instructions to literal105/85");
  check(std::count_if(j.numeric.requests.begin(),j.numeric.requests.end(),[](const Request& r){return r.opcode==Op::Fprem;})==2,"both nonzero child computations request actual FPREM semantics");
 }
 for(U ordinal:{1u,2u}){Joined j;j.throw_check=ordinal;rejected([&]{j.run();},"early or late actual math checker failure escapes Update");
  check(j.callers.size()==ordinal&&j.stores.size()==ordinal-1&&j.c.m.peek(Case::entry+0x1F0)==0x76543210,"native checker failure retains prior parent narrowing and its actual mutation");
  rejected([&]{(void)j.c.cpu.reg(R::Esp).read();},"failed child joint poisons Update CPU");
  rejected([&]{(void)j.c.fp.read_field({Field::X87StatusWord,0},0,2);},"failed child joint poisons Update FP");
  rejected([&]{(void)j.c.flags.read(1);},"failed child joint poisons Update conditions");
 }
 {Joined j;j.origins.missing=0x42048A01;rejected([&]{j.run();},"required first math mapping has no opaque whole-fmod fallback");check(j.callers.empty()&&j.stores.empty(),"missing first mapping retains the already reached helper prefix before math checker or result publication");}
 {Joined j;j.on_check=[&](const Entry&,Phase&,FpPhase&){if(j.callers.size()==2)j.origins.missing=0x4204885A;};rejected([&]{j.run();},"missing late computational mapping stops the actual second remainder");check(j.callers.size()==2&&j.stores.size()==1,"late missing mapping retains only the first completed child and parent result");}
 for(U site:{0x413FE5ADu,0x413FE675u})for(U prefix=0;prefix<4;++prefix){Joined j;j.fail_store=site;j.failure_prefix=prefix;
  rejected([&]{j.run();},"parent result publication failure follows genuine child plain RET");const auto& store=j.stores.back();
  check(store.site==site&&j.callers.size()==j.stores.size(),"failure occurs at its actual parent narrowing without a subsequent child");
  for(U n=0;n<4;++n)check(j.c.m.cells.at(store.token+n)==(n<prefix?store.result[n]:store.memory[n]),"parent memory retains exactly the produced little-endian byte prefix");
  for(auto key:keys())check(same(j.c.fp.read_field(key,0,width(key)),store.fp.fields[index(key)]),"failed parent publication leaves all25 prepared FP fields uncommitted");
  const U caller=site==0x413FE5ADu?0x413FE5AAu:0x413FE672u;check(j.c.cpu.reg(R::Esp).read()==j.outgoing.at(caller)+16u,"failed narrowing retains the already executed Update argument cleanup");
 }
 {Joined j;const U frame=j.c.frame;
  j.on_check=[&](const Entry& e,Phase& phase,FpPhase&){if(j.callers.size()!=1)return;constexpr U delta=0x1000;
   const U low=e.reg(R::Ebp).read()-0x320,high=j.c.q+12;const auto old=e.stack_bytes(low,high-low);const std::vector<std::uint8_t> copy(old.begin(),old.end());
   e.native().storage.write_bytes(low+delta,copy);phase.gp[U(R::Ebp)]=e.reg(R::Ebp).read()+delta;phase.gp[U(R::Esp)]=e.native().call.entry_esp+4+delta;j.outgoing[j.callers.back()]+=delta;
  };
  j.run();j.normal(1);check(j.stores[0].token==frame+0x1024u&&j.stores[1].token==frame+0x1020u,"returned checker current frame redirects both parent result destinations and later child arguments");
  check(j.c.m.peek(frame+0x24u)==0xA5A5A5A5u,"relocated current stack leaves the previous first result cell untouched");
 }

}
}
int main(){using namespace update_fmod_join;try{cases();std::cout<<"Update/fmod recovered source join: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Update/fmod join after "<<checks<<": "<<e.what()<<'\n';return 1;}}
