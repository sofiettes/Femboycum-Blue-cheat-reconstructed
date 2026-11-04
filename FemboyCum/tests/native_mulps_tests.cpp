#include "native_mulps_fixture.hpp"
#include "native_mulps_literals.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "fc/candidate_storage.hpp"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <vector>

namespace {
using U = std::uint32_t;
using W = std::uint64_t;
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
std::size_t checks = 0, control_cases = 0, literal_cases = 0, isolated_cases = 0;
std::size_t rejected_requests = 0, malformed_cases = 0, reentrant_cases = 0, synthetic_delivery_cases = 0;
std::size_t needed_xmm_cases = 0;
const char* stage = "start";

[[noreturn]] void fail(const char* why) { throw fc::UnsupportedCandidateNativeAbiPath(why); }
void check(bool yes, const char* why) { ++checks; if (!yes) fail(why); }
template<class Function> void rejected(Function&& fn, const char* why) {
    bool caught = false;
    try { fn(); } catch (const std::exception&) { caught = true; }
    check(caught, why);
}
template<class Function> void stale(Function&& fn) {
    bool caught = false;
    try { fn(); } catch (const std::exception& error) { caught = std::strstr(error.what(), "stale") != nullptr; }
    check(caught, "shape-valid reentrancy must reach the final stale-generation check");
}
B integer(U value) {
    B out{}; out.size = 4;
    for (U i = 0; i < 4; ++i) out.bytes[i] = static_cast<std::uint8_t>(value >> (8 * i));
    return out;
}
U word(B value) {
    check(value.size == 4, "exact four-byte word");
    U out = 0;
    for (U i = 0; i < 4; ++i) out |= U(value.bytes[i]) << (8 * i);
    return out;
}
B vector(const Words& words) {
    B out{}; out.size = 16;
    for (U lane = 0; lane < 4; ++lane)
        for (U byte = 0; byte < 4; ++byte) out.bytes[lane * 4 + byte] = static_cast<std::uint8_t>(words[lane] >> (8 * byte));
    return out;
}
Words words(B value) {
    check(value.size == 16, "exact full128 result");
    Words out{};
    for (U lane = 0; lane < 4; ++lane)
        for (U byte = 0; byte < 4; ++byte) out[lane] |= U(value.bytes[lane * 4 + byte]) << (8 * byte);
    return out;
}
void put(fc::CandidateNativeFpState& fp, K key, B value) {
    fp.write_field(key, 0, {value.bytes.data(), value.size});
}
struct Read { W phase; K key; U offset, count; };
struct Inputs final : fc::CandidateNativeFpInputs {
    struct Value { W phase; K key; B value; };
    std::vector<Value> supplied;
    std::vector<Read> reads;
    std::array<std::uint8_t, 16> scratch{};
    std::function<void(K)> hook;
    std::function<bool(K, U, U)> allowed;
    void set(W phase, K key, B value) {
        for (auto& row : supplied) if (row.phase == phase && row.key == key) { row.value = value; return; }
        supplied.push_back({phase, key, value});
    }
    std::span<const std::uint8_t> get(W phase, K key, U offset, U count) {
        reads.push_back({phase, key, offset, count});
        if (allowed && !allowed(key, offset, count)) fail("unused or oversized virtual FP input acquisition");
        if (hook) { auto callback = hook; hook = {}; callback(key); }
        for (const auto& row : supplied) if (row.phase == phase && row.key == key) {
            if (offset > row.value.size || count > row.value.size - offset) fail("short supplied FP field");
            for (U i = 0; i < count; ++i) scratch[i] = row.value.bytes[offset + i];
            return {scratch.data(), count};
        }
        fail("genuinely unavailable virtual FP input");
    }
    std::span<const std::uint8_t> bytes_at_entry(K key, U offset, U count) override { return get(0, key, offset, count); }
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase phase, K key, U offset, U count) override {
        check(phase.invocation == 28, "actual issued FP invocation"); return get(phase.ordinal, key, offset, count);
    }
};
struct Case {
    Inputs input;
    fc::CandidateNativeFpState fp{input, 28};
    fc::CandidateNativeConditionState flags{28};
    I instruction{};
    U control;
    Words left, right;
    Case(U mxcsr, Words a, Words b, U destination = 0, U source = 1, bool memory = false)
        : control(mxcsr), left(a), right(b) {
        input.set(0, {F::Mxcsr, 0}, integer(mxcsr));
        input.set(0, {F::XmmRegister, static_cast<std::uint8_t>(destination)}, vector(a));
        if (!memory && source != destination)
            input.set(0, {F::XmmRegister, static_cast<std::uint8_t>(source)}, vector(b));
        instruction.opcode = O::Mulps;
        instruction.origin.evidence_instruction = destination == source && !memory ? 0x4148ECBA : 0x4148ECFA;
        instruction.origin.virtual_instruction = 0x501000;
        instruction.origin.code_selector = std::uint16_t{0x1B};
        instruction.origin.data_selector = std::uint16_t{0x23};
        instruction.xmm_destination = static_cast<std::uint8_t>(destination);
        instruction.xmm_source = memory ? 0 : static_cast<std::uint8_t>(source);
        instruction.operand_kind = memory ? Kind::CapturedMemory : Kind::XmmRegister;
        if (memory) { instruction.captured_operand = vector(b); instruction.origin.memory_token = 0x2000; }
        flags.apply({All, 0x45, 0});
    }
};
struct Recording final : fc::CandidateNativeFpInstructionBackend {
    NativeMulpsFixture& actual;
    E effect{};
    explicit Recording(NativeMulpsFixture& f) : actual(f) {}
    E prepare_instruction(const I& i, const fc::CandidateNativeFpReadView& before) override {
        effect = actual.prepare_instruction(i, before); return effect;
    }
};
void write_words(std::ostream& out, const Words& value) {
    out << '[';
    for (U i = 0; i < 4; ++i) { if (i) out << ','; out << value[i]; }
    out << ']';
}
void profile_json(std::ostream& out, const NativeMulpsHostProfile& p) {
    out << "{\"vendor\":\"" << p.vendor.data() << "\",\"family\":" << p.family << ",\"model\":" << p.model
        << ",\"stepping\":" << p.stepping << ",\"leaf1_eax\":" << p.leaf1_eax << ",\"leaf1_ecx\":" << p.leaf1_ecx
        << ",\"leaf1_edx\":" << p.leaf1_edx << ",\"leaf7_ebx\":" << p.leaf7_ebx
        << ",\"MXCSR_MASK_raw\":" << p.mxcsr_mask_raw << ",\"MXCSR_MASK_effective\":" << p.mxcsr_mask << '}';
}
void execute(Case& c, NativeMulpsFixture& hardware, const Words& expected, U new_flags, bool profile_case = false) {
    Recording backend(hardware);
    auto ticket = c.fp.prepare_instruction(c.instruction, backend, c.flags);
    check(ticket.completion() == Completion::Advanced, "masked MULPS advances");
    check(ticket.writeback() == fc::CandidateNativeFpWriteback::None &&
        ticket.result_destination() == fc::CandidateNativeFpResultDestination::None && ticket.result_bytes().size == 0,
        "MULPS result is an FP delta, never external writeback");
    check(backend.effect.write_count == 2 && backend.effect.writes[0].captured.size == 16 &&
        backend.effect.writes[1].captured.size == 4, "two complete normal fields only");
    check(words(c.fp.read_field({F::XmmRegister, c.instruction.xmm_destination}, 0, 16)) == c.left,
        "no destination lane changes during preparation");
    check(word(c.fp.read_field({F::Mxcsr, 0}, 0, 4)) == c.control && c.flags.read(All) == 0x45,
        "MXCSR and integer flags stay unchanged before commit");
    c.fp.commit_instruction(ticket, c.flags);
    const Words actual = words(c.fp.read_field({F::XmmRegister, c.instruction.xmm_destination}, 0, 16));
    const U status = word(c.fp.read_field({F::Mxcsr, 0}, 0, 4));
    if (profile_case && (actual != expected || status != (c.control | new_flags))) {
        std::ofstream report("mulps-profile-mismatch.json");
        report << "{\"expected_profile\":\"Intel093 legacySSE\",\"host\":"; profile_json(report, hardware.profile);
        report << ",\"left\":"; write_words(report, c.left); report << ",\"right\":"; write_words(report, c.right);
        report << ",\"expected\":"; write_words(report, expected); report << ",\"actual\":"; write_words(report, actual);
        report << ",\"before_MXCSR\":" << c.control << ",\"expected_MXCSR\":" << (c.control | new_flags)
            << ",\"actual_MXCSR\":" << status << ",\"oracles_changed\":false}\n";
        fail("covered host NaN/profile mismatch; preserve evidence and do not change the independent oracle");
    }
    for (U i = 0; i < 4; ++i) check(actual[i] == expected[i], "literal lane result including payload/sign/order");
    check(status == (c.control | new_flags), "combined status and all old sticky/control bits");
    check(c.flags.read(All) == 0x45 && hardware.last_host_restored, "integer flags and complete saved host image preserved");
    for (const auto& r : c.input.reads)
        check((r.key == K{F::Mxcsr, 0} && r.offset == 0 && r.count == 4) ||
            (r.key.field == F::XmmRegister && r.offset == 0 && r.count == 16 &&
                (r.key.index == c.instruction.xmm_destination ||
                    (c.instruction.operand_kind == Kind::XmmRegister && r.key.index == c.instruction.xmm_source))),
            "only needed full sources and MXCSR are acquired");
}

void profile_and_literals(NativeMulpsFixture& hardware) {
    stage = "profile and independent literals";
    check(native_mulps_effective_mask(0) == 0xFFBF && native_mulps_effective_mask(0xFFFF) == 0xFFFF,
        "zero-mask fallback is a pure synthetic capability case");
    check((hardware.profile.mxcsr_mask & 0x7FBF) == 0x7FBF, "host supports the complete ordinary masked and rounding family");
    for (const auto& value : mulps_literals::values) for (U sticky = 0; sticky < 64; ++sticky) for (bool memory : {false, true}) {
        Case c(0x1F80 | sticky, value.left, value.right, 0, 1, memory);
        execute(c, hardware, value.result, value.flags, true); ++literal_cases;
    }
    const auto& nan = mulps_literals::values[3];
    for (bool memory : {false, true}) {
        Case c(0x1F80, nan.right, nan.left, 0, 1, memory);
        execute(c, hardware, mulps_literals::reversed_NaNs, 1, true); ++literal_cases;
    }
}

Words rotate(Words value, U amount) {
    Words out{}; for (U i = 0; i < 4; ++i) out[(i + amount) & 3] = value[i]; return out;
}
void rotations_and_priority(NativeMulpsFixture& hardware) {
    stage = "four lanes, isolated priority and combined flags";
    for (const auto& value : mulps_literals::values) for (U lane = 0; lane < 4; ++lane) for (bool memory : {false, true}) {
        Case c(0x1F80, rotate(value.left, lane), rotate(value.right, lane), 2, 5, memory);
        execute(c, hardware, rotate(value.result, lane), value.flags, true);
    }
    const std::array<Words, 9> isolated{{
        {0x40400000, 0x40800000, 0x41400000, 0}, {0x80000000, 0x40000000, 0x80000000, 0},
        {0x7F800000, 0x40000000, 0x7F800000, 0}, {0x7FC12345, 0x40000000, 0x7FC12345, 0},
        {0x7F812345, 0x40000000, 0x7FC12345, 1}, {1, 0x3F800000, 1, 2},
        {0x7F7FFFFF, 0x40000000, 0x7F800000, 0x28}, {0x00800000, 0x3EFFFFFF, 0x00400000, 0x30},
        {0x3F800001, 0x3F800001, 0x3F800002, 0x20}}};
    for (const auto& value : isolated) for (U lane = 0; lane < 4; ++lane) for (bool memory : {false, true}) {
        Words a{0x3F800000, 0x40000000, 0x40400000, 0x40800000};
        Words b{0x40000000, 0x40400000, 0x40800000, 0x40A00000};
        Words out{0x40000000, 0x40C00000, 0x41400000, 0x41A00000};
        a[lane] = value[0]; b[lane] = value[1]; out[lane] = value[2];
        Case c(0x1F80, a, b, 1, 6, memory); execute(c, hardware, out, value[3], true); ++isolated_cases;
    }
    for (U nan : {0x7F800001u, 0x7FC00011u}) for (U lane = 0; lane < 4; ++lane)
        for (bool reverse : {false, true}) for (bool memory : {false, true}) {
            Words a{0x3F800000, 0x40000000, 0x40400000, 0x40800000};
            Words b{0x40000000, 0x40400000, 0x40800000, 0x40A00000};
            Words out{0x40000000, 0x40C00000, 0x41400000, 0x41A00000};
            a[lane] = reverse ? 1u : nan; b[lane] = reverse ? nan : 1u; out[lane] = nan | 0x400000;
            Case c(0x1F80, a, b, 3, 7, memory);
            execute(c, hardware, out, (nan & 0x400000) ? 0u : 1u, true); ++isolated_cases;
        }
}

void controls(NativeMulpsFixture& hardware) {
    stage = "all supported RC DAZ FTZ and64 sticky sets";
    const U daz_count = (hardware.profile.mxcsr_mask & 0x40) ? 2u : 1u;
    const U ftz_count = (hardware.profile.mxcsr_mask & 0x8000) ? 2u : 1u;
    const std::array<U, 4> positive_overflow{0x7F800000, 0x7F7FFFFF, 0x7F800000, 0x7F7FFFFF};
    const std::array<U, 4> negative_overflow{0xFF800000, 0xFF800000, 0xFF7FFFFF, 0xFF7FFFFF};
    const std::array<U, 4> positive_precision{0x3F800002, 0x3F800002, 0x3F800003, 0x3F800002};
    const std::array<U, 4> negative_precision{0xBF800002, 0xBF800003, 0xBF800002, 0xBF800002};
    const std::array<U, 4> positive_tiny{0x00400000, 0x003FFFFF, 0x00400000, 0x003FFFFF};
    const std::array<U, 4> negative_tiny{0x80400000, 0x80400000, 0x803FFFFF, 0x803FFFFF};
    for (U rc = 0; rc < 4; ++rc) for (U daz = 0; daz < daz_count; ++daz)
        for (U ftz = 0; ftz < ftz_count; ++ftz) for (U sticky = 0; sticky < 64; ++sticky) {
            const U control = 0x1F80 | (rc << 13) | (daz << 6) | (ftz << 15) | sticky;
            for (bool memory : {false, true}) {
                Case overflow(control, {0x7F7FFFFF, 0xFF7FFFFF, 0x00800000, 0x80800000},
                    {0x40000000, 0x40000000, 0x3F000000, 0x3F000000}, 4, 6, memory);
                execute(overflow, hardware, {positive_overflow[rc], negative_overflow[rc],
                    ftz ? 0u : 0x00400000u, ftz ? 0x80000000u : 0x80400000u}, ftz ? 0x38u : 0x28u);
                const U positive_sub = (!daz && !ftz) ? 1u : 0u;
                Case precision(control, {0x3F800001, 0xBF800001, 1, 0x80000001},
                    {0x3F800001, 0x3F800001, 0x3F800000, 0x3F800000}, 5, 7, memory);
                execute(precision, hardware, {positive_precision[rc], negative_precision[rc], positive_sub, positive_sub | 0x80000000u},
                    0x20u | (daz ? 0u : 2u) | ((!daz && ftz) ? 0x10u : 0u));
                const U small_positive = (!daz && !ftz && rc == 2) ? 1u : 0u;
                const U small_negative = 0x80000000u | ((!daz && !ftz && rc == 1) ? 1u : 0u);
                Case tiny(control, {0x00800000, 0x80800000, 1, 0x80000001},
                    {0x3EFFFFFF, 0x3EFFFFFF, 0x3F000000, 0x3F000000}, 2, 3, memory);
                execute(tiny, hardware, {ftz ? 0u : positive_tiny[rc], ftz ? 0x80000000u : negative_tiny[rc], small_positive, small_negative},
                    0x30u | (daz ? 0u : 2u));
                const auto& nan = mulps_literals::values[3];
                Case payload(control, nan.left, nan.right, 1, 2, memory);
                execute(payload, hardware, nan.result, 1, true); control_cases += 4;
            }
            const U square_tiny = !ftz && rc == 2 ? 1u : 0u;
            const Words square{0x3F800001, 0xBF800001, 0x00800000, 0x80800000};
            Case self(control, square, square, 6, 6);
            execute(self, hardware, {positive_precision[rc], positive_precision[rc], square_tiny, square_tiny}, 0x30);
            const U denormal_square = !daz && !ftz && rc == 2 ? 1u : 0u;
            const Words special{0x7F800001, 1, 0x80000001, 0x3F800000};
            Case self_special(control, special, special, 7, 7);
            execute(self_special, hardware, {0x7FC00001, denormal_square, denormal_square, 0x3F800000}, daz ? 1u : 0x33u, true);
            control_cases += 2;
        }
}

void indices_and_aliases(NativeMulpsFixture& hardware) {
    stage = "all virtual indices and original self alias";
    const Words a{0x3F800000, 0x40000000, 0x40400000, 0x40800000};
    const Words b{0x40A00000, 0x40C00000, 0x40E00000, 0x41000000};
    for (U d = 0; d < 8; ++d) for (U s = 0; s < 8; ++s) {
        Case c(0x1F80, a, d == s ? a : b, d, s);
        execute(c, hardware, d == s ? Words{0x3F800000, 0x40800000, 0x41100000, 0x41800000} :
            Words{0x40A00000, 0x41400000, 0x41A80000, 0x42000000}, 0);
        for (U index : {d, s}) check(std::count_if(c.input.reads.begin(), c.input.reads.end(),
            [&](const Read& r) { return r.key == K{F::XmmRegister, static_cast<std::uint8_t>(index)}; }) == 1,
            "original full input is acquired once even when both source names alias");
    }
    for (U d = 0; d < 8; ++d) {
        Case c(0x1F80, a, b, d, 0, true);
        execute(c, hardware, {0x40A00000, 0x41400000, 0x41A80000, 0x42000000}, 0);
    }
}

struct Canned final : fc::CandidateNativeFpInstructionBackend {
    E effect{};
    std::size_t calls = 0;
    E prepare_instruction(const I&, const fc::CandidateNativeFpReadView&) override { ++calls; return effect; }
};
E normal_effect(const I& i, Words result, U control) {
    E e{}; e.completion = Completion::Advanced; e.write_count = 2;
    e.writes[0] = {{F::XmmRegister, i.xmm_destination}, 0, vector(result)};
    e.writes[1] = {{F::Mxcsr, 0}, 0, integer(control)}; return e;
}
E delivered_effect(const I& i, U status, U causes) {
    E e{}; e.completion = Completion::ExceptionDelivered; e.write_count = 1;
    e.writes[0] = {{F::Mxcsr, 0}, 0, integer(status)};
    e.delivery = fc::CandidateNativeFpDelivery{19, 0, status, causes, i.origin, i.origin}; return e;
}
void request_validation(NativeMulpsFixture& hardware) {
    stage = "opcode layout and malformed requests before providers";
    const std::array<O, 29> old{O::Stmxcsr, O::Fnstcw, O::Wait, O::Fldcw, O::FnstswAx, O::Fld64, O::Fst64, O::Fstp64,
        O::Fstp32, O::Frndint, O::FxchSt, O::FaddSt, O::FucomSt, O::FstpSt, O::Addsd, O::CmpNlePd, O::Ucomisd,
        O::Cvtsi2ss, O::Mulss, O::Cvtss2sd, O::Cvttss2si, O::Ucomiss, O::Addss, O::Subss, O::Sqrtss, O::Divss,
        O::CmpLtSs, O::Fld32, O::Mulps};
    for (U i = 0; i < old.size(); ++i) check(static_cast<U>(old[i]) == i, "old0..27 preserved and28 additive");
    check(B{}.bytes.size() == 16 && E{}.writes.size() == 12, "unchanged ordinary payload and delta bounds");
    std::vector<I> invalid;
    Case model(0x1F80, {}, {});
    for (Kind kind : {Kind::None, Kind::CapturedSigned32, static_cast<Kind>(255)}) { I i = model.instruction; i.operand_kind = kind; invalid.push_back(i); }
    for (U size = 0; size <= 17; ++size) if (size != 16) { I i = model.instruction; i.operand_kind = Kind::CapturedMemory; i.xmm_source = 0; i.captured_operand.size = static_cast<std::uint8_t>(size); invalid.push_back(i); }
    for (U index : {8u, 255u}) { I i = model.instruction; i.xmm_destination = static_cast<std::uint8_t>(index); invalid.push_back(i); i = model.instruction; i.xmm_source = static_cast<std::uint8_t>(index); invalid.push_back(i); }
    for (U index : {1u, 7u, 8u}) { I i = model.instruction; i.logical_st_index = static_cast<std::uint8_t>(index); invalid.push_back(i); }
    { I i = model.instruction; i.captured_operand.size = 1; invalid.push_back(i); }
    { I i = model.instruction; i.operand_kind = Kind::CapturedMemory; i.captured_operand.size = 16; i.xmm_source = 1; invalid.push_back(i); }
    for (const I& bad : invalid) { Case c(0x1F80, {}, {}); Canned backend;
        rejected([&] { auto t = c.fp.prepare_instruction(bad, backend, c.flags); (void)t; }, "bad new request rejected");
        check(backend.calls == 0 && c.input.reads.empty(), "request rejects before backend and providers"); ++rejected_requests;
    }
    for (U mask = 0; mask < 6; ++mask) { Case c(0x1F80u & ~(1u << (7 + mask)), {}, {}); const auto before = hardware.executions;
        rejected([&] { auto t = c.fp.prepare_instruction(c.instruction, hardware, c.flags); (void)t; }, "unmasked hardware request rejected before scratch load");
        check(hardware.executions == before && c.input.reads.size() == 1, "rejected control never acquires vector or executes an opcode");
    }
    { Case c(0x11F80, {}, {}); const auto before = hardware.executions;
        rejected([&] { auto t = c.fp.prepare_instruction(c.instruction, hardware, c.flags); (void)t; }, "unsupported MXCSR bits rejected, never masked away");
        check(hardware.executions == before && c.input.reads.size() == 1, "unsupported host request stays before vector and scratch"); }
}

void malformed_and_synthetic() {
    stage = "malformed atomic effects and synthetic delivery";
    const Words a{0x3F800000, 0x40000000, 0x40400000, 0x40800000};
    const Words b{0x40000000, 0x40000000, 0x40000000, 0x40000000};
    const Words result{0x40000000, 0x40800000, 0x40C00000, 0x41000000};
    using Mutation = std::function<void(E&)>;
    const std::vector<Mutation> changes{
        [](E& e) { e.completion = Completion::Unspecified; }, [](E& e) { e.write_count = 0; },
        [](E& e) { e.write_count = 1; }, [](E& e) { e.writes[0].captured.size = 4; },
        [](E& e) { e.writes[0].captured.size = 8; }, [](E& e) { e.writes[0].offset = 1; },
        [](E& e) { e.writes[0].field.index = 7; }, [](E& e) { e.writes[1].captured.size = 2; },
        [](E& e) { e.writes[1].offset = 1; }, [](E& e) { e.writes[2] = e.writes[1]; e.write_count = 3; },
        [](E& e) { e.writes[2] = {{F::X87ControlWord, 0}, 0, integer(0x37F)}; e.writes[2].captured.size = 2; e.write_count = 3; },
        [](E& e) { e.unbound_environment_fields[0] = {F::X87DataPointer, 0}; e.unbound_environment_count = 1; },
        [](E& e) { e.detected_x87_causes = std::uint16_t{0}; }, [](E& e) { e.pending_x87_causes_after = std::uint16_t{0}; },
        [](E& e) { e.conditions = {1, 1, 0}; }, [](E& e) { e.conditions = {0, 0, 1}; },
        [](E& e) { e.conditions = {0, 1, 0}; },
        [](E& e) { e.writeback = fc::CandidateNativeFpWriteback::Produced; e.result_destination = fc::CandidateNativeFpResultDestination::FullGp32; e.result = integer(1); },
        [](E& e) { e.writeback = fc::CandidateNativeFpWriteback::Suppressed; },
        [](E& e) { e.writes[1].captured = integer(0x1F84); },
        [](E& e) { e.writes[1].captured = integer(0x3F80); },
        [](E& e) { e.writes[1].captured = integer(0x1F00); }
    };
    for (const auto& change : changes) { Case c(0x1F80, a, b); Canned backend; backend.effect = normal_effect(c.instruction, result, 0x1F80); change(backend.effect);
        rejected([&] { auto t = c.fp.prepare_instruction(c.instruction, backend, c.flags); (void)t; }, "malformed effect rejected without publication");
        check(words(c.fp.read_field({F::XmmRegister, 0}, 0, 16)) == a && word(c.fp.read_field({F::Mxcsr, 0}, 0, 4)) == 0x1F80 && c.flags.read(All) == 0x45,
            "every rejection preserves both live states"); ++malformed_cases;
    }
    { Case c(0x1F81, a, b); Canned backend; backend.effect = normal_effect(c.instruction, result, 0x1F80);
        rejected([&] { auto t = c.fp.prepare_instruction(c.instruction, backend, c.flags); (void)t; }, "old sticky flags cannot be cleared"); }
    { Case c(0x1F00, a, b); Canned backend; backend.effect = normal_effect(c.instruction, result, 0x1F01);
        rejected([&] { auto t = c.fp.prepare_instruction(c.instruction, backend, c.flags); (void)t; }, "newly set unmasked flag cannot be normal Advanced"); }
    for (U old_status : {0x1F00u, 0x1F01u}) { Case c(old_status, a, b); Canned backend; backend.effect = delivered_effect(c.instruction, 0x1F01, 1);
        auto ticket = c.fp.prepare_instruction(c.instruction, backend, c.flags);
        check(ticket.completion() == Completion::ExceptionDelivered && ticket.result_bytes().size == 0, "synthetic immediate delivery has no lane output");
        c.fp.commit_instruction(ticket, c.flags);
        check(words(c.fp.read_field({F::XmmRegister, 0}, 0, 16)) == a && word(c.fp.read_field({F::Mxcsr, 0}, 0, 4)) == 0x1F01 && c.flags.read(All) == 0x45,
            "synthetic delivery updates only MXCSR including re-detected already-sticky IE");
    }
    { Case c(0x1F01, a, b); Canned backend; backend.effect = normal_effect(c.instruction, result, 0x1F01);
        auto ticket = c.fp.prepare_instruction(c.instruction, backend, c.flags); c.fp.commit_instruction(ticket, c.flags);
        check(words(c.fp.read_field({F::XmmRegister, 0}, 0, 16)) == result, "old unmasked sticky alone permits synthetic benign Advanced full result"); }
    // These are protocol-only canned envelopes. They assert no hardware cause,
    // exception priority, trap timing or OS delivery for these finite inputs.
    // Independent mask/flag combinations cover early IE/DE and post-computation
    // OE/UE/PE shapes, including mixed masks and already-sticky re-detection.
    const std::array<std::array<U, 3>, 7> synthetic_shapes{{
        {1, 1, 1}, {2, 2, 2}, {8, 0x28, 8}, {0x10, 0x30, 0x10},
        {0x20, 0x20, 0x20}, {0x28, 0x28, 0x28}, {0x30, 0x30, 0x30}}};
    for (const auto& shape : synthetic_shapes) for (U sticky = 0; sticky < 64; ++sticky) {
        const U before = (0x1F80u & ~(shape[0] << 7)) | sticky;
        const U after = before | shape[1];
        Case c(before, a, b); Canned backend; backend.effect = delivered_effect(c.instruction, after, shape[2]);
        auto ticket = c.fp.prepare_instruction(c.instruction, backend, c.flags);
        check(ticket.completion() == Completion::ExceptionDelivered && ticket.result_bytes().size == 0,
            "synthetic mixed-mask delivery has no lane or external output");
        c.fp.commit_instruction(ticket, c.flags);
        check(words(c.fp.read_field({F::XmmRegister, 0}, 0, 16)) == a &&
            word(c.fp.read_field({F::Mxcsr, 0}, 0, 4)) == after && c.flags.read(All) == 0x45,
            "all synthetic old-sticky sets retain every lane and publish only declared MXCSR");
        ++synthetic_delivery_cases;
    }
    for (U cause : {1u, 2u, 8u, 0x10u, 0x20u}) for (U sticky = 0; sticky < 64; ++sticky) {
        const U before = (0x1F80u & ~(cause << 7)) | sticky | cause;
        Case c(before, a, b); Canned backend; backend.effect = normal_effect(c.instruction, result, before);
        auto ticket = c.fp.prepare_instruction(c.instruction, backend, c.flags); c.fp.commit_instruction(ticket, c.flags);
        check(words(c.fp.read_field({F::XmmRegister, 0}, 0, 16)) == result &&
            word(c.fp.read_field({F::Mxcsr, 0}, 0, 4)) == before,
            "synthetic benign operation does not treat any old unmasked sticky cause as pending");
    }
    const std::vector<Mutation> bad_delivery{
        [](E& e) { e.delivery.reset(); }, [](E& e) { e.delivery->native_vector = 16; },
        [](E& e) { e.delivery->x87_status = 1; }, [](E& e) { e.delivery->mxcsr_status ^= 2; },
        [](E& e) { e.delivery->unmasked_causes = 0; }, [](E& e) { e.delivery->unmasked_causes = 4; },
        [](E& e) { e.delivery->unmasked_causes = 0x40; },
        [](E& e) { e.writes[0].captured = integer(0x1F81); e.delivery->mxcsr_status = 0x1F81; },
        [](E& e) { e.delivery->delivery_origin.virtual_instruction = 0x501001; },
        [](E& e) { e.delivery->delivery_origin.code_selector = std::uint16_t{0x23}; },
        [](E& e) { e.delivery->delivery_origin.memory_token = 0x7777; },
        [](E& e) { e.delivery->delivery_origin.data_selector.reset(); },
        [](E& e) { e.delivery->delivery_origin.x87_opcode = std::uint16_t{0x145}; },
        [](E& e) { e.delivery->detection_origin->virtual_instruction = 0x501002; },
        [](E& e) { e.writes[1] = {{F::XmmRegister, 0}, 0, vector({1, 2, 3, 4})}; e.write_count = 2; }
    };
    for (const auto& change : bad_delivery) { Case c(0x1F00, a, b); Canned backend; backend.effect = delivered_effect(c.instruction, 0x1F01, 1); change(backend.effect);
        rejected([&] { auto t = c.fp.prepare_instruction(c.instruction, backend, c.flags); (void)t; }, "malformed synthetic delivery rejected");
        check(words(c.fp.read_field({F::XmmRegister, 0}, 0, 16)) == a && word(c.fp.read_field({F::Mxcsr, 0}, 0, 4)) == 0x1F00,
            "malformed delivery exposes no partial lane or status"); ++malformed_cases;
    }
}

void tickets_and_reentrancy(NativeMulpsFixture& hardware) {
    stage = "ticket identities and provider lifetime reentrancy";
    const Words a{0x3F800000, 0x40000000, 0x40400000, 0x40800000};
    const Words b{0x40000000, 0x40000000, 0x40000000, 0x40000000};
    const Words out{0x40000000, 0x40800000, 0x40C00000, 0x41000000};
    for (bool mutate_fp : {false, true}) { Case c(0x1F80, a, b); Canned backend; backend.effect = normal_effect(c.instruction, out, 0x1F80);
        U callbacks = 0;
        c.input.hook = [&](K key) { check(key == K{F::Mxcsr, 0}, "validator first acquires only MXCSR"); ++callbacks;
            if (mutate_fp) put(c.fp, {F::Mxcsr, 0}, integer(0x1F84)); else c.flags.apply({1, 0, 0}); };
        stale([&] { auto ticket = c.fp.prepare_instruction(c.instruction, backend, c.flags); (void)ticket; });
        check(callbacks == 1 && backend.calls == 1, "shape-valid backend avoided provider; validator callback ran once");
        check(words(c.fp.read_field({F::XmmRegister, 0}, 0, 16)) == a, "reentrant validation never publishes any destination lane");
        check(word(c.fp.read_field({F::Mxcsr, 0}, 0, 4)) == (mutate_fp ? 0x1F84u : 0x1F80u), "same-field authored mutation survives stale rejection");
        check(c.flags.read(All) == (mutate_fp ? 0x45u : 0x44u), "condition-only mutation is retained without numeric commit"); ++reentrant_cases;
    }
    { Case c(0x1F80, a, b); U callbacks = 0;
        c.input.hook = [&](K key) { check(key == K{F::Mxcsr, 0}, "backend reads MXCSR first"); ++callbacks; put(c.fp, key, integer(0x1F84)); };
        stale([&] { auto t = c.fp.prepare_instruction(c.instruction, hardware, c.flags); (void)t; });
        check(callbacks == 1 && words(c.fp.read_field({F::XmmRegister, 0}, 0, 16)) == a, "backend snapshot retains replaced Pending lifetime and rejects stale state"); ++reentrant_cases;
    }
    { Case c(0x1F80, a, b), foreign(0x1F80, a, b); Canned backend; backend.effect = normal_effect(c.instruction, out, 0x1F80);
        auto ticket = c.fp.prepare_instruction(c.instruction, backend, c.flags);
        rejected([&] { foreign.fp.commit_instruction(ticket, foreign.flags); }, "foreign FP/condition identities reject");
        rejected([&] { c.fp.commit_instruction(ticket, foreign.flags); }, "foreign condition state rejects even with same invocation number");
        c.fp.commit_instruction(ticket, c.flags);
        rejected([&] { c.fp.commit_instruction(ticket, c.flags); }, "double commit rejects");
    }
    { Case c(0x1F80, a, b); fc::CandidateNativeConditionState foreign_invocation(29); Canned backend;
        backend.effect = normal_effect(c.instruction, out, 0x1F80);
        rejected([&] { auto ticket = c.fp.prepare_instruction(c.instruction, backend, foreign_invocation); (void)ticket; }, "foreign invocation rejects before any provider");
        check(backend.calls == 0 && c.input.reads.empty(), "foreign invocation acquires no numeric input");
    }
    { Case c(0x1F80, a, b); Canned backend; backend.effect = normal_effect(c.instruction, out, 0x1F80);
        auto original = c.fp.prepare_instruction(c.instruction, backend, c.flags); auto moved = std::move(original);
        rejected([&] { (void)original.completion(); }, "moved ticket rejects");
        c.flags.apply({1, 0, 0}); rejected([&] { (void)moved.result_bytes(); }, "condition-only stale ticket exposes no output");
        rejected([&] { c.fp.commit_instruction(moved, c.flags); }, "condition stale commit rejects");
    }
    { Case c(0x1F80, a, b); Canned backend; backend.effect = normal_effect(c.instruction, out, 0x1F80);
        auto ticket = c.fp.prepare_instruction(c.instruction, backend, c.flags); put(c.fp, {F::XmmRegister, 7}, vector(b));
        rejected([&] { (void)ticket.condition_writes(); }, "FP-only stale ticket rejects at accessor");
        check(words(c.fp.read_field({F::XmmRegister, 0}, 0, 16)) == a, "stale staged128 never leaked");
    }
    std::unique_ptr<fc::CandidateNativePreparedFpInstruction> expired;
    { Case c(0x1F80, a, b); Canned backend; backend.effect = normal_effect(c.instruction, out, 0x1F80);
        auto ticket = c.fp.prepare_instruction(c.instruction, backend, c.flags);
        expired = std::make_unique<fc::CandidateNativePreparedFpInstruction>(std::move(ticket)); }
    rejected([&] { (void)expired->completion(); }, "expired ticket rejects");
    { Case c(0x1F80, a, b); Canned old; old.effect.completion = Completion::Advanced;
        old.effect.writeback = fc::CandidateNativeFpWriteback::Produced; old.effect.result_destination = fc::CandidateNativeFpResultDestination::MemoryOperand;
        old.effect.result = integer(0x37F); old.effect.result.size = 2;
        I request{}; request.opcode = O::Fnstcw;
        auto prior = c.fp.prepare_instruction(request, old, c.flags);
        execute(c, hardware, out, 0); rejected([&] { (void)prior.result_bytes(); }, "new28 commit stales an ordinary old-op ticket");
    }
}

void needed_xmm_backend_reentrancy(NativeMulpsFixture& hardware) {
    stage = "actual needed-XMM replacement before post-backend stale rejection";
    const auto& literal = mulps_literals::values[5];
    const Words self_result{0x7F800000, 0, 0x3F800002, 0};
    const std::array<const char*, 4> routes{
        "self_destination", "distinct_destination", "distinct_source_after_destination", "captured_memory_destination"};
    std::ofstream witness("mulps-needed-xmm-witnesses.json");
    witness << "{\"cases\":[";
    for (U route = 0; route < 4; ++route) for (bool single_byte : {false, true}) {
        const bool memory = route == 3, self = route == 0, replace_source = route == 2;
        const U destination = 2, source = self ? destination : 5;
        const Words right = self ? literal.left : literal.right;
        const Words numerical = self ? self_result : literal.result;
        const U control = 0x1F84;
        Case c(control, literal.left, right, destination, source, memory);
        const K target{F::XmmRegister, static_cast<std::uint8_t>(replace_source ? source : destination)};
        const B original = vector(replace_source ? right : literal.left);
        B replacement = single_byte ? original : vector({0x11223344, 0x55667788, 0x99AABBCC, 0xDDEEFF00});
        const U offset = single_byte ? 9u : 0u, extent = single_byte ? 1u : 16u;
        if (single_byte) replacement.bytes[offset] ^= 0xA7;
        std::array<Words, 8> unrelated{};
        for (U index = 0; index < 8; ++index) {
            if (index == destination || (!memory && index == source) || (memory && index == 0)) continue;
            unrelated[index] = {0xA0A00000u | index, 0xB0B00000u | index, 0xC0C00000u | index, 0xD0D00000u | index};
            put(c.fp, {F::XmmRegister, static_cast<std::uint8_t>(index)}, vector(unrelated[index]));
        }
        const K mxcsr{F::Mxcsr, 0}, left{F::XmmRegister, static_cast<std::uint8_t>(destination)};
        std::vector<Read> expected{{0, mxcsr, 0, 4}, {0, left, 0, 16}};
        if (!memory && !self) expected.push_back({0, {F::XmmRegister, static_cast<std::uint8_t>(source)}, 0, 16});
        c.input.allowed = [&](K key, U read_offset, U count) {
            const auto ordinal = c.input.reads.size() - 1;
            return ordinal < expected.size() && key == expected[ordinal].key &&
                read_offset == expected[ordinal].offset && count == expected[ordinal].count;
        };
        U callbacks = 0, mutations = 0;
        std::function<void(K)> selective;
        selective = [&](K key) {
            ++callbacks;
            if (!(key == target)) { c.input.hook = selective; return; }
            ++mutations;
            check(mutations == 1 && key == c.input.reads.back().key &&
                c.input.reads.back().offset == 0 && c.input.reads.back().count == 16,
                "replace the exact currently consumed full16 XMM field once");
            if (replace_source) check(c.input.reads.size() == 3 && c.input.reads[1].key == left,
                "distinct source callback occurs only after original destination capture");
            c.fp.write_field(target, offset, {replacement.bytes.data() + offset, extent});
        };
        c.input.hook = selective;
        Recording backend(hardware);
        const auto prior_executions = hardware.executions;
        stale([&] { auto ticket = c.fp.prepare_instruction(c.instruction, backend, c.flags); (void)ticket; });
        check(mutations == 1 && callbacks == (replace_source ? 3u : 2u),
            "selective hook re-arms through valid earlier reads and reaches the needed XMM");
        const U branch = memory ? 2u : self ? 0u : 1u;
        for (U index = 0; index < 3; ++index) check(hardware.executions[index] == prior_executions[index] + (index == branch ? 1u : 0u),
            "backend completed exactly one genuine packed branch before stale rejection");
        const E& effect = backend.effect;
        check(effect.completion == Completion::Advanced && effect.write_count == 2 &&
            effect.writes[0].field == left && effect.writes[0].offset == 0 && effect.writes[0].captured.size == 16 &&
            effect.writes[1].field == mxcsr && effect.writes[1].offset == 0 && effect.writes[1].captured.size == 4,
            "actual backend returned a complete shape-valid numerical effect before post-backend stale check");
        check(effect.writeback == fc::CandidateNativeFpWriteback::None && effect.result.size == 0 &&
            effect.result_destination == fc::CandidateNativeFpResultDestination::None && !effect.delivery &&
            effect.conditions.known_mask == 0 && effect.conditions.value == 0 && effect.conditions.undefined_mask == 0 &&
            !effect.detected_x87_causes && !effect.pending_x87_causes_after && effect.unbound_environment_count == 0,
            "completed backend has no external integer x87 or environment effects");
        check(words(effect.writes[0].captured) == numerical && word(effect.writes[1].captured) == (control | 0x3A),
            "backend consumed genuine original16 operands and produced independently expected changed numerical lanes and status");
        check((control | 0x3A) != control && hardware.last_host_restored,
            "status nonpublication is value-discriminative and real host image is restored");
        check(c.input.reads.size() == expected.size(), "only exact needed providers ran, self alias uses one coherent cache");
        for (U index = 0; index < expected.size(); ++index) {
            const auto& actual = c.input.reads[index]; const auto& wanted = expected[index];
            check(actual.phase == wanted.phase && actual.key == wanted.key && actual.offset == wanted.offset && actual.count == wanted.count,
                "needed MXCSR4 and original XMM16 acquisition order is exact");
        }
        for (const auto& supplied : c.input.supplied) {
            if (supplied.key == target) check(supplied.value.size == 16 && supplied.value.bytes == original.bytes,
                "provider backing stays original while the live consumed field is replaced");
            if (memory) check(!(supplied.key == K{F::XmmRegister, 0}), "captured-memory unused source XMM is genuinely unavailable");
        }
        const Words live_target = words(c.fp.read_field(target, 0, 16));
        const Words live_destination = words(c.fp.read_field(left, 0, 16));
        check(live_target == words(replacement), "authored full or one-byte same-field replacement survives without rollback");
        check(live_destination == (replace_source ? literal.left : words(replacement)),
            "every unmodified destination byte remains original and no numerical lane is published");
        if (!memory && !self) check(words(c.fp.read_field({F::XmmRegister, static_cast<std::uint8_t>(source)}, 0, 16)) ==
            (replace_source ? words(replacement) : right), "distinct source keeps its exact preceding state");
        for (U index = 0; index < 8; ++index) {
            if (index == destination || (!memory && index == source) || (memory && index == 0)) continue;
            check(words(c.fp.read_field({F::XmmRegister, static_cast<std::uint8_t>(index)}, 0, 16)) == unrelated[index],
                "every other available virtual register stays unchanged");
        }
        check(word(c.fp.read_field(mxcsr, 0, 4)) == control && c.flags.read(All) == 0x45,
            "stale preparation publishes no computed MXCSR or integer condition metadata");
        check(c.input.reads.size() == expected.size(), "post-rejection observations need no fallback provider reads");
        if (needed_xmm_cases) witness << ',';
        witness << "{\"route\":\"" << routes[route] << "\",\"replacement_bytes\":" << extent << ",\"replacement_offset\":" << offset
            << ",\"target_XMM\":" << static_cast<U>(target.index) << ",\"callbacks\":" << callbacks << ",\"mutations\":" << mutations
            << ",\"packed_branch\":" << branch << ",\"packed_executions\":1,\"backend_completion\":\"Advanced\",\"post_backend_stale\":true,\"provider_order\":[";
        for (U index = 0; index < expected.size(); ++index) {
            if (index) witness << ',';
            const auto& actual = c.input.reads[index];
            witness << "{\"field\":" << static_cast<U>(actual.key.field) << ",\"index\":" << static_cast<U>(actual.key.index)
                << ",\"offset\":" << actual.offset << ",\"bytes\":" << actual.count << ",\"phase\":" << actual.phase << '}';
        }
        witness << "],\"original_consumed\":"; write_words(witness, words(original));
        witness << ",\"replacement\":"; write_words(witness, words(replacement));
        witness << ",\"computed_destination\":"; write_words(witness, numerical);
        witness << ",\"live_destination\":"; write_words(witness, live_destination);
        witness << ",\"computed_MXCSR\":" << (control | 0x3A) << ",\"live_MXCSR\":" << control
            << ",\"conditions\":69,\"host_restored\":true,\"no_result_publication_or_rollback\":true,\"memory_unused_source_unavailable\":"
            << (memory ? "true" : "false") << '}';
        ++needed_xmm_cases;
    }
    witness << "],\"case_count\":" << needed_xmm_cases << ",\"old_three_callback_cases_retained\":true,\"validator_MXCSR4_only\":true}\n";
    check(needed_xmm_cases == 8, "all four actually reached XMM cases include full16 and one-byte replacement");
}

struct Memory final : fc::CandidateStorageEffects {
    std::vector<std::uint8_t> data = std::vector<std::uint8_t>(0x10000, 0xA5);
    std::vector<std::pair<U, U>> reads;
    U short_count = 0xFFFFFFFFu;
    std::span<std::uint8_t> bind_bytes(U a, U n) override { if (a > data.size() || n > data.size() - a) fail("checked memory range"); return {data.data() + a, n}; }
    std::span<const std::uint8_t> read_bytes(U a, U n) override {
        reads.push_back({a, n}); auto bytes = bind_bytes(a, n);
        return {bytes.data(), std::min(n, short_count)};
    }
    void write_bytes(U a, std::span<const std::uint8_t> b) override { auto out = bind_bytes(a, static_cast<U>(b.size())); std::copy(b.begin(), b.end(), out.begin()); }
    U allocate_41da7b7c(U) override { fail("unused allocation"); }
    void copy_4200c9a0(U, U, U) override { fail("unused copy"); }
    void dispose_41da7be5(U, U) override { fail("unused disposal"); }
    void dispose_aligned_41da7bf3(U, U, U) override { fail("unused aligned disposal"); }
    void set(U a, B b) { auto out = bind_bytes(a, b.size); std::copy_n(b.bytes.begin(), b.size, out.begin()); }
};
struct CpuInputs final : fc::CandidateNativeAbiInputs {
    Memory& memory;
    std::size_t gp_reads = 0;
    explicit CpuInputs(Memory& m) : memory(m) {}
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase, U a, U n) override { return memory.read_bytes(a, n); }
    U register_after_call(fc::CandidateNativeCallPhase, fc::CandidateNativeRegister r) override { ++gp_reads; return r == fc::CandidateNativeRegister::Esp ? 0x7000u : 0x12340000u + static_cast<U>(r); }
    U exception_chain_head_at_entry() override { fail("unused entryFS0"); }
    U exception_chain_head_after_call(fc::CandidateNativeCallPhase) override { fail("unused phaseFS0"); }
};
void phase_and_poison(NativeMulpsFixture& hardware) {
    stage = "actual opaque FP phase and joint poison";
    const Words a{0x3F800000, 0x40000000, 0x40400000, 0x40800000};
    const Words b{0x40000000, 0x40000000, 0x40000000, 0x40000000};
    Case c(0x1F80, a, b); Memory memory; CpuInputs input(memory);
    fc::CandidateNativeAbiState cpu(memory, {0x1000, 0x8000, "authored MULPS phase envelope"}, input, 28);
    cpu.define_register(fc::CandidateNativeRegister::Esp, 0x7000);
    const auto call = cpu.begin_call(0x41480000, 5);
    { fc::CandidateNativeOpaqueFpCall guard(call, cpu, c.fp, c.flags); guard.complete(); }
    c.input.set(call.phase.ordinal, {F::Mxcsr, 0}, integer(0x1F80));
    c.input.set(call.phase.ordinal, {F::XmmRegister, 0}, vector(a)); c.input.set(call.phase.ordinal, {F::XmmRegister, 1}, vector(b));
    c.input.set(call.phase.ordinal, {F::XmmRegister, 7}, vector({9, 8, 7, 6}));
    c.flags.apply({All, 0x45, 0}); execute(c, hardware, {0x40000000, 0x40800000, 0x40C00000, 0x41000000}, 0);
    check(words(c.fp.read_field({F::XmmRegister, 7}, 0, 16)) == Words{9, 8, 7, 6}, "unrelated field retains genuine returned-phase metadata");
    for (const auto& r : c.input.reads) check(r.phase == call.phase.ordinal, "no entry fallback after opaque return");
    check(input.gp_reads == 0, "MULPS demands no GP or virtual frame inputs");
    { Case bad(0x1F80, a, b); Memory m; CpuInputs ci(m); fc::CandidateNativeAbiState state(m, {0x1000, 0x8000, "authored poison envelope"}, ci, 28);
        state.define_register(fc::CandidateNativeRegister::Esp, 0x7000); const auto issued = state.begin_call(0x41480000, 5);
        { fc::CandidateNativeOpaqueFpCall guard(issued, state, bad.fp, bad.flags); guard.fail(); }
        rejected([&] { auto ticket = bad.fp.prepare_instruction(bad.instruction, hardware, bad.flags); (void)ticket; }, "poisoned invocation cannot prepare new28");
        check(bad.input.reads.empty(), "poison rejects before FP demand");
    }
}

void capture16(I& request, Memory& memory, U address) {
    if (address & 15) fail("source legacy memory16 address alignment before providers");
    const auto borrowed = memory.read_bytes(address, 16);
    if (borrowed.size() != 16) fail("source short captured memory16");
    request.operand_kind = Kind::CapturedMemory; request.xmm_source = 0; request.captured_operand.size = 16;
    for (U i = 0; i < 16; ++i) request.captured_operand.bytes[i] = borrowed[i];
    request.origin.memory_token = address;
}
void captured_memory(NativeMulpsFixture& hardware) {
    stage = "captured memory16 alignment, failures and ownership";
    const auto& value = mulps_literals::values[0];
    for (U offset = 1; offset < 16; ++offset) { Case c(0x1F80, value.left, value.right, 0, 0, true); Memory m;
        rejected([&] { capture16(c.instruction, m, 0x2000 + offset); }, "source unaligned memory16 rejects");
        check(m.reads.empty() && c.input.reads.empty(), "alignment precedes memory and FP providers");
    }
    for (U count = 0; count < 16; ++count) { Case c(0x1F80, value.left, value.right, 0, 0, true); Memory m; m.set(0x2000, vector(value.right)); m.short_count = count;
        rejected([&] { capture16(c.instruction, m, 0x2000); }, "every short16 capture rejects");
        check(m.reads.size() == 1 && c.input.reads.empty(), "short captured input stops before FP acquisition");
    }
    { Case c(0x1F80, value.left, value.right, 0, 0, true); Memory m; m.set(0x2000, vector(value.right)); capture16(c.instruction, m, 0x2000);
        m.set(0x2000, vector({0, 0, 0, 0}));
        c.input.hook = [&](K key) { check(key == K{F::Mxcsr, 0}, "numeric demand follows owned memory capture"); m.set(0x2000, vector({1, 1, 1, 1})); };
        execute(c, hardware, value.result, value.flags); check(m.reads.size() == 1, "backend never re-reads borrowed source memory");
    }
}

void move_memory(fc::CandidateNativeFpState& fp, Memory& memory, U address, U count, U destination) {
    const auto source = memory.read_bytes(address, count);
    if (source.size() != count) fail("short byte-only source move");
    B out{}; out.size = 16;
    for (U i = 0; i < count; ++i) out.bytes[i] = source[i];
    put(fp, {F::XmmRegister, static_cast<std::uint8_t>(destination)}, out);
}
void shuffle55(fc::CandidateNativeFpState& fp, U destination, U source) {
    const auto left = fp.read_field({F::XmmRegister, static_cast<std::uint8_t>(destination)}, 4, 4);
    const auto right = fp.read_field({F::XmmRegister, static_cast<std::uint8_t>(source)}, 4, 4);
    B out{}; out.size = 16;
    for (U i = 0; i < 8; ++i) { out.bytes[i] = left.bytes[i & 3]; out.bytes[i + 8] = right.bytes[i & 3]; }
    put(fp, {F::XmmRegister, static_cast<std::uint8_t>(destination)}, out);
}
void byte_corridors(NativeMulpsFixture& hardware) {
    stage = "actual MOVSD/MOVSS/MOVAPS/SHUFPS source corridors";
    for (U count : {4u, 8u}) for (U short_count = 0; short_count < count; ++short_count) {
        Inputs in; fc::CandidateNativeFpState fp(in, 28); Memory m; m.short_count = short_count;
        rejected([&] { move_memory(fp, m, 0x2001, count, 0); }, "short byte move has no FP overwrite");
        check(in.reads.empty(), "memory failure occurs without old XMM/control acquisition");
    }
    { Inputs in; fc::CandidateNativeFpState fp(in, 28); Memory m;
        m.set(0x2001, vector({0x11223344, 0x55667788, 0x99AABBCC, 0xDDEEFF00}));
        move_memory(fp, m, 0x2001, 4, 0); check(words(fp.read_field({F::XmmRegister, 0}, 0, 16)) == Words{0x11223344, 0, 0, 0}, "MOVSS memory load clears upper96");
        move_memory(fp, m, 0x2001, 8, 1); check(words(fp.read_field({F::XmmRegister, 1}, 0, 16)) == Words{0x11223344, 0x55667788, 0, 0}, "MOVSD memory load clears upper64 without artificial16 alignment");
        check(in.reads.empty(), "source byte moves demand no FP provider");
    }
    { Inputs in; fc::CandidateNativeFpState fp(in, 28); in.set(0, {F::XmmRegister, 2}, vector({1, 0x12345678, 3, 4}));
        in.allowed = [](K key, U offset, U count) { return key == K{F::XmmRegister, 2} && offset == 4 && count == 4; };
        fp.copy_field({F::XmmRegister, 3}, 0, {F::XmmRegister, 2}, 0, 16); check(in.reads.empty(), "registerMOVAPS copies full deferred metadata without materialization");
        shuffle55(fp, 3, 2); check(words(fp.read_field({F::XmmRegister, 3}, 0, 16)) == Words{0x12345678, 0x12345678, 0x12345678, 0x12345678}, "SHUFPS55 captures both original selected lanes before write");
        check(in.reads.size() == 1 && in.reads[0].offset == 4 && in.reads[0].count == 4, "alias metadata shares one needed lane acquisition");
    }
    fc::fixtures::ScalarFiveFixtureFp addss;
    for (bool second : {false, true}) { Inputs in; fc::CandidateNativeFpState fp(in, 28); fc::CandidateNativeConditionState flags(28); flags.apply({All, 0x45, 0});
        in.set(0, {F::Mxcsr, 0}, integer(0x1F80)); Memory m; m.set(0x2001, vector({0x40400000, 0x40800000, 0, 0}));
        I multiply{}; multiply.opcode = O::Mulps; multiply.operand_kind = Kind::XmmRegister;
        multiply.origin.evidence_instruction = second ? 0x4148ECFA : 0x4148ECBA;
        if (!second) { move_memory(fp, m, 0x2001, 8, 0); multiply.xmm_destination = 0; multiply.xmm_source = 0; }
        else { m.set(0x2011, vector({0x40A00000, 0x40C00000, 0, 0})); move_memory(fp, m, 0x2001, 8, 1); move_memory(fp, m, 0x2011, 8, 0); multiply.xmm_destination = 1; multiply.xmm_source = 0; }
        auto ticket = fp.prepare_instruction(multiply, hardware, flags); fp.commit_instruction(ticket, flags);
        const U destination = second ? 0u : 1u, source = second ? 1u : 0u;
        fp.copy_field({F::XmmRegister, static_cast<std::uint8_t>(destination)}, 0, {F::XmmRegister, static_cast<std::uint8_t>(source)}, 0, 16);
        shuffle55(fp, destination, source);
        I add{}; add.opcode = O::Addss; add.operand_kind = Kind::XmmRegister; add.xmm_destination = static_cast<std::uint8_t>(destination); add.xmm_source = static_cast<std::uint8_t>(source);
        add.origin.evidence_instruction = second ? 0x4148ED04 : 0x4148ECC4;
        auto sum = fp.prepare_instruction(add, addss, flags); fp.commit_instruction(sum, flags);
        check(words(fp.read_field({F::XmmRegister, static_cast<std::uint8_t>(destination)}, 0, 16)) ==
            (second ? Words{0x421C0000, 0x41C00000, 0x41C00000, 0x41C00000} : Words{0x41C80000, 0x41800000, 0x41800000, 0x41800000}),
            "actual byte/packed/shuffle/separateADDSS corridor retains full128 semantics");
        check(flags.read(All) == 0x45 && in.reads.size() == 1 && in.reads[0].key == K{F::Mxcsr, 0}, "corridor uses only actual MXCSR provider; no oldXMM/x87/environment");
        // Stop before the separate memory-UCOMISS row; no scratch substitute.
    }
}
}

int main() {
    try {
        NativeMulpsFixture hardware;
        request_validation(hardware); profile_and_literals(hardware); rotations_and_priority(hardware);
        controls(hardware); indices_and_aliases(hardware); malformed_and_synthetic();
        tickets_and_reentrancy(hardware); needed_xmm_backend_reentrancy(hardware); phase_and_poison(hardware); captured_memory(hardware); byte_corridors(hardware);
        for (auto n : hardware.executions) check(n > 0, "all three genuine one-packed-op machine branches executed");
        std::ofstream evidence("mulps-component-evidence.json");
        evidence << "{\"profile\":\"Intel093 legacySSE covered cases\",\"observed_covered_profile_agreement\":true,\"host\":";
        profile_json(evidence, hardware.profile);
        evidence << ",\"machine_self\":" << hardware.executions[0] << ",\"machine_distinct\":" << hardware.executions[1]
            << ",\"machine_memory\":" << hardware.executions[2] << ",\"literal_cases\":" << literal_cases
            << ",\"isolated_cases\":" << isolated_cases << ",\"control_cases\":" << control_cases
            << ",\"request_rejections\":" << rejected_requests << ",\"malformed_cases\":" << malformed_cases
            << ",\"synthetic_mixed_mask_delivery_cases\":" << synthetic_delivery_cases
            << ",\"same_field_or_condition_reentrancies\":" << reentrant_cases
            << ",\"same_needed_xmm_backend_reentrancies\":" << needed_xmm_cases
            << ",\"full_four_lanes\":true,\"all_supported_RC_DAZ_FTZ\":true,\"all64_old_sticky_sets\":true"
            << ",\"unmasked_delivery_cases_synthetic_only\":true,\"actual_unmasked_or_OS_execution\":false"
            << ",\"selected_MULPS_sites\":2,\"separate_memory_UCOMISS_sites_now_known\":3,\"full278_source_accepted\":false}\n";
        std::cout << "mulps native: " << checks << " checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "MULPS stage " << stage << " after " << checks << ": " << error.what() << '\n';
        return 1;
    }
}
