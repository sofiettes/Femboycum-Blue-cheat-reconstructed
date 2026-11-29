#pragma once

// PRIVATE INTERFACE DRAFT. No public API or implementation is established yet.
#include "fc/candidate_native_abi.hpp"
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>

namespace fc {

using CandidateNativeRaw80 = std::array<std::uint8_t, 10>;
using CandidateNativeXmmBits = std::array<std::uint8_t, 16>;

enum class CandidateNativeFpField {
    X87ControlWord, X87StatusWord, X87TagWord,
    X87PhysicalRegister, XmmRegister, Mxcsr,
    // Full x86 environment metadata is retained when supplied/reconstructed.
    // It is never inferred from a C++ host instruction/pointer address.
    X87Opcode, X87InstructionPointer, X87InstructionSelector,
    X87DataPointer, X87DataSelector
};

struct CandidateNativeFpFieldKey {
    CandidateNativeFpField field;
    std::uint8_t index; // physical0..7 for x87/XMM; exactly0 otherwise.
    bool operator==(const CandidateNativeFpFieldKey&) const = default;
};

// Exact captured bytes, maximum one register/field. size is validated rather
// than padded with a fallback. Raw80 is little-endian significand64 followed
// by sign/exponent16, not host long double or a padded C++ object image.
struct CandidateNativeFpBytes {
    std::array<std::uint8_t, 16> bytes;
    std::uint8_t size;
};

class CandidateNativeFpInputs {
public:
    virtual ~CandidateNativeFpInputs() = default;
    virtual std::span<const std::uint8_t> bytes_at_entry(
        CandidateNativeFpFieldKey field, std::uint32_t offset,
        std::uint32_t count) = 0;
    virtual std::span<const std::uint8_t> bytes_after_call(
        CandidateNativeCallPhase phase, CandidateNativeFpFieldKey field,
        std::uint32_t offset, std::uint32_t count) = 0;
};

class CandidateNativeFpReadView {
public:
    virtual ~CandidateNativeFpReadView() = default;
    // Resolve exactly the consumed field run. Copying deferred register/lane
    // metadata uses State::copy_field, rather than materializing old bytes.
    virtual CandidateNativeFpBytes read_field(CandidateNativeFpFieldKey field,
        std::uint32_t offset, std::uint32_t count) const = 0;
};

enum class CandidateNativeFpOpcode {
    Stmxcsr, Fnstcw, Wait, Fldcw, FnstswAx,
    Fld64, Fst64, Fstp64, Fstp32, Frndint,
    FxchSt, FaddSt, FucomSt, FstpSt,
    Addsd, CmpNlePd, Ucomisd,
    Cvtsi2ss, Mulss, Cvtss2sd, Cvttss2si,
    Ucomiss,
    Addss, Subss, Sqrtss, Divss, CmpLtSs
    // FC_FLD32_ADDITIVE_ENUM_BEGIN
    , Fld32 = 27
    // FC_FLD32_ADDITIVE_ENUM_END
    // FC_MULPS28_ADDITIVE_ENUM_BEGIN
    , Mulps = 28
    // FC_MULPS28_ADDITIVE_ENUM_END
    // FC_PACKED_ADD_SUB29_30_ADDITIVE_ENUM_BEGIN
    , Addps = 29, Subps = 30
    // FC_PACKED_ADD_SUB29_30_ADDITIVE_ENUM_END
    // FC_SCALAR_MIN_MAX31_32_ADDITIVE_ENUM_BEGIN
    , Maxss = 31, Minss = 32
    // Complete extended encodings, without m32/m64 narrowing semantics.
    , Fld80 = 33, Fstp80 = 34
    , CmpEqPs = 35
    , Rsqrtss = 36
    , CmpNeqSs = 37
    , Rsqrtps = 38, CmpLePs = 39, CmpLeSs = 40
    // Additive x87 forms used by the recovered fmod source. Existing values
    // stay stable; these describe individual instructions, never whole fmod.
    , FnstswMemory16 = 41, FldSt = 42, Fldz = 43, Fabs = 44, Fchs = 45
    , Fscale = 46, Fxam = 47, Fprem = 48, Fcomp64 = 49, Fmul64 = 50, FaddpSt = 51
    // Additive legacy SSE2 forms needed by the remaining double math source.
    , Mulsd = 52, Subsd = 53, Divsd = 54, Addpd = 55, Mulpd = 56
    , Cvtdq2pd = 57, Cvtsd2si32 = 58
    // Selected register/constant forms used by the remaining power source.
    , Fld1 = 59, FcomSt = 60, FcompSt = 61, Fcompp = 62, Fucompp = 63
    , FucomipSt = 64, FsubrSt = 65, F2xm1 = 66, Fyl2x = 67
    // Additional individual x87 forms needed by the math error helpers.
    , FucompSt = 68, FmulpSt = 69, Fistp32 = 70, FdivrpSt = 71, Fldpi = 72
    // FC_SCALAR_MIN_MAX31_32_ADDITIVE_ENUM_END
};

struct CandidateNativeFpInstructionOrigin {
    std::uint32_t evidence_instruction;
    // Actual virtual execution metadata, if relevant to the instruction's
    // environment update. Missing metadata replaces that output field with
    // unbound data; it fails only if later consumed without an actual mapping.
    // Evidence VA is not silently substituted for a runtime PC.
    std::optional<std::uint32_t> virtual_instruction;
    std::optional<std::uint16_t> code_selector;
    std::optional<std::uint32_t> memory_token;
    std::optional<std::uint16_t> data_selector;
    std::optional<std::uint16_t> x87_opcode;
};

enum class CandidateNativeFpOperandKind { None, XmmRegister, CapturedMemory, CapturedSigned32 };
// FUCOMIP's documented C1/cause behavior differs from preserved C1 and operand
// DE observed with reported CPUID00B40F40 under Microsoft Hv. This masked profile is not
// a guarantee about bare AMD silicon. The request selects the contract; no
// backend silently normalizes captured status or infers its host profile.
// Prior pending delivery performs no instruction or condition update.
enum class CandidateNativeFpX87CompareStatusProfile {
    IntelSdm093, ObservedAmdFamily26Model68Stepping0MicrosoftHv
};
struct CandidateNativeFpInstruction {
    CandidateNativeFpOpcode opcode;
    CandidateNativeFpInstructionOrigin origin;
    std::uint8_t xmm_destination;
    std::uint8_t xmm_source;
    std::uint8_t logical_st_index;
    CandidateNativeFpOperandKind operand_kind;
    CandidateNativeFpBytes captured_operand;
    CandidateNativeFpX87CompareStatusProfile x87_compare_status_profile =
        CandidateNativeFpX87CompareStatusProfile::IntelSdm093;
};

struct CandidateNativeConditionWrites {
    std::uint32_t known_mask;
    std::uint32_t value;
    std::uint32_t undefined_mask;
};

struct CandidateNativeFpFieldWrite {
    CandidateNativeFpFieldKey field;
    std::uint32_t offset;
    CandidateNativeFpBytes captured;
};

// Advanced means the instruction pointer advances, including an x87 operation
// which records a pending cause and suppresses its destination/pop. It does
// NOT imply that a numeric result was written or that an exception delivered.
enum class CandidateNativeFpCompletion { Unspecified, Advanced, ExceptionDelivered };
enum class CandidateNativeFpWriteback { None, Produced, Suppressed };
enum class CandidateNativeFpResultDestination { None, MemoryOperand, LowAx, FullGp32 };
struct CandidateNativeFpDelivery {
    std::uint32_t native_vector;
    std::uint16_t x87_status;
    std::uint32_t mxcsr_status;
    std::uint32_t unmasked_causes;
    CandidateNativeFpInstructionOrigin delivery_origin;
    std::optional<CandidateNativeFpInstructionOrigin> detection_origin;
};

// A backend implements ONE opcode's actual FP instruction semantics. It gets
// no Storage, GP execution engine, math entry point or reporter interface.
// Source code owns all217 body rows, branches, integer/vector-bit operations,
// memory access order, argument writes and named calls.
struct CandidateNativeFpInstructionEffects {
    CandidateNativeFpCompletion completion;
    std::array<CandidateNativeFpFieldWrite, 12> writes;
    std::uint8_t write_count;
    // Environment fields overwritten by this instruction whose actual origin
    // is not supplied. These become UNBOUND, not old entry/opaque-phase data.
    // Only pointer/selector/opcode metadata may use this path; numerical/FP
    // status results require the exact instruction semantics or a trap/error.
    std::array<CandidateNativeFpFieldKey, 5> unbound_environment_fields;
    std::uint8_t unbound_environment_count;
    CandidateNativeFpWriteback writeback;
    CandidateNativeFpResultDestination result_destination;
    CandidateNativeFpBytes result;
    CandidateNativeConditionWrites conditions;
    // Audit of actual cause/pending transitions, not a rule that every
    // unmasked cause delivers immediately. Unrelated opcodes need not query
    // x87 state merely to fill these optional observations.
    std::optional<std::uint16_t> detected_x87_causes;
    std::optional<std::uint16_t> pending_x87_causes_after;
    std::optional<CandidateNativeFpDelivery> delivery;
};

class CandidateNativeFpInstructionBackend {
public:
    virtual ~CandidateNativeFpInstructionBackend() = default;
    virtual CandidateNativeFpInstructionEffects prepare_instruction(
        const CandidateNativeFpInstruction& instruction,
        const CandidateNativeFpReadView& before) = 0;
};

class CandidateNativeFpState;
class CandidateNativeConditionState;
class CandidateNativeOpaqueFpCall;
// FC_ENV28_ADDITIVE_FORWARD_BEGIN
struct CandidateNativeEnvFpInstruction;
class CandidateNativeEnvFpInstructionBackend;
class CandidateNativeEnvFpPrepared;
CandidateNativeEnvFpPrepared prepare_native_environment_fp_instruction(
    CandidateNativeFpState&,CandidateNativeConditionState&,
    const CandidateNativeEnvFpInstruction&,CandidateNativeEnvFpInstructionBackend&);
void commit_native_environment_fp_instruction(
    CandidateNativeFpState&,CandidateNativeConditionState&,CandidateNativeEnvFpPrepared&);
// FC_ENV28_ADDITIVE_FORWARD_END
// FC_LARGE108_ADDITIVE_FORWARD_BEGIN
struct CandidateNativeLargeFpInstruction;
class CandidateNativeLargeFpInstructionBackend;
class CandidateNativeLargeFpPrepared;
CandidateNativeLargeFpPrepared prepare_native_large_fp_instruction(
    CandidateNativeFpState&, CandidateNativeConditionState&,
    const CandidateNativeLargeFpInstruction&, CandidateNativeLargeFpInstructionBackend&);
void commit_native_large_fp_instruction(CandidateNativeFpState&,
    CandidateNativeConditionState&, CandidateNativeLargeFpPrepared&);
// FC_LARGE108_ADDITIVE_FORWARD_END
class CandidateNativePreparedFpInstruction final {
public:
    ~CandidateNativePreparedFpInstruction();
    CandidateNativePreparedFpInstruction(CandidateNativePreparedFpInstruction&&) noexcept;
    CandidateNativePreparedFpInstruction& operator=(CandidateNativePreparedFpInstruction&&) noexcept;
    CandidateNativePreparedFpInstruction(const CandidateNativePreparedFpInstruction&) = delete;
    CandidateNativePreparedFpInstruction& operator=(const CandidateNativePreparedFpInstruction&) = delete;

    CandidateNativeFpCompletion completion() const;
    CandidateNativeFpWriteback writeback() const;
    CandidateNativeFpResultDestination result_destination() const;
    // Accessors validate live FP/condition generation before exposing output
    // bytes. Suppressed is exact zero-extent absence, never a zero value.
    CandidateNativeFpBytes result_bytes() const;
    CandidateNativeConditionWrites condition_writes() const;
    const std::optional<CandidateNativeFpDelivery>& delivery() const;
private:
    friend class CandidateNativeFpState;
    struct Impl;
    explicit CandidateNativePreparedFpInstruction(std::unique_ptr<Impl> impl);
    std::unique_ptr<Impl> impl_;
};

class CandidateNativeFpState final : public CandidateNativeFpReadView {
public:
    CandidateNativeFpState(CandidateNativeFpInputs& inputs,
        std::uint64_t invocation_identity);
    ~CandidateNativeFpState();
    CandidateNativeFpState(const CandidateNativeFpState&) = delete;
    CandidateNativeFpState& operator=(const CandidateNativeFpState&) = delete;

    CandidateNativeFpBytes read_field(CandidateNativeFpFieldKey field,
        std::uint32_t offset, std::uint32_t count) const override;
    // Known source assignments overwrite only their extent. No implicit
    // tag/classification, host conversion, zero-fill or whole-state snapshot.
    void write_field(CandidateNativeFpFieldKey field, std::uint32_t offset,
        std::span<const std::uint8_t> captured);
    void copy_field(CandidateNativeFpFieldKey destination,
        std::uint32_t destination_offset, CandidateNativeFpFieldKey source,
        std::uint32_t source_offset, std::uint32_t count);
    void unbind_environment_field(CandidateNativeFpFieldKey field);

    CandidateNativePreparedFpInstruction prepare_instruction(
        const CandidateNativeFpInstruction& instruction,
        CandidateNativeFpInstructionBackend& backend,
        CandidateNativeConditionState& conditions);
    // Ticket binds BOTH state identities/generations and stages/validates
    // all FP and condition changes before output can be exposed. Source does
    // only Produced memory/AX output first. Commit revalidates, then applies
    // both states in a nonthrowing no-allocation sequence. A stale/foreign/
    // invalid ticket throws BEFORE either state changes. Missing destination
    // causes no invented pop. ExceptionDelivered commits only that delivery's
    // defined status/conditions and leaves ordinary flow explicitly.
    void commit_instruction(CandidateNativePreparedFpInstruction& prepared,
        CandidateNativeConditionState& conditions);

    // Captures deferred/known metadata without querying unused data. View
    // lifetime/expiry is tied to this containing invocation.
    std::unique_ptr<CandidateNativeFpReadView> snapshot_view() const;

private:
    friend class CandidateNativeOpaqueFpCall;
    // FC_LARGE108_ADDITIVE_FRIEND_BEGIN
    friend CandidateNativeLargeFpPrepared prepare_native_large_fp_instruction(
        CandidateNativeFpState&, CandidateNativeConditionState&,
        const CandidateNativeLargeFpInstruction&, CandidateNativeLargeFpInstructionBackend&);
    friend void commit_native_large_fp_instruction(CandidateNativeFpState&,
        CandidateNativeConditionState&, CandidateNativeLargeFpPrepared&);
    // FC_LARGE108_ADDITIVE_FRIEND_END
    // FC_ENV28_ADDITIVE_FRIEND_BEGIN
    friend CandidateNativeEnvFpPrepared prepare_native_environment_fp_instruction(
        CandidateNativeFpState&,CandidateNativeConditionState&,
        const CandidateNativeEnvFpInstruction&,CandidateNativeEnvFpInstructionBackend&);
    friend void commit_native_environment_fp_instruction(
        CandidateNativeFpState&,CandidateNativeConditionState&,CandidateNativeEnvFpPrepared&);
    // FC_ENV28_ADDITIVE_FRIEND_END
    // Issued call identity/nesting, not increasing completion ordinals.
    void begin_opaque_call(const CandidateNativeCallBoundary& call);
    void validate_opaque_call(const CandidateNativeCallBoundary& call) const;
    void complete_opaque_call(const CandidateNativeCallBoundary& call);
    void fail_opaque_call(const CandidateNativeCallBoundary& call) noexcept;
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class CandidateNativeGpReadView {
public:
    virtual ~CandidateNativeGpReadView() = default;
    virtual std::uint32_t read_register(CandidateNativeRegister reg) const = 0;
};

struct CandidateNativeMathReporterContext {
    CandidateNativePrimitiveCallContext native;
    const CandidateNativeGpReadView& entry_gp;
    const CandidateNativeFpReadView& entry_fp;
};

// Formal arguments are the source-written actual cells at entryESP+4 onward.
// The first reporter sees three pointers to the SAME original argument cell.
// The second sees code/category/two binary64 values/oldCW. Actual effects and
// captured post-call data belong to this exact phase, never a logical ceil.
class CandidateNativeMathReporterEffects {
public:
    virtual ~CandidateNativeMathReporterEffects() = default;
    virtual void report_420454d7(const CandidateNativeMathReporterContext& context) = 0;
    virtual void report_42027064(const CandidateNativeMathReporterContext& context) = 0;
};

// Source-owned six condition bits only: CF/PF/AF/ZF/SF/OF. Static liveness of
// all217 rows requires no incoming/opaque EFLAGS input for native predicates.
// Undefined logical-op AF and unchanged round-leaf metadata stay unknown or
// copied; a later unsupported consumer must not invent their values.
class CandidateNativeConditionState final {
public:
    explicit CandidateNativeConditionState(std::uint64_t invocation_identity);
    ~CandidateNativeConditionState();
    CandidateNativeConditionState(const CandidateNativeConditionState&) = delete;
    CandidateNativeConditionState& operator=(const CandidateNativeConditionState&) = delete;
    // All bits initially unknown. Source-only integer updates validate then
    // apply without allocation; FP updates use the joint commit above.
    void apply(CandidateNativeConditionWrites writes);
    std::uint32_t read(std::uint32_t required_mask) const;
private:
    friend class CandidateNativeFpState;
    friend class CandidateNativeOpaqueFpCall;
    // FC_LARGE108_ADDITIVE_FRIEND_BEGIN
    friend CandidateNativeLargeFpPrepared prepare_native_large_fp_instruction(
        CandidateNativeFpState&, CandidateNativeConditionState&,
        const CandidateNativeLargeFpInstruction&, CandidateNativeLargeFpInstructionBackend&);
    friend void commit_native_large_fp_instruction(CandidateNativeFpState&,
        CandidateNativeConditionState&, CandidateNativeLargeFpPrepared&);
    // FC_LARGE108_ADDITIVE_FRIEND_END
    void begin_opaque_call(const CandidateNativeCallBoundary& call);
    // FC_ENV28_ADDITIVE_FRIEND_BEGIN
    friend CandidateNativeEnvFpPrepared prepare_native_environment_fp_instruction(
        CandidateNativeFpState&,CandidateNativeConditionState&,
        const CandidateNativeEnvFpInstruction&,CandidateNativeEnvFpInstructionBackend&);
    friend void commit_native_environment_fp_instruction(
        CandidateNativeFpState&,CandidateNativeConditionState&,CandidateNativeEnvFpPrepared&);
    // FC_ENV28_ADDITIVE_FRIEND_END
    void validate_opaque_call(const CandidateNativeCallBoundary& call) const;
    void complete_opaque_call_validated(const CandidateNativeCallBoundary& call) noexcept;
    void fail_opaque_call(const CandidateNativeCallBoundary& call) noexcept;
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// Source uses this coordinator for EVERY opaque reporter. Construction checks
// the CPU's current issued call and registers the same exact identity in FP
// and conditions, capturing entry views without querying unused fields.
// A1 may contain and complete B2, then A1 completes normally. Completion is
// LIFO over issued calls, never sorted by numeric phase ordinal.
class CandidateNativeOpaqueFpCall final {
public:
    CandidateNativeOpaqueFpCall(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu, CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions);
    ~CandidateNativeOpaqueFpCall();
    CandidateNativeOpaqueFpCall(const CandidateNativeOpaqueFpCall&) = delete;
    CandidateNativeOpaqueFpCall& operator=(const CandidateNativeOpaqueFpCall&) = delete;
    const CandidateNativeMathReporterContext& context() const;
    // Only after the actual method returns normally. Validate all three,
    // then complete CPU, FP, conditions with the SAME phase. If ANY step
    // throws, poison both CPU/FP and condition state, retaining backing data,
    // before propagating. There is no mixed-state continuation or rollback.
    void complete();
    void fail() noexcept;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

void evaluate_runtime_math_42030090_ordinary(
    const CandidateNativeCallBoundary& entered_call,
    CandidateNativeAbiState& cpu, CandidateNativeFpState& fp,
    CandidateNativeConditionState& conditions,
    CandidateNativeFpInstructionBackend& instructions,
    CandidateNativeMathReporterEffects& reporters);

} // namespace fc
