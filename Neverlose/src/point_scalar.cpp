#include "fc/point_scalar.hpp"

#include <bit>
#include <cstddef>
#include <xmmintrin.h>
#include <emmintrin.h>

namespace fc {
namespace {
using namespace point_scalar_detail;
using F = __m128;

F scalar(std::uint32_t value) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(std::bit_cast<std::int32_t>(value)));
}
F pair(PointScalarBits2 value) noexcept {
    return _mm_castsi128_ps(_mm_setr_epi32(std::bit_cast<std::int32_t>(value[0]),
        std::bit_cast<std::int32_t>(value[1]), 0, 0));
}
F xy(const PointScalarBits3& value) noexcept { return pair({value[0], value[1]}); }
F y(F value) noexcept { return _mm_shuffle_ps(value, value, 0x55); }
std::uint32_t bits(F value) noexcept {
    return std::bit_cast<std::uint32_t>(_mm_cvtsi128_si32(_mm_castps_si128(value)));
}
PointScalarBits3 vector_bits(F pair_value, F last) noexcept {
    return {bits(pair_value), bits(y(pair_value)), bits(last)};
}
F sqrt_scalar(F value) noexcept { return _mm_sqrt_ss(_mm_move_ss(_mm_setzero_ps(), value)); }
F negate(F value) noexcept { return _mm_xor_ps(value, scalar(0x80000000u)); }
F integer(std::uint32_t value) noexcept {
    return _mm_cvtsi32_ss(_mm_setzero_ps(), std::bit_cast<std::int32_t>(value));
}
double widened(F value) noexcept { return _mm_cvtsd_f64(_mm_cvtss_sd(_mm_setzero_pd(), value)); }
bool above(F left, F right) noexcept { return _mm_ucomigt_ss(left, right) != 0; }
bool above_equal(F left, F right) noexcept { return _mm_ucomige_ss(left, right) != 0; }
bool ordered_nonzero(F value) noexcept {
    const auto zero = _mm_setzero_ps();
    return (_mm_movemask_ps(_mm_and_ps(_mm_cmpneq_ss(value, zero), _mm_cmpord_ss(value, zero))) & 1) != 0;
}
F ctx(const PointScalarContext& context, std::size_t offset) noexcept { return scalar(word(context, offset)); }
F ctx_pair(const PointScalarContext& context, std::size_t offset) noexcept {
    return pair({word(context, offset), word(context, offset + 4)});
}
std::uint32_t external_word(PointScalarEffects& effects, PointScalarToken object,
                            std::uint32_t offset) {
    if (object == 0) throw UnsupportedPointScalarPath("unresolved scalar object pointer");
    return effects.read_word(object, offset);
}
F field(PointScalarEffects& effects, PointScalarToken object, std::uint32_t offset) {
    return scalar(external_word(effects, object, offset));
}
std::int32_t signed_short(const PointScalarContext& context, std::size_t offset) noexcept {
    const auto value = static_cast<std::uint16_t>(context[offset]) |
                       static_cast<std::uint16_t>(static_cast<std::uint16_t>(context[offset + 1]) << 8);
    return std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(value));
}
std::uint32_t trace_word(const PointScalarTraceBytes& trace, std::size_t offset) noexcept {
    return static_cast<std::uint32_t>(trace[offset]) |
           (static_cast<std::uint32_t>(trace[offset + 1]) << 8) |
           (static_cast<std::uint32_t>(trace[offset + 2]) << 16) |
           (static_cast<std::uint32_t>(trace[offset + 3]) << 24);
}

// Native grouping y²+(z²+x²), used on the negative-start/interior branches.
F length_y_zx(F delta_xy, F delta_z) noexcept {
    const auto squares = _mm_mul_ps(delta_xy, delta_xy);
    const auto zx = _mm_add_ss(_mm_mul_ss(delta_z, delta_z), squares);
    return sqrt_scalar(_mm_add_ss(y(squares), zx));
}

F segment_distance(F center_xy, F center_z, F origin_xy, F origin_z,
                   F end_xy, F end_z) noexcept {
    const auto direction_xy = _mm_sub_ps(end_xy, origin_xy);
    const auto direction_z = _mm_sub_ss(end_z, origin_z);
    const auto length = length_y_zx(direction_xy, direction_z);
    const auto zero = _mm_setzero_ps();
    const auto nonzero = _mm_cmpneq_ss(length, zero);
    const auto denominator = _mm_or_ps(_mm_and_ps(nonzero, length),
        _mm_andnot_ps(nonzero, scalar(0x3F800000u)));
    const auto reciprocal = _mm_div_ss(scalar(0x3F800000u), denominator);
    const auto normalized_z = _mm_mul_ss(direction_z, reciprocal);
    const auto normalized_xy = _mm_mul_ps(_mm_shuffle_ps(reciprocal, reciprocal, 0), direction_xy);
    const auto from_origin_xy = _mm_sub_ps(center_xy, origin_xy);
    const auto from_origin_z = _mm_sub_ss(center_z, origin_z);
    const auto products = _mm_mul_ps(normalized_xy, from_origin_xy);
    const auto projection = _mm_add_ss(_mm_mul_ss(normalized_z, from_origin_z),
        _mm_add_ss(y(products), products));
    if (!above_equal(projection, zero)) return negate(length_y_zx(from_origin_xy, from_origin_z));
    if (above(projection, length)) {
        // This endpoint branch has z²+(x²+y²), unlike the other two branches.
        const auto delta_xy = _mm_sub_ps(center_xy, end_xy);
        const auto delta_z = _mm_sub_ss(center_z, end_z);
        const auto squares = _mm_mul_ps(delta_xy, delta_xy);
        const auto xy_sum = _mm_add_ss(squares, y(squares));
        return negate(sqrt_scalar(_mm_add_ss(_mm_mul_ss(delta_z, delta_z), xy_sum)));
    }
    const auto closest_z = _mm_add_ss(origin_z, _mm_mul_ss(normalized_z, projection));
    const auto closest_xy = _mm_add_ps(origin_xy,
        _mm_mul_ps(_mm_shuffle_ps(projection, projection, 0), normalized_xy));
    return length_y_zx(_mm_sub_ps(center_xy, closest_xy), _mm_sub_ss(center_z, closest_z));
}

void alternate_trace(PointScalarContext& context, const PointScalarBits3& cached_end,
                     PointScalarEffects& effects) {
    if (word(context, 4) == 0) {
        const auto filter = word(context, 0xD4);
        const auto mask = 0x0600400Bu | (context[0x1B] == 0 ? 0x40000000u : 0u);
        const auto end_z = _mm_add_ss(_mm_mul_ss(ctx(context, 0x40), scalar(0x42200000u)),
                                      scalar(cached_end[2]));
        const auto end_xy = _mm_add_ps(_mm_mul_ps(ctx_pair(context, 0x38),
            _mm_set1_ps(40.0f)), xy(cached_end));
        auto end = vector_bits(end_xy, end_z);
        effects.trace_without_target(context, end, mask, filter);
        return;
    }

    // Native builds the extended endpoint as scalar x plus packed yz.
    const auto extended_x = _mm_add_ss(_mm_mul_ss(ctx(context, 0x38), scalar(0x42200000u)),
                                       scalar(cached_end[0]));
    const auto extended_yz = _mm_add_ps(pair({cached_end[1], cached_end[2]}),
        _mm_mul_ps(ctx_pair(context, 0x3C), _mm_set1_ps(40.0f)));
    const auto old_hit_z = ctx(context, 0x58);
    const auto old_origin_z = ctx(context, 0x34);
    const auto old_origin_x = ctx(context, 0x2C);
    const auto old_origin_y = ctx(context, 0x30);
    const auto dx = _mm_sub_ss(old_origin_x, extended_x);
    const auto dy = _mm_sub_ss(old_origin_y, extended_yz);
    const auto dz = _mm_sub_ss(old_origin_z, y(extended_yz));
    const auto xy_squares = _mm_add_ss(_mm_mul_ss(dy, dy), _mm_mul_ss(dx, dx));
    const auto squared_length = _mm_add_ss(_mm_mul_ss(dz, dz), xy_squares);
    const auto estimate = _mm_rsqrt_ss(_mm_move_ss(_mm_setzero_ps(), squared_length));
    const auto correction = _mm_add_ss(_mm_mul_ss(_mm_mul_ss(squared_length, estimate), estimate),
                                       scalar(0xC0400000u));
    const auto half_estimate = _mm_mul_ss(estimate, scalar(0xBF000000u));
    const auto old_hit_y = ctx(context, 0x54);
    const auto old_hit_x = ctx(context, 0x50);
    const auto mask = 0x0600400Bu | (context[0x1B] == 0 ? 0x40000000u : 0u);
    const auto entity = word(context, 4);
    const auto ray_origin_x = ctx(context, 0x2C);
    const auto ray_origin_yz = ctx_pair(context, 0x30);
    const auto ray_dx = _mm_sub_ss(extended_x, ray_origin_x);
    const auto ray_dyz = _mm_sub_ps(extended_yz, ray_origin_yz);
    const auto ray_squares_yz = _mm_mul_ps(ray_dyz, ray_dyz);
    const auto ray_squared = _mm_add_ss(_mm_add_ss(y(ray_squares_yz), ray_squares_yz),
                                        _mm_mul_ss(ray_dx, ray_dx));
    PointScalarActorRay ray{};
    ray.start = {bits(ray_origin_x), bits(ray_origin_yz), bits(y(ray_origin_yz))};
    ray.delta = {bits(ray_dx), bits(ray_dyz), bits(y(ray_dyz))};
    ray.swept = static_cast<std::uint8_t>(ordered_nonzero(ray_squared));

    const auto bounds = effects.bounds_offset();
    if (bounds == 0) throw UnsupportedPointScalarPath("uninitialized scalar bounds cache");
    const auto high_z = field(effects, entity, bounds + 0x1Cu);
    const auto low_z = field(effects, entity, bounds + 0x10u);
    auto center_z = _mm_add_ss(high_z, low_z);
    const auto low_xy = pair(effects.read_pair(entity, bounds + 8u));
    const auto high_xy = pair(effects.read_pair(entity, bounds + 0x14u));
    auto center_xy = _mm_add_ps(high_xy, low_xy);
    center_z = _mm_mul_ss(center_z, scalar(0x3F000000u));
    center_xy = _mm_mul_ps(center_xy, _mm_set1_ps(0.5f));
    const auto origin = effects.origin_offset();
    center_z = _mm_add_ss(center_z, field(effects, entity, origin + 8u));
    const auto live_origin_z = ctx(context, 0x34);
    center_xy = _mm_add_ps(pair(effects.read_pair(entity, origin)), center_xy);
    const auto live_origin_xy = ctx_pair(context, 0x2C);
    const auto extended_xy = pair({bits(extended_x), bits(extended_yz)});
    const auto extended_z = y(extended_yz);
    const auto distance = segment_distance(center_xy, center_z, live_origin_xy, live_origin_z,
                                           extended_xy, extended_z);
    if (!above_equal(distance, _mm_setzero_ps()) || above(distance, scalar(0x42700000u))) return;
    if (!effects.environment_matches(PointScalarEnvironment::ActorTrace))
        throw UnsupportedPointScalarPath("scalar actor trace environment enters an opaque path");

    const auto old_dz = _mm_sub_ss(old_hit_z, old_origin_z);
    const auto old_dy = _mm_sub_ss(old_hit_y, old_origin_y);
    const auto old_dx = _mm_sub_ss(old_hit_x, old_origin_x);
    const auto yz_sum = _mm_add_ss(_mm_mul_ss(old_dz, old_dz), _mm_mul_ss(old_dy, old_dy));
    const auto old_length = sqrt_scalar(_mm_add_ss(yz_sum, _mm_mul_ss(old_dx, old_dx)));
    const auto fraction = _mm_mul_ss(_mm_mul_ss(old_length, half_estimate), correction);
    const auto trace = effects.trace_actor(ray, mask, entity);
    if (!above(fraction, scalar(trace_word(trace, 0x2C)))) return;
    // All0x54 observed trace bytes, including raw words/flags, are copied.
    for (std::size_t i = 0; i < trace.size(); ++i) context[0x44 + i] = trace[i];
}

void append_ring(PointScalarContext& context, std::uint32_t counter, bool direct) noexcept {
    const auto remainder = std::bit_cast<std::int32_t>(counter) % 5;
    const auto offset = static_cast<std::size_t>(0x98 + remainder * 12);
    if (direct) {
        const auto first = word(context, 0x50);
        const auto second = word(context, 0x54);
        store(context, offset, first);
        store(context, offset + 4, second);
        store(context, offset + 8, word(context, 0x58));
    } else {
        const auto first = word(context, 0x50);
        store(context, offset, first);
        const auto second = word(context, 0x54);
        const auto third = word(context, 0x58);
        store(context, offset + 4, second);
        store(context, offset + 8, third);
    }
    store(context, 0x14, counter + 1u);
}

F attenuate(PointScalarContext& context, F remaining, F& accumulated,
            PointScalarToken& data, PointScalarEffects& effects, bool direct) {
    const auto travelled = direct ? _mm_mul_ss(remaining, ctx(context, 0x70)) :
                                    _mm_mul_ss(ctx(context, 0x70), remaining);
    accumulated = direct ? _mm_add_ss(travelled, accumulated) : _mm_add_ss(accumulated, travelled);
    data = word(context, 8);
    const auto counter = word(context, 0x14);
    const auto modifier = field(effects, data, 0x110);
    const auto exponent = _mm_mul_ss(accumulated, scalar(0x3B03126Fu));
    const auto factor = scalar(effects.pow_return_bits(widened(modifier), widened(exponent)));
    const auto value = _mm_mul_ss(factor, ctx(context, 0x20));
    store(context, 0x20, bits(value));
    append_ring(context, counter, direct);
    return value;
}

} // namespace

UnsupportedPointScalarPath::UnsupportedPointScalarPath(const char* reason) : std::runtime_error(reason) {}

std::uint32_t calculate_point_scalar_ordinary(PointScalarContext& context,
    PointScalarToken filter, const PointScalarTarget& target, PointScalarEffects& effects) {
    constexpr std::uint32_t failure = 0xBF800000u;
    store(context, 0x10, 4);
    store(context, 0x14, 0);
    store(context, 0xD4, filter);
    const auto initial_data = word(context, 8);
    const auto initial = integer(external_word(effects, initial_data, 0xF0));
    store(context, 0x20, bits(initial));
    const auto minimum = _mm_max_ss(ctx(context, 0x24), scalar(0x3F800000u));
    auto remaining = field(effects, initial_data, 0x10C);
    auto saved_origin = vector(context, 0x2C);
    if (above(minimum, initial)) return failure;
    auto accumulated = _mm_setzero_ps();
    for (;;) {
        remaining = _mm_sub_ss(remaining, accumulated);
        const auto end_z = _mm_add_ss(_mm_mul_ss(ctx(context, 0x40), remaining), ctx(context, 0x34));
        const auto end_xy = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(remaining, remaining, 0),
                                                 ctx_pair(context, 0x38)), ctx_pair(context, 0x2C));
        const auto cached_end = vector_bits(end_xy, end_z);
        auto end = cached_end;
        const auto current_filter = word(context, 0xD4);
        const auto mask = 0x0600400Bu | (context[0x1B] == 0 ? 0x40000000u : 0u);
        effects.trace_primary(context, end, mask, current_filter);
        if (context[0x1B] == 0 && (word(context, 0x74) & 0x40000000u) == 0)
            alternate_trace(context, cached_end, effects);

        const auto requested_entity = word(context, 4);
        const auto traced_entity = word(context, 0x90);
        bool direct{};
        if ((requested_entity == 0 || traced_entity == requested_entity) && traced_entity != 0) {
            const auto index = effects.entity_index(traced_entity);
            if (index > 0) direct = index <= effects.maximum_entity_index();
        }
        PointScalarToken data{};
        if (direct) {
            auto value = attenuate(context, remaining, accumulated, data, effects, true);
            if (context[0x1A] != 0 && context[0x1B] == 0 && word(context, 0xC) != 0x1Fu) {
                const auto kind = word(context, 0x88);
                const auto scalar_c = external_word(effects, data, 0xF4);
                const auto scalar_b = external_word(effects, data, 0xF8);
                const auto factor = scalar(effects.factor_return_bits(traced_entity, kind, scalar_c));
                const auto product = _mm_mul_ss(value, factor);
                value = scalar(effects.adjust_return_bits(traced_entity, bits(product), scalar_b, kind));
                store(context, 0x20, bits(value));
            }
            return bits(value);
        }

        if (effects.target_gate(context, saved_origin, end, bits(accumulated), bits(remaining), target))
            return word(context, 0x20);
        const auto value = attenuate(context, remaining, accumulated, data, effects, false);
        if (above(minimum, value)) return failure;
        const auto limit = ctx(context, 0x28);
        if (ordered_nonzero(limit)) {
            const auto dx = _mm_sub_ss(scalar(saved_origin[0]), ctx(context, 0x50));
            const auto dyz = _mm_sub_ps(pair({saved_origin[1], saved_origin[2]}), ctx_pair(context, 0x54));
            const auto yz_squares = _mm_mul_ps(dyz, dyz);
            const auto xy_sum = _mm_add_ss(_mm_mul_ss(dx, dx), yz_squares);
            const auto distance = sqrt_scalar(_mm_add_ss(y(yz_squares), xy_sum));
            if (above_equal(_mm_add_ss(distance, scalar(0x40800000u)), limit)) {
                store(context, 0x90, 0);
                return bits(value);
            }
        }
        if (!effects.environment_matches(PointScalarEnvironment::SurfaceLookup))
            throw UnsupportedPointScalarPath("scalar surface lookup environment enters an opaque path");
        const auto surface = effects.surface_data(signed_short(context, 0x84));
        if (surface == 0) return failure;
        bool reset{};
        if (above(accumulated, scalar(0x453B8000u))) {
            const auto penetration = field(effects, word(context, 8), 0x100);
            // UCOMISS(0,p)/JB includes unordered, not only ordered p>0.
            reset = !above_equal(_mm_setzero_ps(), penetration);
        }
        if (!reset) reset = above(scalar(0x3DCCCCCDu), field(effects, surface, 0x58));
        if (reset) store(context, 0x10, 0);
        if (context[0x18] == 0) return failure;
        if (!effects.apply_loss(context, surface)) return failure;
        if (context[0x19] != 0) return word(context, 0x20);
        // UCOMISS(minimum,C)/JBE loops on <= and unordered.
        if (above(minimum, ctx(context, 0x20))) return failure;
    }
}

} // namespace fc
