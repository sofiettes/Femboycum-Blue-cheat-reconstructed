#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc {
enum class RuntimeMathContextCleanupD016NativeEvidenceCallee : std::uint32_t {
    Unsupported = 0,
    Direct4203d838 = 0x4203D838u,
};
class RuntimeMathContextCleanupD016NativeUnresolvedCallBindings {
public:
    virtual ~RuntimeMathContextCleanupD016NativeUnresolvedCallBindings() = default;
    virtual void unresolved_direct_call(
        RuntimeMathContextCleanupD016NativeEvidenceCallee,
        const CandidateNativeMathReporterContext& actual_call) = 0;
};

// Own eighty-eight-row caller only. Each stage uses its current ESI field and
// comparison cell; every lower normal return supplies current reached
// GP/stack/FP evidence. No lower identity or cleanup ABI is inferred.
void apply_runtime_math_context_cleanup_4204d016_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathContextCleanupD016NativeUnresolvedCallBindings&);
} // namespace fc
