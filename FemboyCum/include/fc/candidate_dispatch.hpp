#pragma once

#include "fc/point_worker.hpp"
#include <atomic>
#include <cstddef>
#include <type_traits>

namespace fc {

class UnsupportedCandidateDispatchPath final : public std::runtime_error {
public:
    explicit UnsupportedCandidateDispatchPath(const char* reason);
};

// An actual unsigned POD object owns the cursor cell used by atomic_ref. A raw
// byte array may not be reinterpreted as this type. Layout matches the observed
// four native DWORDs, with no native pointer/calling-convention adapter implied.
struct alignas(std::atomic_ref<std::uint32_t>::required_alignment) CandidateDispatchDescriptor {
    std::uint32_t callback;
    std::uint32_t context;
    std::uint32_t cursor;
    std::uint32_t end;
};
static_assert(std::is_standard_layout_v<CandidateDispatchDescriptor> &&
    std::is_trivially_copyable_v<CandidateDispatchDescriptor>);
static_assert(sizeof(CandidateDispatchDescriptor) == 16 &&
    offsetof(CandidateDispatchDescriptor, cursor) == 8 &&
    offsetof(CandidateDispatchDescriptor, end) == 12);
static_assert(std::atomic_ref<std::uint32_t>::is_always_lock_free);

struct CandidateDispatchWorkerInputs {
    const PointWorkerIncomingScratch& incoming;
    PointWorkerComponents components;
    PointWorkerEffects& effects;
};

class CandidateDispatchBindings {
public:
    virtual ~CandidateDispatchBindings() = default;
    // Pure live input/storage acquisition. Bindings must identify their actual
    // supplied x86 tokens consistently, preserve inputs, and diagnose missing
    // consumed storage. Worker dependencies are inputs, never a worker result.
    virtual std::span<const std::uint8_t, 16> context_bytes(std::uint32_t token) = 0;
    virtual CandidateResultRecord& candidate_record(std::uint32_t token) = 0;
    virtual CandidateDispatchWorkerInputs worker_inputs(std::uint32_t candidate,
        std::uint32_t context) = 0;
    virtual std::uint32_t descriptor_token(CandidateDispatchDescriptor& descriptor) = 0;
    // Actual incoming stack-handle backing after the stack-probe operation.
    // Its native base token is16-byte aligned.
    // Unwritten cells retain their supplied bytes; no initialized handle value
    // is inferred. It remains live through all submissions, joins and releases.
    virtual std::uint32_t stack_handle_base(std::uint32_t aligned_byte_count,
        std::uint32_t handle_count) = 0;
    virtual std::span<std::uint8_t, 4> handle_slot(std::uint32_t token) = 0;
};

// Authored binding of the actual helper ABI, not native task storage or a
// worker-policy callback. A pool retains a copy of this reference bundle until
// its job joins, then supplies the live task+10/+14 words when invoking claim.
// The native target and bound descriptor identity are checked at consumption;
// redirected/unproved targets or descriptors are explicit unsupported inputs.
// Construction/copy does not acquire any instruction operand values.
class CandidateDispatchBaselineClaim {
public:
    CandidateDispatchBaselineClaim(CandidateDispatchDescriptor& descriptor,
        CandidateDispatchBindings& bindings, WrapperInstructionOperands& operands,
        std::uint32_t descriptor_token) noexcept;
    void claim(std::uint32_t task_target, std::uint32_t task_context) const;
private:
    CandidateDispatchDescriptor& descriptor_;
    CandidateDispatchBindings& bindings_;
    WrapperInstructionOperands& operands_;
    std::uint32_t descriptor_token_;
};

class CandidateDispatchEffects {
public:
    virtual ~CandidateDispatchEffects() = default;
    // Pool/global and word reads are pure input acquisitions. Word writes are
    // the actual task stores; named callees may mutate valid shared state or
    // throw. Previous descriptor/task/handle/worker effects remain on failure.
    virtual std::uint32_t pool_global_425008fc() = 0;
    virtual std::uint32_t read_word(std::uint32_t object, std::uint32_t offset) = 0;
    virtual void write_word(std::uint32_t object, std::uint32_t offset, std::uint32_t value) = 0;
    virtual std::uint32_t pool_query_virtual1c(std::uint32_t pool, std::uint32_t vtable) = 0;
    virtual void stack_probe_41da7e70(std::uint32_t aligned_byte_count) = 0;
    virtual std::uint32_t allocate_41da7b7c(std::uint32_t byte_count) = 0;
    virtual void pool_submit_virtual50(std::uint32_t pool, std::uint32_t vtable,
        std::uint32_t task, std::span<std::uint8_t, 4> handle_output,
        std::uint32_t zero, std::uint32_t eight) = 0;
    // Same actual pool call with an explicit operative helper-ABI binding.
    // No native arguments, task bytes or scheduling policy are added. The pool
    // must retain a copy and consume actual task+10/+14 through claim(). A
    // submission may return before completion; its binding remains live through
    // the dispatcher's later normal joins. Missing support fails at submission;
    // it never delegates to the raw-reference submission method.
    virtual void pool_submit_baseline_virtual50(std::uint32_t pool,
        std::uint32_t vtable, std::uint32_t task,
        std::span<std::uint8_t, 4> handle_output, std::uint32_t zero,
        std::uint32_t eight, CandidateDispatchBaselineClaim claim);
    virtual void join_414ac330(std::uint32_t handle) = 0;
    virtual void release_virtual4(std::uint32_t handle, std::uint32_t vtable) = 0;
};

// Complete six-row414A2500 cdecl thunk. Context+C is read first, then its live
// XYZ and actual candidate/native inputs reach the real414A5530 implementation.
void evaluate_candidate_dispatch_thunk_ordinary(std::uint32_t candidate,
    std::uint32_t context, CandidateDispatchBindings& bindings);

// Complete33-row41496170 shared atomic claim loop. Cursor reads use atomic_ref
// and each fetch_add0x170 precedes any callback/binding failure. End is captured
// once, while callback/context are reloaded at each actual callback consumption.
void claim_candidate_dispatch_ordinary(CandidateDispatchDescriptor& descriptor,
    CandidateDispatchBindings& bindings);

// Complete141-row selected ordinary41494D80. Pool acquisition precedes initial
// atomic cursor exchange, then wrapped end publication precedes the pool query.
// Signed min(wrapped count-1,query) controls task creation. Actual task stores
// retain DWORD+4, backward submissions and forward join/fresh-read/release order.
// Actual pool operations may schedule the real claim helper; source invents no
// scheduling/thread-count policy. The supported callback is414A2500; another
// unproved callback is unsupported only when reached, never an ordinary miss.
//
// Descriptor has its actual lifetime/alignment. While any jobs run, all cursor
// accesses use atomic_ref; publication/lifetime of metadata and worker inputs
// must be synchronized by the supplied pool. Callback/context/end metadata are
// stable during concurrent execution. Valid finite nonwrapping record ranges
// and helper storage, thread-safe bindings/effects, and real join completion
// before return are required. Native zero-vtable/stack-fault/unwind paths are
// explicit unsupported dependencies; no cleanup is guessed after an exception.
void dispatch_candidates_ordinary(CandidateDispatchDescriptor& descriptor,
    std::uint32_t begin, std::uint32_t count, CandidateDispatchBindings& bindings,
    CandidateDispatchEffects& effects);

// Explicit wrapper-effective routes for the same unchanged dispatcher, claim
// and thunk bodies. Both main and scheduled claims invoke the actual operative
// worker with this required provider. Its methods are consumed only at the
// worker's surviving MOV sites; an early worker return needs no operand value.
// The baseline submission backend above is mandatory only when reached. Raw
// entry points remain separate reference projections and never select this
// route implicitly. Provider, descriptor, bindings and effects remain alive and
// thread-safe for every submitted job through actual join completion. Other
// worker dependencies retain their own explicit operative binding contracts.
void evaluate_candidate_dispatch_thunk_baseline_ordinary(std::uint32_t candidate,
    std::uint32_t context, CandidateDispatchBindings& bindings,
    WrapperInstructionOperands& operands);
void claim_candidate_dispatch_baseline_ordinary(CandidateDispatchDescriptor& descriptor,
    CandidateDispatchBindings& bindings, WrapperInstructionOperands& operands);
void dispatch_candidates_baseline_ordinary(CandidateDispatchDescriptor& descriptor,
    std::uint32_t begin, std::uint32_t count, CandidateDispatchBindings& bindings,
    CandidateDispatchEffects& effects, WrapperInstructionOperands& operands);

} // namespace fc
