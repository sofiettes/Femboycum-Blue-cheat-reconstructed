#pragma once
#include "fc/candidate_native_fp.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

struct NativeReportX87HostProfile {
    std::array<char,13> vendor{},hypervisor_vendor{};
    std::uint32_t signature{},family{},model{},stepping{},hypervisor_max_leaf{};
    std::uint32_t hardware_mxcsr_mask{};
    bool fpu{},fxsr{},sse2{},hypervisor{};
    // Constructor records CPUID/FXSAVE metadata only; it runs no numeric arm.
    std::uint32_t admission_instructions{};
};

// Private test-only one-instruction adapter. No original entry or whole math
// helper is called. Constructor/kernel execution requires a separate review
// gate; compiling this static library does not execute either.
// Consumed nonempty tag/raw pairs must have coherent normal0/zero1/special2
// classes; inconsistent consumed pairs reject before native execution because
// FRSTOR reclassifies from raw. PI/empty fault paths acquire no irrelevant raw
// payloads, and unrelated virtual classes (even inconsistent) are preserved.
class NativeReportX87Fixture final:public fc::CandidateNativeFpInstructionBackend {
public:
    static constexpr std::uint16_t required_control_bits=0x007F;
    static constexpr std::uint16_t supported_control_bits=0x1F7F;
    static constexpr std::array<std::uint8_t,3> admitted_precision_controls{0,2,3};
    NativeReportX87Fixture();
    const NativeReportX87HostProfile profile;
    // ID68..72 order: FUCOMP, FMULP, FISTP32, FDIVRP, FLDPI. These count
    // requested native instructions only, independently of zero admissions.
    std::array<std::size_t,5> executions{};
    std::uint32_t instructions{};
    bool last_host_restored=false;
    fc::CandidateNativeFpInstructionEffects prepare_instruction(
        const fc::CandidateNativeFpInstruction&,const fc::CandidateNativeFpReadView&)override;
};
