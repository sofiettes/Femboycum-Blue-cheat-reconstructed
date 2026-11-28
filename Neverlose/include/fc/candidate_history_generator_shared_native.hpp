#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
#include <array>
namespace fc {
struct CandidateHistoryGrowthSharedNativeComponents;
struct NativeFmodSharedNativeComponents;
class CandidateHistoryGeneratorSharedNativeEffects {
public:
    virtual ~CandidateHistoryGeneratorSharedNativeEffects()=default;
    virtual void grow_history_4134e3e0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void fill_4200cf20(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void movement_4146b2e0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void fmod_42031040(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
};
struct CandidateHistoryGeneratorSharedNativeOrigins {
    // Distinct actual execution metadata for FSTP32 at 41343488 and 413438F6.
    // Source replaces evidence_instruction and the current memory token only.
    std::array<CandidateNativeFpInstructionOrigin,2> result_stores{};
};
struct CandidateHistoryGeneratorSharedNativeComponents {
    CandidateHistoryGeneratorSharedNativeEffects& effects;
    CandidateNativeFpInstructionBackend& numeric;
    CandidateHistoryGeneratorSharedNativeOrigins origins{};
};
struct CandidateHistoryGeneratorSourceNativeComponents {
    CandidateHistoryGeneratorSharedNativeComponents& common;
    CandidateHistoryGrowthSharedNativeComponents& growth;
};
// Complete 421-row 41343200 parent, with all nine CALLs, actual four saves,
// 0x6C locals, current formals/GP/FP/conditions and physical RET4. All four
// classifier CALLs enter shared source. Growth, fill, movement and fmod remain
// exact named native boundaries; no completed history or movement result is
// substituted. Native divide faults retain their actual prefixes.
void generate_candidate_context_history_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateHistoryGeneratorSharedNativeComponents&);
// Required growth route. The actual CALL enters recovered growth source with
// current CPU/FP/conditions; growth owns RET8 and the parent keeps its SUB ESP8.
void generate_candidate_context_history_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateHistoryGeneratorSourceNativeComponents&);
// Required growth and fmod sources enter at their actual native CALLs. Fmod
// owns plain RET; the generator retains its fixed outgoing argument area and
// both independently supplied FSTP32 origins after the child's current return.
void generate_candidate_context_history_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateHistoryGeneratorSourceNativeComponents&,
    NativeFmodSharedNativeComponents&);
}
