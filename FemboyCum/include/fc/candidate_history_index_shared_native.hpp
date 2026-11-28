#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"

namespace fc {
class CandidateEntryCollectionEffects;
class WrapperInstructionOperands;
class CandidateHistoryIndexSharedNativeEffects {
public:
    virtual ~CandidateHistoryIndexSharedNativeEffects() = default;
    virtual void engine_virtual30_from_target(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView&, std::uint32_t table, std::uint32_t target) = 0;
};
struct CandidateHistoryIndexSharedNativeComponents {
    CandidateEntryCollectionEffects& common;
    CandidateHistoryIndexSharedNativeEffects& effects;
    WrapperInstructionOperands& operands;
};
// Complete 79-row ordinary entry at 413341E0. The two physical formals remain
// caller-owned. Native flag bytes, signed comparison, current ESI/ESP, cookie
// call and plain RET determine the result. Wrapper operand 4133428C is required.
void adjust_candidate_history_index_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidateHistoryIndexSharedNativeComponents&);
}
