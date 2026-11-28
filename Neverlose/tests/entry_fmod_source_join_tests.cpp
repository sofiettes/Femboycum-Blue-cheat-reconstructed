#pragma push_macro("main")
#undef main
#define main unused_entry_fmod_lookup_suite
#include "lookup_fmod_source_join_tests.cpp"
#undef main
#pragma pop_macro("main")

namespace entry_fmod_join_fixture {
using namespace lookup_fmod_join_fixture;
void entry_cases(){
 for(U residue=0;residue<16;++residue){
  Required r(0x6000+residue);auto& state=r.c.base.matrix;
  fc::candidate_entry_test_with_abi_baseline_ordinary(r.c.base.parent,state.cpu,state.fp,state.flags,r.entry,r.fmod);
  r.c.normal();r.generated();
  check(state.m.peek(Joined::record+0xB4)==10&&state.m.peek(Joined::record+0xB8)==9,"source-generated lookup result precedes EntryTest generation publication");
  check(r.c.base.processes.size()==5&&r.c.base.copies.size()==5,"required fmod route retains all five recovered Matrix children and native copies");
  for(U bank=0;bank<5;++bank)for(U n=0;n<3;++n)check(state.m.peek(Joined::record+0x78C0+bank*0x1800+n*48+0x2C)==bits(float(10+n*10)-14),"real source-generated history reaches each literal corrected matrix bank");
 }
 for(U fault=0;fault<3;++fault){
  Required r;auto& state=r.c.base.matrix;
  if(fault==0)r.origins.missing=0x4204885A;
  if(fault==1)r.throw_checker=1;
  if(fault==2)state.m.missing=Joined::history+0x24;
  rejected([&]{fc::candidate_entry_test_with_abi_baseline_ordinary(r.c.base.parent,state.cpu,state.fp,state.flags,r.entry,r.fmod);},"reached late child or record-input failure escapes the required EntryTest source");
  check(r.checker_calls==1&&state.m.peek(Joined::context+0xEE4)==Case::actor&&state.m.peek(Joined::context+0xF40)==Joined::history+56,"EntryTest retains the nested actor and generated extent before late failure");
  check(r.c.base.processes.empty()&&r.c.base.copies.empty(),"late source failure cannot substitute a completed EntryTest or matrix result");
  if(fault==2){r.generated();check(state.m.peek(Joined::record+0xB4)==10,"missing returned record field follows completed remainder and generation publication");}
  else check(r.parent_stores.empty()&&state.m.peek(Joined::record+0xB4)==0x7FFFFFFF,"failed child precedes parent FSTP and EntryTest generation publication");
 }
}
}
int main(){using namespace entry_fmod_join_fixture;try{entry_cases();std::cout<<"EntryTest/fmod source join: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"EntryTest/fmod source join after "<<checks<<": "<<e.what()<<'\n';return 1;}}
