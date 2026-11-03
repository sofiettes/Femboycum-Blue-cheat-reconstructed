#pragma once

#include "fc/candidate_native_abi.hpp"
#include <cstdint>

namespace fc {
class CandidateEntryCollectionEffects;
class WrapperInstructionOperands;
struct CandidateContextGeneratorComponents;

// Actual named native calls only. Captured receiver/table/target and argument
// values precede this CALL's own return write. Each backend uses the issued
// context's checked shared storage and supplies its actual return snapshot.
class CandidateContextLookupNativeEffects {
public:
    virtual ~CandidateContextLookupNativeEffects() = default;
    virtual std::uint32_t entity_virtual0c_from_target(std::uint32_t receiver,
        std::uint32_t table, std::uint32_t target, std::uint32_t index,
        const CandidateNativePrimitiveCallContext&) = 0;
    virtual std::uint8_t actor_virtual278_al_from_target(std::uint32_t receiver,
        std::uint32_t table, std::uint32_t target,
        const CandidateNativePrimitiveCallContext&) = 0;
    virtual std::uint32_t actor_network_virtual28_from_target(std::uint32_t receiver,
        std::uint32_t table, std::uint32_t target,
        const CandidateNativePrimitiveCallContext&) = 0;
};

// Full selected lookup entry and GP/stack path. ECX and [entryESP+4] are actual
// caller state, with no typed overlays. Owns four saves, SUB10, all actual
// virtual CALLs, the real generator entry, closed cookie comparison, POPs and
// RET4. Current returned ESP/register data drives each subsequent instruction.
// Fixed-page SIMD integer reduction has no FP arithmetic; this route projects
// its exact loads and GP result, not a shared outgoing SIMD/condition state.
void find_candidate_history_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateEntryCollectionEffects&, CandidateContextLookupNativeEffects&,
    CandidateContextGeneratorComponents&, WrapperInstructionOperands&);
} // namespace fc
