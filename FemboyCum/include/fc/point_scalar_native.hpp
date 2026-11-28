#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
#include "fc/point_scalar_factor_shared_native.hpp"
#include "fc/point_scalar_loss_shared_native.hpp"
#include <array>
namespace fc {
class CandidateEntryCollectionEffects;
class CandidateEntryStateNativeData;
class CandidateResourceCrtNativeEffects;
class PointScalarArmorNativeEffects;
class WrapperInstructionOperands;
struct ScalarPrimaryTraceNativeComponents;
struct ScalarWithoutTargetTraceNativeComponents;
struct PointScalarTargetGateSharedNativeComponents;
// Exact named algorithms at actual source-issued CALL boundaries. Their
// outputs are the issued call's current physical GP/FP/storage phase; no typed
// scalar, trace, hit, surface or decision result is manufactured here.
class PointScalarNativeEffects {
public:
    virtual ~PointScalarNativeEffects() = default;
    virtual void trace_primary_4136ffa0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void trace_without_target_4136f1d0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void target_gate_413724b0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void loss_41371d00(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void factor_41370710(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void pow_42032780(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void actor_virtual28_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,
        std::uint32_t captured_table,std::uint32_t captured_target) = 0;
    virtual void surface_virtual14_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,
        std::uint32_t captured_table,std::uint32_t captured_target) = 0;
    virtual void trace_virtual0c_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,
        std::uint32_t captured_table,std::uint32_t captured_target) = 0;
    virtual void diagnostic_formatter_41bc0660(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
    virtual void register_atexit_41da7e9b(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&) = 0;
};
struct PointScalarNativeOrigins {
    // Four source FSTP32s E1CC/F03C/F0F5/F131 and final FLD32 F15B.
    // Source replaces evidence VA/current token only, retaining genuine metadata.
    std::array<CandidateNativeFpInstructionOrigin,5> memory_instructions{};
    CandidateNativeFpInstructionOrigin adjustment_result_load{};
};
struct PointScalarNativeComponents {
    CandidateEntryCollectionEffects& common;
    CandidateEntryStateNativeData& data;
    CandidateResourceCrtNativeEffects& crt;
    PointScalarNativeEffects& effects;
    PointScalarArmorNativeEffects& armor;
    WrapperInstructionOperands& operands;
    CandidateNativeFpInstructionBackend& numeric;
};
// Required source-owned Primary103 for the modern Scalar route. The ordinary
// overload retains its explicit named Primary boundary; this bundle always
// enters recovered Primary source at the actual4136E09E CALL, without fallback.
struct PointScalarSourceNativeComponents {
    PointScalarNativeComponents& common;
    ScalarPrimaryTraceNativeComponents& primary;
};
// Required source-owned trace pair. Both physical trace CALLs enter recovered
// source; the existing ordinary and Primary-only APIs keep their stated scope.
struct PointScalarTraceNativeComponents {
    PointScalarSourceNativeComponents& common;
    ScalarWithoutTargetTraceNativeComponents& without_target;
};
// Required complete child route: both traces, target gate, factor and loss
// enter recovered source at their actual CALLs. Genuine metadata remains
// separate for each child's reached x87 memory instructions.
struct PointScalarConnectedNativeComponents {
    PointScalarTraceNativeComponents& common;
    PointScalarTargetGateSharedNativeComponents& gate;
    PointScalarFactorSharedNativeComponents& factor;
    PointScalarFactorSharedNativeOrigins factor_origins;
    PointScalarLossSourceNativeComponents& loss;
    PointScalarLossSharedNativeOrigins loss_origins;
};
// Complete978-row successful-wrapper4136DF20 source, warm and cold. ECX is
// the context; five formal DWORDs remain on its actual caller stack. Owns the
// aligned0x220 frame, FS0 chain, all24 CALLs, physical RET20 and x87 result.
// Property92 and adjustment402 enter recovered source at their actual CALLs.
void calculate_point_scalar_4136df20_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    PointScalarNativeComponents&,PointScalarNativeOrigins origins = {});
void calculate_point_scalar_4136df20_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    PointScalarSourceNativeComponents&,PointScalarNativeOrigins origins = {});
void calculate_point_scalar_4136df20_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    PointScalarTraceNativeComponents&,PointScalarNativeOrigins origins = {});
void calculate_point_scalar_4136df20_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    PointScalarConnectedNativeComponents&,PointScalarNativeOrigins origins = {});
}
