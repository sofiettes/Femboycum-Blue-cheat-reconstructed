#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_leaf.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/point_scale_native.hpp"

namespace fc {
class CandidateEntryCollectionEffects;
class CandidateContextHistoryNativeEffects;
class CandidateContextLookupNativeEffects;
struct CandidateContextGeneratorComponents;
class CandidatePrimitiveBankNativeEffects;
class WrapperInstructionOperands;

class UnsupportedCandidateWorkerFinalPath final:public std::runtime_error {
public:
    explicit UnsupportedCandidateWorkerFinalPath(const char* reason):std::runtime_error(reason){}
};

// Actual named primitives; their stored arguments are read lazily through the
// immutable incoming GP metadata and the shared checked live storage view.
// The inherited virtual34 is the single real opaque call inside both leaves.
class CandidateWorkerFinalNativeEffects:public CandidateNativeLeafEffects {
public:
    virtual void format_41bc0660(const CandidateNativePrimitiveEntry&)=0;
    virtual void copy_4200c9a0(const CandidateNativePrimitiveEntry&)=0;
    // Auxiliary historical ST0->FSTP32 bits, never native EAX.
    virtual std::uint32_t fmod_42031040_binary32(const CandidateNativePrimitiveEntry&)=0;
};

// Pure actual array DWORD at every reached FS:[2C] occurrence. Both closed
// children share this invocation-bound data source with the parent's loads.
class CandidateWorkerFinalNativeData:public PointScaleNativeData,
    public CandidateEntryStateNativeData {
public:
    virtual std::uint32_t tls_array_word_for_fs2c_load(std::uint32_t instruction) override=0;
};

struct CandidateWorkerFinalNativeComponents {
    CandidateContextHistoryNativeEffects& index;
    CandidateContextLookupNativeEffects& lookup;
    CandidateContextGeneratorComponents& generator;
    CandidatePrimitiveBankNativeEffects& banks;
    CandidateWorkerFinalNativeEffects& calls;
    CandidateWorkerFinalNativeData& data;
    CandidateEntryStateEffects& state;
};

// Full selected494-row source41478530. ECX and timing are actual source data;
// this entry owns the probe call, aligned frame, complete closed helper graph,
// virtualFS0, current-GP-dependent loops, POPs and RET4. All opaque normal GP/
// ESP/stack/FS0 output is acquired from its exact phase, with no convention
// fallback. Numeric data scope is masked nearest/even, gradual SSE arithmetic
// and the explicit ST0/FSTP32 projections. Full FP status/traps, cold selected
// successors, faults/unwind and live core integration remain unfinished.
void prepare_candidate_worker_final_with_abi_ordinary(
    const CandidateNativeCallBoundary& entered_call,CandidateNativeAbiState&,
    CandidateEntryCollectionEffects&,CandidateWorkerFinalNativeComponents&,
    WrapperInstructionOperands&);
} // namespace fc
