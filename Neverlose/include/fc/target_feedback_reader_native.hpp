#pragma once
#include "fc/candidate_feedback_gate_native.hpp"
#include "fc/target_feedback_compact_native.hpp"
#include "fc/candidate_feedback_query_native.hpp"
#include "fc/candidate_entity_handle_native.hpp"
#include "fc/target_feedback_reader_native_origins.hpp"
#include <array>
#include "fc/target_feedback_selection_native.hpp"
#include "fc/target_feedback_update_native.hpp"

namespace fc {
class CandidateEntryCollectionEffects;
class WrapperInstructionOperands;
struct NativeFmodSharedNativeComponents;

// Exact native algorithms not yet adopted as shared-FP source entries. Each
// receives its real physical arguments and immutable incoming register view;
// returned CPU/FP/stack metadata belongs to that actual issued CALL phase.
class TargetFeedbackReaderNativeEffects {
public:
    virtual ~TargetFeedbackReaderNativeEffects() = default;
    virtual void selection_41348a60(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void predicate_413353e0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void update_413fd8f0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void grow_insert_412f0f50(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void append_41335240(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void destroy_412a25c0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void runtime_fmod_42031040(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void runtime_atan2_4202f7d0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
};
struct TargetFeedbackReaderNativeComponents {
    CandidateEntryCollectionEffects& common;
    CandidateEntryStateNativeData& data;
    CandidateResourceCrtNativeEffects& crt;
    PointScalarArmorNativeEffects& property_effects;
    CandidateFeedbackQueryNativeEffects& query_effects;
    CandidateEntityHandleNativeEffects& entity_effects;
    TargetFeedbackCompactNativeEffects& compact_effects;
    TargetFeedbackReaderNativeEffects& effects;
    WrapperInstructionOperands& operands;
    CandidateNativeFpInstructionBackend& backend;
};

// Selected successful-wrapper1230-instruction graph, including cold property
// initialization and terminal allocation CALL. Owns physical aligned frame,
// current saves/FS0, actual arguments, integer/vector/FP policy and RET16.
// Five excluded opaque alternatives reject at their actual reached branches.
// Engine receiver requires the real runtime operand413FEA3C; no raw-address
// fallback or virtual result record is supplied. Runtime/engine/vector helper
// algorithms above remain explicit dependencies, separate from reader policy.
void read_target_feedback_reader_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    TargetFeedbackReaderNativeComponents&,TargetFeedbackReaderNativeOrigins origins = {});

struct TargetFeedbackReaderBaselineNativeComponents {
    TargetFeedbackReaderNativeComponents& common;
    TargetFeedbackCompactNativeComponents& compact;
};
struct TargetFeedbackReaderPolicyNativeComponents {
    TargetFeedbackReaderBaselineNativeComponents& source;
    TargetFeedbackSelectionNativeComponents& selection;
    TargetFeedbackUpdateSourceNativeComponents& update;
    TargetFeedbackSelectionNativeOrigins selection_origins{};
    TargetFeedbackUpdateNativeOrigins update_origins{};
};
struct TargetFeedbackReaderConnectedNativeComponents {
    TargetFeedbackReaderBaselineNativeComponents& source;
    TargetFeedbackSelectionNativeComponents& selection;
    TargetFeedbackUpdateConnectedNativeComponents& update;
    TargetFeedbackSelectionNativeOrigins selection_origins{};
    TargetFeedbackUpdateNativeOrigins update_origins{};
};
// Required nested update route retains History's index/lookup/matrix graph and
// Scalar's two recovered trace children through the actual reader CALL.
void read_target_feedback_reader_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    TargetFeedbackReaderConnectedNativeComponents&,TargetFeedbackReaderNativeOrigins origins = {});
// Required numerical source route: all nine direct fmod CALLs and reached
// collection, compact, selection and update children share the same recovered
// math component. Existing explicit-boundary overloads remain separate.
void read_target_feedback_reader_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    TargetFeedbackReaderConnectedNativeComponents&,NativeFmodSharedNativeComponents&,
    TargetFeedbackReaderNativeOrigins origins = {});
// Required policy route: actual selection and update CALLs enter recovered
// source with the same CPU/FP/conditions, alongside every baseline child.
void read_target_feedback_reader_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    TargetFeedbackReaderPolicyNativeComponents&,TargetFeedbackReaderNativeOrigins origins = {});
// Required source route: both compact and collection CALLs enter their actual
// recovered bodies directly, as do growth, append/destruction and the
// seven-row time predicate.
// Allocation effects come from compact.allocation;
// common.compact_effects remains solely the older explicit-boundary contract.
void read_target_feedback_reader_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    TargetFeedbackReaderBaselineNativeComponents&,TargetFeedbackReaderNativeOrigins origins = {});
}
