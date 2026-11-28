#include "fc/antiaim_nested_prepare.hpp"

#include <bit>
#include <emmintrin.h>

namespace fc {
namespace {
using Scalar = __m128;
Scalar scalar(std::uint32_t bits) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(std::bit_cast<std::int32_t>(bits)));
}
std::uint32_t bits(Scalar value) noexcept {
    return std::bit_cast<std::uint32_t>(_mm_cvtsi128_si32(_mm_castps_si128(value)));
}
Scalar integer(std::uint32_t value) noexcept {
    return _mm_cvtsi32_ss(_mm_setzero_ps(), std::bit_cast<std::int32_t>(value));
}
std::int32_t signed_word(std::uint32_t value) noexcept {
    return std::bit_cast<std::int32_t>(value);
}
bool greater(Scalar left, Scalar right) noexcept {
    return (_mm_movemask_ps(_mm_cmpgt_ss(left, right)) & 1) != 0;
}
bool greater_equal(Scalar left, Scalar right) noexcept {
    return (_mm_movemask_ps(_mm_cmpge_ss(left, right)) & 1) != 0;
}
Scalar absolute(Scalar value) noexcept {
    return _mm_and_ps(value, scalar(0x7FFFFFFFu));
}
bool selected_enabled(AntiAimNestedPrepareEffects& effects) {
    const auto selector = effects.setting_selector();
    return effects.setting_byte(selector != 0) != 0;
}
NestedPrepareToken entity(AntiAimNestedPrepareEffects& effects) {
    const auto value = effects.current_entity();
    if (value <= 0x3FFFFu) throw UnsupportedNestedPreparePath{};
    return value;
}
std::uint8_t byte29(const AntiAimPrepareState& state) noexcept {
    return static_cast<std::uint8_t>(state.clear_word28 >> 8);
}
void write29(AntiAimPrepareState& state, std::uint8_t value) noexcept {
    state.clear_word28 = static_cast<std::uint16_t>(
        (state.clear_word28 & 0xFFu) | (static_cast<std::uint16_t>(value) << 8));
}
void write28(AntiAimPrepareState& state, std::uint8_t value) noexcept {
    state.clear_word28 = static_cast<std::uint16_t>((state.clear_word28 & 0xFF00u) | value);
}
void clear_duck(AntiAimNestedPrepareEffects& effects) {
    const auto buttons = effects.command_buttons();
    effects.write_command_buttons(buttons & ~4u);
}
void publish_lazy(AntiAimNestedPrepareEffects& effects, std::uint8_t value) {
    if (effects.publish_blocker() != 0) return;
    if (effects.publish_enabled() == 0) return;
    const auto object = effects.published_object();
    effects.write_published_byte(object, value);
}
void tail(Scalar amount, Scalar step, AntiAimNestedPrepareEffects& effects) {
    if ((effects.command_buttons() & 4u) == 0) return;
    if (greater(_mm_add_ss(amount, step), scalar(0x3F7D70A4u))) clear_duck(effects);
}
Scalar polynomial(Scalar value) noexcept {
    const auto coefficient = _mm_add_ss(_mm_mul_ss(value, scalar(0x42100000u)), scalar(0xC2580000u));
    return _mm_mul_ss(coefficient, _mm_mul_ss(value, value));
}
Scalar cost(Scalar value, Scalar offset) noexcept {
    return _mm_sub_ss(polynomial(value), polynomial(_mm_add_ss(value, offset)));
}
void initialize_window(AntiAimPrepareState& state, std::uint32_t& window_bits,
                       std::uint32_t count, Scalar step_a, Scalar step_b,
                       AntiAimNestedPrepareEffects& effects) {
    const auto next = count + 1u;
    const auto dividend = next + (next >> 31);
    const auto first = (dividend >> 1) | (dividend & 0x80000000u);
    const auto second = next - first;
    state.clear_words30[3] = 0;
    state.clear_words30[1] = first;
    state.clear_words30[2] = second;
    const auto first_float = integer(first);
    const auto offset = _mm_mul_ss(integer(second), step_b);
    auto candidate = _mm_sub_ss(scalar(0x3F800000u),
        _mm_mul_ss(_mm_add_ss(first_float, scalar(0x3F800000u)), step_a));
    auto previous = cost(candidate, offset);
    if (greater(previous, _mm_setzero_ps())) {
        window_bits = bits(candidate);
        constexpr std::uint32_t negatives[]{0xC0000000u, 0xC0400000u, 0xC0800000u,
            0xC0A00000u, 0xC0C00000u, 0xC0E00000u, 0xC1000000u, 0xC1100000u, 0xC1200000u};
        for (std::uint32_t index = 0; index < 9; ++index) {
            candidate = _mm_add_ss(_mm_mul_ss(_mm_sub_ss(scalar(negatives[index]), first_float),
                step_a), scalar(0x3F800000u));
            const auto next_cost = cost(candidate, offset);
            if (greater_equal(previous, next_cost)) break;
            state.clear_words30[3] = index + 1u;
            window_bits = bits(candidate);
            previous = next_cost;
        }
    }
    auto blocker = effects.publish_blocker();
    auto enabled = effects.publish_enabled();
    if (blocker == 0 && enabled != 0) {
        const auto object = effects.published_object();
        effects.write_published_byte(object, 0);
        effects.write_published_blocker(object, 1);
        blocker = effects.publish_blocker();
        enabled = effects.publish_enabled();
    }
    if (blocker == 0 && enabled != 0) {
        const auto object = effects.published_object();
        effects.write_published_byte(object, 1);
    }
    state.clear_words30[0] = 1;
}
}

std::uint8_t anti_aim_nested_eligible(AntiAimNestedPrepareEffects& effects) {
    if (!selected_enabled(effects)) return 0;
    const auto first = entity(effects);
    if ((effects.entity_flags(first) & 1u) == 0) return 0;
    const auto second = entity(effects);
    if ((effects.entity_flags(second) & 0x40u) != 0) return 0;
    if (effects.freeze_period()) return 0;
    if (effects.disabled_byte() != 0) return 0;
    if ((effects.original_input_buttons() & 2u) != 0) return 0;
    return (effects.original_input_buttons() & 4u) == 0 ? 1 : 0;
}

void prepare_anti_aim_nested(AntiAimPrepareState& state,
    std::uint32_t& window_bits, AntiAimNestedPrepareEffects& effects) {
    const auto initial_counter = effects.counter();
    effects.write_output_counter(initial_counter + 1u);
    effects.write_active_byte(0);
    if (effects.disabled_byte() != 0) return;
    std::uint32_t buttons{};
    if (selected_enabled(effects)) {
        buttons = effects.command_buttons() | 0x400000u;
        effects.write_command_buttons(buttons);
    } else {
        buttons = effects.command_buttons();
    }
    if ((buttons & 2u) != 0) {
        const auto current = entity(effects);
        if ((effects.entity_neighbor_bits(current) & 2u) == 0) return;
    }
    const auto active = anti_aim_nested_eligible(effects);
    effects.write_active_byte(active);
    if (active == 0) return;
    if ((effects.original_input_buttons() & 4u) != 0) {
        const auto current = entity(effects);
        if ((effects.entity_neighbor_bits(current) & 4u) == 0) write29(state, 1);
        else if (byte29(state) == 0) return;
        const auto shared = effects.shared_object();
        if (signed_word(effects.shared_current(shared)) > 13) { write29(state, 0); return; }
        const auto duck_entity = entity(effects);
        const auto property = effects.duck_amount_reference(duck_entity);
        const auto amount = scalar(effects.duck_amount_bits(property));
        if (!greater(scalar(0x3F800000u), amount)) { write29(state, 0); return; }
        publish_lazy(effects, 0);
        return;
    }
    const auto time_entity = entity(effects);
    const auto last_duck = scalar(effects.last_duck_time_bits(time_entity));
    const auto cooldown = scalar(effects.duck_interval_convar_bits());
    const auto deadline = _mm_add_ss(last_duck, cooldown);
    const auto interval = scalar(effects.interval_bits());
    const auto tick_entity = entity(effects);
    const auto tickbase = integer(effects.entity_tickbase(tick_entity));
    if (greater(deadline, _mm_mul_ss(interval, tickbase))) {
        const auto current_buttons = effects.command_buttons();
        effects.write_command_buttons(current_buttons | 4u);
        write29(state, 0);
        return;
    }
    write29(state, 0);
    const auto speed_entity = entity(effects);
    if (greater(scalar(0x41000000u), scalar(effects.duck_speed_bits(speed_entity)))) return;
    const auto current_buttons = effects.command_buttons();
    effects.write_command_buttons(current_buttons | 4u);
    const auto interval_again = scalar(effects.interval_bits());
    const auto duck_entity = entity(effects);
    const auto property = effects.duck_amount_reference(duck_entity);
    const auto step_a = _mm_mul_ss(scalar(0x41000000u), interval_again);
    const auto step_b = _mm_mul_ss(scalar(0x40CCCCCDu), interval_again);
    const auto selector = effects.integer_setting_selector();
    const auto setting = effects.integer_setting(selector);
    const auto limit = effects.integer_limit();
    const auto count = signed_word(setting) < signed_word(limit) ? setting : limit;
    const auto amount = scalar(effects.duck_amount_bits(property));
    const auto counter = effects.counter();
    const auto shared = effects.shared_object();
    const auto current = effects.shared_current(shared);
    effects.write_output_counter(counter + count - current);
    if (signed_word(count) > 9) {
        const auto denominator = _mm_mul_ss(interval_again, scalar(0x41666666u));
        const auto product = _mm_mul_ss(step_a, step_b);
        auto threshold = _mm_div_ss(_mm_mul_ss(integer(count), product), denominator);
        threshold = _mm_max_ss(_mm_setzero_ps(), threshold);
        threshold = _mm_min_ss(threshold, scalar(0x3F800000u));
        if (greater_equal(amount, threshold)) write28(state, 1);
        else if ((state.clear_word28 & 0xFFu) == 0) { window_bits = 0; tail(amount, step_b, effects); return; }
        const auto remaining_current = effects.shared_current(shared);
        const auto remaining = count - remaining_current;
        // SUB/JLE includes OF: branch compares the signed original operands,
        // while the wrapped subtraction remains the later signed CMP input.
        if (signed_word(count) <= signed_word(remaining_current)) { window_bits = 0; tail(amount, step_b, effects); return; }
        const auto estimate = _mm_cvttss_si32(_mm_add_ss(_mm_div_ss(threshold, step_b), scalar(0x3F000000u)));
        if (signed_word(remaining) >= estimate || greater(amount, threshold)) clear_duck(effects);
        publish_lazy(effects, 0);
        window_bits = 0;
        tail(amount, step_b, effects);
        return;
    }
    auto mode = state.clear_words30[0];
    if ((mode - 4u) <= 0xFFFFFFFCu) {
        const auto target = _mm_sub_ss(scalar(0x3F800000u), step_a);
        const auto mismatch = absolute(_mm_add_ss(_mm_sub_ss(step_b, target), amount));
        if (!greater(mismatch, scalar(0x3A83126Fu))) { tail(amount, step_b, effects); return; }
        const auto near_target = absolute(_mm_sub_ss(amount, target));
        if (!greater(near_target, scalar(0x3A83126Fu))) {
            initialize_window(state, window_bits, count, step_a, step_b, effects);
            mode = 1;
        } else {
            if (greater_equal(target, amount)) { tail(amount, step_b, effects); return; }
            if (signed_word(current) < signed_word(count)) publish_lazy(effects, 0);
            clear_duck(effects);
            tail(amount, step_b, effects);
            return;
        }
    }
    if (mode == 1) {
        auto& remaining = state.clear_words30[3];
        if (remaining != 0) {
            --remaining;
            clear_duck(effects);
            publish_lazy(effects, 1);
            tail(amount, step_b, effects);
            return;
        }
        state.clear_words30[0] = 2;
        mode = 2;
    }
    if (mode == 2) {
        auto& remaining = state.clear_words30[1];
        if (signed_word(remaining) > 0) {
            --remaining;
            const auto active_shared = effects.shared_object();
            const auto phase_current = effects.shared_current(active_shared);
            const auto difference = count - phase_current;
            // SUB/JLE tests SF^OF, not the sign of the wrapped difference.
            if (signed_word(count) > signed_word(phase_current)) {
                const auto fresh_counter = effects.counter();
                effects.write_output_counter(difference + fresh_counter);
                clear_duck(effects);
                publish_lazy(effects, 0);
            } else {
                publish_lazy(effects, 1);
            }
            tail(amount, step_b, effects);
            return;
        }
        if (remaining != 0) { tail(amount, step_b, effects); return; }
    }
    state.clear_words30[0] = 3;
    auto& remaining = state.clear_words30[2];
    if (remaining == 0) {
        state.clear_words30[0] = 0;
        tail(amount, step_b, effects);
        return;
    }
    --remaining;
    const auto phase_shared = effects.shared_object();
    auto phase_current = effects.shared_current(phase_shared);
    if (signed_word(phase_current) < signed_word(count)) {
        if (effects.publish_blocker() == 0 && effects.publish_enabled() != 0) {
            const auto object = effects.published_object();
            effects.write_published_byte(object, 0);
            const auto refreshed_shared = effects.shared_object();
            phase_current = effects.shared_current(refreshed_shared);
        }
    }
    const auto fresh_counter = effects.counter();
    effects.write_output_counter(count - phase_current + fresh_counter);
    tail(amount, step_b, effects);
}

} // namespace fc
