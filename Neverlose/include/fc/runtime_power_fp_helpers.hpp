#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc {
class RuntimePowerInputNativeOrigins {
public:
    virtual ~RuntimePowerInputNativeOrigins() = default;
    // Pure metadata, queried only for the reached FLD64 C4 or FLD80 E9 site.
    // Source replaces evidence_instruction and the current memory token.
    virtual CandidateNativeFpInstructionOrigin origin_for_x87_instruction(
        std::uint32_t evidence_instruction) const = 0;
};
struct RuntimePowerInputNativeComponents {
    CandidateNativeFpInstructionBackend& numeric;
    const RuntimePowerInputNativeOrigins& origins;
};

// Six source instructions. The input dword is at entry ESP+4; its high WORD
// receives the temporary masked CW. EDX and integer conditions are actual
// outputs. Plain RET leaves the parent-owned saved-CW dword in place.
void set_runtime_power_control_42050985_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateNativeFpInstructionBackend&);

// Twenty-one source instructions. Current EDX points to binary64 data. The
// special path owns its overlapping10-byte scratch stores and repeated input
// reads. ST0, EAX/ECX and returned classification flags follow the native path;
// plain RET consumes no formal. No host conversion or complete load callback.
void load_runtime_power_input_420509b5_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    RuntimePowerInputNativeComponents&);
} // namespace fc
