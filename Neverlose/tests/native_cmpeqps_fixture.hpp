#pragma once
#include "fc/candidate_native_fp.hpp"
#include <array>

// Test-only single legacy CMPEQPS instruction. Unmasked virtual requests are
// rejected before host scratch restore; mapped delivery has separate fixtures.
class NativeCmpEqPsFixture final:public fc::CandidateNativeFpInstructionBackend {
public:
    NativeCmpEqPsFixture();
    std::uint32_t mxcsr_mask{};
    std::array<std::size_t,2> executions{}; // self/distinct native register forms
    bool last_host_restored{};
    fc::CandidateNativeFpInstructionEffects prepare_instruction(
        const fc::CandidateNativeFpInstruction&,const fc::CandidateNativeFpReadView&) override;
};
