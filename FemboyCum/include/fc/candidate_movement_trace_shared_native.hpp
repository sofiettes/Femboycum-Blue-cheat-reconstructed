#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
namespace fc {
class CandidateEntryCollectionEffects;class WrapperInstructionOperands;
class CandidateMovementTraceSharedNativeEffects {
public:
 virtual ~CandidateMovementTraceSharedNativeEffects()=default;
 virtual void engine_virtual14_from_target(const CandidateNativePrimitiveEntry&,
  const CandidateNativeFpReadView& immutable_entry_fp,
  std::uint32_t captured_table,std::uint32_t captured_target)=0;
};
struct CandidateMovementTraceSharedNativeComponents {
 CandidateEntryCollectionEffects& common;
 CandidateMovementTraceSharedNativeEffects& effects;
 WrapperInstructionOperands& operands;
 CandidateNativeFpInstructionBackend& numeric;
};
// Complete132-row successful-wrapper4146B100. ECX is the raw context and the
// four physical formals are start/end/mask/output. Source owns aligned0x70
// locals, exact Ray stores and padding, late target capture, direct cookie4,
// current GP/FP/conditions/ESP/EBP and RET16. Operand4146B288 is required; the
// PEB guard's opaque alternative rejects after its prefix. No x87 origin or
// typed/full trace result is supplied. Parent Movement APIs remain separate.
void trace_candidate_movement_4146b100_with_abi_ordinary(
 const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
 CandidateNativeFpState&,CandidateNativeConditionState&,
 CandidateMovementTraceSharedNativeComponents&);
}
