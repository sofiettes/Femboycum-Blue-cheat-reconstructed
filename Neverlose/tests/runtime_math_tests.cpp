#include "fc/runtime_math_trace.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <intrin.h>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <vector>

namespace {
using namespace fc;
using U=std::uint32_t; using W=std::uint64_t; using R=CandidateNativeRegister;
using F=CandidateNativeFpField; using K=CandidateNativeFpFieldKey; using B=CandidateNativeFpBytes;
using O=CandidateNativeFpOpcode;
constexpr K cw{F::X87ControlWord,0}, sw{F::X87StatusWord,0}, tags{F::X87TagWord,0}, mx{F::Mxcsr,0};
int checks=0; std::set<U> coverage; std::ofstream audit; U next_fixture=0;
void check(bool value,const char* why) { ++checks; if(!value) throw std::runtime_error(why); }
template<class Fn> void rejected(Fn&& fn,const char* why) {
    bool threw=false; try { fn(); } catch(const UnsupportedCandidateNativeAbiPath&) { threw=true; } check(threw,why);
}
B integer(W value,U size) {
    B b{}; b.size=static_cast<std::uint8_t>(size);
    for(U i=0;i<size;++i) b.bytes[i]=static_cast<std::uint8_t>(value>>(i*8)); return b;
}
std::span<const std::uint8_t> span(const B& b) { return {b.bytes.data(),b.size}; }
W number(std::span<const std::uint8_t> b) { W n=0; for(U i=0;i<b.size();++i) n|=W(b[i])<<(i*8); return n; }
W number(B b) { return number(span(b)); }
B raw80(W binary64) {
    B b{}; b.size=10; const U exponent=static_cast<U>((binary64>>52)&0x7FF); W sig=binary64&0xFFFFFFFFFFFFFull;
    U ext=0;
    if(exponent==0x7FF) { ext=0x7FFF; sig=0x8000000000000000ull|(sig<<11); }
    else if(exponent) { ext=exponent+15360; sig=0x8000000000000000ull|(sig<<11); }
    else if(sig) { U high=0; for(W n=sig;n>>1;n>>=1) ++high; sig<<=63-high; ext=15309+high; }
    for(U i=0;i<8;++i) b.bytes[i]=static_cast<std::uint8_t>(sig>>(i*8));
    ext|=static_cast<U>((binary64>>48)&0x8000); b.bytes[8]=static_cast<std::uint8_t>(ext); b.bytes[9]=static_cast<std::uint8_t>(ext>>8); return b;
}
struct Region { U base; std::vector<std::uint8_t> bytes; };
struct Event { U va,token,count; bool write; std::vector<std::uint8_t> bytes; };
struct Storage final : CandidateStorageEffects {
    std::vector<Region> regions{{0xE0000,std::vector<std::uint8_t>(0x40000,0xD3)},
        {0x42165690,std::vector<std::uint8_t>(0x48,0)}, {0x42528B28,std::vector<std::uint8_t>(4,0)},
        {0x42076800,std::vector<std::uint8_t>(8,0)}};
    std::vector<Event> events; U identity=++next_fixture,current=0,deny_va=0,deny_token=0,short_va=0;
    void log(bool write,U token,std::span<const std::uint8_t> value) {
        if(!audit.is_open()) return;
        audit<<"{\"fixture\":"<<std::dec<<identity<<",\"kind\":\""<<(write?"write":"read")<<"\",\"va\":\""<<std::hex<<current<<"\",\"token\":\""<<token<<"\",\"bytes\":\"";
        for(auto b:value) audit<<std::setw(2)<<std::setfill('0')<<static_cast<U>(b);
        audit<<"\"}\n";
    }
    std::span<std::uint8_t> raw(U token,U count) {
        for(auto& r:regions) if(token>=r.base && W(token-r.base)+count<=r.bytes.size()) return {r.bytes.data()+token-r.base,count};
        throw UnsupportedCandidateNativeAbiPath("fixture missing memory extent");
    }
    std::span<std::uint8_t> bind_bytes(U token,U count) override { return raw(token,count); }
    std::span<const std::uint8_t> read_bytes(U token,U count) override {
        auto b=raw(token,count); events.push_back({current,token,count,false,{b.begin(),b.end()}}); log(false,token,b);
        return b.first(count-(short_va==current && count ? 1u:0u));
    }
    void write_bytes(U token,std::span<const std::uint8_t> value) override {
        if(current==deny_va && token==deny_token) throw UnsupportedCandidateNativeAbiPath("fixture unavailable output extent");
        auto b=raw(token,static_cast<U>(value.size())); std::copy(value.begin(),value.end(),b.begin());
        events.push_back({current,token,static_cast<U>(value.size()),true,{value.begin(),value.end()}});
        log(true,token,value);
    }
    void put(U token,W value,U count=4) { auto b=integer(value,count); auto to=raw(token,count); std::copy_n(b.bytes.begin(),count,to.begin()); }
    W get(U token,U count=4) { return number(raw(token,count)); }
    U allocate_41da7b7c(U) override { throw UnsupportedCandidateNativeAbiPath("no fixture allocation"); }
    void copy_4200c9a0(U,U,U) override { throw UnsupportedCandidateNativeAbiPath("no fixture copy"); }
    void dispose_41da7be5(U,U) override { throw UnsupportedCandidateNativeAbiPath("no fixture disposal"); }
    void dispose_aligned_41da7bf3(U,U,U) override { throw UnsupportedCandidateNativeAbiPath("no fixture aligned disposal"); }
};
using Fields=std::map<std::pair<U,U>,B>;
struct FpInputs final : CandidateNativeFpInputs {
    std::map<W,Fields> phases; std::vector<K> entry_queries; std::vector<std::pair<W,K>> phase_queries;
    std::span<const std::uint8_t> bytes_at_entry(K key,U,U) override {
        entry_queries.push_back(key); throw UnsupportedCandidateNativeAbiPath("fixture unbound entry FP bytes");
    }
    std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase phase,K key,U offset,U count) override {
        phase_queries.emplace_back(phase.ordinal,key); auto found=phases.at(phase.ordinal).find({static_cast<U>(key.field),key.index});
        if(found==phases.at(phase.ordinal).end() || offset+count>found->second.size) throw UnsupportedCandidateNativeAbiPath("fixture missing captured phase FP bytes");
        return {found->second.bytes.data()+offset,count};
    }
};
struct Phase { std::array<U,8> gp; std::vector<Region> regions; };
struct AbiInputs final : CandidateNativeAbiInputs {
    std::map<W,Phase> phases; std::vector<std::pair<W,R>> queries;
    std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase phase,U token,U count) override {
        for(auto& r:phases.at(phase.ordinal).regions) if(token>=r.base && W(token-r.base)+count<=r.bytes.size()) return {r.bytes.data()+token-r.base,count};
        throw UnsupportedCandidateNativeAbiPath("fixture missing exact phase stack");
    }
    U register_after_call(CandidateNativeCallPhase phase,R reg) override { queries.emplace_back(phase.ordinal,reg); return phases.at(phase.ordinal).gp[static_cast<U>(reg)]; }
    U exception_chain_head_at_entry() override { throw UnsupportedCandidateNativeAbiPath("unused fixture FS head"); }
    U exception_chain_head_after_call(CandidateNativeCallPhase) override { throw UnsupportedCandidateNativeAbiPath("unused fixture phase FS head"); }
};
struct Trace final : RuntimeMathSourceTrace {
    Storage& storage; std::vector<U> rows;
    explicit Trace(Storage& s):storage(s) {}
    void instruction(U va) override {
        rows.push_back(va); coverage.insert(va); storage.current=va;
        if(audit.is_open()) audit<<"{\"fixture\":"<<std::dec<<storage.identity<<",\"kind\":\"instruction\",\"va\":\""<<std::hex<<va<<"\"}\n";
    }
    bool saw(U va) const { return std::find(rows.begin(),rows.end(),va)!=rows.end(); }
};
struct Reporters final : CandidateNativeMathReporterEffects {
    std::function<void(const CandidateNativeMathReporterContext&,bool)> call;
    void report_420454d7(const CandidateNativeMathReporterContext& c) override { if(!call) throw std::runtime_error("unexpected NaN reporter"); call(c,false); }
    void report_42027064(const CandidateNativeMathReporterContext& c) override { if(!call) throw std::runtime_error("unexpected CRT reporter"); call(c,true); }
};
struct Fixture {
    static constexpr U outer=0x100000,argument=outer-8;
    Storage storage; AbiInputs abi; FpInputs inputs; CandidateNativeAbiState cpu;
    CandidateNativeFpState fp; CandidateNativeConditionState conditions;
    RuntimeMathFixtureFp instructions; Reporters reporters; Trace trace;
    explicit Fixture(bool bind_ecx=true):cpu(storage,{0xE0000,0x120000,"authored full reached stack fixture"},abi,73),fp(inputs,73),conditions(73),trace(storage) {
        for(U i=0;i<8;++i) if(bind_ecx || static_cast<R>(i)!=R::Ecx) cpu.define_register(static_cast<R>(i),0xA0B00000+i);
        cpu.define_register(R::Esp,argument); cpu.define_register(R::Ebp,0x101000);
        set(cw,0x037F,2); set(sw,0,2); set(tags,0xFFFF,2); set(mx,0x1F80,4);
        storage.put(0x42528B28,1); storage.put(0x42165690,0x3FF0000000000000ull,8); storage.put(0x42165698,0x3FF0000000000000ull,8);
        storage.put(0x421656A0,0x433,8); storage.put(0x421656A8,0x433,8);
        storage.put(0x421656C0,0x7FF,8); storage.put(0x421656C8,0,8);
        storage.put(0x421656D0,0x8000000000000000ull,8); storage.put(0x42076800,0x3FF0000000000000ull,8);
    }
    void set(K key,W value,U size) { const auto b=integer(value,size); fp.write_field(key,0,span(b)); }
    void set_raw(K key,B value) { fp.write_field(key,0,span(value)); }
    U top() { return (static_cast<U>(number(fp.read_field(sw,0,2)))>>11)&7; }
    B st0() { return fp.read_field({F::X87PhysicalRegister,static_cast<std::uint8_t>(top())},0,10); }
    void value(W expected,const char* why) { const auto got=st0(),wanted=raw80(expected); check(got.size==10 && std::equal(got.bytes.begin(),got.bytes.begin()+10,wanted.bytes.begin()),why); }
    CandidateNativeCallBoundary enter(W value) { storage.put(argument,value,8); cpu.define_register(R::Esp,argument); return cpu.begin_call(0x414C5210,5); }
    void run(W value,RuntimeMathSourceEntry entry=RuntimeMathSourceEntry::Math) {
        const auto call=enter(value); evaluate_runtime_math_source_traced(entry,call,cpu,fp,conditions,instructions,reporters,trace);
    }
    void caller_fstp32(U token) {
        CandidateNativeFpInstruction i{}; i.opcode=O::Fstp32; i.origin.evidence_instruction=0x414C5215; i.origin.memory_token=token;
        auto p=fp.prepare_instruction(i,instructions,conditions); check(p.writeback()==CandidateNativeFpWriteback::Produced,"caller direct FSTP32 produced no output");
        const auto b=p.result_bytes(); cpu.write_stack_bytes(token,span(b)); fp.commit_instruction(p,conditions);
    }
    void captured(const CandidateNativeMathReporterContext& c,Fields fields) {
        Phase phase{}; for(U i=0;i<8;++i) phase.gp[i]=c.entry_gp.read_register(static_cast<R>(i));
        phase.gp[static_cast<U>(R::Esp)]=c.native.call.pre_call_esp; phase.regions=storage.regions;
        abi.phases.emplace(c.native.call.phase.ordinal,std::move(phase)); inputs.phases.emplace(c.native.call.phase.ordinal,std::move(fields));
    }
};
Fields empty_fp(U control=0x037F) {
    return {{{static_cast<U>(F::X87ControlWord),0},integer(control,2)},{{static_cast<U>(F::X87StatusWord),0},integer(0,2)},
        {{static_cast<U>(F::X87TagWord),0},integer(0xFFFF,2)}};
}
void fast_goldens() {
    struct Golden { W input,output; U store; };
    constexpr Golden cases[]={
        {0x3FF47AE140000000ull,0x4000000000000000ull,0x4203017F},
        {0x3FD47AE140000000ull,0x3FF0000000000000ull,0x420301A2},
        {0xBFF47AE140000000ull,0xBFF0000000000000ull,0x42030118},
        {0xBFD47AE140000000ull,0x8000000000000000ull,0},
        {0,0,0x420301A2},{0x8000000000000000ull,0x8000000000000000ull,0},
        {1,0x3FF0000000000000ull,0x420301A2},{0x8000000000000001ull,0x8000000000000000ull,0},
        {0x432FFFFFFFFFFFFFull,0x4330000000000000ull,0x4203017F},
        {0xC32FFFFFFFFFFFFFull,0xC32FFFFFFFFFFFFEull,0x42030118},
        {0x4330000000000000ull,0x4330000000000000ull,0},{0xC330000000000000ull,0xC330000000000000ull,0},
        {0x7FEFFFFFFFFFFFFFull,0x7FEFFFFFFFFFFFFFull,0},{0xFFEFFFFFFFFFFFFFull,0xFFEFFFFFFFFFFFFFull,0},
        {0x7FF0000000000000ull,0x7FF0000000000000ull,0},{0xFFF0000000000000ull,0xFFF0000000000000ull,0},
        {0x3FF0000000000000ull,0x3FF0000000000000ull,0x4203017F},
        {0xBFF0000000000000ull,0xBFF0000000000000ull,0x42030118}};
    for(const auto& g:cases) {
        Fixture f; f.run(g.input); f.value(g.output,"fast source returned wrong raw80");
        check(f.storage.get(Fixture::argument,8)==(g.store?g.output:g.input),"fast argument rewrite differs from independent golden");
        std::vector<U> writes; for(const auto& e:f.storage.events) if(e.write && e.token==Fixture::argument && e.count==8) writes.push_back(e.va);
        check(writes==(g.store?std::vector<U>{g.store}:std::vector<U>{}),"fast argument store occurred at wrong source row");
        check(f.cpu.reg(R::Esp).read()==Fixture::argument,"fast physical RET ESP differs");
        check(f.inputs.entry_queries.empty(),"source fast path acquired unused entry FP fields");
    }
    for(U mode:{0x1F80u,0x1FC0u,0x9FC0u}) {
        Fixture f; f.set(mx,mode,4); f.run(1); f.value(mode&0x40?0:0x3FF0000000000000ull,"source DAZ result differs");
        check(f.storage.get(Fixture::argument,8)==(mode&0x40?0:0x3FF0000000000000ull),"DAZ raw argument store differs");
    }
}
void classifier() {
    struct Golden { W bits; U code; };
    constexpr Golden cases[]={{0x7FF0000000000000ull,1},{0xFFF0000000000000ull,2},{0x7FF8000000000001ull,3},
        {0xFFF8000000000001ull,3},{0x7FF0000000000001ull,4},{0xFFF0000000000001ull,4},
        {0x7FF0000100000000ull,4},{0,0},{0x3FF0000000000000ull,0},{0xFFFFFFFFFFFFFull,0}};
    for(const auto& g:cases) {
        Fixture f; f.run(g.bits,RuntimeMathSourceEntry::Classifier);
        check(f.cpu.reg(R::Eax).read()==g.code,"classifier native branch code differs");
        check(f.instructions.instructions.empty() && f.inputs.entry_queries.empty(),"integer classifier invoked FP binding");
        check(f.cpu.reg(R::Ebp).read()==0x101000,"classifier parent BP restore differs");
        if(g.bits==0x7FF0000000000001ull) check(f.trace.saw(0x42044841)&&f.trace.saw(0x42044843),"classifier lost NEG to SBB carry path");
    }
    for(W value:{0x7FF8000000000001ull,0x7FF0000000000001ull,0x7FF0000100000000ull,0x3FF0000000000000ull}) {
        Fixture f(false); f.run(value,RuntimeMathSourceEntry::Classifier);
        check(f.cpu.reg(R::Eax).read()==((value>>52)==0x7FF?((value&0x8000000000000ull)?3u:4u):0u),"masked direct classifier returned wrong code with missing upper ECX");
        check(f.cpu.reg(R::Ecx).read_masked(0xFFFF)==((value>>48)&0x7FF8),"masked direct classifier lost known CX output");
        rejected([&] { (void)f.cpu.reg(R::Ecx).read_masked(0xFFFF0000); },"classifier invented incoming preserved ECX upper bits");
        check(f.cpu.reg(R::Ecx).read_masked(0xFFFF)==((value>>48)&0x7FF8),"missing preserved upper query lost source CX bits");
    }
    Fixture missing(false); missing.cpu.reg(R::Ecx).write_masked(0xFFFF,0x1234);
    rejected([&] { missing.run(0x3FF0000000000000ull,RuntimeMathSourceEntry::RoundLeaf); },"native PUSH ECX accepted missing upper bits");
    check(missing.trace.rows.back()==0x42051538 && missing.instructions.instructions.empty(),"missing pushed GP ran beyond actual prefix");
}
void finite_fallback() {
    struct Golden { W input,output; };
    constexpr Golden cases[]={{0x3FF4000000000000ull,0x4000000000000000ull},{0xBFF4000000000000ull,0xBFF0000000000000ull},
        {0x4000000000000000ull,0x4000000000000000ull},{0xBFD0000000000000ull,0x8000000000000000ull}};
    for(const auto& g:cases) for(U gate:{0u,1u,2u}) {
        Fixture f;
        if(gate==0) f.storage.put(0x42528B28,0);
        if(gate==1) f.set(mx,0x3F80,4);
        if(gate==2) f.set(cw,0x027F,2); // still gate compatible, use direct fallback entry
        f.run(g.input,gate==2?RuntimeMathSourceEntry::Fallback:RuntimeMathSourceEntry::Math);
        f.value(g.output,"finite fallback raw80 result differs");
        check(f.storage.get(Fixture::argument,8)==g.input,"finite fallback rewrote original argument");
        check(number(f.fp.read_field(cw,0,2))==(gate==2?0x027F:0x037F),"fallback did not restore actual saved CW");
        check(f.cpu.reg(R::Ebx).read()==0xA0B00000 && f.cpu.reg(R::Esi).read()==0xA0B00001 && f.cpu.reg(R::Ebp).read()==0x101000,"fallback saved GP epilogue differs");
        check(f.trace.saw(0x4205153D)&&f.trace.saw(0x42044956)&&f.trace.saw(0x42048AB2),"fallback bypassed round/setter/stack instructions");
        check(f.inputs.entry_queries.empty(),"fallback acquired unused incoming FP bytes");
    }
    for(W bits:{0x7FF0000000000000ull,0xFFF0000000000000ull,0x7FF8000000001234ull,0x7FF0000000001234ull}) {
        Fixture f; f.storage.put(0x42528B28,0); f.run(bits); f.value(bits|((bits&0xFFFFFFFFFFFFFull)?0x8000000000000ull:0),"exceptional fallback raw80 differs");
        check(f.trace.saw(0x420447EF)&&f.trace.saw(0x42048A78),"exceptional fallback skipped classifier/restore");
        check(f.storage.get(Fixture::argument,8)==bits,"exceptional fallback rewrote original argument");
    }
}
void reporters_and_phases() {
    for(W bits:{0x7FF0000000000001ull,0xFFF8000000001234ull}) {
        Fixture f; U calls=0;
        f.reporters.call=[&](const auto& c,bool crt) {
            ++calls; check(!crt && c.native.call.instruction==0x42030145,"wrong NaN reporter phase");
            const U s=c.native.call.entry_esp; auto& m=c.native.storage;
            check(number(m.read_bytes(s+4,4))==Fixture::argument && number(m.read_bytes(s+8,4))==Fixture::argument && number(m.read_bytes(s+12,4))==Fixture::argument,"NaN reporter did not receive three identical argument pointers");
            check(number(m.read_bytes(s+16,4))==0x3EC,"NaN reporter code differs");
            const auto replacement=integer(0x4002000000000000ull,8); m.write_bytes(Fixture::argument,span(replacement));
            f.captured(c,empty_fp());
        };
        f.run(bits); check(calls==1,"NaN reporter count differs"); f.value(0x4002000000000000ull,"post-reporter FLD used stale original argument");
        check(!f.inputs.phase_queries.empty()&&!f.abi.queries.empty(),"NaN caller did not acquire actual post-call state");
    }
    {
        Fixture redirected; constexpr U reached=Fixture::argument+0x100;
        redirected.reporters.call=[&](const auto& c,bool crt) {
            check(!crt,"redirected NaN fixture reached wrong reporter");
            redirected.storage.put(reached,0x414C5215); redirected.storage.put(reached+4,0x4017000000000000ull,8);
            redirected.captured(c,empty_fp());
            redirected.abi.phases.at(c.native.call.phase.ordinal).gp[static_cast<U>(R::Esp)]=reached-0x10;
        };
        redirected.run(0x7FF8000000000001ull); redirected.value(0x4017000000000000ull,"caller ignored actual redirected reporter ESP");
        check(redirected.cpu.reg(R::Esp).read()==reached+4,"redirected physical RET address/ESP differs");
    }
    Fixture f; f.storage.put(0x42528B28,0); f.set(cw,0x035F,2); U calls=0;
    f.reporters.call=[&](const auto& c,bool crt) {
        ++calls; check(crt && c.native.call.instruction==0x42048A6C,"wrong finite precision reporter");
        const U s=c.native.call.entry_esp; auto& m=c.native.storage;
        check(number(m.read_bytes(s+4,4))==0x10 && number(m.read_bytes(s+8,4))==0xC,"precision reporter code/category differs");
        check(number(m.read_bytes(s+12,8))==0x3FF4000000000000ull && number(m.read_bytes(s+20,8))==0x4000000000000000ull,"precision reporter original/rounded order differs");
        check(number(m.read_bytes(s+28,4))==0x035F,"precision reporter saved CW differs");
        auto fields=empty_fp(0x027F); fields[{static_cast<U>(F::X87StatusWord),0}]=integer(0x3800,2);
        fields[{static_cast<U>(F::X87TagWord),0}]=integer(0x3FFF,2);
        fields[{static_cast<U>(F::X87PhysicalRegister),7}]=raw80(0x4026000000000000ull); f.captured(c,std::move(fields));
    };
    f.run(0x3FF4000000000000ull); check(calls==1,"precision reporter count differs");
    f.value(0x4026000000000000ull,"fallback overwrote actual reporter returned ST0");
    check(number(f.fp.read_field(cw,0,2))==0x027F,"fallback invented a post-reporter saved CW restore");
    check(!f.trace.saw(0x42048AB7),"reporter path incorrectly ran ordinary setter restore");
}
void caller_alias_and_raw_narrowing() {
    Fixture f;
    f.run(0x3FF47AE140000000ull); f.caller_fstp32(Fixture::outer);
    check(f.storage.get(Fixture::outer)==0x40000000,"first raw80 caller FSTP32 differs");
    f.run(0x3FD47AE140000000ull); f.caller_fstp32(Fixture::outer);
    // The selected Settings word is the very same live argument storage. Its
    // actual source-owned rewrite is now read through the joined backing.
    check(f.storage.get(Fixture::argument)==0 && f.storage.get(Fixture::outer)==0x3F800000,"52CC argument alias or caller selector bytes differ");
    check(number(f.cpu.storage().read_bytes(Fixture::argument,4))==0,"later selected-word read saw stale argument bytes");
    Fixture direct;
    // 1 + 2^-24 + 2^-63 is just ABOVE the binary32 halfway. A prior binary64
    // narrowing would erase 2^-63 and round to 1; actual raw80 FSTP32 rounds up.
    B raw=integer(0x8000008000000001ull,8); raw.size=10; raw.bytes[8]=0xFF; raw.bytes[9]=0x3F;
    direct.set(sw,0x3800,2); direct.set(tags,0x3FFF,2); direct.set_raw({F::X87PhysicalRegister,7},raw);
    direct.caller_fstp32(Fixture::outer);
    check(direct.storage.get(Fixture::outer)==0x3F800001,"direct raw80 FSTP32 suffered binary64 double rounding");
    check((number(direct.fp.read_field(tags,0,2))&0xC000)==0xC000 && direct.top()==0,"direct FSTP32 did not commit actual POP");
}
void pending_and_missing_prefixes() {
    Fixture f; f.set(sw,0x20,2); f.storage.put(Fixture::argument,0x035F); f.storage.put(Fixture::argument+4,0xFFFF);
    f.cpu.define_register(R::Esp,Fixture::argument); const auto call=f.cpu.begin_call(0x414C5210,5);
    evaluate_runtime_math_source_traced(RuntimeMathSourceEntry::ControlWord,call,f.cpu,f.fp,f.conditions,f.instructions,f.reporters,f.trace);
    check(f.trace.rows.size()>=3 && std::vector<U>(f.trace.rows.end()-3,f.trace.rows.end())==std::vector<U>{0x42044959,0x4204495D,0x4204495E},"pending FLDCW prevented native MOVSX/LEAVE/RET prefix");
    check(f.cpu.reg(R::Eax).read()==0x037F && number(f.fp.read_field(cw,0,2))==0x035F,"setter saved CW return or pending mask differs");
    check(f.storage.get(Fixture::argument-12)==0xA0B0037F && f.storage.get(Fixture::argument-16)==0xA0B0035F,"setter two-byte stores lost incoming pushed ECX upper words");
    for(O opcode:{O::Fnstcw,O::FnstswAx}) {
        CandidateNativeFpInstruction nonwaiting{}; nonwaiting.opcode=opcode;
        auto pending=f.fp.prepare_instruction(nonwaiting,f.instructions,f.conditions);
        check(pending.completion()==CandidateNativeFpCompletion::Advanced && pending.writeback()==CandidateNativeFpWriteback::Produced,"nonwaiting store delivered pending x87 cause");
        const auto result=pending.result_bytes();
        if(opcode==O::Fnstcw) check(number(result)==0x035F,"pending FNSTCW returned wrong actual CW");
        f.fp.commit_instruction(pending,f.conditions);
    }
    CandidateNativeFpInstruction wait{}; wait.opcode=O::Wait; wait.origin.evidence_instruction=0x414C521F;
    auto p=f.fp.prepare_instruction(wait,f.instructions,f.conditions);
    check(p.completion()==CandidateNativeFpCompletion::ExceptionDelivered && p.delivery()->unmasked_causes==0x20,"later WAIT did not deliver pending precision cause");
    f.fp.commit_instruction(p,f.conditions);
    Fixture missing; missing.set(cw,0x0B7F,2); missing.storage.deny_va=0x4205153F;
    // RoundLeaf own BP = E-4, local = BP-8 = argument-16.
    missing.storage.deny_token=Fixture::argument-16;
    rejected([&] { missing.run(0x3FF4000000000000ull,RuntimeMathSourceEntry::RoundLeaf); },"missing FSTP destination did not fail");
    check(missing.trace.rows.back()==0x4205153F && !missing.trace.saw(0x42051542),"missing store ran past exact native prefix");
    missing.value(0x4000000000000000ull,"failed store popped or reverted already-rounded ST0");
    check(missing.top()==7 && (number(missing.fp.read_field(tags,0,2))&0xC000)!=0xC000,"failed store committed its staged POP");
    Fixture short_input; short_input.storage.short_va=0x420300D0;
    rejected([&] { short_input.run(0x3FF4000000000000ull); },"short native MOVQ argument read was padded");
    check(short_input.trace.rows.back()==0x420300D0,"short operand consumed later source rows");
}
void direct_instruction_bounds() {
    Fixture f; f.set(sw,0x3800,2); f.set(tags,0x3FFC,2);
    f.set_raw({F::X87PhysicalRegister,7},raw80(0x3FF0000000000000ull));
    f.set_raw({F::X87PhysicalRegister,0},raw80(0x4000000000000000ull));
    CandidateNativeFpInstruction add{}; add.opcode=O::FaddSt; add.logical_st_index=1; add.origin.evidence_instruction=0x42048A5F;
    auto p=f.fp.prepare_instruction(add,f.instructions,f.conditions); f.fp.commit_instruction(p,f.conditions);
    f.value(0x4008000000000000ull,"isolated FADD ST1 opcode produced wrong raw80");
    const auto kept=f.fp.read_field({F::X87PhysicalRegister,0},0,10),wanted=raw80(0x4000000000000000ull);
    check(std::equal(kept.bytes.begin(),kept.bytes.begin()+10,wanted.bytes.begin()),"FADD ST1 overwrote its source register");
    Fixture unsupported; unsupported.set(cw,0x035F,2);
    CandidateNativeFpInstruction fld{}; fld.opcode=O::Fld64; fld.operand_kind=CandidateNativeFpOperandKind::CapturedMemory; fld.captured_operand=integer(0x3FF0000000000000ull,8);
    rejected([&] { (void)unsupported.fp.prepare_instruction(fld,unsupported.instructions,unsupported.conditions); },"bounded fixture silently implemented unmasked numeric x87");
    Fixture mismatch; mismatch.set(sw,0x3800,2); mismatch.set(tags,0x3FFF,2); mismatch.set_raw({F::X87PhysicalRegister,7},raw80(0));
    CandidateNativeFpInstruction round{}; round.opcode=O::Frndint;
    rejected([&] { (void)mismatch.fp.prepare_instruction(round,mismatch.instructions,mismatch.conditions); },"bounded fixture accepted inconsistent consumed full tag");
}
} // namespace
int main(int argc,char** argv) {
    static_assert(sizeof(void*)==4);
    try {
        alignas(16) std::array<std::uint8_t,512> before{},after{}; _fxsave(before.data());
        if(argc>=3) audit.open(argv[2]);
        fast_goldens(); classifier(); finite_fallback(); reporters_and_phases(); caller_alias_and_raw_narrowing(); pending_and_missing_prefixes(); direct_instruction_bounds();
        _fxsave(after.data());
        check(std::equal(before.begin(),before.begin()+5,after.begin()) && std::equal(before.begin()+24,before.begin()+28,after.begin()+24),"authored instruction binding leaked host x87 control/status/tag or MXCSR state");
        if(argc>=2) { std::ofstream out(argv[1]); for(U va:coverage) out<<std::hex<<va<<'\n'; }
        std::cout<<"private 217-row math source: "<<checks<<" checks passed, "<<coverage.size()<<" native rows reached\n";
        return 0;
    } catch(const std::exception& error) { std::cerr<<"math source after "<<checks<<": "<<error.what()<<'\n'; return 1; }
}
