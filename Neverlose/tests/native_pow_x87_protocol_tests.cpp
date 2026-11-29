#include "fc/candidate_native_fp.hpp"
#include <algorithm>
#include <array>
#include <deque>
#include <functional>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <vector>

// Constructed instruction effects, independently derived from the selected
// encodings and Intel SDM093 state contracts. This is neither numerical pow
// evidence nor an execution of unmasked hardware instructions.
namespace {
using namespace fc;
using U = std::uint32_t;
using Op = CandidateNativeFpOpcode;
using F = CandidateNativeFpField;
using K = CandidateNativeFpFieldKey;
using B = CandidateNativeFpBytes;
using I = CandidateNativeFpInstruction;
using E = CandidateNativeFpInstructionEffects;
using C = CandidateNativeFpCompletion;
using WB = CandidateNativeFpWriteback;
using D = CandidateNativeFpResultDestination;
using Profile = CandidateNativeFpX87CompareStatusProfile;
constexpr K sw{F::X87StatusWord,0}, cw{F::X87ControlWord,0}, tw{F::X87TagWord,0};
constexpr U native_flags = 0x8D5;
constexpr std::array<Op,9> operations{
    Op::Fld1, Op::FcomSt, Op::FcompSt, Op::Fcompp, Op::Fucompp,
    Op::FucomipSt, Op::FsubrSt, Op::F2xm1, Op::Fyl2x};
static_assert(U(Op::Addsd)==14 && U(Op::FaddpSt)==51 && U(Op::Cvtsd2si32)==58);
static_assert(U(Op::Fld1)==59 && U(Op::FcomSt)==60 && U(Op::FcompSt)==61 &&
    U(Op::Fcompp)==62 && U(Op::Fucompp)==63 && U(Op::FucomipSt)==64 &&
    U(Op::FsubrSt)==65 && U(Op::F2xm1)==66 && U(Op::Fyl2x)==67);
std::size_t checks{};
const char* stage = "start";
void check(bool yes,const char* why) { ++checks; if(!yes) throw std::runtime_error(why); }
template<class Fn> void rejected(Fn fn,const char* why) {
    bool caught=false;
    try { fn(); } catch(const UnsupportedCandidateNativeAbiPath&) { caught=true; }
    check(caught,why);
}
B bytes(U value,U size=2) {
    B b{}; b.size=std::uint8_t(size);
    for(U n=0;n<size;++n) b.bytes[n]=std::uint8_t(value>>(8*n));
    return b;
}
U word(const B& b) {
    U result=0;
    for(U n=0;n<b.size&&n<4;++n) result|=U(b.bytes[n])<<(8*n);
    return result;
}
B power(U exponent) {
    B b{}; b.size=10; b.bytes[7]=0x80;
    b.bytes[8]=std::uint8_t(exponent); b.bytes[9]=std::uint8_t(exponent>>8);
    return b;
}
B indefinite() { B b=power(0x7FFF); b.bytes[7]=0xC0; b.bytes[9]=0xFF; return b; }
bool equal(const B& a,const B& b) {
    return a.size==b.size && std::equal(a.bytes.begin(),a.bytes.begin()+a.size,b.bytes.begin());
}
bool indexed(Op op) {
    return op==Op::FcomSt||op==Op::FcompSt||op==Op::FucomipSt||op==Op::FsubrSt;
}
bool comparison(Op op) {
    return op==Op::FcomSt||op==Op::FcompSt||op==Op::Fcompp||op==Op::Fucompp;
}
U pops(Op op) {
    return op==Op::Fcompp||op==Op::Fucompp?2u:
        op==Op::FcompSt||op==Op::FucomipSt||op==Op::Fyl2x?1u:0u;
}
bool numeric(Op op) { return op==Op::Fld1||op==Op::FsubrSt||op==Op::F2xm1||op==Op::Fyl2x; }
U destination(Op op,U top) {
    return op==Op::Fld1?(top+7)&7u:op==Op::FsubrSt||op==Op::Fyl2x?(top+1)&7u:top;
}
U fop(Op op) {
    constexpr std::array<U,9> values{0x1E8,0x0D1,0x0D9,0x6D9,0x2E9,0x7E9,0x4E1,0x1F0,0x1F1};
    return values[U(op)-59];
}
U tag(U original,U physical,U value) {
    return (original&~(3u<<(physical*2)))|(value<<(physical*2));
}
K raw(U physical) { return {F::X87PhysicalRegister,std::uint8_t(physical)}; }
struct Inputs final:CandidateNativeFpInputs {
    struct Cell { K key; U offset; std::uint8_t value; };
    std::vector<Cell> cells;
    std::vector<std::array<U,4>> reads;
    std::deque<B> acquired;
    std::function<void(K,U,U)> on_read;
    void set(K key,U offset,B b) {
        for(U n=0;n<b.size;++n) cells.push_back({key,offset+n,b.bytes[n]});
    }
    std::span<const std::uint8_t> bytes_at_entry(K key,U offset,U count) override {
        reads.push_back({U(key.field),key.index,offset,count});
        B b{}; b.size=std::uint8_t(count);
        for(U n=0;n<count;++n) {
            auto found=std::find_if(cells.rbegin(),cells.rend(),[&](const Cell& c) {
                return c.key==key&&c.offset==offset+n;
            });
            if(found==cells.rend()) throw UnsupportedCandidateNativeAbiPath("unavailable protocol input");
            b.bytes[n]=found->value;
        }
        acquired.push_back(b); const auto* retained=&acquired.back();
        const auto action=on_read;
        if(action) action(key,offset,count);
        return {retained->bytes.data(),count};
    }
    std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase,K,U,U) override {
        throw UnsupportedCandidateNativeAbiPath("no opaque protocol phase");
    }
};
struct Backend final:CandidateNativeFpInstructionBackend {
    E effect{}; U calls{}; std::function<void()> action;
    E prepare_instruction(const I&,const CandidateNativeFpReadView&) override {
        ++calls; if(action) action(); return effect;
    }
};
struct Case {
    Inputs input; CandidateNativeFpState fp{input,5967}; CandidateNativeConditionState flags{5967};
    Backend backend;
    explicit Case(bool defined_flags=true) { if(defined_flags) flags.apply({native_flags,0x895,0}); }
    auto prepare(const I& i) { return fp.prepare_instruction(i,backend,flags); }
    void run(const I& i) { auto prepared=prepare(i); fp.commit_instruction(prepared,flags); }
    void initial(U status,U tags,std::optional<U> control={}) {
        input.set(sw,0,bytes(status)); input.set(tw,0,bytes(tags));
        if(control) input.set(cw,0,bytes(*control));
    }
};
I request(Op op,bool mapped=false) {
    I i{}; i.opcode=op; i.logical_st_index=std::uint8_t(indexed(op)?1:0);
    i.origin.evidence_instruction=0x64010000+U(op)*4;
    if(mapped) {
        i.origin.virtual_instruction=0x75000000+U(op)*8;
        i.origin.code_selector=std::uint16_t{0x33}; i.origin.x87_opcode=std::uint16_t(fop(op));
        // Register forms must preserve FDP/DS even if an unrelated mapping exists.
        i.origin.memory_token=0x12345678; i.origin.data_selector=std::uint16_t{0x2B};
    }
    return i;
}
void write(E& e,K key,B value,U offset=0) { e.writes[e.write_count++]={key,offset,value}; }
void origins(E& e,const I& i) {
    for(F field:{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector}) {
        const auto value=field==F::X87Opcode?std::optional<U>{i.origin.x87_opcode}:
            field==F::X87InstructionPointer?i.origin.virtual_instruction:std::optional<U>{i.origin.code_selector};
        if(value) write(e,{field,0},bytes(*value,field==F::X87InstructionPointer?4u:2u));
        else e.unbound_environment_fields[e.unbound_environment_count++]={field,0};
    }
}
E effect(const I& i,U status,U detected=0,U pending=0) {
    E e{}; e.completion=C::Advanced; write(e,sw,bytes(status));
    e.detected_x87_causes=std::uint16_t(detected); e.pending_x87_causes_after=std::uint16_t(pending);
    origins(e,i); return e;
}
void erase_write(E& e,U n) {
    for(U k=n+1;k<e.write_count;++k) e.writes[k-1]=e.writes[k];
    --e.write_count;
}
void untouched_native_flags(Case& c) {
    check(c.flags.read(native_flags)==0x895,"register x87 operation preserves all native integer conditions");
}
void only_status_tags(Case& c,bool allow_control=false) {
    check(std::all_of(c.input.reads.begin(),c.input.reads.end(),[&](auto r) {
        return r[0]==U(F::X87StatusWord)||r[0]==U(F::X87TagWord)||
            (allow_control&&r[0]==U(F::X87ControlWord));
    }),"protocol validation does not acquire raw operands, XMM, MXCSR or code/data environment");
}
E ordinary(const I& i,U top,U old_tags=0) {
    const Op op=i.opcode; const U next=op==Op::Fld1?(top+7)&7u:(top+pops(op))&7u;
    // Independent relation/effect choices, not an arithmetic oracle.
    const U conditions=comparison(op)?0x4000u:op==Op::FucomipSt?0x4500u:0x100u;
    E e=effect(i,(next<<11)|conditions); U tags=old_tags;
    if(numeric(op)) { const U d=destination(op,top); write(e,raw(d),power(0x3FFF)); tags=tag(tags,d,0); }
    for(U n=0;n<pops(op);++n) tags=tag(tags,(top+n)&7u,3);
    write(e,tw,bytes(tags));
    if(op==Op::FucomipSt) e.conditions={native_flags,0x40,0};
    return e;
}

void normal_all_tops() {
    for(Op op:operations) for(U top=0;top<8;++top) {
        Case c; auto i=request(op); const U old_tags=op==Op::Fld1?tag(0,(top+7)&7u,3):0;
        const U old_status=(top<<11)|0x4700;
        c.initial(old_status,old_tags); c.backend.effect=ordinary(i,top,old_tags);
        auto p=c.prepare(i);
        check(p.completion()==C::Advanced&&p.writeback()==WB::None&&p.result_destination()==D::None,
            "normal constructed register effect has no external result");
        check(word(c.fp.read_field(sw,0,2))==old_status,"preparation does not publish status");
        c.fp.commit_instruction(p,c.flags); only_status_tags(c);
        const U wanted_top=op==Op::Fld1?(top+7)&7u:(top+pops(op))&7u;
        check(((word(c.fp.read_field(sw,0,2))>>11)&7u)==wanted_top,"all eight TOP values retain physical push/pop ownership");
        U wanted_tags=old_tags;
        if(numeric(op)) wanted_tags=tag(wanted_tags,destination(op,top),0);
        for(U n=0;n<pops(op);++n) wanted_tags=tag(wanted_tags,(top+n)&7u,3);
        check(word(c.fp.read_field(tw,0,2))==wanted_tags,"only result/popped physical tags change across byte boundaries");
        if(numeric(op)) check(equal(c.fp.read_field(raw(destination(op,top)),0,10),power(0x3FFF)),
            "numeric publication has the full selected physical destination");
        else rejected([&]{(void)c.fp.read_field(raw(top),0,10);},"comparison cannot invent unavailable source payload");
        if(op==Op::FucomipSt) check(c.flags.read(native_flags)==0x40,"Intel FUCOMIP equal outcome defines all six native conditions");
        else untouched_native_flags(c);
    }
}

void request_shapes() {
    for(Op op:operations) for(U fault=0;fault<8;++fault) {
        Case c; auto i=request(op); c.backend.effect=ordinary(i,0);
        switch(fault) {
        case 0:i.xmm_destination=1;break;
        case 1:i.xmm_source=1;break;
        case 2:i.logical_st_index=std::uint8_t(indexed(op)?0:1);break;
        case 3:i.logical_st_index=std::uint8_t(indexed(op)?2:7);break;
        case 4:i.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;break;
        case 5:i.operand_kind=CandidateNativeFpOperandKind::XmmRegister;break;
        case 6:i.operand_kind=CandidateNativeFpOperandKind::CapturedSigned32;break;
        case 7:i.captured_operand.size=1;break;
        }
        rejected([&]{(void)c.prepare(i);},"new register form rejects noncanonical operand/index shape");
        check(c.backend.calls==0&&c.input.reads.empty(),"bad request rejects before backend or input acquisition");
    }
}

void literal_wrap_cases() {
    { Case c; auto i=request(Op::Fcompp); c.initial(0x3800,0);
      c.input.set(raw(7),0,power(0x4000)); c.input.set(raw(0),0,power(0x4001)); c.backend.effect=effect(i,0x4800);
      write(c.backend.effect,tw,bytes(0xC003)); c.run(i);
      check(word(c.fp.read_field(sw,0,2))==0x4800&&word(c.fp.read_field(tw,0,2))==0xC003,
          "literal FCOMPP TOP7 equal comparison empties physical7 and0 and advances to1");
      check(equal(c.fp.read_field(raw(7),0,10),power(0x4000))&&equal(c.fp.read_field(raw(0),0,10),power(0x4001)),
          "double comparison pop changes both tags without destroying either physical payload"); }
    { Case c; auto i=request(Op::Fyl2x); c.initial(0x3800,0,0x37B);
      c.input.set(raw(7),0,power(0x4000)); c.input.set(raw(0),0,power(0x4001)); c.backend.effect=effect(i,0xB884,4,4);
      c.run(i); check(word(c.fp.read_field(sw,0,2))==0xB884&&word(c.fp.read_field(tw,0,2))==0,
          "literal newly unmasked FYL2X zero divide retains TOP7 and every source tag");
      check(equal(c.fp.read_field(raw(7),0,10),power(0x4000))&&equal(c.fp.read_field(raw(0),0,10),power(0x4001)),
          "unmasked ZE retains both prior physical payloads instead of publishing ST1"); }
    { Case c; auto i=request(Op::Fyl2x); c.initial(0x3800,0,0x35F); c.backend.effect=effect(i,0x80A0,0x20,0x20);
      write(c.backend.effect,raw(0),power(0x3FFF)); write(c.backend.effect,tw,bytes(0xC000)); c.run(i);
      check(word(c.fp.read_field(sw,0,2))==0x80A0&&word(c.fp.read_field(tw,0,2))==0xC000,
          "literal unmasked FYL2X precision publishes old physical0 and pops old physical7");
      check(equal(c.fp.read_field(raw(0),0,10),power(0x3FFF)),"precision retains the supplied rounded register payload"); }
    { Case c; auto i=request(Op::FsubrSt); c.initial(0x3800,0); c.backend.effect=effect(i,0x3900);
      write(c.backend.effect,raw(0),power(0x4000)); c.run(i);
      check(equal(c.fp.read_field(raw(0),0,10),power(0x4000))&&word(c.fp.read_field(sw,0,2))==0x3900,
          "literal DC E1 reverse subtraction writes old ST1 without popping");
      rejected([&]{(void)c.fp.read_field(raw(7),0,10);},"reverse subtraction cannot replace old ST0"); }
    { Case c; auto i=request(Op::Fld1); c.initial(0,0xC000); c.backend.effect=effect(i,0x3800);
      write(c.backend.effect,raw(7),power(0x3FFF)); write(c.backend.effect,tw,bytes(0)); c.run(i);
      check(equal(c.fp.read_field(raw(7),0,10),power(0x3FFF)),"FLD1 pushes exact positive extended one");
      only_status_tags(c); }
}

void sparse_input_runs() {
    struct CompareRow { Op op; U before,after,tag_before,tag_after; };
    constexpr CompareRow rows[]{{Op::FcomSt,0x0800,0x4800,0,0},
        {Op::FcompSt,0x1000,0x5800,0,0x30},{Op::Fcompp,0x0800,0x5800,0,0x3C}};
    for(auto row:rows) {
        Case c; auto i=request(row.op); c.input.set(sw,0,bytes(row.before)); c.input.set(tw,0,bytes(row.tag_before,1));
        c.backend.effect=effect(i,row.after);
        if(row.tag_after!=row.tag_before) write(c.backend.effect,tw,bytes(row.tag_after,1));
        c.run(i); only_status_tags(c);
        check(std::none_of(c.input.reads.begin(),c.input.reads.end(),[](auto r){return r[0]==U(F::X87TagWord)&&r[2]!=0;}),
            "same-byte comparison operands and pops never acquire the unrelated upper tag byte");
    }
    { Case c; auto i=request(Op::Fld1); c.input.set(sw,0,bytes(0)); c.input.set(tw,1,bytes(0xC0,1));
      c.backend.effect=effect(i,0x3800); write(c.backend.effect,raw(7),power(0x3FFF)); write(c.backend.effect,tw,bytes(0,1),1);
      c.run(i); only_status_tags(c);
      check(c.input.reads==std::vector<std::array<U,4>>{{U(F::X87StatusWord),0,0,2},{U(F::X87TagWord),0,1,1}},
          "healthy constant push needs only status and the actual target tag byte"); }
    { Case c; auto i=request(Op::Fyl2x); c.input.set(sw,0,bytes(0x2800)); c.input.set(tw,1,bytes(0,1));
      c.backend.effect=effect(i,0x3100); write(c.backend.effect,raw(6),power(0x3FFF)); write(c.backend.effect,tw,bytes(0x0C,1),1);
      c.run(i); only_status_tags(c);
      check(std::none_of(c.input.reads.begin(),c.input.reads.end(),[](auto r){return r[0]==U(F::X87TagWord)&&r[2]!=1;}),
          "same-byte FYL2X result/pop keeps unavailable lower tags lazy"); }
}

E pending_effect(const I& i) {
    E e{}; e.completion=C::ExceptionDelivered; e.detected_x87_causes=std::uint16_t{0};
    e.pending_x87_causes_after=std::uint16_t{1};
    e.delivery=CandidateNativeFpDelivery{16,0xFF81,0,1,i.origin,{}}; return e;
}
void pending_delivery() {
    for(Op op:operations) {
        Case c; auto i=request(op,true); c.input.set(sw,0,bytes(0xFF81)); c.input.set(cw,0,bytes(0x37E));
        c.backend.effect=pending_effect(i); c.run(i);
        check(word(c.fp.read_field(sw,0,2))==0xFF81,"old pending delivery preserves every status bit including C1");
        untouched_native_flags(c);
        check(std::all_of(c.input.reads.begin(),c.input.reads.end(),[](auto r) {
            return r[0]==U(F::X87StatusWord)||r[0]==U(F::X87ControlWord);
        }),"pending waiter needs no tags, operands or execution environment");
        for(U fault=0;fault<12;++fault) {
            Case bad; bad.input.set(sw,0,bytes(0xFF81)); bad.input.set(cw,0,bytes(0x37E));
            auto& e=bad.backend.effect; e=pending_effect(i);
            switch(fault) {
            case 0:e.conditions={0x890,0,0};break;
            case 1:e.detected_x87_causes=std::uint16_t{1};break;
            case 2:e.pending_x87_causes_after=std::uint16_t{2};break;
            case 3:e.delivery->native_vector=19;break;
            case 4:e.delivery->x87_status^=0x200;break;
            case 5:e.delivery->mxcsr_status=1;break;
            case 6:e.delivery->unmasked_causes=0;break;
            case 7:e.delivery->delivery_origin.virtual_instruction=0x1234;break;
            case 8:write(e,raw(0),power(0x3FFF));break;
            case 9:write(e,tw,bytes(0));break;
            case 10:write(e,sw,bytes(0xFD81));break;
            case 11:e.delivery.reset();break;
            }
            rejected([&]{(void)bad.prepare(i);},"pending delivery cannot execute flags, pop, raw result or another status/origin");
            untouched_native_flags(bad);
            check(std::none_of(bad.input.reads.begin(),bad.input.reads.end(),[](auto r) {
                return r[0]==U(F::X87TagWord)||r[0]==U(F::X87PhysicalRegister);
            }),"malformed pending envelope cannot force normal operand acquisition");
        }
    }
}

E masked_stack_effect(const I& i,U top,U& old_tags) {
    const Op op=i.opcode; old_tags=op==Op::Fld1?0u:tag(0,top,3);
    const U next=op==Op::Fld1?(top+7)&7u:(top+pops(op))&7u;
    const U conditions=comparison(op)||op==Op::FucomipSt?0x4500u:0x100u;
    E e=effect(i,(next<<11)|conditions|(op==Op::Fld1?0x200u:0u)|0x41u,1);
    U tags=old_tags;
    if(numeric(op)) { const U d=destination(op,top); write(e,raw(d),indefinite()); tags=tag(tags,d,2); }
    for(U n=0;n<pops(op);++n) tags=tag(tags,(top+n)&7u,3);
    write(e,tw,bytes(tags));
    if(op==Op::FucomipSt) e.conditions={native_flags,0x45,0};
    return e;
}
void masked_stack_faults() {
    for(Op op:operations) for(U top=0;top<8;++top) {
        Case c; auto i=request(op); U old_tags=0; c.backend.effect=masked_stack_effect(i,top,old_tags);
        c.initial((top<<11)|0x4700,old_tags,0x37F); c.run(i); only_status_tags(c,true);
        const U after=word(c.fp.read_field(sw,0,2));
        check((after&0x41)==0x41&&!(after&0x8080),"masked stack fault sets sticky IE/SF without a pending envelope");
        check((after&0x200)==(op==Op::Fld1?0x200u:0u),"push overflow and operand underflow have distinct C1");
        if(numeric(op)) check(equal(c.fp.read_field(raw(destination(op,top)),0,10),indefinite()),
            "masked arithmetic/push stack fault supplies extended indefinite at the actual destination");
        if(op==Op::FucomipSt) check(c.flags.read(native_flags)==0x45,"masked FUCOMIP stack fault reports unordered native flags");
        else untouched_native_flags(c);
    }
}

void unmasked_precomputation() {
    for(Op op:operations) {
        if(op==Op::Fld1) continue;
        for(U cause:{1u,2u,4u}) {
            if((op==Op::FucomipSt&&cause!=1)||(cause==4&&op!=Op::Fyl2x)) continue;
            Case c; auto i=request(op); const U top=7;
            c.initial(0x7F00,tag(0,top,cause==4?1u:2u),0x37Fu&~cause);
            const U conditions=comparison(op)||op==Op::FucomipSt?0x4500u:0x100u;
            c.backend.effect=effect(i,0x3800|conditions|0x8080|cause,cause,cause);
            if(op==Op::FucomipSt) c.backend.effect.conditions={0x890,0,0};
            c.run(i); only_status_tags(c,true);
            check((word(c.fp.read_field(sw,0,2))&0x3800)==0x3800,"new unmasked precompute cause suppresses the nominal pop");
            check(word(c.fp.read_field(tw,0,2))==tag(0,top,cause==4?1u:2u),"suppression retains actual source tags");
            rejected([&]{(void)c.fp.read_field(raw(destination(op,top)),0,10);},"suppression cannot manufacture numeric destination bytes");
            if(op==Op::FucomipSt) check(c.flags.read(native_flags)==5,"new invalid clears OF/SF/AF but retains existing ZF/PF/CF");
            else untouched_native_flags(c);
        }
    }
    { Case c; auto i=request(Op::Fld1); c.initial(0,0,0x37E); c.backend.effect=effect(i,0x82C1,1,1); c.run(i);
      check(word(c.fp.read_field(sw,0,2))==0x82C1&&word(c.fp.read_field(tw,0,2))==0,
          "unmasked FLD1 collision retains TOP while recording overflow C1 and sticky SF"); }
}

void register_result_exceptions() {
    for(Op op:{Op::FsubrSt,Op::F2xm1,Op::Fyl2x}) for(U cause:{8u,0x10u,0x20u}) {
        if(op==Op::F2xm1&&cause==8) continue;
        for(U top=0;top<8;++top) {
            Case c; auto i=request(op); c.initial(top<<11,0,0x37Fu&~cause);
            const U next=(top+pops(op))&7u; c.backend.effect=effect(i,(next<<11)|0x8080|cause,cause,cause);
            const B result=power(cause==8?0x1FFFu:cause==0x10?0x6000u:0x3FFFu);
            write(c.backend.effect,raw(destination(op,top)),result); U tags=0;
            if(pops(op)) tags=tag(tags,top,3);
            write(c.backend.effect,tw,bytes(tags)); auto p=c.prepare(i);
            c.fp.commit_instruction(p,c.flags);
            check(equal(c.fp.read_field(raw(destination(op,top)),0,10),result),"O/U/P retains the backend supplied adjusted or rounded result");
            check(((word(c.fp.read_field(sw,0,2))>>11)&7u)==next&&word(c.fp.read_field(tw,0,2))==tags,
                "unmasked register O/U/P commits its associated physical pop");
            untouched_native_flags(c);
        }
    }
}

void origins_and_missing_metadata() {
    for(Op op:operations) {
        Case c; auto i=request(op,true); U tags=op==Op::Fld1?0xC000u:0u;
        c.initial(0x4700,tags); c.input.set({F::X87DataPointer,0},0,bytes(0xABCDEF01,4));
        c.input.set({F::X87DataSelector,0},0,bytes(0x77)); c.backend.effect=ordinary(i,0,tags); c.run(i);
        check(word(c.fp.read_field({F::X87InstructionPointer,0},0,4))==*i.origin.virtual_instruction&&
            word(c.fp.read_field({F::X87InstructionSelector,0},0,2))==*i.origin.code_selector&&
            word(c.fp.read_field({F::X87Opcode,0},0,2))==fop(op),"all executed forms publish independently mapped FIP/CS/FOP");
        check(word(c.fp.read_field({F::X87DataPointer,0},0,4))==0xABCDEF01&&
            word(c.fp.read_field({F::X87DataSelector,0},0,2))==0x77,"register forms preserve prior FDP/DS rather than using unrelated current tokens");
        Case missing; auto sparse=request(op); missing.initial(0x4700,tags);
        missing.input.set({F::X87InstructionPointer,0},0,bytes(0x11112222,4));
        missing.input.set({F::X87Opcode,0},0,bytes(0x123)); missing.input.set({F::X87InstructionSelector,0},0,bytes(0x66));
        missing.backend.effect=ordinary(sparse,0,tags); missing.run(sparse);
        for(F field:{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector})
            rejected([&]{(void)missing.fp.read_field({field,0},0,field==F::X87InstructionPointer?4u:2u);},
                "missing executed origin explicitly replaces old metadata with unavailable data");
        check(std::none_of(missing.input.reads.begin(),missing.input.reads.end(),[](auto r) {
            return r[0]==U(F::X87Opcode)||r[0]==U(F::X87InstructionPointer)||r[0]==U(F::X87InstructionSelector);
        }),"origin unbinding never falls back to entry metadata or evidence VA");
    }
}

void malformed_effects() {
    for(Op op:operations) for(U fault=0;fault<22;++fault) {
        Case c; auto i=request(op); const U tags=op==Op::Fld1?0xC000u:0u;
        c.initial(0x4700,tags); auto& e=c.backend.effect; e=ordinary(i,0,tags);
        switch(fault) {
        case 0:e.completion=C::Unspecified;break;
        case 1:e.writeback=WB::Produced;e.result_destination=D::MemoryOperand;e.result=bytes(0,4);break;
        case 2:e.writeback=WB::Suppressed;break;
        case 3:e.conditions={0x890,0,0};break;
        case 4:e.conditions.undefined_mask=1;break;
        case 5:erase_write(e,0);break;
        case 6:e.writes[0].captured.size=1;break;
        case 7:e.writes[0].captured.bytes[1]^=8;break;
        case 8:e.writes[0].captured.bytes[0]^=0x40;break;
        case 9:e.writes[0].captured.bytes[0]^=0x80;break;
        case 10:e.detected_x87_causes=std::uint16_t{0x40};break;
        case 11:e.detected_x87_causes.reset();break;
        case 12:e.pending_x87_causes_after.reset();break;
        case 13:e.pending_x87_causes_after=std::uint16_t{1};break;
        case 14:write(e,{F::Mxcsr,0},bytes(0x1F80,4));break;
        case 15:write(e,cw,bytes(0x37F));break;
        case 16:{B b{};b.size=16;write(e,{F::XmmRegister,0},b);break;}
        case 17:write(e,raw(3),power(0x3FFF));break;
        case 18:{auto b=power(0x3FFF);b.size=9;write(e,raw(destination(op,0)),b,1);break;}
        case 19:for(U n=0;n<e.write_count;++n)if(e.writes[n].field==tw)e.writes[n].captured.bytes[0]^=0xC0;break;
        case 20:e.unbound_environment_count=2;break;
        case 21:e.delivery=CandidateNativeFpDelivery{16,0x8081,0,1,i.origin,{}};break;
        }
        rejected([&]{(void)c.prepare(i);},"invalid effect cannot publish a wrong role, width, status, cause, condition or origin");
        check(word(c.fp.read_field(sw,0,2))==0x4700&&word(c.fp.read_field(tw,0,2))==tags,
            "rejected effects leave the current stack status and tags untouched"); untouched_native_flags(c);
    }
}

void compare_profiles() {
    constexpr Profile profiles[]{Profile::IntelSdm093,
        Profile::ObservedAmdFamily26Model68Stepping0MicrosoftHv};
    for(Profile profile:profiles) for(U top=0;top<8;++top) for(U incoming_c1:{0u,0x200u}) {
        for(U outcome:{0u,1u,0x40u,0x45u}) {
            Case c; auto i=request(Op::FucomipSt); i.x87_compare_status_profile=profile;
            const bool observed=profile!=Profile::IntelSdm093;
            c.initial((top<<11)|0x4500|incoming_c1,0,observed?std::optional<U>{0x37F}:std::nullopt);
            const U wanted=((top+1)&7u)<<11|0x4500|(observed?incoming_c1:0u);
            c.backend.effect=effect(i,wanted); c.backend.effect.conditions={native_flags,outcome,0};
            write(c.backend.effect,tw,bytes(tag(0,top,3))); c.run(i);
            check(word(c.fp.read_field(sw,0,2))==wanted,"completed FUCOMIP status uses its declared Intel or measured C1 contract");
            check(c.flags.read(native_flags)==outcome,"FUCOMIP defines one complete legal comparison outcome and clears OF/SF/AF");
            only_status_tags(c,observed);
        }
        // Empty old ST0 clears C1 for both profiles, including a wrapping pop.
        Case empty; auto i=request(Op::FucomipSt); i.x87_compare_status_profile=profile;
        empty.initial((top<<11)|0x4700,tag(0,top,3),0x37F);
        empty.backend.effect=effect(i,(((top+1)&7u)<<11)|0x4541,1);
        empty.backend.effect.conditions={native_flags,0x45,0};
        write(empty.backend.effect,tw,bytes(tag(0,top,3))); empty.run(i);
        check(!(word(empty.fp.read_field(sw,0,2))&0x200),"both FUCOMIP profiles clear C1 on masked stack underflow");
    }
    // These literal states reproduce the selected instruction-state sequence;
    // they are constructed protocol inputs, not a claim that pow was executed.
    for(Profile profile:profiles) {
        Case c; auto push=request(Op::Fld1); c.initial(0,0,0x37F);
        c.backend.effect=effect(push,0x3A41,1); write(c.backend.effect,raw(7),indefinite());
        write(c.backend.effect,tw,bytes(0x8000)); c.run(push);
        auto compare=request(Op::FucomipSt); compare.x87_compare_status_profile=profile;
        const U wanted=profile==Profile::IntelSdm093?0x0041u:0x0241u;
        c.backend.effect=effect(compare,wanted); c.backend.effect.conditions={native_flags,0x45,0};
        write(c.backend.effect,tw,bytes(0xC000)); c.run(compare);
        check(word(c.fp.read_field(sw,0,2))==wanted&&word(c.fp.read_field(tw,0,2))==0xC000,
            "literal masked FLD1 collision then nonempty FUCOMIP distinguishes the two C1 profiles");
        check(equal(c.fp.read_field(raw(7),0,10),indefinite())&&c.flags.read(native_flags)==0x45,
            "FUCOMIP pop empties the tag while retaining the old indefinite payload");
    }
    for(U unmasked=1;unmasked<64;++unmasked) {
        Case c; auto i=request(Op::FucomipSt);
        i.x87_compare_status_profile=Profile::ObservedAmdFamily26Model68Stepping0MicrosoftHv;
        c.initial(0x4700,0,0x37Fu&~unmasked); c.backend.effect=ordinary(i,0);
        c.backend.effect.writes[0].captured=bytes(0x4F00);
        rejected([&]{(void)c.prepare(i);},"measured FUCOMIP advanced profile rejects every control setting with an unmasked exception");
        untouched_native_flags(c);
    }
    { Case c; auto i=request(Op::FucomipSt);
      i.x87_compare_status_profile=Profile::ObservedAmdFamily26Model68Stepping0MicrosoftHv;
      c.input.set(sw,0,bytes(0xFF81)); c.input.set(cw,0,bytes(0x37E)); c.backend.effect=pending_effect(i); c.run(i);
      check(word(c.fp.read_field(sw,0,2))==0xFF81,"observed profile prior pending delivery preserves C1 before its masked-execution gate");
      untouched_native_flags(c);
      check(c.input.reads.size()==2,"observed pending delivery does not query absent operands or execute its profile"); }
    for(Op op:operations) for(U invalid:{2u,0x7FFFFFFFu}) {
        Case c; auto i=request(op); i.x87_compare_status_profile=static_cast<Profile>(invalid);
        rejected([&]{(void)c.prepare(i);},"unknown comparison profile is rejected for every new form");
        check(!c.backend.calls&&c.input.reads.empty(),"unknown profile rejects before backend or lazy inputs");
    }
    for(Op op:operations) if(op!=Op::FucomipSt) {
        Case c; auto i=request(op); i.x87_compare_status_profile=profiles[1];
        rejected([&]{(void)c.prepare(i);},"measured profile is scoped to FUCOMIP alone");
        check(!c.backend.calls&&c.input.reads.empty(),"profile misuse has no backend or input side effects");
    }
    { Case c; I i{}; i.opcode=Op::Addsd; i.operand_kind=CandidateNativeFpOperandKind::XmmRegister;
      i.x87_compare_status_profile=profiles[1];
      rejected([&]{(void)c.prepare(i);},"otherwise valid legacy ADDSD request cannot opt into a new x87 profile");
      check(!c.backend.calls&&c.input.reads.empty(),"legacy comparison-profile misuse rejects before numerical backend"); }
    // Newly detected unmasked IE executes FUCOMIP's OF/SF/AF clearing while
    // preserving old CF/PF/ZF. A prior pending waiter above clears nothing.
    { Case c; auto i=request(Op::FucomipSt); c.initial(0x7F00,0,0x37E);
      c.backend.effect=effect(i,0xFD81,1,1); c.backend.effect.conditions={0x890,0,0}; c.run(i);
      check(word(c.fp.read_field(sw,0,2))==0xFD81&&word(c.fp.read_field(tw,0,2))==0,
          "literal new unmasked FUCOMIP invalid suppresses pop and clears only C1 in prior comparison status");
      check(c.flags.read(native_flags)==5,"new unmasked FUCOMIP invalid clears OF/SF/AF and preserves old CF/PF/ZF"); }
    { Case c{false}; auto i=request(Op::FucomipSt); c.initial(0x7F00,0,0x37E);
      c.backend.effect=effect(i,0xFD81,1,1); c.backend.effect.conditions={0x890,0,0}; c.run(i);
      check(c.flags.read(0x890)==0,"new invalid can define cleared OF/SF/AF without consuming unavailable comparison flags");
      rejected([&]{(void)c.flags.read(0x45);},"unmasked invalid leaves absent old comparison flags unavailable"); }
    for(U bad_flags:{0x890u,0x45u,0x8D4u,0x8D5u}) {
        Case c; auto i=request(Op::FucomipSt); c.initial(0x7F00,0,0x37E);
        c.backend.effect=effect(i,0xFD81,1,1); c.backend.effect.conditions={bad_flags,bad_flags==0x890u?1u:0u,0};
        rejected([&]{(void)c.prepare(i);},"new unmasked invalid cannot overwrite old comparison flags or leave a nonzero clear result");
    }
}

void cause_table() {
    // Literal instruction-class masks, not data-derived arithmetic fixtures.
    constexpr std::array<U,9> masks{0,3,3,3,3,1,0x3B,0x33,0x3F};
    for(U ordinal=0;ordinal<operations.size();++ordinal) for(U causes=0;causes<64;++causes) {
        const Op op=operations[ordinal]; Case c; auto i=request(op);
        const U initial_tags=op==Op::Fld1?0xC000u:0u;
        c.initial(0x4700,initial_tags,0x37F); auto& e=c.backend.effect; e=ordinary(i,0,initial_tags);
        e.detected_x87_causes=std::uint16_t(causes); e.writes[0].captured.bytes[0]=std::uint8_t(causes);
        const bool legal=!(causes&~masks[ordinal])&&(!(causes&1u)||causes==1);
        if(causes&1u) {
            if(comparison(op)) e.writes[0].captured.bytes[1]=std::uint8_t((word(e.writes[0].captured)|0x4500)>>8);
            if(op==Op::FucomipSt) e.conditions={native_flags,0x45,0};
        }
        if(legal) {
            c.run(i); check((word(c.fp.read_field(sw,0,2))&0x3F)==causes,
                "masked legal instruction-class causes become sticky without an invented pending fault");
        } else rejected([&]{(void)c.prepare(i);},"cause table rejects impossible classes and lower-priority causes combined with IE");
    }
    // Old SF is sticky even when this instruction detects a nonstack IE.
    for(Op op:operations) if(op!=Op::Fld1) {
        Case c; auto i=request(op); c.initial(0x4740,0,0x37F); c.backend.effect=ordinary(i,0);
        const U status=word(c.backend.effect.writes[0].captured)|0x41u|(comparison(op)?0x4500u:0u);
        c.backend.effect.writes[0].captured=bytes(status); c.backend.effect.detected_x87_causes=std::uint16_t{1};
        if(op==Op::FucomipSt)c.backend.effect.conditions={native_flags,0x45,0};
        c.run(i); check((word(c.fp.read_field(sw,0,2))&0x41)==0x41,"nonstack invalid does not clear an earlier sticky stack fault");
    }
}

void second_operand_and_undefined_conditions() {
    for(Op op:operations) if(op!=Op::Fld1&&op!=Op::F2xm1) for(U top=0;top<8;++top) {
        Case c; auto i=request(op); U ignored=0; c.backend.effect=masked_stack_effect(i,top,ignored);
        const U old_tags=tag(0,(top+1)&7u,3); c.initial((top<<11)|0x4700,old_tags,0x37F);
        U wanted=old_tags;
        if(numeric(op))wanted=tag(wanted,destination(op,top),2);
        for(U n=0;n<pops(op);++n)wanted=tag(wanted,(top+n)&7u,3);
        for(U n=0;n<c.backend.effect.write_count;++n)
            if(c.backend.effect.writes[n].field==tw)c.backend.effect.writes[n].captured=bytes(wanted);
        c.run(i); check(word(c.fp.read_field(tw,0,2))==wanted,
            "empty ST1 triggers the exact destination and zero/one/two-pop tag contract at every TOP");
        check(!(word(c.fp.read_field(sw,0,2))&0x200),"second-operand underflow clears C1");
    }
    for(Op op:{Op::Fld1,Op::FsubrSt,Op::F2xm1,Op::Fyl2x}) for(U condition_bits=0;condition_bits<8;++condition_bits) {
        const U undefined=(condition_bits&1?0x100u:0u)|(condition_bits&2?0x400u:0u)|(condition_bits&4?0x4000u:0u);
        Case c; auto i=request(op); const U tags=op==Op::Fld1?0xC000u:0u; c.initial(0x4700,tags);
        c.backend.effect=ordinary(i,0,tags);
        c.backend.effect.writes[0].captured=bytes((word(c.backend.effect.writes[0].captured)&~0x4500u)|undefined);
        c.run(i); check((word(c.fp.read_field(sw,0,2))&0x4500)==undefined,
            "undefined arithmetic/constant C0/C2/C3 are retained as supplied rather than normalized");
    }
    { Case c; auto i=request(Op::F2xm1); c.input.set(sw,0,bytes(0x2000)); c.input.set(tw,1,bytes(0x0C,1));
      c.backend.effect=effect(i,0x2100); write(c.backend.effect,raw(4),power(0x3FFF)); c.run(i);
      check(c.input.reads.size()==2,"F2XM1 consumes only ST0 tag and ignores empty ST1 and unavailable other tags"); }
    for(Op op:{Op::FcomSt,Op::FcompSt,Op::Fcompp,Op::Fucompp}) for(U comparison_bits:{0x400u,0x500u,0x4400u}) {
        Case c; auto i=request(op); c.initial(0x4700,0); c.backend.effect=ordinary(i,0);
        c.backend.effect.writes[0].captured=bytes((word(c.backend.effect.writes[0].captured)&~0x4500u)|comparison_bits);
        rejected([&]{(void)c.prepare(i);},"completed comparison cannot invent an incomplete comparison condition combination");
    }
    for(U supplied_c1:{0u,0x200u}) {
        Case c;auto i=request(Op::Fucompp);c.initial(0x4700,0);c.backend.effect=effect(i,0x5000|supplied_c1);
        write(c.backend.effect,tw,bytes(0x000F));c.run(i);
        check((word(c.fp.read_field(sw,0,2))&0x200)==supplied_c1,
            "non-underflow FUCOMPP leaves its undocumented C1 outcome supplied rather than imposing Intel FUCOMIP's rule");
    }
}

void detector_and_origin_adversaries() {
    constexpr std::array<F,5> fields{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector,
        F::X87DataPointer,F::X87DataSelector};
    constexpr std::array<U,5> old_values{0x3A5,0x71001234,0x22,0xEE001122,0x66};
    for(Op op:operations) for(U fault=0;fault<6;++fault) {
        Case c; auto i=request(op,true); c.input.set(sw,0,bytes(0xFF81)); c.input.set(cw,0,bytes(0x37E));
        for(U n=0;n<fields.size();++n)c.input.set({fields[n],0},0,
            bytes(old_values[n],fields[n]==F::X87InstructionPointer||fields[n]==F::X87DataPointer?4u:2u));
        c.backend.effect=pending_effect(i); CandidateNativeFpInstructionOrigin detector{};
        detector.evidence_instruction=0x6400ABCD; detector.x87_opcode=std::uint16_t{0x3A5};
        detector.virtual_instruction=0x71001234; detector.code_selector=std::uint16_t{0x22};
        detector.memory_token=0xEE001122; detector.data_selector=std::uint16_t{0x66};
        switch(fault) {
        case 1:detector.x87_opcode=std::uint16_t{0x3A4};break;
        case 2:detector.virtual_instruction=0x71001235;break;
        case 3:detector.code_selector=std::uint16_t{0x23};break;
        case 4:detector.memory_token=0xEE001123;break;
        case 5:detector.data_selector=std::uint16_t{0x67};break;
        }
        c.backend.effect.delivery->detection_origin=detector;
        if(!fault) {
            c.run(i); check(word(c.fp.read_field(sw,0,2))==0xFF81,
                "prior detector origin is checked against retained environment independently of the current waiter");
            check(c.input.reads.size()==7,"supplied five-field detector metadata acquires exactly its retained environment");
        } else rejected([&]{(void)c.prepare(i);},"pending detector cannot substitute the waiter's current origin or mismatch any retained field");
    }
    for(Op op:operations) for(U mappings=0;mappings<8;++mappings) {
        Case c; auto i=request(op,true); const U tags=op==Op::Fld1?0xC000u:0u;
        if(!(mappings&1))i.origin.x87_opcode.reset();
        if(!(mappings&2))i.origin.virtual_instruction.reset();
        if(!(mappings&4))i.origin.code_selector.reset();
        c.initial(0x4700,tags); c.backend.effect=ordinary(i,0,tags); c.run(i);
        check(c.backend.calls==1,"each partial code-origin mapping is independently representable without fabricated addresses");
        for(U n=0;n<3;++n) {
            const K key{fields[n],0}; const U count=n==1?4u:2u;
            if(mappings&(1u<<n)) check(word(c.fp.read_field(key,0,count))==(n==0?fop(op):n==1?0x75000000+U(op)*8:0x33),
                "available individual origin field is published exactly");
            else rejected([&]{(void)c.fp.read_field(key,0,count);},"missing individual origin field remains unavailable");
        }
    }
    for(Op op:operations) for(U fault=0;fault<5;++fault) {
        Case c; auto i=request(op,true); const U tags=op==Op::Fld1?0xC000u:0u;
        c.initial(0x4700,tags); c.backend.effect=ordinary(i,0,tags);
        switch(fault) {
        case 0:c.backend.effect.writes[1].captured.bytes[0]^=1;break;
        case 1:i.origin.x87_opcode=std::uint16_t{0x800};c.backend.effect.writes[1].captured=bytes(0x800);break;
        case 2:write(c.backend.effect,{F::X87DataPointer,0},bytes(*i.origin.memory_token,4));break;
        case 3:c.backend.effect.unbound_environment_fields[c.backend.effect.unbound_environment_count++]={F::X87DataSelector,0};break;
        case 4:c.backend.effect.unbound_environment_fields[c.backend.effect.unbound_environment_count++]={F::X87Opcode,0};break;
        }
        rejected([&]{(void)c.prepare(i);},"code-only register origin cannot fabricate an opcode, overwrite FDP/DS or unbind a supplied mapping");
    }
}

void exact_results_and_commit_boundaries() {
    struct RawTag { B value; U tag_value; };
    B zero{};zero.size=10; B negative_zero=zero;negative_zero.bytes[9]=0x80;
    B denormal=zero;denormal.bytes[0]=1; B pseudo=zero;pseudo.bytes[7]=0x80;
    B unnormal=power(0x4000);unnormal.bytes[7]=0x40;
    B infinity=power(0x7FFF);
    const std::array<RawTag,7> results{{{power(0x3FFF),0},{zero,1},{negative_zero,1},
        {denormal,2},{pseudo,2},{unnormal,2},{infinity,2}}};
    for(Op op:{Op::FsubrSt,Op::F2xm1,Op::Fyl2x}) for(const auto& result:results) for(U top=0;top<8;++top) {
        Case c; auto i=request(op); c.initial(top<<11,0); c.backend.effect=effect(i,(((top+pops(op))&7u)<<11));
        const U d=destination(op,top); write(c.backend.effect,raw(d),result.value);
        U tags=tag(0,d,result.tag_value); for(U n=0;n<pops(op);++n)tags=tag(tags,(top+n)&7u,3);
        write(c.backend.effect,tw,bytes(tags)); c.run(i);
        check(word(c.fp.read_field(tw,0,2))==tags&&equal(c.fp.read_field(raw(d),0,10),result.value),
            "full result payload determines valid/zero/special tag including negative zero and unsupported raw encodings");
    }
    for(Op op:{Op::Fld1,Op::FsubrSt,Op::F2xm1,Op::Fyl2x}) for(U fault=0;fault<5;++fault) {
        Case c; auto i=request(op); U initial_tags=op==Op::Fld1?0xC000u:0u;
        c.initial(0x4700,initial_tags); c.backend.effect=ordinary(i,0,initial_tags);
        const U raw_slot=1; // Origin fields are explicitly unbound in this effect.
        switch(fault) {
        case 0:c.backend.effect.writes[raw_slot].field.index=std::uint8_t((destination(op,0)+1)&7u);break;
        case 1:c.backend.effect.writes[raw_slot].captured.size=9;break;
        case 2:c.backend.effect.writes[raw_slot].offset=1;break;
        case 3:c.backend.effect.writes[2].captured.bytes[destination(op,0)/4]^=std::uint8_t(1u<<((destination(op,0)%4)*2));break;
        case 4:erase_write(c.backend.effect,raw_slot);break;
        }
        rejected([&]{(void)c.prepare(i);},"arithmetic/constant result cannot be omitted, partial, misdirected or inconsistently tagged");
    }
    for(U fault=0;fault<2;++fault) {
        Case c; auto i=request(Op::Fld1); c.initial(0,0xC000);c.backend.effect=effect(i,0x3800);
        B not_one=power(fault?0x4000:0xBFFF);write(c.backend.effect,raw(7),not_one);write(c.backend.effect,tw,bytes(0));
        rejected([&]{(void)c.prepare(i);},"FLD1 rejects a negative one or positive two despite the correct valid tag");
    }
    for(Op op:operations) for(U fault=0;fault<2;++fault) {
        Case c; auto i=request(op); U old_tags=0;c.backend.effect=masked_stack_effect(i,0,old_tags);
        c.initial(0x4700,old_tags,0x37F);
        if(!fault)c.backend.effect.writes[0].captured.bytes[1]^=2;
        else if(numeric(op))c.backend.effect.writes[1].captured=power(0x3FFF);
        else c.backend.effect.writes[0].captured.bytes[1]&=std::uint8_t{0xBF};
        rejected([&]{(void)c.prepare(i);},"stack fault requires its exact C1 and indefinite or unordered completed result");
    }
    for(U cause:{8u,0x10u,0x20u}) for(U top=0;top<8;++top) for(U fault=0;fault<3;++fault) {
        Case c;auto i=request(Op::Fyl2x);c.initial(top<<11,0,0x37Fu&~cause);
        const U next=(top+1)&7u; auto& e=c.backend.effect;e=effect(i,(next<<11)|0x8080|cause,cause,cause);
        write(e,raw((top+1)&7u),power(0x3FFF));write(e,tw,bytes(tag(0,top,3)));
        switch(fault) {
        case 0:erase_write(e,1);break;
        case 1:e.writes[0].captured=bytes((top<<11)|0x8080|cause);break;
        case 2:e.writes[2].captured=bytes(0);break;
        }
        rejected([&]{(void)c.prepare(i);},"new unmasked FYL2X O/U/P cannot suppress the required result or associated pop");
    }
    for(U top=0;top<8;++top) for(U fault=0;fault<3;++fault) {
        Case c; auto i=request(Op::Fyl2x); c.initial(top<<11,0,0x37B);
        auto& e=c.backend.effect;e=effect(i,(top<<11)|0x8084,4,4);
        if(fault==0)write(e,raw((top+1)&7u),power(0x3FFF));
        if(fault==1)write(e,tw,bytes(tag(0,top,3)));
        if(fault==2)e.writes[0].captured=bytes((((top+1)&7u)<<11)|0x8084);
        rejected([&]{(void)c.prepare(i);},"new unmasked FYL2X Z suppresses raw result, every tag write and the nominal pop");
    }
    for(Profile profile:{Profile::IntelSdm093,Profile::ObservedAmdFamily26Model68Stepping0MicrosoftHv}) for(U fault=0;fault<2;++fault) {
        Case c;auto i=request(Op::FucomipSt);i.x87_compare_status_profile=profile;c.initial(0x4700,0,0x37F);
        c.backend.effect=ordinary(i,0);const U correct=profile==Profile::IntelSdm093?0x4D00u:0x4F00u;
        c.backend.effect.writes[0].captured=bytes(correct^(fault?0x100u:0x200u));
        rejected([&]{(void)c.prepare(i);},"FUCOMIP cannot violate selected C1 or overwrite preserved C0/C2/C3");
    }
}

void transaction_atomicity() {
    for(Op op:operations) {
        auto i=request(op); const U tags=op==Op::Fld1?0xC000u:0u;
        { Case c; c.initial(0x4700,tags); c.backend.effect=ordinary(i,0,tags); auto p=c.prepare(i);
          c.flags.apply({1,0,0}); rejected([&]{c.fp.commit_instruction(p,c.flags);},"condition generation invalidates the whole prepared instruction");
          check(word(c.fp.read_field(sw,0,2))==0x4700,"stale condition ticket does not leak staged status"); }
        { Case c; c.initial(0x4700,tags); c.backend.effect=ordinary(i,0,tags); auto p=c.prepare(i);
          c.fp.write_field({F::Mxcsr,0},0,std::array<std::uint8_t,4>{0x80,0x3F,0,0});
          rejected([&]{c.fp.commit_instruction(p,c.flags);},"FP generation invalidates all prepared raw/tag/origin outputs");
          check(word(c.fp.read_field({F::Mxcsr,0},0,4))==0x3F80,"actual later FP mutation survives stale rejection"); }
        { Case c; c.initial(0x4700,tags); c.backend.effect=ordinary(i,0,tags);
          c.backend.action=[&]{c.flags.apply({1,0,0});};
          rejected([&]{(void)c.prepare(i);},"backend callback cannot change conditions then return publishable effects"); }
        { Case c; U old_tags=0; c.backend.effect=masked_stack_effect(i,0,old_tags); c.initial(0x4700,old_tags,0x37F);
          c.input.on_read=[&](K key,U,U) { if(key==cw) {c.input.on_read={};const auto b=bytes(0x77F);c.fp.write_field(cw,0,{b.bytes.data(),b.size});} };
          rejected([&]{(void)c.prepare(i);},"same pending-control provider replacement retains snapshot lifetime but rejects a stale result");
          check(word(c.fp.read_field(cw,0,2))==0x77F,"provider's real replacement is preserved without applying synthetic output"); }
    }
}

void observed_fucomip_denormal_causes() {
    // The observed Microsoft-Hv profile preserves a measured DE cause that the
    // Intel SDM093 contract does not list. These are constructed effects, not
    // numerical denormal probes or a broadened default Intel contract.
    for(U top=0;top<8;++top) for(U c1:{0u,0x200u}) for(U denormal_source:{0u,1u}) {
        Case c;auto i=request(Op::FucomipSt);
        i.x87_compare_status_profile=Profile::ObservedAmdFamily26Model68Stepping0MicrosoftHv;
        const U old_tags=tag(0,(top+denormal_source)&7u,2),next=(top+1)&7u;
        const U wanted_status=(next<<11)|0x4500|c1|2,wanted_tags=tag(old_tags,top,3);
        c.initial((top<<11)|0x4500|c1,old_tags,0x37F);
        c.backend.effect=effect(i,wanted_status,2);write(c.backend.effect,tw,bytes(wanted_tags));
        c.backend.effect.conditions={native_flags,denormal_source?0u:1u,0};c.run(i);
        check(word(c.fp.read_field(sw,0,2))==wanted_status,"observed FUCOMIP retains newly detected DE and its incoming nonempty C1");
        check(word(c.fp.read_field(tw,0,2))==wanted_tags,"observed denormal FUCOMIP performs its one physical pop at every TOP");
        check(c.flags.read(native_flags)==(denormal_source?0u:1u),"observed denormal comparison defines complete ordered integer flags");
        only_status_tags(c,true);
    }
    { Case c;auto i=request(Op::FucomipSt);
      i.x87_compare_status_profile=Profile::ObservedAmdFamily26Model68Stepping0MicrosoftHv;
      c.initial(0,2,0x37F);c.backend.effect=effect(i,0x0802,2);write(c.backend.effect,tw,bytes(3));
      c.backend.effect.conditions={native_flags,1,0};c.run(i);
      check(word(c.fp.read_field(sw,0,2))==0x0802&&word(c.fp.read_field(tw,0,2))==3&&c.flags.read(native_flags)==1,
          "literal observed denormal comparison SW0000 to0802 records DE instead of hiding it"); }
    for(U causes=0;causes<64;++causes) {
        Case c;auto i=request(Op::FucomipSt);
        i.x87_compare_status_profile=Profile::ObservedAmdFamily26Model68Stepping0MicrosoftHv;
        c.initial(0x4700,0,0x37F);c.backend.effect=effect(i,0x4F00|causes,causes);
        write(c.backend.effect,tw,bytes(3));c.backend.effect.conditions={native_flags,(causes&1)?0x45u:1u,0};
        if(causes<=2) {
            c.run(i);check((word(c.fp.read_field(sw,0,2))&0x3F)==causes,"observed FUCOMIP admits only no cause, IE alone, or DE alone");
        } else rejected([&]{(void)c.prepare(i);},"observed FUCOMIP rejects IE plus lower-priority DE and every unrelated cause class");
    }
    for(U top=0;top<8;++top) for(U c1:{0u,0x200u}) {
        Case c;auto i=request(Op::FucomipSt);c.initial((top<<11)|0x4500|c1,0,0x37F);
        c.backend.effect=effect(i,(((top+1)&7u)<<11)|0x4502,2);write(c.backend.effect,tw,bytes(tag(0,top,3)));
        c.backend.effect.conditions={native_flags,1,0};
        rejected([&]{(void)c.prepare(i);},"default Intel093 FUCOMIP still rejects newly detected DE despite a masked control");
        check(word(c.fp.read_field(sw,0,2))==((top<<11)|0x4500|c1),"Intel DE rejection publishes no synthetic status or pop");
    }
    { Case c;auto i=request(Op::FucomipSt);c.initial(0x3802,0,0x37F);
      c.backend.effect=effect(i,2);write(c.backend.effect,tw,bytes(0xC000));c.backend.effect.conditions={native_flags,1,0};c.run(i);
      check(word(c.fp.read_field(sw,0,2))==2,"Intel profile preserves an earlier sticky DE when this comparison detects no new DE"); }
    { Case c;auto i=request(Op::FucomipSt);
      i.x87_compare_status_profile=Profile::ObservedAmdFamily26Model68Stepping0MicrosoftHv;
      c.initial(0x4741,0,0x37F);c.backend.effect=effect(i,0x4F43,2);write(c.backend.effect,tw,bytes(3));
      c.backend.effect.conditions={native_flags,1,0};c.run(i);
      check(word(c.fp.read_field(sw,0,2))==0x4F43,"new observed DE preserves earlier sticky IE/SF without treating the old IE as a new priority conflict"); }
    for(U fault=0;fault<4;++fault) {
        Case c;auto i=request(Op::FucomipSt);
        i.x87_compare_status_profile=Profile::ObservedAmdFamily26Model68Stepping0MicrosoftHv;
        c.initial(0x4700,fault==0?3u:0u,fault==1?0x37Du:0x37Fu);
        c.backend.effect=effect(i,0x4F02,2);write(c.backend.effect,tw,bytes(3));c.backend.effect.conditions={native_flags,1,0};
        switch(fault) {
        case 0:c.backend.effect.writes[0].captured=bytes(0x4D42);c.backend.effect.conditions.value=0x45;break;
        case 1:break;
        case 2:c.backend.effect.pending_x87_causes_after=std::uint16_t{2};break;
        case 3:c.backend.effect.writes[0].captured=bytes(0x4D02);break;
        }
        rejected([&]{(void)c.prepare(i);},"observed DE cannot replace stack IE, run unmasked, invent pending DE, or normalize preserved C1");
        untouched_native_flags(c);
    }
    { Case c;auto i=request(Op::FucomipSt);
      i.x87_compare_status_profile=Profile::ObservedAmdFamily26Model68Stepping0MicrosoftHv;
      c.input.set(sw,0,bytes(0x8282));c.input.set(cw,0,bytes(0x37D));
      auto& e=c.backend.effect;e.completion=C::ExceptionDelivered;e.detected_x87_causes=std::uint16_t{0};
      e.pending_x87_causes_after=std::uint16_t{2};e.delivery=CandidateNativeFpDelivery{16,0x8282,0,2,i.origin,{}};c.run(i);
      check(word(c.fp.read_field(sw,0,2))==0x8282,"prior pending DE delivers before the observed masked-execution profile and preserves C1");
      untouched_native_flags(c);check(c.input.reads.size()==2,"prior pending DE acquires only status/control and never normal operands"); }
}
}

int main() {
    try {
        stage="normal/TOP"; normal_all_tops(); stage="request shape"; request_shapes();
        stage="literal wrap"; literal_wrap_cases(); stage="sparse inputs"; sparse_input_runs();
        stage="prior pending"; pending_delivery(); stage="masked stack"; masked_stack_faults();
        stage="precompute suppression"; unmasked_precomputation(); stage="register O/U/P"; register_result_exceptions();
        stage="origin mapping"; origins_and_missing_metadata(); stage="malformed effects"; malformed_effects();
        stage="comparison profiles"; compare_profiles(); stage="cause table"; cause_table();
        stage="second operand and undefined conditions"; second_operand_and_undefined_conditions();
        stage="detector and origin adversaries"; detector_and_origin_adversaries();
        stage="result and commit boundaries"; exact_results_and_commit_boundaries();
        stage="atomicity"; transaction_atomicity();
        stage="observed FUCOMIP denormal"; observed_fucomip_denormal_causes();
        std::cout<<"pow x87 protocol: "<<checks<<" checks passed; constructed effects only, no numerical hardware execution\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"pow x87 protocol after "<<checks<<" ("<<stage<<"): "<<e.what()<<'\n'; return 1;
    }
}
