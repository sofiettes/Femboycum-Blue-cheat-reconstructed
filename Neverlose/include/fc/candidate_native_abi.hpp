#pragma once

// Shared source-owned x86 call data and required actual ABI input bindings.
#include "fc/candidate_storage.hpp"
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>

namespace fc {

class UnsupportedCandidateNativeAbiPath final : public std::runtime_error {
public:
    explicit UnsupportedCandidateNativeAbiPath(const char* reason);
};

// Envelope for ALL reached CPU-stack address storage over this invocation,
// including dynamic ESP/EBP redirects. This is not merely an initial TEB range.
// U64 permits full [0,2^32). A smaller range requires the actual supplied
// proof/contract identified below. Missing coverage fails at stack consumption.
struct CandidateNativeStackBounds {
    std::uint64_t begin;
    std::uint64_t end;
    std::string_view coverage_contract;
};

// Captured identity, not a pointer to a later mutable/current host snapshot.
// invocation identifies one containing ABI state; ordinal increases across
// all nested source calls in it. Neither field is an x86 address.
struct CandidateNativeCallPhase {
    std::uint64_t invocation;
    std::uint64_t ordinal;
    bool operator==(const CandidateNativeCallPhase&) const = default;
};

struct CandidateNativeCallBoundary {
    CandidateNativeCallPhase phase;
    std::uint32_t instruction;
    std::uint32_t return_eip;
    std::uint32_t pre_call_esp;
    std::uint32_t entry_esp; // source-owned pre_call_esp-4 CALL store
};

enum class CandidateNativeRegister {
    Ebx, Esi, Edi, Ebp, Esp, Eax, Ecx, Edx
};

// These are actual captured ABI words/bytes, never child algorithm results.
// Every phase query means immediately after that exact actual opaque primitive
// returned normally. It remains meaningful when queried after later phases.
// Missing/short input throws at consumption; there is no entry-seed fallback.
class CandidateNativeAbiInputs {
public:
    virtual ~CandidateNativeAbiInputs() = default;
    virtual std::span<const std::uint8_t> stack_bytes_after_call(
        CandidateNativeCallPhase phase, std::uint32_t token,
        std::uint32_t count) = 0;
    virtual std::uint32_t register_after_call(CandidateNativeCallPhase phase,
        CandidateNativeRegister reg) = 0;
    virtual std::uint32_t exception_chain_head_at_entry() = 0;
    virtual std::uint32_t exception_chain_head_after_call(
        CandidateNativeCallPhase phase) = 0;
};

class CandidateNativeAbiState;

// A source register value may be known, unbound, or tied to an opaque phase.
// Copy assignment copies deferred value metadata without acquiring input;
// native arithmetic/addressing/pushed data uses read() or its conversion.
// A known source assignment replaces only this value and cancels its query.
// Phase/register acquisitions are cached by the owning invocation, so copied
// deferred values still refer to the same exact captured input.
// Copies may outlive the state object as C++ values, but any subsequent read,
// copy or assignment fails explicitly through an expiry guard. Actual input
// objects are not implicitly kept alive. This API is invocation-local and is
// not synchronized for concurrent mutation/destruction.
class CandidateNativeDeferredWord final {
public:
    std::uint32_t read() const;
    // Select bits in their original DWORD positions. Known requested bits
    // do not acquire preserved unknown bits. A zero mask still validates the
    // invocation lifetime and poison state, but consumes no input.
    std::uint32_t read_masked(std::uint32_t mask) const;
    // Source AL/AX/AH and SETcc writes preserve all other known, deferred or
    // unbound bits without reading them. Bits outside mask are ignored.
    void write_masked(std::uint32_t mask, std::uint32_t captured_bits);
    operator std::uint32_t() const { return read(); }
    CandidateNativeDeferredWord& operator=(std::uint32_t known);
    CandidateNativeDeferredWord& operator=(const CandidateNativeDeferredWord&);
    CandidateNativeDeferredWord& operator+=(std::uint32_t right);
    CandidateNativeDeferredWord& operator-=(std::uint32_t right);
    CandidateNativeDeferredWord& operator++();
    CandidateNativeDeferredWord& operator--();
    // A retained value snapshot has its own known/deferred metadata. It never
    // references a mutable register slot, so later assignments cannot change it.
    CandidateNativeDeferredWord(const CandidateNativeDeferredWord&);
    ~CandidateNativeDeferredWord();
    CandidateNativeDeferredWord(CandidateNativeDeferredWord&&) = delete;
    CandidateNativeDeferredWord& operator=(CandidateNativeDeferredWord&&) = delete;
private:
    friend class CandidateNativeAbiState;
    struct Impl;
    explicit CandidateNativeDeferredWord(std::unique_ptr<Impl> value);
    std::unique_ptr<Impl> value_;
};

// Actual primitive implementations receive the checked backing at their call
// boundary. They must not retain original unchecked storage to read aliases.
// This view is valid only during the named actual primitive's invocation.
struct CandidateNativePrimitiveCallContext {
    CandidateNativeCallBoundary call;
    CandidateStorageEffects& storage;
};

// Invocation-local entry data for one named actual primitive. Construct only
// after its source begin_call. Incoming GP metadata is immutable; stack/object
// storage stays live through the checked shared view. No argument/GP read is
// performed merely to marshal the C++ entry. Do not retain it after the named
// primitive returns. Nested calls may use the same ABI while this entry lives.
class CandidateNativePrimitiveEntry final {
public:
    CandidateNativePrimitiveEntry(const CandidateNativeCallBoundary&,
        CandidateNativeAbiState&);
    const CandidateNativePrimitiveCallContext& native() const;
    const CandidateNativeDeferredWord& reg(CandidateNativeRegister) const;
    std::span<const std::uint8_t> stack_bytes(std::uint32_t token,
        std::uint32_t count) const;
    CandidateNativePrimitiveEntry(const CandidateNativePrimitiveEntry&) = delete;
    CandidateNativePrimitiveEntry& operator=(const CandidateNativePrimitiveEntry&) = delete;
    CandidateNativePrimitiveEntry(CandidateNativePrimitiveEntry&&) = delete;
    CandidateNativePrimitiveEntry& operator=(CandidateNativePrimitiveEntry&&) = delete;
private:
    void require_live() const;
    CandidateNativePrimitiveCallContext native_;
    CandidateNativeAbiState& abi_;
    CandidateNativeDeferredWord eax_,ebx_,ecx_,edx_,esi_,edi_,ebp_,esp_;
};

class CandidateNativeAbiState final {
public:
    CandidateNativeAbiState(CandidateStorageEffects& backing,
        CandidateNativeStackBounds actual_stack, CandidateNativeAbiInputs& inputs,
        std::uint64_t invocation_identity);
    ~CandidateNativeAbiState();
    CandidateNativeAbiState(const CandidateNativeAbiState&) = delete;
    CandidateNativeAbiState& operator=(const CandidateNativeAbiState&) = delete;
    CandidateNativeAbiState(CandidateNativeAbiState&&) = delete;
    CandidateNativeAbiState& operator=(CandidateNativeAbiState&&) = delete;

    // The same underlying live aliases, with directional read/materialization
    // and completed captured-byte writes. Legacy bind_bytes is read-and-bind;
    // joined source write-only operations use the directional setter instead.
    // Legacy allocate/copy/dispose methods on this checked storage fail rather
    // than forwarding to an unchecked backing. Actual named primitives receive
    // primitive_context() and explicitly use its checked alias access.
    CandidateStorageEffects& storage() noexcept;
    CandidateNativeDeferredWord& reg(CandidateNativeRegister reg) noexcept;

    // Every native CPU-stack operand uses these methods (including a frame
    // redirected outside its initial allocation). A miss fails at use rather
    // than treating bytes outside an insufficient envelope as fresh objects.
    std::span<const std::uint8_t> read_stack_bytes(std::uint32_t token,
        std::uint32_t count);
    void write_stack_bytes(std::uint32_t token,
        std::span<const std::uint8_t> captured_bytes);

    // Initial registers are unbound, not zero. Required entry words are set
    // from actual source/frame inputs before their first native consumption.
    void define_register(CandidateNativeRegister reg, std::uint32_t known);

    // Source-owned x86 CALL data effect. Capture an implicit target and its
    // already pushed arguments BEFORE this method writes its own return word.
    // instruction_size is the exact corroborated CALL size, not guessed5.
    // This writes [ESP-4], updates physical ESP and creates a unique phase.
    CandidateNativeCallBoundary begin_call(std::uint32_t instruction,
        std::uint32_t instruction_size);
    // FC_CAPTURED_STACK_CALL_ADDITIVE_DECLARE_BEGIN
    // Row-entry ESP and all other instruction operands must be captured by
    // source before callback-backed operand acquisition. Never reacquires or
    // temporarily replaces live ESP. The checked return-word store precedes
    // ESP/call-ticket publication. Allocation is preflighted; structural call
    // registry changes during the checked write reject before that publication.
    CandidateNativeCallBoundary begin_call_with_captured_esp(
        std::uint32_t instruction, std::uint32_t instruction_size,
        std::uint32_t captured_esp);
    // FC_CAPTURED_STACK_CALL_ADDITIVE_DECLARE_END
    CandidateNativePrimitiveCallContext primitive_context(
        const CandidateNativeCallBoundary& call);

    // Actual opaque method returned normally, establishing reached caller EIP.
    // Invalidate ALL actual stack knowledge, including old CALL/saved cells;
    // defer all eight returned GP words and FS0 to this exact phase.
    // No same-old-RET-cell check or calling-convention ESP fallback is imposed.
    void complete_opaque_call(const CandidateNativeCallBoundary& call);

    // Preserve shared backing mutations and poison the uncertain ABI state;
    // continuing after an opaque throw requires a newly acquired boundary.
    // No guessed native SEH/unwind/cleanup occurs here.
    void fail_opaque_call(const CandidateNativeCallBoundary& call) noexcept;

    // Closed helpers own the real source operations, including GP saved-cell
    // order and dynamic EBP/ESP epilogues. These helpers do not execute x86.
    void push_word(std::uint32_t captured);
    // FC_CAPTURED_STACK_PUSH_ADDITIVE_DECLARE_BEGIN
    // Both values are instruction-entry captures, not later live-register
    // lookups. Failure leaves completed backing prefixes and explicit callback
    // mutations; no temporary ESP replacement or rollback is performed. A
    // structural call-registry change rejects before ESP publication.
    void push_word_with_captured_esp(std::uint32_t captured_esp,
        std::uint32_t captured_value);
    // FC_CAPTURED_STACK_PUSH_ADDITIVE_DECLARE_END
    std::uint32_t pop_word();
    void return_from_closed(std::uint32_t expected_eip,
        std::uint32_t callee_argument_bytes);

    // Virtual FS0 data state only. Source installs/restores known words;
    // opaque normal returns invalidate it until its next reached read.
    std::uint32_t exception_chain_head();
    void define_exception_chain_head(std::uint32_t known);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace fc
