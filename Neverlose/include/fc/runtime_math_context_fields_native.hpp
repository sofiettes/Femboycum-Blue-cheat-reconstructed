#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc {
// Positive values name direct CALL evidence, never live host pointers or
// identified SDK routines. Both lower algorithms remain unresolved.
enum class RuntimeMathContextFieldsNativeEvidenceCallee : std::uint32_t {
    Unsupported = 0,
    Direct4203df67 = 0x4203DF67u,
    Direct4203dfb9 = 0x4203DFB9u,
};
class RuntimeMathContextFieldsNativeUnresolvedCallBindings {
public:
    virtual ~RuntimeMathContextFieldsNativeUnresolvedCallBindings() = default;
    virtual void unresolved_direct_call(
        RuntimeMathContextFieldsNativeEvidenceCallee evidence_callee,
        const CandidateNativeMathReporterContext& actual_call) = 0;
};

// Owns only the selected54-row source, its current-frame literal field writes
// and its actual LEAVE/plainRET. The first formal's pointer is reloaded at
// each of the seven reached pointer-load rows. The second formal is passed by cell address only;
// the local byte[EBP-1] has no dedicated initialization/read in this body.
// There is no typed-object identity, inferred child cleanup or host fallback.
void apply_runtime_math_context_fields_4203de01_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathContextFieldsNativeUnresolvedCallBindings&);
} // namespace fc
