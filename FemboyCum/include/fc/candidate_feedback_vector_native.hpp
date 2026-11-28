#pragma once
#include "fc/candidate_pointer_insert_native.hpp"

namespace fc {
// Complete12-row append41335240. ECX is the descriptor; the source-word
// pointer is the physical [entryESP+4]. The full branch enters the actual
//117-row insertion source, with its physical pushes/CALL/RET8, then RET4.
void append_candidate_entry_pointer_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidatePointerInsertNativeComponents&);

// Complete27-row destruction412A25C0, including the invalid-header CALL and
// INT3 frontier. The same required components supply only actual release and
// terminal algorithms. A null begin preserves dirty end/capacity words. A
// terminal unexpectedly returning reaches INT3; an OS continuation is outside
// this source scope, and does not establish an original normal return.
void destroy_candidate_entry_pointer_vector_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidatePointerInsertNativeComponents&);
}
