#pragma once

#include "fc/candidate_result.hpp"
#include "fc/target_selection_helpers.hpp"
#include <array>
#include <cstdint>
#include <span>
#include <stdexcept>

namespace fc {

class UnsupportedTargetSelectionPath final : public std::runtime_error {
public:
    explicit UnsupportedTargetSelectionPath(const char* reason);
};

// Native descriptor DWORD0/DWORD4 are x86 candidate begin/end tokens. A live
// byte view permits actual helper writes and aliases with supplied record data.
using TargetSelectionDescriptor = std::array<std::uint8_t, 8>;
using TargetSelectionDescriptorView = std::span<std::uint8_t, 8>;

class TargetSelectionEffects : public TargetSelectionHelperInputs {
public:
    virtual ~TargetSelectionEffects() = default;
    // Pure input acquisition: consistent token identity, valid live storage,
    // no input/FP-control mutation and no concurrent writes. Missing cells or
    // bindings throw when consumed. Global arguments are original addresses.
    virtual CandidateResultRecord& candidate_for_token(std::uint32_t token) = 0;
    virtual std::uint32_t global_word(std::uint32_t address) override = 0;
    virtual std::uint8_t global_byte(std::uint32_t address) = 0;
    virtual std::uint32_t read_word(std::uint32_t object, std::uint32_t offset) override = 0;
    virtual std::uint8_t read_byte(std::uint32_t object, std::uint32_t offset) override = 0;
    virtual std::uint32_t thread_epoch(std::uint32_t tls_index) = 0;
    // Defaults execute the complete recovered helpers using the raw inputs
    // above, consuming only their native AL. Explicit callee adapters may
    // mutate live backing inputs or throw; the selector preserves that order.
    virtual std::uint8_t qualify_414b4d50(std::uint32_t receiver,
        std::uint32_t target_index, std::uint32_t scalar_word50);
    virtual std::uint8_t entry_gate_413f6d50(std::uint32_t entry);
};

// Complete supported ordinary41477AF0. Preserves its raw count arithmetic,
// cached first traversal, C8/C9 writes, fresh second descriptor, literal ranking
// chain and returned x86 token. A single0x170-byte record returns its begin
// token before any global/record acquisition. Field meanings remain opaque.
// Empty/invalid-count terminal calls, index>=65 and TLS initialization remain
// explicit unsupported boundaries; no default winner or cleanup is invented.
// Candidate tokens must identify valid0x170-byte records at the consumed cells.
// SSE2 nearest/even, masked exceptions, gradual underflow and strict compilation
// are required. Native pointer ABI/faults/SEH, live input acquisition, full FP
// status/NaN-payload parity and live gameplay integration are outside this API.
std::uint32_t select_target_ordinary(TargetSelectionDescriptorView descriptor,
    TargetSelectionEffects& effects);

} // namespace fc
