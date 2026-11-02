#pragma once

#include "fc/candidate_geometry.hpp"
#include "fc/candidate_result.hpp"
#include "fc/point_scalar.hpp"
#include <span>

namespace fc {

class UnsupportedPointCalculationGatePath final : public std::runtime_error {
public:
    explicit UnsupportedPointCalculationGatePath(const char* reason);
};

enum class PointCalculationGateGlobalWord {
    ProfileObject,       //424F639C
    SecondaryCountA,     //425057F4
    SecondaryCountB,     //42500660
    SecondaryValue,      //42505854
    SharedObject         //4223F428
};
enum class PointCalculationGateGlobalByte {
    SecondaryEnabled,    //42500974
    SecondaryFlag        //42501CB4
};

class PointCalculationGateEffects {
public:
    virtual ~PointCalculationGateEffects() = default;
    // Actual global/property acquisition. Undefined tokens/cells must raise
    // unsupported. These reads preserve calculation inputs and FP controls.
    virtual std::uint32_t global_word(PointCalculationGateGlobalWord field) = 0;
    virtual std::uint8_t global_byte(PointCalculationGateGlobalByte field) = 0;
    virtual std::uint32_t read_word(PointScalarToken object, std::uint32_t offset) = 0;
    virtual std::uint8_t read_byte(PointScalarToken object, std::uint32_t offset) = 0;
    // Actual424AFD14 pitch/yaw, acquired after41575170 finishes. Z is unused.
    virtual PointScalarBits2 view_angles_xy() = 0;

    // Actual named helpers at the unproved exceptional CRT boundary only.
    // Missing providers must raise unsupported at this call. Output angles are
    // initially zero, as in the native caller. The metric is the historical
    // ST0 return after caller FSTP DWORD, with no invented double rounding.
    // These actual calls may change point/reference/external state or throw.
    virtual void direction_angles_41575170(const PointScalarBits3& normalized,
        PointScalarBits3& output_angles) = 0;
    virtual std::uint32_t angle_metric_41573e80_return_bits(
        const PointScalarBits2& view, const PointScalarBits3& angles) = 0;
};

// Complete ordinary41495740 normalization and gate control. The raw selector
// byte selects setting1064+4*selector without clamping; selector2 selects the
// DWORD containing that selector byte. Signed setting>179 returns true before
// point/reference/view/math reads. Otherwise actual SSE
// normalization uses y²+(z²+x²), SQRTSS and length+2^-23, including zero vectors.
// An ordered metric>CVTSI2SS(setting) returns false; NaN metric returns true.
//
// Finite supported helper inputs call the real recovered candidate_direction_
// angles and candidate_angle_metric with the caller's CandidateGeometryMath.
// Nonfinite helper inputs use the explicit named effects above. This provider
// choice is a reconstruction boundary, not a new native branch. Math results
// for the recovered finite path must meet CandidateGeometryMath's contract.
// View XY is read after the first helper, even on the exceptional path.
bool point_initial_gate_ordinary(const CandidatePointResult& point,
    std::span<const std::uint8_t> reference_xyz, CandidateGeometryMath& math,
    PointCalculationGateEffects& effects);

bool point_initial_gate_ordinary(CandidatePointConstView point,
    std::span<const std::uint8_t> reference_xyz, CandidateGeometryMath& math,
    PointCalculationGateEffects& effects);

// Complete ordinary41496100 AL Boolean. The raw selector at profileC7E picks
// C7C only when0; every other byte picksC7D through native CMP/SBB. Both signed
// counts are read before their OR decision. Later flag/value/shared reads stay
// lazy and the final signed comparison is strict. Full native EAX upper bits,
// pointer ABI/access faults, cookie/unwind and FPU status parity are not modeled.
// Both controllers require SSE2 nearest/even, masked exceptions, gradual
// underflow and strict compilation without reassociation/contraction.
bool point_secondary_gate_ordinary(PointCalculationGateEffects& effects);

} // namespace fc
