#pragma once
#include "fc/runtime_math_context_cleanup_d016_native.hpp"
namespace d016_fixture {
void trace(std::uint32_t,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,
    fc::CandidateNativeConditionState&,const fc::CandidateNativeCallBoundary&);
}
namespace fc {
void observed_context_cleanup_d016(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    RuntimeMathContextCleanupD016NativeUnresolvedCallBindings&);
}
