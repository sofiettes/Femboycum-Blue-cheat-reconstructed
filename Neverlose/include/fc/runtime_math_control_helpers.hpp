#pragma once
#include "fc/candidate_native_fp_environment.hpp"
#include <optional>

namespace fc {
// Warranted ordinary ABI precondition, not modeled DF/segment-register data.
// ES:EDI aliases the checked flat CPU-stack tokens and DF is clear.
enum class RuntimeMathControlNativeAbiProfile {
    Unsupported = 0,
    FlatWin32DfClear
};
struct RuntimeMathControlNativeComponents {
    CandidateNativeEnvFpInstructionBackend& environment;
    CandidateNativeFpInstructionBackend& stmxcsr;
    // Owned genuine single-site observation, consumed only at reached443D6.
    // Supplied values are not evidence of an actual processor's behavior.
    std::optional<CandidateNativeEnvFpSaveObservation> fnstenv_420443d6 = {};
    RuntimeMathControlNativeAbiProfile abi_profile =
        RuntimeMathControlNativeAbiProfile::Unsupported;
    CandidateNativeEnvFpProfile environment_profile =
        CandidateNativeEnvFpProfile::Unsupported;
};

// Each integer-only leaf consumes its physical entryESP+4 DWORD, preserves
// actual saved cells and owns plain RET. No FP/components input is required.
void translate_runtime_x87_control_420444f9_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeConditionState&);
void translate_runtime_sse_control_420445a6_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeConditionState&);
void match_runtime_rounding_fields_420444d7_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeConditionState&);

// No physical formals. ABI admission is reached at REP; ENV admission and the
// optional save binding are reached only at the individual environment sites.
// Source publishes each checked FP-store prefix before joint FP commit, then
// captures actual current28 bytes for FLDENV. The live signed42523914 global
// alone gates STMXCSR; no host feature or old-CW formal replaces current state.
void query_runtime_math_control_420443c2_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    RuntimeMathControlNativeComponents&);
void query_runtime_rounding_mode_42043495_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    RuntimeMathControlNativeComponents&);
} // namespace fc
