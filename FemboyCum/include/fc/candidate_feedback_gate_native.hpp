#pragma once
#include "fc/point_scalar_armor_native.hpp"

namespace fc {
// Full selected8-row gate and its80-row tail entry. The gate's JE transfers
// directly into the tail with the SAME issued boundary; it creates no CALL or
// return word. Fast true writes AL only, preserving actual EAX high24. The tail
// owns its native saves, FS0 record, TLS/cache setup, property source and RET.
// Only the named CRT header/footer and armorEffects' actual atexit method are
// consumed. Both entries leave numerical FP state untouched except across
// those exact opaque calls. Guard41B6D05A's non-JA alternative is unsupported.
void candidate_feedback_gate_41b71c70_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidateEntryStateNativeData&, CandidateResourceCrtNativeEffects&,
    PointScalarArmorNativeEffects&);

void candidate_feedback_property_gate_41b6cf80_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidateEntryStateNativeData&, CandidateResourceCrtNativeEffects&,
    PointScalarArmorNativeEffects&);
}
