#include "fc/antiaim_prepare.hpp"

#include <bit>
#include <limits>

namespace fc {
namespace {
static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559);
float scalar(std::uint32_t bits) noexcept { return std::bit_cast<float>(bits); }
float multiply(float left, float right) noexcept {
    volatile float value = left * right;
    return value;
}
float add(float left, float right) noexcept {
    volatile float value = left + right;
    return value;
}
float divide(float left, float right) noexcept {
    volatile float value = left / right;
    return value;
}
}

AntiAimPrepareOutcome prepare_anti_aim_ordinary(
    AntiAimPrepareState& state, AntiAimPrepareEffects& effects) {
    state.applied_byte = 0;
    state.eligible_byte = 0;
    effects.nested_prepare(state);
    if (effects.nested_active_byte() == 0) {
        state.clear_word28 = 0;
        state.clear_words30.fill(0);
    }
    if (!effects.body_yaw_enabled()) return AntiAimPrepareOutcome::BodyYawDisabled;
    if (effects.mode_blocked()) return AntiAimPrepareOutcome::ModeBlocked;
    const auto first_entity = effects.current_entity();
    if ((effects.entity_flags(first_entity) & 0x40u) != 0)
        return AntiAimPrepareOutcome::EntityFlagBlocked;
    if (effects.freeze_period()) return AntiAimPrepareOutcome::FreezePeriod;
    if (effects.published_state_blocker() != 0)
        return AntiAimPrepareOutcome::PublishedStateBlocked;
    if ((effects.command_buttons() & 0x63Au) != 0)
        return AntiAimPrepareOutcome::ButtonsBlocked;
    const auto movement_entity = effects.current_entity();
    if (effects.movement_neighbor_byte(movement_entity) != 2)
        return AntiAimPrepareOutcome::MovementByteMismatch;

    state.eligible_byte = 1;
    const auto original_pair = effects.command_angle_pair();
    const auto original_last = effects.command_angle_last();
    const auto flags_entity = effects.current_entity();
    const auto flags = effects.entity_flags(flags_entity);
    const auto velocity_entity = effects.current_entity();
    const auto velocity = effects.velocity_reference(velocity_entity);
    const auto origin_entity = effects.current_entity();
    const auto origin = effects.origin_reference(origin_entity);
    const auto prediction_entity = effects.current_entity();
    effects.construct_prediction({prediction_entity, origin, velocity, flags, 0});
    const auto cached_pair = effects.cached_angle_pair();
    effects.write_command_angle_pair(cached_pair);
    const auto cached_last = effects.cached_angle_last();
    effects.write_command_angle_last(cached_last);
    effects.predict();
    effects.write_command_angle_pair(original_pair);
    effects.write_command_angle_last(original_last);

    const auto first_bits = effects.prediction_velocity_first_bits();
    const auto first_squared = multiply(scalar(first_bits), scalar(first_bits));
    const auto pair_bits = effects.prediction_velocity_pair_bits();
    const auto middle_squared = multiply(scalar(pair_bits[0]), scalar(pair_bits[0]));
    const auto last_squared = multiply(scalar(pair_bits[1]), scalar(pair_bits[1]));
    const auto first_sum = add(first_squared, middle_squared);
    const auto squared_velocity = add(last_squared, first_sum);
    // UCOMISS/JAE rejects ordered >=4; an unordered result continues.
    if (squared_velocity >= scalar(0x40800000u))
        return AntiAimPrepareOutcome::VelocityGate;

    state.applied_byte = 1;
    auto forward = scalar(state.phase_byte == 0 ? 0x3F8CCCCDu : 0xBF8CCCCDu);
    const auto ducking_entity = effects.current_entity();
    bool scaled = effects.entity_ducking(ducking_entity) != 0;
    if (!scaled) {
        const auto duck_flags_entity = effects.current_entity();
        scaled = (effects.entity_flags(duck_flags_entity) & 2u) != 0;
    }
    if (scaled) {
        const auto duck_bits = effects.prediction_duck_amount_bits();
        const auto product = multiply(scalar(duck_bits), scalar(0xBF28F5C2u));
        forward = divide(forward, add(product, scalar(0x3F800000u)));
    }
    state.phase_byte ^= std::uint8_t{1};
    effects.write_command_forward_bits(std::bit_cast<std::uint32_t>(forward));
    const auto counter = effects.tail_counter();
    effects.write_tail_counter(counter);
    return AntiAimPrepareOutcome::ForwardWritten;
}

} // namespace fc
