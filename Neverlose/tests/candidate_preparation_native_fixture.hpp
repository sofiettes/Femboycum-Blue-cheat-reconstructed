#pragma once
#include "candidate_history_native_fixture.hpp"
#include "fc/candidate_preparation_native.hpp"
#include "fc/candidate_preparation.hpp"
#include "fc/candidate_primitive_bank_native.hpp"
#include "fc/point_scale_native.hpp"
#include "fc/candidate_native_cookie.hpp"
#include <fstream>
namespace fc::preparation_native_tests {
void first(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateEntryCollectionEffects&,
 CandidatePrimitivePreparationNativeComponents&,WrapperInstructionOperands&,std::vector<std::uint32_t>&);
void selector(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateEntryCollectionEffects&,
 CandidateHistoryEntryNativeComponents&,WrapperInstructionOperands&,std::vector<std::uint32_t>&);
}
namespace {
inline std::set<U> preparation_rows;
inline unsigned first_public{},first_trace{},selector_public{},selector_trace{};
struct PreparationFixture:HistoryDependencies,fc::CandidateEntryStateConstructorNativeEffects,
 fc::CandidatePrimitiveBankNativeEffects,fc::PointScaleNativeData {
 static constexpr U candidate=0x1500000u,entries=0x1510000u,shape=0x1520000u,
  cache=0x424B34F0u,F=0x900D000u,F_CALLER=F+0x100u,V=0x9015000u,V_CALLER=V+0x2Cu;
 fc::CandidateHistoryEntryNativeComponents history_graph{components,generator,*this,*this,*this,*this,time};
 fc::CandidatePrimitivePreparationNativeComponents first_graph{history_graph,*this,*this};
 U history_entity=Case::actor,selector_index{},selector_option{},first_token=candidate,
  selected_token=entry_record,last_full_eax{},body_now=F,bp_now=F+0xF8u;
 std::uint8_t constructor_AL=1;
 bool use_trace{},metadata_cold{},observe_bank_inputs{};
 std::vector<std::array<U,4>> bank_primitives,bank_calls;
 std::vector<U> bank_entry_stack;
 std::vector<U> allocations,frees;
 std::vector<std::pair<U,U>> disposed_ranges;
 std::vector<std::vector<std::uint8_t>> bank_matrices;
 std::vector<std::array<U,4>> bank_reference_scale;
 std::function<void(Boundary&,Abi&)> alter;
 std::function<void(U,std::span<const std::uint8_t>)> after_write;
 std::function<void(const Entry&)> before_bank_primitive;
 std::function<void(const Entry&)> first_format_hook;
 std::optional<Reg> omit_initial;
 std::optional<std::pair<U,U>> partial_write;
 unsigned full_returns{};
 PreparationFixture(){
  map(candidate,0x200);map(entries,0x100);map(shape,0x100);
  put(candidate,actor);put(candidate+4u,entry_record);put(candidate+0x4Cu,0);
  put(table+0x34u,0xA3400034u);
  operands[0x413F3DDEu]=entity;
  for(U i=0;i<5;++i){put(candidate+0xF8u+i*12u,0);put(candidate+0xFCu+i*12u,0);put(candidate+0x100u+i*12u,0);}
  for(U lane=0;lane<16;++lane)put(entries+lane*4u,0);
  put(entries,bits(1));put(entries+0x14u,bits(1));put(entries+0x28u,bits(1));put(entries+0x30u,shape);put(entries+0x34u,0);
  put(shape,0);xyz(shape+8u,-1,-2,-3);xyz(shape+0x14u,1,2,3);put(shape+0x30u,bits(1));
  source_entries(1);
  put(0x42501C9Cu,0);put(0x42501CA8u,0x190u);put(actor+0x190u,0);
  put(0x42501CB8u,0);put(0x42501CB0u,0x194u);put(actor+0x194u,bits(1));
  put(0x424B03A8u,0);put(0x424F46DCu,0);
  put(entry_record+0xB4u,0xFFFFFFFFu);entity_result=0;
  const std::array<U,8> table_values{0x413F8A3Cu,0x413F8A78u,0x413F8A90u,0x413F8A8Cu,0x413F8A2Fu,0x413F8A64u,0x413F8A84u,0x413F8A80u};
  for(U i=0;i<8;++i)put(0x42074878u+i*4u,table_values[i]);
  for(U a:{0x4205AF48u,0x4206CF18u}){try{put(a,a==0x4205AF48u?0x3F7FFFFEu:0x3F800001u);}catch(...){map(a,4);put(a,a==0x4205AF48u?0x3F7FFFFEu:0x3F800001u);}}
  try{put(0x4209FBECu,0xFFFFFFFFu);}catch(...){map(0x4209FBE0u,16);put(0x4209FBECu,0xFFFFFFFFu);}
 }
 void source_entries(U count){put(cache,entries);put(cache+4u,entries+count*64u);put(cache+8u,entries+count*64u);}
 U tls_array_word_for_fs2c_load(U site)override{return HistoryDependencies::tls_array_word_for_fs2c_load(site);}
 void alive(U a,U n){for(auto r:disposed_ranges)if(std::uint64_t(a)<std::uint64_t(r.first)+r.second&&std::uint64_t(r.first)<std::uint64_t(a)+n)throw Failure{};}
 std::span<const std::uint8_t> read_bytes(U a,U n)override{alive(a,n);return HistoryDependencies::read_bytes(a,n);}
 U entity_list_virtual0c_from_target_with_abi(const Entry& entry,U table_value,U target)override{
  if(entry.native().call.instruction!=0x413F3E0Fu)return HistoryDependencies::entity_list_virtual0c_from_target_with_abi(entry,table_value,target);
  actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});finish(entry,4,history_entity);return history_entity;
 }
 std::uint8_t engine_virtual174_al_from_target(const Entry& entry,U table_value,U target)override{
  actual(entry);captured_targets.push_back({entry.native().call.instruction,table_value,target});finish(entry,0);return constructor_AL;
 }
 void format_41bc0660_with_native_entry(const Entry& entry)override{
  actual(entry);format_calls.push_back({arg(entry,0),arg(entry,1),arg(entry,2),arg(entry,3)});
  const auto format=entry.native().storage.read_bytes(format_calls.back()[0],16);format_text.emplace_back(reinterpret_cast<const char*>(format.data()));
  if(entry.native().call.instruction==0x4148C0D0u){put(0x424F4AE8u,0x180u);if(first_format_hook)first_format_hook(entry);}
  if(on_format)on_format();finish(entry,0);
 }
 void bank_start(const Entry& entry){actual(entry);if(before_bank_primitive)before_bank_primitive(entry);}
 U allocate_aligned_41da7bac(const Entry& entry)override{
  bank_start(entry);const U count=arg(entry,0),alignment=arg(entry,1);bank_primitives.push_back({entry.native().call.instruction,count,alignment,0});
  if(count>0x100000u)throw Failure{};const U result=next_allocation;next_allocation+=0x10000u;map(result,count,0xCC);allocations.push_back(result);finish(entry,0,result);return result;
 }
 void fill_4200cf20(const Entry& entry)override{
  bank_start(entry);const U dest=arg(entry,0),value=arg(entry,1),count=arg(entry,2);bank_primitives.push_back({entry.native().call.instruction,dest,value,count});
  if(count){const std::vector<std::uint8_t>b(count,std::uint8_t(value));entry.native().storage.write_bytes(dest,b);}finish(entry,0,dest);
 }
 void copy_4200c9a0(const Entry& entry)override{
  bank_start(entry);const U dest=arg(entry,0),src=arg(entry,1),count=arg(entry,2);bank_primitives.push_back({entry.native().call.instruction,dest,src,count});
  if(count){const auto bytes=entry.native().storage.read_bytes(src,count);const std::vector<std::uint8_t>b(bytes.begin(),bytes.end());entry.native().storage.write_bytes(dest,b);}finish(entry,0,dest);
 }
 void dispose_aligned_41da7bf3(const Entry& entry)override{
  bank_start(entry);const U dest=arg(entry,0),count=arg(entry,1),alignment=arg(entry,2);bank_primitives.push_back({entry.native().call.instruction,dest,count,alignment});frees.push_back(dest);disposed_ranges.emplace_back(dest,count);finish(entry,0);
 }
 void write_bytes(U a,std::span<const std::uint8_t>b)override{
  alive(a,U(b.size()));
  if(partial_write&&a==partial_write->first){writes.emplace_back(a,std::vector<std::uint8_t>(b.begin(),b.end()));NativeCase::write_bytes(a,b.first(partial_write->second));throw Failure{};}
  HistoryDependencies::write_bytes(a,b);
  if(b.size()==4u){U x;std::memcpy(&x,b.data(),4);
   if(x==0x4148C1A5u&&a>=stack_begin&&a<stack_begin+stack_size){
    const std::array<U,4> args{get(a+4u),get(a+8u),get(a+12u),get(a+16u)};
    // Opaque-stack materialization can rewrite the same old return word.
    // These authored distinct-argument observations are not CALL counts.
    if(bank_calls.empty()||bank_calls.back()!=args||bank_entry_stack.back()!=a){
     bank_calls.push_back(args);bank_entry_stack.push_back(a);
     if(observe_bank_inputs){bank_matrices.push_back(snapshot(args[1],144));bank_reference_scale.push_back({get(args[2]),get(args[2]+4u),get(args[2]+8u),args[3]});}
    }
   }
  }
  if(after_write)after_write(a,b);
 }
 void phase_word(Snapshot& phase,U a,U value){put(a,value);std::memcpy(phase.stack.data()+a-stack_begin,&value,4);}
 void incoming(Abi& abi,U sp,U ecx){
  for(auto item:std::array<std::pair<Reg,U>,6>{{{Reg::Ebp,saved_bp},{Reg::Ebx,saved_bx},{Reg::Edi,saved_di},{Reg::Esi,saved_si},{Reg::Ecx,ecx},{Reg::Esp,sp}}})if(omit_initial!=item.first)abi.define_register(item.first,item.second);
 }
 void run_first(U sp=F_CALLER){
  body_now=((sp-0x14u)&~15u)-0xE0u;bp_now=sp-8u;body_actual=body_now;bp_actual=bp_now;
  Abi abi(*this,{stack_begin,std::uint64_t(stack_begin)+stack_size,"authored first/selector actual CPU stack"},*this,0x46495253u);active=&abi;incoming(abi,sp,first_token);
  auto call=abi.begin_call(0x414A5D04u,5);if(alter)alter(call,abi);
  try{if(use_trace){++first_trace;fc::preparation_native_tests::first(call,abi,*this,first_graph,*this,trace);}else{++first_public;fc::prepare_candidate_primitive_banks_with_abi_baseline_ordinary(call,abi,*this,first_graph,*this);}
   last_full_eax=abi.reg(Reg::Eax).read();last_esp=abi.reg(Reg::Esp).read();last_fs=abi.exception_chain_head();++full_returns;if(on_exit)on_exit(abi);
  }catch(...){preparation_rows.insert(trace.begin(),trace.end());if(on_failure)on_failure(abi);active=nullptr;throw;}preparation_rows.insert(trace.begin(),trace.end());active=nullptr;
 }
 void run_selector(U sp=V_CALLER){
  body_now=sp-0x2Cu;body_actual=body_now;bp_actual=saved_bp;
  Abi abi(*this,{stack_begin,std::uint64_t(stack_begin)+stack_size,"authored selector actual CPU stack"},*this,0x53454C45u);active=&abi;incoming(abi,sp,selected_token);
  abi.reg(Reg::Esp)-=8u;const std::array<U,2>args{selector_index,selector_option};abi.write_stack_bytes(abi.reg(Reg::Esp).read(),std::bit_cast<std::array<std::uint8_t,8>>(args));
  auto call=abi.begin_call(0x4148C173u,5);if(alter)alter(call,abi);
  try{if(use_trace){++selector_trace;fc::preparation_native_tests::selector(call,abi,*this,history_graph,*this,trace);}else{++selector_public;fc::select_candidate_preparation_matrix_bank_with_abi_baseline_ordinary(call,abi,*this,history_graph,*this);}
   last_full_eax=abi.reg(Reg::Eax).read();last_esp=abi.reg(Reg::Esp).read();last_fs=abi.exception_chain_head();++full_returns;if(on_exit)on_exit(abi);
  }catch(...){preparation_rows.insert(trace.begin(),trace.end());if(on_failure)on_failure(abi);active=nullptr;throw;}preparation_rows.insert(trace.begin(),trace.end());active=nullptr;
 }
 bool reached(U va)const{return std::find(trace.begin(),trace.end(),va)!=trace.end();}
};
[[maybe_unused]] void write_preparation_coverage(const char* name){
 std::ofstream out(name);out<<"{\"first_public\":"<<first_public<<",\"first_trace\":"<<first_trace<<",\"selector_public\":"<<selector_public<<",\"selector_trace\":"<<selector_trace<<",\"rows\":[";bool first=true;for(U va:preparation_rows){if(!first)out<<',';out<<va;first=false;}out<<"]}\n";
}
using PrepMatrix=std::array<float,12>;
[[maybe_unused]] float prep_plus(float a,float b){volatile float r=a+b;return r;}
[[maybe_unused]] float prep_minus(float a,float b){volatile float r=a-b;return r;}
[[maybe_unused]] float prep_times(float a,float b){volatile float r=a*b;return r;}
[[maybe_unused]] float prep_quotient(float a,float b){volatile float r=a/b;return r;}
[[maybe_unused]] std::array<U,20> preparation_bank_oracle(const PrepMatrix& b,const PrepMatrix& l,const std::array<float,6>& endpoints,
    const std::array<float,3>& origin,U scale,U radius,U index) {
    std::array<U,20> result{}; PrepMatrix r{};
    const float sc=number(scale); const bool alternate=std::isnan(sc)||sc<number(0x3F7FFFFEu)||sc>number(0x3F800001u);
    for(unsigned row=0;row<3;++row) for(unsigned lane=0;lane<4;++lane) {
        const float translation=lane==3?b[row*4+3]:0;
        const float x=prep_times(b[row*4],l[lane]);
        const float y=prep_times(b[row*4+1],l[4+lane]);
        const float z=prep_times(b[row*4+2],l[8+lane]);
        r[row*4+lane]=row<2?prep_plus(prep_plus(translation,x),prep_plus(z,y)):prep_plus(prep_plus(z,translation),prep_plus(y,x));
    }
    if(alternate) {
        const float reciprocal=prep_quotient(1,sc);
        for(unsigned row=0;row<3;++row) {
            r[row*4+3]=prep_plus(prep_times(prep_minus(r[row*4+3],origin[row]),reciprocal),origin[row]);
            for(unsigned lane=0;lane<3;++lane) r[row*4+lane]=prep_times(r[row*4+lane],reciprocal);
        }
    }
    for(unsigned i=0;i<12;++i) result[i]=bits(r[i]);
    const float radius_value=number(radius); const bool transformed=std::isnan(radius_value)||radius_value>0;
    for(unsigned row=0;row<3;++row) {
        if(!transformed) { result[12+row]=bits(endpoints[row]); result[15+row]=bits(endpoints[3+row]); continue; }
        const float x=prep_times(endpoints[0],r[row*4]);
        const float y=prep_times(endpoints[1],r[row*4+1]);
        const float z=prep_times(endpoints[2],r[row*4+2]);
        result[12+row]=bits(alternate?prep_plus(prep_plus(y,r[row*4+3]),prep_plus(z,x)):prep_plus(prep_plus(z,r[row*4+3]),prep_plus(y,x)));
        const float maximum_x=alternate?prep_times(endpoints[3],r[row*4]):prep_times(r[row*4],endpoints[3]);
        result[15+row]=bits(prep_plus(prep_plus(maximum_x,r[row*4+3]),prep_plus(prep_times(r[row*4+2],endpoints[5]),prep_times(r[row*4+1],endpoints[4]))));
    }
    result[18]=radius; result[19]=index; return result;
}

}
