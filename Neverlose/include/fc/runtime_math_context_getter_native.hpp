#pragma once
#include "fc/candidate_native_fp.hpp"
#include "fc/runtime_math_error_context_source_components.hpp"

namespace fc {
// Positive values identify the selected direct CALL evidence targets. They
// are not current host procedure pointers, resolved SDK identities or a
// claim that any of these five callee algorithms has been reconstructed.
enum class RuntimeMathContextGetterNativeEvidenceCallee : std::uint32_t {
    Unsupported = 0,
    Direct4203fa50 = 0x4203FA50u,
    Direct4203fa8f = 0x4203FA8Fu,
    Direct42040c56 = 0x42040C56u,
    Direct4203d838 = 0x4203D838u,
    Direct4203de01 = 0x4203DE01u,
};

class RuntimeMathContextGetterNativeUnresolvedCallBindings {
public:
    virtual ~RuntimeMathContextGetterNativeUnresolvedCallBindings() = default;
    virtual void unresolved_direct_call(
        RuntimeMathContextGetterNativeEvidenceCallee evidence_callee,
        const CandidateNativeMathReporterContext& actual_call) = 0;
    // The DWORD comes from the current checked indirect target cell before
    // the actual CALL return-address store. It is data, never invoked as a
    // host pointer. The call context retains its distinct actual site/size.
    virtual void unresolved_indirect_call(std::uint32_t captured_target,
        const CandidateNativeMathReporterContext& actual_call) = 0;
};

// Reconstructs only the bounded 67-row caller under explicit normal-return
// effects for its eleven unresolved CALLs. Its selected own rows read no
// incoming formal; the unimplemented callees' formal/cleanup ABIs are not
// inferred. The source owns its physical current-stack plain RET and samples
// current EBX after the final unresolved call before restoring saved EBX.
void resolve_runtime_math_context_4203dc15_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathContextGetterNativeUnresolvedCallBindings&);
// FC_GETTER_FIELDS_SOURCE_API_BEGIN
// The required route owns ordinary4203DE01 source at its actual CALL and
// supplies only that child's remaining lower bindings. Other getter calls
// retain the existing evidence/indirect interface. No whole-field callback,
// default EBP, cleanup policy or fallback is part of this component.
class RuntimeMathContextFieldsNativeUnresolvedCallBindings;
struct RuntimeMathContextGetterSourceNativeComponents {
    RuntimeMathContextGetterNativeUnresolvedCallBindings& remaining_calls;
    RuntimeMathContextFieldsNativeUnresolvedCallBindings& fields;
};
void resolve_runtime_math_context_4203dc15_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathContextGetterSourceNativeComponents&);
// FC_GETTER_FIELDS_SOURCE_API_END
// Required storage/getter/fields source cycle with caller-lived leaf bindings.
void resolve_runtime_math_context_4203dc15_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    const RuntimeMathErrorContextNativeComponents&);
// Required allocation-aware route. The caller keeps the extended bundle
// and all borrowed bindings alive through the synchronous source cycle.
void resolve_runtime_math_context_4203dc15_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,
    CandidateNativeConditionState&,const RuntimeMathErrorContextAllocationSourceNativeComponents&);
} // namespace fc
