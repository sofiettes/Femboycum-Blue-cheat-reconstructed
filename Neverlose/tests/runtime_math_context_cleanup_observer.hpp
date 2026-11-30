#pragma once
#include "fc/runtime_math_context_cleanup_native.hpp"
namespace cleanup_fixture {
void trace(std::uint32_t,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,
    fc::CandidateNativeConditionState&,const fc::CandidateNativeCallBoundary&);
}
namespace fc {
void observed_context_cleanup(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    RuntimeMathContextCleanupNativeUnresolvedCallBindings&);
}
