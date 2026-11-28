#pragma once

#include "fc/point_scalar_context.hpp"

namespace fc {

// Exact accessed output prefix of the wrapper-resolved installed client math:
// fraction DWORD0, endpoint XYZ4/8/C, normal XYZ10/14/18, raw byte20. Padding
// bytes1C..1F remain caller-owned and untouched. This is no native class/ABI.
using ClientCapsuleResult = std::array<std::uint8_t, 0x21>;

// Complete459-row client RVA876D60 plus its134-row sphere,162-row short-delta
// and7-row SQRTSS helpers. The October22 wrapper resolves all three construction
// call sites to this uniquely matched installed-client body. Its actual exits
// are plain RET; no calling-convention adapter or runtime address is supplied.
// Every math/helper branch is direct authored arithmetic, with no success hook.
//
// Output is fully caller-seeded. Tiny radius retains all bytes; other misses
// can change only fraction, or fraction/byte20. Inside/sphere/ordinary paths
// retain exact endpoint/normal/byte partial writes. No reset or common "miss"
// normalization is invented. The short-delta residual uses the observed raw
// endpoint coordinates and raw radius comparison, including their unusual order.
//
// Inputs/output are valid, distinct, unsynchronized raw storage. Supports SSE2
// nearest/even, masked exceptions, gradual underflow and strict compilation.
// Literal COMISS unordered branches, scalar SQRTSS and binary64 MAXSD/conversion
// remain. Complete FP status, traps, NaN-payload identity, native access faults,
// SEH/unwind and live game compatibility are not supplied. No original code runs.
void trace_client_capsule_ordinary(ClientCapsuleResult& output,
    const PointScalarBits3& start, const PointScalarBits3& delta,
    const std::array<std::uint32_t, 6>& endpoints, std::uint32_t radius_bits);

} // namespace fc
