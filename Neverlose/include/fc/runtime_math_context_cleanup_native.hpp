#pragma once
#include "fc/candidate_native_fp.hpp"
#include "fc/runtime_math_context_storage_release_native.hpp"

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

struct RuntimeMathContextCleanupNativeComponents {
    const RuntimeMathErrorContextNativeComponents& storage_calls;
    explicit constexpr RuntimeMathContextCleanupNativeComponents(
        const RuntimeMathErrorContextNativeComponents& calls) noexcept
        :storage_calls(calls) {}
};
// Complete original caller rows. Every real D838 CALL5 enters its required
// ordinary source on the same CPU, FP and condition state. Only D838's actual
// unresolved callees introduce opaque returned phases; no outer joint is made.
void apply_runtime_math_context_cleanup_4204d331_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,
    CandidateNativeConditionState&,const RuntimeMathContextCleanupNativeComponents&);
// Required allocation-aware route. The caller keeps the extended bundle
// and all borrowed bindings alive through the synchronous source cycle.
void apply_runtime_math_context_cleanup_4204d331_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,
    CandidateNativeConditionState&,const RuntimeMathErrorContextAllocationSourceNativeComponents&);
} // namespace fc
