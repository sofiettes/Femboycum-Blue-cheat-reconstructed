#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
namespace fc {
class CandidateEntryCollectionEffects;
class WrapperInstructionOperands;
struct ScalarPrimaryTraceNativeComponents;
// Exact algorithms at the actual source-issued native calls. Returned state
// belongs to the issued CPU/FP/storage phase; no typed trace or exit result is
// supplied. Table and target values are captured before the physical CALL.
class PointScalarExitSharedNativeEffects {
public:
    virtual ~PointScalarExitSharedNativeEffects()=default;
    virtual void contents_virtual00_from_target(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
    virtual void entity_list_virtual0c_from_target(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
    virtual void class_virtual08_from_target(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
    // The three wrapper signature operands bind this remaining client function.
    // Its actual body is not claimed as verified against the pinned core.
    virtual void client_check_from_target(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView&,std::uint32_t target)=0;
};
struct PointScalarExitSharedNativeComponents {
    CandidateEntryCollectionEffects& common; // Pure PEB acquisition only.
    PointScalarExitSharedNativeEffects& effects;
    WrapperInstructionOperands& operands;
    CandidateNativeFpInstructionBackend& numeric;
    ScalarPrimaryTraceNativeComponents& primary;
};
// Complete 532-row successful-wrapper 413715B0 source. ECX is the context;
// four physical formals are start, direction, output and binary32 bound. Owns
// four saves, 0x64 locals, all 13 CALLs, cookie4 and physical RET16. Both filter
// and Primary trace calls enter their recovered source bodies directly. Two
// opaque alternatives stop after actual prefixes. Unwritten trace bytes remain
// supplied data; no whole output initialization, synthetic frame or completed
// Boolean is introduced. This body has no x87 instruction or origin argument.
void find_point_scalar_exit_413715b0_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    PointScalarExitSharedNativeComponents&);
}
