#pragma once

#include "fc/candidate_entry_collection.hpp"
#include "fc/wrapper_instruction_operands.hpp"

namespace fc {

class CandidateEntryStateEffects;
struct CandidateHistoryBaselineComponents {
    WrapperInstructionOperands& operands;
    CandidateEntryStateEffects& state;
};

class UnsupportedCandidateHistoryPath final : public std::runtime_error {
public:
    explicit UnsupportedCandidateHistoryPath(const char* reason);
};

// The collection effects are the single common base. All globals, object bytes,
// argument cells and supplied native data locals use the separate storage
// binding, including aliases retained by these actual calls.
class CandidateHistoryEffects : public CandidateEntryCollectionEffects {
public:
    // The third updater call retains the original receiver while loading its
    // dispatch table through the freshly read actor argument. Keep both inputs.
    virtual std::uint32_t actor_index_virtual28_from_vtable(
        std::uint32_t receiver, std::uint32_t vtable) = 0;
    virtual std::uint8_t test_413ffe80_al(std::uint32_t entry,
        std::uint32_t value, std::uint32_t option,
        CandidateStorageEffects& storage) = 0;
    virtual void state_41b65ac0(std::uint32_t output,
        std::uint32_t actor, std::uint32_t time_bits,
        std::uint32_t option, CandidateStorageEffects& storage) = 0;
    virtual void process_41b6d170(std::uint32_t actor,
        std::uint32_t matrices, std::uint32_t mask,
        std::uint32_t state, CandidateStorageEffects& storage) = 0;
    virtual std::uint32_t query_413130e0(std::uint32_t address) = 0;
    virtual std::uint32_t conversion_414f2a50(std::uint32_t value) = 0;
    virtual std::uint32_t entity_virtual0c(std::uint32_t receiver,
        std::uint32_t index) = 0;
    virtual std::uint8_t actor_virtual278_al(std::uint32_t receiver) = 0;

    // Actual captured dispatch targets used by the operative entry-test body.
    // Missing implementations fail when called; no table/literal fallback is
    // inferred after native argument or spill stores may have changed aliases.
    virtual std::uint32_t integer_virtual34_from_target(
        std::uint32_t receiver, std::uint32_t target);
    virtual std::uint32_t entity_virtual0c_from_target(
        std::uint32_t receiver, std::uint32_t target, std::uint32_t index);

    // Exact historical ST0 narrowing sites. Return bits are already rounded to
    // the requested binary format; an extra double-to-float cast is not implied.
    // These are actual CRT calls, not angle/matrix policy substitutes.
    virtual std::uint32_t fmod_42031040_binary32(double value,
        double modulus) = 0;
    virtual std::uint32_t sin_420338d0_binary32(double value) = 0;
    virtual std::uint32_t cos_42030390_binary32(double value) = 0;
    virtual std::uint64_t atan2_4202f7d0_binary64(double y, double x) = 0;
    virtual std::uint32_t atan2_4202f7d0_binary32(double y, double x) = 0;
};

// Existing complete ten-row41B8AD90 policy, projected to the caller's AL test.
// Reads the actual optional receiver and invokes its virtual34 when nonnull.
// No complete suppression-result callback replaces this helper.
bool candidate_history_suppressed_ordinary(CandidateStorageEffects& storage,
    CandidateHistoryEffects& effects);
// Same policy with the actual native entry ESP supplied. The implicit virtual
// CALL target is read before its own return-word push. Its known return word
// and ordinary continuation are visible to shared storage/actual calls.
bool candidate_history_suppressed_with_stack_ordinary(std::uint32_t entry_stack,
    CandidateStorageEffects& storage, CandidateHistoryEffects& effects);

// Complete498-row413F9580. output_word is the native third argument; it is
// written only on the actual selected-ring branch. Returns native EAX1 or2.
std::uint32_t update_candidate_history_state_ordinary(std::uint32_t slot,
    std::uint32_t local_a, std::uint32_t actor, std::uint32_t output_word,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateHistoryEffects& effects);

// Explicit October22 successful-wrapper route for this same complete498-row
// updater. The retained effective PEB guard/local48=.20 precede acquisition of
// actual sv_maxunlag operand413F96CF. Its local48 store, receiver/table read and
// historical virtual30 binary32 return remain in native order. Both reached
// window calls use the actual baseline window adapter with this same required
// provider, including its separate41400CDE operand. Earlier fast returns demand
// neither operand. No captured raw receiver or raw child-route fallback occurs.
// This does not convert the separate selector/prepare APIs to operative routes.
std::uint32_t update_candidate_history_state_baseline_ordinary(std::uint32_t slot,
    std::uint32_t local_a, std::uint32_t actor, std::uint32_t output_word,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateHistoryEffects& effects, WrapperInstructionOperands& operands);

// Complete555-row413F9E00. Native return is a token:0, a retained ring entry,
// the updater's explicit output, or slot+1870 after the complete correction.
// All actual copy/rotation/prepare work remains inline or calls real helpers.
std::uint32_t select_candidate_history_ordinary(std::uint32_t slot,
    std::uint32_t local_a, std::uint32_t actor,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateHistoryEffects& effects);

// Operative composition of the complete selector, updater and preparation.
// Required actual state/processing inputs replace no inline policy. The same
// bundle remains live through every named child and exact frame acquisition.
std::uint32_t select_candidate_history_baseline_ordinary(std::uint32_t slot,
    std::uint32_t local_a, std::uint32_t actor,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateHistoryEffects& effects, CandidateHistoryBaselineComponents& components);

// Complete127-row41573C40 and real37-row raw float classifier. The return is
// the historical caller's narrowed ST0 bits. Finite, infinite, NaN, denormal
// and signed-zero classification/normalization follows the native branches.
std::uint32_t history_angular_delta_return_bits_ordinary(
    std::uint32_t first_bits, std::uint32_t second_bits,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateHistoryEffects& effects);

// Real41-row initialized414F2D80. Keeps actual query/conversion calls and
// source-bound property/TLS inputs; no whole time-result policy callback.
std::uint32_t candidate_history_time_return_bits_ordinary(
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateHistoryEffects& effects);

// Complete557-row413F3AC0, connected to real10-row41B8AD90 and41-row ordinary
//414F2D80. The larger test/state/pose callees remain their exact named contracts.
// Own F0 DWORD/F4 high24 and BC high24 are supplied incoming frame bytes,
// independent of the caller's value/option arguments. Only F4 lowbyte0 and
// BC lowbyte1 are initialized at their native stores. No zero seed is supplied.
void prepare_candidate_history_entry_ordinary(std::uint32_t entry,
    std::uint32_t value_bits, std::uint32_t option,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateHistoryEffects& effects);

// Successful-wrapper557-row preparation with forced checksum edge, retained
// page reads/localC0=79A719 and required interface operand413F3DDE. Calls the
// real operative entry test and its actual matrix processor, the complete780
// state constructor and all five real667 processing sites. Input F0/F4/BC seeds,
// raw arguments and actual storage/frame/CRT contracts stay required. There is
// no test/state/processing policy-result callback on this route.
void prepare_candidate_history_entry_baseline_ordinary(std::uint32_t entry,
    std::uint32_t value_bits, std::uint32_t option,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateHistoryEffects& effects, CandidateHistoryBaselineComponents& components);

// Complete direct matrix dependencies:413F4620(23),413F4A00(201),41573520(98),
//41574990(82),415730C0(107). Call frames are acquired lazily at actual sites.
// Selection D8 DWORD/DC high24 remain incoming bytes until its final prepare
// call; DC alone becomes0. Exact scalar/packed SSE2 order, native raw wrapping
// integer branches, partial writes and live argument/frame reads are retained.
// Supported FP environment is nearest/even, masked exceptions and gradual
// underflow with strict SSE2 compilation. Full FP status/NaN payload identity,
// native SEH/cookies/unwind/ABI, cold TLS/opaque successors and actual runtime
// query/state/pose/CRT implementations are not supplied. Missing inputs fail
// where consumed; prior writes and actual call effects survive directly.
} // namespace fc
