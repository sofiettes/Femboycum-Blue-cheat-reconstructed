#pragma once
#include "fc/candidate_native_fp.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

struct NativePowX87HostProfile {
    std::array<char,13> vendor{},hypervisor_vendor{};
    std::uint32_t signature{},family{},model{},stepping{},hypervisor_max_leaf{};
    // C1 compatibility and denormal-cause compatibility are qualified
    // separately; a compatible zero C1 never authorizes clearing captured DE.
    bool hypervisor{},intel_fucomip_admitted{},zero_c1_fucomip_admitted{};
    bool intel_denormal_fucomip_admitted{},observed_fucomip_admitted{};
    bool admission_host_restored{};
    std::uint32_t admission_instructions{};
};

// Test-only individual x87 instruction observations. The supported forms are
// FLD1, FCOM ST1, FCOMP ST1, FCOMPP, FUCOMPP, FUCOMIP ST1, FSUBR ST1,ST0,
// F2XM1, FYL2X, FRNDINT and FUCOM ST1. Other forms belong to separate fixtures.
// Native computation always uses masked supported controls. The normal FLD1
// and nonfaulting compare paths need no irrelevant virtual control input.
class NativePowX87Fixture final:public fc::CandidateNativeFpInstructionBackend {
public:
    NativePowX87Fixture();
    const NativePowX87HostProfile profile;
    std::array<std::size_t,11> executions{};
    std::uint32_t instructions{};
    bool last_host_restored=false;
    fc::CandidateNativeFpInstructionEffects prepare_instruction(
        const fc::CandidateNativeFpInstruction&,const fc::CandidateNativeFpReadView&)override;
};
