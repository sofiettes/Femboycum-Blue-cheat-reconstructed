#include "fc/candidate_preparation.hpp"
#include "fc/candidate_entry_state.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <functional>
#include <iostream>
#include <optional>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
using U = std::uint32_t;
using Frame = fc::CandidateCollectionCallFrame;
std::size_t checks{};
void check(bool value, const char* message) { ++checks; if (!value) throw std::runtime_error(message); }
U bits(float value) { return std::bit_cast<U>(value); }
struct Failure final : std::runtime_error { Failure() : std::runtime_error("reached authored actual-call failure") {} };
struct Missing final : std::runtime_error { Missing() : std::runtime_error("missing supplied native storage/input") {} };
struct Block { U token; std::vector<std::uint8_t> bytes; bool live = true; };
struct Binding { U token, count; };

struct Fixture final : fc::CandidatePrimitiveStorageEffects, fc::CandidateHistoryEffects,
    fc::CandidateEntryStateEffects, fc::PointScaleEffects, fc::CandidatePreparationRuntimeEffects {
    static constexpr U s = 0x00D00000, candidate = 0x00F00000, alternate = 0x00F10000;
    static constexpr U actor = 0x00100000, entry = 0x00200000, alternate_entry = 0x00220000;
    static constexpr U metadata = 0x00300000, metadata_cell = 0x00400000;
    static constexpr U clock = 0x00900000, actor_cell = 0x00A00000, local = 0x00B00000, peb = 0x00E00000;
    static constexpr U entries = 0x01200000, shape = 0x01210000, network_table = 0x01300000;
    static constexpr U owner = 0x01400000, entity_list = 0x01500000, entity_table = 0x01510000;
    static constexpr U masks = 0x01600000, engine = 0x01700000, engine_table = 0x01710000;
    static constexpr U actor_table = 0x01800000, suppression = 0x01900000, suppression_table = 0x01910000;
    static constexpr U initial_cookie = 0x1234ABCD, initial_head = 0xC0FFEE11;
    static constexpr U selector_s = s - 0x2C;
    static constexpr U scale_s = s - 0xF0;
    std::vector<Block> blocks;
    std::vector<Binding> bindings;
    std::vector<std::array<U, 3>> frames, copies, fills, frees;
    std::vector<std::array<U, 2>> allocations, history_arguments;
    std::vector<std::array<U, 5>> banks;
    std::vector<std::array<U, 10>> scale_prefixes;
    std::vector<U> scale_addresses;
    std::vector<U> operand_cells;
    std::function<void(Fixture&, U)> on_integer;
    std::function<void(Fixture&)> on_format;
    std::function<void(Fixture&, U)> on_process;
    std::function<void(Fixture&)> on_allocate;
    std::array<std::uint8_t, 8> current_abi{0x89, 0xC7, 0xC0, 0x7F, 0x55, 0xCC, 0xBB, 0xAA};
    std::vector<std::array<U, 3>> current_inputs;
    std::optional<U> missing_token, short_token;
    std::optional<U> scale_missing_address, fail_binding_token;
    U fail_binding_visit{}, matching_binding_visits{};
    bool fail_binding_short{};
    U integer_value{}, integer_calls{}, formats{}, scale_reads{}, epochs{}, heads{};
    U lookups{}, process_calls{}, engine_calls{}, trig{}, queries{}, conversions{};
    U fail_frame_site{}, fail_operand{}, fail_process{}, fail_trig{};
    bool fail_head{}, fail_allocate{}, fail_fill{}, fail_copy{};
    bool provide_current = true, short_current = false;
    U wrong_frame_callee{};
    U next_allocation = 0x02000000;
    U query_address = local + 0x100;
    U scale_property_offset = 0x380;

    Fixture() {
        add(s - 0x8000, 0x9000, 0xA5); // One shared physical stack for every nested call.
        add(0x424A0000, 0x100000); add(0x42230000, 0x10000); add(0x42262700, 4);
        for (const auto [token, count] : std::array<std::array<U, 2>, 18>{{
            {candidate, 0x170}, {alternate, 0x170}, {actor, 0x1000}, {entry, 0xF100},
            {alternate_entry, 0xF100}, {metadata, 0x3000}, {metadata_cell, 0x40}, {clock, 0x100},
            {actor_cell, 4}, {local, 0x1000}, {peb, 0x100}, {entries, 128}, {shape, 0x40},
            {network_table, 0x40}, {entity_list, 4}, {entity_table, 0x20}, {engine, 4}, {engine_table, 0x200}}}) add(token, count);
        add(owner, 0x22000); add(masks, 0x400); add(actor_table, 0x300); add(suppression, 4); add(suppression_table, 0x40);
        add(0x7FFE0000, 0x400);
        put(0x42262700, initial_cookie);
        put(candidate, actor); put(candidate + 4, entry); put(candidate + 0x4C, 3);
        put(alternate, actor); put(alternate + 4, alternate_entry); put(alternate + 0x4C, 4);
        put(actor, actor_table); put(actor_table + 0x278, 0x55556666);
        put(actor + 8, network_table); put(network_table + 0x28, 0xABCDEF12);
        put(actor + 0x380, bits(1)); // Scale getter's independent supplied property.
        put(0x424B03A8, 0); put(0x424F46DC, 0); put(0x42518540, 0);
        put(0x424F4AE8, 0x100); put(actor + 0x100, metadata_cell); put(metadata_cell, metadata);
        put(metadata + 0x9C, 1); put(metadata_cell + 0x30, masks); put(masks, 0x7FF00);
        put(0x4223CA04, clock); put(clock + 0x18, 64); put(clock + 0x20, bits(0.015625f));
        put(0x424AFD68, actor_cell); put(actor_cell, local); put(0x424B0020, 0x100);
        put(0x424B004C, owner); put(peb + 0xA8, 0x20);
        put(entity_list, entity_table); put(entity_table + 0xC, 0x11112222);
        put(engine, engine_table); put(engine_table + 0x174, 0x33334444);
        put(suppression, suppression_table); put(suppression_table + 0x34, 0xAABB1234);
        for (U token : {entry, alternate_entry}) {
            put(token, bits(10)); put(token + 4, bits(20)); put(token + 8, bits(30));
            put(token + 0x3C, 1); put(token + 0xB4, 0x7FFFFFFF);
            constexpr std::array<U, 10> offsets{0xC0, 0x18C0, 0x30C0, 0x48C0, 0x60C0,
                0x78C0, 0x90C0, 0xA8C0, 0xC0C0, 0xD8C0};
            for (U i = 0; i < offsets.size(); ++i) {
                const float x = static_cast<float>(i * 100u + (token == entry ? 0u : 1000u));
                identity(token + offsets[i], x, x * 2, x * 3);
            }
        }
        identity(entries); put(entries + 0x30, shape); put(entries + 0x34, 0);
        put(shape, 0); put(shape + 8, bits(1)); put(shape + 0xC, bits(2)); put(shape + 0x10, bits(3));
        put(shape + 0x14, bits(4)); put(shape + 0x18, bits(5)); put(shape + 0x1C, bits(6)); put(shape + 0x30, bits(1));
        descriptor(3, entries, 1); descriptor(4, entries, 1);
        put(s + 0xC0, 0x7FC0A123); put(s + 0xC4, 0xA1B2C355);
        put(selector_s + 8, 0x7FC0B456); put(selector_s + 0xC, 0xD4E5F677);
    }
    void add(U token, U count, std::uint8_t seed = 0) { blocks.push_back({token, std::vector<std::uint8_t>(count, seed), true}); }
    std::span<std::uint8_t> raw(U token, U count) {
        for (auto& block : blocks) {
            const U offset = token - block.token;
            if (offset <= block.bytes.size() && count <= block.bytes.size() - offset) {
                if (!block.live) throw Missing{};
                return {block.bytes.data() + offset, count};
            }
        }
        throw std::runtime_error("unmapped fixture token " + std::to_string(token) + " bytes " + std::to_string(count));
    }
    U word(U token) { const auto r = raw(token, 4); U value; std::memcpy(&value, r.data(), 4); return value; }
    void put(U token, U value) { const auto r = raw(token, 4); std::memcpy(r.data(), &value, 4); }
    void byte(U token, std::uint8_t value) { raw(token, 1)[0] = value; }
    std::vector<std::uint8_t> saved(U token, U count) { const auto r = raw(token, count); return {r.begin(), r.end()}; }
    void identity(U token, float x = 0, float y = 0, float z = 0) {
        for (U i = 0; i < 12; ++i) put(token + i * 4, 0);
        put(token, bits(1)); put(token + 0x14, bits(1)); put(token + 0x28, bits(1));
        put(token + 0xC, bits(x)); put(token + 0x1C, bits(y)); put(token + 0x2C, bits(z));
    }
    void descriptor(U index, U begin, U count) {
        const U token = 0x424B34F0 + index * 72;
        put(token, begin); put(token + 4, begin + count * 64); put(token + 8, begin + count * 64);
    }
    void full_history_inputs() {
        put(entry, 0); put(entry + 4, 0); put(entry + 8, 0);
        put(entry + 0xB4, 0xFFFFFFFF); put(entry + 0xB0, 0xE0);
        for (U offset : {0xC0u, 0x18C0u, 0x30C0u, 0x48C0u, 0x60C0u,
            0x78C0u, 0x90C0u, 0xA8C0u, 0xC0C0u, 0xD8C0u}) identity(entry + offset, 0, 0, 10);
        for (const auto [global, offset] : std::array<std::array<U, 2>, 9>{{
            {0x424F6398, 0x280}, {0x424B03D0, 0x284}, {0x42500658, 0x290},
            {0x425008D0, 0x294}, {0x424F4B24, 0x2A0}, {0x425006E8, 0x2B0},
            {0x42500650, 0x2D0}, {0x424FDD7C, 0x2E0}, {0x42506C8C, 0x2F0}}}) put(global, offset);
        byte(0x424B34C8u + 72u, 1);
        put(actor_cell, actor); // Cover the state constructor's actual local-actor engine branch.
        put(0x424B0020, 0x390); query_address = actor + 0x390; put(query_address, 123);
    }
    void run() {
        fc::CandidateHistoryBaselineComponents baseline{*this, *this};
        fc::prepare_candidate_primitive_banks_baseline_ordinary(candidate, {s, s + 0xF0}, *this, *this, baseline, *this, *this);
    }
    U select(U selector, U option, U stack = selector_s) {
        fc::CandidateHistoryBaselineComponents baseline{*this, *this};
        return fc::select_candidate_preparation_matrix_bank_baseline_ordinary(entry, selector, option,
            {stack, 0}, *this, *this, baseline);
    }
    bool consumed(U token) const { return std::any_of(bindings.begin(), bindings.end(), [=](const auto& b) { return b.token == token; }); }
    std::span<std::uint8_t> bind_bytes(U token, U count) override {
        bindings.push_back({token, count});
        if (fail_binding_token && token == *fail_binding_token && ++matching_binding_visits == fail_binding_visit) {
            if (!fail_binding_short) throw Missing{};
            return raw(token, count).first(count - 1u);
        }
        if (missing_token && token == *missing_token) throw Missing{};
        auto bytes = raw(token, count);
        return short_token && token == *short_token && count != 0 ? bytes.first(count - 1u) : bytes;
    }
    U allocate_aligned_41da7bac(U count, U alignment) override {
        allocations.push_back({count, alignment}); if (fail_allocate) throw Failure{};
        const U result = next_allocation; next_allocation += 0x10000;
        add(result, count, 0xD7); if (on_allocate) on_allocate(*this); return result;
    }
    void fill_4200cf20(U destination, U value, U count) override {
        fills.push_back({destination, value, count}); if (fail_fill) throw Failure{};
        auto out = raw(destination, count); std::fill(out.begin(), out.end(), static_cast<std::uint8_t>(value));
    }
    void fill_4200cf20(U destination, std::uint8_t value, U count) override { fill_4200cf20(destination, U(value), count); }
    void copy_4200c9a0(U to, U from, U count) override {
        copies.push_back({to, from, count}); if (fail_copy) throw Failure{};
        if (count != 0) { const auto input = saved(from, count); const auto out = raw(to, count); std::copy(input.begin(), input.end(), out.begin()); }
    }
    void dispose_aligned_41da7bf3(U token, U count, U alignment) override {
        frees.push_back({token, count, alignment});
        for (auto& block : blocks) if (block.token == token && block.live) { block.live = false; return; }
        throw Missing{};
    }
    U allocate_41da7b7c(U) override { throw Failure{}; }
    void dispose_41da7be5(U, U) override { throw Failure{}; }
    Frame frame_for_call(U callee, U site, U parent) override {
        frames.push_back({callee, site, parent});
        if (site == fail_frame_site) throw Missing{};
        const auto aligned = [](U bp, U amount) { return ((bp - 12u) & ~15u) - amount; };
        if (callee == 0x413F3AC0) {
            const U arguments = site == 0x413F89EB ? parent : parent - 8u;
            history_arguments.push_back({word(arguments), word(arguments + 4)});
            const U bp = arguments - 8u;
            return {aligned(bp, 0x110) + (wrong_frame_callee == callee ? 4u : 0u), bp};
        }
        if (callee == 0x413F89C0) { check(site == 0x4148C173 && parent == s, "actual selector caller join"); return {parent - 0x2C + (wrong_frame_callee == callee ? 4u : 0u), 0}; }
        if (callee == 0x41343D00) {
            check(site == 0x4148C1A0 && parent == s, "actual primitive-bank caller join");
            banks.push_back({word(parent - 0x10), word(parent - 0xC), word(parent - 8), word(parent - 4), word(word(parent - 0x24) + 0x84)});
            return {parent - 0xB8 + (wrong_frame_callee == callee ? 4u : 0u), 0};
        }
        if (callee == 0x413FFE80) { const U bp = parent - 0x10; return {aligned(bp, 0x100), bp}; }
        if (callee == 0x41B65AC0) { const U bp = parent - 0x14; return {aligned(bp, 0xB0), bp}; }
        if (callee == 0x41B6D170) { const U bp = parent - 0x14; return {aligned(bp, 0x140), bp}; }
        if (callee == 0x41574070) return {parent - 0x9C, 0};
        if (callee == 0x414F2D80) return {parent - 0x28, parent - 8};
        throw std::runtime_error("unmapped native child frame " + std::to_string(callee));
    }
    U thread_epoch(U index) override { check(index == 0, "actual TLS index"); ++epochs; return 0; }
    U peb_object() override { return peb; }
    U actor_index_virtual28(U receiver) override { check(receiver == actor + 8, "actual index receiver"); return 1; }
    U actor_index_virtual28_from_vtable(U receiver, U table) override { check(table == word(receiver), "captured native actor table"); return actor_index_virtual28(receiver); }
    U integer_virtual34(U receiver) override {
        check(receiver == suppression, "actual suppression receiver"); ++integer_calls;
        if (on_integer) on_integer(*this, integer_calls);
        return integer_value;
    }
    U integer_virtual34_from_target(U receiver, U target) override {
        check(receiver == suppression && target == 0xAABB1234, "actual captured suppression target");
        check(word(selector_s - 4) == 0x413F89F8 && word(selector_s - 8) == 0x41B8AD9F,
            "both native suppression CALL return cells precede the actual virtual backend");
        return integer_virtual34(receiver);
    }
    U float_virtual30_return_bits(U) override { throw Failure{}; }
    U context_41343b20(U index) override { check(index == 1, "actual context index"); return 0; }
    U history_index_413341e0(U, U) override { throw Failure{}; }
    U history_4135f0e0(U, U) override { throw Failure{}; }
    U fallback_414f2d80_eax() override { throw Failure{}; }
    void format_41bc0660(U format, U studio, U table, U property) override {
        ++formats;
        const auto string_bytes = [&](U token, const char* text, U count) {
            std::vector<std::uint8_t> expected(count);
            std::memcpy(expected.data(), text, std::strlen(text));
            check(saved(token, count) == expected, "literal formatter buffer including zero tails");
        };
        check(format == s + 0x50 && studio == s + 0x30 && table == s + 0x60 && property == s + 0x90,
            "actual first formatter argument addresses");
        string_bytes(format, "%s %s %s is 0\n", 16); string_bytes(studio, "m_pStudioHdr", 16);
        string_bytes(table, "DT_BaseAnimating", 32); string_bytes(property, "m_hLightingOrigin", 32);
        check(word(s - 4) == property && word(s - 8) == table && word(s - 0xC) == studio && word(s - 0x10) == format,
            "four native formatter pushes precede the actual call");
        check(word(s - 0x14) == 0x4148C0D5, "formatter CALL return word precedes the actual backend");
        if (on_format) on_format(*this);
    }
    std::uint8_t test_413ffe80_al(U, U, U, fc::CandidateStorageEffects&) override { throw std::runtime_error("whole entry-test callback forbidden"); }
    void state_41b65ac0(U, U, U, U, fc::CandidateStorageEffects&) override { throw std::runtime_error("whole state callback forbidden"); }
    void process_41b6d170(U, U, U, U, fc::CandidateStorageEffects&) override { throw std::runtime_error("whole processing callback forbidden"); }
    U query_413130e0(U address) override { check(address == query_address && word(address) == 123, "actual time-property address/value"); ++queries; return 123; }
    U conversion_414f2a50(U value) override { check(value == 123, "actual time conversion value"); ++conversions; return 64; }
    U entity_virtual0c(U, U) override { throw Failure{}; }
    U entity_virtual0c_from_target(U receiver, U target, U index) override {
        check(receiver == entity_list && target == 0x11112222 && index == 1, "actual captured entity-list target"); ++lookups; return actor;
    }
    std::uint8_t actor_virtual278_al(U value) override { check(value == actor, "actual actor gate"); return 1; }
    U fmod_42031040_binary32(double, double) override { throw Failure{}; }
    U sin_420338d0_binary32(double value) override { ++trig; if (fail_trig == trig) throw Failure{}; return bits(static_cast<float>(std::sin(value))); }
    U cos_42030390_binary32(double value) override { ++trig; if (fail_trig == trig) throw Failure{}; return bits(static_cast<float>(std::cos(value))); }
    std::uint64_t atan2_4202f7d0_binary64(double, double) override { throw Failure{}; }
    U atan2_4202f7d0_binary32(double, double) override { throw Failure{}; }
    U instruction_operand_word(U cell) override {
        operand_cells.push_back(cell); if (cell == fail_operand) throw Missing{};
        if (cell == 0x41400188 || cell == 0x413F3DDE) return entity_list;
        if (cell == 0x41B664BC) return engine;
        throw std::runtime_error("unexpected operative runtime operand");
    }
    U actor_index_virtual28_from_target(U receiver, U table, U target) override {
        check(receiver == actor + 8 && table == network_table && target == 0xABCDEF12, "actual processor dispatch capture");
        ++process_calls; if (on_process) on_process(*this, process_calls);
        if (fail_process == process_calls) throw Failure{};
        return 1;
    }
    U convar_integer_virtual34_from_target(U, U, U) override { throw Failure{}; }
    std::uint8_t engine_virtual174_al_from_target(U receiver, U table, U target) override {
        check(receiver == engine && table == engine_table && target == 0x33334444, "actual engine dispatch capture"); ++engine_calls; return 1;
    }
    U state_offset() override { return 0x104; }
    U metadata_offset() override { return 0x100; }
    U scale_offset() override { return scale_property_offset; }
    U read_word(U object, U offset) override {
        scale_prefixes.push_back({word(s - 4), word(s - 8), word(s - 0xC), word(s - 0x10), word(s - 0x14),
            word(scale_s + 0xB8), word(scale_s + 0xBC), word(scale_s + 0xC8), word(scale_s + 0xC4), word(scale_s + 0xC0)});
        check(scale_prefixes.back() == std::array<U, 10>{0x4148BD61, s + 0xF0, 3, candidate, s,
            s - 8, scale_s, 0xFFFFFFFF, 0x41401180, s + 0xD0},
            "closed Scale CALL/prologue/SEH data stores precede every actual property read");
        const U token = object + offset;
        scale_addresses.push_back(token); ++scale_reads;
        if (scale_missing_address && token == *scale_missing_address) throw Missing{};
        return word(token);
    }
    U exception_chain_head() override {
        ++heads;
        check(word(s + 0xC8) == s + 0xF0 && word(s + 0xCC) == s && word(s + 0xD8) == 0xFFFFFFFF &&
            word(s + 0xD4) == 0x414741D0, "meaningful first prologue stores precede actual FS head input");
        if (fail_head) throw Failure{};
        return initial_head;
    }
    U math_42030090_binary32(double) override { throw std::runtime_error("settings CRT is not part of first preparation"); }
    std::span<std::uint8_t> current_stack_bytes(U site, U token, U count) override {
        current_inputs.push_back({site, token, count});
        check(site == 0x413F89E0 && token == s - 0x24 && count == 8, "first current ABI input is consumed at actual MOVSD");
        check(word(selector_s + 0x10) == (word(0x42262700) ^ selector_s) && raw(selector_s + 0xC, 1)[0] == 0,
            "cookie/known lowoption store precedes missing or supplied current ABI bytes");
        if (!provide_current) return fc::CandidatePreparationRuntimeEffects::current_stack_bytes(site, token, count);
        return short_current ? std::span(current_abi).first(7) : std::span(current_abi);
    }
};

template<class F> void unsupported(F&& f) { bool caught = false; try { f(); } catch (const fc::UnsupportedCandidatePreparationPath&) { caught = true; } check(caught, "expected reached unsupported preparation boundary"); }
template<class F> void actual_failure(F&& f) { bool caught = false; try { f(); } catch (const Failure&) { caught = true; } check(caught, "expected reached actual-call failure"); }
template<class F> void missing(F&& f) { bool caught = false; try { f(); } catch (const Missing&) { caught = true; } check(caught, "expected consumed missing native binding"); }

U expected_offset(bool suppressed, U flags, U selector, U option) {
    constexpr std::array<U, 4> enabled{0xC0, 0x30C0, 0x18C0, 0x18C0};
    constexpr std::array<U, 4> disabled{0x78C0, 0xA8C0, 0x90C0, 0x90C0};
    if (option == 1 && (flags & 0x40) != 0) return suppressed ? 0x60C0 : 0xD8C0;
    if ((flags & 0x20) == 0 || selector > 3) return suppressed ? enabled[0] : disabled[0];
    if (selector == 3 && (flags & 0x80) != 0) return suppressed ? 0x48C0 : 0xC0C0;
    return suppressed ? enabled[selector] : disabled[selector];
}
std::array<U, 20> analytic_record(float translation, float scale, const std::array<float, 3>& reference = {10, 20, 30}) {
    std::array<U, 20> result{};
    const float reciprocal = 1 / scale;
    for (U axis = 0; axis < 3; ++axis) {
        const float shifted = reference[axis] + (translation * static_cast<float>(axis + 1) - reference[axis]) * reciprocal;
        result[axis * 4 + axis] = bits(reciprocal); result[axis * 4 + 3] = bits(shifted);
        result[12 + axis] = bits(shifted + static_cast<float>(axis + 1) * reciprocal);
        result[15 + axis] = bits(shifted + static_cast<float>(axis + 4) * reciprocal);
    }
    result[18] = bits(1);
    return result;
}
void exact_primitive(Fixture& f, U token, const std::array<U, 20>& expected) {
    for (U i = 0; i < expected.size(); ++i) check(f.word(token + i * 4) == expected[i], "independent analytic80-byte primitive golden");
}

void selector_tables_and_raw_option() {
    constexpr std::array<U, 7> selectors{0, 1, 2, 3, 4, 0xFFFFFFFF, 0x80000000};
    for (bool suppressed : {false, true}) for (U flags = 0; flags <= 0xE0; flags += 0x20)
        for (U option : {0u, 1u, 2u, 0x101u, 0xFFFFFFFFu}) for (U selector : selectors) {
            Fixture f; f.put(0x42508430, Fixture::suppression); f.integer_value = suppressed ? 1u : 0u;
            f.put(Fixture::entry + 0xB0, flags);
            const U result = f.select(selector, option);
            check(result == Fixture::entry + expected_offset(suppressed, flags, selector, option), "all native selector tables/options/flag branches");
            check(f.integer_calls == 2 && f.history_arguments == std::vector<std::array<U, 2>>{{0x7FC0B456, 0xD4E5F600}},
                "real History plus suppression preserves independent unknown argument high bytes");
            check(f.word(Fixture::selector_s + 0x10) == (Fixture::initial_cookie ^ Fixture::selector_s), "actual cookie initialization");
            check(f.operand_cells.empty() && f.process_calls == 0 && f.allocations.empty(), "fast History requires no unrelated runtime/state/allocator inputs");
        }
}

void real_primitive_banks_and_slot_gates() {
    constexpr std::array<U, 10> offsets{0xC0, 0x18C0, 0x30C0, 0x48C0, 0x60C0,
        0x78C0, 0x90C0, 0xA8C0, 0xC0C0, 0xD8C0};
    for (U flags = 0; flags <= 0xE0; flags += 0x20) for (float scale : {1.0f, 2.0f}) {
        Fixture f; f.put(Fixture::entry + 0xB0, flags); f.put(Fixture::actor + 0x380, bits(scale));
        f.byte(Fixture::candidate + 0x1D, 0x91); f.byte(Fixture::candidate + 0x1E, 0x92); f.byte(Fixture::candidate + 0xC0, 0x93);
        f.run();
        std::vector<U> slots{0};
        if ((flags & 0x20) != 0) { slots.push_back(1); slots.push_back(2); }
        if ((flags & 0x80) != 0) slots.push_back(3);
        if ((flags & 0x40) != 0) slots.push_back(4);
        check(f.banks.size() == slots.size() && f.allocations.size() == slots.size() && f.fills.size() == slots.size(), "exact20/80/40 slot gates reach real growth and bank source");
        for (U n = 0; n < slots.size(); ++n) {
            const U slot = slots[n]; const U offset = expected_offset(false, flags, slot == 4 ? 0 : slot, slot == 4 ? 1 : 0);
            const auto found = std::find(offsets.begin(), offsets.end(), offset);
            const float translation = static_cast<float>(std::distance(offsets.begin(), found) * 100);
            const U descriptor = Fixture::candidate + 0xF8 + slot * 12;
            check(f.banks[n] == std::array<U, 5>{descriptor, Fixture::entry + offset, Fixture::s + 0xB0, bits(scale), 0x424B34F0 + 3u * 72u}, "actual five-argument/source caller join");
            const U output = f.word(descriptor);
            check(f.word(descriptor + 4) == output + 80 && f.word(descriptor + 8) == output + 80, "actual real growth descriptor publication");
            exact_primitive(f, output, analytic_record(translation, scale));
        }
        for (U slot = 0; slot < 5; ++slot) if (std::find(slots.begin(), slots.end(), slot) == slots.end())
            check(f.word(Fixture::candidate + 0xF8 + slot * 12) == 0, "skipped slot leaves its incoming descriptor untouched");
        check(f.history_arguments.front() == std::array<U, 2>{0x7FC0A123, 0xA1B2C300}, "first direct History full pair and low option overwrite");
        check(f.raw(Fixture::candidate + 0x1D, 1)[0] == 0x91 && f.raw(Fixture::candidate + 0x1E, 1)[0] == 0x92 &&
            f.raw(Fixture::candidate + 0xC0, 1)[0] == 0x93, "primitive preparation does not invent candidate status producers");
        check(f.bindings.back().token == Fixture::s + 0xD0 && f.word(Fixture::s + 0xD0) == Fixture::initial_head,
            "live saved FS head read follows all real bank calls");
    }
}

void metadata_and_live_candidate() {
    Fixture f; f.put(0x424F4AE8, 0); f.put(Fixture::actor + 0x380, bits(2));
    f.on_format = [](Fixture& x) { x.put(Fixture::s + 0x28, Fixture::alternate); x.put(Fixture::candidate + 0x4C, 99); };
    f.run();
    check(f.formats == 1 && f.word(Fixture::s + 0x84) == 0x424B34F0 + 3u * 72u,
        "initial index stays captured across formatter mutation");
    check(f.banks[0][0] == Fixture::alternate + 0xF8 && f.banks[0][1] == Fixture::alternate_entry + 0x78C0 &&
        f.word(Fixture::candidate + 0xF8) == 0, "postformatter candidate is freshly captured for entry and destination");
    exact_primitive(f, f.word(Fixture::alternate + 0xF8), analytic_record(1500, 2));

    Fixture captured; captured.put(0x42508430, Fixture::suppression);
    captured.on_integer = [](Fixture& x, U ordinal) { if (ordinal == 1) x.put(Fixture::s + 0x28, Fixture::alternate); };
    captured.run();
    check(captured.banks[0][0] == Fixture::candidate + 0xF8 && captured.banks[0][1] == Fixture::alternate_entry + 0x78C0 &&
        captured.word(Fixture::alternate + 0xF8) == 0, "first History holds destination candidate while loop entry stays fresh");
}

void failure_prefixes() {
    Fixture head; head.fail_head = true; actual_failure([&] { head.run(); });
    check(head.word(Fixture::s + 0xD0) == 0xA5A5A5A5 && head.word(Fixture::s + 0x28) == 0xA5A5A5A5 && head.scale_reads == 0,
        "actual head failure precedes candidate binding/scale but retains earlier prologue writes");
    Fixture index; index.put(Fixture::candidate + 0x4C, 65); unsupported([&] { index.run(); });
    check(index.heads == 1 && index.scale_reads == 0 && index.word(Fixture::s + 0x28) == Fixture::candidate, "index boundary retains candidate publication but skips scale");
    Fixture epoch; epoch.put(0x424B03A8, 1); unsupported([&] { epoch.run(); });
    check(epoch.word(Fixture::s + 0x88) == bits(1) && epoch.word(Fixture::s + 0xB8) == bits(30) && epoch.formats == 0 && epoch.frames.empty(), "first cold epoch keeps scale/reference capture only");
    Fixture second; second.put(0x424F46DC, 1); unsupported([&] { second.run(); });
    check(second.epochs == 2 && second.frames.empty() && second.word(Fixture::s + 0x84) == 0xA5A5A5A5, "second cold epoch precedes source-table spill and child inputs");
    Fixture formatter; formatter.put(0x424F4AE8, 0); formatter.on_format = [](Fixture&) { throw Failure{}; };
    actual_failure([&] { formatter.run(); });
    check(formatter.formats == 1 && formatter.frames.empty() && formatter.word(Fixture::s + 0xD8) == 0xFFFFFFFF,
        "reached formatter failure preserves buffers/pushes before source-table or child work");
    Fixture child; child.fail_frame_site = 0x4148C130; missing([&] { child.run(); });
    check(child.word(Fixture::s - 8) == 0x7FC0A123 && child.word(Fixture::s - 4) == 0xA1B2C300 && child.banks.empty(),
        "missing actual History frame follows full native argument copy and stops later policy");
    Fixture cookie; cookie.put(0x42508430, Fixture::suppression);
    cookie.on_integer = [](Fixture& x, U ordinal) { if (ordinal == 2) x.put(Fixture::selector_s + 0x10, 0); };
    unsupported([&] { (void)cookie.select(0, 0); });
    check(cookie.integer_calls == 2 && cookie.banks.empty(), "actual suppression mutation reaches explicit cookie-failure boundary");
    Fixture global_cookie; global_cookie.put(0x42508430, Fixture::suppression);
    global_cookie.on_integer = [](Fixture& x, U ordinal) { if (ordinal == 2) x.missing_token = 0x42262700; };
    missing([&] { (void)global_cookie.select(0, 0); });
    check(global_cookie.integer_calls == 2 && global_cookie.bindings.back().token == 0x42262700,
        "fresh final cookie global binding is demanded at comparison");
    Fixture allocation; allocation.fail_allocate = true; actual_failure([&] { allocation.run(); });
    check(allocation.banks.size() == 1 && allocation.allocations.size() == 1 && allocation.fills.empty() &&
        allocation.word(Fixture::candidate + 0xF8) == 0, "real nested growth allocation failure preserves preceding caller work");
    Fixture final_head; final_head.missing_token = Fixture::s + 0xD0;
    missing([&] { final_head.run(); }); check(final_head.heads == 1 && final_head.scale_reads == 0, "missing prologue head destination stops at first consumed store");
}
void fully_composed_history_state_and_processing() {
    Fixture f; f.full_history_inputs(); f.run();
    check(f.engine_calls == 1 && f.process_calls == 5 && f.trig == 30,
        ("real780-row state plus all5 real667-row processors and closed math run: engine=" + std::to_string(f.engine_calls) +
            " process=" + std::to_string(f.process_calls) + " trig=" + std::to_string(f.trig)).c_str());
    check(f.queries == 1 && f.conversions == 1 && f.lookups == 7,
        "lowoption0 reaches real time getter and actual entity calls across6 real entry tests");
    check(f.word(Fixture::entry + 0xB4) == 0 && f.banks.size() == 5,
        "real preparation final state feeds all five actual primitive banks");
    std::array<U, 20> expected{};
    expected[0] = expected[5] = expected[10] = bits(1); expected[11] = bits(-4);
    expected[12] = bits(1); expected[13] = bits(2); expected[14] = bits(-1);
    expected[15] = bits(4); expected[16] = bits(5); expected[17] = bits(2); expected[18] = bits(1);
    for (U slot = 0; slot < 5; ++slot) {
        check(f.word(Fixture::entry + std::array<U, 5>{0x78C0, 0xA8C0, 0x90C0, 0xC0C0, 0xD8C0}[slot] + 0x2C) == bits(-4),
            "real processor analytic vertical correction10 to-4");
        exact_primitive(f, f.word(Fixture::candidate + 0xF8 + slot * 12), expected);
    }
    check(std::count(f.operand_cells.begin(), f.operand_cells.end(), 0x41400188u) == 6 &&
        std::count(f.operand_cells.begin(), f.operand_cells.end(), 0x413F3DDEu) == 1 &&
        std::count(f.operand_cells.begin(), f.operand_cells.end(), 0x41B664BCu) == 1,
        "same operative provider reaches actual entry-test/History/state input operands without raw fallback");
}
void live_saved_registers_and_current_stack() {
    Fixture repeated; repeated.put(Fixture::entry + 0xB0, 0xE0); repeated.run();
    check(repeated.current_inputs.size() == 1 && repeated.history_arguments.size() == 6,
        "first current ABI input is required once, never as a later stale-seed replacement");
    check(repeated.history_arguments[1] == std::array<U, 2>{0x7FC0C789, 0xAABBCC00},
        "first selector uses actual seven unknown ABI bytes while source owns lowoption0");
    for (std::size_t i = 2; i < repeated.history_arguments.size(); ++i)
        check(repeated.history_arguments[i] == std::array<U, 2>{Fixture::s, 0},
            "actual preceding bank PUSHESI/PUSHEDI become next selector's live pair");

    Fixture history_di; history_di.put(0x42508430, Fixture::suppression);
    history_di.on_integer = [](Fixture& f, U ordinal) { if (ordinal == 1) f.put(Fixture::s - 0x18, Fixture::alternate); };
    history_di.run();
    check(history_di.banks[0][0] == Fixture::alternate + 0xF8 && history_di.word(Fixture::candidate + 0xF8) == 0,
        "direct History POPEDI restores the mutated candidate before destination calculation");

    Fixture selector_si; selector_si.put(0x42508430, Fixture::suppression);
    selector_si.on_integer = [](Fixture& f, U ordinal) { if (ordinal == 2) f.put(Fixture::selector_s - 0x14, Fixture::alternate_entry); };
    selector_si.run();
    check(selector_si.banks[0][1] == Fixture::alternate_entry + 0x78C0,
        "selector History POPESI supplies the entry used after actual suppression");

    constexpr U redirected = Fixture::s + 0x400;
    Fixture frame_si; frame_si.put(0x42508430, Fixture::suppression);
    frame_si.put(redirected + 0x28, Fixture::alternate); frame_si.put(redirected + 0x84, 0x424B34F0 + 3u * 72u);
    frame_si.put(redirected + 0x88, bits(2)); frame_si.put(redirected + 0xD0, 0xABCD1234);
    frame_si.put(redirected + 0xB0, bits(100)); frame_si.put(redirected + 0xB4, bits(200)); frame_si.put(redirected + 0xB8, bits(300));
    frame_si.on_integer = [](Fixture& f, U ordinal) { if (ordinal == 3) f.put(Fixture::s - 0x18, redirected); };
    frame_si.run();
    check(frame_si.banks[0][2] == redirected + 0xB0 && frame_si.banks[0][3] == bits(2) &&
        frame_si.bindings.back().token == redirected + 0xD0,
        "selector POPESI redirects frame reads without changing the physical outgoing stack");
    exact_primitive(frame_si, frame_si.word(Fixture::candidate + 0xF8), analytic_record(500, 2, {100, 200, 300}));

    Fixture bank_di; bank_di.put(Fixture::entry + 0xB0, 0xE0);
    bank_di.on_allocate = [](Fixture& f) { if (f.allocations.size() == 1) f.put(Fixture::s - 0x20, 4); };
    bank_di.run();
    check(bank_di.banks.size() == 1 && bank_di.word(Fixture::candidate + 0x104) == 0,
        "bank POPEDI then raw INC reaches5 and ends without invented remaining slots");
    Fixture bank_bx; bank_bx.put(Fixture::entry + 0xB0, 0x20);
    bank_bx.on_allocate = [](Fixture& f) { if (f.allocations.size() == 1) f.put(Fixture::s - 0x1C, Fixture::alternate + 0xF8); };
    bank_bx.run();
    check(bank_bx.banks.size() == 3 && bank_bx.banks[1][0] == Fixture::alternate + 0x104 &&
        bank_bx.banks[2][0] == Fixture::alternate + 0x110 && bank_bx.word(Fixture::candidate + 0x104) == 0,
        "bank POPBX controls later destination increments from live saved storage");

    Fixture absent; absent.provide_current = false; unsupported([&] { absent.run(); });
    check(absent.current_inputs.size() == 1 && absent.history_arguments.size() == 1 && absent.allocations.empty() &&
        absent.word(Fixture::selector_s + 0x10) == (Fixture::initial_cookie ^ Fixture::selector_s) &&
        absent.raw(Fixture::selector_s + 0xC, 1)[0] == 0,
        "missing current ABI input fails after cookie/lowbyte but before selector pair copy or History");
    Fixture short_input; short_input.short_current = true; unsupported([&] { short_input.run(); });
    check(short_input.current_inputs.size() == 1 && short_input.history_arguments.size() == 1 && short_input.banks.empty(),
        "short current ABI input cannot fall back to stale physical bytes");
    for (U callee : {0x413F3AC0u, 0x413F89C0u, 0x41343D00u}) {
        Fixture wrong; wrong.wrong_frame_callee = callee; unsupported([&] { wrong.run(); });
        check(wrong.allocations.empty(), "mismatched native argument frame cannot reach real bank allocation");
    }
    Fixture history_return; history_return.put(0x42508430, Fixture::suppression);
    history_return.on_integer = [](Fixture& f, U ordinal) { if (ordinal == 1) f.put(Fixture::s - 0xC, 0); };
    unsupported([&] { history_return.run(); });
    check(history_return.current_inputs.empty() && history_return.banks.empty(),
        "changed History return token leaves supported continuation before any selector");
    Fixture bank_return;
    bank_return.on_allocate = [](Fixture& f) { f.put(Fixture::s - 0x14, 0); };
    unsupported([&] { bank_return.run(); });
    check(bank_return.banks.size() == 1 && bank_return.word(Fixture::candidate + 0xF8) != 0,
        "changed bank return token preserves completed primitive output before unsupported continuation");

    Fixture wrapped_di;
    wrapped_di.on_allocate = [](Fixture& f) { if (f.allocations.size() == 1) f.put(Fixture::s - 0x20, 0xFFFFFFFF); };
    wrapped_di.run();
    check(wrapped_di.banks.size() == 2 && wrapped_di.banks[0][0] == Fixture::candidate + 0xF8 &&
        wrapped_di.banks[1][0] == Fixture::candidate + 0x104 &&
        wrapped_di.history_arguments[2] == std::array<U, 2>{Fixture::s, 0xFFFFFF00},
        "restored rawDI INC wraps to0 and the actual high option bytes survive the next lowbyte store");
    for (U restored_option : {1u, 0x101u}) {
        Fixture restored; restored.put(Fixture::entry + 0xB0, 0xE0); restored.put(0x42508430, Fixture::suppression);
        restored.on_integer = [restored_option](Fixture& f, U ordinal) {
            if (ordinal == 1) { f.put(Fixture::selector_s - 0xC, restored_option); f.put(Fixture::selector_s - 0x10, 3); }
        };
        check(restored.select(0, 0) == Fixture::entry + (restored_option == 1 ? 0xD8C0u : 0xC0C0u),
            "History POPBX/POPDI feed exact DWORD option and selector branches");
    }
}
void reached_nested_failure_prefixes() {
    for (bool copy : {false, true}) {
        Fixture f; f.fail_fill = !copy; f.fail_copy = copy;
        actual_failure([&] { f.run(); });
        check(f.allocations.size() == 1 && f.fills.size() == 1 && f.copies.size() == (copy ? 1u : 0u) &&
            f.word(Fixture::candidate + 0xF8) == 0 && f.frees.empty(),
            "actual nested fill/copy throw retains allocation and stops before descriptor publication/cleanup");
        const auto allocated = f.saved(0x02000000, 80);
        check(std::all_of(allocated.begin(), allocated.end(), [copy](auto byte) { return byte == (copy ? 0 : 0xD7); }),
            "actual nested failure retains completed zero fill only when reached");
    }
    Fixture third_row; third_row.missing_token = Fixture::entry + 0x78C0 + 0x20;
    missing([&] { third_row.run(); });
    const U output = third_row.word(Fixture::candidate + 0xF8);
    check(output != 0 && third_row.word(Fixture::candidate + 0xFC) == output + 80 && third_row.banks.size() == 1,
        "matrix input failure retains completed real growth descriptor and one call");
    for (U i = 0; i < 8; ++i)
        check(third_row.word(output + i * 4) == third_row.word(Fixture::entry + 0x78C0 + i * 4),
            "first two native matrix rows survive third-row input failure");
    check(third_row.word(output + 0x20) == 0 && third_row.word(output + 0x48) == 0,
        "later matrix/radius fields retain earlier zero fill rather than fabricated finished primitive");
    Fixture head;
    head.on_allocate = [](Fixture& f) { f.missing_token = Fixture::s + 0xD0; };
    missing([&] { head.run(); });
    check(head.word(Fixture::candidate + 0xF8) != 0 && head.bindings.back().token == Fixture::s + 0xD0,
        "missing final saved-head binding retains completed real primitive and restored registers");
    Fixture saved;
    saved.on_allocate = [](Fixture& f) { f.missing_token = Fixture::s - 0x24; };
    missing([&] { saved.run(); });
    check(saved.word(Fixture::candidate + 0xF8) != 0 && saved.bindings.back().token == Fixture::s - 0x24 &&
        saved.banks.size() == 1, "missing first bank POP binding fails after complete output before later controller work");
}
void cookie_call_and_suppression_target_aliases() {
    Fixture cookie;
    cookie.blocks.erase(std::remove_if(cookie.blocks.begin(), cookie.blocks.end(), [](const auto& b) {
        return b.token == 0x42262700;
    }), cookie.blocks.end());
    cookie.add(0x42262400, 0x500, 0xA5);
    constexpr U q = 0x42262704; // The raw cookie global is this selector's CALL return cell.
    cookie.put(0x42262700, 0x413F8A4D);
    cookie.put(q + 8, 0x7FC01122); cookie.put(q + 0xC, 0xAABBCC55);
    check(cookie.select(0, 0, q) == Fixture::entry + 0x78C0 && cookie.word(0x42262700) == 0x413F8A4D,
        "known cookie CALL publishes its return cell before the helper's fresh global comparison");

    Fixture captured;
    captured.put(0x42508430, Fixture::suppression);
    captured.put(Fixture::suppression, Fixture::selector_s - 0x3C);
    captured.put(Fixture::selector_s - 8, 0xAABB1234);
    captured.put(Fixture::selector_s - 4, 0x413F89F8);
    check(!fc::candidate_history_suppressed_with_stack_ordinary(Fixture::selector_s - 4, captured, captured) &&
        captured.word(Fixture::selector_s - 8) == 0x41B8AD9F,
        "real suppression captures target before CALL overwrites its aliased input cell");

    Fixture changed; changed.put(0x42508430, Fixture::suppression);
    changed.put(Fixture::selector_s - 4, 0x413F89F8);
    changed.on_integer = [](Fixture& f, U) { f.put(Fixture::selector_s - 8, 0); };
    bool caught = false;
    try { (void)fc::candidate_history_suppressed_with_stack_ordinary(Fixture::selector_s - 4, changed, changed); }
    catch (const fc::UnsupportedCandidateHistoryPath&) { caught = true; }
    check(caught && changed.integer_calls == 1 && changed.word(Fixture::selector_s - 8) == 0,
        "changed actual suppression virtual return is an unsupported continuation rather than a false result");
}
void final_direct_call_words() {
    Fixture alias; alias.scale_property_offset = Fixture::s - 4u - Fixture::actor;
    alias.fail_frame_site = 0x4148C130; missing([&] { alias.run(); });
    check(alias.word(Fixture::s + 0x8C) == 0x4148BD61 && alias.word(Fixture::s + 0x88) == 0x4148BD61,
        "real scale property alias reads source-owned CALL word before FSTP32 publication");
    Fixture changed; changed.put(0x424F4AE8, 0);
    changed.on_format = [](Fixture& f) { f.put(Fixture::s - 0x14, 0); };
    unsupported([&] { changed.run(); });
    check(changed.formats == 1 && changed.epochs == 1 && changed.frames.empty() &&
        changed.word(Fixture::s + 0x84) == 0xA5A5A5A5 && changed.word(Fixture::s - 0x14) == 0,
        "changed formatter return preserves actual mutation and stops before second epoch/source-table work");
}
void closed_scale_frame_and_raw_spill() {
    Fixture saved_si;
    saved_si.scale_property_offset = Fixture::s - 0x14u - Fixture::actor;
    saved_si.put(Fixture::s - 0x14u, 0x7FA12345);
    saved_si.fail_frame_site = 0x4148C130;
    missing([&] { saved_si.run(); });
    check(saved_si.scale_addresses.back() == Fixture::s - 0x14u &&
        saved_si.word(Fixture::s + 0x8C) == Fixture::s && saved_si.word(Fixture::s + 0x88) == Fixture::s,
        "Scale property alias reads its actual source-owned saved ESI rather than the old incoming seed");
    check(saved_si.heads == 1 && saved_si.word(Fixture::scale_s + 0xC0) == Fixture::s + 0xD0 &&
        saved_si.word(Fixture::s + 0xD0) == Fixture::initial_head,
        "closed Scale saves the first frame's logical installed head without a fabricated extra head acquisition");

    constexpr std::array<std::array<U, 2>, 8> goldens{{
        {0x7FA12345, 0x7FE12345}, {0xFFA12345, 0xFFE12345},
        {0x7FC54321, 0x7FC54321}, {0, 0}, {0x80000000, 0x80000000},
        {0x7F800000, 0x7F800000}, {0xFF800000, 0xFF800000}, {0x40000000, 0x40000000}}};
    for (const auto& golden : goldens) {
        Fixture f; f.put(Fixture::actor + 0x380, golden[0]); f.put(Fixture::s - 4, 0xDEADBEEF);
        f.fail_frame_site = 0x4148C130; missing([&] { f.run(); });
        check(f.word(Fixture::scale_s + 0x8C) == golden[0] &&
            f.word(Fixture::s + 0x8C) == golden[1] && f.word(Fixture::s + 0x88) == golden[1],
            "raw MOVSS spill and narrowed outer FSTP32 retain their independent IEEE byte goldens");
        check(f.scale_reads == 2 && f.scale_prefixes.size() == 2 && f.heads == 1 && f.banks.empty(),
            "real raw Scale policy uses actual properties with a source-owned prefix and no whole-getter callback");
        std::vector<std::size_t> scratch, head;
        for (std::size_t i = 0; i < f.bindings.size(); ++i) {
            const auto& access = f.bindings[i];
            if (access.token == Fixture::scale_s + 0x8C) scratch.push_back(i);
            if (access.token == Fixture::scale_s + 0xC0) head.push_back(i);
        }
        check(scratch.size() == 2 && head.size() == 2 && head[1] + 1 == scratch[0] && scratch[0] + 1 == scratch[1],
            "native saved-head read precedes raw scratch store and fresh FLD scratch load");
        constexpr std::array<U, 6> after_load{Fixture::s - 0x14, Fixture::s - 0x10,
            Fixture::s - 0xC, Fixture::s - 8, Fixture::s - 4, Fixture::s + 0x8C};
        for (std::size_t i = 0; i < after_load.size(); ++i)
            check(f.bindings[scratch[1] + 1 + i].token == after_load[i] &&
                f.bindings[scratch[1] + 1 + i].count == 4,
                "actual Scale POPSI/DI/BX/BP and RET reads precede the caller's outer FSTP32 write");
    }
}
void closed_scale_binding_failures() {
    struct FailureSite { U token, visit; bool properties, raw_spill; };
    constexpr std::array<FailureSite, 18> sites{{
        {Fixture::s - 4, 1, false, false}, {Fixture::s - 8, 1, false, false},
        {Fixture::s - 0xC, 1, false, false}, {Fixture::s - 0x10, 1, false, false},
        {Fixture::s - 0x14, 1, false, false}, {Fixture::scale_s + 0xB8, 1, false, false},
        {Fixture::scale_s + 0xBC, 1, false, false}, {Fixture::scale_s + 0xC8, 1, false, false},
        {Fixture::scale_s + 0xC4, 1, false, false}, {Fixture::scale_s + 0xC0, 1, false, false},
        {Fixture::scale_s + 0xC0, 2, true, false}, {Fixture::scale_s + 0x8C, 1, true, false},
        {Fixture::scale_s + 0x8C, 2, true, true}, {Fixture::s - 0x14, 2, true, true},
        {Fixture::s - 0x10, 2, true, true}, {Fixture::s - 0xC, 2, true, true},
        {Fixture::s - 8, 2, true, true}, {Fixture::s - 4, 2, true, true}}};
    for (const auto& site : sites) for (bool short_extent : {false, true}) {
        Fixture f; f.fail_binding_token = site.token; f.fail_binding_visit = site.visit;
        f.fail_binding_short = short_extent;
        if (short_extent) unsupported([&] { f.run(); });
        else missing([&] { f.run(); });
        check(f.bindings.back().token == site.token && f.bindings.back().count == 4 &&
            f.matching_binding_visits == site.visit,
            "missing/short Scale binding fails at its exact native store/load/POP/RET consumption");
        check(f.scale_reads == (site.properties ? 2u : 0u) && f.frames.empty() && f.allocations.empty() &&
            f.word(Fixture::s + 0x8C) == 0xA5A5A5A5 && f.word(Fixture::s + 0x88) == 0xA5A5A5A5,
            "incomplete Scale prefix or return cannot publish an outer FSTP32 or reach History/primitive work");
        check(f.word(Fixture::scale_s + 0x8C) == (site.raw_spill ? bits(1) : 0xA5A5A5A5),
            "a completed raw Scale spill survives later missing input while an unreached spill retains its seed");
    }
    for (U address : {Fixture::actor + 0x104, Fixture::actor + 0x380}) {
        Fixture f; f.scale_missing_address = address; missing([&] { f.run(); });
        check(f.scale_addresses.back() == address && !f.scale_prefixes.empty() &&
            f.word(Fixture::s - 0x14) == Fixture::s && f.word(Fixture::scale_s + 0xC0) == Fixture::s + 0xD0,
            "missing actual Scale property retains the completed source-owned prologue and logical head");
        check(f.word(Fixture::scale_s + 0x8C) == 0xA5A5A5A5 &&
            f.word(Fixture::s + 0x8C) == 0xA5A5A5A5 && f.frames.empty(),
            "property input failure precedes raw FLD scratch and caller result publication");
    }
}
} // namespace

int main() {
    static_assert(sizeof(void*) == 4, "authored validation must target x86");
    try {
        check((_mm_getcsr() & 0xFFC0u) == 0x1F80u, "strict masked nearest/even gradual-underflow SSE domain");
        selector_tables_and_raw_option(); real_primitive_banks_and_slot_gates(); metadata_and_live_candidate(); failure_prefixes();
        fully_composed_history_state_and_processing();
        live_saved_registers_and_current_stack();
        reached_nested_failure_prefixes();
        cookie_call_and_suppression_target_aliases();
        final_direct_call_words();
        closed_scale_frame_and_raw_spill();
        closed_scale_binding_failures();
        std::cout << "candidate preparation: " << checks << " checks passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "candidate preparation after " << checks << ": " << e.what() << '\n';
        return 1;
    }
}
