#pragma once
#include "fc/candidate_native_abi.hpp"

namespace fc {
class CandidateEntryCollectionEffects;
class CandidateEntryStateEffects;
class CandidateEntryStateNativeData;

class CandidateEntryStateConstructorNativeEffects {
public:
    virtual ~CandidateEntryStateConstructorNativeEffects() = default;
    // One actual native6-byte indirect CALL at41B664E4. Capture table and
    // target before CALL's own DWORD store; incoming receiver is lazy entryECX.
    // The returned byte is actual AL only, never a fabricated full EAX.
    virtual std::uint8_t engine_virtual174_al_from_target(
        const CandidateNativePrimitiveEntry& entry,
        std::uint32_t captured_table,std::uint32_t captured_target) = 0;
};

// Complete780 selected October22 raw/effective rows at41B65AC0. Entry ECX is
// output; actual stack actor/timeBits/fullOption are consumed at their own
// native rows, with only the actual low option byte read by the constructor.
// Own prefix/alignment/B0 frame, virtualFS0, all five actual calls, source
// field stores, dynamic POPs and RET0C. No typed argument/output overlay or
// supplied post-frame/parent-origin token. No frame_for_call acquisition.
//
// Actual formatter uses the existing StateEffects native-entry route, the
// wrapper MOV operand uses its existing pure instruction_operand_word route,
// TLS loads use existing per-occurrence StateNativeData, and the fake PEB MOV
// uses Common.peb_object as a pure supplied wrapper-object token acquisition.
// No method is added to existing StateEffects or StateNativeData.
void construct_candidate_entry_state_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary& entered_call,
    CandidateNativeAbiState& abi,
    CandidateEntryCollectionEffects& common,
    CandidateEntryStateEffects& extras,
    CandidateEntryStateNativeData& data,
    CandidateEntryStateConstructorNativeEffects& engine);
} // namespace fc
