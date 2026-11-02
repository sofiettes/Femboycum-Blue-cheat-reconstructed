#pragma once

namespace fc {

struct ShotResultGeometryVector3 {
    float x{};
    float y{};
    float z{};
};

// Complete selected predicate at native 0x414C02F0, with mathematical inputs:
// ECX supplied point, first stack argument first impact, second last impact.
// The scaled direction is first_impact-last_impact; it extends away from the
// last impact. The result is the original Boolean condition, not a miss reason.
//
// Uses SSE binary32 arithmetic/SQRTSS directly, with no CRT or game dependency.
// Supported FP controls: round-to-nearest/even, masked exceptions and gradual
// underflow (FTZ/DAZ off). Controls are not changed; arithmetic may set status
// flags. The native Boolean's NaN/unordered and zero-length behavior is kept;
// complete floating-point status-flag/NaN-payload parity is not claimed.
bool shot_result_geometry_predicate(
    const ShotResultGeometryVector3& point,
    const ShotResultGeometryVector3& first_impact,
    const ShotResultGeometryVector3& last_impact) noexcept;

} // namespace fc
