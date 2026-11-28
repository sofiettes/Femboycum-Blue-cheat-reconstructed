#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
#include <array>

namespace fc {
class CandidateAngleVectorsNativeEffects {
public:
    virtual ~CandidateAngleVectorsNativeEffects() = default;
    virtual void sin_420338d0(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
    virtual void cos_42030390(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
};
struct CandidateAngleVectorsNativeOrigins {
    // Actual execution metadata for six FSTP32 sites, in source order:
    //415740B4,D3;41574103,22,52,71. Only evidence_instruction and the
    // current memory_token are overwritten by the source at those sites.
    std::array<CandidateNativeFpInstructionOrigin,6> result_stores{};
};
struct CandidateAngleVectorsNativeComponents {
    CandidateAngleVectorsNativeEffects& algorithms;
    CandidateNativeFpInstructionBackend& numeric;
    CandidateAngleVectorsNativeOrigins origins{};
};
// Complete105-instruction41574070 body. Four physical stack formals are
// angle/output0/output1/output2 pointers. Source owns saves,0x78-byte locals,
// actual CALLs, six FSTP32 transactions, all vector/scalar operations and
// plainRET. Named algorithms supply actual ST0 and returned GP/FP/stack state,
// without a typed trigonometric result. Existing legacy angle APIs are separate.
void candidate_entry_angle_vectors_with_native_entry_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidateAngleVectorsNativeComponents&);
}
