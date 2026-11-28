#pragma once
#include "fc/candidate_feedback_gate_native.hpp"
#include "fc/candidate_history_suppression_native.hpp"
#include "fc/candidate_angle_vectors_native.hpp"
#include "fc/candidate_angle_normalization_native.hpp"
#include "fc/candidate_angle_difference_native.hpp"
#include "fc/candidate_direction_angles_native.hpp"
#include <array>

namespace fc {
class CandidateEntryCollectionEffects;
class WrapperInstructionOperands;
struct NativeFmodSharedNativeComponents;

// Exact named native algorithms. Incoming GP/FP metadata is immutable and lazy;
// arguments and outputs are the real physical checked cells. No completed
// selection, angle comparison or vector-result callback replaces this body.
class TargetFeedbackSelectionNativeEffects {
public:
    virtual ~TargetFeedbackSelectionNativeEffects() = default;
    virtual void initial_virtual28_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target) = 0;
    virtual void engine_virtual48_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target) = 0;
    virtual void atan2_4202f7d0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void fmod_42031040(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
};
struct TargetFeedbackSelectionNativeComponents {
    CandidateEntryCollectionEffects& common;
    CandidateEntryStateNativeData& data;
    CandidateResourceCrtNativeEffects& crt;
    PointScalarArmorNativeEffects& initialization_effects;
    TargetFeedbackSelectionNativeEffects& effects;
    CandidateHistorySuppressionNativeEffects& suppression;
    CandidateAngleVectorsNativeComponents& angles;
    CandidateAngleNormalizationNativeComponents& normalization;
    CandidateAngleDifferenceNativeComponents& difference;
    CandidateDirectionAnglesNativeComponents& direction;
    WrapperInstructionOperands& operands;
    CandidateNativeFpInstructionBackend& numeric;
};
struct TargetFeedbackSelectionNativeOrigins {
    // Genuine FSTP32 metadata in actual source order:4134927D,413492FE,
    //4134936A,41349429,41349499,413494D7. Only evidenceVA/token are replaced.
    std::array<CandidateNativeFpInstructionOrigin,6> result_stores{};
};
// Full selected852 successful-wrapper source at41348A60. Object and the two
// comparison-angle words are actual entryESP+4/+8/+C. Owns aligned frame,
// physical saved cells and FS0, four cold-property routes, all43 CALLs,
// arithmetic/vector/FP policy and plainRET. Seven opaque alternatives reject
// only after their actual source prefixes. Engine41349187 is a required live
// wrapper operand and4134918B's23 replaced bytes preserve source state.
// Classifier/property/normalization/angle/suppression/direction/difference
// enter recovered source. Named math remains explicit on this legacy route;
// this entry alone is not the full feedback pipeline.
void select_feedback_heading_41348a60_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    TargetFeedbackSelectionNativeComponents&,TargetFeedbackSelectionNativeOrigins origins = {});
// Required fmod route for this entry and its recovered normalization/difference
// children. Each child owns its real CALL/RET; the selected native instructions
// retain their argument cleanup and independently supplied FSTP32 origins.
void select_feedback_heading_41348a60_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    TargetFeedbackSelectionNativeComponents&,NativeFmodSharedNativeComponents&,
    TargetFeedbackSelectionNativeOrigins origins = {});
}
