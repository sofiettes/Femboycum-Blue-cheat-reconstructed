#pragma once
#include "fc/candidate_feedback_gate_native.hpp"
#include "fc/candidate_vector_rotation_native.hpp"
namespace fc {
class CandidateEntryCollectionEffects;
class WrapperInstructionOperands;
class CandidateFeedbackBoundsNativeEffects {
public:
    virtual ~CandidateFeedbackBoundsNativeEffects()=default;
    virtual void object_virtual14_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
    virtual void model_virtual20_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
    virtual void model_info_virtual80_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
};
struct CandidateFeedbackBoundsNativeComponents {
    CandidateEntryCollectionEffects& common;
    CandidateEntryStateNativeData& data;
    CandidateResourceCrtNativeEffects& crt;
    PointScalarArmorNativeEffects& initialization_effects;
    CandidateFeedbackBoundsNativeEffects& effects;
    CandidateVectorRotationNativeComponents& rotation;
    WrapperInstructionOperands& operands;
    CandidateNativeFpInstructionBackend& numeric;
};
// Full527-row successful-wrapper412F6F30 entry. ECX is the actual destination;
// object/index/optional-transform are physical formals. Source owns its aligned
// frame/FS0, output prefix, two cold properties,18CALLs, scalar geometry andRET12.
// PEB+two property opaque alternatives reject only after their actual prefixes.
// Model-info701E is a required live wrapper operand; both NOP spans are exact.
void query_candidate_feedback_bounds_412f6f30_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,
    CandidateNativeConditionState&,CandidateFeedbackBoundsNativeComponents&);
}
