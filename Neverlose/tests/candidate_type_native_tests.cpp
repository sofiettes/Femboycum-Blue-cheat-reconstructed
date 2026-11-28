#include "fc/candidate_eligibility_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <iostream>
#include <optional>
#include <set>
#include <vector>

namespace fc::type_native_tests {
void traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateEntryStateNativeData&,std::vector<std::uint32_t>&);
}
namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
std::size_t checks{},public_entries{},traced_entries{};
std::set<U> rows;
void check(bool value,const char* reason){++checks;if(!value)throw std::runtime_error(reason);}
struct Failure final : std::runtime_error {Failure():std::runtime_error("authored exact input failure") {}};
template<class E,class F>void caught(F&& f){bool seen=false;try{f();}catch(const E&){seen=true;}check(seen,"required reached failure type");}
struct Region{U start;std::vector<std::uint8_t> bytes;};
struct Backing final:fc::CandidateStorageEffects {
    std::vector<Region> regions{{0x1000,std::vector<std::uint8_t>(0x2000,0xA5)},
        {0x6000,std::vector<std::uint8_t>(0x2000,0xA5)},
        {0x42515C00,std::vector<std::uint8_t>(0x400,0xA5)},
        {0x42518500,std::vector<std::uint8_t>(0x100,0xA5)}};
    std::vector<std::pair<U,U>> reads,writes;
    std::set<U> written;
    std::optional<U> missing_read,short_read,missing_write;
    std::optional<std::pair<U,U>> partial_write;
    bool write_only_fresh_frame{};U caller{};
    std::span<std::uint8_t> bind_bytes(U a,U n)override{
        for(auto& r:regions)if(W(a)>=r.start&&W(a)+n<=W(r.start)+r.bytes.size())return{r.bytes.data()+(a-r.start),n};
        throw Failure{};
    }
    std::span<const std::uint8_t> read_bytes(U a,U n)override{
        reads.emplace_back(a,n);if(missing_read&&a==*missing_read)throw Failure{};
        if(write_only_fresh_frame)for(U i=0;i<n;++i)if(U(a+i-(caller-0x28u))<0x28u&&!written.contains(a+i))throw Failure{};
        auto bytes=bind_bytes(a,n);return short_read&&a==*short_read&&n?bytes.first(n-1):bytes;
    }
    void write_bytes(U a,std::span<const std::uint8_t> bytes)override{
        const U n=static_cast<U>(bytes.size());writes.emplace_back(a,n);
        if(missing_write&&a==*missing_write)throw Failure{};
        const U done=partial_write&&a==partial_write->first?std::min(n,partial_write->second):n;
        auto target=bind_bytes(a,n);std::copy_n(bytes.begin(),done,target.begin());
        for(U i=0;i<done;++i)written.insert(a+i);
        if(done!=n)throw Failure{};
    }
    U allocate_41da7b7c(U)override{throw Failure{};}
    void copy_4200c9a0(U,U,U)override{throw Failure{};}
    void dispose_41da7be5(U,U)override{throw Failure{};}
    void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    void put(U a,U value){auto bytes=bind_bytes(a,4);std::memcpy(bytes.data(),&value,4);}
    U word(U a){U value{};auto bytes=bind_bytes(a,4);std::memcpy(&value,bytes.data(),4);return value;}
};
struct Inputs final:fc::CandidateNativeAbiInputs {
    U fs=0xBEEFC0DEu;U fs_reads{},phase_reads{};bool missing_fs{};
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase,U,U)override{++phase_reads;throw Failure{};}
    U register_after_call(fc::CandidateNativeCallPhase,R)override{++phase_reads;throw Failure{};}
    U exception_chain_head_at_entry()override{++fs_reads;if(missing_fs)throw Failure{};return fs;}
    U exception_chain_head_after_call(fc::CandidateNativeCallPhase)override{++phase_reads;throw Failure{};}
};
struct Data final:fc::CandidateEntryStateNativeData {
    U calls{};bool fail{};
    U tls_array_word_for_fs2c_load(U va)override{++calls;check(va==0x41B7097Au,"actual per-occurrence FS2C identity");if(fail)throw Failure{};return 0x6000;}
};
struct Case {
    static constexpr U bp_seed=0xB1B10001u,bx_seed=0xB2B20002u,di_seed=0xD1D10003u,si_seed=0x51510004u;
    Backing storage;Inputs inputs;Data data;U p;bool trace;
    fc::CandidateNativeAbiState cpu;fc::CandidateNativeCallBoundary call;
    std::vector<U> reached;
    explicit Case(bool trace,U p=0x1800,fc::CandidateNativeStackBounds bounds={0,W(1)<<32,{}},std::optional<R> omitted={})
        :p(p),trace(trace),cpu(storage,bounds,inputs,0x7100u+p){
        storage.caller=p;
        if(p<0x1000||p>0xFFFFFE00u){
            storage.regions.push_back({0,std::vector<std::uint8_t>(0x200,0xA5)});
            storage.regions.push_back({0xFFFFFE00u,std::vector<std::uint8_t>(0x200,0xA5)});
        }
        storage.put(0x42515D58u,0);storage.put(0x42518540u,8);
        storage.put(0x6020,0x7000);storage.put(0x7008,0);storage.put(0x42515CC4u,0x40);
        cpu.define_register(R::Esp,p);
        if(omitted!=R::Ebp)cpu.define_register(R::Ebp,bp_seed);
        if(omitted!=R::Ebx)cpu.define_register(R::Ebx,bx_seed);
        if(omitted!=R::Edi)cpu.define_register(R::Edi,di_seed);
        if(omitted!=R::Esi)cpu.define_register(R::Esi,si_seed);
        if(omitted!=R::Ecx)cpu.define_register(R::Ecx,0x1000);
        call=cpu.begin_call(0x414A71E1u,5);
    }
    void run(){
        auto invoke=[&]{if(trace){++traced_entries;fc::type_native_tests::traced(call,cpu,data,reached);}else{++public_entries;fc::candidate_type_object_with_abi_baseline_ordinary(call,cpu,data);}};
        try{invoke();}catch(...){rows.insert(reached.begin(),reached.end());throw;}
        rows.insert(reached.begin(),reached.end());
    }
    void outcome(U expected){
        check(cpu.reg(R::Eax).read()==expected,"actual full EAX type token");
        check(cpu.reg(R::Esp).read()==p,"plain RET restores actual pre-CALL ESP");
        check(cpu.reg(R::Ebp).read()==bp_seed&&cpu.reg(R::Ebx).read()==bx_seed&&cpu.reg(R::Edi).read()==di_seed&&cpu.reg(R::Esi).read()==si_seed,"four actual saved GP DWORDs restored");
        check(cpu.reg(R::Ecx).read()==0x7000&&cpu.reg(R::Edx).read()==0x6000,"actual TLS GP clobbers retained");
        check(cpu.exception_chain_head()==inputs.fs&&inputs.fs_reads==1,"source saved-head restoration with one incoming acquisition");
        check(storage.word(p-0x24u)==p-0x28u&&storage.word(p-0x18u)==0xFFFFFFFFu&&storage.word(p-0x1Cu)==0x41B70580u&&storage.word(p-0x20u)==inputs.fs,"actual own source frame publications");
        check(storage.word(p-4u)==0x414A71E6u&&data.calls==1&&inputs.phase_reads==0,"actual CALL and no invented opaque return phase");
    }
};
void source_and_numeric_domains(bool trace){
    struct Sample{U entity,offset,expected;};
    constexpr std::array<Sample,8> samples{{{0,0,1},{1,0,1},{0x1000,0x40,0x1041},
        {0xFFFFFFF0u,0x30,0x21},{0xFFFFFFFFu,1,0},{0x80000000u,0x80000000u,1},
        {0x12345678u,0x10,0x12345689u},{0,0xFFFFFFFFu,0}}};
    for(auto s:samples){Case f(trace);f.cpu.define_register(R::Ecx,s.entity);f.storage.put(0x42515CC4u,s.offset);f.run();f.outcome(s.expected);}
    for(U p:std::array<U,4>{0u,4u,0x18u,0xFFFFFFF0u}){Case f(trace,p);f.run();f.outcome(0x1041);}
}
void signed_epoch_and_cold_prefix(bool trace){
    struct Epoch{U cached,current;bool warm;};
    constexpr std::array<Epoch,7> epochs{{{0,0,true},{0x80000000u,0,true},{0x7FFFFFFFu,0x80000000u,false},
        {0xFFFFFFFFu,0,true},{0,0xFFFFFFFFu,false},{0x7FFFFFFFu,0x7FFFFFFFu,true},{1,0,false}}};
    for(auto e:epochs){Case f(trace);f.storage.put(0x42515D58u,e.cached);f.storage.put(0x7008,e.current);
        if(e.warm){f.run();f.outcome(0x1041);}else{
            caught<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run();});
            check(f.cpu.reg(R::Esp).read()==f.p-0x28u&&f.cpu.exception_chain_head()==f.p-0x20u,"cold branch retains actual frame and installed FS0");
            check(f.cpu.reg(R::Eax).read()==e.cached&&f.cpu.reg(R::Ecx).read()==0x7000&&f.cpu.reg(R::Edx).read()==0x6000,"cold branch retains exact reached GP");
            check(std::none_of(f.storage.reads.begin(),f.storage.reads.end(),[](auto x){return x.first==0x42515CC4u;}),"cold branch does not acquire property offset");
            if(trace)check(f.reached.back()==0x41B7098Au,"cold successor fails at reached JG");
        }
    }
}
void reached_saved_GP_and_entry(bool trace){
    constexpr std::array<R,4> saved{R::Ebp,R::Ebx,R::Edi,R::Esi};
    for(U i=0;i<saved.size();++i){Case f(trace,0x1800,{0,W(1)<<32,{}},saved[i]);
        f.storage.writes.clear();caught<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run();});
        check(f.cpu.reg(R::Esp).read()==f.p-4u-i*4u&&f.storage.writes.size()==i,"missing saved GP stops before failed PUSH changes ESP/backing");
        check(f.inputs.fs_reads==0&&f.data.calls==0,"missing save acquires no later FS/TLS inputs");
    }
    Case malformed(trace);malformed.call.instruction+=1;
    caught<fc::UnsupportedCandidateNativeAbiPath>([&]{malformed.run();});
    check(malformed.storage.writes.size()==1&&malformed.inputs.fs_reads==0,"foreign issued identity fails before own writes");
    Case sp(trace);sp.cpu.define_register(R::Esp,sp.call.entry_esp-4);
    caught<fc::UnsupportedCandidateNativeAbiPath>([&]{sp.run();});
    check(sp.storage.writes.size()==1&&sp.inputs.fs_reads==0,"entry ESP mismatch fails before first own PUSH");
    Case entity(trace,0x1800,{0,W(1)<<32,{}},R::Ecx);caught<fc::UnsupportedCandidateNativeAbiPath>([&]{entity.run();});
    check(entity.data.calls==1&&entity.cpu.exception_chain_head()==entity.p-0x20u,"missing entity metadata is acquired after TLS at actual OR consumer");
    check(std::none_of(entity.storage.reads.begin(),entity.storage.reads.end(),[](auto x){return x.first==0x42515CC4u;}),"missing entity stops before offset load");
    if(trace)check(entity.reached.back()==0x41B7098Cu,"deferred entity first consumed by OR ESI,1");
}
void input_read_prefixes(bool trace){
    for(U token:std::array<U,6>{0x42515D58u,0x42518540u,0x6020u,0x7008u,0x42515CC4u,0x17E0u}){
        Case f(trace);f.storage.missing_read=token;caught<Failure>([&]{f.run();});
        check(f.cpu.reg(R::Esp).read()==f.p-0x28u&&f.cpu.exception_chain_head()==f.p-0x20u,"missing input retains source prologue/installed chain");
        check(f.storage.word(f.p-0x20u)==f.inputs.fs&&f.storage.word(f.p-0x1Cu)==0x41B70580u,"missing input retains saved FS0/handler bytes");
    }
    for(U token:std::array<U,3>{0x42515D58u,0x6020u,0x17E0u}){Case f(trace);f.storage.short_read=token;caught<std::exception>([&]{f.run();});check(f.cpu.exception_chain_head()==f.p-0x20u,"short DWORD has no invented cleanup");}
    Case tls(trace);tls.data.fail=true;caught<Failure>([&]{tls.run();});
    check(tls.cpu.reg(R::Eax).read()==0&&tls.cpu.reg(R::Ecx).read()==8&&tls.cpu.exception_chain_head()==tls.p-0x20u,"missing FS2C word retains exact preceding global loads and chain");
    Case fs(trace);fs.inputs.missing_fs=true;caught<Failure>([&]{fs.run();});
    check(fs.storage.word(fs.p-0x1Cu)==0x41B70580u&&fs.storage.word(fs.p-0x20u)==0xA5A5A5A5u&&fs.data.calls==0,"missing original FS0 follows handler store and precedes saved-head publication");
}
void stack_store_and_pop_prefixes(bool trace){
    for(U done=0;done<4;++done){Case f(trace);const U token=f.p-8;f.storage.partial_write=std::pair{token,done};caught<Failure>([&]{f.run();});
        check(f.cpu.reg(R::Esp).read()==f.p-4&&f.inputs.fs_reads==0,"partial first save leaves ESP before failed PUSH");
        const U mask=done==0?0u:(U(1)<<(done*8u))-1u;
        check(f.storage.word(token)==((Case::bp_seed&mask)|(0xA5A5A5A5u&~mask)),"partial store retains only actually completed bytes");
    }
    for(U i=0;i<4;++i){Case f(trace);const U token=f.p-0x14u+i*4u;f.storage.missing_read=token;caught<Failure>([&]{f.run();});
        check(f.cpu.reg(R::Esp).read()==token&&f.cpu.reg(R::Eax).read()==0x1041&&f.cpu.exception_chain_head()==f.inputs.fs,"missing POP retains result/FS0 and exact completed POP prefix");
        if(i>0)check(f.cpu.reg(R::Esi).read()==Case::si_seed,"later POP failure retains completed first POP");
    }
    Case ret(trace);ret.storage.missing_read=ret.p-4;caught<Failure>([&]{ret.run();});
    check(ret.cpu.reg(R::Esp).read()==ret.p-4&&ret.cpu.reg(R::Ebp).read()==Case::bp_seed&&ret.cpu.exception_chain_head()==ret.inputs.fs,"missing RET follows actual four POPs and FS restoration");
    Case wrong(trace);wrong.storage.put(wrong.p-4,0x12345678);caught<fc::UnsupportedCandidateNativeAbiPath>([&]{wrong.run();});
    check(wrong.cpu.reg(R::Esp).read()==wrong.p-4&&wrong.cpu.reg(R::Eax).read()==0x1041,"wrong reached RET leaves exact source prefix");
    Case narrow(trace,0x1800,{0x17E0,0x1900,"authored reached-stack envelope"});caught<fc::UnsupportedCandidateNativeAbiPath>([&]{narrow.run();});
    check(narrow.cpu.reg(R::Esp).read()==0x17D8&&narrow.inputs.fs_reads==0,"narrow envelope fails at saved-ESP store after four saves and SUB");
}
void physical_aliases_and_directional_storage(bool trace){
    Case fs_offset(trace,0x42515CE4u);fs_offset.storage.put(0x42515CC4u,0x99);fs_offset.run();fs_offset.outcome(0xBEEFD0DFu);
    check(fs_offset.storage.word(0x42515CC4u)==fs_offset.inputs.fs,"own saved-FS0 store aliases later live offset");
    Case call_offset(trace,0x42515CC8u);call_offset.run();call_offset.outcome(0x414A81E7u);
    check(call_offset.storage.word(0x42515CC4u)==0x414A71E6u,"actual CALL word aliases later property input");
    Case epoch(trace,0x42515D78u);epoch.storage.put(0x42515D58u,0x7FFFFFFFu);epoch.run();epoch.outcome(0x1041);
    check(epoch.storage.word(0x42515D58u)==epoch.inputs.fs,"own saved-head write controls later actual signed epoch gate");
    Case directional(trace);directional.storage.write_only_fresh_frame=true;directional.run();directional.outcome(0x1041);
    check(directional.storage.writes.size()==9,"CALL plus actual eight own stack stores, no invented frame fill");
}
} // namespace
int main(){try{
    for(bool trace:{false,true}){source_and_numeric_domains(trace);signed_epoch_and_cold_prefix(trace);reached_saved_GP_and_entry(trace);input_read_prefixes(trace);stack_store_and_pop_prefixes(trace);physical_aliases_and_directional_storage(trace);}
    check(rows.size()==31,"supplementary trace reaches all31 source rows");
    std::ofstream coverage("type-native-coverage.json");coverage<<"{\"rows\":[";bool comma=false;
    for(U va:rows){if(comma)coverage<<',';coverage<<va;comma=true;}
    coverage<<"],\"public_entries\":"<<public_entries<<",\"traced_entries\":"<<traced_entries<<"}\n";
    coverage.close();check(bool(coverage),"write authored source coverage receipt");
    std::cout<<"candidate type native: "<<checks<<" checks passed; rows "<<rows.size()<<" public "<<public_entries<<" traced "<<traced_entries<<"\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"native type after "<<checks<<": "<<e.what()<<'\n';return 1;}}
