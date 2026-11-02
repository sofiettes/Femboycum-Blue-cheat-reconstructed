#include "fc/point_scalar.hpp"

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <xmmintrin.h>

namespace {
using namespace fc::point_scalar_detail;
using Context = fc::PointScalarContext;
using Token = fc::PointScalarToken;
using Bits2 = fc::PointScalarBits2;
using Bits3 = fc::PointScalarBits3;
using Target = fc::PointScalarTarget;
using Trace = fc::PointScalarTraceBytes;
constexpr Token data_token = 0x100000u, surface_token = 0x200000u,
                entity_token = 0x300000u, filter_token = 0x400000u;
constexpr std::uint32_t failure = 0xBF800000u;
unsigned checks{};

void check(bool value, const char* reason) {
    if (!value) throw std::runtime_error(reason);
    ++checks;
}
std::uint32_t bits(float value) { return std::bit_cast<std::uint32_t>(value); }
Bits3 xyz(float x, float y, float z) { return {bits(x), bits(y), bits(z)}; }
void trace_store(Trace& trace, std::size_t offset, std::uint32_t value) {
    for (unsigned i = 0; i < 4; ++i) trace[offset + i] = static_cast<std::uint8_t>(value >> (8 * i));
}
Trace trace(Bits3 endpoint, float fraction, Token entity, std::uint32_t contents = 0x40000000u) {
    Trace result{};
    for (unsigned i = 0; i < 3; ++i) trace_store(result, 0xC + 4 * i, endpoint[i]);
    trace_store(result, 0x2C, bits(fraction));
    trace_store(result, 0x30, contents);
    trace_store(result, 0x40, 0x0000FFFEu);
    trace_store(result, 0x44, 7);
    trace_store(result, 0x4C, entity);
    return result;
}
Context context() {
    Context value{};
    store(value, 4, entity_token);
    store(value, 8, data_token);
    value[0x18] = 1;
    value[0x1B] = 1;
    store(value, 0x24, bits(1.0f));
    store_vector(value, 0x38, xyz(1, 0, 0));
    return value;
}
struct CallbackFailure {};
struct SupportedControls {
    unsigned saved{_mm_getcsr()};
    SupportedControls() { _mm_setcsr((saved | 0x1F80u) & ~(0x6000u | 0x8000u | 0x40u | 0x3Fu)); }
    ~SupportedControls() { _mm_setcsr(saved); }
};

struct Effects final : fc::PointScalarEffects {
    Context& state;
    std::map<std::pair<Token, std::uint32_t>, std::uint32_t> fields;
    std::vector<std::string> events;
    std::vector<Context> snapshots;
    std::size_t fail_index{std::numeric_limits<std::size_t>::max()};
    std::vector<Trace> primary{trace(xyz(50, 0, 0), 0.5f, entity_token)};
    Trace no_target{trace(xyz(30, 0, 0), 0.3f, entity_token)};
    Trace actor{trace(xyz(20, 0, 0), 0.1f, entity_token)};
    std::vector<std::uint32_t> factors{bits(0.5f)};
    std::vector<bool> gate_values{false};
    std::size_t primary_count{}, pow_count{}, gate_count{}, loss_count{};
    std::vector<Bits3> primary_ends, no_target_ends;
    std::vector<std::uint32_t> primary_masks, no_target_masks;
    std::vector<Token> filters, actor_entities;
    std::vector<fc::PointScalarActorRay> rays;
    std::vector<std::uint32_t> actor_masks;
    std::vector<std::pair<double, double>> powers;
    std::vector<std::pair<std::uint32_t, std::uint32_t>> gate_distances;
    std::vector<Target> gate_targets;
    std::vector<Bits3> gate_ends, gate_origins;
    std::vector<std::int32_t> surface_indices;
    std::int32_t index{2}, maximum{64};
    Token surface{surface_token};
    std::uint32_t bounds{0x100}, origin{0x200};
    bool surface_environment{true}, actor_environment{true}, loss_result{};
    std::uint32_t factor_result{bits(2.0f)}, adjust_result{bits(77.0f)};
    std::vector<std::array<std::uint32_t, 4>> factor_calls, adjust_calls;
    std::function<void(Effects&, Bits3&)> primary_hook;
    std::function<void(Effects&)> pow_hook, actor_hook, factor_hook, bounds_hook;
    std::function<bool(Effects&)> loss_hook;
    std::function<void(Effects&, Bits3&, Bits3&)> gate_hook;

    explicit Effects(Context& value) : state(value) {
        fields[{data_token, 0xF0}] = 100;
        fields[{data_token, 0x10C}] = bits(100.0f);
        fields[{data_token, 0x110}] = bits(0.98f);
        fields[{data_token, 0x100}] = bits(2.0f);
        fields[{data_token, 0xF4}] = bits(2.0f);
        fields[{data_token, 0xF8}] = bits(0.5f);
        fields[{surface_token, 0x58}] = bits(1.0f);
        for (const auto offset : {0x108u, 0x10Cu, 0x110u, 0x114u, 0x118u, 0x11Cu})
            fields[{entity_token, offset}] = 0;
        center(xyz(50, 10, 0));
    }
    void center(const Bits3& value) {
        for (unsigned i = 0; i < 3; ++i) fields[{entity_token, 0x200u + 4u * i}] = value[i];
    }
    void step(const std::string& value) {
        const auto position = events.size();
        events.push_back(value);
        snapshots.push_back(state);
        if (position == fail_index) throw CallbackFailure{};
    }
    static std::string name(const char* prefix, Token object, std::uint32_t offset) {
        return std::string(prefix) + std::to_string(object) + ":" + std::to_string(offset);
    }
    std::uint32_t read_word(Token object, std::uint32_t offset) override {
        step(name("word:", object, offset));
        return fields.at({object, offset});
    }
    Bits2 read_pair(Token object, std::uint32_t offset) override {
        step(name("pair:", object, offset));
        return {fields.at({object, offset}), fields.at({object, offset + 4})};
    }
    void install(const Trace& value) {
        for (std::size_t i = 0; i < value.size(); ++i) state[0x44 + i] = value[i];
    }
    void trace_primary(Context&, Bits3& end, std::uint32_t mask, Token filter) override {
        step("primary");
        primary_ends.push_back(end); primary_masks.push_back(mask); filters.push_back(filter);
        const auto i = primary_count++;
        install(primary[i < primary.size() ? i : primary.size() - 1]);
        if (primary_hook) primary_hook(*this, end);
    }
    void trace_without_target(Context&, Bits3& end, std::uint32_t mask, Token filter) override {
        step("no_target"); no_target_ends.push_back(end); no_target_masks.push_back(mask);
        check(filter == word(state, 0xD4), "no-target trace filter differs");
        install(no_target);
    }
    std::int32_t entity_index(Token entity) override {
        step("index"); check(entity == entity_token, "entity query used an unobserved token"); return index;
    }
    std::int32_t maximum_entity_index() override { step("maximum"); return maximum; }
    bool target_gate(Context&, Bits3& saved, Bits3& end, std::uint32_t accumulated,
                     std::uint32_t remaining, const Target& target) override {
        step("gate");
        gate_distances.emplace_back(accumulated, remaining);
        gate_targets.push_back(target); gate_ends.push_back(end); gate_origins.push_back(saved);
        const auto i = gate_count++;
        if (gate_hook) gate_hook(*this, saved, end);
        return gate_values[i < gate_values.size() ? i : gate_values.size() - 1];
    }
    std::uint32_t pow_return_bits(double base, double exponent) override {
        step("pow"); powers.emplace_back(base, exponent);
        const auto i = pow_count++;
        if (pow_hook) pow_hook(*this);
        return factors[i < factors.size() ? i : factors.size() - 1];
    }
    bool environment_matches(fc::PointScalarEnvironment stage) override {
        if (stage == fc::PointScalarEnvironment::SurfaceLookup) { step("surface_env"); return surface_environment; }
        step("actor_env"); return actor_environment;
    }
    Token surface_data(std::int32_t value) override { step("surface"); surface_indices.push_back(value); return surface; }
    bool apply_loss(Context&, Token value) override {
        step("loss"); ++loss_count;
        check(value == surface_token, "loss received another surface token");
        return loss_hook ? loss_hook(*this) : loss_result;
    }
    std::uint32_t bounds_offset() override { step("bounds"); if (bounds_hook) bounds_hook(*this); return bounds; }
    std::uint32_t origin_offset() override { step("origin"); return origin; }
    Trace trace_actor(const fc::PointScalarActorRay& ray, std::uint32_t mask, Token entity) override {
        step("actor"); rays.push_back(ray); actor_masks.push_back(mask); actor_entities.push_back(entity);
        if (actor_hook) actor_hook(*this);
        return actor;
    }
    std::uint32_t factor_return_bits(Token entity, std::uint32_t kind, std::uint32_t scalar_c) override {
        step("factor"); factor_calls.push_back({entity, kind, scalar_c, 0});
        if (factor_hook) factor_hook(*this);
        return factor_result;
    }
    std::uint32_t adjust_return_bits(Token entity, std::uint32_t product,
                                     std::uint32_t scalar_b, std::uint32_t kind) override {
        step("adjust"); adjust_calls.push_back({entity, product, scalar_b, kind}); return adjust_result;
    }
};

std::size_t occurrences(const Effects& effects, const std::string& wanted) {
    std::size_t count{};
    for (const auto& value : effects.events) if (value == wanted) ++count;
    return count;
}
std::uint32_t run(Context& state, Effects& effects, const Target& target = {1, 2, 3, 0xAABBCC01u}) {
    const auto controls = _mm_getcsr() & ~0x3Fu;
    const auto value = fc::calculate_point_scalar_ordinary(state, filter_token, target, effects);
    check((_mm_getcsr() & ~0x3Fu) == controls, "scalar changed FP controls");
    return value;
}

void entry_direct_and_argument_order() {
    auto state = context(); Effects effects(state);
    check(run(state, effects) == bits(50.0f), "direct entity success scalar differs");
    check(word(state, 0x10) == 4 && word(state, 0x14) == 1 && word(state, 0xD4) == filter_token,
          "entry/ring writes differ");
    check(vector(state, 0x98) == xyz(50, 0, 0), "direct endpoint ring copy differs");
    check(effects.primary_ends == std::vector<Bits3>{xyz(100, 0, 0)} &&
          effects.primary_masks == std::vector<std::uint32_t>{0x0600400Bu}, "primary endpoint/mask differs");
    check(effects.powers.size() == 1 && effects.powers[0].first == static_cast<double>(0.98f) &&
          effects.powers[0].second == static_cast<double>(0.1f), "pow inputs were not rounded and widened independently");
    check(effects.events == std::vector<std::string>{
        Effects::name("word:", data_token, 0xF0), Effects::name("word:", data_token, 0x10C),
        "primary", "index", "maximum", Effects::name("word:", data_token, 0x110), "pow"},
          "direct effect order differs");

    for (const auto initial : {0u, 0x80000000u}) {
        auto blocked = context(); Effects low(blocked); low.fields[{data_token, 0xF0}] = initial;
        check(run(blocked, low) == failure && low.primary_count == 0, "minimum gate did not reject signed initial scalar");
        check(low.events.size() == 2 && word(blocked, 0x20) == bits(static_cast<float>(std::bit_cast<std::int32_t>(initial))),
              "minimum gate skipped range read or retained old scalar");
    }
    auto unordered = context(); Effects nan(unordered); store(unordered, 0x24, 0x7FC12345u);
    check(run(unordered, nan) == bits(50.0f), "MAXSS threshold unordered did not choose second operand1");
}

void gates_rereads_and_ring_wrap() {
    for (const auto index : {0, -1, 65}) {
        auto state = context(); Effects effects(state); effects.index = index; effects.gate_values = {true};
        effects.gate_hook = [](Effects& e, Bits3&, Bits3&) { store(e.state, 0x20, bits(42.0f)); };
        check(run(state, effects) == bits(42.0f) && effects.pow_count == 0,
              "target-gate success did not return externally updated scalar before pow");
        check(occurrences(effects, "maximum") == (index > 0 ? 1u : 0u), "entity maximum query was not lazy");
        check(effects.gate_targets[0] == Target{1, 2, 3, 0xAABBCC01u} &&
              effects.gate_distances[0] == std::pair{bits(0.0f), bits(100.0f)}, "gate arguments differ");
    }
    auto state = context(); Effects effects(state);
    effects.primary_hook = [](Effects& e, Bits3&) { store(e.state, 0x14, 0xFFFFFFFFu); };
    effects.pow_hook = [](Effects& e) {
        store(e.state, 0x14, 123); store(e.state, 0x20, bits(80.0f)); store(e.state, 8, 0x999999u);
    };
    check(run(state, effects) == bits(40.0f), "scalar was not re-read after pow callback");
    check(word(state, 0x14) == 0 && vector(state, 0x8C) == xyz(50, 0, 0),
          "signed modulo5/cached counter/wrapping increment differs");

    for (unsigned flags = 0; flags < 8; ++flags) {
        auto sample = context(); Effects policy(sample);
        sample[0x1A] = (flags & 1u) != 0 ? 0x80 : 0;
        sample[0x1B] = (flags & 2u) != 0 ? 0x80 : 0;
        store(sample, 0xC, (flags & 4u) != 0 ? 0x1Fu : 0u);
        const bool adjust = (flags & 7u) == 1;
        check(run(sample, policy) == bits(adjust ? 77.0f : 50.0f), "optional adjustment gate differs");
        check(policy.factor_calls.size() == (adjust ? 1u : 0u) &&
              policy.adjust_calls.size() == (adjust ? 1u : 0u), "factor/adjustment calls were eager");
        if (adjust) {
            check(policy.factor_calls[0] == std::array<std::uint32_t, 4>{entity_token, 7, bits(2.0f), 0},
                  "factor actor/kind/scalarC differs");
            check(policy.adjust_calls[0] == std::array<std::uint32_t, 4>{entity_token, bits(100.0f), bits(0.5f), 7},
                  "adjustment product/scalarB differs");
        }
    }
}

void loss_loop_and_remaining_recurrence() {
    auto state = context(); Effects effects(state);
    effects.primary = {trace(xyz(25, 0, 0), 0.25f, 0), trace(xyz(67.5f, 0, 0), 0.5f, 0),
                       trace(xyz(80, 0, 0), 0.8f, entity_token)};
    effects.loss_hook = [](Effects& e) {
        const auto value = std::bit_cast<float>(word(e.state, 0x20));
        store(e.state, 0x20, bits(value - 5.0f));
        store_vector(e.state, 0x2C, xyz(e.loss_count == 1 ? 30.0f : 70.0f, 0, 0));
        store(e.state, 0x10, word(e.state, 0x10) - 1u);
        return true;
    };
    check(run(state, effects) == bits(8.75f), "connected multi-exit attenuation/loss result differs");
    check(effects.primary_ends == std::vector<Bits3>{xyz(100, 0, 0), xyz(105, 0, 0), xyz(82.5f, 0, 0)},
          "remaining range was reset from original instead of retained recurrence");
    check(effects.gate_distances == std::vector<std::pair<std::uint32_t, std::uint32_t>>{
              {bits(0.0f), bits(100.0f)}, {bits(25.0f), bits(75.0f)}}, "accumulated/range gate recurrence differs");
    check(effects.powers.size() == 3 && effects.powers[1].second == static_cast<double>(0.125f),
          "attenuation used segment distance instead of accumulated distance");
    check(effects.surface_indices == std::vector<std::int32_t>{-2, -2}, "surface index was not sign-extended");
    check(vector(state, 0x98) == xyz(25, 0, 0) && vector(state, 0xA4) == xyz(67.5f, 0, 0) &&
          vector(state, 0xB0) == xyz(80, 0, 0) && word(state, 0x14) == 3, "per-pass endpoint ring writes differ");

    auto terminal = context(); Effects stop(terminal);
    stop.primary = {trace(xyz(10, 0, 0), 0.5f, 0)};
    stop.loss_hook = [](Effects& e) { store(e.state, 0x20, bits(-0.25f)); return false; };
    check(run(terminal, stop) == failure && word(terminal, 0x20) == bits(-0.25f),
          "failed loss restored earlier scalar mutation");
    terminal = context(); Effects after_loss(terminal); after_loss.primary = stop.primary;
    terminal[0x19] = 0x80; after_loss.loss_result = true;
    check(run(terminal, after_loss) == bits(50.0f) && after_loss.primary_count == 1,
          "stop-after-loss byte was normalized or ignored");
}

void distance_stop_and_lazy_surface_policy() {
    for (const auto limit : {bits(54.0f), bits(54.000003814697265625f), 0x7FC12345u, bits(-0.0f)}) {
        auto state = context(); Effects effects(state);
        effects.primary = {trace(xyz(50, 0, 0), 0.5f, 0)}; store(state, 0x28, limit);
        const bool stops = limit == bits(54.0f);
        check(run(state, effects) == (stops ? bits(50.0f) : failure), "distance-stop strict or unordered boundary differs");
        check(effects.surface_indices.size() == (stops ? 0u : 1u), "distance-stop surface read was not lazy");
    }
    for (const auto penetration : {bits(2.0f), bits(0.0f), 0x7FC12345u}) {
        auto state = context(); Effects effects(state);
        effects.fields[{data_token, 0x10C}] = bits(10000.0f);
        effects.fields[{data_token, 0x100}] = penetration;
        effects.primary = {trace(xyz(5000, 0, 0), 0.5f, 0)};
        effects.loss_hook = [penetration](Effects& e) {
            check(word(e.state, 0x10) == (penetration == bits(0.0f) ? 4u : 0u),
                  "long-range penetration zero/unordered gate differs");
            return false;
        };
        check(run(state, effects) == failure, "failed range-policy loss was accepted");
        check(occurrences(effects, Effects::name("word:", surface_token, 0x58)) ==
              (penetration == bits(0.0f) ? 1u : 0u), "range-policy coefficient read was eager");
    }
    auto state = context(); Effects effects(state);
    effects.primary = {trace(xyz(50, 0, 0), 0.5f, 0)}; effects.surface = 0;
    check(run(state, effects) == failure && effects.loss_count == 0 && word(state, 0x20) == bits(50.0f),
          "null surface did not preserve attenuated scalar");

    auto rounded = context(); Effects grouping(rounded);
    grouping.primary = {trace({0xC0339FD5u, 0x3FD35E45u, 0x4014AAD9u}, 0.5f, 0)};
    store(rounded, 0x28, 0x41000001u);
    // Native z²+(x²+y²) gives distance40800002 and +4 gives41000001.
    // Reassociation x²+(y²+z²) gives40800001; after +4 it rounds to41000000.
    check(run(rounded, grouping) == bits(50.0f) && grouping.surface_indices.empty(),
          "distance-stop grouping was reassociated across its finite binary32 boundary");
}

void exceptional_scalar_and_adjustment_caches() {
    for (const auto factor : {0u, 0xBF800000u, 0x7F800000u, 0x7FC12345u}) {
        auto direct = context(); Effects hit(direct); hit.factors = {factor};
        const auto result = run(direct, hit);
        if (factor == 0x7FC12345u)
            check((result & 0x7F800000u) == 0x7F800000u && (result & 0x7FFFFFu) != 0,
                  "direct success applied an invented NaN rejection");
        else check(result == (factor == 0u ? 0u : factor == 0xBF800000u ? bits(-100.0f) : 0x7F800000u),
                   "direct success added an invented post-attenuation minimum gate");
        auto continuing = context(); Effects pass(continuing);
        pass.primary = {trace(xyz(50, 0, 0), 0.5f, 0)}; pass.factors = {factor};
        check(run(continuing, pass) == failure, "continuing scalar path with failed loss returned success");
        check(pass.surface_indices.size() == ((factor == 0u || factor == 0xBF800000u) ? 0u : 1u),
              "continuing threshold NaN/negative branch differs");
    }
    auto infinite = context(); Effects nonfinite(infinite);
    nonfinite.fields[{data_token, 0x10C}] = 0x7F800000u;
    nonfinite.primary = {trace(xyz(0, 0, 0), 0.0f, entity_token)};
    check(run(infinite, nonfinite) == bits(50.0f), "nonfinite geometry was rejected before explicit backend result");
    const auto exponent = std::bit_cast<std::uint64_t>(nonfinite.powers[0].second);
    check((exponent & 0x7FF0000000000000ull) == 0x7FF0000000000000ull &&
          (exponent & 0xFFFFFFFFFFFFFull) != 0, "inf*zero accumulated exponent was not forwarded as NaN");

    auto cached = context(); cached[0x1A] = 1; cached[0x1B] = 0; Effects mutation(cached);
    mutation.pow_hook = [](Effects& e) { store(e.state, 8, 0x999999u); store(e.state, 0x20, bits(80.0f)); };
    mutation.factor_hook = [](Effects& e) {
        e.fields[{data_token, 0xF8}] = bits(3.0f);
        store(e.state, 0x88, 100); store(e.state, 0x20, bits(999.0f));
    };
    check(run(cached, mutation) == bits(77.0f) &&
          mutation.adjust_calls[0] == std::array<std::uint32_t, 4>{entity_token, bits(80.0f), bits(0.5f), 7},
          "optional adjustment lost cached actor/data/kind/scalarB or re-read scalar after factor");
}

void alternate_actor_geometry_and_copy() {
    auto state = context(); state[0x1B] = 0; Effects effects(state);
    effects.primary = {trace(xyz(50, 0, 0), 0.5f, 0, 0)};
    check(run(state, effects) == bits(50.0f), "alternate actor trace was not selected");
    check(effects.rays.size() == 1 && effects.rays[0].start == xyz(0, 0, 0) &&
          effects.rays[0].delta == xyz(140, 0, 0), "alternate ray did not extend cached endpoint by40");
    check(effects.rays[0].swept == 1 && effects.rays[0].is_ray == 1 &&
          effects.rays[0].start_offset == Bits3{} && effects.rays[0].extents == Bits3{} &&
          effects.rays[0].transform_token == 0, "alternate ray initialization differs");
    check(effects.actor_masks[0] == 0x4600400Bu && effects.actor_entities[0] == entity_token,
          "alternate actor mask/entity differs");
    bool copied = true;
    for (std::size_t i = 0; i < effects.actor.size(); ++i) copied = copied && state[0x44 + i] == effects.actor[i];
    check(copied, "alternate result did not copy all observed trace bytes");
    const std::vector<std::string> property_order{"bounds", Effects::name("word:", entity_token, 0x11C),
        Effects::name("word:", entity_token, 0x110), Effects::name("pair:", entity_token, 0x108),
        Effects::name("pair:", entity_token, 0x114), "origin", Effects::name("word:", entity_token, 0x208),
        Effects::name("pair:", entity_token, 0x200), "actor_env", "actor"};
    auto begin = effects.events.begin();
    while (begin != effects.events.end() && *begin != "bounds") ++begin;
    check(begin != effects.events.end() && std::vector<std::string>(begin, begin + property_order.size()) == property_order,
          "alternate cache/property/trace effect order differs");

    for (const auto center : {xyz(50, 0, 0), xyz(50, 60, 0), xyz(50, 61, 0),
                              xyz(-1, 0, 0), xyz(141, 0, 0), xyz(140, 0, 0), Bits3{bits(50), 0x7FC12345u, 0}}) {
        auto sample = context(); sample[0x1B] = 0; Effects policy(sample);
        policy.primary = effects.primary; policy.center(center); policy.gate_values = {true};
        const bool allowed = center == xyz(50, 0, 0) || center == xyz(50, 60, 0) || center == xyz(140, 0, 0);
        run(sample, policy);
        check(policy.rays.size() == (allowed ? 1u : 0u), "alternate segment side/radius/unordered gate differs");
    }
    for (const auto fraction : {bits(0.0f), bits(-0.0f), 0x7FC12345u}) {
        auto sample = context(); sample[0x1B] = 0; Effects tie(sample);
        tie.primary = {trace(xyz(0, 0, 0), 0.5f, 0, 0)}; trace_store(tie.actor, 0x2C, fraction);
        tie.gate_values = {true};
        check(run(sample, tie) == bits(100.0f) && word(sample, 0x90) == 0,
              "alternate equal/unordered fraction replaced original trace");
    }

    auto absent = context(); absent[0x1B] = 0; store(absent, 4, 0); Effects no_target(absent);
    no_target.primary = {trace(xyz(10, 0, 0), 0.5f, 0, 0)};
    check(run(absent, no_target) == bits(50.0f) && no_target.no_target_ends == std::vector<Bits3>{xyz(140, 0, 0)},
          "targetless alternate4136F1D0 path differs");
    check(no_target.rays.empty() && occurrences(no_target, "bounds") == 0, "targetless path read actor properties");
}

void alternate_coordinate_cache_and_degenerate_cases() {
    for (unsigned axis = 0; axis < 3; ++axis) {
        auto state = context(); state[0x1B] = 0; Effects effects(state);
        Bits3 direction{}, hit{}, selected{}, center{};
        direction[axis] = bits(1.0f); hit[axis] = bits(50.0f); selected[axis] = bits(20.0f);
        center[axis] = bits(50.0f); center[(axis + 1) % 3] = bits(10.0f);
        store_vector(state, 0x38, direction); effects.center(center);
        effects.primary = {trace(hit, 0.5f, 0, 0)}; effects.actor = trace(selected, 0.1f, entity_token);
        check(run(state, effects) == bits(50.0f) && effects.rays.size() == 1,
              "alternate coordinate permutation lost selected trace");
        Bits3 delta{}; delta[axis] = bits(140.0f);
        check(effects.rays[0].delta == delta, "alternate coordinate permutation mixed ray lanes");
    }
    auto mixed_state = context(); mixed_state[0x1B] = 0; Effects mixed(mixed_state);
    store_vector(mixed_state, 0x38, xyz(1, 2, 3));
    mixed.primary = {trace(xyz(50, 100, 150), 0.5f, 0, 0)};
    mixed.actor = trace(xyz(20, 40, 60), 0.1f, entity_token); mixed.center(xyz(37, 69, 105));
    check(run(mixed_state, mixed) == bits(50.0f) && mixed.rays.size() == 1 &&
          mixed.rays[0].delta == xyz(140, 280, 420), "mixed xyz alternate geometry differs");

    auto cached_state = context(); cached_state[0x1B] = 0; Effects cached(cached_state);
    cached.primary = {trace(xyz(50, 0, 0), 0.5f, 0, 0)};
    cached.actor = trace(xyz(20, 0, 0), 0.5f, entity_token);
    cached.gate_values = {true};
    cached.bounds_hook = [](Effects& e) {
        store_vector(e.state, 0x50, xyz(999, 999, 999));
        store_vector(e.state, 0x2C, xyz(1, 0, 0));
    };
    check(run(cached_state, cached) == bits(100.0f) && word(cached_state, 0x90) == 0 &&
          vector(cached_state, 0x50) == xyz(999, 999, 999), "actor replacement ratio used fields re-read after properties");
    check(cached.rays.size() == 1 && cached.rays[0].start == xyz(0, 0, 0) &&
          cached.rays[0].delta == xyz(140, 0, 0), "actor ray was rebuilt after property side effects");

    auto fresh_state = context(); fresh_state[0x1B] = 0; Effects fresh(fresh_state);
    fresh.primary = {trace(xyz(50, 0, 0), 0.5f, 0, 0)};
    fresh.primary_hook = [](Effects& e, Bits3& end) {
        end = xyz(999, 999, 999);
        store_vector(e.state, 0x2C, xyz(1, 2, 3));
        store_vector(e.state, 0x38, xyz(2, 3, 4));
    };
    fresh.center(xyz(90, 60, 80));
    check(run(fresh_state, fresh) == bits(50.0f) && fresh.rays.size() == 1 &&
          fresh.rays[0].start == xyz(1, 2, 3) && fresh.rays[0].delta == xyz(179, 118, 157),
          "alternate path ignored live direction/origin or used modified end-pointer instead of cached SSE end");

    auto targetless_state = context(); targetless_state[0x1B] = 0; store(targetless_state, 4, 0);
    Effects targetless(targetless_state); targetless.primary = {trace(xyz(50, 0, 0), 0.5f, 0, 0)};
    targetless.no_target = trace(xyz(10, 0, 0), 0.2f, 0); targetless.gate_values = {true};
    targetless.primary_hook = [](Effects& e, Bits3& end) {
        end = xyz(999, 999, 999); store_vector(e.state, 0x38, xyz(3, 4, 5));
    };
    check(run(targetless_state, targetless) == bits(100.0f) &&
          targetless.no_target_ends == std::vector<Bits3>{xyz(220, 160, 200)} &&
          targetless.gate_ends == std::vector<Bits3>{xyz(999, 999, 999)},
          "targetless trace conflated mutable endpoint argument with its cached SSE copy");

    auto zero_state = context(); zero_state[0x1B] = 0; Effects zero(zero_state);
    zero.fields[{data_token, 0x10C}] = bits(-40.0f);
    zero.primary = {trace(xyz(0, 0, 0), 0.5f, 0, 0)}; zero.center(xyz(0, 0, 0)); zero.gate_values = {true};
    check(run(zero_state, zero) == bits(100.0f) && zero.rays.size() == 1 && zero.rays[0].swept == 0 &&
          word(zero_state, 0x90) == 0, "zero-length alternate estimate was shortcut or NaN replacement accepted");
}

void unsupported_and_partial_failures() {
    auto initial = context(); store(initial, 8, 0); store(initial, 0x20, 0x12345678u); Effects invalid(initial);
    bool caught{};
    try { run(initial, invalid); } catch (const fc::UnsupportedPointScalarPath&) { caught = true; }
    check(caught && word(initial, 0x10) == 4 && word(initial, 0x14) == 0 &&
          word(initial, 0xD4) == filter_token && word(initial, 0x20) == 0x12345678u,
          "unsupported initial object lost prior entry writes");
    auto no_bounds = context(); no_bounds[0x1B] = 0; Effects cache(no_bounds); cache.bounds = 0;
    cache.primary = {trace(xyz(50, 0, 0), 0.5f, 0, 0)};
    caught = false;
    try { run(no_bounds, cache); } catch (const fc::UnsupportedPointScalarPath&) { caught = true; }
    check(caught && cache.rays.empty() && cache.events.back() == "bounds", "uninitialized bounds became default geometry");

    for (const bool actor_stage : {false, true}) {
        auto state = context(); Effects effects(state);
        effects.primary = {trace(xyz(50, 0, 0), 0.5f, 0, 0)};
        if (actor_stage) { state[0x1B] = 0; effects.actor_environment = false; }
        else effects.surface_environment = false;
        caught = false;
        try { run(state, effects); } catch (const fc::UnsupportedPointScalarPath&) { caught = true; }
        check(caught && word(state, 0x20) == bits(actor_stage ? 100.0f : 50.0f),
              "unsupported environment lost or fabricated preceding scalar writes");
        check(effects.events.back() == (actor_stage ? "actor_env" : "surface_env"), "unsupported environment continued callbacks");
    }

    auto baseline_state = context(); baseline_state[0x1B] = 0; Effects baseline(baseline_state);
    baseline.primary = {trace(xyz(50, 0, 0), 0.5f, 0, 0)}; run(baseline_state, baseline);
    for (std::size_t failure_index = 0; failure_index < baseline.events.size(); ++failure_index) {
        auto state = context(); state[0x1B] = 0; Effects effects(state);
        effects.primary = baseline.primary; effects.fail_index = failure_index;
        bool failed{};
        try { run(state, effects); } catch (const CallbackFailure&) { failed = true; }
        check(failed && effects.events.size() == failure_index + 1, "effect failure was swallowed or continued");
        check(state == baseline.snapshots[failure_index], "effect failure changed native partial-write timing");
    }
}

} // namespace

int main() {
    SupportedControls controls;
    try {
        check((_mm_getcsr() & 0xFFC0u) == 0x1F80u, "unsupported FP test controls");
        entry_direct_and_argument_order(); gates_rereads_and_ring_wrap();
        loss_loop_and_remaining_recurrence(); distance_stop_and_lazy_surface_policy();
        exceptional_scalar_and_adjustment_caches();
        alternate_actor_geometry_and_copy(); alternate_coordinate_cache_and_degenerate_cases();
        unsupported_and_partial_failures();
        std::cout << "point scalar: " << checks << " checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "point scalar failure: " << error.what() << '\n'; return 1;
    }
}
