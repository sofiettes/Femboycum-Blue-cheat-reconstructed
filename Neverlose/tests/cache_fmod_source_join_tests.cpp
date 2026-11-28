#include "reader_fmod_source_join_fixture.hpp"
#include "fc/candidate_feedback_cache_native.hpp"

namespace cache_fmod_join {
namespace rf=reader_fmod_join;
using namespace reader_native_fixture;
struct ForbiddenReader final:fc::CandidateFeedbackCachedReaderNativeEffects {
 void reader_413fe970(const Entry&,const View&)override{throw std::runtime_error("whole Reader callback forbidden on required cache route");}
};
struct Cached {
 rf::Joined j;ForbiddenReader forbidden;
 fc::CandidateFeedbackCacheNativeComponents common;
 fc::CandidateFeedbackCacheConnectedNativeComponents components;
 U top,stamp=0x13572468;bool compact;
 explicit Cached(bool small,U q=0x6000):j(q),common{j.f.data,j.effects,j.effects,j.effects,forbidden},components{common,j.compact,j.components,j.reader_origins},top(q),compact(small){
  j.configure_geometry(bits(10),bits(10),true);
  auto& e=j.f.e;e.memory[::Effects::entry+0xB0]=std::uint8_t(small?0x41:0x21);
  e.put(0x424F639C,::Effects::profile);e.memory[::Effects::profile+0x5EE]=0;e.memory[::Effects::profile+0x5EC]=1;e.memory[::Effects::profile+0x5ED]=1;
  e.memory[::Effects::profile+0x296D6]=0;e.memory[::Effects::profile+0x296D4]=0;e.memory[::Effects::profile+0x296D5]=0;e.put(0x4223FE60,0);
  e.put(0x424F4B18,stamp);e.put(::Effects::entry+0x54,stamp-1);e.put(::Effects::entry+0x4C,stamp-1);
  e.put(::Effects::entry+0x50,0x11223344);e.put(::Effects::entry+0x8C,0x55667788);e.put(::Effects::entry+0x58,0x99AABBCC);
 }
 fc::CandidateNativeCallBoundary issue(){
  auto& cpu=j.f.cpu;auto& e=j.f.e;
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));
  cpu.define_register(R::Esp,top);cpu.define_register(R::Ecx,::Effects::entry);cpu.define_exception_chain_head(Fixture::entry_fs);
  e.put(top,::Effects::object);e.put(top+4,e.target);e.put(top+8,e.worker);
  return cpu.begin_call(compact?0x414AB6B6u:0x414AB6CAu,5);
 }
 void run(){const auto call=issue();if(compact)fc::read_candidate_feedback_compact_cached_with_abi_baseline_ordinary(call,j.f.cpu,j.fp,j.f.flags,components,j.math);else fc::read_target_feedback_cached_with_abi_baseline_ordinary(call,j.f.cpu,j.fp,j.f.flags,components,j.math);}
 void normal(U expected=0){
  auto& cpu=j.f.cpu;auto& e=j.f.e;
  rf::check(cpu.reg(R::Esp).read()==top+(compact?8u:12u)&&cpu.reg(R::Eax).read()==expected,"actual cache RET8/RET12 returns raw selected EAX after source-owned math");
  rf::check(cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Edi).read()==0x33333333,"nested source returns consume the cache's actual saved GP cells");
  rf::check(cpu.exception_chain_head()==Fixture::entry_fs,"cache child frames retain actual saved FS0");
  rf::check(e.get(::Effects::entry+(compact?0x50u:0x8Cu))==expected&&e.get(::Effects::entry+(compact?0x54u:0x4Cu))==e.get(0x424F4B18),"cache publishes actual child EAX and a fresh current stamp");
  if(!compact&&expected==0)rf::check(e.get(::Effects::entry+0x58)==4,"active Reader geometry publishes literal reason4 through the cache's real output pointer");
  rf::check(e.mods.empty()&&e.collection_count==0,"cache math route never uses a completed fmod or collector result");
 }
};
inline bool reader_math(const Cached& c){return std::any_of(c.j.callers.begin(),c.j.callers.end(),[](U site){return std::find(rf::direct_sites.begin(),rf::direct_sites.end(),site)!=rf::direct_sites.end();});}
void cases(){
 for(bool compact:{true,false})for(U residue=0;residue<16;++residue){
  Cached c(compact,0x6000+residue);c.run();c.normal();
  rf::check(c.j.guards>=3&&std::count_if(c.j.numeric.requests.begin(),c.j.numeric.requests.end(),[](const rf::Request& r){return r.opcode==Op::Fprem;})>0,"cache miss reaches actual nested source remainder instructions");
  rf::check(std::count(c.j.callers.begin(),c.j.callers.end(),0x414C398Du)==1,"both cache miss routes reach the real initial collector fmod CALL");
  if(compact)rf::check(c.j.callers==std::vector<U>{0x414C398D,0x414C3A48,0x414C3B01},"compact cache forwards required math through compact and three empty-ring collector computations");
  else rf::check(reader_math(c),"larger cache forwards required math into the Reader's own active angle policy");
 }
 for(bool compact:{true,false}){
  Cached c(compact);const U value=compact?0x11223344u:0x55667788u;
  c.j.f.e.put(::Effects::entry+(compact?0x54u:0x4Cu),c.stamp);c.j.origins.missing=0x42048A01;
  c.run();c.normal(value);rf::check(c.j.guards==0&&c.j.origins.queries.empty()&&c.j.numeric.requests.empty(),"cache hit keeps the required but unreached math dependency lazy");
 }
 for(bool compact:{true,false}){
  Cached c(compact);c.j.fail_site=0x414C3B01;
  rf::rejected([&]{c.run();},"late collector checker failure escapes both cache source routes");
  rf::check(c.j.guards==3&&c.j.last_site==0x414C3B01&&c.j.f.e.get(0x42500800)==0x76543210,"failure retains the first two real remainders and exact late primitive mutation");
  rf::check(c.j.f.e.get(::Effects::entry+(compact?0x54u:0x4Cu))==c.stamp-1&&c.j.f.e.get(::Effects::entry+(compact?0x50u:0x8Cu))==(compact?0x11223344u:0x55667788u),"failed child cannot publish a fabricated cache result or current stamp");
  rf::rejected([&]{(void)c.j.f.cpu.reg(R::Esp).read();},"unresolved nested primitive poisons current CPU through the real cache caller");
  rf::rejected([&]{(void)c.j.fp.read_field({Field::Mxcsr,0},0,4);},"unresolved nested primitive poisons the same shared FP state");
 }
 {
  Cached c(false);c.j.fail_site=0x413FF4F7;
  rf::rejected([&]{c.run();},"late Reader-owned math failure escapes the actual larger-cache CALL");
  rf::check(c.j.last_site==0x413FF4F7&&c.j.guards==7&&reader_math(c),"late failure follows collector math and Reader's earlier preference/geometry computations");
  rf::check(c.j.f.e.get(::Effects::entry+0x4C)==c.stamp-1&&c.j.f.e.get(::Effects::entry+0x8C)==0x55667788,"failed Reader-owned remainder cannot publish final cache result or stamp");
  rf::check(c.j.f.e.get(0x42500800)==0x76543210,"actual late Reader primitive mutation remains observable without fabricated return");
 }
 // Authored CHECK returned-phase storage mutation probes post-child stamp freshness.
 for(bool compact:{true,false}){
  Cached c(compact);c.j.on_check=[&](const Entry&,Phase&,rf::FpPhase&){if(c.j.guards==1)c.j.f.e.put(0x424F4B18,0x76543210);};
  c.run();c.normal();rf::check(c.j.f.e.get(::Effects::entry+(compact?0x54u:0x4Cu))==0x76543210,"cache reads the live stamp after real nested numerical work");
 }
}
}
#ifndef FC_CACHE_FMOD_JOIN_NO_MAIN
int main(){try{cache_fmod_join::cases();std::cout<<"Cache/fmod source joins: "<<reader_fmod_join::checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Cache/fmod join after "<<reader_fmod_join::checks<<": "<<e.what()<<'\n';return 1;}}
#endif
