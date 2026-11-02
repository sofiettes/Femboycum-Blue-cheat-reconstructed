#pragma once

#include <cstdint>
#include <stdexcept>

namespace fc {

struct TargetFeedbackPointerVector {
    std::uint32_t begin{};
    std::uint32_t end{};
    std::uint32_t capacity{};
};

class UnsupportedTargetFeedbackCompactPath final : public std::runtime_error {
public:
    explicit UnsupportedTargetFeedbackCompactPath(const char* reason);
};

class TargetFeedbackCompactEffects {
public:
    virtual ~TargetFeedbackCompactEffects() = default;
    virtual std::uint32_t owner_base() = 0; //Actual424B1C98.
    // Actual414C3840: compact passes owner+target*68 (decimal68-byte/0x44),
    // zero-initialized output, current-entry context and a null optional-input
    // pointer. Other callers may pass a valid DWORD pointer for this input.
    // Its output contains ORIGINAL entry
    // tokens from that target slot's ring20/2C/30, preserving collector order.
    // Filtering/math/allocation belong to this named callee, not a fabricated
    // vector or invented successful predicate. A missing collector is unsupported.
    virtual void collect_414c3840(std::uint32_t slot, TargetFeedbackPointerVector& output,
        std::uint32_t context, std::uint32_t option) = 0;
    // Token-addressed immutable input acquisition, with DWORD addresses allowed
    // to wrap modulo32. Vector pointer cells and sequence/pair cells retain
    // identity; do not copy entries into unrelated synthesized records. Invalid
    // addresses or unavailable cells must raise unsupported at the affected read.
    virtual std::uint32_t read_word(std::uint32_t address) = 0;
    virtual std::uint8_t read_byte(std::uint32_t address) = 0;
    virtual void release_41da7be5(std::uint32_t allocation, std::uint32_t byte_size) = 0;
};

// Complete ordinary151-row413FE770 decision and normal vector release. The
// native other stack DWORD is unused. Returns raw DWORD, including entry30 for
// a marked first relevant entry; this is not a canonical Boolean interface.
// Inline policy preserves the initial relevant-entry search and three following
// scans, prefix stopping at the first enabled
// entry10!=1, state14 masks, pair-size8 special case and the third final match.
// The native normal cleanup checks capacity-begin>=1000 and allocation-header
// slack<20, with wrapped arithmetic and terminal42028CEF surfaced unsupported.
//
// Caller supplies valid finite vector traversal and stable token-addressed
// objects without concurrent mutation. Reads and owner acquisition preserve
// these inputs; actual collector/release calls may mutate external state or
// throw. No cleanup is guessed on an exception; normal release runs once before
// the return. Native allocator/fault/SEH/unwind behavior is not supplied.
// No caller-context fields are written inline: cache50/54 stores belong to
// proved callers413F88DB/E4 and413FECCF/D8. This bounded feedback consumer does
// not implement collection, pose construction or a complete opponent resolver.
std::uint32_t read_target_feedback_compact_ordinary(std::uint32_t context,
    std::uint32_t target, TargetFeedbackCompactEffects& effects);

} // namespace fc
