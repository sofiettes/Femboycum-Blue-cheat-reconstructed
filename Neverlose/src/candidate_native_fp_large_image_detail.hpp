#pragma once
#include "fc/candidate_native_fp_large_image.hpp"

namespace fc::large_fp_detail {
// These are the shared-state transaction's strict pre/post-backend validators.
// Validation does not mutate live FP/condition state. Restore validation never
// reads the old view; save validation consumes every genuinely serialized byte.
void validate_instruction(const CandidateNativeLargeFpInstruction&);
void validate_effects(const CandidateNativeLargeFpInstruction&,
    const CandidateNativeLargeFpEffects&, const CandidateNativeFpReadView&);
}
