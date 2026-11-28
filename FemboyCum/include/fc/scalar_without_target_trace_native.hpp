#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
namespace fc {
class CandidateEntryCollectionEffects;
class CandidateEntryStateNativeData;
class CandidateResourceCrtNativeEffects;
class WrapperInstructionOperands;
// Exact named native algorithms at their issued physical CALLs. Outputs are
// current GP/FP/stack/storage phases, never a typed entity/filter/trace result.
class ScalarWithoutTargetTraceNativeEffects {
public:
    virtual ~ScalarWithoutTargetTraceNativeEffects()=default;
    virtual void entity_list_virtual0c_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,
        std::uint32_t captured_table,std::uint32_t captured_target)=0;
    virtual void entity_virtual278_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,
        std::uint32_t captured_table,std::uint32_t captured_target)=0;
    virtual void entity_index_virtual28_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,
        std::uint32_t captured_table,std::uint32_t captured_target)=0;
    virtual void entity_network_virtual24_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,
        std::uint32_t captured_table,std::uint32_t captured_target)=0;
    virtual void body_check_41b6ff10(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void filter_virtual00_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,
        std::uint32_t captured_table,std::uint32_t captured_target)=0;
    virtual void engine_virtual0c_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,
        std::uint32_t captured_table,std::uint32_t captured_target)=0;
    virtual void diagnostic_formatter_41bc0660(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void register_atexit_41da7e9b(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
};
struct ScalarWithoutTargetTraceNativeComponents {
    CandidateEntryCollectionEffects& common;
    CandidateEntryStateNativeData& data;
    CandidateResourceCrtNativeEffects& crt;
    ScalarWithoutTargetTraceNativeEffects& effects;
    WrapperInstructionOperands& operands;
    CandidateNativeFpInstructionBackend& numeric;
};
// Complete768-row successful-wrapper4136F1D0, including cold properties,
// source integer checksum/forced continuation, aligned0x170 frame/FS0, all20
// physical CALLs, reused scratch, exact0x54-byte publication and plainRET.
// Five actual physical formals are start/end/mask/filter/output. Property92
// enters recovered source. Seven opaque alternatives reject after their
// completed prefixes. RSQRTPS/LE/NEQ and arithmetic use the captured-state
// backend; there is no host geometry or completed clipping callback.
void trace_scalar_without_target_4136f1d0_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    ScalarWithoutTargetTraceNativeComponents&);
}
