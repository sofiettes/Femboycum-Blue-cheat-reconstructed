#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"

namespace fc {
// Actual allocator, byte-copy, release and terminal algorithms only. All
// arguments are the exact physical words at each issued native CALL. Returned
// GP/stack/FS0/FP metadata belongs to that same call phase. These boundaries
// supply no vector descriptor, capacity policy or completed insertion result.
class CandidatePointerInsertNativeEffects {
public:
    virtual ~CandidatePointerInsertNativeEffects() = default;
    virtual void allocate_41da7b7c(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
    virtual void copy_4200c9a0(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
    virtual void release_41da7be5(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
    virtual void length_failure_412a24c0(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
    virtual void invalid_header_42028cef(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
};
struct CandidatePointerInsertNativeComponents {
    CandidatePointerInsertNativeEffects& effects;
};
// Complete117-row native insertion graph at412F0F50, including its terminal
// calls and final INT3 frontier. ECX=descriptor; position and source-word pointer
// are actual [entryESP+4,+8]. Source owns four physical saves,12-byte locals,
// growth/overflow/alignment policy, all memory/publication order and RET8.
// Numerical FP state is touched only by actual external algorithms. A terminal
// which unexpectedly returns follows the original next call/INT3 frontier;
// those authored protocol cases do not establish an original normal return.
void insert_candidate_entry_pointer_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidatePointerInsertNativeComponents&);
}
