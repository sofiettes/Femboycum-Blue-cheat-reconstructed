#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
namespace fc {
class CandidateEntryCollectionEffects;class WrapperInstructionOperands;
class ScalarPrimaryTraceNativeEffects {
public:
 virtual ~ScalarPrimaryTraceNativeEffects()=default;
 virtual void engine_virtual14_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,
  std::uint32_t captured_table,std::uint32_t captured_target)=0;
};
struct ScalarPrimaryTraceNativeComponents {
 CandidateEntryCollectionEffects& common;
 ScalarPrimaryTraceNativeEffects& effects;
 WrapperInstructionOperands& operands;
 CandidateNativeFpInstructionBackend& numeric;
};
// Complete103-row successful-wrapper primary4136FFA0. Five actual physical
// start/end/mask/filter/output words, aligned0x70 frame, exact Ray stores and
// virtual14 CALL, live cookie source, all saved words and plainRET. Unwritten
// Ray padding/output remains supplied backing; no trace result is synthesized.
void trace_scalar_primary_4136ffa0_with_abi_ordinary(const CandidateNativeCallBoundary&,
 CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,
 ScalarPrimaryTraceNativeComponents&);
}
