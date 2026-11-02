#include "fc/shot_result_geometry.hpp"

#include <bit>
#include <cstdint>
#include <limits>
#include <xmmintrin.h>
#include <emmintrin.h>

namespace fc {
namespace {

static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559 &&
              std::numeric_limits<float>::digits == 24);

__m128 xy(const ShotResultGeometryVector3& value) noexcept {
    return _mm_setr_ps(value.x, value.y, 0.0f, 0.0f);
}

__m128 lane_y(__m128 value) noexcept {
    return _mm_shuffle_ps(value, value, _MM_SHUFFLE(1, 1, 1, 1));
}

__m128 scalar_sqrt(__m128 value) noexcept {
    return _mm_sqrt_ss(_mm_move_ss(_mm_setzero_ps(), value));
}

// The native distance paths sum y*y + (z*z + x*x), in that order.
__m128 distance(__m128 delta_xy, __m128 delta_z) noexcept {
    const auto squares_xy = _mm_mul_ps(delta_xy, delta_xy);
    const auto z_plus_x = _mm_add_ss(_mm_mul_ss(delta_z, delta_z), squares_xy);
    return scalar_sqrt(_mm_add_ss(lane_y(squares_xy), z_plus_x));
}

__m128 negative(__m128 value) noexcept {
    return _mm_xor_ps(value, _mm_set_ss(std::bit_cast<float>(0x80000000u)));
}

} // namespace

bool shot_result_geometry_predicate(
    const ShotResultGeometryVector3& point,
    const ShotResultGeometryVector3& first_impact,
    const ShotResultGeometryVector3& last_impact) noexcept {
    const auto zero = _mm_setzero_ps();
    const auto one = _mm_set_ss(1.0f);
    const auto first_xy = xy(first_impact);
    const auto first_z = _mm_set_ss(first_impact.z);
    const auto delta_xy = _mm_sub_ps(first_xy, xy(last_impact));
    const auto delta_z = _mm_sub_ss(first_z, _mm_set_ss(last_impact.z));

    // First length has a different native grouping: (y*y + z*z) + x*x.
    const auto delta_squares_xy = _mm_mul_ps(delta_xy, delta_xy);
    const auto delta_y_plus_z = _mm_add_ss(lane_y(delta_squares_xy),
                                         _mm_mul_ss(delta_z, delta_z));
    const auto delta_length = scalar_sqrt(_mm_add_ss(delta_y_plus_z, delta_squares_xy));
    const auto divisor = _mm_add_ss(delta_length, _mm_set_ss(0x1p-23f));
    const auto scale = _mm_div_ss(_mm_set_ss(4096.0f), divisor);
    const auto scaled_xy = _mm_mul_ps(delta_xy, _mm_shuffle_ps(scale, scale, 0));
    const auto scaled_z = _mm_mul_ss(delta_z, scale);
    const auto scaled_length = distance(scaled_xy, scaled_z);

    // CMPNEQSS is true for unordered lengths as well as nonzero lengths.
    // The explicit mask reproduces the observed zero-denominator fallback.
    const auto nonzero = _mm_cmpneq_ss(scaled_length, zero);
    const auto denominator = _mm_or_ps(_mm_and_ps(nonzero, scaled_length),
                                        _mm_andnot_ps(nonzero, one));
    const auto reciprocal = _mm_div_ss(one, denominator);
    const auto normal_xy = _mm_mul_ps(scaled_xy, _mm_shuffle_ps(reciprocal, reciprocal, 0));
    const auto normal_z = _mm_mul_ss(scaled_z, reciprocal);

    const auto point_xy = xy(point);
    const auto point_z = _mm_set_ss(point.z);
    const auto from_first_xy = _mm_sub_ps(point_xy, first_xy);
    const auto from_first_z = _mm_sub_ss(point_z, first_z);
    const auto products_xy = _mm_mul_ps(normal_xy, from_first_xy);
    const auto projection_xy = _mm_add_ss(lane_y(products_xy), products_xy);
    const auto projection = _mm_add_ss(_mm_mul_ss(normal_z, from_first_z), projection_xy);

    __m128 selected_distance;
    // Native UCOMISS/JAE: unordered follows the negative-distance branch.
    if (_mm_ucomige_ss(projection, zero) == 0) {
        selected_distance = negative(distance(from_first_xy, from_first_z));
    } else if (_mm_ucomigt_ss(projection, scaled_length) != 0) {
        const auto end_xy = _mm_add_ps(first_xy, scaled_xy);
        const auto end_z = _mm_add_ss(first_z, scaled_z);
        selected_distance = negative(distance(_mm_sub_ps(point_xy, end_xy),
                                               _mm_sub_ss(point_z, end_z)));
    } else {
        const auto closest_xy = _mm_add_ps(first_xy,
            _mm_mul_ps(normal_xy, _mm_shuffle_ps(projection, projection, 0)));
        const auto closest_z = _mm_add_ss(first_z, _mm_mul_ss(normal_z, projection));
        selected_distance = distance(_mm_sub_ps(point_xy, closest_xy),
                                     _mm_sub_ss(point_z, closest_z));
    }

    const auto above_one = _mm_cmplt_ss(one, selected_distance);
    const auto below_max = _mm_cmplt_ss(selected_distance,
        _mm_set_ss(std::numeric_limits<float>::max()));
    const auto result = _mm_and_ps(above_one, below_max);
    return (_mm_cvtsi128_si32(_mm_castps_si128(result)) & 1) != 0;
}

} // namespace fc
