#pragma once
#include "fc/candidate_native_abi.hpp"

namespace fc {

// Pure invocation-bound input for each reached FS:[2C] load. This is the
// actual TLS-array DWORD, not an epoch result or a current host TLS fallback.
class PointScaleNativeData {
public:
    virtual ~PointScaleNativeData() = default;
    virtual std::uint32_t tls_array_word_for_fs2c_load(
        std::uint32_t instruction) = 0;
};

// Complete selected64-row initialized-cache source413F77E0, including its
// aligned saves, virtualFS0, actual property/TLS reads, raw MOVSS spill, FLD,
// dynamic POPs and plain RET. Validate entered_call before the first effect.
// Return is auxiliary observed caller-FSTP32 data, never native EAX. The raw
// local spill precedes signaling-NaN quieting at FLD. This data projection
// requires an available x87 slot and masked nearest/even, gradual arithmetic;
// full x87 status/traps, unwind and other ST0 consumers remain unrepresented.
// Missing initialized successors fail at their reached branch with the source
// prefix intact. No implicit cleanup, logical getter or property binding runs.
std::uint32_t point_scale_fstp32_with_abi_ordinary(
    const CandidateNativeCallBoundary& entered_call,
    CandidateNativeAbiState& abi, PointScaleNativeData& data);

} // namespace fc
