#pragma once
#include "fc/point_scalar_armor_native.hpp"

namespace fc {
// Full selected402 cold+warm source at41370D00. Four formal words are actual
// physical [entryESP+4,+8,+C,+10], not typed C++ actor/float/ratio/kind values.
// Return is shared x87 state, not host float/double or a caller FSTP32.
// Existing named armor/CRT effects apply only at their exact actual CALLs.
// Source children enter their real bodies and own their own physical RETs.
// final_fld32_origin contains genuine execution metadata for the final reached
// FLD32. Source overwrites evidence_instruction and memory_token there only.
// Missing updated environment fields stay explicitly unbound; backend binding
// owns genuine processor environment policy. Evidence VA is not a runtime PC.
void adjust_point_scalar_41370d00_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidateEntryStateNativeData&, CandidateResourceCrtNativeEffects&,
    PointScalarArmorNativeEffects&, WrapperInstructionOperands&,
    CandidateNativeFpInstructionBackend&,
    CandidateNativeFpInstructionOrigin final_fld32_origin = {});
}
