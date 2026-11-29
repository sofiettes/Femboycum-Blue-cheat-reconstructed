#pragma once
#include "fc/candidate_native_fp.hpp"
#include <array>
#include <optional>

namespace fc {
class RuntimeMathErrorNativeOrigins {
public:
    virtual ~RuntimeMathErrorNativeOrigins() = default;
    // Pure metadata for the24 reached computational sites. FNSTSW AX and
    // WAIT do not query this provider; evidence addresses are not runtime IPs.
    // Pure metadata, queried only at a reached computational instruction.
    // Evidence addresses never replace actual runtime instruction pointers.
    virtual CandidateNativeFpInstructionOrigin origin_for_x87_instruction(
        std::uint32_t evidence_instruction) const = 0;
};
struct RuntimeMathErrorWaitNativeOrigins {
    // Actual WAIT order: 44988,4498E,4499A,4499B,449AC,449BA,449C5
    // (all share42000000). Missing virtual mappings remain absent.
    // Actual WAIT order: 42044988/98E/99A/99B/9AC/9BA/9C5. These are supplied
    // values, not computational-origin callbacks or synthesized FOP records.
    std::array<CandidateNativeFpInstructionOrigin,7> instructions{};
};
struct RuntimeMathErrorNativeComponents {
    CandidateNativeFpInstructionBackend& numeric;
    const RuntimeMathErrorNativeOrigins& origins;
    std::optional<RuntimeMathErrorWaitNativeOrigins> waits = {};
};

// Each ordinary entry owns its physical frame and plain RET. Current FP
// controls remain authoritative; neither flags nor an old-CW value replaces
// individual instructions or their pending/delivery boundaries.
// Status consumes one flags DWORD. Decompose consumes a physical binary64
// and exponent-output pointer; rewrite consumes a binary64 and exponent DWORD.
// Numeric output is current ST0, never a typed C++ result. All entries own
// plain RET; source CALL/formal cleanup and current CW remain authoritative.
void raise_runtime_math_status_4204496f_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    RuntimeMathErrorNativeComponents&);
// Physical binary64 at entryESP+4 and exponent-output pointer at entryESP+C.
// The actual selected source includes signed-zero and nonfinite bit rewrites.
void decompose_runtime_math_value_42044852_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    RuntimeMathErrorNativeComponents&);
// Physical binary64 at entryESP+4 and exponent DWORD at entryESP+C.
void rewrite_runtime_math_exponent_420447c2_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    RuntimeMathErrorNativeComponents&);
} // namespace fc
