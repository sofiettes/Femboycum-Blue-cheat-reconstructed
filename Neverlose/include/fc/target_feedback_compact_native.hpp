#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
#include "fc/candidate_pointer_insert_native.hpp"

namespace fc {
struct TargetFeedbackCollectionNativeComponents;
struct NativeFmodSharedNativeComponents;
// Only actual named native boundaries. Arguments and output descriptor remain
// physical cells in the shared checked storage. No vector or policy result is
// supplied as a typed C++ return. Collection owns its actual RET12; release
// owns its plain RET. The invalid-allocation algorithm does not return.
class TargetFeedbackCompactNativeEffects {
public:
    virtual ~TargetFeedbackCompactNativeEffects() = default;
    virtual void collect_414c3840(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
    virtual void release_41da7be5(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
    virtual void terminal_42028cef(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
};

// Complete reachable ordinary native graph of413FE770:149 instructions,
// including the terminal CALL. The historical151-row linear span additionally
// contains two unreachable alignment NOPs at413FE7E9 and413FE8B1. ECX is context,
// [entryESP+8] is target and the unused [entryESP+4] is never read. Source owns
// physical frame/FS0, all integer decisions, allocation checks and RET8.
// Raw result is shared EAX, including the unnormalized selected entry+30 word.
void read_target_feedback_compact_413fe770_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    TargetFeedbackCompactNativeEffects&);

struct TargetFeedbackCompactNativeComponents {
    TargetFeedbackCollectionNativeComponents& collection;
    TargetFeedbackCompactNativeEffects& allocation; // release and terminal only
    CandidatePointerInsertNativeComponents& growth;
};
// Baseline route enters the recovered724-row collection source directly at
// the actual CALL. It never invokes allocation.collect_414c3840. The older
// explicit-boundary API above remains available for its separate contract.
void read_target_feedback_compact_413fe770_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    TargetFeedbackCompactNativeComponents&);
// Required math-source route forwards the same recovered fmod dependency to
// collection at its actual CALL, preserving collection RET12 and compact RET8.
void read_target_feedback_compact_413fe770_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    TargetFeedbackCompactNativeComponents&, NativeFmodSharedNativeComponents&);
}
