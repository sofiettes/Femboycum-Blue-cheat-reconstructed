#pragma once
#include "fc/candidate_native_fp.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

struct NativeDoubleSseHostProfile {
    std::array<char,13> vendor{};
    std::uint32_t family{},model{},stepping{},cpuid1_eax{},cpuid1_ecx{},cpuid1_edx{},mxcsr_mask{};
};

// Test-only exact legacy-SSE2 instruction probes. Arithmetic and rounded
// conversion require supported, fully masked virtual MXCSR controls. Exact
// CVTDQ2PD uses a fixed masked scratch1F80; it does not acquire a virtual
// control word or old destination and publishes no control/status delta.
class NativeDoubleSseFixture final:public fc::CandidateNativeFpInstructionBackend {
public:
    NativeDoubleSseFixture();
    const NativeDoubleSseHostProfile profile;
    // ADDSD, MULSD, SUBSD, DIVSD, ADDPD, MULPD, CVTDQ2PD, CVTSD2SI32;
    // then self/register, distinct, captured memory. GP has no distinct arm.
    std::array<std::array<std::size_t,3>,8> executions{};
    bool last_host_restored=false;
    fc::CandidateNativeFpInstructionEffects prepare_instruction(
        const fc::CandidateNativeFpInstruction&,const fc::CandidateNativeFpReadView&)override;
};
