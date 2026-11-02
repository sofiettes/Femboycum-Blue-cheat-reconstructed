#include "fc/point_calculator.hpp"

#include <bit>
#include <cstddef>
#include <emmintrin.h>
#include <type_traits>

namespace fc {
namespace {
template<class Storage>
std::uint32_t word(const Storage& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4)
        throw UnsupportedPointCalculatorPath("point-calculator DWORD is unavailable");
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
        (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
        (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}
template<class Storage>
void store(Storage& bytes, std::size_t offset, std::uint32_t value) noexcept {
    for (unsigned i = 0; i < 4; ++i)
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (i * 8));
}
std::int32_t signed_bits(std::uint32_t value) noexcept { return std::bit_cast<std::int32_t>(value); }
std::uint32_t raw(std::int32_t value) noexcept { return std::bit_cast<std::uint32_t>(value); }
__m128 scalar(std::uint32_t value) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(signed_bits(value)));
}
__m128 pair(PointScalarBits2 value) noexcept {
    return _mm_castsi128_ps(_mm_set_epi32(0, 0, signed_bits(value[1]), signed_bits(value[0])));
}
std::uint32_t low(__m128 value) noexcept { return raw(_mm_cvtsi128_si32(_mm_castps_si128(value))); }
PointScalarBits2 low_pair(__m128 value) noexcept {
    return {low(value), low(_mm_shuffle_ps(value, value, 0x55))};
}
bool above(__m128 left, __m128 right) noexcept {
    return (_mm_movemask_ps(_mm_cmpgt_ss(left, right)) & 1) != 0;
}
bool ordered_ge(__m128 left, __m128 right) noexcept {
    return (_mm_movemask_ps(_mm_cmpge_ss(left, right)) & 1) != 0;
}
bool zero_or_unordered(__m128 value) noexcept {
    return (_mm_movemask_ps(_mm_or_ps(_mm_cmpeq_ss(value, _mm_setzero_ps()),
        _mm_cmpunord_ss(value, _mm_setzero_ps()))) & 1) != 0;
}
bool ordered_nonzero(__m128 value) noexcept { return !zero_or_unordered(value); }
std::uint32_t bit_for(std::uint32_t kind) noexcept { return 1u << (kind & 31u); }

// These preserve the native packed XY/Z operations, including the otherwise
// unused upper lanes subsequently saved and reused by the SIMD basis.
struct Direction { PointScalarBits3 xyz; std::uint32_t alignment{}; __m128 xy; __m128 z; __m128 length; };
Direction normalize(__m128 xy, __m128 z, bool epsilon_first) noexcept {
    auto z_squared = _mm_mul_ss(z, z);
    auto xy_squared = _mm_mul_ps(xy, xy);
    z_squared = _mm_add_ss(z_squared, xy_squared);
    xy_squared = _mm_shuffle_ps(xy_squared, xy_squared, 0x55);
    xy_squared = _mm_add_ss(xy_squared, z_squared);
    const auto length = _mm_sqrt_ss(xy_squared);
    const auto denominator = epsilon_first ? _mm_add_ss(scalar(0x34000000u), length) :
        _mm_add_ss(length, scalar(0x34000000u));
    auto reciprocal = _mm_div_ss(scalar(0x3F800000u), denominator);
    z = epsilon_first ? _mm_mul_ss(reciprocal, z) : _mm_mul_ss(z, reciprocal);
    reciprocal = _mm_shuffle_ps(reciprocal, reciprocal, 0);
    xy = _mm_mul_ps(reciprocal, xy);
    const auto result = low_pair(xy);
    return {{result[0], result[1], low(z)}, 0, xy, z, length};
}
void finish_ray(PointScalarActorRay& ray, __m128 xy, __m128 z) noexcept {
    const auto delta = low_pair(xy);
    ray.delta = {delta[0], delta[1], low(z)};
    xy = _mm_mul_ps(xy, xy);
    z = _mm_mul_ss(z, z);
    z = _mm_add_ss(z, xy);
    xy = _mm_shuffle_ps(xy, xy, 0x55);
    xy = _mm_add_ss(xy, z);
    ray.swept = static_cast<std::uint8_t>(ordered_nonzero(xy));
    ray.extents = {};
    ray.transform_token = 0;
    ray.is_ray = 1;
    ray.start_offset = {};
}
PointScalarToken checked_actor(PointScalarToken actor) {
    if (actor != 0 && actor <= 0xFFFu)
        throw UnsupportedPointCalculatorPath("low nonzero local-actor pointer enters an unsupported native path");
    return actor;
}
template<class Point>
bool ray_test(Point& point, CandidateResultRecord& candidate,
    PointScalarActorRay& ray, PointRayResult& result, std::uint32_t saved_index,
    const PointScalarBits3& origin, std::uint32_t scale, std::uint32_t pose,
    PointCalculatorEffects& effects) {
    const auto mode = word(point, 0x1C);
    PointRayThresholds thresholds;
    for (std::size_t i = 0; i < thresholds.size(); ++i)
        thresholds[i] = word(candidate, 0x20 + i * 4);
    const auto entries = effects.ray_entries(saved_index);
    const auto primitives = effects.pose_primitives(candidate, pose);
    return test_point_ray_ordinary({ray.start, ray.delta}, entries, primitives,
        result, origin, scale, thresholds, mode);
}
template<class Point>
std::uint32_t condition(Point& point, CandidateResultRecord& candidate,
    PointCalculatorEffects& effects) {
    if (candidate[0x1A] != 0 && (word(point, 0x1C) & 0xFFFFFFFEu) != 2u) return 1;
    if (candidate[0xCB] != 0) return 1;
    auto config = word(candidate, 0xCC);
    const auto selector = word(point, 0x18);
    const auto object = effects.condition_object();
    if (object != 0) {
        const auto value = effects.condition_value(object);
        if (selector != 0 && value != 0) return 0;
    }
    if (selector > 18u) return 0;
    switch (selector) {
    case 0: return (config & 0xFFFFFF00u) | (config & 1u); //AND BL,1, not AND EBX,1.
    case 3: return (config & 4u) >> 2;
    case 4: case 5: case 6: return (config & 2u) >> 1;
    case 7: case 8: case 9: case 10: return (config & 16u) >> 4;
    case 11: case 12: return (config & 32u) >> 5;
    case 15: case 16: case 17: case 18: return (config & 8u) >> 3;
    default: return 0;
    }
}
struct Basis { __m128 at210, at220, at230, at240; };
Basis basis(__m128 xy, __m128 z) noexcept {
    const auto zero = _mm_setzero_ps();
    const auto equal = _mm_and_ps(_mm_cmpeq_ps(xy, zero),
        _mm_cmpeq_ps(_mm_shuffle_ps(xy, xy, 0x55), zero));
    if ((_mm_movemask_ps(equal) & 1) != 0)
        return {_mm_xor_ps(z, _mm_set1_ps(-0.0f)), zero, scalar(0xBF800000u), zero};
    auto x1 = _mm_mul_ps(xy, xy);
    auto x7 = _mm_xor_ps(_mm_set1_ps(-0.0f), xy);
    auto x5 = _mm_mul_ps(_mm_shuffle_ps(z, z, 0), x7);
    auto x2 = _mm_mul_ps(x5, x5);
    auto x0 = _mm_add_ps(_mm_shuffle_ps(x1, x1, 0x55), x1);
    x1 = _mm_mul_ps(x0, x0);
    auto x3 = _mm_add_ps(_mm_shuffle_ps(x2, x2, 0x55), x2);
    x3 = _mm_add_ps(x3, x1);
    x1 = _mm_unpacklo_ps(x0, x3);
    x3 = _mm_rsqrt_ps(x1);
    x2 = _mm_mul_ps(x1, x3);
    const auto x4 = _mm_mul_ps(_mm_set1_ps(-0.5f), x2);
    x2 = _mm_mul_ps(x2, x3);
    x2 = _mm_add_ps(x2, _mm_set1_ps(-3.0f));
    x2 = _mm_mul_ps(x2, x4);
    x1 = _mm_and_ps(x1, _mm_castsi128_ps(_mm_set1_epi32(0x7FFFFFFF)));
    x3 = _mm_cmple_ps(_mm_castsi128_ps(_mm_set1_epi32(0x00800000)), x1);
    x3 = _mm_and_ps(x3, x2);
    x3 = _mm_add_ps(x3, _mm_castsi128_ps(_mm_set_epi32(0, 0, 0x34000000, 0x34000000)));
    x2 = _mm_rcp_ps(x3);
    x3 = _mm_mul_ps(x3, x2);
    x1 = _mm_sub_ps(_mm_castsi128_ps(_mm_set_epi32(0, 0, 0x3F800000, 0x3F800000)), x3);
    x1 = _mm_mul_ps(x1, x2);
    x1 = _mm_add_ps(x1, x2);
    x7 = _mm_mul_ss(x7, x1);
    x3 = _mm_shuffle_ps(x1, x1, 0x55);
    x2 = _mm_mul_ss(x3, x5);
    x5 = _mm_shuffle_ps(x5, xy, 0x55);
    x5 = _mm_shuffle_ps(x5, xy, 0x52);
    x5 = _mm_mul_ps(x5, x1);
    x3 = _mm_mul_ss(x3, x0);
    return {x2, x5, x7, x3};
}
void sample_ray(PointScalarActorRay& ray, PointRayResult& result,
    const PointScalarBits3& direction, const Basis& axes, std::uint32_t index,
    std::span<const std::uint8_t> reference, PointCalculatorEffects& effects) {
    auto x1 = pair(effects.sample_pair(index));
    auto x0 = _mm_shuffle_ps(x1, x1, 0x55);
    auto x2 = _mm_mul_ss(x1, axes.at230);
    auto x3 = _mm_unpacklo_ps(scalar(direction[0]), x2);
    x2 = _mm_mul_ss(x0, axes.at210);
    x1 = _mm_mul_ps(x1, axes.at220);
    x3 = _mm_add_ps(x3, x1);
    x2 = _mm_unpacklo_ps(x2, scalar(direction[1]));
    const auto parameters = effects.parameter_object();
    x2 = _mm_add_ps(x2, x3);
    x1 = scalar(effects.read_word(parameters, 0x10C));
    x0 = _mm_mul_ss(x0, axes.at240);
    x0 = _mm_add_ss(x0, scalar(direction[2]));
    x0 = _mm_mul_ss(x0, x1);
    x1 = _mm_shuffle_ps(x1, x1, 0);
    x1 = _mm_mul_ps(x1, x2);
    finish_ray(ray, x1, x0);
    const auto z = word(reference, 8);
    const auto x = word(reference, 0);
    const auto y = word(reference, 4);
    ray.start = {x, y, z};
    store(result, 0x14, 0x3F800000u);
}
template<class Point>
void add_mask(Point& point, std::uint32_t index) {
    if (index >= 128u)
        throw UnsupportedPointCalculatorPath("successful sample enters terminal4149DBD7");
    const auto offset = static_cast<std::size_t>(0x40u + (index >> 5) * 4u);
    store(point, offset, word(point, offset) | bit_for(index));
}
template<class Point>
void sample_policy(Point& point, CandidateResultRecord& candidate,
    PointScalarActorRay& ray, PointRayResult& result, const Direction& initial,
    const PointScalarBits3& scale_origin, std::uint32_t scale, std::uint32_t saved_index,
    std::uint32_t saved_condition, std::span<const std::uint8_t> reference,
    PointCalculatorEffects& effects) {
    const auto entry = word(candidate, 4);
    const auto flags = effects.read_word(entry, 0xB0);
    std::uint8_t extra = 0;
    if ((flags & 0x20u) != 0) {
        extra = static_cast<std::uint8_t>(saved_condition);
        if (word(candidate, 0xE0) == 1u || (flags & 0x100u) != 0) extra = 0;
    }
    const auto axes = basis(initial.xy, initial.z);
    const auto miss_limit = 128u - word(candidate, 0x64);
    const auto extra_count = word(candidate, 0xD8);
    std::uint32_t successes = 0, attempts = 0;
    for (std::uint32_t group = 0; group != 11; ++group) {
        const auto begin = effects.sample_group_word(group, 0);
        const auto end = effects.sample_group_word(group, 4);
        const auto count = end - begin;
        auto next_attempts = attempts;
        const auto before_successes = successes;
        bool matching_kinds = true;
        // SUB/JLE compares the original signed operands, retaining OF.
        if (signed_bits(end) > signed_bits(begin)) {
            auto kinds = bit_for(word(point, 0x1C));
            next_attempts = attempts + count;
            auto index = begin;
            do {
                if (signed_bits(attempts - successes) > signed_bits(miss_limit)) goto summary;
                sample_ray(ray, result, initial.xyz, axes, index, reference, effects);
                bool accepted = ray_test(point, candidate, ray, result, saved_index,
                    scale_origin, scale, word(candidate, 0x134), effects);
                if (accepted) {
                    kinds |= bit_for(word(result, 4));
                    if (extra != 0) {
                        store(result, 0x14, 0x3F800000u);
                        if (signed_bits(extra_count) > 0) {
                            for (std::uint32_t pose = 0; pose != extra_count; ++pose) {
                                if (pose == word(candidate, 0xDC)) continue;
                                if (!ray_test(point, candidate, ray, result, saved_index,
                                        scale_origin, scale, pose, effects)) {
                                    accepted = false;
                                    break;
                                }
                                kinds |= bit_for(word(result, 4));
                            }
                        }
                    }
                    if (accepted) { add_mask(point, index); ++successes; }
                }
                ++attempts;
                ++index;
            } while (index != end);
            matching_kinds = kinds == bit_for(word(point, 0x1C));
        }
        if (matching_kinds && successes - before_successes == count) {
            auto remaining = effects.sample_group_word(group, 4);
            if (signed_bits(remaining) <= 127) {
                const auto bound = remaining >= 129u ? remaining : 128u;
                do {
                    if (remaining == bound)
                        throw UnsupportedPointCalculatorPath("remaining range enters terminal4149DBD7");
                    add_mask(point, remaining);
                    ++remaining;
                } while (remaining != 128u);
                remaining = effects.sample_group_word(group, 4);
            }
            successes = successes - remaining + 128u;
            goto summary;
        }
        attempts = next_attempts;
    }
summary:
    auto percentage = _mm_cvtsi32_ss(_mm_setzero_ps(), signed_bits(successes));
    percentage = _mm_mul_ss(percentage, scalar(0x3F480000u)); //0.78125
    store(point, 0x34, low(percentage));
}
}

UnsupportedPointCalculatorPath::UnsupportedPointCalculatorPath(const char* reason)
    : std::runtime_error(reason) {}

template<class Point>
void calculate_point_impl(Point& point, CandidateResultRecord& candidate,
    std::span<const std::uint8_t> reference, std::uint8_t option,
    const PointCalculatorIncomingScratch& incoming, PointCalculatorEffects& effects) {
    const bool angular = [&] {
        if constexpr (std::is_same_v<Point, CandidatePointResult>)
            return effects.angular_gate(point, reference);
        else return effects.angular_gate_view(CandidatePointConstView{point}, reference);
    }();
    if (!angular) return;
    const auto cell = effects.metadata_cell(word(candidate, 0));
    const auto metadata = cell == 0 ? 0u : effects.read_word(cell, 0);
    const auto selector = effects.metadata_selector(word(candidate, 0));
    const auto relative = effects.read_word(metadata, 0xB0);
    const auto metadata_count = effects.read_word(metadata, 0xAC);
    const auto header = signed_bits(metadata_count) < signed_bits(selector) ? 0u :
        metadata + relative + selector * 12u;
    const auto point_selector = word(point, 0x18);
    const auto row_relative = effects.read_word(header, 8);
    const auto row = header + row_relative + point_selector * 68u;
    const auto row_count = effects.read_word(header, 4);
    const auto selected = signed_bits(row_count) >= signed_bits(point_selector) ? row : 0u;
    store(point, 0x1C, effects.read_word(selected, 4));

    const auto point_z = scalar(word(point, 8));
    const auto reference_z = word(reference, 8);
    const auto dz = _mm_sub_ss(point_z, scalar(reference_z));
    const auto point_xy = pair({word(point, 0), word(point, 4)});
    const auto reference_xy_bits = PointScalarBits2{word(reference, 0), word(reference, 4)};
    const auto reference_xy = pair(reference_xy_bits);
    const auto initial = normalize(_mm_sub_ps(point_xy, reference_xy), dz, false);
    auto direction = initial.xyz;
    const auto initial_parameters = effects.parameter_object();
    const auto range = scalar(effects.read_word(initial_parameters, 0x10C));
    const auto delta_z = _mm_mul_ss(range, initial.z);
    const auto delta_xy = _mm_mul_ps(_mm_shuffle_ps(range, range, 0), initial.xy);
    PointScalarActorRay ray;
    finish_ray(ray, delta_xy, delta_z);
    ray.start = {reference_xy_bits[0], reference_xy_bits[1], reference_z};
    const auto poses = [&] {
        if constexpr (std::is_same_v<Point, CandidatePointResult>)
            return effects.pose_count(point, candidate, {ray.start, ray.delta});
        else return effects.pose_count_view(CandidatePointConstView{point}, candidate, {ray.start, ray.delta});
    }();
    store(point, 0x2C, raw(poses));
    point[0x25] = static_cast<std::uint8_t>(poses >= signed_bits(word(candidate, 0xD8)));
    const auto saved_condition = condition(point, candidate, effects);
    if (static_cast<std::uint8_t>(saved_condition) != 0 && point[0x25] == 0) return;
    const auto saved_index = word(candidate, 0x4C);
    if (saved_index >= 65u)
        throw UnsupportedPointCalculatorPath("candidate index>=65 enters an unsupported native path");
    auto scale = effects.scale_return_bits(word(candidate, 0));
    const auto scale_entry = word(candidate, 4);
    const auto origin_z = effects.read_word(scale_entry, 8);
    const auto origin_xy = effects.read_pair(scale_entry, 0);
    PointScalarBits3 scale_origin{origin_xy[0], origin_xy[1], origin_z};
    PointRayResult result{};
    store(result, 0x14, 0x3F800000u);
    if (!ray_test(point, candidate, ray, result, saved_index, scale_origin, scale,
            word(candidate, 0x134), effects)) return;
    auto fraction = scalar(word(result, 0x14));
    auto hit_xy = _mm_mul_ps(_mm_unpacklo_ps(fraction, fraction), pair({ray.delta[0], ray.delta[1]}));
    hit_xy = _mm_add_ps(hit_xy, pair({ray.start[0], ray.start[1]}));
    const auto hit_xy_bits = low_pair(hit_xy);
    auto hit_z = _mm_mul_ss(fraction, scalar(ray.delta[2]));
    hit_z = _mm_add_ss(hit_z, scalar(ray.start[2]));
    const PointScalarBits3 endpoint{hit_xy_bits[0], hit_xy_bits[1], low(hit_z)};
    // These are the same native scratch bytes later passed to policy adjustment.
    for (std::size_t i = 0; i != 3; ++i) store(result, 8 + i * 4, endpoint[i]);
    const auto result_kind = word(result, 4);
    auto selected_row = row;
    if (result_kind != word(point, 0x1C)) {
        const auto new_selector = word(result, 0);
        const auto offset = effects.read_word(header, 8);
        const auto proposed = header + offset + new_selector * 68u;
        const auto count = effects.read_word(header, 4);
        selected_row = signed_bits(count) >= signed_bits(new_selector) ? proposed : 0u;
        store(point, 0x18, new_selector);
        store(point, 0x1C, result_kind);
    }
    store(point, 0x38, effects.read_word(selected_row, 0x30));

    auto context = incoming.scalar_context;
    for (std::size_t i = 0; i != 0x10; ++i) context[i] = 0;
    store(context, 0x10, 4); store(context, 0x14, 0); store(context, 0x18, 0x10001);
    context[0x1C] = 0;
    store(context, 0x20, 0); store(context, 0x24, 0x3F7D70A4u);
    for (std::size_t i = 0x28; i != 0x68; ++i) context[i] = 0;
    store(context, 0x70, 0x3F800000u);
    for (std::size_t i = 0x74; i != 0x80; ++i) context[i] = 0;
    for (std::size_t i = 0x88; i != context.size(); ++i) context[i] = 0;
    store(context, 0, checked_actor(effects.local_actor()));
    store(context, 4, word(candidate, 0));
    const auto current = effects.current_word();
    store(context, 0xC, raw(current));
    const auto parameters = effects.parameter_object();
    store(context, 8, parameters);
    const auto profile = effects.profile_object();
    const auto profile_nested = effects.read_word(profile, 0x5D64);
    const auto profile_index = effects.read_word(profile_nested, 0x2CC);
    if (profile_index >= 16u)
        throw UnsupportedPointCalculatorPath("profile index>=16 enters an unsupported native path");
    const auto profile_offset = profile_index * 0xA30u;
    const auto choice = effects.read_byte(profile, profile_offset + 0x67CE);
    context[0x18] = effects.read_byte(profile, profile_offset + (choice == 0 ? 0x67CCu : 0x67CDu));
    context[0x1A] = 0; context[0x1B] = 1;
    const auto minimum = _mm_cvtsi32_ss(_mm_setzero_ps(), signed_bits(word(candidate, 0x54)));
    store(context, 0x24, low(minimum));
    if (current != 31) {
        const auto kind = word(point, 0x1C);
        const auto scalar_scale = effects.read_word(parameters, 0xF4);
        const auto ratio = effects.read_word(parameters, 0xF8);
        const auto transformed = effects.transform_return_bits(word(candidate, 0), low(minimum), ratio, scalar_scale, kind);
        const auto square = _mm_mul_ss(scalar(word(context, 0x24)), scalar(word(context, 0x24)));
        store(context, 0x24, low(_mm_div_ss(square, scalar(transformed))));
    }
    const auto actor = checked_actor(effects.local_actor());
    const auto filter = effects.construct_filter(actor, 0, 0);
    effects.write_word(filter, 0, 0x42067C34u);
    const auto cached_kind = word(result, 4);
    context[0x1B] = 1;
    const auto live_z = word(reference, 8);
    store(context, 0x34, live_z);
    const auto endpoint_dz = _mm_sub_ss(scalar(endpoint[2]), scalar(live_z));
    const auto live_xy = PointScalarBits2{word(reference, 0), word(reference, 4)};
    store(context, 0x2C, live_xy[0]); store(context, 0x30, live_xy[1]);
    const auto towards = normalize(_mm_sub_ps(pair({endpoint[0], endpoint[1]}), pair(live_xy)), endpoint_dz, true);
    for (std::size_t i = 0; i != 3; ++i) store(context, 0x38 + i * 4, towards.xyz[i]);
    store(context, 0x28, low(towards.length));
    PointScalarTarget target{endpoint[0], endpoint[1], endpoint[2], (incoming.target_option_word & 0xFFFFFF00u) | 1u};
    auto calculated = effects.scalar_return_bits(context, filter, target);
    if (above(scalar(calculated), _mm_setzero_ps()) && word(context, 0xC) != 31u) {
        const auto scalar_actor = word(context, 4);
        const auto scalar_parameters = word(context, 8);
        const auto scalar_scale = effects.read_word(scalar_parameters, 0xF4);
        const auto ratio = effects.read_word(scalar_parameters, 0xF8);
        calculated = effects.transform_return_bits(scalar_actor, calculated, ratio, scalar_scale, cached_kind);
    }
    if (!ordered_ge(scalar(calculated), minimum)) return;
    store(point, 0x3C, calculated);
    point[0x24] = static_cast<std::uint8_t>(signed_bits(word(context, 0x10)) < 4);
    for (std::size_t i = 0; i != 3; ++i) store(point, 0xC + i * 4, endpoint[i]);
    const auto truncated = _mm_cvttss_si32(scalar(calculated));
    bool secondary = false;
    if (truncated > 0) {
        const auto numerator = word(candidate, 0x50) + raw(truncated) - 1u;
        const auto quotient = signed_bits(numerator) / truncated;
        const auto count = quotient >= 2 ? raw(quotient) : 1u;
        store(point, 0x30, count);
        secondary = count < 2u || (count == 2u && effects.secondary_gate());
    } else store(point, 0x30, 0x7FFFFFFFu);
    point[0x23] = static_cast<std::uint8_t>(secondary);
    if (option != 0) { point[0x20] = 1; return; }
    candidate[0x1B] = 1;
    const auto adjustment = effects.adjustment_object();
    const auto sample_gate = effects.read_word(adjustment, 0xE8);
    if (zero_or_unordered(scalar(sample_gate))) {
        store(point, 0x34, 0x42C80000u);
        for (std::size_t offset = 0x40; offset != 0x50; offset += 4) store(point, offset, 0xFFFFFFFFu);
    } else {
        sample_policy(point, candidate, ray, result, initial, scale_origin, scale,
            saved_index, saved_condition, reference, effects);
        if (signed_bits(word(candidate, 0x60)) > _mm_cvttss_si32(scalar(word(point, 0x34)))) return;
    }
    auto* active_candidate = &candidate;
    if (candidate[0x138] != 0) {
        if constexpr (std::is_same_v<Point, CandidatePointResult>)
            effects.adjust_policy({point, active_candidate, result, saved_index, ray,
                scale_origin, scale, direction, reference});
        else effects.adjust_policy_view({point, active_candidate, result, saved_index, ray,
            scale_origin, scale, direction, reference});
    }
    point[0x20] = 1;
    if (!active_candidate)
        throw UnsupportedPointCalculatorPath("final candidate pointer is null");
    const auto final_context = effects.context_for_index(word(*active_candidate, 0x4C));
    const auto kind = word(point, 0x1C);
    std::uint32_t counter_offset;
    switch (kind) {
    case 1: counter_offset = 0x54; break;
    case 3: counter_offset = 0x58; break;
    case 6: counter_offset = 0x60; break;
    case 7: counter_offset = 0x5C; break;
    default: return;
    }
    const auto counter = effects.current_counter();
    effects.write_word(final_context, counter_offset, counter);
}

void calculate_point_ordinary(CandidatePointResult& point, CandidateResultRecord& candidate,
    std::span<const std::uint8_t> reference, std::uint8_t option,
    const PointCalculatorIncomingScratch& incoming, PointCalculatorEffects& effects) {
    calculate_point_impl(point, candidate, reference, option, incoming, effects);
}

void calculate_point_ordinary(CandidatePointView point, CandidateResultRecord& candidate,
    std::span<const std::uint8_t> reference, std::uint8_t option,
    const PointCalculatorIncomingScratch& incoming, PointCalculatorEffects& effects) {
    calculate_point_impl(point, candidate, reference, option, incoming, effects);
}

} // namespace fc
