#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
#include "fc/candidate_resource_native.hpp"
#include "fc/candidate_angle_vectors_native.hpp"
#include "fc/candidate_history_suppression_native.hpp"
namespace fc {
class CandidateEntryStateNativeData;
class WrapperInstructionOperands;
// Exact native calls at the actual source-issued boundaries. In particular,
// the client adjustment is an explicit remaining native dependency: its target
// is loaded by this source from the surviving runtime signature operand.
class CandidateMatrixProcessorSharedNativeEffects {
public:
    virtual ~CandidateMatrixProcessorSharedNativeEffects()=default;
    virtual void formatter_41bc0660(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void actor_index_virtual28_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t table,std::uint32_t target)=0;
    virtual void client_adjustment_from_target(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&,std::uint32_t target)=0;
    virtual void register_atexit_41da7e9b(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void index_error_41da8d0d(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
};
struct CandidateMatrixProcessorSharedNativeComponents {
    CandidateEntryStateNativeData& data;
    CandidateResourceCrtNativeEffects& crt;
    CandidateMatrixProcessorSharedNativeEffects& effects;
    CandidateHistorySuppressionNativeEffects& suppression;
    CandidateAngleVectorsNativeComponents& angles;
    WrapperInstructionOperands& operands;
    CandidateNativeFpInstructionBackend& numeric;
};
// Complete 746-row successful-wrapper 41B6D170 body, including cold property
// initialization, four exact NOP spans and all 13 CALLs. Owns the aligned
// 0x140 frame, FS0, shared GP/FP/conditions and physical RET12. The actor is
// current ECX; matrix bank, mask and state are actual stack formals. Directly
// enters suppression10, angle105 and property92 source. The 41346890 index
// terminal owns its additional three source rows before the actual INT3.
// Three unsupported alternatives reject after their completed native prefixes.
void process_candidate_entry_matrices_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateMatrixProcessorSharedNativeComponents&);
}
