#pragma once

#include "fc/candidate_native_abi.hpp"
#include <cstdint>

namespace fc {
class CandidateEntryCollectionEffects;
class WrapperInstructionOperands;

// Actual native primitive effects only. Receiver/table/target are captured at
// their source stages before CALL writes its own return cell. The primitive
// uses this checked context for any live aliases; returned GP/ESP/stack bytes
// belong to its exact opaque phase. No context/history policy is supplied.
class CandidateContextHistoryNativeEffects {
public:
    virtual ~CandidateContextHistoryNativeEffects() = default;
    virtual std::uint32_t engine_integer_virtual30_from_target(
        std::uint32_t receiver, std::uint32_t table, std::uint32_t target,
        const CandidateNativePrimitiveCallContext& context) = 0;
};

// Complete native six-row41343B20, including argument load, ECX/EAX and plain
// RET. The current issued CALL and physical entry ESP are required. There is
// no typed argument overlay or frame binding.
void candidate_context_with_abi_ordinary(
    const CandidateNativeCallBoundary& entered_call, CandidateNativeAbiState& abi);

// Complete October22 effective413341E0 ordinary entry/body/epilogue. Owns its
// two saved words, locals/cookie, actual virtual30 and closed cookie CALLs,
// dynamic returned GP/ESP, all POPs and plain RET. Pure PEB/operand acquisition
// preserves live source inputs. Missing data, failed guards/cookie and changed
// ordinary return cells fail at consumption, retaining the completed prefix.
void adjust_candidate_history_index_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary& entered_call, CandidateNativeAbiState& abi,
    CandidateEntryCollectionEffects& common, CandidateContextHistoryNativeEffects& effects,
    WrapperInstructionOperands& operands);
} // namespace fc
