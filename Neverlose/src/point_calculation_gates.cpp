#include "fc/point_calculation_gates.hpp"

#include <bit>
#include <cstddef>
#include <emmintrin.h>

namespace fc {
namespace {
template<class Storage>
std::uint32_t word(const Storage& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4)
        throw UnsupportedPointCalculationGatePath("point-gate input DWORD is unavailable");
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
        (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
        (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}
std::int32_t signed_bits(std::uint32_t value) noexcept { return std::bit_cast<std::int32_t>(value); }
__m128 scalar(std::uint32_t value) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(signed_bits(value)));
}
__m128 pair(std::uint32_t x, std::uint32_t y) noexcept {
    return _mm_castsi128_ps(_mm_set_epi32(0, 0, signed_bits(y), signed_bits(x)));
}
std::uint32_t low(__m128 value) noexcept {
    return std::bit_cast<std::uint32_t>(_mm_cvtsi128_si32(_mm_castps_si128(value)));
}
bool finite(std::uint32_t value) noexcept { return (value & 0x7F800000u) != 0x7F800000u; }
bool finite(const PointScalarBits3& value) noexcept {
    return finite(value[0]) && finite(value[1]) && finite(value[2]);
}
CandidateGeometryVector3 decoded(const PointScalarBits3& value) noexcept {
    return {std::bit_cast<float>(value[0]), std::bit_cast<float>(value[1]), std::bit_cast<float>(value[2])};
}
PointScalarBits3 encoded(const CandidateGeometryVector3& value) noexcept {
    return {std::bit_cast<std::uint32_t>(value.x), std::bit_cast<std::uint32_t>(value.y),
        std::bit_cast<std::uint32_t>(value.z)};
}
}

UnsupportedPointCalculationGatePath::UnsupportedPointCalculationGatePath(const char* reason)
    : std::runtime_error(reason) {}

bool point_initial_gate_ordinary(const CandidatePointResult& point,
    std::span<const std::uint8_t> reference, CandidateGeometryMath& math,
    PointCalculationGateEffects& effects) {
    return point_initial_gate_ordinary(CandidatePointConstView{point}, reference, math, effects);
}

bool point_initial_gate_ordinary(CandidatePointConstView point,
    std::span<const std::uint8_t> reference, CandidateGeometryMath& math,
    PointCalculationGateEffects& effects) {
    const auto profile = effects.global_word(PointCalculationGateGlobalWord::ProfileObject);
    const auto selector = effects.read_byte(profile, 0x106C);
    const auto setting = effects.read_word(profile, 0x1064u + 4u * selector);
    if (signed_bits(setting) > 179) return true;

    auto z = _mm_sub_ss(scalar(word(point, 8)), scalar(word(reference, 8)));
    auto z_squared = _mm_mul_ss(z, z);
    const auto point_xy = pair(word(point, 0), word(point, 4));
    const auto reference_xy = pair(word(reference, 0), word(reference, 4));
    const auto xy = _mm_sub_ps(point_xy, reference_xy);
    auto xy_squared = _mm_mul_ps(xy, xy);
    z_squared = _mm_add_ss(z_squared, xy_squared);
    xy_squared = _mm_shuffle_ps(xy_squared, xy_squared, 0x55);
    xy_squared = _mm_add_ss(xy_squared, z_squared);
    auto length = _mm_sqrt_ss(xy_squared);
    length = _mm_add_ss(length, scalar(0x34000000u));
    auto reciprocal = _mm_div_ss(scalar(0x3F800000u), length);
    z = _mm_mul_ss(z, reciprocal);
    reciprocal = _mm_unpacklo_ps(reciprocal, reciprocal);
    reciprocal = _mm_mul_ps(reciprocal, xy);
    const PointScalarBits3 normalized{low(reciprocal), low(_mm_shuffle_ps(reciprocal, reciprocal, 0x55)), low(z)};

    PointScalarBits3 angles{};
    if (finite(normalized)) angles = encoded(candidate_direction_angles(decoded(normalized), math));
    else effects.direction_angles_41575170(normalized, angles);
    const auto view = effects.view_angles_xy();
    std::uint32_t metric;
    if (finite(angles) && finite(view[0]) && finite(view[1]))
        metric = std::bit_cast<std::uint32_t>(candidate_angle_metric(
            {std::bit_cast<float>(view[0]), std::bit_cast<float>(view[1]), 0}, decoded(angles), math));
    else metric = effects.angle_metric_41573e80_return_bits(view, angles);
    const auto threshold = _mm_cvtsi32_ss(_mm_setzero_ps(), signed_bits(setting));
    return (_mm_movemask_ps(_mm_cmpgt_ss(scalar(metric), threshold)) & 1) == 0;
}

bool point_secondary_gate_ordinary(PointCalculationGateEffects& effects) {
    if (effects.global_byte(PointCalculationGateGlobalByte::SecondaryEnabled) == 0) return false;
    const auto profile = effects.global_word(PointCalculationGateGlobalWord::ProfileObject);
    const auto selector = effects.read_byte(profile, 0xC7E);
    const auto offset = 0xC7Du - static_cast<std::uint32_t>(selector < 1u);
    if (effects.read_byte(profile, offset) == 0) return false;
    const auto first = effects.global_word(PointCalculationGateGlobalWord::SecondaryCountA);
    const auto second = effects.global_word(PointCalculationGateGlobalWord::SecondaryCountB);
    if (signed_bits(first) > 0 && signed_bits(second) > 0) return true;
    if (effects.global_byte(PointCalculationGateGlobalByte::SecondaryFlag) != 0) return true;
    const auto value = effects.global_word(PointCalculationGateGlobalWord::SecondaryValue);
    const auto shared = effects.global_word(PointCalculationGateGlobalWord::SharedObject);
    return signed_bits(value) > signed_bits(effects.read_word(shared, 0x4D34));
}

} // namespace fc
