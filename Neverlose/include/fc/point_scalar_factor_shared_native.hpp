#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
namespace fc {
class CandidateEntryCollectionEffects;
class CandidateEntryStateNativeData;
class CandidateResourceCrtNativeEffects;
class WrapperInstructionOperands;
class PointScalarFactorSharedNativeEffects {
public:
 virtual ~PointScalarFactorSharedNativeEffects()=default;
 virtual void integer_virtual34_from_target(const CandidateNativePrimitiveEntry&,
     const CandidateNativeFpReadView& immutable_entry_fp,
     std::uint32_t captured_table,std::uint32_t captured_target)=0;
 virtual void float_virtual30_from_target(const CandidateNativePrimitiveEntry&,
     const CandidateNativeFpReadView& immutable_entry_fp,
     std::uint32_t captured_table,std::uint32_t captured_target)=0;
 virtual void register_atexit_41da7e9b(const CandidateNativePrimitiveEntry&,
     const CandidateNativeFpReadView& immutable_entry_fp)=0;
};
struct PointScalarFactorSharedNativeOrigins {
 CandidateNativeFpInstructionOrigin body_result_store; //413708DD FSTP32.
 CandidateNativeFpInstructionOrigin head_result_store; //41370A53 FSTP32.
 CandidateNativeFpInstructionOrigin result_load;       //41370AA6 FLD32.
};
struct PointScalarFactorSharedNativeComponents {
 CandidateEntryCollectionEffects& common;
 CandidateEntryStateNativeData& data;
 CandidateResourceCrtNativeEffects& crt;
 PointScalarFactorSharedNativeEffects& effects;
 WrapperInstructionOperands& operands;
 CandidateNativeFpInstructionBackend& numeric;
};
// Complete338-row successful-wrapper41370710, including cold properties and
// the exact eight-slot switch. Three physical DWORD formals are actor/kind/scale.
// Source owns its0x24 frame, FS0, all15 CALLs and plainRET. The result is actual
// shared ST0 after FLD32; EAX retains the current saved FS0 word. Property92
// enters recovered source. Six unsupported alternatives stop after real
// prefixes. Only evidence VA/current memory token replace supplied origins;
// unmapped updated environment fields stay explicitly unbound.
void calculate_point_scalar_factor_41370710_with_abi_ordinary(
 const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
 CandidateNativeFpState&,CandidateNativeConditionState&,
 PointScalarFactorSharedNativeComponents&,
 const PointScalarFactorSharedNativeOrigins&);
}
