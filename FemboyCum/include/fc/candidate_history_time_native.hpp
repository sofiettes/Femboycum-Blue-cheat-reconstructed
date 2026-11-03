#pragma once
#include "fc/candidate_native_abi.hpp"
namespace fc {
class CandidateEntryCollectionEffects;
class WrapperInstructionOperands;
struct CandidateContextGeneratorComponents;
class CandidateEntryStateNativeData;
class CandidateHistoryTimeNativeEffects {
public:
    virtual ~CandidateHistoryTimeNativeEffects() = default;
    // Actual virtual30 ST0->FSTP32 auxiliary bits, never native EAX.
    virtual std::uint32_t float_virtual30_binary32_from_target(
        const CandidateNativePrimitiveEntry&,std::uint32_t captured_table,
        std::uint32_t captured_target) = 0;
};
struct CandidateHistoryTimeNativeComponents {
    CandidateContextGeneratorComponents& generator;
    CandidateEntryStateNativeData& data;
    CandidateHistoryTimeNativeEffects& effects;
};
// Complete selected317-row Time/controller/predicate/tick entries. Real query,
// resource and cookie source make486 selected rows. Actual return is Abi.EAX.
// Arguments, frames, GP/ESP/FS0, CALLs, POPs and plain RET are source owned.
// Warm TLS and pointer0-or->3FFFF are required; cold/opaque successors fail at
// their reached branch. Numeric domain: strict SSE2, masked exceptions, gradual
// underflow. Full FP status/traps, native unwind and live runtime remain open.
void candidate_history_time_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateEntryCollectionEffects&,CandidateHistoryTimeNativeComponents&,
    WrapperInstructionOperands&);
} // namespace fc
