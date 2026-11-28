#include "fc/shot_pair_selection.hpp"

#include <array>
#include <bit>
#include <cstddef>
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
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
    ++checks;
}

using Outputs = fc::ShotPairSelectionOutputs;
using Bits2 = fc::ShotPairBits2;
using Bits3 = fc::ShotPairBits3;
using Entity = fc::ShotPairEntity;
using TraceResult = fc::ShotPairTraceResult;
constexpr Entity expected_entity = 0x12345678u;
constexpr std::uint32_t sentinel = 0x7FFFFFFFu;
constexpr std::uint32_t original_distance = 0xDEADBEEFu;
constexpr std::uint32_t original_auxiliary = 0x99887766u;
constexpr Bits2 original_result{0xAABBCCDDu, 0x11223344u};

std::uint32_t bits(float value) { return std::bit_cast<std::uint32_t>(value); }
Bits3 xyz(float x, float y, float z) { return {bits(x), bits(y), bits(z)}; }
bool is_nan(std::uint32_t value) {
    return (value & 0x7F800000u) == 0x7F800000u && (value & 0x7FFFFFu) != 0;
}
bool same(const Outputs& a, const Outputs& b) {
    return a.result == b.result && a.distance_bits == b.distance_bits &&
           a.auxiliary_word == b.auxiliary_word;
}
Outputs initial_outputs() { return {original_result, original_distance, original_auxiliary}; }
struct CallbackFailure {};

struct SupportedControls {
    unsigned saved{_mm_getcsr()};
    SupportedControls() {
        _mm_setcsr((saved | 0x1F80u) & ~(0x6000u | 0x8000u | 0x40u | 0x3Fu));
    }
    ~SupportedControls() { _mm_setcsr(saved); }
};

struct Effects final : fc::ShotPairSelectionEffects {
    Outputs& outputs;
    std::uint32_t flags{0x20u};
    Bits3 origin{};
    Bits3 impact{};
    std::array<TraceResult, 5> results{};
    std::array<bool, 5> environments{true, true, true, true, true};
    std::array<std::uint32_t, 5> matches{10, 10, 10, 10, 10};
    std::vector<std::string> events;
    std::vector<Outputs> observed_outputs;
    std::vector<fc::ShotPairApplyInput> applications;
    std::vector<fc::ShotPairTraceRequest> requests;
    std::function<void(Effects&)> apply_hook;
    std::function<void(Effects&)> trace_hook;
    std::size_t fail_index{std::numeric_limits<std::size_t>::max()};
    std::size_t active{}, next{};

    explicit Effects(Outputs& value) : outputs(value) {
        for (auto& result : results) result = {{}, 10, expected_entity};
    }
    void step(const std::string& label) {
        const auto index = events.size();
        events.push_back(label);
        observed_outputs.push_back(outputs);
        if (index == fail_index) throw CallbackFailure{};
    }
    std::uint32_t shot_flags180() override { step("flags"); return flags; }
    std::uint32_t impact_z_bits() override { step("impact_z"); return impact[2]; }
    std::uint32_t shot_origin_z_bits() override { step("origin_z"); return origin[2]; }
    Bits2 impact_xy_bits() override { step("impact_xy"); return {impact[0], impact[1]}; }
    Bits2 shot_origin_xy_bits() override { step("origin_xy"); return {origin[0], origin[1]}; }
    void apply_pair(const fc::ShotPairApplyInput& input) override {
        active = next;
        step("apply" + std::to_string(next));
        ++next;
        applications.push_back(input);
        if (apply_hook) apply_hook(*this);
    }
    bool environment_matches() override { step("environment"); return environments[active]; }
    TraceResult trace(const fc::ShotPairTraceRequest& request) override {
        step("trace");
        requests.push_back(request);
        if (trace_hook) trace_hook(*this);
        return results[active];
    }
    std::uint32_t impact_x_bits() override { step("impact_x"); return impact[0]; }
    Bits2 impact_yz_bits() override { step("impact_yz"); return {impact[1], impact[2]}; }
    std::uint32_t shot_auxiliary_match_word() override { step("match"); return matches[active]; }
};

std::size_t occurrences(const Effects& effects, const std::string& name) {
    std::size_t count{};
    for (const auto& event : effects.events) if (event == name) ++count;
    return count;
}

void run(Outputs& outputs, Effects& effects, Entity entity = expected_entity) {
    const auto controls = _mm_getcsr() & ~0x3Fu;
    fc::select_shot_pair_ordinary(outputs, entity, effects);
    check((_mm_getcsr() & ~0x3Fu) == controls, "selection changed FP controls");
}

void raw_flag_gate_and_pair_order() {
    for (std::uint32_t byte = 0; byte < 256; ++byte) {
        auto output = initial_outputs();
        Effects effects(output);
        effects.flags = 0xFEDCBA00u | byte;
        for (auto& result : effects.results) result.entity = 0xBADu;
        run(output, effects);
        check(output.result == Bits2{sentinel, sentinel}, "unmatched flag case returned a selection");
        check(output.distance_bits == original_distance && output.auxiliary_word == original_auxiliary,
              "unmatched flag case modified scalar outputs");
        check(occurrences(effects, "flags") == 1, "flags were re-read");
        if ((byte & 0x20u) == 0) {
            check(effects.events == std::vector<std::string>{"flags"}, "disabled flags read external inputs");
            continue;
        }
        std::vector<Bits2> wanted{{0, 0}, {1, 0}, {2, 0}};
        if ((byte & 0x80u) != 0) wanted.push_back({3, 0});
        if ((byte & 0x40u) != 0) wanted.push_back({0, 1});
        check(effects.applications.size() == wanted.size(), "raw flag pair count differs");
        check(effects.requests.size() == wanted.size(), "raw flag trace count differs");
        for (std::size_t i = 0; i < wanted.size(); ++i) {
            check(effects.applications[i].pair == wanted[i], "ordered pair choice differs");
            check(effects.applications[i].expected_entity == expected_entity &&
                  effects.applications[i].trailing_one == 1, "replay input differs");
        }
        check(occurrences(effects, "impact_x") == 0 && occurrences(effects, "impact_yz") == 0 &&
              occurrences(effects, "match") == 0, "entity mismatch read distance inputs");
    }
}

void exact_effect_order_and_ray_fields() {
    auto output = initial_outputs();
    Effects effects(output);
    effects.impact = xyz(8192, 0, 0);
    for (auto& result : effects.results) result.endpoint = effects.impact;
    run(output, effects);
    std::vector<std::string> expected{"flags", "impact_z", "origin_z", "impact_xy", "origin_xy"};
    for (unsigned i = 0; i < 3; ++i) {
        const std::vector<std::string> iteration{
            "apply" + std::to_string(i), "impact_z", "origin_z", "impact_xy", "origin_xy",
            "environment", "trace", "impact_x", "impact_yz"};
        expected.insert(expected.end(), iteration.begin(), iteration.end());
    }
    check(effects.events == expected, "ordinary effect read/call order differs");
    check(output.result == Bits2{0, 0} && output.distance_bits == bits(0.0f), "first equal-distance choice lost");
    for (const auto& request : effects.requests) {
        check(request.ray.start == xyz(0, 0, 0), "ray start differs");
        check(request.ray.delta == xyz(8196, 0, 0), "cached extension differs");
        check(request.ray.start_offset == Bits3{} && request.ray.extents == Bits3{}, "ray extents/offset differ");
        check(request.ray.transform_token == 0 && request.ray.is_ray == 1 && request.ray.swept == 1,
              "ray flags/transform differ");
        check(request.mask == 0x4600400Bu && request.expected_entity == expected_entity,
              "trace mask/entity differs");
    }

    auto stationary = initial_outputs();
    Effects zero(stationary);
    zero.origin = {0x80000000u, 0, 0x80000000u};
    zero.impact = zero.origin;
    run(stationary, zero);
    check(zero.requests[0].ray.start == zero.origin, "signed-zero origin bits were changed");
    check(zero.requests[0].ray.swept == 0, "zero ray was marked swept");
}

void threshold_and_selection_boundaries() {
    for (const auto value : {0x3DCCCCCCu, 0x3DCCCCCDu, 0x3DCCCCCEu}) {
        auto output = initial_outputs();
        Effects effects(output);
        for (auto& result : effects.results) { result.endpoint[0] = value; result.auxiliary_word = 0xFFFFFFFFu; }
        run(output, effects);
        const bool above = value == 0x3DCCCCCEu;
        check(output.result == (above ? Bits2{sentinel, sentinel} : Bits2{0, 0}), "distance0.1 boundary differs");
        check(occurrences(effects, "match") == (above ? 3u : 0u), "distance0.1 match read was not lazy");
        if (!above) check(output.auxiliary_word == 0xFFFFFFFFu, "accepted auxiliary bits were normalized");
    }

    for (const auto value : {0x40800001u, 0x40800002u, 0x40800003u}) {
        auto output = initial_outputs();
        Effects effects(output);
        for (auto& result : effects.results) result.endpoint[0] = value;
        run(output, effects);
        const bool improves = value == 0x40800001u;
        check(output.result == (improves ? Bits2{0, 0} : Bits2{sentinel, sentinel}), "initial best strict boundary differs");
        check(occurrences(effects, "match") == (improves ? 1u : 0u), "nonimproving distance read match word");
        if (improves) check(output.distance_bits == value, "selected binary32 distance differs");
    }

    auto output = initial_outputs();
    Effects effects(output);
    effects.results[0].endpoint = xyz(-2, 0, 0);
    effects.results[1].endpoint = xyz(2, 0, 0);
    effects.results[1].auxiliary_word = 20;
    effects.matches[1] = 20;
    effects.results[2].endpoint = xyz(1, 0, 0);
    effects.results[2].auxiliary_word = 30;
    effects.matches[2] = 30;
    run(output, effects);
    check(output.result == Bits2{0, 2} && output.distance_bits == bits(1.0f) && output.auxiliary_word == 30,
          "later strict improvement was not selected");
    check(occurrences(effects, "match") == 2, "equal-distance tie performed lazy match read");

    auto zero_entity_output = initial_outputs();
    Effects zero_entity(zero_entity_output);
    for (auto& result : zero_entity.results) result.entity = 0;
    run(zero_entity_output, zero_entity, 0);
    check(zero_entity_output.result == Bits2{0, 0}, "raw entity equality was replaced with a null guard");

    auto fifth_output = initial_outputs();
    Effects fifth(fifth_output);
    fifth.flags = 0xE0;
    for (unsigned i = 0; i < 5; ++i) {
        fifth.results[i].endpoint = xyz(static_cast<float>(4 - i), 0, 0);
        fifth.results[i].auxiliary_word = 1000 + i;
        fifth.matches[i] = 1000 + i;
    }
    run(fifth_output, fifth);
    check(fifth_output.result == Bits2{0, 4} && fifth_output.distance_bits == bits(0.0f) &&
          fifth_output.auxiliary_word == 1004, "fifth ordered pair could not become the selected result");
}

void finite_rounding_grouping_regressions() {
    auto output = initial_outputs();
    Effects effects(output);
    // Native z²+(x²+y²) produces bits40800002, exactly the rejected initial
    // best. Reassociation x²+(y²+z²) produces40800001 and wrongly selects it.
    for (auto& result : effects.results) result.endpoint = {0xC0339FD5u, 0x3FD35E45u, 0x4014AAD9u};
    run(output, effects);
    check(output.result == Bits2{sentinel, sentinel}, "distance summation was reassociated across strict best boundary");
    check(output.distance_bits == original_distance && output.auxiliary_word == original_auxiliary,
          "rejected boundary fixture modified scalar outputs");
    check(occurrences(effects, "match") == 0, "strict best boundary fixture read auxiliary match word");

    auto extension_output = initial_outputs();
    Effects extension(extension_output);
    extension.impact = {0x42F51884u, 0x45D23B07u, 0x45B49A82u};
    extension.apply_hook = [](Effects& effect) { effect.origin = {}; effect.impact = {}; };
    for (auto& result : extension.results) result.entity = 0xBADu;
    run(extension_output, extension);
    // Native initial length is460A9724; conventional xyz order gives460A9725.
    check(extension.requests[0].ray.delta == Bits3{0x3D625DE4u, 0x40422A71u, 0x4026CD7Fu},
          "initial extension length summation was reassociated");
}

void replay_and_trace_mutations() {
    auto output = initial_outputs();
    Effects effects(output);
    effects.flags = 0x20;
    effects.impact = xyz(8192, 0, 0);
    effects.apply_hook = [](Effects& effect) {
        effect.flags = 0; // Already-loaded choice flags must remain authoritative.
        effect.impact = xyz(10, 20, 30);
        effect.origin = xyz(1, 2, 3);
        if (effect.active == 1) {
            check(effect.outputs.auxiliary_word == 0xABCDEF01u, "accepted auxiliary output was delayed");
            check(effect.outputs.result == original_result && effect.outputs.distance_bits == original_distance,
                  "final outputs were written before replay loop finished");
        }
    };
    effects.trace_hook = [](Effects& effect) {
        effect.impact = xyz(100, 200, 300);
        effect.results[effect.active].endpoint = effect.impact;
        effect.results[effect.active].auxiliary_word = 0xABCDEF01u;
        if (effect.active != 0) effect.results[effect.active].entity = 0xBADu;
    };
    run(output, effects);
    check(effects.applications.size() == 3, "replay mutation changed cached pair count");
    check(output.result == Bits2{0, 0} && output.distance_bits == bits(0.0f), "post-trace impact was not re-read");
    for (const auto& request : effects.requests) {
        check(request.ray.start == xyz(1, 2, 3), "post-apply origin was not re-read");
        check(request.ray.delta == xyz(13, 18, 27), "extension was recomputed after replay mutation");
    }

    auto lazy_output = initial_outputs();
    Effects lazy(lazy_output);
    lazy.results[0].endpoint = xyz(3, 0, 0);
    lazy.results[1].endpoint = xyz(2, 0, 0);
    lazy.results[2].endpoint = xyz(1, 0, 0);
    lazy.results[0].auxiliary_word = 100;
    lazy.results[1].auxiliary_word = 101;
    lazy.results[2].auxiliary_word = 102;
    lazy.matches = {100, 999, 102, 0, 0};
    run(lazy_output, lazy);
    check(lazy_output.result == Bits2{0, 2} && lazy_output.auxiliary_word == 102,
          "re-read auxiliary match policy differs");
    check(occurrences(lazy, "match") == 3, "improving match words were cached");
}

void exceptional_distances_and_rays() {
    for (const auto exceptional : {0x7FC12345u, 0xFFC54321u, 0x7F800001u}) {
        auto output = initial_outputs();
        Effects effects(output);
        for (unsigned i = 0; i < 3; ++i) {
            effects.results[i].endpoint[0] = exceptional;
            effects.results[i].auxiliary_word = 100 + i;
        }
        run(output, effects);
        check(output.result == Bits2{0, 2} && is_nan(output.distance_bits), "unordered distance was rejected or tied");
        check(output.auxiliary_word == 102 && occurrences(effects, "match") == 0,
              "unordered distance did not bypass auxiliary match");
    }

    auto output = initial_outputs();
    Effects effects(output);
    effects.results[0].endpoint[0] = 0x7FC00001u;
    effects.results[1].endpoint[0] = 0x7F800000u;
    effects.results[2].endpoint[0] = 0x7F800000u;
    run(output, effects);
    check(output.result == Bits2{0, 1} && output.distance_bits == 0x7F800000u,
          "infinity after unordered best was incorrectly rejected");
    check(occurrences(effects, "match") == 1, "infinity tie or unordered distance read match word");

    for (const auto exceptional : {0x7F800000u, 0xFF800000u, 0x7F7FFFFFu}) {
        auto result = initial_outputs();
        Effects overflow(result);
        for (auto& trace : overflow.results) trace.endpoint[1] = exceptional;
        run(result, overflow);
        check(result.result == Bits2{sentinel, sentinel} && result.distance_bits == original_distance,
              "ordinary best accepted infinite distance");
        check(occurrences(overflow, "match") == 0, "infinite nonimprovement read match word");
    }

    for (const auto exceptional : {0x7FC12345u, 0x7F800001u, 0x7F800000u, 0xFF800000u}) {
        for (unsigned coordinate = 0; coordinate < 3; ++coordinate) {
            auto result = initial_outputs();
            Effects ray(result);
            ray.impact[coordinate] = exceptional;
            for (auto& trace : ray.results) trace.entity = 0xBADu;
            run(result, ray);
            check(ray.requests.size() == 3, "exceptional direction was rejected before replay/trace");
            check(ray.requests[0].ray.swept == 0, "unordered ray used CMPNEQSS semantics");
            check(result.result == Bits2{sentinel, sentinel}, "unmatched exceptional ray selected a pair");
        }
    }

    auto tiny_output = initial_outputs();
    Effects tiny(tiny_output);
    tiny.impact[0] = 1;
    run(tiny_output, tiny);
    check(tiny.requests[0].ray.delta[0] == 0x01800000u,
          "subnormal initial direction lost gradual-underflow extension");
    check(tiny.requests[0].ray.swept == 0, "underflowed ray square was marked swept");
}

void environment_and_effect_failures() {
    for (const std::size_t bad_iteration : {std::size_t{0}, std::size_t{1}}) {
        auto output = initial_outputs();
        Effects effects(output);
        effects.environments[bad_iteration] = false;
        effects.results[0].auxiliary_word = 0xA5A5u;
        bool unsupported{};
        try { fc::select_shot_pair_ordinary(output, expected_entity, effects); }
        catch (const fc::UnsupportedShotPairSelectionPath&) { unsupported = true; }
        check(unsupported, "environment mismatch became an ordinary miss");
        check(effects.requests.size() == bad_iteration, "environment mismatch called trace");
        check(effects.applications.size() == bad_iteration + 1, "environment checked before replay");
        check(output.result == original_result && output.distance_bits == original_distance,
              "unsupported path fabricated final output writes");
        check(output.auxiliary_word == (bad_iteration == 0 ? original_auxiliary : 0xA5A5u),
              "unsupported path lost earlier accepted auxiliary output");
        check(effects.events.back() == "environment", "unsupported path continued external effects");
    }

    auto baseline_output = initial_outputs();
    Effects baseline(baseline_output);
    for (unsigned i = 0; i < 3; ++i) {
        baseline.results[i].endpoint = xyz(static_cast<float>(3 - i), 0, 0);
        baseline.results[i].auxiliary_word = 100 + i;
        baseline.matches[i] = 100 + i;
    }
    run(baseline_output, baseline);
    for (std::size_t failure = 0; failure < baseline.events.size(); ++failure) {
        auto output = initial_outputs();
        Effects effects(output);
        effects.results = baseline.results;
        effects.matches = baseline.matches;
        effects.fail_index = failure;
        bool thrown{};
        try { fc::select_shot_pair_ordinary(output, expected_entity, effects); }
        catch (const CallbackFailure&) { thrown = true; }
        check(thrown, "effect failure did not propagate");
        check(effects.events.size() == failure + 1, "effect failure continued callbacks");
        check(same(output, baseline.observed_outputs[failure]), "effect failure lost or fabricated partial output writes");
        check(output.result == original_result && output.distance_bits == original_distance,
              "effect failure finalized incomplete selection");
    }

    auto failed_output = initial_outputs();
    Effects failed(failed_output);
    failed.apply_hook = [](Effects& effect) {
        effect.origin = xyz(111, 222, 333);
        throw CallbackFailure{};
    };
    bool threw{};
    try { fc::select_shot_pair_ordinary(failed_output, expected_entity, failed); }
    catch (const CallbackFailure&) { threw = true; }
    check(threw && failed.origin == xyz(111, 222, 333), "replay failure fabricated target-state restoration");
    check(same(failed_output, initial_outputs()), "failed first replay wrote caller outputs");
}

} // namespace

int main() {
    SupportedControls controls;
    try {
        check((_mm_getcsr() & 0xFFC0u) == 0x1F80u, "unsupported test FP controls");
        raw_flag_gate_and_pair_order();
        exact_effect_order_and_ray_fields();
        threshold_and_selection_boundaries();
        finite_rounding_grouping_regressions();
        replay_and_trace_mutations();
        exceptional_distances_and_rays();
        environment_and_effect_failures();
        std::cout << "shot pair selection: " << checks << " checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "shot pair selection failure: " << error.what() << '\n';
        return 1;
    }
}
