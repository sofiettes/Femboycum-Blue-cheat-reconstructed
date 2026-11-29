#pragma once
#include "fc/runtime_math_context_fields_native.hpp"
namespace fields_test {
void observe(std::uint32_t,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&);
}
namespace fc {
void observed_context_fields(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,RuntimeMathContextFieldsNativeUnresolvedCallBindings&);
}
