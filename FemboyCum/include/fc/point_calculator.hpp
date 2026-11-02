#pragma once

#include "fc/point_policy_adjust.hpp"

namespace fc {

class UnsupportedPointCalculatorPath final : public std::runtime_error {
public:
    explicit UnsupportedPointCalculatorPath(const char* reason);
};

// The native frame does not initialize every context byte or the upper three
// bytes of the target option DWORD. Supply the actual incoming values for a
// replay; the controller overlays only the writes present in the ordinary body.
// A zero-filled seed is a deliberate fixture input, not a recovered default.
struct PointCalculatorIncomingScratch {
    PointScalarContext scalar_context;
    std::uint32_t target_option_word;
};

class PointCalculatorEffects : public PointPoseGeometryEffects {
public:
    // Named actual callees. These may mutate the caller-owned point/candidate,
    // reference view and external state; subsequent native rereads stay live.
    virtual bool angular_gate(const CandidatePointResult& point,
        std::span<const std::uint8_t> reference_xyz) = 0; //41495740
    virtual std::int32_t pose_count(const CandidatePointResult& point,
        const CandidateResultRecord& candidate, const PointRayInput& ray) = 0; //414B27A0
    virtual std::uint32_t scale_return_bits(PointScalarToken actor) = 0; //413F77E0/FSTP32
    virtual std::uint32_t transform_return_bits(PointScalarToken actor,
        std::uint32_t input_bits, std::uint32_t ratio_bits,
        std::uint32_t scale_bits, std::uint32_t kind) = 0; //41371CA0/FSTP32
    virtual PointScalarToken construct_filter(PointScalarToken actor,
        std::uint32_t zero1, std::uint32_t zero2) = 0; //41B7FCA0
    virtual std::uint32_t scalar_return_bits(PointScalarContext& context,
        PointScalarToken filter, const PointScalarTarget& target) = 0; //4136DF20/FSTP32
    virtual bool secondary_gate() = 0; //41496100
    virtual void adjust_policy(PointPolicyAdjustState state) = 0; //41490890
    // Live worker-scratch adapters. No array copy/copyback fallback is valid:
    // callbacks must observe and mutate the actual point bytes at each stage.
    // Existing array adapters remain valid for array-backed point calls.
    virtual bool angular_gate_view(CandidatePointConstView,
        std::span<const std::uint8_t>) {
        throw UnsupportedPointCalculatorPath("missing live point angular-gate adapter");
    }
    virtual std::int32_t pose_count_view(CandidatePointConstView,
        const CandidateResultRecord&, const PointRayInput&) {
        throw UnsupportedPointCalculatorPath("missing live point pose-count adapter");
    }
    virtual void adjust_policy_view(PointPolicyAdjustViewState) {
        throw UnsupportedPointCalculatorPath("missing live point policy adapter");
    }
    virtual PointScalarToken context_for_index(std::uint32_t index) = 0; //41343B20

    // Initialized TLS-backed property cells, keyed by the actual actor token.
    // metadata_cell is nullable; a nonnull cell is dereferenced by read_word.
    virtual PointScalarToken metadata_cell(PointScalarToken actor) = 0; //424F4AE8
    virtual std::uint32_t metadata_selector(PointScalarToken actor) = 0; //424F4ABC
    virtual PointScalarToken condition_object() = 0; //nullable42500A10
    virtual std::uint32_t condition_value(PointScalarToken object) = 0; //virtual+34
    virtual PointScalarToken parameter_object() = 0; //42505204
    virtual PointScalarToken local_actor() = 0; //*[424AFD68]
    virtual std::int16_t current_word() = 0; //initialized424B0028+425051E0
    virtual PointScalarToken profile_object() = 0; //424F639C
    virtual PointScalarToken adjustment_object() = 0; //424B040C
    virtual std::uint32_t current_counter() = 0; //424F4B7C

    virtual std::uint32_t read_word(PointScalarToken object, std::uint32_t offset) = 0;
    virtual PointScalarBits2 read_pair(PointScalarToken object, std::uint32_t offset) = 0;
    virtual std::uint8_t read_byte(PointScalarToken object, std::uint32_t offset) = 0;
    virtual void write_word(PointScalarToken object, std::uint32_t offset,
        std::uint32_t value) = 0;
    // Actual eleven descriptors422422B0..42242307; offset is0 or4. Begin and
    // end are read separately. Optimizing a group rereads its live end twice.
    virtual std::uint32_t sample_group_word(std::uint32_t group, std::uint32_t offset) = 0;
    // Actual live425052E4+8*raw_index acquisition. No implicit128-bound clamp:
    // the ordinary body checks a successful sample index only after geometry.
    virtual PointScalarBits2 sample_pair(std::uint32_t raw_index) = 0;
};

// Full supported ordinary4149C740 body, both option paths, real414F62C0 geometry,
// literal SIMD basis, eleven-group sampling and final policy/counter tail. The
// entry angular failure leaves every point byte intact; later failures retain
// preceding writes. No implicit reset of point masks/counters is performed.
// Named effects may throw and earlier stores remain. Invalid tokens, absent
// properties, cold TLS initialization, index>=65, profile>=16, low nonzero local
// actor pointers, and terminal4149DBD7 must raise unsupported at that access.
// Geometry acquisition obeys PointPoseGeometryEffects' immutable-input contract.
// All objects/views are valid, distinct and unsynchronized; reference XYZ is a
// live byte view and a missing DWORD is diagnosed only when consumed.
//
// SSE2 nearest/even, masked exceptions, gradual underflow and strict compilation
// are required. Native RSQRTPS/RCPPS estimates run on the host. Cross-CPU estimate
// identity, complete FPU status/NaN payload parity, pointer ABI, cookies, SEH and
// native cleanup are not supplied. This is not a live engine binding.
void calculate_point_ordinary(CandidatePointResult& point,
    CandidateResultRecord& candidate, std::span<const std::uint8_t> reference_xyz,
    std::uint8_t option, const PointCalculatorIncomingScratch& incoming,
    PointCalculatorEffects& effects);

// Same controller over caller-owned backing bytes, including worker trace/point
// overlays. All point callbacks use the live-view hooks above. Storage remains
// live through dependencies and exceptions; no object reinterpretation occurs.
void calculate_point_ordinary(CandidatePointView point,
    CandidateResultRecord& candidate, std::span<const std::uint8_t> reference_xyz,
    std::uint8_t option, const PointCalculatorIncomingScratch& incoming,
    PointCalculatorEffects& effects);

} // namespace fc
