#include "candidate_history_native_fixture.hpp"
#include <fstream>
namespace fc::history_native_tests {
void traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateEntryCollectionEffects&,
 CandidateHistoryEntryNativeComponents&,WrapperInstructionOperands&,std::vector<std::uint32_t>&);
}
namespace {
std::set<U> history_rows;
unsigned public_history{},traced_history{};
struct HistoryFixture final:HistoryDependencies,fc::CandidateEntryStateConstructorNativeEffects {
 static constexpr U H=0x900A000u,CALLER=H+0x130u;
 fc::CandidateHistoryEntryNativeComponents graph{components,generator,*this,*this,*this,*this,time};
 U history_entity=Case::actor,last_full_eax{},value_arg=bits(3),option_arg=1,entry_token=entry_record,own_value=bits(2),own_option=0xAABBCC44u,own_BC=0xDDEEFF44u;
 std::vector<std::array<U,2>> copied_pairs;
 std::uint8_t constructor_AL=1;
 bool use_trace{};U current_body=H,current_bp=H+0x120u;
 std::function<void(Boundary&,Abi&)> alter;
 std::function<void(U,U)> on_history_entity;
 std::optional<std::pair<U,U>> partial_after_index;
 HistoryFixture(){
  entity_result=0;generator_entity_result=0;body_actual=H;bp_actual=current_bp;
  operands[0x413F3DDEu]=entity;
  put(entry_record+0xB4u,0xFFFFFFFFu);put(H+0xF0u,bits(2));put(H+0xF4u,0xAABBCC44u);put(H+0xBCu,0xDDEEFF44u);
 }
 U entity_list_virtual0c_from_target_with_abi(const Entry& entry,U table_value,U target)override{
  if(entry.native().call.instruction==0x414001B9u){
   const U bp=entry.reg(Reg::Ebp).read();const auto bytes=entry.stack_bytes(bp+8u,8);std::array<U,2> pair;std::memcpy(pair.data(),bytes.data(),8);copied_pairs.push_back(pair);
  }
  if(entry.native().call.instruction!=0x413F3E0Fu)return HistoryDependencies::entity_list_virtual0c_from_target_with_abi(entry,table_value,target);
  actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});if(on_history_entity)on_history_entity(table_value,target);finish(entry,4,history_entity);return history_entity;
 }
 std::uint8_t engine_virtual174_al_from_target(const Entry& entry,U table_value,U target)override{
  actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});finish(entry,0);return constructor_AL;
 }
 void write_bytes(U a,std::span<const std::uint8_t> bytes)override{
  if(partial_after_index&&a==partial_after_index->first&&std::find(actual_sites.begin(),actual_sites.end(),0x413F3E64u)!=actual_sites.end()){
   writes.emplace_back(a,std::vector<std::uint8_t>(bytes.begin(),bytes.end()));NativeCase::write_bytes(a,bytes.first(partial_after_index->second));throw Failure{};
  }
  HistoryDependencies::write_bytes(a,bytes);
 }
 void phase_word(Snapshot& phase,U a,U word){put(a,word);std::memcpy(phase.stack.data()+a-stack_begin,&word,4);}
 void run(U initial_sp=CALLER){
  current_body=((initial_sp-0x1Cu)&~15u)-0x110u;current_bp=initial_sp-0x10u;body_actual=current_body;bp_actual=current_bp;
  put(current_body+0xF0u,own_value);put(current_body+0xF4u,own_option);put(current_body+0xBCu,own_BC);
  Abi abi(*this,{stack_begin,std::uint64_t(stack_begin)+stack_size,"complete authored History/real-child CPU stack"},*this,0x48495354u);active=&abi;
  abi.define_register(Reg::Ebx,saved_bx);abi.define_register(Reg::Esi,saved_si);abi.define_register(Reg::Edi,saved_di);
  abi.define_register(Reg::Ebp,saved_bp);abi.define_register(Reg::Ecx,entry_token);abi.define_register(Reg::Esp,initial_sp);
  abi.reg(Reg::Esp)-=8u;const std::array<U,2> args{value_arg,option_arg};abi.write_stack_bytes(abi.reg(Reg::Esp).read(),std::bit_cast<std::array<std::uint8_t,8>>(args));
  auto call=abi.begin_call(0x414A5CFDu,5);if(alter)alter(call,abi);
  try{
   if(use_trace){++traced_history;fc::history_native_tests::traced(call,abi,*this,graph,*this,trace);}
   else{++public_history;fc::prepare_candidate_history_entry_with_abi_baseline_ordinary(call,abi,*this,graph,*this);}
   last_full_eax=abi.reg(Reg::Eax).read();last_esp=abi.reg(Reg::Esp).read();last_fs=abi.exception_chain_head();
   if(on_exit)on_exit(abi);
  }catch(...){history_rows.insert(trace.begin(),trace.end());if(on_failure)on_failure(abi);active=nullptr;throw;}
  history_rows.insert(trace.begin(),trace.end());active=nullptr;
 }
 bool reached(U va)const{return std::find(trace.begin(),trace.end(),va)!=trace.end();}
};
void full_real_source_and_trace_equivalence(){
 HistoryFixture f;f.capture_state_bytes=true;f.run();
 check(f.copies.size()==5&&f.supplied_states.size()==5,"History invokes all five actual copy/State routes");
 check(f.trig_calls.size()==30,"History joins all five real native State angle bodies");
 check(f.get(HistoryFixture::entry_record+0xB4u)==0,"History source final publication");
 check(f.last_esp==HistoryFixture::CALLER&&f.last_fs==NativeCase::entry_fs,"History actual RET8 and FS0 restoration");
 check(f.last_full_eax==NativeCase::entry_fs,"History residual EAX is saved FS0, not bool");
 check(f.get(HistoryFixture::H+0xF4u)==0xAABBCC00u,"History clears only F4 low byte");
 check(f.get(HistoryFixture::H+0xBCu)==0xDDEEFF01u,"History sets only BC low byte");
 U timebits;std::memcpy(&timebits,f.supplied_states.front().data()+4,4);check(timebits==f.value_arg,"History parent argument is independent from own F0 input");
 HistoryFixture t;t.use_trace=true;t.capture_state_bytes=true;t.run();
 check(t.snapshot(HistoryFixture::entry_record,0xF100u)==f.snapshot(HistoryFixture::entry_record,0xF100u),"supplementary trace matches actual public History data");
 check(t.reached(0x413F3B41u)&&t.reached(0x413F3ED8u)&&t.reached(0x413F447Bu),"source trace reaches both full pairs and final actual State route");
}
void fast_returns_and_real_EntryTest_result(){
 for(bool trace:{false,true}){
  HistoryFixture sentinel;sentinel.use_trace=trace;sentinel.put(HistoryFixture::entry_record+0xB4u,0x7FFFFFFFu);sentinel.run();
  check(sentinel.actual_sites.empty()&&sentinel.copied_pairs.empty(),"sentinel returns before EntryTest or argument pair");
  check(sentinel.last_full_eax==NativeCase::entry_fs&&sentinel.last_esp==HistoryFixture::CALLER,"fast return retains source EAX and RET8");
  HistoryFixture suppressed;suppressed.use_trace=trace;suppressed.put(0x42508430u,Case::engine);suppressed.convar_result=1;suppressed.run();
  check(suppressed.actual_sites.size()==1&&suppressed.actual_sites[0]==0x41B8AD9Cu&&suppressed.copied_pairs.empty(),"actual suppression virtual34 drives early return");
  HistoryFixture real_true;real_true.use_trace=trace;real_true.entity_result=Case::actor;real_true.run();
  check(real_true.copies.size()==5&&real_true.trig_calls.size()==30,"real EntryTest true path executes five child State banks");
  check(std::none_of(real_true.captured_targets.begin(),real_true.captured_targets.end(),[](auto x){return x[0]==0x413F3E0Fu;}),"real EntryTest AL true exits before History own entity call");
  check(real_true.last_full_eax==NativeCase::entry_fs,"true child result does not replace residual History EAX");
  HistoryFixture client;client.use_trace=trace;client.entity_result=Case::actor;client.putb(HistoryFixture::history,1);
  client.put(HistoryFixture::entry_record+0x38u,bits(3));client.put(0x424B34D4u,3);client.put(0x424B34D8u,2);
  client.put(Case::model+0x11Cu,1);client.put(Case::model+0x120u,0x200);client.put(Case::model+0x20Cu,0x40);
  client.put(Case::model+0x240u,0);client.put(Case::model+0x25Cu,1);client.put(Case::model+0x278u,2);
  for(U bank=0;bank<5;++bank)for(U i=0;i<3;++i){const U p=HistoryFixture::entry_record+0xC0u+bank*0x1800u+i*48u;client.put(p+0xCu,bits(float(i)));client.put(p+0x1Cu,bits(i==1?1.0f:0.0f));client.put(p+0x2Cu,0);}
  for(U dest:{0x78C0u,0x90C0u,0xA8C0u,0xC0C0u,0xD8C0u}){const U p=HistoryFixture::entry_record+dest+144u;client.put(p,bits(1));client.put(p+0x14u,bits(1));client.put(p+0x28u,bits(1));client.put(p+0x2Cu,bits(40));}
  client.missing_gp=std::pair{0x4157416Cu,Reg::Eax};client.run();
  check(client.copies.size()==5&&client.trig_calls.size()==30,"true EntryTest child completes all five real State banks before History early return");
  check(std::count_if(client.frame_calls.begin(),client.frame_calls.end(),[](auto x){return x[0]==0x107E7560u;})==5&&std::count_if(client.frame_calls.begin(),client.frame_calls.end(),[](auto x){return x[0]==0x107E73A0u;})==5,"History true child composes all five real client adjustment and basis prefixes");
  check(std::none_of(client.captured_targets.begin(),client.captured_targets.end(),[](auto x){return x[0]==0x413F3E0Fu;}),"nonzero child AL takes History early return before its own entity primitive");
  check(std::none_of(client.gp_reads.begin(),client.gp_reads.end(),[](auto x){return x.first==0x4157416Cu&&x.second==Reg::Eax;}),"History true child does not demand irrelevant CRT EAX metadata");
  check(client.last_full_eax==NativeCase::entry_fs&&client.last_fs==NativeCase::entry_fs&&client.last_esp==HistoryFixture::CALLER,"History defines residual saved-FS0 EAX and owns RET8 after real true child");
  if(trace)check(client.reached(0x413F3B55u)&&client.reached(0x413F3B21u)&&!client.reached(0x413F3B59u),"supplementary source rows identify TEST AL and direct saved-FS0 cleanup");
 }
}
void own_pair_and_parent_arguments_are_independent(){
 for(bool trace:{false,true}){
  for(U raw:{1u,0x80000000u,0x7FC12345u,0x7F800000u}){
   HistoryFixture f;f.use_trace=trace;f.own_value=raw;f.own_option=0x123456FFu;f.history_entity=0;f.run();
   check(f.copied_pairs.size()==1&&f.copied_pairs[0][0]==raw&&f.copied_pairs[0][1]==0x12345600u,"source MOVQ copies all F0/F4 bytes after low-only clear");
   check(f.get(f.current_bp+8u)==f.value_arg&&f.get(f.current_bp+12u)==f.option_arg,"own pair does not overlay parent arguments");
  }
  for(bool short_input:{false,true}){
   HistoryFixture f;f.use_trace=trace;if(short_input)f.exact_short_read=std::pair{HistoryFixture::H+0xF0u,8u};else f.exact_missing_read=std::pair{HistoryFixture::H+0xF0u,8u};
   f.on_failure=[&](Abi& abi){check(abi.reg(Reg::Esp).read()==HistoryFixture::H-8u,"full F0/F4 failure follows SUB8");check(abi.exception_chain_head()==HistoryFixture::H+0x100u,"failed pair retains installed FS0");};
   if(short_input)caught<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run();});else caught<Failure>([&]{f.run();});
   check(f.get(HistoryFixture::H+0xF4u)==0xAABBCC00u&&f.actual_sites.empty(),"failed full pair retains only completed low-byte source store");
  }
  HistoryFixture ro;ro.use_trace=trace;ro.failed_write=HistoryFixture::H+0xF4u;caught<Failure>([&]{ro.run();});
  check(ro.get(HistoryFixture::H+0xF4u)==0xAABBCC44u&&ro.actual_sites.empty(),"read-only F4 destination rejects before SUB8/pair read");
 }
}
void issued_entry_and_alignment(){
 for(bool trace:{false,true}){
  for(U low:{0u,1u,4u,12u,15u}){
   HistoryFixture f;f.use_trace=trace;f.put(HistoryFixture::entry_record+0xB4u,0x7FFFFFFFu);f.run(HistoryFixture::CALLER+low);
   check((f.current_body&15u)==0&&f.get(f.current_body+0xF8u)==f.current_bp&&f.get(f.current_body+0xFCu)==f.current_body,"source alignment and actual saved BP/SP cells");
   check(f.get(f.current_body+0x104u)==0x413F9DC0u&&f.get(f.current_body+0x108u)==0xFFFFFFFFu,"source exception handler/scope fields");
   check(f.last_esp==HistoryFixture::CALLER+low,"unaligned parent returns exact original callerSP");
  }
  for(bool forged:{false,true}){
   HistoryFixture f;f.use_trace=trace;std::size_t writes{};f.alter=[&](Boundary& call,Abi& abi){writes=f.writes.size();if(forged)++call.instruction;else abi.reg(Reg::Esp)-=4u;};
   caught<std::runtime_error>([&]{f.run();});check(f.writes.size()==writes&&f.actual_sites.empty(),"unissued identity or wrong ESP has no own native prefix effect");
  }
 }
}
void suppression_CALL_word_alias_is_real(){
 for(bool trace:{false,true}){
  HistoryFixture f;f.use_trace=trace;f.entry_token=HistoryFixture::H-0xB8u;const auto copy=f.snapshot(HistoryFixture::entry_record,0xC0u);f.write_bytes(f.entry_token,copy);
  f.put(f.entry_token+0xB4u,0x7FFFFFFFu);f.exact_missing_read=std::pair{HistoryFixture::H+0xF0u,8u};caught<Failure>([&]{f.run();});
  check(f.get(f.entry_token+0xB4u)==0x413F3B11u,"actual suppression CALL writes entry+B4 alias before comparison");
  check(f.get(HistoryFixture::H+0xF4u)==0xAABBCC00u,"changed alias bypasses sentinel and reaches real pair prefix");
 }
}
void B8_BC_high_bytes_are_required(){
 for(bool trace:{false,true}){
  for(bool short_input:{false,true}){
   HistoryFixture f;f.use_trace=trace;if(short_input)f.short_stack=HistoryFixture::H+0xBDu;else f.missing_stack=HistoryFixture::H+0xBDu;
   f.on_failure=[&](Abi& abi){check(abi.reg(Reg::Esp).read()==HistoryFixture::H-0xCu,"B8/BC unknown high-byte failure follows source SUB0C");};
   caught<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run();});
   check(f.get(HistoryFixture::H+0xB8u)==f.value_arg&&f.getb(HistoryFixture::H+0xBCu)==1,"B8 scalar and BC low1 survive missing high bytes");
   check(f.copies.empty()&&std::any_of(f.stack_reads.begin(),f.stack_reads.end(),[](auto x){return x[1]==HistoryFixture::H+0xBDu&&x[2]==3u;}),"BD..BF acquired as actual unresolved phase bytes before constructor");
  }
 }
}

void checksum_CMP_forced_JMP_PEB_and_runtime_operand(){
 for(bool trace:{false,true}){
  HistoryFixture f;f.use_trace=trace;f.history_entity=0;f.put(0x7FFE0270u,0xDEADBEEFu);bool saw_cmp{};
  f.before_read=[&](U a,U n){if(a==HistoryFixture::H+0xC0u&&n==4u&&f.get(a)==0x79A719u)saw_cmp=true;};f.run();
  check(saw_cmp&&f.peb_reads==2&&f.get(0x7FFE0270u)==0xDEADBEEFu,"nonmatching shared checksum still performs actual C0 load/CMP and forced JMP to PEB");
  HistoryFixture missing;missing.use_trace=trace;missing.before_read=[&](U a,U n){if(a==HistoryFixture::H+0xC0u&&n==4u&&missing.get(a)==0x79A719u)throw Failure{};};
  caught<Failure>([&]{missing.run();});check(missing.get(HistoryFixture::H+0xC0u)==0x79A719u&&missing.peb_reads==1,"missing CMP operand retains checksum store and fails before parent PEB");
  HistoryFixture guard;guard.use_trace=trace;guard.before_actual=[&](const Entry& e){if(e.native().call.instruction==0x414001B9u)guard.put(Case::peb+0x64u,1);};
  caught<fc::UnsupportedCandidateHistoryPath>([&]{guard.run();});check(guard.get(HistoryFixture::H+0xC0u)==0x20u&&guard.peb_reads==2,"PEB mismatch preserves parent C0=20 store/CMP prefix");
  HistoryFixture operand;operand.use_trace=trace;operand.operands.erase(0x413F3DDEu);caught<std::runtime_error>([&]{operand.run();});
  check(operand.get(HistoryFixture::H+0xC0u)==0x20u&&std::none_of(operand.captured_targets.begin(),operand.captured_targets.end(),[](auto x){return x[0]==0x413F3E0Fu;}),"missing runtime operand does not fall back to captured immediate");
 }
}
void actual_entity_actor_AL_and_index_domains(){
 for(bool trace:{false,true}){
  HistoryFixture null;null.use_trace=trace;null.history_entity=0;null.run();check(null.copies.empty()&&null.last_full_eax==NativeCase::entry_fs,"actual History null entity returns through real epilogue");
  HistoryFixture al0;al0.use_trace=trace;al0.actor_AL=0;al0.run();check(al0.copies.empty()&&al0.last_full_eax==NativeCase::entry_fs,"actual actorAL false returns before constructor");
  HistoryFixture table0;table0.use_trace=trace;table0.put(Case::actor,0);caught<fc::UnsupportedCandidateHistoryPath>([&]{table0.run();});check(table0.copies.empty(),"zero actor table rejects at selected source branch");
  for(U bad:{0u,65u,0xFFFFFFFFu}){HistoryFixture index;index.use_trace=trace;index.actor_index=bad;caught<fc::UnsupportedCandidateHistoryPath>([&]{index.run();});check(index.copies.empty(),"actual signed/range index boundary precedes constructor");}
  HistoryFixture high;high.use_trace=trace;high.actor_AL=0x80u;high.history_entity=Case::actor;high.missing_gp=std::pair{0x413F3E46u,Reg::Eax};high.put(HistoryFixture::entry_record+0xB0u,0);high.run();
  check(high.copies.size()==1&&std::none_of(high.gp_reads.begin(),high.gp_reads.end(),[](auto x){return x.first==0x413F3E46u&&x.second==Reg::Eax;}),"AL80 is true without querying unknown EAX upper24");
 }
}
void actual_returned_register_requirements(){
 for(bool trace:{false,true}){
  for(Reg reg:{Reg::Edi,Reg::Esi,Reg::Esp,Reg::Ebp}){
   HistoryFixture f;f.use_trace=trace;f.missing_gp=std::pair{0x413F3E64u,reg};caught<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run();});
   check(f.copies.empty()&&std::find(f.gp_reads.begin(),f.gp_reads.end(),std::pair{0x413F3E64u,reg})!=f.gp_reads.end(),"actual post-index GP is acquired only at its reached consumer, with no fallback");
   if(reg==Reg::Esp||reg==Reg::Ebp)check(f.get(HistoryFixture::H+0xB8u)==f.value_arg&&f.getb(HistoryFixture::H+0xBCu)==1,"later missing SP/BP retains time and low option stores");
   if(reg==Reg::Ebp)check(f.get(HistoryFixture::H-0x10u)==0x413F3EF7u,"missing incoming constructor BP follows actual parent CALL write");
  }
 }
}
void all_actual_State_bank_branches_and_zero_copy(){
 for(bool trace:{false,true}){
  for(auto item:std::array<std::pair<U,U>,7>{{{0u,1u},{0x20u,3u},{0x40u,2u},{0x80u,1u},{0xA0u,4u},{0x60u,4u},{0xE0u,5u}}}){
   HistoryFixture f;f.use_trace=trace;f.put(HistoryFixture::entry_record+0xB0u,item.first);f.run();
   check(f.copies.size()==item.second&&f.trig_calls.size()==item.second*6u,"actual parent flags select exact real copy/State banks");
   check(f.get(HistoryFixture::entry_record+0xB4u)==0,"all selected bank paths converge on source final publication");
  }
  HistoryFixture zero;zero.use_trace=trace;zero.put(Case::model+0x9Cu,0);zero.run();
  check(zero.copies.size()==5&&std::all_of(zero.copies.begin(),zero.copies.end(),[](auto x){return x[3]==0;}),"zero source count still makes five actual zero-byte copy CALLs");
  check(zero.trig_calls.size()==30&&zero.last_full_eax==NativeCase::entry_fs,"zero copy retains real State angle preparation before later count read");
 }
}

void actual_Time_and_full_constructor_option_pair(){
 for(bool trace:{false,true}){
  for(unsigned mode:{0u,1u,2u}){
   HistoryFixture f;f.use_trace=trace;f.capture_state_bytes=true;f.option_arg=0xFFFFFF00u;if(mode)f.enabled_time(mode==2u);f.run();
   U actual;std::memcpy(&actual,f.supplied_states.front().data()+4u,4);
   check(actual==bits(mode==0u?77.0f:mode==1u?4.0f:5.0f),"History uses actual Time query/controller/predicate/tick result");
   check(f.get(HistoryFixture::H+0xBCu)==0xDDEEFF01u&&f.get(f.current_bp+12u)==0xFFFFFF00u,"constructor option source byte1 is independent from parent low option0");
   check(std::any_of(f.frame_calls.begin(),f.frame_calls.end(),[](auto x){return x[0]==0x413130E0u;}),"real Time handle query source is joined");
   if(mode)check(std::any_of(f.captured_targets.begin(),f.captured_targets.end(),[](auto x){return x[0]==0x414E21B9u||x[0]==0x414E2241u;}),"real Time virtual30/FSTP source is joined");
  }
 }
}
void ring_metadata_fields_are_loaded_in_source_order(){
 for(bool trace:{false,true}){
  HistoryFixture f;f.use_trace=trace;f.capture_state_bytes=true;constexpr U ring=0x1300000u,record=0x1301000u;f.map(ring,0x100);f.map(record,0x100);
  f.put(HistoryFixture::context+0xB0u,1);f.put(HistoryFixture::context+0xA4u,ring);f.put(HistoryFixture::context+0xA8u,1);f.put(HistoryFixture::context+0xACu,0);f.put(ring,record);
  f.putb(record+0x38u,0xFF);f.put(record+0x94u,bits(8));f.put(record+0x2Cu,bits(9));f.put(record+0x28u,bits(10));
  f.put(HistoryFixture::context+0xB4u,bits(11));f.put(HistoryFixture::context+0xB8u,bits(12));f.run();
  const auto& v=f.supplied_states.front();auto word=[&](U off){U x;std::memcpy(&x,v.data()+off,4);return x;};
  check(v[0]==1&&word(8)==bits(8)&&word(12)==bits(12)&&word(16)==bits(11)&&word(36)==bits(10)&&word(40)==bits(9),"actual ring byte/scalar/pair shuffle publications enter real State");
 }
}
void formatter_and_derived_stack_read_roles(){
 for(bool trace:{false,true}){
  HistoryFixture f;f.use_trace=trace;f.put(0x424F4AE8u,0);f.before_actual=[&](const Entry& e){if(e.native().call.instruction==0x413F4306u)f.put(0x424F4AE8u,0x180u);};f.run();
  check(std::find(f.actual_sites.begin(),f.actual_sites.end(),0x413F4306u)!=f.actual_sites.end(),"complete native diagnostic strings call actual formatter");
  check(std::count(f.reads.begin(),f.reads.end(),std::pair{HistoryFixture::H+0x10u,16u})==4&&std::count(f.reads.begin(),f.reads.end(),std::pair{HistoryFixture::H+0x20u,16u})==2,"all six LEA spill/reload XORPS accesses use actual stack source");
  for(unsigned failure:{0u,1u}){
   HistoryFixture absent;absent.use_trace=trace;absent.put(0x424F4AE8u,0);absent.before_read=[&](U a,U n){
    if(failure==0u&&a==HistoryFixture::H+0x10u&&n==16u)throw Failure{};
    if(failure==1u&&a==HistoryFixture::H+0x70u&&n==4u&&absent.get(a)==HistoryFixture::H+0x10u)absent.put(a,Case::actor);
   };
   if(failure==0u)caught<Failure>([&]{absent.run();});else caught<fc::UnsupportedCandidateNativeAbiPath>([&]{absent.run();});
   check(std::find(absent.actual_sites.begin(),absent.actual_sites.end(),0x413F4306u)==absent.actual_sites.end(),"missing/redirected diagnostic stack input fails before formatter");
   if(failure==1u)check(std::find(absent.reads.begin(),absent.reads.end(),std::pair{Case::actor,16u})==absent.reads.end(),"derived pointer outside stack fails envelope before object backing read");
  }
 }
}
void actual_legacy_UNPCKLPD_requires_alignment(){
 for(bool trace:{false,true}){
  HistoryFixture f;f.use_trace=trace;constexpr U region=0x1400000u;f.map(region,0xF200u);const auto copy=f.snapshot(HistoryFixture::entry_record,0xF100u);f.write_bytes(region+4u,copy);f.entry_token=region+4u;
  caught<fc::UnsupportedCandidateHistoryPath>([&]{f.run();});
  check(f.copies.empty()&&std::find(f.reads.begin(),f.reads.end(),std::pair{region+4u,16u})==f.reads.end(),"actual unaligned object UNPCKLPD rejects before aligned source read or State calls");
 }
}

void live_returned_DI_SI_BP_SP_and_saved_cells(){
 for(bool trace:{false,true}){
  HistoryFixture di;di.use_trace=trace;di.capture_state_bytes=true;constexpr U arg=HistoryFixture::H+0x380u;
  di.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x413F3E64u){phase.gp[2]=arg;di.phase_word(phase,arg,bits(6));di.phase_word(phase,arg+4u,1);}};di.run();
  U value;std::memcpy(&value,di.supplied_states.front().data()+4,4);check(value==bits(6)&&di.get(di.current_bp+8u)==di.value_arg,"post-index actual EDI redirects parent-argument read without cached pointer fallback");
  HistoryFixture bp;bp.use_trace=trace;constexpr U new_bp=HistoryFixture::H+0x500u,new_sp=HistoryFixture::H+0x400u;
  bp.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x413F3E64u){phase.gp[3]=new_bp;phase.gp[4]=new_sp;
   bp.phase_word(phase,new_bp-12u,0x11111234u);bp.phase_word(phase,new_bp-8u,0x22222345u);bp.phase_word(phase,new_bp-4u,0x33333456u);bp.phase_word(phase,new_bp,0x44444567u);bp.phase_word(phase,new_bp+4u,0x414A5D02u);
  }};
  bp.on_exit=[&](Abi& abi){check(abi.reg(Reg::Esi).read()==0x11111234u&&abi.reg(Reg::Edi).read()==0x22222345u&&abi.reg(Reg::Ebx).read()==0x33333456u&&abi.reg(Reg::Ebp).read()==0x44444567u,"source epilogue POPs consume actual redirected BP cells in order");};bp.run();
  check(bp.last_esp==new_bp+16u&&bp.last_full_eax==NativeCase::entry_fs,"actual returned ESP drives child calls and actual BP drives RET8");
  HistoryFixture si;si.use_trace=trace;constexpr U next=HistoryFixture::H+0x800u;
  si.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x413F3E64u){const auto data=si.snapshot(HistoryFixture::H,0x110u);si.NativeCase::write_bytes(next,data);std::memcpy(phase.stack.data()+next-NativeCase::stack_begin,data.data(),data.size());si.phase_word(phase,next+0x100u,0xBEEFC0DEu);phase.gp[1]=next;}};si.run();
  check(si.last_fs==0xBEEFC0DEu&&si.last_full_eax==0xBEEFC0DEu&&si.get(HistoryFixture::H+0x100u)==NativeCase::entry_fs,"current returned SI owns later locals and final saved-head read");
  check(si.get(next+0xBCu)==0xDDEEFF01u&&si.get(HistoryFixture::H+0xBCu)==0xDDEEFF44u,"source low option store follows actual current SI");
 }
}
void implicit_entity_target_PUSH_and_CALL_word_order(){
 for(bool trace:{false,true}){
  HistoryFixture push;push.use_trace=trace;constexpr U table_after_push=HistoryFixture::H-0x10u;push.put(HistoryFixture::entity,table_after_push);
  push.on_history_entity=[&](U table_value,U target){check(table_value==table_after_push&&target==0u,"implicit target is loaded after source PUSH overwrites its table+C cell");throw Failure{};};
  push.on_failure=[&](Abi& abi){caught<fc::UnsupportedCandidateNativeAbiPath>([&]{(void)abi.reg(Reg::Esp).read();});};caught<Failure>([&]{push.run();});
  check(push.get(HistoryFixture::H-4u)==0&&push.get(HistoryFixture::H-8u)==0x413F3E12u,"PUSH and actual three-byte CALL word survive unsupported authored target invocation");
  HistoryFixture call;call.use_trace=trace;constexpr U table_before_call=HistoryFixture::H-0x14u;call.put(HistoryFixture::entity,table_before_call);
  call.on_history_entity=[&](U table_value,U target){check(table_value==table_before_call&&target==call.own_value&&call.get(HistoryFixture::H-8u)==0x413F3E12u,"target captured before own CALL overwrites same actual memory cell");};call.run();
  check(call.copies.size()==5,"captured CALL-word alias can complete real child graph under authored primitive binding");
 }
}
void real_saved_POP_and_RET_failure_prefixes(){
 for(bool trace:{false,true}){
  for(unsigned mode:{0u,1u}){
   HistoryFixture f;f.use_trace=trace;f.put(HistoryFixture::entry_record+0xB4u,0x7FFFFFFFu);f.put(0x42508430u,Case::engine);
   if(mode==0u)f.before_actual=[&](const Entry& e){if(e.native().call.instruction==0x41B8AD9Cu){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(0xDEADC0DEu);e.native().storage.write_bytes(HistoryFixture::H+0x124u,bytes);}};
   else f.missing_stack=HistoryFixture::H+0x118u;
   f.on_failure=[&](Abi& abi){
    check(abi.exception_chain_head()==NativeCase::entry_fs&&abi.reg(Reg::Eax).read()==NativeCase::entry_fs,"late POP/RET failure retains completed source FS0/EAX restoration");
    if(mode==0u)check(abi.reg(Reg::Esp).read()==HistoryFixture::H+0x124u&&abi.reg(Reg::Esi).read()==NativeCase::saved_si&&abi.reg(Reg::Ebp).read()==NativeCase::saved_bp,"corrupt actual RET fails after all four POPs without RET cleanup");
    else check(abi.reg(Reg::Esp).read()==HistoryFixture::H+0x118u&&abi.reg(Reg::Esi).read()==NativeCase::saved_si,"missing second POP retains first POP and exact current SP");
   };caught<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run();});
  }
 }
}
void partial_store_and_write_only_completed_prefix(){
 for(bool trace:{false,true}){
  HistoryFixture partial;partial.use_trace=trace;partial.value_arg=0x7FC12345u;partial.partial_after_index=std::pair{HistoryFixture::H-8u,3u};caught<Failure>([&]{partial.run();});
  const auto raw=std::bit_cast<std::array<std::uint8_t,4>>(partial.value_arg);const auto bytes=partial.bind_bytes(HistoryFixture::H-8u,3);
  check(std::equal(bytes.begin(),bytes.end(),raw.begin())&&partial.get(HistoryFixture::H-4u)==0x413F3E67u,"failed outgoing MOVSD retains actual three-byte backing prefix without completing second DWORD");
  check(partial.get(HistoryFixture::H+0xB8u)==partial.value_arg&&partial.getb(HistoryFixture::H+0xBCu)==1&&partial.copies.empty(),"partial outgoing pair failure retains B8/BC stores before constructor");
  HistoryFixture prefix;prefix.use_trace=trace;prefix.exact_missing_read=std::pair{0x42508430u,4u};caught<Failure>([&]{prefix.run();});
  check(prefix.get(HistoryFixture::H+0x104u)==0x413F9DC0u&&prefix.get(HistoryFixture::H+0x100u)==NativeCase::entry_fs&&prefix.get(HistoryFixture::H-4u)==0x413F3B11u,"write-only own saves/SEH/CALL prefix completes before missing suppression data");
 }
}
void actual_primitive_throw_poison_has_no_cleanup(){
 for(bool trace:{false,true}){
  HistoryFixture f;f.use_trace=trace;f.throw_site=0x413F435Fu;f.on_failure=[&](Abi& abi){caught<fc::UnsupportedCandidateNativeAbiPath>([&]{(void)abi.reg(Reg::Esp).read();});};caught<Failure>([&]{f.run();});
  check(f.copies.empty()&&f.get(HistoryFixture::H-0x10u)==0x413F4364u,"actual first copy throw retains actual CALL word and no invented copy/cleanup");
  check(f.get(HistoryFixture::H-0xCu)==HistoryFixture::entry_record+0x78C0u&&f.get(HistoryFixture::H-8u)==HistoryFixture::entry_record+0xC0u&&f.get(HistoryFixture::H-4u)==144u,"all three exact outgoing copy arguments precede poisoned primitive failure");
 }
}

}
int main(){try{
 check((_mm_getcsr()&0xFFC0u)==0x1F80u,"strict authored SSE2 controls");full_real_source_and_trace_equivalence();fast_returns_and_real_EntryTest_result();own_pair_and_parent_arguments_are_independent();issued_entry_and_alignment();suppression_CALL_word_alias_is_real();B8_BC_high_bytes_are_required();checksum_CMP_forced_JMP_PEB_and_runtime_operand();actual_entity_actor_AL_and_index_domains();actual_returned_register_requirements();all_actual_State_bank_branches_and_zero_copy();actual_Time_and_full_constructor_option_pair();ring_metadata_fields_are_loaded_in_source_order();formatter_and_derived_stack_read_roles();actual_legacy_UNPCKLPD_requires_alignment();live_returned_DI_SI_BP_SP_and_saved_cells();implicit_entity_target_PUSH_and_CALL_word_order();real_saved_POP_and_RET_failure_prefixes();partial_store_and_write_only_completed_prefix();actual_primitive_throw_poison_has_no_cleanup();
 std::ofstream coverage("history-native-coverage.json");coverage<<"{\n  \"families\": 19,\n  \"public_entries\": "<<public_history<<",\n  \"traced_entries\": "<<traced_history<<",\n  \"rows\": [";bool first=true;for(U va:history_rows){if(!first)coverage<<',';first=false;coverage<<va;}coverage<<"]\n}\n";coverage.close();
 std::cout<<"candidate History native: "<<checks<<" checks passed; rows "<<history_rows.size()<<" public "<<public_history<<" traced "<<traced_history<<"\n";return 0;
}catch(const std::exception& e){std::cerr<<"History native after "<<checks<<": "<<e.what()<<'\n';return 1;}catch(...){std::cerr<<"History native after "<<checks<<": actual authored failure\n";return 1;}}
