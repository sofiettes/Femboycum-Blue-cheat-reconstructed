#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
namespace fc {
class CandidateHistorySuppressionNativeEffects {
public:
    virtual ~CandidateHistorySuppressionNativeEffects() = default;
    virtual void virtual34_from_target(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView&,std::uint32_t captured_table,
        std::uint32_t captured_target) = 0;
};
// Complete ten-row41B8AD90 entry. The actual optional virtual CALL jointly
// updates native CPU/stack/FS0/FP/conditions. TEST and SETNE retain the full
// returned EAX high24; the null branch owns its XOR zero and flags. Plain RET.
void candidate_history_suppressed_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateHistorySuppressionNativeEffects&);
}
