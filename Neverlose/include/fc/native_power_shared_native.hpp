#pragma once
#include "fc/candidate_native_fp_large_image.hpp"
#include "fc/runtime_power_fp_helpers.hpp"
#include "fc/runtime_power_special_helpers.hpp"
#include "fc/runtime_power_report_helpers.hpp"
#include <optional>

namespace fc {
class NativePowerSharedNativeOrigins : public RuntimePowerInputNativeOrigins,
    public RuntimePowerSpecialNativeOrigins, public RuntimePowerReportNativeOrigins {
public:
    // One reached-site lookup satisfies all three exact child interfaces and
    // the main computational x87 sites. Evidence addresses are never runtime
    // instruction pointers. Source supplies current memory tokens separately.
    virtual CandidateNativeFpInstructionOrigin origin_for_x87_instruction(
        std::uint32_t evidence_instruction) const override = 0;
};
class NativePowerSharedNativeEffects : public RuntimePowerReportNativeEffects {
public:
    // The SSE error tail owns its actual CALL and argument construction. This
    // is the unresolved reporter algorithm, not a complete power result.
    virtual void report_420454d7(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
};
struct NativePowerSharedNativeComponents {
    NativePowerSharedNativeEffects& effects;
    CandidateNativeFpInstructionBackend& numeric;
    const NativePowerSharedNativeOrigins& origins;
    const RuntimeMathRoundNativeOrigins& round_origins;
    CandidateNativeLargeFpInstructionBackend& large_numeric;
    // Genuine reserved save bits are used only at the reached FNSAVE. Restore
    // data always comes from the actual current108-byte memory operand.
    const std::optional<CandidateNativeX87ReservedEnvironment32>& save_reserved;
    // Explicit only for FUCOMIP. Other requests retain their default contract.
    CandidateNativeFpX87CompareStatusProfile fucomip_profile;
};

// Source draft for the selected1221-row graph: two physical binary64 formals,
// actual shared CPU/FP/conditions, live checked tables and ST0/plain RET.
// Individual instruction and retained reporter contracts remain required.
// Full numerical/source acceptance awaits its dedicated tests and review.
void evaluate_native_power_42032780_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    NativePowerSharedNativeComponents&);
} // namespace fc
