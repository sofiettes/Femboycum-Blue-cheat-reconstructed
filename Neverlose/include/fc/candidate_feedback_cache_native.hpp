#pragma once
#include "fc/candidate_feedback_gate_native.hpp"
#include "fc/target_feedback_compact_native.hpp"
#include "fc/target_feedback_reader_native_origins.hpp"

namespace fc {
struct NativeFmodSharedNativeComponents;
struct TargetFeedbackReaderPolicyNativeComponents;
struct TargetFeedbackReaderConnectedNativeComponents;
struct TargetFeedbackReaderNativeComponents;
// Exact native413FE970 algorithm boundary, pending its separate source entry.
// Owns neither wrapper policy nor a completed cache-result callback. Arguments
// are four real physical words; output, EAX and all returned metadata come from
// this issued native CALL. Actual algorithm may mutate shared storage or fail.
class CandidateFeedbackCachedReaderNativeEffects {
public:
    virtual ~CandidateFeedbackCachedReaderNativeEffects() = default;
    virtual void reader_413fe970(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
};

struct CandidateFeedbackCacheNativeComponents {
    CandidateEntryStateNativeData& data;
    CandidateResourceCrtNativeEffects& crt;
    PointScalarArmorNativeEffects& property_effects;
    TargetFeedbackCompactNativeEffects& compact_effects;
    CandidateFeedbackCachedReaderNativeEffects& reader_effects;
};

// Native34-row413F8870: ECX=entry; [entryESP+4] is intentionally unused and
// [entryESP+8] is target. Directly enters gate88 and compact149 source. Owns
// savedESI, actual local argument cells, current returned state and RET8.
void read_candidate_feedback_compact_cached_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateFeedbackCacheNativeComponents&);

// Native33-row413F3A40: ECX=entry, physical formals object/target/reference.
// Owns enable/cache policy and four actual reader pushes, publication, POP and
// RET12. Native reader413FE970 remains the exact named algorithm boundary above.
void read_target_feedback_cached_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateFeedbackCacheNativeComponents&);

struct CandidateFeedbackCacheBaselineNativeComponents {
    CandidateFeedbackCacheNativeComponents& common;
    TargetFeedbackCompactNativeComponents& compact;
    TargetFeedbackReaderNativeComponents& reader;
    TargetFeedbackReaderNativeOrigins reader_origins{};
};
struct CandidateFeedbackCachePolicyNativeComponents {
    CandidateFeedbackCacheNativeComponents& common;
    TargetFeedbackCompactNativeComponents& compact;
    TargetFeedbackReaderPolicyNativeComponents& reader;
    TargetFeedbackReaderNativeOrigins reader_origins{};
};
struct CandidateFeedbackCacheConnectedNativeComponents {
    CandidateFeedbackCacheNativeComponents& common;
    TargetFeedbackCompactNativeComponents& compact;
    TargetFeedbackReaderConnectedNativeComponents& reader;
    TargetFeedbackReaderNativeOrigins reader_origins{};
};
// Required connected reader/update children through both native cache entries.
void read_candidate_feedback_compact_cached_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateFeedbackCacheConnectedNativeComponents&);
void read_target_feedback_cached_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateFeedbackCacheConnectedNativeComponents&);
// Required reader-policy route retains source-owned selection/update children
// across the actual cache CALL. No completed selection/update is substituted.
void read_candidate_feedback_compact_cached_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateFeedbackCachePolicyNativeComponents&);
void read_target_feedback_cached_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateFeedbackCachePolicyNativeComponents&);
// Required source bundles close both actual cache-miss calls. The baseline
// functions enter recovered compact/collection and larger reader source;
// common.compact_effects and common.reader_effects remain legacy-only fields.
void read_candidate_feedback_compact_cached_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateFeedbackCacheBaselineNativeComponents&);
void read_target_feedback_cached_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateFeedbackCacheBaselineNativeComponents&);
// Required fmod route: both actual miss CALLs enter their recovered children
// with the same math dependency, current state and physical arguments.
void read_candidate_feedback_compact_cached_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateFeedbackCacheConnectedNativeComponents&,NativeFmodSharedNativeComponents&);
void read_target_feedback_cached_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateFeedbackCacheConnectedNativeComponents&,NativeFmodSharedNativeComponents&);

}
