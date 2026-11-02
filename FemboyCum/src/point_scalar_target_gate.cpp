#include "fc/point_scalar_target_gate.hpp"

#include <bit>
#include <emmintrin.h>

namespace fc {
namespace {
using Scalar = __m128;
using point_scalar_detail::word;
using point_scalar_detail::store;
Scalar scalar(std::uint32_t bits) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(std::bit_cast<std::int32_t>(bits)));
}
std::uint32_t bits(Scalar value) noexcept {
    return std::bit_cast<std::uint32_t>(_mm_cvtsi128_si32(_mm_castps_si128(value)));
}
Scalar vector4(std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d) noexcept {
    return _mm_castsi128_ps(_mm_set_epi32(std::bit_cast<std::int32_t>(d), std::bit_cast<std::int32_t>(c),
        std::bit_cast<std::int32_t>(b), std::bit_cast<std::int32_t>(a)));
}
Scalar context_vector(const PointScalarContext& context, std::size_t offset) noexcept {
    return vector4(word(context, offset), word(context, offset + 4),
        word(context, offset + 8), word(context, offset + 12));
}
bool greater(Scalar left, Scalar right) noexcept {
    return (_mm_movemask_ps(_mm_cmpgt_ss(left, right)) & 1) != 0;
}
bool greater_equal(Scalar left, Scalar right) noexcept {
    return (_mm_movemask_ps(_mm_cmpge_ss(left, right)) & 1) != 0;
}
double widened(Scalar value) noexcept {
    return _mm_cvtsd_f64(_mm_cvtss_sd(_mm_setzero_pd(), value));
}
const PointScalarBits3& required(const PointScalarBits3* pointer) {
    if (pointer == nullptr) throw UnsupportedPointScalarTargetGatePath{};
    return *pointer;
}
Scalar exact_distance(const PointScalarContext& context, const PointScalarBits3* saved) {
    const auto& origin = required(saved);
    auto x = _mm_sub_ss(scalar(origin[0]), scalar(word(context, 0x50)));
    x = _mm_mul_ss(x, x);
    auto yz = _mm_sub_ps(vector4(origin[1], origin[2], 0, 0),
        vector4(word(context, 0x54), word(context, 0x58), 0, 0));
    yz = _mm_mul_ps(yz, yz);
    const auto xy_squared = _mm_add_ss(x, yz);
    const auto z_squared = _mm_shuffle_ps(yz, yz, 0x55);
    return _mm_sqrt_ss(_mm_add_ss(z_squared, xy_squared));
}
bool rejected(PointScalarContext& context) noexcept {
    store(context, 0x20, 0xBF800000u);
    return true;
}
bool fallback(PointScalarContext& context) noexcept {
    const auto one = scalar(0x3F800000u);
    const auto fraction = scalar(word(context, 0x70));
    // UCOMISS/JNE is false for unordered: NaN takes the store/true branch.
    if (greater(one, fraction) || greater(fraction, one)) return false;
    return rejected(context);
}
Scalar ratio(const PointScalarContext& context, const PointScalarTargetGateInputs& inputs) {
    const auto& end = required(inputs.end);
    auto origin_z = context_vector(context, 0x34);
    auto origin_x = context_vector(context, 0x2C);
    const auto target = vector4(inputs.target_point[0], inputs.target_point[1], inputs.target_point[2], inputs.option);
    const auto end_z = scalar(end[2]);
    auto x = scalar(end[0]);
    auto y = scalar(end[1]);
    y = _mm_shuffle_ps(y, target, 0xD4);
    y = _mm_shuffle_ps(y, target, 0x52);
    x = _mm_movelh_ps(x, target);
    x = _mm_shuffle_ps(x, target, 0xE2);
    auto z = _mm_movehl_ps(target, target);
    z = _mm_unpacklo_ps(z, end_z);
    auto origin_y = context_vector(context, 0x30);
    origin_z = _mm_shuffle_ps(origin_z, origin_z, 0);
    z = _mm_sub_ps(z, origin_z);
    origin_y = _mm_shuffle_ps(origin_y, origin_y, 0);
    y = _mm_sub_ps(y, origin_y);
    origin_x = _mm_shuffle_ps(origin_x, origin_x, 0);
    x = _mm_sub_ps(x, origin_x);
    x = _mm_mul_ps(x, x);
    y = _mm_mul_ps(y, y);
    z = _mm_mul_ps(z, z);
    auto squared = _mm_add_ps(z, y);
    squared = _mm_add_ps(squared, x);
    const auto inverse = _mm_rsqrt_ps(squared);
    auto product = _mm_mul_ps(squared, inverse);
    auto half_product = _mm_mul_ps(_mm_set1_ps(-0.5f), product);
    product = _mm_mul_ps(product, inverse);
    product = _mm_add_ps(product, _mm_set1_ps(-3.0f));
    product = _mm_mul_ps(product, half_product);
    const auto absolute_squared = _mm_and_ps(squared, _mm_castsi128_ps(_mm_set1_epi32(0x7FFFFFFF)));
    const auto minimum_normal = _mm_castsi128_ps(_mm_set1_epi32(0x00800000));
    auto lengths = _mm_and_ps(_mm_cmple_ps(minimum_normal, absolute_squared), product);
    const auto denominator = _mm_shuffle_ps(lengths, lengths, 0x55);
    return _mm_div_ss(lengths, denominator);
}
}

UnsupportedPointScalarTargetGatePath::UnsupportedPointScalarTargetGatePath()
    : std::runtime_error("unsupported target gate vector pointer") {}

bool apply_point_scalar_target_gate(PointScalarContext& context,
    const PointScalarTargetGateInputs& inputs, PointScalarTargetGateEffects& effects) {
    if (context[0x1B] == 0 || (inputs.option & 0xFFu) == 0) {
        const auto threshold = scalar(word(context, 0x28));
        const auto zero = _mm_setzero_ps();
        // UCOMISS(0,H)/JE skips distance for zero or unordered H.
        if (!(greater(threshold, zero) || greater(zero, threshold))) return fallback(context);
        if (greater_equal(exact_distance(context, inputs.saved_origin), threshold)) return true;
        return fallback(context);
    }
    if (word(context, 0x90) != word(context, 4)) {
        const auto distance = exact_distance(context, inputs.saved_origin);
        if (!greater_equal(distance, scalar(word(context, 0x28)))) return fallback(context);
    }
    auto distance_ratio = ratio(context, inputs);
    if (greater(distance_ratio, scalar(0x3F800000u))) return rejected(context);
    distance_ratio = _mm_mul_ss(distance_ratio, scalar(inputs.retained_bits));
    distance_ratio = _mm_add_ss(distance_ratio, scalar(inputs.accumulated_bits));
    const auto object = word(context, 8);
    const auto base = scalar(effects.attenuation_base_bits(object));
    const auto exponent = _mm_mul_ss(distance_ratio, scalar(0x3B03126Fu));
    const auto factor_bits = effects.pow_to_binary32(widened(base), widened(exponent));
    const auto current = scalar(word(context, 0x20));
    const auto result = _mm_mul_ss(current, scalar(factor_bits));
    store(context, 0x20, bits(result));
    return true;
}

} // namespace fc
