#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc {
// The positive value identifies the checked source target cell, not its
// current contents, a host procedure, or an identified SDK routine.
enum class RuntimeMathRecordSlotNativeEvidenceCallee : std::uint32_t {
    Unsupported = 0,
    Indirect421b8d4c = 0x421B8D4Cu,
// FC_RECORD_SLOT_PAIR_ENUM_BEGIN
    Indirect421b8ec4 = 0x421B8EC4u,
// FC_RECORD_SLOT_PAIR_ENUM_END
};
class RuntimeMathRecordSlotNativeUnresolvedCallBindings {
public:
    virtual ~RuntimeMathRecordSlotNativeUnresolvedCallBindings() = default;
    virtual void unresolved_indirect_call(
        RuntimeMathRecordSlotNativeEvidenceCallee evidence_cell,
        std::uint32_t captured_target,
        const CandidateNativeMathReporterContext& actual_call) = 0;
};

// Own nine-row address/call wrapper only. Incoming EDI is genuinely acquired
// by MOV EDI,EDI; signed IMUL and wrapping ADD retain their exact flags. The
// sole indirect callee and its returned stack/GP/FP data remain unresolved.
void apply_runtime_math_record_slot_4202a185_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathRecordSlotNativeUnresolvedCallBindings&);
// FC_RECORD_SLOT_PAIR_EXPORT_BEGIN
// Own second nine-row wrapper. Current target cell421B8EC4 is acquired
// separately from the first wrapper's cell; no SDK target is inferred.
void apply_runtime_math_record_slot_4202a19c_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathRecordSlotNativeUnresolvedCallBindings&);
// FC_RECORD_SLOT_PAIR_EXPORT_END
} // namespace fc
