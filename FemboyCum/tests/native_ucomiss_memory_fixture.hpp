#pragma once
#include "fc/candidate_native_fp.hpp"
#include <cstddef>

namespace fc::fixtures {
struct UcomissMemoryHostInfo {
    std::uint32_t cpuid1_eax, cpuid1_ecx, cpuid1_edx;
    std::uint32_t raw_mxcsr_mask, effective_mxcsr_mask;
};
// Test-only capability inspection and pure fallback function. No caller can
// replace the actual host mask used for an admitted hardware instruction.
std::uint32_t ucomiss_memory_effective_mask(std::uint32_t raw) noexcept;
const UcomissMemoryHostInfo& ucomiss_memory_host_info();
class UcomissMemoryFixtureFp final : public CandidateNativeFpInstructionBackend {
public:
    std::size_t executions=0;
    bool last_host_restored=false;
    CandidateNativeFpInstruction last_instruction{};
    CandidateNativeFpInstructionEffects prepare_instruction(
        const CandidateNativeFpInstruction&,const CandidateNativeFpReadView&) override;
};
}
