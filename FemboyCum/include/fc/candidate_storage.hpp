#pragma once

#include <cstdint>
#include <cstring>
#include <limits>
#include <span>
#include <stdexcept>

namespace fc {

class UnsupportedCandidateStoragePath final : public std::runtime_error {
public:
    explicit UnsupportedCandidateStoragePath(const char* reason);
};

class CandidateStorageEffects {
public:
    virtual ~CandidateStorageEffects() = default;
    // Pure exact storage acquisition. The returned span has exactly byte_count
    // bytes at the supplied x86 token; overlapping token ranges resolve to the
    // same live bytes. No host pointer truncation or copied pointee is allowed.
    // Undefined/disposed storage raises unsupported when consumed. Bindings do
    // not mutate inputs; actual calls below may mutate valid aliased storage or
    // throw. A view remains valid until its allocation is disposed; controllers
    // retain raw tokens/loaded values, not views, across those actual calls.
    virtual std::span<std::uint8_t> bind_bytes(std::uint32_t token,
        std::uint32_t byte_count) = 0;
    // Directional loads and completed writes of already captured bytes.
    // Zero extent consumes no backing/input. Write-only stores do not read
    // previous destination bytes. Inline defaults add no project link input.
    virtual std::span<const std::uint8_t> read_bytes(std::uint32_t token,
        std::uint32_t byte_count) {
        if (byte_count == 0) return {};
        const auto bytes = bind_bytes(token, byte_count);
        if (bytes.size() != byte_count)
            throw std::runtime_error("storage read binding has the wrong extent");
        return bytes;
    }
    virtual void write_bytes(std::uint32_t token,
        std::span<const std::uint8_t> captured_bytes) {
        if (captured_bytes.empty()) return;
        if (captured_bytes.size() > std::numeric_limits<std::uint32_t>::max())
            throw std::runtime_error("storage write extent exceeds a native DWORD");
        const auto bytes = bind_bytes(token, static_cast<std::uint32_t>(captured_bytes.size()));
        if (bytes.size() != captured_bytes.size())
            throw std::runtime_error("storage write binding has the wrong extent");
        std::memmove(bytes.data(), captured_bytes.data(), bytes.size());
    }
    virtual std::uint32_t allocate_41da7b7c(std::uint32_t bytes) = 0;
    virtual void copy_4200c9a0(std::uint32_t destination, std::uint32_t source,
        std::uint32_t bytes) = 0;
    virtual void dispose_41da7be5(std::uint32_t allocation, std::uint32_t bytes) = 0;
    virtual void dispose_aligned_41da7bf3(std::uint32_t allocation,
        std::uint32_t bytes, std::uint32_t alignment) = 0;
};

// Complete ordinary ownership bodies. Addresses are raw32 tokens, including
// descriptor/request-pointer arguments and all wrap arithmetic. Source owns the
// actual load/store order, conditional result copies, nine vector descriptors,
// null-begin retention, self/overlapping moves and allocation publication.
// Only the actual allocator/copy/free calls remain external effects.
void destroy_candidate_nested_storage_ordinary(std::uint32_t object,
    CandidateStorageEffects& effects); //4148EB00, relative vectors24/18/C/0.
std::uint32_t move_candidate_nested_storage_ordinary(std::uint32_t destination,
    std::uint32_t source, CandidateStorageEffects& effects); //4149DE20.
void destroy_candidate_storage_ordinary(std::uint32_t candidate,
    CandidateStorageEffects& effects); //4149E5F0, nested13C then128..F8.
std::uint32_t move_candidate_storage_ordinary(std::uint32_t destination,
    std::uint32_t source, CandidateStorageEffects& effects); //414950C0 assignment.
std::uint32_t construct_candidate_storage_move_ordinary(std::uint32_t destination,
    std::uint32_t source, CandidateStorageEffects& effects); //4148E5A0 construction.

// These are the complete reserve bodies themselves, so no invented "already
// sufficient" check is added. The requested DWORD is reread at its native join.
// The normal EAX return is the final raw capacity token. The candidate routine
// calls the real move constructor and destructor above; no ownership callback
// substitutes those policies. Descriptor publication is begin, end, capacity.
std::uint32_t reserve_candidate_storage_ordinary(std::uint32_t descriptor,
    std::uint32_t requested_count_pointer, CandidateStorageEffects& effects); //414AE650.
std::uint32_t reserve_candidate_pointer_storage_ordinary(std::uint32_t descriptor,
    std::uint32_t requested_count_pointer, CandidateStorageEffects& effects); //4149EC50.

// Valid live raw storage and successful actual allocation/copy/free contracts
// are required. Length and allocator-header failures are explicit nonreturning
// unsupported paths. Earlier stores/effects remain on any failure; no guessed
// native unwind cleanup is supplied. Native ABI/faults/SEH/allocator bodies and
// complete core/game integration remain outside this source projection.
} // namespace fc
