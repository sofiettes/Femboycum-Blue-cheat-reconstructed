#include "fc/shot_pair_selection.hpp"

#include <bit>
#include <cstddef>
#include <limits>
#include <xmmintrin.h>
#include <emmintrin.h>

namespace fc {
namespace {

static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559 &&
              std::numeric_limits<float>::digits == 24);

__m128 scalar(std::uint32_t value) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(std::bit_cast<std::int32_t>(value)));
}

__m128 pair(ShotPairBits2 value) noexcept {
    return _mm_castsi128_ps(_mm_setr_epi32(std::bit_cast<std::int32_t>(value[0]),
                                         std::bit_cast<std::int32_t>(value[1]), 0, 0));
}

std::uint32_t bits(__m128 value) noexcept {
    return std::bit_cast<std::uint32_t>(_mm_cvtsi128_si32(_mm_castps_si128(value)));
}

ShotPairBits3 vector_bits(__m128 xy, __m128 z) noexcept {
    return {bits(xy), bits(_mm_shuffle_ps(xy, xy, 0x55)), bits(z)};
}

__m128 lane_y(__m128 value) noexcept {
    return _mm_shuffle_ps(value, value, 0x55);
}

__m128 square_root(__m128 value) noexcept {
    return _mm_sqrt_ss(_mm_move_ss(_mm_setzero_ps(), value));
}

} // namespace

UnsupportedShotPairSelectionPath::UnsupportedShotPairSelectionPath()
    : std::runtime_error("original shot pair selection environment gate enters an opaque path") {}

void select_shot_pair_ordinary(ShotPairSelectionOutputs& outputs,
                               ShotPairEntity expected_entity,
                               ShotPairSelectionEffects& effects) {
    constexpr std::uint32_t not_selected = 0x7FFFFFFFu;
    const auto flags = effects.shot_flags180();
    if ((flags & 0x20u) == 0) {
        outputs.result[0] = not_selected;
        outputs.result[1] = not_selected;
        return;
    }

    std::array<ShotPairBits2, 5> choices{{{0, 0}, {1, 0}, {2, 0}, {}, {}}};
    std::size_t count = 3;
    if ((flags & 0x80u) != 0) choices[count++] = {3, 0};
    if ((flags & 0x40u) != 0) choices[count++] = {0, 1};

    const auto initial_impact_z = scalar(effects.impact_z_bits());
    const auto initial_origin_z = scalar(effects.shot_origin_z_bits());
    const auto delta_z = _mm_sub_ss(initial_impact_z, initial_origin_z);
    const auto initial_impact_xy = pair(effects.impact_xy_bits());
    const auto initial_origin_xy = pair(effects.shot_origin_xy_bits());
    const auto delta_xy = _mm_sub_ps(initial_impact_xy, initial_origin_xy);
    const auto squares_xy = _mm_mul_ps(delta_xy, delta_xy);
    const auto squares_z = _mm_mul_ss(delta_z, delta_z);
    const auto y_plus_z = _mm_add_ss(lane_y(squares_xy), squares_z);
    const auto length = square_root(_mm_add_ss(y_plus_z, squares_xy));
    const auto denominator = _mm_add_ss(length, scalar(0x34000000u));
    const auto scale = _mm_div_ss(scalar(0x40800000u), denominator);
    const auto extension_z = _mm_mul_ss(delta_z, scale);
    const auto extension_xy = _mm_mul_ps(_mm_shuffle_ps(scale, scale, 0), delta_xy);

    auto best_distance = scalar(0x40800002u);
    auto selected = not_selected;
    for (std::size_t index = 0; index < count; ++index) {
        effects.apply_pair({expected_entity, choices[index], 1});

        const auto impact_z = scalar(effects.impact_z_bits());
        const auto endpoint_z = _mm_add_ss(impact_z, extension_z);
        const auto origin_z = scalar(effects.shot_origin_z_bits());
        const auto ray_delta_z = _mm_sub_ss(endpoint_z, origin_z);
        const auto impact_xy = pair(effects.impact_xy_bits());
        const auto endpoint_xy = _mm_add_ps(impact_xy, extension_xy);
        const auto origin_xy = pair(effects.shot_origin_xy_bits());
        const auto ray_delta_xy = _mm_sub_ps(endpoint_xy, origin_xy);
        const auto ray_squares_xy = _mm_mul_ps(ray_delta_xy, ray_delta_xy);
        const auto ray_squares_z = _mm_mul_ss(ray_delta_z, ray_delta_z);
        const auto z_plus_x = _mm_add_ss(ray_squares_z, ray_squares_xy);
        const auto ray_length_squared = _mm_add_ss(lane_y(ray_squares_xy), z_plus_x);

        ShotPairTraceRequest request{};
        request.ray.start = vector_bits(origin_xy, origin_z);
        request.ray.delta = vector_bits(ray_delta_xy, ray_delta_z);
        // UCOMISS/SETNE excludes unordered. MSVC's _mm_ucomineq_ss adds an
        // unordered result, so explicitly intersect nonzero with ordered here.
        const auto zero = _mm_setzero_ps();
        const auto swept = _mm_and_ps(_mm_cmpneq_ss(ray_length_squared, zero),
                                      _mm_cmpord_ss(ray_length_squared, zero));
        request.ray.swept = static_cast<std::uint8_t>((_mm_movemask_ps(swept) & 1) != 0);
        request.expected_entity = expected_entity;
        if (!effects.environment_matches()) throw UnsupportedShotPairSelectionPath{};
        const auto result = effects.trace(request);
        if (result.entity != expected_entity) continue;

        const auto current_x = scalar(effects.impact_x_bits());
        const auto endpoint_delta_x = _mm_sub_ss(scalar(result.endpoint[0]), current_x);
        const auto endpoint_square_x = _mm_mul_ss(endpoint_delta_x, endpoint_delta_x);
        const auto current_yz = pair(effects.impact_yz_bits());
        const auto endpoint_delta_yz = _mm_sub_ps(pair({result.endpoint[1], result.endpoint[2]}),
                                                current_yz);
        const auto endpoint_squares_yz = _mm_mul_ps(endpoint_delta_yz, endpoint_delta_yz);
        const auto x_plus_y = _mm_add_ss(endpoint_square_x, endpoint_squares_yz);
        const auto distance = square_root(_mm_add_ss(lane_y(endpoint_squares_yz), x_plus_y));
        // UCOMISS/JAE skips ordered >=best; unordered continues.
        if (_mm_ucomige_ss(distance, best_distance) != 0) continue;
        // UCOMISS/JBE bypasses the match-word read for <=0.1 and unordered.
        if (_mm_ucomigt_ss(distance, scalar(0x3DCCCCCDu)) != 0 &&
            result.auxiliary_word != effects.shot_auxiliary_match_word()) continue;
        outputs.auxiliary_word = result.auxiliary_word;
        best_distance = distance;
        selected = static_cast<std::uint32_t>(index);
    }

    auto first = not_selected;
    if (selected != not_selected) {
        outputs.distance_bits = bits(best_distance);
        first = 0;
    }
    outputs.result[0] = first;
    outputs.result[1] = selected;
}

} // namespace fc
