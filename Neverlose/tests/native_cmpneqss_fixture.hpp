#pragma once
#include "fc/candidate_native_fp.hpp"
#include <array>
// Test-only exact legacy CMPSS predicate04. Host execution is restricted to
// supported masked controls; unmasked delivery is tested as a separate protocol.
class NativeCmpNeqSsFixture final:public fc::CandidateNativeFpInstructionBackend {
public:
    NativeCmpNeqSsFixture();
    std::uint32_t mxcsr_mask{};
    std::array<std::size_t,3> executions{};
    bool last_host_restored{};
    fc::CandidateNativeFpInstructionEffects prepare_instruction(
        const fc::CandidateNativeFpInstruction&,const fc::CandidateNativeFpReadView&) override;
};
