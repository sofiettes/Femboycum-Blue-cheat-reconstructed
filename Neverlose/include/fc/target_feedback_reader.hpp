#pragma once

#include "fc/target_feedback_compact.hpp"
#include <optional>

namespace fc {

class UnsupportedTargetFeedbackReaderPath final : public std::runtime_error {
public:
    explicit UnsupportedTargetFeedbackReaderPath(const char* reason);
};

struct TargetFeedbackQueryResult {
    std::uint8_t result_al{};
    // Receiver5325D3E8/virtual20 writes caller scratch; only this byte13C of
    // that output is read, and only for nonzero AL. Missing consumed output is
    // unsupported, rather than an invented initially zero scratch cell.
    std::optional<std::uint8_t> output_flag;
};

struct TargetFeedbackWordSource {
    bool from_address{};
    std::uint32_t value{}; //Either actual source address, or caller-local DWORD.
};

class TargetFeedbackReaderEffects : public TargetFeedbackCompactEffects {
public:
    // The inherited actual collector also receives entry+48 as its optional
    // third pointer on the reader's selected-current path; compact and fallback
    // invocations pass0. Preserve that pointer token rather than normalizing it.
    virtual void write_word(std::uint32_t address, std::uint32_t value) = 0;
    virtual std::uint32_t peb_object() = 0; //Actual FS30.
    virtual std::int32_t tls_epoch() = 0; //Actual current-thread TLS DWORD8.
    virtual TargetFeedbackQueryResult query_virtual20(std::uint32_t receiver,
        std::uint32_t target) = 0;
    virtual std::uint8_t gate_41b71c70() = 0;
    virtual std::uint32_t selection_41348a60(std::uint32_t object,
        std::uint32_t angle74_bits, std::uint32_t angle78_bits) = 0;
    virtual std::uint32_t context_41343b20(std::uint32_t target) = 0;
    virtual std::uint8_t predicate_413353e0(std::uint32_t context,
        std::uint32_t object) = 0;
    virtual std::uint32_t entity_413130e0(std::uint32_t property_address) = 0;
    virtual void update_413fd8f0(std::uint32_t entry, std::uint32_t object,
        std::uint32_t entity, std::uint32_t worker) = 0;

    // Actual named CRT boundaries; returns are AX or historical ST0 after the
    // native caller's FSTP binary32. No standard-library/default math fallback.
    virtual std::uint16_t classify_float_bits(std::uint32_t bits) = 0; //42026D1B.
    virtual std::uint32_t fmod_return_bits(double value, double modulus) = 0; //42031040.
    virtual std::uint32_t atan2_return_bits(double y, double x) = 0; //4202F7D0.

    // Actual vector dependencies, not policy/pose-selection callbacks. The
    // first inserts from an original address when inline capacity is exhausted.
    // The second receives either an original source cell or caller-local value.
    // They mutate the three-DWORD descriptor and token-addressed allocation.
    virtual void grow_insert_412f0f50(TargetFeedbackPointerVector& vector,
        std::uint32_t insertion, std::uint32_t source_address) = 0;
    virtual void append_41335240(TargetFeedbackPointerVector& vector,
        TargetFeedbackWordSource source) = 0;
    virtual void destroy_412a25c0(TargetFeedbackPointerVector& vector) = 0;
};

// Complete supported ordinary1131-row413FE970 reader. Entry is the incoming
// ECX object, with object/target/worker/reason-address as the four stack inputs.
// Writes reason0 before the entry guard, preserves raw selection/reason/cache
// stores and computes the actual68-decimal-byte/0x44 target slot. Uses the real
// compact controller and named collection, with original same-ring identities.
// History traversal, timing, angular comparisons, pair filtering, option
// generation/ranking and normal cleanup stay inline. This is a bounded feedback
// selection consumer, not complete angle generation or an opponent resolver.
//
// PEB sum must equal0x20 (32 decimal) and TLS guards must be hot at their access;
// null-or-above3FFFF local pointers follow the proved ordinary flow. Unsupported
// branches include cold initialization, low nonzero pointers and terminal
//413FFC2A. Missing token cells/effect providers must raise unsupported. Actual
// named calls may mutate external objects or throw; readonly acquisitions
// preserve inputs. Previous context/reason stores survive exceptions, with no
// guessed native unwind/SEH cleanup. Caller-local vector descriptors are valid
// and may not be retained by effects after their call. Stable addresses and no
// concurrent mutation are required. Native pointer ABI/faults/allocator internals
// and complete FP status/NaN payload parity are not supplied. SSE2 nearest/even,
// masked exceptions, gradual underflow and strict compilation are required.
std::uint32_t read_target_feedback_reader_ordinary(std::uint32_t entry,
    std::uint32_t object, std::uint32_t target, std::uint32_t worker,
    std::uint32_t reason_address, TargetFeedbackReaderEffects& effects);

// Complete33-row413F3A40 cache wrapper, calling the actual reader above. Raw
// profile CMP/SBB selects5EC for selector0, otherwise5ED. Disabled gates clear
// entry8C then58; hits return cached8C without consuming object/target/worker.
// Misses let the reader write reason58, then publish8C and a fresh global stamp
// to4C in native order. No fabricated callback result substitutes the reader.
std::uint32_t read_target_feedback_cached_ordinary(std::uint32_t entry,
    std::uint32_t object, std::uint32_t target, std::uint32_t worker,
    TargetFeedbackReaderEffects& effects);

} // namespace fc
