#pragma once
#include "fc/runtime_math_error_helpers.hpp"
#include "fc/runtime_math_control_helpers.hpp"

namespace fc {
class RuntimeMathHandleNativeOrigins {
public:
    virtual ~RuntimeMathHandleNativeOrigins() = default;
    // Pure reached-site metadata for the33 own computational instructions.
    // Evidence addresses never replace actual runtime IP/FOP/selector data.
    virtual CandidateNativeFpInstructionOrigin origin_for_x87_instruction(
        std::uint32_t evidence_instruction) const = 0;
};
struct RuntimeMathHandleNativeComponents {
    CandidateNativeFpInstructionBackend& numeric;
    const RuntimeMathHandleNativeOrigins& origins;
    RuntimeMathErrorNativeComponents& error;
    RuntimeMathControlNativeComponents& control;
};

// Physical entryESP+4 flagsDWORD, entryESP+8 result-pointerDWORD, entryESP+C
// old-CW DWORD BY VALUE. Current execution CW remains authoritative. The seven
// real child calls share current CPU/FP/conditions and retain their own RETs.
// Current EAX is0/1 from the final residual test; no typed C++ result replaces
// physical GP, ST, flags, memory or the source-owned plain RET.
void handle_runtime_math_result_42027286_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    RuntimeMathHandleNativeComponents&);
} // namespace fc
