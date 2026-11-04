#pragma once
#include "fc/candidate_feedback_query_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_context_generator.hpp"
#include <algorithm>
#include <array>
#include <functional>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <vector>
namespace fc::query_tests {
void traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,
    CandidateNativeConditionState&,CandidateEntryCollectionEffects&,CandidateFeedbackQueryNativeEffects&,
    WrapperInstructionOperands&,std::vector<std::uint32_t>&);
}
namespace query_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Field=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;
using Entry=fc::CandidateNativePrimitiveEntry;using FpView=fc::CandidateNativeFpReadView;
constexpr U All=0x8D5;
inline std::size_t checks{},public_entries{},trace_entries{};
inline std::set<U> rows;
inline void check(bool value,const char* reason){++checks;if(!value)throw std::runtime_error(reason);}
struct Failure final:std::runtime_error{Failure():std::runtime_error("authored reached query input/effect failure") {}};
template<class E=std::exception,class Fn>void rejected(Fn&& fn){bool seen=false;try{fn();}catch(const E&){seen=true;}check(seen,"expected reached failure");}
inline U word(std::span<const std::uint8_t> b){check(b.size()==4,"fixture exact DWORD");U v{};for(U i=0;i<4;++i)v|=U(b[i])<<(i*8u);return v;}
inline std::array<std::uint8_t,4> bytes(U v){std::array<std::uint8_t,4> b{};for(U i=0;i<4;++i)b[i]=static_cast<std::uint8_t>(v>>(8u*i));return b;}
struct Region{U address;std::vector<std::uint8_t> bytes;};
struct Event{U address,width,occurrence;bool operator==(const Event&)const=default;};
struct Backing final:fc::CandidateStorageEffects {
    std::vector<Region> regions{{0,std::vector<std::uint8_t>(0x10000,0xA5)},
        {0x40000,std::vector<std::uint8_t>(0x60000,0xA5)},
        {0x42262700,std::vector<std::uint8_t>(0x100,0xA5)},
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
struct Common final:fc::CandidateEntryCollectionEffects {
    U page=0x80000u;U calls{},other{};bool missing{};
    fc::CandidateCollectionCallFrame frame_for_call(U,U,U)override{++other;throw Failure{};}
    U thread_epoch(U)override{++other;throw Failure{};}
    U peb_object()override{++calls;if(missing)throw Failure{};return page;}
    U actor_index_virtual28(U)override{++other;throw Failure{};}
    U integer_virtual34(U)override{++other;throw Failure{};}
    U float_virtual30_return_bits(U)override{++other;throw Failure{};}
    U context_41343b20(U)override{++other;throw Failure{};}
    U history_index_413341e0(U,U)override{++other;throw Failure{};}
    U history_4135f0e0(U,U)override{++other;throw Failure{};}
    U fallback_414f2d80_eax()override{++other;throw Failure{};}
    void format_41bc0660(U,U,U,U)override{++other;throw Failure{};}
    void fill_4200cf20(U,std::uint8_t,U)override{++other;throw Failure{};}
};
struct Operands final:fc::WrapperInstructionOperands {
    U value=0x60000;bool missing{};std::vector<U> calls;
    U instruction_operand_word(U cell)override{calls.push_back(cell);if(missing)throw Failure{};return value;}
};
struct Case;
struct Effects final:fc::CandidateFeedbackQueryNativeEffects {
    Case& c;explicit Effects(Case& c):c(c){}
    void virtual28_from_target(const Entry&,const FpView&,U,U)override;
    void virtual20_from_target(const Entry&,const FpView&,U,U)override;
};
struct Record {U site,pre,entry,table,target,receiver,index,output;};
struct Case {
    static constexpr U cookie=0xC39A6271u,object=0x40000,table1=0x50000,engine=0x60000,table2=0x70000;
    static constexpr U target1=0x28ABCDEFu,target2=0x20FEDCBAu,old_di=0xD1D2D3D4u,old_si=0x51525354u;
    Backing storage;CpuInputs inputs;FpInputs fp_inputs;bool trace;U q,p,t,output;
    fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
    Common common;Operands operands;Effects effects;fc::CandidateNativeCallBoundary call;
    Phase first,second;U expected_receiver1=object+8,expected_receiver2=engine,expected_table1=table1,expected_table2=table2;
    U expected_target1=target1,expected_target2=target2;bool observe_fp{};std::vector<Record> calls;
    std::vector<U> reached;std::optional<fc::CandidateNativeDeferredWord> held_entry_di;
    std::function<void(Case&,const Entry&)> on_first,on_second;
    explicit Case(bool trace,U q=0x3000,bool wrap=false,bool direct_argument=false,U missing_entry_mask=0)
        :inputs(storage),fp_inputs(inputs),trace(trace),q(q),p(q-8),t(q-0x1C),output(q+8),
        cpu(storage,wrap?fc::CandidateNativeStackBounds{0,W(1)<<32,"authored complete sparse32bit stack"}:fc::CandidateNativeStackBounds{0x1000,0x9000,"authored query full physical stack"},inputs,0x74000000ull+q),
        fp(fp_inputs,0x74000000ull+q),flags(0x74000000ull+q),effects(*this){
        storage.put(0x42262700,cookie);storage.put(common.page+0xA8,0x20);
        for(U d:std::array<U,4>{0xA4,0xB8,0xBC,0x64})storage.put(common.page+d,0);
        storage.put(object+8,table1);storage.put(table1+0x28,target1);storage.put(engine,table2);storage.put(table2+0x20,target2);
        cpu.define_register(R::Esp,direct_argument?q-4:q);
        if(!(missing_entry_mask&1u))cpu.define_register(R::Edi,old_di);
        if(!(missing_entry_mask&2u))cpu.define_register(R::Esi,old_si);
        if(!(missing_entry_mask&4u))cpu.define_register(R::Ecx,object);
        if(direct_argument)storage.put(q-4,output);else cpu.push_word(output);
        call=cpu.begin_call(0x414AB5F6,5);storage.clear();
        for(U i=0;i<8;++i){first.gp[i]=0xF1000000u+i;second.gp[i]=0xF2000000u+i;}
        first.gp[static_cast<U>(R::Esp)]=t;first.gp[static_cast<U>(R::Esi)]=output;first.gp[static_cast<U>(R::Edi)]=engine;first.gp[static_cast<U>(R::Eax)]=0x76543210;
        second.gp[static_cast<U>(R::Esp)]=t;second.gp[static_cast<U>(R::Esi)]=0x31415926;
        first.fs=0xF100F500;second.fs=0xF200F500;first.fp_word=0xA1B2C3D4;second.fp_word=0x91827364;
    }
    void capture(const Entry& entry,const Phase& desired){
        Phase snap=desired;snap.image=storage.regions;inputs.phases.emplace(entry.native().call.phase.ordinal,std::move(snap));
    }
    void method(bool second_call,const Entry& entry,const FpView& incoming,U table,U target){
        const auto& native=entry.native();const auto& entered=native.call;const U site=second_call?0x41B72AD1u:0x41B72AC8u;
        check(entered.instruction==site&&entered.return_eip==site+3,"exact issued three-byte virtual CALL");
        check(table==(second_call?expected_table2:expected_table1)&&target==(second_call?expected_target2:expected_target1),"actual captured table/target, never source-side rederived");
        const U receiver=entry.reg(R::Ecx).read();check(receiver==(second_call?expected_receiver2:expected_receiver1),"actual current virtual receiver");
        check(word(entry.stack_bytes(entered.entry_esp,4))==entered.return_eip,"actual CALL word visible to primitive");
        U index{},pointer{};
        if(second_call){index=word(entry.stack_bytes(entered.entry_esp+4,4));pointer=word(entry.stack_bytes(entered.entry_esp+8,4));
            check(index==*first.gp[static_cast<U>(R::Eax)]&&pointer==*first.gp[static_cast<U>(R::Esi)],"physical result/output PUSH order");}
        else held_entry_di.emplace(entry.reg(R::Edi));
        if(observe_fp){const auto b=incoming.read_field({Field::XmmRegister,0},0,4);check(word({b.bytes.data(),b.size})==(second_call?first.fp_word:fp_inputs.initial),"immutable incoming FP follows exact previous phase");}
        calls.push_back({site,entered.pre_call_esp,entered.entry_esp,table,target,receiver,index,pointer});
        if(second_call){
            const std::array<std::uint8_t,1> value{0x73};native.storage.write_bytes(pointer+0x13C,value);
            if(on_second)on_second(*this,entry);capture(entry,second);
        }else{if(on_first)on_first(*this,entry);capture(entry,first);}
    }
    void run(){
        try{
            if(trace){++trace_entries;fc::query_tests::traced(call,cpu,fp,flags,common,effects,operands,reached);}
            else{++public_entries;fc::query_candidate_feedback_with_abi_baseline_ordinary(call,cpu,fp,flags,common,effects,operands);}
        }catch(...){rows.insert(reached.begin(),reached.end());throw;}
        rows.insert(reached.begin(),reached.end());
    }
    void normal(){
        check(calls.size()==2,"both actual external primitive occurrences reached");check(cpu.reg(R::Esp).read()==q,"actual RET4 consumes caller argument");
        check(cpu.reg(R::Esi).read()==old_si&&cpu.reg(R::Edi).read()==old_di,"physical saves restored by actual POPs");
        check(cpu.reg(R::Eax).read()==*second.gp[static_cast<U>(R::Esi)],"query EAX copies actual last returned SI before POP");
        check(common.calls==1&&common.other==0&&operands.calls==std::vector<U>{0x41B72A98u},"only pure reached hook/runtime acquisitions");
    }
    void poisoned(){
        rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{cpu.define_register(R::Eax,0);});
        const auto b=bytes(0);rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{fp.write_field({Field::XmmRegister,0},0,b);});
        rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{flags.apply({All,0,0});});
    }
};
inline void Effects::virtual28_from_target(const Entry& e,const FpView& f,U t,U v){c.method(false,e,f,t,v);}
inline void Effects::virtual20_from_target(const Entry& e,const FpView& f,U t,U v){c.method(true,e,f,t,v);}
inline void checked_put(const Entry& e,U address,U value){const auto b=bytes(value);e.native().storage.write_bytes(address,b);}
}
