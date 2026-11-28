#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
#include <array>
namespace fc {
struct NativeFmodSharedNativeComponents;
class CandidateAngleNormalizationNativeEffects {
public:
    virtual ~CandidateAngleNormalizationNativeEffects() = default;
    virtual void fmod_42031040(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
};
struct CandidateAngleNormalizationNativeOrigins {
    // Genuine FSTP32 execution metadata for415737A7/41573859. Source replaces
    // only evidence_instruction and the actual current memory_token.
    std::array<CandidateNativeFpInstructionOrigin,2> result_stores{};
};
struct CandidateAngleNormalizationNativeComponents {
    CandidateAngleNormalizationNativeEffects& algorithms;
    CandidateNativeFpInstructionBackend& numeric;
    CandidateAngleNormalizationNativeOrigins origins{};
};
// Complete98-instruction41573730 entry. ECX is the live angle object token;
// there are no stack formals. Source owns the physical frame, two actual fmod
// calls, four direct classifier37 calls, cookie4, all clamp instructions and
// plainRET. EAX returns the current ESI token; no typed angle result is supplied.
void normalize_candidate_angles_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateAngleNormalizationNativeComponents&);
// Required numerical source route. Both actual fmod CALLs enter the recovered
// body with shared state; algorithms.fmod_42031040 is never a fallback.
void normalize_candidate_angles_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateAngleNormalizationNativeComponents&,NativeFmodSharedNativeComponents&);
}
