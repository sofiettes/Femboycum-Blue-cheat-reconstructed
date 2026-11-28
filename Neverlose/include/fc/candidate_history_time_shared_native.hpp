#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
#include "fc/candidate_entity_handle_native.hpp"
#include "fc/candidate_resource_native.hpp"

namespace fc {
class CandidateEntryCollectionEffects;
class CandidateEntryStateNativeData;
class WrapperInstructionOperands;
class CandidateHistoryTimeSharedNativeEffects {
public:
    virtual ~CandidateHistoryTimeSharedNativeEffects() = default;
    virtual void controller_414f2a50(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView&) = 0;
    virtual void register_atexit_41da7e9b(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView&) = 0;
};
struct CandidateHistoryTimeSharedNativeComponents {
    CandidateEntryCollectionEffects& common;
    CandidateEntryStateNativeData& data;
    CandidateResourceCrtNativeEffects& crt;
    CandidateEntityHandleNativeEffects& entity;
    CandidateHistoryTimeSharedNativeEffects& effects;
    WrapperInstructionOperands& operands;
};
// Full ordinary body at 414F2D80, including both cold initializers. Owns the
// current frame, FS0, physical controller argument and plain RET. Entity and
// property lookups enter recovered source. The controller remains an exact
// named child algorithm; pointer and offset guard alternatives stay explicit.
void candidate_history_time_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidateHistoryTimeSharedNativeComponents&);
}
