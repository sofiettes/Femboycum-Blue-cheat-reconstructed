#pragma once

#include "fc/candidate_result.hpp"
#include "fc/point_ray_test.hpp"
#include <cstdint>
#include <span>
#include <stdexcept>

namespace fc {

class UnsupportedPointPoseCountPath final : public std::runtime_error {
public:
    explicit UnsupportedPointPoseCountPath(const char* reason);
};

// Immutable decoded views for the native index*72 entry descriptor and the
// candidate's pose descriptor at F8+pose_index*12. These methods acquire inputs;
// they do not implement geometry or return an intersection result. The views
// must remain valid and must not mutate any calculation input or one another.
// Missing or undefined acquisition is an explicit unsupported path, never an
// invented successful geometry result. Pointer decoding and engine ABI stay out.
class PointPoseGeometryEffects {
public:
    virtual ~PointPoseGeometryEffects() = default;
    virtual std::span<const PointRayEntry> ray_entries(std::uint32_t candidate_index) = 0;
    virtual std::span<const PointRayPrimitive> pose_primitives(
        const CandidateResultRecord& candidate, std::uint32_t pose_index) = 0;
};

class PointPoseCountEffects : public PointPoseGeometryEffects {
public:
    // Actual referenced-entry DWORD+B0 and xyz+0/+4/+8. Invalid tokens or
    // uninitialized cells must raise an explicit unsupported exception.
    virtual std::uint32_t entry_flags(PointScalarToken referenced_entry) = 0;
    virtual PointScalarBits3 scale_origin(PointScalarToken referenced_entry) = 0;
    // Actual 413F77E0(actor) result after its caller's FSTP DWORD narrowing.
    // This external call may mutate shared point/candidate state or throw.
    virtual std::uint32_t scale_bits(PointScalarToken actor) = 0;
};

// Complete ordinary 414B27A0, using the real point-ray/box/capsule component.
// The native caller supplies ECX=point and stack(candidate,ray). Flags can return
// raw candidate D8 immediately. Otherwise scale is called before fresh cached
// count/origin-token/index reads, and unsigned candidate index>=65 is unsupported.
// Signed count<=0 returns1. Positive counts start at1, skip candidate DC, and
// add each real geometry Boolean modulo32. Return preserves those signed bits.
// Candidate/point fields are reread at native stages; the scale call can change
// them. Geometry acquisition remains immutable. Origin xyz is read only when
// the real geometry's scale branch consumes it, including on empty entry lists.
//
// No point fields are written here: the caller stores result at2C and performs
// its own signed comparison for byte25. The supplied ray projection contains
// exactly the start/delta cells consumed by connected geometry. FP controls and
// numerical limits are those of test_point_ray_ordinary; native cookie/fault/
// unwind parity, pointer acquisition and live game bindings are not supplied.
std::int32_t count_point_poses_ordinary(const CandidatePointResult& point,
    const CandidateResultRecord& candidate, const PointRayInput& ray,
    PointPoseCountEffects& effects);

std::int32_t count_point_poses_ordinary(CandidatePointConstView point,
    const CandidateResultRecord& candidate, const PointRayInput& ray,
    PointPoseCountEffects& effects);

} // namespace fc
