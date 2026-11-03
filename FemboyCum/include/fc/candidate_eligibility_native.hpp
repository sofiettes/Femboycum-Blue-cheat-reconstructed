#pragma once
#include "fc/candidate_native_abi.hpp"

namespace fc {
class CandidateEntryStateNativeData;
// Complete selected initialized31-row41B70940 entry. Source owns its four
// saves,0x14 bytes of locals, actual FS0/TLS/data operations and plain RET.
// EAX is the wrapping (incoming ECX|1)+live offset; saved FS0 is restored first.
// The cold successor at41B709A8 and native fault/unwind remain unrepresented.
// No SIMD/x87 instructions. Returned conditions are not exposed; the selected
// Worker continuation immediately defines them with CMP byte[EAX],2.
void candidate_type_object_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateEntryStateNativeData&);
} // namespace fc
