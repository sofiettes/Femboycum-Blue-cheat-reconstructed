#include "native_cmpeqps_fixture.hpp"
#include <algorithm>
#include <functional>
#include <iostream>
#include <vector>
#include <xmmintrin.h>

namespace {
using U = std::uint32_t;
using B = fc::CandidateNativeFpBytes;
using F = fc::CandidateNativeFpField;
using K = fc::CandidateNativeFpFieldKey;
using I = fc::CandidateNativeFpInstruction;
using O = fc::CandidateNativeFpOpcode;
using Kind = fc::CandidateNativeFpOperandKind;
using E = fc::CandidateNativeFpInstructionEffects;
using Completion = fc::CandidateNativeFpCompletion;
using Words = std::array<U, 4>;
constexpr U All = 0x8D5;
std::size_t checks = 0;
const char* stage = "start";
[[noreturn]] void fail(const char* why) { throw fc::UnsupportedCandidateNativeAbiPath(why); }
void check(bool yes, const char* why) { ++checks; if (!yes) fail(why); }
template<class Function> void rejected(Function&& fn, const char* why) {
    bool caught = false;
    try { fn(); } catch (const fc::UnsupportedCandidateNativeAbiPath&) { caught = true; }
    check(caught, why);
}
B integer(U value) {
    B out{}; out.size = 4;
    for (U i = 0; i < 4; ++i) out.bytes[i] = static_cast<std::uint8_t>(value >> (8 * i));
    return out;
}
U word(B value) {
    check(value.size == 4, "exact MXCSR word"); U out = 0;
    for (U i = 0; i < 4; ++i) out |= U(value.bytes[i]) << (8 * i);
    return out;
}
B vector(Words value) {
    B out{}; out.size = 16;
    for (U lane = 0; lane < 4; ++lane) for (U byte = 0; byte < 4; ++byte)
        out.bytes[lane * 4 + byte] = static_cast<std::uint8_t>(value[lane] >> (8 * byte));
    return out;
}
Words words(B value) {
    check(value.size == 16, "exact full packed result"); Words out{};
    for (U lane = 0; lane < 4; ++lane) for (U byte = 0; byte < 4; ++byte)
        out[lane] |= U(value.bytes[lane * 4 + byte]) << (8 * byte);
    return out;
}
void put(fc::CandidateNativeFpState& fp, K key, B value) {
    fp.write_field(key, 0, {value.bytes.data(), value.size});
}
struct Inputs final : fc::CandidateNativeFpInputs {
    struct Row { K key; B value; };
    std::vector<Row> rows;
    std::vector<K> reads;
    std::array<std::uint8_t, 16> scratch{};
    std::function<void(K)> hook;
    std::span<const std::uint8_t> bytes_at_entry(K key, U offset, U count) override {
        reads.push_back(key);
        if (hook) hook(key);
        for (const auto& r : rows) if (r.key == key) {
            check(offset == 0 && count == r.value.size, "only exact consumed field extent requested");
            std::copy_n(r.value.bytes.begin(), count, scratch.begin());
            return {scratch.data(), count};
        }
        fail("unused FP input acquired");
    }
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase, K, U, U) override {
        fail("unexpected opaque phase in arithmetic fixture");
    }
};
struct Case {
    Inputs input;
    fc::CandidateNativeFpState fp{input, 2930};
    fc::CandidateNativeConditionState flags{2930};
    I instruction{};
    U control;
    Words left;
    Case(O opcode, U mxcsr, Words a, Words b, U destination = 3, U source = 7, bool memory = false)
        : control(mxcsr), left(a) {
        input.rows.push_back({{F::Mxcsr, 0}, integer(mxcsr)});
        input.rows.push_back({{F::XmmRegister, static_cast<std::uint8_t>(destination)}, vector(a)});
        if (!memory && source != destination)
            input.rows.push_back({{F::XmmRegister, static_cast<std::uint8_t>(source)}, vector(b)});
        instruction.opcode = opcode;
        instruction.origin.evidence_instruction = 0x41490000;
        instruction.origin.virtual_instruction = 0x502930;
        instruction.origin.code_selector = std::uint16_t{0x1B};
        instruction.xmm_destination = static_cast<std::uint8_t>(destination);
        instruction.xmm_source = memory ? 0 : static_cast<std::uint8_t>(source);
        instruction.operand_kind = memory ? Kind::CapturedMemory : Kind::XmmRegister;
        if (memory) { instruction.captured_operand = vector(b); instruction.origin.memory_token = 0x123400; }
        flags.apply({All, 0x814, 0});
    }
};
struct Canned final : fc::CandidateNativeFpInstructionBackend {
    E effect{};
    std::size_t calls = 0;
    E prepare_instruction(const I&, const fc::CandidateNativeFpReadView&) override { ++calls; return effect; }
};
E normal(const I& i, Words value, U status) {
    E e{}; e.completion = Completion::Advanced; e.write_count = 2;
    e.writes[0] = {{F::XmmRegister, i.xmm_destination}, 0, vector(value)};
    e.writes[1] = {{F::Mxcsr, 0}, 0, integer(status)}; return e;
}
E delivered(const I& i, U status, U causes) {
    E e{}; e.completion = Completion::ExceptionDelivered; e.write_count = 1;
    e.writes[0] = {{F::Mxcsr, 0}, 0, integer(status)};
    e.delivery = fc::CandidateNativeFpDelivery{19, 0, status, causes, i.origin, i.origin}; return e;
}
void execute(Case& c, NativeCmpEqPsFixture& hardware, Words expected, U new_flags) {
    auto ticket = c.fp.prepare_instruction(c.instruction, hardware, c.flags);
    check(ticket.completion() == Completion::Advanced &&
        ticket.writeback() == fc::CandidateNativeFpWriteback::None &&
        ticket.result_destination() == fc::CandidateNativeFpResultDestination::None && ticket.result_bytes().size == 0,
        "masked arithmetic has no external writeback");
    check(words(c.fp.read_field({F::XmmRegister, c.instruction.xmm_destination}, 0, 16)) == c.left &&
        word(c.fp.read_field({F::Mxcsr, 0}, 0, 4)) == c.control && c.flags.read(All) == 0x814,
        "prepare publishes no lane, status or integer flag");
    c.fp.commit_instruction(ticket, c.flags);
    check(words(c.fp.read_field({F::XmmRegister, c.instruction.xmm_destination}, 0, 16)) == expected,
        "all four literal lane results, including signed zeros and NaN payloads");
    check(word(c.fp.read_field({F::Mxcsr, 0}, 0, 4)) == (c.control | new_flags),
        "aggregate status preserves controls and sticky bits");
    check(c.flags.read(All) == 0x814 && hardware.last_host_restored,
        "integer flags and complete saved host image preserved");
    const auto needed = c.instruction.operand_kind == Kind::CapturedMemory ||
        c.instruction.xmm_source == c.instruction.xmm_destination ? 2u : 3u;
    check(c.input.reads.size() == needed, "only needed MXCSR and original XMM sources acquired once");
}
void literals(NativeCmpEqPsFixture& hardware){
 stage="literal lane masks and register aliases";
 struct Row{Words a,b,e;U causes;};
 const Row rows[]{
  {{0,0x80000000,0x3F800000,0xBF800000},{0x80000000,0,0x3F800001,0xBF800000},{0xFFFFFFFF,0xFFFFFFFF,0,0xFFFFFFFF},0},
  {{0x7F800000,0xFF800000,0x7FC12345,0xFFC00001},{0x7F800000,0x7F800000,0x7FC12345,0},{0xFFFFFFFF,0,0,0},0},
  {{0x7F812345,0x3F800000,0x7FC00001,0},{0x7F812345,0x7F812345,0,0x7F812345},{0,0,0,0},1},
  {{1,0x80000001,0x007FFFFF,0x00800000},{1,0,0x007FFFFE,0x00800000},{0xFFFFFFFF,0,0,0xFFFFFFFF},2}
 };
 for(const auto& r:rows)for(U d=0;d<8;++d)for(U s=0;s<8;++s){Case c(O::CmpEqPs,0x1F80,r.a,r.b,d,s);Words expected=r.e;U causes=r.causes;if(d==s){causes=0;for(U n=0;n<4;++n){const U magnitude=r.a[n]&0x7FFFFFFFu;expected[n]=magnitude>0x7F800000u?0u:0xFFFFFFFFu;if(magnitude>0x7F800000u&&!(r.a[n]&0x00400000u))causes|=1;if(magnitude&&magnitude<0x00800000u)causes|=2;}}execute(c,hardware,expected,causes);}
 stage="RC DAZ FTZ and old sticky controls";
 for(U rc=0;rc<4;++rc)for(U daz=0;daz<((hardware.mxcsr_mask&0x40)?2u:1u);++daz)for(U ftz=0;ftz<((hardware.mxcsr_mask&0x8000)?2u:1u);++ftz)for(U sticky:{0u,0x15u,0x3Fu}){
  Case c(O::CmpEqPs,0x1F80|(rc<<13)|(daz<<6)|(ftz<<15)|sticky,{1,0x80000001,0x3F800000,0x7FC00001},{0,0x80000000,0x3F800000,0});execute(c,hardware,{daz?0xFFFFFFFFu:0u,daz?0xFFFFFFFFu:0u,0xFFFFFFFF,0},daz?0u:2u);
 }
}
void protocol(NativeCmpEqPsFixture& hardware){
 stage="canonical register-only requests and masked-host refusal";check(U(O::CmpEqPs)==35,"stable additive CMPEQPS35 opcode");Case model(O::CmpEqPs,0x1F80,{},{});std::vector<I> invalid;
 for(Kind k:{Kind::None,Kind::CapturedMemory,Kind::CapturedSigned32}){I i=model.instruction;i.operand_kind=k;i.captured_operand.size=k==Kind::CapturedMemory?16:0;invalid.push_back(i);}
 for(U n:{1u,8u}){I i=model.instruction;i.logical_st_index=std::uint8_t(n);invalid.push_back(i);}
 {I i=model.instruction;i.xmm_destination=8;invalid.push_back(i);}{I i=model.instruction;i.xmm_source=8;invalid.push_back(i);}{I i=model.instruction;i.captured_operand.size=1;invalid.push_back(i);}
 for(auto i:invalid){Case c(O::CmpEqPs,0x1F80,{},{});Canned b;rejected([&]{(void)c.fp.prepare_instruction(i,b,c.flags);},"malformed request rejected");check(b.calls==0&&c.input.reads.empty(),"request rejection precedes backend and all inputs");}
 for(U controls:{0x1F00u,0x1E80u,0x11F80u}){Case c(O::CmpEqPs,controls,{},{});const auto old=hardware.executions;rejected([&]{(void)c.fp.prepare_instruction(c.instruction,hardware,c.flags);},"unmasked or reserved host control rejected");check(hardware.executions==old&&c.input.reads==std::vector<K>{{F::Mxcsr,0}},"unsafe host request precedes both full XMM acquisitions");}
 stage="atomic full mask and exception protocol";
 const std::vector<std::function<void(E&)>> mutations{
  [](E& e){e.writes[0].captured=vector({1,0,0,0});},[](E& e){e.writes[0].captured.size=4;},[](E& e){e.writes[0].offset=1;},[](E& e){e.write_count=1;},
  [](E& e){e.writes[1].captured=integer(0x1F84);},[](E& e){e.writes[1].captured=integer(0x3F80);},[](E& e){e.conditions.known_mask=1;},[](E& e){e.conditions.undefined_mask=1;},
  [](E& e){e.detected_x87_causes=std::uint16_t{0};},[](E& e){e.unbound_environment_count=1;e.unbound_environment_fields[0]={F::X87InstructionPointer,0};},[](E& e){e.writeback=fc::CandidateNativeFpWriteback::Suppressed;}
 };
 for(const auto& mutate:mutations){Case c(O::CmpEqPs,0x1F80,{1,2,3,4},{});Canned b;b.effect=normal(c.instruction,{},c.control);mutate(b.effect);rejected([&]{(void)c.fp.prepare_instruction(c.instruction,b,c.flags);},"malformed CMPEQPS delta rejected");check(words(c.fp.read_field({F::XmmRegister,3},0,16))==c.left&&word(c.fp.read_field({F::Mxcsr,0},0,4))==c.control&&c.flags.read(All)==0x814,"malformed delta publishes no partial flags/numeric/controls");}
 for(U cause:{1u,2u})for(U sticky:{0u,0x3Fu}){const U control=(0x1F80u&~(cause<<7))|sticky;Case c(O::CmpEqPs,control,{1,2,3,4},{});Canned b;b.effect=delivered(c.instruction,control|cause,cause);auto p=c.fp.prepare_instruction(c.instruction,b,c.flags);check(p.completion()==Completion::ExceptionDelivered,"mapped unmasked #XM suppresses destination");c.fp.commit_instruction(p,c.flags);check(words(c.fp.read_field({F::XmmRegister,3},0,16))==c.left&&word(c.fp.read_field({F::Mxcsr,0},0,4))==(control|cause)&&c.flags.read(All)==0x814,"mapped delivery commits only aggregate MXCSR");}
 for(U cause:{4u,8u,0x10u,0x20u}){Case c(O::CmpEqPs,0x1F80u&~(cause<<7),{},{});Canned b;b.effect=delivered(c.instruction,c.control|cause,cause);rejected([&]{(void)c.fp.prepare_instruction(c.instruction,b,c.flags);},"impossible comparison exception cause rejected");}
 {Case c(O::CmpEqPs,0x1F01,{},{});Canned b;b.effect=normal(c.instruction,{0xFFFFFFFF,0,0,0},c.control);auto p=c.fp.prepare_instruction(c.instruction,b,c.flags);c.fp.commit_instruction(p,c.flags);check(words(c.fp.read_field({F::XmmRegister,3},0,16))[0]==0xFFFFFFFF,"old unmasked sticky alone may advance");}
 {Case c(O::CmpEqPs,0x1F00,{},{});Canned b;b.effect=normal(c.instruction,{},0x1F01);rejected([&]{(void)c.fp.prepare_instruction(c.instruction,b,c.flags);},"new unmasked invalid cannot advance normally");}
 stage="immutable source snapshot and joint generations";
 {Case c(O::CmpEqPs,0x1F80,{0,1,2,3},{});c.input.hook=[&](K k){if(k==K{F::Mxcsr,0})put(c.fp,{F::XmmRegister,3},vector({7,8,9,10}));};rejected([&]{(void)c.fp.prepare_instruction(c.instruction,hardware,c.flags);},"provider replacing live XMM invalidates in-flight ticket safely");check(words(c.fp.read_field({F::XmmRegister,3},0,16))==Words{7,8,9,10},"legitimate live provider mutation remains visible");}
 {Case c(O::CmpEqPs,0x1F80,{},{});Canned b;b.effect=normal(c.instruction,{},c.control);auto p=c.fp.prepare_instruction(c.instruction,b,c.flags);c.flags.apply({1,1,0});rejected([&]{c.fp.commit_instruction(p,c.flags);},"condition generation invalidates comparison ticket");}
}
}
int main(){try{NativeCmpEqPsFixture hardware;literals(hardware);protocol(hardware);std::cout<<"native CMPEQPS: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<stage<<": "<<e.what()<<" after "<<checks<<" checks\n";return 1;}}