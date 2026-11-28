#pragma once

#include "fc/point_pose_count.hpp"
#include "fc/point_scalar.hpp"
#include <optional>

namespace fc {

class UnsupportedPointPolicyAdjustPath final : public std::runtime_error {
public:
    explicit UnsupportedPointPolicyAdjustPath(const char* reason);
};

// Exact reference projection of the nine pointer/value inputs assembled at
// 4149D944..D99D. Point is cached at entry; candidate is the live pointer-argument
// slot. The saved index selects the caller's index*72 descriptor, not a fresh
// candidate+4C read. Point/candidate/result/ray are separate valid objects.
// Named XYZ/scalar references and the reference byte view remain live and may
// refer to their observed ray cells; addresses must stay stable without data
// races. Reference XYZ may be short: the first consumed
// missing DWORD raises unsupported, retaining preceding ray/result/point writes.
struct PointPolicyAdjustState {
    CandidatePointResult& point;
    CandidateResultRecord*& candidate;
    PointRayResult& result;
    std::uint32_t saved_candidate_index;
    PointScalarActorRay& ray;
    PointScalarBits3& scale_origin;
    std::uint32_t& scale_bits;
    PointScalarBits3& direction;
    std::span<const std::uint8_t> reference_xyz;
};

// Identical native references with a live point view into worker scratch.
// Every write is visible through the backing bytes during named dependencies.
struct PointPolicyAdjustViewState {
    CandidatePointView point;
    CandidateResultRecord*& candidate;
    PointRayResult& result;
    std::uint32_t saved_candidate_index;
    PointScalarActorRay& ray;
    PointScalarBits3& scale_origin;
    std::uint32_t& scale_bits;
    PointScalarBits3& direction;
    std::span<const std::uint8_t> reference_xyz;
};

class PointPolicyAdjustEffects : public PointPoseGeometryEffects {
public:
    // Actual global pointers 424B040C,4223CA04,42505204, respectively. Their
    // selected fields are read through read_word, preserving pointer caching.
    virtual PointScalarToken adjustment_object() = 0;
    virtual PointScalarToken timing_object() = 0;
    virtual PointScalarToken sample_object() = 0;
    virtual std::uint32_t read_word(PointScalarToken object, std::uint32_t offset) = 0;
    // 424F4B74 is nullable; a present value is its pointed-to raw signed DWORD.
    virtual std::optional<std::int32_t> control_count() = 0;
    // Actual 425052E4 pair at index*8; indices are0,4,...124, not0..31.
    virtual PointScalarBits2 sample_pair(std::uint32_t index) = 0;
    // Four distinct fixed descriptors13C/148/154/160, not the F8+pose*12 bank
    // used by pose_primitives. Descriptor begin/end equality skips geometry.
    virtual std::span<const PointRayPrimitive> policy_primitives(
        const CandidateResultRecord& candidate, std::uint32_t bank) = 0;
    // These methods only acquire immutable data, preserving calculation inputs
    // and FP controls. Undefined pointers/cells/views must raise unsupported.
    // Acquisition can throw; earlier stores remain. No success callback exists.
};

// Complete ordinary41490890 policy: four direct pose groups or the native
// at-most32-sample qualification loop, invoking real point-ray geometry. Only
// point DWORD28 increments, modulo32; flags21/22 and candidate are not written.
// Result scratch and the sample Ray retain exact partial writes. Required count
// is signed raw candidate68 with wrapped32-count budget; it is never clamped.
//
// SSE2 nearest/even, masked exceptions, gradual underflow and strict compilation
// are required. Host RSQRTPS/RCPPS estimates execute directly. Cross-CPU estimate
// identity, complete FPU status/NaN payload parity, pointer ABI/native faults,
// cookie failure and unwind behavior are not supplied. Geometry limits are
// those of test_point_ray_ordinary; this is not a live engine binding.
void adjust_point_policy_ordinary(PointPolicyAdjustState state,
    PointPolicyAdjustEffects& effects);

void adjust_point_policy_ordinary(PointPolicyAdjustViewState state,
    PointPolicyAdjustEffects& effects);

} // namespace fc
