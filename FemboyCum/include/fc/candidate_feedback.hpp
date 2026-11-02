#pragma once

#include "fc/candidate_result.hpp"
#include "fc/target_feedback_reader.hpp"

namespace fc {

class CandidateFeedbackEffects : public TargetFeedbackReaderEffects {
public:
    // Actual41B72A10 with ECX=object and an output scratch pointer. The caller
    // ALWAYS consumes output byte13C; it is not initialized before this call.
    // Supply that actual byte or raise unsupported, never an invented zero.
    // Other output extent/ABI is unproved. The actual call may mutate inputs.
    virtual std::uint8_t query_41b72a10_byte_13c(std::uint32_t object) = 0;
    // Actual414793D0(candidate,kind3/2), historical ST0 after caller FSTP32.
    // No extra double rounding or completed qualification callback is supplied.
    // The helper may mutate candidate/entry/external state or throw.
    virtual std::uint32_t prescreen_414793d0_return_bits(
        CandidateResultRecord& candidate, std::uint32_t kind) = 0;
};

// Complete34-row413F8870 compact cache wrapper. Object is its native unused
// first stack DWORD. Raw flag40/profile CMP-SBB/gate41B71C70 selects clearing
// entry50/54 or cached/live real compact413FE770. On a miss, result50 is stored
// before a fresh global stamp54. No whole feedback decision callback is used.
std::uint32_t read_candidate_feedback_compact_cached_ordinary(std::uint32_t entry,
    std::uint32_t unused_object, std::uint32_t target, CandidateFeedbackEffects& effects);

// Complete83-row414AB5D0 candidate stage, directly joined to both real cache
// wrappers/readers. The captured query byte precedes E0/DC/E4 initial clears.
// Kind3 then kind2 scalar gates use fresh flag58/54/50 reads, ordered comparison
// and CVTTSS2SI indefinite behavior. Candidate19 and current entryB0 bit400 are
// updated before query-byte bypass. Zero query byte publishes raw E0, raw DC,
// then fresh referenced-entry58 into E4, preserving all actual-call mutations.
// Later helpers can change initially cleared fields; no extra reset is inferred.
//
// reference_token is the actual native pointer token of the worker's same live
// reference XYZ input. This stage forwards it to the real cached reader and
// update413FD8F0; it does not read XYZ itself. A safe-view caller must provide an
// explicit matching token binding, not0 or a truncated host pointer. Native
// pointer ABI/cookie/fault/SEH/unwind are not supplied. Named dependencies can
// throw and prior stores remain. Inputs/addresses stay valid and unsynchronized.
// FP: SSE2 nearest/even, masked exceptions, gradual underflow, strict compile;
// full status/NaN payload identity is unproved. This is not a complete resolver.
void prepare_candidate_feedback_ordinary(CandidateResultRecord& candidate,
    std::uint32_t reference_token, CandidateFeedbackEffects& effects);

} // namespace fc
