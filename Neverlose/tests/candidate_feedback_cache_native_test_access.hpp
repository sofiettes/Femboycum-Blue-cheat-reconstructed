#pragma once
#include "fc/candidate_feedback_cache_native.hpp"
#include <functional>
#include <vector>
namespace fc::feedback_cache_tests {
using Observer=std::function<void(std::uint32_t,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&)>;
void traced(bool,const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,CandidateFeedbackCacheNativeComponents&,
    std::vector<std::uint32_t>&,Observer*);
}
