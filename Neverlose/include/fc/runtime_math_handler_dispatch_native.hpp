#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc {
// These are the two actual indirect calls, not decoded host function pointers
// or inferred checker/handler algorithms. Bindings receive current physical
// stack and immutable joint-entry GP/FP views for each exact issued CALL.
class RuntimeMathHandlerDispatchNativeBindings {
public:
    virtual ~RuntimeMathHandlerDispatchNativeBindings() = default;
    virtual void call_42041d6c(std::uint32_t actual_target,
        const CandidateNativeMathReporterContext&) = 0;
    virtual void call_42041d72(std::uint32_t actual_target,
        const CandidateNativeMathReporterContext&) = 0;
};

// Twenty-one actual local rows, conditional on both unresolved callees
// returning normally through their supplied joint phase effects. One physical
// DWORD formal is pushed only on the nonzero path. Each caller POP and RET0
// uses current physical stack; no callee cleanup or saved-target assumption.
// The zero branch writes full EAX0 and consumes no formal, binding or FP field.
void dispatch_runtime_math_handler_42041d42_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    RuntimeMathHandlerDispatchNativeBindings&);
} // namespace fc
