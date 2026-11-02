#pragma once

#include "fc/wrapper_instruction_operands.hpp"
#include <cstdint>
#include <span>
#include <stdexcept>

namespace fc {

class UnsupportedCandidateEligibilityPath final : public std::runtime_error {
public:
    explicit UnsupportedCandidateEligibilityPath(const char* reason);
};

class CandidateEligibilityEffects {
public:
    virtual ~CandidateEligibilityEffects() = default;
    // Pure, consistent raw32-bit input acquisition. Reads preserve inputs and
    // FP controls; writes affect the addressed DWORD and its valid aliases.
    // Missing consumed cells are unsupported, not zero/default field values.
    virtual std::uint32_t global_word(std::uint32_t address) = 0;
    virtual std::uint32_t thread_epoch(std::uint32_t tls_index) = 0;
    virtual std::uint32_t read_word(std::uint32_t object, std::uint32_t offset) = 0;
    virtual std::uint8_t read_byte(std::uint32_t object, std::uint32_t offset) = 0;
    virtual void write_word(std::uint32_t object, std::uint32_t offset, std::uint32_t value) = 0;
    virtual std::uint32_t process_environment() = 0;

    // Actual native no-stack-argument virtual calls: ECX=receiver, with the
    // vtable captured by the caller. Slot28 returns rawEAX: different callers
    // consume it as an index or a vector pointer. No interface name is guessed.
    // These real calls may mutate valid input aliases or throw.
    virtual std::uint8_t virtual278_al(std::uint32_t receiver, std::uint32_t vtable) = 0;
    virtual std::uint8_t virtual24_al(std::uint32_t receiver, std::uint32_t vtable) = 0;
    virtual std::uint32_t virtual28_raw(std::uint32_t receiver, std::uint32_t vtable) = 0;
    virtual std::uint32_t virtual2c_raw(std::uint32_t receiver, std::uint32_t vtable) = 0;
    virtual std::uint32_t virtual34_raw(std::uint32_t receiver, std::uint32_t vtable) = 0;
    virtual void format_41bc0660(std::span<std::uint8_t> first,
        std::span<std::uint8_t> second, std::span<std::uint8_t> third,
        std::span<std::uint8_t> fourth) = 0;
    virtual void copy_4200c9a0(std::uint32_t destination, std::uint32_t source,
        std::uint32_t byte_count) = 0;
};

// Complete91-row initialized ordinary414AB0B0, cdecl(entity), plainRET.
// Calls the real relation/type getter below. Native opaque index/vtable/low
// pointer and coldTLS paths are explicit unsupported boundaries, not false.
// AL is Boolean. Early failure clears EAX; the final comparison retains the
// actual type-object pointer's high24 bits. Builder consumes AL only.
std::uint32_t candidate_eligibility_return_bits_ordinary(std::uint32_t entity,
    CandidateEligibilityEffects& effects);

// Complete497-row initialized ordinary41B70A30, ECX=entity/stack(other),RET4.
// Owns every mode/property/resource-array/convar decision and both exact local
// format fallbacks. Source-bound mode object28F36348 is game_type in the Oct22
// wrapper; it is a captured token, not a current native binding/discovery.
// This is explicitly the AL-only projection consumed by eligibility. Native
// rawEAX on positive/SETE paths retains incoming EBX high24. No irrelevant
// incoming-register seed or fabricated zero highbits are supplied here.
std::uint8_t candidate_relation_al_ordinary(std::uint32_t entity,
    std::uint32_t other, CandidateEligibilityEffects& effects);

// Explicit October22 successful-wrapper routes for the same eligibility and
// relation policy. The relation consumes the actual game_type runtime operand
// at41B70B14 after the retained PEB guard; process_environment supplies the
// wrapper's successful fake-page hook result at41B70A92. Null/identity/earlier
// eligibility exits require no otherwise-unused operand. A missing consumed
// binding fails explicitly, with no captured raw receiver fallback. Actual
// virtual calls retain their mutation/throw contracts and earlier effects.
// These entries share the raw algorithms; no image discovery/patching occurs.
std::uint8_t candidate_relation_al_baseline_ordinary(std::uint32_t entity,
    std::uint32_t other, CandidateEligibilityEffects& effects,
    WrapperInstructionOperands& operands);
std::uint32_t candidate_eligibility_return_bits_baseline_ordinary(std::uint32_t entity,
    CandidateEligibilityEffects& effects, WrapperInstructionOperands& operands);

// Complete31-row initialized ordinary41B70940; raw token=(entity|1)+offset.
// Offset0 is not replaced with an invented fallback or null return.
std::uint32_t candidate_type_object_ordinary(std::uint32_t entity,
    CandidateEligibilityEffects& effects);

// Complete252-row initialized ordinary413F8AB0, ECX=record/stack(entity),RET4.
// Exact interleaved reads/writes populate0x50 bytes, then actual copy receives
// record+50, live entity2914 and wrapped48*entity2920, including a zero count.
// Native EAX is the restored SEH-chain value ignored by its builder caller;
// the logical API isvoid. All prior writes remain if an input/callee throws.
void update_candidate_history_ordinary(std::uint32_t record, std::uint32_t entity,
    CandidateEligibilityEffects& effects);

// Ordinary paths require initialized TLS caches, valid bounded storage and
// actual virtual/convar/copy/format inputs. Relation requires PEBsum0x20
// (32 decimal). Literal buffers are completely defined and reused; no native
// raw stack/cookie/SEH/fault/unwind, live acquisition or whole-core claim exists.
// No native FP arithmetic is performed by these bodies; rawDWORD copies retain
// all bits, including signaling-NaN representations.
// The separate252-row record updater has no direct wrapper byte changes and no
// nested History-updater call. Its existing entry remains the shared policy.

} // namespace fc
