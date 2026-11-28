#pragma once

#include "fc/candidate_storage.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <cstdint>
#include <stdexcept>

namespace fc {

class UnsupportedCandidateEntryCollectionPath final : public std::runtime_error {
public:
    explicit UnsupportedCandidateEntryCollectionPath(const char* reason);
};

// Actual32-bit frame tokens, without host-address truncation. stack_base is ESP
// after the native prologue/alignment/allocation; frame_pointer is native EBP
// where the body uses it. All consumed arguments/spills resolve through the same
// exact CandidateStorageEffects binding as objects/globals. Incoming unknown
// bytes remain supplied bytes; only native stores initialize their subranges.
struct CandidateCollectionCallFrame {
    std::uint32_t stack_base;
    std::uint32_t frame_pointer;
};

class CandidateHistoryEffects;
struct CandidateHistoryBaselineComponents;

class CandidateEntryCollectionEffects {
public:
    virtual ~CandidateEntryCollectionEffects() = default;
    // Pure lazy binding at the actual native call site. Simultaneously active
    // frames have their native distinct storage; retained pointers and repeated
    // call-site aliases retain their actual identity/lifetime. This supplies
    // storage, not a callee result, policy decision or zero-initialized frame.
    virtual CandidateCollectionCallFrame frame_for_call(std::uint32_t callee,
        std::uint32_t call_site, std::uint32_t parent_stack) = 0;
    virtual std::uint32_t thread_epoch(std::uint32_t tls_index) = 0;
    virtual std::uint32_t peb_object() = 0;

    virtual std::uint32_t actor_index_virtual28(std::uint32_t receiver) = 0;
    virtual std::uint32_t integer_virtual34(std::uint32_t receiver) = 0;
    // Historical caller FSTP32 result, no extra host double-rounding.
    virtual std::uint32_t float_virtual30_return_bits(std::uint32_t receiver) = 0;
    virtual std::uint32_t context_41343b20(std::uint32_t index) = 0;
    virtual std::uint32_t history_index_413341e0(std::uint32_t delta,
        std::uint32_t word4) = 0;
    virtual std::uint32_t history_4135f0e0(std::uint32_t context,
        std::uint32_t index) = 0;
    virtual std::uint32_t fallback_414f2d80_eax() = 0;
    virtual void format_41bc0660(std::uint32_t format,
        std::uint32_t studio_header, std::uint32_t table,
        std::uint32_t property) = 0;
    virtual void fill_4200cf20(std::uint32_t destination,
        std::uint8_t value, std::uint32_t bytes) = 0;
};

// Complete ordinary14-body collection/filter/vector cluster (1,862 IDA rows).
// Typed arguments are overlaid into their actual native argument cells before
// body policy; callbacks may mutate those same cells. Administrative ABI/SEH/
// cookie scaffolding is excluded, while every observable data spill remains
// live. Bodies call each other, real population fast/window/entry-gate helpers,
// and real candidate_history selection directly; no successful collection,
// filtering or history-policy callback substitutes those bodies.
std::uint32_t collect_candidate_entries_ordinary(std::uint32_t output,
    std::uint32_t actor, std::uint8_t mode, std::uint32_t local_b,
    std::uint32_t local_a, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& storage, CandidateEntryCollectionEffects& effects,
    CandidateHistoryEffects& history); //414B4220, EAX=output, cdecl5/plainRET.
std::uint32_t collect_candidate_entries_fast_return_bits_ordinary(
    std::uint32_t output, std::uint32_t actor, std::uint32_t local_a,
    std::uint32_t local_b, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& storage, CandidateEntryCollectionEffects& effects,
    CandidateHistoryEffects& history); //4149F8D0, fullEBX/EAX retained.
std::uint32_t collect_candidate_entries_window_ordinary(std::uint32_t output,
    std::uint32_t actor, std::uint32_t window_bits, std::uint32_t local_b,
    std::uint32_t local_a, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& storage, CandidateEntryCollectionEffects& effects); //414A5310.
std::uint32_t filter_candidate_entries_special_ordinary(std::uint32_t output,
    std::uint32_t input, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& storage, CandidateEntryCollectionEffects& effects); //41494A40.
std::uint32_t filter_candidate_entries_ordinary(std::uint32_t output,
    std::uint32_t input, std::uint32_t actor, std::uint32_t window_bits,
    std::uint32_t local_a, std::uint32_t local_b, std::uint8_t mode,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateEntryCollectionEffects& effects); //414AB700.
void collect_candidate_entries_fallback_ordinary(std::uint32_t output,
    std::uint32_t actor, std::uint32_t unused_word, std::uint32_t local_b,
    std::uint32_t local_a, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& storage, CandidateEntryCollectionEffects& effects,
    CandidateHistoryEffects& history); //41496430, caller discards EAX.
std::uint32_t candidate_history_flag_gate_return_bits_ordinary(
    std::uint32_t slot, CandidateStorageEffects& storage); //413FE710.
std::uint32_t candidate_fallback_predicate_return_bits_ordinary(
    std::uint32_t slot, std::uint32_t local_a, std::uint32_t local_b,
    std::uint32_t incoming_eax, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& storage, CandidateEntryCollectionEffects& effects); //414961E0.
std::uint32_t resize_candidate_entry_pointer_storage_ordinary(
    std::uint32_t descriptor, std::uint32_t desired_count,
    std::uint32_t unused_byte_pointer, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& storage, CandidateEntryCollectionEffects& effects); //414AE530.
std::uint32_t insert_candidate_entry_pointer_ordinary(std::uint32_t descriptor,
    std::uint32_t position, std::uint32_t source_word_pointer,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage); //412F0F50.
std::uint32_t append_candidate_entry_pointer_ordinary(std::uint32_t descriptor,
    std::uint32_t source_word_pointer, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& storage, CandidateEntryCollectionEffects& effects); //41335240.
std::uint32_t candidate_entry_geometry_ordinary(std::uint32_t entry,
    std::uint32_t selector, std::uint32_t option,
    CandidateStorageEffects& storage); //413F45C0.
std::uint32_t candidate_interval_condition_return_bits_ordinary(
    CandidateStorageEffects& storage); //414F21D0.
std::uint32_t candidate_history_time_condition_return_bits_ordinary(
    CandidateStorageEffects& storage, CandidateEntryCollectionEffects& effects); //41B6CF80.

// Addressed adapter into the actual recovered120-row population-window body.
// Nullable token0 projects each native pointer. A/B reads and output stores
// occur at that controller's exact joins, including mutations by virtual30.
bool candidate_collection_population_window_ordinary(std::uint32_t context,
    std::uint32_t time_bits, std::uint32_t window_bits,
    std::uint32_t output_byte_pointer, std::uint32_t local_b_pointer,
    std::uint32_t local_a_pointer, CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateEntryCollectionEffects& effects);

// Same addressed argument/scratch projection, calling the October22 successful-
// wrapper population window. The required runtime operand is consumed by that
// actual body at41400CDE, after its retained fake-page reads. Fast exits do not
// consume it; a missing used binding fails without a captured-token fallback.
// This additive adapter does not change the collector's other child routes.
bool candidate_collection_population_window_baseline_ordinary(std::uint32_t context,
    std::uint32_t time_bits, std::uint32_t window_bits,
    std::uint32_t output_byte_pointer, std::uint32_t local_b_pointer,
    std::uint32_t local_a_pointer, CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateEntryCollectionEffects& effects, WrapperInstructionOperands& operands);

// October22 successful-wrapper routes through the same complete collection
// bodies. Every reached population-window and history-selection call uses its
// real baseline controller with these required inputs. Unaffected inline,
// vector, leaf, fast-gate and special-filter policy stays shared. Raw entries
// above remain separate references; no reached baseline call falls back to a
// raw runtime token or a whole-policy effect. Inputs are consumed only when
// native control reaches the relevant actual call or operand.
std::uint32_t collect_candidate_entries_baseline_ordinary(std::uint32_t output,
    std::uint32_t actor, std::uint8_t mode, std::uint32_t local_b,
    std::uint32_t local_a, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& storage, CandidateEntryCollectionEffects& effects,
    CandidateHistoryEffects& history, CandidateHistoryBaselineComponents& components);
std::uint32_t collect_candidate_entries_fast_return_bits_baseline_ordinary(
    std::uint32_t output, std::uint32_t actor, std::uint32_t local_a,
    std::uint32_t local_b, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& storage, CandidateEntryCollectionEffects& effects,
    CandidateHistoryEffects& history, CandidateHistoryBaselineComponents& components);
void collect_candidate_entries_fallback_baseline_ordinary(std::uint32_t output,
    std::uint32_t actor, std::uint32_t unused_word, std::uint32_t local_b,
    std::uint32_t local_a, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& storage, CandidateEntryCollectionEffects& effects,
    CandidateHistoryEffects& history, CandidateHistoryBaselineComponents& components);
std::uint32_t collect_candidate_entries_window_baseline_ordinary(std::uint32_t output,
    std::uint32_t actor, std::uint32_t window_bits, std::uint32_t local_b,
    std::uint32_t local_a, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& storage, CandidateEntryCollectionEffects& effects,
    WrapperInstructionOperands& operands);
std::uint32_t filter_candidate_entries_baseline_ordinary(std::uint32_t output,
    std::uint32_t input, std::uint32_t actor, std::uint32_t window_bits,
    std::uint32_t local_a, std::uint32_t local_b, std::uint8_t mode,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateEntryCollectionEffects& effects, WrapperInstructionOperands& operands);
std::uint32_t candidate_fallback_predicate_return_bits_baseline_ordinary(
    std::uint32_t slot, std::uint32_t local_a, std::uint32_t local_b,
    std::uint32_t incoming_eax, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& storage, CandidateEntryCollectionEffects& effects,
    WrapperInstructionOperands& operands);

// Valid native-sized frames/storage, initialized consumed inputs, supported
// TLS/index/PEB/local-pointer domains and successful actual runtime contracts
// are required. Length/header/TLS/opaque successors fail explicitly at use;
// prior stores/calls survive failure. No guessed exception cleanup, complete
// FPU status/NaN-payload parity, native ABI/SEH or live engine binding supplied.
} // namespace fc
