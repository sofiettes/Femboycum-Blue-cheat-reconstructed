#pragma once
#include "fc/runtime_math_context_record_native.hpp"
namespace record_test {void observe(std::uint32_t,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&);}
namespace fc {void observed_context_record(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimeMathContextRecordNativeUnresolvedCallBindings&);}
