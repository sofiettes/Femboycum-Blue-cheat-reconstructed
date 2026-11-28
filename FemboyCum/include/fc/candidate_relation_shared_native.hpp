#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
namespace fc {
class CandidateEntryCollectionEffects;
class CandidateEntryStateNativeData;
class CandidateResourceCrtNativeEffects;
class WrapperInstructionOperands;
class CandidateRelationSharedNativeEffects {
public:
 virtual ~CandidateRelationSharedNativeEffects()=default;
 virtual void integer_virtual34_from_target(const CandidateNativePrimitiveEntry&,
  const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
 virtual void network_virtual24_from_target(const CandidateNativePrimitiveEntry&,
  const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
 virtual void index_virtual28_from_target(const CandidateNativePrimitiveEntry&,
  const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
 virtual void find_variable_virtual40_from_target(const CandidateNativePrimitiveEntry&,
  const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
 virtual void diagnostic_formatter_41bc0660(const CandidateNativePrimitiveEntry&,
  const CandidateNativeFpReadView&)=0;
 virtual void register_atexit_41da7e9b(const CandidateNativePrimitiveEntry&,
  const CandidateNativeFpReadView&)=0;
};
struct CandidateRelationSharedNativeComponents {
 CandidateEntryCollectionEffects& common;
 CandidateEntryStateNativeData& data;
 CandidateResourceCrtNativeEffects& crt;
 CandidateRelationSharedNativeEffects& effects;
 WrapperInstructionOperands& operands;
};
// Complete941-row selected41B70A30 source. ECX is the entity and the physical
// formal is the other entity. Owns four saves, aligned0xB0 locals, FS0, all48
// CALLs and RET4. Six Property92 calls enter source directly. Actual BL-only
// writes and current EBX->EAX preserve upper-bit availability. Eight excluded
// alternatives stop after their actual prefixes. Runtime operands are required
// at their reached instructions; signature-token dereference stays in source.
// Integer/SIMD bit operations require no numeric backend or x87 origins.
void candidate_relation_41b70a30_with_abi_ordinary(
 const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
 CandidateNativeFpState&,CandidateNativeConditionState&,
 CandidateRelationSharedNativeComponents&);
}
