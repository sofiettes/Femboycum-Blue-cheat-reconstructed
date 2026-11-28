#pragma once
#include "fc/candidate_native_abi.hpp"

namespace fc {
class CandidateNativeConditionState;
class CandidateNativeLeafEffects {
public:
    virtual ~CandidateNativeLeafEffects() = default;
    // One actual virtual34 invocation. Entry GP metadata is immutable and
    // lazy; its checked stack/object storage remains live during the call.
    virtual std::uint32_t integer_virtual34_from_target(
        const CandidateNativePrimitiveEntry& entry,
        std::uint32_t captured_table, std::uint32_t captured_target) = 0;
};

// Complete10/12-row leaves. Raw returned EAX/AL and physical RET remain in Abi.
void candidate_history_suppressed_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeLeafEffects&);
void candidate_population_fast_gate_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeLeafEffects&);
// Complete25-row frameless leaf. Actual arguments are entryESP+4/+8; RET8.
void candidate_entry_geometry_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&);
// Complete37-row leaf, including saved BP/SI, NaN PUSH2/POP and plain RET.
void candidate_context_float_classification_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&);
// Same complete37-row entry with every reached integer condition preserved in
// shared state, including INC's retained CF and each distinct NaN return path.
void candidate_context_float_classification_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeConditionState&);
} // namespace fc
