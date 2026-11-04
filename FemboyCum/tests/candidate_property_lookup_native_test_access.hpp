#pragma once
#include "fc/candidate_property_lookup_native.hpp"
namespace fc {
void fixture_only_property_outer(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeConditionState&);
void fixture_only_property_child(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeConditionState&);
namespace property_tests { void row(std::uint32_t); }
}
