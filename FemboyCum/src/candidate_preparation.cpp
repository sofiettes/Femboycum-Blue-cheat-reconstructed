#include "fc/candidate_preparation.hpp"

#include <bit>
#include <cstring>
#include <xmmintrin.h>

namespace fc {
namespace {
using U = std::uint32_t;
using Frame = CandidateCollectionCallFrame;

class Memory {
public:
    explicit Memory(CandidateStorageEffects& storage) : storage_(storage) {}
    std::span<std::uint8_t> bytes(U token, U count) {
        auto result = storage_.bind_bytes(token, count);
        if (result.size() != count)
            throw UnsupportedCandidatePreparationPath("preparation storage binding has the wrong extent");
        return result;
    }
    U word(U token) {
        const auto source = bytes(token, 4); U value;
        std::memcpy(&value, source.data(), 4); return value;
    }
    void put(U token, U value) {
        const auto target = bytes(token, 4); std::memcpy(target.data(), &value, 4);
    }
    void put_byte(U token, std::uint8_t value) { bytes(token, 1)[0] = value; }
    std::uint8_t byte(U token) { return bytes(token, 1)[0]; }
    std::uint64_t pair(U token) {
        const auto source = bytes(token, 8); std::uint64_t value;
        std::memcpy(&value, source.data(), 8); return value;
    }
    void put_pair(U token, std::uint64_t value) {
        const auto target = bytes(token, 8); std::memcpy(target.data(), &value, 8);
    }
    __m128 vector(U token, bool aligned = false) {
        alignment(token, aligned); const auto source = bytes(token, 16); __m128 value;
        std::memcpy(&value, source.data(), 16); return value;
    }
    void put_vector(U token, __m128 value, bool aligned = false) {
        alignment(token, aligned); const auto target = bytes(token, 16);
        std::memcpy(target.data(), &value, 16);
    }
private:
    CandidateStorageEffects& storage_;
    static void alignment(U token, bool aligned) {
        if (aligned && (token & 15u) != 0)
            throw UnsupportedCandidatePreparationPath("preparation MOVAPS token is unaligned");
    }
};

void require_epoch(Memory& memory, CandidateEntryCollectionEffects& common, U cache) {
    const auto cached = memory.word(cache);
    const auto tls = memory.word(0x42518540u);
    const auto current = common.thread_epoch(tls);
    if (std::bit_cast<std::int32_t>(cached) > std::bit_cast<std::int32_t>(current))
        throw UnsupportedCandidatePreparationPath("preparation enters a cold native initializer");
}

void metadata_arguments(U esi, Memory& m) {
    U eax{}, ecx{}, edx{};
    __m128 xmm0{};
    m.put(esi + 4, 0x57013d07u); //4148BDBD
    m.put(esi, 0x28ea046au); //4148BDC4
    eax=m.word(esi); //4148BDCA
    ecx=m.word(esi + 4); //4148BDCC
    m.put(esi + 0x94u, ecx); //4148BDCF
    m.put(esi + 0x90u, eax); //4148BDD5
    m.put(esi + 4, 0x6ad0cfdu); //4148BDDB
    m.put(esi, 0x287c29edu); //4148BDE2
    eax=m.word(esi); //4148BDE8
    ecx=m.word(esi + 4); //4148BDEA
    m.put(esi + 0x9cu, ecx); //4148BDED
    m.put(esi + 0x98u, eax); //4148BDF3
    m.put(esi + 4, 0x680fab6cu); //4148BDF9
    m.put(esi, 0x710512e7u); //4148BE00
    eax=m.word(esi); //4148BE06
    ecx=m.word(esi + 4); //4148BE08
    m.put(esi + 0xa4u, ecx); //4148BE0B
    m.put(esi + 0xa0u, eax); //4148BE11
    m.put(esi + 4, 0xde62c9cdu); //4148BE17
    m.put(esi, 0x70d25146u); //4148BE1E
    eax=m.word(esi); //4148BE24
    ecx=m.word(esi + 4); //4148BE26
    m.put(esi + 0xacu, ecx); //4148BE29
    m.put(esi + 0xa8u, eax); //4148BE2F
    m.put(esi + 4, 0x23695a6eu); //4148BE35
    m.put(esi, 0x64825b07u); //4148BE3C
    eax=m.word(esi); //4148BE42
    ecx=m.word(esi + 4); //4148BE44
    m.put(esi + 4, ecx); //4148BE47
    m.put(esi, eax); //4148BE4A
    m.put(esi + 0x64u, 0x6fca658fu); //4148BE4C
    m.put(esi + 0x60u, 0x671b4784u); //4148BE53
    eax=m.word(esi + 0x60u); //4148BE5A
    ecx=m.word(esi + 0x64u); //4148BE5D
    m.put(esi + 0xcu, ecx); //4148BE60
    m.put(esi + 8, eax); //4148BE63
    m.put(esi + 0x64u, 0x680fab6cu); //4148BE66
    m.put(esi + 0x60u, 0x71051289u); //4148BE6D
    eax=m.word(esi + 0x60u); //4148BE74
    ecx=m.word(esi + 0x64u); //4148BE77
    m.put(esi + 0x14u, ecx); //4148BE7A
    m.put(esi + 0x10u, eax); //4148BE7D
    m.put(esi + 0x64u, 0xde62c9cdu); //4148BE80
    m.put(esi + 0x60u, 0x70d25146u); //4148BE87
    eax=m.word(esi + 0x60u); //4148BE8E
    ecx=m.word(esi + 0x64u); //4148BE91
    m.put(esi + 0x1cu, ecx); //4148BE94
    m.put(esi + 0x18u, eax); //4148BE97
    eax=esi; //4148BE9A
    m.put(esi + 0x60u, eax); //4148BE9C
    m.put(esi + 0x64u, 0x0u); //4148BE9F
    ecx=m.word(esi + 0x60u); //4148BEA6
    edx=m.word(esi + 0x64u); //4148BEA9
    xmm0=m.vector(esi + 0x90u, true); //4148BEAC
    xmm0=_mm_xor_ps(xmm0,m.vector(ecx)); //4148BEB3
    m.put_vector(esi + 0x90u, xmm0, true); //4148BEB6
    xmm0=m.vector(esi + 0xa0u, true); //4148BEBD
    xmm0=_mm_xor_ps(xmm0,m.vector(ecx + 0x10u)); //4148BEC4
    m.put_vector(esi + 0xa0u, xmm0, true); //4148BEC8
    m.put(esi + 4, 0x620c290fu); //4148BECF
    m.put(esi, 0x26dd0f43u); //4148BED6
    ecx=m.word(esi); //4148BEDC
    edx=m.word(esi + 4); //4148BEDE
    m.put(esi + 0x64u, edx); //4148BEE1
    m.put(esi + 0x60u, ecx); //4148BEE4
    m.put(esi + 4, 0x8a40cfbu); //4148BEE7
    m.put(esi, 0x6762eeau); //4148BEEE
    ecx=m.word(esi); //4148BEF4
    edx=m.word(esi + 4); //4148BEF6
    m.put(esi + 0x6cu, edx); //4148BEF9
    m.put(esi + 0x68u, ecx); //4148BEFC
    m.put(esi + 4, 0x680fab6cu); //4148BEFF
    m.put(esi, 0x71051289u); //4148BF06
    ecx=m.word(esi); //4148BF0C
    edx=m.word(esi + 4); //4148BF0E
    m.put(esi + 0x74u, edx); //4148BF11
    m.put(esi + 0x70u, ecx); //4148BF14
    m.put(esi + 4, 0xde62c9cdu); //4148BF17
    m.put(esi, 0x70d25146u); //4148BF1E
    ecx=m.word(esi); //4148BF24
    edx=m.word(esi + 4); //4148BF26
    m.put(esi + 0x7cu, edx); //4148BF29
    m.put(esi + 0x78u, ecx); //4148BF2C
    m.put(esi + 4, 0x23695a6eu); //4148BF2F
    m.put(esi, 0x64825b07u); //4148BF36
    ecx=m.word(esi); //4148BF3C
    edx=m.word(esi + 4); //4148BF3E
    m.put(esi + 4, edx); //4148BF41
    m.put(esi, ecx); //4148BF44
    m.put(esi + 0x34u, 0x6fca658fu); //4148BF46
    m.put(esi + 0x30u, 0x671b4784u); //4148BF4D
    ecx=m.word(esi + 0x30u); //4148BF54
    edx=m.word(esi + 0x34u); //4148BF57
    m.put(esi + 0xcu, edx); //4148BF5A
    m.put(esi + 8, ecx); //4148BF5D
    m.put(esi + 0x34u, 0x680fab6cu); //4148BF60
    m.put(esi + 0x30u, 0x71051289u); //4148BF67
    ecx=m.word(esi + 0x30u); //4148BF6E
    edx=m.word(esi + 0x34u); //4148BF71
    m.put(esi + 0x14u, edx); //4148BF74
    m.put(esi + 0x10u, ecx); //4148BF77
    m.put(esi + 0x34u, 0xde62c9cdu); //4148BF7A
    m.put(esi + 0x30u, 0x70d25146u); //4148BF81
    ecx=m.word(esi + 0x30u); //4148BF88
    edx=m.word(esi + 0x34u); //4148BF8B
    m.put(esi + 0x1cu, edx); //4148BF8E
    m.put(esi + 0x18u, ecx); //4148BF91
    m.put(esi + 0x30u, eax); //4148BF94
    m.put(esi + 0x34u, 0x0u); //4148BF97
    ecx=m.word(esi + 0x30u); //4148BF9E
    edx=m.word(esi + 0x34u); //4148BFA1
    xmm0=m.vector(esi + 0x60u, true); //4148BFA4
    xmm0=_mm_xor_ps(xmm0,m.vector(ecx)); //4148BFA8
    m.put_vector(esi + 0x60u, xmm0, true); //4148BFAB
    xmm0=m.vector(esi + 0x70u, true); //4148BFAF
    xmm0=_mm_xor_ps(xmm0,m.vector(ecx + 0x10u)); //4148BFB3
    m.put_vector(esi + 0x70u, xmm0, true); //4148BFB7
    m.put(esi + 4, 0x4a0d2f1au); //4148BFBB
    m.put(esi, 0x37f2046au); //4148BFC2
    ecx=m.word(esi); //4148BFC8
    edx=m.word(esi + 4); //4148BFCA
    m.put(esi + 0x34u, edx); //4148BFCD
    m.put(esi + 0x30u, ecx); //4148BFD0
    m.put(esi + 4, 0x6fca658fu); //4148BFD3
    m.put(esi, 0x157f0febu); //4148BFDA
    ecx=m.word(esi); //4148BFE0
    edx=m.word(esi + 4); //4148BFE2
    m.put(esi + 0x3cu, edx); //4148BFE5
    m.put(esi + 0x38u, ecx); //4148BFE8
    m.put(esi + 4, 0x23695a6eu); //4148BFEB
    m.put(esi, 0x64825b07u); //4148BFF2
    ecx=m.word(esi); //4148BFF8
    edx=m.word(esi + 4); //4148BFFA
    m.put(esi + 4, edx); //4148BFFD
    m.put(esi, ecx); //4148C000
    m.put(esi + 0x54u, 0x6fca658fu); //4148C002
    m.put(esi + 0x50u, 0x671b4784u); //4148C009
    ecx=m.word(esi + 0x50u); //4148C010
    edx=m.word(esi + 0x54u); //4148C013
    m.put(esi + 0xcu, edx); //4148C016
    m.put(esi + 8, ecx); //4148C019
    m.put(esi + 0x50u, eax); //4148C01C
    m.put(esi + 0x54u, 0x0u); //4148C01F
    ecx=m.word(esi + 0x50u); //4148C026
    edx=m.word(esi + 0x54u); //4148C029
    xmm0=m.vector(esi + 0x30u, true); //4148C02C
    xmm0=_mm_xor_ps(xmm0,m.vector(ecx)); //4148C030
    m.put_vector(esi + 0x30u, xmm0, true); //4148C033
    m.put(esi + 4, 0x504c7a1du); //4148C037
    m.put(esi, 0x41a22822u); //4148C03E
    ecx=m.word(esi); //4148C044
    edx=m.word(esi + 4); //4148C046
    m.put(esi + 0x54u, edx); //4148C049
    m.put(esi + 0x50u, ecx); //4148C04C
    m.put(esi + 4, 0x6fca6fbfu); //4148C04F
    m.put(esi, 0x47682ea4u); //4148C056
    ecx=m.word(esi); //4148C05C
    edx=m.word(esi + 4); //4148C05E
    m.put(esi + 0x5cu, edx); //4148C061
    m.put(esi + 0x58u, ecx); //4148C064
    m.put(esi + 4, 0x23695a6eu); //4148C067
    m.put(esi, 0x64825b07u); //4148C06E
    ecx=m.word(esi); //4148C074
    edx=m.word(esi + 4); //4148C076
    m.put(esi + 4, edx); //4148C079
    m.put(esi, ecx); //4148C07C
    m.put(esi + 0x4cu, 0x6fca658fu); //4148C07E
    m.put(esi + 0x48u, 0x671b4784u); //4148C085
    ecx=m.word(esi + 0x48u); //4148C08C
    edx=m.word(esi + 0x4cu); //4148C08F
    m.put(esi + 0xcu, edx); //4148C092
    m.put(esi + 8, ecx); //4148C095
    m.put(esi + 0x48u, eax); //4148C098
    m.put(esi + 0x4cu, 0x0u); //4148C09B
    eax=m.word(esi + 0x48u); //4148C0A2
    ecx=m.word(esi + 0x4cu); //4148C0A5
    xmm0=m.vector(esi + 0x50u, true); //4148C0A8
    xmm0=_mm_xor_ps(xmm0,m.vector(eax)); //4148C0AC
    m.put_vector(esi + 0x50u, xmm0, true); //4148C0AF
    m.put(esi + 0xd8u, 0xffffffffu); //4148C0B3
}

struct Registers { U bp, bx, di, si; };
void normal_return(Memory& m, U token, U expected) {
    if (m.word(token) != expected)
        throw UnsupportedCandidatePreparationPath("preparation child return leaves its proved ordinary continuation");
}
U scale_with_stack(U actor, U physical_stack, U incoming_head,
    Registers& registers, Memory& m, PointScaleEffects& scale) {
    const U bp = physical_stack - 8u;
    m.put(physical_stack - 4u, 0x4148BD61u);
    m.put(bp, registers.bp);
    m.put(physical_stack - 0xCu, registers.bx);
    m.put(physical_stack - 0x10u, registers.di);
    m.put(physical_stack - 0x14u, registers.si);
    const U q = ((physical_stack - 0x14u) & 0xFFFFFFF0u) - 0xD0u;
    m.put(q + 0xB8u, bp);
    m.put(q + 0xBCu, q);
    m.put(q + 0xC8u, 0xFFFFFFFFu);
    m.put(q + 0xC4u, 0x41401180u);
    m.put(q + 0xC0u, incoming_head);
    const U raw = point_scale_load_bits_ordinary(actor, scale);
    (void)m.word(q + 0xC0u); // Actual saved FS head is read before the raw spill.
    m.put(q + 0x8Cu, raw);
    const U result = point_scale_fstp32_bits_ordinary(m.word(q + 0x8Cu));
    registers.si = m.word(physical_stack - 0x14u);
    registers.di = m.word(physical_stack - 0x10u);
    registers.bx = m.word(physical_stack - 0xCu);
    registers.bp = m.word(bp);
    normal_return(m, physical_stack - 4u, 0x4148BD61u);
    return result;
}
void prepare_history(U entry, U parent_stack, U call_stack, U site,
    U return_address, std::uint64_t arguments, Registers& registers, Memory& m,
    CandidateStorageEffects& storage, CandidateHistoryEffects& history,
    CandidateHistoryBaselineComponents& baseline) {
    m.put(call_stack - 4u, return_address);
    m.put(call_stack - 8u, registers.bp);
    m.put(call_stack - 0xCu, registers.bx);
    m.put(call_stack - 0x10u, registers.di);
    m.put(call_stack - 0x14u, registers.si);
    const auto child = history.frame_for_call(0x413F3AC0u, site, parent_stack);
    const auto child_stack = ((call_stack - 0x14u) & 0xFFFFFFF0u) - 0x110u;
    if (child.frame_pointer != call_stack - 8u || child.stack_base != child_stack)
        throw UnsupportedCandidatePreparationPath("preparation History frame does not share the actual argument cells");
    prepare_candidate_history_entry_baseline_ordinary(entry, static_cast<U>(arguments),
        static_cast<U>(arguments >> 32), child, storage, history, baseline);
    registers.si = m.word(call_stack - 0x14u);
    registers.di = m.word(call_stack - 0x10u);
    registers.bx = m.word(call_stack - 0xCu);
    registers.bp = m.word(call_stack - 8u);
    normal_return(m, call_stack - 4u, return_address);
}

struct SelectedBank { U matrix, bp; };
SelectedBank select_bank(U entry,
    U selector, U option, Frame frame, CandidateStorageEffects& storage,
    CandidateHistoryEffects& history, CandidateHistoryBaselineComponents& baseline,
    CandidatePreparationRuntimeEffects* current_abi = nullptr) {
    Memory m(storage);
    const auto s = frame.stack_base;
    m.put(s + 0x24u, selector); m.put(s + 0x28u, option);
    const auto captured_selector = m.word(s + 0x24u);
    const auto captured_option = m.word(s + 0x28u);
    m.put(s + 0x10u, m.word(0x42262700u) ^ s);
    m.put_byte(s + 0xCu, 0);
    if (current_abi) {
        const auto actual = current_abi->current_stack_bytes(0x413F89E0u, s + 8u, 8);
        if (actual.size() != 8)
            throw UnsupportedCandidatePreparationPath("preparation current stack binding has the wrong extent");
        std::uint64_t current_pair;
        std::memcpy(&current_pair, actual.data(), 8);
        // Only the seven unknown bytes come from the ABI input. The native
        // preceding byte store already owns the option's low byte.
        current_pair &= 0xFFFFFF00FFFFFFFFull;
        m.put_pair(s + 8u, current_pair);
    }
    const auto arguments = m.pair(s + 8u);
    m.put_pair(s, arguments);
    Registers registers{frame.frame_pointer, captured_option, captured_selector, entry};
    prepare_history(entry, s, s, 0x413F89EBu, 0x413F89F0u, arguments,
        registers, m, storage, history, baseline);

    m.put(s - 4u, 0x413F89F8u);
    const auto suppressed = candidate_history_suppressed_with_stack_ordinary(s - 4u, storage, history);
    normal_return(m, s - 4u, 0x413F89F8u);
    const auto flags = m.word(registers.si + 0xB0u);
    const bool selected_special = registers.bx == 1u && (flags & 0x40u) != 0;
    U offset;
    if (selected_special) offset = suppressed ? 0x60C0u : 0xD8C0u;
    else {
        offset = suppressed ? 0xC0u : 0x78C0u;
        if ((flags & 0x20u) != 0 && registers.di <= 3u) {
            if (registers.di == 1u) offset = suppressed ? 0x30C0u : 0xA8C0u;
            else if (registers.di == 2u || registers.di == 3u) {
                const bool negative_byte = registers.di == 3u && (flags & 0x80u) != 0;
                offset = suppressed ? (negative_byte ? 0x48C0u : 0x18C0u) :
                    (negative_byte ? 0xC0C0u : 0x90C0u);
            }
        }
    }
    const auto result = registers.si + offset;
    const auto checked_cookie = m.word(s + 0x10u) ^ s;
    m.put(s - 4u, 0x413F8A4Du);
    if (checked_cookie != m.word(0x42262700u))
        throw UnsupportedCandidatePreparationPath("preparation cookie enters native failure runtime41E025E4");
    normal_return(m, s - 4u, 0x413F8A4Du);
    return {result, registers.bp};
}
} // namespace

U select_candidate_preparation_matrix_bank_baseline_ordinary(U entry,
    U selector, U option, Frame frame, CandidateStorageEffects& storage,
    CandidateHistoryEffects& history, CandidateHistoryBaselineComponents& baseline) {
    return select_bank(entry, selector, option, frame, storage, history, baseline).matrix;
}

void prepare_candidate_primitive_banks_baseline_ordinary(U candidate,
    Frame frame, CandidatePrimitiveStorageEffects& storage,
    CandidateHistoryEffects& history, CandidateHistoryBaselineComponents& baseline,
    PointScaleEffects& scale, CandidatePreparationRuntimeEffects& runtime) {
    Memory m(storage);
    const auto s = frame.stack_base;
    m.put(s + 0xC8u, frame.frame_pointer);
    m.put(s + 0xCCu, s);
    m.put(s + 0xD8u, 0xFFFFFFFFu);
    m.put(s + 0xD4u, 0x414741D0u);
    m.put(s + 0xD0u, runtime.exception_chain_head());
    m.put(s + 0x28u, candidate);
    const auto index = m.word(candidate + 0x4Cu);
    if (index >= 65u)
        throw UnsupportedCandidatePreparationPath("preparation candidate index enters opaque successor");
    const auto held_candidate = m.word(s + 0x28u);
    const auto actor = m.word(held_candidate);
    Registers registers{frame.frame_pointer, index, held_candidate, s};
    const auto scale_bits = scale_with_stack(actor, s, s + 0xD0u, registers, m, scale);
    const auto after_scale_base = registers.si;
    m.put(after_scale_base + 0x8Cu, scale_bits);
    m.put(after_scale_base + 0x88u, m.word(after_scale_base + 0x8Cu));
    const auto entry = m.word(registers.di + 4u);
    m.put(after_scale_base + 0xB8u, m.word(entry + 8u));
    m.put_pair(after_scale_base + 0xB0u, m.pair(entry));
    require_epoch(m, history, 0x424B03A8u);
    if (m.word(0x424F4AE8u) == 0) {
        metadata_arguments(after_scale_base, m);
        m.put(s - 4u, after_scale_base + 0x90u);
        m.put(s - 8u, after_scale_base + 0x60u);
        m.put(s - 0xCu, after_scale_base + 0x30u);
        m.put(s - 0x10u, after_scale_base + 0x50u);
        m.put(s - 0x14u, 0x4148C0D5u);
        history.format_41bc0660(after_scale_base + 0x50u, after_scale_base + 0x30u,
            after_scale_base + 0x60u, after_scale_base + 0x90u);
        normal_return(m, s - 0x14u, 0x4148C0D5u);
    }
    require_epoch(m, history, 0x424F46DCu);
    m.put(after_scale_base + 0x84u, 0x424B34F0u + registers.bx * 72u);
    const auto preparation_candidate = m.word(after_scale_base + 0x28u);
    const auto preparation_entry = m.word(preparation_candidate + 4u);
    m.put_byte(after_scale_base + 0xC4u, 0);
    m.put(after_scale_base + 0xD8u, 0xFFFFFFFFu);
    const auto arguments = m.pair(after_scale_base + 0xC0u);
    m.put_pair(s - 8u, arguments);
    registers.di = preparation_candidate;
    prepare_history(preparation_entry, s, s - 8u, 0x4148C130u, 0x4148C135u,
        arguments, registers, m, storage, history, baseline);
    registers.bx = registers.di + 0xF8u;
    registers.di = 0;
    bool first_selector = true;
    for (;;) {
        const auto slot = registers.di;
        const auto base = registers.si;
        U selected_entry;
        if (slot == 1u || slot == 2u || slot == 3u || slot == 4u) {
            const auto current = m.word(base + 0x28u);
            selected_entry = m.word(current + 4u);
            const auto mask = slot == 4u ? 0x40u : (slot == 3u ? 0x80u : 0x20u);
            if ((m.byte(selected_entry + 0xB0u) & mask) == 0) {
                if (slot == 4u) break;
                ++registers.di; registers.bx += 12u;
                if (registers.di == 5u) break;
                continue;
            }
        } else {
            const auto current = m.word(base + 0x28u);
            selected_entry = m.word(current + 4u);
            m.put(base + 0xD8u, 0xFFFFFFFFu);
        }
        const auto raw_option = slot == 4u ? 1u : 0u;
        const auto raw_selector = slot >= 4u ? 0u : slot;
        m.put(base + 0x2Cu, registers.bx);
        registers.bx = m.word(base + 0x2Cu);
        m.put(base + 0xD8u, 0xFFFFFFFFu);
        m.put(s - 4u, raw_option); m.put(s - 8u, raw_selector);
        m.put(s - 0xCu, 0x4148C178u);
        m.put(s - 0x10u, registers.bx);
        m.put(s - 0x14u, registers.di);
        m.put(s - 0x18u, registers.si);
        const auto selector_frame = history.frame_for_call(0x413F89C0u, 0x4148C173u, s);
        if (selector_frame.stack_base + 0x24u != s - 8u)
            throw UnsupportedCandidatePreparationPath("preparation selector frame does not share the actual argument cells");
        auto* current_abi = first_selector ? &runtime : nullptr;
        first_selector = false;
        const auto selected = select_bank(selected_entry, raw_selector, raw_option,
            {selector_frame.stack_base, registers.bp}, storage, history, baseline, current_abi);
        registers.bp = selected.bp;
        registers.si = m.word(s - 0x18u);
        registers.di = m.word(s - 0x14u);
        registers.bx = m.word(s - 0x10u);
        normal_return(m, s - 0xCu, 0x4148C178u);
        const auto captured_scale = m.word(registers.si + 0x88u);
        m.put(s - 4u, captured_scale);
        m.put(s - 8u, registers.si + 0xB0u);
        m.put(s - 0xCu, selected.matrix);
        m.put(s - 0x10u, registers.bx);
        const auto source = m.word(registers.si + 0x84u);
        m.put(s - 0x14u, 0x4148C1A5u);
        m.put(s - 0x18u, registers.bp);
        m.put(s - 0x1Cu, registers.bx);
        m.put(s - 0x20u, registers.di);
        m.put(s - 0x24u, registers.si);
        const auto bank_frame = history.frame_for_call(0x41343D00u, 0x4148C1A0u, s);
        if (bank_frame.stack_base + 0xA8u != s - 0x10u)
            throw UnsupportedCandidatePreparationPath("preparation bank frame does not share the actual argument cells");
        build_candidate_primitive_bank_ordinary(source, {bank_frame.stack_base}, storage);
        registers.si = m.word(s - 0x24u);
        registers.di = m.word(s - 0x20u);
        registers.bx = m.word(s - 0x1Cu);
        registers.bp = m.word(s - 0x18u);
        normal_return(m, s - 0x14u, 0x4148C1A5u);
        ++registers.di; registers.bx += 12u;
        if (registers.di == 5u) break;
    }
    (void)m.word(registers.si + 0xD0u);
}
} // namespace fc
