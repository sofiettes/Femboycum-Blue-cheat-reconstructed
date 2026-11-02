#include "fc/point_scalar_loss.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cfenv>
#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
unsigned checks{};
void check(bool value, const char* why) { ++checks; if (!value) throw std::runtime_error(why); }
using Context = fc::PointScalarContext;
using Trace = fc::PointScalarLossExitTrace;
using Request = fc::PointScalarLossExitRequest;
using Token = fc::PointScalarToken;
using Stage = fc::PointScalarLossEnvironment;
using Vector = fc::PointScalarBits3;
using fc::point_scalar_detail::word;
using fc::point_scalar_detail::store;
using fc::point_scalar_detail::vector;
using fc::point_scalar_detail::store_vector;
std::uint32_t bits(float value) { return std::bit_cast<std::uint32_t>(value); }
Vector xyz(float x, float y, float z) { return {bits(x), bits(y), bits(z)}; }
struct Failure {};
Context context() {
    Context value{};
    store(value, 0, 0x100000u); store(value, 8, 0x200000u); store(value, 0x10, 4);
    store(value, 0x20, bits(100)); store(value, 0x90, 0x300000u);
    store_vector(value, 0x2C, xyz(99, 98, 97)); store_vector(value, 0x38, xyz(1, 0, 0));
    return value;
}
std::string stage_name(Stage stage) { return "env" + std::to_string(static_cast<unsigned>(stage)); }
struct Effects final : fc::PointScalarLossEffects {
    Context& state;
    std::vector<std::string> trace;
    std::vector<std::uint32_t> penetrations{bits(3)}, convars{0}, secondary_values{bits(2)};
    std::size_t penetration_reads{}, convar_reads{}, secondary_reads{}, actor_reads{};
    std::vector<Token> weapons;
    std::vector<bool> actor_results{false};
    std::vector<std::pair<Token, Token>> actor_inputs;
    std::uint16_t first_material{}, next_material{};
    std::uint32_t first_modifier{bits(1)}, next_modifier{bits(1)};
    Token second_convar{0x400000u}, surface_result{20};
    std::array<bool, 4> environments{true, true, true, true};
    bool found{true}, write_endpoint{true}, write_index{true};
    Vector endpoint{xyz(1, 2, 3)};
    std::int16_t index{-7}; std::int32_t received_index{12345};
    std::uint32_t contents_value{0x0600400Bu}; Vector contents_point{};
    std::vector<Request> requests; std::vector<Trace> incoming_outputs;
    std::function<void(Effects&, const std::string&)> hook;
    std::function<void(Effects&, Trace&)> exit_hook;
    std::size_t fail_index{std::numeric_limits<std::size_t>::max()};
    explicit Effects(Context& value) : state(value) {}
    void event(const std::string& name) {
        const auto position = trace.size(); trace.push_back(name);
        if (hook) hook(*this, name);
        if (position == fail_index) throw Failure{};
    }
    template<class T> static T next(const std::vector<T>& values, std::size_t& cursor) {
        const auto i = cursor++; return values[i < values.size() ? i : values.size() - 1];
    }
    std::uint32_t penetration_bits(Token weapon) override {
        event("penetration"); weapons.push_back(weapon); return next(penetrations, penetration_reads);
    }
    std::uint16_t surface_material(Token surface) override {
        event(surface == 10 ? "material_first" : "material_next");
        check(surface == 10 || surface == surface_result, "unexpected surface token");
        return surface == 10 ? first_material : next_material;
    }
    std::uint32_t surface_modifier_bits(Token surface) override {
        event(surface == 10 ? "modifier_first" : "modifier_next");
        return surface == 10 ? first_modifier : next_modifier;
    }
    bool actor_matches(Token actor, Token traced) override {
        event("actor"); actor_inputs.emplace_back(actor, traced); return next(actor_results, actor_reads);
    }
    bool environment_matches(Stage stage) override { event(stage_name(stage)); return environments[static_cast<unsigned>(stage)]; }
    std::uint32_t material_convar_bits() override { event("convar"); return next(convars, convar_reads); }
    Token secondary_convar() override { event("secondary"); return second_convar; }
    std::uint32_t secondary_convar_bits(Token token) override {
        event("secondary_value"); check(token == second_convar, "secondary token was replaced");
        return next(secondary_values, secondary_reads);
    }
    bool find_exit(Context& actual, const Request& request, Trace& output) override {
        check(&actual == &state, "loss passed a copied context");
        requests.push_back(request); incoming_outputs.push_back(output); event("find_exit");
        if (write_endpoint) output.endpoint = endpoint;
        if (write_index) output.surface_index = index;
        if (exit_hook) exit_hook(*this, output);
        return found;
    }
    std::uint32_t point_contents(const Vector& point, std::uint32_t mask, Token entity) override {
        event("contents"); check(mask == 0x0600400Bu && entity == 0, "contents fallback arguments differ");
        contents_point = point; return contents_value;
    }
    Token exit_surface(std::int32_t signed_index) override { event("surface_lookup"); received_index = signed_index; return surface_result; }
};
std::size_t occurrences(const Effects& effects, const std::string& name) {
    return static_cast<std::size_t>(std::count(effects.trace.begin(), effects.trace.end(), name));
}
bool run(Context& state, Effects& effects, Token surface = 10,
         std::optional<std::int16_t> seed = std::nullopt) {
    return fc::apply_point_scalar_loss_ordinary(state, surface, effects, seed);
}

void early_gates_and_signed_counts() {
    for (const auto p : {bits(0), bits(-0.0f), bits(-1), 0xFF800000u}) {
        auto state = context(); const auto before = state; Effects effects(state); effects.penetrations = {p};
        check(!run(state, effects) && state == before && effects.trace == std::vector<std::string>{"penetration"},
            "ordered nonpositive initial penetration did not return before surface/count");
    }
    auto state = context(); Effects missing(state);
    check(!run(state, missing, 0) && missing.trace == std::vector<std::string>{"penetration"}, "null surface read material");
    for (const auto count : {0u, 0x80000000u, 0xFFFFFFFFu}) {
        auto sample = context(); store(sample, 0x10, count); const auto before = sample; Effects effects(sample);
        check(!run(sample, effects) && sample == before && effects.trace == std::vector<std::string>{"penetration"},
            "signed nonpositive iteration count was accepted");
    }
    auto nan_state = context(); Effects nan(nan_state); nan.penetrations = {0x7FC12345u}; nan.endpoint = {};
    check(run(nan_state, nan) && word(nan_state, 0x20) == bits(84), "unordered penetration was rejected or MAXSS did not choose zero");
}

void material_cases_and_projection() {
    struct Case { std::uint16_t first, next; std::uint32_t result, bound; };
    const std::array cases{
        Case{0,0,0x429F5555u,0x4230A29Eu}, Case{71,0,0x42BB1C72u,0x42A530D8u},
        Case{89,89,0x42BB1C72u,0x42A530D8u}, Case{85,85,0x42A51C72u,0x429B4E60u},
        Case{87,87,0x42A51C72u,0x429B4E60u}, Case{76,76,0x42A3AAABu,0x427CAA71u},
        Case{76,0,0x429F5555u,0x427CAA71u}, Case{85,87,0x429F5555u,0x429B4E60u},
        Case{70,0,0x429F5555u,0x4230A29Eu}, Case{65535,65535,0x429F5555u,0x4230A29Eu},
    };
    for (const auto& test : cases) {
        auto state = context(); const auto before = state; Effects effects(state);
        effects.first_material = test.first; effects.next_material = test.next;
        check(run(state, effects), "ordinary material calculation rejected");
        check(word(state, 0x20) == test.result && effects.requests.size() == 1 && effects.requests[0].bound_bits == test.bound,
            "material-specific bound or final binary32 loss differs");
        check(effects.requests[0].start == xyz(0, 0, 0) && effects.requests[0].direction == xyz(1, 0, 0), "exit input vectors differ");
        check(vector(state, 0x2C) == xyz(1, 2, 3) && word(state, 0x10) == 3, "successful endpoint/count projection differs");
        check(effects.received_index == -7, "exit surface index was not sign extended");
        check(effects.incoming_outputs[0].endpoint == Vector{} && !effects.incoming_outputs[0].surface_index,
            "native local endpoint zeroing or unknown surface index differs");
        for (std::size_t i = 0; i < state.size(); ++i) {
            if ((i >= 0x10 && i < 0x14) || (i >= 0x20 && i < 0x24) || (i >= 0x2C && i < 0x38)) continue;
            check(state[i] == before[i], "loss overwrote unrelated context bytes");
        }
    }
    for (const auto flags : {8u, 0xFFFFFFFFu}) {
        auto state = context(); store(state, 0x74, flags); Effects effects(state);
        effects.first_modifier = effects.next_modifier = bits(1000);
        check(run(state, effects) && word(state, 0x20) == 0x429F5555u && occurrences(effects, "modifier_first") == 0 &&
            occurrences(effects, "modifier_next") == 0, "contents mask did not bypass surface modifiers");
    }
    auto flag_state = context(); flag_state[0x86] = 0x80; Effects flag(flag_state);
    check(run(flag_state, flag) && occurrences(flag, "modifier_first") == 0, "WORD86 surface mask was ignored");
    for (const auto m : {std::uint16_t{72}, std::uint16_t{84}, std::uint16_t{86}, std::uint16_t{88}, std::uint16_t{90}, std::uint16_t{511}}) {
        auto state = context(); Effects effects(state); effects.first_material = m; effects.next_material = m;
        check(run(state, effects) && word(state, 0x20) == 0x429F5555u, "unlisted material acquired a special case");
    }
}

void budget_and_grouping_boundaries() {
    // Requested84.625 gives exactly sqrt(0.375*24)==3 with infinite penetration.
    for (const auto requested : {0x42A93FFFu, 0x42A94000u, 0x42A94001u}) {
        auto state = context(); store(state, 0x24, requested); Effects effects(state);
        effects.penetrations = {0x7F800000u};
        const bool accepted = requested != 0x42A94001u;
        check(run(state, effects) == accepted, "derived bound3 strict/inclusive gate differs");
        check(effects.requests.size() == (accepted ? 1u : 0u), "sub-three bound called exit backend");
        if (requested == 0x42A94000u) check(effects.requests[0].bound_bits == bits(3), "exact bound3 was rounded differently");
    }
    auto state = context(); store(state, 0x20, bits(700000)); Effects effects(state);
    effects.first_material = 71; effects.penetrations = {0x7F800000u}; effects.endpoint = xyz(4096, 1, 1);
    check(run(state, effects) && word(state, 0x20) == 0x48D2EDE2u,
        "thickness grouping changed native (dy squared + dz squared) + dx squared");
    auto missing = context(); const auto before = missing; Effects null_surface(missing); null_surface.surface_result = 0;
    check(!run(missing, null_surface) && missing == before && null_surface.trace.back() == "surface_lookup",
        "missing exit surface acquired material reads or final writes");
}

void actor_and_convar_policies() {
    for (const auto value : {0u, bits(-0.0f), 0x7FC12345u}) {
        auto state = context(); Effects effects(state); effects.first_material = 70; effects.actor_results = {true}; effects.convars = {value};
        check(run(state, effects) && word(state, 0x20) == 0x429F5555u, "zero/unordered material convar did not use generic path");
        check(effects.actor_reads == 2 && effects.convar_reads == 2 && effects.secondary_reads == 0,
            "material convar branch read secondary eagerly or cached actor/convar");
    }
    auto state = context(); Effects special(state); special.first_material = 70; special.actor_results = {true}; special.convars = {bits(1)};
    check(run(state, special) && word(state, 0x20) == 0x42A3AAABu && special.requests[0].bound_bits == 0x427CAA71u,
        "two material convar stages did not select secondary value");
    check(special.actor_inputs == std::vector<std::pair<Token,Token>>{{0x100000u,0x300000u},{0x100000u,0x300000u}}, "actor inputs differ");
    check(occurrences(special, "env0") == 1 && occurrences(special, "env3") == 1, "material stage environment checks differ");
    for (const auto value : {0u, 0x7FC12345u}) {
        auto sample = context(); const auto before = sample; Effects effects(sample); effects.first_material = 70;
        effects.actor_results = {true}; effects.convars = {bits(1)}; effects.secondary_values = {value};
        check(!run(sample, effects) && sample == before && effects.requests.empty(), "invalid secondary convar became a generic material fallback");
    }
    auto sample = context(); const auto before = sample; Effects null_convar(sample); null_convar.first_material = 70;
    null_convar.actor_results = {true}; null_convar.convars = {bits(1)}; null_convar.second_convar = 0;
    check(!run(sample, null_convar) && sample == before && null_convar.secondary_reads == 0, "null secondary convar was dereferenced");
    auto no_actor = context(); store(no_actor, 0, 0); Effects absent(no_actor); absent.first_material = 70;
    check(run(no_actor, absent) && absent.actor_inputs.empty(), "zero actor acquired a helper call");
}

void failed_exit_fallback_and_seed() {
    auto state = context(); const auto before = state; Effects short_bound(state); short_bound.found = false;
    check(!run(state, short_bound) && state == before && short_bound.trace.back() == "find_exit", "failed short exit called contents/surface fallback");
    for (const auto contents : {0u, 0x80000000u, 8u}) {
        auto sample = context(); store(sample, 0x20, bits(1000)); Effects effects(sample); effects.first_material = 71;
        effects.found = false; effects.write_endpoint = false; effects.write_index = false; effects.contents_value = contents;
        const auto old = sample; const bool accepted = contents == 8;
        check(run(sample, effects, 10, std::int16_t{-123}) == accepted, "failed exit contents-mask policy differs");
        check(effects.requests[0].bound_bits == bits(90), "exit bound did not clamp to90");
        if (accepted) {
            check(effects.received_index == -123 && effects.incoming_outputs[0].surface_index == -123,
                "failed exit did not preserve explicit incoming surface-index seed");
            check(vector(sample, 0x2C) == Vector{}, "unwritten exit endpoint did not retain native zero initialization");
        } else check(sample == old && occurrences(effects, "surface_lookup") == 0, "contents rejection wrote state or looked up surface");
    }
    auto unknown = context(); store(unknown, 0x20, bits(1000)); Effects effects(unknown); effects.first_material = 71;
    effects.found = false; effects.write_index = false;
    bool unsupported{};
    try { (void)run(unknown, effects); } catch (const fc::UnsupportedPointScalarLossPath&) { unsupported = true; }
    check(unsupported && effects.trace.back() == "env2" && occurrences(effects, "surface_lookup") == 0,
        "missing incoming index was fabricated as zero or treated as a miss");
    auto overwritten = context(); Effects writes(overwritten);
    check(run(overwritten, writes, 10, std::int16_t{123}) && writes.received_index == -7,
        "exit backend did not replace the supplied seed");
}

void final_rejection_and_unordered_rules() {
    for (const auto d : {0x3F86BCA1u,0x3F86BCA2u,0x3F86BCA3u}) {
        auto state = context(); store(state, 0x20, d); Effects effects(state); effects.first_material = 71;
        effects.penetrations = {0x7F800000u}; effects.endpoint = {};
        const auto before = state; const bool accepted = d != 0x3F86BCA1u;
        check(run(state, effects) == accepted, "final one threshold changed equality/unordered semantics");
        check(word(state, 0x20) == (d == 0x3F86BCA1u ? 0x3F7FFFFFu : d == 0x3F86BCA2u ? bits(1) : 0x3F800001u),
            "final reduced scalar was not stored before rejection");
        if (!accepted) check(vector(state, 0x2C) == vector(before, 0x2C) && word(state, 0x10) == 4,
            "rejected final scalar projected endpoint/decremented count");
    }
    auto nan_state = context(); Effects nan(nan_state);
    nan.exit_hook = [](Effects& e, Trace&) { store(e.state, 0x20, 0x7FC12345u); };
    check(!run(nan_state, nan) && (word(nan_state, 0x20) & 0x7F800000u) == 0x7F800000u && word(nan_state, 0x10) == 4,
        "unordered final scalar was not stored/rejected");
    auto endpoint_state = context(); Effects endpoint(endpoint_state); endpoint.endpoint[1] = 0x7FC12345u;
    check(run(endpoint_state, endpoint) && word(endpoint_state, 0x20) == bits(100) && vector(endpoint_state, 0x2C)[1] == 0x7FC12345u,
        "unordered loss MAXSS did not select second zero operand");
    auto modifier_state = context(); Effects modifier(modifier_state); modifier.next_modifier = 0x7FC12345u;
    check(run(modifier_state, modifier) && word(modifier_state, 0x20) == bits(84), "unordered inverse MAXSS did not select zero");
    auto negative_state = context(); Effects negative(negative_state); negative.next_modifier = bits(-3);
    check(run(negative_state, negative) && word(negative_state, 0x20) == bits(84), "negative combined inverse was not clamped to zero");
}

void effect_order_mutations_and_failures() {
    auto state = context(); Effects effects(state);
    check(run(state, effects), "baseline effect sequence rejected");
    const std::vector<std::string> expected{"penetration","material_first","modifier_first","penetration","find_exit",
        "env2","surface_lookup","material_next","modifier_first","modifier_next","penetration"};
    check(effects.trace == expected, "ordinary read/effect order differs");
    for (std::size_t fail = 0; fail < expected.size(); ++fail) {
        auto sample = context(); const auto before = sample; Effects failure(sample); failure.fail_index = fail;
        bool caught{};
        try { (void)run(sample, failure); } catch (const Failure&) { caught = true; }
        check(caught && sample == before && failure.trace.size() == fail + 1, "dependency exception fabricated writes or continued");
    }
    auto mutation_state = context(); Effects mutation(mutation_state);
    mutation.exit_hook = [](Effects& e, Trace&) { store(e.state, 8, 0xDEADBEEFu); store(e.state, 0x10, 0x80000000u); };
    mutation.hook = [](Effects& e, const std::string& name) {
        if (name == "penetration" && e.penetration_reads == 2) {
            store(e.state, 0x20, bits(200)); store_vector(e.state, 0x50, xyz(99, 99, 99));
        }
    };
    check(run(mutation_state, mutation) && mutation.weapons.back() == 0xDEADBEEFu && word(mutation_state, 0x10) == 0x7FFFFFFFu,
        "context pointer/count mutation was cached or signed decrement overflowed");
    check(vector(mutation_state, 0x2C) == xyz(1, 2, 3) && word(mutation_state, 0x20) == 0x4323AAABu,
        "final scalar read or endpoint snapshot ordering differs");
    auto failed_state = context(); Effects fails(failed_state);
    fails.exit_hook = [](Effects& e, Trace&) { store(e.state, 0x20, bits(123)); throw Failure{}; };
    bool caught{}; try { (void)run(failed_state, fails); } catch (const Failure&) { caught = true; }
    check(caught && word(failed_state, 0x20) == bits(123) && word(failed_state, 0x10) == 4,
        "failed backend context mutation was restored or finalized");
    for (const auto stage : {Stage::InitialMaterialConvar, Stage::ExitContentsFallback, Stage::ExitSurfaceLookup, Stage::ExitMaterialConvar}) {
        auto sample = context(); Effects gate(sample); gate.environments[static_cast<unsigned>(stage)] = false;
        if (stage == Stage::InitialMaterialConvar || stage == Stage::ExitMaterialConvar) {
            gate.first_material = 70; gate.actor_results = {true}; gate.convars = {0};
        }
        if (stage == Stage::ExitContentsFallback) { store(sample, 0x20, bits(1000)); gate.first_material = 71; gate.found = false; }
        const auto before = sample; bool unsupported{};
        try { (void)run(sample, gate); } catch (const fc::UnsupportedPointScalarLossPath&) { unsupported = true; }
        check(unsupported && sample == before && gate.trace.back() == stage_name(stage), "opaque environment path became a miss or continued");
    }
}
}

int main() {
    try {
        check(std::fegetround() == FE_TONEAREST, "nearest/even controls required");
        check((_mm_getcsr() & 0xFFC0u) == 0x1F80u, "masked exceptions and gradual underflow required");
        early_gates_and_signed_counts(); material_cases_and_projection(); budget_and_grouping_boundaries(); actor_and_convar_policies();
        failed_exit_fallback_and_seed(); final_rejection_and_unordered_rules(); effect_order_mutations_and_failures();
        std::cout << "point scalar loss checks: " << checks << '\n'; return 0;
    } catch (const std::exception& e) { std::cerr << "point scalar loss failure: " << e.what() << '\n'; }
    catch (...) { std::cerr << "point scalar loss failure: unexpected exception\n"; }
    return 1;
}
