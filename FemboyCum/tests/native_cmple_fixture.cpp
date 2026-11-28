#include "native_cmple_fixture.hpp"
#include <cstring>
#include <intrin.h>

namespace {
using U = std::uint32_t;
using B = fc::CandidateNativeFpBytes;
using F = fc::CandidateNativeFpField;
using K = fc::CandidateNativeFpFieldKey;
struct alignas(16) Image { std::array<std::uint8_t, 512> bytes{}; };

[[noreturn]] void reject(const char* reason) { throw fc::UnsupportedCandidateNativeAbiPath(reason); }
U word(const std::uint8_t* p) {
    U v = 0;
    for (U i = 0; i < 4; ++i) v |= U(p[i]) << (8 * i);
    return v;
}
void put(std::uint8_t* p, U value) {
    for (U i = 0; i < 4; ++i) p[i] = static_cast<std::uint8_t>(value >> (8 * i));
}
B owned(const std::uint8_t* p, U count) {
    B result{};
    result.size = static_cast<std::uint8_t>(count);
    for (U i = 0; i < count; ++i) result.bytes[i] = p[i];
    return result;
}

// No C++ statement, call, allocation, scalar FP operation or waiting x87
// instruction occurs between the input restore and the saved-host restore.
extern "C" __declspec(noinline) void native_cmpleps_self_machine(
    const void* input, void* output, const void* saved, void* restored) {
    __asm {
        mov eax, input
        fxrstor [eax]
        cmpleps xmm0, xmm0
        mov eax, output
        fxsave [eax]
        mov eax, saved
        fxrstor [eax]
        mov eax, restored
        fxsave [eax]
    }
}
extern "C" __declspec(noinline) void native_cmpleps_distinct_machine(
    const void* input, void* output, const void* saved, void* restored) {
    __asm {
        mov eax, input
        fxrstor [eax]
        cmpleps xmm1, xmm0
        mov eax, output
        fxsave [eax]
        mov eax, saved
        fxrstor [eax]
        mov eax, restored
        fxsave [eax]
    }
}
extern "C" __declspec(noinline) void native_cmpleps_memory_machine(
    const void* input, const void* operand, void* output, const void* saved, void* restored) {
    __asm {
        mov eax, input
        mov edx, operand
        fxrstor [eax]
        cmpleps xmm0, xmmword ptr [edx]
        mov eax, output
        fxsave [eax]
        mov eax, saved
        fxrstor [eax]
        mov eax, restored
        fxsave [eax]
    }
}
// No C++ statement, call, allocation, scalar FP operation or waiting x87
// instruction occurs between the input restore and the saved-host restore.
extern "C" __declspec(noinline) void native_cmpless_self_machine(
    const void* input, void* output, const void* saved, void* restored) {
    __asm {
        mov eax, input
        fxrstor [eax]
        cmpless xmm0, xmm0
        mov eax, output
        fxsave [eax]
        mov eax, saved
        fxrstor [eax]
        mov eax, restored
        fxsave [eax]
    }
}
extern "C" __declspec(noinline) void native_cmpless_distinct_machine(
    const void* input, void* output, const void* saved, void* restored) {
    __asm {
        mov eax, input
        fxrstor [eax]
        cmpless xmm1, xmm0
        mov eax, output
        fxsave [eax]
        mov eax, saved
        fxrstor [eax]
        mov eax, restored
        fxsave [eax]
    }
}
extern "C" __declspec(noinline) void native_cmpless_memory_machine(
    const void* input, const void* operand, void* output, const void* saved, void* restored) {
    __asm {
        mov eax, input
        mov edx, operand
        fxrstor [eax]
        cmpless xmm0, dword ptr [edx]
        mov eax, output
        fxsave [eax]
        mov eax, saved
        fxrstor [eax]
        mov eax, restored
        fxsave [eax]
    }
}
}

NativeCmpLeFixture::NativeCmpLeFixture() {
    int leaf[4]{};
    __cpuid(leaf, 0);
    const U maximum_leaf = static_cast<U>(leaf[0]);
    std::memcpy(profile.vendor.data(), &leaf[1], 4);
    std::memcpy(profile.vendor.data() + 4, &leaf[3], 4);
    std::memcpy(profile.vendor.data() + 8, &leaf[2], 4);
    if (maximum_leaf < 1) reject("packed CMPLEPS/CMPLESS fixture requires CPUID feature information");
    __cpuid(leaf, 1);
    const U leaf1_eax = static_cast<U>(leaf[0]);
    const U leaf1_edx = static_cast<U>(leaf[3]);
    const U family = (leaf1_eax >> 8) & 15;
    profile.family = family + (family == 15 ? ((leaf1_eax >> 20) & 255) : 0);
    profile.model = (leaf1_eax >> 4) & 15;
    if (family == 6 || family == 15) profile.model |= ((leaf1_eax >> 16) & 15) << 4;
    profile.stepping = leaf1_eax & 15;
    if ((leaf1_edx & (7u << 24)) != (7u << 24))
        reject("packed CMPLEPS/CMPLESS fixture requires actual FXSAVE, SSE and SSE2 host support");
    Image host;
    _fxsave(host.bytes.data());
    const U raw_mask = word(host.bytes.data() + 28);
    profile.mxcsr_mask = raw_mask ? raw_mask : 0xFFBFu;
}

fc::CandidateNativeFpInstructionEffects NativeCmpLeFixture::prepare_instruction(
    const fc::CandidateNativeFpInstruction& instruction, const fc::CandidateNativeFpReadView& before) {
    using O = fc::CandidateNativeFpOperandKind;
    const bool minimum = instruction.opcode == fc::CandidateNativeFpOpcode::CmpLeSs;
    const U width=minimum?4u:16u;
    if ((!minimum && instruction.opcode != fc::CandidateNativeFpOpcode::CmpLePs) || instruction.xmm_destination >= 8 ||
        instruction.xmm_source >= 8 || instruction.logical_st_index != 0 ||
        (instruction.operand_kind != O::XmmRegister && instruction.operand_kind != O::CapturedMemory) ||
        (instruction.operand_kind == O::XmmRegister && instruction.captured_operand.size != 0) ||
        (instruction.operand_kind == O::CapturedMemory &&
            (instruction.captured_operand.size != width || instruction.xmm_source != 0)))
        reject("packed CMPLEPS/CMPLESS fixture requires exact register or captured-memory4 operands");
    const B control = before.read_field({F::Mxcsr, 0}, 0, 4);
    if (control.size != 4) reject("packed CMPLEPS/CMPLESS fixture needs exactly MXCSR4");
    const U mxcsr = word(control.bytes.data());
    if ((mxcsr & 0x1F80u) != 0x1F80u || (mxcsr & ~profile.mxcsr_mask) != 0)
        reject("packed CMPLEPS/CMPLESS fixture rejects unmasked or unsupported MXCSR before host scratch load");
    const B left = before.read_field({F::XmmRegister, instruction.xmm_destination}, 0, width);
    const B right = instruction.operand_kind == O::CapturedMemory ? instruction.captured_operand :
        before.read_field({F::XmmRegister, instruction.xmm_source}, 0, width);
    if (left.size != width || right.size != width) reject("packed CMPLEPS/CMPLESS fixture needs two exact low32 sources");

    Image host, input, output, restored;
    alignas(16) std::array<std::uint8_t, 16> memory_operand{};
    _fxsave(host.bytes.data());
    input = host;
    put(input.bytes.data() + 24, mxcsr);
    U branch = 0;
    U output_offset = 160;
    if (instruction.operand_kind == O::CapturedMemory) {
        branch = 2;
        std::memcpy(input.bytes.data() + 160, left.bytes.data(), width);
        std::memcpy(memory_operand.data(), right.bytes.data(), width);
        if (minimum) native_cmpless_memory_machine(input.bytes.data(), memory_operand.data(), output.bytes.data(),
            host.bytes.data(), restored.bytes.data());
        else native_cmpleps_memory_machine(input.bytes.data(), memory_operand.data(), output.bytes.data(),
            host.bytes.data(), restored.bytes.data());
    } else if (instruction.xmm_destination == instruction.xmm_source) {
        std::memcpy(input.bytes.data() + 160, left.bytes.data(), width);
        if (minimum) native_cmpless_self_machine(input.bytes.data(), output.bytes.data(), host.bytes.data(), restored.bytes.data());
        else native_cmpleps_self_machine(input.bytes.data(), output.bytes.data(), host.bytes.data(), restored.bytes.data());
    } else {
        branch = 1;
        output_offset = 176;
        std::memcpy(input.bytes.data() + 176, left.bytes.data(), width);
        std::memcpy(input.bytes.data() + 160, right.bytes.data(), width);
        if (minimum) native_cmpless_distinct_machine(input.bytes.data(), output.bytes.data(), host.bytes.data(), restored.bytes.data());
        else native_cmpleps_distinct_machine(input.bytes.data(), output.bytes.data(), host.bytes.data(), restored.bytes.data());
    }
    last_host_restored = std::memcmp(host.bytes.data(), restored.bytes.data(), 512) == 0;
    if (!last_host_restored) reject("packed CMPLEPS/CMPLESS fixture did not restore the complete saved host image");
    ++executions[minimum ? 1u : 0u][branch];
    fc::CandidateNativeFpInstructionEffects effects{};
    effects.completion = fc::CandidateNativeFpCompletion::Advanced;
    effects.writes[0] = {K{F::XmmRegister, instruction.xmm_destination}, 0,
        owned(output.bytes.data() + output_offset, width)};
    effects.writes[1] = {K{F::Mxcsr, 0}, 0, owned(output.bytes.data() + 24, 4)};
    effects.write_count = 2;
    return effects;
}
