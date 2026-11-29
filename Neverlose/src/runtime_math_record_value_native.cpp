#include "fc/runtime_math_record_value_native.hpp"
// FC_RECORD_VALUE_SLOT_INCLUDE_BEGIN
#include "fc/runtime_math_record_slot_native.hpp"
// FC_RECORD_VALUE_SLOT_INCLUDE_END

#ifndef FC_RUNTIME_MATH_RECORD_VALUE_TRACE
#define FC_RUNTIME_MATH_RECORD_VALUE_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

namespace fc { namespace {
using U = std::uint32_t;
using R = CandidateNativeRegister;
using Evidence = RuntimeMathRecordValueNativeEvidenceCallee;

[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}

class RecordValueSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    RuntimeMathRecordValueNativeUnresolvedCallBindings& unresolved;

    U word(U address, bool stack) {
        const auto bytes = stack ? cpu.read_stack_bytes(address, 4)
                                 : cpu.storage().read_bytes(address, 4);
        if (bytes.size() != 4)
            unsupported("record-value source requires an exact checked DWORD");
        U value = 0;
        for (U i = 0; i < 4; ++i) value |= U(bytes[i]) << (8 * i);
        return value;
    }
    void push_current_pointee() {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const CandidateNativeDeferredWord saved_address(cpu.reg(R::Eax));
        const U sp = saved_sp.read(), address = saved_address.read();
        const U value = word(address, false);
        cpu.push_word_with_captured_esp(sp, value);
    }
    void call_lower(U site) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp = saved_sp.read();
        const auto call = cpu.begin_call_with_captured_esp(site, 5, sp);
        CandidateNativeOpaqueFpCall joint(call, cpu, fp, conditions);
        unresolved.unresolved_direct_call(Evidence::Direct4202a19c, joint.context());
        joint.complete();
    }
public:
    RecordValueSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu, CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        RuntimeMathRecordValueNativeUnresolvedCallBindings& unresolved)
        : entered(call), cpu(cpu), fp(fp), conditions(conditions), unresolved(unresolved) {
        (void)cpu.primitive_context(entered);
        if (cpu.reg(R::Esp).read() != entered.entry_esp)
            unsupported("record-value entry ESP differs from its issued CALL");
    }
    void run() {
        U pc = 0x4203E007u;
        for (;;) {
            FC_RUNTIME_MATH_RECORD_VALUE_TRACE(pc,cpu,fp,conditions);
            switch (pc) {
            case 0x4203E007u: { // mov eax, dword ptr [ebp + 0x10]
                const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
                const U address = saved_bp.read() + 0x10u;
                const U value = word(address, true);
                cpu.define_register(R::Eax, value); pc = 0x4203E00Au; break;
            }
            case 0x4203E00Au: { // push dword ptr [eax]
                push_current_pointee(); pc = 0x4203E00Cu; break;
            }
            case 0x4203E00Cu: { // call 0x4202a19c
                call_lower(pc); pc = 0x4203E011u; break;
            }
            case 0x4203E011u: { // pop ecx
                cpu.define_register(R::Ecx, cpu.pop_word()); pc = 0x4203E012u; break;
            }
            case 0x4203E012u: { // ret
                cpu.return_from_closed(entered.return_eip, 0); return;
            }
            default:
                unsupported("record-value source reached an unselected row");
            }
        }
    }
};
} // namespace

void apply_runtime_math_record_value_4203e007_ordinary(
    const CandidateNativeCallBoundary& call, CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp, CandidateNativeConditionState& conditions,
    RuntimeMathRecordValueNativeUnresolvedCallBindings& bindings) {
    RecordValueSource(call, cpu, fp, conditions, bindings).run();
}
// FC_RECORD_VALUE_SLOT_SOURCE_BEGIN
namespace {
class RequiredRecordValueSlotSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    RuntimeMathRecordSlotNativeUnresolvedCallBindings& slot_calls;

    U word(U address, bool stack) {
        const auto bytes = stack ? cpu.read_stack_bytes(address, 4)
                                 : cpu.storage().read_bytes(address, 4);
        if (bytes.size() != 4)
            unsupported("record-value source requires an exact checked DWORD");
        U value = 0;
        for (U i = 0; i < 4; ++i) value |= U(bytes[i]) << (8 * i);
        return value;
    }
    void push_current_pointee() {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const CandidateNativeDeferredWord saved_address(cpu.reg(R::Eax));
        const U sp = saved_sp.read(), address = saved_address.read();
        const U value = word(address, false);
        cpu.push_word_with_captured_esp(sp, value);
    }
    void call_lower(U site) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp = saved_sp.read();
        const auto call = cpu.begin_call_with_captured_esp(site, 5, sp);
        apply_runtime_math_record_slot_4202a19c_ordinary(
            call, cpu, fp, conditions, slot_calls);
    }
public:
    RequiredRecordValueSlotSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu, CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathRecordValueSlotSourceNativeComponents& components)
        : entered(call), cpu(cpu), fp(fp), conditions(conditions), slot_calls(components.slot_calls) {
        (void)cpu.primitive_context(entered);
        if (cpu.reg(R::Esp).read() != entered.entry_esp)
            unsupported("record-value entry ESP differs from its issued CALL");
    }
    void run() {
        U pc = 0x4203E007u;
        for (;;) {
            FC_RUNTIME_MATH_RECORD_VALUE_TRACE(pc,cpu,fp,conditions);
            switch (pc) {
            case 0x4203E007u: { // mov eax, dword ptr [ebp + 0x10]
                const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
                const U address = saved_bp.read() + 0x10u;
                const U value = word(address, true);
                cpu.define_register(R::Eax, value); pc = 0x4203E00Au; break;
            }
            case 0x4203E00Au: { // push dword ptr [eax]
                push_current_pointee(); pc = 0x4203E00Cu; break;
            }
            case 0x4203E00Cu: { // call 0x4202a19c
                call_lower(pc); pc = 0x4203E011u; break;
            }
            case 0x4203E011u: { // pop ecx
                cpu.define_register(R::Ecx, cpu.pop_word()); pc = 0x4203E012u; break;
            }
            case 0x4203E012u: { // ret
                cpu.return_from_closed(entered.return_eip, 0); return;
            }
            default:
                unsupported("record-value source reached an unselected row");
            }
        }
    }
};
} // namespace
void apply_runtime_math_record_value_4203e007_ordinary(
    const CandidateNativeCallBoundary& call, CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp, CandidateNativeConditionState& conditions,
    const RuntimeMathRecordValueSlotSourceNativeComponents& components) {
    RequiredRecordValueSlotSource(call, cpu, fp, conditions, components).run();
}
// FC_RECORD_VALUE_SLOT_SOURCE_END
} // namespace fc
