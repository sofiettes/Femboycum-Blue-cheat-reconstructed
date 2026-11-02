#include "fc/candidate_primitive_bank.hpp"

#include <bit>
#include <cstring>
#include <emmintrin.h>
#include <xmmintrin.h>

namespace fc {
UnsupportedCandidatePrimitiveBankPath::UnsupportedCandidatePrimitiveBankPath(const char* reason)
    : std::runtime_error(reason) {}

namespace {
using U = std::uint32_t;
using F = __m128;
U arithmetic_shift(U value, unsigned count) noexcept {
    return std::bit_cast<U>(std::bit_cast<std::int32_t>(value) >> count);
}
F scalar_bits(U bits) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(std::bit_cast<std::int32_t>(bits)));
}
F quad(U a, U b, U c, U d) noexcept {
    return _mm_castsi128_ps(_mm_setr_epi32(std::bit_cast<std::int32_t>(a),
        std::bit_cast<std::int32_t>(b), std::bit_cast<std::int32_t>(c),
        std::bit_cast<std::int32_t>(d)));
}
U low_word(F value) noexcept {
    return std::bit_cast<U>(_mm_cvtsi128_si32(_mm_castps_si128(value)));
}
bool nan_bits(U value) noexcept {
    return (value & 0x7FFFFFFFu) > 0x7F800000u;
}
struct Flags {
    bool carry = false;
    bool zero = false;
    void compare(U a, U b) noexcept { carry = a < b; zero = a == b; }
    U subtract(U a, U b) noexcept { compare(a, b); return a - b; }
    void compare_scalar(F a, F b) noexcept {
        const bool unordered = nan_bits(low_word(a)) || nan_bits(low_word(b));
        carry = unordered || _mm_cvtss_f32(a) < _mm_cvtss_f32(b);
        zero = unordered || _mm_cvtss_f32(a) == _mm_cvtss_f32(b);
    }
};
class Memory {
public:
    explicit Memory(CandidateStorageEffects& storage) : storage_(storage) {}
    U word(U token) {
        const auto bytes = bind(token, 4); U value;
        std::memcpy(&value, bytes.data(), 4); return value;
    }
    void put(U token, U value) {
        const auto bytes = bind(token, 4); std::memcpy(bytes.data(), &value, 4);
    }
    F scalar(U token) { return scalar_bits(word(token)); }
    F low_pair(U token) {
        const auto bytes = bind(token, 8); F value = _mm_setzero_ps();
        std::memcpy(&value, bytes.data(), 8); return value;
    }
    F vector(U token, bool aligned) {
        alignment(token, aligned); const auto bytes = bind(token, 16); F value;
        std::memcpy(&value, bytes.data(), 16); return value;
    }
    void put_scalar(U token, F value) { put(token, low_word(value)); }
    void put_pair(U token, F value) {
        const auto bytes = bind(token, 8); std::memcpy(bytes.data(), &value, 8);
    }
    void put_vector(U token, F value, bool aligned) {
        alignment(token, aligned); const auto bytes = bind(token, 16);
        std::memcpy(bytes.data(), &value, 16);
    }
private:
    CandidateStorageEffects& storage_;
    std::span<std::uint8_t> bind(U token, U count) {
        auto bytes = storage_.bind_bytes(token, count);
        if (bytes.size() != count) throw UnsupportedCandidatePrimitiveBankPath("Incomplete primitive-bank storage binding");
        return bytes;
    }
    static void alignment(U token, bool aligned) {
        if (aligned && (token & 15u) != 0u)
            throw UnsupportedCandidatePrimitiveBankPath("Unaligned native primitive-bank MOVAPS token");
    }
};
} // namespace

std::uint32_t write_candidate_primitive_column_return_bits_ordinary(
    std::uint32_t argument_block, CandidateStorageEffects& storage) {
    Memory m(storage);
    const U index = m.word(argument_block + 8u); //41575440
    const U matrix = m.word(argument_block); //41575444
    const U vector = m.word(argument_block + 4u); //41575448
    const U column = index * 4u;
    m.put(matrix + column, m.word(vector));
    m.put(matrix + column + 0x10u, m.word(vector + 4u));
    m.put(matrix + column + 0x20u, m.word(vector + 8u));
    return index;
}

void build_candidate_primitive_bank_ordinary(std::uint32_t source_descriptor,
    CandidatePrimitiveBankCallFrame frame, CandidatePrimitiveStorageEffects& effects) {
    Memory m(effects);
    U sp = frame.stack_base;
    U eax = 0, ebx = 0, ecx = source_descriptor, edx = 0, esi = 0, edi = 0, ebp = 0;
    F xmm0 = _mm_setzero_ps(), xmm1 = _mm_setzero_ps(), xmm2 = _mm_setzero_ps(), xmm3 = _mm_setzero_ps();
    F xmm4 = _mm_setzero_ps(), xmm5 = _mm_setzero_ps(), xmm6 = _mm_setzero_ps(), xmm7 = _mm_setzero_ps();
    U call_destination = 0, call_value = 0, call_bytes = 0;
    Flags flags;
    // The provided S and incoming storage are the actual postprologue frame.
    edi = ecx; //41343D0A mov edi, ecx
    xmm1 = m.scalar(sp + 0xB4u); //41343D0C movss xmm1, dword ptr [esp + 0xb4]
    ebp = m.word(sp + 0xA8u); //41343D15 mov ebp, dword ptr [esp + 0xa8]
    eax = m.word(ecx + 0x4u); //41343D1C mov eax, dword ptr [ecx + 4]
    eax = flags.subtract(eax, m.word(ecx)); //41343D1F sub eax, dword ptr [ecx]
    eax = arithmetic_shift(eax, 6); //41343D21 sar eax, 6
    ecx = m.word(ebp); //41343D24 mov ecx, dword ptr [ebp]
    esi = m.word(ebp + 0x4u); //41343D27 mov esi, dword ptr [ebp + 4]
    edx = esi; //41343D2A mov edx, esi
    edx = flags.subtract(edx, ecx); //41343D2C sub edx, ecx
    edx = arithmetic_shift(edx, 4); //41343D2E sar edx, 4
    ebx = edx * 0xCCCCCCCDu; //41343D31 imul ebx, edx, 0xcccccccd
    edx = eax; //41343D37 mov edx, eax
    edx = flags.subtract(edx, ebx); //41343D39 sub edx, ebx
    if (!flags.carry) goto L_41343D4C; //41343D3B jae 0x41343d4c
    eax = eax + eax * 4u; //41343D3D lea eax, [eax + eax*4]
    eax = eax << 4; //41343D40 shl eax, 4
    ecx = ecx + eax; //41343D43 add ecx, eax
    m.put(ebp + 0x4u, ecx); //41343D45 mov dword ptr [ebp + 4], ecx
    ebx = ebp; //41343D48 mov ebx, ebp
    goto L_41343D95; //41343D4A jmp 0x41343d95
L_41343D4C:
    ebx = ebp; //41343D4C mov ebx, ebp
    if (flags.carry || flags.zero) goto L_41343D95; //41343D4E jbe 0x41343d95
    ebp = ebx; //41343D50 mov ebp, ebx
    ebx = m.word(ebx + 0x8u); //41343D52 mov ebx, dword ptr [ebx + 8]
    ebx = flags.subtract(ebx, ecx); //41343D55 sub ebx, ecx
    ebx = arithmetic_shift(ebx, 4); //41343D57 sar ebx, 4
    ecx = ebx * 0xCCCCCCCDu; //41343D5A imul ecx, ebx, 0xcccccccd
    flags.compare(ecx, eax); //41343D60 cmp ecx, eax
    if (!flags.carry) goto L_41343D73; //41343D62 jae 0x41343d73
    edx = sp + 0x3u; //41343D64 lea edx, [esp + 3]
    ecx = ebp; //41343D68 mov ecx, ebp
    sp -= 4u; m.put(sp, edx); //41343D6A push edx
    sp -= 4u; m.put(sp, eax); //41343D6B push eax
    eax = grow_candidate_primitive_storage_return_bits_ordinary(ecx, sp, effects); //41343D6C call 0x41342820
    sp += 8u; // Native growth RET8.
    goto L_41343D8A; //41343D71 jmp 0x41343d8a
L_41343D73:
    edx = edx << 4; //41343D73 shl edx, 4
    ebx = edx + edx * 4u; //41343D76 lea ebx, [edx + edx*4]
    sp -= 4u; m.put(sp, ebx); //41343D79 push ebx
    sp -= 4u; m.put(sp, 0x0u); //41343D7A push 0
    sp -= 4u; m.put(sp, esi); //41343D7C push esi
    call_destination = m.word(sp); call_value = m.word(sp + 4u); call_bytes = m.word(sp + 8u); //41343D7D call 0x4200cf20
    effects.fill_4200cf20(call_destination, call_value, call_bytes);
    sp = sp + 0xCu; //41343D82 add esp, 0xc
    esi = esi + ebx; //41343D85 add esi, ebx
    m.put(ebp + 0x4u, esi); //41343D87 mov dword ptr [ebp + 4], esi
L_41343D8A:
    ebx = ebp; //41343D8A mov ebx, ebp
    xmm1 = m.scalar(sp + 0xB4u); //41343D8C movss xmm1, dword ptr [esp + 0xb4]
L_41343D95:
    flags.compare_scalar(xmm1, scalar_bits(0x3F7FFFFEu)); //41343D95 ucomiss xmm1, dword ptr [0x4205af48]
    if (flags.carry) goto L_413440E5; //41343D9C jb 0x413440e5
    flags.compare_scalar(xmm1, scalar_bits(0x3F800001u)); //41343DA2 ucomiss xmm1, dword ptr [0x4206cf18]
    if (!flags.carry && !flags.zero) goto L_413440E5; //41343DA9 ja 0x413440e5
    eax = m.word(edi); //41343DAF mov eax, dword ptr [edi]
    ecx = m.word(edi + 0x4u); //41343DB1 mov ecx, dword ptr [edi + 4]
    flags.compare(eax, ecx); //41343DB4 cmp eax, ecx
    if (!flags.zero) goto L_41343F49; //41343DB6 jne 0x41343f49
    goto L_413444C7; //41343DBC jmp 0x413444c7
L_41343DD0:
    xmm3 = xmm7; //41343DD0 movaps xmm3, xmm7
    xmm0 = xmm5; //41343DD3 movaps xmm0, xmm5
    xmm0 = _mm_shuffle_ps(xmm0, xmm5, 0xFFu); //41343DD6 shufps xmm0, xmm5, 0xff
    xmm1 = xmm0; //41343DDA movaps xmm1, xmm0
    m.put_vector(sp + 0x28u, xmm0, false); //41343DDD movups xmmword ptr [esp + 0x28], xmm0
    xmm0 = xmm5; //41343DE2 movaps xmm0, xmm5
    xmm0 = _mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(xmm0), _mm_castps_pd(xmm5))); //41343DE5 unpckhpd xmm0, xmm5
    xmm7 = xmm0; //41343DE9 movaps xmm7, xmm0
    m.put_vector(sp + 0x4u, xmm0, false); //41343DEC movups xmmword ptr [esp + 4], xmm0
    xmm4 = xmm5; //41343DF1 movaps xmm4, xmm5
    xmm4 = _mm_shuffle_ps(xmm4, xmm5, 0x55u); //41343DF4 shufps xmm4, xmm5, 0x55
    m.put_vector(sp + 0x38u, xmm4, false); //41343DF8 movups xmmword ptr [esp + 0x38], xmm4
    xmm0 = m.scalar(edi + 0x8u); //41343DFD movss xmm0, dword ptr [edi + 8]
    xmm0 = _mm_mul_ss(xmm0, xmm5); //41343E02 mulss xmm0, xmm5
    xmm2 = m.scalar(edi + 0xCu); //41343E06 movss xmm2, dword ptr [edi + 0xc]
    xmm2 = _mm_mul_ss(xmm2, xmm4); //41343E0B mulss xmm2, xmm4
    xmm2 = _mm_add_ss(xmm2, xmm0); //41343E0F addss xmm2, xmm0
    xmm0 = m.scalar(edi + 0x10u); //41343E13 movss xmm0, dword ptr [edi + 0x10]
    xmm0 = _mm_mul_ss(xmm0, xmm7); //41343E18 mulss xmm0, xmm7
    xmm0 = _mm_add_ss(xmm0, xmm1); //41343E1C addss xmm0, xmm1
    xmm0 = _mm_add_ss(xmm0, xmm2); //41343E20 addss xmm0, xmm2
    xmm2 = xmm3; //41343E24 movaps xmm2, xmm3
    xmm1 = xmm3; //41343E27 movaps xmm1, xmm3
    xmm1 = _mm_shuffle_ps(xmm1, xmm3, 0x55u); //41343E2A shufps xmm1, xmm3, 0x55
    m.put_vector(sp + 0x18u, xmm1, false); //41343E2E movups xmmword ptr [esp + 0x18], xmm1
    m.put_scalar(edx + esi + 0x30u, xmm0); //41343E33 movss dword ptr [edx + esi + 0x30], xmm0
    xmm0 = m.scalar(edi + 0x8u); //41343E39 movss xmm0, dword ptr [edi + 8]
    xmm0 = _mm_mul_ss(xmm0, xmm3); //41343E3E mulss xmm0, xmm3
    xmm3 = m.scalar(edi + 0xCu); //41343E42 movss xmm3, dword ptr [edi + 0xc]
    xmm3 = _mm_mul_ss(xmm3, xmm1); //41343E47 mulss xmm3, xmm1
    xmm3 = _mm_add_ss(xmm3, xmm0); //41343E4B addss xmm3, xmm0
    xmm4 = xmm2; //41343E4F movaps xmm4, xmm2
    xmm4 = _mm_shuffle_ps(xmm4, xmm2, 0xFFu); //41343E52 shufps xmm4, xmm2, 0xff
    m.put_vector(sp + 0x58u, xmm4, false); //41343E56 movups xmmword ptr [esp + 0x58], xmm4
    xmm1 = xmm2; //41343E5B movaps xmm1, xmm2
    xmm1 = _mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(xmm1), _mm_castps_pd(xmm2))); //41343E5E unpckhpd xmm1, xmm2
    xmm0 = m.scalar(edi + 0x10u); //41343E62 movss xmm0, dword ptr [edi + 0x10]
    xmm0 = _mm_mul_ss(xmm0, xmm1); //41343E67 mulss xmm0, xmm1
    xmm0 = _mm_add_ss(xmm0, xmm4); //41343E6B addss xmm0, xmm4
    xmm0 = _mm_add_ss(xmm0, xmm3); //41343E6F addss xmm0, xmm3
    m.put_scalar(edx + esi + 0x34u, xmm0); //41343E73 movss dword ptr [edx + esi + 0x34], xmm0
    xmm3 = xmm6; //41343E79 movaps xmm3, xmm6
    xmm3 = _mm_shuffle_ps(xmm3, xmm6, 0x55u); //41343E7C shufps xmm3, xmm6, 0x55
    m.put_vector(sp + 0x48u, xmm3, false); //41343E80 movups xmmword ptr [esp + 0x48], xmm3
    xmm0 = m.scalar(edi + 0x8u); //41343E85 movss xmm0, dword ptr [edi + 8]
    xmm0 = _mm_mul_ss(xmm0, xmm6); //41343E8A mulss xmm0, xmm6
    xmm4 = m.scalar(edi + 0xCu); //41343E8E movss xmm4, dword ptr [edi + 0xc]
    xmm4 = _mm_mul_ss(xmm4, xmm3); //41343E93 mulss xmm4, xmm3
    xmm4 = _mm_add_ss(xmm4, xmm0); //41343E97 addss xmm4, xmm0
    xmm3 = xmm6; //41343E9B movaps xmm3, xmm6
    xmm3 = _mm_shuffle_ps(xmm3, xmm6, 0xFFu); //41343E9E shufps xmm3, xmm6, 0xff
    xmm0 = xmm6; //41343EA2 movaps xmm0, xmm6
    xmm0 = _mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(xmm0), _mm_castps_pd(xmm6))); //41343EA5 unpckhpd xmm0, xmm6
    xmm7 = m.scalar(edi + 0x10u); //41343EA9 movss xmm7, dword ptr [edi + 0x10]
    xmm7 = _mm_mul_ss(xmm7, xmm0); //41343EAE mulss xmm7, xmm0
    xmm7 = _mm_add_ss(xmm7, xmm3); //41343EB2 addss xmm7, xmm3
    xmm7 = _mm_add_ss(xmm7, xmm4); //41343EB6 addss xmm7, xmm4
    m.put_scalar(edx + esi + 0x38u, xmm7); //41343EBA movss dword ptr [edx + esi + 0x38], xmm7
    edi = m.word(eax + 0x30u); //41343EC0 mov edi, dword ptr [eax + 0x30]
    xmm5 = _mm_mul_ss(xmm5, m.scalar(edi + 0x14u)); //41343EC3 mulss xmm5, dword ptr [edi + 0x14]
    xmm7 = m.vector(sp + 0x38u, false); //41343EC8 movups xmm7, xmmword ptr [esp + 0x38]
    xmm7 = _mm_mul_ss(xmm7, m.scalar(edi + 0x18u)); //41343ECD mulss xmm7, dword ptr [edi + 0x18]
    xmm4 = m.vector(sp + 0x4u, false); //41343ED2 movups xmm4, xmmword ptr [esp + 4]
    xmm4 = _mm_mul_ss(xmm4, m.scalar(edi + 0x1Cu)); //41343ED7 mulss xmm4, dword ptr [edi + 0x1c]
    xmm4 = _mm_add_ss(xmm4, xmm7); //41343EDC addss xmm4, xmm7
    xmm5 = _mm_add_ss(xmm5, m.scalar(sp + 0x28u)); //41343EE0 addss xmm5, dword ptr [esp + 0x28]
    xmm5 = _mm_add_ss(xmm5, xmm4); //41343EE6 addss xmm5, xmm4
    m.put_scalar(edx + esi + 0x3Cu, xmm5); //41343EEA movss dword ptr [edx + esi + 0x3c], xmm5
    xmm4 = m.vector(sp + 0x18u, false); //41343EF0 movups xmm4, xmmword ptr [esp + 0x18]
    xmm4 = _mm_mul_ss(xmm4, m.scalar(edi + 0x18u)); //41343EF5 mulss xmm4, dword ptr [edi + 0x18]
    xmm1 = _mm_mul_ss(xmm1, m.scalar(edi + 0x1Cu)); //41343EFA mulss xmm1, dword ptr [edi + 0x1c]
    xmm1 = _mm_add_ss(xmm1, xmm4); //41343EFF addss xmm1, xmm4
    xmm2 = _mm_mul_ss(xmm2, m.scalar(edi + 0x14u)); //41343F03 mulss xmm2, dword ptr [edi + 0x14]
    xmm2 = _mm_add_ss(xmm2, m.scalar(sp + 0x58u)); //41343F08 addss xmm2, dword ptr [esp + 0x58]
    xmm2 = _mm_add_ss(xmm2, xmm1); //41343F0E addss xmm2, xmm1
    m.put_scalar(edx + esi + 0x40u, xmm2); //41343F12 movss dword ptr [edx + esi + 0x40], xmm2
    xmm6 = _mm_mul_ss(xmm6, m.scalar(edi + 0x14u)); //41343F18 mulss xmm6, dword ptr [edi + 0x14]
    xmm1 = m.vector(sp + 0x48u, false); //41343F1D movups xmm1, xmmword ptr [esp + 0x48]
    xmm1 = _mm_mul_ss(xmm1, m.scalar(edi + 0x18u)); //41343F22 mulss xmm1, dword ptr [edi + 0x18]
    xmm0 = _mm_mul_ss(xmm0, m.scalar(edi + 0x1Cu)); //41343F27 mulss xmm0, dword ptr [edi + 0x1c]
    xmm0 = _mm_add_ss(xmm0, xmm1); //41343F2C addss xmm0, xmm1
    xmm6 = _mm_add_ss(xmm6, xmm3); //41343F30 addss xmm6, xmm3
    xmm6 = _mm_add_ss(xmm6, xmm0); //41343F34 addss xmm6, xmm0
    m.put_scalar(edx + esi + 0x44u, xmm6); //41343F38 movss dword ptr [edx + esi + 0x44], xmm6
    eax = eax + 0x40u; //41343F3E add eax, 0x40
    flags.compare(eax, ecx); //41343F41 cmp eax, ecx
    if (flags.zero) goto L_413444C7; //41343F43 je 0x413444c7
L_41343F49:
    edi = m.word(eax + 0x30u); //41343F49 mov edi, dword ptr [eax + 0x30]
    esi = m.word(eax + 0x34u); //41343F4C mov esi, dword ptr [eax + 0x34]
    edx = m.word(ebx); //41343F4F mov edx, dword ptr [ebx]
    esi = esi + esi * 4u; //41343F51 lea esi, [esi + esi*4]
    esi = esi << 4; //41343F54 shl esi, 4
    edi = m.word(edi); //41343F57 mov edi, dword ptr [edi]
    edi = edi + edi * 2u; //41343F59 lea edi, [edi + edi*2]
    edi = edi << 4; //41343F5C shl edi, 4
    ebp = m.word(sp + 0xACu); //41343F5F mov ebp, dword ptr [esp + 0xac]
    xmm0 = m.vector(ebp + edi, true); //41343F66 movaps xmm0, xmmword ptr [ebp + edi]
    xmm1 = m.vector(ebp + edi + 0x10u, true); //41343F6B movaps xmm1, xmmword ptr [ebp + edi + 0x10]
    m.put_vector(edx + esi, xmm0, true); //41343F70 movaps xmmword ptr [edx + esi], xmm0
    m.put_vector(edx + esi + 0x10u, xmm1, true); //41343F74 movaps xmmword ptr [edx + esi + 0x10], xmm1
    xmm0 = m.vector(ebp + edi + 0x20u, true); //41343F79 movaps xmm0, xmmword ptr [ebp + edi + 0x20]
    m.put_vector(edx + esi + 0x20u, xmm0, true); //41343F7E movaps xmmword ptr [edx + esi + 0x20], xmm0
    xmm1 = m.vector(edx + esi, true); //41343F83 movaps xmm1, xmmword ptr [edx + esi]
    xmm7 = m.vector(edx + esi + 0x10u, true); //41343F87 movaps xmm7, xmmword ptr [edx + esi + 0x10]
    xmm6 = m.vector(eax, true); //41343F8C movaps xmm6, xmmword ptr [eax]
    xmm4 = m.vector(eax + 0x10u, true); //41343F8F movaps xmm4, xmmword ptr [eax + 0x10]
    xmm3 = m.vector(eax + 0x20u, true); //41343F93 movaps xmm3, xmmword ptr [eax + 0x20]
    xmm2 = xmm1; //41343F97 movaps xmm2, xmm1
    xmm2 = _mm_shuffle_ps(xmm2, xmm1, 0x55u); //41343F9A shufps xmm2, xmm1, 0x55
    xmm0 = xmm1; //41343F9E movaps xmm0, xmm1
    xmm0 = _mm_shuffle_ps(xmm0, xmm1, 0xAAu); //41343FA1 shufps xmm0, xmm1, 0xaa
    xmm2 = _mm_mul_ps(xmm2, xmm4); //41343FA5 mulps xmm2, xmm4
    m.put_vector(sp + 0x4u, xmm4, false); //41343FA8 movups xmmword ptr [esp + 4], xmm4
    xmm0 = _mm_mul_ps(xmm0, xmm3); //41343FAD mulps xmm0, xmm3
    m.put_vector(sp + 0x28u, xmm3, false); //41343FB0 movups xmmword ptr [esp + 0x28], xmm3
    xmm0 = _mm_add_ps(xmm0, xmm2); //41343FB5 addps xmm0, xmm2
    m.put_vector(sp + 0x38u, xmm0, false); //41343FB8 movups xmmword ptr [esp + 0x38], xmm0
    xmm2 = xmm7; //41343FBD movaps xmm2, xmm7
    xmm2 = _mm_shuffle_ps(xmm2, xmm7, 0x55u); //41343FC0 shufps xmm2, xmm7, 0x55
    xmm5 = xmm7; //41343FC4 movaps xmm5, xmm7
    xmm5 = _mm_shuffle_ps(xmm5, xmm7, 0xAAu); //41343FC7 shufps xmm5, xmm7, 0xaa
    xmm2 = _mm_mul_ps(xmm2, xmm4); //41343FCB mulps xmm2, xmm4
    xmm5 = _mm_mul_ps(xmm5, xmm3); //41343FCE mulps xmm5, xmm3
    xmm5 = _mm_add_ps(xmm5, xmm2); //41343FD1 addps xmm5, xmm2
    xmm3 = xmm1; //41343FD4 movaps xmm3, xmm1
    xmm3 = _mm_shuffle_ps(xmm3, xmm1, 0x0u); //41343FD7 shufps xmm3, xmm1, 0
    xmm3 = _mm_mul_ps(xmm3, xmm6); //41343FDB mulps xmm3, xmm6
    xmm0 = xmm7; //41343FDE movaps xmm0, xmm7
    xmm0 = _mm_shuffle_ps(xmm0, xmm7, 0x0u); //41343FE1 shufps xmm0, xmm7, 0
    xmm0 = _mm_mul_ps(xmm0, xmm6); //41343FE5 mulps xmm0, xmm6
    m.put_vector(sp + 0x18u, xmm0, false); //41343FE8 movups xmmword ptr [esp + 0x18], xmm0
    xmm0 = xmm6; //41343FED movaps xmm0, xmm6
    xmm6 = m.vector(edx + esi + 0x20u, true); //41343FF0 movaps xmm6, xmmword ptr [edx + esi + 0x20]
    xmm4 = xmm6; //41343FF5 movaps xmm4, xmm6
    xmm4 = _mm_shuffle_ps(xmm4, xmm6, 0x0u); //41343FF8 shufps xmm4, xmm6, 0
    xmm4 = _mm_mul_ps(xmm4, xmm0); //41343FFC mulps xmm4, xmm0
    xmm0 = xmm6; //41343FFF movaps xmm0, xmm6
    xmm0 = _mm_shuffle_ps(xmm0, xmm6, 0x55u); //41344002 shufps xmm0, xmm6, 0x55
    xmm2 = m.vector(sp + 0x4u, false); //41344006 movups xmm2, xmmword ptr [esp + 4]
    xmm0 = _mm_mul_ps(xmm0, xmm2); //4134400B mulps xmm0, xmm2
    xmm0 = _mm_add_ps(xmm0, xmm4); //4134400E addps xmm0, xmm4
    xmm2 = quad(0u, 0u, 0u, 0xFFFFFFFFu); //41344011 movaps xmm2, xmmword ptr [0x4209fbe0]
    xmm2 = _mm_and_ps(xmm2, xmm6); //41344018 andps xmm2, xmm6
    m.put_vector(sp + 0x4u, xmm2, false); //4134401B movups xmmword ptr [esp + 4], xmm2
    xmm6 = _mm_shuffle_ps(xmm6, xmm6, 0xAAu); //41344020 shufps xmm6, xmm6, 0xaa
    xmm4 = m.vector(sp + 0x28u, false); //41344024 movups xmm4, xmmword ptr [esp + 0x28]
    xmm6 = _mm_mul_ps(xmm6, xmm4); //41344029 mulps xmm6, xmm4
    xmm2 = quad(0u, 0u, 0u, 0xFFFFFFFFu); //4134402C movaps xmm2, xmmword ptr [0x4209fbe0]
    xmm1 = _mm_and_ps(xmm1, xmm2); //41344033 andps xmm1, xmm2
    xmm1 = _mm_add_ps(xmm1, xmm3); //41344036 addps xmm1, xmm3
    xmm3 = m.vector(sp + 0x38u, false); //41344039 movups xmm3, xmmword ptr [esp + 0x38]
    xmm1 = _mm_add_ps(xmm1, xmm3); //4134403E addps xmm1, xmm3
    xmm7 = _mm_and_ps(xmm7, xmm2); //41344041 andps xmm7, xmm2
    xmm2 = m.vector(sp + 0x18u, false); //41344044 movups xmm2, xmmword ptr [esp + 0x18]
    xmm7 = _mm_add_ps(xmm7, xmm2); //41344049 addps xmm7, xmm2
    xmm7 = _mm_add_ps(xmm7, xmm5); //4134404C addps xmm7, xmm5
    xmm5 = xmm1; //4134404F movaps xmm5, xmm1
    xmm1 = m.vector(sp + 0x4u, false); //41344052 movups xmm1, xmmword ptr [esp + 4]
    xmm6 = _mm_add_ps(xmm6, xmm1); //41344057 addps xmm6, xmm1
    xmm6 = _mm_add_ps(xmm6, xmm0); //4134405A addps xmm6, xmm0
    m.put_vector(edx + esi, xmm5, true); //4134405D movaps xmmword ptr [edx + esi], xmm5
    m.put_vector(edx + esi + 0x10u, xmm7, true); //41344061 movaps xmmword ptr [edx + esi + 0x10], xmm7
    m.put_vector(edx + esi + 0x20u, xmm6, true); //41344066 movaps xmmword ptr [edx + esi + 0x20], xmm6
    edi = m.word(eax + 0x30u); //4134406B mov edi, dword ptr [eax + 0x30]
    xmm0 = m.scalar(edi + 0x30u); //4134406E movss xmm0, dword ptr [edi + 0x30]
    m.put_scalar(edx + esi + 0x48u, xmm0); //41344073 movss dword ptr [edx + esi + 0x48], xmm0
    edi = m.word(eax + 0x34u); //41344079 mov edi, dword ptr [eax + 0x34]
    m.put(edx + esi + 0x4Cu, edi); //4134407C mov dword ptr [edx + esi + 0x4c], edi
    edi = m.word(eax + 0x30u); //41344080 mov edi, dword ptr [eax + 0x30]
    xmm0 = _mm_setzero_ps(); //41344083 xorps xmm0, xmm0
    flags.compare_scalar(xmm0, m.scalar(edi + 0x30u)); //41344086 ucomiss xmm0, dword ptr [edi + 0x30]
    if (flags.carry) goto L_41343DD0; //4134408A jb 0x41343dd0
    xmm0 = m.scalar(edi + 0x8u); //41344090 movss xmm0, dword ptr [edi + 8]
    m.put_scalar(edx + esi + 0x30u, xmm0); //41344095 movss dword ptr [edx + esi + 0x30], xmm0
    xmm0 = m.scalar(edi + 0xCu); //4134409B movss xmm0, dword ptr [edi + 0xc]
    m.put_scalar(edx + esi + 0x34u, xmm0); //413440A0 movss dword ptr [edx + esi + 0x34], xmm0
    xmm0 = m.scalar(edi + 0x10u); //413440A6 movss xmm0, dword ptr [edi + 0x10]
    m.put_scalar(edx + esi + 0x38u, xmm0); //413440AB movss dword ptr [edx + esi + 0x38], xmm0
    edi = m.word(eax + 0x30u); //413440B1 mov edi, dword ptr [eax + 0x30]
    xmm0 = m.scalar(edi + 0x14u); //413440B4 movss xmm0, dword ptr [edi + 0x14]
    m.put_scalar(edx + esi + 0x3Cu, xmm0); //413440B9 movss dword ptr [edx + esi + 0x3c], xmm0
    xmm0 = m.scalar(edi + 0x18u); //413440BF movss xmm0, dword ptr [edi + 0x18]
    m.put_scalar(edx + esi + 0x40u, xmm0); //413440C4 movss dword ptr [edx + esi + 0x40], xmm0
    xmm0 = m.scalar(edi + 0x1Cu); //413440CA movss xmm0, dword ptr [edi + 0x1c]
    m.put_scalar(edx + esi + 0x44u, xmm0); //413440CF movss dword ptr [edx + esi + 0x44], xmm0
    eax = eax + 0x40u; //413440D5 add eax, 0x40
    flags.compare(eax, ecx); //413440D8 cmp eax, ecx
    if (!flags.zero) goto L_41343F49; //413440DA jne 0x41343f49
    goto L_413444C7; //413440E0 jmp 0x413444c7
L_413440E5:
    ebp = m.word(edi); //413440E5 mov ebp, dword ptr [edi]
    eax = m.word(edi + 0x4u); //413440E7 mov eax, dword ptr [edi + 4]
    m.put(sp + 0x14u, eax); //413440EA mov dword ptr [esp + 0x14], eax
    flags.compare(ebp, eax); //413440EE cmp ebp, eax
    if (flags.zero) goto L_413444C7; //413440F0 je 0x413444c7
    xmm0 = scalar_bits(0x3F800000u); //413440F6 movss xmm0, dword ptr [0x4205a554]
    xmm0 = _mm_div_ss(xmm0, xmm1); //413440FE divss xmm0, xmm1
    m.put_vector(sp + 0x38u, xmm0, false); //41344102 movups xmmword ptr [esp + 0x38], xmm0
    xmm0 = _mm_shuffle_ps(xmm0, xmm0, 0x0u); //41344107 shufps xmm0, xmm0, 0
    m.put_vector(sp + 0x28u, xmm0, false); //4134410B movups xmmword ptr [esp + 0x28], xmm0
    goto L_41344179; //41344110 jmp 0x41344179
L_41344120:
    xmm0 = m.scalar(eax + 0x8u); //41344120 movss xmm0, dword ptr [eax + 8]
    m.put_scalar(esi + edi + 0x30u, xmm0); //41344125 movss dword ptr [esi + edi + 0x30], xmm0
    xmm0 = m.scalar(eax + 0xCu); //4134412B movss xmm0, dword ptr [eax + 0xc]
    m.put_scalar(esi + edi + 0x34u, xmm0); //41344130 movss dword ptr [esi + edi + 0x34], xmm0
    xmm0 = m.scalar(eax + 0x10u); //41344136 movss xmm0, dword ptr [eax + 0x10]
    m.put_scalar(esi + edi + 0x38u, xmm0); //4134413B movss dword ptr [esi + edi + 0x38], xmm0
    eax = m.word(ebp + 0x30u); //41344141 mov eax, dword ptr [ebp + 0x30]
    xmm0 = m.scalar(eax + 0x14u); //41344144 movss xmm0, dword ptr [eax + 0x14]
    m.put_scalar(esi + edi + 0x3Cu, xmm0); //41344149 movss dword ptr [esi + edi + 0x3c], xmm0
    xmm0 = m.scalar(eax + 0x18u); //4134414F movss xmm0, dword ptr [eax + 0x18]
    m.put_scalar(esi + edi + 0x40u, xmm0); //41344154 movss dword ptr [esi + edi + 0x40], xmm0
    xmm0 = m.scalar(eax + 0x1Cu); //4134415A movss xmm0, dword ptr [eax + 0x1c]
    m.put_scalar(esi + edi + 0x44u, xmm0); //4134415F movss dword ptr [esi + edi + 0x44], xmm0
L_41344165:
    ebp = ebp + 0x40u; //41344165 add ebp, 0x40
    flags.compare(ebp, m.word(sp + 0x14u)); //41344168 cmp ebp, dword ptr [esp + 0x14]
    ebx = m.word(sp + 0xA8u); //4134416C mov ebx, dword ptr [esp + 0xa8]
    if (flags.zero) goto L_413444C7; //41344173 je 0x413444c7
L_41344179:
    eax = m.word(ebp + 0x30u); //41344179 mov eax, dword ptr [ebp + 0x30]
    ecx = m.word(ebp + 0x34u); //4134417C mov ecx, dword ptr [ebp + 0x34]
    esi = m.word(ebx); //4134417F mov esi, dword ptr [ebx]
    edi = ecx + ecx * 4u; //41344181 lea edi, [ecx + ecx*4]
    edi = edi << 4; //41344184 shl edi, 4
    eax = m.word(eax); //41344187 mov eax, dword ptr [eax]
    eax = eax + eax * 2u; //41344189 lea eax, [eax + eax*2]
    eax = eax << 4; //4134418C shl eax, 4
    ecx = m.word(sp + 0xACu); //4134418F mov ecx, dword ptr [esp + 0xac]
    xmm0 = m.vector(ecx + eax, true); //41344196 movaps xmm0, xmmword ptr [ecx + eax]
    xmm1 = m.vector(ecx + eax + 0x10u, true); //4134419A movaps xmm1, xmmword ptr [ecx + eax + 0x10]
    m.put_vector(esi + edi, xmm0, true); //4134419F movaps xmmword ptr [esi + edi], xmm0
    m.put_vector(esi + edi + 0x10u, xmm1, true); //413441A3 movaps xmmword ptr [esi + edi + 0x10], xmm1
    xmm0 = m.vector(ecx + eax + 0x20u, true); //413441A8 movaps xmm0, xmmword ptr [ecx + eax + 0x20]
    m.put_vector(esi + edi + 0x20u, xmm0, true); //413441AD movaps xmmword ptr [esi + edi + 0x20], xmm0
    xmm5 = m.vector(esi + edi, true); //413441B2 movaps xmm5, xmmword ptr [esi + edi]
    xmm0 = m.vector(esi + edi + 0x10u, true); //413441B6 movaps xmm0, xmmword ptr [esi + edi + 0x10]
    xmm6 = m.vector(ebp, true); //413441BB movaps xmm6, xmmword ptr [ebp]
    xmm4 = m.vector(ebp + 0x10u, true); //413441BF movaps xmm4, xmmword ptr [ebp + 0x10]
    xmm3 = m.vector(ebp + 0x20u, true); //413441C3 movaps xmm3, xmmword ptr [ebp + 0x20]
    xmm1 = xmm5; //413441C7 movaps xmm1, xmm5
    xmm1 = _mm_shuffle_ps(xmm1, xmm5, 0x55u); //413441CA shufps xmm1, xmm5, 0x55
    xmm2 = xmm5; //413441CE movaps xmm2, xmm5
    xmm2 = _mm_shuffle_ps(xmm2, xmm5, 0xAAu); //413441D1 shufps xmm2, xmm5, 0xaa
    xmm1 = _mm_mul_ps(xmm1, xmm4); //413441D5 mulps xmm1, xmm4
    m.put_vector(sp + 0x58u, xmm4, false); //413441D8 movups xmmword ptr [esp + 0x58], xmm4
    xmm2 = _mm_mul_ps(xmm2, xmm3); //413441DD mulps xmm2, xmm3
    m.put_vector(sp + 0x18u, xmm3, false); //413441E0 movups xmmword ptr [esp + 0x18], xmm3
    xmm2 = _mm_add_ps(xmm2, xmm1); //413441E5 addps xmm2, xmm1
    m.put_vector(sp + 0x4u, xmm2, false); //413441E8 movups xmmword ptr [esp + 4], xmm2
    xmm1 = xmm0; //413441ED movaps xmm1, xmm0
    xmm1 = _mm_shuffle_ps(xmm1, xmm0, 0x55u); //413441F0 shufps xmm1, xmm0, 0x55
    xmm7 = xmm0; //413441F4 movaps xmm7, xmm0
    xmm7 = _mm_shuffle_ps(xmm7, xmm0, 0xAAu); //413441F7 shufps xmm7, xmm0, 0xaa
    xmm1 = _mm_mul_ps(xmm1, xmm4); //413441FB mulps xmm1, xmm4
    xmm7 = _mm_mul_ps(xmm7, xmm3); //413441FE mulps xmm7, xmm3
    xmm7 = _mm_add_ps(xmm7, xmm1); //41344201 addps xmm7, xmm1
    xmm4 = xmm5; //41344204 movaps xmm4, xmm5
    xmm4 = _mm_shuffle_ps(xmm4, xmm5, 0x0u); //41344207 shufps xmm4, xmm5, 0
    xmm4 = _mm_mul_ps(xmm4, xmm6); //4134420B mulps xmm4, xmm6
    xmm1 = xmm0; //4134420E movaps xmm1, xmm0
    xmm1 = _mm_shuffle_ps(xmm1, xmm0, 0x0u); //41344211 shufps xmm1, xmm0, 0
    xmm1 = _mm_mul_ps(xmm1, xmm6); //41344215 mulps xmm1, xmm6
    m.put_vector(sp + 0x48u, xmm1, false); //41344218 movups xmmword ptr [esp + 0x48], xmm1
    xmm2 = m.vector(esi + edi + 0x20u, true); //4134421D movaps xmm2, xmmword ptr [esi + edi + 0x20]
    xmm1 = xmm2; //41344222 movaps xmm1, xmm2
    xmm1 = _mm_shuffle_ps(xmm1, xmm2, 0x0u); //41344225 shufps xmm1, xmm2, 0
    xmm1 = _mm_mul_ps(xmm1, xmm6); //41344229 mulps xmm1, xmm6
    xmm6 = xmm2; //4134422C movaps xmm6, xmm2
    xmm6 = _mm_shuffle_ps(xmm6, xmm2, 0x55u); //4134422F shufps xmm6, xmm2, 0x55
    xmm3 = m.vector(sp + 0x58u, false); //41344233 movups xmm3, xmmword ptr [esp + 0x58]
    xmm6 = _mm_mul_ps(xmm6, xmm3); //41344238 mulps xmm6, xmm3
    xmm6 = _mm_add_ps(xmm6, xmm1); //4134423B addps xmm6, xmm1
    xmm3 = quad(0u, 0u, 0u, 0xFFFFFFFFu); //4134423E movaps xmm3, xmmword ptr [0x4209fbe0]
    xmm3 = _mm_and_ps(xmm3, xmm2); //41344245 andps xmm3, xmm2
    xmm2 = _mm_shuffle_ps(xmm2, xmm2, 0xAAu); //41344248 shufps xmm2, xmm2, 0xaa
    xmm1 = m.vector(sp + 0x18u, false); //4134424C movups xmm1, xmmword ptr [esp + 0x18]
    xmm2 = _mm_mul_ps(xmm2, xmm1); //41344251 mulps xmm2, xmm1
    xmm1 = quad(0u, 0u, 0u, 0xFFFFFFFFu); //41344254 movaps xmm1, xmmword ptr [0x4209fbe0]
    xmm5 = _mm_and_ps(xmm5, xmm1); //4134425B andps xmm5, xmm1
    xmm5 = _mm_add_ps(xmm5, xmm4); //4134425E addps xmm5, xmm4
    xmm4 = m.vector(sp + 0x4u, false); //41344261 movups xmm4, xmmword ptr [esp + 4]
    xmm5 = _mm_add_ps(xmm5, xmm4); //41344266 addps xmm5, xmm4
    xmm0 = _mm_and_ps(xmm0, xmm1); //41344269 andps xmm0, xmm1
    xmm1 = m.vector(sp + 0x48u, false); //4134426C movups xmm1, xmmword ptr [esp + 0x48]
    xmm0 = _mm_add_ps(xmm0, xmm1); //41344271 addps xmm0, xmm1
    xmm0 = _mm_add_ps(xmm0, xmm7); //41344274 addps xmm0, xmm7
    xmm2 = _mm_add_ps(xmm2, xmm3); //41344277 addps xmm2, xmm3
    xmm2 = _mm_add_ps(xmm2, xmm6); //4134427A addps xmm2, xmm6
    m.put_vector(esi + edi, xmm5, true); //4134427D movaps xmmword ptr [esi + edi], xmm5
    m.put_vector(esi + edi + 0x10u, xmm0, true); //41344281 movaps xmmword ptr [esi + edi + 0x10], xmm0
    m.put_vector(esi + edi + 0x20u, xmm2, true); //41344286 movaps xmmword ptr [esi + edi + 0x20], xmm2
    xmm0 = _mm_shuffle_ps(xmm0, xmm5, 0xFFu); //4134428B shufps xmm0, xmm5, 0xff
    xmm0 = _mm_shuffle_ps(xmm0, xmm5, 0xE2u); //4134428F shufps xmm0, xmm5, 0xe2
    eax = m.word(sp + 0xB0u); //41344293 mov eax, dword ptr [esp + 0xb0]
    xmm1 = m.low_pair(eax); //4134429A movsd xmm1, qword ptr [eax]
    xmm0 = _mm_sub_ps(xmm0, xmm1); //4134429E subps xmm0, xmm1
    xmm3 = m.vector(sp + 0x28u, false); //413442A1 movups xmm3, xmmword ptr [esp + 0x28]
    xmm0 = _mm_mul_ps(xmm0, xmm3); //413442A6 mulps xmm0, xmm3
    xmm0 = _mm_add_ps(xmm0, xmm1); //413442A9 addps xmm0, xmm1
    xmm1 = m.scalar(eax + 0x8u); //413442AC movss xmm1, dword ptr [eax + 8]
    m.put_pair(sp + 0x68u, xmm0); //413442B1 movlps qword ptr [esp + 0x68], xmm0
    xmm2 = _mm_shuffle_ps(xmm2, xmm2, 0xFFu); //413442B6 shufps xmm2, xmm2, 0xff
    xmm2 = _mm_sub_ss(xmm2, xmm1); //413442BA subss xmm2, xmm1
    xmm2 = _mm_mul_ss(xmm2, m.scalar(sp + 0x38u)); //413442BE mulss xmm2, dword ptr [esp + 0x38]
    xmm2 = _mm_add_ss(xmm2, xmm1); //413442C4 addss xmm2, xmm1
    m.put_scalar(sp + 0x70u, xmm2); //413442C8 movss dword ptr [esp + 0x70], xmm2
    ebx = esi + edi; //413442CE lea ebx, [esi + edi]
    sp -= 4u; m.put(sp, 0x3u); //413442D1 push 3
    eax = sp + 0x6Cu; //413442D3 lea eax, [esp + 0x6c]
    sp -= 4u; m.put(sp, eax); //413442D7 push eax
    sp -= 4u; m.put(sp, ebx); //413442D8 push ebx
    eax = write_candidate_primitive_column_return_bits_ordinary(sp, effects); //413442D9 call 0x41575440
    sp = sp + 0xCu; //413442DE add esp, 0xc
    xmm6 = m.low_pair(esi + edi); //413442E1 movsd xmm6, qword ptr [esi + edi]
    xmm5 = m.low_pair(esi + edi + 0x10u); //413442E6 movsd xmm5, qword ptr [esi + edi + 0x10]
    xmm0 = m.vector(sp + 0x28u, false); //413442EC movups xmm0, xmmword ptr [esp + 0x28]
    xmm6 = _mm_mul_ps(xmm6, xmm0); //413442F1 mulps xmm6, xmm0
    m.put_pair(esi + edi, xmm6); //413442F4 movlps qword ptr [esi + edi], xmm6
    xmm4 = m.scalar(esi + edi + 0x8u); //413442F8 movss xmm4, dword ptr [esi + edi + 8]
    xmm1 = m.vector(sp + 0x38u, false); //413442FE movups xmm1, xmmword ptr [esp + 0x38]
    xmm4 = _mm_mul_ss(xmm4, xmm1); //41344303 mulss xmm4, xmm1
    m.put_scalar(esi + edi + 0x8u, xmm4); //41344307 movss dword ptr [esi + edi + 8], xmm4
    xmm5 = _mm_mul_ps(xmm5, xmm0); //4134430D mulps xmm5, xmm0
    m.put_pair(esi + edi + 0x10u, xmm5); //41344310 movlps qword ptr [esi + edi + 0x10], xmm5
    xmm3 = m.scalar(esi + edi + 0x18u); //41344315 movss xmm3, dword ptr [esi + edi + 0x18]
    xmm3 = _mm_mul_ss(xmm3, xmm1); //4134431B mulss xmm3, xmm1
    m.put_scalar(esi + edi + 0x18u, xmm3); //4134431F movss dword ptr [esi + edi + 0x18], xmm3
    xmm2 = m.low_pair(esi + edi + 0x20u); //41344325 movsd xmm2, qword ptr [esi + edi + 0x20]
    xmm2 = _mm_mul_ps(xmm2, xmm0); //4134432B mulps xmm2, xmm0
    m.put_pair(esi + edi + 0x20u, xmm2); //4134432E movlps qword ptr [esi + edi + 0x20], xmm2
    xmm0 = m.scalar(esi + edi + 0x28u); //41344333 movss xmm0, dword ptr [esi + edi + 0x28]
    xmm0 = _mm_mul_ss(xmm0, xmm1); //41344339 mulss xmm0, xmm1
    m.put_scalar(esi + edi + 0x28u, xmm0); //4134433D movss dword ptr [esi + edi + 0x28], xmm0
    eax = m.word(ebp + 0x30u); //41344343 mov eax, dword ptr [ebp + 0x30]
    xmm1 = m.scalar(eax + 0x30u); //41344346 movss xmm1, dword ptr [eax + 0x30]
    m.put_scalar(esi + edi + 0x48u, xmm1); //4134434B movss dword ptr [esi + edi + 0x48], xmm1
    eax = m.word(ebp + 0x34u); //41344351 mov eax, dword ptr [ebp + 0x34]
    m.put(esi + edi + 0x4Cu, eax); //41344354 mov dword ptr [esi + edi + 0x4c], eax
    eax = m.word(ebp + 0x30u); //41344358 mov eax, dword ptr [ebp + 0x30]
    xmm1 = _mm_setzero_ps(); //4134435B xorps xmm1, xmm1
    flags.compare_scalar(xmm1, m.scalar(eax + 0x30u)); //4134435E ucomiss xmm1, dword ptr [eax + 0x30]
    if (!flags.carry) goto L_41344120; //41344362 jae 0x41344120
    xmm1 = m.scalar(eax + 0x8u); //41344368 movss xmm1, dword ptr [eax + 8]
    xmm1 = _mm_mul_ss(xmm1, xmm6); //4134436D mulss xmm1, xmm6
    m.put_vector(sp + 0x4u, xmm2, false); //41344371 movups xmmword ptr [esp + 4], xmm2
    xmm2 = m.scalar(eax + 0x10u); //41344376 movss xmm2, dword ptr [eax + 0x10]
    xmm2 = _mm_mul_ss(xmm2, xmm4); //4134437B mulss xmm2, xmm4
    xmm2 = _mm_add_ss(xmm2, xmm1); //4134437F addss xmm2, xmm1
    xmm7 = xmm6; //41344383 movaps xmm7, xmm6
    xmm7 = _mm_shuffle_ps(xmm7, xmm6, 0x55u); //41344386 shufps xmm7, xmm6, 0x55
    m.put_vector(sp + 0x58u, xmm7, false); //4134438A movups xmmword ptr [esp + 0x58], xmm7
    xmm1 = m.scalar(eax + 0xCu); //4134438F movss xmm1, dword ptr [eax + 0xc]
    xmm1 = _mm_mul_ss(xmm1, xmm7); //41344394 mulss xmm1, xmm7
    xmm7 = m.scalar(ebx + 0xCu); //41344398 movss xmm7, dword ptr [ebx + 0xc]
    m.put_scalar(sp + 0x18u, xmm7); //4134439D movss dword ptr [esp + 0x18], xmm7
    xmm1 = _mm_add_ss(xmm1, xmm7); //413443A3 addss xmm1, xmm7
    xmm1 = _mm_add_ss(xmm1, xmm2); //413443A7 addss xmm1, xmm2
    m.put_scalar(esi + edi + 0x30u, xmm1); //413443AB movss dword ptr [esi + edi + 0x30], xmm1
    xmm1 = m.scalar(eax + 0x8u); //413443B1 movss xmm1, dword ptr [eax + 8]
    xmm1 = _mm_mul_ss(xmm1, xmm5); //413443B6 mulss xmm1, xmm5
    xmm2 = m.scalar(eax + 0x10u); //413443BA movss xmm2, dword ptr [eax + 0x10]
    xmm2 = _mm_mul_ss(xmm2, xmm3); //413443BF mulss xmm2, xmm3
    xmm2 = _mm_add_ss(xmm2, xmm1); //413443C3 addss xmm2, xmm1
    xmm1 = xmm5; //413443C7 movaps xmm1, xmm5
    xmm1 = _mm_shuffle_ps(xmm1, xmm5, 0x55u); //413443CA shufps xmm1, xmm5, 0x55
    m.put_vector(sp + 0x84u, xmm6, false); //413443CE movups xmmword ptr [esp + 0x84], xmm6
    xmm6 = m.scalar(eax + 0xCu); //413443D6 movss xmm6, dword ptr [eax + 0xc]
    xmm6 = _mm_mul_ss(xmm6, xmm1); //413443DB mulss xmm6, xmm1
    xmm7 = m.scalar(ebx + 0x1Cu); //413443DF movss xmm7, dword ptr [ebx + 0x1c]
    m.put_scalar(sp + 0x48u, xmm7); //413443E4 movss dword ptr [esp + 0x48], xmm7
    xmm6 = _mm_add_ss(xmm6, xmm7); //413443EA addss xmm6, xmm7
    xmm6 = _mm_add_ss(xmm6, xmm2); //413443EE addss xmm6, xmm2
    m.put_scalar(esi + edi + 0x34u, xmm6); //413443F2 movss dword ptr [esi + edi + 0x34], xmm6
    xmm7 = m.scalar(eax + 0x8u); //413443F8 movss xmm7, dword ptr [eax + 8]
    xmm2 = m.vector(sp + 0x4u, false); //413443FD movups xmm2, xmmword ptr [esp + 4]
    xmm7 = _mm_mul_ss(xmm7, xmm2); //41344402 mulss xmm7, xmm2
    xmm6 = m.scalar(eax + 0x10u); //41344406 movss xmm6, dword ptr [eax + 0x10]
    xmm6 = _mm_mul_ss(xmm6, xmm0); //4134440B mulss xmm6, xmm0
    xmm6 = _mm_add_ss(xmm6, xmm7); //4134440F addss xmm6, xmm7
    xmm7 = xmm2; //41344413 movaps xmm7, xmm2
    xmm7 = _mm_shuffle_ps(xmm7, xmm2, 0x55u); //41344416 shufps xmm7, xmm2, 0x55
    m.put_vector(sp + 0x74u, xmm5, false); //4134441A movups xmmword ptr [esp + 0x74], xmm5
    xmm5 = m.scalar(eax + 0xCu); //4134441F movss xmm5, dword ptr [eax + 0xc]
    xmm5 = _mm_mul_ss(xmm5, xmm7); //41344424 mulss xmm5, xmm7
    xmm2 = xmm0; //41344428 movaps xmm2, xmm0
    xmm0 = m.scalar(ebx + 0x2Cu); //4134442B movss xmm0, dword ptr [ebx + 0x2c]
    xmm5 = _mm_add_ss(xmm5, xmm0); //41344430 addss xmm5, xmm0
    xmm5 = _mm_add_ss(xmm5, xmm6); //41344434 addss xmm5, xmm6
    m.put_scalar(esi + edi + 0x38u, xmm5); //41344438 movss dword ptr [esi + edi + 0x38], xmm5
    eax = m.word(ebp + 0x30u); //4134443E mov eax, dword ptr [ebp + 0x30]
    xmm5 = m.scalar(eax + 0x14u); //41344441 movss xmm5, dword ptr [eax + 0x14]
    xmm5 = _mm_mul_ss(xmm5, m.scalar(sp + 0x84u)); //41344446 mulss xmm5, dword ptr [esp + 0x84]
    xmm6 = m.vector(sp + 0x58u, false); //4134444F movups xmm6, xmmword ptr [esp + 0x58]
    xmm6 = _mm_mul_ss(xmm6, m.scalar(eax + 0x18u)); //41344454 mulss xmm6, dword ptr [eax + 0x18]
    xmm4 = _mm_mul_ss(xmm4, m.scalar(eax + 0x1Cu)); //41344459 mulss xmm4, dword ptr [eax + 0x1c]
    xmm4 = _mm_add_ss(xmm4, xmm6); //4134445E addss xmm4, xmm6
    xmm5 = _mm_add_ss(xmm5, m.scalar(sp + 0x18u)); //41344462 addss xmm5, dword ptr [esp + 0x18]
    xmm5 = _mm_add_ss(xmm5, xmm4); //41344468 addss xmm5, xmm4
    m.put_scalar(esi + edi + 0x3Cu, xmm5); //4134446C movss dword ptr [esi + edi + 0x3c], xmm5
    xmm4 = m.scalar(eax + 0x14u); //41344472 movss xmm4, dword ptr [eax + 0x14]
    xmm4 = _mm_mul_ss(xmm4, m.scalar(sp + 0x74u)); //41344477 mulss xmm4, dword ptr [esp + 0x74]
    xmm1 = _mm_mul_ss(xmm1, m.scalar(eax + 0x18u)); //4134447D mulss xmm1, dword ptr [eax + 0x18]
    xmm3 = _mm_mul_ss(xmm3, m.scalar(eax + 0x1Cu)); //41344482 mulss xmm3, dword ptr [eax + 0x1c]
    xmm3 = _mm_add_ss(xmm3, xmm1); //41344487 addss xmm3, xmm1
    xmm4 = _mm_add_ss(xmm4, m.scalar(sp + 0x48u)); //4134448B addss xmm4, dword ptr [esp + 0x48]
    xmm4 = _mm_add_ss(xmm4, xmm3); //41344491 addss xmm4, xmm3
    m.put_scalar(esi + edi + 0x40u, xmm4); //41344495 movss dword ptr [esi + edi + 0x40], xmm4
    xmm1 = m.scalar(eax + 0x14u); //4134449B movss xmm1, dword ptr [eax + 0x14]
    xmm1 = _mm_mul_ss(xmm1, m.scalar(sp + 0x4u)); //413444A0 mulss xmm1, dword ptr [esp + 4]
    xmm7 = _mm_mul_ss(xmm7, m.scalar(eax + 0x18u)); //413444A6 mulss xmm7, dword ptr [eax + 0x18]
    xmm2 = _mm_mul_ss(xmm2, m.scalar(eax + 0x1Cu)); //413444AB mulss xmm2, dword ptr [eax + 0x1c]
    xmm2 = _mm_add_ss(xmm2, xmm7); //413444B0 addss xmm2, xmm7
    xmm1 = _mm_add_ss(xmm1, xmm0); //413444B4 addss xmm1, xmm0
    xmm1 = _mm_add_ss(xmm1, xmm2); //413444B8 addss xmm1, xmm2
    m.put_scalar(esi + edi + 0x44u, xmm1); //413444BC movss dword ptr [esi + edi + 0x44], xmm1
    goto L_41344165; //413444C2 jmp 0x41344165
L_413444C7:
    return; //413444D1 ret 0x10
}
} // namespace fc
