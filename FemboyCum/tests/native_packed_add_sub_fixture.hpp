#pragma once
#include "fc/candidate_native_fp.hpp"
#include <array>
#include <cstddef>

// Test-only, single legacy-SSE instruction adapters. No unmasked request is
// executed on the host; mapped unmasked envelopes are tested separately.
struct NativePackedAddSubHostProfile {
    std::array<char, 13> vendor{};
    std::uint32_t family{}, model{}, stepping{}, mxcsr_mask{};
};

class NativePackedAddSubFixture final : public fc::CandidateNativeFpInstructionBackend {
public:
    NativePackedAddSubFixture();
    NativePackedAddSubHostProfile profile;
    // ADDPS/SUBPS, then self/distinct/captured-memory.
    std::array<std::array<std::size_t, 3>, 2> executions{};
    bool last_host_restored = false;
    fc::CandidateNativeFpInstructionEffects prepare_instruction(
        const fc::CandidateNativeFpInstruction&, const fc::CandidateNativeFpReadView&) override;
};
