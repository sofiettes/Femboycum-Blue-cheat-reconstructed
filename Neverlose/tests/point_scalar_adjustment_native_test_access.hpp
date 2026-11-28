#pragma once
#include "fc/point_scalar_adjustment_native.hpp"
#include <functional>
#include <vector>
namespace fc {
void fixture_only_adjustment(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,CandidateEntryStateNativeData&,CandidateResourceCrtNativeEffects&,PointScalarArmorNativeEffects&,WrapperInstructionOperands&,CandidateNativeFpInstructionBackend&,CandidateNativeFpInstructionOrigin);
namespace adjustment_tests {
using Observer=std::function<void(std::uint32_t,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&)>;
void row(std::uint32_t,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&);
void traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,CandidateEntryStateNativeData&,CandidateResourceCrtNativeEffects&,PointScalarArmorNativeEffects&,WrapperInstructionOperands&,CandidateNativeFpInstructionBackend&,CandidateNativeFpInstructionOrigin,std::vector<std::uint32_t>&,Observer*);
}
}
