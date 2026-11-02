#pragma once

#include "fc/target_feedback_compact.hpp"

namespace fc {

class UnsupportedTargetFeedbackCollectionPath final : public std::runtime_error {
public:
    explicit UnsupportedTargetFeedbackCollectionPath(const char* reason);
};

// Actual primitive/global/math dependencies of414C3840. Token additions wrap
// modulo32; source entries retain their ring identity. Missing inputs raise
// unsupported when consumed. Reads preserve inputs; actual math/growth calls
// may throw, retaining all preceding vector/memory writes. FP controls remain
// fixed by the caller. No game attachment, pointer discovery or allocator is
// provided. All historical ST0 returns below are narrowed directly to binary32.
class TargetFeedbackCollectionEffects {
public:
    virtual ~TargetFeedbackCollectionEffects() = default;
    virtual std::uint32_t local_actor() = 0; // *[424AFD68].
    virtual std::uint32_t origin_offset() = 0; // Initialized424F4B24/TLS.
    virtual std::uint32_t read_word(std::uint32_t address) = 0;
    virtual std::uint8_t read_byte(std::uint32_t address) = 0;
    virtual void write_word(std::uint32_t address, std::uint32_t value) = 0;
    virtual std::uint32_t atan2_return_bits(double y, double x) = 0; //4202F7D0.
    virtual std::uint16_t classify_float_bits(std::uint32_t value) = 0; //42026D1B AX.
    virtual std::uint32_t fmod_return_bits(double value, double modulus) = 0; //42031040.
    // Actual412F0F50: ECX is the output descriptor, stack(position, &entry).
    // Called only at end==capacity. This method supplies actual vector growth,
    // not filtering or an invented successful append. Native callee/allocator
    // partial writes remain its contract. entry is the real caller scratch cell.
    virtual void grow_pointer_vector_412f0f50(TargetFeedbackPointerVector& output,
        std::uint32_t position, std::uint32_t& entry) = 0;
};

// Complete supported ordinary682-row414C3840 collector. Receives an already
// selected target slot; callers compute owner+target*68decimal (0x44). Resets
// only a nonempty output end, preserves capacity/storage, computes the actual
// angular inputs and walks original ring pointers in order. All flag, angle,
// optional-input and fallback filtering is implemented inline. No sorting or
// replacement records are supplied. optional_input is a nullable DWORD pointer.
// The native ring descriptor/start/count snapshots and per-entry fresh flags
// are preserved, including raw-byte equality with individual current flag bits.
//
// Supported domain: initialized TLS, local actor null or above0x3FFFF, valid
// finite ring traversal and distinct output/input storage without concurrent
// mutation. Caller math implementations must match the named native contracts.
// SSE2 nearest/even, masked exceptions, gradual underflow and strict compilation
// are required. Full FP-status/NaN-payload, initializer, fault/SEH/unwind and live
// resolver parity remain unproved. A thrown call does not invent cleanup.
void collect_target_feedback_ordinary(std::uint32_t slot,
    TargetFeedbackPointerVector& output, std::uint32_t current_entry,
    std::uint32_t optional_input, TargetFeedbackCollectionEffects& effects);

} // namespace fc
