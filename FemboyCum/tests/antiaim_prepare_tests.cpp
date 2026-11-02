#include "fc/antiaim_prepare.hpp"

#include <array>
#include <bit>
#include <cfenv>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include <xmmintrin.h>

namespace {
unsigned checks{};
void check(bool value, const char* reason) {
    if (!value) throw std::runtime_error(reason);
    ++checks;
}
struct CallbackFailure {};
using Outcome = fc::AntiAimPrepareOutcome;
using State = fc::AntiAimPrepareState;
using Pair = fc::PrepareAnglePair;
using Entity = fc::PrepareEntity;

struct Effects final : fc::AntiAimPrepareEffects {
    State& state;
    std::vector<std::string> trace;
    std::string fail_at;
    std::uint8_t active{}, published{}, movement{2}, ducking{};
    bool body{true}, mode{}, freeze{};
    std::uint32_t buttons{};
    std::array<std::uint32_t, 3> flags{0, 0x12345678u, 0};
    std::size_t flag_reads{}, entity_reads{}, duck_reads{};
    std::vector<Entity> flag_entities, velocity_entities, origin_entities, duck_entities;
    Pair angles{0x80000000u, 0x7FC12345u};
    std::uint32_t last{0xDEADBEEFu};
    const Pair original_angles = angles;
    const std::uint32_t original_last = last;
    Pair cached{0x42B40000u, 0xC3340000u};
    std::uint32_t cached_last{0x3F800000u};
    std::array<std::uint32_t, 3> velocity{};
    std::uint32_t duck_amount{0x3F800000u};
    std::uint32_t forward{0x76543210u}, copied_counter{0xA5A5A5A5u};
    std::uint32_t counter{0x80000007u};
    unsigned constructed{}, predictions{};
    fc::AntiAimPredictionInput input{};
    std::uint8_t prediction_eligible{}, prediction_applied{};
    bool reset_seen{}, body_clear_seen{};

    explicit Effects(State& value) : state(value) {}
    void step(std::string_view name) {
        trace.emplace_back(name);
        if (fail_at == name) throw CallbackFailure{};
    }
    void nested_prepare(State& value) override {
        reset_seen = value.eligible_byte == 0 && value.applied_byte == 0;
        step("nested");
        value.clear_word28 = 0xCDEFu;
        value.clear_words30 = {1, 2, 3, 4};
    }
    std::uint8_t nested_active_byte() override { step("active"); return active; }
    bool body_yaw_enabled() override {
        body_clear_seen = state.clear_word28 == 0 && state.clear_words30 ==
            std::array<std::uint32_t, 4>{};
        step("body"); return body;
    }
    bool mode_blocked() override { step("mode"); return mode; }
    Entity current_entity() override {
        step("entity"); return static_cast<Entity>(0x1000u + ++entity_reads * 0x100u);
    }
    std::uint32_t entity_flags(Entity entity) override {
        step("flags"); flag_entities.push_back(entity);
        if (flag_reads >= flags.size()) throw std::runtime_error("unexpected flags read");
        return flags[flag_reads++];
    }
    bool freeze_period() override { step("freeze"); return freeze; }
    std::uint8_t published_state_blocker() override { step("published"); return published; }
    std::uint32_t command_buttons() override { step("buttons"); return buttons; }
    std::uint8_t movement_neighbor_byte(Entity entity) override {
        step("movement"); check(entity == 0x1200u, "movement used an old entity token");
        return movement;
    }
    Pair command_angle_pair() override { step("angles_pair"); return angles; }
    std::uint32_t command_angle_last() override { step("angles_last"); return last; }
    fc::PreparePropertyRef velocity_reference(Entity entity) override {
        step("velocity_ref"); velocity_entities.push_back(entity); return entity + 0x100000u;
    }
    fc::PreparePropertyRef origin_reference(Entity entity) override {
        step("origin_ref"); origin_entities.push_back(entity); return entity + 0x200000u;
    }
    void construct_prediction(const fc::AntiAimPredictionInput& value) override {
        step("construct");
        check(angles == original_angles && last == original_last,
              "constructor saw temporary command angles");
        input = value; ++constructed;
    }
    Pair cached_angle_pair() override { step("cached_pair"); return cached; }
    std::uint32_t cached_angle_last() override {
        step("cached_last");
        check(angles == cached && last == original_last, "cached-last read order differs");
        return cached_last;
    }
    void write_command_angle_pair(Pair value) override { step("write_pair"); angles = value; }
    void write_command_angle_last(std::uint32_t value) override { step("write_last"); last = value; }
    void predict() override {
        step("predict");
        check(angles == cached && last == cached_last, "predict did not see cached angles");
        prediction_eligible = state.eligible_byte; prediction_applied = state.applied_byte;
        ++predictions;
    }
    std::uint32_t prediction_velocity_first_bits() override {
        step("pred_first");
        check(angles == original_angles && last == original_last,
              "prediction was read before command angles were restored");
        return velocity[0];
    }
    std::array<std::uint32_t, 2> prediction_velocity_pair_bits() override {
        step("pred_pair"); return {velocity[1], velocity[2]};
    }
    std::uint8_t entity_ducking(Entity entity) override {
        step("ducking"); duck_entities.push_back(entity); return ducking;
    }
    std::uint32_t prediction_duck_amount_bits() override {
        step("duck_amount"); ++duck_reads; return duck_amount;
    }
    void write_command_forward_bits(std::uint32_t value) override { step("forward"); forward = value; }
    std::uint32_t tail_counter() override { step("counter"); return counter; }
    void write_tail_counter(std::uint32_t value) override { step("copy_counter"); copied_counter = value; }
};

const std::vector<std::string> pre_prediction{
    "nested", "active", "body", "mode", "entity", "flags", "freeze", "published", "buttons",
    "entity", "movement", "angles_pair", "angles_last", "entity", "flags", "entity", "velocity_ref",
    "entity", "origin_ref", "entity", "construct", "cached_pair", "write_pair", "cached_last",
    "write_last", "predict", "write_pair", "write_last", "pred_first", "pred_pair"};

void gate_order_and_lazy_reads() {
    const std::array outcomes{Outcome::BodyYawDisabled, Outcome::ModeBlocked,
        Outcome::EntityFlagBlocked, Outcome::FreezePeriod, Outcome::PublishedStateBlocked,
        Outcome::ButtonsBlocked, Outcome::MovementByteMismatch};
    const std::array<std::size_t, 7> counts{3, 4, 6, 7, 8, 9, 11};
    for (std::size_t index = 0; index < outcomes.size(); ++index) {
        State state{0x80, 0xFF, 0xFF, 9, {9, 9, 9, 9}};
        Effects effect(state);
        switch (index) {
        case 0: effect.body = false; break;
        case 1: effect.mode = true; break;
        case 2: effect.flags[0] = 0x40; break;
        case 3: effect.freeze = true; break;
        case 4: effect.published = 0x80; break;
        case 5: effect.buttons = 0x20; break;
        case 6: effect.movement = 3; break;
        default: throw std::runtime_error("bad test gate");
        }
        check(fc::prepare_anti_aim_ordinary(state, effect) == outcomes[index], "wrong gate outcome");
        check(effect.trace == std::vector<std::string>(pre_prediction.begin(),
            pre_prediction.begin() + counts[index]), "gate order or lazy dependency differs");
        check(effect.reset_seen && effect.body_clear_seen, "initial or post-nested reset order differs");
        check(state.eligible_byte == 0 && state.applied_byte == 0 && state.phase_byte == 0x80,
              "blocked path changed later context bytes");
        check(effect.angles == effect.original_angles && effect.last == effect.original_last &&
              effect.constructed == 0 && effect.forward == 0x76543210u,
              "blocked path touched prediction, angles or forward movement");
    }
    for (const auto active : {std::uint8_t{0}, std::uint8_t{1}, std::uint8_t{0x80}}) {
        State state{}; Effects effect(state); effect.active = active; effect.body = false;
        (void)fc::prepare_anti_aim_ordinary(state, effect);
        check(effect.body_clear_seen == (active == 0), "nested active byte was treated as canonical bool");
        check(state.clear_word28 == (active == 0 ? 0 : 0xCDEFu), "nested word reset differs");
        check(state.clear_words30 == (active == 0 ? std::array<std::uint32_t, 4>{} :
              std::array<std::uint32_t, 4>{1, 2, 3, 4}), "nested four-word reset differs");
    }
    for (const auto button : {0x400u, 0x200u, 0x20u, 0x10u, 8u, 2u}) {
        State state{}; Effects effect(state); effect.buttons = button;
        check(fc::prepare_anti_aim_ordinary(state, effect) == Outcome::ButtonsBlocked,
              "an observed forbidden button bit passed");
    }
    for (const auto buttons : {0u, 1u, 4u, 0xFFFFF9C5u}) {
        State state{}; Effects effect(state); effect.buttons = buttons;
        check(fc::prepare_anti_aim_ordinary(state, effect) == Outcome::ForwardWritten,
              "unrelated buttons were rejected");
    }
}

void all_phase_bytes_and_property_order() {
    for (unsigned phase = 0; phase < 256; ++phase) {
        State state{static_cast<std::uint8_t>(phase), 0x80, 0x80}; Effects effect(state);
        check(fc::prepare_anti_aim_ordinary(state, effect) == Outcome::ForwardWritten, "phase case failed");
        auto expected = pre_prediction;
        expected.insert(expected.end(), {"entity", "ducking", "entity", "flags", "forward", "counter", "copy_counter"});
        check(effect.trace == expected, "ordinary operation order differs");
        check(state.phase_byte == static_cast<std::uint8_t>(phase ^ 1u), "phase was normalized instead of XOR");
        check(effect.forward == (phase == 0 ? 0x3F8CCCCDu : 0xBF8CCCCDu), "phase sign differs");
        check(state.eligible_byte == 1 && state.applied_byte == 1 &&
              effect.prediction_eligible == 1 && effect.prediction_applied == 0,
              "eligible/applied writes occurred at wrong stages");
        check(effect.entity_reads == 8 && effect.flag_entities == std::vector<Entity>{0x1100u, 0x1300u, 0x1800u},
              "entity rereads or flag sources were collapsed");
        check(effect.velocity_entities == std::vector<Entity>{0x1400u} &&
              effect.origin_entities == std::vector<Entity>{0x1500u} &&
              effect.duck_entities == std::vector<Entity>{0x1700u}, "property token order differs");
        check(effect.input.entity == 0x1600u && effect.input.origin == 0x201500u &&
              effect.input.velocity == 0x101400u && effect.input.flags == 0x12345678u &&
              effect.input.trailing_zero == 0, "prediction constructor inputs differ");
        check(effect.angles == effect.original_angles && effect.last == effect.original_last,
              "angle bits were changed by save/restore");
        check(effect.duck_reads == 0 && effect.copied_counter == effect.counter,
              "unneeded duck amount was read or tail counter copy differs");
    }
}

void velocity_gate_and_ordered_arithmetic() {
    struct Case { std::array<std::uint32_t, 3> bits; bool passes; };
    const std::array<Case, 7> cases{{
        {{0x40000000u, 0, 0}, false}, {{0x3FFFFFFFu, 0, 0}, true},
        {{0x3F800000u, 0x3F800000u, 0x3F800000u}, true},
        {{0x7F800000u, 0, 0}, false}, {{0x7FC12345u, 0, 0}, true},
        {{0, 0, 0x40000000u}, false},
        // Native grouping yields 0x407FFFFF; reassociation yields exactly 4.
        {{0x39500000u, 0x3FFFFFFFu, 0x3A140000u}, true},
    }};
    for (const auto& test : cases) {
        State state{0x80, 0x80, 0x80}; Effects effect(state); effect.velocity = test.bits;
        const auto outcome = fc::prepare_anti_aim_ordinary(state, effect);
        check(outcome == (test.passes ? Outcome::ForwardWritten : Outcome::VelocityGate),
              "ordered velocity threshold or unordered predicate differs");
        check(state.eligible_byte == 1 && state.applied_byte == (test.passes ? 1 : 0),
              "velocity gate merged eligible/applied flags");
        check(effect.angles == effect.original_angles && effect.last == effect.original_last,
              "velocity gate preceded angle restoration");
        if (!test.passes) {
            check(effect.trace == pre_prediction, "rejected velocity touched later effects");
            check(state.phase_byte == 0x80 && effect.forward == 0x76543210u && effect.duck_reads == 0,
                  "rejected velocity changed forward/phase or read duck amount");
        }
    }
}

void duck_scaling_and_lazy_flags() {
    struct Case { std::uint32_t amount, expected; };
    const std::array<Case, 4> amounts{{{0, 0x3F8CCCCDu}, {0x3F000000u, 0x3FD22635u},
        {0x3F800000u, 0x404F0F0Eu}, {0x40000000u, 0xC05C0003u}}};
    for (const bool direct : {false, true}) {
        for (const auto& test : amounts) {
            State state{}; Effects effect(state); effect.ducking = direct ? 0x80 : 0;
            effect.flags[2] = 2; effect.duck_amount = test.amount;
            check(fc::prepare_anti_aim_ordinary(state, effect) == Outcome::ForwardWritten,
                  "duck scaling case did not apply");
            check(effect.forward == test.expected, "duck scaling constant/rounding/order differs");
            check(effect.duck_reads == 1 && effect.flag_reads == (direct ? 2u : 3u) &&
                  effect.entity_reads == (direct ? 7u : 8u), "ducking did not short-circuit flags/entity reread");
        }
    }
    State state{}; Effects unused(state); unused.fail_at = "duck_amount";
    unused.duck_amount = 0x7FC12345u;
    check(fc::prepare_anti_aim_ordinary(state, unused) == Outcome::ForwardWritten && unused.duck_reads == 0,
          "unneeded duck amount was eagerly read");
}

void failure_retention() {
    for (const auto failure : {"nested", "construct", "cached_last", "predict", "forward", "counter"}) {
        State state{0x80, 0x80, 0x80}; Effects effect(state); effect.fail_at = failure;
        bool failed{};
        try { (void)fc::prepare_anti_aim_ordinary(state, effect); }
        catch (const CallbackFailure&) { failed = true; }
        check(failed && effect.trace.back() == failure, "failure was swallowed or effects continued");
        if (effect.fail_at == "nested") {
            check(state.eligible_byte == 0 && state.applied_byte == 0, "nested failure bypassed initial resets");
        } else if (effect.fail_at == "construct") {
            check(state.eligible_byte == 1 && state.applied_byte == 0 && effect.angles == effect.original_angles &&
                  effect.last == effect.original_last, "constructor failure changed angles or late flag");
        } else if (effect.fail_at == "cached_last") {
            check(effect.angles == effect.cached && effect.last == effect.original_last,
                  "partial angle swap was rolled back");
        } else if (effect.fail_at == "predict") {
            check(effect.angles == effect.cached && effect.last == effect.cached_last &&
                  state.eligible_byte == 1 && state.applied_byte == 0,
                  "prediction failure fabricated angle restoration or a late flag");
        } else {
            check(state.phase_byte == 0x81 && state.applied_byte == 1 && effect.angles == effect.original_angles &&
                  effect.last == effect.original_last && effect.copied_counter == 0xA5A5A5A5u,
                  "late failure rolled back phase/flags or fabricated counter copy");
            check(effect.forward == (effect.fail_at == "forward" ? 0x76543210u : 0xBF8CCCCDu),
                  "late failure reordered forward write");
        }
    }
}
}

int main() {
    try {
        check(std::fegetround() == FE_TONEAREST, "fixture requires nearest/even FP mode");
        check((_mm_getcsr() & 0xFFC0u) == 0x1F80u,
              "fixture requires masked SSE exceptions and gradual underflow");
        gate_order_and_lazy_reads(); all_phase_bytes_and_property_order();
        velocity_gate_and_ordered_arithmetic(); duck_scaling_and_lazy_flags(); failure_retention();
        std::cout << "anti-aim ordinary preparation checks: " << checks << '\n';
        return 0;
    } catch (const std::exception& error) { std::cerr << "preparation test failed: " << error.what() << '\n'; }
    catch (...) { std::cerr << "preparation test failed: unexpected exception\n"; }
    return 1;
}
