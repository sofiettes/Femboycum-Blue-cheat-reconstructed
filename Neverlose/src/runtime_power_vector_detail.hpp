#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc::detail {
// Executes one of the 207 recovered raw XMM instructions in the selected pow
// graph and returns its exact fallthrough PC. This is a source fragment, not
// an ABI entry, a native call or a numerical backend. It preserves integer
// conditions, x87 state and MXCSR. Unknown PCs reject before any state access.
// Memory operands use their actual SS/DS addressing and checked backing;
// unavailable incoming XMM bytes are never replaced with invented zeroes.
std::uint32_t step_runtime_power_vector_source(
    std::uint32_t pc, CandidateNativeAbiState&, CandidateNativeFpState&);
} // namespace fc::detail
