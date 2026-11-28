#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
namespace fc {
class CandidateEntryCollectionEffects;
class WrapperInstructionOperands;
class CandidateEntityHandleNativeEffects {
public:
    virtual ~CandidateEntityHandleNativeEffects() = default;
    virtual void virtual10_from_target(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp,
        std::uint32_t captured_table,std::uint32_t captured_target) = 0;
};
// Full76-row successful-wrapper entry at413130E0, including26 replaced NOPs.
// ECX points to the actual handle cell. Owns saves, current native frame,
// guard, lazy runtime operand, live argument replacement, cookie and RET.
// The actual virtual call jointly updates GP/stack/FS0, FP and conditions.
// Pure common.peb_object() is the only common binding consumed; no frame or
// typed entity result is supplied. Opaque guard failure stays unsupported.
void query_candidate_entity_handle_with_shared_fp_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateEntryCollectionEffects&,CandidateEntityHandleNativeEffects&,
    WrapperInstructionOperands&);
}
