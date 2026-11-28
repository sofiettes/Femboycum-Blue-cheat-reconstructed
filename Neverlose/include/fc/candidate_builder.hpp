#pragma once

#include "fc/candidate_constructor.hpp"
#include "fc/candidate_dispatch.hpp"
#include "fc/candidate_eligibility.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_history.hpp"
#include "fc/wrapper_instruction_operands.hpp"

namespace fc {

class UnsupportedCandidateBuilderPath final : public std::runtime_error {
public:
    explicit UnsupportedCandidateBuilderPath(const char* reason);
};

// Actual live POD storage, including the real dispatch descriptor subobject.
// Unsigned-byte access to its representation preserves aliases legally. Native
// alignment belongs to the supplied token; alignas16 here would round size toC0.
struct CandidateBuilderFrame {
    std::array<std::uint8_t,0x10> prefix;
    CandidateDispatchDescriptor dispatch;
    std::array<std::uint8_t,0x98> suffix;
};
static_assert(std::is_trivially_copyable_v<CandidateBuilderFrame> &&
    std::is_standard_layout_v<CandidateBuilderFrame>);
static_assert(sizeof(CandidateBuilderFrame)==0xB8 &&
    alignof(CandidateBuilderFrame)==alignof(CandidateDispatchDescriptor) &&
    offsetof(CandidateBuilderFrame,dispatch)==0x10);

struct CandidateBuilderWorkingFrame {
    std::uint32_t token;
    CandidateBuilderFrame& storage;
};
struct CandidateBuilderConstructorArguments {
    std::uint32_t token;
    std::span<std::uint8_t,28> bytes;
};

class CandidateBuilderEffects : public CandidateStorageEffects,public WrapperInstructionOperands {
public:
    // Pure required bindings. Supply actual seeded mutable storage and native
    // x86 tokens, never host-address truncation or guessed zero/reuse. The B8
    // frame token is16-aligned; its descriptor has its actual object lifetime.
    // Active frames and argument cells remain live through nested calls/jobs.
    virtual CandidateBuilderWorkingFrame working_frame(std::uint32_t arguments) = 0;
    virtual CandidateBuilderConstructorArguments constructor_arguments(
        std::uint32_t call_site,std::uint32_t ordinal,std::uint32_t parent_stack) = 0;
    virtual CandidateCollectionCallFrame pointer_insert_frame(
        std::uint32_t call_site,std::uint32_t parent_stack) = 0;
    // Effective CPUID-hook outputs EAX/EBX/ECX/EDX. Successful October22 setup
    // uses the pinned emulator's two brand leaves, whose XOR is43303F7B. Pure
    // explicit acquisition, with no current-host instruction execution/default.
    virtual std::array<std::uint32_t,4> cpuid_leaf(std::uint32_t leaf,
        std::uint32_t subleaf) = 0;
    // Actual named external calls; these may mutate valid aliases or throw.
    virtual std::uint32_t virtual_c(std::uint32_t receiver,
        std::uint32_t vtable,std::uint32_t index) = 0;
    virtual std::uint32_t call_41615f60(std::uint32_t entity) = 0;
    virtual std::uint32_t virtual90(std::uint32_t receiver,std::uint32_t vtable) = 0;
    virtual std::uint8_t call_41559570_al(std::uint32_t receiver) = 0;
};

struct CandidateBuilderComponents {
    CandidateEligibilityEffects& eligibility;
    CandidateConstructorEffects& constructor;
    CandidateConstructorComponents construction;
    CandidateDispatchBindings& dispatch_bindings;
    CandidateDispatchEffects& dispatch_effects;
};

// Wrapper-effective counterpart of the complete651-row raw41493C80 body.
// Source-derived successful October22 hook/resolution setup is required;
// removed page-checksum rejection is not a runtime input condition. The page
// reads and surviving local10=79A719 store remain, followed by forced success.
// Entity-query operand414940A3 is acquired at its surviving MOV, never replaced
// with the captured raw folded receiver. PEB acquisition through the eligibility
// component supplies the effective fake-page hook result at4149400E.
// Seven live DWORD arguments:
// scalarA,scalarB,reference,candidateDescriptor,pointerDescriptor,byteOrOutput,
// rawModeWord. The source owns every inline enumeration/guard/metadata/format/
// construction/dispatch/compaction decision and directly calls the real storage,
// baseline eligibility, unchanged record updater, pointer insertion, baseline
// constructor/collection/population and baseline dispatcher/worker bodies.
// Full EAX is returned: empty early paths0, final end-token high24 plus SETNE AL.
//
// Raw reads/stores resolve actual parent frame/arguments/nested-call arguments
// before external bindings. Components share consistent token/storage aliases;
// effects and baseline.operands describe consistent actual runtime bindings,
// without an eager identity/value check or a fallback between their providers.
// named calls retain earlier writes on failure. Descriptor cursor accesses are
// atomic while jobs may run; publication and lifetime obey the dispatch/pool
// contract, and all work joins before compaction. Actual effective CPUID/PEB,
// initialized TLS, index/length/header domains remain checked. Nested components
// receive this mandatory History bundle and required operand bindings. Named
// external worker/engine calls retain their own precise operative contracts;
// fast/marked/prefix fixtures alone do not establish complete gameplay acceptance.
// No native ABI/SEH/unwind/cold initializer, hardware discovery or live engine
// binding is fabricated. Incoming frame bytes require an explicit valid seed.
std::uint32_t build_candidates_return_bits_ordinary(std::uint32_t arguments,
    CandidateBuilderComponents components,CandidateBuilderEffects& effects,
    CandidateHistoryBaselineComponents& baseline);

} // namespace fc
