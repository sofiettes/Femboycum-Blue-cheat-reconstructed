#include "fc/candidate_native_fp.hpp"
#include <algorithm>
#include <array>
#include <deque>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace fc;
using U = std::uint32_t;
using W = std::uint64_t;
using Field = CandidateNativeFpField;
using Key = CandidateNativeFpFieldKey;
using Bytes = CandidateNativeFpBytes;
using View = CandidateNativeFpReadView;
using Op = CandidateNativeFpOpcode;
using Effects = CandidateNativeFpInstructionEffects;
constexpr Key cw{Field::X87ControlWord, 0}, sw{Field::X87StatusWord, 0};
constexpr Key tw{Field::X87TagWord, 0}, mx{Field::Mxcsr, 0}, x0{Field::XmmRegister, 0};
constexpr U flag_mask = 0x8D5;
std::size_t checks = 0;
std::array<std::size_t, 9> families{};
void check(bool value, const char* reason) {
    ++checks;
    if (!value) throw std::runtime_error(reason);
}
template<class F> void unsupported(F&& action, const char* reason) {
    bool caught = false;
    try { action(); } catch (const UnsupportedCandidateNativeAbiPath&) { caught = true; }
    check(caught, reason);
}
struct ProviderFailure : std::runtime_error { ProviderFailure() : std::runtime_error("owned provider failure") {} };
const std::vector<Key>& keys() {
    static const auto all = [] {
        std::vector<Key> out{cw, sw, tw};
        for (U n = 0; n < 8; ++n) out.push_back({Field::X87PhysicalRegister, static_cast<std::uint8_t>(n)});
        for (U n = 0; n < 8; ++n) out.push_back({Field::XmmRegister, static_cast<std::uint8_t>(n)});
        out.push_back(mx);
        for (Field f : {Field::X87Opcode, Field::X87InstructionPointer, Field::X87InstructionSelector,
                        Field::X87DataPointer, Field::X87DataSelector}) out.push_back({f, 0});
        return out;
    }();
    return all;
}
U width(Key key) {
    if (key.field == Field::X87PhysicalRegister) return 10;
    if (key.field == Field::XmmRegister) return 16;
    if (key.field == Field::Mxcsr || key.field == Field::X87InstructionPointer || key.field == Field::X87DataPointer) return 4;
    return 2;
}
U slot(Key key) {
    const auto it = std::find(keys().begin(), keys().end(), key);
    if (it == keys().end()) throw std::runtime_error("fixture key");
    return static_cast<U>(it - keys().begin());
}
Bytes word(U value, U count) {
    Bytes b{}; b.size = static_cast<std::uint8_t>(count);
    for (U n = 0; n < count; ++n) b.bytes[n] = static_cast<std::uint8_t>(value >> (8 * n));
    return b;
}
bool same(Bytes a, Bytes b) {
    return a.size == b.size && std::equal(a.bytes.begin(), a.bytes.begin() + a.size, b.bytes.begin());
}
void put(CandidateNativeFpState& fp, Key key, U offset, Bytes value) {
    fp.write_field(key, offset, {value.bytes.data(), value.size});
}
struct Memory final : CandidateStorageEffects {
    std::array<std::uint8_t, 4096> data{};
    std::span<std::uint8_t> bind_bytes(U a, U n) override {
        if (a > data.size() || n > data.size() - a) throw ProviderFailure{};
        return {data.data() + a, n};
    }
    U allocate_41da7b7c(U) override { throw ProviderFailure{}; }
    void copy_4200c9a0(U, U, U) override { throw ProviderFailure{}; }
    void dispose_41da7be5(U, U) override { throw ProviderFailure{}; }
    void dispose_aligned_41da7bf3(U, U, U) override { throw ProviderFailure{}; }
};
struct AbiInputs final : CandidateNativeAbiInputs {
    U register_after_call(CandidateNativeCallPhase, CandidateNativeRegister) override { throw ProviderFailure{}; }
    std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase, U, U) override { throw ProviderFailure{}; }
    U exception_chain_head_at_entry() override { throw ProviderFailure{}; }
    U exception_chain_head_after_call(CandidateNativeCallPhase) override { throw ProviderFailure{}; }
};
struct Inputs final : CandidateNativeFpInputs {
    struct Read { W phase; Key key; U offset, count; };
    std::vector<Read> reads;
    std::deque<std::array<std::uint8_t, 16>> owned;
    std::vector<CandidateNativeCallPhase> issued;
    std::function<void(Key, U, U)> callback;
    bool short_return = false, numeric = false;
    Bytes literal(Key key, U offset, U count, W phase) const {
        Bytes b{}; b.size = static_cast<std::uint8_t>(count);
        for (U n = 0; n < count; ++n)
            b.bytes[n] = static_cast<std::uint8_t>(0x31u + slot(key) * 7u + U(phase) * 19u + (offset + n) * 11u);
        if (numeric && (key == cw || key == sw || key == tw || key == mx)) {
            const U value = key == cw ? 0x37Fu : key == tw ? 0xFFFFu : key == mx ? 0x1F80u : 0u;
            for (U n = 0; n < count; ++n) b.bytes[n] = static_cast<std::uint8_t>(value >> (8 * (offset + n)));
        }
        return b;
    }
    std::span<const std::uint8_t> acquire(W phase, Key key, U offset, U count) {
        reads.push_back({phase, key, offset, count});
        const Bytes b = literal(key, offset, count, phase);
        owned.push_back(b.bytes);
        auto* const captured = owned.back().data(); // deque references survive recursive acquisition.
        const auto action = callback;
        if (action) action(key, offset, count);
        return {captured, short_return ? count - 1 : count};
    }
    std::span<const std::uint8_t> bytes_at_entry(Key key, U offset, U count) override {
        return acquire(0, key, offset, count);
    }
    std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase p, Key key, U offset, U count) override {
        if (std::find(issued.begin(), issued.end(), p) == issued.end()) throw ProviderFailure{};
        return acquire(p.ordinal, key, offset, count);
    }
};
struct Context {
    Memory memory;
    AbiInputs abi_inputs;
    Inputs inputs;
    CandidateNativeAbiState cpu;
    CandidateNativeFpState fp;
    CandidateNativeConditionState conditions;
    W phase = 0;
    Context(bool returned = false) : cpu(memory, {0, 4096, "owned lifetime fixture stack"}, abi_inputs, 7101),
                                    fp(inputs, 7101), conditions(7101) {
        cpu.define_register(CandidateNativeRegister::Esp, 0x800);
        cpu.define_exception_chain_head(0x12345678);
        if (returned) returned_phase();
        conditions.apply({flag_mask, 0x895, 0});
    }
    void returned_phase() {
        const auto call = cpu.begin_call(0x41400000, 5);
        inputs.issued.push_back(call.phase);
        CandidateNativeOpaqueFpCall guard(call, cpu, fp, conditions);
        guard.complete();
        phase = call.phase.ordinal;
    }
    void poison_through_issued_call() {
        cpu.define_register(CandidateNativeRegister::Esp, 0x800);
        const auto call = cpu.begin_call(0x41400010, 5);
        CandidateNativeOpaqueFpCall guard(call, cpu, fp, conditions);
        guard.fail();
    }
};
Bytes replaced(Bytes original) {
    for (U n = 0; n < original.size; ++n) original.bytes[n] ^= 0xA7;
    return original;
}

void all_field_replacements() {
    check(keys().size() == 25, "all25 actual keys enumerated");
    for (bool returned : {false, true}) for (bool snapshot : {false, true}) for (Key key : keys()) {
        for (U mode = 0; mode < width(key) + 2; ++mode) {
            ++families[0]; Context c(returned);
            auto retained = snapshot ? c.fp.snapshot_view() : std::unique_ptr<View>{}; const View& view = snapshot ? *retained : c.fp;
            const Bytes original = c.inputs.literal(key, 0, width(key), c.phase);
            const Key target = mode == width(key) + 1 ? keys()[(slot(key) + 1) % keys().size()] : key;
            Bytes change = replaced(c.inputs.literal(target, 0, width(target), c.phase));
            const bool partial = mode > 0 && mode <= width(key);
            const U offset = partial ? mode - 1 : 0;
            if (partial) { change.bytes[0] = change.bytes[offset]; change.size = 1; }
            c.inputs.callback = [&](Key reached, U o, U n) {
                check(reached == key && o == 0 && n == width(key), "only reached full field acquired");
                c.inputs.callback = {}; put(c.fp, target, offset, change);
            };
            bool published = false;
            if (snapshot) {
                const Bytes observed = view.read_field(key, 0, width(key)); published = true;
                check(same(observed, original), "immutable snapshot safely returns retained-phase bytes during original replacement");
            } else {
                unsupported([&] { (void)view.read_field(key, 0, width(key)); published = true; }, "live same/partial/other replacement rejects before result publication");
            }
            check(published == snapshot, "live and immutable snapshot contracts remain distinct");
            check(c.inputs.reads.size() == 1 && c.inputs.reads[0].phase == c.phase, "one genuine entry/issued phase acquisition");
            Bytes expected = original;
            if (target == key) for (U n = 0; n < change.size; ++n) expected.bytes[offset + n] = change.bytes[n];
            check(same(c.fp.read_field(key, 0, width(key)), expected), "genuine original field replacement remains without rollback");
            check(same(c.fp.read_field(target, offset, change.size), change), "actual callback write remains exactly applied");
            check(c.inputs.reads.size() == 1, "failed live acquisition retains valid cached remainder without repeated provider");
        }
    }
}
Effects compare_effects() {
    Effects e{}; e.completion = CandidateNativeFpCompletion::Advanced;
    e.writes[e.write_count++] = {mx, 0, word(0x1F80, 4)};
    e.conditions = {flag_mask, 0x40, 0}; return e;
}
Effects fld_effects() {
    Effects e{}; e.completion = CandidateNativeFpCompletion::Advanced;
    e.writes[e.write_count++] = {sw, 0, word(0x3800, 2)};
    e.writes[e.write_count++] = {tw, 0, word(0x3FFF, 2)};
    Bytes raw{}; raw.size = 10; raw.bytes[7] = 0x80; raw.bytes[8] = 0xFF; raw.bytes[9] = 0x3F;
    e.writes[e.write_count++] = {{Field::X87PhysicalRegister, 7}, 0, raw};
    e.detected_x87_causes = std::uint16_t{0}; e.pending_x87_causes_after = std::uint16_t{0}; return e;
}
struct Backend final : CandidateNativeFpInstructionBackend {
    bool fld = false, returned_effects = false; const View* retained = nullptr; unsigned calls = 0;
    Effects prepare_instruction(const CandidateNativeFpInstruction&, const View& before) override {
        ++calls; if (fld) { returned_effects = true; return fld_effects(); }
        const View& read = retained ? *retained : before;
        (void)read.read_field(mx, 0, 4); (void)read.read_field(x0, 0, 4);
        returned_effects = true; return compare_effects();
    }
};
CandidateNativeFpInstruction request(bool fld) {
    CandidateNativeFpInstruction i{}; i.opcode = fld ? Op::Fld32 : Op::Ucomiss;
    i.origin.evidence_instruction = fld ? 0x4137118Cu : 0x4148EDE3u;
    if (fld) { i.operand_kind = CandidateNativeFpOperandKind::CapturedMemory; i.captured_operand = word(0x3F800000, 4); i.origin.memory_token = 0x20AC; }
    else { i.operand_kind = CandidateNativeFpOperandKind::XmmRegister; i.xmm_source = 1; }
    return i;
}
void instruction_acquisition() {
    for (bool returned : {false, true}) for (Key key : {cw, sw, tw}) for (bool partial : {false, true}) {
        ++families[1]; Context c(returned); c.inputs.numeric = true; Backend b; b.fld = true;
        const Bytes change = partial ? word(0xA7, 1) : replaced(c.inputs.literal(key, 0, 2, c.phase));
        c.inputs.callback = [&](Key reached, U, U) { if (reached == key) { c.inputs.callback = {}; put(c.fp, key, 0, change); } };
        bool published = false;
        unsupported([&] { auto ticket = c.fp.prepare_instruction(request(true), b, c.conditions); (void)ticket; published = true; }, "existing27 validator same CW/SW/TW acquisition cleanly rejects");
        check(!published && b.calls == 1, "cannedvalid backend makes no input reads before actual27 validator");
        check(same(c.fp.read_field(key, 0, change.size), change), "validator callback mutation retained");
        check(c.conditions.read(flag_mask) == 0x895, "failed27 preparation has no condition publication");
    }
    for (bool returned : {false, true}) for (bool snapshot : {false, true}) for (Key key : {mx, x0}) for (bool partial : {false, true}) {
        ++families[1]; Context c(returned); c.inputs.numeric = true; Backend b;
        auto retained = snapshot ? c.fp.snapshot_view() : std::unique_ptr<View>{}; if (snapshot) b.retained = retained.get();
        Bytes change = replaced(c.inputs.literal(key, 0, 4, c.phase)); if (partial) change.size = 1;
        c.inputs.callback = [&](Key reached, U, U) { if (reached == key) { c.inputs.callback = {}; put(c.fp, key, 0, change); } };
        bool published = false;
        unsupported([&] { auto ticket = c.fp.prepare_instruction(request(false), b, c.conditions); (void)ticket; published = true; }, "synthetic backend currentMXCSR/leftlow acquisition invalidates joint ticket");
        check(!published && b.calls == 1, "no invalid prepared output escapes either live or snapshot backend");
        check(b.returned_effects == snapshot, "snapshot backend completes both old-phase reads before final joint stale-ticket rejection");
        check(same(c.fp.read_field(key, 0, change.size), change), "backend provider writes persist with no rollback");
        check(c.conditions.read(flag_mask) == 0x895, "invalid backend result did not publish comparison flags");
        check(std::all_of(c.inputs.reads.begin(), c.inputs.reads.end(), [](const auto& r) { return (r.key == mx || r.key == x0) && r.offset == 0 && r.count == 4; }), "no eager high or foreign fields in backend acquisition");
    }
}
void snapshot_durability() {
    for (bool returned : {false, true}) for (Key key : keys()) {
        ++families[2]; Context c(returned); auto retained = c.fp.snapshot_view();
        const Bytes old = c.inputs.literal(key, 0, width(key), c.phase), change = replaced(old);
        put(c.fp, key, 0, change);
        check(same(retained->read_field(key, 0, width(key)), old), "snapshot after earlier completed original write still lazily resolves its retained phase");
        check(same(c.fp.read_field(key, 0, width(key)), change), "retained view does not resurrect old data in original state");
        check(c.inputs.reads.size() == 1, "snapshot construction and original known write acquire no provider");
    }
    ++families[2]; Context c; auto entry = c.fp.snapshot_view(); c.returned_phase();
    check(same(entry->read_field(x0, 0, 4), c.inputs.literal(x0, 0, 4, 0)), "entry snapshot retains entry even after a genuine completed call");
    check(same(c.fp.read_field(x0, 0, 4), c.inputs.literal(x0, 0, 4, c.phase)), "current state uses exact issued returned phase");
    check(c.inputs.reads.size() == 2 && c.inputs.reads[0].phase == 0 && c.inputs.reads[1].phase == c.phase, "distinct explicit phase inputs, no entry fallback");
}
void phase_and_expiry() {
    for (bool returned : {false, true}) {
        ++families[3]; std::unique_ptr<View> retained;
        { Context c(returned); retained = c.fp.snapshot_view(); check(c.inputs.reads.empty(), "call and snapshot construction remain lazy");
          for (Key key : keys()) check(same(c.fp.read_field(key, 0, width(key)), c.inputs.literal(key, 0, width(key), c.phase)), "all actual widths retain correct entry/issued phase literals");
          check(std::all_of(c.inputs.reads.begin(), c.inputs.reads.end(), [&](const auto& r) { return r.phase == c.phase; }), "every read belongs to exact current issued phase"); }
        unsupported([&] { (void)retained->read_field(cw, 0, 2); }, "retained view expires before querying destroyed provider");
    }
}
void sparse_and_cached() {
    for (bool returned : {false, true}) for (bool snapshot : {false, true}) {
        ++families[4]; Context c(returned); auto held = snapshot ? c.fp.snapshot_view() : std::unique_ptr<View>{}; const View& view = snapshot ? *held : c.fp;
        for (Key key : keys()) check(view.read_field(key, width(key), 0).size == 0, "zero extent at genuine field end consumes no byte/provider");
        check(c.inputs.reads.empty(), "all zero extents remain lazy");
        check(same(view.read_field(x0, 4, 4), c.inputs.literal(x0, 4, 4, c.phase)), "first sparse run resolves exact middle4");
        (void)view.read_field(x0, 4, 4); check(c.inputs.reads.size() == 1, "repeated cached run has no second provider");
        check(same(view.read_field(x0, 0, 16), c.inputs.literal(x0, 0, 16, c.phase)), "cached and uncached runs produce exact full field");
        check(c.inputs.reads.size() == 3 && c.inputs.reads[1].offset == 0 && c.inputs.reads[1].count == 4 && c.inputs.reads[2].offset == 8 && c.inputs.reads[2].count == 8, "unknown coalescing skips middle cached4 without eager foreign data");
        (void)view.read_field(x0, 0, 16); check(c.inputs.reads.size() == 3, "full cached repeat stays provider-free");
        const Bytes known = word(0x1234, 2); put(c.fp, cw, 0, known);
        c.inputs.callback = [](Key, U, U) { throw ProviderFailure{}; };
        check(same(c.fp.read_field(cw, 0, 2), known), "known field does not query unavailable input");
    }
    for (bool returned : {false, true}) for (bool snapshot : {false, true}) {
        ++families[4]; Context c(returned); auto held = snapshot ? c.fp.snapshot_view() : std::unique_ptr<View>{}; const View& view = snapshot ? *held : c.fp;
        (void)view.read_field(x0, 0, 4); const Bytes old = c.inputs.literal(x0, 0, 16, c.phase), change = replaced(old);
        c.inputs.callback = [&](Key key, U offset, U count) { check(key == x0 && offset == 4 && count == 12, "partially cached remainder acquired exactly"); c.inputs.callback = {}; put(c.fp, x0, 0, change); };
        if (snapshot) check(same(view.read_field(x0, 0, 16), old), "retained cached prefix and replaced-original remainder remain one phase");
        else unsupported([&] { (void)view.read_field(x0, 0, 16); }, "partial-cache live replacement rejects without dangling owner");
        check(same(c.fp.read_field(x0, 0, 16), change), "partial-cache failure never rolls back genuine full replacement");
    }
}
void provider_faults() {
    for (bool returned : {false, true}) for (bool snapshot : {false, true}) for (Key key : keys()) for (U mode = 0; mode < 5; ++mode) {
        ++families[5]; Context c(returned); auto held = snapshot ? c.fp.snapshot_view() : std::unique_ptr<View>{}; const View& view = snapshot ? *held : c.fp;
        const Bytes old = c.inputs.literal(key, 0, width(key), c.phase); Bytes change = replaced(old);
        if (mode == 2) change.size = 1;
        c.inputs.callback = [&](Key reached, U, U) {
            check(reached == key, "fault at actual reached field only"); c.inputs.callback = {};
            if (mode == 1 || mode == 2 || mode == 4) put(c.fp, key, 0, change);
            if (mode <= 1) throw ProviderFailure{};
            if (mode == 4) c.poison_through_issued_call();
        };
        c.inputs.short_return = mode == 2 || mode == 3;
        bool published = false;
        if (mode <= 1) {
            bool exact = false; try { (void)view.read_field(key, 0, width(key)); published = true; } catch (const ProviderFailure& e) { exact = std::string(e.what()) == "owned provider failure"; }
            check(exact, "original provider exception propagates exactly before/after replacement");
        } else unsupported([&] { (void)view.read_field(key, 0, width(key)); published = true; }, "short return or callback poison rejects safely");
        check(!published && c.inputs.reads.size() == 1, "failed provider exposes no run result");
        if (mode == 4) {
            unsupported([&] { (void)c.fp.read_field(key, 0, width(key)); }, "poisoned original rejected before any new provider");
            if (snapshot) unsupported([&] { (void)held->read_field(key, 0, width(key)); }, "poisoned retained view rejected before cache dereference");
            check(c.inputs.reads.size() == 1, "poison does not reacquire provider");
            continue;
        }
        c.inputs.short_return = false;
        Bytes expected = old;
        if (mode == 1 || mode == 2) for (U n = 0; n < change.size; ++n) expected.bytes[n] = change.bytes[n];
        check(same(c.fp.read_field(key, 0, width(key)), expected), "provider mutation survives exception/short run without rollback");
        if (snapshot) check(same(held->read_field(key, 0, width(key)), old), "retained phase can retry after ordinary provider failure");
        check(c.inputs.reads.size() >= (mode == 1 && !snapshot ? 1u : 2u), "uncached failed run retries where still needed");
    }
}
void readonly_recursion() {
    for (bool returned : {false, true}) for (bool snapshot : {false, true}) for (bool same_field : {false, true}) {
        ++families[6]; Context c(returned); auto held = snapshot ? c.fp.snapshot_view() : std::unique_ptr<View>{}; const View& view = snapshot ? *held : c.fp;
        c.inputs.callback = [&](Key key, U, U) {
            check(key == x0, "bounded recursive outer request"); c.inputs.callback = {};
            const Key nested = same_field ? x0 : mx;
            check(same(view.read_field(nested, 0, 4), c.inputs.literal(nested, 0, 4, c.phase)), "pure bounded recursive read retains exact bytes");
        };
        check(same(view.read_field(x0, 0, 16), c.inputs.literal(x0, 0, 16, c.phase)), "readonly recursive acquisition does not spuriously fail");
        check(c.inputs.reads.size() == 2, "pure recursive requests make only two genuine acquisitions");
        (void)view.read_field(x0, 0, 16); check(c.inputs.reads.size() == 2, "recursive completed cache reused");
    }
}
void tickets_and_joint_reentrancy() {
    for (bool returned : {false, true}) for (bool fld : {false, true}) for (bool snapshot : {false, true}) {
        if (fld && snapshot) continue; // Existing27 validator reads live state; snapshot backend cases are separate.
        ++families[7]; Context c(returned); c.inputs.numeric = true; Backend b; b.fld = fld;
        auto held = snapshot && !fld ? c.fp.snapshot_view() : std::unique_ptr<View>{}; if (snapshot && !fld) b.retained = held.get();
        c.inputs.callback = [&](Key, U, U) { c.inputs.callback = {}; c.conditions.apply({1, 0, 0}); };
        bool published = false;
        unsupported([&] { auto ticket = c.fp.prepare_instruction(request(fld), b, c.conditions); (void)ticket; published = true; }, "condition-only callback invalidates both-state prepared transaction after backend/27validator");
        check(!published && c.conditions.read(flag_mask) == 0x894, "only genuine condition-side mutation persists, no backend flag publication");
        check(b.returned_effects && c.inputs.reads.size() == (fld ? 3u : 2u), "conditions-only callback reaches genuine post-backend or post-validator joint check");
        check(same(c.fp.read_field(fld ? sw : mx, 0, fld ? 2u : 4u), word(fld ? 0u : 0x1F80u, fld ? 2u : 4u)), "failed ticket has no staged/committed status output");
    }
    for (bool returned : {false, true}) {
        ++families[7]; Context c(returned); const Bytes old = c.inputs.literal(cw, 0, 2, c.phase);
        c.inputs.callback = [&](Key, U, U) { c.inputs.callback = {}; c.conditions.apply({1, 0, 0}); };
        check(same(c.fp.read_field(cw, 0, 2), old), "plain FP read does not invent a condition-state dependency");
        check(c.conditions.read(flag_mask) == 0x894, "independent genuine condition effect retained");
    }
}
void successful_controls() {
    for (bool returned : {false, true}) for (bool fld : {false, true}) {
        ++families[8]; Context c(returned); c.inputs.numeric = true; Backend b; b.fld = fld;
        auto ticket = c.fp.prepare_instruction(request(fld), b, c.conditions);
        check(ticket.completion() == CandidateNativeFpCompletion::Advanced && ticket.result_bytes().size == 0, "unchanged successful protocol still prepares ordinary ticket");
        check(c.conditions.read(flag_mask) == 0x895, "preparation has no early condition publication");
        check(same(c.fp.read_field(fld ? sw : mx, 0, fld ? 2u : 4u), word(fld ? 0u : 0x1F80u, fld ? 2u : 4u)), "preparation has no early status publication");
        c.fp.commit_instruction(ticket, c.conditions);
        if (fld) {
            check(same(c.fp.read_field(sw, 0, 2), word(0x3800, 2)) && same(c.fp.read_field(tw, 0, 2), word(0x3FFF, 2)), "existing27 exact successful SW/TW writes still commit");
            check(same(c.fp.read_field({Field::X87PhysicalRegister, 7}, 0, 10), fld_effects().writes[2].captured), "existing27 exact1.0 raw80 commits without host execution");
            check(c.conditions.read(flag_mask) == 0x895 && c.inputs.reads.size() == 3, "27 control consumes onlyCW/SW/TW and preserves conditions");
        } else check(c.conditions.read(flag_mask) == 0x40 && c.inputs.reads.size() == 2, "synthetic old21 transaction commits only its represented status/conditions");
        unsupported([&] { c.fp.commit_instruction(ticket, c.conditions); }, "existing once-only ticket remains unchanged");
    }
}
}
int main() {
    try {
        all_field_replacements(); instruction_acquisition(); snapshot_durability(); phase_and_expiry();
        sparse_and_cached(); provider_faults(); readonly_recursion(); tickets_and_joint_reentrancy(); successful_controls();
        std::ofstream report("fp-input-lifetime-evidence.json");
        if (!report) throw std::runtime_error("lifetime evidence open");
        report << "{\"checks\":" << checks << ",\"actual_field_keys\":25,\"widths\":[2,4,10,16],\"families\":[";
        for (U n = 0; n < families.size(); ++n) report << (n ? "," : "") << families[n];
        report << "],\"old_witness_reruns\":0,\"hardware_numeric_instructions_executed\":0,\"live_generation_rejection\":true,\"snapshot_retained_phase_preserved\":true}\n";
        report.close(); if (!report) throw std::runtime_error("lifetime evidence write");
        std::cout << "FP input lifetime: " << checks << " checks passed\n"; return 0;
    } catch (const std::exception& error) {
        std::cerr << "FP input lifetime after " << checks << ": " << error.what() << '\n'; return 1;
    }
}
