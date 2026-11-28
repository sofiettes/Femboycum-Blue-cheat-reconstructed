#pragma once
#include "fc/candidate_resource_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <functional>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <vector>
namespace fc::resource_tests {
using Observer=std::function<void(std::uint32_t,CandidateNativeAbiState&,CandidateNativeConditionState&)>;
void traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,
 CandidateEntryStateNativeData&,CandidateResourceCrtNativeEffects&,WrapperInstructionOperands&,std::vector<std::uint32_t>&,Observer*);
}
namespace resource_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Field=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;
using Entry=fc::CandidateNativePrimitiveEntry;using FpView=fc::CandidateNativeFpReadView;
constexpr U All=0x8D5;
inline std::size_t checks{},public_entries{},trace_entries{};
inline std::set<U> rows;
inline void check(bool value,const char* reason){++checks;if(!value)throw std::runtime_error(reason);}
struct Failure final:std::runtime_error{Failure():std::runtime_error("authored reached resource input/effect failure") {}};
template<class E=std::exception,class Fn>void rejected(Fn&& fn){bool seen=false;try{fn();}catch(const E&){seen=true;}check(seen,"expected reached failure");}
inline U word(std::span<const std::uint8_t> b){check(b.size()==4,"fixture exact DWORD");U v{};for(U i=0;i<4;++i)v|=U(b[i])<<(i*8u);return v;}
inline std::array<std::uint8_t,4> bytes(U v){std::array<std::uint8_t,4> b{};for(U i=0;i<4;++i)b[i]=static_cast<std::uint8_t>(v>>(8u*i));return b;}
struct Region{U address;std::vector<std::uint8_t> bytes;};
struct Event{U address,width,occurrence;bool operator==(const Event&)const=default;};
struct Backing final:fc::CandidateStorageEffects {
    std::vector<Region> regions{{0,std::vector<std::uint8_t>(0x10000,0xA5)},
        {0x40000,std::vector<std::uint8_t>(0x60000,0xA5)},
        {0x42515000,std::vector<std::uint8_t>(0x10000,0xA5)},
        {0xFFFF0000u,std::vector<std::uint8_t>(0x10000,0xA5)}};
    std::vector<Event> reads,writes,phase_imports;std::optional<std::pair<U,U>> pending_phase_import;std::map<U,U> read_count,write_count;
    std::optional<std::pair<U,U>> missing_read,short_read,failed_write;
    U short_count{},write_prefix{};
    std::span<std::uint8_t> bind_bytes(U address,U count)override{
        for(auto& r:regions)if(W(address)>=r.address&&W(address)+count<=W(r.address)+r.bytes.size())return{r.bytes.data()+(address-r.address),count};
        throw Failure{};
    }
    std::span<const std::uint8_t> read_bytes(U address,U count)override{
        const U n=++read_count[address];reads.push_back({address,count,n});
        if(missing_read==std::pair{address,n})throw Failure{};
        const auto b=bind_bytes(address,count);return short_read==std::pair{address,n}?b.first(std::min(count,short_count)):b;
    }
    void write_bytes(U address,std::span<const std::uint8_t> value)override{
        if(pending_phase_import){
            const auto expected=*pending_phase_import;pending_phase_import.reset();
            check(expected==std::pair{address,static_cast<U>(value.size())},"ABI phase materialization writes exactly its captured run");
            phase_imports.push_back({address,static_cast<U>(value.size()),0});
            auto b=bind_bytes(address,static_cast<U>(value.size()));std::copy(value.begin(),value.end(),b.begin());return;
        }
        const U n=++write_count[address];writes.push_back({address,static_cast<U>(value.size()),n});
        auto b=bind_bytes(address,static_cast<U>(value.size()));
        if(failed_write==std::pair{address,n}){
            const U size=std::min(static_cast<U>(value.size()),write_prefix);std::copy_n(value.begin(),size,b.begin());throw Failure{};
        }
        std::copy(value.begin(),value.end(),b.begin());
    }
    U allocate_41da7b7c(U)override{throw Failure{};}
    void copy_4200c9a0(U,U,U)override{throw Failure{};}
    void dispose_41da7be5(U,U)override{throw Failure{};}
    void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    void put(U address,U v){const auto b=bytes(v);std::copy(b.begin(),b.end(),bind_bytes(address,4).begin());}
    void byte(U address,U v){bind_bytes(address,1)[0]=static_cast<std::uint8_t>(v);}
    U get(U address){return word(bind_bytes(address,4));}
    void clear(){reads.clear();writes.clear();read_count.clear();write_count.clear();}
};
struct Phase {
    std::array<std::optional<U>,8> gp{};std::vector<Region> image;U fs{},fp_word{};
};
struct CpuInputs final:fc::CandidateNativeAbiInputs {
    Backing& storage;explicit CpuInputs(Backing& storage):storage(storage){}
    std::map<W,Phase> phases;
    struct GpRead{W phase;R reg;};struct StackRead{W phase;U address,count;};
    std::vector<GpRead> gp_reads;std::vector<StackRead> stack_reads;std::vector<W> fs_reads;
    std::optional<std::pair<W,U>> missing_stack,short_stack;U short_count{};
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase phase,U address,U count)override{
        stack_reads.push_back({phase.ordinal,address,count});
        if(missing_stack==std::pair{phase.ordinal,address}||!phases.contains(phase.ordinal))throw Failure{};
        for(const auto& r:phases.at(phase.ordinal).image)if(W(address)>=r.address&&W(address)+count<=W(r.address)+r.bytes.size()){
            const U n=short_stack==std::pair{phase.ordinal,address}?std::min(count,short_count):count;
            if(n==count)storage.pending_phase_import=std::pair{address,count};
            return{r.bytes.data()+(address-r.address),n};
        }
        throw Failure{};
    }
    U register_after_call(fc::CandidateNativeCallPhase phase,R reg)override{
        gp_reads.push_back({phase.ordinal,reg});
        if(!phases.contains(phase.ordinal)||!phases.at(phase.ordinal).gp[static_cast<U>(reg)])throw Failure{};
        return*phases.at(phase.ordinal).gp[static_cast<U>(reg)];
    }
    U exception_chain_head_at_entry()override{fs_reads.push_back(0);throw Failure{};}
    U exception_chain_head_after_call(fc::CandidateNativeCallPhase phase)override{
        fs_reads.push_back(phase.ordinal);if(!phases.contains(phase.ordinal))throw Failure{};return phases.at(phase.ordinal).fs;
    }
};
struct FpInputs final:fc::CandidateNativeFpInputs {
    CpuInputs& cpu;struct Read{W phase;Key key;U offset,count;};std::vector<Read> reads;
    std::array<std::uint8_t,4> scratch{};U initial=0x11223344u;
    explicit FpInputs(CpuInputs& c):cpu(c){}
    std::span<const std::uint8_t> get(W phase,Key key,U offset,U count){
        reads.push_back({phase,key,offset,count});
        if(key.field!=Field::XmmRegister||key.index!=0||offset!=0||count!=4)throw Failure{};
        if(phase&&!cpu.phases.contains(phase))throw Failure{};
        scratch=bytes(phase?cpu.phases.at(phase).fp_word:initial);return scratch;
    }
    std::span<const std::uint8_t> bytes_at_entry(Key key,U offset,U count)override{return get(0,key,offset,count);}
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase phase,Key key,U offset,U count)override{return get(phase.ordinal,key,offset,count);}
};
struct Data final:fc::CandidateEntryStateNativeData {
 U value=0x40000;bool missing{};std::vector<U> calls;
 U tls_array_word_for_fs2c_load(U site)override{calls.push_back(site);if(missing)throw Failure{};return value;}
};
struct Operands final:fc::WrapperInstructionOperands {
 U value=0x60000;bool missing{};std::vector<U> calls;
 U instruction_operand_word(U cell)override{calls.push_back(cell);if(missing)throw Failure{};return value;}
};
struct Case;
struct Effects final:fc::CandidateResourceCrtNativeEffects {
 Case& c;explicit Effects(Case& c):c(c){}
 void thread_header_41da7c6a(const Entry&,const FpView&)override;
 void thread_footer_41da7ce4(const Entry&,const FpView&)override;
};
struct Record{U site,entry,argument;};
struct Case {
 static constexpr U guard=0x42515CE0,index=0x42518540,cache=0x42515C80,array=0x40000,block=0x50000,A=0x60000,Bptr=0x70000,Cptr=0x71000;
 static constexpr U initial_eax=0x12345678,result=0x33445566;
 Backing storage;CpuInputs inputs;FpInputs fp_inputs;bool trace,cold;U q,s,t;
 fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
 Data data;Operands operands;Effects effects;fc::CandidateNativeCallBoundary parent;
 Phase first,second;std::vector<Record> calls;std::vector<U> reached;bool skip{},observe_fp{},observe_ecx{};
 std::function<void(Case&,const Entry&)> on_first,on_second;
 std::optional<fc::CandidateNativeDeferredWord> held_ecx;
 fc::resource_tests::Observer observer;
 explicit Case(bool trace,bool cold=true,U q=0x3000,bool wrap=false,bool missing_eax=false)
  :inputs(storage),fp_inputs(inputs),trace(trace),cold(cold),q(q),s(q-4),t(q-8),
   cpu(storage,wrap?fc::CandidateNativeStackBounds{0,W(1)<<32,"authored complete sparse stack"}:fc::CandidateNativeStackBounds{0x1000,0x9000,"resource full reached stack envelope"},inputs,0x53000000ull+q),
   fp(fp_inputs,0x53000000ull+q),flags(0x53000000ull+q),effects(*this){
  cpu.define_register(R::Esp,q);if(!missing_eax)cpu.define_register(R::Eax,initial_eax);
  parent=cpu.begin_call(0x41370DF6,5);
  storage.put(guard,cold?1u:0u);storage.put(index,3);storage.put(array+12,block);storage.put(block+8,0);
  storage.put(cache,Bptr);storage.put(A,Bptr);storage.put(Bptr,result);storage.put(Cptr,0x99887766);
  first.gp[static_cast<U>(R::Esp)]=t-4;second.gp[static_cast<U>(R::Esp)]=t-4;
  first.fs=0xF100F500;second.fs=0xF200F500;first.fp_word=0xA1B2C3D4;second.fp_word=0x91827364;
  storage.clear();
 }
 void capture(const Entry& e,const Phase& value){Phase snap=value;snap.image=storage.regions;inputs.phases.emplace(e.native().call.phase.ordinal,std::move(snap));}
 void method(bool footer,const Entry& e,const FpView& f){
  const auto call=e.native().call;const U site=footer?0x41B6C6EAu:0x41B6C6A4u;
  check(call.instruction==site&&call.return_eip==site+5,"two exact five-byte direct CRT calls");
  check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"physical CRT CALL return word visible");
  const U argument=word(e.stack_bytes(call.entry_esp+4,4));check(argument==guard,"guard formal at actual entryESP+4");
  if(observe_ecx){check(e.reg(R::Ecx).read()==(footer?*first.gp[static_cast<U>(R::Ecx)]:block),"entry ECX follows actual TLS/header-returned metadata");if(!footer)held_ecx.emplace(e.reg(R::Ecx));}
  if(observe_fp){const auto b=f.read_field({Field::XmmRegister,0},0,4);check(word({b.bytes.data(),b.size})==(footer?first.fp_word:fp_inputs.initial),"CRT immutable FP view uses exact entry phase");}
  calls.push_back({site,call.entry_esp,argument});
  if(footer){if(on_second)on_second(*this,e);capture(e,second);}
  else{const auto b=bytes(skip?0u:0xFFFFFFFFu);e.native().storage.write_bytes(guard,b);if(on_first)on_first(*this,e);capture(e,first);}
 }
 void run(fc::CandidateNativeFpState* other_fp=nullptr,fc::CandidateNativeConditionState* other_flags=nullptr){
  auto& f=other_fp?*other_fp:fp;auto& c=other_flags?*other_flags:flags;
  try{if(trace){++trace_entries;fc::resource_tests::traced(parent,cpu,f,c,data,effects,operands,reached,observer?&observer:nullptr);}
   else{++public_entries;fc::acquire_resource_41b6c670_with_abi_baseline_ordinary(parent,cpu,f,c,data,effects,operands);}}
  catch(...){rows.insert(reached.begin(),reached.end());throw;}rows.insert(reached.begin(),reached.end());
 }
 void normal(U expected=result){
  check(cpu.reg(R::Esp).read()==q,"plain RET uses actual physical return word");check(cpu.reg(R::Eax).read()==expected,"resource result comes from real final dereference/null source");
  check(cpu.reg(R::Ecx).read()==(cold&&!skip?operands.value:initial_eax),"POP ECX consumes actual current saved/scratch slot");
  check(calls.size()==(cold?(skip?1u:2u):0u),"only actual reached CRT calls invoked");check(data.calls==std::vector<U>{0x41B6C67Cu},"pure TLS acquired at its reached instruction only");
  check(operands.calls==(cold&&!skip?std::vector<U>{0x41B6C6B6u}:std::vector<U>{}),"runtime operand acquired only on initializer edge");
 }
 void poisoned(){rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{cpu.define_register(R::Eax,0);});const auto b=bytes(0);rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{fp.write_field({Field::XmmRegister,0},0,b);});rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{flags.apply({All,0,0});});}
};
inline void Effects::thread_header_41da7c6a(const Entry& e,const FpView& f){c.method(false,e,f);}
inline void Effects::thread_footer_41da7ce4(const Entry& e,const FpView& f){c.method(true,e,f);}
inline void checked_put(const Entry& e,U address,U value){const auto b=bytes(value);e.native().storage.write_bytes(address,b);}
inline bool requested(const Case& c,W phase,R reg){return std::any_of(c.inputs.gp_reads.begin(),c.inputs.gp_reads.end(),[&](auto r){return r.phase==phase&&r.reg==reg;});}
}
