#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc {
// Positive values identify direct CALL evidence only; lower algorithms and
// SDK identities are not supplied by this caller reconstruction.
enum class RuntimeMathContextLinkNativeEvidenceCallee : std::uint32_t {
    Unsupported = 0,
    Direct4204c998 = 0x4204C998u,
    Direct4204ca19 = 0x4204CA19u,
    Direct4204c91b = 0x4204C91Bu,
};
class RuntimeMathContextLinkNativeUnresolvedCallBindings {
public:
    virtual ~RuntimeMathContextLinkNativeUnresolvedCallBindings() = default;
    virtual void unresolved_direct_call(
        RuntimeMathContextLinkNativeEvidenceCallee evidence_callee,
        const CandidateNativeMathReporterContext& actual_call) = 0;
};

// Only the selected30-row conditional caller is reconstructed. Current
// fields, global comparisons, physical formals and returned frames remain
// genuine reached inputs; no lower cleanup or GP/FP preservation is inferred.
void apply_runtime_math_context_link_4203ddb6_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathContextLinkNativeUnresolvedCallBindings&);
} // namespace fc
