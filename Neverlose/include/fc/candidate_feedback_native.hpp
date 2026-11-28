#pragma once
#include "fc/candidate_feedback_query_native.hpp"
#include "fc/point_prescreen_native.hpp"

namespace fc {
struct NativeFmodSharedNativeComponents;
struct CandidateFeedbackCacheNativeComponents;
struct CandidateFeedbackCacheBaselineNativeComponents;
struct CandidateFeedbackCachePolicyNativeComponents;
struct CandidateFeedbackCacheConnectedNativeComponents;
struct CandidateFeedbackNativeOrigins {
    PointPrescreenNativeOrigins kind3_prescreen{};
    PointPrescreenNativeOrigins kind2_prescreen{};
    CandidateNativeFpInstructionOrigin kind3_result_store{};
    CandidateNativeFpInstructionOrigin kind2_result_store{};
};

// Selected83 native candidate stage. ECX and [entryESP+4] are physical inputs.
// Source owns its aligned frame, live output byte, integer/SSE decisions,
// qualification/publication order, cookie and RET4. Query and both prescreens
// enter recovered native source, sharing the same checked CPU/FP/conditions.
// Cache components expose their remaining exact native dependencies; no
// completed Feedback result or host numerical policy is supplied here.
void prepare_candidate_feedback_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidateEntryCollectionEffects&, CandidateFeedbackQueryNativeEffects&,
    CandidateEntryStateNativeData&, CandidateResourceCrtNativeEffects&,
    PointScalarArmorNativeEffects&, PointPrescreenNativeEffects&,
    CandidateFeedbackCacheNativeComponents&, WrapperInstructionOperands&,
    CandidateNativeFpInstructionBackend&,
    CandidateFeedbackNativeOrigins origins = {});
// Required source cache bundles also enter native compact/collection and the
// larger reader policy. Legacy completed-reader/collector boundaries in the
// older cache bundle are not fallback routes in this overload.
void prepare_candidate_feedback_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidateEntryCollectionEffects&, CandidateFeedbackQueryNativeEffects&,
    CandidateEntryStateNativeData&, CandidateResourceCrtNativeEffects&,
    PointScalarArmorNativeEffects&, PointPrescreenNativeEffects&,
    CandidateFeedbackCacheBaselineNativeComponents&, WrapperInstructionOperands&,
    CandidateNativeFpInstructionBackend&,
    CandidateFeedbackNativeOrigins origins = {});
// Required connected History and Scalar children through both cache CALLs.
void prepare_candidate_feedback_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidateEntryCollectionEffects&, CandidateFeedbackQueryNativeEffects&,
    CandidateEntryStateNativeData&, CandidateResourceCrtNativeEffects&,
    PointScalarArmorNativeEffects&, PointPrescreenNativeEffects&,
    CandidateFeedbackCacheConnectedNativeComponents&, WrapperInstructionOperands&,
    CandidateNativeFpInstructionBackend&,
    CandidateFeedbackNativeOrigins origins = {});
// Required selection/update source route through the actual cache CALLs.
void prepare_candidate_feedback_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidateEntryCollectionEffects&, CandidateFeedbackQueryNativeEffects&,
    CandidateEntryStateNativeData&, CandidateResourceCrtNativeEffects&,
    PointScalarArmorNativeEffects&, PointPrescreenNativeEffects&,
    CandidateFeedbackCachePolicyNativeComponents&, WrapperInstructionOperands&,
    CandidateNativeFpInstructionBackend&,
    CandidateFeedbackNativeOrigins origins = {});
// Required fmod route propagates the same math source through both actual
// connected cache CALLs. Existing origins remain independent parent metadata.
void prepare_candidate_feedback_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidateEntryCollectionEffects&, CandidateFeedbackQueryNativeEffects&,
    CandidateEntryStateNativeData&, CandidateResourceCrtNativeEffects&,
    PointScalarArmorNativeEffects&, PointPrescreenNativeEffects&,
    CandidateFeedbackCacheConnectedNativeComponents&, WrapperInstructionOperands&,
    CandidateNativeFpInstructionBackend&, NativeFmodSharedNativeComponents&,
    CandidateFeedbackNativeOrigins origins = {});

}
