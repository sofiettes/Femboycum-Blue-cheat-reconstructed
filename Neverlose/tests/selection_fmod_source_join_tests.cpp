#pragma push_macro("main")
#undef main
#define main selection_boundary_fixture_main
#include "target_feedback_selection_native_tests.cpp"
#undef main
#pragma pop_macro("main")
#include "native_fmod_source_join_fixture.hpp"
#include "native_fmod_x87_fixture.hpp"

namespace selection_fmod_join {
using namespace selection_native_fixture;
struct Joined;
struct Numeric final:fc::CandidateNativeFpInstructionBackend {
 Joined& joined;NativeFmodX87Fixture native;std::vector<Request> requests;
 explicit Numeric(Joined& owner):joined(owner){}
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request&,const View&)override;
};
struct Algorithms final:fc::TargetFeedbackSelectionNativeEffects,
 fc::CandidateAngleNormalizationNativeEffects,fc::CandidateAngleDifferenceNativeEffects {
 Case& c;explicit Algorithms(Case& c):c(c){}
 void initial_virtual28_from_target(const Entry& e,const View& v,U t,U p)override{c.effects.initial_virtual28_from_target(e,v,t,p);}
 void engine_virtual48_from_target(const Entry& e,const View& v,U t,U p)override{c.effects.engine_virtual48_from_target(e,v,t,p);}
 void atan2_4202f7d0(const Entry& e,const View& v)override{c.effects.atan2_4202f7d0(e,v);}
 void fmod_42031040(const Entry&,const View&)override{throw Failure("completed selection or angle fmod callback forbidden");}
};
struct Effects final:fc::NativeFmodSharedNativeEffects {
 Joined& joined;explicit Effects(Joined& owner):joined(owner){}
 void guard_check_from_target(const Entry&,const View&,U,U)override;
 void report_42051423(const Entry&,const View&)override{throw Failure("unreached selection math reporter");}
};
constexpr std::array<U,6> selection_sites{0x4134927D,0x413492FE,0x4134936A,0x41349429,0x41349499,0x413494D7};
constexpr std::array<U,6> selection_offsets{0xC8,0xC0,0xC4,0xB4,0xBC,0xB8};
constexpr std::array<U,2> normalization_sites{0x415737A7,0x41573859};
constexpr std::array<U,6> difference_sites{0x41573CAF,0x41573D5D,0x41573E0C,0x41573E5F,0x41573E63,0x41573E72};
fc::CandidateNativeFpInstructionOrigin origin(U pc,U fop,U domain){
 fc::CandidateNativeFpInstructionOrigin out{};out.evidence_instruction=0xDEAD0000u;
 out.virtual_instruction=domain+(pc&0xFFFFu);out.code_selector=std::uint16_t{0x53};
 out.data_selector=std::uint16_t{0x4B};out.memory_token=0xBAD00000u;out.x87_opcode=std::uint16_t(fop);return out;
}
struct StoreSnapshot {U site{},token{};std::array<std::uint8_t,4> memory{},result{};FpPhase fp;};
bool same_bytes(const Bytes& a,const Bytes& b){return a.size==b.size&&std::equal(a.bytes.begin(),a.bytes.begin()+a.size,b.bytes.begin());}
struct Joined {
 Case c;Numeric numeric;Algorithms algorithms;Effects effects;native_fmod_join_fixture::Origins origins;
 fc::NativeFmodSharedNativeComponents math;fc::CandidateAngleNormalizationNativeComponents normalization;
 fc::CandidateAngleDifferenceNativeComponents difference;fc::TargetFeedbackSelectionNativeComponents selection;
 std::vector<U> callers,parent_stores;std::map<U,U> direct_outgoing;std::vector<std::array<W,2>> arguments;
 std::vector<StoreSnapshot> stores;std::vector<U> stores_at_check;std::optional<U> fail_store_site;U failure_prefix{};
 U throw_occurrence{};std::function<void(const Entry&,Phase&,FpPhase&)> action;
 explicit Joined(U top=0x6000):c(false,top),numeric(*this),algorithms(c),effects(*this),math{effects,numeric,origins},
  normalization{algorithms,numeric,{}},difference{algorithms,numeric,{}},
  selection{c.common,c.data,c.effects,c.effects,algorithms,c.effects,c.angle_components,normalization,difference,c.direction,c.operands,numeric}{
  native_fmod_join_fixture::seed(c.m);
  for(U n=0;n<selection_sites.size();++n)c.origins.result_stores[n]=origin(selection_sites[n],0x19E,0x76000000);
  for(U n=0;n<normalization_sites.size();++n)normalization.origins.result_stores[n]=origin(normalization_sites[n],0x15C,0x77000000);
  for(U n=0;n<difference_sites.size();++n)difference.origins.memory_instructions[n]=origin(difference_sites[n],n<3?0x15C:n==3?0x144:n==4?0x37C:0x36C,0x78000000);
  c.m.reads.clear();c.m.writes.clear();
 }
 void run(bool observed=false){
  if(!observed){fc::select_feedback_heading_41348a60_with_abi_baseline_ordinary(c.parent,c.cpu,c.fp,c.flags,selection,math,c.origins);return;}
  active_rows=&c.rows;active_observer=c.observer?&c.observer:nullptr;
  try{fc::fixture_selection_native(c.parent,c.cpu,c.fp,c.flags,selection,math,c.origins);}
  catch(...){active_rows=nullptr;active_observer=nullptr;throw;}
  active_rows=nullptr;active_observer=nullptr;
 }
 void normal(U expected){c.normal();check(c.cpu.reg(R::Eax).read()==expected,"real nested math source preserves literal selection policy result");check(!callers.empty()&&numeric.native.last_host_restored,"selection reaches real source math and restores isolated host FP state");}
};
bool mapped_equal(const fc::CandidateNativeFpInstructionOrigin& a,const fc::CandidateNativeFpInstructionOrigin& b){
 return a.virtual_instruction==b.virtual_instruction&&a.code_selector==b.code_selector&&a.data_selector==b.data_selector&&a.x87_opcode==b.x87_opcode;
}
fc::CandidateNativeFpInstructionEffects Numeric::prepare_instruction(const Request& request,const View& before){
 requests.push_back(request);const U site=request.origin.evidence_instruction;const auto s=std::find(selection_sites.begin(),selection_sites.end(),site);
 if(s!=selection_sites.end()){
  const U n=U(s-selection_sites.begin());joined.parent_stores.push_back(site);
  if(site==0x413492FEu||site==0x41349429u){const U caller=site==0x413492FEu?0x413492FBu:0x41349426u;
   check(joined.c.cpu.reg(R::Esp).read()==joined.direct_outgoing.at(caller)+16u,"selection performs its own ADD ESP10 after actual child plain RET and before parent narrowing");}
  check(request.opcode==Op::Fstp32&&mapped_equal(request.origin,joined.c.origins.result_stores[n])&&request.origin.memory_token==joined.c.cpu.reg(R::Esi).read()+selection_offsets[n],"six selection FSTP origins use their own mapping and current returned ESI destination");
 }else if(const auto p=std::find(normalization_sites.begin(),normalization_sites.end(),site);p!=normalization_sites.end()){
  const U n=U(p-normalization_sites.begin());check(mapped_equal(request.origin,joined.normalization.origins.result_stores[n]),"normalization retains separate parent mappings inside selection");
 }else if(const auto d=std::find(difference_sites.begin(),difference_sites.end(),site);d!=difference_sites.end()){
  const U n=U(d-difference_sites.begin());check(mapped_equal(request.origin,joined.difference.origins.memory_instructions[n]),"difference retains all six independent parent memory mappings inside selection");
 }else if(const auto child=std::find_if(native_fmod_join_fixture::origin_sites.begin(),native_fmod_join_fixture::origin_sites.end(),[&](auto row){return row.evidence==site;});child!=native_fmod_join_fixture::origin_sites.end()){
  check(mapped_equal(request.origin,joined.origins.value(site)),"child fmod uses only its own exact FOP and authored execution mapping");
 }
 if(native_fmod_join_fixture::handles_x87(request.opcode)){
  if(site==0x413492FEu||site==0x41349429u){StoreSnapshot store;store.site=site;store.token=*request.origin.memory_token;
   for(U n=0;n<4;++n)store.memory[n]=joined.c.m.cells.at(store.token+n);
   for(auto key:keys())store.fp.fields[index(key)]=before.read_field(key,0,width(key));
   auto effects=native.prepare_instruction(request,before);check(effects.result.size==4,"direct parent narrowing prepares exactly four result bytes");
   std::copy_n(effects.result.bytes.begin(),4,store.result.begin());joined.stores.push_back(store);
   if(joined.fail_store_site==site){joined.c.m.failed_address=store.token;joined.c.m.prefix=joined.failure_prefix;}
   return effects;
  }
  return native.prepare_instruction(request,before);
 }
 return joined.c.backend.prepare_instruction(request,before);
}
void Effects::guard_check_from_target(const Entry& entry,const View& before,U target,U checked){
 auto& j=joined;const auto call=entry.native().call;const U bp=entry.reg(R::Ebp).read();
 check(target==0x41DA96E0&&call.instruction==0x420507B4&&call.return_eip==0x420507BA&&word(entry.stack_bytes(call.entry_esp,4))==0x420507BA,"selection math enters only the actual captured checker boundary");
 check(entry.reg(R::Ecx).read()==checked&&(checked==0x420498D0||checked==0x420507F0),"real classification dispatch reaches finite remainder or signed-zero handler");
 const U caller=word(entry.stack_bytes(bp+4,4));j.callers.push_back(caller);
 if(caller==0x413492FBu||caller==0x41349426u)j.direct_outgoing[caller]=bp+8u;
 check(caller==0x413492FB||caller==0x41349426||caller==0x415737A7||caller==0x41573859||caller==0x41573CAF||caller==0x41573D5D||caller==0x41573E0C,"each nested math source retains its exact physical caller continuation");
 std::array<W,2> values{};for(U n=0;n<2;++n){const auto bytes=entry.stack_bytes(bp+8+n*8,8);for(U k=0;k<8;++k)values[n]|=W(bytes[k])<<(k*8);}
 j.stores_at_check.push_back(U(j.parent_stores.size()));j.arguments.push_back(values);check(values[1]==0x4076800000000000ull,"source consumes two real binary64 arguments including modulus360");
 if(j.throw_occurrence==j.callers.size()){j.c.store(entry,0x42500800,0x76543210);throw Failure("actual selection nested math checker failure");}
 Phase phase;for(U n=0;n<8;++n)phase.gp[n]=entry.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4;phase.fs=0xFA000000u+U(call.phase.ordinal);
 FpPhase fp;for(auto key:keys())fp.fields[index(key)]=before.read_field(key,0,width(key));
 if(j.action)j.action(entry,phase,fp);phase.stack=j.c.m.cells;j.c.input.phases.emplace(call.phase.ordinal,std::move(phase));j.c.fpin.phases.emplace(call.phase.ordinal,std::move(fp));
}
void cases(){
 for(bool observed:{false,true}){Joined j;j.run(observed);j.normal(1);
  check(std::find(j.callers.begin(),j.callers.end(),0x413492FBu)!=j.callers.end()&&std::find(j.callers.begin(),j.callers.end(),0x41349426u)!=j.callers.end(),"both direct selection fmod calls return to their actual continuations");
  for(U site:{0x415737A7u,0x41573859u,0x41573CAFu,0x41573D5Du,0x41573E0Cu})check(std::find(j.callers.begin(),j.callers.end(),site)!=j.callers.end(),"required math source propagates into every reached normalization/difference callsite");
 }
 {Joined j;j.c.m.put(j.c.s+8,bits(-90));j.c.m.put(j.c.s+12,bits(90));j.run();j.normal(2);}
 for(U residue=0;residue<16;++residue){Joined j(0x6000+residue);j.run();j.normal(1);}
 for(U occurrence=1;occurrence<=7;++occurrence){Joined j;j.throw_occurrence=occurrence;
  rejected([&]{j.run();},"actual early or late nested checker failure escapes selection without substitution");
  check(j.callers.size()==occurrence&&j.parent_stores.size()==j.stores_at_check.back()&&j.c.m.peek(0x42500800)==0x76543210,"failed checker preserves prior parent publications and its actual native mutation");
  rejected([&]{(void)j.c.cpu.reg(R::Esp).read();},"failed nested checker poisons shared selection CPU");
  rejected([&]{(void)j.c.fp.read_field({Field::X87StatusWord,0},0,2);},"failed nested checker poisons shared selection FP");
  rejected([&]{(void)j.c.flags.read(1);},"failed nested checker poisons shared selection conditions");
 }
 {Joined j;j.origins.missing=0x42048A01;rejected([&]{j.run();},"absent child execution mapping rejects without a whole-fmod fallback");
  check(j.callers.empty()&&j.stores.empty(),"missing first child origin precedes actual checker and direct parent result publications");}
 {Joined j;j.action=[&](const Entry&,Phase&,FpPhase&){if(j.callers.back()==0x41349426u)j.origins.missing=0x4204885A;};
  rejected([&]{j.run();},"late child missing origin stops before its actual remainder store");
  check(j.callers.back()==0x41349426u&&j.stores.size()==1&&j.stores.back().site==0x413492FEu,"late origin failure preserves first direct source return and parent narrowing");}
 for(U site:{0x413492FEu,0x41349429u})for(U prefix=0;prefix<4;++prefix){Joined j;j.fail_store_site=site;j.failure_prefix=prefix;
  rejected([&]{j.run();},"partial direct parent FSTP publication stops after genuine child return");
  const auto& store=j.stores.back();check(store.site==site&&j.parent_stores.back()==site,"failed narrowing reaches only its actual parent publication boundary");
  for(U n=0;n<4;++n)check(j.c.m.cells.at(store.token+n)==(n<prefix?store.result[n]:store.memory[n]),"direct parent result retains exactly the committed little-endian byte prefix");
  for(auto key:keys())check(same_bytes(j.c.fp.read_field(key,0,width(key)),store.fp.fields[index(key)]),"failed parent publication retains every pre-store FP field, tags and instruction environment");
  const U caller=site==0x413492FEu?0x413492FBu:0x41349426u;check(j.c.cpu.reg(R::Esp).read()==j.direct_outgoing.at(caller)+16u,"failed parent store retains the already completed caller argument cleanup");
 }
 {Joined j;const U original=j.c.frame;U redirected{};
  j.action=[&](const Entry& entry,Phase& phase,FpPhase&){if(j.callers.back()!=0x413492FBu)return;
   const auto image=entry.stack_bytes(original,0xF0);const std::vector<std::uint8_t> copy(image.begin(),image.end());redirected=original+0x1000;
   entry.native().storage.write_bytes(redirected,copy);phase.gp[U(R::Esi)]=redirected;
  };
  j.run();j.normal(1);check(j.stores.front().token==redirected+0xC0u&&j.stores.back().token==redirected+0xB4u,"actual checker returned ESI redirects both later selection result cells");
  check(j.c.m.peek(original+0xC0u)==0xA5A5A5A5u&&j.c.m.peek(redirected+0xC0u)==word(j.stores.front().result),"returned frame writes use the copied current local frame and preserve its previous cell");
 }
}
}
int main(){using namespace selection_fmod_join;try{cases();std::cout<<"Selection/fmod recovered source join: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Selection/fmod join after "<<checks<<": "<<e.what()<<'\n';return 1;}}
