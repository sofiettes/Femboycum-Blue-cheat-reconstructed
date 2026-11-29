#pragma once
#include "fc/runtime_math_record_value_native.hpp"
#include "fc/runtime_math_record_slot_native.hpp"
namespace value_slot_test {void trace(bool,std::uint32_t,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,const fc::CandidateNativeCallBoundary&);}
namespace fc {
void observed_value_slot_parent(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,const RuntimeMathRecordValueSlotSourceNativeComponents&);
void observed_value_slot_child(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimeMathRecordSlotNativeUnresolvedCallBindings&);
}
