#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc {
// Own selected call-free frame helper. Source uses actual checked stack,
// registers, FS0 and the reached cookie DWORD; no guessed saved values or
// prologue geometry is supplied by this interface.
void apply_runtime_math_exception_frame_41e02a10_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&);
} // namespace fc
