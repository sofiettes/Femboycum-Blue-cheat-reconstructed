#pragma once
#include "fc/candidate_worker_leaves_native.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <vector>

namespace fc::worker_leaf_tests {
void traced_condition(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,std::vector<std::uint32_t>&);
void traced_member(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,std::vector<std::uint32_t>&);
}
namespace worker_leaf_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
inline std::size_t checks{},public_entries{},traced_entries{};
inline std::set<U> rows;
inline void check(bool value,const char* reason){++checks;if(!value)throw std::runtime_error(reason);}
struct Failure final:std::runtime_error{Failure():std::runtime_error("authored exact directional input failure") {}};
template<class E,class F>void caught(F&& f){bool seen=false;try{f();}catch(const E&){seen=true;}check(seen,"required reached failure");}
struct Region{U address;std::vector<std::uint8_t> bytes;};
struct Backing final:fc::CandidateStorageEffects {
    static constexpr U profile=0x60000000u,actor=0x70000155u;
    std::vector<Region> regions{{0,std::vector<std::uint8_t>(0x10000,0xA5)},
        {0x424F6300u,std::vector<std::uint8_t>(0x100,0xA5)},
        {0x4223F400u,std::vector<std::uint8_t>(0x100,0xA5)},
        {profile,std::vector<std::uint8_t>(0x1000,0xA5)},
        {0x70000000u,std::vector<std::uint8_t>(0x1000,0xA5)}};
    std::vector<std::pair<U,U>> reads,writes;
    std::map<U,U> occurrences;
    std::optional<std::pair<U,U>> missing,short_at;
    U short_count{};
    std::span<std::uint8_t> bind_bytes(U a,U n)override{
        for(auto& r:regions)if(W(a)>=r.address&&W(a)+n<=W(r.address)+r.bytes.size())return{r.bytes.data()+(a-r.address),n};
        throw Failure{};
    }
    std::span<const std::uint8_t> read_bytes(U a,U n)override{
        reads.emplace_back(a,n);const U occurrence=++occurrences[a];
        if(missing&&*missing==std::pair{a,occurrence})throw Failure{};
        auto bytes=bind_bytes(a,n);
        return short_at&&*short_at==std::pair{a,occurrence}?bytes.first(std::min(n,short_count)):bytes;
    }
    void write_bytes(U a,std::span<const std::uint8_t> bytes)override{
        writes.emplace_back(a,static_cast<U>(bytes.size()));auto target=bind_bytes(a,static_cast<U>(bytes.size()));std::copy(bytes.begin(),bytes.end(),target.begin());
    }
    U allocate_41da7b7c(U)override{throw Failure{};}
    void copy_4200c9a0(U,U,U)override{throw Failure{};}
    void dispose_41da7be5(U,U)override{throw Failure{};}
    void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    void put(U address,U value){auto b=bind_bytes(address,4);for(U i=0;i<4;++i)b[i]=static_cast<std::uint8_t>(value>>(i*8u));}
    void byte(U address,U value){bind_bytes(address,1)[0]=static_cast<std::uint8_t>(value);}
    U word(U address){U value{};auto b=bind_bytes(address,4);for(U i=0;i<4;++i)value|=U(b[i])<<(i*8u);return value;}
    void clear_log(){reads.clear();writes.clear();occurrences.clear();}
};
struct Inputs final:fc::CandidateNativeAbiInputs {
    std::optional<fc::CandidateNativeCallPhase> phase;
    std::map<R,U> values;
    std::vector<std::pair<fc::CandidateNativeCallPhase,R>> gp_reads;
    U fs_reads{},stack_reads{};
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase,U,U)override{++stack_reads;throw Failure{};}
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{
        gp_reads.emplace_back(p,r);if(!phase||p!=*phase||!values.contains(r))throw Failure{};return values.at(r);
    }
    U exception_chain_head_at_entry()override{++fs_reads;throw Failure{};}
    U exception_chain_head_after_call(fc::CandidateNativeCallPhase)override{++fs_reads;throw Failure{};}
};
// This is only an authored named formatter's supplied normal-return phase.
// It is not a success binding for either closed leaf or a parent algorithm.
inline void authored_formatter_normal_return(const fc::CandidateNativePrimitiveEntry& entry,Inputs& inputs){
    const auto& context=entry.native();check(context.call.instruction==0x4148C0D0u,"actual named formatter CALL identity for incoming metadata fixture");
    inputs.phase=context.call.phase;
}
struct Case {
    static constexpr U ax_seed=0xA1B2C3D4u,dx_seed=0xD00DFEEDu;
    Backing storage;Inputs inputs;bool trace,getter;U p;
    fc::CandidateNativeAbiState cpu;fc::CandidateNativeCallBoundary call;
    std::vector<U> reached;
    explicit Case(bool trace,bool getter=false,bool ax_known=true,bool deferred=false,U p=0x1800,
        fc::CandidateNativeStackBounds bounds={0x1700,0x1900,"authored actual stack envelope"})
        :trace(trace),getter(getter),p(p),cpu(storage,bounds,inputs,0xA000u+p){
        constexpr U a=Backing::actor,b=Backing::profile;
        storage.put(0x424F639Cu,b);storage.byte(0x4223F42Cu,0);
        storage.byte(b+0xC7E,0);storage.byte(b+0xC7C,0);storage.byte(b+0xC7D,0);
        storage.put(b+0xB48,a);storage.byte(b+0xB8E,0);storage.byte(b+0xB8C,1);storage.byte(b+0xB8D,1);
        storage.byte(a+0x18C,3);storage.put(a+0x190,2);storage.put(0xE960,0x12345678u);
        cpu.define_register(R::Esp,p);
        if(ax_known)cpu.define_register(R::Eax,ax_seed);
        if(getter)cpu.define_register(R::Ecx,0x5000);
        if(deferred){
            inputs.values={{R::Esp,p},{R::Eax,ax_seed},{R::Ecx,0x5000},{R::Edx,dx_seed}};
            const auto formatter=cpu.begin_call(0x4148C0D0u,5);
            {fc::CandidateNativePrimitiveEntry entry(formatter,cpu);authored_formatter_normal_return(entry,inputs);}
            cpu.complete_opaque_call(formatter);
        }
        call=cpu.begin_call(getter?0x414A8061u:0x414A72EEu,5);
        storage.clear_log();
    }
    void run(){
        auto invoke=[&]{
            if(trace){++traced_entries;if(getter)fc::worker_leaf_tests::traced_member(call,cpu,reached);else fc::worker_leaf_tests::traced_condition(call,cpu,reached);}
            else{++public_entries;if(getter)fc::candidate_actor_member_with_abi_ordinary(call,cpu);else fc::candidate_worker_condition_with_abi_ordinary(call,cpu);}
        };
        try{invoke();}catch(...){rows.insert(reached.begin(),reached.end());throw;}
        rows.insert(reached.begin(),reached.end());
    }
    void cleanup(){
        check(cpu.reg(R::Esp).read()==p,"actual plain RET advances current physical ESP by4 and cleans no arguments");
        check(storage.writes.empty(),"closed leaves add no memory writes beyond existing source CALL");
        check(storage.word(call.entry_esp)==call.return_eip,"actual issued source CALL word retained");
        check(inputs.fs_reads==0&&inputs.stack_reads==0,"no invented FS0 acquisition or opaque stack phase");
    }
    void condition(U ax,U cx,U dx){cleanup();check(cpu.reg(R::Eax).read()==ax,"actual full source EAX bits");check(cpu.reg(R::Ecx).read()==cx&&cpu.reg(R::Edx).read()==dx,"actual current source ECX/EDX outputs");}
};
} // namespace worker_leaf_fixture
