#pragma once
#include "candidate_entry_state_native_fixture.hpp"
#include "candidate_entry_state_native_constant_seeds.hpp"
#include "fc/candidate_entry_test_native.hpp"
#include "fc/candidate_entry_test.hpp"
#include "fc/candidate_context_history_native.hpp"
#include "fc/candidate_context_lookup_native.hpp"
#include "fc/candidate_context_generator.hpp"
#include "fc/candidate_history_time_native.hpp"
#include <set>
namespace {
using Abi=fc::CandidateNativeAbiState;using Reg=fc::CandidateNativeRegister;
using Word=fc::CandidateNativeDeferredWord;using Entry=fc::CandidateNativePrimitiveEntry;
using Boundary=fc::CandidateNativeCallBoundary;
struct NativeCase :Case,fc::CandidateNativeAbiInputs,fc::CandidateNativeLeafEffects,fc::CandidateEntryStateNativeData {
    static constexpr U stack_begin=0x9000000u,stack_size=0x20000u,S=0x9001000u,P=S+0x158u;
    static constexpr U saved_bx=0xB0B0B0B0u,saved_si=0x51515151u,saved_di=0xD1D1D1D1u,saved_bp=0xB5B5B5B5u,entry_fs=0xF0001234u;
    struct Snapshot {
        Boundary call;std::array<Word,8> gp;std::vector<std::uint8_t> stack;U fs;
        Snapshot(Abi& abi,Boundary c,U pop,std::vector<std::uint8_t> bytes)
            :call(c),gp{abi.reg(Reg::Ebx),abi.reg(Reg::Esi),abi.reg(Reg::Edi),abi.reg(Reg::Ebp),
                abi.reg(Reg::Esp),abi.reg(Reg::Eax),abi.reg(Reg::Ecx),abi.reg(Reg::Edx)},stack(std::move(bytes)),fs(0xF5000000u+U(c.phase.ordinal)){
            gp[4]=c.pre_call_esp+pop;
        }
    };
    Abi* active{};std::map<std::uint64_t,std::unique_ptr<Snapshot>> phases;
    std::vector<U> actual_sites,tls_sites;std::vector<std::pair<U,Reg>> gp_reads;std::vector<std::string> format_text;
    std::vector<std::array<U,3>> stack_reads;std::vector<std::pair<U,U>> live_reads;
    std::function<void(const Entry&)> before_actual;
    std::function<void(Snapshot&)> after_phase;
    std::function<void(Abi&)> on_exit,on_failure;
    std::function<void(U)> before_frame;
    std::optional<U> missing_stack,short_stack,missing_read,short_read;
    std::optional<std::pair<U,Reg>> missing_gp;
    bool allow_native_math=true,error_returns{};unsigned legacy_math{},legacy_abi_math{},error_calls{};
    U last_eax{},last_esp{},last_fs{};
    NativeCase(){seed_native_constants(*this);map(0x8300000u,0x100);map(0x8310000u,0x100);put(0x8300000u+28u,0x8310000u);put(0x8310008u,0);}
    std::span<const std::uint8_t> read_bytes(U token,U count)override{
        live_reads.emplace_back(token,count);
        if(missing_read&&std::uint64_t(token)<=*missing_read&&*missing_read<std::uint64_t(token)+count)
            throw fc::UnsupportedCandidateEntryStatePath("native fixture missing directional bytes");
        const auto bytes=Case::bind_bytes(token,count);
        return short_read&&token==*short_read?bytes.first(count-1u):bytes;
    }
    void write_bytes(U token,std::span<const std::uint8_t> captured)override{
        const auto target=Case::bind_bytes(token,U(captured.size()));std::memmove(target.data(),captured.data(),captured.size());
    }
    Frame frame_for_call(U callee,U site,U parent)override{
        frame_calls.push_back({callee,site,parent});if(before_frame)before_frame(callee);
        return{active->reg(Reg::Esp).read(),callee==0x41574070u?0u:active->reg(Reg::Ebp).read()};
    }
    U tls_array_word_for_fs2c_load(U site)override{tls_sites.push_back(site);return 0x8300000u;}
    U exception_chain_head_at_entry()override{return entry_fs;}
    U exception_chain_head_after_call(fc::CandidateNativeCallPhase phase)override{return phases.at(phase.ordinal)->fs;}
    U register_after_call(fc::CandidateNativeCallPhase phase,Reg reg)override{
        auto& snap=*phases.at(phase.ordinal);gp_reads.emplace_back(snap.call.instruction,reg);
        if(missing_gp==std::pair{snap.call.instruction,reg})throw fc::UnsupportedCandidateNativeAbiPath("missing actual returned GP");
        return snap.gp[static_cast<unsigned>(reg)].read();
    }
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase phase,U token,U count)override{
        auto& snap=*phases.at(phase.ordinal);stack_reads.push_back({snap.call.instruction,token,count});
        if(token<stack_begin||std::uint64_t(token)+count>std::uint64_t(stack_begin)+stack_size)
            throw fc::UnsupportedCandidateNativeAbiPath("captured stack outside fixture");
        if(missing_stack&&std::uint64_t(token)<=*missing_stack&&*missing_stack<std::uint64_t(token)+count)
            throw fc::UnsupportedCandidateNativeAbiPath("missing actual phase stack bytes");
        return std::span(snap.stack).subspan(token-stack_begin,count-(short_stack&&token==*short_stack?1u:0u));
    }
    U word(const Entry& entry,U token){const auto bytes=entry.stack_bytes(token,4);U value;std::memcpy(&value,bytes.data(),4);return value;}
    U arg(const Entry& entry,U index_value){return word(entry,entry.reg(Reg::Esp).read()+4u+index_value*4u);}
    void start(const Entry& entry){
        actual_sites.push_back(entry.native().call.instruction);
        check(word(entry,entry.reg(Reg::Esp).read())==entry.native().call.return_eip,"source CALL return word precedes actual primitive");
        check(&entry.native().storage==&active->storage(),"actual primitive uses checked shared aliases");
        if(before_actual)before_actual(entry);
    }
    void finish(const Entry& entry,U pop=0,std::optional<U> eax={}){
        const auto call=entry.native().call;
        auto snap=std::make_unique<Snapshot>(*active,call,pop,regions.at(stack_begin));
        if(eax)snap->gp[5]=*eax;
        if(after_phase)after_phase(*snap);
        phases.emplace(call.phase.ordinal,std::move(snap));
    }
    U integer_virtual34_from_target(const Entry& entry,U table_value,U target)override{
        start(entry);check(table_value==table&&target==get(table+0x34u),"captured actual convar table and target");
        check(entry.reg(Reg::Ecx).read()==engine,"actual convar incoming ECX");finish(entry,0,convar_result);return convar_result;
    }
    U actor_index_virtual28_from_target_with_native_entry(const Entry& entry,U table_value,U target)override{
        start(entry);virtuals.push_back({entry.reg(Reg::Ecx).read(),table_value,target});++index_calls;
        check(table_value==0x820000u&&target==0xABCDEF12u,"captured actual actor vtable and target");
        if(on_index)on_index();finish(entry,0,index);return index;
    }
    void format_41bc0660_with_native_entry(const Entry& entry)override{
        start(entry);format_calls.push_back({arg(entry,0),arg(entry,1),arg(entry,2),arg(entry,3)});
        const auto format=entry.native().storage.read_bytes(format_calls.back()[0],16);
        format_text.emplace_back(reinterpret_cast<const char*>(format.data()));
        if(on_format)on_format();finish(entry);
    }
    U native_math(const Entry& entry,bool cosine){
        if(!allow_native_math)return cosine?fc::CandidateEntryStateEffects::cos_42030390_binary32_with_native_entry(entry):
            fc::CandidateEntryStateEffects::sin_420338d0_binary32_with_native_entry(entry);
        start(entry);const auto bytes=entry.stack_bytes(entry.reg(Reg::Esp).read()+4u,8);double angle;
        std::memcpy(&angle,bytes.data(),8);trig_calls.emplace_back(cosine?'c':'s',angle);
        if(on_trig)on_trig();finish(entry,0,0xEA000000u+U(entry.native().call.phase.ordinal));
        return bits(static_cast<float>(cosine?std::cos(angle):std::sin(angle)));
    }
    U sin_420338d0_binary32_with_native_entry(const Entry& entry)override{return native_math(entry,false);}
    U cos_42030390_binary32_with_native_entry(const Entry& entry)override{return native_math(entry,true);}
    U sin_420338d0_binary32(double)override{++legacy_math;throw Failure{};}
    U cos_42030390_binary32(double)override{++legacy_math;throw Failure{};}
    U sin_420338d0_binary32_with_abi(double,const fc::CandidateNativePrimitiveCallContext&)override{++legacy_abi_math;throw Failure{};}
    U cos_42030390_binary32_with_abi(double,const fc::CandidateNativePrimitiveCallContext&)override{++legacy_abi_math;throw Failure{};}
    void index_error_41da8d0d_with_native_entry(const Entry& entry)override{
        start(entry);++error_calls;check(arg(entry,0)==0x42178811u,"complete failure3 pushes exact message token");
        if(!error_returns)throw Failure{};finish(entry);
    }
    U run(U call_site=0x41478D08u,U initial_sp=P+12u,U matrix_token=matrices,U mask=0x7FF00u,U state_token=state){
        Abi abi(*this,{stack_begin,std::uint64_t(stack_begin)+stack_size,"authored complete State/client CPU stack"},*this,0x53544154u);active=&abi;
        abi.define_register(Reg::Ebx,saved_bx);abi.define_register(Reg::Esi,saved_si);abi.define_register(Reg::Edi,saved_di);
        abi.define_register(Reg::Ebp,saved_bp);abi.define_register(Reg::Ecx,actor);abi.define_register(Reg::Esp,initial_sp);
        abi.push_word(state_token);abi.push_word(mask);abi.push_word(matrix_token);const auto call=abi.begin_call(call_site,5);
        try{fc::process_candidate_entry_matrices_with_abi_ordinary(call,0xCC000000u,abi,*this,*this,*this,*this);}
        catch(...){if(on_failure)on_failure(abi);active=nullptr;throw;}
        last_eax=abi.reg(Reg::Eax).read();last_esp=abi.reg(Reg::Esp).read();last_fs=abi.exception_chain_head();
        if(on_exit)on_exit(abi);active=nullptr;return last_eax;
    }
};
} // namespace
