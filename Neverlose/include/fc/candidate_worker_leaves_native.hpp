#pragma once
#include "fc/candidate_native_abi.hpp"

namespace fc {
// Complete 26-row 414F2240 condition entry. Actual outputs are EAX/ECX/EDX
// in the shared ABI, including partial AL and untouched incoming high bits.
// Source owns every checked load and its reached plain RET. No typed result,
// arguments, frame, primitive method or condition-register API is introduced.
// The selected Worker caller immediately TESTs AL; SIMD/x87 are untouched.
void candidate_worker_condition_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&);

// Complete two-row 41B70930 entry: MOV EAX,[actual ECX+0x9960]; plain RET.
// No null/domain fallback. The selected Worker caller TESTs full EAX.
void candidate_actor_member_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&);
} // namespace fc
