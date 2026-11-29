#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc {
class RuntimePowerReportNativeOrigins {
public:
    virtual ~RuntimePowerReportNativeOrigins() = default;
    // Pure metadata for the reached FSTP64/FLD64 site. Source supplies the
    // evidence address and actual current SS memory token; no PC is invented.
    virtual CandidateNativeFpInstructionOrigin origin_for_x87_instruction(
        std::uint32_t evidence_instruction) const = 0;
};
class RuntimePowerReportNativeEffects {
public:
    virtual ~RuntimePowerReportNativeEffects() = default;
    // Actual selector, packed-record pointer and saved-CW pointer are physical
    // formals. This is the unresolved reporter boundary, not a wrapper result.
    virtual void report_42051423(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
};
struct RuntimePowerReportNativeComponents {
    RuntimePowerReportNativeEffects& effects;
    CandidateNativeFpInstructionBackend& numeric;
    const RuntimePowerReportNativeOrigins& origins;
};

// Ordinary wrappers with 28/23 selected rows (32 distinct shared rows).
// 50910 copies both argument doubles; 50927 leaves record+10h..17h untouched.
// Both own actual CALL/RET, FSTP checked-store-before-commit and post-reporter
// current ESP/EBP reloads. Reporter algorithms and native fault continuation
// remain external; no complete power/math callback supplies these bodies.
void report_runtime_power_42050910_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimePowerReportNativeComponents&);
void report_runtime_power_42050927_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimePowerReportNativeComponents&);
} // namespace fc
