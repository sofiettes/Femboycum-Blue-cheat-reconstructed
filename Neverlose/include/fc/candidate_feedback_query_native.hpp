#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"

namespace fc {
class CandidateEntryCollectionEffects;
class WrapperInstructionOperands;

// Two actual virtual algorithms only. The source captures each table/target
// before its CALL word; virtual20's target is read after both argument PUSHes.
// Receiver/arguments are the immutable actual entry state and physical cells.
// Output bytes are real checked shared-storage writes, with no fixed extent,
// typed record, initialization, copyback or query-byte return supplied here.
class CandidateFeedbackQueryNativeEffects {
public:
    virtual ~CandidateFeedbackQueryNativeEffects() = default;
    virtual void virtual28_from_target(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp,
        std::uint32_t captured_table,std::uint32_t captured_target) = 0;
    virtual void virtual20_from_target(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp,
        std::uint32_t captured_table,std::uint32_t captured_target) = 0;
};

// Complete selected74-node41B72A10 administration on the successful installed
// wrapper domain. Actual ECX/[entryESP+4], saves, local/cookie words, current
// returned GP/ESP/FS0, POPs and RET4 stay in the shared invocation. Guard failure
// is explicit at the real branch. Only common.peb_object() is acquired, purely
// and lazily at its surviving hook; no frame/helper-result provider is used.
void query_candidate_feedback_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateEntryCollectionEffects&,CandidateFeedbackQueryNativeEffects&,
    WrapperInstructionOperands&);
}
