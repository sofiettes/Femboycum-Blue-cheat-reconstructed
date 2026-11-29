#pragma once
#include "fc/runtime_math_context_record_native.hpp"
#include "fc/runtime_math_exception_frame_native.hpp"
namespace fc {
void observed_record_frame_parent(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,const RuntimeMathContextRecordFrameSourceNativeComponents&);
void observed_record_frame_child(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&);
void record_frame_test_trace(bool,std::uint32_t,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,const CandidateNativeCallBoundary&);
}
