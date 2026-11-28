#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
#include <array>
namespace fc {
struct NativeFmodSharedNativeComponents;
class CandidateAngleDifferenceNativeEffects {
public:
    virtual ~CandidateAngleDifferenceNativeEffects()=default;
    virtual void fmod_42031040(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp)=0;
};
struct CandidateAngleDifferenceNativeOrigins {
    // Genuine execution metadata, source order: FSTP32 at41573CAF/D5D/E0C,
    // FLD32 at41573E5F, FSTP80 at41573E63, FLD80 at41573E72.
    std::array<CandidateNativeFpInstructionOrigin,6> memory_instructions{};
};
struct CandidateAngleDifferenceNativeComponents {
    CandidateAngleDifferenceNativeEffects& algorithms;
    CandidateNativeFpInstructionBackend& numeric;
    CandidateAngleDifferenceNativeOrigins origins{};
};
// Complete127-instruction41573C40. Two physical binary32 stack formals remain
// live. Source enters classifier37 and cookie4 directly, calls actual fmod three
// times, and returns shared ST0 through the physical80-bit cookie spill/reload.
// Saves, native partial AX comparisons, bit selection and plainRET are owned
// here. No caller narrowing or typed angle-result return is synthesized.
void history_angular_delta_with_abi_ordinary(const CandidateNativeCallBoundary&,
    CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateAngleDifferenceNativeComponents&);
// Required numerical source route. All three issued fmod CALLs enter the
// recovered body directly; the earlier explicit-boundary API remains separate.
void history_angular_delta_with_abi_ordinary(const CandidateNativeCallBoundary&,
    CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateAngleDifferenceNativeComponents&,NativeFmodSharedNativeComponents&);
}
