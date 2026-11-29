#pragma once
#include "fc/runtime_math_helpers.hpp"

namespace fc {
class RuntimePowerSpecialNativeOrigins {
public:
    virtual ~RuntimePowerSpecialNativeOrigins() = default;
    // Pure metadata, queried only at one of the 60 reached computational
    // instructions in these three bodies. Evidence PCs are not runtime IPs.
    virtual CandidateNativeFpInstructionOrigin origin_for_x87_instruction(
        std::uint32_t evidence_instruction) const = 0;
};
struct RuntimePowerSpecialNativeComponents {
    CandidateNativeFpInstructionBackend& numeric;
    const RuntimePowerSpecialNativeOrigins& origins;
    // Ordinary Round11 receives a copy only at its actual reached CALL.
    // These are supplied records, never an eager origin-provider prefill.
    const RuntimeMathRoundNativeOrigins& round_origins;
};

// Actual physical binary64 stack formals and shared CPU/FP/condition effects.
// The first two entries return their classification/parity in current EAX.
// The last consumes two binary64 formals and the pointer at entry ESP+0x14;
// it writes that target only when the recovered output store is reached.
// Each entry owns its plain RET and leaves formal cleanup to its caller.
void classify_runtime_power_input_42049f50_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimePowerSpecialNativeComponents&);
void classify_runtime_power_exponent_42050e46_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimePowerSpecialNativeComponents&);
void evaluate_runtime_power_special_42050eae_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimePowerSpecialNativeComponents&);
} // namespace fc
