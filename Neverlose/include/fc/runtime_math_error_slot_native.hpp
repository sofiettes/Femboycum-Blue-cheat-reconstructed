#pragma once
#include "fc/candidate_native_fp.hpp"
#include "fc/runtime_math_error_context_source_components.hpp"

namespace fc {
// The one algorithm which remains unresolved in these two caller bodies.
// This is the actual CALL42026FB4 ->4203DC15, not a typed pointer provider,
// host error/TLS substitute, inferred SDK routine or fallback calling ABI.
class RuntimeMathErrorSlotNativeUnresolvedCallBindings {
public:
    virtual ~RuntimeMathErrorSlotNativeUnresolvedCallBindings() = default;
    virtual void unresolved_call_4203dc15(
        const CandidateNativeMathReporterContext& actual_call) = 0;
};

// No incoming formals. Consumes the actual returned machine state of the
// unresolved call, selects literal424ADF20 for returnedEAX0 or adds10h to
// nonzero currentEAX modulo32, and owns its actual current-stack plainRET.
void resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathErrorSlotNativeUnresolvedCallBindings&);

// One physical typeDWORD at entryESP+4. Types1/2/3 issue their real CALL to
// the resolver source above and publish21h/22h through actual returnedEAX.
// Other types retain the source SUB-chain result/flags. The entry owns RET0;
// its caller owns the incoming formal. No full reporter/OS policy is claimed.
void set_runtime_math_error_code_42027255_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathErrorSlotNativeUnresolvedCallBindings&);
// FC_ERROR_SLOT_CONTEXT_SOURCE_API_BEGIN
// The required route supplies only the lower unresolved CALL bindings.
// It enters ordinary context-getter source at the actual CALL before any
// legacy whole-call joint. Incoming EBX/EDI/ESP remain genuine reached inputs;
// no defaults or whole-getter callback are supplied by this component.
class RuntimeMathContextGetterNativeUnresolvedCallBindings;
struct RuntimeMathErrorSlotSourceNativeComponents {
    RuntimeMathContextGetterNativeUnresolvedCallBindings& context_getter;
};

void resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathErrorSlotSourceNativeComponents&);
void set_runtime_math_error_code_42027255_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathErrorSlotSourceNativeComponents&);
// FC_ERROR_SLOT_CONTEXT_SOURCE_API_END
// FC_ERROR_SLOT_CONTEXT_FIELDS_SOURCE_API_BEGIN
// A distinct bundle preserves the existing one-reference required67 route.
// This route additionally requires getter4203DCA8 -> ordinary4203DE01 source.
struct RuntimeMathContextGetterSourceNativeComponents;
struct RuntimeMathErrorSlotContextFieldsSourceNativeComponents {
    RuntimeMathContextGetterSourceNativeComponents& context_getter;
};
void resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathErrorSlotContextFieldsSourceNativeComponents&);
void set_runtime_math_error_code_42027255_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathErrorSlotContextFieldsSourceNativeComponents&);
// FC_ERROR_SLOT_CONTEXT_FIELDS_SOURCE_API_END
// Required full getter/fields route sharing lower bindings with storage.
void resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    const RuntimeMathErrorContextNativeComponents&);
void set_runtime_math_error_code_42027255_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    const RuntimeMathErrorContextNativeComponents&);
// Required allocation-aware route. The caller keeps the extended bundle
// and all borrowed bindings alive through the synchronous source cycle.
void resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,
    CandidateNativeConditionState&,const RuntimeMathErrorContextAllocationSourceNativeComponents&);
void set_runtime_math_error_code_42027255_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,
    CandidateNativeConditionState&,const RuntimeMathErrorContextAllocationSourceNativeComponents&);
} // namespace fc
