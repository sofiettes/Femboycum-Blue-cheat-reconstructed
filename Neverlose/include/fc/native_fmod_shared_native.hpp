#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"

namespace fc {
class NativeFmodSharedNativeOrigins {
public:
    virtual ~NativeFmodSharedNativeOrigins() = default;
    // Pure execution metadata for a computational x87 site. Source replaces
    // evidence_instruction and the actual current memory token only. Missing
    // mappings remain unbound environment outputs; evidence is never a PC.
    virtual CandidateNativeFpInstructionOrigin origin_for_x87_instruction(
        std::uint32_t evidence_instruction) const = 0;
};

class NativeFmodSharedNativeEffects {
public:
    virtual ~NativeFmodSharedNativeEffects() = default;
    virtual void guard_check_from_target(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp,
        std::uint32_t captured_checker_target,
        std::uint32_t captured_checked_target) = 0;
    virtual void report_42051423(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
};

struct NativeFmodSharedNativeComponents {
    NativeFmodSharedNativeEffects& effects;
    CandidateNativeFpInstructionBackend& numeric;
    const NativeFmodSharedNativeOrigins& origins;
};

// Complete 251-row fmod42031040 source, including both input loads, all sixteen
// descriptor slots, repeated FPREM, raw80 alternatives and error postprocessing.
// Two physical binary64 formals and genuine ST0/plain RET remain source-owned.
// The actual checker target is captured before CALL; the handler is reloaded
// from current EBX after the returned phase. Unknown computed continuations
// stop after their reached prefix. No complete host fmod result is supplied.
// Conditions cover the shared six arithmetic bits. CLD owns the following
// forward string copies; an independent full-EFLAGS DF output is not exposed.
void evaluate_native_fmod_42031040_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    NativeFmodSharedNativeComponents&);
}
