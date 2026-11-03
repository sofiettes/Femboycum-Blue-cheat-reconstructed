#pragma once
#include "candidate_entry_test_native_fixture.hpp"
#include "fc/candidate_history_native.hpp"
#include "fc/candidate_entry_state_constructor_native.hpp"
namespace {
using Context=fc::CandidateNativePrimitiveCallContext;
struct HistoryDependencies:NativeCase,fc::CandidateContextGeneratorCalls,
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
 std::vector<std::pair<U,U>> reads;
 std::vector<std::pair<U,std::vector<std::uint8_t>>> writes;
 std::vector<std::array<std::uint8_t,48>> supplied_states;
 std::vector<U> trace;
 std::optional<U> throw_site,failed_write,failed_tls,missing_frame;
 std::optional<std::pair<U,U>> exact_missing_read,exact_short_read;
 std::function<void(U,U)> before_read;
 bool traced_copy{},deny_initialized_state_reads{},capture_state_bytes{};
 U last_AL{},body_actual=body,bp_actual=body+0x110u;
 std::uint64_t stack_end=std::uint64_t(stack_begin)+stack_size;
 HistoryDependencies(){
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
 }
 Frame frame_for_call(U callee,U site,U parent)override{
  if(missing_frame==callee)throw Failure{};
  if(callee==0x41B6D170u&&capture_state_bytes){
   const U bp=active->reg(Reg::Ebp).read();const auto ptr=active->read_stack_bytes(bp+0x10u,4);U token;std::memcpy(&token,ptr.data(),4);
   std::array<std::uint8_t,48> copy;const auto bytes=active->storage().read_bytes(token,48);std::memcpy(copy.data(),bytes.data(),48);supplied_states.push_back(copy);
  }
  return NativeCase::frame_for_call(callee,site,parent);
 }
 U tls_array_word_for_fs2c_load(U site)override{if(failed_tls==site)throw Failure{};return NativeCase::tls_array_word_for_fs2c_load(site);}
 void actual(const Entry& entry){NativeCase::start(entry);if(throw_site==entry.native().call.instruction)throw Failure{};}
 U entity_list_virtual0c_from_target_with_abi(const Entry& entry,U table_value,U target)override{
  actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});
  const U result=entry.native().call.instruction==0x414001B9u?entity_result:generator_entity_result;finish(entry,4,result);return result;
 }
 std::uint8_t actor_virtual278_al_from_target_with_abi(const Entry& entry,U table_value,U target)override{
  actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});finish(entry,0);return actor_AL;
 }
 U actor_index_virtual28_from_target_with_abi(const Entry& entry,U table_value,U target)override{
  actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});finish(entry,0,actor_index);return actor_index;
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
};
}
