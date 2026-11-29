#include "fc/candidate_native_fp.hpp"
// FC_LARGE108_ADDITIVE_INCLUDE_BEGIN
#include "fc/candidate_native_fp_large_image.hpp"
#include "candidate_native_fp_large_image_detail.hpp"
// FC_LARGE108_ADDITIVE_INCLUDE_END
// FC_ENV28_ADDITIVE_INCLUDE_BEGIN
#include "fc/candidate_native_fp_environment.hpp"
#include "candidate_native_fp_environment_detail.hpp"
// FC_ENV28_ADDITIVE_INCLUDE_END
#include <algorithm>
#include <limits>
#include <utility>
#include <vector>

namespace fc {
namespace {
using U = std::uint32_t;
using W = std::uint64_t;
using Key = CandidateNativeFpFieldKey;
using Field = CandidateNativeFpField;
using Phase = CandidateNativeCallPhase;
using Call = CandidateNativeCallBoundary;
using Bytes = CandidateNativeFpBytes;
using Op = CandidateNativeFpOpcode;
using Completion = CandidateNativeFpCompletion;
using Writeback = CandidateNativeFpWriteback;
using Destination = CandidateNativeFpResultDestination;
constexpr U flags = 0x8D5;
constexpr U cleared_ucomisd_flags = 0x890;
constexpr std::size_t field_count = 25;
struct Guard {
    W invocation;
    W generation = 0;
    bool poisoned = false;
};
[[noreturn]] void unsupported(const char* why) { throw UnsupportedCandidateNativeAbiPath(why); }
void alive(const Guard& guard) {
    if (guard.poisoned) unsupported("FP/condition invocation is poisoned");
}
std::shared_ptr<Guard> live(const std::weak_ptr<Guard>& weak) {
    auto guard = weak.lock();
    if (!guard) unsupported("FP/condition view belongs to an expired invocation");
    alive(*guard); return guard;
}
void can_advance(const Guard& guard) {
    alive(guard);
    if (guard.generation == std::numeric_limits<W>::max()) unsupported("FP/condition generation exhausted");
}
std::size_t field_index(Key key) {
    switch (key.field) {
    case Field::X87ControlWord: if (key.index == 0) return 0; break;
    case Field::X87StatusWord: if (key.index == 0) return 1; break;
    case Field::X87TagWord: if (key.index == 0) return 2; break;
    case Field::X87PhysicalRegister: if (key.index < 8) return 3 + key.index; break;
    case Field::XmmRegister: if (key.index < 8) return 11 + key.index; break;
    case Field::Mxcsr: if (key.index == 0) return 19; break;
    case Field::X87Opcode: if (key.index == 0) return 20; break;
    case Field::X87InstructionPointer: if (key.index == 0) return 21; break;
    case Field::X87InstructionSelector: if (key.index == 0) return 22; break;
    case Field::X87DataPointer: if (key.index == 0) return 23; break;
    case Field::X87DataSelector: if (key.index == 0) return 24; break;
    }
    unsupported("invalid FP field or physical register index");
}
Key field_key(std::size_t index) {
    if (index < 3) return {static_cast<Field>(index), 0};
    if (index < 11) return {Field::X87PhysicalRegister, static_cast<std::uint8_t>(index - 3)};
    if (index < 19) return {Field::XmmRegister, static_cast<std::uint8_t>(index - 11)};
    switch (index) {
    case 19: return {Field::Mxcsr, 0};
    case 20: return {Field::X87Opcode, 0};
    case 21: return {Field::X87InstructionPointer, 0};
    case 22: return {Field::X87InstructionSelector, 0};
    case 23: return {Field::X87DataPointer, 0};
    case 24: return {Field::X87DataSelector, 0};
    default: unsupported("invalid FP field slot");
    }
}
U field_width(Key key) {
    (void)field_index(key);
    switch (key.field) {
    case Field::X87PhysicalRegister: return 10;
    case Field::XmmRegister: return 16;
    case Field::Mxcsr: case Field::X87InstructionPointer: case Field::X87DataPointer: return 4;
    default: return 2;
    }
}
void range(Key key, U offset, U count) {
    const auto width = field_width(key);
    if (offset > width || count > width - offset) unsupported("FP field run has the wrong extent");
}
bool environment(Key key) {
    (void)field_index(key);
    return key.field == Field::X87Opcode || key.field == Field::X87InstructionPointer ||
        key.field == Field::X87InstructionSelector || key.field == Field::X87DataPointer ||
        key.field == Field::X87DataSelector;
}
struct Pending {
    CandidateNativeFpInputs* inputs;
    std::weak_ptr<Guard> guard;
    Key field;
    std::optional<Phase> phase;
    mutable std::array<std::optional<std::uint8_t>, 16> cache{};
    void acquire(U offset, U count) const {
        const auto owner = live(guard);
        const auto captured = phase ? inputs->bytes_after_call(*phase, field, offset, count) :
            inputs->bytes_at_entry(field, offset, count);
        if (captured.size() != count) unsupported("actual FP input has the wrong extent");
        for (U i = 0; i < count; ++i) cache[offset + i] = captured[i];
    }
};
struct Cell {
    std::optional<std::uint8_t> known;
    std::shared_ptr<Pending> pending;
    U offset = 0;
};
using Fields = std::array<std::array<Cell, 16>, field_count>;
static_assert(noexcept(std::declval<Fields&>().swap(std::declval<Fields&>())));
Fields deferred_fields(CandidateNativeFpInputs& inputs, const std::shared_ptr<Guard>& guard,
    std::optional<Phase> phase) {
    Fields fields{};
    for (std::size_t index = 0; index < field_count; ++index) {
        const auto key = field_key(index);
        auto pending = std::make_shared<Pending>();
        pending->inputs = &inputs; pending->guard = guard; pending->field = key; pending->phase = phase;
        for (U byte = 0; byte < field_width(key); ++byte) fields[index][byte] = {{}, pending, byte};
    }
    return fields;
}
Bytes read_fields(const Fields& fields, const std::weak_ptr<Guard>& weak, Key key, U offset, U count, bool live_state = false) {
    const auto guard = live(weak); range(key, offset, count);
    Bytes result{}; result.size = static_cast<std::uint8_t>(count);
    const auto& field = fields[field_index(key)];
    for (U i = 0; i < count;) {
        const auto& cell = field[offset + i];
        if (cell.known) { result.bytes[i++] = *cell.known; continue; }
        if (!cell.pending) unsupported("FP environment output has no actual execution mapping");
        if (!cell.pending->cache[cell.offset]) {
            U run = 1;
            while (i + run < count) {
                const auto& next = field[offset + i + run];
                if (next.known || next.pending != cell.pending || next.offset != cell.offset + run ||
                    next.pending->cache[next.offset]) break;
                ++run;
            }
            // Retain ownership while an input callback can replace live Cells.
            const auto pending = cell.pending;
            const auto input_offset = cell.offset;
            const auto generation = guard->generation;
            pending->acquire(input_offset, run);
            alive(*guard);
            if (live_state && guard->generation != generation)
                unsupported("FP input callback changed its state during acquisition");
        }
        result.bytes[i++] = *cell.pending->cache[cell.offset];
    }
    return result;
}
void assign(Fields& fields, Key key, U offset, std::span<const std::uint8_t> bytes) noexcept {
    auto& field = fields[field_index(key)];
    for (std::size_t i = 0; i < bytes.size(); ++i) field[offset + i] = {bytes[i], {}, 0};
}
bool same_call(const Call& a, const Call& b) {
    return a.phase == b.phase && a.instruction == b.instruction && a.return_eip == b.return_eip &&
        a.pre_call_esp == b.pre_call_esp && a.entry_esp == b.entry_esp;
}
void validate_call(const Guard& guard, const std::vector<Call>& calls, const Call& call) {
    can_advance(guard);
    if (calls.empty() || !same_call(calls.back(), call)) unsupported("FP/condition call is not the current issued call");
}
void begin_call(Guard& guard, std::vector<Call>& calls, W& last_issued, const Call& call) {
    can_advance(guard);
    if (call.phase.invocation != guard.invocation || call.phase.ordinal == 0 ||
        call.phase.ordinal <= last_issued || call.entry_esp != call.pre_call_esp - 4)
        unsupported("FP/condition call has a foreign or repeated issued identity");
    calls.push_back(call); last_issued = call.phase.ordinal; ++guard.generation;
}
void validate_conditions(CandidateNativeConditionWrites writes) {
    if (((writes.known_mask | writes.undefined_mask) & ~flags) != 0 ||
        (writes.known_mask & writes.undefined_mask) != 0)
        unsupported("invalid native condition write masks");
}
class Snapshot final : public CandidateNativeFpReadView {
    Fields fields_;
    std::weak_ptr<Guard> guard_;
public:
    Snapshot(const Fields& fields, const std::shared_ptr<Guard>& guard) : fields_(fields), guard_(guard) {}
    Bytes read_field(Key key, U offset, U count) const override { return read_fields(fields_, guard_, key, offset, count); }
};
struct ExpectedOutput { Destination destination; U width; };
bool fmod_x87_opcode(Op opcode) {
    return opcode>=Op::FnstswMemory16&&opcode<=Op::FaddpSt;
}
bool pow_x87_opcode(Op opcode) {
    return opcode>=Op::Fld1&&opcode<=Op::Fyl2x;
}
bool report_x87_opcode(Op opcode) {
    return opcode>=Op::FucompSt&&opcode<=Op::Fldpi;
}
bool double_sse_opcode(Op opcode) {
    return opcode>=Op::Mulsd&&opcode<=Op::Cvtsd2si32;
}
bool packed_arithmetic(Op opcode) {
    return opcode == Op::Mulps || opcode == Op::Addps || opcode == Op::Subps ||
        opcode == Op::Maxss || opcode == Op::Minss || opcode == Op::CmpEqPs || opcode == Op::CmpNeqSs ||
        opcode == Op::CmpLePs || opcode == Op::CmpLeSs;
}
ExpectedOutput expected_output(Op opcode) {
    switch (opcode) {
    case Op::FucompSt: case Op::FmulpSt: case Op::FdivrpSt:
    case Op::Fldpi: return {Destination::None, 0};
    case Op::Fistp32: return {Destination::MemoryOperand, 4};
    case Op::Fld1: case Op::FcomSt: case Op::FcompSt: case Op::Fcompp:
    case Op::Fucompp: case Op::FucomipSt: case Op::FsubrSt:
    case Op::F2xm1: case Op::Fyl2x: return {Destination::None, 0};
    case Op::Mulsd: case Op::Subsd: case Op::Divsd: case Op::Addpd:
    case Op::Mulpd: case Op::Cvtdq2pd: return {Destination::None, 0};
    case Op::Cvtsd2si32: return {Destination::FullGp32, 4};
    case Op::FnstswMemory16: return {Destination::MemoryOperand, 2};
    case Op::FldSt: case Op::Fldz: case Op::Fabs: case Op::Fchs:
    case Op::Fscale: case Op::Fxam: case Op::Fprem: case Op::Fcomp64:
    case Op::Fmul64: case Op::FaddpSt: return {Destination::None, 0};
    // FC_FLD32_ADDITIVE_EXPECTED_BEGIN
    case Op::Fld32: return {Destination::None, 0};
    case Op::Fld80: return {Destination::None, 0};
    case Op::Fstp80: return {Destination::MemoryOperand, 10};
    // FC_FLD32_ADDITIVE_EXPECTED_END
    // FC_MULPS28_ADDITIVE_EXPECTED_BEGIN
    case Op::Mulps: case Op::Addps: case Op::Subps: return {Destination::None, 0};
    case Op::Maxss: case Op::Minss: case Op::Rsqrtss: return {Destination::None, 0};
    case Op::CmpEqPs: case Op::CmpNeqSs: case Op::Rsqrtps: case Op::CmpLePs: case Op::CmpLeSs: return {Destination::None, 0};
    // FC_MULPS28_ADDITIVE_EXPECTED_END
    case Op::Stmxcsr: return {Destination::MemoryOperand, 4};
    case Op::Fnstcw: return {Destination::MemoryOperand, 2};
    case Op::FnstswAx: return {Destination::LowAx, 2};
    case Op::Fst64: case Op::Fstp64: return {Destination::MemoryOperand, 8};
    case Op::Fstp32: return {Destination::MemoryOperand, 4};
    case Op::Cvttss2si: return {Destination::FullGp32, 4};
    case Op::Cvtsi2ss: case Op::Mulss: case Op::Cvtss2sd: return {Destination::None, 0};
    case Op::Wait: case Op::Fldcw: case Op::Fld64: case Op::Frndint: case Op::FxchSt:
    case Op::FaddSt: case Op::FucomSt: case Op::FstpSt: case Op::Addsd: case Op::CmpNlePd:
    case Op::Ucomisd: case Op::Ucomiss: return {Destination::None, 0};
    case Op::Addss: case Op::Subss: case Op::Sqrtss: case Op::Divss: case Op::CmpLtSs:
        return {Destination::None, 0};
    }
    unsupported("unknown native FP opcode");
}
void validate_instruction(const CandidateNativeFpInstruction& instruction) {
    (void)expected_output(instruction.opcode);
    using Profile = CandidateNativeFpX87CompareStatusProfile;
    if (instruction.x87_compare_status_profile != Profile::IntelSdm093 &&
        (instruction.opcode != Op::FucomipSt ||
         instruction.x87_compare_status_profile != Profile::ObservedAmdFamily26Model68Stepping0MicrosoftHv))
        unsupported("x87 compare status profile is unknown or unrelated to this opcode");
    if (instruction.xmm_destination >= 8 || instruction.xmm_source >= 8 || instruction.logical_st_index >= 8 ||
        instruction.captured_operand.size > 16) unsupported("invalid FP instruction register or operand extent");
    if (report_x87_opcode(instruction.opcode)) {
        const bool indexed=instruction.opcode==Op::FucompSt||instruction.opcode==Op::FmulpSt||
            instruction.opcode==Op::FdivrpSt;
        if(instruction.xmm_destination||instruction.xmm_source||
            instruction.logical_st_index!=(indexed?1u:0u)||
            instruction.operand_kind!=CandidateNativeFpOperandKind::None||instruction.captured_operand.size)
            unsupported("selected math-report x87 form requires canonical indices and no external input");
        return;
    }
    if (pow_x87_opcode(instruction.opcode)) {
        const bool indexed=instruction.opcode==Op::FcomSt||instruction.opcode==Op::FcompSt||
            instruction.opcode==Op::FucomipSt||instruction.opcode==Op::FsubrSt;
        if(instruction.xmm_destination||instruction.xmm_source||
            instruction.logical_st_index!=(indexed?1u:0u)||
            instruction.operand_kind!=CandidateNativeFpOperandKind::None||instruction.captured_operand.size)
            unsupported("selected power x87 form requires canonical indices and no external operand");
        return;
    }
    if (double_sse_opcode(instruction.opcode)) {
        const bool memory=instruction.operand_kind==CandidateNativeFpOperandKind::CapturedMemory;
        const bool packed=instruction.opcode==Op::Addpd||instruction.opcode==Op::Mulpd;
        if (instruction.logical_st_index||
            (instruction.opcode==Op::Cvtsd2si32&&instruction.xmm_destination)||
            (memory&&(instruction.xmm_source||instruction.captured_operand.size!=(packed?16u:8u)))||
            (!memory&&(instruction.operand_kind!=CandidateNativeFpOperandKind::XmmRegister||instruction.captured_operand.size)))
            unsupported("double SSE requires canonical register or exact captured memory operands");
        return;
    }
    if(fmod_x87_opcode(instruction.opcode)) {
        const bool memory=instruction.opcode==Op::Fcomp64||instruction.opcode==Op::Fmul64;
        const bool indexed=instruction.opcode==Op::FldSt||instruction.opcode==Op::FaddpSt;
        if(instruction.xmm_destination||instruction.xmm_source||(!indexed&&instruction.logical_st_index)||
            instruction.operand_kind!=(memory?CandidateNativeFpOperandKind::CapturedMemory:CandidateNativeFpOperandKind::None)||
            instruction.captured_operand.size!=(memory?8u:0u))
            unsupported("x87 fmod form requires canonical indices and exact captured memory width");
        return;
    }
    // FC_UCOMISS_MEMORY21_REQUEST_BEGIN
    if (instruction.opcode == Op::Ucomiss && instruction.operand_kind == CandidateNativeFpOperandKind::CapturedMemory) {
        if (instruction.captured_operand.size != 4 || instruction.xmm_source != 0 || instruction.logical_st_index != 0)
            unsupported("memory UCOMISS requires captured4 and canonical unused indices");
        return;
    }
    // FC_UCOMISS_MEMORY21_REQUEST_END
    if(instruction.opcode==Op::CmpEqPs){
        if(instruction.operand_kind!=CandidateNativeFpOperandKind::XmmRegister||
            instruction.logical_st_index!=0||instruction.captured_operand.size!=0)
            unsupported("CMPEQPS35 requires canonical register128 operands");
        return;
    }
    U memory_width = 0;
    bool xmm_allowed = false;
    switch (instruction.opcode) {
    // FC_FLD32_ADDITIVE_OPERAND_BEGIN
    case Op::Fld32: memory_width = 4; break;
    case Op::Fld80: memory_width = 10; break;
    // FC_FLD32_ADDITIVE_OPERAND_END
    // FC_MULPS28_ADDITIVE_OPERAND_BEGIN
    case Op::Mulps: case Op::Addps: case Op::Subps: case Op::Rsqrtps: case Op::CmpLePs: memory_width = 16; xmm_allowed = true; break;
    case Op::Maxss: case Op::Minss: case Op::Rsqrtss: case Op::CmpNeqSs: case Op::CmpLeSs: memory_width = 4; xmm_allowed = true; break;
    case Op::CmpEqPs: xmm_allowed = true; break;
    // FC_MULPS28_ADDITIVE_OPERAND_END
    case Op::Fldcw: memory_width = 2; break;
    case Op::Fld64: memory_width = 8; break;
    case Op::Addsd: case Op::Ucomisd: memory_width = 8; xmm_allowed = true; break;
    case Op::CmpNlePd: memory_width = 16; xmm_allowed = true; break;
    case Op::Ucomiss: xmm_allowed = true; break;
    case Op::Mulss: case Op::Cvtss2sd: case Op::Cvttss2si:
        memory_width = 4; xmm_allowed = true; break;
    case Op::Addss: case Op::Subss: case Op::Sqrtss: case Op::Divss: case Op::CmpLtSs:
        memory_width = 4; xmm_allowed = true; break;
    default: break;
    }
    switch (instruction.operand_kind) {
    case CandidateNativeFpOperandKind::None:
        if (memory_width != 0 || instruction.captured_operand.size != 0) unsupported("native FP instruction lacks its captured operand");
        break;
    case CandidateNativeFpOperandKind::XmmRegister:
        if (!xmm_allowed || instruction.captured_operand.size != 0) unsupported("native FP instruction has an invalid XMM operand");
        break;
    case CandidateNativeFpOperandKind::CapturedMemory:
        if (memory_width == 0 || instruction.captured_operand.size != memory_width) unsupported("native FP captured memory operand has the wrong extent");
        break;
    case CandidateNativeFpOperandKind::CapturedSigned32:
        if (instruction.opcode != Op::Cvtsi2ss || instruction.captured_operand.size != 4)
            unsupported("native CVTSI2SS requires captured signed32 bytes");
        break;
    default: unsupported("invalid FP operand kind");
    }
    // FC_FLD32_ADDITIVE_REQUEST_BEGIN
    if (instruction.opcode == Op::Fld32 && (instruction.operand_kind != CandidateNativeFpOperandKind::CapturedMemory ||
        instruction.xmm_destination != 0 || instruction.xmm_source != 0 || instruction.logical_st_index != 0))
        unsupported("FLD32 requires captured memory4 and canonical unused indices");
    if ((instruction.opcode==Op::Fld80||instruction.opcode==Op::Fstp80)&&
        (instruction.xmm_destination||instruction.xmm_source||instruction.logical_st_index||
        (instruction.opcode==Op::Fstp80&&instruction.operand_kind!=CandidateNativeFpOperandKind::None)))
        unsupported("raw80 transfer requires canonical unused indices and memory-source/store direction");
    if((instruction.opcode==Op::Rsqrtss||instruction.opcode==Op::Rsqrtps)&&(instruction.logical_st_index||
        (instruction.operand_kind==CandidateNativeFpOperandKind::CapturedMemory&&instruction.xmm_source)))
        unsupported("RSQRTSS requires canonical unused operand indices");
    // FC_FLD32_ADDITIVE_REQUEST_END
    // FC_MULPS28_ADDITIVE_REQUEST_BEGIN
    if (packed_arithmetic(instruction.opcode) && (instruction.logical_st_index != 0 ||
        (instruction.operand_kind == CandidateNativeFpOperandKind::CapturedMemory && instruction.xmm_source != 0)))
        unsupported("packed arithmetic requires canonical unused operand indices");
    // FC_MULPS28_ADDITIVE_REQUEST_END
    if (instruction.opcode == Op::Ucomiss && instruction.operand_kind != CandidateNativeFpOperandKind::XmmRegister)
        unsupported("native UCOMISS requires its actual low32 XMM source");
    if (instruction.opcode == Op::Cvtsi2ss && instruction.operand_kind != CandidateNativeFpOperandKind::CapturedSigned32)
        unsupported("native CVTSI2SS omitted its signed32 operand");
}
void validate_effects(const CandidateNativeFpInstruction& instruction, const CandidateNativeFpInstructionEffects& effects) {
    if (effects.completion != Completion::Advanced && effects.completion != Completion::ExceptionDelivered)
        unsupported("FP backend omitted its instruction completion");
    if (effects.write_count > effects.writes.size() || effects.unbound_environment_count > effects.unbound_environment_fields.size())
        unsupported("FP backend exceeded its field delta bounds");
    std::array<std::array<bool, 16>, field_count> touched{};
    for (std::size_t i = 0; i < effects.write_count; ++i) {
        const auto& write = effects.writes[i];
        if (write.captured.size == 0 || write.captured.size > 16) unsupported("FP backend supplied an empty or oversized field write");
        range(write.field, write.offset, write.captured.size);
        if (effects.completion == Completion::ExceptionDelivered && !environment(write.field) &&
            write.field.field != Field::X87StatusWord && write.field.field != Field::Mxcsr)
            unsupported("delivered FP exception exposed a normal numeric destination");
        auto& bytes = touched[field_index(write.field)];
        for (U byte = write.offset; byte < write.offset + write.captured.size; ++byte) {
            if (bytes[byte]) unsupported("FP backend field writes overlap");
            bytes[byte] = true;
        }
    }
    for (std::size_t i = 0; i < effects.unbound_environment_count; ++i) {
        const auto key = effects.unbound_environment_fields[i];
        if (!environment(key)) unsupported("FP backend tried to unbind a numeric/status output");
        auto& bytes = touched[field_index(key)];
        for (U byte = 0; byte < field_width(key); ++byte) {
            if (bytes[byte]) unsupported("FP backend environment outputs overlap");
            bytes[byte] = true;
        }
    }
    validate_conditions(effects.conditions);
    if (instruction.opcode != Op::Ucomisd && instruction.opcode != Op::Ucomiss && instruction.opcode != Op::FucomipSt && (effects.conditions.known_mask | effects.conditions.undefined_mask) != 0)
        unsupported("FP opcode unexpectedly changes native integer conditions");
    if (instruction.opcode == Op::Ucomisd && effects.completion == Completion::Advanced &&
        (effects.conditions.known_mask != flags || effects.conditions.undefined_mask != 0 ||
            (effects.conditions.value & cleared_ucomisd_flags) != 0))
        unsupported("UCOMISD backend omitted its six defined condition effects");
    if (effects.result.size > 16) unsupported("FP backend supplied an oversized result");
    if (instruction.opcode == Op::Ucomiss) {
        if (effects.unbound_environment_count != 0 || effects.detected_x87_causes || effects.pending_x87_causes_after)
            unsupported("UCOMISS unexpectedly changes x87 environment");
        if (effects.write_count != 1 || effects.writes[0].field != Key{Field::Mxcsr, 0} ||
            effects.writes[0].offset != 0 || effects.writes[0].captured.size != 4)
            unsupported("UCOMISS requires exactly one full MXCSR delta and no register destination");
        if (effects.writeback != Writeback::None || effects.result_destination != Destination::None || effects.result.size != 0)
            unsupported("UCOMISS has no external numeric result or suppression");
        if (effects.completion == Completion::Advanced) {
            const U comparison = effects.conditions.value;
            if (effects.conditions.known_mask != flags || effects.conditions.undefined_mask != 0 ||
                (comparison != 0 && comparison != 1 && comparison != 0x40 && comparison != 0x45))
                unsupported("UCOMISS requires exact six defined comparison conditions");
        } else if (effects.conditions.known_mask != 0 || effects.conditions.undefined_mask != 0 || effects.conditions.value != 0) {
            unsupported("delivered UCOMISS must preserve prior integer conditions");
        }
    }
    const bool scalar_five = instruction.opcode == Op::Addss || instruction.opcode == Op::Subss ||
        instruction.opcode == Op::Sqrtss || instruction.opcode == Op::Divss || instruction.opcode == Op::CmpLtSs;
    if (scalar_five) {
        if (effects.unbound_environment_count != 0 || effects.detected_x87_causes || effects.pending_x87_causes_after)
            unsupported("scalar five SSE unexpectedly changes x87 environment");
        if (effects.conditions.known_mask != 0 || effects.conditions.undefined_mask != 0 || effects.conditions.value != 0)
            unsupported("scalar five SSE has no integer condition output");
        if (effects.writeback != Writeback::None || effects.result_destination != Destination::None || effects.result.size != 0)
            unsupported("scalar five SSE has no external output or suppressed normal completion");
        unsigned mxcsr_writes = 0, destination_writes = 0;
        U mxcsr_value = 0;
        for (std::size_t i = 0; i < effects.write_count; ++i) {
            const auto& w = effects.writes[i];
            if (w.field == Key{Field::Mxcsr, 0} && w.offset == 0 && w.captured.size == 4) {
                ++mxcsr_writes;
                for (U byte = 0; byte < 4; ++byte) mxcsr_value |= U(w.captured.bytes[byte]) << (8 * byte);
            }
            else if (effects.completion == Completion::Advanced &&
                w.field == Key{Field::XmmRegister, instruction.xmm_destination} && w.offset == 0 && w.captured.size == 4) {
                ++destination_writes;
                if (instruction.opcode == Op::CmpLtSs) {
                    U mask = 0;
                    for (U byte = 0; byte < 4; ++byte) mask |= U(w.captured.bytes[byte]) << (8 * byte);
                    if (mask != 0 && mask != 0xFFFFFFFFu) unsupported("CMPSS predicate01 requires a full low32 boolean mask");
                }
            } else unsupported("scalar five SSE overwrites unrelated state or preserved lanes");
        }
        if (effects.completion == Completion::ExceptionDelivered) {
            if (!effects.delivery || effects.delivery->native_vector != 19 || effects.delivery->x87_status != 0 ||
                effects.delivery->mxcsr_status != mxcsr_value || effects.delivery->unmasked_causes == 0 ||
                (effects.delivery->unmasked_causes & ~0x3Fu) != 0 ||
                (effects.delivery->unmasked_causes & mxcsr_value & ~(mxcsr_value >> 7)) != effects.delivery->unmasked_causes ||
                (effects.delivery->detection_origin && effects.delivery->detection_origin->evidence_instruction != instruction.origin.evidence_instruction))
                unsupported("scalar five SSE delivery requires matching immediate SIMD status and causes");
        }
        const unsigned expected_destination = effects.completion == Completion::Advanced ? 1u : 0u;
        if (mxcsr_writes != 1 || destination_writes != expected_destination || effects.write_count != 1 + expected_destination)
            unsupported("scalar five SSE omitted exact MXCSR or low32 destination delta");
    }
    const bool scalar = instruction.opcode == Op::Cvtsi2ss || instruction.opcode == Op::Mulss ||
        instruction.opcode == Op::Cvtss2sd || instruction.opcode == Op::Cvttss2si;
    if (scalar) {
        if (effects.unbound_environment_count != 0 || effects.detected_x87_causes || effects.pending_x87_causes_after)
            unsupported("scalar SSE unexpectedly changes x87 environment");
        unsigned mxcsr_writes = 0, destination_writes = 0;
        const U width = instruction.opcode == Op::Cvtss2sd ? 8u : 4u;
        for (std::size_t i = 0; i < effects.write_count; ++i) {
            const auto& w = effects.writes[i];
            if (w.field == Key{Field::Mxcsr, 0} && w.offset == 0 && w.captured.size == 4) ++mxcsr_writes;
            else if (effects.completion == Completion::Advanced && instruction.opcode != Op::Cvttss2si &&
                w.field == Key{Field::XmmRegister, instruction.xmm_destination} && w.offset == 0 && w.captured.size == width)
                ++destination_writes;
            else unsupported("scalar SSE delta overwrites unrelated state or preserved lanes");
        }
        const unsigned expected_xmm = effects.completion == Completion::Advanced && instruction.opcode != Op::Cvttss2si ? 1u : 0u;
        if (mxcsr_writes != 1 || destination_writes != expected_xmm)
            unsupported("scalar SSE omitted exact MXCSR or scalar destination delta");
        if (instruction.opcode == Op::Cvttss2si && effects.completion == Completion::Advanced &&
            (effects.writeback != Writeback::Produced || effects.result_destination != Destination::FullGp32 || effects.result.size != 4))
            unsupported("advanced CVTTSS2SI requires produced FullGp32 exact4 result");
        if (instruction.opcode != Op::Cvttss2si && effects.completion == Completion::Advanced && effects.writeback != Writeback::None)
            unsupported("scalar XMM result is a field delta, not external writeback");
    }
    const auto expected = expected_output(instruction.opcode);
    if (effects.completion == Completion::ExceptionDelivered) {
        if (!effects.delivery || effects.writeback != Writeback::None || effects.result_destination != Destination::None || effects.result.size != 0)
            unsupported("delivered FP exception exposed normal writeback or omitted delivery");
        if (effects.delivery->delivery_origin.evidence_instruction != instruction.origin.evidence_instruction)
            unsupported("FP delivery belongs to a different source instruction");
    } else {
        if (effects.delivery) unsupported("advanced FP instruction falsely reports delivered exception");
        switch (effects.writeback) {
        case Writeback::Produced:
            if (expected.width == 0 || effects.result_destination != expected.destination || effects.result.size != expected.width)
                unsupported("FP produced output has the wrong destination or width");
            break;
        case Writeback::Suppressed:
            if (effects.result.size != 0 || (effects.result_destination != Destination::None && effects.result_destination != expected.destination))
                unsupported("suppressed FP output contains a fabricated result");
            break;
        case Writeback::None:
            if (expected.width != 0 || effects.result.size != 0 || effects.result_destination != Destination::None)
                unsupported("FP opcode omitted its external result without suppression");
            break;
        default: unsupported("invalid FP writeback outcome");
        }
    }
}
// FC_UCOMISS_MEMORY21_VALIDATOR_BEGIN
#include "candidate_native_ucomiss_memory_validation_detail.hpp"
// FC_UCOMISS_MEMORY21_VALIDATOR_END
// FC_FLD32_ADDITIVE_VALIDATOR_BEGIN
    // FC_MULPS28_ADDITIVE_VALIDATOR_BEGIN
#include "candidate_native_mulps_validation_detail.hpp"
#include "candidate_native_double_sse_validation_detail.hpp"
#include "candidate_native_cmpeqps_validation_detail.hpp"
    // FC_MULPS28_ADDITIVE_VALIDATOR_END
#include "candidate_native_fld32_validation_detail.hpp"
#include "candidate_native_raw80_validation_detail.hpp"
#include "candidate_native_fmod_x87_validation_detail.hpp"
#include "candidate_native_pow_x87_validation_detail.hpp"
#include "candidate_native_report_x87_validation_detail.hpp"
#include "candidate_native_rsqrtss_validation_detail.hpp"
#include "candidate_native_rsqrtps_validation_detail.hpp"
// FC_FLD32_ADDITIVE_VALIDATOR_END
} // namespace

struct CandidateNativeFpState::Impl {
    CandidateNativeFpInputs& inputs;
    std::shared_ptr<Guard> guard;
    Fields fields;
    std::vector<Call> calls;
    W last_issued = 0;
    Impl(CandidateNativeFpInputs& i, W invocation) : inputs(i), guard(std::make_shared<Guard>(Guard{invocation})),
        fields(deferred_fields(inputs, guard, {})) {}
};
struct CandidateNativeConditionState::Impl {
    std::shared_ptr<Guard> guard;
    U known = 0;
    U value = 0;
    std::vector<Call> calls;
    W last_issued = 0;
    explicit Impl(W invocation) : guard(std::make_shared<Guard>(Guard{invocation})) {}
};
struct CandidateNativePreparedFpInstruction::Impl {
    std::weak_ptr<Guard> fp;
    std::weak_ptr<Guard> conditions;
    W fp_generation;
    W condition_generation;
    Fields staged;
    CandidateNativeFpInstructionEffects effects;
    bool committed = false;
    void validate() const {
        const auto f = live(fp); const auto c = live(conditions);
        if (committed || f->generation != fp_generation || c->generation != condition_generation)
            unsupported("prepared FP instruction is stale or already committed");
    }
};
CandidateNativePreparedFpInstruction::CandidateNativePreparedFpInstruction(std::unique_ptr<Impl> impl) : impl_(std::move(impl)) {}
CandidateNativePreparedFpInstruction::~CandidateNativePreparedFpInstruction() = default;
CandidateNativePreparedFpInstruction::CandidateNativePreparedFpInstruction(CandidateNativePreparedFpInstruction&&) noexcept = default;
CandidateNativePreparedFpInstruction& CandidateNativePreparedFpInstruction::operator=(CandidateNativePreparedFpInstruction&&) noexcept = default;
CandidateNativeFpCompletion CandidateNativePreparedFpInstruction::completion() const {
    if (!impl_) unsupported("consumed a moved prepared FP instruction"); impl_->validate(); return impl_->effects.completion;
}
CandidateNativeFpWriteback CandidateNativePreparedFpInstruction::writeback() const {
    if (!impl_) unsupported("consumed a moved prepared FP instruction"); impl_->validate(); return impl_->effects.writeback;
}
CandidateNativeFpResultDestination CandidateNativePreparedFpInstruction::result_destination() const {
    if (!impl_) unsupported("consumed a moved prepared FP instruction"); impl_->validate(); return impl_->effects.result_destination;
}
Bytes CandidateNativePreparedFpInstruction::result_bytes() const {
    if (!impl_) unsupported("consumed a moved prepared FP instruction"); impl_->validate(); return impl_->effects.result;
}
CandidateNativeConditionWrites CandidateNativePreparedFpInstruction::condition_writes() const {
    if (!impl_) unsupported("consumed a moved prepared FP instruction"); impl_->validate(); return impl_->effects.conditions;
}
const std::optional<CandidateNativeFpDelivery>& CandidateNativePreparedFpInstruction::delivery() const {
    if (!impl_) unsupported("consumed a moved prepared FP instruction"); impl_->validate(); return impl_->effects.delivery;
}
CandidateNativeFpState::CandidateNativeFpState(CandidateNativeFpInputs& inputs, W invocation) : impl_(std::make_unique<Impl>(inputs, invocation)) {}
CandidateNativeFpState::~CandidateNativeFpState() = default;
Bytes CandidateNativeFpState::read_field(Key key, U offset, U count) const { return read_fields(impl_->fields, impl_->guard, key, offset, count, true); }
void CandidateNativeFpState::write_field(Key key, U offset, std::span<const std::uint8_t> bytes) {
    can_advance(*impl_->guard);
    if (bytes.size() > 16) unsupported("source FP write has oversized extent");
    range(key, offset, static_cast<U>(bytes.size()));
    if (bytes.empty()) return;
    assign(impl_->fields, key, offset, bytes); ++impl_->guard->generation;
}
void CandidateNativeFpState::copy_field(Key destination, U destination_offset, Key source, U source_offset, U count) {
    can_advance(*impl_->guard); range(destination, destination_offset, count); range(source, source_offset, count);
    if (count == 0) return;
    std::array<Cell, 16> captured{};
    for (U i = 0; i < count; ++i) captured[i] = impl_->fields[field_index(source)][source_offset + i];
    for (U i = 0; i < count; ++i) impl_->fields[field_index(destination)][destination_offset + i] = captured[i];
    ++impl_->guard->generation;
}
void CandidateNativeFpState::unbind_environment_field(Key key) {
    can_advance(*impl_->guard);
    if (!environment(key)) unsupported("source tried to unbind numeric/status FP data");
    impl_->fields[field_index(key)] = {}; ++impl_->guard->generation;
}
std::unique_ptr<CandidateNativeFpReadView> CandidateNativeFpState::snapshot_view() const {
    alive(*impl_->guard); return std::make_unique<Snapshot>(impl_->fields, impl_->guard);
}
CandidateNativePreparedFpInstruction CandidateNativeFpState::prepare_instruction(
    const CandidateNativeFpInstruction& instruction, CandidateNativeFpInstructionBackend& backend,
    CandidateNativeConditionState& conditions) {
    can_advance(*impl_->guard); can_advance(*conditions.impl_->guard);
    if (impl_->guard->invocation != conditions.impl_->guard->invocation) unsupported("FP preparation crosses condition invocation");
    validate_instruction(instruction);
    auto prepared = std::make_unique<CandidateNativePreparedFpInstruction::Impl>();
    prepared->fp = impl_->guard; prepared->conditions = conditions.impl_->guard;
    prepared->fp_generation = impl_->guard->generation; prepared->condition_generation = conditions.impl_->guard->generation;
    // FC_UCOMISS_MEMORY21_PREPARE_BEGIN
    if (instruction.opcode == Op::Ucomiss && instruction.operand_kind == CandidateNativeFpOperandKind::CapturedMemory) {
        // Guard identities/generations were captured above, before callbacks.
        // Existing Snapshot copies Cells/shared Pending owners lazily, so same-
        // field provider replacement cannot invalidate an active before-read.
        auto memory_before = snapshot_view();
        prepared->effects = backend.prepare_instruction(instruction, *memory_before);
        prepared->validate(); validate_effects(instruction, prepared->effects);
        validate_ucomiss_memory_effects(instruction, prepared->effects, *memory_before);
        prepared->validate(); // BOTH states after every validator provider callback
        prepared->staged = impl_->fields;
        for (std::size_t n = 0; n < prepared->effects.write_count; ++n) {
            const auto& write = prepared->effects.writes[n];
            assign(prepared->staged, write.field, write.offset, {write.captured.bytes.data(), write.captured.size});
        }
        return CandidateNativePreparedFpInstruction(std::move(prepared));
    }
    // FC_UCOMISS_MEMORY21_PREPARE_END
    // FC_MULPS28_ADDITIVE_SNAPSHOT_BEGIN
    std::unique_ptr<CandidateNativeFpReadView> packed_before;
    std::unique_ptr<CandidateNativeFpReadView> raw80_before;
    std::unique_ptr<CandidateNativeFpReadView> rsqrt_before;
    std::unique_ptr<CandidateNativeFpReadView> fmod_x87_before;
    std::unique_ptr<CandidateNativeFpReadView> double_sse_before;
    std::unique_ptr<CandidateNativeFpReadView> pow_x87_before;
    std::unique_ptr<CandidateNativeFpReadView> report_x87_before;
    if(report_x87_opcode(instruction.opcode)){
        report_x87_before=snapshot_view();
        prepared->effects=backend.prepare_instruction(instruction,*report_x87_before);
    }else if(pow_x87_opcode(instruction.opcode)){
        pow_x87_before=snapshot_view();
        prepared->effects=backend.prepare_instruction(instruction,*pow_x87_before);
    }else if(double_sse_opcode(instruction.opcode)){
        double_sse_before=snapshot_view();
        prepared->effects=backend.prepare_instruction(instruction,*double_sse_before);
    }else if(fmod_x87_opcode(instruction.opcode)){
        fmod_x87_before=snapshot_view();
        prepared->effects=backend.prepare_instruction(instruction,*fmod_x87_before);
    }else if(instruction.opcode==Op::Rsqrtss||instruction.opcode==Op::Rsqrtps){
        rsqrt_before=snapshot_view();
        prepared->effects=backend.prepare_instruction(instruction,*rsqrt_before);
    }else if(instruction.opcode==Op::Fld80||instruction.opcode==Op::Fstp80){
        raw80_before=snapshot_view();
        prepared->effects=backend.prepare_instruction(instruction,*raw80_before);
    }else if (packed_arithmetic(instruction.opcode)) {
        // Retain Cell/Pending metadata across a provider replacing live fields.
        // No field is acquired merely to capture this existing lazy snapshot.
        packed_before = snapshot_view();
        prepared->effects = backend.prepare_instruction(instruction, *packed_before);
    } else
    // FC_MULPS28_ADDITIVE_SNAPSHOT_END
    prepared->effects = backend.prepare_instruction(instruction, *this);
    prepared->validate(); validate_effects(instruction, prepared->effects);
    if(report_x87_before){
        validate_report_x87_effects(instruction,prepared->effects,*report_x87_before);
        prepared->validate();
    }
    if(pow_x87_before){
        validate_pow_x87_effects(instruction,prepared->effects,*pow_x87_before);
        prepared->validate();
    }
    if(double_sse_before){
        validate_double_sse_effects(instruction,prepared->effects,*double_sse_before);
        prepared->validate(); // both generations after every provider callback
    }
    if(fmod_x87_before){
        validate_fmod_x87_effects(instruction,prepared->effects,*fmod_x87_before);
        prepared->validate();
    }
    // FC_FLD32_ADDITIVE_PREPARE_BEGIN
    if (instruction.opcode == Op::Fld32) {
        validate_fld32_effects(instruction, prepared->effects, *this);
        prepared->validate(); // validator provider callbacks may mutate either state
    }
    if(rsqrt_before){if(instruction.opcode==Op::Rsqrtss)validate_rsqrtss_effects(instruction,prepared->effects);else validate_rsqrtps_effects(instruction,prepared->effects);prepared->validate();}
    if(raw80_before){validate_raw80_effects(instruction,prepared->effects,*raw80_before);prepared->validate();}
    // FC_FLD32_ADDITIVE_PREPARE_END
    // FC_MULPS28_ADDITIVE_PREPARE_BEGIN
    if (packed_arithmetic(instruction.opcode)) {
        if(instruction.opcode==Op::CmpEqPs)validate_cmpeqps_effects(instruction,prepared->effects,*packed_before);
        else {
            validate_packed_arithmetic_effects(instruction, prepared->effects, *packed_before);
            if(instruction.opcode==Op::CmpNeqSs||instruction.opcode==Op::CmpLePs||instruction.opcode==Op::CmpLeSs)for(U n=0;n<prepared->effects.write_count;++n){
                const auto& write=prepared->effects.writes[n];
                if(write.field==Key{Field::XmmRegister,instruction.xmm_destination}){
                    for(U offset=0;offset<write.captured.size;offset+=4){
                        U mask=0;for(U b=0;b<4;++b)mask|=U(write.captured.bytes[offset+b])<<(b*8);
                        if(mask!=0&&mask!=0xFFFFFFFFu)unsupported("legacy SSE comparison requires complete boolean lane masks");
                    }
                }
            }
        }
        prepared->validate(); // both generations after validator input callbacks
    }
    // FC_MULPS28_ADDITIVE_PREPARE_END
    prepared->staged = impl_->fields;
    for (std::size_t i = 0; i < prepared->effects.write_count; ++i) {
        const auto& write = prepared->effects.writes[i];
        assign(prepared->staged, write.field, write.offset, {write.captured.bytes.data(), write.captured.size});
    }
    for (std::size_t i = 0; i < prepared->effects.unbound_environment_count; ++i)
        prepared->staged[field_index(prepared->effects.unbound_environment_fields[i])] = {};
    return CandidateNativePreparedFpInstruction(std::move(prepared));
}
void CandidateNativeFpState::commit_instruction(CandidateNativePreparedFpInstruction& prepared,
    CandidateNativeConditionState& conditions) {
    if (!prepared.impl_) unsupported("committed a moved prepared FP instruction");
    auto& ticket = *prepared.impl_; ticket.validate();
    if (ticket.fp.lock() != impl_->guard || ticket.conditions.lock() != conditions.impl_->guard)
        unsupported("prepared FP instruction belongs to a foreign state");
    can_advance(*impl_->guard); can_advance(*conditions.impl_->guard);
    // All validation/allocation precedes this point. Fixed cells and integral
    // condition updates apply together without allocation or callbacks.
    impl_->fields.swap(ticket.staged);
    const auto writes = ticket.effects.conditions;
    conditions.impl_->known = (conditions.impl_->known & ~writes.undefined_mask) | writes.known_mask;
    conditions.impl_->value = (conditions.impl_->value & ~writes.known_mask) | (writes.value & writes.known_mask);
    ++impl_->guard->generation; ++conditions.impl_->guard->generation; ticket.committed = true;
}
void CandidateNativeFpState::begin_opaque_call(const Call& call) { begin_call(*impl_->guard, impl_->calls, impl_->last_issued, call); }
void CandidateNativeFpState::validate_opaque_call(const Call& call) const { validate_call(*impl_->guard, impl_->calls, call); }
void CandidateNativeFpState::complete_opaque_call(const Call& call) {
    validate_opaque_call(call);
    auto fields = deferred_fields(impl_->inputs, impl_->guard, call.phase);
    impl_->fields.swap(fields); impl_->calls.pop_back(); ++impl_->guard->generation;
}
void CandidateNativeFpState::fail_opaque_call(const Call&) noexcept { impl_->guard->poisoned = true; }

CandidateNativeConditionState::CandidateNativeConditionState(W invocation) : impl_(std::make_unique<Impl>(invocation)) {}
CandidateNativeConditionState::~CandidateNativeConditionState() = default;
void CandidateNativeConditionState::apply(CandidateNativeConditionWrites writes) {
    can_advance(*impl_->guard); validate_conditions(writes);
    if ((writes.known_mask | writes.undefined_mask) == 0) return;
    impl_->known = (impl_->known & ~writes.undefined_mask) | writes.known_mask;
    impl_->value = (impl_->value & ~writes.known_mask) | (writes.value & writes.known_mask);
    ++impl_->guard->generation;
}
U CandidateNativeConditionState::read(U required) const {
    alive(*impl_->guard);
    if ((required & ~flags) != 0 || (required & ~impl_->known) != 0) unsupported("native condition consumer requires undefined input");
    return impl_->value & required;
}
void CandidateNativeConditionState::begin_opaque_call(const Call& call) { begin_call(*impl_->guard, impl_->calls, impl_->last_issued, call); }
void CandidateNativeConditionState::validate_opaque_call(const Call& call) const { validate_call(*impl_->guard, impl_->calls, call); }
void CandidateNativeConditionState::complete_opaque_call_validated(const Call&) noexcept {
    impl_->known = 0; impl_->value = 0; impl_->calls.pop_back(); ++impl_->guard->generation;
}
void CandidateNativeConditionState::fail_opaque_call(const Call&) noexcept { impl_->guard->poisoned = true; }

namespace {
class GpSnapshot final : public CandidateNativeGpReadView {
public:
    std::array<std::unique_ptr<CandidateNativeDeferredWord>, 8> words;
    U read_register(CandidateNativeRegister reg) const override {
        const auto index = static_cast<std::size_t>(reg);
        if (index >= words.size()) unsupported("invalid retained reporter GP register");
        return words[index]->read();
    }
    // Self-assignment checks the existing weak CPU lifetime without acquiring
    // a native register value or allocating a new snapshot.
    bool cpu_live() noexcept {
        try { *words[0] = *words[0]; return true; } catch (...) { return false; }
    }
};
} // namespace
struct CandidateNativeOpaqueFpCall::Impl {
    Call call;
    CandidateNativeAbiState* cpu;
    CandidateNativeFpState* fp;
    CandidateNativeConditionState* conditions;
    std::weak_ptr<Guard> fp_guard;
    std::weak_ptr<Guard> condition_guard;
    GpSnapshot gp;
    std::unique_ptr<CandidateNativeFpReadView> fp_view;
    std::unique_ptr<CandidateNativeMathReporterContext> context;
    bool active = false;
};
CandidateNativeOpaqueFpCall::CandidateNativeOpaqueFpCall(const Call& call, CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp, CandidateNativeConditionState& conditions) {
    try {
        impl_ = std::make_unique<Impl>();
        impl_->call = call; impl_->cpu = &cpu; impl_->fp = &fp; impl_->conditions = &conditions;
        impl_->fp_guard = fp.impl_->guard; impl_->condition_guard = conditions.impl_->guard;
        const auto native = cpu.primitive_context(call);
        fp.begin_opaque_call(call); conditions.begin_opaque_call(call);
        for (std::size_t i = 0; i < impl_->gp.words.size(); ++i)
            impl_->gp.words[i] = std::make_unique<CandidateNativeDeferredWord>(cpu.reg(static_cast<CandidateNativeRegister>(i)));
        impl_->fp_view = fp.snapshot_view();
        impl_->context = std::make_unique<CandidateNativeMathReporterContext>(CandidateNativeMathReporterContext{native, impl_->gp, *impl_->fp_view});
        impl_->active = true;
    } catch (...) {
        cpu.fail_opaque_call(call); fp.fail_opaque_call(call); conditions.fail_opaque_call(call); throw;
    }
}
CandidateNativeOpaqueFpCall::~CandidateNativeOpaqueFpCall() { fail(); }
const CandidateNativeMathReporterContext& CandidateNativeOpaqueFpCall::context() const {
    if (!impl_ || !impl_->active) unsupported("reporter context is no longer active");
    const auto f = live(impl_->fp_guard); const auto c = live(impl_->condition_guard);
    if (!impl_->gp.cpu_live()) unsupported("opaque FP call CPU invocation expired or failed");
    (void)impl_->cpu->primitive_context(impl_->call); return *impl_->context;
}
void CandidateNativeOpaqueFpCall::complete() {
    if (!impl_ || !impl_->active) unsupported("opaque FP call already completed or failed");
    try {
        const auto f = live(impl_->fp_guard); const auto c = live(impl_->condition_guard);
        if (!impl_->gp.cpu_live()) unsupported("opaque FP call CPU invocation expired or failed");
        (void)impl_->cpu->primitive_context(impl_->call);
        impl_->fp->validate_opaque_call(impl_->call); impl_->conditions->validate_opaque_call(impl_->call);
        impl_->cpu->complete_opaque_call(impl_->call);
        impl_->fp->complete_opaque_call(impl_->call);
        impl_->conditions->complete_opaque_call_validated(impl_->call);
        impl_->active = false;
    } catch (...) { fail(); throw; }
}
void CandidateNativeOpaqueFpCall::fail() noexcept {
    if (!impl_ || !impl_->active) return;
    impl_->active = false;
    if (impl_->gp.cpu_live()) impl_->cpu->fail_opaque_call(impl_->call);
    if (const auto fp = impl_->fp_guard.lock()) impl_->fp->fail_opaque_call(impl_->call);
    if (const auto conditions = impl_->condition_guard.lock()) impl_->conditions->fail_opaque_call(impl_->call);
}
} // namespace fc

// FC_LARGE108_ADDITIVE_STATE_BEGIN
namespace fc {
struct CandidateNativeLargeFpPrepared::Impl {
    std::weak_ptr<Guard> fp;
    std::weak_ptr<Guard> conditions;
    W fp_generation = 0;
    W condition_generation = 0;
    Fields staged;
    CandidateNativeLargeFpEffects effects;
    bool committed = false;
    void validate() const {
        const auto f = live(fp); const auto c = live(conditions);
        if (committed || f->generation != fp_generation || c->generation != condition_generation)
            unsupported("prepared Large108 instruction is stale or already committed");
    }
};
CandidateNativeLargeFpPrepared::CandidateNativeLargeFpPrepared(std::unique_ptr<Impl> impl) noexcept
    : impl_(std::move(impl)) {}
CandidateNativeLargeFpPrepared::~CandidateNativeLargeFpPrepared() = default;
CandidateNativeLargeFpPrepared::CandidateNativeLargeFpPrepared(CandidateNativeLargeFpPrepared&&) noexcept = default;
CandidateNativeLargeFpPrepared& CandidateNativeLargeFpPrepared::operator=(CandidateNativeLargeFpPrepared&&) noexcept = default;
CandidateNativeFpCompletion CandidateNativeLargeFpPrepared::completion() const {
    if (!impl_) unsupported("consumed a moved Large108 instruction");
    impl_->validate(); return impl_->effects.completion;
}
CandidateNativeFpWriteback CandidateNativeLargeFpPrepared::writeback() const {
    if (!impl_) unsupported("consumed a moved Large108 instruction");
    impl_->validate(); return impl_->effects.writeback;
}
CandidateNativeFpResultDestination CandidateNativeLargeFpPrepared::result_destination() const {
    if (!impl_) unsupported("consumed a moved Large108 instruction");
    impl_->validate(); return impl_->effects.result_destination;
}
std::optional<CandidateNativeX87Image108> CandidateNativeLargeFpPrepared::captured_output_bytes() const {
    if (!impl_) unsupported("consumed a moved Large108 instruction");
    impl_->validate(); return impl_->effects.memory_output;
}
std::optional<CandidateNativeFpDelivery> CandidateNativeLargeFpPrepared::delivery() const {
    if (!impl_) unsupported("consumed a moved Large108 instruction");
    impl_->validate(); return impl_->effects.delivery;
}
CandidateNativeLargeFpPrepared prepare_native_large_fp_instruction(
    CandidateNativeFpState& fp, CandidateNativeConditionState& conditions,
    const CandidateNativeLargeFpInstruction& instruction, CandidateNativeLargeFpInstructionBackend& backend) {
    can_advance(*fp.impl_->guard); can_advance(*conditions.impl_->guard);
    if (fp.impl_->guard->invocation != conditions.impl_->guard->invocation)
        unsupported("Large108 preparation crosses condition invocation");
    large_fp_detail::validate_instruction(instruction);
    auto ticket = std::make_unique<CandidateNativeLargeFpPrepared::Impl>();
    ticket->fp = fp.impl_->guard; ticket->conditions = conditions.impl_->guard;
    ticket->fp_generation = fp.impl_->guard->generation;
    ticket->condition_generation = conditions.impl_->guard->generation;
    ticket->effects = backend.prepare_large_instruction(instruction, fp);
    ticket->validate();
    large_fp_detail::validate_effects(instruction, ticket->effects, fp);
    ticket->validate();
    ticket->staged = fp.impl_->fields;
    for (std::size_t i = 0; i < ticket->effects.write_count; ++i) {
        const auto& write = ticket->effects.writes[i];
        assign(ticket->staged, write.field, write.offset,
            {write.captured.bytes.data(), write.captured.size});
    }
    return CandidateNativeLargeFpPrepared(std::move(ticket));
}
void commit_native_large_fp_instruction(CandidateNativeFpState& fp,
    CandidateNativeConditionState& conditions, CandidateNativeLargeFpPrepared& prepared) {
    if (!prepared.impl_) unsupported("committed a moved Large108 instruction");
    auto& ticket = *prepared.impl_; ticket.validate();
    if (ticket.fp.lock() != fp.impl_->guard || ticket.conditions.lock() != conditions.impl_->guard)
        unsupported("prepared Large108 instruction belongs to a foreign state");
    can_advance(*fp.impl_->guard); can_advance(*conditions.impl_->guard);
    // All possible failure/allocation/callback work precedes this fixed swap.
    // Neither image instruction changes integer condition known/value bits.
    fp.impl_->fields.swap(ticket.staged);
    ++fp.impl_->guard->generation; ++conditions.impl_->guard->generation;
    ticket.committed = true;
}
} // namespace fc
// FC_LARGE108_ADDITIVE_STATE_END
// FC_ENV28_ADDITIVE_STATE_BEGIN
namespace fc {
struct CandidateNativeEnvFpPrepared::Impl {
    std::weak_ptr<Guard> fp,conditions;
    W fp_generation=0,condition_generation=0;
    Fields staged;
    CandidateNativeEnvFpEffects effects;
    bool committed=false;
    void validate()const{
        const auto f=live(fp),c=live(conditions);
        if(committed||f->generation!=fp_generation||c->generation!=condition_generation)
            unsupported("prepared ENV28 instruction is stale or already committed");
    }
    struct Read final:CandidateNativeFpReadView {
        std::unique_ptr<CandidateNativeFpReadView> owned;
        const Impl& ticket;
        Read(std::unique_ptr<CandidateNativeFpReadView> snapshot,const Impl& owner)
            :owned(std::move(snapshot)),ticket(owner){}
        Bytes read_field(Key key,U offset,U count)const override{
            ticket.validate();const Bytes value=owned->read_field(key,offset,count);ticket.validate();return value;
        }
    };
};
CandidateNativeEnvFpPrepared::CandidateNativeEnvFpPrepared(std::unique_ptr<Impl> impl)noexcept:impl_(std::move(impl)){}
CandidateNativeEnvFpPrepared::~CandidateNativeEnvFpPrepared()=default;
CandidateNativeEnvFpPrepared::CandidateNativeEnvFpPrepared(CandidateNativeEnvFpPrepared&&)noexcept=default;
CandidateNativeEnvFpPrepared& CandidateNativeEnvFpPrepared::operator=(CandidateNativeEnvFpPrepared&&)noexcept=default;
CandidateNativeFpCompletion CandidateNativeEnvFpPrepared::completion()const{
    if(!impl_)unsupported("consumed a moved ENV28 instruction");impl_->validate();return impl_->effects.completion;
}
CandidateNativeFpWriteback CandidateNativeEnvFpPrepared::writeback()const{
    if(!impl_)unsupported("consumed a moved ENV28 instruction");impl_->validate();return impl_->effects.writeback;
}
CandidateNativeFpResultDestination CandidateNativeEnvFpPrepared::result_destination()const{
    if(!impl_)unsupported("consumed a moved ENV28 instruction");impl_->validate();return impl_->effects.result_destination;
}
std::optional<CandidateNativeEnvFpStore> CandidateNativeEnvFpPrepared::captured_output()const{
    if(!impl_)unsupported("consumed a moved ENV28 instruction");impl_->validate();return impl_->effects.memory_output;
}
std::uint16_t CandidateNativeEnvFpPrepared::pending_x87_causes_after()const{
    if(!impl_)unsupported("consumed a moved ENV28 instruction");impl_->validate();return impl_->effects.pending_x87_causes_after;
}
std::optional<CandidateNativeFpDelivery> CandidateNativeEnvFpPrepared::delivery()const{
    if(!impl_)unsupported("consumed a moved ENV28 instruction");impl_->validate();return impl_->effects.delivery;
}
CandidateNativeEnvFpPrepared prepare_native_environment_fp_instruction(
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const CandidateNativeEnvFpInstruction& instruction,CandidateNativeEnvFpInstructionBackend& backend){
    // The caller's const reference may alias storage changed by callbacks.
    // Capture the entire packet once, before preflight or any provider read.
    const CandidateNativeEnvFpInstruction request=instruction;
    can_advance(*fp.impl_->guard);can_advance(*conditions.impl_->guard);
    if(fp.impl_->guard->invocation!=conditions.impl_->guard->invocation)
        unsupported("ENV28 preparation crosses condition invocation");
    environment_fp_detail::validate_instruction(request);
    auto ticket=std::make_unique<CandidateNativeEnvFpPrepared::Impl>();
    ticket->fp=fp.impl_->guard;ticket->conditions=conditions.impl_->guard;
    ticket->fp_generation=fp.impl_->guard->generation;ticket->condition_generation=conditions.impl_->guard->generation;
    CandidateNativeEnvFpPrepared::Impl::Read before(fp.snapshot_view(),*ticket);
    environment_fp_detail::validate_current(before);
    ticket->validate();ticket->effects=backend.prepare_environment_instruction(request,before);ticket->validate();
    environment_fp_detail::validate_effects(request,ticket->effects,before);ticket->validate();
    ticket->staged=fp.impl_->fields;
    for(std::size_t n=0;n<ticket->effects.write_count;++n){const auto& write=ticket->effects.writes[n];
        assign(ticket->staged,write.field,write.offset,{write.captured.bytes.data(),write.captured.size});}
    return CandidateNativeEnvFpPrepared(std::move(ticket));
}
void commit_native_environment_fp_instruction(CandidateNativeFpState& fp,
    CandidateNativeConditionState& conditions,CandidateNativeEnvFpPrepared& prepared){
    if(!prepared.impl_)unsupported("committed a moved ENV28 instruction");
    auto& ticket=*prepared.impl_;ticket.validate();
    if(ticket.fp.lock()!=fp.impl_->guard||ticket.conditions.lock()!=conditions.impl_->guard)
        unsupported("prepared ENV28 instruction belongs to foreign states");
    can_advance(*fp.impl_->guard);can_advance(*conditions.impl_->guard);
    // All failures, allocation, input callbacks and output publication precede
    // this fixed nonthrowing swap. Integer condition values remain unchanged.
    fp.impl_->fields.swap(ticket.staged);++fp.impl_->guard->generation;++conditions.impl_->guard->generation;
    ticket.committed=true;
}
} // namespace fc
// FC_ENV28_ADDITIVE_STATE_END
