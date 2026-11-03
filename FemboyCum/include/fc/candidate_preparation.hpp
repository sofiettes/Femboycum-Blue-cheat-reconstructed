#pragma once

#include "fc/candidate_history.hpp"
#include "fc/candidate_primitive_bank.hpp"
#include "fc/point_scale.hpp"

namespace fc {

class UnsupportedCandidatePreparationPath final : public std::runtime_error {
public:
    explicit UnsupportedCandidatePreparationPath(const char* reason)
        : std::runtime_error(reason) {}
};

// Actual ABI/runtime primitives, never whole preparation results. The native
// exception-chain head is acquired at its original FS:[0] load and written to
// the shared data frame. This projection does not install native SEH handlers.
// Each CRT invocation consumes its own exact binary64 argument and returns its
// historical ST0->FSTP32 bits. No host ceil/round or zero seed is substituted.
class CandidatePreparationRuntimeEffects {
public:
    virtual ~CandidatePreparationRuntimeEffects() = default;
    virtual std::uint32_t exception_chain_head() = 0;
    virtual std::uint32_t math_42030090_binary32(double argument) = 0;
    // Actual current ABI bytes at the reached call boundary. The first bank
    // selector consumes a pair left by earlier callees whose complete CPU
    // stack effects are outside this projection. No entry-time seed is a
    // fallback. Return exactly count bytes at the actual MOVSD consumption;
    // source captures them before use and retains its already-written low
    // option byte0 rather than replacing that byte with an external seed.
    virtual std::span<std::uint8_t> current_stack_bytes(std::uint32_t,
        std::uint32_t, std::uint32_t) {
        throw UnsupportedCandidatePreparationPath("missing actual current preparation stack bytes");
    }
};

// Complete supported 221-row4149DFE0 settings policy, including all three
// explicit nonreturning index-error boundaries and two initialized epochs.
// Native ECX is candidate; EBP and working ESP are independent supplied frame
// tokens. All object/global/argument/spill bytes use the same exact storage.
// BP-20/-40/-28 are live at their later native reads, including after CRT calls.
// Raw DWORD wrap, signed gates, ordered stores and partial failures remain.
void prepare_candidate_settings_ordinary(std::uint32_t candidate,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateEntryCollectionEffects& common,
    CandidatePreparationRuntimeEffects& runtime);

// Complete 71-row413F89C0 matrix-bank selector. Typed selector/option overlay
// their actual S+24/+28 cells before native capture; option is compared with1
// as a full DWORD. The seeded S+8/+C pair (only lowbyteC becomes0) is copied
// into the actual S0/+4 History arguments. RET8 then SUBESP8 restores S.
// Real baseline History/state/processing and the ten-row suppression policy
// run before fresh entry flags. The native cookie is initialized from actual
//42262700 XOR S; final live-local XOR/fresh-global equality is checked.
// frame_pointer supplies the incoming EBP register value. This selector has
// no EBP-based locals, but its History child saves/restores that actual value.
std::uint32_t select_candidate_preparation_matrix_bank_baseline_ordinary(
    std::uint32_t entry, std::uint32_t selector, std::uint32_t option,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateHistoryEffects& history, CandidateHistoryBaselineComponents& baseline);

// Complete supported 307-row4148BCF0 ordinary body. Includes both metadata
// cache states and every actual formatter-buffer/argument store. Requires
// initial unsigned candidate index<65 and the two initialized native epochs.
// Calls real scale, baseline History, selector and primitive-bank source;
// there is no successful bank/preparation/matrix-result callback.
//
// Actual E0 frame bytes remain live. C0 and upperC4 are independent incoming
// seeds; only lowbyteC4 is set0 before its History call. Child frames are
// acquired purely at their actual callsites and share the same raw storage.
// In an aligned first frame S, selector stack=S-2C and bank stack=S-B8 (which
// can be8mod16). The History call's actual argument cells must match its own
// native BP+8/+C. No separate shadow argument frame or copyback is allowed.
// Known child CALL/prologue/POP data writes and restored nonvolatile registers
// are mirrored in source. In particular each bank's saved ESI/EDI become the
// next selector's input pair. The first selector pair requires current_stack_bytes
// at selector MOVSD413F89E0 for the physical parentS-24 window; its earlier ABI state is not
// guessed. Physical ESP stays separate from a restored ESI frame-base token.
void prepare_candidate_primitive_banks_baseline_ordinary(std::uint32_t candidate,
    CandidateCollectionCallFrame frame, CandidatePrimitiveStorageEffects& storage,
    CandidateHistoryEffects& history, CandidateHistoryBaselineComponents& baseline,
    PointScaleEffects& scale, CandidatePreparationRuntimeEffects& runtime);

// Remaining native control/register bytes and FS installation/restoration,
// CRT/allocator implementation, faults/SEH/unwind and full native
// acceptance remain outside this projection. Consumed native bytes require
// actual current bindings; no saved-argument or zero fallback is inferred.
// Constants are pinned read-only data. FP scope is strict x86 SSE2 nearest/even,
// masked exceptions and gradual underflow; full status/payload parity is open.
} // namespace fc
