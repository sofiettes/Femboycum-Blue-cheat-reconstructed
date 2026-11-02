#pragma once

#include "fc/candidate_storage.hpp"

namespace fc {

class CandidatePrimitiveStorageEffects : public CandidateStorageEffects {
public:
    // Actual CRT calls. Bindings and allocator/copy/free behavior retain the
    // shared storage contract; these calls may mutate valid aliases or throw.
    virtual std::uint32_t allocate_aligned_41da7bac(std::uint32_t bytes,
        std::uint32_t alignment) = 0;
    virtual void fill_4200cf20(std::uint32_t destination, std::uint32_t value,
        std::uint32_t bytes) = 0;
};

// Complete 41342820 body with explicit external nonreturning error boundaries.
// descriptor is native ECX. requested_argument_token is the address of the
// FIRST stack-argument DWORD (post-prologue ESP+14), not a pointer-valued native
// argument or a copied requested count. Repeated loads use that same live cell.
// The adjacent second argument is an unused tag pointer: neither its DWORD nor
// its pointee is read, so no seed or synthesized tag value is required.
// No extra "already sufficient" or valid-vector guard is introduced.
// Normal EAX is the final raw capacity-end token; native cleanup is RET8.
std::uint32_t grow_candidate_primitive_storage_return_bits_ordinary(
    std::uint32_t descriptor, std::uint32_t requested_argument_token,
    CandidatePrimitiveStorageEffects& effects);

// Raw tokens use modulo32 arithmetic; descriptors, arguments and actual call
// inputs share live storage. Earlier stores/effects remain on any failure.
// Native pushes/control/register bytes, allocator bodies, faults, SEH/unwind
// and complete core/game integration remain outside this source projection.
} // namespace fc
