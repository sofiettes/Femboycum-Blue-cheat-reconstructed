#pragma once
#include "fc/candidate_native_fp.hpp"
#include "fc/runtime_math_context_storage_release_native.hpp"

namespace fc {
enum class RuntimeMathContextRangeNativeEvidenceCallee : std::uint32_t {
    Unsupported = 0,
    Direct4203d838 = 0x4203D838u,
};
class RuntimeMathContextRangeNativeUnresolvedCallBindings {
public:
    virtual ~RuntimeMathContextRangeNativeUnresolvedCallBindings() = default;
    virtual void unresolved_direct_call(
        RuntimeMathContextRangeNativeEvidenceCallee,
        const CandidateNativeMathReporterContext& actual_call) = 0;
};

// Own nineteen-row range caller only. Current ESI and EDI after each real
// lower return drive ADD/CMP/JNE; no lower register preservation or cleanup
// is assumed. The lower algorithm and its returned state stay unresolved.
void apply_runtime_math_context_range_4204d775_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathContextRangeNativeUnresolvedCallBindings&);

struct RuntimeMathContextRangeNativeComponents {
    const RuntimeMathErrorContextNativeComponents& storage_calls;
};

// Own nineteen-row range caller with required ordinary D838 source. Current
// returned ESI and EDI drive ADD/CMP/JNE; no lower preservation is inferred.
void apply_runtime_math_context_range_4204d775_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    const RuntimeMathContextRangeNativeComponents&);
// Required allocation-aware route. The caller keeps the extended bundle
// and all borrowed bindings alive through the synchronous source cycle.
void apply_runtime_math_context_range_4204d775_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,
    CandidateNativeConditionState&,const RuntimeMathErrorContextAllocationSourceNativeComponents&);
} // namespace fc
