#pragma once
#include "fc/runtime_math_context_storage_release_native.hpp"

namespace fc {
struct RuntimeMathContextRangeCleanupNativeComponents {
    const RuntimeMathErrorContextNativeComponents& storage_calls;
};

// Own65-row caller with ten ordinary Range children and seven ordinary D838
// children. The required storage binding supplies only D838 actual lower calls.
// Later operands, loop state and ADD ESP remain current; no loop cap is added.
void apply_runtime_math_context_range_cleanup_4204d415_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    const RuntimeMathContextRangeCleanupNativeComponents&);
// Required allocation-aware route. The caller keeps the extended bundle
// and all borrowed bindings alive through the synchronous source cycle.
void apply_runtime_math_context_range_cleanup_4204d415_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,
    CandidateNativeConditionState&,const RuntimeMathErrorContextAllocationSourceNativeComponents&);
} // namespace fc
