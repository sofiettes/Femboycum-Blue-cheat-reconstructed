#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
#include "fc/candidate_history_suppression_native.hpp"
#include "fc/candidate_resource_native.hpp"
#include "fc/candidate_context_shared_native.hpp"
namespace fc {
struct NativeFmodSharedNativeComponents;
class CandidateEntryCollectionEffects;class CandidateEntryStateNativeData;class WrapperInstructionOperands;
struct CandidateEntryTestSourceNativeComponents;
struct CandidateEntryTestConnectedNativeComponents;
// Actual named child algorithms only. No typed AL, time, constructor, matrix
// or completed History result is supplied: GP/FP/stack data belongs to each
// issued CALL's actual returned phase and all pointers are physical formals.
class CandidateHistorySharedNativeEffects {
public:
    virtual ~CandidateHistorySharedNativeEffects()=default;
    virtual void entry_test_413ffe80(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void time_414f2d80(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void construct_state_41b65ac0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void process_matrices_41b6d170(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void formatter_41bc0660(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void copy_4200c9a0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void register_atexit_41da7e9b(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void entity_list_virtual0c_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
    virtual void actor_virtual278_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
    virtual void actor_index_virtual28_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
};
struct CandidateHistorySharedNativeComponents {
    CandidateEntryCollectionEffects& common;
    CandidateEntryStateNativeData& data;
    CandidateResourceCrtNativeEffects& crt;
    CandidateHistorySuppressionNativeEffects& suppression;
    CandidateHistorySharedNativeEffects& effects;
    WrapperInstructionOperands& operands;
    CandidateNativeFpInstructionBackend& numeric;
};
struct CandidateHistorySourceNativeComponents {
    CandidateHistorySharedNativeComponents& common;
    CandidateEntryTestSourceNativeComponents& entry_test;
};
struct CandidateHistoryConnectedNativeComponents {
    CandidateHistorySharedNativeComponents& common;
    CandidateEntryTestConnectedNativeComponents& entry_test;
};
// Complete634 successful-wrapper source instructions: documented warm592 plus
//42 cold rows,25 actual CALLs. Owns44 replaced NOP bytes, forcedJMP413F3D2F,
// physical input pairs/high bytes, all frame/FS0/publication/vector operations,
// real suppression10/property92/context6, current POPs and RET8. Pure SSE
// numeric instructions need no x87 origin mapping. Five opaque guard paths
// reject after their completed prefixes; unmodernized children remain their
// exact named native algorithms instead of older typed source shims.
void prepare_candidate_history_entry_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateHistorySharedNativeComponents&);
// Required entry-check route includes the recovered index child. Each body
// owns its actual frame and return with the same CPU/FP/condition state.
void prepare_candidate_history_entry_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateHistorySourceNativeComponents&);
// Required nested route includes recovered index, lookup and all five matrix
// children inside the actual EntryTest CALL. Each child owns its physical RET.
void prepare_candidate_history_entry_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateHistoryConnectedNativeComponents&);
// Required fmod route forwards through the actual connected EntryTest CALL.
void prepare_candidate_history_entry_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateHistoryConnectedNativeComponents&,NativeFmodSharedNativeComponents&);

}
