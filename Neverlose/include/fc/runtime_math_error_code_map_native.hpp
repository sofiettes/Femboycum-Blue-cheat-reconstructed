#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc {
// Own bounded-search and range-fallback body. The 45 original table entries
// are read from checked live storage; a matching result is a separate read.
// No SDK error names or stable table snapshot are assumed.
void map_runtime_math_error_code_42026ffd_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&);
} // namespace fc
