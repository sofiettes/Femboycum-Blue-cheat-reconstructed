#include "ucomiss_fixture_fp.hpp"
#include <array>
#include <xmmintrin.h>

namespace fc::fixtures {
namespace {
using U = std::uint32_t;
using Field = CandidateNativeFpField;
using Key = CandidateNativeFpFieldKey;
[[noreturn]] void reject(const char* why) { throw UnsupportedCandidateNativeAbiPath(why); }
U word(CandidateNativeFpBytes bytes) {
    if (bytes.size != 4) reject("UCOMISS fixture needs exactly four input bytes");
    U value = 0;
    for (U n = 0; n < 4; ++n) value |= U(bytes.bytes[n]) << (n * 8);
    return value;
}
CandidateNativeFpBytes bits(U value) {
    CandidateNativeFpBytes bytes{}; bytes.size = 4;
    for (U n = 0; n < 4; ++n) bytes.bytes[n] = static_cast<std::uint8_t>(value >> (n * 8));
    return bytes;
}
}
CandidateNativeFpInstructionEffects UcomissFixtureFp::prepare_instruction(
    const CandidateNativeFpInstruction& instruction, const CandidateNativeFpReadView& before) {
    if (instruction.opcode != CandidateNativeFpOpcode::Ucomiss ||
        instruction.operand_kind != CandidateNativeFpOperandKind::XmmRegister ||
        instruction.captured_operand.size != 0 || instruction.xmm_destination >= 8 || instruction.xmm_source >= 8)
        reject("UCOMISS fixture supports only the exact register-register opcode");
    const U supplied_mxcsr = word(before.read_field({Field::Mxcsr, 0}, 0, 4));
    if ((supplied_mxcsr & 0x1F80u) != 0x1F80u)
        reject("UCOMISS fixture does not execute unmasked SSE requests");
    const U left = word(before.read_field({Field::XmmRegister, instruction.xmm_destination}, 0, 4));
    const U right = word(before.read_field({Field::XmmRegister, instruction.xmm_source}, 0, 4));
    // FXSAVE probes the authored host's supported control mask. Its scratch
    // image is not source FP state and none of its x87/XMM bytes are published.
    __declspec(align(16)) std::array<std::uint8_t, 512> save{};
    auto* save_address = save.data();
    __asm { mov eax, save_address }
    __asm { fxsave [eax] }
    U supported = U(save[28]) | (U(save[29]) << 8) | (U(save[30]) << 16) | (U(save[31]) << 24);
    if (supported == 0) supported = 0xFFBFu;
    if ((supplied_mxcsr & ~supported) != 0) reject("UCOMISS fixture MXCSR is unsupported by the authored host");
    const U host_mxcsr = _mm_getcsr();
    U returned_conditions = 0, returned_mxcsr = 0;
    _mm_setcsr(supplied_mxcsr);
    __asm {
        movd xmm0, left
        movd xmm1, right
        ucomiss xmm0, xmm1
        pushfd
        pop eax
        mov returned_conditions, eax
        stmxcsr returned_mxcsr
    }
    _mm_setcsr(host_mxcsr);
    CandidateNativeFpInstructionEffects effects{};
    effects.completion = CandidateNativeFpCompletion::Advanced;
    effects.writes[0] = {Key{Field::Mxcsr, 0}, 0, bits(returned_mxcsr)};
    effects.write_count = 1;
    effects.conditions = {0x8D5u, returned_conditions & 0x8D5u, 0};
    return effects;
}
}
