#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"

namespace fc {
// Six integer instructions at 41343B20. Preserves the shared CMP flags and
// uses the current physical argument and table; the caller removes the argument.
void candidate_context_with_abi_ordinary(const CandidateNativeCallBoundary&,
    CandidateNativeAbiState&, CandidateNativeConditionState&);
}
