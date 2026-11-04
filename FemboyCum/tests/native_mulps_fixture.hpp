#pragma once
#include "fc/candidate_native_fp.hpp"
#include <array>
#include <cstddef>

// Test-only host binding. Exact NaN expectations use the separately declared
// Intel093 legacy-SSE profile and must be checked on this actual host.
struct NativeMulpsHostProfile {
    std::array<char, 13> vendor{};
    std::uint32_t family{}, model{}, stepping{}, leaf1_eax{}, leaf1_ecx{}, leaf1_edx{}, leaf7_ebx{};
    std::uint32_t mxcsr_mask_raw{}, mxcsr_mask{};
};

std::uint32_t native_mulps_effective_mask(std::uint32_t raw_mask);

class NativeMulpsFixture final : public fc::CandidateNativeFpInstructionBackend {
public:
    NativeMulpsFixture();
    NativeMulpsHostProfile profile;
    std::array<std::size_t, 3> executions{}; // self, distinct, captured-memory
    bool last_host_restored = false;
    fc::CandidateNativeFpInstructionEffects prepare_instruction(
        const fc::CandidateNativeFpInstruction&, const fc::CandidateNativeFpReadView&) override;
};
