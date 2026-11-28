#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
#include "fc/candidate_resource_native.hpp"
#include "fc/candidate_history_index_shared_native.hpp"
namespace fc {
struct NativeFmodSharedNativeComponents;
class CandidateEntryCollectionEffects;
class CandidateEntryStateNativeData;
class WrapperInstructionOperands;
struct CandidateMatrixProcessorSharedNativeComponents;
struct CandidateHistoryLookupSourceNativeComponents;
// These are exact named native algorithms and virtual targets. Returned values
// belong to each issued CALL's shared GP, FP and physical stack phase.
class CandidateEntryTestSharedNativeEffects {
public:
    virtual ~CandidateEntryTestSharedNativeEffects()=default;
    virtual void adjust_history_index_413341e0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void find_history_4135f0e0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void time_414f2d80(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void process_matrices_41b6d170(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void formatter_41bc0660(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void copy_4200c9a0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void register_atexit_41da7e9b(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void entity_list_virtual0c_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
    virtual void actor_virtual278_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
    virtual void actor_index_virtual28_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
    virtual void integer_virtual34_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
};
struct CandidateEntryTestSharedNativeComponents {
    CandidateEntryCollectionEffects& common;
    CandidateEntryStateNativeData& data;
    CandidateResourceCrtNativeEffects& crt;
    CandidateEntryTestSharedNativeEffects& effects;
    WrapperInstructionOperands& operands;
    CandidateNativeFpInstructionBackend& numeric;
};
struct CandidateEntryTestSourceNativeComponents {
    CandidateEntryTestSharedNativeComponents& common;
    CandidateHistoryIndexSharedNativeComponents& index;
};
struct CandidateEntryTestMatrixNativeComponents {
    CandidateEntryTestSourceNativeComponents& common;
    CandidateMatrixProcessorSharedNativeComponents& matrices;
};
struct CandidateEntryTestConnectedNativeComponents {
    CandidateEntryTestMatrixNativeComponents& common;
    CandidateHistoryLookupSourceNativeComponents& lookup;
};
// Complete 738-row successful-wrapper entry at 413FFE80: the existing 652 warm
// rows plus 86 cold rows, with all 31 CALLs. Owns the aligned frame, FS0, current
// GP/FP/conditions, physical formals, vector reduction, partial AL and RET8.
// Context6 and property92 enter recovered source. Other named child algorithms
// remain explicit native dependencies. Seven unsupported alternatives reject
// after their actual prefixes. The live interface operand is 41400188; all
// three reached NOP spans and forced JMP 414000DB preserve the wrapper behavior.
void candidate_entry_test_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateEntryTestSharedNativeComponents&);
// Required child route: the actual index CALL enters recovered source with the
// same CPU/FP/conditions; its cookie and plain RET belong to that child.
void candidate_entry_test_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateEntryTestSourceNativeComponents&);
// Required matrix route: all five reached matrix CALLs enter recovered source
// with the same CPU/FP/conditions and their physical bank/mask/state formals.
void candidate_entry_test_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateEntryTestMatrixNativeComponents&);
// Required connected route: lookup and its reached generator enter recovered
// source alongside the recovered index and five matrix children.
void candidate_entry_test_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateEntryTestConnectedNativeComponents&);
// Required fmod route retains index and matrix children and forwards through
// the recovered lookup/generator chain at the actual lookup CALL.
void candidate_entry_test_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateEntryTestConnectedNativeComponents&,NativeFmodSharedNativeComponents&);

}
