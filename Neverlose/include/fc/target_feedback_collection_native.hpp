#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
#include "fc/candidate_resource_native.hpp"
#include "fc/point_scalar_armor_native.hpp"
#include <array>

namespace fc {
class CandidateEntryStateNativeData;
struct CandidatePointerInsertNativeComponents;
struct NativeFmodSharedNativeComponents;
class TargetFeedbackCollectionNativeEffects {
public:
    virtual ~TargetFeedbackCollectionNativeEffects() = default;
    virtual void atan2_4202f7d0(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
    // Retained compatibility boundary. The complete native collector now enters
    // the recovered37-row classifier directly and does not invoke this method.
    virtual void classify_42026d1b(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView&) {
        throw UnsupportedCandidateNativeAbiPath("legacy classifier boundary is not bound");
    }
    virtual void fmod_42031040(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
    virtual void grow_412f0f50(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
};
struct TargetFeedbackCollectionNativeOrigins {
    // Genuine execution metadata for FSTP32 sites, in source order:
    //3925,3992,3A4D,3B06,3C23,3E76,4009,40CD,4246 (prefix414C).
    // The reached source overwrites only evidence_instruction/memory_token.
    std::array<CandidateNativeFpInstructionOrigin,9> result_stores{};
};
struct TargetFeedbackCollectionNativeComponents {
    CandidateEntryStateNativeData& data;
    CandidateResourceCrtNativeEffects& crt;
    PointScalarArmorNativeEffects& initialization_effects; // actual atexit only
    TargetFeedbackCollectionNativeEffects& algorithms;
    CandidateNativeFpInstructionBackend& numeric;
    TargetFeedbackCollectionNativeOrigins origins{};
};
// Complete selected724 cold+warm native instructions at414C3840. ECX is slot;
// output/current/optional are three physical stack arguments. Source owns all
// policy, scalar/packed operations, ring traversals, stack/FS0 and RET12.
// All37 actual CALLs retain physical arguments and current returned metadata.
// Property lookup and classification directly enter their recovered source;
// named atan2/fmod, growth and
// CRT algorithms remain explicit dependencies. Two opaque guard alternatives
// reject after their actual completed prefixes, without invented native unwind.
void collect_target_feedback_414c3840_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    TargetFeedbackCollectionNativeComponents&);

struct TargetFeedbackCollectionBaselineNativeComponents {
    TargetFeedbackCollectionNativeComponents& common;
    CandidatePointerInsertNativeComponents& growth;
};
// Required growth-source route. All six insertion CALLs enter the recovered
//117-row body directly; common.algorithms.grow_412f0f50 is not invoked.
void collect_target_feedback_414c3840_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    TargetFeedbackCollectionBaselineNativeComponents&);
// Required math-source route. All eight actual fmod CALL sites enter the
// recovered body directly, alongside required growth. The earlier overloads
// retain their explicit fmod boundary; this route never falls back to it.
void collect_target_feedback_414c3840_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    TargetFeedbackCollectionBaselineNativeComponents&, NativeFmodSharedNativeComponents&);
}
