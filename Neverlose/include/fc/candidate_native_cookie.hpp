#pragma once
#include "fc/candidate_native_abi.hpp"
namespace fc {
class CandidateNativeConditionState;
// Narrow export of the existing closed4-row41DA7C5C source comparator.
// Validate issued identity/physical entryESP, read currentECX and live global
//42262700 after source CALL, retain the explicit nonreturning failure-JMP
// boundary, and close plainRET. No Boolean or other GP result is synthesized.
void check_candidate_cookie_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&);
// Same actual four rows with shared CMP conditions, including failure prefixes.
// Successful CMP/JNE/RET leaves all six modeled flags defined at literal44h.
void check_candidate_cookie_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeConditionState&);
} // namespace fc
