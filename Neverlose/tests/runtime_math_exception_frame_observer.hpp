#pragma once
#include "fc/runtime_math_exception_frame_native.hpp"
namespace frame_test {
void observe(std::uint32_t,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&);
}
namespace fc {
void observed_exception_frame(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&);
}
