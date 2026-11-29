#pragma once
#include "fc/runtime_math_context_link_native.hpp"
namespace link_test {void observe(std::uint32_t,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&);}
namespace fc {void observed_context_link(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimeMathContextLinkNativeUnresolvedCallBindings&);}
