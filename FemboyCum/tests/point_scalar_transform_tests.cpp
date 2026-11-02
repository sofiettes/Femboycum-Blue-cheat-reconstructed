#include "fc/point_scalar_transform.hpp"

#include <array>
#include <bit>
#include <cfenv>
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
unsigned checks{};
void check(bool value, const char* why) { if (!value) throw std::runtime_error(why); ++checks; }
using Token = fc::PointScalarToken;
using Slot = fc::PointScalarFactorConvar;
std::uint32_t bits(float value) { return std::bit_cast<std::uint32_t>(value); }
struct Failure {};
struct Effects final : fc::PointScalarTransformEffects {
    std::vector<std::string> trace;
    std::vector<std::uint8_t> heavy{0}, helmets{0}, states{0}, resource_helmets{0};
    std::vector<std::uint32_t> armor{100}, resources{0}, indices{11, 22, 33}, resource_armors{100};
    std::size_t heavy_reads{}, helmet_reads{}, state_reads{}, armor_reads{}, resource_reads{}, index_reads{}, resource_helmet_reads{}, resource_armor_reads{};
    std::array<std::uint32_t, 4> convars{bits(2), bits(5), bits(3), bits(7)};
    std::array<bool, 4> environments{true, true, true, true};
    Token guard{};
    std::uint32_t guard_value{}, team{3};
    std::vector<std::uint32_t> helmet_indices, armor_indices;
    std::vector<Token> actors, resource_tokens;
    std::function<void(Effects&, const std::string&)> hook;
    std::size_t fail_index{std::numeric_limits<std::size_t>::max()};
    unsigned external_mutations{};
    void event(const std::string& value) {
        const auto index = trace.size(); trace.push_back(value);
        if (hook) hook(*this, value);
        if (index == fail_index) { ++external_mutations; throw Failure{}; }
    }
    template<class T> static T next(const std::vector<T>& list, std::size_t& index) {
        const auto old = index++; return list[old < list.size() ? old : list.size() - 1];
    }
    void actor(Token value) { check(value == 0x100000u, "actor token changed"); actors.push_back(value); }
    Token non_head_guard_convar() override { event("guard"); return guard; }
    std::uint32_t guard_integer_value(Token token) override { event("guard_integer"); check(token == guard, "guard convar token changed"); return guard_value; }
    std::uint32_t team_value(Token token) override { event("team"); actor(token); return team; }
    bool environment_matches(Slot slot) override { event("env" + std::to_string(static_cast<unsigned>(slot))); return environments[static_cast<unsigned>(slot)]; }
    std::uint32_t factor_convar_bits(Slot slot) override { event("convar" + std::to_string(static_cast<unsigned>(slot))); return convars[static_cast<unsigned>(slot)]; }
    std::uint8_t heavy_armor_byte(Token token) override { event("heavy"); actor(token); return next(heavy, heavy_reads); }
    std::uint8_t helmet_byte(Token token) override { event("helmet"); actor(token); return next(helmets, helmet_reads); }
    std::uint32_t local_armor_value(Token token) override { event("armor"); actor(token); return next(armor, armor_reads); }
    std::uint8_t network_state_byte(Token token) override { event("state"); actor(token); return next(states, state_reads); }
    Token resource_object() override { event("resource"); return next(resources, resource_reads); }
    std::uint32_t entity_index(Token token) override { event("index"); actor(token); return next(indices, index_reads); }
    std::uint8_t resource_helmet_byte(Token token, std::uint32_t index) override {
        event("resource_helmet"); resource_tokens.push_back(token); helmet_indices.push_back(index); return next(resource_helmets, resource_helmet_reads);
    }
    std::uint32_t resource_armor_value(Token token, std::uint32_t index) override {
        event("resource_armor"); resource_tokens.push_back(token); armor_indices.push_back(index); return next(resource_armors, resource_armor_reads);
    }
};
std::uint32_t factor(Effects& effects, std::uint32_t kind, std::uint32_t scale = 0x40800000u) {
    return fc::calculate_point_scalar_factor_ordinary(0x100000u, kind, scale, effects);
}
std::uint32_t adjust(Effects& effects, std::uint32_t input = 0x42C80000u, std::uint32_t ratio = 0x3F800000u, std::uint32_t kind = 2) {
    return fc::adjust_point_scalar_ordinary(0x100000u, input, ratio, kind, effects);
}
void factor_kind_team_and_guard_paths() {
    const std::array<float, 8> ct{12, 2, 2.5f, 2, 2, 1.5f, 1.5f, 2};
    const std::array<float, 8> other{28, 5, 6.25f, 5, 5, 3.75f, 3.75f, 5};
    for (const auto team : {3u, 2u, 0xFFFFFFFFu}) {
        for (std::uint32_t kind = 1; kind <= 8; ++kind) {
            Effects effects; effects.team = team;
            check(factor(effects, kind) == bits((team == 3 ? ct : other)[kind - 1]), "factor kind/team arithmetic differs");
            const auto body = team == 3 ? "0" : "1";
            std::vector<std::string> expected;
            if (kind != 1) expected.push_back("guard");
            expected.insert(expected.end(), {"team", std::string("env") + body, std::string("convar") + body});
            if (kind == 1) {
                const auto head = team == 3 ? "2" : "3";
                expected.insert(expected.end(), {std::string("env") + head, std::string("convar") + head, "heavy"});
            }
            check(effects.trace == expected, "factor convar/guard/property order differs");
        }
    }
    for (const auto kind : {0u, 9u, 0xFFFFFFFFu, 0x80000000u}) {
        Effects effects;
        check(factor(effects, kind) == bits(1) && effects.trace == std::vector<std::string>{"guard", "team", "env0", "convar0"},
            "out-of-switch factor skipped body convar read or returned selected body value");
    }
    for (const auto kind : {0u, 2u, 6u, 0xFFFFFFFFu}) {
        Effects effects; effects.guard = 0x500000u; effects.guard_value = 0x80000000u;
        check(factor(effects, kind) == 0 && effects.trace == std::vector<std::string>{"guard", "guard_integer"}, "guard nonzero did not return zero lazily");
    }
    Effects zero; zero.guard = 0x500000u;
    check(factor(zero, 2) == bits(2) && zero.trace[1] == "guard_integer", "present zero guard did not continue");
    Effects bypass; bypass.guard = 0x500000u; bypass.guard_value = 1;
    check(factor(bypass, 1) == bits(12) && bypass.trace[0] == "team", "kind1 queried forbidden guard dependency");
    for (unsigned heavy = 0; heavy < 256; ++heavy) {
        Effects effects; effects.heavy = {static_cast<std::uint8_t>(heavy)};
        check(factor(effects, 1) == bits(heavy == 0 ? 12.0f : 6.0f), "head factor normalized heavy byte incorrectly");
    }
    Effects mutated;
    mutated.hook = [](Effects& e, const std::string& name) { if (name == "convar0") e.team = 2; };
    check(factor(mutated, 1) == bits(12) && mutated.trace[3] == "env2", "factor reread team after body convar callback");
}

void armor_predicate_kinds_and_sources() {
    for (const auto helmet : {std::uint8_t{0}, std::uint8_t{0x80}}) {
        for (const auto heavy : {std::uint8_t{0}, std::uint8_t{0x80}}) {
            for (const auto kind : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 0xFFFFFFFFu}) {
                Effects effects; effects.helmets = {helmet}; effects.heavy = {heavy};
                const bool fixed = kind == 0 || kind == 2 || kind == 3 || kind == 4 || kind == 5 || kind == 8;
                const bool expected = fixed || (kind == 1 && helmet != 0) || heavy != 0;
                check(fc::point_scalar_armor_applies_ordinary(0x100000u, kind, effects) == expected, "armor kind/helmet/heavy applicability differs");
                check(effects.trace[0] == "state" && effects.trace[1] == "helmet" && effects.trace[2] == "armor" && effects.resource_reads == 0,
                    "local predicate property order/laziness differs");
                check(effects.heavy_reads == (fixed || (kind == 1 && helmet != 0) ? 0u : 1u), "predicate heavy property was not lazy");
            }
        }
    }
    for (const auto armor : {0u, 0xFFFFFFFFu, 0x80000000u}) {
        Effects effects; effects.armor = {armor}; effects.heavy = {0x80};
        check(!fc::point_scalar_armor_applies_ordinary(0x100000u, 1, effects) && effects.heavy_reads == 0,
            "signed nonpositive armor acquired later heavy read");
    }
    Effects remote; remote.states = {0x80}; remote.resources = {0x400000u}; remote.resource_helmets = {0x80};
    check(fc::point_scalar_armor_applies_ordinary(0x100000u, 1, remote), "resource helmet predicate rejected");
    check(remote.trace == std::vector<std::string>{"state", "resource", "index", "resource_helmet", "index", "resource_armor"} &&
        remote.helmet_indices == std::vector<std::uint32_t>{11} && remote.armor_indices == std::vector<std::uint32_t>{22},
        "resource helmet/armor indices were collapsed or local properties read");
    Effects absent; absent.states = {0x80}; absent.resources = {0};
    check(fc::point_scalar_armor_applies_ordinary(0x100000u, 2, absent) && absent.trace == std::vector<std::string>{"state", "resource", "helmet", "armor"},
        "null resource did not fall back to local helmet/armor");
}

void adjustment_thresholds_and_live_reads() {
    struct Case { bool heavy; std::uint32_t armor, expected; };
    const std::array cases{Case{false, 1, 0x42C40000u}, Case{false, 24, 0x42500000u}, Case{false, 25, 0x42480000u},
        Case{false, 26, 0x42480000u}, Case{true, 8, 0x41080000u}, Case{true, 7, 0x429D9365u}};
    for (const auto& data : cases) {
        Effects effects; effects.heavy = {data.heavy ? std::uint8_t{0x80} : std::uint8_t{0}}; effects.armor = {100, data.armor};
        check(adjust(effects) == data.expected, "armor threshold/divisor/heavy-default arithmetic differs");
        check(effects.trace == std::vector<std::string>{"state", "helmet", "armor", "heavy", "armor", "resource", "state"},
            "adjustment property/resource/state order differs");
    }
    Effects changed; changed.armor = {100, 0xFFFFFFFFu};
    check(adjust(changed) == bits(102), "negative armor reread was clamped or cached from predicate");
    Effects remote; remote.states = {0, 0x80}; remote.resources = {0x400000u}; remote.resource_armors = {3};
    check(adjust(remote) == bits(94), "adjustment failed to use dynamic resource armor");
    check(remote.trace == std::vector<std::string>{"state", "helmet", "armor", "heavy", "armor", "resource", "state", "index", "resource_armor"},
        "adjustment did not call resource before network state/index");
    Effects snapshot;
    snapshot.hook = [](Effects& e, const std::string& name) { if (name == "resource") e.armor = {1}; };
    check(adjust(snapshot) == bits(50), "adjustment reread local armor after resource callback");
    Effects heavy_snapshot; heavy_snapshot.heavy = {0x80};
    heavy_snapshot.hook = [](Effects& e, const std::string& name) { if (name == "resource") e.heavy = {0}; };
    check(adjust(heavy_snapshot) == bits(8.5f), "adjustment reread cached heavy flag after callback");
    Effects raw_index; raw_index.states = {0, 0x80}; raw_index.resources = {0x400000u}; raw_index.indices = {0xFFFFFFFFu}; raw_index.resource_armors = {3};
    check(adjust(raw_index) == bits(94) && raw_index.armor_indices == std::vector<std::uint32_t>{0xFFFFFFFFu}, "resource index bits were normalized/clamped");
    for (const auto nan : {0x7FC12345u, 0x7F812345u}) {
        Effects effects;
        check((adjust(effects, bits(100), nan) & 0x7FC00000u) == 0x7FC00000u, "unordered adjustment threshold selected finite candidate");
    }
}

void real_wrapper_and_live_heavy_change() {
    Effects effects;
    check(fc::transform_point_scalar_ordinary(0x100000u, bits(100), bits(1), bits(4), 3, effects) == bits(125),
        "real factor/adjust wrapper did not produce connected scalar");
    check(effects.trace == std::vector<std::string>{"guard", "team", "env0", "convar0", "state", "helmet", "armor", "heavy", "armor", "resource", "state"},
        "wrapper stages were stubbed or read out of order");
    Effects legs; legs.heavy = {0x80, 0};
    check(fc::transform_point_scalar_ordinary(0x100000u, bits(100), bits(1), bits(4), 6, legs) == bits(75) && legs.heavy_reads == 2,
        "predicate/adjust heavy reads were collapsed across wrapper calls");
    Effects no_armor; no_armor.armor = {0};
    check(fc::transform_point_scalar_ordinary(0x100000u, bits(100), bits(1), bits(4), 6, no_armor) == bits(150), "unarmored wrapper lost factor multiplication");
}

#if defined(_MSC_VER) && defined(_M_IX86)
std::uint32_t authored_x87_roundtrip(std::uint32_t input) {
    std::uint32_t output{};
    __asm { fld dword ptr [input] }
    __asm { fstp dword ptr [output] }
    return output;
}
#endif
void narrowed_return_and_exception_boundaries() {
    const std::array samples{0u, 0x80000000u, 1u, 0x007FFFFFu, 0x3F800000u, 0x7F800000u, 0xFF800000u,
        0x7FC00001u, 0xFFC54321u, 0x7F800001u, 0x7FBFFFFFu, 0xFF812345u};
    for (const auto sample : samples) {
        Effects effects; effects.armor = {0};
        const auto observed = adjust(effects, sample);
        const auto expected = ((sample & 0x7F800000u) == 0x7F800000u && (sample & 0x007FFFFFu) != 0) ? sample | 0x00400000u : sample;
        check(observed == expected, "caller-narrowed return bits lost finite/NaN/signed-zero boundary");
#if defined(_MSC_VER) && defined(_M_IX86)
        check(observed == authored_x87_roundtrip(sample), "authored x87 FLD32/FSTP32 return boundary differs");
#endif
    }
    Effects baseline; (void)fc::transform_point_scalar_ordinary(0x100000u, bits(100), bits(1), bits(4), 3, baseline);
    for (std::size_t failure = 0; failure < baseline.trace.size(); ++failure) {
        Effects effects; effects.fail_index = failure; bool caught{};
        try { (void)fc::transform_point_scalar_ordinary(0x100000u, bits(100), bits(1), bits(4), 3, effects); }
        catch (const Failure&) { caught = true; }
        check(caught && effects.trace.size() == failure + 1 && effects.external_mutations == 1, "wrapper exception restored external mutation or continued");
    }
    for (const auto slot : {Slot::CtBody, Slot::TBody, Slot::CtHead, Slot::THead}) {
        Effects effects; effects.environments[static_cast<unsigned>(slot)] = false;
        effects.team = (slot == Slot::CtBody || slot == Slot::CtHead) ? 3 : 2;
        const auto kind = slot == Slot::CtHead || slot == Slot::THead ? 1u : 2u;
        bool unsupported{};
        try { (void)factor(effects, kind); } catch (const fc::UnsupportedPointScalarTransformPath&) { unsupported = true; }
        check(unsupported && effects.trace.back() == "env" + std::to_string(static_cast<unsigned>(slot)), "opaque factor environment became a clean result");
    }
    Effects guard; guard.guard = 0x500000u; guard.guard_value = 1;
    check(fc::calculate_point_scalar_factor_ordinary(0, 2, bits(4), guard) == 0, "unread null actor was eagerly rejected before guard");
    Effects used; bool unsupported{};
    try { (void)fc::point_scalar_armor_applies_ordinary(0, 2, used); } catch (const fc::UnsupportedPointScalarTransformPath&) { unsupported = true; }
    check(unsupported && used.trace.empty(), "used null actor became a fabricated valid property access");
}
}

int main() {
    try {
        check(std::fegetround() == FE_TONEAREST, "nearest/even controls required");
        check((_mm_getcsr() & 0xFFC0u) == 0x1F80u, "masked SSE exceptions and gradual underflow required");
#if defined(_MSC_VER) && defined(_M_IX86)
        unsigned short control{};
        __asm { fnstcw [control] }
        check((control & 0x003Fu) == 0x003Fu && (control & 0x0C00u) == 0, "masked x87 exceptions and nearest/even required");
#endif
        factor_kind_team_and_guard_paths(); armor_predicate_kinds_and_sources(); adjustment_thresholds_and_live_reads();
        real_wrapper_and_live_heavy_change(); narrowed_return_and_exception_boundaries();
        std::cout << "point scalar transform checks: " << checks << '\n'; return 0;
    } catch (const std::exception& e) { std::cerr << "transform test failed: " << e.what() << '\n'; }
    catch (...) { std::cerr << "transform test failed: unexpected exception\n"; }
    return 1;
}
