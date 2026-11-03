#pragma once
#include "fc/candidate_native_abi.hpp"
namespace fc {
class CandidateEntryCollectionEffects;
class WrapperInstructionOperands;
struct CandidateEntryTestNativeComponents;
struct CandidateContextGeneratorComponents;
class CandidateEntryStateEffects;
class CandidateNativeLeafEffects;
class CandidateEntryStateNativeData;
class CandidateEntryStateConstructorNativeEffects;
struct CandidateHistoryTimeNativeComponents;
struct CandidateHistoryEntryNativeComponents {
    CandidateEntryTestNativeComponents& test;
    CandidateContextGeneratorComponents& generator;
    CandidateEntryStateEffects& state;
    CandidateNativeLeafEffects& leaf;
    CandidateEntryStateNativeData& data;
    CandidateEntryStateConstructorNativeEffects& constructor;
    CandidateHistoryTimeNativeComponents& time;
};
// Complete413F3AC0 selected native entry:557 historical raw rows become592
// effective nodes after44 NOP bytes and restored forced JMP413F3D2F. Owns actual
// ECX/args, all saves/alignment/110 frame/FS0,19 real CALLs, dynamic GP/ESP,
// four POPs and RET8. EAX is residual savedFS0 data, never a normalized bool.
// Own F0/F4 andB8/BC pairs remain full physical8-byte inputs; only their source
// low-byte stores occur. Real EntryTest/Time/constructor/State are mandatory.
// Strict SSE2 masked/gradual numeric data only; full FP metadata/traps, cold
// successors, actual runtime and native fault/unwind delivery remain open.
void prepare_candidate_history_entry_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateEntryCollectionEffects&,CandidateHistoryEntryNativeComponents&,
    WrapperInstructionOperands&);
} // namespace fc
