#include "candidate_entry_test_native_fixture.hpp"
#include <fstream>

namespace fc::entry_test_native_tests {
void traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateEntryCollectionEffects&,
 CandidateEntryTestNativeComponents&,WrapperInstructionOperands&,std::vector<std::uint32_t>&);
}
namespace {
using Context=fc::CandidateNativePrimitiveCallContext;
std::set<U> covered_rows;
unsigned public_entries{},traced_entries{};
struct EntryFixture final:NativeCase,fc::CandidateContextGeneratorCalls,
 fc::CandidateContextHistoryNativeEffects,fc::CandidateContextLookupNativeEffects,fc::CandidateHistoryTimeNativeEffects {
 static constexpr U entry_record=0xC00000u,context=0xD00000u,history=0xF10000u,
  entity=0xF20000u,entity_table=0xF21000u,index_table=0xF00000u,actor_table=0x821000u,
  query_cell=0xF22000u,time_table=0xF23000u,time_config=0xB50000u,time_network=0xB60000u,
  body=0x9006000u,caller_sp=body+0x120u,cookie=0xC370C00Du;
 fc::CandidateContextGeneratorComponents generator{*this,*this};
 fc::CandidateHistoryTimeNativeComponents time{generator,*this,*this};
 fc::CandidateEntryTestNativeComponents components{*this,*this,generator,*this,*this,*this,time};
 U entity_result=Case::actor,generator_entity_result{},engine_integer=0xFFFFFFFFu,query_result=Case::actor,actor_index=1,
  resource_result=Case::model,auxiliary=bits(0.25f),next_allocation=0x1200000u;
 std::uint8_t actor_AL=1;
 std::vector<std::array<U,4>> copies;
 std::vector<std::array<U,3>> captured_targets;
 std::vector<std::array<U,2>> index_receivers;
 std::vector<std::pair<U,U>> reads;
 std::vector<std::pair<U,std::vector<std::uint8_t>>> writes;
 std::vector<std::array<std::uint8_t,48>> supplied_states;
 std::vector<U> state_actors,phase_fs_queries;
 std::vector<U> trace;
 std::optional<U> throw_site,failed_write,failed_tls,missing_frame;
 std::optional<std::pair<U,U>> exact_missing_read,exact_short_read;
 std::function<void(U,U)> before_read;
 bool traced_copy{},deny_initialized_state_reads{},capture_state_bytes{},deny_after_zero{},capture_state_actors{},forbid_phase_fs{};
 std::optional<U> supplied_peb;
 unsigned entry_fs_queries{};
 U entry_token=entry_record;
 U last_AL{},body_actual=body,bp_actual=body+0x110u;
 std::uint64_t stack_end=std::uint64_t(stack_begin)+stack_size;
 std::uint64_t actual_stack_begin=stack_begin;
 bool complete_sparse_return_data{};
 std::map<std::uint64_t,std::map<U,std::vector<std::uint8_t>>> actual_memory_phases;
 EntryFixture(){
  map(entry_record,0xF100);map(context,0x12000);map(history,0x100);map(entity,0x100);map(entity_table,0x100);
  map(index_table,0x100);map(actor_table,0x300);map(query_cell,0x100);map(time_table,0x100);map(time_config,0x1000);map(time_network,0x5000);
  map(0x7FFE0000u,0x1000);
  process_inputs(3);index=0;put(timing+0x18,64);put(timing+0x20,bits(1));
  put(0x42262700u,cookie);put(0x424B004Cu,context);put(0x424F45B0u,context);put(0x424B1C98u,index_table);
  putb(index_table+8,1);putb(index_table+9,1);put(0x424B1C74u,10);put(0x424F4B7Cu,0);put(context+0x10930u,0);put(context+0x4Cu,9);
  put(context+4,0);put(context+0xD0C,1);put(context+0xF3C,history);put(context+0xF40,history+0x38);put(context+0xF44,history+0x38);
  put(context+0xCE0,1);put(0x4223DC24u,0);
  put(entity,entity_table);put(entity_table+0xC,0xE17C000Cu);put(entity_table+0x10,0xE17C0010u);
  operands[0x41400188u]=entity;operands[0x4135F366u]=entity;operands[0x41313165u]=entity;operands[0x41B6908Cu]=engine;operands[0x4133428Cu]=engine;
  put(actor,actor_table);put(actor_table+0x278u,0xA278u);put(0x42500650u,0x150);put(actor+0x158u,bits(11));
  put(entry_record+0x3Cu,0);put(entry_record+0xB4u,0x7FFFFFFFu);put(entry_record+0xB8u,0xBADC0FFEu);
  put(entry_record,bits(1));put(entry_record+4,bits(2));put(entry_record+8,bits(3));put(entry_record+0x38u,bits(4));put(entry_record+0xB0u,0xE0);
  for(U i=0;i<5;++i)for(U n=0;n<3;++n){
   const U dest=entry_record+0xC0u+i*0x1800u+n*48u;
   for(U lane=0;lane<12;++lane)put(dest+lane*4u,0);
   put(dest,bits(1));put(dest+0x14,bits(1));put(dest+0x28,bits(1));put(dest+0x2C,bits(float(10+n*10)));
  }
  for(U off:{0u,4u,8u,0xCu,0x1Cu,0x20u,0x24u,0x28u,0x2Cu,0x30u,0x34u})put(history+off,0);
  putb(history+1u,1);put(history+0xCu,bits(2));put(history+0x1Cu,bits(3));put(history+0x20u,bits(4));
  put(history+0x24u,bits(5));put(history+0x28u,bits(6));put(history+0x2Cu,bits(7));put(history+0x30u,bits(8));put(history+0x34u,bits(9));
  put(0x424B0020u,query_cell);put(query_cell,123);put(0x424B03D4u,time_table);put(time_table,77);
  put(0x424F639Cu,time_config);put(0x4223F428u,time_network);put(time_config+0xB48u,model);
  put(0x424B0028u,0x20);putb(actor+0x20,2);putb(actor+0x21,0);put(0x425009A8u,0x24);putb(actor+0x24,0);
  put(model+0xC8u,8);put(0x42506CC4u,engine);put(table+0x30,0xF1030u);put(table+8u,0xF1008u);
 }
 void enabled_time(bool cached=false){
  auxiliary=bits(250);
  putb(0x42500974u,1);put(0x42500660u,5);put(0x425057F4u,6);putb(0x4223F42Cu,1);
  put(time_network+0x4D2Cu,10);put(time_network+0x4D30u,2);put(0x424F7E98u+10u*0x98u,cached?10u:0xFFFFFFFFu);put(0x424F7E9Cu+10u*0x98u,3);
  for(auto cell:std::array<std::pair<U,U>,3>{{{0x4205AA00u,0x3A83126Fu},{0x4205A554u,bits(1)},{0x4205A518u,bits(0.5f)}}}){
   try{put(cell.first,cell.second);}catch(...){map(cell.first,4);put(cell.first,cell.second);}
  }
 }
 std::span<const std::uint8_t> read_bytes(U token,U count)override{
  reads.emplace_back(token,count);if(before_read)before_read(token,count);
  if(exact_missing_read==std::pair{token,count})throw Failure{};
  if(deny_initialized_state_reads&&token>=body_actual+0x90u&&std::uint64_t(token)+count<=std::uint64_t(body_actual)+0xC0u)throw Failure{};
  const auto bytes=NativeCase::read_bytes(token,count);return exact_short_read==std::pair{token,count}?bytes.first(count-1u):bytes;
 }
 void write_bytes(U token,std::span<const std::uint8_t> bytes)override{
  writes.emplace_back(token,std::vector<std::uint8_t>(bytes.begin(),bytes.end()));
  if(failed_write&&std::uint64_t(token)<=*failed_write&&*failed_write<std::uint64_t(token)+bytes.size())throw Failure{};
  NativeCase::write_bytes(token,bytes);
  if(deny_after_zero&&token==body_actual+0x90u&&bytes.size()==16u)deny_initialized_state_reads=true;
 }
 Frame frame_for_call(U callee,U site,U parent)override{
  if(missing_frame==callee)throw Failure{};
  if(callee==0x41B6D170u&&capture_state_actors)state_actors.push_back(active->reg(Reg::Ebx).read());
  if(callee==0x41B6D170u&&capture_state_bytes){
   const U bp=active->reg(Reg::Ebp).read();const auto ptr=active->read_stack_bytes(bp+0x10u,4);U token;std::memcpy(&token,ptr.data(),4);
   std::array<std::uint8_t,48> copy;const auto bytes=active->storage().read_bytes(token,48);std::memcpy(copy.data(),bytes.data(),48);supplied_states.push_back(copy);
  }
  return NativeCase::frame_for_call(callee,site,parent);
 }
 U tls_array_word_for_fs2c_load(U site)override{if(failed_tls==site)throw Failure{};return NativeCase::tls_array_word_for_fs2c_load(site);}
 U peb_object()override{if(supplied_peb){++peb_reads;return *supplied_peb;}return Case::peb_object();}
 U exception_chain_head_at_entry()override{++entry_fs_queries;return NativeCase::entry_fs;}
 U exception_chain_head_after_call(fc::CandidateNativeCallPhase phase)override{
  phase_fs_queries.push_back(U(phase.ordinal));if(forbid_phase_fs)throw Failure{};return NativeCase::exception_chain_head_after_call(phase);
 }
 void finish(const Entry& entry,U pop=0,std::optional<U> eax={}){
  NativeCase::finish(entry,pop,eax);
  if(complete_sparse_return_data)actual_memory_phases.emplace(entry.native().call.phase.ordinal,regions);
 }
 std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase phase,U token,U count)override{
  if(!complete_sparse_return_data)return NativeCase::stack_bytes_after_call(phase,token,count);
  auto& snapshot=actual_memory_phases.at(phase.ordinal);auto it=snapshot.upper_bound(token);
  if(it==snapshot.begin())throw fc::UnsupportedCandidateNativeAbiPath("missing explicit sparse returned data");--it;
  const U delta=token-it->first;if(delta>it->second.size()||count>it->second.size()-delta)throw fc::UnsupportedCandidateNativeAbiPath("short explicit sparse returned data");
  return std::span<const std::uint8_t>(it->second).subspan(delta,count);
 }
 void actual(const Entry& entry){NativeCase::start(entry);if(throw_site==entry.native().call.instruction)throw Failure{};}
 U entity_list_virtual0c_from_target_with_abi(const Entry& entry,U table_value,U target)override{
  actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});
  const U result=entry.native().call.instruction==0x414001B9u?entity_result:generator_entity_result;finish(entry,4,result);return result;
 }
 std::uint8_t actor_virtual278_al_from_target_with_abi(const Entry& entry,U table_value,U target)override{
  actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});finish(entry,0);return actor_AL;
 }
 U actor_index_virtual28_from_target_with_abi(const Entry& entry,U table_value,U target)override{
  actual(entry);index_receivers.push_back({entry.native().call.instruction,entry.reg(Reg::Ecx).read()});captured_targets.push_back({entry.native().call.instruction,table_value,target});finish(entry,0,actor_index);return actor_index;
 }
 U entity_list_virtual10_from_target_with_abi(const Entry& entry,U table_value,U target)override{
  actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});finish(entry,4,query_result);return query_result;
 }
 U resource_virtual08_from_target_with_abi(const Entry& entry,U table_value,U target)override{
  actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});finish(entry,4,resource_result);return resource_result;
 }
 U engine_integer_virtual30_from_target(U,U table_value,U target,const Context& context_value)override{
  const Entry entry(context_value.call,*active);actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});finish(entry,0,engine_integer);return engine_integer;
 }
 U entity_virtual0c_from_target(U,U table_value,U target,U,const Context& context_value)override{
  const Entry entry(context_value.call,*active);actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});finish(entry,4,entity_result);return entity_result;
 }
 std::uint8_t actor_virtual278_al_from_target(U,U table_value,U target,const Context& context_value)override{
  const Entry entry(context_value.call,*active);actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});finish(entry,0);return actor_AL;
 }
 U actor_network_virtual28_from_target(U,U table_value,U target,const Context& context_value)override{
  const Entry entry(context_value.call,*active);actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});finish(entry,0,actor_index);return actor_index;
 }
 U float_virtual30_binary32_from_target(const Entry& entry,U table_value,U target)override{
  actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});finish(entry,0);return auxiliary;
 }
 U integer_virtual34_from_target(const Entry& entry,U table_value,U target)override{
  actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});finish(entry,0,convar_result);return convar_result;
 }
 void format_41bc0660_with_native_entry(const Entry& entry)override{
  actual(entry);format_calls.push_back({arg(entry,0),arg(entry,1),arg(entry,2),arg(entry,3)});
  const auto format=entry.native().storage.read_bytes(format_calls.back()[0],16);format_text.emplace_back(reinterpret_cast<const char*>(format.data()));
  if(on_format)on_format();finish(entry,0);
 }
 void copy_4200c9a0_with_abi(const Entry& entry)override{
  actual(entry);const U dest=arg(entry,0),src=arg(entry,1),count=arg(entry,2);copies.push_back({entry.native().call.instruction,dest,src,count});
  if(count>0x100000u)throw Failure{};
  if(count){const auto bytes=entry.native().storage.read_bytes(src,count);const std::vector<std::uint8_t> captured(bytes.begin(),bytes.end());entry.native().storage.write_bytes(dest,captured);}
  finish(entry,0,dest);
 }
 U allocate_41da7b7c_with_abi(const Entry& entry)override{actual(entry);const U count=arg(entry,0),result=next_allocation;next_allocation+=0x10000u;map(result,count);finish(entry,0,result);return result;}
 void fill_4200cf20_with_abi(const Entry& entry)override{actual(entry);const U dest=arg(entry,0),value=arg(entry,1),count=arg(entry,2);if(count){const std::vector<std::uint8_t> bytes(count,std::uint8_t(value));entry.native().storage.write_bytes(dest,bytes);}finish(entry,0,dest);}
 void dispose_41da7be5_with_abi(const Entry& entry)override{actual(entry);(void)arg(entry,0);(void)arg(entry,1);finish(entry,0);}
 U fmod_42031040_binary32_with_abi(const Entry&)override{throw Failure{};}
 void surface_virtual10_from_target_with_abi(const Entry&,U,U)override{throw Failure{};}
 void trace_virtual14_from_target_with_abi(const Entry&,U,U)override{throw Failure{};}
 U entity_list_virtual0c_from_target(U,U,U,U)override{throw Failure{};}
 U entity_list_virtual10_from_target(U,U,U,U)override{throw Failure{};}
 std::uint8_t actor_virtual278_al_from_target(U,U,U)override{throw Failure{};}
 U actor_index_virtual28_from_target(U,U,U)override{throw Failure{};}
 U resource_virtual08_from_target(U,U,U,U)override{throw Failure{};}
 void surface_virtual10_from_target(U,U,U,U,U,U,U,U)override{throw Failure{};}
 void trace_virtual14_from_target(U,U,U,U,U,U,U)override{throw Failure{};}
 U fmod_42031040_binary32(double,double)override{throw Failure{};}
 U run_test(U value_bits=bits(2.5f),U option=1,U initial_sp=caller_sp,
  std::function<void(Boundary&,Abi&)> alter={}){
  body_actual=((initial_sp-0x1Cu)&~15u)-0x100u;bp_actual=initial_sp-0x10u;
  Abi abi(*this,{actual_stack_begin,stack_end,"authored complete EntryTest+Time/Gen/State CPU stack"},*this,0x45544553u);active=&abi;
  abi.define_register(Reg::Ebx,saved_bx);abi.define_register(Reg::Esi,saved_si);abi.define_register(Reg::Edi,saved_di);
  abi.define_register(Reg::Ebp,saved_bp);abi.define_register(Reg::Ecx,entry_token);abi.define_register(Reg::Esp,initial_sp);
  abi.reg(Reg::Esp)-=8u;const std::array<U,2> arguments{value_bits,option};const auto bytes=std::bit_cast<std::array<std::uint8_t,8>>(arguments);abi.write_stack_bytes(abi.reg(Reg::Esp).read(),bytes);
  auto call=abi.begin_call(0x413F3B50u,5);if(alter)alter(call,abi);
  try{
   if(traced_copy){++traced_entries;fc::entry_test_native_tests::traced(call,abi,*this,components,*this,trace);}
   else{++public_entries;fc::candidate_entry_test_with_abi_baseline_ordinary(call,abi,*this,components,*this);}
  }catch(...){covered_rows.insert(trace.begin(),trace.end());if(on_failure)on_failure(abi);active=nullptr;throw;}
  covered_rows.insert(trace.begin(),trace.end());last_AL=abi.reg(Reg::Eax).read_masked(0xFFu);last_esp=abi.reg(Reg::Esp).read();last_fs=abi.exception_chain_head();
  if(on_exit)on_exit(abi);active=nullptr;return last_AL;
 }
};

void basic_public_entry_and_all_five_real_banks(){
 EntryFixture f;f.capture_state_bytes=true;check(f.run_test()==1,"actual public EntryTest completes five real processor banks");
 check(f.copies.size()==5&&f.supplied_states.size()==5,"all five source copy/State routes reach real native bodies");
 check(f.last_esp==EntryFixture::caller_sp&&f.last_fs==NativeCase::entry_fs,"actual FS0 restoration and RET8");
 check(f.get(EntryFixture::entry_record+0xB4u)==10&&f.get(EntryFixture::entry_record+0xB8u)==9,"early native B8/B4 publication");
 check(f.legacy_math==0&&f.legacy_abi_math==0,"no legacy angle primitive fallback");
 check(f.trig_calls.size()==30,"all five real State bodies execute their actual complete native angle source");
 EntryFixture traced;traced.capture_state_bytes=true;traced.traced_copy=true;check(traced.run_test()==1,"supplementary identical traced source completes");
 check(traced.snapshot(EntryFixture::entry_record,0xF100)==f.snapshot(EntryFixture::entry_record,0xF100),"traced source data agrees with public entry");
}
void issued_boundary_alignment_and_source_prefixes(){
 for(bool trace:{false,true}){
  for(U low:{0u,4u,8u,12u}){EntryFixture f;f.traced_copy=trace;f.put(EntryFixture::entry_record+0xB0,0);check(f.run_test(bits(2),1,EntryFixture::caller_sp+low)==1,"four actual entry alignments");
   check((f.body_actual&15u)==0&&f.get(f.body_actual+0xE8u)==f.bp_actual&&f.get(f.body_actual+0xECu)==f.body_actual,"source BP/SP bookkeeping");
   check(f.get(f.body_actual+0xF4u)==0x413F80E0u&&f.get(f.body_actual+0xF8u)==0xFFFFFFFFu,"source handler/scope fields");}
  for(bool forged:{false,true}){EntryFixture f;f.traced_copy=trace;std::size_t before{};caught<std::runtime_error>([&]{f.run_test(bits(2),1,EntryFixture::caller_sp,[&](Boundary& call,Abi& abi){before=f.writes.size();if(forged)++call.instruction;else abi.reg(Reg::Esp)-=4;});});
   check(f.writes.size()==before&&f.actual_sites.empty(),"forged boundary or wrong physical ESP has no native prefix effect");}
 }
}
void unsigned_entry_and_actor_guards(){
 for(bool trace:{false,true}){
  for(U bad:{65u,0xFFFFFFFFu}){EntryFixture f;f.traced_copy=trace;f.put(EntryFixture::entry_record+0x3Cu,bad);f.on_failure=[&](Abi& abi){check(abi.exception_chain_head()==f.body_actual+0xF0u,"index guard retains installed FS0");};
   caught<fc::UnsupportedCandidateEntryTestPath>([&]{f.run_test();});check(f.actual_sites.empty()&&f.get(f.body_actual+0x38u)==bad,"unsigned index failure follows source owner/index stores");}
  EntryFixture bound;bound.traced_copy=trace;bound.put(EntryFixture::entry_record+0x3Cu,64);bound.put(0x424F45B0u+64u*4u,0);check(bound.run_test()==0&&bound.actual_sites.size()==3,"unsigned64 reaches real context then null return");
  for(U kind:{0u,1u,2u,3u,4u}){EntryFixture f;f.traced_copy=trace;
   if(kind==0)f.entity_result=0;if(kind==1)f.actor_AL=0;if(kind==2)f.put(Case::actor,0);if(kind==3)f.actor_index=0;if(kind==4)f.actor_index=65;
   if(kind<2)check(f.run_test()==0,"actual entity/AL false return");else caught<fc::UnsupportedCandidateEntryTestPath>([&]{f.run_test();});
   check(f.copies.empty()&&f.get(EntryFixture::entry_record+0xB4u)==0x7FFFFFFFu,"actor guards precede cache/copy publication");}
  EntryFixture al;al.traced_copy=trace;al.actor_AL=0x80;al.missing_gp=std::pair{0x414001F7u,Reg::Eax};check(al.run_test()==1,"actualAL80 is true without returned EAX high-bit acquisition");
 }
}
void checksum_PEB_operand_and_exact_read_prefixes(){
 for(bool trace:{false,true}){
  EntryFixture f;f.traced_copy=trace;f.put(0x7FFE0270u,0xDEADBEEFu);f.entity_result=0;check(f.run_test()==0,"nonmatching native shared checksum follows unconditional wrapper JMP");
  for(U off:{0x270u,0x26Cu,0x30u,0x2E8u,0x2BCu,0x23Cu,0x274u,0x2B0u})check(std::count(f.reads.begin(),f.reads.end(),std::pair{0x7FFE0000u+off,4u})==1,"shared source DWORD read retained once");
  check(f.get(0x7FFE0270u)==0xDEADBEEFu&&f.get(f.body_actual+0x90u)==EntryFixture::entity,"wrapper does not patch shared-page data");
  EntryFixture peb;peb.traced_copy=trace;peb.put(Case::peb+0x64u,1);caught<fc::UnsupportedCandidateEntryTestPath>([&]{peb.run_test();});check(peb.get(peb.body_actual+0x90u)==0x20u&&peb.actual_sites.empty(),"PEB mismatch follows real local20 store/CMP prefix");
  EntryFixture operand;operand.traced_copy=trace;operand.operands.erase(0x41400188u);caught<std::runtime_error>([&]{operand.run_test();});check(operand.actual_sites.empty()&&operand.get(operand.body_actual+0x90u)==0x20u,"missing runtime operand has no raw token fallback");
  for(auto missing:std::array<std::pair<U,U>,3>{{{0x7FFE0274u,4u},{Case::peb+0xA8u,4u},{EntryFixture::entry_record+0x3Cu,4u}}}){
   EntryFixture absent;absent.traced_copy=trace;absent.exact_missing_read=missing;caught<Failure>([&]{absent.run_test();});check(absent.actual_sites.empty(),"missing early directional source bytes fail before any actual primitive");}
 }
}
void context_cache_and_index_wrapping(){
 for(bool trace:{false,true}){
  EntryFixture null_context;null_context.traced_copy=trace;null_context.put(0x424F45B0u,0);check(null_context.run_test()==0&&null_context.copies.empty(),"real context6 null result");
  EntryFixture same;same.traced_copy=trace;same.put(EntryFixture::entry_record+0xB4u,10);same.put(EntryFixture::entry_record+0xB8u,9);check(same.run_test()==0&&same.entity_result!=0&&same.copies.empty(),"real context/cache hit exits before index/lookup");
  EntryFixture negative;negative.traced_copy=trace;negative.put(EntryFixture::context+0x4Cu,13);check(negative.run_test()==0&&negative.get(EntryFixture::entry_record+0xB4u)==0x7FFFFFFFu,"real native signed-negative index returns false before early publication");
  EntryFixture wrapped;wrapped.traced_copy=trace;wrapped.put(0x424B1C74u,0xFFFFFFFFu);wrapped.put(0x424F4B7Cu,2);wrapped.put(EntryFixture::context+0x4Cu,0);check(wrapped.run_test()==1&&wrapped.get(EntryFixture::entry_record+0xB4u)==1,"selected wrapping32 addition precedes signed floor");
  EntryFixture signed_floor;signed_floor.traced_copy=trace;signed_floor.put(0x424B1C74u,0xFFFFFFFFu);signed_floor.put(EntryFixture::context+0x10930u,0xFFFFFFFEu);signed_floor.put(EntryFixture::context+0x4Cu,0xFFFFFFFEu);check(signed_floor.run_test()==1&&signed_floor.get(EntryFixture::entry_record+0xB4u)==0xFFFFFFFFu,"signed CMOVLE keeps minus1 over minus2");
 }
}
void raw_state_fields_options_and_actual_Time_graph(){
 for(bool trace:{false,true}){
  for(U raw:{0x80000000u,0x7FC12345u,1u,0x7F800000u}){EntryFixture f;f.traced_copy=trace;f.capture_state_bytes=true;f.put(Case::model+0x9Cu,0);check(f.run_test(raw,0xABCDEF01u)==1,"raw time bits preserved through inline State");
   U actual;std::memcpy(&actual,f.supplied_states.front().data()+4u,4);check(actual==raw&&f.get(f.bp_actual+0xCu)==0xABCDEF01u,"raw argument DWORDs and scalar bits are not normalized");}
  for(U option:{0u,0xFFFFFF00u}){EntryFixture f;f.traced_copy=trace;f.capture_state_bytes=true;check(f.run_test(0x7FC12345u,option)==1,"low option0 uses real Time getter/query/controller");
   U time_value;std::memcpy(&time_value,f.supplied_states.front().data()+4u,4);check(time_value==bits(77),"actual Time controller return is converted and scaled");
   check(std::any_of(f.frame_calls.begin(),f.frame_calls.end(),[](auto c){return c[0]==0x413130E0u;}),"real query source prologue/frame/cookie reached");}
  for(bool cache:{false,true}){EntryFixture f;f.traced_copy=trace;f.enabled_time(cache);f.capture_state_bytes=true;check(f.run_test(0,0)==1,"real Time predicate/resource/tick path joins EntryTest");
   check(std::any_of(f.captured_targets.begin(),f.captured_targets.end(),[](auto c){return c[0]==0x414E21B9u||c[0]==0x414E2241u;}),"actual Time virtual30/FSTP reached");
   U time_value;std::memcpy(&time_value,f.supplied_states.front().data()+4u,4);check(time_value==bits(cache?5.0f:4.0f),"hand-derived cache hit/miss Time arithmetic result");}
 }
}
void captured_targets_preserve_actual_load_order(){
 for(bool trace:{false,true}){
  EntryFixture before;before.traced_copy=trace;before.entity_result=0;before.operands[0x41400188u]=EntryFixture::body-4u;before.put(EntryFixture::body-4u,EntryFixture::entity_table);
  check(before.run_test()==0&&before.captured_targets.front()[1]==EntryFixture::entity_table,"entity table remains captured before argument PUSH aliases receiver cell");
  EntryFixture after;after.traced_copy=trace;after.entity_result=0;after.put(EntryFixture::entry_record+0x3Cu,17);after.put(EntryFixture::entity,EntryFixture::body-0x10u);after.put(EntryFixture::body-4u,0xBAD0000Cu);
  check(after.run_test()==0&&after.captured_targets.front()[2]==17,"implicit target read follows actual PUSH of entry index");
  EntryFixture callword;callword.traced_copy=trace;callword.entity_result=0;callword.put(EntryFixture::entity,EntryFixture::body-0x14u);callword.put(EntryFixture::body-8u,0xF1234567u);
  check(callword.run_test()==0&&callword.captured_targets.front()[2]==0xF1234567u&&callword.get(EntryFixture::body-8u)==0x414001BCu,"implicit target is captured before its own3-byte CALL return word");
  EntryFixture explicit_target;explicit_target.traced_copy=trace;explicit_target.put(0x42501CA4u,Case::engine);explicit_target.put(Case::engine,EntryFixture::body+0x28u);explicit_target.put(EntryFixture::body+0x5Cu,0xF1345678u);
  check(explicit_target.run_test()==1,"explicit convar target survives scalar spill alias");
  const auto found=std::find_if(explicit_target.captured_targets.begin(),explicit_target.captured_targets.end(),[](auto c){return c[0]==0x414003E3u;});
  check(found!=explicit_target.captured_targets.end()&&(*found)[1]==EntryFixture::body+0x28u&&(*found)[2]==0xF1345678u&&explicit_target.get(EntryFixture::body+0x5Cu)==bits(2.5f),"convar receives source-captured table and target without redispatch after spill");
  EntryFixture table_alias;table_alias.traced_copy=trace;table_alias.put(0x42501CA4u,EntryFixture::body+0x5Cu);table_alias.put(EntryFixture::body+0x5Cu,Case::table);table_alias.put(Case::table+0x34u,0xF1340034u);
  check(table_alias.run_test()==1,"convar table receiver cell can alias the later spill");
  const auto table_call=std::find_if(table_alias.captured_targets.begin(),table_alias.captured_targets.end(),[](auto c){return c[0]==0x414003E3u;});
  check(table_call!=table_alias.captured_targets.end()&&(*table_call)[1]==Case::table&&(*table_call)[2]==0xF1340034u,"no extra convar table read at CALL-EAX");
 }
}
void inline_state_directional_prefixes_and_two_TLS_sites(){
 for(bool trace:{false,true}){
  EntryFixture first;first.traced_copy=trace;first.put(0x42500674u,1);caught<fc::UnsupportedCandidateEntryTestPath>([&]{first.run_test();});
  check(first.get(EntryFixture::entry_record+0xB4u)==10&&first.get(first.body_actual+0x38u)==EntryFixture::history&&first.get(first.body_actual+0xBCu)==0xC7C7C7C7u,"first cold property branch retains early cache and between-CMP/JG history store");
  EntryFixture second;second.traced_copy=trace;second.put(0x424B03A8u,1);caught<fc::UnsupportedCandidateEntryTestPath>([&]{second.run_test();});
  check(second.copies.empty()&&second.get(second.body_actual+0xBCu)==bits(11)&&second.get(second.body_actual+0x9Cu)==bits(9),"second cold epoch follows fully initialized State timing/property bytes");
  for(U site:{0x41400310u,0x414004A2u}){EntryFixture f;f.traced_copy=trace;f.failed_tls=site;caught<Failure>([&]{f.run_test();});check(f.get(EntryFixture::entry_record+0xB4u)==10&&f.copies.empty(),"each required TLS-array load fails at its reached occurrence");}
  EntryFixture unused;unused.traced_copy=trace;unused.entity_result=0;unused.failed_tls=0x41400310u;check(unused.run_test()==0&&unused.tls_sites.empty(),"early return needs neither later TLS occurrence");
  EntryFixture writeonly;writeonly.traced_copy=trace;writeonly.deny_after_zero=true;caught<Failure>([&]{writeonly.run_test();});
  check(writeonly.get(writeonly.body_actual+0x94u)==bits(2.5f)&&writeonly.get(writeonly.body_actual+0xBCu)==bits(11),"inline State initializes by directional writes before real child's first required read");
  for(U off:{0xE8u,0xECu,0xF4u,0xF8u}){EntryFixture f;f.traced_copy=trace;f.entity_result=0;f.exact_missing_read=std::pair{EntryFixture::body+off,4u};check(f.run_test()==0,"administrative native field stores need no read binding");}
  for(auto extent:std::array<std::pair<U,U>,3>{{{EntryFixture::history,1u},{EntryFixture::history+0x28u,8u},{EntryFixture::entry_record+4u,16u}}}){
   EntryFixture f;f.traced_copy=trace;f.exact_short_read=extent;caught<std::runtime_error>([&]{f.run_test();});check(f.get(EntryFixture::entry_record+0xB4u)==10&&f.copies.empty(),"scalar byte/pair/vector short read retains early publication without copyback");}
 }
}
void convar_modes_ring_paths_and_unordered_comparisons(){
 for(bool trace:{false,true}){
  for(U mode:{0u,1u,0x100u,0x80000000u}){EntryFixture f;f.traced_copy=trace;f.capture_state_bytes=true;f.put(0x42501CA4u,Case::engine);f.put(Case::table+0x34u,0xF1340034u);f.convar_result=mode;f.put(EntryFixture::history+0x20u,bits(12));check(f.run_test()==1,"full convar DWORD mode");
   U end,opt;std::memcpy(&end,f.supplied_states.front().data()+0xCu,4);std::memcpy(&opt,f.supplied_states.front().data()+0x10u,4);
   check(end==bits(mode?14.0f:9.0f)&&opt==bits(mode?2.5f:8.0f),"convar tests EAX32 and scalar spill reload rather than AL normalization");}
  for(U angle:{bits(4),0x7FC12345u}){EntryFixture f;f.traced_copy=trace;f.capture_state_bytes=true;f.put(0x42241C4Cu,1);f.put(EntryFixture::entry_record+0x38u,angle);f.put(Case::model+0x9Cu,0);check(f.run_test()==1,"mode equal/unordered JE timing branch");
   U end,opt;std::memcpy(&end,f.supplied_states.front().data()+0xCu,4);std::memcpy(&opt,f.supplied_states.front().data()+0x10u,4);check(end==bits(9)&&opt==bits(8),"native unordered comparison follows equal-flag branch");}
  for(bool different:{false,true}){EntryFixture f;f.traced_copy=trace;f.capture_state_bytes=true;f.put(EntryFixture::context+0xB0u,1);f.put(EntryFixture::context+0xA4u,EntryFixture::context+0x100u);f.put(EntryFixture::context+0xA8u,2);f.put(EntryFixture::context+0xACu,0);f.put(EntryFixture::context+0x100u,EntryFixture::entry_record);f.put(EntryFixture::entry_record+0x90u,bits(different?5.0f:4.0f));check(f.run_test()==1,"real ring current-record comparison");
   U end,opt;std::memcpy(&end,f.supplied_states.front().data()+0xCu,4);std::memcpy(&opt,f.supplied_states.front().data()+0x10u,4);check(end==bits(different?6.0f:9.0f)&&opt==bits(different?3.0f:8.0f),"ring equal/unequal fields retain source history choice");}
 }
}
void actual_diagnostic_decode_and_derived_stack_roles(){
 for(bool trace:{false,true}){
  EntryFixture repaired;repaired.traced_copy=trace;repaired.put(0x424F4AE8u,0);repaired.on_format=[&]{repaired.put(0x424F4AE8u,0x180);};check(repaired.run_test()==1,"complete inline diagnostic invokes actual formatter then reloads repaired offset");
  check(repaired.format_text==std::vector<std::string>{"%s %s %s is 0\n"}&&repaired.format_calls.front()==std::array<U,4>{EntryFixture::body+0x60u,EntryFixture::body+0x40u,EntryFixture::body+0x70u,EntryFixture::body+0xC0u},"source pushes four actual decoded native buffers in exact order");
  for(auto required:std::array<std::pair<U,U>,6>{{{0x70u,0x414005C7u},{0x70u,0x414005D8u},{0x40u,0x414006D3u},{0x40u,0x414006E1u},{0x60u,0x41400768u},{0x50u,0x414007EBu}}}){
   EntryFixture f;f.traced_copy=trace;f.put(0x424F4AE8u,0);const bool second=required.second==0x414005D8u||required.second==0x414006E1u;constexpr U outside=0xB70000u;f.map(outside,32);bool changed=false;
   f.before_read=[&](U token,U count){if(!changed&&token==f.body_actual+required.first&&count==4u&&f.get(token)==f.body_actual+0x10u){changed=true;f.put(token,second?U(f.stack_end)-16u:outside);}};
   caught<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run_test();});check(changed&&f.format_calls.empty()&&f.get(EntryFixture::entry_record+0xB4u)==10,"LEA-derived XORPS uses actual loaded token with CPU-stack envelope check");
   if(trace)check(f.trace.back()==required.second,"each of six derived aligned16 stack reads has its own exact failed source prefix");
  }
  EntryFixture redirected;redirected.traced_copy=trace;redirected.put(0x424F4AE8u,0);bool changed=false;constexpr U alternative=EntryFixture::body+0x1800u;
  redirected.before_read=[&](U token,U count){if(!changed&&token==redirected.body_actual+0x70u&&count==4u&&redirected.get(token)==redirected.body_actual+0x10u){changed=true;const auto key=redirected.active->storage().read_bytes(redirected.body_actual+0x10u,32);const std::vector<std::uint8_t> copy(key.begin(),key.end());redirected.active->storage().write_bytes(alternative,copy);redirected.put(token,alternative);}};
  redirected.on_format=[&]{redirected.put(0x424F4AE8u,0x180);};check(redirected.run_test()==1&&changed,"valid redirected diagnostic stack pointer is consumed rather than recomputed from original ESI");
 }
}
void encoded_UNPCKLPD_binding_alignment_and_low64_oracle(){
 for(bool trace:{false,true}){
  EntryFixture unaligned;unaligned.traced_copy=trace;const auto bytes=unaligned.snapshot(EntryFixture::entry_record,0xF0FC);std::memmove(unaligned.bind_bytes(EntryFixture::entry_record+4u,U(bytes.size())).data(),bytes.data(),bytes.size());unaligned.entry_token=EntryFixture::entry_record+4u;
  caught<fc::UnsupportedCandidateEntryTestPath>([&]{unaligned.run_test();});check(unaligned.get(unaligned.body_actual+0x94u)==bits(2.5f)&&unaligned.copies.empty(),"legacy UNPCKLPD actual EBX requires16-byte alignment after retained scalar/packed-input prefix");
  if(trace)check(unaligned.trace.back()==0x414003B6u,"unaligned failure is at actual UNPCKLPD instruction");
  EntryFixture binding;binding.traced_copy=trace;binding.exact_missing_read=std::pair{EntryFixture::entry_record,16u};caught<Failure>([&]{binding.run_test();});check(binding.get(binding.body_actual+0x94u)==bits(2.5f),"declared encodedm128 checked binding is requested without a physical-fetch parity claim");
  EntryFixture low;low.traced_copy=trace;low.capture_state_bytes=true;bool changed=false;low.before_read=[&](U token,U count){if(token==EntryFixture::entry_record&&count==16u){changed=true;low.put(EntryFixture::entry_record+8u,0x7FC12345u);low.put(EntryFixture::entry_record+0xCu,0xFF800000u);}};
  check(low.run_test()==1&&changed,"UNPCKLPD m128 upper64 can change after earlier MOVUPS input was captured");
  std::array<U,4> packed;std::memcpy(packed.data(),low.supplied_states.front().data()+0x14u,16);check(packed==std::array<U,4>{bits(1),bits(2),bits(3),bits(4)},"only source low64 contributes numerically to selected UNPCKLPD interleave");
 }
}
void source_copy_counts_zero_default_clamp_and_wrapping(){
 for(bool trace:{false,true}){
  EntryFixture zero;zero.traced_copy=trace;zero.put(Case::model+0x9Cu,0);zero.missing_read=EntryFixture::entry_record+0xC0u;check(zero.run_test()==1&&zero.copies.size()==5&&zero.copies.front()[3]==0,"zero count copy does not invent an input read and still reaches real zero-count State bodies");
  for(bool indirect:{false,true}){EntryFixture f;f.traced_copy=trace;if(indirect)f.put(Case::metadata_outer,0);else f.put(Case::actor+0x180u,0);check(f.run_test()==1&&f.copies.front()[3]==0x1800u,"null header levels preserve actual default1800 copy count");}
  EntryFixture negative;negative.traced_copy=trace;negative.put(Case::model+0x9Cu,0xFFFFFFFFu);caught<Failure>([&]{negative.run_test();});check(negative.copies.size()==1&&negative.copies.front()[3]==0xFFFFFFD0u&&negative.get(EntryFixture::entry_record+0xB4u)==10,"signed negative metadata count wraps to actual named-copy byte count after CALL word");
  EntryFixture clamp;clamp.traced_copy=trace;clamp.put(Case::model+0x9Cu,129);bool checked=false;clamp.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==0x4140086Bu){check(clamp.arg(entry,2)==0x1800u,"signed upper count clamp at128");checked=true;throw Failure{};}};caught<Failure>([&]{clamp.run_test();});check(checked&&clamp.supplied_states.empty(),"actual copy failure follows clamped arguments and precedes all processor calls");
  EntryFixture live;live.traced_copy=trace;bool changed=false;live.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==0x4140086Bu){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(48u);entry.native().storage.write_bytes(EntryFixture::body+0x34u,bytes);changed=true;}};check(live.run_test()==1&&changed&&live.copies.front()[3]==144u&&live.copies[1][3]==48u,"later copy counts reload live frame34 while first stored argument remains captured");
 }
}
void mapped_argument_pointer_requires_stack_provenance(){
 bool correct=true;std::ofstream out("argument-pointer-role-witness.json");out<<"[";bool comma=false;
 for(bool trace:{false,true})for(bool scalar:{false,true}){
  EntryFixture f;f.traced_copy=trace;const U changed_bp=scalar?0xFFFFFFF8u:0xB70020u;
  if(scalar){f.map(0,8);f.put(0,bits(2.5f));f.put(4,1);f.actual_stack_begin=4;f.complete_sparse_return_data=true;f.exact_missing_read=std::pair{EntryFixture::entry_record+4u,16u};}
  else{f.map(0xB70000u,0x100);f.put(changed_bp+8u,bits(2.5f));f.put(changed_bp+0xCu,1);}
  f.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x414001B9u)phase.gp[3]=changed_bp;};
  bool failed=false;try{f.run_test();}catch(...){failed=true;}check(failed,"actual changed BP eventually reaches a required unsupported storage boundary");
  const U time_word=f.get(f.body_actual+0x94u),last_row=f.trace.empty()?0u:f.trace.back();
  const bool at_required_prefix=f.copies.empty()&&time_word==0&&(!trace||last_row==(scalar?0x41400358u:0x41400352u));correct&=at_required_prefix;
  if(comma)out<<',';comma=true;out<<"{\"traced\":"<<trace<<",\"scalar\":"<<scalar<<",\"copies\":"<<f.copies.size()<<",\"time_word\":"<<time_word<<",\"last_row\":"<<last_row<<",\"required_prefix\":"<<at_required_prefix<<"}";
 }
 out<<"]\n";out.close();check(correct,"LEA-derived argument accesses must fail at their own stack boundary before time store or copies");
}
void all_shared_reads_live_CMP_and_PEB_frame_wrapping(){
 for(bool trace:{false,true}){
  EntryFixture ordered;ordered.traced_copy=trace;ordered.entity_result=0;bool changed=false;
  ordered.before_read=[&](U token,U count){if(!changed&&token==ordered.body_actual+0x90u&&count==4u&&ordered.get(token)==0x79A719u){changed=true;ordered.put(token,0xDEADBEEFu);}};
  check(ordered.run_test()==0&&changed,"retained checksum CMP reads mutable local data while wrapper JMP ignores its flags");
  std::vector<U> actual,expected{0x270u,0x26Cu,0x30u,0x2E8u,0x2BCu,0x23Cu};for(U off=0x274u;off<=0x2B0u;off+=4u)expected.push_back(off);
  for(auto r:ordered.reads)if(r.first>=0x7FFE0000u&&r.first<0x7FFE1000u){check(r.second==4,"every shared-page source operand is a DWORD");actual.push_back(r.first-0x7FFE0000u);}
  check(actual==expected,"all22 source DWORD reads occur in exact scalar/packed reduction order");
  EntryFixture wrapped;wrapped.traced_copy=trace;wrapped.entity_result=0;wrapped.supplied_peb=0xFFFFFF80u;wrapped.map(0,0x100);wrapped.map(0xFFFFFFE0u,0x20);wrapped.put(0x28u,0x20);check(wrapped.run_test()==0,"actual PEB offsets use wrapping32 addresses without host PEB assumptions");
  EntryFixture alias;alias.traced_copy=trace;alias.entity_result=0;alias.supplied_peb=EntryFixture::body+0x48u;alias.put(EntryFixture::body+0x100u,0x20u-NativeCase::entry_fs-EntryFixture::body-NativeCase::saved_si);alias.put(EntryFixture::body+0xACu,0);
  check(alias.run_test()==0&&alias.get(EntryFixture::body+0xF0u)==NativeCase::entry_fs,"PEB sum can consume actual prologue FS0/SP/saved-SI alias bytes");
 }
}
void native_index_engine_lookup_and_real_generator_fallback(){
 for(bool trace:{false,true}){
  EntryFixture engine;engine.traced_copy=trace;engine.putb(EntryFixture::index_table+8u,0);check(engine.run_test()==1,"real index engine path composes with actual EntityTest lookup and matrices");
  check(std::any_of(engine.captured_targets.begin(),engine.captured_targets.end(),[](auto x){return x[0]==0x413342B8u;}),"real native index virtual30 reached");
  EntryFixture current;current.traced_copy=trace;current.putb(EntryFixture::index_table+8u,0);current.engine_integer=6;current.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x413342B8u)phase.gp[2]=5u;};
  check(current.run_test()==0&&current.get(EntryFixture::entry_record+0xB4u)==0x7FFFFFFFu,"index comparison uses actual returned EDI then real nonpositive lookup return");
  EntryFixture absent;absent.traced_copy=trace;absent.putb(EntryFixture::history+1u,0);check(absent.run_test()==0&&absent.copies.empty(),"real lookup scans record flags and returns null without a history-result callback");
  EntryFixture generated;generated.traced_copy=trace;generated.put(EntryFixture::context+0xF40u,EntryFixture::history);check(generated.run_test()==0,"real lookup/Gen empty-record path completes without a generator-result substitution");
  check(std::any_of(generated.frame_calls.begin(),generated.frame_calls.end(),[](auto x){return x[0]==0x41343200u&&x[1]==0x4135F495u;}),"actual native generator prologue and source entry reached at lookup call site");
 }
}
void changed_current_GP_stack_and_independent_FS0_paths(){
 for(bool trace:{false,true}){
  EntryFixture shifted;shifted.traced_copy=trace;shifted.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x414001B9u)phase.gp[4]=EntryFixture::body-0x800u;};
  check(shifted.run_test()==1&&shifted.last_esp==EntryFixture::caller_sp,"changed physical ESP drives nested calls while own currentBP epilogue controls final RET8");
  EntryFixture moved;moved.traced_copy=trace;constexpr U new_frame=EntryFixture::body+0x1000u,new_fs=0xF1770011u;
  moved.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==0x414001B9u){const auto bytes=entry.native().storage.read_bytes(EntryFixture::body,0x100);const std::vector<std::uint8_t> copy(bytes.begin(),bytes.end());entry.native().storage.write_bytes(new_frame,copy);const auto fs=std::bit_cast<std::array<std::uint8_t,4>>(new_fs);entry.native().storage.write_bytes(new_frame+0xF0u,fs);}};
  moved.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x414001B9u)phase.gp[1]=new_frame;};
  check(moved.run_test()==1&&moved.last_fs==new_fs&&moved.get(new_frame+0x94u)==bits(2.5f),"actual returned ESI redirects source frame and FS0 read without an initial-frame reset");
  EntryFixture bp;bp.traced_copy=trace;bp.capture_state_bytes=true;constexpr U new_bp=EntryFixture::body+0x1800u;
  bp.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==0x414001B9u){const std::array<U,7> words{0x51510001u,0xD1D10002u,0xB0B00003u,0xB5B50004u,0x413F3B55u,bits(99),1u};const auto bytes=std::bit_cast<std::array<std::uint8_t,28>>(words);entry.native().storage.write_bytes(new_bp-0xCu,bytes);}};
  bp.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x414001B9u)phase.gp[3]=new_bp;};
  bp.on_exit=[&](Abi& abi){check(abi.reg(Reg::Esi).read()==0x51510001u&&abi.reg(Reg::Edi).read()==0xD1D10002u&&abi.reg(Reg::Ebx).read()==0xB0B00003u&&abi.reg(Reg::Ebp).read()==0xB5B50004u,"actual redirected POP cells supply all restored GP values");};
  check(bp.run_test()==1&&bp.last_esp==new_bp+0x10u,"currentBP supplies argument pointer, four POPs and actual RET8 frame");U actual;std::memcpy(&actual,bp.supplied_states.front().data()+4u,4);check(actual==bits(99),"time load reads actual currentBP argument cells after returned-frame redirect");
  EntryFixture unused;unused.traced_copy=trace;unused.actor_AL=0;unused.missing_gp=std::pair{0x414001F7u,Reg::Esp};unused.forbid_phase_fs=true;unused.on_exit=[&](Abi& abi){check(abi.reg(Reg::Eax).read()==0,"false path fully defines EAX without upper-bit fallback");};
  check(unused.run_test()==0&&unused.phase_fs_queries.empty(),"false path overwrites unused returned ESP and FS0 without demanding either opaque value");
  for(Reg missing:{Reg::Esi,Reg::Esp}){EntryFixture f;f.traced_copy=trace;f.missing_gp=std::pair{0x414001B9u,missing};caught<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run_test();});check(f.actual_sites==std::vector<U>{0x414001B9u},"missing returned ESI/ESP fails at next exact source use without entry fallback");}
 }
}
void five_bank_flags_live_actor_entry_and_client_math(){
 for(bool trace:{false,true}){
  for(U flags:{0u,0x20u,0x40u,0x60u,0x80u,0xA0u,0xE0u}){EntryFixture f;f.traced_copy=trace;f.put(EntryFixture::entry_record+0xB0u,flags);const unsigned expected=1u+((flags&0x20u)?2u:0u)+(((flags&0xA0u)==0xA0u)?1u:0u)+((flags&0x40u)?1u:0u);check(f.run_test()==1&&f.copies.size()==expected,"actual20/80/40 branches select exact source bank count");}
  EntryFixture f;f.traced_copy=trace;f.capture_state_actors=true;constexpr U other_entry=0xE00000u;f.map(other_entry,0xF100);const auto original=f.snapshot(EntryFixture::entry_record,0xF100);std::memmove(f.bind_bytes(other_entry,0xF100).data(),original.data(),original.size());
  bool changed=false;f.before_actual=[&](const Entry& entry){if(!changed&&entry.native().call.instruction==0x41B6D541u){changed=true;const auto e=std::bit_cast<std::array<std::uint8_t,4>>(other_entry),a=std::bit_cast<std::array<std::uint8_t,4>>(Case::other);entry.native().storage.write_bytes(EntryFixture::body+0xCu,e);entry.native().storage.write_bytes(EntryFixture::body+0x3Cu,a);}};
  check(f.run_test()==1&&changed&&f.copies.front()[1]==EntryFixture::entry_record+0x78C0u&&f.copies[1][1]==other_entry+0x90C0u&&f.copies.back()[1]==other_entry+0xD8C0u,"later banks reload live cached entry while final40 retains source currentBX entry");
  check(f.state_actors==std::vector<U>({Case::actor,Case::actor,Case::actor,Case::actor,Case::other}),"middle State actors remain currentEDI; only final40 reloads frame3C actor");
  EntryFixture client;client.traced_copy=trace;client.putb(EntryFixture::history,1);client.put(EntryFixture::entry_record+0x38u,bits(3));client.put(0x424B34D4u,3);client.put(0x424B34D8u,2);
  client.missing_gp=std::pair{0x4157416Cu,Reg::Eax};client.on_exit=[&](Abi& abi){check(abi.reg(Reg::Eax).read()==(Case::model+0x201u),"true MOVAL1 preserves high24 from actual final State matched-record pointer, without CRT EAX fallback");};
  client.put(Case::model+0x11Cu,1);client.put(Case::model+0x120u,0x200);client.put(Case::model+0x20Cu,0x40);client.put(Case::model+0x240u,0);client.put(Case::model+0x25Cu,1);client.put(Case::model+0x278u,2);
  for(U bank=0;bank<5;++bank)for(U i=0;i<3;++i){const U p=EntryFixture::entry_record+0xC0u+bank*0x1800u+i*48u;client.put(p+0xCu,bits(float(i)));client.put(p+0x1Cu,bits(i==1?1.0f:0.0f));client.put(p+0x2Cu,0);}
  for(U dest:{0x78C0u,0x90C0u,0xA8C0u,0xC0C0u,0xD8C0u}){const U p=EntryFixture::entry_record+dest+144u;client.put(p,bits(1));client.put(p+0x14u,bits(1));client.put(p+0x28u,bits(1));client.put(p+0x2Cu,bits(40));}
  check(client.run_test()==1,"EntryTest five-bank path composes real client solver/basis/sqrt/abs source");
  check(std::count_if(client.frame_calls.begin(),client.frame_calls.end(),[](auto x){return x[0]==0x107E7560u;})==5&&std::count_if(client.frame_calls.begin(),client.frame_calls.end(),[](auto x){return x[0]==0x107E73A0u;})==5,"all five real client adjustment and basis prefixes reached");
 }
}
void actual_failures_saved_cells_closed_RET_and_entry_tokens(){
 for(bool trace:{false,true}){
  for(U site:{0x414001B9u,0x414001F7u,0x4140020Du,0x4135F393u,0x4140086Bu,0x414008BBu,0x414008EDu,0x4140092Cu,0x4140096Eu,0x41B6D541u,0x415740AFu}){
   EntryFixture f;f.traced_copy=trace;f.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==site)throw Failure{};};caught<Failure>([&]{f.run_test();});
   check(!f.actual_sites.empty()&&f.actual_sites.back()==site,"actual primitive failure occurs only after source CALL word and checked entry construction");
   if(site>=0x41400800u&&site<=0x41400980u)check(f.get(EntryFixture::entry_record+0xB4u)==10,"late actual-copy failure retains early cache publication");
  }
  EntryFixture format;format.traced_copy=trace;format.put(0x424F4AE8u,0);format.throw_site=0x41400812u;caught<Failure>([&]{format.run_test();});check(format.get(format.body_actual-0x14u)==0x41400817u&&format.copies.empty(),"actual formatter throw retains four source argument PUSHs and exact CALL return word");
  EntryFixture timed;timed.traced_copy=trace;timed.enabled_time();timed.throw_site=0x414E2241u;caught<Failure>([&]{timed.run_test(0,0);});check(timed.get(EntryFixture::entry_record+0xB4u)==10&&timed.copies.empty(),"actual Time virtual30 failure follows real controller/query/resource prefix and early cache publication");
  EntryFixture wrong;wrong.traced_copy=trace;bool mutated=false;wrong.before_actual=[&](const Entry& entry){if(!mutated){mutated=true;const auto value=std::bit_cast<std::array<std::uint8_t,4>>(0x12345678u);entry.native().storage.write_bytes(wrong.bp_actual+4u,value);}};
  wrong.on_failure=[&](Abi& abi){check(abi.reg(Reg::Esp).read()==wrong.bp_actual+4u&&abi.reg(Reg::Ebp).read()==NativeCase::saved_bp&&abi.exception_chain_head()==NativeCase::entry_fs,"wrong closed RET follows completed FS0 restoration and all four actual POPs");};
  caught<fc::UnsupportedCandidateNativeAbiPath>([&]{wrong.run_test();});check(wrong.copies.size()==5,"outer return corruption does not add a same-old-cell test at opaque normal return");
  EntryFixture shortret;shortret.traced_copy=trace;shortret.short_stack=EntryFixture::body+0x114u;caught<fc::UnsupportedCandidateNativeAbiPath>([&]{shortret.run_test();});check(shortret.copies.size()==5,"short closed return binding fails after all real banks");
  EntryFixture token;token.traced_copy=trace;std::unique_ptr<Entry> retained;U original_eax{};token.before_actual=[&](const Entry& entry){if(!retained){retained=std::make_unique<Entry>(entry.native().call,*token.active);original_eax=entry.reg(Reg::Eax).read();auto forged=entry.native().call;++forged.return_eip;caught<fc::UnsupportedCandidateNativeAbiPath>([&]{Entry rejected(forged,*token.active);});}};
  token.on_exit=[&](Abi& abi){check(retained->reg(Reg::Eax).read()==original_eax&&retained->native().call.instruction==0x414001B9u,"actual incoming primitive token/GP snapshot stays immutable across later calls");check(abi.reg(Reg::Eax).read_masked(0xFFu)==1,"true MOVAL1 retains actual shared EAX metadata");};
  check(token.run_test()==1,"public source uses immutable primitive input snapshots");caught<fc::UnsupportedCandidateNativeAbiPath>([&]{(void)retained->native();});caught<fc::UnsupportedCandidateNativeAbiPath>([&]{(void)retained->stack_bytes(EntryFixture::body,0);});
  EntryFixture poisoned;poisoned.traced_copy=trace;std::unique_ptr<Entry> poisoned_entry;poisoned.before_actual=[&](const Entry& entry){poisoned_entry=std::make_unique<Entry>(entry.native().call,*poisoned.active);throw Failure{};};poisoned.on_failure=[&](Abi&){caught<fc::UnsupportedCandidateNativeAbiPath>([&]{(void)poisoned_entry->native();});};caught<Failure>([&]{poisoned.run_test();});
 }
}
void late_dispatch_GP_and_source_argument_save_aliases(){
 for(bool trace:{false,true}){
  EntryFixture edi;edi.traced_copy=trace;edi.capture_state_bytes=true;edi.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x414001F7u)phase.gp[2]=Case::other;};
  check(edi.run_test()==1&&edi.index_receivers.front()==std::array<U,2>{0x4140020Du,Case::other+8u},"actor278 actual returned EDI supplies next actor-index receiver");U property;std::memcpy(&property,edi.supplied_states.front().data()+0x2Cu,4);check(property==bits(120),"later actual actor cache comes from returned EDI rather than pre-call actor");
  EntryFixture convar;convar.traced_copy=trace;convar.capture_state_bytes=true;convar.put(0x42501CA4u,Case::engine);convar.convar_result=1;constexpr U other_entry=0xE00000u;convar.map(other_entry,0x100);convar.put(other_entry+0x38u,bits(12));
  convar.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x414003E3u)phase.gp[0]=other_entry;};check(convar.run_test()==1,"mode branch reads actual returned BX for fresh angle comparison");
  U packed_angle,end;std::memcpy(&packed_angle,convar.supplied_states.front().data()+0x20u,4);std::memcpy(&end,convar.supplied_states.front().data()+0xCu,4);check(packed_angle==bits(4)&&end==bits(6),"cached packed angle and fresh actual-BX angle remain distinct native inputs");
  EntryFixture moved;moved.traced_copy=trace;moved.put(0x42501CA4u,Case::engine);moved.put(EntryFixture::history+0x20u,bits(12));moved.convar_result=1;constexpr U new_frame=EntryFixture::body+0x1000u;
  moved.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==0x414003E3u){const auto bytes=entry.native().storage.read_bytes(EntryFixture::body,0x100);const std::vector<std::uint8_t> copy(bytes.begin(),bytes.end());entry.native().storage.write_bytes(new_frame,copy);const auto value=std::bit_cast<std::array<std::uint8_t,4>>(bits(17));entry.native().storage.write_bytes(new_frame+0x5Cu,value);}};
  moved.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x414003E3u)phase.gp[1]=new_frame;};check(moved.run_test()==1&&moved.get(new_frame+0x94u)==bits(2.5f)&&moved.get(new_frame+0xA0u)==bits(17),"post-convar scalar reload uses actual returned SI while prior time94 remains cached source data");
  EntryFixture format;format.traced_copy=trace;format.put(0x424F4AE8u,0);constexpr U other_header=0xB70000u,other_model=0xB71000u;format.map(other_header,0x100);format.map(other_model,0x100);format.put(Case::other+0x180u,other_header);format.put(other_header,other_model);format.put(other_model+0x9Cu,1);
  format.on_format=[&]{format.put(0x424F4AE8u,0x180);};format.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x41400812u)phase.gp[2]=Case::other;};check(format.run_test()==1&&format.copies.front()[3]==48u,"metadata count uses actual returned formatter EDI before source first-State actor reload");
  EntryFixture args;args.traced_copy=trace;args.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x4140020Du)phase.gp[4]=EntryFixture::body+0x10u;};bool reached=false;
  args.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==0x4140086Bu){reached=true;check(args.arg(entry,0)==0x78C1u&&args.arg(entry,1)==0xC1u,"real source PUSH arguments alias frameC and later copy reload observes actual history-index word1");throw Failure{};}};
  caught<Failure>([&]{args.run_test();});check(reached&&args.get(EntryFixture::body+0xCu)==144u,"source reload consumes frameC index1 before the later copy-count PUSH overwrites that same cell with144");
  for(auto saved:std::array<std::pair<U,U>,4>{{{0x104u,NativeCase::saved_si},{0x108u,NativeCase::saved_di},{0x10Cu,NativeCase::saved_bx},{0x110u,NativeCase::saved_bp}}}){
   EntryFixture f;f.traced_copy=trace;f.entry_token=EntryFixture::body+saved.first-0x3Cu;f.put(f.entry_token+0x3Cu,1);caught<fc::UnsupportedCandidateEntryTestPath>([&]{f.run_test();});check(f.get(EntryFixture::body+0x38u)==saved.second&&f.actual_sites.empty(),"source prologue save aliases replace entry-index input before its actual read");}
 }
}
}
int main(){try{check((_mm_getcsr()&0xFFC0u)==0x1F80u,"strict fixture MXCSR controls");basic_public_entry_and_all_five_real_banks();
 issued_boundary_alignment_and_source_prefixes();unsigned_entry_and_actor_guards();checksum_PEB_operand_and_exact_read_prefixes();context_cache_and_index_wrapping();raw_state_fields_options_and_actual_Time_graph();
 captured_targets_preserve_actual_load_order();inline_state_directional_prefixes_and_two_TLS_sites();convar_modes_ring_paths_and_unordered_comparisons();actual_diagnostic_decode_and_derived_stack_roles();encoded_UNPCKLPD_binding_alignment_and_low64_oracle();source_copy_counts_zero_default_clamp_and_wrapping();
 mapped_argument_pointer_requires_stack_provenance();
 all_shared_reads_live_CMP_and_PEB_frame_wrapping();native_index_engine_lookup_and_real_generator_fallback();changed_current_GP_stack_and_independent_FS0_paths();five_bank_flags_live_actor_entry_and_client_math();actual_failures_saved_cells_closed_RET_and_entry_tokens();
 late_dispatch_GP_and_source_argument_save_aliases();
 std::ofstream coverage("entry-test-row-coverage.json");coverage<<"{\"public_invocations\":"<<public_entries<<",\"supplementary_traced_invocations\":"<<traced_entries<<",\"rows\":[";bool comma=false;for(U row:covered_rows){if(comma)coverage<<',';comma=true;coverage<<row;}coverage<<"]}\n";
 std::cout<<"candidate EntryTest native: "<<checks<<" checks passed; rows "<<covered_rows.size()<<" public "<<public_entries<<" traced "<<traced_entries<<"\n";return 0;
}catch(const std::exception& e){std::cerr<<"EntryTest native after "<<checks<<": "<<e.what()<<'\n';return 1;}catch(...){std::cerr<<"EntryTest native after "<<checks<<": actual authored failure\n";return 1;}}
