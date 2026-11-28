#pragma once
#include "fc/candidate_native_fp.hpp"
// Authored one-instruction x86 numerical fixture; never executes a recovered
// entry point or supplies a complete fmod result.
class NativeFmodX87Fixture final : public fc::CandidateNativeFpInstructionBackend {
public:
    bool last_host_restored = false;
    std::uint32_t instructions = 0;
    fc::CandidateNativeFpInstructionEffects prepare_instruction(
        const fc::CandidateNativeFpInstruction&,
        const fc::CandidateNativeFpReadView&) override;
};
