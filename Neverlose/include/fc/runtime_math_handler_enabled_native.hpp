#pragma once
#include "fc/candidate_native_abi.hpp"

namespace fc {
class CandidateNativeConditionState;
// Eight actual integer rows. No formals or typed Boolean result: SETNE writes
// only AL, preserving high24 metadata, and the entry owns physical plain RET.
// Cookie/encoded global reads are current checked DS acquisitions, including
// the distinct second cookie read. No FP, backend or reporter is consumed.
void query_runtime_math_handler_enabled_42041d25_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeConditionState&);
} // namespace fc
