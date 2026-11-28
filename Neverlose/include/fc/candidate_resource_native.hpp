#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
namespace fc {
class CandidateEntryStateNativeData;
class WrapperInstructionOperands;

// Two actual named CRT algorithms, never a resource-getter result callback.
// Bind each object to the same invocation's actual ABI input capture and checked
// storage. Formal guard pointer is physically at entryESP+4 after source CALL.
// Incoming GP and FP views are immutable entry metadata and remain lazy. A
// binding may read only the actual data its named algorithm consumes. Normal
// returned GP/stack/FS0 and FP come from the exact call's actual input phase.
class CandidateResourceCrtNativeEffects {
public:
    virtual ~CandidateResourceCrtNativeEffects() = default;
    virtual void thread_header_41da7c6a(
        const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
    virtual void thread_footer_41da7ce4(
        const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
};

// Full selected effective53-node resource41B6C670, including cold initialization,
// real two dereferences, source PUSH/POP/currentESP/flags and plain RET. EAX is
// the source result in shared state; no typed C++ result or synthetic frame.
// Uses existing pure per-occurrence FS:[2C] data and wrapper operand interfaces.
// Source owns exactly53 rows; the two named CRT bodies are external algorithms.
void acquire_resource_41b6c670_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,
    CandidateNativeAbiState&, CandidateNativeFpState&,
    CandidateNativeConditionState&, CandidateEntryStateNativeData&,
    CandidateResourceCrtNativeEffects&, WrapperInstructionOperands&);
}
