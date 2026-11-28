#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc {
enum class RuntimeMathSourceEntry : std::uint32_t {
    Math = 0x42030090, Fallback = 0x42048A07, ControlWord = 0x42044935,
    Classifier = 0x420447EF, RoundLeaf = 0x42051533
};
class RuntimeMathSourceTrace {
public:
    virtual ~RuntimeMathSourceTrace() = default;
    // Diagnostic address only. No implicit GP/FP materialization or policy.
    virtual void instruction(std::uint32_t evidence_va) = 0;
};
void evaluate_runtime_math_source_traced(RuntimeMathSourceEntry entry,
    const CandidateNativeCallBoundary& entered_call,
    CandidateNativeAbiState& cpu, CandidateNativeFpState& fp,
    CandidateNativeConditionState& conditions,
    CandidateNativeFpInstructionBackend& instructions,
    CandidateNativeMathReporterEffects& reporters, RuntimeMathSourceTrace& trace);
} // namespace fc
