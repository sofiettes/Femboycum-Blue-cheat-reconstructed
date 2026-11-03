#pragma once
#include "fc/candidate_native_abi.hpp"
namespace fc {
class CandidateEntryCollectionEffects;
class WrapperInstructionOperands;
struct CandidateContextGeneratorComponents;
// Complete existing closed source entries. actual_parent_origin identifies the
// actual caller ESP before CALL for the existing late pure frame checks.
void query_candidate_entity_handle_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,std::uint32_t actual_parent_origin,
    CandidateNativeAbiState&,CandidateEntryCollectionEffects&,
    CandidateContextGeneratorComponents&,WrapperInstructionOperands&);
void query_candidate_actor_resource_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,std::uint32_t actual_parent_origin,
    CandidateNativeAbiState&,CandidateEntryCollectionEffects&,
    CandidateContextGeneratorComponents&,WrapperInstructionOperands&);
} // namespace fc
