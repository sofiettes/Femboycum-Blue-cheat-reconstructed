#pragma once
#include "fc/candidate_native_fp.hpp"
#include <array>
#include <cstddef>
// Test-only single-instruction host adapter. No virtual control or destination
// field is acquired: the architectural unary operation overwrites only low32.
class NativeRsqrtssFixture final:public fc::CandidateNativeFpInstructionBackend {
public:
    NativeRsqrtssFixture();
    std::array<std::size_t,3> executions{};
    bool last_host_restored{};
    std::uint32_t mxcsr_mask{}; // Actual host-supported controls, not virtual FP input.
    fc::CandidateNativeFpInstructionEffects prepare_instruction(
        const fc::CandidateNativeFpInstruction&,const fc::CandidateNativeFpReadView&)override;
};
