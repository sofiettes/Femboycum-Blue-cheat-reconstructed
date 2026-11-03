#include "fc/candidate_preparation.hpp"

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
std::size_t checks{};
void check(bool value, const char* message) { ++checks; if (!value) throw std::runtime_error(message); }
U bits(float value) { return std::bit_cast<U>(value); }
struct ActualFailure final : std::runtime_error { ActualFailure() : std::runtime_error("reached authored runtime failure") {} };
struct Missing final : std::runtime_error { Missing() : std::runtime_error("missing consumed authored storage") {} };
struct Region { U base; std::vector<std::uint8_t> bytes; };
struct Access { U token, count; bool operator==(const Access&) const = default; };

struct Fixture final : fc::CandidateStorageEffects, fc::CandidateEntryCollectionEffects,
    fc::CandidatePreparationRuntimeEffects {
    static constexpr U bp = 0x00100000, sp = bp - 0x48;
    static constexpr U config = 0x00500000, first_object = 0x00800000, second_object = 0x00801000;
    static constexpr U type_object = 0x00900000, timing = 0x00A00000, ordinary_candidate = 0x00300000;
    static constexpr U head = 0xD00DFEED;
    U candidate, profile = 1, tail = 2;
    std::vector<Region> regions;
    std::vector<Access> accesses;
    std::vector<U> epochs{0, 0}, epoch_indices;
    std::vector<double> arguments;
    std::vector<U> returns;
    std::vector<U> observed_math_returns;
    std::vector<std::string> calls;
    std::function<void(Fixture&, std::size_t)> math_hook;
    std::optional<U> missing_token, short_token;
    bool throw_head = false;
    U throw_math = 0;

    explicit Fixture(U token = ordinary_candidate) : candidate(token) {
        add(bp - 0x400, 0x600, 0xA5);
        add(config, 0x18000, 0xD3);
        add(first_object, 0x1000, 0xB6); add(second_object, 0x1000, 0xB7);
        add(type_object, 0x1000, 0xC1); add(timing, 0x1000, 0xC2);
        if (!has(candidate, 0x170)) add(candidate, 0x170, 0xA5);
        for (U token_word : {0x424F639Cu, 0x425051E0u, 0x424B03B4u, 0x42518540u,
            0x424B0028u, 0x42505204u, 0x425008CCu, 0x425057F8u}) add(token_word, 4);
        add(0x42500974u, 1); add(0x42501CB4u, 1);
        put(0x424F639Cu, config); put(config + 0x5D64, first_object);
        put(config + 0x1012C, second_object);
        put(first_object + 0x2CC, profile); put(second_object + 0x2CC, tail);
        put(0x425051E0u, 0x20); put(0x424B03B4u, 0); put(0x42518540u, 7);
        put(0x424B0028u, type_object); half(type_object + 0x20, 10);
        put(0x42505204u, timing); put(timing + 0xDC, bits(1)); put(timing + 0xF0, 200);
        put(0x425008CCu, 111); put(0x425057F8u, 222);
        configure(20, 25, 0x11223344, 0x55667788, 0x12345678, 0);
        put(candidate + 0x50, 10);
    }
    void add(U token, U count, std::uint8_t seed = 0) { regions.push_back({token, std::vector<std::uint8_t>(count, seed)}); }
    bool has(U token, U count) const {
        return std::any_of(regions.begin(), regions.end(), [=](const auto& r) {
            const U offset = token - r.base;
            return offset <= r.bytes.size() && count <= r.bytes.size() - offset;
        });
    }
    std::span<std::uint8_t> raw(U token, U count) {
        for (auto& r : regions) {
            const U offset = token - r.base;
            if (offset <= r.bytes.size() && count <= r.bytes.size() - offset)
                return {r.bytes.data() + offset, count};
        }
        throw Missing{};
    }
    U word(U token) { const auto r = raw(token, 4); U value; std::memcpy(&value, r.data(), 4); return value; }
    void put(U token, U value) { const auto r = raw(token, 4); std::memcpy(r.data(), &value, 4); }
    void half(U token, U value) { const auto r = raw(token, 2); const auto v = static_cast<std::uint16_t>(value); std::memcpy(r.data(), &v, 2); }
    void byte(U token, std::uint8_t value) { raw(token, 1)[0] = value; }
    std::vector<std::uint8_t> saved(U token, U count) { const auto r = raw(token, count); return {r.begin(), r.end()}; }
    U row() const { return config + 0x5DD0 + profile * 0xA30; }
    U tail_row() const { return config + 0x10198 + tail * 0x5D8; }
    void configure(U preset, U probability, U value58, U value5c, U valuecc, U mode) {
        byte(row() + 0x7FC, 0); put(row() + 0x7F4, preset);
        byte(row() + 0x5CC, 0); put(row() + 0x5C4, probability);
        byte(row() + 0x18C, 0); put(row() + 0x184, value58);
        byte(row() + 0x294, 0); put(row() + 0x28C, value5c);
        byte(tail_row() + 0x594, 0); put(tail_row() + 0x58C, valuecc);
        byte(tail_row() + 0x48C, 0); put(tail_row() + 0x484, mode);
        byte(config + profile * 0xA30 + 0x64B4, 0);
        put(config + profile * 0xA30 + 0x64AC, 0xFFFFFFFFu);
    }
    void run() { fc::prepare_candidate_settings_ordinary(candidate, {sp, bp}, *this, *this, *this); }
    std::size_t position(U token, std::size_t occurrence = 0) const {
        for (std::size_t i = 0; i < accesses.size(); ++i) if (accesses[i].token == token) {
            if (occurrence == 0) return i;
            --occurrence;
        }
        return accesses.size();
    }
    bool consumed(U token) const { return position(token) != accesses.size(); }
    std::span<std::uint8_t> bind_bytes(U token, U count) override {
        accesses.push_back({token, count});
        if (missing_token && token == *missing_token) throw Missing{};
        auto r = raw(token, count);
        return short_token && token == *short_token && count != 0 ? r.first(count - 1u) : r;
    }
    U exception_chain_head() override {
        calls.emplace_back("head");
        check(word(bp - 0x1C) == sp && word(bp - 0x10) == 0xFFFFFFFFu && word(bp - 0x14) == 0x414B4910,
            "actual head acquisition must follow the three native prologue data stores");
        if (throw_head) throw ActualFailure{};
        return head;
    }
    U math_42030090_binary32(double argument) override {
        calls.emplace_back("math"); arguments.push_back(argument);
        std::uint64_t actual;
        const auto r = raw(sp - 8, 8); std::memcpy(&actual, r.data(), 8);
        check(actual == std::bit_cast<std::uint64_t>(argument), "actual eight-byte CRT argument store precedes call");
        const auto ordinal = arguments.size();
        observed_math_returns.push_back(word(sp - 0xC));
        check(observed_math_returns.back() == (ordinal == 1 ? 0x4149E2D4u : 0x4149E300u),
            "actual per-call CRT return word is present before backend invocation");
        if (math_hook) math_hook(*this, ordinal);
        if (throw_math == ordinal) throw ActualFailure{};
        if (ordinal <= returns.size()) return returns[ordinal - 1u];
        // Supplied finite actual-callee contract for fixtures, not the source
        // implementation of the dispatched CRT or its exception environment.
        check(std::isfinite(argument) && std::abs(argument) < 1000, "fixture CRT contract requires bounded finite input");
        return bits(static_cast<float>(std::ceil(argument)));
    }
    U thread_epoch(U index) override {
        calls.emplace_back("epoch"); epoch_indices.push_back(index);
        check(epoch_indices.size() <= epochs.size(), "unexpected eager epoch acquisition");
        return epochs[epoch_indices.size() - 1u];
    }
    U allocate_41da7b7c(U) override { throw std::runtime_error("unexpected allocation"); }
    void copy_4200c9a0(U, U, U) override { throw std::runtime_error("unexpected copy"); }
    void dispose_41da7be5(U, U) override { throw std::runtime_error("unexpected disposal"); }
    void dispose_aligned_41da7bf3(U, U, U) override { throw std::runtime_error("unexpected aligned disposal"); }
    fc::CandidateCollectionCallFrame frame_for_call(U, U, U) override { throw std::runtime_error("unexpected child frame"); }
    U peb_object() override { throw std::runtime_error("unexpected PEB input"); }
    U actor_index_virtual28(U) override { throw std::runtime_error("unexpected index call"); }
    U integer_virtual34(U) override { throw std::runtime_error("unexpected integer call"); }
    U float_virtual30_return_bits(U) override { throw std::runtime_error("unexpected float call"); }
    U context_41343b20(U) override { throw std::runtime_error("unexpected context call"); }
    U history_index_413341e0(U, U) override { throw std::runtime_error("unexpected history index"); }
    U history_4135f0e0(U, U) override { throw std::runtime_error("unexpected history call"); }
    U fallback_414f2d80_eax() override { throw std::runtime_error("unexpected fallback call"); }
    void format_41bc0660(U, U, U, U) override { throw std::runtime_error("unexpected format call"); }
    void fill_4200cf20(U, std::uint8_t, U) override { throw std::runtime_error("unexpected fill call"); }
};

template<class F> void unsupported(F&& f) {
    bool caught = false; try { f(); } catch (const fc::UnsupportedCandidatePreparationPath&) { caught = true; }
    check(caught, "expected explicit reached unsupported settings boundary");
}
template<class F> void actual_failure(F&& f) {
    bool caught = false; try { f(); } catch (const ActualFailure&) { caught = true; }
    check(caught, "expected reached actual runtime failure");
}
template<class F> void missing(F&& f) {
    bool caught = false; try { f(); } catch (const Missing&) { caught = true; }
    check(caught, "expected consumed missing storage");
}
void expected_record(Fixture& f, const std::vector<std::uint8_t>& incoming,
    U damage, U probability, U count64, U count68, U valuecc, bool flag) {
    auto expected = incoming;
    const auto write = [&](U offset, U value) { std::memcpy(expected.data() + offset, &value, 4); };
    write(0x54, damage); write(0x58, 0x11223344); write(0x5C, 0x55667788);
    write(0x60, probability); write(0x64, count64); write(0x68, count68); write(0xCC, valuecc);
    expected[0xCB] = static_cast<std::uint8_t>(flag);
    check(f.saved(f.candidate, 0x170) == expected, "independent whole candidate record golden and untouched bytes");
}

void preset_and_probability_goldens() {
    struct Damage { U type, preset, health, expected; };
    constexpr Damage damage_cases[] = {
        {31, 0, 0x80000000, 6}, {31, 0, 0xFFFFFFFF, 6}, {31, 0, 1, 6}, {31, 0, 2, 7},
        {31, 0, 99, 104}, {31, 0, 100, 105}, {31, 0, 0x7FFFFFFF, 105},
        {10, 100, 0x80000000, 5}, {10, 100, 5, 5}, {10, 100, 6, 6},
        {10, 100, 99, 99}, {10, 100, 100, 100}, {10, 100, 0x7FFFFFFF, 100},
        {10, 101, 10, 11}, {10, 101, 0x7FFFFFFF, 0x80000000}, {10, 101, 0x80000000, 0x80000001},
        {10, 160, 10, 70}, {10, 160, 0xFFFFFFFF, 59},
        {10, 1, 0x7FFFFFFF, 0x80000004}, {10, 1, 0, 1},
        {10, 99, 95, 99}, {10, 99, 5, 10}, {10, 99, 0xFFFFFFFF, 4}
    };
    struct Probability { U raw, clipped, count64, count68; };
    constexpr Probability probability_cases[] = {
        {0xFFFFFFFF, 0, 0, 0}, {0, 0, 0, 0}, {1, 1, 2, 1}, {25, 25, 32, 8},
        {50, 50, 64, 16}, {99, 99, 127, 32}, {100, 100, 128, 32},
        {101, 100, 128, 32}, {0x7FFFFFFF, 100, 128, 32}, {0x80000000, 0, 0, 0}
    };
    for (const auto& d : damage_cases) for (const auto& p : probability_cases) {
        Fixture f;
        f.configure(d.preset, p.raw, 0x11223344, 0x55667788, 0x12345678, 0);
        f.put(f.candidate + 0x50, d.health); f.half(Fixture::type_object + 0x20, d.type);
        const auto before = f.saved(f.candidate, 0x170);
        f.run();
        expected_record(f, before, d.expected, p.clipped, p.count64, p.count68, 0x12345678, d.type == 31);
        check(f.arguments.size() == (p.raw >= 1 && p.raw <= 99 ? 2u : 0u), "signed/unsigned probability gate calls CRT only in native range");
        check(f.epoch_indices == std::vector<U>{7}, "preset branches must not acquire the auto epoch");
        check(f.word(Fixture::bp - 0x18) == Fixture::head &&
            f.accesses.back() == Access{Fixture::bp - 0x18, 4}, "saved exception head remains live and is read on normal exit");
        if (d.type == 31)
            check(!f.consumed(f.row() + 0x7FC) && !f.consumed(f.tail_row() + 0x48C), "special type lazily skips both configuration branches");
    }
}

void profile_indices_and_choices() {
    for (U first = 0; first < 16; ++first) for (U second = 0; second < 16; ++second) {
        Fixture f; f.profile = first; f.tail = second;
        f.put(Fixture::first_object + 0x2CC, first); f.put(Fixture::second_object + 0x2CC, second);
        const U marker = 0xABC00000u + first * 16u + second;
        f.configure(30 + first, 0, 0x11223344, 0x55667788, marker, 0);
        const auto before = f.saved(f.candidate, 0x170);
        f.run();
        expected_record(f, before, 15, 0, 0, 0, marker, (marker & 63u) == 63u);
        check(f.arguments.empty() && f.epoch_indices.size() == 1, "all16 valid row indices retain lazy zero probability path");
    }
    Fixture choices;
    for (const auto [selector, values, value] : std::array<std::array<U, 3>, 6>{{
        {choices.row() + 0x7FC, choices.row() + 0x7F4, 80},
        {choices.row() + 0x5CC, choices.row() + 0x5C4, 0},
        {choices.row() + 0x18C, choices.row() + 0x184, 0x11223344},
        {choices.row() + 0x294, choices.row() + 0x28C, 0x55667788},
        {choices.tail_row() + 0x594, choices.tail_row() + 0x58C, 63},
        {choices.tail_row() + 0x48C, choices.tail_row() + 0x484, 0}}}) {
        choices.byte(selector, 255); choices.put(values + 255u * 4u, value);
    }
    const auto before = choices.saved(choices.candidate, 0x170);
    choices.run(); expected_record(choices, before, 15, 0, 0, 0, 63, true);
}

void auto_and_flag_goldens() {
    struct Auto { U type, health, scalar, ceiling, expected; };
    const Auto cases[] = {
        {10, 9, bits(1), 200, 12}, {10, 10, bits(1), 200, 13}, {10, 100, bits(1), 200, 105},
        // (DC*1.25f)*10 is3FFFFFFF ->1; DC*(1.25f*10) would be40000000 ->2.
        {10, 9, 0x3E23D70A, 200, 1},
        {10, 200, bits(1), 500, 205}, {9, 200, bits(1), 500, 105}, {40, 200, bits(1), 500, 70},
        {10, 10, 0, 200, 1}, {10, 10, 0x80000000, 200, 1}, {10, 10, bits(-2), 200, 1},
        {10, 10, 0x7FC12345, 200, 1}, {10, 10, 0x7F800000, 200, 1},
        {10, 10, bits(1), 0, 0xFFFFFFFB}, {10, 10, bits(1), 0x80000000, 13},
        {10, 0x7FFFFFFF, bits(1), 200, 0x80000004}, {10, 0x80000000, bits(1), 200, 0x80000005}
    };
    for (U preset : {0u, 0xFFFFFFFFu, 0x80000000u}) for (const auto& c : cases) {
        Fixture f; f.configure(preset, 0, 0x11223344, 0x55667788, 0x12345678, 0);
        f.put(f.candidate + 0x50, c.health); f.half(Fixture::type_object + 0x20, c.type);
        f.put(Fixture::timing + 0xDC, c.scalar); f.put(Fixture::timing + 0xF0, c.ceiling);
        const auto before = f.saved(f.candidate, 0x170); f.run();
        expected_record(f, before, c.expected, 0, 0, 0, 0x12345678, false);
        check(f.epoch_indices == std::vector<U>{7, 7}, "auto policy consumes its second initialized epoch");
        check(f.position(0x424B03B4) < f.position(0x42518540) &&
            f.position(0x42518540, 1) < f.position(0x424B03B4, 1), "the two native cache/TLS read orders differ");
    }
    for (const auto [valuecc, mode, wanted] : std::array<std::array<U, 3>, 5>{{
        {0x12345678, 0, 0}, {63, 0, 1}, {0xFFFFFFFF, 0, 1}, {0x12345678, 2, 1}, {0x12345678, 0xFFFFFFFE, 0}}}) {
        Fixture f; f.configure(20, 0, 0x11223344, 0x55667788, valuecc, mode); f.run();
        check(f.word(f.candidate + 0xCC) == valuecc && f.raw(f.candidate + 0xCB, 1)[0] == wanted,
            "final flags use exact mode equality or cached rawCC low6bits");
    }
}

void override_and_lazy_inputs() {
    for (const auto [initial, override_value, clipped, count64, count68] : std::array<std::array<U, 5>, 6>{{
        {51, 0xFFFFFFFF, 25, 32, 8}, {99, 0xFFFFFFFF, 49, 63, 16},
        {0x80000000, 0xFFFFFFFF, 0, 0, 0}, {5, 100, 100, 128, 32},
        {99, 0, 0, 0, 0}, {99, 0xFFFFFFFE, 0, 0, 0}}}) {
        Fixture f; f.put(f.row() + 0x5C4, initial); f.put(0x425057F8, 111);
        f.byte(0x42500974, 1); f.byte(0x42501CB4, 1);
        f.put(Fixture::config + f.profile * 0xA30 + 0x64AC, override_value);
        const auto before = f.saved(f.candidate, 0x170); f.run();
        expected_record(f, before, 15, clipped, count64, count68, 0x12345678, false);
    }
    Fixture unequal; unequal.missing_token = 0x42500974; unequal.run();
    check(!unequal.consumed(0x42500974) && !unequal.consumed(0x42501CB4), "unequal tokens skip both optional bytes");
    Fixture inactive; inactive.put(0x425057F8, 111); inactive.missing_token = 0x42501CB4; inactive.run();
    check(!inactive.consumed(0x42501CB4), "zero first optional byte skips second optional byte");
    Fixture second; second.put(0x425057F8, 111); second.byte(0x42500974, 1);
    second.run(); check(!second.consumed(Fixture::config + second.profile * 0xA30 + 0x64B4), "zero second optional byte skips fresh profile acquisition");
}

void raw_indices_and_epoch_failures() {
    for (U index : {16u, 0xFFFFFFFFu}) {
        Fixture first; first.put(Fixture::first_object + 0x2CC, index);
        const auto before = first.saved(first.candidate, 0x170); unsupported([&] { first.run(); });
        check(first.saved(first.candidate, 0x170) == before && first.calls == std::vector<std::string>{"head"}, "first index failure preserves candidate and stops before epochs");
        check(first.word(Fixture::bp - 0x20) == 0xA5A5A5A5 && !first.consumed(Fixture::config + 0x1012C), "first guard precedes index spill and second pointer load");
        Fixture tail; tail.put(Fixture::second_object + 0x2CC, index); unsupported([&] { tail.run(); });
        check(tail.word(Fixture::bp - 0x20) == 1 && tail.word(Fixture::bp - 0x40) == index && tail.calls.size() == 1,
            "second guard follows its actual raw index spill");
    }
    Fixture first_epoch; first_epoch.put(0x424B03B4, 1); first_epoch.missing_token = 0x424B0028;
    unsupported([&] { first_epoch.run(); });
    check(first_epoch.word(Fixture::bp - 0x2C) == Fixture::config && !first_epoch.consumed(0x424B0028),
        "first epoch failure keeps EBX spill and skips later type binding");
    Fixture second_epoch; second_epoch.put(second_epoch.row() + 0x7F4, 0);
    second_epoch.put(0x424B03B4, 1); second_epoch.epochs = {1, 0};
    const auto before = second_epoch.saved(second_epoch.candidate, 0x170); unsupported([&] { second_epoch.run(); });
    check(second_epoch.saved(second_epoch.candidate, 0x170) == before &&
        second_epoch.word(Fixture::bp - 0x34) == 10 && second_epoch.word(Fixture::bp - 0x38) == 0x20 &&
        second_epoch.word(Fixture::bp - 0x3C) == Fixture::config + 0x5DD0,
        "second epoch failure retains all preceding native spills without candidate writes");
    Fixture signed_epoch; signed_epoch.put(0x424B03B4, 0x80000000); signed_epoch.epochs = {0x7FFFFFFF};
    signed_epoch.run(); check(signed_epoch.calls.size() == 4, "epoch guard is signed rather than unsigned");

    // Actual frame/candidate aliases make the late guard and its explicit
    // state=-1 store observable, without fabricating native control bytes.
    Fixture late(Fixture::bp - 0x64);
    late.put(Fixture::config + 0x5D64, Fixture::bp - 0x2D8);
    late.put(Fixture::bp - 0xC, 1);
    late.put(late.row() + 0x184, 16);
    late.put(0x425057F8, 111); late.byte(0x42500974, 1); late.byte(0x42501CB4, 1);
    unsupported([&] { late.run(); });
    check(late.word(Fixture::bp - 0x10) == 0xFFFFFFFF && late.word(Fixture::bp - 0xC) == 16 &&
        late.word(late.candidate + 0x60) == 25 && late.arguments.empty(),
        "third index error restores native state=-1 after aliased settings stores and before CRT");
}

void live_crt_and_candidate_aliases() {
    Fixture changed; changed.put(changed.row() + 0x5C4, 50);
    changed.returns = {bits(123.75f), bits(-7.75f)};
    const U redirected_tail = Fixture::config + 0x10198;
    changed.byte(redirected_tail + 0x594, 0); changed.put(redirected_tail + 0x58C, 0xDEADBEEF);
    changed.math_hook = [](Fixture& f, std::size_t ordinal) {
        if (ordinal == 1) {
            f.put(Fixture::bp - 0x20, bits(20)); f.put(Fixture::bp - 0x40, 0x80000000);
            f.put(Fixture::bp - 0x2C, 0xDEAD0000);
            f.half(Fixture::bp - 0x28, 31); f.put(f.candidate + 0x60, 777);
        }
    };
    changed.run();
    check(changed.arguments == std::vector<double>{64.0, static_cast<double>(6.3999996185302734375f)},
        "second CRT product freshly reloads BP-20 rather than original integer scalar");
    check(changed.word(changed.candidate + 0x64) == 123 && changed.word(changed.candidate + 0x68) == 0xFFFFFFF9 &&
        changed.word(changed.candidate + 0x60) == 777 && changed.word(changed.candidate + 0xCC) == 0xDEADBEEF &&
        changed.raw(changed.candidate + 0xCB, 1)[0] == 1,
        "CRT mutations, CVTT truncation, modulo live tail index and live type halfword survive");

    Fixture alias(Fixture::bp - 0x84);
    alias.configure(20, 50, Fixture::config, 10, 0x12345678, 0);
    alias.run();
    check(alias.word(alias.candidate + 0x64) == 64 && alias.word(alias.candidate + 0x68) == 1,
        "candidate64 store aliases BP-20 before the second native scalar reload");
    check(alias.arguments[1] > 0 && alias.arguments[1] < 1e-40,
        "aliased raw integer64 bits are consumed as binary32, not converted integer64");

    const U tail_row = Fixture::config + 0x10198 + 2u * 0x5D8;
    Fixture output_alias(tail_row + 0x52C);
    output_alias.put(output_alias.row() + 0x5C4, 1); output_alias.run();
    check(output_alias.word(output_alias.candidate + 0x68) == 1 && output_alias.word(output_alias.candidate + 0xCC) == 2,
        "candidate68 selector and candidate64 selected-word aliases stay freshly ordered");

    for (U returned : {0x7FC12345u, 0x7F800000u, 0xFF800000u, 0x4F000000u}) {
        Fixture f; f.returns = {returned, returned}; f.run();
        check(f.word(f.candidate + 0x64) == 0x80000000 && f.word(f.candidate + 0x68) == 0x80000000,
            "native CVTT indefinite result is retained for exceptional actual CRT returns");
    }
}

void failures_and_live_exit() {
    Fixture head; head.throw_head = true; actual_failure([&] { head.run(); });
    check(head.word(Fixture::bp - 0x18) == 0xA5A5A5A5 && !head.consumed(0x424F639C),
        "head failure occurs before head publication/config reads with prologue stores retained");
    for (U ordinal : {1u, 2u}) {
        Fixture f; f.throw_math = ordinal;
        f.math_hook = [](Fixture& live, std::size_t) { live.byte(live.candidate + 0x21, 0x77); };
        actual_failure([&] { f.run(); });
        check(f.arguments.size() == ordinal && f.raw(f.candidate + 0x21, 1)[0] == 0x77 &&
            f.word(f.candidate + 0x54) == 15 && f.word(f.candidate + 0x60) == 25,
            "reached CRT failure retains prior settings and actual mutations");
        check(f.word(Fixture::bp - 0x44) == (ordinal == 1 ? 0xA5A5A5A5 : bits(32)) &&
            f.word(Fixture::bp - 0x48) == 0xA5A5A5A5 &&
            f.word(f.candidate + 0x64) == (ordinal == 1 ? 0xA5A5A5A5 : 32),
            "CRT throw occurs before its FSTP32/publication while prior result remains");
        check(f.word(f.candidate + 0x68) == 0xA5A5A5A5 &&
            f.accesses.back() == Access{Fixture::sp - 0xC, 4}, "failed CRT retains its CALL word and cannot reach tail or final saved-head read");
    }
    Fixture short_prologue; short_prologue.short_token = Fixture::bp - 0x1C;
    unsupported([&] { short_prologue.run(); }); check(short_prologue.calls.empty(), "short initial spill must precede actual head acquisition");
    Fixture absent_type; absent_type.missing_token = 0x424B0028;
    missing([&] { absent_type.run(); }); check(absent_type.word(Fixture::bp - 0x2C) == Fixture::config, "missing type follows first epoch spill");
    Fixture missing_exit;
    missing_exit.math_hook = [](Fixture& f, std::size_t ordinal) { if (ordinal == 2) f.missing_token = Fixture::bp - 0x18; };
    missing([&] { missing_exit.run(); });
    check(missing_exit.word(missing_exit.candidate + 0x68) == 8 && missing_exit.word(missing_exit.candidate + 0xCC) == 0x12345678 &&
        missing_exit.raw(missing_exit.candidate + 0xCB, 1)[0] == 0 &&
        missing_exit.accesses.back() == Access{Fixture::bp - 0x18, 4}, "final saved-head read is live after complete settings tail");
    Fixture short_result;
    short_result.math_hook = [](Fixture& f, std::size_t ordinal) { if (ordinal == 1) f.short_token = Fixture::bp - 0x44; };
    unsupported([&] { short_result.run(); });
    check(short_result.arguments.size() == 1 && short_result.word(short_result.candidate + 0x64) == 0xA5A5A5A5,
        "short actual FSTP32 destination fails before result conversion/publication");
    Fixture tail; tail.missing_token = tail.tail_row() + 0x594;
    missing([&] { tail.run(); });
    check(tail.word(tail.candidate + 0x68) == 8 && tail.word(tail.candidate + 0xCC) == 0xA5A5A5A5,
        "missing final selector preserves already-published second count");
}
void crt_call_words_and_return_failures() {
    for (U ordinal : {1u, 2u}) {
        Fixture f;
        f.math_hook = [ordinal](Fixture& live, std::size_t current) {
            if (current == ordinal) { live.put(Fixture::sp - 0xC, 0xDEADBEEF); live.byte(live.candidate + 0x21, 0x4F); }
        };
        unsupported([&] { f.run(); });
        check(f.arguments.size() == ordinal && f.word(Fixture::sp - 0xC) == 0xDEADBEEF &&
            f.raw(f.candidate + 0x21, 1)[0] == 0x4F, "changed CRT return preserves actual mutation and stops later calls");
        check(f.word(Fixture::bp - 0x44) == (ordinal == 1 ? 0xA5A5A5A5 : bits(32)) &&
            f.word(Fixture::bp - 0x48) == 0xA5A5A5A5 &&
            f.word(f.candidate + 0x64) == (ordinal == 1 ? 0xA5A5A5A5 : 32) && f.word(f.candidate + 0x68) == 0xA5A5A5A5,
            "changed ordinary RET precedes that call's FSTP32/publication while prior result survives");
        check(f.accesses.back() == Access{Fixture::sp - 0xC, 4}, "return guard consumes the actual live CALL cell");
    }

    // One coherent backing region supplies both frame and configuration. The
    // final selected CC word aliases the last CALL cell; its selector aliases
    // the high binary64 argument word whose low byte is0 for arguments32/8.
    Fixture alias;
    constexpr U config = Fixture::sp - 0x10730;
    auto previous = alias.regions.front();
    std::vector<std::uint8_t> backing(0x18000, 0xD3);
    std::copy(previous.bytes.begin(), previous.bytes.end(), backing.begin() + (previous.base - config));
    alias.regions.front() = Region{config, std::move(backing)};
    alias.put(0x424F639C, config); alias.put(config + 0x5D64, Fixture::first_object); alias.put(config + 0x1012C, Fixture::second_object);
    alias.put(Fixture::first_object + 0x2CC, 0); alias.put(Fixture::second_object + 0x2CC, 0);
    const U row = config + 0x5DD0, tail = config + 0x10198;
    alias.byte(row + 0x7FC, 0); alias.put(row + 0x7F4, 20);
    alias.byte(row + 0x5CC, 0); alias.put(row + 0x5C4, 25);
    alias.byte(row + 0x18C, 0); alias.put(row + 0x184, 0x11223344);
    alias.byte(row + 0x294, 0); alias.put(row + 0x28C, 0x55667788);
    alias.byte(tail + 0x594, 0); alias.put(tail + 0x58C, 0xD3D3D3D);
    alias.byte(tail + 0x48C, 0); alias.put(tail + 0x484, 0);
    const auto before = alias.saved(alias.candidate, 0x170); alias.run();
    expected_record(alias, before, 15, 25, 32, 8, 0x4149E300, false);
    check(alias.observed_math_returns == std::vector<U>{0x4149E2D4, 0x4149E300} &&
        alias.word(alias.candidate + 0xCC) == alias.word(Fixture::sp - 0xC),
        "fresh owned tail field reads the second source CALL word through a reached configuration/frame alias");
}
} // namespace

int main() {
    static_assert(sizeof(void*) == 4, "authored validation must target x86");
    try {
        check((_mm_getcsr() & 0xFFC0u) == 0x1F80u, "masked nearest/even gradual-underflow SSE environment required");
        preset_and_probability_goldens(); profile_indices_and_choices(); auto_and_flag_goldens();
        override_and_lazy_inputs(); raw_indices_and_epoch_failures(); live_crt_and_candidate_aliases(); failures_and_live_exit();
        crt_call_words_and_return_failures();
        std::cout << "candidate settings: " << checks << " checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "candidate settings after " << checks << ": " << error.what() << '\n';
        return 1;
    }
}
