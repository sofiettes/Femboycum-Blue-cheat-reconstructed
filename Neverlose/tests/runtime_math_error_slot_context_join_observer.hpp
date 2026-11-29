#pragma once
#include "fc/candidate_native_fp.hpp"
namespace fc {
struct RuntimeMathErrorSlotSourceNativeComponents;
class RuntimeMathContextGetterNativeUnresolvedCallBindings;
void observed_slot(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimeMathErrorSlotSourceNativeComponents&);
void observed_setter(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimeMathErrorSlotSourceNativeComponents&);
void observed_getter(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimeMathContextGetterNativeUnresolvedCallBindings&);
}
namespace join_test {void observe(bool,std::uint32_t,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&);}
