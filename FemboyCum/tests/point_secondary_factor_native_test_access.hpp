#pragma once
#include "fc/point_secondary_factor_native.hpp"
#include <functional>
#include <vector>
namespace fc::secondary_tests {
using Observer=std::function<void(std::uint32_t,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&)>;
void traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,CandidateEntryStateNativeData&,
    CandidateResourceCrtNativeEffects&,PointScalarArmorNativeEffects&,WrapperInstructionOperands&,
    CandidateNativeFpInstructionBackend&,PointSecondaryFactorNativeOrigins,
    std::vector<std::uint32_t>&,Observer*);
}
