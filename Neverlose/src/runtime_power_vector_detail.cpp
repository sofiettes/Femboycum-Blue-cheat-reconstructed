#include "runtime_power_vector_detail.hpp"
#include <algorithm>
#include <array>

namespace fc::detail {
namespace {
using U = std::uint32_t;
using W = std::uint64_t;
using R = CandidateNativeRegister;
using B = CandidateNativeFpBytes;
using K = CandidateNativeFpFieldKey;
enum class Bits { And, Or };
enum class Lanes { Subtract32, Subtract64, Equal32, MaximumSigned16 };

[[noreturn]] void unsupported(const char* reason) {
    throw UnsupportedCandidateNativeAbiPath(reason);
}
K xmm(U index) {
    return {CandidateNativeFpField::XmmRegister, static_cast<std::uint8_t>(index)};
}
W decode(const B& value, U offset, U count) {
    W out = 0;
    for (U n = 0; n < count; ++n) out |= W(value.bytes[offset + n]) << (n * 8);
    return out;
}
void encode(std::array<std::uint8_t, 16>& out, U offset, U count, W value) {
    for (U n = 0; n < count; ++n) out[offset + n] = static_cast<std::uint8_t>(value >> (n * 8));
}
void aligned16(U token) {
    if (token & 15u) unsupported("power vector aligned memory operand is misaligned");
}

class VectorSource {
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;

    B memory(U token, U count, bool stack) {
        const auto input = stack ? cpu.read_stack_bytes(token, count) : cpu.storage().read_bytes(token, count);
        if (input.size() != count) unsupported("power vector memory operand has a short extent");
        B result{};
        result.size = static_cast<std::uint8_t>(count);
        std::copy_n(input.begin(), count, result.bytes.begin());
        return result;
    }
    void publish(U destination, const std::array<std::uint8_t, 16>& value) {
        fp.write_field(xmm(destination), 0, value);
    }
    void masked_bits(U destination, const B& right, Bits operation) {
        // Every RHS byte is captured before this method. Identity bytes retain
        // their old metadata; annihilators do not acquire the old LHS byte.
        // Resolve all mixed bytes before publishing any changed run. The fixed
        // writes below contain no provider callbacks or allocations.
        if (right.size != 16) unsupported("power vector mask has an incorrect extent");
        std::array<std::uint8_t, 16> result{};
        std::array<bool, 16> changed{};
        bool any = false;
        for (U byte = 0; byte < 16; ++byte) {
            const auto mask = right.bytes[byte];
            if ((operation == Bits::And && mask == 0xFFu) ||
                (operation == Bits::Or && mask == 0u)) continue;
            changed[byte] = true;
            any = true;
            if (operation == Bits::And && mask == 0u) result[byte] = 0;
            else if (operation == Bits::Or && mask == 0xFFu) result[byte] = 0xFF;
            else {
                const auto old = fp.read_field(xmm(destination), byte, 1).bytes[0];
                result[byte] = static_cast<std::uint8_t>(
                    operation == Bits::And ? old & mask : old | mask);
            }
        }
        if (!any) {
            fp.copy_field(xmm(destination), 0, xmm(destination), 0, 16);
            return;
        }
        for (U begin = 0; begin < 16;) {
            if (!changed[begin]) { ++begin; continue; }
            U end = begin + 1;
            while (end < 16 && changed[end]) ++end;
            fp.write_field(xmm(destination), begin, {result.data() + begin, end - begin});
            begin = end;
        }
    }
public:
    VectorSource(CandidateNativeAbiState& c, CandidateNativeFpState& f) : cpu(c), fp(f) {}
    U g(R reg) { return cpu.reg(reg).read(); }
    void known(U destination, U byte) {
        std::array<std::uint8_t, 16> result{};
        result.fill(static_cast<std::uint8_t>(byte));
        publish(destination, result);
    }
    void copy_low(U destination, U source) {
        fp.copy_field(xmm(destination), 0, xmm(source), 0, 8);
    }
    void load_low(U destination, U token, bool stack) {
        const auto input = memory(token, 8, stack);
        fp.write_field(xmm(destination), 0, {input.bytes.data(), 8});
    }
    void store_low(U source, U token, bool stack) {
        const auto value = fp.read_field(xmm(source), 0, 8);
        if (stack) cpu.write_stack_bytes(token, {value.bytes.data(), 8});
        else cpu.storage().write_bytes(token, {value.bytes.data(), 8});
    }
    void load_full(U destination, U token, bool stack) {
        aligned16(token);
        const auto value = memory(token, 16, stack);
        fp.write_field(xmm(destination), 0, {value.bytes.data(), 16});
    }
    void from_gp(U destination, R source) {
        const U value = g(source);
        std::array<std::uint8_t, 16> result{};
        encode(result, 0, 4, value);
        publish(destination, result);
    }
    void to_gp(R destination, U source) {
        const auto value = fp.read_field(xmm(source), 0, 4);
        cpu.define_register(destination, static_cast<U>(decode(value, 0, 4)));
    }
    void extract_word(R destination, U source, U word) {
        const auto value = fp.read_field(xmm(source), word * 2, 2);
        cpu.define_register(destination, static_cast<U>(decode(value, 0, 2)));
    }
    void insert_word(U destination, R source, U word) {
        const U value = cpu.reg(source).read_masked(0xFFFFu);
        const std::array<std::uint8_t, 2> bytes{
            static_cast<std::uint8_t>(value), static_cast<std::uint8_t>(value >> 8)};
        fp.write_field(xmm(destination), word * 2, bytes);
    }
    void shuffle(U destination, U source, U control) {
        // These are the only two controls in the selected graph. The ordering
        // preserves source metadata for self aliases without acquiring bytes.
        if (control == 0x44u) {
            fp.copy_field(xmm(destination), 8, xmm(source), 0, 8);
            fp.copy_field(xmm(destination), 0, xmm(source), 0, 8);
        } else {
            fp.copy_field(xmm(destination), 0, xmm(source), 8, 8);
            fp.copy_field(xmm(destination), 8, xmm(source), 8, 8);
        }
    }
    void unpack_self(U destination) {
        fp.copy_field(xmm(destination), 8, xmm(destination), 0, 8);
    }
    void bits_register(U destination, U source, Bits operation) {
        if (destination == source) {
            fp.copy_field(xmm(destination), 0, xmm(destination), 0, 16);
            return;
        }
        const auto right = fp.read_field(xmm(source), 0, 16);
        masked_bits(destination, right, operation);
    }
    void bits_memory(U destination, U token, bool stack, Bits operation) {
        aligned16(token);
        const auto right = memory(token, 16, stack);
        masked_bits(destination, right, operation);
    }
    void shift(U destination, W count, bool left) {
        if (!count) {
            fp.copy_field(xmm(destination), 0, xmm(destination), 0, 16);
            return;
        }
        if (count >= 64) {
            known(destination, 0);
            return;
        }
        std::array<std::uint8_t, 16> result{};
        const U amount = static_cast<U>(count);
        const U consumed = (64u - amount + 7u) / 8u;
        const U start = left ? 0u : 8u - consumed;
        for (U lane = 0; lane < 2; ++lane) {
            const auto value = fp.read_field(xmm(destination), lane * 8 + start, consumed);
            const W input = decode(value, 0, consumed);
            const W output = left ? input << amount : input >> (amount & 7u);
            encode(result, lane * 8, 8, output);
        }
        publish(destination, result);
    }
    void shift_register(U destination, U source) {
        const auto value = fp.read_field(xmm(source), 0, 8);
        shift(destination, decode(value, 0, 8), true);
    }
    void lanes(U destination, U source, Lanes operation) {
        if (destination == source) {
            if (operation == Lanes::MaximumSigned16)
                fp.copy_field(xmm(destination), 0, xmm(destination), 0, 16);
            else known(destination, operation == Lanes::Equal32 ? 0xFFu : 0u);
            return;
        }
        const auto left = fp.read_field(xmm(destination), 0, 16);
        const auto right = fp.read_field(xmm(source), 0, 16);
        std::array<std::uint8_t, 16> result{};
        const U width = operation == Lanes::Subtract64 ? 8u :
            operation == Lanes::MaximumSigned16 ? 2u : 4u;
        for (U offset = 0; offset < 16; offset += width) {
            const W a = decode(left, offset, width), b = decode(right, offset, width);
            W value;
            if (operation == Lanes::Equal32) value = a == b ? 0xFFFFFFFFu : 0u;
            else if (operation == Lanes::MaximumSigned16) {
                const auto sa = static_cast<std::int32_t>(a) - (a & 0x8000u ? 0x10000 : 0);
                const auto sb = static_cast<std::int32_t>(b) - (b & 0x8000u ? 0x10000 : 0);
                value = sa > sb ? a : b;
            } else if (operation == Lanes::Subtract32)
                value = static_cast<U>(a) - static_cast<U>(b);
            else value = a - b;
            encode(result, offset, width, value);
        }
        publish(destination, result);
    }
    void byte_sign_mask(R destination, U source) {
        const auto value = fp.read_field(xmm(source), 0, 16);
        U result = 0;
        for (U byte = 0; byte < 16; ++byte) result |= U(value.bytes[byte] >> 7) << byte;
        cpu.define_register(destination, result);
    }
};
} // namespace

std::uint32_t step_runtime_power_vector_source(
    std::uint32_t pc, CandidateNativeAbiState& cpu, CandidateNativeFpState& fp) {
    VectorSource source(cpu, fp);
    switch (pc) {
    case 0x4204A629u: { // movlpd xmm0, qword ptr [esp + 4]
        const U token = source.g(R::Esp) + 0x00000004u;
        source.load_low(0u, token, true);
        return 0x4204A62Fu;
    }
    case 0x4204A62Fu: { // movlpd xmm7, qword ptr [0x4216aa90]
        const U token = 0x4216AA90u;
        source.load_low(7u, token, false);
        return 0x4204A637u;
    }
    case 0x4204A637u: { // movlpd xmm2, qword ptr [0x4216aaa0]
        const U token = 0x4216AAA0u;
        source.load_low(2u, token, false);
        return 0x4204A63Fu;
    }
    case 0x4204A63Fu: { // andpd xmm7, xmm0
        source.bits_register(7u, 0u, Bits::And);
        return 0x4204A643u;
    }
    case 0x4204A643u: { // movsd xmm4, xmm0
        source.copy_low(4u, 0u);
        return 0x4204A647u;
    }
    case 0x4204A647u: { // psrlq xmm0, 0x2c
        source.shift(0u, 44u, false);
        return 0x4204A64Cu;
    }
    case 0x4204A64Cu: { // pextrw eax, xmm0, 0
        source.extract_word(R::Eax, 0u, 0u);
        return 0x4204A651u;
    }
    case 0x4204A651u: { // orpd xmm7, xmm2
        source.bits_register(7u, 2u, Bits::Or);
        return 0x4204A655u;
    }
    case 0x4204A655u: { // pextrw ecx, xmm4, 3
        source.extract_word(R::Ecx, 4u, 3u);
        return 0x4204A65Au;
    }
    case 0x4204A670u: { // movlpd xmm5, qword ptr [eax*4 + 0x42166990]
        const U token = source.g(R::Eax) * 4u + 0x42166990u;
        source.load_low(5u, token, false);
        return 0x4204A679u;
    }
    case 0x4204A67Bu: { // movapd xmm6, xmmword ptr [eax*4 + 0x42166da0]
        const U token = source.g(R::Eax) * 4u + 0x42166DA0u;
        source.load_full(6u, token, false);
        return 0x4204A684u;
    }
    case 0x4204A6A6u: { // movd xmm1, edx
        source.from_gp(1u, R::Edx);
        return 0x4204A6AAu;
    }
    case 0x4204A6AAu: { // psubq xmm0, xmm1
        source.lanes(0u, 1u, Lanes::Subtract64);
        return 0x4204A6AEu;
    }
    case 0x4204A6AEu: { // psrlq xmm0, 8
        source.shift(0u, 8u, false);
        return 0x4204A6B3u;
    }
    case 0x4204A6B7u: { // movlpd xmm1, qword ptr [0x4216aae8]
        const U token = 0x4216AAE8u;
        source.load_low(1u, token, false);
        return 0x4204A6BFu;
    }
    case 0x4204A6BFu: { // movsd xmm3, xmm7
        source.copy_low(3u, 7u);
        return 0x4204A6C3u;
    }
    case 0x4204A6C3u: { // psrlq xmm7, 0x26
        source.shift(7u, 38u, false);
        return 0x4204A6C8u;
    }
    case 0x4204A6C8u: { // pextrw eax, xmm7, 0
        source.extract_word(R::Eax, 7u, 0u);
        return 0x4204A6CDu;
    }
    case 0x4204A6CDu: { // andpd xmm4, xmmword ptr [0x4216aa90]
        const U token = 0x4216AA90u;
        source.bits_memory(4u, token, false, Bits::And);
        return 0x4204A6D5u;
    }
    case 0x4204A6FFu: { // orpd xmm4, xmmword ptr [0x4216aaa0]
        const U token = 0x4216AAA0u;
        source.bits_memory(4u, token, false, Bits::Or);
        return 0x4204A707u;
    }
    case 0x4204A70Bu: { // andpd xmm1, xmm4
        source.bits_register(1u, 4u, Bits::And);
        return 0x4204A70Fu;
    }
    case 0x4204A70Fu: { // movsd xmm2, xmm3
        source.copy_low(2u, 3u);
        return 0x4204A713u;
    }
    case 0x4204A713u: { // psrlq xmm3, 0x1f
        source.shift(3u, 31u, false);
        return 0x4204A718u;
    }
    case 0x4204A718u: { // pextrw eax, xmm3, 0
        source.extract_word(R::Eax, 3u, 0u);
        return 0x4204A71Du;
    }
    case 0x4204A71Du: { // movlpd xmm0, qword ptr [0x4216aae8]
        const U token = 0x4216AAE8u;
        source.load_low(0u, token, false);
        return 0x4204A725u;
    }
    case 0x4204A729u: { // movlpd xmm7, qword ptr [0x4216aaf0]
        const U token = 0x4216AAF0u;
        source.load_low(7u, token, false);
        return 0x4204A731u;
    }
    case 0x4204A759u: { // andpd xmm0, xmm5
        source.bits_register(0u, 5u, Bits::And);
        return 0x4204A75Du;
    }
    case 0x4204A765u: { // movsd xmm3, xmm0
        source.copy_low(3u, 0u);
        return 0x4204A769u;
    }
    case 0x4204A77Du: { // movsd xmm0, xmm6
        source.copy_low(0u, 6u);
        return 0x4204A781u;
    }
    case 0x4204A789u: { // movlpd xmm1, qword ptr [esp + 0xc]
        const U token = source.g(R::Esp) + 0x0000000Cu;
        source.load_low(1u, token, true);
        return 0x4204A78Fu;
    }
    case 0x4204A78Fu: { // pextrw eax, xmm1, 3
        source.extract_word(R::Eax, 1u, 3u);
        return 0x4204A794u;
    }
    case 0x4204A79Cu: { // movlpd xmm3, qword ptr [0x4216aae8]
        const U token = 0x4216AAE8u;
        source.load_low(3u, token, false);
        return 0x4204A7A4u;
    }
    case 0x4204A7A4u: { // pextrw edx, xmm6, 3
        source.extract_word(R::Edx, 6u, 3u);
        return 0x4204A7A9u;
    }
    case 0x4204A7ADu: { // movsd xmm4, xmm6
        source.copy_low(4u, 6u);
        return 0x4204A7B1u;
    }
    case 0x4204A7BDu: { // unpcklpd xmm7, xmm7
        source.unpack_self(7u);
        return 0x4204A7C1u;
    }
    case 0x4204A800u: { // movlpd xmm4, qword ptr [0x4216aae8]
        const U token = 0x4216AAE8u;
        source.load_low(4u, token, false);
        return 0x4204A808u;
    }
    case 0x4204A808u: { // andpd xmm3, xmm1
        source.bits_register(3u, 1u, Bits::And);
        return 0x4204A80Cu;
    }
    case 0x4204A80Cu: { // andpd xmm4, xmm6
        source.bits_register(4u, 6u, Bits::And);
        return 0x4204A810u;
    }
    case 0x4204A814u: { // xorpd xmm2, xmm2
        source.known(2u, 0u);
        return 0x4204A818u;
    }
    case 0x4204A81Du: { // pinsrw xmm2, edx, 3
        source.insert_word(2u, R::Edx, 3u);
        return 0x4204A822u;
    }
    case 0x4204A822u: { // movsd xmm5, xmm3
        source.copy_low(5u, 3u);
        return 0x4204A826u;
    }
    case 0x4204A83Au: { // movapd xmm2, xmmword ptr [0x421699f0]
        const U token = 0x421699F0u;
        source.load_full(2u, token, false);
        return 0x4204A842u;
    }
    case 0x4204A84Eu: { // movapd xmm1, xmmword ptr [0x42169a00]
        const U token = 0x42169A00u;
        source.load_full(1u, token, false);
        return 0x4204A856u;
    }
    case 0x4204A85Au: { // pshufd xmm4, xmm6, 0xee
        source.shuffle(4u, 6u, 0xEEu);
        return 0x4204A85Fu;
    }
    case 0x4204A891u: { // movsd xmm0, xmm3
        source.copy_low(0u, 3u);
        return 0x4204A895u;
    }
    case 0x4204A8B9u: { // movapd xmm3, xmmword ptr [eax + 0x42169a10]
        const U token = source.g(R::Eax) + 0x42169A10u;
        source.load_full(3u, token, false);
        return 0x4204A8C1u;
    }
    case 0x4204A8C1u: { // movapd xmm6, xmmword ptr [0x4216aac0]
        const U token = 0x4216AAC0u;
        source.load_full(6u, token, false);
        return 0x4204A8C9u;
    }
    case 0x4204A8D1u: { // pshufd xmm1, xmm2, 0xee
        source.shuffle(1u, 2u, 0xEEu);
        return 0x4204A8D6u;
    }
    case 0x4204A8DAu: { // xorpd xmm7, xmm7
        source.known(7u, 0u);
        return 0x4204A8DEu;
    }
    case 0x4204A8E7u: { // pinsrw xmm7, edx, 3
        source.insert_word(7u, R::Edx, 3u);
        return 0x4204A8ECu;
    }
    case 0x4204A8F0u: { // movlpd xmm4, qword ptr [0x4216aae0]
        const U token = 0x4216AAE0u;
        source.load_low(4u, token, false);
        return 0x4204A8F8u;
    }
    case 0x4204A8F8u: { // movd xmm1, ecx
        source.from_gp(1u, R::Ecx);
        return 0x4204A8FCu;
    }
    case 0x4204A906u: { // psllq xmm1, 0x2d
        source.shift(1u, 45u, true);
        return 0x4204A90Bu;
    }
    case 0x4204A90Bu: { // pshufd xmm1, xmm1, 0x44
        source.shuffle(1u, 1u, 0x44u);
        return 0x4204A910u;
    }
    case 0x4204A910u: { // movapd xmm7, xmmword ptr [0x4216aad0]
        const U token = 0x4216AAD0u;
        source.load_full(7u, token, false);
        return 0x4204A918u;
    }
    case 0x4204A924u: { // unpcklpd xmm0, xmm0
        source.unpack_self(0u);
        return 0x4204A928u;
    }
    case 0x4204A940u: { // pshufd xmm6, xmm7, 0xee
        source.shuffle(6u, 7u, 0xEEu);
        return 0x4204A945u;
    }
    case 0x4204A949u: { // pshufd xmm5, xmm3, 0xee
        source.shuffle(5u, 3u, 0xEEu);
        return 0x4204A94Eu;
    }
    case 0x4204A969u: { // movlpd qword ptr [esp + 4], xmm0
        const U token = source.g(R::Esp) + 0x00000004u;
        source.store_low(0u, token, true);
        return 0x4204A96Fu;
    }
    case 0x4204A977u: { // movlpd xmm1, qword ptr [esp + 0xc]
        const U token = source.g(R::Esp) + 0x0000000Cu;
        source.load_low(1u, token, true);
        return 0x4204A97Du;
    }
    case 0x4204A97Du: { // movlpd xmm3, qword ptr [0x4216aab0]
        const U token = 0x4216AAB0u;
        source.load_low(3u, token, false);
        return 0x4204A985u;
    }
    case 0x4204A985u: { // movd eax, xmm1
        source.to_gp(R::Eax, 1u);
        return 0x4204A989u;
    }
    case 0x4204A989u: { // movsd xmm2, xmm1
        source.copy_low(2u, 1u);
        return 0x4204A98Du;
    }
    case 0x4204A98Du: { // andpd xmm1, xmm3
        source.bits_register(1u, 3u, Bits::And);
        return 0x4204A991u;
    }
    case 0x4204A991u: { // psrlq xmm1, 0x20
        source.shift(1u, 32u, false);
        return 0x4204A996u;
    }
    case 0x4204A996u: { // movd ecx, xmm1
        source.to_gp(R::Ecx, 1u);
        return 0x4204A99Au;
    }
    case 0x4204A9C2u: { // psllq xmm3, 0x34
        source.shift(3u, 52u, true);
        return 0x4204A9C7u;
    }
    case 0x4204A9C7u: { // orpd xmm2, xmm3
        source.bits_register(2u, 3u, Bits::Or);
        return 0x4204A9CBu;
    }
    case 0x4204A9D0u: { // movd xmm3, ecx
        source.from_gp(3u, R::Ecx);
        return 0x4204A9D4u;
    }
    case 0x4204A9D4u: { // psrlq xmm1, 0x14
        source.shift(1u, 20u, false);
        return 0x4204A9D9u;
    }
    case 0x4204A9D9u: { // psubd xmm1, xmm3
        source.lanes(1u, 3u, Lanes::Subtract32);
        return 0x4204A9DDu;
    }
    case 0x4204A9DDu: { // pxor xmm3, xmm3
        source.known(3u, 0u);
        return 0x4204A9E1u;
    }
    case 0x4204A9E1u: { // pmaxsw xmm1, xmm3
        source.lanes(1u, 3u, Lanes::MaximumSigned16);
        return 0x4204A9E5u;
    }
    case 0x4204A9E5u: { // psllq xmm2, xmm1
        source.shift_register(2u, 1u);
        return 0x4204A9E9u;
    }
    case 0x4204A9E9u: { // pcmpeqd xmm2, xmm3
        source.lanes(2u, 3u, Lanes::Equal32);
        return 0x4204A9EDu;
    }
    case 0x4204A9EDu: { // pmovmskb eax, xmm2
        source.byte_sign_mask(R::Eax, 2u);
        return 0x4204A9F1u;
    }
    case 0x4204AA15u: { // movlpd xmm1, qword ptr [esp + 0xc]
        const U token = source.g(R::Esp) + 0x0000000Cu;
        source.load_low(1u, token, true);
        return 0x4204AA1Bu;
    }
    case 0x4204AA1Bu: { // movlpd xmm2, qword ptr [esp + 0xc]
        const U token = source.g(R::Esp) + 0x0000000Cu;
        source.load_low(2u, token, true);
        return 0x4204AA21u;
    }
    case 0x4204AA26u: { // movd xmm3, ecx
        source.from_gp(3u, R::Ecx);
        return 0x4204AA2Au;
    }
    case 0x4204AA2Au: { // andpd xmm1, xmmword ptr [0x4216aab0]
        const U token = 0x4216AAB0u;
        source.bits_memory(1u, token, false, Bits::And);
        return 0x4204AA32u;
    }
    case 0x4204AA32u: { // psrlq xmm1, 0x34
        source.shift(1u, 52u, false);
        return 0x4204AA37u;
    }
    case 0x4204AA37u: { // psubd xmm1, xmm3
        source.lanes(1u, 3u, Lanes::Subtract32);
        return 0x4204AA3Bu;
    }
    case 0x4204AA3Bu: { // movlpd xmm3, qword ptr [0x4216ab10]
        const U token = 0x4216AB10u;
        source.load_low(3u, token, false);
        return 0x4204AA43u;
    }
    case 0x4204AA43u: { // psllq xmm2, xmm1
        source.shift_register(2u, 1u);
        return 0x4204AA47u;
    }
    case 0x4204AA47u: { // pcmpeqd xmm2, xmm3
        source.lanes(2u, 3u, Lanes::Equal32);
        return 0x4204AA4Bu;
    }
    case 0x4204AA4Bu: { // pmovmskb eax, xmm2
        source.byte_sign_mask(R::Eax, 2u);
        return 0x4204AA4Fu;
    }
    case 0x4204AA6Bu: { // movlpd xmm3, qword ptr [0x4216aa90]
        const U token = 0x4216AA90u;
        source.load_low(3u, token, false);
        return 0x4204AA73u;
    }
    case 0x4204AA73u: { // movlpd xmm2, qword ptr [0x4216aaa0]
        const U token = 0x4216AAA0u;
        source.load_low(2u, token, false);
        return 0x4204AA7Bu;
    }
    case 0x4204AA80u: { // movlpd xmm7, qword ptr [esp + 4]
        const U token = source.g(R::Esp) + 0x00000004u;
        source.load_low(7u, token, true);
        return 0x4204AA86u;
    }
    case 0x4204AA86u: { // movlpd xmm4, qword ptr [esp + 4]
        const U token = source.g(R::Esp) + 0x00000004u;
        source.load_low(4u, token, true);
        return 0x4204AA8Cu;
    }
    case 0x4204AA8Cu: { // movd edx, xmm7
        source.to_gp(R::Edx, 7u);
        return 0x4204AA90u;
    }
    case 0x4204AA90u: { // psrlq xmm7, 0x20
        source.shift(7u, 32u, false);
        return 0x4204AA95u;
    }
    case 0x4204AA95u: { // movd eax, xmm7
        source.to_gp(R::Eax, 7u);
        return 0x4204AA99u;
    }
    case 0x4204AAC4u: { // xorpd xmm0, xmm0
        source.known(0u, 0u);
        return 0x4204AAC8u;
    }
    case 0x4204AACDu: { // pinsrw xmm0, eax, 3
        source.insert_word(0u, R::Eax, 3u);
        return 0x4204AAD2u;
    }
    case 0x4204AAD2u: { // movlpd xmm7, qword ptr [0x4216aa90]
        const U token = 0x4216AA90u;
        source.load_low(7u, token, false);
        return 0x4204AADAu;
    }
    case 0x4204AADAu: { // movlpd xmm2, qword ptr [0x4216aaa0]
        const U token = 0x4216AAA0u;
        source.load_low(2u, token, false);
        return 0x4204AAE2u;
    }
    case 0x4204AAE6u: { // movd edx, xmm4
        source.to_gp(R::Edx, 4u);
        return 0x4204AAEAu;
    }
    case 0x4204AAEAu: { // psrlq xmm4, 0x20
        source.shift(4u, 32u, false);
        return 0x4204AAEFu;
    }
    case 0x4204AAEFu: { // movd eax, xmm4
        source.to_gp(R::Eax, 4u);
        return 0x4204AAF3u;
    }
    case 0x4204AAF8u: { // andpd xmm7, xmm0
        source.bits_register(7u, 0u, Bits::And);
        return 0x4204AAFCu;
    }
    case 0x4204AAFCu: { // movsd xmm4, xmm0
        source.copy_low(4u, 0u);
        return 0x4204AB00u;
    }
    case 0x4204AB00u: { // andpd xmm0, xmmword ptr [0x4216aab0]
        const U token = 0x4216AAB0u;
        source.bits_memory(0u, token, false, Bits::And);
        return 0x4204AB08u;
    }
    case 0x4204AB08u: { // psrlq xmm0, 0x2c
        source.shift(0u, 44u, false);
        return 0x4204AB0Du;
    }
    case 0x4204AB0Du: { // pextrw eax, xmm0, 0
        source.extract_word(R::Eax, 0u, 0u);
        return 0x4204AB12u;
    }
    case 0x4204AB12u: { // orpd xmm7, xmm2
        source.bits_register(7u, 2u, Bits::Or);
        return 0x4204AB16u;
    }
    case 0x4204AB2Cu: { // movlpd xmm5, qword ptr [eax*4 + 0x42166990]
        const U token = source.g(R::Eax) * 4u + 0x42166990u;
        source.load_low(5u, token, false);
        return 0x4204AB35u;
    }
    case 0x4204AB37u: { // movapd xmm6, xmmword ptr [eax*4 + 0x42166da0]
        const U token = source.g(R::Eax) * 4u + 0x42166DA0u;
        source.load_full(6u, token, false);
        return 0x4204AB40u;
    }
    case 0x4204AB72u: { // movd xmm0, edx
        source.from_gp(0u, R::Edx);
        return 0x4204AB76u;
    }
    case 0x4204AB76u: { // psllq xmm0, 0x20
        source.shift(0u, 32u, true);
        return 0x4204AB7Bu;
    }
    case 0x4204AB7Bu: { // movlpd xmm1, qword ptr [0x4216aaa0]
        const U token = 0x4216AAA0u;
        source.load_low(1u, token, false);
        return 0x4204AB83u;
    }
    case 0x4204AB83u: { // movlpd xmm2, qword ptr [esp + 4]
        const U token = source.g(R::Esp) + 0x00000004u;
        source.load_low(2u, token, true);
        return 0x4204AB89u;
    }
    case 0x4204ABA8u: { // movlpd xmm3, qword ptr [0x4216aa90]
        const U token = 0x4216AA90u;
        source.load_low(3u, token, false);
        return 0x4204ABB0u;
    }
    case 0x4204ABB0u: { // xorpd xmm1, xmm1
        source.known(1u, 0u);
        return 0x4204ABB4u;
    }
    case 0x4204ABB4u: { // andpd xmm3, xmm4
        source.bits_register(3u, 4u, Bits::And);
        return 0x4204ABB8u;
    }
    case 0x4204ABB8u: { // pcmpeqd xmm1, xmm3
        source.lanes(1u, 3u, Lanes::Equal32);
        return 0x4204ABBCu;
    }
    case 0x4204ABBCu: { // pmovmskb ecx, xmm1
        source.byte_sign_mask(R::Ecx, 1u);
        return 0x4204ABC0u;
    }
    case 0x4204ABD2u: { // pextrw ecx, xmm4, 3
        source.extract_word(R::Ecx, 4u, 3u);
        return 0x4204ABD7u;
    }
    case 0x4204ABF2u: { // movlpd xmm1, qword ptr [esp + 0xc]
        const U token = source.g(R::Esp) + 0x0000000Cu;
        source.load_low(1u, token, true);
        return 0x4204ABF8u;
    }
    case 0x4204ABF8u: { // movlpd xmm2, qword ptr [esp + 0xc]
        const U token = source.g(R::Esp) + 0x0000000Cu;
        source.load_low(2u, token, true);
        return 0x4204ABFEu;
    }
    case 0x4204AC03u: { // movd xmm3, ecx
        source.from_gp(3u, R::Ecx);
        return 0x4204AC07u;
    }
    case 0x4204AC07u: { // andpd xmm1, xmmword ptr [0x4216aab0]
        const U token = 0x4216AAB0u;
        source.bits_memory(1u, token, false, Bits::And);
        return 0x4204AC0Fu;
    }
    case 0x4204AC0Fu: { // psrlq xmm1, 0x34
        source.shift(1u, 52u, false);
        return 0x4204AC14u;
    }
    case 0x4204AC14u: { // psubd xmm1, xmm3
        source.lanes(1u, 3u, Lanes::Subtract32);
        return 0x4204AC18u;
    }
    case 0x4204AC18u: { // pxor xmm3, xmm3
        source.known(3u, 0u);
        return 0x4204AC1Cu;
    }
    case 0x4204AC1Cu: { // psllq xmm2, xmm1
        source.shift_register(2u, 1u);
        return 0x4204AC20u;
    }
    case 0x4204AC20u: { // pcmpeqd xmm2, xmm3
        source.lanes(2u, 3u, Lanes::Equal32);
        return 0x4204AC24u;
    }
    case 0x4204AC24u: { // pmovmskb eax, xmm2
        source.byte_sign_mask(R::Eax, 2u);
        return 0x4204AC28u;
    }
    case 0x4204AC34u: { // movlpd xmm1, qword ptr [esp + 0xc]
        const U token = source.g(R::Esp) + 0x0000000Cu;
        source.load_low(1u, token, true);
        return 0x4204AC3Au;
    }
    case 0x4204AC3Au: { // pextrw eax, xmm1, 3
        source.extract_word(R::Eax, 1u, 3u);
        return 0x4204AC3Fu;
    }
    case 0x4204AC57u: { // movlpd xmm1, qword ptr [esp + 0xc]
        const U token = source.g(R::Esp) + 0x0000000Cu;
        source.load_low(1u, token, true);
        return 0x4204AC5Du;
    }
    case 0x4204AC5Du: { // pextrw eax, xmm1, 3
        source.extract_word(R::Eax, 1u, 3u);
        return 0x4204AC62u;
    }
    case 0x4204AC73u: { // movlpd xmm1, qword ptr [esp + 0xc]
        const U token = source.g(R::Esp) + 0x0000000Cu;
        source.load_low(1u, token, true);
        return 0x4204AC79u;
    }
    case 0x4204AC79u: { // pextrw eax, xmm1, 3
        source.extract_word(R::Eax, 1u, 3u);
        return 0x4204AC7Eu;
    }
    case 0x4204AC93u: { // movsd xmm0, xmm4
        source.copy_low(0u, 4u);
        return 0x4204AC97u;
    }
    case 0x4204ACA1u: { // movlpd xmm2, qword ptr [esp + 4]
        const U token = source.g(R::Esp) + 0x00000004u;
        source.load_low(2u, token, true);
        return 0x4204ACA7u;
    }
    case 0x4204ACA7u: { // movd eax, xmm2
        source.to_gp(R::Eax, 2u);
        return 0x4204ACABu;
    }
    case 0x4204ACABu: { // psrlq xmm2, 0x20
        source.shift(2u, 32u, false);
        return 0x4204ACB0u;
    }
    case 0x4204ACB0u: { // movd edx, xmm2
        source.to_gp(R::Edx, 2u);
        return 0x4204ACB4u;
    }
    case 0x4204ACCAu: { // movlpd xmm1, qword ptr [0x4216aaf8]
        const U token = 0x4216AAF8u;
        source.load_low(1u, token, false);
        return 0x4204ACD2u;
    }
    case 0x4204ACD2u: { // movlpd xmm0, qword ptr [0x4216ab30]
        const U token = 0x4216AB30u;
        source.load_low(0u, token, false);
        return 0x4204ACDAu;
    }
    case 0x4204ACE8u: { // movlpd xmm4, qword ptr [esp + 4]
        const U token = source.g(R::Esp) + 0x00000004u;
        source.load_low(4u, token, true);
        return 0x4204ACEEu;
    }
    case 0x4204ACEEu: { // movlpd xmm2, qword ptr [esp + 0xc]
        const U token = source.g(R::Esp) + 0x0000000Cu;
        source.load_low(2u, token, true);
        return 0x4204ACF4u;
    }
    case 0x4204ACF4u: { // movd eax, xmm4
        source.to_gp(R::Eax, 4u);
        return 0x4204ACF8u;
    }
    case 0x4204ACFDu: { // psrlq xmm4, 0x20
        source.shift(4u, 32u, false);
        return 0x4204AD02u;
    }
    case 0x4204AD02u: { // movd edx, xmm4
        source.to_gp(R::Edx, 4u);
        return 0x4204AD06u;
    }
    case 0x4204AD1Du: { // movlpd xmm3, qword ptr [0x4216aa90]
        const U token = 0x4216AA90u;
        source.load_low(3u, token, false);
        return 0x4204AD25u;
    }
    case 0x4204AD25u: { // xorpd xmm1, xmm1
        source.known(1u, 0u);
        return 0x4204AD29u;
    }
    case 0x4204AD29u: { // andpd xmm3, xmm2
        source.bits_register(3u, 2u, Bits::And);
        return 0x4204AD2Du;
    }
    case 0x4204AD2Du: { // pcmpeqd xmm1, xmm3
        source.lanes(1u, 3u, Lanes::Equal32);
        return 0x4204AD31u;
    }
    case 0x4204AD31u: { // pmovmskb eax, xmm1
        source.byte_sign_mask(R::Eax, 1u);
        return 0x4204AD35u;
    }
    case 0x4204AD41u: { // pextrw eax, xmm2, 3
        source.extract_word(R::Eax, 2u, 3u);
        return 0x4204AD46u;
    }
    case 0x4204AD46u: { // movlpd xmm4, qword ptr [esp + 4]
        const U token = source.g(R::Esp) + 0x00000004u;
        source.load_low(4u, token, true);
        return 0x4204AD4Cu;
    }
    case 0x4204AD67u: { // pextrw eax, xmm4, 3
        source.extract_word(R::Eax, 4u, 3u);
        return 0x4204AD6Cu;
    }
    case 0x4204AD7Bu: { // pextrw eax, xmm4, 3
        source.extract_word(R::Eax, 4u, 3u);
        return 0x4204AD80u;
    }
    case 0x4204AD9Au: { // movsd xmm0, xmm2
        source.copy_low(0u, 2u);
        return 0x4204AD9Eu;
    }
    case 0x4204ADA5u: { // movd eax, xmm4
        source.to_gp(R::Eax, 4u);
        return 0x4204ADA9u;
    }
    case 0x4204ADA9u: { // psrlq xmm4, 0x20
        source.shift(4u, 32u, false);
        return 0x4204ADAEu;
    }
    case 0x4204ADAEu: { // movd edx, xmm4
        source.to_gp(R::Edx, 4u);
        return 0x4204ADB2u;
    }
    case 0x4204ADBCu: { // movlpd xmm0, qword ptr [0x4216aaa0]
        const U token = 0x4216AAA0u;
        source.load_low(0u, token, false);
        return 0x4204ADC4u;
    }
    case 0x4204ADCEu: { // movd eax, xmm4
        source.to_gp(R::Eax, 4u);
        return 0x4204ADD2u;
    }
    case 0x4204ADEDu: { // movlpd qword ptr [esp + 4], xmm0
        const U token = source.g(R::Esp) + 0x00000004u;
        source.store_low(0u, token, true);
        return 0x4204ADF3u;
    }
    case 0x4204AE01u: { // movlpd qword ptr [esp + 0x10], xmm0
        const U token = source.g(R::Esp) + 0x00000010u;
        source.store_low(0u, token, true);
        return 0x4204AE07u;
    }
    case 0x4204AE85u: { // movsd xmm0, xmm3
        source.copy_low(0u, 3u);
        return 0x4204AE89u;
    }
    case 0x4204AEB5u: { // movapd xmm3, xmmword ptr [eax + 0x42169a10]
        const U token = source.g(R::Eax) + 0x42169A10u;
        source.load_full(3u, token, false);
        return 0x4204AEBDu;
    }
    case 0x4204AEBDu: { // movapd xmm6, xmmword ptr [0x4216aac0]
        const U token = 0x4216AAC0u;
        source.load_full(6u, token, false);
        return 0x4204AEC5u;
    }
    case 0x4204AECDu: { // pshufd xmm1, xmm2, 0xee
        source.shuffle(1u, 2u, 0xEEu);
        return 0x4204AED2u;
    }
    case 0x4204AEDEu: { // movlpd xmm4, qword ptr [0x4216aae0]
        const U token = 0x4216AAE0u;
        source.load_low(4u, token, false);
        return 0x4204AEE6u;
    }
    case 0x4204AEE6u: { // movd xmm1, edx
        source.from_gp(1u, R::Edx);
        return 0x4204AEEAu;
    }
    case 0x4204AEFFu: { // xorpd xmm7, xmm7
        source.known(7u, 0u);
        return 0x4204AF03u;
    }
    case 0x4204AF08u: { // pinsrw xmm7, eax, 3
        source.insert_word(7u, R::Eax, 3u);
        return 0x4204AF0Du;
    }
    case 0x4204AF17u: { // psllq xmm1, 0x2d
        source.shift(1u, 45u, true);
        return 0x4204AF1Cu;
    }
    case 0x4204AF1Cu: { // pshufd xmm1, xmm1, 0x44
        source.shuffle(1u, 1u, 0x44u);
        return 0x4204AF21u;
    }
    case 0x4204AF21u: { // movapd xmm7, xmmword ptr [0x4216aad0]
        const U token = 0x4216AAD0u;
        source.load_full(7u, token, false);
        return 0x4204AF29u;
    }
    case 0x4204AF35u: { // unpcklpd xmm0, xmm0
        source.unpack_self(0u);
        return 0x4204AF39u;
    }
    case 0x4204AF51u: { // pshufd xmm6, xmm7, 0xee
        source.shuffle(6u, 7u, 0xEEu);
        return 0x4204AF56u;
    }
    case 0x4204AF5Au: { // pshufd xmm5, xmm3, 0xee
        source.shuffle(5u, 3u, 0xEEu);
        return 0x4204AF5Fu;
    }
    case 0x4204AF67u: { // movd xmm7, ecx
        source.from_gp(7u, R::Ecx);
        return 0x4204AF6Bu;
    }
    case 0x4204AF6Bu: { // psllq xmm7, 0x2d
        source.shift(7u, 45u, true);
        return 0x4204AF70u;
    }
    case 0x4204AF70u: { // movd xmm2, edx
        source.from_gp(2u, R::Edx);
        return 0x4204AF74u;
    }
    case 0x4204AF74u: { // pcmpeqd xmm1, xmm1
        source.lanes(1u, 1u, Lanes::Equal32);
        return 0x4204AF78u;
    }
    case 0x4204AF78u: { // psllq xmm1, xmm2
        source.shift_register(1u, 2u);
        return 0x4204AF7Cu;
    }
    case 0x4204AF84u: { // andpd xmm1, xmm3
        source.bits_register(1u, 3u, Bits::And);
        return 0x4204AF88u;
    }
    case 0x4204AF8Cu: { // xorpd xmm6, xmm6
        source.known(6u, 0u);
        return 0x4204AF90u;
    }
    case 0x4204AF90u: { // pcmpeqd xmm4, xmm4
        source.lanes(4u, 4u, Lanes::Equal32);
        return 0x4204AF94u;
    }
    case 0x4204AF94u: { // psllq xmm4, xmm2
        source.shift_register(4u, 2u);
        return 0x4204AF98u;
    }
    case 0x4204AF9Cu: { // movsd xmm2, xmm1
        source.copy_low(2u, 1u);
        return 0x4204AFA0u;
    }
    case 0x4204AFA4u: { // andpd xmm1, xmm4
        source.bits_register(1u, 4u, Bits::And);
        return 0x4204AFA8u;
    }
    case 0x4204AFA8u: { // pinsrw xmm6, edi, 3
        source.insert_word(6u, R::Edi, 3u);
        return 0x4204AFADu;
    }
    case 0x4204AFD4u: { // pextrw eax, xmm0, 3
        source.extract_word(R::Eax, 0u, 3u);
        return 0x4204AFD9u;
    }
    case 0x4204AFFFu: { // movlpd qword ptr [esp + 4], xmm0
        const U token = source.g(R::Esp) + 0x00000004u;
        source.store_low(0u, token, true);
        return 0x4204B005u;
    }
    case 0x4204B01Eu: { // pextrw eax, xmm0, 3
        source.extract_word(R::Eax, 0u, 3u);
        return 0x4204B023u;
    }
    case 0x4204B049u: { // movlpd qword ptr [esp + 4], xmm0
        const U token = source.g(R::Esp) + 0x00000004u;
        source.store_low(0u, token, true);
        return 0x4204B04Fu;
    }
    case 0x4204B057u: { // movlpd xmm0, qword ptr [0x4216ab28]
        const U token = 0x4216AB28u;
        source.load_low(0u, token, false);
        return 0x4204B05Fu;
    }
    case 0x4204B05Fu: { // movd xmm1, ecx
        source.from_gp(1u, R::Ecx);
        return 0x4204B063u;
    }
    case 0x4204B067u: { // psllq xmm1, 0x2d
        source.shift(1u, 45u, true);
        return 0x4204B06Cu;
    }
    case 0x4204B06Cu: { // orpd xmm0, xmm1
        source.bits_register(0u, 1u, Bits::Or);
        return 0x4204B070u;
    }
    case 0x4204B084u: { // movlpd xmm0, qword ptr [0x4216ab18]
        const U token = 0x4216AB18u;
        source.load_low(0u, token, false);
        return 0x4204B08Cu;
    }
    case 0x4204B099u: { // movlpd xmm0, qword ptr [0x4216ab20]
        const U token = 0x4216AB20u;
        source.load_low(0u, token, false);
        return 0x4204B0A1u;
    }
    case 0x4204B0AAu: { // pshufd xmm4, xmm1, 0x44
        source.shuffle(4u, 1u, 0x44u);
        return 0x4204B0AFu;
    }
    case 0x4204B0B3u: { // pextrw eax, xmm4, 3
        source.extract_word(R::Eax, 4u, 3u);
        return 0x4204B0B8u;
    }
    case 0x4204B0E4u: { // movd xmm0, ecx
        source.from_gp(0u, R::Ecx);
        return 0x4204B0E8u;
    }
    case 0x4204B0E8u: { // psllq xmm0, 0x2d
        source.shift(0u, 45u, true);
        return 0x4204B0EDu;
    }
    case 0x4204B0F0u: { // movlpd qword ptr [esp + 4], xmm0
        const U token = source.g(R::Esp) + 0x00000004u;
        source.store_low(0u, token, true);
        return 0x4204B0F6u;
    }
    case 0x4204B0FEu: { // movlpd xmm4, qword ptr [esp + 4]
        const U token = source.g(R::Esp) + 0x00000004u;
        source.load_low(4u, token, true);
        return 0x4204B104u;
    }
    case 0x4204B104u: { // pextrw edx, xmm4, 3
        source.extract_word(R::Edx, 4u, 3u);
        return 0x4204B109u;
    }
    case 0x4204B115u: { // pextrw eax, xmm1, 3
        source.extract_word(R::Eax, 1u, 3u);
        return 0x4204B11Au;
    }
    default:
        unsupported("power vector source has no selected instruction at this PC");
    }
}
} // namespace fc::detail
