#include "fc/candidate_settings_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <vector>
namespace fc::settings_native_tests {
void traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,
    CandidateNativeConditionState&,CandidateNativeFpInstructionBackend&,CandidateNativeMathReporterEffects&,
    CandidateEntryStateNativeData&,CandidateSettingsNativeTerminalEffects&,std::vector<std::uint32_t>&);
}
namespace {
using namespace fc;using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using F=CandidateNativeFpField;using K=CandidateNativeFpFieldKey;using B=CandidateNativeFpBytes;
using O=CandidateNativeFpOpcode;
constexpr K cw{F::X87ControlWord,0},sw{F::X87StatusWord,0},tags{F::X87TagWord,0},mx{F::Mxcsr,0};
std::size_t checks{},public_entries{},trace_entries{};std::set<U> coverage;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
struct Missing:std::runtime_error{Missing():std::runtime_error("authored missing input") {}};
struct TerminalStop:std::runtime_error{TerminalStop():std::runtime_error("authored terminal stop") {}};
template<class E,class Fn>void caught(Fn&& fn){bool seen=false;try{fn();}catch(const E&){seen=true;}check(seen,"expected reached failure type");}
B integer(W value,U n){B out{};out.size=static_cast<std::uint8_t>(n);for(U i=0;i<n;++i)out.bytes[i]=static_cast<std::uint8_t>(value>>(8u*i));return out;}
std::span<const std::uint8_t> view(const B& b){return{b.bytes.data(),b.size};}
W number(std::span<const std::uint8_t> b){W value{};for(U i=0;i<b.size();++i)value|=W(b[i])<<(8u*i);return value;}
W number(const B& b){return number(view(b));}
struct Region{U base;std::vector<std::uint8_t> bytes;};
struct Event{U address;bool write;std::vector<std::uint8_t> bytes;};
struct Storage:CandidateStorageEffects {
    std::vector<Region> regions;std::vector<Event> events;std::vector<std::pair<U,W>> math_arguments;
    std::optional<U> missing_read,short_read,missing_write;std::optional<std::pair<U,U>> partial,materializing;
    std::vector<std::pair<U,U>> materializations;
    std::function<void(U,std::span<const std::uint8_t>)> after_write;
    void add(U base,U n,std::uint8_t seed=0){regions.push_back({base,std::vector<std::uint8_t>(n,seed)});}
    bool has(U a,U n)const{for(const auto& r:regions)if(W(a)>=r.base&&W(a-r.base)+n<=r.bytes.size())return true;return false;}
    std::span<std::uint8_t> raw(U a,U n){for(auto& r:regions)if(W(a)>=r.base&&W(a-r.base)+n<=r.bytes.size())return{r.bytes.data()+a-r.base,n};throw Missing{};}
    std::span<std::uint8_t> bind_bytes(U a,U n)override{return raw(a,n);}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{
        if(missing_read&&a==*missing_read)throw Missing{};auto b=raw(a,n);events.push_back({a,false,{b.begin(),b.end()}});
        return short_read&&a==*short_read&&n?b.first(n-1):b;
    }
    void write_bytes(U a,std::span<const std::uint8_t> bytes)override{
        if(missing_write&&a==*missing_write)throw Missing{};
        const U n=static_cast<U>(bytes.size());auto dest=raw(a,n);const U done=partial&&partial->first==a?std::min(n,partial->second):n;
        std::copy_n(bytes.begin(),done,dest.begin());events.push_back({a,true,{bytes.begin(),bytes.begin()+done}});
        if(done!=n)throw Missing{};
        const bool captured_phase=materializing&&*materializing==std::pair{a,n};
        if(captured_phase){materializations.push_back(*materializing);materializing.reset();}
        if(!captured_phase&&n==4&&(number(bytes)==0x4149E2D4u||number(bytes)==0x4149E300u))math_arguments.emplace_back(static_cast<U>(number(bytes)),get(a+4,8));
        if(after_write)after_write(a,bytes);
    }
    void put(U a,W value,U n=4){const auto b=integer(value,n);auto dest=raw(a,n);std::copy_n(b.bytes.begin(),n,dest.begin());}
    W get(U a,U n=4){return number(raw(a,n));}
    U allocate_41da7b7c(U)override{throw Missing{};}
    void copy_4200c9a0(U,U,U)override{throw Missing{};}
    void dispose_41da7be5(U,U)override{throw Missing{};}
    void dispose_aligned_41da7bf3(U,U,U)override{throw Missing{};}
};
struct Phase{std::array<U,8> gp{};std::vector<Region> regions;U fs{};std::set<R> missing;};
struct AbiInputs:CandidateNativeAbiInputs {
    std::map<W,Phase> phases;U fs=0xD00DFEEDu,fs_reads{},phase_reads{};bool missing_fs{};std::vector<R> returned_gp_queries;Storage* backing{};
    std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase phase,U a,U n)override{
        ++phase_reads;for(auto& r:phases.at(phase.ordinal).regions)if(W(a)>=r.base&&W(a-r.base)+n<=r.bytes.size()){if(backing)backing->materializing=std::pair{a,n};return{r.bytes.data()+a-r.base,n};}throw Missing{};
    }
    U register_after_call(CandidateNativeCallPhase p,R r)override{++phase_reads;returned_gp_queries.push_back(r);if(phases.at(p.ordinal).missing.contains(r))throw Missing{};return phases.at(p.ordinal).gp[static_cast<U>(r)];}
    U exception_chain_head_at_entry()override{++fs_reads;if(missing_fs)throw Missing{};return fs;}
    U exception_chain_head_after_call(CandidateNativeCallPhase p)override{++phase_reads;return phases.at(p.ordinal).fs;}
};
using Fields=std::map<std::pair<U,U>,B>;
struct FpInputs:CandidateNativeFpInputs {
    std::map<W,Fields> phases;U entry_queries{};
    std::span<const std::uint8_t> bytes_at_entry(K,U,U)override{++entry_queries;throw Missing{};}
    std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase phase,K key,U offset,U n)override{
        const auto& b=phases.at(phase.ordinal).at({static_cast<U>(key.field),key.index});if(offset+n>b.size)throw Missing{};return{b.bytes.data()+offset,n};
    }
};
struct Data:CandidateEntryStateNativeData {
    std::vector<U> sites;std::function<void(U)> hook;bool fail{};
    U tls_array_word_for_fs2c_load(U site)override{sites.push_back(site);if(hook)hook(site);if(fail)throw Missing{};return 0xB00000;}
};
struct Reporters:CandidateNativeMathReporterEffects {
    std::function<void(const CandidateNativeMathReporterContext&,bool)> hook;
    void report_420454d7(const CandidateNativeMathReporterContext& c)override{if(!hook)throw std::runtime_error("unexpected NaN reporter");hook(c,false);}
    void report_42027064(const CandidateNativeMathReporterContext& c)override{if(!hook)throw std::runtime_error("unexpected precision reporter");hook(c,true);}
};
struct Terminals:CandidateSettingsNativeTerminalEffects {
    U calls{},site{},entry_sp{},return_word{};bool return_normally{};
    void index_error_412af300_with_native_entry(const CandidateNativePrimitiveEntry& e)override{
        ++calls;site=e.native().call.instruction;entry_sp=e.reg(R::Esp).read();return_word=static_cast<U>(number(e.stack_bytes(entry_sp,4)));
        check(entry_sp==e.native().call.entry_esp&&return_word==site+5u,"terminal actual issued CALL and entry bytes");
        if(!return_normally)throw TerminalStop{};
    }
};
struct Instructions:CandidateNativeFpInstructionBackend {
    RuntimeMathFixtureFp real;std::vector<CandidateNativeFpInstruction> requests;
    CandidateNativeFpInstructionEffects prepare_instruction(const CandidateNativeFpInstruction& i,const CandidateNativeFpReadView& state)override{
        requests.push_back(i);return real.prepare_instruction(i,state);
    }
};
struct Case {
    static constexpr U bp=0x100000,p=bp+8,sp=bp-0x48,config=0x500000,first=0x800000,second=0x801000,type=0x900000,timing=0xA00000;
    static constexpr U bp_seed=0xB1B10001,bx_seed=0xB2B20002,di_seed=0xD1D10003,si_seed=0x51510004;
    Storage storage;AbiInputs abi;FpInputs inputs;Data data;Reporters reporters;Terminals terminals;Instructions instructions;
    CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState conditions;CandidateNativeCallBoundary call;
    bool trace;U candidate,profile=1,tail=2;std::vector<U> reached;
    explicit Case(bool trace,U candidate=0x300000,std::optional<R> omitted={},U initial_sp=p)
        :cpu(storage,{0,W(1)<<32,{}},abi,901),fp(inputs,901),conditions(901),trace(trace),candidate(candidate){
        storage.add(0xE0000,0x50000,0xA5);storage.add(config,0x18000,0xD3);storage.add(first,0x4000,0xB6);
        storage.add(type,0x1000,0xC1);storage.add(timing,0x1000,0xC2);storage.add(0xB00000,0x1000);
        storage.add(0x42050000,0x120000);storage.add(0x424A0000,0x90000);
        if(initial_sp<0x1000||initial_sp>0xFFFFF000u){storage.add(0,0x1000,0xA5);storage.add(0xFFFFF000u,0x1000,0xA5);}
        if(!storage.has(candidate,0x170))storage.add(candidate,0x170,0xA5);
        storage.put(0x424F639C,config);storage.put(config+0x5D64,first);storage.put(config+0x1012C,second);
        storage.put(first+0x2CC,profile);storage.put(second+0x2CC,tail);storage.put(0x425051E0,0x20);
        storage.put(0x42518540,7);storage.put(0xB0001C,0xB00100);storage.put(0xB00108,0);
        storage.put(0x424B0028,type);storage.put(type+0x20,10,2);storage.put(0x42505204,timing);
        storage.put(timing+0xDC,0x3F800000);storage.put(timing+0xF0,200);storage.put(candidate+0x50,10);
        storage.put(0x425008CC,111);storage.put(0x425057F8,222);configure(20,25);
        storage.put(0x4206DB5C,0x3FA00000);storage.put(0x4205A518,0x3F000000);storage.put(0x42074CE0,0x3FA3D70A);storage.put(0x42078010,0x3EA3D70A);
        storage.put(0x42528B28,1);storage.put(0x42165690,0x3FF0000000000000ull,8);storage.put(0x42165698,0x3FF0000000000000ull,8);
        storage.put(0x421656A0,0x433,8);storage.put(0x421656A8,0x433,8);storage.put(0x421656C0,0x7FF,8);
        storage.put(0x421656D0,0x8000000000000000ull,8);storage.put(0x42076800,0x3FF0000000000000ull,8);
        abi.backing=&storage;
        const std::array<std::pair<R,U>,6> entry{{{R::Esp,initial_sp},{R::Ebp,bp_seed},{R::Ebx,bx_seed},{R::Edi,di_seed},{R::Esi,si_seed},{R::Ecx,candidate}}};
        for(auto [r,v]:entry)if(omitted!=r)cpu.define_register(r,v);
        set(cw,0x037F,2);set(sw,0,2);set(tags,0xFFFF,2);set(mx,0x1F80,4);
        call=cpu.begin_call(0x414A5D0B,5);
    }
    U row()const{return config+0x5DD0+profile*0xA30;}
    U tail_row()const{return config+0x10198+tail*0x5D8;}
    void configure(U preset,U probability,U cc=0x12345678,U mode=0){
        storage.put(row()+0x7FC,0,1);storage.put(row()+0x7F4,preset);storage.put(row()+0x5CC,0,1);storage.put(row()+0x5C4,probability);
        storage.put(row()+0x18C,0,1);storage.put(row()+0x184,0x11223344);storage.put(row()+0x294,0,1);storage.put(row()+0x28C,0x55667788);
        storage.put(tail_row()+0x594,0,1);storage.put(tail_row()+0x58C,cc);storage.put(tail_row()+0x48C,0,1);storage.put(tail_row()+0x484,mode);
        storage.put(config+profile*0xA30+0x64B4,0,1);storage.put(config+profile*0xA30+0x64AC,0xFFFFFFFFu);
    }
    void set(K key,W value,U n){const auto b=integer(value,n);fp.write_field(key,0,view(b));}
    void run(){
        try{if(trace){++trace_entries;fc::settings_native_tests::traced(call,cpu,fp,conditions,instructions,reporters,data,terminals,reached);}
        else{++public_entries;prepare_candidate_settings_with_abi_baseline_ordinary(call,cpu,fp,conditions,instructions,reporters,data,terminals);}}
        catch(...){coverage.insert(reached.begin(),reached.end());throw;}coverage.insert(reached.begin(),reached.end());
    }
    void normal(U damage,U probability,U n64,U n68,U cc=0x12345678,bool flag=false){
        check(storage.get(candidate+0x54)==damage&&storage.get(candidate+0x58)==0x11223344&&storage.get(candidate+0x5C)==0x55667788,"independent candidate damage/selected-word golden");
        check(storage.get(candidate+0x60)==probability&&storage.get(candidate+0x64)==n64&&storage.get(candidate+0x68)==n68,"independent probability/count golden");
        check(storage.get(candidate+0xCC)==cc&&storage.get(candidate+0xCB,1)==U(flag),"independent final mode/flag golden");
        check(cpu.reg(R::Eax).read()==abi.fs&&cpu.exception_chain_head()==abi.fs,"actual residual saved-FS0 EAX and restoration");
        check(cpu.reg(R::Esp).read()==p&&cpu.reg(R::Ebp).read()==bp_seed&&cpu.reg(R::Ebx).read()==bx_seed&&cpu.reg(R::Edi).read()==di_seed&&cpu.reg(R::Esi).read()==si_seed,"actual ADD-currentSP/fourPOPs/plainRET");
        check(storage.get(bp-0x1C)==sp&&storage.get(bp-0x18)==abi.fs&&storage.get(bp-0x14)==0x414B4910&&storage.get(bp-0x10)==0xFFFFFFFFu,"actual Settings control-byte prefix");
        check(inputs.entry_queries==0,"unused incoming FP lanes are never materialized");
    }
    void poisoned(){
        caught<UnsupportedCandidateNativeAbiPath>([&]{(void)cpu.reg(R::Esp).read_masked(0);});
        caught<UnsupportedCandidateNativeAbiPath>([&]{(void)fp.read_field(mx,0,4);});
        caught<UnsupportedCandidateNativeAbiPath>([&]{(void)conditions.read(0);});
    }
};
void finite_goldens(bool trace){
    struct Probability{U input,clipped,n64,n68;};
    constexpr std::array<Probability,10> probabilities{{{0xFFFFFFFF,0,0,0},{0,0,0,0},{1,1,2,1},{25,25,32,8},{50,50,64,16},{99,99,127,32},{100,100,128,32},{101,100,128,32},{0x7FFFFFFF,100,128,32},{0x80000000,0,0,0}}};
    for(auto v:probabilities){Case f(trace);f.configure(20,v.input);f.run();f.normal(15,v.clipped,v.n64,v.n68);
        check(f.storage.math_arguments.size()==(v.input>=1&&v.input<=99?2u:0u),"two issued Math calls only in selected probability range");
        check(f.data.sites==std::vector<U>{0x4149E056},"preset path consumes only its actual first FS2C read");
        if(v.input==1){check(f.storage.math_arguments==std::vector<std::pair<U,W>>{{0x4149E2D4,0x3FF47AE140000000ull},{0x4149E300,0x3FD47AE140000000ull}},"both actual eight-byte arguments before actual CALL word");
            check(f.storage.get(Case::sp-8,8)==0x3FF0000000000000ull,"real Math second above-RET argument rewrite remains live");}
    }
    struct Damage{U type,preset,health,expected;};
    constexpr std::array<Damage,10> damage{{{31,0,0xFFFFFFFF,6},{31,0,99,104},{31,0,100,105},{10,100,5,5},{10,100,100,100},{10,101,10,11},{10,160,10,70},{10,1,0x7FFFFFFF,0x80000004},{10,99,95,99},{10,99,0xFFFFFFFF,4}}};
    for(auto d:damage){Case f(trace);f.configure(d.preset,0);f.storage.put(Case::type+0x20,d.type,2);f.storage.put(f.candidate+0x50,d.health);f.run();f.normal(d.expected,0,0,0,0x12345678,d.type==31);}
}
void automatic_and_choices(bool trace){
    struct Auto{U health,scalar,limit,type,expected;};
    constexpr std::array<Auto,10> cases{{{9,0x3F800000,200,10,12},{10,0x3F800000,200,10,13},{100,0x3F800000,200,10,105},{9,0x3E23D70A,200,10,1},{200,0x3F800000,500,40,70},{200,0x3F800000,500,9,105},{10,0,200,10,1},{10,0x7FC12345,200,10,1},{10,0x7F800000,200,10,1},{10,0x3F800000,0,10,0xFFFFFFFB}}};
    for(auto a:cases){Case f(trace);f.configure(0,0);f.storage.put(f.candidate+0x50,a.health);f.storage.put(Case::timing+0xDC,a.scalar);f.storage.put(Case::timing+0xF0,a.limit);f.storage.put(Case::type+0x20,a.type,2);f.run();f.normal(a.expected,0,0,0);
        check(f.data.sites==std::vector<U>({0x4149E056,0x4149E12C}),"auto path uses both actual FS2C occurrences");}
    for(U profile:std::array<U,3>{0,7,15})for(U tail:std::array<U,3>{0,8,15}){Case f(trace);f.profile=profile;f.tail=tail;f.storage.put(Case::first+0x2CC,profile);f.storage.put(Case::second+0x2CC,tail);f.configure(20,0,63);f.run();f.normal(15,0,0,0,63,true);}
    for(U mode:std::array<U,3>{0,2,0xFFFFFFFE}){Case f(trace);f.configure(20,0,0x12345678,mode);f.run();f.normal(15,0,0,0,0x12345678,mode==2);}
    struct Override{U initial,value,probability,n64,n68;};
    constexpr std::array<Override,6> overrides{{{51,0xFFFFFFFF,25,32,8},{99,0xFFFFFFFF,49,63,16},{0x80000000,0xFFFFFFFF,0,0,0},{5,100,100,128,32},{99,0,0,0,0},{99,0xFFFFFFFE,0,0,0}}};
    for(auto o:overrides){Case f(trace);f.configure(20,o.initial);f.storage.put(0x425057F8,111);f.storage.put(0x42500974,1,1);f.storage.put(0x42501CB4,1,1);f.storage.put(Case::config+f.profile*0xA30+0x64AC,o.value);f.run();f.normal(15,o.probability,o.n64,o.n68);}
}
void reporter_current_frame_and_raw80(bool trace){
    Case f(trace);f.configure(20,1);f.storage.put(0x42528B28,0);f.set(cw,0x035F,2);
    constexpr U new_bp=Case::bp+0x1000,new_candidate=0x304000,new_tail_base=0x600000,new_chain=0xABCD1122;
    f.storage.add(new_candidate,0x170,0x5A);f.storage.add(new_tail_base,0x1000);
    f.storage.put(new_bp-0x20,0x41A00000);f.storage.put(new_bp-0x40,0);f.storage.put(new_bp-0x28,31,2);f.storage.put(new_bp-0x18,new_chain);
    f.storage.put(new_tail_base+0x594,0,1);f.storage.put(new_tail_base+0x58C,0xDEADBEEF);f.storage.put(new_tail_base+0x48C,0,1);f.storage.put(new_tail_base+0x484,0);
    U reporter_calls{};
    f.reporters.hook=[&](const CandidateNativeMathReporterContext& c,bool crt){
        ++reporter_calls;check(crt&&c.native.call.instruction==0x42048A6C,"actual finite precision reporter reached in real217 fallback");
        const U entry=c.native.call.entry_esp;
        check(number(c.native.storage.read_bytes(entry+4,4))==0x10&&number(c.native.storage.read_bytes(entry+8,4))==0xC,"actual reporter code/category argument cells");
        const U math_bp=c.entry_gp.read_register(R::Ebp),returned_sp=c.native.call.pre_call_esp+0x100;
        const auto write=[&](U a,U value){const auto b=integer(value,4);c.native.storage.write_bytes(a,view(b));};
        write(math_bp,new_bp);write(returned_sp+0x1C,0x12344321);write(returned_sp+0x20,new_tail_base);
        Phase phase{};for(U i=0;i<8;++i)if(static_cast<R>(i)!=R::Eax)phase.gp[i]=c.entry_gp.read_register(static_cast<R>(i));
        phase.gp[static_cast<U>(R::Esp)]=returned_sp;phase.gp[static_cast<U>(R::Edi)]=new_candidate;phase.missing.insert(R::Eax);phase.fs=0xF00D0001;phase.regions=f.storage.regions;
        f.abi.phases.emplace(c.native.call.phase.ordinal,std::move(phase));
        B midpoint{};midpoint.size=10;const W significand=0x8000008000000001ull;for(U i=0;i<8;++i)midpoint.bytes[i]=static_cast<std::uint8_t>(significand>>(8u*i));midpoint.bytes[8]=0xFF;midpoint.bytes[9]=0x3F;
        Fields fields{{{static_cast<U>(F::X87ControlWord),0},integer(0x037F,2)},{{static_cast<U>(F::X87StatusWord),0},integer(0x3800,2)},{{static_cast<U>(F::X87TagWord),0},integer(0x3FFF,2)},{{static_cast<U>(F::Mxcsr),0},integer(0x1F80,4)},{{static_cast<U>(F::X87PhysicalRegister),7},midpoint}};
        f.inputs.phases.emplace(c.native.call.phase.ordinal,std::move(fields));
    };
    f.run();
    if(reporter_calls!=1||f.storage.math_arguments.size()!=2)std::cerr<<"reporter phase diagnostic: reporters="<<reporter_calls<<" argument CALL stores="<<f.storage.math_arguments.size()<<'\n';
    check(reporter_calls==1&&f.storage.math_arguments.size()==2,"actual217 reporter and both enclosing math calls complete");
    check(!f.storage.materializations.empty(),"post-reporter aliases acquired from immutable phase snapshot");
    check(f.storage.math_arguments[1].second==0x4019999980000000ull,"second argument freshly loads actual returned-BP scalar");
    check(f.storage.get(new_bp-0x44)==0x3F800001,"caller FSTP32 consumes raw80 directly without binary64 double rounding");
    check(f.storage.get(new_candidate+0x64)==1&&f.storage.get(new_candidate+0x68)==7,"post-call outputs use actual returned DI and later real Math");
    check(f.storage.get(new_candidate+0xCC)==0xDEADBEEF&&f.storage.get(new_candidate+0xCB,1)==1,"actual returned BX/base and currentBP type halfword drive final source stores");
    check(f.storage.get(f.candidate+0x64)==0xA5A5A5A5u,"no captured old candidate redirect fallback");
    check(f.cpu.reg(R::Eax).read()==new_chain&&f.cpu.exception_chain_head()==new_chain,"actual returnedBP saved-head cell defines residual EAX/FS0");
    check(f.cpu.reg(R::Esp).read()==Case::p&&f.cpu.reg(R::Ebp).read()==Case::bp_seed,"Settings epilogue adds currentESP rather than repairing it from redirectedBP");
    check(std::find(f.abi.returned_gp_queries.begin(),f.abi.returned_gp_queries.end(),R::Eax)==f.abi.returned_gp_queries.end(),"unused reporter EAX is overwritten by source without acquisition");
}

void real_argument_rewrites_change_owned_policy(bool trace){
    struct Route{U scalar;W original,rewritten;U count,after_write_fld;};
    constexpr std::array<Route,3> routes{{
        {0x400000F8,0x4000001F00000000ull,0x4008000000000000ull,3,0x42030185},
        {0x3F0000F8,0x3FE0001F00000000ull,0x3FF0000000000000ull,1,0x420301A8},
        {0xC00000F8,0xC000001F00000000ull,0xC000000000000000ull,0xFFFFFFFEu,0x4203011E}}};
    for(const auto route:routes){
        Case f(trace);f.configure(20,1);f.storage.put(0x42528B28,0);f.set(cw,0x035F,2);
        constexpr U A=Case::sp-8,BP=A+0x2C,bx=0x1000,tail=0x5D9000,chain=0xA1B2C3D4,marker=0xD4C3B2A1;
        static_assert(bx+bx*0x5D8u==tail);
        f.storage.add(tail,0x1000);f.storage.put(tail+0x594,0,1);f.storage.put(tail+0x58C,marker);
        f.storage.put(tail+0x48C,0,1);f.storage.put(tail+0x484,0);
        U reports{};
        f.reporters.hook=[&](const CandidateNativeMathReporterContext& c,bool crt){
            ++reports;check(crt&&c.native.call.instruction==0x42048A6C,"real first fallback precision reporter supplies actual phase");
            const U math_bp=c.entry_gp.read_register(R::Ebp);check(math_bp==A-8,"actual first fallback frame identifies saved parentBP and BX aliases");
            const auto write=[&](U address,W value,U count=4){const auto bytes=integer(value,count);c.native.storage.write_bytes(address,view(bytes));};
            write(math_bp,BP);write(math_bp-0xC,bx);write(BP-0x20,route.scalar);write(BP-0x18,chain);
            write(0x42528B28,1);write(0x42078010,0x3F800000);
            Phase phase{};for(U i=0;i<8;++i)if(static_cast<R>(i)!=R::Eax)phase.gp[i]=c.entry_gp.read_register(static_cast<R>(i));
            phase.gp[static_cast<U>(R::Esp)]=c.native.call.pre_call_esp;phase.fs=0xF00D0002;phase.missing.insert(R::Eax);phase.regions=f.storage.regions;
            f.abi.phases.emplace(c.native.call.phase.ordinal,std::move(phase));
            B first_result{};first_result.size=10;first_result.bytes[7]=0x80;first_result.bytes[9]=0x40; // actual raw80 2
            Fields fields{{{static_cast<U>(F::X87ControlWord),0},integer(0x037F,2)},{{static_cast<U>(F::X87StatusWord),0},integer(0x3800,2)},
                {{static_cast<U>(F::X87TagWord),0},integer(0x3FFF,2)},{{static_cast<U>(F::Mxcsr),0},integer(0x1F80,4)},{{static_cast<U>(F::X87PhysicalRegister),7},first_result}};
            f.inputs.phases.emplace(c.native.call.phase.ordinal,std::move(fields));
        };
        f.run();
        check(reports==1&&f.storage.math_arguments.size()==2,"both real Math invocations and exactly one actual reporter complete");
        check(f.storage.math_arguments[1]==std::pair<U,W>{0x4149E300,route.original},"actual second8-byte argument has aliased type word1F before helper rewrite");
        check(((route.original>>32)&0xFFFFu)==0x1Fu,"independent counterfactual: result-only helper would leave type31");
        check(f.storage.get(A,8)==route.rewritten,"real selected fast route writes complete8-byte live argument");
        const auto observed=std::find_if(f.instructions.requests.begin(),f.instructions.requests.end(),[&](const auto& i){return i.origin.evidence_instruction==route.after_write_fld;});
        check(observed!=f.instructions.requests.end()&&observed->opcode==O::Fld64&&observed->origin.memory_token==A&&number(observed->captured_operand)==route.rewritten,"real post-rewrite FLD captures live argument at exact selected route");
        const auto later=std::find_if(f.storage.events.begin(),f.storage.events.end(),[&](const auto& e){return !e.write&&e.address==BP-0x28&&e.bytes.size()==2&&number(e.bytes)==0;});
        check(later!=f.storage.events.end(),"later owned Settings WORD[currentBP-28] actually reads rewritten0");
        check(f.storage.get(f.candidate+0x64)==2&&f.storage.get(f.candidate+0x68)==route.count,"native caller consumes actual first raw80 and real second fast result");
        check(f.storage.get(f.candidate+0xCC)==marker&&f.storage.get(f.candidate+0xCB,1)==0,"real argument rewrite changes later owned CB policy; all other predicates false");
        check(f.storage.get(BP-0x40)==bx&&f.storage.get(tail+0x484)==0&&(marker&0x3Fu)!=0x3Fu,"actual savedBX/index alias and independent false mode/CC predicates");
        check(f.cpu.reg(R::Eax).read()==chain&&f.cpu.exception_chain_head()==chain,"actual redirected saved-head word restores FS0/residualEAX");
        check(f.cpu.reg(R::Esp).read()==Case::p&&f.cpu.reg(R::Ebp).read()==Case::bp_seed,"source ADD-currentSP and original actual POP frame survive redirected parentBP");
    }
}

void terminal_and_epoch_prefixes(bool trace){
    for(U which=0;which<3;++which){Case f(trace,which==2?Case::first+0x2CC-0x58:0x300000);
        if(which==0)f.storage.put(Case::first+0x2CC,16);
        if(which==1)f.storage.put(Case::second+0x2CC,0xFFFFFFFFu);
        if(which==2){f.storage.put(0x425057F8,111);f.storage.put(0x42500974,1,1);f.storage.put(0x42501CB4,1,1);}
        caught<TerminalStop>([&]{f.run();});const U site=which==0?0x4149E36Fu:which==1?0x4149E374u:0x4149E425u;
        check(f.terminals.calls==1&&f.terminals.site==site&&f.storage.get(f.terminals.entry_sp)==site+5,"all three source terminal CALL words precede the sidecar");
        check(f.storage.math_arguments.empty()&&f.storage.get(Case::bp-0x18)==f.abi.fs,"terminal retains source FS0-save prefix and precedes Math");f.poisoned();
    }
    Case returned(trace);returned.storage.put(Case::first+0x2CC,16);returned.terminals.return_normally=true;caught<UnsupportedCandidateNativeAbiPath>([&]{returned.run();});returned.poisoned();
    Case cold(trace);cold.storage.put(0x424B03B4,1);caught<UnsupportedCandidateNativeAbiPath>([&]{cold.run();});check(cold.cpu.reg(R::Esp).read()==Case::sp&&cold.cpu.exception_chain_head()==Case::bp-0x18&&cold.data.sites.size()==1,"cold first epoch retains actual frame and installed FS0");
    Case second(trace);second.configure(0,0);second.storage.put(0x424B03B4,1);second.storage.put(0xB00108,1);second.data.hook=[&](U site){if(site==0x4149E12C)second.storage.put(0xB00108,0);};caught<UnsupportedCandidateNativeAbiPath>([&]{second.run();});check(second.data.sites.size()==2&&second.storage.get(Case::bp-0x34)==10,"second cold epoch retains earlier source spills");
}
void saved_GP_and_failure_prefixes(bool trace){
    const std::array<R,4> saved{R::Ebp,R::Ebx,R::Edi,R::Esi};
    for(U i=0;i<4;++i){Case f(trace,0x300000,saved[i]);f.storage.events.clear();caught<UnsupportedCandidateNativeAbiPath>([&]{f.run();});check(f.cpu.reg(R::Esp).read()==Case::p-4-i*4&&f.storage.events.size()==i&&f.abi.fs_reads==0,"missing full savedGP fails at actual PUSH without later acquisition");}
    for(U a:std::array<U,5>{0x424F639C,0x42518540,0xB0001C,0xB00108,0x100000-0x18}){Case f(trace);f.storage.missing_read=a;caught<Missing>([&]{f.run();});check(f.cpu.exception_chain_head()==Case::bp-0x18,"missing consumed source data does not invent cleanup");}
    for(U i=0;i<4;++i){Case f(trace);f.configure(20,0);const U a=Case::bp-0xC+i*4;f.storage.missing_read=a;caught<Missing>([&]{f.run();});check(f.cpu.reg(R::Esp).read()==a&&f.cpu.reg(R::Eax).read()==f.abi.fs&&f.cpu.exception_chain_head()==f.abi.fs,"actual POP failure follows FS0/EAX restoration and exact prefix");}
    Case ret(trace);ret.configure(20,0);ret.storage.put(Case::p-4,0xDEADBEEF);caught<UnsupportedCandidateNativeAbiPath>([&]{ret.run();});check(ret.cpu.reg(R::Esp).read()==Case::p-4&&ret.cpu.exception_chain_head()==ret.abi.fs,"wrong actual RET after all source POPs");
    Case fstp(trace);fstp.storage.missing_write=Case::bp-0x44;caught<Missing>([&]{fstp.run();});check(fstp.storage.math_arguments.size()==1&&fstp.cpu.reg(R::Esp).read()==Case::sp,"missing caller FSTP32 destination follows actual Math RET and ADD8");check((number(fstp.fp.read_field(sw,0,2))&0x3800)==0x3800,"failed caller FSTP32 store does not invent x87 POP");
}
void entry_alignment_and_argument_prefixes(bool trace){
    for(U offset=0;offset<16;++offset){const U p=Case::p+offset;Case f(trace,0x300000,{},p);f.configure(20,0);f.run();
        check(f.cpu.reg(R::Esp).read()==p&&f.cpu.reg(R::Ebp).read()==Case::bp_seed,"native Settings accepts actual unaligned input ESP without synthetic alignment");
        check(f.storage.get(U(p-8-0x1C))==U(p-0x50)&&f.storage.get(U(p-8-0x18))==f.abi.fs,"control bytes follow actual input frame");}
    for(U p:std::array<U,4>{0,4,0x18,0xFFFFFFF0u}){Case f(trace,0x300000,{},p);f.configure(20,0);f.run();check(f.cpu.reg(R::Esp).read()==p&&f.cpu.reg(R::Eax).read()==f.abi.fs,"wrapped source stack tokens and plainRET remain actual");}
    Case forged(trace);forged.call.instruction+=1;forged.storage.events.clear();caught<UnsupportedCandidateNativeAbiPath>([&]{forged.run();});check(forged.storage.events.empty()&&forged.abi.fs_reads==0&&forged.data.sites.empty(),"forged issued entry fails before source prefix");
    Case wrongsp(trace);wrongsp.cpu.define_register(R::Esp,wrongsp.call.entry_esp-4);wrongsp.storage.events.clear();caught<UnsupportedCandidateNativeAbiPath>([&]{wrongsp.run();});check(wrongsp.storage.events.empty()&&wrongsp.abi.fs_reads==0,"entry physicalESP mismatch precedes first save");
    for(U done=0;done<8;++done){Case f(trace);f.configure(20,1);f.storage.partial=std::pair{Case::sp-8,done};caught<Missing>([&]{f.run();});
        check(f.cpu.reg(R::Esp).read()==Case::sp-8&&f.storage.math_arguments.empty(),"partial8-byte outgoing argument fails before issuing actual Math CALL");
        const auto expected=integer(0x3FF47AE140000000ull,8);auto actual=f.storage.raw(Case::sp-8,8);
        for(U i=0;i<8;++i)check(actual[i]==(i<done?expected.bytes[i]:0xA5),"only completed outgoing argument bytes survive");}
    Case short_value(trace);short_value.storage.short_read=0xB0001C;caught<UnsupportedCandidateNativeAbiPath>([&]{short_value.run();});check(short_value.cpu.exception_chain_head()==Case::bp-0x18,"short TLS DWORD retains installed source chain");
    Case thrown(trace);thrown.configure(20,1);thrown.storage.put(0x42528B28,0);thrown.set(cw,0x035F,2);
    thrown.reporters.hook=[&](const CandidateNativeMathReporterContext& c,bool crt){check(crt&&c.native.call.instruction==0x42048A6C,"real reporter entered before authored throw");throw Missing{};};
    caught<Missing>([&]{thrown.run();});check(thrown.storage.math_arguments.size()==1,"reporter throw prevents second Settings math call");thrown.poisoned();
}
} // namespace
int main(){try{
    for(bool trace:{false,true}){finite_goldens(trace);automatic_and_choices(trace);reporter_current_frame_and_raw80(trace);real_argument_rewrites_change_owned_policy(trace);terminal_and_epoch_prefixes(trace);saved_GP_and_failure_prefixes(trace);entry_alignment_and_argument_prefixes(trace);}
    std::ofstream file("settings-native-coverage.json");file<<"{\"rows\":[";bool comma=false;for(U a:coverage){if(comma)file<<',';file<<a;comma=true;}file<<"],\"public_entries\":"<<public_entries<<",\"trace_entries\":"<<trace_entries<<"}\n";
    file.close();check(bool(file),"source coverage receipt written");
    std::cout<<"candidate Settings native: "<<checks<<" checks passed; rows "<<coverage.size()<<" public "<<public_entries<<" traced "<<trace_entries<<"\n";return 0;
}catch(const std::exception& e){std::cerr<<"Settings native after "<<checks<<": "<<e.what()<<'\n';return 1;}}
