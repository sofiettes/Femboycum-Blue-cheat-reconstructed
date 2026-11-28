#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_history.hpp"
#include "fc/candidate_entry_state.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <deque>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
using U = std::uint32_t;
using Frame = fc::CandidateCollectionCallFrame;
unsigned checks = 0;
void check(bool value, const char* label) { ++checks; if (!value) throw std::runtime_error(label); }
U fb(float value) { return std::bit_cast<U>(value); }
template<class Fn> void throws(Fn fn, const char* label) {
    bool failed = false; try { fn(); } catch (const std::runtime_error&) { failed = true; } check(failed, label);
}
struct Fixture final : fc::CandidateStorageEffects, fc::CandidateHistoryEffects {
    std::map<U, std::vector<std::uint8_t>> blocks;
    std::vector<std::string> events;
    std::vector<std::array<U, 3>> copies;
    std::vector<std::array<U, 2>> frees;
    std::vector<U> allocations;
    std::vector<std::array<U, 3>> fills;
    std::map<std::array<U, 3>, Frame> frames;
    std::deque<U> indices;
    U next_allocation = 0x800003u, next_frame = 0xA00000u;
    U context = 0, history_record = 0, epoch = 0, float_result = 0, fallback = 0;
    U expected_float_receiver = 0x2E18D9F8u;
    unsigned virtual_calls = 0, float_calls = 0;
    std::function<void()> on_allocate, on_copy, on_dispose, on_fill, on_index, on_float, on_format;
    Fixture() {
        map(0x42230000u, 0x300000u); map(0x200000u, 0x20000u);
        put(0x42518540u, 3); put(0x424F639Cu, 0x200000u); put(0x4223CA04u, 0x210000u);
        put(0x210020u, fb(0.015625f)); put(0x4223F428u, 0x211000u);
        put(0x425009DCu, 1); put(0x42504F3Cu, 0); put(0x4223E328u, 0); put(0x42241A3Cu, 0);
        map(0x220000u, 0x100); put(0x2200A8u, 0x20u);
    }
    void map(U address, U size, std::uint8_t seed = 0) { blocks.emplace(address, std::vector<std::uint8_t>(size, seed)); }
    std::span<std::uint8_t> bind_bytes(U address, U size) override {
        auto it = blocks.upper_bound(address);
        if (it == blocks.begin()) throw std::runtime_error("missing storage"); --it;
        const auto offset = address - it->first;
        if (offset > it->second.size() || size > it->second.size() - offset) throw std::runtime_error("missing storage");
        return {it->second.data() + offset, size};
    }
    U get(U address) { U v; const auto b = bind_bytes(address, 4); std::memcpy(&v, b.data(), 4); return v; }
    std::uint8_t getb(U address) { return bind_bytes(address, 1)[0]; }
    void put(U address, U v) { const auto b = bind_bytes(address, 4); std::memcpy(b.data(), &v, 4); }
    void putb(U address, std::uint8_t v) { bind_bytes(address, 1)[0] = v; }
    Frame frame(U address = 0x900000u, U size = 0x400u) { map(address, size, 0xCD); return {address, address + 0x120u}; }
    void descriptor(U address, U begin, U end, U capacity) { put(address, begin); put(address + 4, end); put(address + 8, capacity); }
    U allocate_41da7b7c(U bytes) override {
        events.emplace_back("allocate"); allocations.push_back(bytes); const auto result = next_allocation;
        next_allocation += (bytes + 0xFFFu) & ~0xFFFu; map(result, bytes, 0xA7);
        if (on_allocate) on_allocate(); return result;
    }
    void copy_4200c9a0(U destination, U source, U bytes) override {
        events.emplace_back("copy"); copies.push_back({destination, source, bytes});
        if (bytes != 0) {
            const auto src = bind_bytes(source, bytes); std::vector<std::uint8_t> snapshot(src.begin(), src.end());
            const auto dst = bind_bytes(destination, bytes); std::memcpy(dst.data(), snapshot.data(), bytes);
        }
        if (on_copy) on_copy();
    }
    void dispose_41da7be5(U address, U bytes) override {
        events.emplace_back("dispose"); frees.push_back({address, bytes}); if (on_dispose) on_dispose();
    }
    void dispose_aligned_41da7bf3(U, U, U) override { throw std::runtime_error("unexpected aligned dispose"); }
    Frame frame_for_call(U callee, U site, U parent) override {
        const std::array<U, 3> key{callee, site, parent}; const auto found = frames.find(key);
        if (found != frames.end()) return found->second;
        const auto address = next_frame; next_frame += 0x1000u; map(address - 0x100u, 0x600u, 0xD3);
        U ebp = address + 0x120u;
        if (callee == 0x414B4220u || callee == 0x41494A40u) ebp = address + 0x3Cu;
        if (callee == 0x414A5310u) ebp = address + 0x40u;
        if (callee == 0x414961E0u) ebp = address + 0x28u;
        if (callee == 0x414AB700u) ebp = address + 0x110u;
        const Frame value{address, ebp}; frames.emplace(key, value); return value;
    }
    U thread_epoch(U tls) override { check(tls == 3, "actual TLS index"); return epoch; }
    U peb_object() override { return 0x220000u; }
    U actor_index_virtual28(U receiver) override {
        check(receiver == 0x230008u, "actual actor+8 receiver"); ++virtual_calls;
        const auto result = indices.empty() ? 0 : indices.front(); if (!indices.empty()) indices.pop_front();
        if (on_index) on_index(); return result;
    }
    U actor_index_virtual28_from_vtable(U receiver, U table) override {
        check(table == get(receiver), "actual explicit history vtable token");
        return actor_index_virtual28(receiver);
    }
    U integer_virtual34(U) override { throw std::runtime_error("unexpected convar integer call"); }
    U float_virtual30_return_bits(U receiver) override {
        check(receiver == expected_float_receiver, "actual float receiver"); ++float_calls;
        const auto captured = float_result; if (on_float) on_float(); return captured;
    }
    U context_41343b20(U) override { return context; }
    U history_index_413341e0(U, U) override { return 7; }
    U history_4135f0e0(U receiver, U index) override { check(receiver == context && index == 7, "actual history query inputs"); return history_record; }
    U fallback_414f2d80_eax() override { return fallback; }
    void format_41bc0660(U format, U studio, U table, U property) override {
        const auto string = [&](U token, U count) { const auto b = bind_bytes(token, count); return std::string(reinterpret_cast<const char*>(b.data())); };
        check(string(format, 16) == "%s %s %s is 0\n", "inline format decoded");
        check(string(studio, 16) == "m_pStudioHdr", "inline studio decoded");
        check(string(table, 32) == "DT_BaseAnimating", "inline table decoded");
        check(string(property, 32) == "m_hLightingOrigin", "inline property decoded");
        if (on_format) on_format();
    }
    void fill_4200cf20(U destination, std::uint8_t value, U bytes) override {
        events.emplace_back("fill"); fills.push_back({destination, value, bytes});
        if (bytes != 0) { const auto b = bind_bytes(destination, bytes); std::fill(b.begin(), b.end(), value); }
        if (on_fill) on_fill();
    }
    // Unconsumed actual history/state/CRT seams fail, never choose a policy.
    std::uint8_t test_413ffe80_al(U, U, U, fc::CandidateStorageEffects&) override { throw std::runtime_error("unbound actual test"); }
    void state_41b65ac0(U, U, U, U, fc::CandidateStorageEffects&) override { throw std::runtime_error("unbound actual state"); }
    void process_41b6d170(U, U, U, U, fc::CandidateStorageEffects&) override { throw std::runtime_error("unbound actual bones"); }
    U query_413130e0(U) override { throw std::runtime_error("unbound actual query"); }
    U conversion_414f2a50(U) override { throw std::runtime_error("unbound actual conversion"); }
    U entity_virtual0c(U, U) override { throw std::runtime_error("unbound actual entity lookup"); }
    std::uint8_t actor_virtual278_al(U) override { throw std::runtime_error("unbound actual actor gate"); }
    U fmod_42031040_binary32(double, double) override { throw std::runtime_error("unbound CRT fmod"); }
    U sin_420338d0_binary32(double) override { throw std::runtime_error("unbound CRT sin"); }
    U cos_42030390_binary32(double) override { throw std::runtime_error("unbound CRT cos"); }
    std::uint64_t atan2_4202f7d0_binary64(double, double) override { throw std::runtime_error("unbound CRT atan2"); }
    U atan2_4202f7d0_binary32(double, double) override { throw std::runtime_error("unbound CRT atan2"); }
    void histories() {
        map(0x230000u, 0x200); map(0x300000u, 0x22000); map(0x330000u, 0x100);
        map(0x340000u, 0x2000); map(0x350000u, 0x2000);
        put(0x424B004Cu, 0x300000u); put(0x300000u, 0x330000u); put(0x330000u, 0x300000u);
        descriptor(0x300004u, 0x330020u, 4, 0); put(0x300010u, 1); put(0x330020u, 0x340000u);
        put(0x310940u, 0x330004u); put(0x330004u, 0x310940u); descriptor(0x310944u, 0x330040u, 4, 0);
        put(0x310950u, 0); put(0x330040u, 0x350000u);
        put(0x425051E0u, 0x230000u); put(0x424B0028u, 0x20); put(0x230020u, 0);
        put(0x424B1C74u, 10); put(0x424F4B7Cu, 100); put(0x424F4B18u, 0x12345678u);
    }
};

void leaf_policies() {
    Fixture f; f.map(0x100000u, 0x200);
    struct Case { U flags, selector, option, offset; };
    const std::array<Case, 9> cases{{{0, 0, 0, 0xC0}, {0x20, 0, 0, 0xC0}, {0x20, 1, 0, 0x30C0},
        {0x20, 2, 0, 0x18C0}, {0xA0, 3, 0, 0x48C0}, {0x20, 3, 0, 0x18C0},
        {0xE0, 4, 1, 0x60C0}, {0xE0, 0xFFFFFFFFu, 2, 0xC0}, {0x40, 2, 0, 0xC0}}};
    for (const auto& c : cases) { f.put(0x1000B0u, c.flags); check(fc::candidate_entry_geometry_ordinary(0x100000u, c.selector, c.option, f) == 0x100000u + c.offset, "geometry banks/raw selector"); }
    f.putb(0x4223F42Cu, 1); f.putb(0x200B8Cu, 1); f.putb(0x200C7Cu, 0);
    check(fc::candidate_interval_condition_return_bits_ordinary(f) == 0x200001u, "interval retains profile high24");
    for (const auto raw : {std::uint8_t(1), std::uint8_t(2), std::uint8_t(255)}) {
        f.putb(0x200B8Eu, raw); f.putb(0x200B8Du, 7); f.putb(0x200C7Eu, raw); f.putb(0x200C7Du, 0);
        check(fc::candidate_interval_condition_return_bits_ordinary(f) == 0x200001u, "raw nonzero selector uses second bank");
    }
    f.putb(0x200C7Du, 3); check(fc::candidate_interval_condition_return_bits_ordinary(f) == 0x200000u, "final false retains profile high24");
    f.putb(0x200B8Du, 0); check(fc::candidate_interval_condition_return_bits_ordinary(f) == 0, "early false normalizes full register");
    check(fc::candidate_history_time_condition_return_bits_ordinary(f, f) == 0, "null time property is lazy");
    f.put(0x4223FE60u, 0x100000u); f.put(0x100000u, 0x100040u); f.put(0x42502B6Cu, 0x1234u);
    f.map(0x101274u, 1); f.putb(0x101274u, 5);
    check(fc::candidate_history_time_condition_return_bits_ordinary(f, f) == 0x1201u, "time property retains offset high24");
    f.put(0x42502B50u, 1); throws([&] { (void)fc::candidate_history_time_condition_return_bits_ordinary(f, f); }, "time TLS boundary");
}

void vector_policies() {
    Fixture f; auto frame = f.frame(); f.map(0x100000u, 0x100); f.map(0x110000u, 0x100);
    f.descriptor(0x100000u, 0x110000u, 0x110008u, 0x110008u); f.put(0x110000u, 10); f.put(0x110004u, 20);
    f.on_allocate = [&] { f.put(0x110004u, 99); };
    const auto inserted = fc::insert_candidate_entry_pointer_ordinary(0x100000u, 0x110004u, 0x110004u, frame, f);
    const auto begin = f.get(0x100000u);
    check(inserted == begin + 4 && f.get(begin) == 10 && f.get(begin + 4) == 99 && f.get(begin + 8) == 99, "insert reads aliased word after actual allocation");
    check(f.copies.size() == 2 && f.copies[0][2] == 4 && f.copies[1][2] == 4, "insert prefix/suffix actual copy sizes");
    check(f.get(0x100004u) == begin + 12 && f.get(0x100008u) == begin + 12, "insert native growth publication");
    Fixture invalid; const auto bad_frame = invalid.frame(); invalid.map(0x100000u, 12);
    invalid.descriptor(0x100000u, 0, 0x80000000u, 0);
    throws([&] { (void)fc::insert_candidate_entry_pointer_ordinary(0x100000u, 0, 0, bad_frame, invalid); }, "insert huge length terminal");
    check(invalid.get(bad_frame.stack_base) == 0xCDCDCDCDu && invalid.get(bad_frame.stack_base + 8) == 0xCDCDCDCDu, "early terminal retains local0/8 seeds");
    invalid.descriptor(0x100000u, 0, 0, 0xFFFFFFFCu);
    throws([&] { (void)fc::insert_candidate_entry_pointer_ordinary(0x100000u, 0, 0, bad_frame, invalid); }, "insert aligned secondary limit");
    check(invalid.get(bad_frame.stack_base) == 0 && invalid.get(bad_frame.stack_base + 8) == 1, "secondary terminal follows local0/8 writes");
    Fixture resize; const auto rf = resize.frame(); resize.map(0x100000u, 12); resize.map(0x110000u, 16);
    resize.descriptor(0x100000u, 0x110000u, 0x110008u, 0x110010u); resize.put(0x110000u, 31); resize.put(0x110004u, 32);
    resize.on_fill = [&] { resize.put(rf.stack_base + 0x18, 5); };
    resize.on_dispose = [&] { resize.put(rf.stack_base + 0x18, 6); };
    const auto cap = fc::resize_candidate_entry_pointer_storage_ordinary(0x100000u, 4, 0xDEADBEEFu, rf, resize, resize);
    const auto rb = resize.get(0x100000u);
    check(resize.events == std::vector<std::string>({"allocate", "fill", "copy", "dispose"}), "resize actual fill precedes copy/free");
    check(resize.get(rb) == 31 && resize.get(rb + 4) == 32 && resize.get(rb + 8) == 0, "resize tail initialization and source copy");
    check(resize.get(0x100004u) == rb + 24 && cap == rb + 24, "resize desired reread after free, retained capacity");
    check(resize.get(rf.stack_base + 0x1C) == 0xDEADBEEFu, "unused byte pointer is not dereferenced");
    Fixture append; const auto af = append.frame(); append.map(0x100000u, 12); append.map(0x110000u, 16);
    append.descriptor(0x100000u, 0x110000u, 0x110000u, 0x110010u);
    check(fc::append_candidate_entry_pointer_ordinary(0x100000u, 0x100004u, af, append, append) == 0x110000u, "append full EAX is old end");
    check(append.get(0x110000u) == 0x110000u && append.get(0x100004u) == 0x110004u, "append source aliases live descriptor end");
}

void special_filters() {
    Fixture f; auto frame = f.frame(); frame.frame_pointer = frame.stack_base + 0x3Cu;
    f.map(0x100000u, 0x100); f.map(0x110000u, 0x100); f.map(0x120000u, 0x2000);
    f.map(0x230000u, 0x100); f.map(0x240000u, 4); f.put(0x424AFD68u, 0x240000u);
    f.put(0x240000u, 0x230000u); f.put(0x424F4B24u, 0x30);
    f.descriptor(0x100000u, 0x110000u, 0x110018u, 0x110018u);
    for (U i = 0; i < 6; ++i) { const auto token = 0x120000u + i * 0x200u; f.put(0x110000u + i * 4u, token); f.put(token, fb(10.0f - float(i))); }
    check(fc::filter_candidate_entries_special_ordinary(0x100040u, 0x100000u, frame, f, f) == 0x100040u, "special filter returns output token");
    const auto begin = f.get(0x100040u);
    const std::array<U, 4> expected{0x120800u, 0x120A00u, 0x120400u, 0x120600u};
    for (U i = 0; i < 4; ++i) check(f.get(begin + i * 4u) == expected[i], "last four successive minima circular placement");
    check(f.get(0x100044u) == begin + 16 && f.allocations == std::vector<U>({16}), "special capped output count");
    // Values10,12,9,NaN,8 retain only three strictly improving finite entries.
    const std::array<U, 5> xs{fb(10), fb(12), fb(9), 0x7FC12345u, fb(8)};
    f.descriptor(0x100000u, 0x110000u, 0x110014u, 0x110014u);
    for (U i = 0; i < 5; ++i) f.put(0x120000u + i * 0x200u, xs[i]);
    (void)fc::filter_candidate_entries_special_ordinary(0x100060u, 0x100000u, frame, f, f);
    const auto second = f.get(0x100060u);
    check(f.get(0x100064u) == second + 12 && f.get(second) == 0x120000u &&
        f.get(second + 4) == 0x120400u && f.get(second + 8) == 0x120800u, "non-record values and unordered distance skipped");
    Fixture failure; auto ff = failure.frame(); ff.frame_pointer = ff.stack_base + 0x3Cu; failure.map(0x100000u, 12);
    failure.on_fill = [] { throw std::runtime_error("actual fill failure"); };
    throws([&] { (void)fc::filter_candidate_entries_special_ordinary(0x100000u, 0xBAD000u, ff, failure, failure); }, "actual fill throws before input acquisition");
    check(failure.get(0x100000u) == 0 && failure.get(0x100004u) == 0 && failure.get(0x100008u) == 0 &&
        failure.allocations.size() == 1 && failure.copies.empty() && failure.frees.empty(), "failed special allocation/fill retains exact prefix");
}

void ordinary_filters() {
    Fixture small; auto sf = small.frame(); sf.frame_pointer = sf.stack_base + 0x110u; small.map(0x100000u, 0x100); small.map(0x110000u, 0x100);
    small.descriptor(0x100000u, 0x110000u, 0x110008u, 0x110008u); small.put(0x110000u, 11); small.put(0x110004u, 22);
    small.on_allocate = [&] { small.put(0x100004u, 0x110004u); };
    (void)fc::filter_candidate_entries_ordinary(0x100040u, 0x100000u, 0xBAD000u, 0, 0, 0, 0, sf, small, small);
    const auto sb = small.get(0x100040u);
    check(small.allocations == std::vector<U>({8}) && small.copies.size() == 1 && small.copies[0][2] == 4,
        "small clone captures allocation bytes but rereads source after allocator");
    check(small.get(sb) == 11 && small.get(0x100044u) == sb + 4 && small.get(0x100048u) == sb + 8, "small clone fresh count publication");
    Fixture self; auto self_frame = self.frame(); self_frame.frame_pointer = self_frame.stack_base + 0x110u; self.map(0x100000u, 12); self.map(0x110000u, 8);
    self.descriptor(0x100000u, 0x110000u, 0x110008u, 0x110008u);
    (void)fc::filter_candidate_entries_ordinary(0x100000u, 0x100000u, 0, 0, 0, 0, 0, self_frame, self, self);
    check(self.copies.size() == 1 && self.copies[0][2] == 0 && self.get(0x100004u) == self.get(0x100000u), "self clone is native clear/publication/fresh-source behavior");
    Fixture mode; auto mf = mode.frame(); mf.frame_pointer = mf.stack_base + 0x110u;
    mode.map(0x100000u, 0x100); mode.map(0x110000u, 0x100); mode.map(0x120000u, 0x3000); mode.map(0x230000u, 0x200);
    mode.descriptor(0x100000u, 0x110000u, 0x11000Cu, 0x11000Cu);
    for (U i = 0; i < 3; ++i) mode.put(0x110000u + i * 4u, 0x120000u + i * 0x400u);
    mode.on_format = [&] { mode.put(0x424F4AE8u, 0x100); };
    (void)fc::filter_candidate_entries_ordinary(0x100040u, 0x100000u, 0x230000u, 0, 7, 8, 255, mf, mode, mode);
    const auto mb = mode.get(0x100040u);
    check(mode.get(mb) == 0x120000u && mode.get(mb + 4) == 0x120800u && mode.get(0x100044u) == mb + 8,
        "raw nonzero mode keeps first and final entry through real growth");
    check(mode.get(mf.stack_base + 0x70) == mf.stack_base + 0x10 && mode.get(mf.stack_base + 0x74) == 0,
        "inline decoder pointer spills retained");
    Fixture normal; auto nf = normal.frame(); nf.frame_pointer = nf.stack_base + 0x110u;
    normal.map(0x100000u, 0x100); normal.map(0x110000u, 0x100); normal.map(0x120000u, 0x3000);
    normal.map(0x230000u, 0x200); normal.map(0x240000u, 4); normal.map(0x250000u, 0x200);
    normal.descriptor(0x100000u, 0x110000u, 0x110014u, 0x110014u);
    for (U i = 0; i < 5; ++i) normal.put(0x110000u + i * 4u, 0x120000u + i * 0x400u);
    normal.put(0x424F4AE8u, 0x100); normal.put(0x230100u, 0x240000u); normal.put(0x240000u, 0x250000u);
    normal.put(0x424F4ABCu, 0x104); normal.put(0x2500B0u, 0xC0); normal.put(0x2500C8u, 0x20);
    normal.putb(0x42505215u, 1); normal.putb(0x4223F42Cu, 1);
    normal.put(0x1204B0u, 1); normal.put(0x1208B0u, 4); normal.put(0x120CECu, fb(5)); normal.put(0x1210ECu, fb(3));
    (void)fc::filter_candidate_entries_ordinary(0x100040u, 0x100000u, 0x230000u, 0, 0, 0, 0, nf, normal, normal);
    const auto nb = normal.get(0x100040u);
    for (U i = 0; i < 5; ++i) check(normal.get(nb + i * 4u) == 0x120000u + i * 0x400u, "ordinary current/flag1/flag4/height/latest ordering");
    check(normal.get(0x100044u) == nb + 20 && normal.get(nf.stack_base + 0x40) == 0x120C00u, "ordinary metadata geometry maximum");
    normal.put(0x1210ECu, 0x7FC12345u);
    (void)fc::filter_candidate_entries_ordinary(0x100060u, 0x100000u, 0x230000u, 0, 0, 0, 0, nf, normal, normal);
    check(normal.get(nf.stack_base + 0x40) == 0x121000u && normal.get(nf.stack_base + 0xA0) == 0x7FC12345u,
        "unordered height updates maximum entry/raw bits");
    Fixture partial; auto pf = partial.frame(); pf.frame_pointer = pf.stack_base + 0x110u; partial.map(0x100000u, 0x100); partial.map(0x110000u, 8);
    partial.descriptor(0x100000u, 0x110000u, 0x110008u, 0x110008u);
    partial.on_copy = [] { throw std::runtime_error("actual copy failure"); };
    throws([&] { (void)fc::filter_candidate_entries_ordinary(0x100040u, 0x100000u, 0, 0, 0, 0, 0, pf, partial, partial); }, "clone actual copy failure");
    check(partial.get(0x100040u) != 0 && partial.get(0x100044u) == partial.get(0x100040u) &&
        partial.get(0x100048u) == partial.get(0x100040u) + 8 && partial.frees.empty(), "clone failure retains allocated unpublished-size prefix");
}

void live_window_adapter() {
    Fixture f; const auto frame = f.frame(); f.map(0x100000u, 0x100); f.map(0x110000u, 0x100);
    f.map(0x635940u, 0x20); f.put(0x42241C4Cu, 1); f.put(0x110000u, 0); f.put(0x110004u, 0);
    f.putb(0x110010u, 0x77); f.putb(0x110011u, 0x88);
    f.on_float = [&] {
        f.put(0x110000u, 100); f.put(frame.stack_base + 0x24, fb(0.1f));
        f.put(frame.stack_base + 0x28, fb(0.2f)); f.put(frame.stack_base + 0x30, 0x110004u);
        f.put(frame.stack_base + 0x2C, 0x110011u);
    };
    check(fc::candidate_collection_population_window_ordinary(0x200000u, fb(99), 0, 0x110010u,
        0x110000u, 0x110000u, frame, f, f), "raw adapter reads lazy time/window and retained A");
    check(f.getb(0x110010u) == 1 && f.getb(0x110011u) == 0x88, "raw adapter preserves captured output despite pointer mutation");
    check(f.get(frame.stack_base + 4) == fb(0.015625f) && f.get(frame.stack_base) == fb(0), "raw native interval/A scratch visible");
}

struct WindowOperands final : fc::WrapperInstructionOperands {
    U receiver = 0x260000u;
    bool missing = false;
    std::vector<U> cells;
    std::function<void()> inspect;
    U instruction_operand_word(U cell) override {
        check(cell == 0x41400CDEu, "baseline window actual operand cell");
        cells.push_back(cell);
        if (inspect) inspect();
        if (missing) throw std::runtime_error("missing actual window operand");
        return receiver;
    }
};

void baseline_live_window_adapter() {
    const auto prepare = [](Fixture& f) {
        f.map(0x110000u, 0x100); f.map(0x635940u, 0x20);
        f.put(0x42241C4Cu, 1); f.putb(0x110010u, 0x77); f.putb(0x110011u, 0x88);
    };
    {
        Fixture f; const auto frame = f.frame(); prepare(f); WindowOperands operands;
        f.expected_float_receiver = operands.receiver;
        operands.inspect = [&] {
            check(f.get(frame.stack_base + 0xC) == 0x20 && f.get(frame.stack_base) == fb(0),
                "baseline operand follows real PEB guard and converted A scratch");
            check(f.float_calls == 0 && f.getb(0x110010u) == 0x77,
                "baseline operand precedes actual float call and output store");
        };
        f.on_float = [&] {
            check(operands.cells.size() == 1 && f.get(frame.stack_base + 0xC) == operands.receiver,
                "baseline actual receiver is published to shared scratch");
            f.put(0x110000u, 100); f.put(frame.stack_base + 0x24, fb(0.1f));
            f.put(frame.stack_base + 0x28, fb(0.2f)); f.put(frame.stack_base + 0x30, 0x110004u);
            f.put(frame.stack_base + 0x2C, 0x110011u);
        };
        check(fc::candidate_collection_population_window_baseline_ordinary(0x200000u, fb(99), 0,
            0x110010u, 0x110000u, 0x110000u, frame, f, f, operands),
            "baseline adapter invokes real window with lazy post-call time/window/B");
        check(f.float_calls == 1 && operands.cells == std::vector<U>{0x41400CDEu},
            "baseline real window consumes required runtime binding exactly once");
        check(f.getb(0x110010u) == 1 && f.getb(0x110011u) == 0x88,
            "baseline adapter retains original output pointer across actual call");
        check(f.get(frame.stack_base + 4) == fb(0.015625f) && f.get(frame.stack_base) == fb(0),
            "baseline adapter preserves pre-call A and interval scratch");
        check(f.get(frame.stack_base + 0x24) == fb(0.1f) && f.get(frame.stack_base + 0x30) == 0x110004u,
            "baseline adapter keeps actual callback argument-cell mutations");
    }
    {
        Fixture f; const auto frame = f.frame(); prepare(f); WindowOperands operands; operands.missing = true;
        f.put(0x110000u, 2);
        throws([&] { (void)fc::candidate_collection_population_window_baseline_ordinary(0x200000u, fb(3), fb(4),
            0x110010u, 0x110004u, 0x110000u, frame, f, f, operands); }, "baseline missing runtime operand fails explicitly");
        check(operands.cells.size() == 1 && f.float_calls == 0 && f.getb(0x110010u) == 0x77,
            "missing baseline operand neither falls back nor calls later actual effects");
        check(f.get(frame.stack_base + 4) == fb(0.015625f) && f.get(frame.stack_base) == fb(2) &&
            f.get(frame.stack_base + 0xC) == 0x20 && f.get(frame.stack_base + 8) == 0xCDCDCDCDu,
            "missing baseline operand retains only real scratch prefix");
        check(f.get(frame.stack_base + 0x24) == fb(3) && f.get(frame.stack_base + 0x28) == fb(4) &&
            f.get(frame.stack_base + 0x2C) == 0x110010u && f.get(frame.stack_base + 0x30) == 0x110004u &&
            f.get(frame.stack_base + 0x34) == 0x110000u, "missing baseline operand retains exact native argument overlay");
    }
    {
        Fixture f; const auto frame = f.frame(); prepare(f); WindowOperands operands; operands.missing = true;
        f.put(0x42241C4Cu, 0);
        check(fc::candidate_collection_population_window_baseline_ordinary(0xBAD000u, 0, 0, 0x110010u,
            0xBAD001u, 0xBAD002u, frame, f, f, operands), "baseline fast real window returns without unused input reads");
        check(operands.cells.empty() && f.float_calls == 0 && f.getb(0x110010u) == 1 &&
            f.get(frame.stack_base) == 0xCDCDCDCDu && f.get(frame.stack_base + 0xC) == 0xCDCDCDCDu,
            "baseline fast route leaves runtime operand and scratch unused");
    }
    {
        Fixture f; const auto frame = f.frame(); prepare(f); WindowOperands operands;
        f.put(0x2200A8u, 0x21);
        throws([&] { (void)fc::candidate_collection_population_window_baseline_ordinary(0x200000u, 0, 0,
            0x110010u, 0x110004u, 0x110000u, frame, f, f, operands); }, "baseline window retains effective PEB guard");
        check(operands.cells.empty() && f.float_calls == 0 && f.get(frame.stack_base + 4) == fb(0.015625f) &&
            f.get(frame.stack_base + 0xC) == 0x20 && f.get(frame.stack_base) == 0xCDCDCDCDu &&
            f.getb(0x110010u) == 0x77, "failed baseline PEB guard retains exact prefix before operand and A conversion");
    }
    {
        Fixture f; const auto frame = f.frame(); prepare(f); WindowOperands operands;
        f.expected_float_receiver = operands.receiver; f.put(0x110000u, 64);
        check(!fc::candidate_collection_population_window_baseline_ordinary(0x200000u, fb(1), 0,
            frame.stack_base + 4, 0x110004u, 0x110000u, frame, f, f, operands),
            "baseline output alias changes final interval reread and exact-window decision");
        check(f.get(frame.stack_base + 4) == 0x3C800001u && f.get(frame.stack_base) == fb(64) &&
            f.get(frame.stack_base + 0xC) == operands.receiver && operands.cells.size() == 1,
            "baseline output writes actual shared interval byte without copied scratch");
    }
    {
        Fixture f; const auto frame = f.frame(); prepare(f); WindowOperands operands;
        f.expected_float_receiver = operands.receiver; f.fallback = 64;
        check(fc::candidate_collection_population_window_baseline_ordinary(0x200000u, fb(1), 0,
            0, 0xBAD001u, 0, frame, f, f, operands), "baseline null A uses real fallback and null output leaves B lazy");
        check(f.get(frame.stack_base) == fb(64) && f.float_calls == 1 && operands.cells.size() == 1,
            "baseline fallback conversion publishes real scratch");
    }
    {
        Fixture f; const auto frame = f.frame(); prepare(f); WindowOperands operands;
        f.expected_float_receiver = operands.receiver;
        f.on_float = [&] { f.put(frame.stack_base + 0x24, 0xDEADBEEFu); throw std::runtime_error("actual float failure"); };
        throws([&] { (void)fc::candidate_collection_population_window_baseline_ordinary(0x200000u, 0, 0,
            0x110010u, 0x110004u, 0x110000u, frame, f, f, operands); }, "baseline actual float throw propagates");
        check(f.float_calls == 1 && operands.cells.size() == 1 && f.get(frame.stack_base + 0xC) == operands.receiver &&
            f.get(frame.stack_base + 8) == 0xCDCDCDCDu && f.get(frame.stack_base + 0x24) == 0xDEADBEEFu &&
            f.getb(0x110010u) == 0x77, "baseline actual float failure retains receiver and callback prefix without returned-value store");
    }
}

struct UnusedStateEffects final : fc::CandidateEntryStateEffects {
    unsigned consumed = 0;
    [[noreturn]] U missing() { ++consumed; throw std::runtime_error("unused state dependency consumed"); }
    U instruction_operand_word(U) override { return missing(); }
    U actor_index_virtual28_from_target(U, U, U) override { return missing(); }
    U convar_integer_virtual34_from_target(U, U, U) override { return missing(); }
    std::uint8_t engine_virtual174_al_from_target(U, U, U) override { return static_cast<std::uint8_t>(missing()); }
    U sin_420338d0_binary32(double) override { return missing(); }
    U cos_42030390_binary32(double) override { return missing(); }
};
struct RoutingOperands final : fc::WrapperInstructionOperands {
    U receiver = 0x260000u;
    U missing_cell = 0;
    std::vector<U> cells;
    U instruction_operand_word(U cell) override {
        check(cell == 0x41400CDEu || cell == 0x413F96CFu, "collection routed actual operand cell");
        cells.push_back(cell);
        if (cell == missing_cell) throw std::runtime_error("missing routed runtime operand");
        return receiver;
    }
};

void baseline_collection_routes() {
    const auto window_setup = [](Fixture& f) {
        f.histories(); f.map(0x100000u, 0x100); f.map(0x735940u, 0x20);
        f.put(0x42241C4Cu, 1); f.put(0x340094u, fb(0.1f));
    };
    {
        Fixture f; window_setup(f); const auto frame = f.frame();
        const Frame outer{frame.stack_base, frame.stack_base + 0x3Cu};
        RoutingOperands operands; UnusedStateEffects state;
        fc::CandidateHistoryBaselineComponents components{operands, state};
        f.expected_float_receiver = operands.receiver;
        check(fc::collect_candidate_entries_baseline_ordinary(0x100000u, 0x230000u, 0, 0, 0,
            outer, f, f, f, components) == 0x100000u, "baseline outer returns real collected descriptor");
        const U begin = f.get(0x100000u);
        check(f.get(begin) == 0x340000u && f.get(0x100004u) == begin + 4 && f.getb(0x3400A4u) == 1,
            "baseline outer real window/clone chain shares entry bytes and pointer storage");
        check(operands.cells == std::vector<U>{0x41400CDEu} && f.float_calls == 1 && state.consumed == 0,
            "baseline outer reaches runtime window and leaves unused state lazy");
        check(f.allocations.size() == 2 && f.frees.size() == 1, "baseline outer retains real temporary ownership policy");
    }
    {
        Fixture f; window_setup(f); const auto frame = f.frame();
        const Frame outer{frame.stack_base, frame.stack_base + 0x3Cu};
        RoutingOperands operands; UnusedStateEffects state;
        fc::CandidateHistoryBaselineComponents components{operands, state};
        f.expected_float_receiver = operands.receiver;
        f.put(0x425009DCu, 0); f.putb(0x4223F42Cu, 1); f.putb(0x200B8Cu, 1);
        f.put(0x210020u, fb(0.1f)); f.put(0x340094u, fb(0.05f));
        (void)fc::collect_candidate_entries_baseline_ordinary(0x100000u, 0x230000u, 0, 0, 0,
            outer, f, f, f, components);
        check(operands.cells == std::vector<U>({0x41400CDEu, 0x41400CDEu}) && f.float_calls == 2,
            "baseline outer retry forwards same provider through both real window collections");
        const auto filter = f.frames.at({0x414AB700u, 0x414B44A3u, outer.stack_base});
        check(f.get(filter.frame_pointer + 0x14) == fb(0) && f.get(f.get(0x100000u)) == 0x340000u,
            "baseline retry preserves original retained filter window and real selected entry");
    }
    {
        Fixture f; window_setup(f); const auto frame = f.frame();
        const Frame outer{frame.stack_base, frame.stack_base + 0x3Cu};
        RoutingOperands operands; operands.missing_cell = 0x41400CDEu; UnusedStateEffects state;
        fc::CandidateHistoryBaselineComponents components{operands, state};
        throws([&] { (void)fc::collect_candidate_entries_baseline_ordinary(0x100000u, 0x230000u, 0, 0, 0,
            outer, f, f, f, components); }, "outer baseline missing reached window binding propagates");
        check(operands.cells == std::vector<U>{0x41400CDEu} && f.float_calls == 0 && f.allocations.empty() &&
            f.get(0x100000u) == 0 && f.get(0x100004u) == 0 && f.get(0x100008u) == 0,
            "baseline outer clears output before real missing-window prefix without raw fallback");
    }
    {
        Fixture f; window_setup(f); const auto frame = f.frame();
        const Frame outer{frame.stack_base, frame.stack_base + 0x3Cu};
        RoutingOperands operands; operands.missing_cell = 0x413F96CFu; UnusedStateEffects state;
        fc::CandidateHistoryBaselineComponents components{operands, state};
        f.putb(0x3400B1u, 8); f.put(0x340084u, 9); f.put(0x21116Cu, 10); f.put(0x42241C4Cu, 0);
        (void)fc::collect_candidate_entries_baseline_ordinary(0x100000u, 0x230000u, 0, 0, 0, outer, f, f, f, components);
        check(f.get(f.get(0x100000u)) == 0x340000u && operands.cells.empty() && state.consumed == 0 && f.float_calls == 0,
            "baseline fast real selector shortcut consumes no unused baseline inputs");
    }
    {
        Fixture f; window_setup(f); const auto frame = f.frame();
        const Frame child{frame.stack_base, frame.stack_base + 0x40u}; RoutingOperands operands;
        f.expected_float_receiver = operands.receiver;
        check(fc::collect_candidate_entries_window_baseline_ordinary(0x100000u, 0x230000u, fb(0.2f), 0, 0,
            child, f, f, operands) == 0x100000u && operands.cells == std::vector<U>{0x41400CDEu},
            "standalone baseline ring collection reaches actual414A5452 window");
        check(f.get(f.get(0x100000u)) == 0x340000u && f.getb(0x3400A4u) == 1,
            "standalone baseline ring collection appends actual qualifying entry");
    }
    {
        Fixture f; window_setup(f); const auto frame = f.frame();
        const Frame filter{frame.stack_base, frame.stack_base + 0x110u}; RoutingOperands operands;
        f.expected_float_receiver = operands.receiver;
        f.map(0x110000u, 12); f.map(0x360000u, 0x2000);
        f.descriptor(0x100000u, 0x110000u, 0x11000Cu, 0x11000Cu);
        f.put(0x110000u, 0x340000u); f.put(0x110004u, 0x350000u); f.put(0x110008u, 0x360000u);
        f.put(0x350094u, fb(0.1f)); f.put(0x360094u, fb(0.1f));
        f.put(0x424F4AE8u, 0x100); f.putb(0x42505215u, 0); f.put(0x4250527Cu, 2);
        (void)fc::filter_candidate_entries_baseline_ordinary(0x100040u, 0x100000u, 0x230000u,
            fb(0.2f), 0, 0, 0, filter, f, f, operands);
        check(operands.cells == std::vector<U>({0x41400CDEu, 0x41400CDEu}) && f.float_calls == 2,
            "ordinary baseline filter sends every reached414ABDF1 window to real baseline body");
        check(f.getb(0x3500A4u) == 1 && f.getb(0x3600A4u) == 1 &&
            f.get(f.get(0x100040u)) == 0x340000u && f.get(f.get(0x100040u) + 4) == 0x360000u,
            "baseline filter retains native first/final selected pointers and shared output flags");
    }
    const auto selector_setup = [&](Fixture& f) {
        window_setup(f); f.map(0x240000u, 0x100); f.map(0x250000u, 0x100);
        f.map(0x360000u, 0x2000); f.map(0x370000u, 0x100);
        f.context = 0x360000u; f.history_record = 0x370000u;
        f.put(0x230008u, 0x270000u); f.put(0x424F4AE8u, 0x100); f.put(0x230100u, 0x240000u);
        f.put(0x240000u, 0x250000u); f.put(0x3600B0u, 2);
        f.put(0x3600A0u, 0x361000u); f.put(0x361000u, 0x361020u);
        f.put(0x361024u, 0x361080u); f.put(0x361028u, 2); f.put(0x361080u, 0x361100u);
        f.put(0x370004u, fb(64)); f.put(0x340084u, 109); f.put(0x21116Cu, 109);
    };
    for (U callsite : {0x4149F9E1u, 0x4149FABAu, 0x414964F9u, 0x41496546u}) {
        Fixture f; selector_setup(f); const auto frame = f.frame();
        RoutingOperands operands; operands.missing_cell = 0x413F96CFu; UnusedStateEffects state;
        fc::CandidateHistoryBaselineComponents components{operands, state};
        f.expected_float_receiver = operands.receiver;
        if (callsite == 0x4149F9E1u) {
            f.put(0x42241C4Cu, 0);
            f.on_index = [&] { if (f.virtual_calls == 3) f.put(0x42241C4Cu, 1); };
        }
        if (callsite == 0x41496546u) {
            f.putb(0x425009E9u, 1); f.put(0x340094u, fb(0.5f));
            f.frames.emplace(std::array<U, 3>{0x414961E0u, 0x4149651Fu, frame.stack_base},
                Frame{0x425009B8u, 0x425009E0u});
        }
        throws([&] {
            if (callsite == 0x4149F9E1u) {
                const Frame outer{frame.stack_base, frame.stack_base + 0x3Cu};
                (void)fc::collect_candidate_entries_baseline_ordinary(0x100000u, 0x230000u, 0, 0, 0,
                    outer, f, f, f, components);
            } else if (callsite == 0x4149FABAu) {
                (void)fc::collect_candidate_entries_fast_return_bits_baseline_ordinary(0x100000u,
                    0x230000u, 0, 0, frame, f, f, f, components);
            } else fc::collect_candidate_entries_fallback_baseline_ordinary(0x100000u, 0x230000u, 0,
                0xFFFFFFFFu, 0, frame, f, f, f, components);
        }, "reached baseline selector forwards missing actual updater binding");
        check(f.frames.contains({0x413F9E00u, callsite, callsite == 0x4149F9E1u ?
            f.frames.at({0x4149F8D0u, 0x414B4274u, frame.stack_base}).stack_base : frame.stack_base}),
            "baseline route reached exact real selector callsite");
        const std::vector<U> expected = callsite == 0x41496546u ?
            std::vector<U>{0x41400CDEu, 0x413F96CFu} : std::vector<U>{0x413F96CFu};
        check(operands.cells == expected && state.consumed == 0 &&
            f.float_calls == (callsite == 0x41496546u ? 1u : 0u),
            "selector route failed at real required updater MOV without raw receiver or state fallback");
        check(f.get(0x100000u) == 0 && f.allocations.empty(), "missing reached selector binding leaves collection unpublished");
    }
}

void real_fast_history_and_flags() {
    Fixture f; f.histories(); auto frame = f.frame(); frame.frame_pointer = frame.stack_base + 0x3Cu;
    f.map(0x100000u, 0x100); f.putb(0x3400B1u, 8); f.put(0x340084u, 9); f.put(0x21116Cu, 10);
    f.indices = {0, 1};
    check(fc::collect_candidate_entries_ordinary(0x100000u, 0x230000u, 0, 20, 30, frame, f, f, f) == 0x100000u,
        "real outer/fast/history-selection returns output");
    const auto begin = f.get(0x100000u);
    check(f.get(0x100004u) == begin + 4 && f.get(begin) == 0x340000u, "real history entry appended through real insert");
    check(f.get(0x310930u) == 110 && f.get(0x321270u) == 0, "first captured history slot receives time despite second index");
    check(f.get(0x3400ACu) == 0x12345678u && f.virtual_calls == 2, "real selection retained entry stamp and lazy fast return");
    Fixture empty; empty.histories(); auto ef = empty.frame(); ef.frame_pointer = ef.stack_base + 0x3Cu;
    empty.map(0x100000u, 12); empty.putb(0x3400B1u, 8); empty.put(0x340084u, 1); empty.put(0x21116Cu, 10); empty.indices = {0, 1};
    (void)fc::collect_candidate_entries_ordinary(0x100000u, 0x230000u, 0, 0, 0, ef, empty, empty, empty);
    check(empty.get(0x100000u) == 0 && empty.allocations.empty() && empty.virtual_calls == 2,
        "real selected NULL still fast AL1, no window/fallback");
    Fixture flags; flags.histories(); flags.put(0x300010u, 2); flags.put(0x30000Cu, 0x12345678u);
    flags.put(0x330024u, 0x350000u);
    check(fc::candidate_history_flag_gate_return_bits_ordinary(0x300000u, flags) == 0x12345601u, "flag clear returns cursor high24");
    flags.putb(0x340080u, 1);
    check(fc::candidate_history_flag_gate_return_bits_ordinary(0x300000u, flags) == 1, "previous entry nested ring path normalizes high24");
    flags.putb(0x3400A7u, 1); check(fc::candidate_history_flag_gate_return_bits_ordinary(0x300000u, flags) == 0, "A7 rejects flagged history");
    Fixture displaced; displaced.histories(); const auto df = displaced.frame(); displaced.map(0x100000u, 12);
    displaced.map(0x360000u, 0x200); displaced.map(0x370000u, 0x20);
    displaced.put(0x42241C4Cu, 1); displaced.context = 0x360000u; displaced.history_record = 0x370000u;
    displaced.put(0x3600B0u, 1); displaced.put(0x36004Cu, 4); displaced.put(0x360004u, 555);
    displaced.put(0x370004u, fb(64)); displaced.put(0x21116Cu, 1); displaced.indices = {0, 1, 0};
    const auto result = fc::collect_candidate_entries_fast_return_bits_ordinary(0x100000u, 0x230000u, 7, 8, df, displaced, displaced, displaced);
    check(result == 0x300001u && displaced.get(0x3400A8u) == 0x12345678u && displaced.get(displaced.get(0x100000u)) == 0x340000u,
        "ordered displacement4096 marks/appends latest with full raw EAX");
    displaced.put(0x370004u, 0x7FC12345u); displaced.descriptor(0x100000u, 0, 0, 0);
    displaced.put(0x3400A8u, 0x88776655u); displaced.indices = {0, 1, 0};
    check(fc::collect_candidate_entries_fast_return_bits_ordinary(0x100000u, 0x230000u, 7, 8, df, displaced, displaced, displaced) == 0x300000u &&
        displaced.get(0x100000u) == 0 && displaced.get(0x3400A8u) == 0x88776655u, "unordered displacement returns raw AL0 without mark/append");
}

void real_window_collector_pipeline() {
    const auto setup = [](Fixture& f) {
        f.histories(); f.map(0x100000u, 0x100); f.map(0x735940u, 0x20);
        f.put(0x42241C4Cu, 1); f.put(0x340094u, fb(0.1f));
    };
    Fixture f; setup(f); auto frame = f.frame(); frame.frame_pointer = frame.stack_base + 0x3Cu;
    (void)fc::collect_candidate_entries_ordinary(0x100000u, 0x230000u, 0, 0, 0, frame, f, f, f);
    const auto begin = f.get(0x100000u);
    check(f.get(begin) == 0x340000u && f.get(0x100004u) == begin + 4 && f.getb(0x3400A4u) == 1,
        "real outer/window/live population/clone pipeline shares entry and output");
    check(f.float_calls == 1 && f.virtual_calls == 4 && f.allocations.size() == 2 && f.frees.size() == 1,
        "real pipeline actual calls and normal temp ownership");
    const auto filter_frame = f.frames.at({0x414AB700u, 0x414B44A3u, frame.stack_base});
    check(f.get(filter_frame.frame_pointer + 0x14) == fb(0.184375f), "ordinary filter receives retained native window bits");
    Fixture retry; setup(retry); auto rf = retry.frame(); rf.frame_pointer = rf.stack_base + 0x3Cu;
    retry.put(0x425009DCu, 0); retry.putb(0x4223F42Cu, 1); retry.putb(0x200B8Cu, 1);
    retry.put(0x210020u, fb(0.1f)); retry.put(0x340094u, fb(0.05f));
    (void)fc::collect_candidate_entries_ordinary(0x100000u, 0x230000u, 0, 0, 0, rf, retry, retry, retry);
    check(retry.float_calls == 2 && retry.get(retry.get(0x100000u)) == 0x340000u, "larger-window retry uses real helper twice");
    const auto retry_filter = retry.frames.at({0x414AB700u, 0x414B44A3u, rf.stack_base});
    check(retry.get(retry_filter.frame_pointer + 0x14) == fb(0), "retry retains original zero window for later filter");
    Fixture uniform; setup(uniform); auto uf = uniform.frame(); uf.frame_pointer = uf.stack_base + 0x3Cu;
    uniform.put(0x425009DCu, 0); uniform.putb(0x4223F42Cu, 1); uniform.putb(0x200B8Cu, 1);
    uniform.put(0x210020u, fb(0.1f)); uniform.put(0x340094u, fb(0.05f));
    uniform.put(0x42504F3Cu, 10); uniform.put(0x42504F1Cu, 0);
    for (U i = 0; i < 10; ++i) uniform.put(0x42504EDCu + i * 4u, 0x80000000u);
    (void)fc::collect_candidate_entries_ordinary(0x100000u, 0x230000u, 0, 0, 0, uf, uniform, uniform, uniform);
    check(uniform.float_calls == 1, "SIMD eight plus scalar tail uniform history resets interval");
    const auto uniform_filter = uniform.frames.at({0x414AB700u, 0x414B44A3u, uf.stack_base});
    check(uniform.get(uniform_filter.frame_pointer + 0x14) == fb(0.1f), "uniform signed-extreme history preserves native window");
    Fixture failure; failure.histories(); auto ff = failure.frame(); ff.frame_pointer = ff.stack_base + 0x3Cu;
    failure.map(0x100000u, 12, 0xAA); failure.indices = {65};
    throws([&] { (void)fc::collect_candidate_entries_ordinary(0x100000u, 0x230000u, 0, 0, 0, ff, failure, failure, failure); }, "first actor index unsupported");
    check(failure.get(0x100000u) == 0 && failure.get(0x100004u) == 0 && failure.get(0x100008u) == 0 && failure.allocations.empty(),
        "outer clears descriptor before failed index call without guessed cleanup");
}

void live_filter_spills_and_cleanup() {
    Fixture growth; auto gf = growth.frame(); gf.frame_pointer = gf.stack_base + 0x110u;
    growth.map(0x100000u, 0x100); growth.map(0x110000u, 0x100); growth.map(0x120000u, 0x1000); growth.map(0x230000u, 0x200);
    growth.descriptor(0x100000u, 0x110000u, 0x11000Cu, 0x11000Cu);
    growth.put(0x110000u, 0x120000u); growth.put(0x110004u, 0x120400u); growth.put(0x110008u, 0x120800u);
    growth.put(0x424F4AE8u, 0x100);
    growth.on_allocate = [&] {
        if (growth.allocations.size() == 1) { growth.put(gf.stack_base + 0x5C, 0xABCDE001u); growth.put(gf.stack_base + 0xB0, 0xABCDE002u); }
    };
    (void)fc::filter_candidate_entries_ordinary(0x100040u, 0x100000u, 0x230000u, 0, 0, 0, 2, gf, growth, growth);
    const auto gb = growth.get(0x100040u);
    check(growth.get(gf.stack_base + 0x5C) == 0xABCDE001u && growth.get(gb + 4) == 0xABCDE002u,
        "first append growth retains5C, next growth reads distinct live B0 source");
    check(growth.get(gb) == 0x120000u && growth.get(gb + 8) == 0x120800u, "growth-spill mutation preserves first/final ordering");
    Fixture inplace; auto ip = inplace.frame(); ip.frame_pointer = ip.stack_base + 0x110u;
    inplace.map(0x100000u, 0x100); inplace.map(0x110000u, 0x100); inplace.map(0x120000u, 0x1000); inplace.map(0x230000u, 0x200);
    inplace.descriptor(0x100000u, 0x110000u, 0x11000Cu, 0x11000Cu);
    inplace.put(0x110000u, 0x120000u); inplace.put(0x110004u, 0x120400u); inplace.put(0x110008u, 0x120800u);
    inplace.on_format = [&] {
        inplace.put(0x424F4AE8u, 0x100);
        // Actual formatter supplies an aliased destination: first store changes
        // B0, and the native in-place join then copies that fresh cell into5C.
        inplace.descriptor(0x100040u, ip.stack_base + 0xB0, ip.stack_base + 0xB0, ip.stack_base + 0xC0);
    };
    (void)fc::filter_candidate_entries_ordinary(0x100040u, 0x100000u, 0x230000u, 0, 0, 0, 2, ip, inplace, inplace);
    check(inplace.get(ip.stack_base + 0x5C) == 0x120000u && inplace.get(ip.stack_base + 0xB4) == 0x120000u,
        "first append in-place refreshes5C from written B0 alias");
    check(inplace.get(ip.stack_base + 0xB8) == 0x120800u && inplace.allocations.empty(), "in-place aliased vector uses native retained data cells");
    const auto setup = [](Fixture& f) {
        f.histories(); f.map(0x100000u, 0x100); f.map(0x735940u, 0x20); f.put(0x42241C4Cu, 1); f.put(0x340094u, fb(0.1f));
    };
    Fixture self; setup(self); auto sf = self.frame(); sf.frame_pointer = sf.stack_base + 0x3Cu;
    const auto aliased_output = sf.frame_pointer - 0x3Cu;
    check(fc::collect_candidate_entries_ordinary(aliased_output, 0x230000u, 0, 0, 0, sf, self, self, self) == aliased_output,
        "outer self-output returns supplied token");
    check(self.get(aliased_output) == 0 && self.get(aliased_output + 4) == 0 && self.get(aliased_output + 8) == 0 && self.frees.size() == 2,
        "self-output move releases own filtered vector then zeros, also releases temp");
    Fixture retained; setup(retained); auto rf = retained.frame(); rf.frame_pointer = rf.stack_base + 0x3Cu;
    retained.on_dispose = [&] { retained.put(rf.frame_pointer + 8, 0x100040u); };
    check(fc::collect_candidate_entries_ordinary(0x100000u, 0x230000u, 0, 0, 0, rf, retained, retained, retained) == 0x100000u &&
        retained.get(rf.frame_pointer + 8) == 0x100040u, "final raw return retains output token captured before temp free");
    Fixture failure; setup(failure); auto ff = failure.frame(); ff.frame_pointer = ff.stack_base + 0x3Cu;
    failure.on_dispose = [] { throw std::runtime_error("actual final dispose failure"); };
    throws([&] { (void)fc::collect_candidate_entries_ordinary(0x100000u, 0x230000u, 0, 0, 0, ff, failure, failure, failure); }, "actual final temp free throws");
    check(failure.get(failure.get(0x100000u)) == 0x340000u && failure.get(0x100004u) == failure.get(0x100000u) + 4 && failure.frees.size() == 1,
        "final free failure retains published result without guessed cleanup");
}

void fallback_selected_then_latest() {
    Fixture f; f.histories(); const auto frame = f.frame(); f.map(0x100000u, 12); f.map(0x735940u, 0x20);
    f.put(0x42241C4Cu, 1); f.put(0x340084u, 109); f.put(0x21116Cu, 109); f.put(0x340094u, fb(0.5f));
    f.putb(0x425009E9u, 1);
    // Deliberate raw frame/global alias. The native predicate argument store
    // clears the caller's just-observed flag; this uses one coherent byte bank,
    // not a changing input provider or a fabricated predicate/history result.
    const Frame predicate{0x425009B8u, 0x425009E0u};
    f.frames.emplace(std::array<U, 3>{0x414961E0u, 0x4149651Fu, frame.stack_base}, predicate);
    f.on_float = [&] { f.putb(0x3400B1u, 8); };
    fc::collect_candidate_entries_fallback_ordinary(0x100000u, 0x230000u, 0, 0xFFFFFFFFu, 0, frame, f, f, f);
    const auto begin = f.get(0x100000u);
    check(f.float_calls == 1 && f.getb(0x425009E9u) == 0, "real predicate enters window after actual argument/global alias store");
    check(f.get(0x100004u) == begin + 8 && f.get(begin) == 0x340000u && f.get(begin + 4) == 0x340000u,
        "real fallback appends actual selected entry then actual latest without invented deduplication");
    check(f.get(0x3400ACu) == 0x12345678u && f.get(0x3400A8u) == 0x12345678u,
        "real selection AC store precedes fallback A8 mark/latest append");
}

void numeric_and_allocator_boundaries() {
    Fixture numeric; auto nf = numeric.frame(); nf.frame_pointer = nf.stack_base + 0x3Cu;
    numeric.map(0x100000u, 0x100); numeric.map(0x110000u, 16); numeric.map(0x120000u, 0x1000);
    numeric.map(0x230000u, 0x100); numeric.map(0x240000u, 4);
    numeric.put(0x424AFD68u, 0x240000u); numeric.put(0x240000u, 0x230000u); numeric.put(0x424F4B24u, 0x30);
    numeric.descriptor(0x100000u, 0x110000u, 0x110010u, 0x110010u);
    for (U i = 0; i < 4; ++i) numeric.put(0x110000u + i * 4u, 0x120000u + i * 0x200u);
    // First distance is1+oneULP. Native second grouping rounds X²+Y²
    // to1, then rounds Z²+1 to1 again; reassociation would retain oneULP.
    numeric.put(0x120004u, fb(1)); numeric.put(0x120008u, 0x39B504F3u);
    numeric.put(0x120200u, fb(1)); numeric.put(0x120204u, fb(0x1p-12f)); numeric.put(0x120208u, fb(0x1p-12f));
    // Third squared distance is the nonzero subnormal2^-148; the fourth
    // zero must still be accepted after it with gradual underflow enabled.
    numeric.put(0x120400u, fb(0x1p-74f));
    (void)fc::filter_candidate_entries_special_ordinary(0x100040u, 0x100000u, nf, numeric, numeric);
    const auto begin = numeric.get(0x100040u);
    check(numeric.get(0x100044u) == begin + 16, "native finite grouping and subnormal minima retain all four entries");
    for (U i = 0; i < 4; ++i) check(numeric.get(begin + i * 4u) == 0x120000u + i * 0x200u, "literal SSE minima golden ordering");
    Fixture aligned; const auto af = aligned.frame(); aligned.map(0x100000u, 12);
    const auto cap = fc::resize_candidate_entry_pointer_storage_ordinary(0x100000u, 0x400, 0xBAD000u, af, aligned, aligned);
    const auto first = aligned.get(0x100000u);
    check(first == 0x800020u && aligned.get(first - 4) == 0x800003u && cap == first + 0x1000u &&
        aligned.allocations == std::vector<U>({0x1023u}), "large pointer allocation actual32-byte header layout");
    (void)fc::resize_candidate_entry_pointer_storage_ordinary(0x100000u, 0x401, 0xBAD000u, af, aligned, aligned);
    check(aligned.allocations.back() == 0x1823u && aligned.frees == std::vector<std::array<U, 2>>({{0x800003u, 0x1023u}}),
        "large growth3/2 and validated original-allocation free arguments");
    const auto retained_begin = aligned.get(0x100000u); const auto retained_end = aligned.get(0x100004u); const auto retained_cap = aligned.get(0x100008u);
    aligned.put(retained_begin - 4, retained_begin - 0x40u);
    throws([&] { (void)fc::resize_candidate_entry_pointer_storage_ordinary(0x100000u, 0x402, 0, af, aligned, aligned); }, "bad header is explicit terminal after actual fill/copy");
    check(aligned.get(0x100000u) == retained_begin && aligned.get(0x100004u) == retained_end && aligned.get(0x100008u) == retained_cap && aligned.frees.size() == 1,
        "bad header retains old descriptor and no guessed free/publication");
    Fixture raw; auto rf = raw.frame(); rf.frame_pointer = rf.stack_base + 0x28u; raw.putb(0x425009E9u, 1);
    check(fc::candidate_fallback_predicate_return_bits_ordinary(0xBAD000u, 1, 2, 0xAABBCCDDu, rf, raw, raw) == 0xAABBCC01u,
        "predicate first flag path retains supplied incoming EAX high24 lazily");
    raw.putb(0x425009E9u, 0); raw.putb(0x42505215u, 1);
    check(fc::candidate_fallback_predicate_return_bits_ordinary(0xBAD000u, 1, 2, 0xAABBCCDDu, rf, raw, raw) == 0,
        "predicate later global gate zeroes full EAX before slot read");
}

} // namespace

int main() {
    try {
        const auto controls = _mm_getcsr(); check((controls & 0xE040u) == 0, "nearest/even gradual-underflow environment");
        check((controls & 0x1F80u) == 0x1F80u, "masked SSE exceptions");
        leaf_policies(); vector_policies(); special_filters(); ordinary_filters(); live_window_adapter(); baseline_live_window_adapter();
        baseline_collection_routes();
        real_fast_history_and_flags(); real_window_collector_pipeline();
        live_filter_spills_and_cleanup(); fallback_selected_then_latest();
        numeric_and_allocator_boundaries();
        std::cout << checks << " candidate-entry collection checks passed\n"; return 0;
    } catch (const std::exception& error) { std::cerr << "check " << checks << ": " << error.what() << '\n'; return 1; }
}
