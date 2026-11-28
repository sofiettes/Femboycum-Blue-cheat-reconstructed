#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
#include <array>
namespace fc {
class CandidateEntryCollectionEffects;
class WrapperInstructionOperands;
struct PointScalarExitSharedNativeComponents;
struct CandidateRelationSharedNativeComponents;
// Exact named algorithms and captured virtual targets. Each result belongs to
// its actual shared GP/FP/stack phase; no typed loss or completed exit result.
class PointScalarLossSharedNativeEffects {
public:
    virtual ~PointScalarLossSharedNativeEffects()=default;
    virtual void relation_41b70a30(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void find_exit_413715b0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void float_virtual30_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
    virtual void trace_virtual00_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
    virtual void surface_virtual14_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
};
struct PointScalarLossSharedNativeComponents {
    CandidateEntryCollectionEffects& common;
    PointScalarLossSharedNativeEffects& effects;
    WrapperInstructionOperands& operands;
    CandidateNativeFpInstructionBackend& numeric;
};
struct PointScalarLossSourceNativeComponents {
    PointScalarLossSharedNativeComponents& common;
    PointScalarExitSharedNativeComponents& exit;
    CandidateRelationSharedNativeComponents& relation;
};
struct PointScalarLossSharedNativeOrigins {
    // Separate genuine execution metadata for FSTP32 at 41371ECB, 41371EFE,
    // 41372342 and 41372392. Source replaces evidence VA/current token only.
    std::array<CandidateNativeFpInstructionOrigin,4> result_stores{};
};
// Complete 505-row successful-wrapper source at41371D00. ECX is the context;
// one physical initial-surface formal, four saves,0x78 locals, direct cookie4
// and RET4 remain source-owned. Four opaque alternatives reject after their
// actual prefixes. The caller's surface-index WORD is deliberately uninitialized.
void apply_point_scalar_loss_41371d00_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    PointScalarLossSharedNativeComponents&,PointScalarLossSharedNativeOrigins origins = {});
// Required exit/relation route enters recovered source at each issued CALL.
// Exit owns RET16 and relation owns RET4; Loss resumes its actual successor.
void apply_point_scalar_loss_41371d00_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    PointScalarLossSourceNativeComponents&,PointScalarLossSharedNativeOrigins origins = {});
}
