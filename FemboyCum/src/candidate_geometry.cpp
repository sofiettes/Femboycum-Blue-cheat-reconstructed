#include "fc/candidate_geometry.hpp"

#include <bit>
#include <limits>

namespace fc {
namespace {

static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559 &&
              std::numeric_limits<float>::digits == 24);

// Observable binary32 stores preserve each selected SSE operation boundary.
float add32(float left, float right) noexcept {
    volatile float value = left + right;
    return value;
}
float sub32(float left, float right) noexcept {
    volatile float value = left - right;
    return value;
}
float mul32(float left, float right) noexcept {
    volatile float value = left * right;
    return value;
}
float div32(float left, float right) noexcept {
    volatile float value = left / right;
    return value;
}
float narrow32(double input) noexcept {
    volatile float value = static_cast<float>(input);
    return value;
}
float negate32(float input) noexcept {
    return std::bit_cast<float>(std::bit_cast<std::uint32_t>(input) ^ 0x80000000u);
}
bool nonfinite32(float input) noexcept {
    return (std::bit_cast<std::uint32_t>(input) & 0x7f800000u) == 0x7f800000u;
}
void store_word(CandidateGeometryRecord& record, std::size_t offset,
                std::uint32_t value) noexcept {
    for (unsigned index = 0; index < 4; ++index)
        record[offset + index] = static_cast<std::uint8_t>(value >> (index * 8));
}
void store_float(CandidateGeometryRecord& record, std::size_t offset,
                 float value) noexcept {
    store_word(record, offset, std::bit_cast<std::uint32_t>(value));
}
float wrapped_difference(float difference, CandidateGeometryMath& math) noexcept {
    if (nonfinite32(difference)) difference = 0.0f;
    float value = narrow32(math.fmod_value(static_cast<double>(difference), 360.0));
    if (value > 180.0f) value = add32(value, -360.0f);
    if (value < -180.0f) value = add32(value, 360.0f);
    return value;
}

} // namespace

CandidateGeometryVector3 candidate_direction_angles(
    const CandidateGeometryVector3& direction, CandidateGeometryMath& math) noexcept {
    if (direction.x == 0.0f && direction.y == 0.0f)
        return {!(direction.z <= 0.0f) ? 270.0f : 90.0f, 0.0f, 0.0f};

    constexpr float degrees = 57.2957763671875f;
    float yaw = mul32(narrow32(math.atan2_value(direction.y, direction.x)), degrees);
    if (yaw < 0.0f) yaw = add32(yaw, 360.0f);
    const float horizontal = math.sqrt_value(
        add32(mul32(direction.y, direction.y), mul32(direction.x, direction.x)));
    float pitch = mul32(narrow32(math.atan2_value(negate32(direction.z), horizontal)),
                        degrees);
    if (!(pitch >= 0.0f)) pitch = add32(pitch, 360.0f);
    return {pitch, yaw, 0.0f};
}

float candidate_angle_metric(const CandidateGeometryVector3& first,
                             const CandidateGeometryVector3& second,
                             CandidateGeometryMath& math) noexcept {
    const float yaw_difference = sub32(second.y, first.y);
    const float pitch_difference = sub32(second.x, first.x);
    const float yaw = wrapped_difference(yaw_difference, math);
    float pitch = wrapped_difference(pitch_difference, math);
    // Match MAXSS/MINSS operand selection, including their unordered selection.
    pitch = pitch > -89.0f ? pitch : -89.0f;
    pitch = pitch < 89.0f ? pitch : 89.0f;
    return math.sqrt_value(add32(mul32(yaw, yaw), mul32(pitch, pitch)));
}

void populate_candidate_geometry_prefix(
    CandidateGeometryRecord& record, const CandidateGeometryEntry& entry,
    const CandidateGeometryVector3& reference, const CandidateGeometryVector3& view,
    CandidateGeometryMath& math) noexcept {
    store_word(record, 4, entry.address);
    store_word(record, 0xd8, 3u + ((entry.flags & 0x81u) == 0x80u ? 1u : 0u));
    const CandidateGeometryVector3 center{
        add32(mul32(add32(entry.lower.x, entry.upper.x), 0.5f), entry.origin.x),
        add32(mul32(add32(entry.lower.y, entry.upper.y), 0.5f), entry.origin.y),
        add32(mul32(add32(entry.upper.z, entry.lower.z), 0.5f), entry.origin.z),
    };
    store_float(record, 8, center.x);
    store_float(record, 0xc, center.y);
    store_float(record, 0x10, center.z);
    CandidateGeometryVector3 direction{
        sub32(center.x, reference.x), sub32(center.y, reference.y),
        sub32(center.z, reference.z),
    };
    const float distance = math.sqrt_value(add32(
        add32(mul32(direction.y, direction.y), mul32(direction.z, direction.z)),
        mul32(direction.x, direction.x)));
    store_float(record, 0xd0, distance);
    if (distance > 1.0f) {
        const float reciprocal = div32(1.0f, distance);
        direction.z = mul32(direction.z, reciprocal);
        direction.x = mul32(direction.x, reciprocal);
        direction.y = mul32(direction.y, reciprocal);
    }
    const auto angles = candidate_direction_angles(direction, math);
    store_float(record, 0xd4, candidate_angle_metric(view, angles, math));
}

} // namespace fc
