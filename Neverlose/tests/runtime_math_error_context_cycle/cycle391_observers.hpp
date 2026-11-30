#pragma once
#include <cstdint>

#include "fc/runtime_math_context_cleanup_d016_native.hpp"
#include "fc/runtime_math_context_cleanup_native.hpp"
#include "fc/runtime_math_context_fields_native.hpp"
#include "fc/runtime_math_context_getter_native.hpp"
#include "fc/runtime_math_context_range_cleanup_native.hpp"
#include "fc/runtime_math_context_range_native.hpp"
#include "fc/runtime_math_context_storage_release_native.hpp"
#include "fc/runtime_math_error_code_map_native.hpp"
#include "fc/runtime_math_error_slot_native.hpp"

// Declare every renamed overload before a source CPP is included. The original
// component headers have already supplied their types and pragma-once state.
namespace fc {
void observed_cycle391_apply_runtime_math_context_cleanup_4204d016_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimeMathContextCleanupD016NativeUnresolvedCallBindings&);
void observed_cycle391_apply_runtime_math_context_cleanup_4204d331_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimeMathContextCleanupNativeUnresolvedCallBindings&);
void observed_cycle391_apply_runtime_math_context_range_4204d775_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimeMathContextRangeNativeUnresolvedCallBindings&);
void observed_cycle391_apply_runtime_math_context_cleanup_4204d016_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&, CandidateNativeConditionState&,const RuntimeMathContextCleanupD016NativeComponents&);
void observed_cycle391_apply_runtime_math_context_cleanup_4204d331_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&, CandidateNativeConditionState&,const RuntimeMathContextCleanupNativeComponents&);
void observed_cycle391_apply_runtime_math_context_fields_4203de01_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&, CandidateNativeFpState&, CandidateNativeConditionState&, RuntimeMathContextFieldsNativeUnresolvedCallBindings&);
void observed_cycle391_resolve_runtime_math_context_4203dc15_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&, CandidateNativeFpState&, CandidateNativeConditionState&, RuntimeMathContextGetterNativeUnresolvedCallBindings&);
void observed_cycle391_resolve_runtime_math_context_4203dc15_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&, CandidateNativeFpState&, CandidateNativeConditionState&, RuntimeMathContextGetterSourceNativeComponents&);
void observed_cycle391_resolve_runtime_math_context_4203dc15_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&, CandidateNativeFpState&, CandidateNativeConditionState&, const RuntimeMathErrorContextNativeComponents&);
void observed_cycle391_apply_runtime_math_context_range_cleanup_4204d415_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&, CandidateNativeFpState&, CandidateNativeConditionState&, const RuntimeMathContextRangeCleanupNativeComponents&);
void observed_cycle391_apply_runtime_math_context_range_4204d775_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&, CandidateNativeFpState&, CandidateNativeConditionState&, const RuntimeMathContextRangeNativeComponents&);
void observed_cycle391_apply_runtime_math_context_storage_release_4203d838_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&, CandidateNativeFpState&, CandidateNativeConditionState&, const RuntimeMathErrorContextNativeComponents&);
void observed_cycle391_map_runtime_math_error_code_42026ffd_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&, CandidateNativeFpState&, CandidateNativeConditionState&);
void observed_cycle391_resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&, CandidateNativeFpState&, CandidateNativeConditionState&, RuntimeMathErrorSlotNativeUnresolvedCallBindings&);
void observed_cycle391_set_runtime_math_error_code_42027255_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&, CandidateNativeFpState&, CandidateNativeConditionState&, RuntimeMathErrorSlotNativeUnresolvedCallBindings&);
void observed_cycle391_resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&, CandidateNativeFpState&, CandidateNativeConditionState&, RuntimeMathErrorSlotSourceNativeComponents&);
void observed_cycle391_set_runtime_math_error_code_42027255_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&, CandidateNativeFpState&, CandidateNativeConditionState&, RuntimeMathErrorSlotSourceNativeComponents&);
void observed_cycle391_resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&, CandidateNativeFpState&, CandidateNativeConditionState&, RuntimeMathErrorSlotContextFieldsSourceNativeComponents&);
void observed_cycle391_set_runtime_math_error_code_42027255_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&, CandidateNativeFpState&, CandidateNativeConditionState&, RuntimeMathErrorSlotContextFieldsSourceNativeComponents&);
void observed_cycle391_resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&, CandidateNativeFpState&, CandidateNativeConditionState&, const RuntimeMathErrorContextNativeComponents&);
void observed_cycle391_set_runtime_math_error_code_42027255_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&, CandidateNativeFpState&, CandidateNativeConditionState&, const RuntimeMathErrorContextNativeComponents&);
} // namespace fc

namespace cycle391_fixture {
// Implemented by the fixture. The adapters pass the reached state by reference.
void trace(std::uint32_t, fc::CandidateNativeAbiState&,
    fc::CandidateNativeFpState&, fc::CandidateNativeConditionState&);
} // namespace cycle391_fixture
