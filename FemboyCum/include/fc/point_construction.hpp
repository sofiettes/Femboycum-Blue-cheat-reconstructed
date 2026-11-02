#pragma once

#include "fc/candidate_result.hpp"
#include "fc/point_ray_test.hpp"
#include "fc/point_scalar.hpp"
#include "fc/client_capsule_geometry.hpp"

namespace fc {

class UnsupportedPointConstructionPath final : public std::runtime_error {
public:
    explicit UnsupportedPointConstructionPath(const char* reason);
};

// Logical projection of the native mutable vector descriptor, not host pointers
// or a declaration of the original container. Arithmetic retains x86 DWORD bits.
struct PointConstructionVector {
    PointScalarToken begin{};
    PointScalarToken end{};
    PointScalarToken capacity{};
};

// Exact initialized/accessed prefix of the wrapper-resolved client geometry.
// DWORD0 starts1.0; bytes4..20 start0. The caller consumes XYZ at4/8/C. Native
// class padding/layout is not supplied by this logical raw-byte projection.
using PointConstructionTracePrefix = ClientCapsuleResult;

class PointConstructionEffects {
public:
    virtual ~PointConstructionEffects() = default;
    // Acquisition only. The returned raw50-byte slot remains valid until its
    // allocation is disposed. Acquisition must not mutate calculation inputs.
    // Undefined tokens/cells must raise unsupported at the affected access.
    virtual CandidatePointResult& point_slot(PointScalarToken address) = 0;
    virtual std::uint32_t read_word(PointScalarToken object, std::uint32_t offset) = 0;
    virtual PointScalarBits2 read_pair(PointScalarToken object, std::uint32_t offset) = 0;
    virtual std::uint8_t read_byte(PointScalarToken object, std::uint32_t offset) = 0;
    virtual void write_word(PointScalarToken object, std::uint32_t offset, std::uint32_t value) = 0;
    // Actual native allocation/copy/disposal calls, with their observed byte
    // counts and raw32-bit tokens. They may throw or mutate aliased state.
    virtual PointScalarToken allocate_41da7b7c(std::uint32_t bytes) = 0;
    virtual void copy_4200c9a0(PointScalarToken destination, PointScalarToken source,
        std::uint32_t bytes) = 0;
    virtual void dispose_41da7be5(PointScalarToken allocation, std::uint32_t bytes) = 0;

    virtual PointScalarToken profile_object() = 0; //424F639C
    virtual PointScalarToken adjustment_object() = 0; //424B040C
    virtual std::uint32_t angular_control_count() = 0; //4250527C raw signed DWORD
    virtual std::uint32_t alternate_angular_bits() = 0; //42505280
    virtual std::uint8_t force_base_angular_byte() = 0; //42505215
    virtual std::uint32_t current_scalar_identifier() = 0; //425051E0
    virtual PointScalarToken parameter_object() = 0; //42505204
    // Exact historical ST0 return after caller FSTP32, not a double result with
    // an unproved extra rounding step. The first input is widened from the
    // separately rounded binary32 expression. These calls may mutate inputs.
    virtual std::uint32_t math_420338d0_return_bits(double argument) = 0;
    virtual std::uint32_t fallback_412c0bf0_return_bits(std::uint32_t identifier,
        PointScalarToken parameters) = 0;

    // Wrapper-resolved client call with ECX=output, EDX=start and stack(delta,
    // endpoint-pair,radius). The matched client body returns plain RET; the
    // earlier caller-only pop12 inference is superseded by that static proof.
    // Default implementation calls the complete real pure geometry component.
    // Deliberate fixture overrides model this actual callee only; they do not
    // replace generator policy. Only output is written through these arguments.
    // Logical types do not supply a native calling-convention adapter.
    virtual void trace_client_capsule(PointConstructionTracePrefix& output,
        const PointScalarBits3& start, const PointScalarBits3& delta,
        const std::array<std::uint32_t, 6>& endpoints, std::uint32_t radius_bits);
};

// Complete ordinary41478390 growth policy and the shared exact0x50-byte default
// construction. Append returns the initialized slot token after publishing the
// native vector changes. Later generator writes can fail, retaining that slot.
// Native length/alignment failure dependencies are terminal unsupported paths;
// no native exception cleanup or allocator implementation is invented.
PointScalarToken append_point_default_ordinary(PointConstructionVector& vector,
    PointConstructionEffects& effects);

// Complete196-row4149ED20 scale policy, distinct from actor413F77E0. Actual
// profile traversal, signed settings, distance, clamps and fallback stay inline;
// only the actual typed math/parameter callees remain external. Returns the
// helper's FLD32/caller-FSTP32 bits, including masked signaling-NaN quieting.
std::uint32_t calculate_point_construction_scale_ordinary(const PointRayPrimitive& primitive,
    std::span<const std::uint8_t> reference_xyz, std::uint32_t cap_bits,
    PointConstructionEffects& effects);

// Full ordinary generators414AC630/41495330/4149C450/41490FA0 respectively.
// Native unused argument slots of95330/C450 are omitted from this logical API.
// All begin with a fully initialized center point and only that point sets21=1;
// all generated points retain22=0. No completed-point/generator success callback
// exists. Reference and primitive/candidate fields are read at native stages.
void construct_capsule_points_ordinary(const PointRayPrimitive& primitive,
    const CandidateResultRecord& candidate, PointConstructionVector& vector,
    std::span<const std::uint8_t> reference_xyz, std::uint8_t option,
    PointConstructionEffects& effects);
void construct_box_points_ordinary(const PointRayPrimitive& primitive,
    PointConstructionVector& vector, std::span<const std::uint8_t> reference_xyz,
    PointConstructionEffects& effects);
void construct_endpoint_points_ordinary(const PointRayPrimitive& primitive,
    PointConstructionVector& vector, PointConstructionEffects& effects);
void construct_reference_points_ordinary(const PointRayPrimitive& primitive,
    const CandidateResultRecord& candidate, PointConstructionVector& vector,
    std::span<const std::uint8_t> reference_xyz, PointConstructionEffects& effects);

// Supported domain: supplied valid distinct raw storage/tokens, initialized
// profiles and ordinary index<16. Actual effects preserve FP controls and may
// throw; preceding slot/vector/external stores remain. Live input aliases may
// change through actual external effects; no concurrent mutation is supported.
// SSE2 nearest/even, masked exceptions, gradual underflow and strict compilation
// are required. Native RSQRTPS/RCPPS estimates run on the host. Complete FP status,
// NaN payload and cross-CPU estimate identity, native pointers/ABI/faults/SEH and
// cleanup remain unproved. No original code, allocator or game binding is run.

} // namespace fc
