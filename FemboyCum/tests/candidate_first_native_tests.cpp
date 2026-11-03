#include "candidate_preparation_native_fixture.hpp"
namespace {
constexpr PrepMatrix identity_matrix{1,0,0,0,0,1,0,0,0,0,1,0};
void exact_bank_outputs(PreparationFixture& f,U records=1){
 check(f.bank_calls.size()==f.bank_matrices.size()&&f.bank_calls.size()==f.bank_reference_scale.size(),"numeric input observations cover each distinct authored bank descriptor");
 for(std::size_t bank=0;bank<f.bank_calls.size();++bank){
  const U descriptor=f.bank_calls[bank][0],data=f.get(descriptor);check(f.get(descriptor+4u)==data+records*80u&&f.get(descriptor+8u)>=data+records*80u,"real bank publishes exact active output extent");
  const auto ref=f.bank_reference_scale[bank];const std::array<float,3> origin{number(ref[0]),number(ref[1]),number(ref[2])};
  // Both authored records share shape bone-index0; record placement index is separate.
  for(U record=0;record<records;++record){PrepMatrix matrix;std::memcpy(matrix.data(),f.bank_matrices[bank].data(),48);
   const auto expected=preparation_bank_oracle(matrix,identity_matrix,{-1,-2,-3,1,2,3},origin,ref[3],bits(1),record);
   for(U word=0;word<20;++word)check(f.get(data+record*80u+word*4u)==expected[word],"independent scalar20DWORD primitive oracle through real first/History/State/bank graph");
  }
 }
}
void full_join_and_all_bank_flags(){
 for(bool trace:{false,true})for(auto item:std::array<std::pair<U,U>,7>{{{0u,1u},{0x20u,3u},{0x40u,2u},{0x80u,2u},{0xA0u,4u},{0x60u,4u},{0xE0u,5u}}}){
  PreparationFixture f;f.use_trace=trace;f.observe_bank_inputs=true;f.put(PreparationFixture::entry_record+0xB0u,item.first);f.run_first();
  check(f.bank_calls.size()==item.second,"actual first flags select exact distinct real bank descriptors");exact_bank_outputs(f);
  check(f.allocations.size()==item.second,"real growth/allocator runs for each initially empty output");
  check(f.last_esp==PreparationFixture::F_CALLER&&f.last_fs==NativeCase::entry_fs&&f.last_full_eax==NativeCase::entry_fs,"first owns plainRET and source saved-FS0 EAX restoration");
  check(f.get(PreparationFixture::entry_record+0xB4u)==0&&f.trig_calls.size()>=6u,"real History and State math execute before first banks");
  if(trace)check(U(std::count(f.trace.begin(),f.trace.end(),0x4148C1A0u))==item.second,"supplementary source CALL rows separately corroborate descriptor observations");
 }
}
void real_growth_copy_disposal_and_zero(){
 for(bool trace:{false,true}){
  PreparationFixture f;f.use_trace=trace;f.observe_bank_inputs=true;const auto record=f.snapshot(PreparationFixture::entries,64);f.write_bytes(PreparationFixture::entries+64u,record);f.put(PreparationFixture::entries+64u+0x34u,1);f.source_entries(2);
  for(U bank=0;bank<5;++bank){const U block=0x1600000u+bank*0x1000u;f.map(block,80,0xD6);const U out=PreparationFixture::candidate+0xF8u+bank*12u;f.put(out,block);f.put(out+4u,block+80);f.put(out+8u,block+80);}
  f.run_first();check(f.allocations.size()==5&&f.frees.size()==5,"actual growth disposes each replaced allocation");exact_bank_outputs(f,2);
  check(std::any_of(f.bank_primitives.begin(),f.bank_primitives.end(),[](auto x){return x[0]==0x413428D2u;}),"actual growth copy entry is reached without whole-bank substitution");
  PreparationFixture zero;zero.use_trace=trace;zero.source_entries(0);zero.run_first();check(zero.bank_calls.size()==5&&zero.allocations.empty(),"zero primitive domain still enters all selected real banks without allocating");
 }
}
void issued_alignment_and_full_saved_PUSHs(){
 for(bool trace:{false,true}){
  for(bool forged:{false,true}){
   PreparationFixture f;f.use_trace=trace;std::size_t writes{};f.alter=[&](Boundary&call,Abi&abi){writes=f.writes.size();if(forged)++call.instruction;else abi.reg(Reg::Esp)-=4u;};caught<std::runtime_error>([&]{f.run_first();});
   check(f.writes.size()==writes&&f.reads.empty()&&f.actual_sites.empty(),"wrong issued identity or physicalESP has no own source effect");
  }
  for(bool partial:{false,true})for(auto item:std::array<std::pair<Reg,U>,4>{{{Reg::Ebp,0u},{Reg::Ebx,1u},{Reg::Edi,2u},{Reg::Esi,3u}}}){
   PreparationFixture f;f.use_trace=trace;f.omit_initial=item.first;if(partial)f.alter=[&](Boundary&,Abi&abi){abi.reg(item.first).write_masked(0xFFu,0x55u);};
   f.on_failure=[&](Abi&abi){check(abi.reg(Reg::Esp).read()==PreparationFixture::F_CALLER-4u-item.second*4u,"missing complete saved GP fails at exact reached first PUSH");check(f.tls_sites.empty()&&f.actual_sites.empty()&&f.writes.size()==item.second+1u,"failed PUSH retains exactly earlier actual saves and CALL");};caught<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run_first();});
  }
  for(U low:{0u,1u,4u,12u,15u}){
   PreparationFixture f;f.use_trace=trace;f.put(PreparationFixture::candidate+0x4Cu,65);f.on_failure=[&](Abi&abi){check((f.body_now&15u)==0&&f.get(f.body_now+0xC8u)==f.bp_now&&f.get(f.body_now+0xCCu)==f.body_now,"actual prologue alignment and BP/SP control words precede index failure");check(abi.exception_chain_head()==f.body_now+0xD0u&&f.get(f.body_now+0xD4u)==0x414741D0u,"actual FS0 handler prefix survives rejected unsigned index");};caught<fc::UnsupportedCandidatePreparationPath>([&]{f.run_first(PreparationFixture::F_CALLER+low);});
  }
 }
}
void actual_Scale_auxiliary_and_epoch_failures(){
 for(bool trace:{false,true}){
  for(U raw:{0x80000000u,0x7FC12345u,0x7F812345u,0x3F800000u}){
   PreparationFixture f;f.use_trace=trace;f.put(Case::actor+0x194u,raw);f.failed_tls=0x4148BD9Au;caught<Failure>([&]{f.run_first();});
   check(f.get(PreparationFixture::F+0x8Cu)==fc::point_scale_fstp32_bits_ordinary(raw)&&f.get(PreparationFixture::F+0x88u)==fc::point_scale_fstp32_bits_ordinary(raw),"actual Scale auxiliary bits reach first FSTP and MOVSS before its own TLS failure");
  }
  for(U epoch:{0u,1u}){
   PreparationFixture f;f.use_trace=trace;f.put(epoch?0x424F46DCu:0x424B03A8u,1);caught<fc::UnsupportedCandidatePreparationPath>([&]{f.run_first();});
   check(f.bank_calls.empty()&&f.get(PreparationFixture::F+0x88u)==bits(1),"each live first epoch branch fails after real Scale prefix");
  }
 }
}
void full_diagnostics_and_actual_formatter_phase(){
 for(bool trace:{false,true}){
  PreparationFixture f;f.use_trace=trace;f.put(0x424F4AE8u,0);f.run_first();check(std::find(f.actual_sites.begin(),f.actual_sites.end(),0x4148C0D0u)!=f.actual_sites.end(),"full native four-string decode reaches actual formatter");
  check(f.bank_calls.size()==5&&f.format_calls.front()==std::array<U,4>{PreparationFixture::F+0x50u,PreparationFixture::F+0x30u,PreparationFixture::F+0x60u,PreparationFixture::F+0x90u},"formatter's four actual source argument words precede complete joined graph");
  check(std::count(f.reads.begin(),f.reads.end(),std::pair{PreparationFixture::F,16u})==4&&std::count(f.reads.begin(),f.reads.end(),std::pair{PreparationFixture::F+16u,16u})==2,"six actual copied/spilled/reloaded aligned stack operands are consumed");
  for(unsigned failure:{0u,1u,2u}){
   PreparationFixture absent;absent.use_trace=trace;absent.put(0x424F4AE8u,0);
   if(failure==0)absent.exact_missing_read=std::pair{PreparationFixture::F,16u};else if(failure==1)absent.exact_short_read=std::pair{PreparationFixture::F,16u};else absent.throw_site=0x4148C0D0u;
   if(failure==2)absent.on_failure=[&](Abi&abi){caught<fc::UnsupportedCandidateNativeAbiPath>([&]{(void)abi.reg(Reg::Esp).read();});};
   if(failure==1)caught<fc::UnsupportedCandidateNativeAbiPath>([&]{absent.run_first();});else caught<Failure>([&]{absent.run_first();});
   check(absent.bank_calls.empty(),"reached diagnostic/formatter failure retains prefix before History/banks");if(failure==2)check(absent.get(PreparationFixture::F-20u)==0x4148C0D5u,"actual formatter CALL follows four PUSHs and survives throw");
  }
 }
}
void independent_first_pair_and_raw_required_bytes(){
 for(bool trace:{false,true})for(bool short_input:{false,true}){
  PreparationFixture f;f.use_trace=trace;f.put(PreparationFixture::F+0xC0u,0x7FC12345u);f.put(PreparationFixture::F+0xC4u,0xAABBCC99u);
  if(short_input)f.exact_short_read=std::pair{PreparationFixture::F+0xC0u,8u};else f.exact_missing_read=std::pair{PreparationFixture::F+0xC0u,8u};
  f.on_failure=[&](Abi&abi){check(abi.reg(Reg::Esp).read()==PreparationFixture::F-8u,"own full pair failure follows actual SUB8");};
  if(short_input)caught<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run_first();});else caught<Failure>([&]{f.run_first();});
  check(f.get(PreparationFixture::F+0xC0u)==0x7FC12345u&&f.get(PreparationFixture::F+0xC4u)==0xAABBCC00u&&f.bank_calls.empty(),"only first low C4 byte is cleared before required full pair acquisition");
 }
}
void formatter_current_SI_BX_and_actual_frame(){
 for(bool trace:{false,true}){
  PreparationFixture f;f.use_trace=trace;f.put(0x424F4AE8u,0);f.put(PreparationFixture::cache+72u,PreparationFixture::entries);f.put(PreparationFixture::cache+76u,PreparationFixture::entries+64u);f.put(PreparationFixture::cache+80u,PreparationFixture::entries+64u);
  constexpr U next=PreparationFixture::F+0x800u;
  f.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x4148C0D0u){const auto bytes=f.snapshot(PreparationFixture::F,0xE0u);f.NativeCase::write_bytes(next,bytes);std::memcpy(phase.stack.data()+next-NativeCase::stack_begin,bytes.data(),bytes.size());phase.gp[1]=next;phase.gp[0]=1;}};
  f.run_first();check(f.get(next+0x84u)==PreparationFixture::cache+72u&&f.get(PreparationFixture::F+0x84u)!=PreparationFixture::cache+72u,"actual formatter-returned SI/BX determine cache offset and stack store");
  check(f.bank_calls.size()==5&&f.last_full_eax==NativeCase::entry_fs,"redirected actual frame supports all subsequent real children and source epilogue");
 }
}
void real_bank_saves_drive_loop_and_BX(){
 for(bool trace:{false,true}){
  PreparationFixture stop;stop.use_trace=trace;bool changed{};stop.before_bank_primitive=[&](const Entry&){if(!changed){changed=true;stop.put(stop.bank_entry_stack.back()-12u,4);}};stop.run_first();
  check(stop.bank_calls.size()==1&&stop.allocations.size()==1,"actual bank saved-DI alias makes source INC reach5 after first iteration");
  PreparationFixture bx;bx.use_trace=trace;unsigned bank{};bx.before_bank_primitive=[&](const Entry&){const U now=U(bx.bank_calls.size());if(now!=bank){bank=now;if(now==1)bx.put(bx.bank_entry_stack.back()-8u,PreparationFixture::candidate+0x11Cu);if(now==2)bx.put(bx.bank_entry_stack.back()-12u,4);}};bx.run_first();
  check(bx.bank_calls.size()==2&&bx.bank_calls[1][0]==PreparationFixture::candidate+0x128u,"actual returned BX plus source ADDC chooses next destination without reset");
 }
}
void actual_BP_SP_FS0_and_RET_failures(){
 for(bool trace:{false,true}){
  PreparationFixture f;f.use_trace=trace;f.put(0x424F4AE8u,0);constexpr U bp=PreparationFixture::F+0x600u,sp=PreparationFixture::F+0x400u;
  f.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x4148C0D0u){phase.gp[3]=bp;phase.gp[4]=sp;for(auto item:std::array<std::pair<U,U>,5>{{{bp-12u,0x11110001u},{bp-8u,0x22220002u},{bp-4u,0x33330003u},{bp,0x44440004u},{bp+4u,0x414A5D09u}}})f.phase_word(phase,item.first,item.second);}};
  f.on_exit=[&](Abi&abi){check(abi.reg(Reg::Esi).read()==0x11110001u&&abi.reg(Reg::Edi).read()==0x22220002u&&abi.reg(Reg::Ebx).read()==0x33330003u&&abi.reg(Reg::Ebp).read()==0x44440004u,"first's four actual POPs use redirected current BP cells");};f.run_first();check(f.last_esp==bp+8u&&f.last_full_eax==NativeCase::entry_fs,"actual SP drives nested calls while current BP drives plainRET");
  PreparationFixture ret;ret.use_trace=trace;ret.put(0x424F4AE8u,0);ret.first_format_hook=[&](const Entry&){ret.put(PreparationFixture::F_CALLER-4u,0xDEADC0DEu);};
  ret.on_failure=[&](Abi&abi){check(abi.reg(Reg::Esp).read()==PreparationFixture::F_CALLER-4u&&abi.reg(Reg::Eax).read()==NativeCase::entry_fs&&abi.exception_chain_head()==NativeCase::entry_fs,"wrong first RET fails after savedFS0 EAX/FS0 and four POPs");};caught<fc::UnsupportedCandidateNativeAbiPath>([&]{ret.run_first();});
 }
}
void real_EntryTest_client_join_before_first_banks(){
 for(bool trace:{false,true}){
  PreparationFixture f;f.use_trace=trace;f.entity_result=Case::actor;f.putb(PreparationFixture::history,1);
  f.put(PreparationFixture::entry_record+0x38u,bits(3));f.put(0x424B34D4u,3);f.put(0x424B34D8u,2);
  f.put(Case::model+0x11Cu,1);f.put(Case::model+0x120u,0x200);f.put(Case::model+0x20Cu,0x40);f.put(Case::model+0x240u,0);f.put(Case::model+0x25Cu,1);f.put(Case::model+0x278u,2);
  for(U bank=0;bank<5;++bank)for(U i=0;i<3;++i){const U p=PreparationFixture::entry_record+0xC0u+bank*0x1800u+i*48u;f.put(p+0xCu,bits(float(i)));f.put(p+0x1Cu,bits(i==1?1.0f:0.0f));f.put(p+0x2Cu,0);}
  for(U off:{0x78C0u,0x90C0u,0xA8C0u,0xC0C0u,0xD8C0u}){const U p=PreparationFixture::entry_record+off+144u;f.put(p,bits(1));f.put(p+0x14u,bits(1));f.put(p+0x28u,bits(1));f.put(p+0x2Cu,bits(40));}
  f.missing_gp=std::pair{0x4157416Cu,Reg::Eax};f.run_first();
  check(f.bank_calls.size()==5&&f.allocations.size()==5,"complete first real banks follow the actual EntryTest-true child graph");
  check(std::count_if(f.frame_calls.begin(),f.frame_calls.end(),[](auto x){return x[0]==0x107E7560u;})>=5&&std::count_if(f.frame_calls.begin(),f.frame_calls.end(),[](auto x){return x[0]==0x107E73A0u;})>=5,"all five real adjustment and basis paths are composed below first");
  check(std::none_of(f.gp_reads.begin(),f.gp_reads.end(),[](auto x){return x.first==0x4157416Cu&&x.second==Reg::Eax;}),"real children do not demand irrelevant final CRT EAX");
  check(f.last_esp==PreparationFixture::F_CALLER&&f.last_full_eax==NativeCase::entry_fs,"full first cleanup owns residual EAX and plainRET after real client graph");
 }
}
void remaining_bounds_directional_prefix_and_context_lifetime(){
 for(bool trace:{false,true}){
  PreparationFixture upper;upper.use_trace=trace;upper.put(PreparationFixture::candidate+0x4Cu,64);const U cache=PreparationFixture::cache+64u*72u;upper.put(cache,PreparationFixture::entries);upper.put(cache+4u,PreparationFixture::entries+64u);upper.put(cache+8u,PreparationFixture::entries+64u);upper.run_first();
  check(upper.get(PreparationFixture::F+0x84u)==cache&&upper.bank_calls.size()==5,"unsigned initial index64 reaches its actual72-byte cache slot");
  PreparationFixture bad;bad.use_trace=trace;bad.put(PreparationFixture::candidate+0x4Cu,0xFFFFFFFFu);caught<fc::UnsupportedCandidatePreparationPath>([&]{bad.run_first();});check(bad.tls_sites.empty()&&bad.bank_calls.empty(),"unsigned FFFFFFFF rejects before Scale and TLS");
  PreparationFixture write;write.use_trace=trace;write.failed_write=PreparationFixture::F+0xC8u;write.on_failure=[&](Abi&abi){check(abi.reg(Reg::Esp).read()==PreparationFixture::F&&write.get(PreparationFixture::F+0xC8u)==0xC7C7C7C7u,"failed first control write retains source alignment without guessed field bytes");};caught<Failure>([&]{write.run_first();});check(write.actual_sites.empty()&&write.tls_sites.empty(),"write-only control prefix failure precedes all runtime inputs");
  PreparationFixture partial;partial.use_trace=trace;partial.put(PreparationFixture::F+0xC0u,0x7FC12345u);partial.put(PreparationFixture::F+0xC4u,0xAABBCC99u);
  partial.after_write=[&](U a,std::span<const std::uint8_t>b){if(a==PreparationFixture::F+0xC4u&&b.size()==1u)partial.failed_write=PreparationFixture::F-8u;};
  partial.on_failure=[&](Abi&abi){check(abi.reg(Reg::Esp).read()==PreparationFixture::F-8u&&partial.get(PreparationFixture::F-4u)==0x4148BD61u,"outgoing pair write failure retains SUB8 and prior actual Scale return word");};caught<Failure>([&]{partial.run_first();});check(partial.get(PreparationFixture::F+0xC4u)==0xAABBCC00u&&partial.bank_calls.empty(),"failed directional outgoing write retains only completed low option store");
  PreparationFixture bytes;bytes.use_trace=trace;bytes.put(PreparationFixture::F+0xC0u,0x7FC12345u);bytes.put(PreparationFixture::F+0xC4u,0xAABBCC99u);bytes.after_write=[&](U a,std::span<const std::uint8_t>b){if(a==PreparationFixture::F+0xC4u&&b.size()==1u)bytes.partial_write=std::pair{PreparationFixture::F-8u,3u};};
  caught<Failure>([&]{bytes.run_first();});const auto prefix=bytes.bind_bytes(PreparationFixture::F-8u,3);check(prefix[0]==0x45u&&prefix[1]==0x23u&&prefix[2]==0xC1u&&bytes.get(PreparationFixture::F-4u)==0x4148BD61u,"actual three-byte outgoing write prefix survives before fourth byte and History CALL");
  for(bool short_return:{false,true}){
   PreparationFixture end;end.use_trace=trace;if(short_return)end.short_stack=PreparationFixture::F_CALLER-4u;else end.missing_stack=PreparationFixture::F_CALLER-4u;
   end.on_failure=[&](Abi&abi){check(abi.reg(Reg::Esp).read()==PreparationFixture::F_CALLER-4u&&abi.reg(Reg::Eax).read()==NativeCase::entry_fs&&abi.reg(Reg::Ebp).read()==NativeCase::saved_bp,"missing or short actual RET data fails after all four POPs and saved-FS0 EAX restoration");};caught<fc::UnsupportedCandidateNativeAbiPath>([&]{end.run_first();});
  }
  PreparationFixture outside;outside.use_trace=trace;outside.put(0x424F4AE8u,0);constexpr U heap=0x1540000u;outside.map(heap,0xE0);
  outside.after_phase=[&](NativeCase::Snapshot&phase){if(phase.call.instruction==0x4148C0D0u){const auto b=outside.snapshot(PreparationFixture::F,0xE0u);outside.NativeCase::write_bytes(heap,b);phase.gp[1]=heap;}};
  caught<fc::UnsupportedCandidateNativeAbiPath>([&]{outside.run_first();});check(outside.get(heap+0x84u)==0xC7C7C7C7u&&outside.bank_calls.empty(),"actual returned SI mapped outside CPU envelope fails stack-role store before backing mutation");
  PreparationFixture life;life.use_trace=trace;life.put(0x424F4AE8u,0);std::unique_ptr<Entry> held;
  life.first_format_hook=[&](const Entry&e){held=std::make_unique<Entry>(e.native().call,*life.active);const U incoming=e.reg(Reg::Eax).read();life.active->define_register(Reg::Eax,0xAABBCCDDu);check(e.reg(Reg::Eax).read()==incoming&&held->reg(Reg::Eax).read()==incoming,"actual formatter incoming metadata is immutable while returned GP changes");};
  life.run_first();const auto before=life.reads.size();caught<fc::UnsupportedCandidateNativeAbiPath>([&]{(void)held->native();});caught<fc::UnsupportedCandidateNativeAbiPath>([&]{(void)held->stack_bytes(0,0);});check(life.reads.size()==before,"owner-expired primitive token rejects even zero-byte access before backing read");
 }
}
void real_bank_save_words_feed_the_next_selector_pair(){
 for(bool trace:{false,true}){
  PreparationFixture f;f.use_trace=trace;f.put(PreparationFixture::F-0x24u,0x7FC12345u);f.put(PreparationFixture::F-0x20u,0xABCDEF99u);std::vector<std::array<U,2>> pairs;
  f.before_read=[&](U a,U n){if(a==PreparationFixture::F-0x24u&&n==8u){const std::array<U,2> p{f.get(a),f.get(a+4u)};if(pairs.empty()||pairs.back()!=p)pairs.push_back(p);}};f.run_first();
  check(pairs.size()>=2u&&pairs.front()==std::array<U,2>{0x7FC12345u,0xABCDEF00u},"first selector consumes independent actual prior-stack pair with low-only clear");
  check(pairs[1]==std::array<U,2>{PreparationFixture::F,0},"real Bank saved SI/DI words supply next selector pair, without seed callback");
 }
}
}
int main(){try{
 check((_mm_getcsr()&0xFFC0u)==0x1F80u,"strict authored SSE2 controls");full_join_and_all_bank_flags();real_growth_copy_disposal_and_zero();issued_alignment_and_full_saved_PUSHs();actual_Scale_auxiliary_and_epoch_failures();full_diagnostics_and_actual_formatter_phase();independent_first_pair_and_raw_required_bytes();formatter_current_SI_BX_and_actual_frame();real_bank_saves_drive_loop_and_BX();actual_BP_SP_FS0_and_RET_failures();real_EntryTest_client_join_before_first_banks();remaining_bounds_directional_prefix_and_context_lifetime();real_bank_save_words_feed_the_next_selector_pair();
 write_preparation_coverage("first-native-coverage.json");std::cout<<"candidate first native: "<<checks<<" checks passed; rows "<<preparation_rows.size()<<" public "<<first_public<<" trace "<<first_trace<<"\n";return 0;
}catch(const std::exception&e){std::cerr<<"first after "<<checks<<": "<<e.what()<<'\n';return 1;}catch(...){std::cerr<<"first after "<<checks<<": authored failure\n";return 1;}}
