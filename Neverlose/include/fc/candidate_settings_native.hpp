#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc {
class CandidateEntryStateNativeData;

class CandidateSettingsNativeTerminalEffects {
public:
    virtual ~CandidateSettingsNativeTerminalEffects() = default;
    // Actual selected nonreturning412AF300 call. Throw/stop; normal return is
    // rejected by source with joint CPU/FP/condition poisoning, never completion.
    virtual void index_error_412af300_with_native_entry(
        const CandidateNativePrimitiveEntry&) = 0;
};

// Full221-row selected4149DFE0. Actual ECX/stack/currentGP/virtualFS0, both
// issued Math217 calls, direct raw80 FSTP32, three nonreturning terminal calls,
// current-ESP ADD3C/fourPOPs/plainRET. Two warm epochs; no whole-math callback.
// Raw FS2C uses the existing per-occurrence StateData input, no new old vtable.
// Numeric/backend/OS boundaries remain explicit; no native fault/unwind claim.
void prepare_candidate_settings_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidateNativeFpInstructionBackend&, CandidateNativeMathReporterEffects&,
    CandidateEntryStateNativeData&, CandidateSettingsNativeTerminalEffects&);
} // namespace fc
