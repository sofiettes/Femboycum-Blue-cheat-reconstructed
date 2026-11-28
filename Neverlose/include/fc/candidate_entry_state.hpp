#pragma once

#include "fc/candidate_entry_collection.hpp"
#include "fc/wrapper_instruction_operands.hpp"

namespace fc {

class CandidateNativeAbiState;
struct CandidateNativeCallBoundary;
struct CandidateNativePrimitiveCallContext;
class CandidateNativePrimitiveEntry;
class CandidateNativeLeafEffects;

class UnsupportedCandidateEntryStatePath final : public std::runtime_error {
public:
    explicit UnsupportedCandidateEntryStatePath(const char* reason);
};

// Separate from the common collection effects, avoiding a second common base.
// All methods are required inputs/actual calls. No captured-address, zero-frame
// or successful-processing fallback is inferred when a binding is missing.
class CandidateEntryStateEffects : public WrapperInstructionOperands {
public:
    // Explicit actual primitive routes for the complete native State entry.
    // New entry-aware calls never forward to legacy typed/context-only routes.
    virtual std::uint32_t actor_index_virtual28_from_target_with_native_entry(
        const CandidateNativePrimitiveEntry&, std::uint32_t, std::uint32_t) {
        throw std::runtime_error("missing native-entry actor-index call");
    }
    virtual void format_41bc0660_with_native_entry(const CandidateNativePrimitiveEntry&) {
        throw std::runtime_error("missing native-entry State formatter call");
    }
    virtual std::uint32_t sin_420338d0_binary32_with_native_entry(const CandidateNativePrimitiveEntry&) {
        throw std::runtime_error("missing native-entry sine call");
    }
    virtual std::uint32_t cos_42030390_binary32_with_native_entry(const CandidateNativePrimitiveEntry&) {
        throw std::runtime_error("missing native-entry cosine call");
    }
    virtual void index_error_41da8d0d_with_native_entry(const CandidateNativePrimitiveEntry&) {
        throw std::runtime_error("missing native-entry index error call");
    }
    // Actual target/table loaded by the caller. The processor loads its index
    // target before its following frame store; a backend must invoke that same
    // target rather than re-derive it from an actor that a store may change.
    virtual std::uint32_t actor_index_virtual28_from_target(
        std::uint32_t receiver, std::uint32_t vtable, std::uint32_t target) = 0;
    virtual std::uint32_t convar_integer_virtual34_from_target(
        std::uint32_t receiver, std::uint32_t vtable, std::uint32_t target) = 0;
    virtual std::uint8_t engine_virtual174_al_from_target(
        std::uint32_t receiver, std::uint32_t vtable, std::uint32_t target) = 0;
    // Exact historical ST0->FSTP32 result bits for the widened binary32 angle.
    virtual std::uint32_t sin_420338d0_binary32(double angle) = 0;
    virtual std::uint32_t cos_42030390_binary32(double angle) = 0;
    // Explicit actual CRT routes for joined ABI source. Backends use the
    // context's checked aliases; the legacy methods are not a fallback.
    // Returned DWORDs represent historical ST0->FSTP32 bits, not native EAX.
    virtual std::uint32_t sin_420338d0_binary32_with_abi(double,
        const CandidateNativePrimitiveCallContext&) {
        throw std::runtime_error("missing actual ABI-aware sine call");
    }
    virtual std::uint32_t cos_42030390_binary32_with_abi(double,
        const CandidateNativePrimitiveCallContext&) {
        throw std::runtime_error("missing actual ABI-aware cosine call");
    }
};

// Native client functions keep an original-stack argument base in EBX,
// independently of aligned EBP. This third required token is never guessed
// from the common frame. All three values resolve through the same raw storage.
struct CandidateEntryClientFrame {
    CandidateCollectionCallFrame native;
    std::uint32_t argument_base;
};

// Complete780-row41B65AC0 ordinary state construction. Output is exactly the
// accessed0x30-byte (48-byte) prefix: byte0 and4..2F are initialized;1..3 retain their input.
// Native stack(actor,timeBits,rawOptionDWORD), RET0C, EAX=output. Only the low
// optionbyte selects time. Diagnostics/TLS/property/frame reads and partial
// stores retain their actual order. No allocation/ownership policy is added.
//
// Wrapper baseline: common.peb_object() supplies the actual successful source
// PEB-spoof block token, not the host PEB. Surviving MOV immediate41B664BC uses
// extras.instruction_operand_word at that exact point for VEngineClient014;
// captured raw5325D3E8 is not a runtime fallback. Original wrapper NOPs remove
// the later interface fold. Cold TLS/opaque pointers fail explicitly at use.
std::uint32_t construct_candidate_entry_state_ordinary(std::uint32_t output,
    std::uint32_t actor, std::uint32_t time_bits, std::uint32_t raw_option,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateEntryCollectionEffects& common, CandidateEntryStateEffects& extras);

// Complete667-row41B6D170, including its real10-row suppression and105-row
// angle-vector helper. Native ECXactor/stack(matrixBank,mask,state), RET0C;
// EAX retains native EBX bits, though the preparation caller discards them.
// Inline SSE correction/mask/metadata policy calls the complete source-bound
// client math directly. There is no complete-bones/processing-result callback.
// Signed metadata count<257 includes nonpositive ordinary returns; the native
// index128 terminal exists only at its actual selected flagged-bank access.
std::uint32_t process_candidate_entry_matrices_return_bits_ordinary(
    std::uint32_t actor, std::uint32_t matrices, std::uint32_t mask,
    std::uint32_t state, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& storage, CandidateEntryCollectionEffects& common,
    CandidateEntryStateEffects& extras);

// Complete105-row41574070. Arguments and angle pointees remain live at native
// joins; output pointer tokens are captured before the six actual CRT calls.
void candidate_entry_angle_vectors_ordinary(std::uint32_t angles,
    std::uint32_t output0, std::uint32_t output1, std::uint32_t output2,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateEntryStateEffects& extras);

// Complete joined105-row41574070 entry from an issued source CALL. The caller
// owns its four actual argument stores and begin_call; this entry owns its
// prologue, shared arithmetic, six explicit actual CRT calls and actual POP/RET.
// Pure frame acquisition occurs after the known prologue writes. Incoming EBP
// is saved from ABI state; no formal EBP frame or typed argument overlay is
// invented. Current ESP stays independent of the later EBP angle pointer.
void candidate_entry_angle_vectors_with_abi_ordinary(
    const CandidateNativeCallBoundary& call, std::uint32_t parent_stack_origin,
    CandidateNativeAbiState& abi, CandidateEntryCollectionEffects& common,
    CandidateEntryStateEffects& extras);

// Complete source-bound client graph:107E7560(147),107E7780(487),
//107E73A0(107),101A72B0(7),101A4210(7), all literal arithmetic. Preferred VAs
// identify the proven legacy-file bodies, not current runtime addresses. The
// native wrapper/solver use plainRET; the internal basis helper uses RET8.
// Actual two signature cells+NOP joins bind the same unique clientRVA7E7560.
// Core caller derives argument_base=parentStack-14; nested solver uses-1C.
// Matrix basis/translation updates and failure prefixes retain literal order.
std::uint32_t adjust_candidate_entry_chain_return_bits_ordinary(
    std::uint32_t index0, std::uint32_t index1, std::uint32_t index2,
    std::uint32_t target_xyz, std::uint32_t matrices,
    CandidateEntryClientFrame frame, CandidateStorageEffects& storage,
    CandidateEntryCollectionEffects& common);

// Valid initialized consumed cells, exact live aliases/frame lifetimes, warm
// properties and supported native index domains are required. Earlier stores
// survive missing inputs/callee throws/terminal boundaries; no cleanup is
// invented. SSE2 nearest/even, masked exceptions, gradual underflow and strict
// compilation are required. Actual CRT/engine/format providers, native ABI,
// SEH/fault/unwind, full FP-status/NaN-payload parity and complete game/core
// integration remain outside this source projection.

// Actual per-occurrence FS:[2C] source data; subsequent pointer MOVs/CMP remain
// in the native body. No logical epoch or current-host TLS fallback.
class CandidateEntryStateNativeData {
public:
    virtual ~CandidateEntryStateNativeData() = default;
    virtual std::uint32_t tls_array_word_for_fs2c_load(std::uint32_t instruction) = 0;
};

// Complete native667-row processor and its recovered transitive source graph.
// The caller owns only actual argument stores and its issued CALL. This entry
// owns all source saves/alignment/FS0 data, nested calls, POPs and RET0C.
void process_candidate_entry_matrices_with_abi_ordinary(
    const CandidateNativeCallBoundary&, std::uint32_t parent_stack_origin,
    CandidateNativeAbiState&, CandidateEntryCollectionEffects&,
    CandidateEntryStateEffects&, CandidateNativeLeafEffects&,
    CandidateEntryStateNativeData&);

// Complete105-row native angle route using only the explicit entry-aware CRT
// methods above. The established context-only ABI route remains separate.
void candidate_entry_angle_vectors_with_native_entry_ordinary(
    const CandidateNativeCallBoundary&, std::uint32_t parent_stack_origin,
    CandidateNativeAbiState&, CandidateEntryCollectionEffects&,
    CandidateEntryStateEffects&);
} // namespace fc
