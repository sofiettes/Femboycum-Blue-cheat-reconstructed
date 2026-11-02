#include "fc/candidate_primitive_storage.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <iostream>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using U = std::uint32_t;
std::size_t checks{};
void check(bool value, const char* reason) {
    ++checks;
    if (!value) throw std::runtime_error(reason);
}
struct ActualFailure final : std::runtime_error {
    ActualFailure() : std::runtime_error("authored actual-call failure") {}
};
struct MissingStorage final : std::runtime_error {
    MissingStorage() : std::runtime_error("missing consumed authored storage") {}
};
struct Call {
    char kind;
    U a{}, b{}, c{};
    bool operator==(const Call&) const = default;
};
struct Region {
    U base;
    std::vector<std::uint8_t> bytes;
    bool live = true;
};
struct Fixture final : fc::CandidatePrimitiveStorageEffects {
    static constexpr U descriptor = 0x1000u, argument = 0x1800u;
    static constexpr U old_data = 0x01000000u, new_data = 0x04000000u;
    static constexpr std::uint8_t untouched = 0xD7;
    std::vector<Region> regions;
    std::vector<Call> calls;
    std::vector<U> bindings;
    std::function<void(Fixture&, const Call&)> after_call;
    U descriptor_token = descriptor, argument_token = argument;
    U allocation_result = new_data;
    std::optional<U> missing_token, short_token;
    char fail_before{}, fail_after{};

    void add(U token, U count, std::uint8_t seed = 0) {
        regions.push_back({token, std::vector<std::uint8_t>(count, seed), true});
    }
    std::span<std::uint8_t> locate(U token, U count, bool require_live = true) {
        for (auto& region : regions) {
            const U delta = token - region.base;
            if (delta <= region.bytes.size() && count <= region.bytes.size() - delta) {
                if (require_live && !region.live) throw MissingStorage{};
                return {region.bytes.data() + delta, count};
            }
        }
        throw MissingStorage{};
    }
    U get(U token) {
        const auto bytes = locate(token, 4);
        return U(bytes[0]) | U(bytes[1]) << 8 | U(bytes[2]) << 16 | U(bytes[3]) << 24;
    }
    void put(U token, U value) {
        const auto bytes = locate(token, 4);
        for (unsigned i = 0; i < 4; ++i) bytes[i] = static_cast<std::uint8_t>(value >> (8u * i));
    }
    bool live(U token) const {
        for (const auto& region : regions) if (region.base == token) return region.live;
        return false;
    }
    void dispose(U token) {
        for (auto& region : regions) if (region.base == token && region.live) {
            region.live = false;
            return;
        }
        throw MissingStorage{};
    }
    std::vector<std::uint8_t> snapshot(U token, U count) {
        const auto bytes = locate(token, count);
        return {bytes.begin(), bytes.end()};
    }
    static std::uint8_t pattern(U index, U seed = 0x31u) {
        return static_cast<std::uint8_t>(seed + index * 7u);
    }
    void pattern_region(U token, U count, U seed = 0x31u) {
        auto bytes = locate(token, count);
        for (U i = 0; i < count; ++i) bytes[i] = pattern(i, seed);
    }
    void setup(U old_size, U old_capacity, U requested) {
        add(descriptor_token, 12, 0xA6);
        add(argument_token, 4, 0xB5); // The unused adjacent native tag is deliberately unavailable.
        const U begin = old_capacity == 0 ? 0u : old_data;
        put(descriptor_token, begin);
        put(descriptor_token + 4u, begin + old_size * 80u);
        put(descriptor_token + 8u, begin + old_capacity * 80u);
        put(argument_token, requested);
        if (old_capacity != 0) {
            add(begin, old_capacity * 80u);
            pattern_region(begin, old_capacity * 80u);
        }
    }
    std::array<U, 3> descriptor_words() {
        return {get(descriptor_token), get(descriptor_token + 4u), get(descriptor_token + 8u)};
    }
    U run() {
        return fc::grow_candidate_primitive_storage_return_bits_ordinary(descriptor_token, argument_token, *this);
    }
    std::string order() const {
        std::string result;
        for (const auto& call : calls) result += call.kind;
        return result;
    }
    void before(const Call& call) {
        calls.push_back(call);
        if (fail_before == call.kind) throw ActualFailure{};
    }
    void after(const Call& call) {
        if (after_call) after_call(*this, call);
        if (fail_after == call.kind) throw ActualFailure{};
    }
    std::span<std::uint8_t> bind_bytes(U token, U count) override {
        bindings.push_back(token);
        if (missing_token && token == *missing_token) throw MissingStorage{};
        auto bytes = locate(token, count);
        if (short_token && token == *short_token && count != 0) return bytes.first(count - 1u);
        return bytes;
    }
    U allocate_aligned_41da7bac(U bytes, U alignment) override {
        const Call call{'A', bytes, alignment};
        before(call);
        check(bytes != 0 && (alignment == 16 || alignment == 32), "unexpected aligned allocator arguments");
        check((allocation_result & (alignment - 1u)) == 0, "fixture allocation token is not aligned");
        add(allocation_result, bytes, untouched);
        after(call);
        return allocation_result;
    }
    void fill_4200cf20(U destination, U value, U bytes) override {
        const Call call{'F', destination, value, bytes};
        before(call);
        check(value == 0, "native tail fill value must be the complete zero DWORD");
        auto target = locate(destination, bytes);
        std::fill(target.begin(), target.end(), std::uint8_t{0});
        after(call);
    }
    void copy_4200c9a0(U destination, U source, U bytes) override {
        const Call call{'C', destination, source, bytes};
        before(call);
        if (bytes != 0) {
            const auto original = snapshot(source, bytes);
            auto target = locate(destination, bytes);
            std::copy(original.begin(), original.end(), target.begin());
        }
        after(call);
    }
    void dispose_aligned_41da7bf3(U allocation, U bytes, U alignment) override {
        const Call call{'D', allocation, bytes, alignment};
        before(call);
        dispose(allocation);
        after(call);
    }
    U allocate_41da7b7c(U) override { throw std::runtime_error("unexpected unaligned allocation"); }
    void dispose_41da7be5(U, U) override { throw std::runtime_error("unexpected unaligned disposal"); }
};

template<class Function>
void unsupported(Function function, const char* reason) {
    bool caught = false;
    try { function(); } catch (const fc::UnsupportedCandidateStoragePath&) { caught = true; }
    check(caught, reason);
}
template<class Function>
void missing(Function function, const char* reason) {
    bool caught = false;
    try { function(); } catch (const MissingStorage&) { caught = true; }
    check(caught, reason);
}

void ordinary_vector_oracle() {
    // Independent finite vector semantics: retain the live elements, append
    // zero-valued requested elements, and leave unused allocation bytes alone.
    for (U capacity = 0; capacity <= 12; ++capacity) {
        for (U size = 0; size <= capacity; ++size) {
            const std::set<U> requests{size, capacity, capacity + 1u, capacity + 3u};
            for (U requested : requests) {
                Fixture f;
                f.setup(size, capacity, requested);
                const U grown = std::max(requested, capacity + capacity / 2u);
                const U destination = grown == 0 ? 0u : Fixture::new_data;
                const U source = capacity == 0 ? 0u : Fixture::old_data;
                const auto result = f.run();
                check(result == destination + grown * 80u, "ordinary capacity end differs from independent growth oracle");
                check(f.descriptor_words() == std::array<U, 3>{destination, destination + requested * 80u, result},
                    "ordinary descriptor publication differs");
                std::string order;
                if (grown != 0) order += 'A';
                if (requested != size) order += 'F';
                order += 'C';
                if (source != 0) order += 'D';
                check(f.order() == order, "fill/copy/disposal order or zero-copy call was changed");
                if (grown != 0) {
                    std::vector<std::uint8_t> expected(grown * 80u, Fixture::untouched);
                    for (U i = 0; i < size * 80u; ++i) expected[i] = Fixture::pattern(i);
                    std::fill(expected.begin() + size * 80u, expected.begin() + requested * 80u, std::uint8_t{0});
                    check(f.snapshot(destination, grown * 80u) == expected,
                        "copied prefix, zero tail or untouched excess capacity differs");
                }
                check(source == 0 || !f.live(source), "ordinary old allocation was not disposed");
                check(std::find(f.bindings.begin(), f.bindings.end(), Fixture::argument + 4u) == f.bindings.end(),
                    "unused native tag argument was consumed");
            }
        }
    }
    Fixture enough;
    enough.setup(1, 4, 2);
    enough.run();
    check(enough.calls.front() == Call{'A', 480, 16}, "an invented already-sufficient shortcut skipped actual growth");
}

void alignment_and_zero_boundaries() {
    for (U count : {51u, 52u}) {
        Fixture f;
        f.setup(0, 0, count);
        f.run();
        check(f.calls.front() == Call{'A', count * 80u, count == 51 ? 16u : 32u},
            "allocation alignment boundary must distinguish 51 and 52 primitives");
    }
    for (U span : {0xFFFu, 0x1000u}) {
        Fixture f;
        f.setup(0, 1, 2);
        f.regions.back().bytes.resize(0x1100);
        f.after_call = [span](Fixture& memory, const Call& call) {
            if (call.kind == 'C') memory.put(Fixture::descriptor + 8u, Fixture::old_data + span);
        };
        f.run();
        check(f.calls.back() == Call{'D', Fixture::old_data, span, span < 0x1000 ? 16u : 32u},
            "disposal uses fresh raw byte span and its separate 4096-byte threshold");
        check(f.calls.front() == Call{'A', 160, 16}, "fresh disposal metadata changed the earlier allocation");
    }
    Fixture empty;
    empty.setup(0, 0, 0);
    check(empty.run() == 0 && empty.calls == std::vector<Call>{{'C', 0, 0, 0}},
        "zero capacity must skip allocation/fill but still call zero-byte copy");
    check(empty.descriptor_words() == std::array<U, 3>{0, 0, 0}, "empty descriptor publication differs");
}

void live_rereads_and_captured_values() {
    Fixture f;
    f.setup(2, 4, 5);
    f.after_call = [](Fixture& memory, const Call& call) {
        if (call.kind == 'A') memory.put(Fixture::argument, 4);
        if (call.kind == 'D') memory.put(Fixture::argument, 3);
    };
    f.run();
    check(f.calls == std::vector<Call>{{'A', 480, 16}, {'F', Fixture::new_data + 160, 0, 160},
        {'C', Fixture::new_data, Fixture::old_data, 160}, {'D', Fixture::old_data, 320, 16}},
        "actual-call requested mutations were cached or changed captured growth/old size");
    check(f.descriptor_words() == std::array<U, 3>{Fixture::new_data, Fixture::new_data + 240, Fixture::new_data + 480},
        "final requested reread after disposal differs");
    check(std::all_of(f.locate(Fixture::new_data + 320, 160).begin(),
        f.locate(Fixture::new_data + 320, 160).end(), [](auto byte) { return byte == Fixture::untouched; }),
        "unrequested capacity was unnecessarily initialized");

    Fixture shrinking;
    shrinking.setup(2, 4, 5);
    shrinking.after_call = [](Fixture& memory, const Call& call) {
        if (call.kind == 'A') memory.put(Fixture::argument, 1);
    };
    shrinking.fail_before = 'F';
    bool caught = false;
    try { shrinking.run(); } catch (const ActualFailure&) { caught = true; }
    check(caught && shrinking.calls == std::vector<Call>{{'A', 480, 16},
        {'F', Fixture::new_data + 160, 0, 0xFFFFFFB0u}},
        "post-allocation shrinking request must reach actual fill with the wrapped byte count");
    check(shrinking.descriptor_words() == std::array<U, 3>{Fixture::old_data, Fixture::old_data + 160, Fixture::old_data + 320} &&
        shrinking.live(Fixture::old_data) && shrinking.live(Fixture::new_data),
        "wrapped-fill failure changed publication or invented cleanup");

    Fixture changed;
    changed.setup(2, 4, 5);
    constexpr U alternate = 0x02000000, third = 0x03000000;
    changed.add(alternate, 0x1000, 0x92); changed.pattern_region(alternate, 80, 0x61);
    changed.add(third, 80, 0x83);
    changed.after_call = [](Fixture& memory, const Call& call) {
        if (call.kind == 'F') {
            memory.put(Fixture::descriptor, alternate);
            memory.put(Fixture::descriptor + 4u, alternate + 80u);
        }
        if (call.kind == 'C') {
            memory.put(Fixture::descriptor, third);
            memory.put(Fixture::descriptor + 8u, alternate + 0x1000u);
        }
    };
    changed.run();
    check(changed.calls[1] == Call{'F', Fixture::new_data + 160, 0, 240},
        "tail destination lost the separately captured pre-allocation old size");
    check(changed.calls[2] == Call{'C', Fixture::new_data, alternate, 80} &&
        changed.calls[3] == Call{'D', alternate, 0x1000, 32},
        "fresh post-fill descriptor or captured-copy-source/fresh-capacity disposal differs");
    check(changed.live(Fixture::old_data) && !changed.live(alternate) && changed.live(third),
        "disposal followed a later begin mutation instead of captured copy source");
    for (U i = 0; i < 80; ++i)
        check(changed.locate(Fixture::new_data + i, 1)[0] == Fixture::pattern(i, 0x61), "fresh source prefix differs");
    const auto gap = changed.locate(Fixture::new_data + 80, 80);
    check(std::all_of(gap.begin(), gap.end(), [](auto byte) { return byte == Fixture::untouched; }),
        "post-fill descriptor mutation incorrectly moved the earlier tail start");

    Fixture null_source;
    null_source.setup(0, 0, 2);
    null_source.add(alternate, 80);
    null_source.after_call = [](Fixture& memory, const Call& call) {
        if (call.kind == 'C') {
            memory.put(Fixture::descriptor, alternate);
            memory.put(Fixture::descriptor + 8u, alternate + 80u);
        }
    };
    null_source.run();
    check(null_source.order() == "AFC" && null_source.live(alternate),
        "zero captured source incorrectly freed a post-copy replacement");
}

void argument_aliases_and_wrapping_tokens() {
    // Raw data-address aliases test load/store ordering, not a concrete native
    // call-stack adapter or actual game allocation arrangement.
    Fixture alias;
    alias.argument_token = alias.descriptor_token;
    alias.add(Fixture::descriptor, 12);
    alias.add(0x2000, 80); alias.pattern_region(0x2000, 80);
    alias.put(Fixture::descriptor, 0x2000); alias.put(Fixture::descriptor + 4, 0x2050);
    alias.put(Fixture::descriptor + 8, 0x2050);
    alias.run();
    check(alias.get(Fixture::descriptor + 4u) == 0x44000000u &&
        alias.get(Fixture::descriptor + 8u) == 0x040A0000u,
        "final requested read did not follow begin publication into the aliased argument cell");

    Fixture end_alias;
    end_alias.argument_token = end_alias.descriptor_token + 4u;
    end_alias.add(Fixture::descriptor, 12); end_alias.add(0x2000, 80);
    end_alias.put(Fixture::descriptor, 0x2000); end_alias.put(Fixture::descriptor + 4, 0x2050);
    end_alias.put(Fixture::descriptor + 8, 0x2050);
    check(end_alias.run() == 0x040A1900u && end_alias.get(Fixture::descriptor + 4u) == 0x040A1900u,
        "end/argument alias introduced an extra requested reread into capacity publication");

    Fixture descriptor_wrap;
    descriptor_wrap.descriptor_token = 0xFFFFFFFCu;
    descriptor_wrap.setup(1, 2, 3);
    check(descriptor_wrap.run() == Fixture::new_data + 240u &&
        descriptor_wrap.descriptor_words() == std::array<U, 3>{Fixture::new_data, Fixture::new_data + 240u, Fixture::new_data + 240u},
        "raw descriptor field-token wrap was restricted or misaddressed");
    Fixture allocation_wrap;
    allocation_wrap.allocation_result = 0xFFFFFFA0u;
    allocation_wrap.setup(1, 2, 3);
    check(allocation_wrap.run() == 0x90u &&
        allocation_wrap.descriptor_words() == std::array<U, 3>{0xFFFFFFA0u, 0x90u, 0x90u},
        "raw allocation-end arithmetic did not wrap modulo32");
    check(allocation_wrap.calls[1] == Call{'F', 0xFFFFFFF0u, 0, 160},
        "wrapped zero-tail destination differs");
}

void guards_and_modular_count_goldens() {
    for (U count : {0x03333334u, 0xFFFFFFFFu}) {
        Fixture f;
        f.add(Fixture::argument, 4); f.put(Fixture::argument, count);
        unsupported([&] { f.run(); }, "initial count guard did not take explicit nonreturning boundary");
        check(f.calls.empty() && f.bindings == std::vector<U>{Fixture::argument},
            "initial count guard demanded an unused descriptor or actual call");
    }
    Fixture second;
    second.add(Fixture::argument, 4); second.put(Fixture::argument, 0);
    second.add(Fixture::descriptor, 4); second.put(Fixture::descriptor, Fixture::old_data);
    second.add(Fixture::descriptor + 8u, 4); second.put(Fixture::descriptor + 8u, Fixture::old_data + 0x20u);
    unsupported([&] { second.run(); }, "misaligned-capacity second length guard was lost");
    check(second.calls.empty() && second.bindings == std::vector<U>{Fixture::argument, Fixture::descriptor, Fixture::descriptor + 8u},
        "second guard read the unavailable end field or reached allocation");

    Fixture maximum;
    maximum.setup(0, 0, 0x03333333u);
    maximum.fail_before = 'A';
    bool caught = false;
    try { maximum.run(); } catch (const ActualFailure&) { caught = true; }
    check(caught && maximum.calls == std::vector<Call>{{'A', 0xFFFFFFF0u, 32}},
        "largest accepted requested count was rejected before the actual allocator");

    Fixture descending;
    descending.setup(0, 0, 0);
    descending.put(Fixture::descriptor, Fixture::old_data);
    descending.put(Fixture::descriptor + 4u, Fixture::old_data);
    descending.put(Fixture::descriptor + 8u, Fixture::old_data - 80u);
    descending.fail_before = 'A';
    caught = false;
    try { descending.run(); } catch (const ActualFailure&) { caught = true; }
    check(caught && descending.calls == std::vector<Call>{{'A', 0xFFFFFFF0u, 32}},
        "signed SAR descending-capacity golden did not clamp before actual massive allocation");
    Fixture old_size;
    old_size.setup(0, 0, 0);
    old_size.put(Fixture::descriptor, Fixture::old_data);
    old_size.put(Fixture::descriptor + 4u, Fixture::old_data - 80u);
    old_size.put(Fixture::descriptor + 8u, Fixture::old_data);
    old_size.fail_before = 'F'; caught = false;
    try { old_size.run(); } catch (const ActualFailure&) { caught = true; }
    check(caught && old_size.calls == std::vector<Call>{{'F', 0xFFFFFFB0u, 0, 80}},
        "wrapped old-size SAR golden was normalized instead of reaching actual fill");
}

void actual_failure_prefixes() {
    for (char stop : std::string("AFCD")) for (bool after : {false, true}) {
        Fixture f;
        f.setup(1, 2, 3);
        const auto original = f.descriptor_words();
        if (after) f.fail_after = stop; else f.fail_before = stop;
        bool caught = false;
        try { f.run(); } catch (const ActualFailure&) { caught = true; }
        const auto prefix = std::string("AFCD").substr(0, std::string("AFCD").find(stop) + 1u);
        check(caught && f.order() == prefix, "actual failure was swallowed, skipped or followed by another call");
        check(f.descriptor_words() == original, "actual failure published part of the new descriptor prematurely");
        check(f.live(Fixture::old_data) == !(after && stop == 'D'), "failure invented or rolled back old disposal");
        const bool allocated = stop != 'A' || after;
        check(f.live(Fixture::new_data) == allocated, "failure invented cleanup or rolled back actual allocation");
        if (allocated) {
            const auto prefix_bytes = f.snapshot(Fixture::new_data, 80);
            const bool copied = stop == 'D' || (stop == 'C' && after);
            std::vector<std::uint8_t> expected(80, Fixture::untouched);
            if (copied) for (U i = 0; i < 80; ++i) expected[i] = Fixture::pattern(i);
            check(prefix_bytes == expected, "actual failure lost completed-copy prefix");
            const auto tail = f.snapshot(Fixture::new_data + 80, 160);
            const bool filled = stop == 'C' || stop == 'D' || (stop == 'F' && after);
            check(std::all_of(tail.begin(), tail.end(), [filled](auto byte) {
                return byte == (filled ? std::uint8_t{0} : Fixture::untouched);
            }), "actual failure lost completed-fill prefix");
        }
    }
}

void missing_and_short_bindings() {
    Fixture initial;
    initial.setup(1, 2, 3); initial.short_token = Fixture::argument;
    unsupported([&] { initial.run(); }, "short initial argument binding was accepted");
    check(initial.calls.empty(), "short initial argument reached actual effects");

    Fixture end;
    end.setup(1, 2, 3); end.missing_token = Fixture::descriptor + 4u;
    missing([&] { end.run(); }, "missing consumed old-end binding was not surfaced");
    check(end.calls.empty() && end.bindings.back() == Fixture::descriptor + 4u,
        "old-end failure reached allocation or failed at a different load");

    Fixture after_fill;
    after_fill.setup(1, 2, 3);
    after_fill.after_call = [](Fixture& memory, const Call& call) {
        if (call.kind == 'F') memory.short_token = Fixture::descriptor;
    };
    unsupported([&] { after_fill.run(); }, "short fresh descriptor after fill was accepted");
    check(after_fill.order() == "AF" && after_fill.live(Fixture::old_data) && after_fill.live(Fixture::new_data),
        "short post-fill binding invented copy, disposal or cleanup");
    check(after_fill.snapshot(Fixture::new_data + 80, 160) == std::vector<std::uint8_t>(160, 0),
        "short post-fill binding lost actual zero-tail writes");

    Fixture after_copy;
    after_copy.setup(1, 2, 3);
    after_copy.after_call = [](Fixture& memory, const Call& call) {
        if (call.kind == 'C') memory.missing_token = Fixture::descriptor + 8u;
    };
    missing([&] { after_copy.run(); }, "missing fresh capacity after copy was cached away");
    check(after_copy.order() == "AFC" && after_copy.live(Fixture::old_data) &&
        after_copy.get(Fixture::descriptor) == Fixture::old_data, "fresh-capacity failure disposed or published prematurely");

    Fixture final_argument;
    final_argument.setup(1, 2, 3);
    final_argument.after_call = [](Fixture& memory, const Call& call) {
        if (call.kind == 'D') memory.missing_token = Fixture::argument;
    };
    missing([&] { final_argument.run(); }, "missing final requested cell was not reread");
    check(final_argument.order() == "AFCD" && !final_argument.live(Fixture::old_data) &&
        final_argument.descriptor_words() == std::array<U, 3>{Fixture::new_data, Fixture::old_data + 80, Fixture::old_data + 160},
        "final argument failure lost begin-first publication/disposal prefix");

    Fixture final_end;
    final_end.setup(1, 2, 3);
    final_end.after_call = [](Fixture& memory, const Call& call) {
        if (call.kind == 'D') memory.short_token = Fixture::descriptor + 4u;
    };
    unsupported([&] { final_end.run(); }, "short final end publication was accepted");
    check(final_end.descriptor_words() == std::array<U, 3>{Fixture::new_data, Fixture::old_data + 80, Fixture::old_data + 160},
        "short publication changed later descriptor words or reverted completed begin");

    Fixture final_capacity;
    final_capacity.setup(1, 2, 3);
    final_capacity.after_call = [](Fixture& memory, const Call& call) {
        if (call.kind == 'D') memory.short_token = Fixture::descriptor + 8u;
    };
    unsupported([&] { final_capacity.run(); }, "short final capacity publication was accepted");
    check(final_capacity.descriptor_words() == std::array<U, 3>{Fixture::new_data, Fixture::new_data + 240, Fixture::old_data + 160},
        "capacity publication failure lost completed begin/end writes or overwrote capacity");
}
} // namespace

int main() {
    static_assert(sizeof(void*) == 4, "the authored validation executable must target x86");
    try {
        ordinary_vector_oracle();
        alignment_and_zero_boundaries();
        live_rereads_and_captured_values();
        argument_aliases_and_wrapping_tokens();
        guards_and_modular_count_goldens();
        actual_failure_prefixes();
        missing_and_short_bindings();
        std::cout << "candidate primitive storage: " << checks << " checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "candidate primitive storage after " << checks << ": " << error.what() << '\n';
        return 1;
    }
}
