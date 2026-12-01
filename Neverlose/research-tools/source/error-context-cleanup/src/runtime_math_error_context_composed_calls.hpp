#pragma once
#include "fc/runtime_math_error_context_composed_source.hpp"
#ifndef FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE
#define FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE composed_context_detail
#endif
namespace fc { namespace FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE {
// Private compiled CALL-site wiring only. Node source supplies an immutable
// literal site/evidence or already captured indirect operands; no public
// source selector or user-provided source callback exists.
void call_direct(std::uint32_t site,std::uint32_t evidence_callee_entry,
    CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,
    const RuntimeMathErrorContextComposedSourceNativeComponents&);
void call_indirect_captured(std::uint32_t site,std::uint32_t instruction_length,
    std::uint32_t captured_esp,std::uint32_t captured_target,
    CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,
    const RuntimeMathErrorContextComposedSourceNativeComponents&);
} } // namespace fc::detail
