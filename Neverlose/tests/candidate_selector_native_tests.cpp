#include "candidate_preparation_native_fixture.hpp"
namespace {
void fast_history(PreparationFixture& f){f.history_entity=0;f.put(PreparationFixture::entry_record+0xB4u,0x7FFFFFFFu);}
U selected_offset(U index,U option,U flags,bool suppressed){
 if(option==1u&&(flags&0x40u))return suppressed?0x60C0u:0xD8C0u;
 if(!(flags&0x20u)||index>3u||index==0u)return suppressed?0xC0u:0x78C0u;
 if(index==1u)return suppressed?0x30C0u:0xA8C0u;
 if(index==3u&&(flags&0x80u))return suppressed?0x48C0u:0xC0C0u;
 return suppressed?0x18C0u:0x90C0u;
}
void complete_policy_and_partial_AH(){
 for(bool trace:{false,true})for(bool suppression:{false,true})for(U flags:{0u,0x20u,0x40u,0x80u,0x60u,0xA0u,0xE0u,0xFFu})for(U index:{0u,1u,2u,3u,4u,0xFFFFFFFFu})for(U option:{0u,1u}){
  PreparationFixture f;f.use_trace=trace;fast_history(f);f.selector_index=index;f.selector_option=option;f.put(PreparationFixture::entry_record+0xB0u,flags);f.put(0x42508430u,Case::engine);f.convar_result=suppression?0x100u:0u;f.run_selector();
  check(f.last_full_eax==PreparationFixture::entry_record+selected_offset(index,option,flags,suppression),"independent selector flags/option/AL address oracle");
  check(f.last_esp==PreparationFixture::V_CALLER&&f.last_fs==f.phases.rbegin()->second->fs,"selector owns RET8 and retains actual suppression-return FS0");
 }
 for(bool trace:{false,true})for(U option:{0x100u,0xFFFFFFFFu}){
  PreparationFixture f;f.use_trace=trace;fast_history(f);f.selector_option=option;f.put(PreparationFixture::entry_record+0xB0u,0x40);f.run_selector();check(f.last_full_eax==PreparationFixture::entry_record+0x78C0u,"selector option compares the complete DWORD with1");
 }
}
void live_tables_and_reached_failures(){
 for(bool trace:{false,true}){
  PreparationFixture moved;moved.use_trace=trace;fast_history(moved);moved.selector_index=1;moved.put(PreparationFixture::entry_record+0xB0u,0x20);moved.put(0x4207487Cu,0x413F8A64u);moved.run_selector();
  check(moved.last_full_eax==PreparationFixture::entry_record+0x30C0u,"actual loaded jump word can select any covered case start");
  check(std::find(moved.reads.begin(),moved.reads.end(),std::pair{0x4207487Cu,4u})!=moved.reads.end(),"jump reads one actual DWORD at current selector index");
  for(unsigned mode:{0u,1u,2u}){
   PreparationFixture f;f.use_trace=trace;fast_history(f);f.selector_index=1;f.put(PreparationFixture::entry_record+0xB0u,0x20);
   if(mode==0)f.exact_missing_read=std::pair{0x4207487Cu,4u};else if(mode==1)f.exact_short_read=std::pair{0x4207487Cu,4u};else f.put(0x4207487Cu,0xDEADBEEFu);
   f.on_failure=[&](Abi& abi){check(abi.reg(Reg::Esp).read()==PreparationFixture::V,"failed switch retains source SP after real suppression");check(f.get(PreparationFixture::V-4u)==0x413F89F8u,"switch failure occurs before cookie CALL");};
   if(mode==0)caught<Failure>([&]{f.run_selector();});else if(mode==1)caught<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run_selector();});else caught<fc::UnsupportedCandidatePreparationPath>([&]{f.run_selector();});
  }
 }
}
void pair_reads_and_saved_PUSH_demand(){
 for(bool trace:{false,true}){
  for(bool partial:{false,true})for(auto item:std::array<std::pair<Reg,U>,3>{{{Reg::Ebx,0u},{Reg::Edi,1u},{Reg::Esi,2u}}}){
   PreparationFixture f;f.use_trace=trace;fast_history(f);f.omit_initial=item.first;
   if(partial)f.alter=[&](Boundary&,Abi& abi){abi.reg(item.first).write_masked(0xFFu,0x55u);};
   f.on_failure=[&](Abi& abi){check(abi.reg(Reg::Esp).read()==PreparationFixture::V_CALLER-12u-item.second*4u,"missing full32 saved GP fails at exact selector PUSH");check(f.tls_sites.empty()&&f.actual_sites.empty(),"failed saved PUSH does not prefetch child/TLS/primitive inputs");};
   caught<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run_selector();});
  }
  PreparationFixture pair;pair.use_trace=trace;fast_history(pair);pair.put(PreparationFixture::V+8u,0x7FC12345u);pair.put(PreparationFixture::V+12u,0xABCDEF99u);pair.run_selector();
  check(pair.get(PreparationFixture::V+12u)==0xABCDEF00u,"selector clears only low option byte of its independent scratch pair");
  check(std::find(pair.reads.begin(),pair.reads.end(),std::pair{PreparationFixture::V+8u,8u})!=pair.reads.end(),"selector consumes actual full eight scratch bytes");
  for(bool short_input:{false,true}){
   PreparationFixture f;f.use_trace=trace;fast_history(f);if(short_input)f.exact_short_read=std::pair{PreparationFixture::V+8u,8u};else f.exact_missing_read=std::pair{PreparationFixture::V+8u,8u};
   f.on_failure=[&](Abi& abi){check(abi.reg(Reg::Esp).read()==PreparationFixture::V,"pair failure occurs after actual selector saves and SUB14");};
   if(short_input)caught<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run_selector();});else caught<Failure>([&]{f.run_selector();});
   check(f.getb(PreparationFixture::V+12u)==0&&f.get(PreparationFixture::V-4u)==0xC7C7C7C7u,"pair failure retains low-only clear before History CALL");
  }
 }
}
void live_cookie_and_RET_prefix(){
 for(bool trace:{false,true}){
  PreparationFixture f;f.use_trace=trace;fast_history(f);unsigned loads{};f.before_read=[&](U a,U n){if(a==0x42262700u&&n==4u&&++loads==2u)f.put(a,0xABCD1234u);};
  f.on_failure=[&](Abi& abi){check(abi.reg(Reg::Esp).read()==PreparationFixture::V-4u,"cookie failure retains actual issued child SP");};
  caught<fc::UnsupportedCandidateContextGeneratorPath>([&]{f.run_selector();});check(f.get(PreparationFixture::V-4u)==0x413F8A4Du,"late cookie global comparison follows actual return-word store");
  PreparationFixture ret;ret.use_trace=trace;fast_history(ret);ret.put(0x42508430u,Case::engine);ret.before_actual=[&](const Entry&e){if(e.native().call.instruction==0x41B8AD9Cu)ret.put(PreparationFixture::V+0x20u,0xDEADC0DEu);};
  ret.on_failure=[&](Abi& abi){check(abi.reg(Reg::Esp).read()==PreparationFixture::V+0x20u&&abi.reg(Reg::Eax).read()==PreparationFixture::entry_record+0x78C0u,"wrong RET retains selected EAX and all three completed POPs");check(abi.reg(Reg::Esi).read()==NativeCase::saved_si&&abi.reg(Reg::Ebx).read()==NativeCase::saved_bx,"actual saved words determine selector POP outputs");};
  caught<fc::UnsupportedCandidateNativeAbiPath>([&]{ret.run_selector();});
 }
}
void actual_returned_GP_and_both_changed_SP_joins(){
 for(bool trace:{false,true}){
  for(unsigned mode:{0u,1u,2u,3u}){
   PreparationFixture f;f.use_trace=trace;fast_history(f);f.put(0x42508430u,Case::engine);unsigned returns{};constexpr U object=0x1530000u;
   if(mode==0){f.map(object,0xF100);const auto bytes=f.snapshot(PreparationFixture::entry_record,0xF100u);f.write_bytes(object,bytes);}
   if(mode==1)f.put(PreparationFixture::entry_record+0xB0u,0x40);if(mode==2)f.put(PreparationFixture::entry_record+0xB0u,0x20);
   f.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x41B8AD9Cu&&++returns==2u){if(mode==0)phase.gp[1]=object;if(mode==1)phase.gp[0]=1;if(mode==2)phase.gp[2]=1;if(mode==3)phase.gp[3]=0xBAADF00Du;}};
   if(mode==3)f.on_exit=[&](Abi&abi){check(abi.reg(Reg::Ebp).read()==0xBAADF00Du,"selector passes actual returned BP through without a fabricated save/restore");};
   f.run_selector();const U expected=mode==0?object+0x78C0u:PreparationFixture::entry_record+(mode==1?0xD8C0u:mode==2?0xA8C0u:0x78C0u);
   check(f.last_full_eax==expected,"actual suppression-returned SI/BX/DI determine source selection");
  }
  for(bool change_history:{false,true}){
   PreparationFixture f;f.use_trace=trace;fast_history(f);f.put(0x42508430u,Case::engine);constexpr U next=PreparationFixture::V+0x100u;unsigned returns{};
   f.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction!=0x41B8AD9Cu)return;++returns;
    if((change_history&&returns==1u)||(!change_history&&returns==2u)){
     for(auto item:std::array<std::pair<U,U>,5>{{{next+0x10u,PreparationFixture::cookie^next},{next+0x14u,0x11110001u},{next+0x18u,0x22220002u},{next+0x1Cu,0x33330003u},{next+0x20u,0x4148C178u}}})f.phase_word(phase,item.first,item.second);
     if(change_history){const U bp=next-8u;phase.gp[3]=bp;for(auto item:std::array<std::pair<U,U>,5>{{{bp-12u,PreparationFixture::entry_record},{bp-8u,0u},{bp-4u,0u},{bp,NativeCase::saved_bp},{bp+4u,0x413F89F0u}}})f.phase_word(phase,item.first,item.second);}
     else{phase.gp[4]=next-4u;f.phase_word(phase,next-4u,0x413F89F8u);}
    }
   };
   f.on_exit=[&](Abi&abi){check(abi.reg(Reg::Esi).read()==0x11110001u&&abi.reg(Reg::Edi).read()==0x22220002u&&abi.reg(Reg::Ebx).read()==0x33330003u,"selector POPs read changed actual physical-SP save cells");};
   f.run_selector();check(f.last_esp==next+0x2Cu&&f.last_full_eax==PreparationFixture::entry_record+0x78C0u,"post-History SUB8 and post-suppression cookie/epilogue use actual SP independently");
  }
 }
}
}
int main(){try{
 check((_mm_getcsr()&0xFFC0u)==0x1F80u,"strict authored SSE2 controls");complete_policy_and_partial_AH();live_tables_and_reached_failures();pair_reads_and_saved_PUSH_demand();live_cookie_and_RET_prefix();actual_returned_GP_and_both_changed_SP_joins();
 write_preparation_coverage("selector-native-coverage.json");std::cout<<"candidate selector native: "<<checks<<" checks passed; rows "<<preparation_rows.size()<<" public "<<selector_public<<" trace "<<selector_trace<<"\n";return 0;
}catch(const std::exception&e){std::cerr<<"selector after "<<checks<<": "<<e.what()<<'\n';return 1;}catch(...){std::cerr<<"selector after "<<checks<<": authored failure\n";return 1;}}
