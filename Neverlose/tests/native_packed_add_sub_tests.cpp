#include "native_packed_add_sub_fixture.hpp"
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
void execute(Case& c, NativePackedAddSubFixture& hardware, Words expected, U new_flags) {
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
Words negate(Words value) { for (U& lane : value) lane ^= 0x80000000u; return value; }
void literals_and_indices(NativePackedAddSubFixture& hardware) {
    stage = "fixed mixed lanes and register aliases";
    const Words a{0x3F800000, 0xC0000000, 0x40400000, 0x40800000};
    const Words b{0x40A00000, 0x40C00000, 0xC0E00000, 0xC0800000};
    for (O opcode : {O::Addps, O::Subps}) {
        const bool sub = opcode == O::Subps;
        for (U d = 0; d < 8; ++d) for (U s = 0; s < 8; ++s) {
            Case c(opcode, 0x1F80, a, b, d, s);
            execute(c, hardware, d == s ? (sub ? Words{} : Words{0x40000000, 0xC0800000, 0x40C00000, 0x41000000}) :
                (sub ? Words{0xC0800000, 0xC1000000, 0x41200000, 0x41000000} :
                    Words{0x40C00000, 0x40800000, 0xC0800000, 0}), 0);
        }
        for (U d = 0; d < 8; ++d) {
            Case c(opcode, 0x1F80, a, b, d, 0, true);
            execute(c, hardware, sub ? Words{0xC0800000, 0xC1000000, 0x41200000, 0x41000000} :
                Words{0x40C00000, 0x40800000, 0xC0800000, 0}, 0);
        }
        // Independent Intel legacy-SSE NaN priority/payload profile, also used
        // by the established MULPS suite. SUBPS does not negate NaN payloads.
        const Words nan_a{0x7FC12345, 0x3F800000, 0x7F812346, 0xFFC00042};
        const Words nan_b{0xFF854321, 0xFFC54321, 0xFFC54321, 0xFF854321};
        for (bool memory : {false, true}) {
            Case nan(opcode, 0x1F80, nan_a, nan_b, 2, 4, memory);
            execute(nan, hardware, {0x7FC12345, 0xFFC54321, 0x7FC12346, 0xFFC00042}, 1);
            Case invalid(opcode, 0x1F80, {0x7F800000, 0xFF800000, 0x3F800000, 0xBF800000},
                sub ? Words{0x7F800000, 0xFF800000, 0xBF800000, 0x3F800000} :
                    Words{0xFF800000, 0x7F800000, 0x3F800000, 0xBF800000}, 5, 6, memory);
            execute(invalid, hardware, {0xFFC00000, 0xFFC00000, 0x40000000, 0xC0000000}, 1);
        }
    }
}
void controls(NativePackedAddSubFixture& hardware) {
    stage = "current RC DAZ FTZ and old sticky flags";
    const U daz_count = (hardware.profile.mxcsr_mask & 0x40) ? 2u : 1u;
    const U ftz_count = (hardware.profile.mxcsr_mask & 0x8000) ? 2u : 1u;
    const std::array<U, 4> positive{0x3F800000, 0x3F800000, 0x3F800001, 0x3F800000};
    const std::array<U, 4> negative{0xBF800000, 0xBF800001, 0xBF800000, 0xBF800000};
    const std::array<U, 4> pos_over{0x7F800000, 0x7F7FFFFF, 0x7F800000, 0x7F7FFFFF};
    const std::array<U, 4> neg_over{0xFF800000, 0xFF800000, 0xFF7FFFFF, 0xFF7FFFFF};
    for (O opcode : {O::Addps, O::Subps}) for (U rc = 0; rc < 4; ++rc)
        for (U daz = 0; daz < daz_count; ++daz) for (U ftz = 0; ftz < ftz_count; ++ftz)
            for (U sticky : {0u, 0x15u, 0x3Fu}) for (bool memory : {false, true}) {
                const bool sub = opcode == O::Subps;
                const U control = 0x1F80 | (rc << 13) | (daz << 6) | (ftz << 15) | sticky;
                Words b{0x33800000, 0xB3800000, 0x7F7FFFFF, 0xFF7FFFFF};
                Case rounding(opcode, control, {0x3F800000, 0xBF800000, 0x7F7FFFFF, 0xFF7FFFFF},
                    sub ? negate(b) : b, 4, 6, memory);
                execute(rounding, hardware, {positive[rc], negative[rc], pos_over[rc], neg_over[rc]}, 0x28);
                b = {0x807FFFFF, 0x007FFFFF, 1, 0x80000001};
                Case tiny(opcode, control, {0x00800000, 0x80800000, 0x3F800000, 0xBF800000},
                    sub ? negate(b) : b, 1, 3, memory);
                execute(tiny, hardware,
                    {daz ? 0x00800000u : (ftz ? 0u : 1u), daz ? 0x80800000u : (ftz ? 0x80000000u : 0x80000001u),
                        !daz && rc == 2 ? 0x3F800001u : 0x3F800000u,
                        !daz && rc == 1 ? 0xBF800001u : 0xBF800000u},
                    daz ? 0u : (ftz ? 0x32u : 0x22u));
                const U cancel = rc == 1 ? 0x80000000u : 0u;
                Case zero(opcode, control, {0x3F800000, 0xBF800000, 0x80000000, 0},
                    sub ? Words{0x3F800000, 0xBF800000, 0, 0x80000000} :
                        Words{0xBF800000, 0x3F800000, 0x80000000, 0}, 5, 7, memory);
                execute(zero, hardware, {cancel, cancel, 0x80000000, 0}, 0);
            }
    // The virtual MXCSR governs results even when the host starts in another RC.
    const U saved = _mm_getcsr(); _mm_setcsr(0x7F80);
    try {
        Case c(O::Addps, 0x5F80, {0x3F800000, 0xBF800000, 0, 0}, {0x33800000, 0xB3800000, 0, 0});
        execute(c, hardware, {0x3F800001, 0xBF800000, 0, 0}, 0x20);
        check(_mm_getcsr() == 0x7F80, "caller host rounding restored after virtual instruction");
    } catch (...) { _mm_setcsr(saved); throw; }
    _mm_setcsr(saved);
}
void requests_and_effects(NativePackedAddSubFixture& hardware) {
    stage = "stable enum and malformed protocols";
    check(static_cast<U>(O::Mulps) == 28 && static_cast<U>(O::Addps) == 29 && static_cast<U>(O::Subps) == 30,
        "additive stable opcode values");
    for (O opcode : {O::Addps, O::Subps}) {
        Case model(opcode, 0x1F80, {}, {});
        std::vector<I> invalid;
        for (Kind kind : {Kind::None, Kind::CapturedSigned32, static_cast<Kind>(255)}) {
            I i = model.instruction; i.operand_kind = kind; invalid.push_back(i);
        }
        for (U size : {0u, 4u, 8u, 15u, 17u}) {
            I i = model.instruction; i.operand_kind = Kind::CapturedMemory; i.xmm_source = 0;
            i.captured_operand.size = static_cast<std::uint8_t>(size); invalid.push_back(i);
        }
        { I i = model.instruction; i.logical_st_index = 1; invalid.push_back(i); }
        { I i = model.instruction; i.xmm_destination = 8; invalid.push_back(i); }
        { I i = model.instruction; i.xmm_source = 8; invalid.push_back(i); }
        { I i = model.instruction; i.captured_operand.size = 1; invalid.push_back(i); }
        { I i = model.instruction; i.operand_kind = Kind::CapturedMemory; i.captured_operand.size = 16; invalid.push_back(i); }
        for (const I& i : invalid) {
            Case c(opcode, 0x1F80, {}, {}); Canned b;
            rejected([&] { (void)c.fp.prepare_instruction(i, b, c.flags); }, "invalid request rejected");
            check(b.calls == 0 && c.input.reads.empty(), "invalid request precedes backend and provider");
        }
        const auto old_executions = hardware.executions;
        const U host_control = _mm_getcsr();
        for (U control : {0x1F00u, 0x1E80u, 0x1B80u, 0x1F80u | 0x10000u}) {
            Case c(opcode, control, {}, {});
            rejected([&] { (void)c.fp.prepare_instruction(c.instruction, hardware, c.flags); },
                "unmasked or unsupported host request rejected");
            check(c.input.reads.size() == 1 && c.input.reads[0] == K{F::Mxcsr, 0} &&
                hardware.executions == old_executions && _mm_getcsr() == host_control,
                "host refusal precedes XMM acquisition and scratch-state restore");
        }
        const std::vector<std::function<void(E&)>> malformed{
            [](E& e) { e.writes[0].captured.size = 4; },
            [](E& e) { e.writes[0].field.index = 0; },
            [](E& e) { e.write_count = 1; },
            [](E& e) { e.writes[1].captured = integer(0x1F84); },
            [](E& e) { e.writes[1].captured = integer(0x3F80); },
            [](E& e) { e.conditions.value = 1; },
            [](E& e) { e.detected_x87_causes = std::uint16_t{0}; },
            [](E& e) { e.unbound_environment_count = 1; e.unbound_environment_fields[0] = {F::X87DataPointer, 0}; },
            [](E& e) { e.writeback = fc::CandidateNativeFpWriteback::Suppressed; }
        };
        for (const auto& mutate : malformed) {
            Case c(opcode, 0x1F80, {1, 2, 3, 4}, {}); Canned b;
            b.effect = normal(c.instruction, {}, c.control); mutate(b.effect);
            rejected([&] { (void)c.fp.prepare_instruction(c.instruction, b, c.flags); }, "malformed delta rejected");
            check(words(c.fp.read_field({F::XmmRegister, 3}, 0, 16)) == c.left &&
                word(c.fp.read_field({F::Mxcsr, 0}, 0, 4)) == c.control && c.flags.read(All) == 0x814,
                "malformed delta publishes no partial state");
        }
        for (U mxcsr : {0x1F00u, 0x10000u | 0x1F80u}) {
            Case c(opcode, mxcsr, {}, {}); const auto executions = hardware.executions;
            rejected([&] { (void)c.fp.prepare_instruction(c.instruction, hardware, c.flags); },
                "host adapter rejects unmasked or reserved MXCSR");
            check(hardware.executions == executions && c.input.reads.size() == 1 &&
                c.input.reads[0] == K{F::Mxcsr, 0}, "unsafe control rejected before XMM read or machine execution");
        }
    }
}
void delivery_and_tickets(NativePackedAddSubFixture& hardware) {
    stage = "mapped unmasked protocol and stale tickets";
    // These are protocol-only envelopes, not observed host traps or numerical
    // exception-priority claims. The machine fixture never executes unmasked.
    for (O opcode : {O::Addps, O::Subps}) for (U cause : {1u, 2u, 8u, 0x10u, 0x20u})
        for (U sticky : {0u, 0x3Fu}) {
            const U control = (0x1F80u & ~(cause << 7)) | sticky;
            Case c(opcode, control, {1, 2, 3, 4}, {}); Canned b;
            b.effect = delivered(c.instruction, control | cause, cause);
            auto ticket = c.fp.prepare_instruction(c.instruction, b, c.flags);
            check(ticket.completion() == Completion::ExceptionDelivered && ticket.result_bytes().size == 0,
                "delivered envelope exposes no numerical output");
            c.fp.commit_instruction(ticket, c.flags);
            check(words(c.fp.read_field({F::XmmRegister, 3}, 0, 16)) == c.left &&
                word(c.fp.read_field({F::Mxcsr, 0}, 0, 4)) == (control | cause) && c.flags.read(All) == 0x814,
                "mapped delivery commits only MXCSR");
        }
    for (O opcode : {O::Addps, O::Subps}) {
        Case old(opcode, 0x1F01, {}, {}); Canned b;
        b.effect = normal(old.instruction, {1, 2, 3, 4}, old.control);
        auto ticket = old.fp.prepare_instruction(old.instruction, b, old.flags);
        old.fp.commit_instruction(ticket, old.flags);
        check(words(old.fp.read_field({F::XmmRegister, 3}, 0, 16)) == Words{1, 2, 3, 4},
            "old unmasked sticky alone does not deliver");
        Case newly(opcode, 0x1F00, {}, {}); b.effect = normal(newly.instruction, {}, 0x1F01);
        rejected([&] { (void)newly.fp.prepare_instruction(newly.instruction, b, newly.flags); },
            "new unmasked flag cannot advance normally");
        Case bad(opcode, 0x1F00, {}, {}); b.effect = delivered(bad.instruction, 0x1F01, 1);
        b.effect.delivery->delivery_origin.virtual_instruction = 0x7777;
        rejected([&] { (void)bad.fp.prepare_instruction(bad.instruction, b, bad.flags); },
            "delivery requires complete reached-origin identity");
        Case stale(opcode, 0x1F80, {0x3F800000, 0x40000000, 0x40400000, 0x40800000}, {});
        auto first = stale.fp.prepare_instruction(stale.instruction, hardware, stale.flags);
        stale.flags.apply({All, 0, 0});
        rejected([&] { stale.fp.commit_instruction(first, stale.flags); }, "condition mutation invalidates packed ticket");
        check(words(stale.fp.read_field({F::XmmRegister, 3}, 0, 16)) == stale.left,
            "stale commit never publishes packed result");
        Case reentrant(opcode, 0x1F80, {0x3F800000, 0x40000000, 0x40400000, 0x40800000}, {});
        bool called = false;
        reentrant.input.hook = [&](K key) {
            if (key.field == F::XmmRegister && !called) {
                called = true; put(reentrant.fp, key, vector({9, 8, 7, 6}));
            }
        };
        rejected([&] { (void)reentrant.fp.prepare_instruction(reentrant.instruction, hardware, reentrant.flags); },
            "needed-field provider replacement rejects preparation after retained snapshot read");
        check(called && words(reentrant.fp.read_field({F::XmmRegister, 3}, 0, 16)) == Words{9, 8, 7, 6},
            "only the explicit provider mutation survives reentrancy");
    }
}
} // namespace
int main() {
    try {
        NativePackedAddSubFixture hardware;
        literals_and_indices(hardware); controls(hardware); requests_and_effects(hardware); delivery_and_tickets(hardware);
        for (const auto& opcode : hardware.executions) for (std::size_t count : opcode)
            check(count != 0, "all six one-instruction adapters exercised");
        for (const auto& opcode : hardware.executions) for (const auto count : opcode)
            check(count != 0, "both opcodes execute self, distinct and captured-memory forms");
        std::cout << "packed ADDPS/SUBPS native: " << checks << " checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "packed ADDPS/SUBPS stage " << stage << " after " << checks << ": " << error.what() << '\n';
        return 1;
    }
}
