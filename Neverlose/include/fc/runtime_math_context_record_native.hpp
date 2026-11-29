#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc {
// Positive values identify direct CALL evidence, not host procedures or
// recovered SDK identities. All four lower algorithms remain unresolved.
enum class RuntimeMathContextRecordNativeEvidenceCallee : std::uint32_t {
    Unsupported = 0,
    Direct41e02a10 = 0x41E02A10u,
    Direct4202a185 = 0x4202A185u,
    Direct4203ddb6 = 0x4203DDB6u,
    Direct4203e007 = 0x4203E007u,
};
class RuntimeMathContextRecordNativeUnresolvedCallBindings {
public:
    virtual ~RuntimeMathContextRecordNativeUnresolvedCallBindings() = default;
    virtual void unresolved_direct_call(
        RuntimeMathContextRecordNativeEvidenceCallee evidence_callee,
        const CandidateNativeMathReporterContext& actual_call) = 0;
};

// Only the selected27-row caller is reconstructed. The first actual lower
// return must supply current frame/stack state; no EBP prologue, saved-cell
// layout or lower cleanup ABI is inferred. Own source restores current FS0,
// pops its actual saved cells and owns LEAVE/RET12. Final EAX/FP stay lazy.
void apply_runtime_math_context_record_4203dfb9_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathContextRecordNativeUnresolvedCallBindings&);
} // namespace fc
