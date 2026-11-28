#pragma once
#include "fc/candidate_resource_native.hpp"
namespace fc {
class CandidateEntryCollectionEffects;
class CandidateActorResourceNativeEffects {
public:
    virtual ~CandidateActorResourceNativeEffects()=default;
    virtual void resource_virtual08_from_target(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp,
        std::uint32_t captured_table,std::uint32_t captured_target)=0;
    virtual void register_atexit_41da7e9b(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp)=0;
};
struct CandidateActorResourceNativeComponents {
    CandidateEntryCollectionEffects& common; // actual successful-wrapper PEB token
    CandidateEntryStateNativeData& data; // actual per-occurrence TLS-array words
    CandidateResourceCrtNativeEffects& crt;
    CandidateActorResourceNativeEffects& effects;
    WrapperInstructionOperands& operands;
};
// Complete133-instruction successful-wrapper41B68FE0 source (documented warm
//89 plus44 cold rows). ECX is the raw receiver token; the index is a fresh signed
//WORD load at ECX+global-property-offset. Source owns physical frame/FS0, checksum,
// runtime operand41B6908C and its30 removed-fold NOPs, real property lookup,
// initialization publication, captured virtual target, current POPs/plainRET.
// The actual virtual08 takes one physical stack argument and normally RET4;
// actual returned ESP/GP/FP come from that same named call phase. Two opaque
// guard alternatives reject after their completed prefixes. Older APIs remain.
void query_candidate_actor_resource_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateActorResourceNativeComponents&);
}
