#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
#include "fc/candidate_history_suppression_native.hpp"
#include "fc/point_scalar_native.hpp"
#include <array>
namespace fc {
class CandidateEntryCollectionEffects;
class WrapperInstructionOperands;
struct CandidateDirectionAnglesNativeComponents;
struct CandidateActorResourceNativeComponents;
struct CandidateFeedbackBoundsNativeComponents;
struct CandidateHistorySourceNativeComponents;
struct CandidateHistoryConnectedNativeComponents;
struct NativeFmodSharedNativeComponents;
// Exact named native algorithms pending their separate shared-state closure.
// Every output belongs to the issued CALL's actual GP/FP/stack phase; these
// methods supply neither an update decision nor a typed scalar/bounds result.
class TargetFeedbackUpdateNativeEffects {
public:
    virtual ~TargetFeedbackUpdateNativeEffects() = default;
    virtual void history_413f3ac0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void bounds_412f6f30(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void resource_41b68fe0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void scalar_4136df20(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void trace_virtual14_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,
        std::uint32_t captured_table,std::uint32_t captured_target) = 0;
    virtual void fmod_42031040(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
};
struct TargetFeedbackUpdateNativeComponents {
    CandidateEntryCollectionEffects& common;
    TargetFeedbackUpdateNativeEffects& effects;
    CandidateHistorySuppressionNativeEffects& suppression;
    CandidateDirectionAnglesNativeComponents& transform;
    WrapperInstructionOperands& operands;
    CandidateNativeFpInstructionBackend& numeric;
    CandidateActorResourceNativeComponents& resource;
};
struct TargetFeedbackUpdateNativeOrigins {
    // Four genuine FSTP32 sites in source order:413FDCDD,413FDE2D,
    //413FE5AD,413FE675. Source replaces only evidenceVA/current memory token.
    std::array<CandidateNativeFpInstructionOrigin,4> result_stores{};
};
// Required recovered children for the modern source route. The ordinary API
// below retains its explicit named-calculation boundaries. This bundle has no
// fallback: every actual bounds/history/scalar CALL enters the child source.
struct TargetFeedbackUpdateSourceNativeComponents {
    TargetFeedbackUpdateNativeComponents& common;
    CandidateFeedbackBoundsNativeComponents& bounds;
    CandidateHistorySourceNativeComponents& history;
    PointScalarSourceNativeComponents& scalar;
    // Each actual scalar CALL keeps independent genuine child metadata.
    std::array<PointScalarNativeOrigins,2> scalar_origins{};
};
// Required nested History route and both recovered Scalar trace children.
struct TargetFeedbackUpdateConnectedNativeComponents {
    TargetFeedbackUpdateNativeComponents& common;
    CandidateFeedbackBoundsNativeComponents& bounds;
    CandidateHistoryConnectedNativeComponents& history;
    PointScalarConnectedNativeComponents& scalar;
    std::array<PointScalarNativeOrigins,2> scalar_origins{};
};
// Complete761-instruction successful-wrapper413FD8F0 body. ECX is the entry;
// three physical formals are object/resource/reference. Owns the aligned
//0x280-byte frame, all29 CALLs, two required EngineTraceClient004 operands,
// four guarded alternatives, current returned state and physical RET12.
// Suppression/classifier/filter/direction/cookie enter recovered source.
void update_target_feedback_413fd8f0_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    TargetFeedbackUpdateNativeComponents&,TargetFeedbackUpdateNativeOrigins origins = {});
void update_target_feedback_413fd8f0_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    TargetFeedbackUpdateSourceNativeComponents&,TargetFeedbackUpdateNativeOrigins origins = {});
void update_target_feedback_413fd8f0_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    TargetFeedbackUpdateConnectedNativeComponents&,TargetFeedbackUpdateNativeOrigins origins = {});
// Required remainder source route. Both direct calls and the reached
// History/EntryTest/Lookup/Generator chain use this same math dependency.
// Existing connected children and caller-owned cleanup remain unchanged.
void update_target_feedback_413fd8f0_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    TargetFeedbackUpdateConnectedNativeComponents&,NativeFmodSharedNativeComponents&,
    TargetFeedbackUpdateNativeOrigins origins = {});
}
