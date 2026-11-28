#include "fc/candidate_dispatch.hpp"
#include <bit>

namespace fc {
namespace {
using U = std::uint32_t;
std::int32_t signed_bits(U value) noexcept { return std::bit_cast<std::int32_t>(value); }
U word(std::span<const std::uint8_t> bytes, std::size_t offset) noexcept {
    return static_cast<U>(bytes[offset]) | (static_cast<U>(bytes[offset + 1]) << 8) |
        (static_cast<U>(bytes[offset + 2]) << 16) | (static_cast<U>(bytes[offset + 3]) << 24);
}
U load_cursor(CandidateDispatchDescriptor& descriptor) noexcept {
    return std::atomic_ref<U>{descriptor.cursor}.load(std::memory_order_relaxed);
}
void callback(CandidateDispatchDescriptor& descriptor, U record, CandidateDispatchBindings& bindings,
    WrapperInstructionOperands* operands) {
    const auto context = descriptor.context;
    const auto target = descriptor.callback;
    if (target != 0x414A2500u)
        throw UnsupportedCandidateDispatchPath("candidate dispatcher reaches an unproved callback");
    if (operands) evaluate_candidate_dispatch_thunk_baseline_ordinary(record, context, bindings, *operands);
    else evaluate_candidate_dispatch_thunk_ordinary(record, context, bindings);
}
void consume(CandidateDispatchDescriptor& descriptor, CandidateDispatchBindings& bindings,
    WrapperInstructionOperands* operands) {
    const auto initial = load_cursor(descriptor);
    const auto end = descriptor.end;
    if (end <= initial) return;
    U previous;
    do {
        previous = std::atomic_ref<U>{descriptor.cursor}.fetch_add(0x170u, std::memory_order_seq_cst);
        auto claimed_end = previous + 0x170u;
        if (claimed_end >= end) claimed_end = end;
        if (claimed_end > previous) {
            do {
                callback(descriptor, previous, bindings, operands);
                previous += 0x170u;
            } while (previous < claimed_end);
        }
    } while (previous < end);
}
void evaluate(U candidate_token, U context_token, CandidateDispatchBindings& bindings,
    WrapperInstructionOperands* operands) {
    const auto context = bindings.context_bytes(context_token);
    const auto timing = word(context, 0xC);
    auto& candidate = bindings.candidate_record(candidate_token);
    auto inputs = bindings.worker_inputs(candidate_token, context_token);
    if (operands) calculate_candidate_worker_baseline_ordinary(candidate, context.first<12>(), timing,
        inputs.incoming, inputs.components, inputs.effects, *operands);
    else calculate_candidate_worker_ordinary(candidate, context.first<12>(), timing,
        inputs.incoming, inputs.components, inputs.effects);
}
void dispatch(CandidateDispatchDescriptor& descriptor, U begin, U count,
    CandidateDispatchBindings& bindings, CandidateDispatchEffects& effects,
    WrapperInstructionOperands* operands) {
    const auto pool = effects.pool_global_425008fc();
    (void)std::atomic_ref<U>{descriptor.cursor}.exchange(begin, std::memory_order_seq_cst);
    descriptor.end = begin + count * 0x170u;
    const auto vtable = effects.read_word(pool, 0);
    if (vtable == 0)
        throw UnsupportedCandidateDispatchPath("candidate dispatcher enters the zero pool-vtable opaque path");
    const auto query = effects.pool_query_virtual1c(pool, vtable);
    auto helpers = count - 1u;
    if (signed_bits(helpers) >= signed_bits(query)) helpers = query;
    if (signed_bits(helpers) <= 0) { consume(descriptor, bindings, operands); return; }

    const auto allocation_bytes = (helpers * 4u + 15u) & 0xFFFFFFF0u;
    effects.stack_probe_41da7e70(allocation_bytes);
    const auto handles = bindings.stack_handle_base(allocation_bytes, helpers);
    auto position = handles + helpers * 4u - 4u;
    for (auto remaining = helpers; remaining != 0; --remaining) {
        const auto task = effects.allocate_41da7b7c(0x18);
        effects.write_word(task, 0, 0x42078214u);
        effects.write_word(task, 8, 0x42078118u);
        effects.write_word(task, 0xC, 1);
        effects.write_word(task, 0x10, 0x41496170u);
        const auto descriptor_token = bindings.descriptor_token(descriptor);
        effects.write_word(task, 0x14, descriptor_token);
        const auto live_vtable = effects.read_word(pool, 0);
        if (live_vtable == 0)
            throw UnsupportedCandidateDispatchPath("candidate dispatcher reaches a zero submission-vtable opaque path");
        const auto handle = bindings.handle_slot(position);
        if (operands) effects.pool_submit_baseline_virtual50(pool, live_vtable, task, handle, 0, 8,
            CandidateDispatchBaselineClaim{descriptor, bindings, *operands, descriptor_token});
        else effects.pool_submit_virtual50(pool, live_vtable, task, handle, 0, 8);
        position -= 4u;
    }
    consume(descriptor, bindings, operands);
    for (U index = 0; index != helpers; ++index) {
        const auto cell = handles + index * 4u;
        const auto handle = word(bindings.handle_slot(cell), 0);
        effects.join_414ac330(handle);
        const auto live_handle = word(bindings.handle_slot(cell), 0);
        const auto handle_vtable = effects.read_word(live_handle, 0);
        effects.release_virtual4(live_handle, handle_vtable);
    }
}
} // namespace

UnsupportedCandidateDispatchPath::UnsupportedCandidateDispatchPath(const char* reason) : std::runtime_error(reason) {}

CandidateDispatchBaselineClaim::CandidateDispatchBaselineClaim(CandidateDispatchDescriptor& descriptor,
    CandidateDispatchBindings& bindings, WrapperInstructionOperands& operands, U descriptor_token) noexcept
    : descriptor_(descriptor), bindings_(bindings), operands_(operands), descriptor_token_(descriptor_token) {}

void CandidateDispatchBaselineClaim::claim(U target, U context) const {
    if (target != 0x41496170u || context != descriptor_token_)
        throw UnsupportedCandidateDispatchPath("baseline helper task target or descriptor binding is unsupported");
    claim_candidate_dispatch_baseline_ordinary(descriptor_, bindings_, operands_);
}

void CandidateDispatchEffects::pool_submit_baseline_virtual50(U, U, U,
    std::span<std::uint8_t, 4>, U, U, CandidateDispatchBaselineClaim) {
    throw UnsupportedCandidateDispatchPath("missing operative pool submission backend");
}

void evaluate_candidate_dispatch_thunk_ordinary(U candidate, U context, CandidateDispatchBindings& bindings) {
    evaluate(candidate, context, bindings, nullptr);
}
void evaluate_candidate_dispatch_thunk_baseline_ordinary(U candidate, U context,
    CandidateDispatchBindings& bindings, WrapperInstructionOperands& operands) {
    evaluate(candidate, context, bindings, &operands);
}
void claim_candidate_dispatch_ordinary(CandidateDispatchDescriptor& descriptor, CandidateDispatchBindings& bindings) {
    consume(descriptor, bindings, nullptr);
}
void claim_candidate_dispatch_baseline_ordinary(CandidateDispatchDescriptor& descriptor,
    CandidateDispatchBindings& bindings, WrapperInstructionOperands& operands) {
    consume(descriptor, bindings, &operands);
}
void dispatch_candidates_ordinary(CandidateDispatchDescriptor& descriptor, U begin, U count,
    CandidateDispatchBindings& bindings, CandidateDispatchEffects& effects) {
    dispatch(descriptor, begin, count, bindings, effects, nullptr);
}
void dispatch_candidates_baseline_ordinary(CandidateDispatchDescriptor& descriptor, U begin, U count,
    CandidateDispatchBindings& bindings, CandidateDispatchEffects& effects, WrapperInstructionOperands& operands) {
    dispatch(descriptor, begin, count, bindings, effects, &operands);
}

} // namespace fc
