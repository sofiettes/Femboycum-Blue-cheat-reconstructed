#pragma once
#include "fc/candidate_native_abi.hpp"

namespace fc {
class UnsupportedCandidateStackProbePath final:public std::runtime_error {
public:
    explicit UnsupportedCandidateStackProbePath(const char* reason):std::runtime_error(reason){}
};

// Complete19-row41DA7E70 CPU-data source. Incoming EAX is the actual allocation
// DWORD; current issued CALL identity and physical entry ESP must agree.
// Owns ECX save/restore, every actual four-byte page-base TEST read, XCHGESP/
// EAX, original RET load, relocated RET store and plainRET. No helper-result
// callback, supplied size/frame overlay, new opaque phase or extra CALL exists.
// Stack coverage includes reached page bases below the returned frame.
// Untouched GP/SIMD/FS0 remain untouched; this caller needs no returned flags.
// Native guard-page fault delivery, protection changes and unwind are excluded.
void candidate_stack_probe_with_abi_ordinary(
    const CandidateNativeCallBoundary& entered_call,CandidateNativeAbiState& abi);
} // namespace fc
