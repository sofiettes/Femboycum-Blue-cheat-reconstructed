#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc::fixtures {
// Authored masked UCOMISS probe only. Never link into a production archive.
class UcomissFixtureFp final : public CandidateNativeFpInstructionBackend {
public:
    CandidateNativeFpInstructionEffects prepare_instruction(
        const CandidateNativeFpInstruction&, const CandidateNativeFpReadView&) override;
};
}
