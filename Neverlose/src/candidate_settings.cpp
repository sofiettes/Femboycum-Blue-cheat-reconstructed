#include "fc/candidate_preparation.hpp"

#include <bit>
#include <cstring>
#include <emmintrin.h>
#include <xmmintrin.h>

namespace fc {
namespace {
using U = std::uint32_t;
using F = __m128;

std::int32_t signed_word(U value) noexcept { return std::bit_cast<std::int32_t>(value); }
F scalar_bits(U value) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(signed_word(value)));
}
F integer_scalar(U value) noexcept { return _mm_cvtsi32_ss(_mm_setzero_ps(), signed_word(value)); }
U scalar_word(F value) noexcept {
    return std::bit_cast<U>(_mm_cvtsi128_si32(_mm_castps_si128(value)));
}
U truncate_scalar(F value) noexcept { return std::bit_cast<U>(_mm_cvttss_si32(value)); }

class Memory {
public:
    explicit Memory(CandidateStorageEffects& storage) : storage_(storage) {}
    U word(U token) { const auto bytes = bind(token, 4); U value; std::memcpy(&value, bytes.data(), 4); return value; }
    U half(U token) { const auto bytes = bind(token, 2); std::uint16_t value; std::memcpy(&value, bytes.data(), 2); return value; }
    U byte(U token) { return bind(token, 1)[0]; }
    void put(U token, U value) { const auto bytes = bind(token, 4); std::memcpy(bytes.data(), &value, 4); }
    void put_half(U token, U value) {
        const auto bytes = bind(token, 2); const auto narrowed = static_cast<std::uint16_t>(value);
        std::memcpy(bytes.data(), &narrowed, 2);
    }
    void put_byte(U token, std::uint8_t value) { bind(token, 1)[0] = value; }
    void put_double(U token, double value) { const auto bytes = bind(token, 8); std::memcpy(bytes.data(), &value, 8); }
private:
    CandidateStorageEffects& storage_;
    std::span<std::uint8_t> bind(U token, U count) {
        const auto bytes = storage_.bind_bytes(token, count);
        if (bytes.size() != count)
            throw UnsupportedCandidatePreparationPath("candidate settings storage binding has the wrong extent");
        return bytes;
    }
};

[[noreturn]] void index_error() {
    throw UnsupportedCandidatePreparationPath("candidate settings index enters terminal412AF300");
}
void math_return(Memory& memory, U token, U expected) {
    if (memory.word(token) != expected)
        throw UnsupportedCandidatePreparationPath("candidate settings CRT return leaves its ordinary continuation");
}
} // namespace

void prepare_candidate_settings_ordinary(U candidate, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& storage, CandidateEntryCollectionEffects& common,
    CandidatePreparationRuntimeEffects& runtime) {
    Memory m(storage);
    const U bp = frame.frame_pointer, sp = frame.stack_base;
    m.put(bp - 0x1Cu, sp); //4149DFEB
    m.put(bp - 0x10u, 0xFFFFFFFFu);
    m.put(bp - 0x14u, 0x414B4910u);
    const U previous_head = runtime.exception_chain_head(); //4149DFFF
    m.put(bp - 0x18u, previous_head);

    U ebx = m.word(0x424F639Cu);
    U eax = m.word(ebx + 0x5D64u);
    eax = m.word(eax + 0x2CCu);
    if (eax >= 16u) index_error();
    m.put(bp - 0x20u, eax);
    eax = m.word(ebx + 0x1012Cu);
    eax = m.word(eax + 0x2CCu);
    m.put(bp - 0x40u, eax);
    if (eax >= 16u) index_error();

    U esi = m.word(0x425051E0u);
    const U first_epoch = m.word(0x424B03B4u);
    const U first_tls = m.word(0x42518540u);
    const U first_thread_epoch = common.thread_epoch(first_tls);
    m.put(bp - 0x2Cu, ebx); //4149E066, before the initialized-epoch branch.
    if (signed_word(first_epoch) > signed_word(first_thread_epoch))
        throw UnsupportedCandidatePreparationPath("candidate settings first epoch requires native initialization");

    U edx = ebx + 0x5DD0u;
    eax = m.word(0x424B0028u);
    eax = m.half(eax + esi);
    m.put_half(bp - 0x28u, eax);
    U ecx;
    if (eax == 0x1Fu) {
        eax = m.word(candidate + 0x50u);
        ecx = signed_word(eax) >= 2 ? eax : 1u;
        eax = signed_word(ecx) < 100 ? ecx : 100u;
        eax += 5u;
        esi = m.word(bp - 0x20u);
    } else {
        esi = m.word(bp - 0x20u);
        eax = esi * 0xA30u;
        const U row = edx + eax;
        eax = m.byte(edx + eax + 0x7FCu);
        ecx = m.word(row + eax * 4u + 0x7F4u);
        if (signed_word(ecx) >= 101) {
            eax = m.word(candidate + 0x50u);
            eax += ecx;
            eax -= 100u;
        } else if (ecx == 100u) {
            eax = m.word(candidate + 0x50u);
            ecx = signed_word(eax) >= 6 ? eax : 5u;
            eax = signed_word(ecx) < 100 ? ecx : 100u;
        } else {
            if (signed_word(ecx) <= 0) {
                eax = m.word(candidate + 0x50u);
                ecx = signed_word(eax) >= 10 ? eax : 9u;
                m.put(bp - 0x34u, ecx);
                eax = m.word(0x42505204u);
                F xmm1 = scalar_bits(m.word(eax + 0xDCu));
                eax = m.word(0x425051E0u);
                m.put(bp - 0x38u, eax);
                const U second_tls = m.word(0x42518540u);
                const U second_thread_epoch = common.thread_epoch(second_tls);
                const U second_epoch = m.word(0x424B03B4u);
                m.put(bp - 0x3Cu, edx); //4149E142, before its branch.
                if (signed_word(second_epoch) > signed_word(second_thread_epoch))
                    throw UnsupportedCandidatePreparationPath("candidate settings second epoch requires native initialization");
                eax = m.word(bp - 0x34u);
                eax += 1u;
                const F xmm0 = integer_scalar(eax);
                xmm1 = _mm_mul_ss(xmm1, scalar_bits(0x3FA00000u));
                xmm1 = _mm_mul_ss(xmm1, xmm0);
                eax = truncate_scalar(xmm1);
                ecx = m.word(0x424B0028u);
                edx = m.word(bp - 0x38u);
                ecx = m.half(ecx + edx);
                if (ecx == 0x28u) {
                    if (signed_word(eax) >= 70) eax = 70u;
                } else if (ecx == 9u) {
                    if (signed_word(eax) >= 105) eax = 105u;
                }
                ecx = m.word(0x42505204u);
                edx = m.word(ecx + 0xF0u);
                edx -= 5u;
                ecx = signed_word(eax) >= 2 ? eax : 1u;
                if (signed_word(edx) < signed_word(eax)) ecx = edx;
                edx = m.word(bp - 0x3Cu);
            }
            eax = m.word(candidate + 0x50u);
            eax += 5u;
            if (signed_word(ecx) < signed_word(eax)) eax = ecx;
        }
    }

    m.put(candidate + 0x54u, eax);
    ecx = esi * 0xA30u;
    ebx = edx + ecx;
    eax = m.byte(edx + ecx + 0x5CCu);
    eax = m.word(ebx + eax * 4u + 0x5C4u);
    m.put(candidate + 0x60u, eax);
    esi = m.byte(edx + ecx + 0x18Cu);
    esi = m.word(ebx + esi * 4u + 0x184u);
    m.put(candidate + 0x58u, esi);
    ecx = m.byte(edx + ecx + 0x294u);
    ecx = m.word(ebx + ecx * 4u + 0x28Cu);
    m.put(candidate + 0x5Cu, ecx);

    ecx = m.word(0x425008CCu);
    const U matching_token = m.word(0x425057F8u);
    if (ecx == matching_token) {
        const U active = m.byte(0x42500974u);
        ebx = m.word(bp - 0x2Cu);
        if (active != 0 && m.byte(0x42501CB4u) != 0) {
            ecx = m.word(0x424F639Cu);
            edx = m.word(ecx + 0x5D64u);
            edx = m.word(edx + 0x2CCu);
            if (edx >= 16u) {
                m.put(bp - 0x10u, 0xFFFFFFFFu);
                index_error();
            }
            edx *= 0xA30u;
            esi = ecx + edx;
            ecx = m.byte(ecx + edx + 0x64B4u);
            ecx = m.word(esi + ecx * 4u + 0x64ACu);
            F xmm0 = integer_scalar(eax);
            xmm0 = _mm_mul_ss(xmm0, scalar_bits(0x3F000000u));
            eax = truncate_scalar(xmm0);
            if (ecx != 0xFFFFFFFFu) eax = ecx;
            m.put(candidate + 0x60u, eax);
        }
    } else {
        ebx = m.word(bp - 0x2Cu);
    }
    ebx += 0x10198u;

    if (signed_word(eax) <= 0) {
        m.put(candidate + 0x60u, 0);
        m.put(candidate + 0x64u, 0);
        eax = 0;
    } else if (eax >= 100u) {
        m.put(candidate + 0x60u, 100);
        m.put(candidate + 0x64u, 128);
        eax = 32;
    } else {
        F xmm1 = integer_scalar(eax);
        m.put(bp - 0x20u, scalar_word(xmm1));
        F xmm0 = _mm_mul_ss(scalar_bits(0x3FA3D70Au), xmm1);
        double argument = _mm_cvtsd_f64(_mm_cvtss_sd(_mm_setzero_pd(), xmm0));
        m.put_double(sp - 8u, argument);
        m.put(sp - 0xCu, 0x4149E2D4u);
        const U first_result = runtime.math_42030090_binary32(argument);
        math_return(m, sp - 0xCu, 0x4149E2D4u);
        m.put(bp - 0x44u, first_result);
        eax = truncate_scalar(scalar_bits(m.word(bp - 0x44u)));
        m.put(candidate + 0x64u, eax);
        xmm0 = scalar_bits(m.word(bp - 0x20u));
        xmm0 = _mm_mul_ss(xmm0, scalar_bits(0x3EA3D70Au));
        argument = _mm_cvtsd_f64(_mm_cvtss_sd(_mm_setzero_pd(), xmm0));
        m.put_double(sp - 8u, argument);
        m.put(sp - 0xCu, 0x4149E300u);
        const U second_result = runtime.math_42030090_binary32(argument);
        math_return(m, sp - 0xCu, 0x4149E300u);
        m.put(bp - 0x48u, second_result);
        eax = truncate_scalar(scalar_bits(m.word(bp - 0x48u)));
    }

    ecx = m.word(bp - 0x40u) * 0x5D8u;
    edx = ebx + ecx;
    m.put(candidate + 0x68u, eax);
    eax = m.byte(ebx + ecx + 0x594u);
    eax = m.word(edx + eax * 4u + 0x58Cu);
    m.put(candidate + 0xCCu, eax);
    m.put_byte(candidate + 0xCBu, 0);
    if (m.half(bp - 0x28u) == 0x1Fu) {
        m.put_byte(candidate + 0xCBu, 1);
    } else {
        ecx = m.byte(ebx + ecx + 0x48Cu);
        if (m.word(edx + ecx * 4u + 0x484u) == 2u || (eax & 0x3Fu) == 0x3Fu)
            m.put_byte(candidate + 0xCBu, 1);
    }
    const U saved_head = m.word(bp - 0x18u); //4149E35E; native FS restoration is ABI scope.
    (void)saved_head;
}
} // namespace fc
