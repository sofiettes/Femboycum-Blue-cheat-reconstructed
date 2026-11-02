#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_population.hpp"
#include "fc/candidate_history.hpp"
#include "fc/target_selection_helpers.hpp"
#include <array>
#include <bit>
#include <cstring>
#include <emmintrin.h>

namespace fc {
namespace {
using U = std::uint32_t;
using S = std::int32_t;
using F = __m128;
U read(CandidateStorageEffects& s, U p) {
    const auto b = s.bind_bytes(p, 4); if (b.size() != 4) throw UnsupportedCandidateEntryCollectionPath("short DWORD binding");
    U v; std::memcpy(&v, b.data(), 4); return v;
}
std::uint8_t byte(CandidateStorageEffects& s, U p) {
    const auto b = s.bind_bytes(p, 1); if (b.size() != 1) throw UnsupportedCandidateEntryCollectionPath("short byte binding");
    return b[0];
}
std::uint16_t word(CandidateStorageEffects& s, U p) {
    const auto b = s.bind_bytes(p, 2); if (b.size() != 2) throw UnsupportedCandidateEntryCollectionPath("short WORD binding");
    std::uint16_t v; std::memcpy(&v, b.data(), 2); return v;
}
void write(CandidateStorageEffects& s, U p, U v) {
    const auto b = s.bind_bytes(p, 4); if (b.size() != 4) throw UnsupportedCandidateEntryCollectionPath("short DWORD binding");
    std::memcpy(b.data(), &v, 4);
}
void put_byte(CandidateStorageEffects& s, U p, std::uint8_t v) {
    const auto b = s.bind_bytes(p, 1); if (b.size() != 1) throw UnsupportedCandidateEntryCollectionPath("short byte binding");
    b[0] = v;
}
std::array<U, 2> pair(CandidateStorageEffects& s, U p) {
    const auto b = s.bind_bytes(p, 8); if (b.size() != 8) throw UnsupportedCandidateEntryCollectionPath("short pair binding");
    std::array<U, 2> v; std::memcpy(v.data(), b.data(), 8); return v;
}
void put_pair(CandidateStorageEffects& s, U p, const std::array<U, 2>& v) {
    const auto b = s.bind_bytes(p, 8); if (b.size() != 8) throw UnsupportedCandidateEntryCollectionPath("short pair binding");
    std::memcpy(b.data(), v.data(), 8);
}
std::array<U, 4> quad(CandidateStorageEffects& s, U p) {
    const auto b = s.bind_bytes(p, 16); if (b.size() != 16) throw UnsupportedCandidateEntryCollectionPath("short vector binding");
    std::array<U, 4> v; std::memcpy(v.data(), b.data(), 16); return v;
}
void put_quad(CandidateStorageEffects& s, U p, const std::array<U, 4>& v) {
    const auto b = s.bind_bytes(p, 16); if (b.size() != 16) throw UnsupportedCandidateEntryCollectionPath("short vector binding");
    std::memcpy(b.data(), v.data(), 16);
}
S sign(U v) { return std::bit_cast<S>(v); }
U sar(U v, unsigned n) { return std::bit_cast<U>(sign(v) >> n); }
F scalar(U v) { return _mm_castsi128_ps(_mm_cvtsi32_si128(std::bit_cast<S>(v))); }
U bits(F v) { return std::bit_cast<U>(_mm_cvtsi128_si32(_mm_castps_si128(v))); }
bool below(F a, F b) { return (_mm_movemask_ps(_mm_or_ps(_mm_cmplt_ss(a, b), _mm_cmpunord_ss(a, b))) & 1) != 0; }
bool below_equal(F a, F b) { return (_mm_movemask_ps(_mm_or_ps(_mm_cmple_ss(a, b), _mm_cmpunord_ss(a, b))) & 1) != 0; }
bool above(F a, F b) { return (_mm_movemask_ps(_mm_cmpgt_ss(a, b)) & 1) != 0; }
bool above_equal(F a, F b) { return (_mm_movemask_ps(_mm_cmpge_ss(a, b)) & 1) != 0; }
F packed_pair(const std::array<U, 2>& v) {
    return _mm_castsi128_ps(_mm_setr_epi32(sign(v[0]), sign(v[1]), 0, 0));
}
void initialized(U epoch_address, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e) {
    const auto epoch = read(s, epoch_address); const auto tls = read(s, 0x42518540u);
    if (sign(epoch) > sign(e.thread_epoch(tls))) throw UnsupportedCandidateEntryCollectionPath("property TLS initialization successor");
}
void clear_vector(U p, CandidateStorageEffects& s) { write(s, p, 0); write(s, p + 4, 0); write(s, p + 8, 0); }
void dispose(U p, U bytes, CandidateStorageEffects& s) {
    if (bytes >= 0x1000u) {
        const auto allocation = read(s, p - 4);
        if ((p - 4u - allocation) >= 0x20u) throw UnsupportedCandidateEntryCollectionPath("allocator-header terminal successor");
        p = allocation; bytes += 0x23u;
    }
    s.dispose_41da7be5(p, bytes);
}
U allocate(U count, CandidateStorageEffects& s) {
    if (count >= 0x40000000u) throw UnsupportedCandidateEntryCollectionPath("pointer-vector length terminal successor");
    if (count >= 0x400u) {
        if (count >= 0x3FFFFFF8u) throw UnsupportedCandidateEntryCollectionPath("aligned pointer-vector length terminal successor");
        const auto allocation = s.allocate_41da7b7c(count * 4u + 0x23u);
        const auto aligned = (allocation + 0x23u) & 0xFFFFFFE0u;
        write(s, aligned - 4, allocation); return aligned;
    }
    return count != 0 ? s.allocate_41da7b7c(count * 4u) : 0;
}
U grown(U old_capacity, U desired) {
    const auto half = old_capacity >> 1;
    auto result = old_capacity + half;
    if (result <= desired) result = desired;
    if (old_capacity > 0x3FFFFFFFu - half) result = 0x3FFFFFFFu;
    return result;
}
U latest(U slot, CandidateStorageEffects& s) {
    const auto count = read(s, slot + 8) - 1u;
    const auto index = count & read(s, slot + 0xC);
    const auto data = read(s, slot + 4); return read(s, data + index * 4u);
}
U holder_entry(U holder, U cursor, CandidateStorageEffects& s) {
    const auto ring = read(s, holder); const auto data = read(s, ring + 4);
    const auto mask = read(s, ring + 8) - 1u; return read(s, data + (mask & cursor) * 4u);
}
U checked_actor_index(U receiver, CandidateEntryCollectionEffects& e) {
    const auto index = e.actor_index_virtual28(receiver);
    if (index >= 65u) throw UnsupportedCandidateEntryCollectionPath("actor index terminal/opaque successor");
    return index;
}
class Inputs final : public CandidatePopulationEffects, public TargetSelectionHelperInputs {
public:
    CandidateStorageEffects& s; CandidateEntryCollectionEffects& e;
    Inputs(CandidateStorageEffects& storage, CandidateEntryCollectionEffects& effects) : s(storage), e(effects) {}
    U global_word(U address) override { return read(s, address); }
    std::uint8_t global_byte(U address) override { return byte(s, address); }
    U read_word(U object, U offset) override { return read(s, object + offset); }
    std::array<U, 2> read_pair(U object, U offset) override { return pair(s, object + offset); }
    std::uint8_t read_byte(U object, U offset) override { return byte(s, object + offset); }
    std::array<U, 4> read_history_quad4(U index) override { return quad(s, 0x42504EDCu + index * 4u); }
    std::array<U, 2> view_angles_xy() override { return pair(s, 0x424AFD14u); }
    U peb_object() override { return e.peb_object(); }
    U integer_virtual34(U receiver) override { return e.integer_virtual34(receiver); }
    U float_virtual30_return_bits(U receiver) override { return e.float_virtual30_return_bits(receiver); }
    std::uint8_t condition_414f21d0_al() override { return static_cast<std::uint8_t>(candidate_interval_condition_return_bits_ordinary(s)); }
    U fallback_414f2d80_eax() override { return e.fallback_414f2d80_eax(); }
    U context_41343b20(U index) override { return e.context_41343b20(index); }
    void direction_angles_41575170(const PointScalarBits3&, PointScalarBits3&) override {
        throw UnsupportedCandidateEntryCollectionPath("unused geometry call outside window adapter");
    }
    U angle_metric_41573e80_return_bits(const std::array<U, 2>&, const PointScalarBits3&) override {
        throw UnsupportedCandidateEntryCollectionPath("unused geometry call outside window adapter");
    }
};
class WindowBindings final : public CandidatePopulationWindowBindings {
public:
    CandidateStorageEffects& s; U f; U output;
    WindowBindings(CandidateStorageEffects& storage, U stack) : s(storage), f(stack), output(read(s, f + 0x2C)) {}
    bool has_byte_output() override { return output != 0; }
    std::optional<U> read_local_a() override {
        const auto token = read(s, f + 0x34); return token != 0 ? std::optional<U>(read(s, token)) : std::nullopt;
    }
    std::optional<U> read_local_b() override {
        const auto token = read(s, f + 0x30); return token != 0 ? std::optional<U>(read(s, token)) : std::nullopt;
    }
    U input_time_bits() override { return read(s, f + 0x24); }
    U window_bits() override { return read(s, f + 0x28); }
    void write_byte_output(std::uint8_t value) override { put_byte(s, output, value); }
    void write_scratch(U offset, U value) override { write(s, f + offset, value); }
    U read_scratch(U offset) override { return read(s, f + offset); }
};
void decoded_metadata_format(U f, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e) {
    const auto step = [&](U scratch, U low, U high, U destination) {
        write(s, f + scratch + 4, high); write(s, f + scratch, low);
        const auto a = read(s, f + scratch); const auto b = read(s, f + scratch + 4);
        write(s, f + destination + 4, b); write(s, f + destination, a);
    };
    const auto xor_block = [&](U destination, U key_pointer) {
        auto values = quad(s, f + destination); const auto keys = quad(s, key_pointer);
        for (unsigned i = 0; i < 4; ++i) values[i] ^= keys[i];
        put_quad(s, f + destination, values);
    };
    step(0x10, 0x28EA046Au, 0x57013D07u, 0xB0); step(0x10, 0x287C29EDu, 0x06AD0CFDu, 0xB8);
    step(0x10, 0x710512E7u, 0x680FAB6Cu, 0xC0); step(0x10, 0x70D25146u, 0xDE62C9CDu, 0xC8);
    step(0x10, 0x64825B07u, 0x23695A6Eu, 0x10); step(0x80, 0x671B4784u, 0x6FCA658Fu, 0x18);
    step(0x80, 0x71051289u, 0x680FAB6Cu, 0x20); step(0x80, 0x70D25146u, 0xDE62C9CDu, 0x28);
    write(s, f + 0x80, f + 0x10); write(s, f + 0x84, 0);
    auto key = read(s, f + 0x80); (void)read(s, f + 0x84); xor_block(0xB0, key); xor_block(0xC0, key + 0x10);
    step(0x10, 0x26DD0F43u, 0x620C290Fu, 0x80); step(0x10, 0x06762EEAu, 0x08A40CFBu, 0x88);
    step(0x10, 0x71051289u, 0x680FAB6Cu, 0x90); step(0x10, 0x70D25146u, 0xDE62C9CDu, 0x98);
    step(0x10, 0x64825B07u, 0x23695A6Eu, 0x10); step(0x40, 0x671B4784u, 0x6FCA658Fu, 0x18);
    step(0x40, 0x71051289u, 0x680FAB6Cu, 0x20); step(0x40, 0x70D25146u, 0xDE62C9CDu, 0x28);
    write(s, f + 0x40, f + 0x10); write(s, f + 0x44, 0);
    key = read(s, f + 0x40); (void)read(s, f + 0x44); xor_block(0x80, key); xor_block(0x90, key + 0x10);
    step(0x10, 0x37F2046Au, 0x4A0D2F1Au, 0x40); step(0x10, 0x157F0FEBu, 0x6FCA658Fu, 0x48);
    step(0x10, 0x64825B07u, 0x23695A6Eu, 0x10); step(0x60, 0x671B4784u, 0x6FCA658Fu, 0x18);
    write(s, f + 0x60, f + 0x10); write(s, f + 0x64, 0);
    key = read(s, f + 0x60); (void)read(s, f + 0x64); xor_block(0x40, key);
    step(0x10, 0x41A22822u, 0x504C7A1Du, 0x60); step(0x10, 0x47682EA4u, 0x6FCA6FBFu, 0x68);
    step(0x10, 0x64825B07u, 0x23695A6Eu, 0x10); step(0x70, 0x671B4784u, 0x6FCA658Fu, 0x18);
    write(s, f + 0x70, f + 0x10); write(s, f + 0x74, 0);
    key = read(s, f + 0x70); (void)read(s, f + 0x74); xor_block(0x60, key);
    e.format_41bc0660(f + 0x60, f + 0x40, f + 0x80, f + 0xB0);
}
} // namespace

UnsupportedCandidateEntryCollectionPath::UnsupportedCandidateEntryCollectionPath(const char* reason)
    : std::runtime_error(reason) {}

bool candidate_collection_population_window_ordinary(U context, U time, U window, U output,
    U b, U a, CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e) {
    const auto f = frame.stack_base;
    write(s, f + 0x24, time); write(s, f + 0x28, window); write(s, f + 0x2C, output);
    write(s, f + 0x30, b); write(s, f + 0x34, a);
    WindowBindings bindings(s, f); Inputs inputs(s, e);
    return candidate_population_window_live_ordinary(context, bindings, inputs);
}

bool candidate_collection_population_window_baseline_ordinary(U context, U time, U window, U output,
    U b, U a, CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    WrapperInstructionOperands& operands) {
    const auto f = frame.stack_base;
    write(s, f + 0x24, time); write(s, f + 0x28, window); write(s, f + 0x2C, output);
    write(s, f + 0x30, b); write(s, f + 0x34, a);
    WindowBindings bindings(s, f); Inputs inputs(s, e);
    return candidate_population_window_live_baseline_ordinary(context, bindings, inputs, operands);
}

U candidate_entry_geometry_ordinary(U entry, U selector, U option, CandidateStorageEffects& s) {
    const auto flags = read(s, entry + 0xB0);
    if (option == 1u && (flags & 0x40u) != 0) return entry + 0x60C0u;
    if ((flags & 0x20u) == 0 || selector > 3u) return entry + 0xC0u;
    if (selector == 0) return entry + 0xC0u;
    if (selector == 1) return entry + 0x30C0u;
    if (selector == 2 || (flags & 0x80u) == 0) return entry + 0x18C0u;
    return entry + 0x48C0u;
}

U candidate_interval_condition_return_bits_ordinary(CandidateStorageEffects& s) {
    const auto override_byte = byte(s, 0x4223F42Cu);
    const auto profile = read(s, 0x424F639Cu);
    if (override_byte == 0) {
        const auto settings = read(s, profile + 0xB48);
        const auto selector = byte(s, settings + 0x18C);
        if (read(s, settings + 0x184u + U(selector) * 4u) != 2u) return 0;
    }
    const auto first_selector = byte(s, profile + 0xB8E);
    if (byte(s, profile + (first_selector == 0 ? 0xB8Cu : 0xB8Du)) == 0) return 0;
    const auto second_selector = byte(s, profile + 0xC7E);
    const auto result = byte(s, profile + (second_selector == 0 ? 0xC7Cu : 0xC7Du)) == 0;
    return (profile & 0xFFFFFF00u) | U(result);
}

U candidate_history_time_condition_return_bits_ordinary(CandidateStorageEffects& s, CandidateEntryCollectionEffects& e) {
    const auto cell = read(s, 0x4223FE60u); if (cell == 0) return 0;
    const auto object = read(s, cell); if (object == 0) return 0;
    initialized(0x42502B50u, s, e);
    const auto offset = read(s, 0x42502B6Cu);
    return (offset & 0xFFFFFF00u) | U(byte(s, offset + object) != 0);
}

U candidate_history_flag_gate_return_bits_ordinary(U slot, CandidateStorageEffects& s) {
    if (read(s, slot + 0x10) < 2u) return 0;
    auto eax = read(s, slot + 0xC);
    const auto data = read(s, slot + 4); const auto mask = read(s, slot + 8) - 1u;
    const auto entry = read(s, data + (mask & eax) * 4u);
    if ((byte(s, entry + 0xB1) & 8u) != 0) return 0;
    if ((byte(s, entry + 0x80) & 1u) == 0) return (eax & 0xFFFFFF00u) | 1u;
    auto ring = read(s, slot); ring = read(s, ring);
    const auto previous_data = read(s, ring + 4); const auto previous_mask = read(s, ring + 8) - 1u;
    eax = (eax + 1u) & previous_mask;
    const auto previous = read(s, previous_data + eax * 4u);
    if ((byte(s, previous + 0x80) & 1u) != 0) return 0;
    if (byte(s, entry + 0xA7) != 0) return 0;
    return 1;
}

U insert_candidate_entry_pointer_ordinary(U descriptor, U position, U source,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s) {
    const auto f = frame.stack_base;
    write(s, f + 0x20, position); write(s, f + 0x24, source);
    const auto initial_begin = read(s, descriptor);
    const auto desired = sar(read(s, descriptor + 4) - initial_begin, 2) + 1u;
    const auto old_capacity = sar(read(s, descriptor + 8) - initial_begin, 2);
    const auto capacity = grown(old_capacity, desired);
    if (capacity >= 0x40000000u) throw UnsupportedCandidateEntryCollectionPath("insert growth terminal successor");
    write(s, f + 8, desired); write(s, f, initial_begin);
    const auto buffer = allocate(capacity, s);
    const auto live_source = read(s, f + 0x24); const auto live_position = read(s, f + 0x20);
    const auto index = sar(live_position - read(s, f), 2);
    const auto inserted = buffer + index * 4u;
    write(s, inserted, read(s, live_source));
    const auto at_end = read(s, descriptor + 4) == live_position;
    write(s, f, inserted);
    if (!at_end) {
        write(s, f + 4, inserted + 4);
        const auto begin = read(s, descriptor);
        s.copy_4200c9a0(buffer, begin, live_position - begin);
        const auto bytes = read(s, descriptor + 4) - live_position;
        s.copy_4200c9a0(read(s, f + 4), live_position, bytes);
    } else {
        const auto begin = read(s, descriptor);
        s.copy_4200c9a0(buffer, begin, live_position - begin);
    }
    const auto old_begin = read(s, descriptor); const auto saved_desired = read(s, f + 8);
    if (old_begin != 0) dispose(old_begin, read(s, descriptor + 8) - old_begin, s);
    write(s, descriptor, buffer); write(s, descriptor + 4, buffer + saved_desired * 4u);
    write(s, descriptor + 8, buffer + capacity * 4u);
    return read(s, f);
}

U resize_candidate_entry_pointer_storage_ordinary(U descriptor, U desired, U unused,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e) {
    const auto f = frame.stack_base;
    write(s, f + 0x18, desired); write(s, f + 0x1C, unused);
    if (desired >= 0x40000000u) throw UnsupportedCandidateEntryCollectionPath("resize length terminal successor");
    const auto begin = read(s, descriptor); const auto old_capacity = sar(read(s, descriptor + 8) - begin, 2);
    write(s, f, begin); const auto capacity = grown(old_capacity, desired);
    if (capacity >= 0x40000000u) throw UnsupportedCandidateEntryCollectionPath("resize growth terminal successor");
    const auto end = read(s, descriptor + 4); const auto buffer = allocate(capacity, s);
    const auto old_size = sar(end - read(s, f), 2);
    const auto tail = buffer + old_size * 4u;
    e.fill_4200cf20(tail, 0, (read(s, f + 0x18) - old_size) * 4u);
    const auto fresh_begin = read(s, descriptor); const auto fresh_end = read(s, descriptor + 4);
    s.copy_4200c9a0(buffer, fresh_begin, fresh_end - fresh_begin);
    const auto disposal_begin = read(s, descriptor);
    if (disposal_begin != 0) dispose(disposal_begin, read(s, descriptor + 8) - disposal_begin, s);
    write(s, descriptor, buffer);
    write(s, descriptor + 4, buffer + read(s, f + 0x18) * 4u);
    const auto capacity_token = buffer + capacity * 4u; write(s, descriptor + 8, capacity_token);
    return capacity_token;
}

U append_candidate_entry_pointer_ordinary(U descriptor, U source, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& s, CandidateEntryCollectionEffects& e) {
    write(s, frame.stack_base + 4, source);
    const auto end = read(s, descriptor + 4);
    if (end != read(s, descriptor + 8)) {
        const auto value = read(s, source); write(s, end, value);
        write(s, descriptor + 4, read(s, descriptor + 4) + 4u); return end;
    }
    const auto child = e.frame_for_call(0x412F0F50u, 0x41335259u, frame.stack_base);
    return insert_candidate_entry_pointer_ordinary(descriptor, end, source, child, s);
}

U filter_candidate_entries_special_ordinary(U output, U input, CandidateCollectionCallFrame frame,
    CandidateStorageEffects& s, CandidateEntryCollectionEffects& e) {
    const auto p = frame.frame_pointer;
    write(s, p + 8, output); write(s, p + 0xC, input); clear_vector(output, s);
    const auto resize_frame = e.frame_for_call(0x414AE530u, 0x41494A91u, frame.stack_base);
    (void)resize_candidate_entry_pointer_storage_ordinary(output, 4, p - 0x1Du, resize_frame, s, e);
    auto descriptor = read(s, p + 0xC);
    auto cursor = read(s, descriptor); auto end = read(s, descriptor + 4);
    auto minimum = scalar(0x7F7FFFFFu);
    write(s, p - 0x30, 0); write(s, p - 0x24, 0);
    auto out = read(s, p + 8); write(s, p - 0x2C, end);
    while (cursor != end) {
        const auto entry = read(s, cursor);
        const auto actor_cell = read(s, 0x424AFD68u); const auto actor = read(s, actor_cell);
        write(s, p - 0x34, entry);
        if (actor != 0 && actor <= 0x3FFFFu) throw UnsupportedCandidateEntryCollectionPath("local actor opaque pointer successor");
        write(s, p - 0x3C, actor); initialized(0x424FD7ACu, s, e);
        const auto offset = read(s, 0x424F4B24u); const auto local_actor = read(s, p - 0x3C);
        auto dx = scalar(read(s, offset + local_actor)); const auto live_entry = read(s, p - 0x34);
        dx = _mm_sub_ss(dx, scalar(read(s, live_entry))); dx = _mm_mul_ss(dx, dx);
        auto yz = packed_pair(pair(s, offset + local_actor + 4));
        const auto entry_yz = packed_pair(pair(s, live_entry + 4));
        yz = _mm_sub_ps(yz, entry_yz); yz = _mm_mul_ps(yz, yz);
        dx = _mm_add_ss(dx, yz); yz = _mm_shuffle_ps(yz, yz, 0x55);
        const auto distance = _mm_add_ss(yz, dx);
        if (!below_equal(minimum, distance)) {
            const auto begin = read(s, out); const auto live_size = sar(read(s, out + 4) - begin, 2);
            const auto total = read(s, p - 0x30);
            if (live_size == 0) throw UnsupportedCandidateEntryCollectionPath("special-filter division fault domain");
            end = read(s, p - 0x2C);
            write(s, begin + (total % live_size) * 4u, read(s, p - 0x34));
            auto count = read(s, p - 0x24); count += U(sign(count) < 4); write(s, p - 0x24, count);
            out = read(s, p + 8); write(s, p - 0x30, total + 1u); minimum = distance;
        }
        cursor += 4u;
    }
    const auto begin = read(s, out); const auto old_end = read(s, out + 4);
    const auto size = sar(old_end - begin, 2); const auto count = read(s, p - 0x24);
    const auto addition = count - size;
    if (count < size) write(s, out + 4, begin + count * 4u);
    else if (addition != 0) {
        out = read(s, p + 8); const auto capacity = sar(read(s, out + 8) - begin, 2);
        const auto fresh_count = read(s, p - 0x24);
        if (capacity >= fresh_count) {
            const auto new_end = old_end + addition * 4u;
            e.fill_4200cf20(old_end, 0, addition * 4u); write(s, out + 4, new_end);
        } else {
            const auto child = e.frame_for_call(0x414AE530u, 0x41494D0Bu, frame.stack_base);
            (void)resize_candidate_entry_pointer_storage_ordinary(out, fresh_count, p - 0x1Du, child, s, e);
        }
    }
    return read(s, p + 8);
}

namespace {
bool routed_window(U context, U time, U window, U output, U b, U a,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    WrapperInstructionOperands* operands) {
    if (operands) return candidate_collection_population_window_baseline_ordinary(context, time, window,
        output, b, a, frame, s, e, *operands);
    return candidate_collection_population_window_ordinary(context, time, window, output, b, a, frame, s, e);
}
U routed_selection(U slot, U a, U actor, CandidateCollectionCallFrame frame, CandidateStorageEffects& s,
    CandidateHistoryEffects& history, CandidateHistoryBaselineComponents* components) {
    if (components) return select_candidate_history_baseline_ordinary(slot, a, actor, frame, s, history, *components);
    return select_candidate_history_ordinary(slot, a, actor, frame, s, history);
}
U collection_window(U output, U actor, U window, U local_b, U local_a,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    WrapperInstructionOperands* operands) {
    const auto p = frame.frame_pointer;
    write(s, p + 8, output); write(s, p + 0xC, actor); write(s, p + 0x10, window);
    write(s, p + 0x14, local_b); write(s, p + 0x18, local_a); clear_vector(output, s);
    const auto base = read(s, 0x424B004Cu); write(s, p - 0x20, base);
    const auto index = checked_actor_index(actor + 8u, e);
    auto slot = read(s, p - 0x20) + index * 0x10940u;
    auto count = read(s, slot + 0x10);
    if (count == 0) return read(s, p + 8);
    slot = read(s, p - 0x20) + index * 0x10940u;
    auto holder = read(s, slot); write(s, p - 0x20, slot);
    auto start = read(s, slot + 0xC); auto cursor = start; write(s, p - 0x24, holder);
    for (;;) {
        if (cursor == start + count) break;
        auto ring = read(s, holder); const auto data = read(s, ring + 4);
        const auto mask = read(s, ring + 8) - 1u;
        if (count != 0) {
            const auto entry = read(s, data + (mask & cursor) * 4u);
            if ((byte(s, entry + 0xB1) & 0x18u) != 0) {
                ++cursor; slot = read(s, p - 0x20); start = read(s, slot + 0xC); count = read(s, slot + 0x10); continue;
            }
        }
        const auto context = read(s, 0x424B004Cu);
        const auto entry = read(s, data + (mask & cursor) * 4u);
        const auto input_time = read(s, entry + 0x94); const auto byte_output = entry + 0xA4u;
        const auto window_bits = read(s, p + 0x10); write(s, p - 0x28, cursor);
        const auto window_frame = e.frame_for_call(0x41400BF0u, 0x414A5452u, frame.stack_base);
        const auto accepted = routed_window(context, input_time,
            window_bits, byte_output, p + 0x14, p + 0x18, window_frame, s, e, operands);
        cursor = read(s, p - 0x28); holder = read(s, p - 0x24); ring = read(s, holder);
        if (accepted) {
            const auto live_data = read(s, ring + 4); const auto live_mask = read(s, ring + 8) - 1u;
            const auto live_entry = read(s, live_data + (live_mask & cursor) * 4u);
            if (byte(s, live_entry + 0xA4) != 0) {
                write(s, p - 0x2C, live_entry); const auto out = read(s, p + 8);
                const auto end = read(s, out + 4);
                if (end != read(s, out + 8)) {
                    write(s, end, live_entry); write(s, out + 4, read(s, out + 4) + 4u);
                } else {
                    const auto child = e.frame_for_call(0x412F0F50u, 0x414A549Bu, frame.stack_base);
                    (void)insert_candidate_entry_pointer_ordinary(out, end, p - 0x2Cu, child, s);
                    cursor = read(s, p - 0x28); holder = read(s, p - 0x24);
                }
                ring = read(s, holder);
            }
        }
        const auto live_data = read(s, ring + 4); const auto live_mask = read(s, ring + 8) - 1u;
        const auto live_entry = read(s, live_data + (live_mask & cursor) * 4u);
        const auto flags = read(s, live_entry + 0xB0);
        if ((flags & 8u) != 0) break;
        if ((flags & 0x800u) != 0) {
            const auto now = read(s, 0x424F4B7Cu); const auto elapsed = now - read(s, live_entry + 0x84);
            const auto raw_half = read(s, 0x4223DC24u);
            const auto half = sar(raw_half + (raw_half >> 31), 1);
            if (sign(elapsed) > sign(half)) break;
        }
        ++cursor; slot = read(s, p - 0x20); start = read(s, slot + 0xC); count = read(s, slot + 0x10);
    }
    return read(s, p + 8);
}

U fallback_predicate(U slot, U local_a, U local_b, U incoming_eax,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    WrapperInstructionOperands* operands) {
    const auto p = frame.frame_pointer;
    write(s, p + 8, slot); write(s, p + 0xC, local_a); write(s, p + 0x10, local_b);
    const auto first = byte(s, 0x425009E9u); const auto second = byte(s, 0x425009BCu);
    if ((first | second) != 0) return (incoming_eax & 0xFFFFFF00u) | 1u;
    if (byte(s, 0x42505215u) != 0) return 0;
    const auto history_slot = read(s, p + 8); if (read(s, history_slot + 0x10) == 0) return 0;
    const auto actor = read(s, 0x425051E0u);
    if (actor != 0) {
        initialized(0x424B03B4u, s, e);
        const auto offset = read(s, 0x424B0028u); if (word(s, offset + actor) == 0x40u) return 0;
    }
    const auto b = read(s, p + 0x10); const auto a = read(s, p + 0xC);
    const auto holder = read(s, history_slot); const auto cursor = read(s, history_slot + 0xC);
    write(s, p - 0x28, a - 1u); write(s, p - 0x24, b + 1u);
    const auto context = read(s, 0x424B004Cu); const auto ring = read(s, holder);
    const auto data = read(s, ring + 4); const auto mask = read(s, ring + 8) - 1u;
    const auto entry = read(s, data + (mask & cursor) * 4u); const auto time = read(s, entry + 0x94);
    const auto window_frame = e.frame_for_call(0x41400BF0u, 0x414962D2u, frame.stack_base);
    if (!routed_window(context, time, 0x3E4CCCCDu,
        entry + 0xA4u, p - 0x24u, p - 0x28u, window_frame, s, e, operands)) return 0;
    const auto fresh_ring = read(s, holder); const auto fresh_data = read(s, fresh_ring + 4);
    const auto masked_index = (read(s, fresh_ring + 8) - 1u) & cursor;
    const auto fresh_entry = read(s, fresh_data + masked_index * 4u);
    return byte(s, fresh_entry + 0xA4) != 0 ? (masked_index & 0xFFFFFF00u) | 1u : 0;
}

U collection_fast(U output, U actor, U local_a, U local_b,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    CandidateHistoryEffects& history, CandidateHistoryBaselineComponents* components) {
    const auto f = frame.stack_base;
    write(s, f + 0x20, output); write(s, f + 0x24, actor);
    write(s, f + 0x28, local_a); write(s, f + 0x2C, local_b);
    const auto receiver = read(s, f + 0x24) + 8u;
    const auto first_base = read(s, 0x424B004Cu);
    const auto first_index = checked_actor_index(receiver, e); const auto offset = first_index * 0x10940u;
    if (read(s, first_base + offset + 0x10) == 0) return 0;
    const auto second_base = read(s, 0x424B004Cu); const auto second_index = checked_actor_index(receiver, e);
    const auto second_slot = second_base + second_index * 0x10940u;
    U time;
    bool simple_time = read(s, second_slot + 0x10) == 0;
    if (!simple_time) {
        const auto entry = latest(second_slot, s);
        if ((byte(s, entry + 0xB0) & 8u) != 0)
            simple_time = static_cast<std::uint8_t>(candidate_history_flag_gate_return_bits_ordinary(second_slot, s)) != 0;
    }
    if (simple_time) {
        time = read(s, 0x424B1C74u); time += read(s, 0x424F4B7Cu);
    } else {
        const auto first = byte(s, 0x425009E9u); const auto second = byte(s, 0x425009BCu);
        time = read(s, 0x424B1C74u);
        if ((first | second) == 0) {
            time += read(s, 0x424F4B7Cu);
            const auto condition = candidate_history_time_condition_return_bits_ordinary(s, e);
            const auto extra = byte(s, 0x42505804u);
            if (static_cast<std::uint8_t>(condition) == 0) time += extra;
        } else time += read(s, 0x4250097Cu);
    }
    const auto slot = first_base + offset; write(s, slot + 0x10930u, time);
    (void)read(s, 0x424B004Cu); Inputs inputs(s, e);
    if (candidate_population_fast_gate_ordinary(inputs)) {
        const auto passed_actor = read(s, f + 0x24); const auto passed_a = read(s, f + 0x28);
        const auto child = e.frame_for_call(0x413F9E00u, 0x4149F9E1u, f);
        const auto entry = routed_selection(slot, passed_a, passed_actor, child, s, history, components);
        write(s, f + 4, entry);
        if (entry != 0) {
            const auto out = read(s, f + 0x20); const auto end = read(s, out + 4);
            if (end != read(s, out + 8)) {
                write(s, end, entry); write(s, out + 4, read(s, out + 4) + 4u);
            } else {
                const auto grow_frame = e.frame_for_call(0x412F0F50u, 0x4149FAD4u, f);
                (void)insert_candidate_entry_pointer_ordinary(out, end, f + 4u, grow_frame, s);
            }
        }
        return (slot & 0xFFFFFF00u) | 1u;
    }
    const auto a = read(s, f + 0x28); const auto index = e.actor_index_virtual28(receiver);
    const auto context = e.context_41343b20(index); if (context == 0) return 0;
    if (read(s, context + 0xB0) == 0) return 0;
    const auto b = read(s, f + 0x2C); const auto delta = b - read(s, context + 0x4C);
    const auto word4 = read(s, context + 4); const auto history_index = e.history_index_413341e0(delta, word4);
    const auto history_record = e.history_4135f0e0(context, history_index); if (history_record == 0) return 0;
    const auto data = read(s, slot + 4); const auto mask = read(s, slot + 8) - 1u;
    const auto cursor = read(s, slot + 0xC); const auto entry = read(s, data + (mask & cursor) * 4u);
    write(s, f + 4, entry);
    auto dx = scalar(read(s, history_record + 4)); dx = _mm_sub_ss(dx, scalar(read(s, entry))); dx = _mm_mul_ss(dx, dx);
    auto yz = packed_pair(pair(s, history_record + 8)); const auto entry_yz = packed_pair(pair(s, entry + 4));
    yz = _mm_sub_ps(yz, entry_yz); yz = _mm_mul_ps(yz, yz); dx = _mm_add_ss(dx, yz);
    yz = _mm_shuffle_ps(yz, yz, 0x55); const auto distance = _mm_add_ss(yz, dx);
    const auto accepted = above_equal(distance, scalar(0x45800000u));
    const auto result = (slot & 0xFFFFFF00u) | U(accepted); if (!accepted) return result;
    const auto stamp = read(s, entry + 0x84); const auto shared = read(s, 0x4223F428u);
    U source;
    if (stamp == read(s, shared + 0x16C)) {
        const auto passed_actor = read(s, f + 0x24);
        const auto child = e.frame_for_call(0x413F9E00u, 0x4149FABAu, f);
        const auto selected = routed_selection(slot, a, passed_actor, child, s, history, components);
        write(s, f, selected); if (selected == 0) return result; source = f;
    } else {
        write(s, entry + 0xA8, read(s, 0x424F4B18u)); source = f + 4u;
    }
    const auto out = read(s, f + 0x20);
    const auto append_frame = e.frame_for_call(0x41335240u, 0x4149FB04u, f);
    (void)append_candidate_entry_pointer_ordinary(out, source, append_frame, s, e);
    return result;
}

void collection_fallback(U output, U actor, U unused, U local_b, U local_a,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    CandidateHistoryEffects& history, CandidateHistoryBaselineComponents* components) {
    const auto f = frame.stack_base;
    write(s, f + 0x20, output); write(s, f + 0x24, actor); write(s, f + 0x28, unused);
    write(s, f + 0x2C, local_b); write(s, f + 0x30, local_a);
    const auto actor_token = read(s, f + 0x24); const auto base = read(s, 0x424B004Cu);
    const auto index = checked_actor_index(actor_token + 8u, e); const auto slot = base + index * 0x10940u;
    if (read(s, slot + 0x10) == 0) return;
    const auto out = read(s, f + 0x20); const auto data = read(s, slot + 4);
    const auto mask = read(s, slot + 8) - 1u; const auto cursor = read(s, slot + 0xC);
    const auto entry = read(s, data + (mask & cursor) * 4u); write(s, f + 4, entry);
    bool append_latest = (byte(s, entry + 0xB1) & 8u) != 0;
    if (!append_latest) { Inputs inputs(s, e); append_latest = static_cast<std::uint8_t>(target_entry_gate_return_bits_ordinary(entry, inputs)) != 0; }
    if (!append_latest) {
        const auto a = read(s, f + 0x30);
        const auto first = byte(s, 0x425009E9u); const auto flags = U(first | byte(s, 0x425009BCu));
        if (flags == 0) {
            const auto stamp = read(s, entry + 0x84); const auto shared = read(s, 0x4223F428u);
            if (stamp == read(s, shared + 0x16C)) {
                const auto child = e.frame_for_call(0x413F9E00u, 0x414964F9u, f);
                const auto selected = routed_selection(slot, a, actor_token, child, s, history, components);
                write(s, f, selected); if (selected == 0) return;
                const auto end = read(s, out + 4);
                if (end != read(s, out + 8)) { write(s, end, selected); write(s, out + 4, read(s, out + 4) + 4u); }
                else {
                    const auto grow_frame = e.frame_for_call(0x412F0F50u, 0x4149657Fu, f);
                    (void)insert_candidate_entry_pointer_ordinary(out, end, f, grow_frame, s);
                }
                return;
            }
        } else {
            const auto b = read(s, f + 0x2C);
            const auto predicate_frame = e.frame_for_call(0x414961E0u, 0x4149651Fu, f);
            const auto predicate = fallback_predicate(slot, a, b, flags, predicate_frame, s, e,
                components ? &components->operands : nullptr);
            if (static_cast<std::uint8_t>(predicate) != 0) append_latest = true;
            else {
                const auto stamp = read(s, entry + 0x84); const auto shared = read(s, 0x4223F428u);
                if (stamp == read(s, shared + 0x16C)) {
                    const auto fresh_a = read(s, f + 0x30);
                    const auto child = e.frame_for_call(0x413F9E00u, 0x41496546u, f);
                    const auto selected = routed_selection(slot, fresh_a, actor_token, child, s, history, components);
                    write(s, f, selected);
                    if (selected != 0) {
                        const auto append_frame = e.frame_for_call(0x41335240u, 0x41496557u, f);
                        (void)append_candidate_entry_pointer_ordinary(out, f, append_frame, s, e);
                    }
                }
            }
        }
        if (!append_latest) write(s, entry + 0xA8, read(s, 0x424F4B18u));
    }
    const auto end = read(s, out + 4);
    if (end != read(s, out + 8)) { write(s, end, entry); write(s, out + 4, read(s, out + 4) + 4u); }
    else {
        const auto child = e.frame_for_call(0x412F0F50u, 0x4149657Fu, f);
        (void)insert_candidate_entry_pointer_ordinary(out, end, f + 4u, child, s);
    }
}

U collection_filter(U output, U input, U actor, U window, U local_a, U local_b,
    std::uint8_t mode, CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    WrapperInstructionOperands* operands) {
    const auto p = frame.frame_pointer; const auto f = frame.stack_base;
    write(s, p + 8, output); write(s, p + 0xC, input); write(s, p + 0x10, actor);
    write(s, p + 0x14, window); write(s, p + 0x18, local_a); write(s, p + 0x1C, local_b); write(s, p + 0x20, mode);
    auto in = read(s, p + 0xC); const auto initial_begin = read(s, in); const auto initial_end = read(s, in + 4);
    const auto initial_bytes = initial_end - initial_begin; const auto count = sar(initial_bytes, 2);
    write(s, f + 0xC, count); auto out = read(s, p + 8);
    const auto clone = [&](bool large) -> U {
        clear_vector(out, s); if (initial_end == initial_begin) return out;
        U buffer;
        if (large) {
            if (sign(initial_bytes) < 0) throw UnsupportedCandidateEntryCollectionPath("filter clone negative length terminal successor");
            if (initial_bytes >= 0xFFDu) {
                const auto allocation = s.allocate_41da7b7c(initial_bytes + 0x23u);
                buffer = (allocation + 0x23u) & 0xFFFFFFE0u; write(s, buffer - 4, allocation);
            } else buffer = s.allocate_41da7b7c(initial_bytes);
        } else buffer = s.allocate_41da7b7c(initial_bytes);
        write(s, out, buffer); write(s, out + 4, buffer);
        write(s, out + 8, buffer + read(s, f + 0xC) * 4u);
        const auto source_descriptor = large ? read(s, p + 0xC) : in;
        const auto begin = read(s, source_descriptor); const auto bytes_to_copy = read(s, source_descriptor + 4) - begin;
        s.copy_4200c9a0(buffer, begin, bytes_to_copy);
        const auto fresh_output = read(s, p + 8); write(s, fresh_output + 4, bytes_to_copy + buffer);
        return read(s, p + 8);
    };
    if (initial_bytes <= 0xBu) return clone(false);
    const auto profile = read(s, 0x424F639Cu); const auto selector = byte(s, profile + 0x9AE);
    bool select = byte(s, profile + (selector == 0 ? 0x9ACu : 0x9ADu)) == 0;
    if (!select) {
        const auto state = read(s, 0x424F4B74u);
        if (state != 0 && sign(read(s, state)) > 1) select = true;
        else {
            const auto timing_state = read(s, 0x424B040Cu);
            const auto time = _mm_add_ss(scalar(read(s, timing_state + 8)), scalar(0x3A83126Fu));
            const auto timing = read(s, 0x4223CA04u); const auto interval = scalar(read(s, timing + 0x20));
            if (above(time, interval)) select = true;
            else {
                const auto half = _mm_mul_ss(interval, scalar(0x3F000000u));
                if (below_equal(half, scalar(read(s, timing + 0xC)))) select = true;
                else { out = read(s, p + 8); return clone(true); }
            }
        }
    }
    out = read(s, p + 8); clear_vector(out, s); initialized(0x424B03A8u, s, e);
    auto offset = read(s, 0x424F4AE8u); if (offset == 0) { decoded_metadata_format(f, s, e); offset = read(s, 0x424F4AE8u); }
    const auto actor_token = read(s, p + 0x10); const auto outer = read(s, offset + actor_token);
    write(s, f + 0xAC, 0); U metadata = 0;
    if (outer != 0) {
        auto model = read(s, outer);
        if (model != 0) {
            initialized(0x424F46DCu, s, e);
            const auto selector_offset = read(s, 0x424F4ABCu); const auto raw_selector = read(s, selector_offset + actor_token);
            if (sign(read(s, model + 0xAC)) >= sign(raw_selector)) {
                model += read(s, model + 0xB0); const auto row = model + raw_selector * 12u;
                const auto proposed = row + read(s, row + 8);
                if (sign(read(s, row + 4)) >= 0) metadata = proposed;
            }
        }
    }
    const auto b = read(s, p + 0x1C); const auto a = read(s, p + 0x18);
    write(s, f + 0x10, 0); write(s, f + 0xB0, 0); write(s, f + 0x80, 0);
    write(s, f + 0x40, 0); write(s, f + 0x60, 0);
    in = read(s, p + 0xC); auto cursor = read(s, in); auto end = read(s, in + 4);
    write(s, f + 0xDC, b + 1u); out = read(s, p + 8); write(s, f + 0xD8, a + 1u);
    write(s, f + 0xA0, 0xFF7FFFFFu); auto raw_mode = byte(s, p + 0x20);
    write(s, f + 0x5C, 0); write(s, f + 0xC, 0); write(s, f + 0xA4, metadata); write(s, f + 0xA8, end);
    while (cursor != end) {
        auto entry = read(s, cursor);
        if (read(s, f + 0xC) == 0) { write(s, f + 0x10, entry); write(s, f + 0xC, entry); cursor += 4u; continue; }
        write(s, f + 0x3C, entry);
        if (raw_mode != 0) { write(s, f + 0x60, entry); cursor += 4u; continue; }
        bool check_window = byte(s, 0x42505215u) == 0;
        if (check_window) check_window = sign(read(s, 0x4250527Cu)) > 1;
        if (check_window) {
            write(s, f + 0x7C, cursor); write(s, f + 0x70, read(s, f + 0xDC));
            write(s, f + 0xE4, read(s, f + 0xD8)); const auto context = read(s, 0x424B004Cu);
            const auto selected_entry = read(s, f + 0x3C); const auto byte_output = selected_entry + 0xA4u;
            const auto time = read(s, selected_entry + 0x94); write(s, f + 0xE0, byte_output);
            const auto passed_window = read(s, p + 0x14);
            const auto child = e.frame_for_call(0x41400BF0u, 0x414ABDF1u, f);
            const auto accepted = routed_window(context, time, passed_window,
                byte_output, f + 0x70, f + 0xE4, child, s, e, operands);
            entry = read(s, f + 0x3C);
            if (accepted && byte(s, read(s, f + 0xE0)) != 0) write(s, f + 0x60, entry);
            out = read(s, p + 8); cursor = read(s, f + 0x7C); end = read(s, f + 0xA8);
        } else { entry = read(s, f + 0x3C); write(s, f + 0x60, entry); }
        const auto flags = read(s, entry + 0xB0); bool next = false;
        if ((flags & 1u) != 0 && byte(s, 0x4223F42Cu) != 0 && read(s, f + 0x5C) == 0) {
            const auto live_entry = read(s, f + 0x3C); write(s, f + 0xB0, live_entry); write(s, f + 0x5C, live_entry); next = true;
        }
        if (!next && (flags & 4u) != 0 && read(s, f + 0xAC) == 0) {
            const auto live_entry = read(s, f + 0x3C); write(s, f + 0x80, live_entry); write(s, f + 0xAC, live_entry); next = true;
        }
        if (!next) {
            const auto meta = read(s, f + 0xA4); const auto live_entry = read(s, f + 0x3C);
            if (meta != 0) {
                write(s, f + 0x7C, cursor);
                const auto geometry = candidate_entry_geometry_ordinary(live_entry, 0, 0, s);
                const auto selected_meta = read(s, f + 0xA4); const auto matrix_index = read(s, selected_meta);
                auto height = scalar(read(s, geometry + matrix_index * 48u + 0x2C));
                const auto fresh_entry = read(s, f + 0x3C); height = _mm_sub_ss(height, scalar(read(s, fresh_entry + 8)));
                const auto prior = scalar(read(s, f + 0xA0)); end = read(s, f + 0xA8);
                if (!above_equal(prior, height)) { write(s, f + 0x40, fresh_entry); write(s, f + 0xA0, bits(height)); }
                out = read(s, p + 8); cursor = read(s, f + 0x7C);
            }
        }
        raw_mode = byte(s, p + 0x20); cursor += 4u;
    }
    if (read(s, f + 0xC) != 0) {
        const auto end_token = read(s, out + 4);
        if (end_token != read(s, out + 8)) {
            write(s, end_token, read(s, f + 0xC)); write(s, out + 4, read(s, out + 4) + 4u);
            write(s, f + 0x5C, read(s, f + 0xB0));
        } else {
            const auto child = e.frame_for_call(0x412F0F50u, 0x414ABF18u, f);
            (void)insert_candidate_entry_pointer_ordinary(out, end_token, f + 0x10, child, s);
        }
    }
    if (read(s, f + 0x5C) != 0) {
        out = read(s, p + 8); const auto end_token = read(s, out + 4);
        if (end_token != read(s, out + 8)) { write(s, end_token, read(s, f + 0x5C)); write(s, out + 4, read(s, out + 4) + 4u); }
        else { const auto child = e.frame_for_call(0x412F0F50u, 0x414ABF4Bu, f); (void)insert_candidate_entry_pointer_ordinary(out, end_token, f + 0xB0, child, s); }
    }
    auto value = read(s, f + 0x80);
    if (value != 0) {
        out = read(s, p + 8); const auto end_token = read(s, out + 4);
        if (end_token != read(s, out + 8)) { write(s, end_token, value); write(s, out + 4, read(s, out + 4) + 4u); }
        else { const auto child = e.frame_for_call(0x412F0F50u, 0x414ABF7Fu, f); (void)insert_candidate_entry_pointer_ordinary(out, end_token, f + 0x80, child, s); }
    }
    value = read(s, f + 0x40);
    if (value != 0) {
        out = read(s, p + 8); const auto end_token = read(s, out + 4);
        if (end_token != read(s, out + 8)) { write(s, end_token, value); write(s, out + 4, read(s, out + 4) + 4u); }
        else { const auto child = e.frame_for_call(0x412F0F50u, 0x414ABFADu, f); (void)insert_candidate_entry_pointer_ordinary(out, end_token, f + 0x40, child, s); }
    }
    value = read(s, f + 0x60);
    if (value != 0 && value != read(s, f + 0x10) && value != read(s, f + 0x40) &&
        value != read(s, f + 0x80) && value != read(s, f + 0xB0)) {
        out = read(s, p + 8); const auto end_token = read(s, out + 4);
        if (end_token != read(s, out + 8)) { write(s, end_token, value); write(s, out + 4, read(s, out + 4) + 4u); }
        else { const auto child = e.frame_for_call(0x412F0F50u, 0x414ABFF5u, f); (void)insert_candidate_entry_pointer_ordinary(out, end_token, f + 0x60, child, s); }
    }
    return read(s, p + 8);
}

U collection(U output, U actor, std::uint8_t mode, U local_b, U local_a,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    CandidateHistoryEffects& history, CandidateHistoryBaselineComponents* components) {
    const auto p = frame.frame_pointer;
    write(s, p + 8, output); write(s, p + 0xC, actor); write(s, p + 0x10, mode);
    write(s, p + 0x14, local_b); write(s, p + 0x18, local_a); clear_vector(output, s);
    const auto fast_b = read(s, p + 0x14); const auto fast_a = read(s, p + 0x18);
    const auto fast_actor = read(s, p + 0xC); const auto fast_frame = e.frame_for_call(0x4149F8D0u, 0x414B4274u, frame.stack_base);
    const auto fast = collection_fast(output, fast_actor, fast_a, fast_b, fast_frame, s, e, history, components);
    auto out = read(s, p + 8); if (static_cast<std::uint8_t>(fast) != 0) return out;
    F selected, interval; U count = 0; bool inspect = false;
    if (byte(s, 0x425009DCu) != 0) {
        const auto timing = read(s, 0x4223CA04u); selected = scalar(read(s, timing + 0x20)); interval = selected;
        const auto first = read(s, 0x4223E328u); const auto delta = first - read(s, 0x42241A3Cu);
        if (sign(delta) >= 3) { count = read(s, 0x42504F3Cu); inspect = sign(count) >= 2; }
    } else {
        const auto condition = candidate_interval_condition_return_bits_ordinary(s);
        const auto timing = read(s, 0x4223CA04u); interval = scalar(read(s, timing + 0x20));
        if (static_cast<std::uint8_t>(condition) != 0) {
            selected = _mm_add_ss(interval, interval); count = read(s, 0x42504F3Cu); inspect = sign(count) >= 2;
        } else {
            selected = interval; const auto first = read(s, 0x4223E328u); const auto delta = first - read(s, 0x42241A3Cu);
            if (sign(delta) >= 3) { count = read(s, 0x42504F3Cu); inspect = sign(count) >= 2; }
        }
    }
    if (inspect) {
        const auto threshold = _mm_add_ss(_mm_div_ss(scalar(0x3DA00000u), interval), scalar(0x3F000000u));
        const auto converted = _mm_cvttss_si32(threshold);
        if (sign(read(s, 0x42504F1Cu)) <= converted) {
            const auto shared = read(s, 0x4223F428u); const auto shared_count = sign(read(s, shared + 0x4D3C));
            if (sign(read(s, 0x425007F8u)) <= shared_count && sign(read(s, 0x4223FE28u)) <= shared_count) {
                U index = 0; auto minimum = S(0x7FFFFFFF); auto maximum = std::bit_cast<S>(0x80000000u);
                if (count >= 8u) {
                    write(s, p - 0x30, bits(interval)); write(s, p - 0x20, bits(selected));
                    const auto full = count & 0xFFFFFFF8u;
                    do {
                        const auto first = quad(s, 0x42504EDCu + index * 4u);
                        const auto second = quad(s, 0x42504EECu + index * 4u);
                        for (const auto value : first) { if (sign(value) < minimum) minimum = sign(value); if (sign(value) > maximum) maximum = sign(value); }
                        for (const auto value : second) { if (sign(value) < minimum) minimum = sign(value); if (sign(value) > maximum) maximum = sign(value); }
                        index += 8u;
                    } while (index != full);
                    selected = scalar(read(s, p - 0x20)); interval = scalar(read(s, p - 0x30));
                }
                while (index != count) {
                    const auto value = sign(read(s, 0x42504EDCu + index * 4u));
                    if (value < minimum) minimum = value; if (maximum <= value) maximum = value; ++index;
                }
                if (minimum == maximum) selected = interval;
            }
        }
    }
    const auto window = _mm_sub_ss(scalar(0x3E4CCCCDu), selected);
    const auto passed_a = read(s, p + 0x18); const auto passed_b = read(s, p + 0x14);
    write(s, p - 0x20, bits(window)); const auto passed_actor = read(s, p + 0xC);
    const auto first_window_frame = e.frame_for_call(0x414A5310u, 0x414B4343u, frame.stack_base);
    (void)collection_window(p - 0x2Cu, passed_actor, bits(window), passed_b,
        passed_a, first_window_frame, s, e, components ? &components->operands : nullptr);
    auto begin = read(s, p - 0x2C); auto end = read(s, p - 0x28);
    bool have_entries = begin != end;
    if (!have_entries) {
        const auto timing = read(s, 0x4223CA04u);
        const auto larger = _mm_sub_ss(scalar(0x3E4CCCCDu), scalar(read(s, timing + 0x20)));
        const auto prior = scalar(read(s, p - 0x20));
        if (!above_equal(prior, larger)) {
            const auto a = read(s, p + 0x18); const auto b = read(s, p + 0x14); const auto object = read(s, p + 0xC);
            const auto second_window_frame = e.frame_for_call(0x414A5310u, 0x414B43F1u, frame.stack_base);
            (void)collection_window(p - 0x3Cu, object, bits(larger), b, a, second_window_frame, s, e,
                components ? &components->operands : nullptr);
            const auto old_begin = read(s, p - 0x2C);
            if (old_begin != 0) dispose(old_begin, read(s, p - 0x24) - old_begin, s);
            begin = read(s, p - 0x3C); end = read(s, p - 0x38);
            write(s, p - 0x2C, begin); write(s, p - 0x28, end);
            write(s, p - 0x24, read(s, p - 0x34)); have_entries = begin != end;
        }
    }
    if (have_entries) {
        const auto current_actor = read(s, 0x425051E0u); initialized(0x424B03B4u, s, e);
        const auto property_offset = read(s, 0x424B0028u);
        if (word(s, property_offset + current_actor) == 0x1Fu) {
            const auto filter_frame = e.frame_for_call(0x41494A40u, 0x414B4399u, frame.stack_base);
            (void)filter_candidate_entries_special_ordinary(p - 0x3Cu, p - 0x2Cu, filter_frame, s, e);
        } else {
            const auto raw_mode = byte(s, p + 0x10); const auto b = read(s, p + 0x14); const auto a = read(s, p + 0x18);
            const auto retained_window = read(s, p - 0x20); const auto object = read(s, p + 0xC);
            const auto filter_frame = e.frame_for_call(0x414AB700u, 0x414B44A3u, frame.stack_base);
            (void)collection_filter(p - 0x3Cu, p - 0x2Cu, object, retained_window, a, b,
                raw_mode, filter_frame, s, e, components ? &components->operands : nullptr);
        }
        out = read(s, p + 8); const auto old_begin = read(s, out);
        if (out != p - 0x3Cu) {
            if (old_begin != 0) { dispose(old_begin, read(s, out + 8) - old_begin, s); clear_vector(out, s); }
            const auto pair_value = pair(s, p - 0x3C); put_pair(s, out, pair_value);
            write(s, out + 8, read(s, p - 0x34));
        } else if (old_begin != 0) {
            dispose(old_begin, read(s, out + 8) - old_begin, s); clear_vector(out, s);
        }
    } else {
        const auto a = read(s, p + 0x18); const auto b = read(s, p + 0x14);
        const auto object = read(s, p + 0xC); const auto destination = read(s, p + 8);
        const auto fallback_frame = e.frame_for_call(0x41496430u, 0x414B445Eu, frame.stack_base);
        collection_fallback(destination, object, 0, b, a, fallback_frame, s, e, history, components);
    }
    const auto temp_begin = read(s, p - 0x2C); out = read(s, p + 8);
    if (temp_begin != 0) dispose(temp_begin, read(s, p - 0x24) - temp_begin, s);
    return out;
}
} // namespace

U collect_candidate_entries_window_ordinary(U output, U actor, U window, U b, U a,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e) {
    return collection_window(output, actor, window, b, a, frame, s, e, nullptr);
}
U collect_candidate_entries_window_baseline_ordinary(U output, U actor, U window, U b, U a,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    WrapperInstructionOperands& operands) {
    return collection_window(output, actor, window, b, a, frame, s, e, &operands);
}
U candidate_fallback_predicate_return_bits_ordinary(U slot, U a, U b, U incoming,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e) {
    return fallback_predicate(slot, a, b, incoming, frame, s, e, nullptr);
}
U candidate_fallback_predicate_return_bits_baseline_ordinary(U slot, U a, U b, U incoming,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    WrapperInstructionOperands& operands) {
    return fallback_predicate(slot, a, b, incoming, frame, s, e, &operands);
}
U collect_candidate_entries_fast_return_bits_ordinary(U output, U actor, U a, U b,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    CandidateHistoryEffects& history) {
    return collection_fast(output, actor, a, b, frame, s, e, history, nullptr);
}
U collect_candidate_entries_fast_return_bits_baseline_ordinary(U output, U actor, U a, U b,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    CandidateHistoryEffects& history, CandidateHistoryBaselineComponents& components) {
    return collection_fast(output, actor, a, b, frame, s, e, history, &components);
}
void collect_candidate_entries_fallback_ordinary(U output, U actor, U unused, U b, U a,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    CandidateHistoryEffects& history) {
    collection_fallback(output, actor, unused, b, a, frame, s, e, history, nullptr);
}
void collect_candidate_entries_fallback_baseline_ordinary(U output, U actor, U unused, U b, U a,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    CandidateHistoryEffects& history, CandidateHistoryBaselineComponents& components) {
    collection_fallback(output, actor, unused, b, a, frame, s, e, history, &components);
}
U filter_candidate_entries_ordinary(U output, U input, U actor, U window, U a, U b, std::uint8_t mode,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e) {
    return collection_filter(output, input, actor, window, a, b, mode, frame, s, e, nullptr);
}
U filter_candidate_entries_baseline_ordinary(U output, U input, U actor, U window, U a, U b, std::uint8_t mode,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    WrapperInstructionOperands& operands) {
    return collection_filter(output, input, actor, window, a, b, mode, frame, s, e, &operands);
}
U collect_candidate_entries_ordinary(U output, U actor, std::uint8_t mode, U b, U a,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    CandidateHistoryEffects& history) {
    return collection(output, actor, mode, b, a, frame, s, e, history, nullptr);
}
U collect_candidate_entries_baseline_ordinary(U output, U actor, std::uint8_t mode, U b, U a,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& s, CandidateEntryCollectionEffects& e,
    CandidateHistoryEffects& history, CandidateHistoryBaselineComponents& components) {
    return collection(output, actor, mode, b, a, frame, s, e, history, &components);
}

} // namespace fc
