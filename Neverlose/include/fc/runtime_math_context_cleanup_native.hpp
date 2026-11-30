#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc {
enum class RuntimeMathContextCleanupNativeEvidenceCallee : std::uint32_t {
    Unsupported = 0,
    Direct4203d838 = 0x4203D838u,
};
class RuntimeMathContextCleanupNativeUnresolvedCallBindings {
public:
    virtual ~RuntimeMathContextCleanupNativeUnresolvedCallBindings() = default;
    virtual void unresolved_direct_call(
        RuntimeMathContextCleanupNativeEvidenceCallee,
        const CandidateNativeMathReporterContext& actual_call) = 0;
};

// Own forty-row caller only. Each stage uses its current ESI field and
// comparison cell; every lower normal return supplies current reached
// GP/stack/FP evidence. No lower identity or cleanup ABI is inferred.
void apply_runtime_math_context_cleanup_4204d331_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathContextCleanupNativeUnresolvedCallBindings&);
} // namespace fc
