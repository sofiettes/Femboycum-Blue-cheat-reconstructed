#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace fc {

struct CandidateGeometryVector3 {
    float x{};
    float y{};
    float z{};
};

// Decoded native entry fields: vector+0, vector+0x24, vector+0x30, DWORD+0xB0.
// The address is an opaque 32-bit token for record+4; it is never dereferenced.
struct CandidateGeometryEntry {
    std::uint32_t address{};
    CandidateGeometryVector3 origin;
    CandidateGeometryVector3 lower;
    CandidateGeometryVector3 upper;
    std::uint32_t flags{};
};

// Authored opaque storage, not a declaration of the original C++ class.
using CandidateGeometryRecord = std::array<std::uint8_t, 0x170>;

// Required, caller-owned math effects. There is no production stdlib fallback.
// The atan2/fmod effects model the selected native CRT boundaries; sqrt models
// SQRTSS and must return a binary32 result. All effects must return normally.
// Ordinary finite-input tests do not establish original CRT equivalence.
class CandidateGeometryMath {
public:
    virtual ~CandidateGeometryMath() = default;
    virtual double atan2_value(double y, double x) noexcept = 0;
    virtual double fmod_value(double value, double modulus) noexcept = 0;
    virtual float sqrt_value(float value) noexcept = 0;
};

// Selected complete helper arithmetic. Supported FP environment: binary32,
// round-to-nearest/even, masked FP exceptions, gradual underflow, precise
// compilation without reassociation or contraction. These functions do not
// change the FP environment. Ordinary geometry inputs/intermediates and injected
// transcendental results must be finite; their full exceptional CRT domain is
// not reconstructed. The metric's observed nonfinite-difference check is kept.
CandidateGeometryVector3 candidate_direction_angles(
    const CandidateGeometryVector3& direction, CandidateGeometryMath& math) noexcept;

float candidate_angle_metric(const CandidateGeometryVector3& first,
                             const CandidateGeometryVector3& second,
                             CandidateGeometryMath& math) noexcept;

// Geometric prefix of native 0x4149C000, ending before its external flag stage.
// Writes only record+4, +8/+C/+10, +D0/+D4/+D8, in observed stage order. The
// supplied view corresponds to the native three-float global comparison input.
// History helper 0x41400BF0 and flags+14..+1E are deliberately unreconstructed
// dependencies; this function preserves those bytes. No scoring, worker pool,
// target eligibility, native pointer access, or complete populator is supplied.
void populate_candidate_geometry_prefix(
    CandidateGeometryRecord& record, const CandidateGeometryEntry& entry,
    const CandidateGeometryVector3& reference, const CandidateGeometryVector3& view,
    CandidateGeometryMath& math) noexcept;

} // namespace fc
