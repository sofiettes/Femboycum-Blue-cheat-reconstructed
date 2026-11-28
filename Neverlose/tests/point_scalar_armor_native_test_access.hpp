#pragma once
#include "fc/point_scalar_armor_native.hpp"
#include <functional>
#include <vector>
namespace fc {
void fixture_only_armor(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,CandidateEntryStateNativeData&,CandidateResourceCrtNativeEffects&,PointScalarArmorNativeEffects&,WrapperInstructionOperands&);
namespace armor_tests {
using Observer=std::function<void(std::uint32_t,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&)>;
void row(std::uint32_t,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&);
void traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,CandidateEntryStateNativeData&,CandidateResourceCrtNativeEffects&,PointScalarArmorNativeEffects&,WrapperInstructionOperands&,std::vector<std::uint32_t>&,Observer*);
}
}
