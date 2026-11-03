#pragma once

#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_native_abi.hpp"

namespace fc {

class UnsupportedCandidateContextGeneratorPath final : public std::runtime_error {
public:
    explicit UnsupportedCandidateContextGeneratorPath(const char* reason);
};

// Only actual engine/resource/CRT calls remain external. Receiver, table and
// target are loaded at their actual sites. An implicit CALL-memory target is
// read after the preceding argument stores; an earlier explicit MOV retains
// its loaded target across later stores. Calls may mutate shared storage or
// throw. They must not
// substitute a history, movement, collision-policy or ownership result.
class CandidateContextGeneratorNativeDispatch;

// Invocation-local incoming CPU data for a named actual primitive. Metadata is
// captured after its source CALL store; no register or stack argument is read
// merely to marshal this C++ view. Do not retain it after the primitive returns.
class CandidateContextGeneratorPrimitiveEntry final {
public:
    const CandidateNativePrimitiveCallContext& native() const noexcept;
    const CandidateNativeDeferredWord& reg(CandidateNativeRegister) const;
    std::span<const std::uint8_t> stack_bytes(std::uint32_t token,
        std::uint32_t count) const;
    CandidateContextGeneratorPrimitiveEntry(
        const CandidateContextGeneratorPrimitiveEntry&) = delete;
    CandidateContextGeneratorPrimitiveEntry& operator=(
        const CandidateContextGeneratorPrimitiveEntry&) = delete;
    CandidateContextGeneratorPrimitiveEntry(CandidateContextGeneratorPrimitiveEntry&&) = delete;
    CandidateContextGeneratorPrimitiveEntry& operator=(CandidateContextGeneratorPrimitiveEntry&&) = delete;
private:
    friend class CandidateContextGeneratorNativeDispatch;
    CandidateContextGeneratorPrimitiveEntry(const CandidateNativeCallBoundary&,
        CandidateNativeAbiState&);
    CandidateNativePrimitiveCallContext native_;
    CandidateNativeAbiState& abi_;
    CandidateNativeDeferredWord eax_,ebx_,ecx_,edx_,esi_,edi_,ebp_,esp_;
};

class CandidateContextGeneratorCalls {
public:
    virtual ~CandidateContextGeneratorCalls() = default;
    // Native routes are explicit, with no fallback to a logical projection.
    virtual std::uint32_t allocate_41da7b7c_with_abi(const CandidateContextGeneratorPrimitiveEntry&);
    virtual void fill_4200cf20_with_abi(const CandidateContextGeneratorPrimitiveEntry&);
    virtual void copy_4200c9a0_with_abi(const CandidateContextGeneratorPrimitiveEntry&);
    virtual void dispose_41da7be5_with_abi(const CandidateContextGeneratorPrimitiveEntry&);
    virtual std::uint32_t entity_list_virtual0c_from_target_with_abi(const CandidateContextGeneratorPrimitiveEntry&,std::uint32_t table,std::uint32_t target);
    virtual std::uint32_t entity_list_virtual10_from_target_with_abi(const CandidateContextGeneratorPrimitiveEntry&,std::uint32_t table,std::uint32_t target);
    virtual std::uint8_t actor_virtual278_al_from_target_with_abi(const CandidateContextGeneratorPrimitiveEntry&,std::uint32_t table,std::uint32_t target);
    virtual std::uint32_t actor_index_virtual28_from_target_with_abi(const CandidateContextGeneratorPrimitiveEntry&,std::uint32_t table,std::uint32_t target);
    virtual std::uint32_t resource_virtual08_from_target_with_abi(const CandidateContextGeneratorPrimitiveEntry&,std::uint32_t table,std::uint32_t target);
    virtual void surface_virtual10_from_target_with_abi(const CandidateContextGeneratorPrimitiveEntry&,std::uint32_t table,std::uint32_t target);
    virtual void trace_virtual14_from_target_with_abi(const CandidateContextGeneratorPrimitiveEntry&,std::uint32_t table,std::uint32_t target);
    // Historical ST0->FSTP32 bits; does not assign native EAX.
    virtual std::uint32_t fmod_42031040_binary32_with_abi(const CandidateContextGeneratorPrimitiveEntry&);
    // Actual DWORD from each reached FS:[2C] load. Bind this Calls instance to
    // the containing invocation. Repeated sites consume their next occurrence;
    // no site cache, logical epoch result or later/current host-value fallback.
    virtual std::uint32_t tls_array_word_for_fs2c_load(std::uint32_t instruction);

    virtual std::uint32_t entity_list_virtual0c_from_target(
        std::uint32_t receiver, std::uint32_t table, std::uint32_t target,
        std::uint32_t index) = 0;
    virtual std::uint32_t entity_list_virtual10_from_target(
        std::uint32_t receiver, std::uint32_t table, std::uint32_t target,
        std::uint32_t handle) = 0;
    virtual std::uint8_t actor_virtual278_al_from_target(
        std::uint32_t receiver, std::uint32_t table, std::uint32_t target) = 0;
    virtual std::uint32_t actor_index_virtual28_from_target(
        std::uint32_t receiver, std::uint32_t table, std::uint32_t target) = 0;
    virtual std::uint32_t resource_virtual08_from_target(
        std::uint32_t receiver, std::uint32_t table, std::uint32_t target,
        std::uint32_t signed_index) = 0;
    virtual void surface_virtual10_from_target(std::uint32_t receiver,
        std::uint32_t table, std::uint32_t target, std::uint32_t signed_index,
        std::uint32_t word1, std::uint32_t word2, std::uint32_t word3,
        std::uint32_t word4) = 0;
    virtual void trace_virtual14_from_target(std::uint32_t receiver,
        std::uint32_t table, std::uint32_t target, std::uint32_t ray,
        std::uint32_t mask, std::uint32_t filter,
        std::uint32_t output) = 0;
    // Exact historical ST0->FSTP32 bits, with binary32 input widened only at
    // the native CVTSS2SD. No additional host double-rounding is introduced.
    virtual std::uint32_t fmod_42031040_binary32(double value,
        double modulus) = 0;
};

struct CandidateContextGeneratorComponents {
    CandidateContextGeneratorCalls& calls;
    CandidateEntryStateEffects& angles;
};

// Complete421-row41343200 plus its real growth, classifier, movement, trace
// and two lookup bodies. Existing105-row angle-vector source is called directly.
// Receiver is the actual enclosing context+CE0. Native stack(steps), RET4;
// the caller discards EAX. All arguments/spills/globals/objects resolve through
// the same exact raw storage. Only native stores initialize frame subranges.
// Growth and movement use already allocated argument cells at parentS0 and
// compensate native RET8/RET4 with SUBESP8/SUBESP4 respectively. Pure child-frame
// acquisition occurs lazily at each actual call and preserves these aliases.
void generate_candidate_context_history_baseline_ordinary(
    std::uint32_t receiver, std::uint32_t steps,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateEntryCollectionEffects& common,
    CandidateContextGeneratorComponents& components,
    WrapperInstructionOperands& operands);

// Complete37-row42026D1B. The high WORD is read before any conditional low-WORD
// read. Every EAX bit is defined:0 zero,1 infinity,2 NaN,FFFFFFFF normal finite,
// FFFFFFFE subnormal. This preserves raw return bits, not merely AX or a bool.
std::uint32_t candidate_context_float_classification_return_bits_ordinary(
    std::uint32_t value_pointer, CandidateStorageEffects& storage);

// Initialized property epochs and the original successful-wrapper spoof block
// are required only at their reached native sites. The movement graph retains
// null/non-player early returns; invalid vtable/index, cold init, divide faults,
// length/header failures and missing bindings are explicit unsupported paths
// after their completed prefix. Runtime operand cells have no captured-token
// fallback. Administrative ABI/SEH/cookie/fault/unwind/FPU-status parity and
// complete game/core integration are outside this logical source projection.
} // namespace fc

namespace fc {
void generate_candidate_context_history_with_abi_ordinary(
    const CandidateNativeCallBoundary&, std::uint32_t parent_stack_origin,
    CandidateNativeAbiState&, CandidateEntryCollectionEffects&,
    CandidateContextGeneratorComponents&, WrapperInstructionOperands&);
}
