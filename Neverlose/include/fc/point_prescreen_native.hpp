#pragma once
#include "fc/point_scalar_adjustment_native.hpp"

namespace fc {
// The named CRT pow algorithm remains a separately supplied primitive. The
// two physical binary64 arguments and returned raw80 state belong to the
// exact issued call; no host pow or precomputed float result is substituted.
class PointPrescreenNativeEffects {
public:
    virtual ~PointPrescreenNativeEffects() = default;
    virtual void runtime_pow_42032780(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
};
struct PointPrescreenNativeOrigins {
    CandidateNativeFpInstructionOrigin pow_result_store{};
    CandidateNativeFpInstructionOrigin direct_result_load{};
    CandidateNativeFpInstructionOrigin adjusted_result_load{};
};
// Complete selected185 entry. ECX and [entryESP+4] are physical inputs; the
// body owns its frame, FS0, all fourteen CALLs and RET4. The three retained
// guard domains reject opaque alternatives after their actual source prefix.
// Adjustment and property calls enter their recovered source directly.
// Origins carry genuine runtime metadata; evidence VAs never stand in for PC.
void prescreen_point_414793d0_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidateEntryStateNativeData&, CandidateResourceCrtNativeEffects&,
    PointScalarArmorNativeEffects&, PointPrescreenNativeEffects&,
    WrapperInstructionOperands&, CandidateNativeFpInstructionBackend&,
    PointPrescreenNativeOrigins origins = {});
}
