#pragma once
#include "fc/candidate_native_fp.hpp"
namespace fc {
// Original MOV EAX,[42528B50]; NOP; RET. Checked live DWORD data only;
// construction performs no global read, native-data seed or policy fallback.
void query_runtime_math_allocation_mode_4204c914_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,
    CandidateNativeConditionState&);
} // namespace fc
