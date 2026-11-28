#pragma once
#include "fc/candidate_native_fp.hpp"
#include <vector>

namespace fc {
// PRIVATE authored fixture binding, not a complete/native-runtime adapter.
// Executes one requested opcode in saved/restored local x86 FP state. Numeric
// x87 operations require all six exception masks; pending delivery is explicit.
// No original core bytes, whole math body or reporter executes here.
class RuntimeMathFixtureFp final : public CandidateNativeFpInstructionBackend {
public:
    std::vector<std::uint32_t> instructions;
    CandidateNativeFpInstructionEffects prepare_instruction(
        const CandidateNativeFpInstruction&, const CandidateNativeFpReadView&) override;
};
} // namespace fc
