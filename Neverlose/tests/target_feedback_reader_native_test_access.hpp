#pragma once
#include "fc/target_feedback_reader_native.hpp"
#include <functional>
#include <vector>
namespace fc::feedback_reader_tests {
using Observer=std::function<void(std::uint32_t,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&)>;
void traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,
    CandidateNativeConditionState&,TargetFeedbackReaderNativeComponents&,TargetFeedbackReaderNativeOrigins,
    std::vector<std::uint32_t>&,Observer*);
}
