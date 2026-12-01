#pragma once
#include "fc/runtime_math_error_context_source_components.hpp"

namespace fc {
enum class RuntimeMathContextAllocationNativeEvidenceCallee : std::uint32_t {
    Unsupported=0,
    Direct42025f67=0x42025F67u,
};
// Only the two actual remaining allocation calls use this binding. No mode
// query, error-slot source, allocation policy or returned state is substituted.
class RuntimeMathContextAllocationNativeUnresolvedCallBindings {
public:
    virtual ~RuntimeMathContextAllocationNativeUnresolvedCallBindings()=default;
    virtual void unresolved_direct_call(RuntimeMathContextAllocationNativeEvidenceCallee,
        const CandidateNativeMathReporterContext& actual_call)=0;
    virtual void unresolved_indirect_call(std::uint32_t captured_target,
        const CandidateNativeMathReporterContext& actual_call)=0;
};
// Complete39-row caller. Mode and primary slot enter fixed ordinary source on
// the same CPU/FP/conditions; the caller owns the bundle through all recursion.
// Native DIV/IMUL and retry control flow remain; no host allocator or cap.
void allocate_runtime_math_context_42040c56_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,
    CandidateNativeConditionState&,const RuntimeMathErrorContextAllocationSourceNativeComponents&);
} // namespace fc
