#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc {
// Only reached, actual remaining lower CALLs use this interface. The direct
// integer is original callee evidence; the indirect integer is captured live
// machine data. Neither is invoked as a host procedure pointer. Exact issued
// CALL site/length/phase/stack/GP/FP identity remains in actual_call.
class RuntimeMathErrorContextComposedNativeUnresolvedCallBindings {
public:
    virtual ~RuntimeMathErrorContextComposedNativeUnresolvedCallBindings()=default;
    virtual void unresolved_direct_call(std::uint32_t evidence_callee_entry,
        const CandidateNativeMathReporterContext& actual_call)=0;
    virtual void unresolved_indirect_call(std::uint32_t captured_target,
        const CandidateNativeMathReporterContext& actual_call)=0;
};

// One required, caller-owned actual-lower binding for the complete composed
// route. It selects no source algorithm. Every reconstructed child is a fixed
// ordinary function, invoked on the same ABI/FP/condition state with this exact
// borrowed bundle throughout synchronous recursion. No optional binding,
// source callback, temporary adapter, default state or depth cap is provided.
// Existing published bundles and overloads remain separate, unchanged APIs.
struct RuntimeMathErrorContextComposedSourceNativeComponents {
    RuntimeMathErrorContextComposedNativeUnresolvedCallBindings& actual_calls;
};
} // namespace fc
