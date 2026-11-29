#pragma once
#include "fc/candidate_native_fp.hpp"
#include <array>

namespace fc {
// Exact entry metadata for the four Round11 computational instructions:
// FLD64 4205153A, FRNDINT 4205153D, FSTP64 4205153F, FLD64 42051542.
// Source replaces only evidence_instruction and the current memory token.
// Missing execution metadata remains unbound instead of using evidence VAs.
struct RuntimeMathRoundNativeOrigins {
    std::array<CandidateNativeFpInstructionOrigin,4> instructions{};
};

// Ordinary entries into the same recovered Math217 source body. Classifier41
// uses integer/physical stack state only and does not acquire FP bindings.
void classify_runtime_math_420447ef_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateNativeFpInstructionBackend&,CandidateNativeMathReporterEffects&);

// Round11 consumes the physical binary64 formal at entry ESP+4, applies the
// current x87 rounding control, retains its local binary64 store/reload, and
// returns actual ST0 with plain RET. The caller owns argument cleanup.
void round_runtime_math_42051533_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateNativeFpInstructionBackend&,CandidateNativeMathReporterEffects&,
    RuntimeMathRoundNativeOrigins);
// FC_CONTROLWORD_ORDINARY_ADDITIVE_DECLARE_BEGIN
// Physical entryESP+4 requested-value DWORD, entryESP+8 mask DWORD; plain RET.
// Uses the same18-row body and current CW. The required reporter reference is
// constructor compatibility only and is never queried by this control entry.
void update_runtime_math_control_42044935_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateNativeFpInstructionBackend&,CandidateNativeMathReporterEffects&);
// FC_CONTROLWORD_ORDINARY_ADDITIVE_DECLARE_END
} // namespace fc
