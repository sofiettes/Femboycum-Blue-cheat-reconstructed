#pragma once
#include "fc/candidate_native_fp_environment.hpp"
namespace fc::environment_fp_detail {
void validate_instruction(const CandidateNativeEnvFpInstruction&);
void validate_current(const CandidateNativeFpReadView&);
void validate_effects(const CandidateNativeEnvFpInstruction&,
    const CandidateNativeEnvFpEffects&,const CandidateNativeFpReadView&);
}
