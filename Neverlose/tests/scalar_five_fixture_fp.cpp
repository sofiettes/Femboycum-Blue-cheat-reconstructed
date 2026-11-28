#include "scalar_five_fixture_fp.hpp"
#include <array>
#include <xmmintrin.h>
namespace fc::fixtures {
namespace {
using U = std::uint32_t;
using O = CandidateNativeFpOpcode;
using F = CandidateNativeFpField;
using K = CandidateNativeFpFieldKey;
[[noreturn]] void reject(const char* reason) { throw UnsupportedCandidateNativeAbiPath(reason); }
U word(CandidateNativeFpBytes b) {
    if (b.size != 4) reject("scalar five fixture requires exactly four bytes");
    U value = 0; for (U n = 0; n < 4; ++n) value |= U(b.bytes[n]) << (8 * n); return value;
}
CandidateNativeFpBytes bits(U value) {
    CandidateNativeFpBytes b{}; b.size = 4;
    for (U n = 0; n < 4; ++n) b.bytes[n] = static_cast<std::uint8_t>(value >> (8 * n));
    return b;
}
}
CandidateNativeFpInstructionEffects ScalarFiveFixtureFp::prepare_instruction(
    const CandidateNativeFpInstruction& i, const CandidateNativeFpReadView& before) {
    switch (i.opcode) {
    case O::Addss: case O::Subss: case O::Sqrtss: case O::Divss: case O::CmpLtSs: break;
    default: reject("scalar five fixture does not implement an old or unrelated opcode");
    }
    if (i.xmm_destination >= 8 || i.xmm_source >= 8 ||
        (i.operand_kind != CandidateNativeFpOperandKind::XmmRegister && i.operand_kind != CandidateNativeFpOperandKind::CapturedMemory) ||
        (i.operand_kind == CandidateNativeFpOperandKind::XmmRegister && i.captured_operand.size != 0) ||
        (i.operand_kind == CandidateNativeFpOperandKind::CapturedMemory && i.captured_operand.size != 4))
        reject("scalar five fixture requires an exact low32 register or captured source");
    const U control = word(before.read_field({F::Mxcsr, 0}, 0, 4));
    if ((control & 0x1F80u) != 0x1F80u) reject("scalar five fixture does not execute unmasked requests");
    alignas(16) std::array<std::uint8_t, 512> mask_image{};
    auto* mask_address = mask_image.data();
    __asm { mov eax, mask_address }
    __asm { fxsave [eax] }
    U supported = U(mask_image[28]) | (U(mask_image[29]) << 8) | (U(mask_image[30]) << 16) | (U(mask_image[31]) << 24);
    if (supported == 0) supported = 0xFFBFu;
    if (control & ~supported) reject("scalar five fixture MXCSR is unsupported by the authored host");
    // SQRTSS replaces the low destination from its source; old destination is
    // not a consumed operand. Host scratch initialization is never source data.
    U left = 0;
    if (i.opcode != O::Sqrtss) left = word(before.read_field({F::XmmRegister, i.xmm_destination}, 0, 4));
    const U right = i.operand_kind == CandidateNativeFpOperandKind::CapturedMemory ? word(i.captured_operand) :
        word(before.read_field({F::XmmRegister, i.xmm_source}, 0, 4));
    const U host_control = _mm_getcsr();
    U result = 0, status = 0;
    _mm_setcsr(control);
    __asm { movd xmm0, left }
    __asm { movd xmm1, right }
    switch (i.opcode) {
    case O::Addss: __asm { addss xmm0, xmm1 } break;
    case O::Subss: __asm { subss xmm0, xmm1 } break;
    case O::Sqrtss: __asm { sqrtss xmm0, xmm1 } break;
    case O::Divss: __asm { divss xmm0, xmm1 } break;
    case O::CmpLtSs: __asm { cmpss xmm0, xmm1, 1 } break;
    default: break; // The opcode was validated before changing host MXCSR.
    }
    __asm { movd result, xmm0 }
    __asm { stmxcsr status }
    _mm_setcsr(host_control);
    CandidateNativeFpInstructionEffects e{};
    e.completion = CandidateNativeFpCompletion::Advanced;
    e.writes[0] = {K{F::XmmRegister, i.xmm_destination}, 0, bits(result)};
    e.writes[1] = {K{F::Mxcsr, 0}, 0, bits(status)};
    e.write_count = 2;
    return e;
}
}
