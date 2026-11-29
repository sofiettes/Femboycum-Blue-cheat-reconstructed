#pragma once
#include "fc/candidate_native_fp.hpp"

namespace fc {
enum class RuntimeMathRecordValueNativeEvidenceCallee : std::uint32_t {
    Unsupported = 0,
    Direct4202a19c = 0x4202A19Cu,
};
class RuntimeMathRecordValueNativeUnresolvedCallBindings {
public:
    virtual ~RuntimeMathRecordValueNativeUnresolvedCallBindings() = default;
    virtual void unresolved_direct_call(
        RuntimeMathRecordValueNativeEvidenceCallee,
        const CandidateNativeMathReporterContext& actual_call) = 0;
};

// Own five-row caller only. The current caller EBP supplies the reached
// third formal; one pointee is physically pushed. The lower algorithm and
// normal returned GP/stack/FP data remain explicit unresolved evidence.
void apply_runtime_math_record_value_4203e007_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathRecordValueNativeUnresolvedCallBindings&);
// FC_RECORD_VALUE_SLOT_COMPONENTS_BEGIN
// Required source route; only the child's indirect call stays unresolved.
class RuntimeMathRecordSlotNativeUnresolvedCallBindings;
struct RuntimeMathRecordValueSlotSourceNativeComponents {
    RuntimeMathRecordSlotNativeUnresolvedCallBindings& slot_calls;
};
// The issued CALL5 enters ordinary A19C and its checked RET0 directly.
// No whole-child opaque phase or guessed returned packet is inserted.
void apply_runtime_math_record_value_4203e007_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    const RuntimeMathRecordValueSlotSourceNativeComponents&);
// FC_RECORD_VALUE_SLOT_COMPONENTS_END
} // namespace fc
