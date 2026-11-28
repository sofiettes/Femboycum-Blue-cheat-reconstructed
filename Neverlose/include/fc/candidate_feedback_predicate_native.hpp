#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
namespace fc {
// Complete seven-row413353E0 predicate. ECX is the physical object token;
// its one stack formal is unused and consumed only by RET4. Source owns the
// actual low32 scalar loads, live128-bit mask, numeric instruction requests,
// memory UCOMISS and AL-only SETA. EAX high24 remain the current loaded pointer
// bits; returned conditions are the reached UCOMISS conditions. No host float
// comparison or completed predicate result is supplied.
void candidate_feedback_predicate_413353e0_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateNativeFpInstructionBackend&);
}
