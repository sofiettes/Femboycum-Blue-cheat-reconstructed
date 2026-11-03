#pragma once
#include "fc/candidate_native_abi.hpp"

namespace fc {
class CandidateEntryCollectionEffects;
class CandidateContextHistoryNativeEffects;
class CandidateContextLookupNativeEffects;
struct CandidateContextGeneratorComponents;
class CandidateEntryStateEffects;
class CandidateNativeLeafEffects;
class CandidateEntryStateNativeData;
struct CandidateHistoryTimeNativeComponents;
class WrapperInstructionOperands;

// Existing exact native dependencies; no new primitive vtable.
struct CandidateEntryTestNativeComponents {
    CandidateContextHistoryNativeEffects& index;
    CandidateContextLookupNativeEffects& lookup;
    CandidateContextGeneratorComponents& generator;
    CandidateEntryStateEffects& state;
    CandidateNativeLeafEffects& leaf;
    CandidateEntryStateNativeData& data;
    CandidateHistoryTimeNativeComponents& time;
};

// Complete native413FFE80 successful October22 wrapper entry:614 raw selected
// rows project to652 decoded/symbolic nodes. ActualECX is entry; real stack
// contains value/option DWORDs. Owns full saves/alignment/100 allocation/FS0,
// all19 CALLs, dynamic GP/ESP joins, four POPs and RET8. EAX is source-owned;
// true MOVAL1 preserves upper24 metadata and false XOREAX defines all32.
// Caller owns its actual argument stores and issued CALL. No typed overlays,
// whole-controller/process callback, supplied post-frame or frame reset.
void candidate_entry_test_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateEntryCollectionEffects&, CandidateEntryTestNativeComponents&,
    WrapperInstructionOperands&);
} // namespace fc
