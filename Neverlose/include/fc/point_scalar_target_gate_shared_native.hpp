#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
namespace fc {
class PointScalarTargetGateSharedNativeEffects {
public:
 virtual ~PointScalarTargetGateSharedNativeEffects()=default;
 // Exact named CRT algorithm, at the issued CALL with physical double formals.
 // The actual returned GP/FP/storage phase supplies ST0 and current registers.
 virtual void pow_42032780(const CandidateNativePrimitiveEntry&,
     const CandidateNativeFpReadView& immutable_entry_fp)=0;
};
struct PointScalarTargetGateSharedNativeOrigins {
 CandidateNativeFpInstructionOrigin result_store; // FSTP32 at413725F6.
};
struct PointScalarTargetGateSharedNativeComponents {
 PointScalarTargetGateSharedNativeEffects& effects;
 CandidateNativeFpInstructionBackend& numeric;
 PointScalarTargetGateSharedNativeOrigins origins;
};
// Complete112-row413724B0. ECX is the live context; eight physical formal
// DWORDs are saved-origin/end/accumulated/retained/targetXYZ/option. Owns
// PUSHESI,0x14 scratch, the actual pow CALL, partial AL and physical RET32.
// Numeric instructions consume captured shared state. Only evidence VA and
// current memory token replace supplied genuine FSTP metadata. No opaque
// alternative, wrapper patch or completed Boolean result is introduced.
void apply_point_scalar_target_gate_413724b0_with_abi_ordinary(
 const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
 CandidateNativeFpState&,CandidateNativeConditionState&,
 PointScalarTargetGateSharedNativeComponents&);
}
