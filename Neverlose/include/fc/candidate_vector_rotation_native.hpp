#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
#include <array>
namespace fc {
class CandidateVectorRotationNativeEffects {
public:
    virtual ~CandidateVectorRotationNativeEffects()=default;
    virtual void sin_420338d0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void cos_42030390(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
};
struct CandidateVectorRotationNativeOrigins {
    // Actual FSTP32 sites41574FE3/4FF7/501B/503A/506B/508A.
    std::array<CandidateNativeFpInstructionOrigin,6> result_stores{};
};
struct CandidateVectorRotationNativeComponents {
    CandidateVectorRotationNativeEffects& algorithms;
    CandidateNativeFpInstructionBackend& numeric;
    CandidateVectorRotationNativeOrigins origins{};
};
// Full106-instruction41574FB0. Three physical out/vector/angles formals,
// actual six sin/cos calls, complete shared vector/scalar state, EAX pointer
// return and physical saved-register/plainRET behavior are source-owned.
void rotate_candidate_vector_41574fb0_with_abi_ordinary(const CandidateNativeCallBoundary&,
    CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateVectorRotationNativeComponents&);
}
