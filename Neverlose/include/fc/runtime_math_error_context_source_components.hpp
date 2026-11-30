#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc {
class RuntimeMathContextGetterNativeUnresolvedCallBindings;
class RuntimeMathContextFieldsNativeUnresolvedCallBindings;

// Only the two actual indirect storage calls use this binding. The target
// is checked DWORD data captured before CALL, never a host function pointer.
class RuntimeMathContextStorageIatNativeUnresolvedCallBindings {
public:
    virtual ~RuntimeMathContextStorageIatNativeUnresolvedCallBindings() = default;
    virtual void unresolved_indirect_call(std::uint32_t captured_target,
        const CandidateNativeMathReporterContext& actual_call) = 0;
};

// The caller keeps this bundle and all three binding objects alive throughout
// the synchronous invocation, including recursive storage/getter entries.
// Source children are fixed ordinary functions. References supply only actual
// remaining opaque calls; no callback, default state or depth cap closes a
// reconstructed edge. Const bundle access preserves binding identities.
struct RuntimeMathErrorContextNativeComponents {
    RuntimeMathContextStorageIatNativeUnresolvedCallBindings& storage_iat;
    RuntimeMathContextGetterNativeUnresolvedCallBindings& getter_calls;
    RuntimeMathContextFieldsNativeUnresolvedCallBindings& fields_calls;
};
} // namespace fc
