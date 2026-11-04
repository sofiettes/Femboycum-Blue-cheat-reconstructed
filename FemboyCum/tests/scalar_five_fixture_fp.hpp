#pragma once
#include "fc/candidate_native_fp.hpp"
namespace fc::fixtures {
// Masked authored numerical adapter; never linked into production archives.
class ScalarFiveFixtureFp final : public CandidateNativeFpInstructionBackend {
public:
    CandidateNativeFpInstructionEffects prepare_instruction(
        const CandidateNativeFpInstruction&, const CandidateNativeFpReadView&) override;
};
}
