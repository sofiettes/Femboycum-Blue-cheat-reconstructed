#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
namespace fc {
struct NativeFmodSharedNativeComponents;
class CandidateEntryCollectionEffects;
class WrapperInstructionOperands;
struct CandidateHistoryGeneratorSourceNativeComponents;
class CandidateHistoryLookupSharedNativeEffects {
public:
    virtual ~CandidateHistoryLookupSharedNativeEffects()=default;
    virtual void entity_list_virtual0c_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
    virtual void actor_virtual278_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
    virtual void actor_network_virtual28_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
    // Exact remaining generator entry, including its actual CPU/FP/stack phase.
    // A completed lookup or typed generated-history result is not substituted.
    virtual void generate_history_41343200(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
};
struct CandidateHistoryLookupSharedNativeComponents {
    CandidateEntryCollectionEffects& common;
    CandidateHistoryLookupSharedNativeEffects& effects;
    WrapperInstructionOperands& operands;
};
struct CandidateHistoryLookupSourceNativeComponents {
    CandidateHistoryLookupSharedNativeComponents& common;
    CandidateHistoryGeneratorSourceNativeComponents& generator;
};
// Complete 278-row successful-wrapper 4135F0E0 source. ECX is the context;
// the requested index is the actual stack formal. Owns four saves, the 0x10
// frame, shared SIMD integer reduction, all five CALLs, direct cookie4, physical
// POPs and RET4. Four opaque alternatives and native divide faults reject only
// after their actual prefixes. The forced JMP and two NOP spans retain the
// supplied wrapper; pure PEB and live interface operand 4135F366 are required.
void find_candidate_history_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateHistoryLookupSharedNativeComponents&);
// Required source route: the actual generator CALL enters recovered source
// with the shared CPU/FP/conditions, receiver and physical count formal.
void find_candidate_history_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateHistoryLookupSourceNativeComponents&);
// Required fmod source route also forwards through the recovered generator.
void find_candidate_history_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateHistoryLookupSourceNativeComponents&,NativeFmodSharedNativeComponents&);

}
