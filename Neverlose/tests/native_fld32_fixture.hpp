#pragma once
#include "fc/candidate_native_fp.hpp"
#include <cstddef>

// Test-only one-instruction adapter. It establishes no original-runtime origin
// policy and never exports host environment pointers, selectors or opcode.
class NativeFld32Fixture final : public fc::CandidateNativeFpInstructionBackend {
public:
    std::size_t executions = 0;
    bool last_host_restored = false;
    fc::CandidateNativeFpInstructionEffects prepare_instruction(
        const fc::CandidateNativeFpInstruction&,
        const fc::CandidateNativeFpReadView&) override;
};
