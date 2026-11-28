#pragma once
#include "fc/point_scalar_adjustment_native.hpp"

namespace fc {
struct PointSecondaryFactorNativeOrigins {
    CandidateNativeFpInstructionOrigin direct_result_load;
    CandidateNativeFpInstructionOrigin adjusted_result_load;
};
// Selected99 native secondary-factor entry. ECX is the candidate and the kind
// is the actual DWORD at entryESP+4. Owns physical saves, FS0, TLS/cache setup,
// source property/adjustment calls and RET4. The offset guard at4148C85F admits
// only its proven JA continuation; its opaque alternative remains unsupported.
// The result remains in shared x87 state. No caller FSTP32 is performed here.
// Genuine execution metadata is separate for the short-circuit FLD32 and the
// adjustment child's reached FLD32. Evidence VAs are never runtime mappings.
void secondary_factor_4148c720_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    CandidateEntryStateNativeData&, CandidateResourceCrtNativeEffects&,
    PointScalarArmorNativeEffects&, WrapperInstructionOperands&,
    CandidateNativeFpInstructionBackend&,
    PointSecondaryFactorNativeOrigins origins = {});
}
