#include "fc/candidate_result.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <xmmintrin.h>
#include <cfenv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {

unsigned checks{};
void check(bool value, const char* message) {
    ++checks;
    if (!value) throw std::runtime_error(message);
}
template<std::size_t Size>
void set(std::array<std::uint8_t, Size>& bytes, std::size_t offset, std::uint32_t value) {
    for (unsigned index = 0; index < 4; ++index)
        bytes[offset + index] = static_cast<std::uint8_t>(value >> (index * 8));
}
template<std::size_t Size>
std::uint32_t get(const std::array<std::uint8_t, Size>& bytes, std::size_t offset) {
    return static_cast<std::uint32_t>(bytes[offset]) |
           (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
           (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
           (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}
template<std::size_t Size>
void real(std::array<std::uint8_t, Size>& bytes, std::size_t offset, float value) {
    set(bytes, offset, std::bit_cast<std::uint32_t>(value));
}

class Profile final : public fc::CandidateResultProfile {
public:
    std::uint32_t index{};
    std::uint32_t flags{};
    unsigned index_reads{};
    unsigned flag_reads{};
    std::uint32_t received_index{0xffffffffu};
    const std::uint32_t* counter{};
    std::uint32_t counter_during_read{};
    std::uint32_t read_index() noexcept override {
        ++index_reads;
        if (counter) counter_during_read = *counter;
        return index;
    }
    std::uint32_t read_flags(std::uint32_t supplied) noexcept override {
        ++flag_reads;
        received_index = supplied;
        return flags;
    }
};

struct Fixture {
    std::uint32_t counter{};
    fc::CandidateResultAccumulator accumulator{};
    fc::CandidateResultRecord candidate{};
    fc::CandidatePointResult point{};
    Profile profile;
    std::uint32_t entry_flags{};

    Fixture() {
        set(point, 0x1c, 4);
        set(candidate, 0x8c, 4);
        profile.counter = &counter;
    }
    void active() { candidate[0xc0] = 1; }
    fc::CandidateResultOutcome run() {
        return fc::reduce_candidate_result(counter, accumulator, candidate, point,
                                           entry_flags, profile);
    }
};
using Outcome = fc::CandidateResultOutcome;

class LiveInputs final : public fc::CandidateResultLiveInputs {
public:
    std::array<std::uint8_t, 8> context{};
    std::array<std::uint8_t, 4> counter{};
    fc::CandidateResultAccumulator accumulator{};
    fc::CandidateResultAccumulator alternate_accumulator{};
    fc::CandidateResultRecord candidate{};
    fc::CandidateResultRecord alternate_candidate{};
    fc::CandidatePointResult point{};
    Profile profile;
    fc::CandidateResultCounterView counter_bytes{counter};
    fc::CandidateResultAccumulatorView accumulator_bytes{accumulator};
    std::array<unsigned, 16> events{};
    unsigned event_count{}, candidate_reads{}, flag_reads{};
    std::uint32_t flags{}, seen_accumulator_token{}, seen_candidate_token{};
    std::uint32_t aggregate_at_flags{};
    bool missing_accumulator{}, missing_flags{};

    LiveInputs() {
        set(context, 4, 0x10);
        set(accumulator, 0, 0x30);
        set(alternate_accumulator, 0, 0x31);
        set(point, 0x1c, 2);
    }
    fc::CandidateResultCounterView counter_view() override {
        events[event_count++] = 1;
        return counter_bytes;
    }
    fc::CandidateResultAccumulatorView accumulator_view() override {
        events[event_count++] = 2;
        seen_accumulator_token = get(context, 4);
        if (missing_accumulator) throw std::runtime_error("missing accumulator");
        if (seen_accumulator_token == 0x11) return alternate_accumulator;
        return accumulator_bytes;
    }
    fc::CandidateResultRecord& candidate_for_token(std::uint32_t token) override {
        events[event_count++] = 3;
        ++candidate_reads;
        seen_candidate_token = token;
        if (token == 0x30) return candidate;
        if (token == 0x31) return alternate_candidate;
        throw std::runtime_error("missing candidate");
    }
    std::uint32_t entry_flags(fc::CandidateResultRecord& supplied) override {
        events[event_count++] = 4;
        ++flag_reads;
        check(&supplied == &candidate || &supplied == &alternate_candidate,
              "entry lookup did not receive the resolved candidate");
        aggregate_at_flags = static_cast<std::uint32_t>(accumulator_bytes[0x18]) |
            (static_cast<std::uint32_t>(accumulator_bytes[0x19]) << 8) |
            (static_cast<std::uint32_t>(accumulator_bytes[0x1a]) << 16) |
            (static_cast<std::uint32_t>(accumulator_bytes[0x1b]) << 24);
        if (missing_flags) throw std::runtime_error("missing entry");
        return flags;
    }
    Outcome run() {
        return fc::reduce_candidate_result(*this, fc::CandidatePointConstView{point}, profile);
    }
};

void live_context_aliases_and_acquisition_order() {
    LiveInputs redirected;
    redirected.counter_bytes = fc::CandidateResultCounterView{redirected.context.data() + 4, 4};
    check(redirected.run() == Outcome::FirstSelected && get(redirected.context, 4) == 0x11,
          "counter alias did not change the later accumulator token");
    check(redirected.seen_accumulator_token == 0x11 && redirected.seen_candidate_token == 0x31 &&
          redirected.candidate[0xc0] == 0 && redirected.alternate_candidate[0xc0] == 1,
          "changed context token did not select the actual alternate live storage");
    check(redirected.event_count == 3 && redirected.events[0] == 1 &&
          redirected.events[1] == 2 && redirected.events[2] == 3,
          "live counter/accumulator/candidate acquisition order differs");
    check(get(redirected.accumulator, 0) == 0x30 && get(redirected.counter, 0) == 0,
          "redirected reduction changed the original counter or accumulator");

    LiveInputs candidate_token;
    candidate_token.counter_bytes = fc::CandidateResultCounterView{candidate_token.accumulator.data(), 4};
    set(candidate_token.point, 0x1c, 4);
    check(candidate_token.run() == Outcome::FirstSelected &&
          candidate_token.seen_candidate_token == 0x31 && candidate_token.candidate_reads == 2 &&
          candidate_token.alternate_candidate[0xc0] == 1,
          "counter alias of accumulator0 was ignored by candidate binding");

    LiveInputs absent_accumulator;
    absent_accumulator.missing_accumulator = true;
    bool threw{};
    try { (void)absent_accumulator.run(); } catch (const std::runtime_error&) { threw = true; }
    check(threw && get(absent_accumulator.counter, 0) == 1 &&
          absent_accumulator.event_count == 2 && absent_accumulator.candidate_reads == 0,
          "unavailable accumulator lost counter increment or consumed later input");

    for (bool group : {false, true}) {
        LiveInputs absent_candidate;
        set(absent_candidate.accumulator, 0, 0xbad);
        set(absent_candidate.point, 0x1c, group ? 2u : 4u);
        real(absent_candidate.point, 0x34, 0.5f);
        real(absent_candidate.point, 0x3c, 100);
        threw = false;
        try { (void)absent_candidate.run(); } catch (const std::runtime_error&) { threw = true; }
        check(threw && get(absent_candidate.counter, 0) == 1 &&
              absent_candidate.candidate_reads == 1 && absent_candidate.flag_reads == 0,
              "unavailable candidate binding acquisition prefix differs");
        check(get(absent_candidate.accumulator, 0x18) ==
                  (group ? std::bit_cast<std::uint32_t>(0.5f) : 0u),
              "candidate token was consumed before or after the wrong aggregation prefix");
    }
}

void live_lazy_entry_flags_and_partial_writes() {
    LiveInputs first;
    first.missing_flags = true;
    check(first.run() == Outcome::FirstSelected && first.flag_reads == 0,
          "first publication consumed unused entry flags");
    LiveInputs rejected;
    set(rejected.point, 0x1c, 4);
    rejected.accumulator[6] = 1;
    rejected.missing_flags = true;
    check(rejected.run() == Outcome::Retained && rejected.flag_reads == 0 &&
          rejected.candidate_reads == 1,
          "early profile rejection consumed later candidate or entry inputs");

    for (bool policy : {false, true}) {
        LiveInputs tied;
        tied.candidate[0xc0] = 1;
        tied.accumulator[8] = policy ? 1 : 0;
        check(tied.run() == Outcome::Retained && tied.flag_reads == (policy ? 2u : 1u),
              "entry flags were cached across or consumed outside the two native sites");
    }
    LiveInputs absent_flags;
    absent_flags.candidate[0xc0] = 1;
    absent_flags.accumulator[8] = 1;
    absent_flags.missing_flags = true;
    real(absent_flags.point, 0x34, 0.5f);
    real(absent_flags.point, 0x3c, 100);
    const auto before = absent_flags.candidate;
    bool threw{};
    try { (void)absent_flags.run(); } catch (const std::runtime_error&) { threw = true; }
    check(threw && absent_flags.flag_reads == 1 && absent_flags.candidate == before &&
          get(absent_flags.counter, 0) == 1 && absent_flags.aggregate_at_flags == 0x3f000000u &&
          get(absent_flags.accumulator, 0x14) == 0x3f000000u &&
          get(absent_flags.accumulator, 0x10) == 0x42c80000u,
          "unavailable entry input did not preserve the completed aggregate prefix");
}

void live_accumulator_overlap_rereads() {
    LiveInputs active;
    active.accumulator_bytes = fc::CandidateResultAccumulatorView{active.candidate.data() + 0xac, 0x1c};
    set(active.candidate, 0xac, 0x30);
    set(active.point, 0x34, 0x3f800001u);
    check(active.run() == Outcome::Replaced && active.candidate[0xc0] == 1 && active.flag_reads == 1,
          "candidate active byte was cached before aliased aggregate publication");

    LiveInputs kind;
    kind.accumulator_bytes = fc::CandidateResultAccumulatorView{kind.point.data() + 8, 0x1c};
    set(kind.point, 8, 0x30);
    kind.point[0xf] = 1;
    real(kind.point, 0x34, 1);
    kind.candidate[0xc0] = 1;
    set(kind.candidate, 0x8c, 2);
    check(kind.run() == Outcome::Retained && get(kind.point, 0x1c) == 0x3f800000u &&
          kind.flag_reads == 0,
          "kind policy used its pre-aggregation value after an aliased store");

    LiveInputs metric;
    metric.accumulator_bytes = fc::CandidateResultAccumulatorView{metric.point.data() + 0x28, 0x1c};
    set(metric.point, 0x28, 0x30);
    metric.point[0x25] = 1;
    real(metric.point, 0x34, 5);
    real(metric.point, 0x3c, 20);
    metric.candidate[0xc0] = 1;
    set(metric.candidate, 0x98, 0x30);
    real(metric.candidate, 0xa4, 10);
    check(metric.run() == Outcome::Replaced && get(metric.point, 0x34) == 0x41a00000u,
          "numeric ranking reused the value cached before an aliased maximum store");
}

void copies_counter_and_untouched_fields() {
    Fixture f;
    f.counter = 0xffffffffu;
    f.candidate.fill(0x91);
    f.candidate[0xc0] = 0;
    f.candidate[0x138] = 0;
    for (std::size_t index = 0; index < f.point.size(); ++index)
        f.point[index] = static_cast<std::uint8_t>(index * 3 + 1);
    set(f.point, 0x1c, 2); // Bypass profile gates even for arbitrary other bytes.
    real(f.point, 0x34, 0.75f);
    real(f.point, 0x3c, 1234567.0f);
    real(f.accumulator, 0x18, 1);
    check(f.run() == Outcome::FirstSelected && f.counter == 0,
          "first selection or modulo32 counter increment differs");
    check(std::equal(f.point.begin(), f.point.end(), f.candidate.begin() + 0x70),
          "first selection did not preserve every point byte");
    check(f.candidate[0xc0] == 1 && f.profile.index_reads == 0,
          "first point publication or group23 profile bypass differs");
    for (std::size_t index = 0; index < f.candidate.size(); ++index) {
        if ((index >= 0x70 && index < 0xc0) || index == 0xc0 || index == 0x138) continue;
        check(f.candidate[index] == 0x91, "reducer changed unrelated candidate storage");
    }
    check(get(f.accumulator, 0x18) == 0x4610b102u,
          "weighted accumulation binary32 multiply/multiply/add order differs");
    check(get(f.accumulator, 0x14) == std::bit_cast<std::uint32_t>(0.75f) &&
          get(f.accumulator, 0x10) == std::bit_cast<std::uint32_t>(1234567.0f),
          "conditional accumulator maxima differ");

    Fixture replace;
    replace.active();
    replace.candidate[0xc0] = 2;
    replace.point[0x21] = 2;
    check(replace.run() == Outcome::Replaced && replace.candidate[0xc0] == 2,
          "replacement overwrote the existing nonzero active byte");
    check(std::equal(replace.point.begin(), replace.point.end(),
                     replace.candidate.begin() + 0x70), "replacement point copy is incomplete");
}

void unsupported_and_profile_timing() {
    for (std::uint32_t invalid : {16u,0x80000000u,0xffffffffu}) {
        Fixture f;
        f.counter = 10;
        f.accumulator[6] = 1;
        f.profile.index = invalid;
        const auto original_accumulator = f.accumulator;
        const auto original_candidate = f.candidate;
        check(f.run() == Outcome::UnsupportedProfileIndex,
              "terminal profile boundary became ordinary rejection");
        check(f.counter == 11 && f.profile.counter_during_read == 11 &&
              f.profile.index_reads == 1 && f.profile.flag_reads == 0,
              "counter/index/flags effect ordering differs at unsupported boundary");
        check(f.accumulator == original_accumulator && f.candidate == original_candidate,
              "unsupported profile changed accumulator or candidate");
    }
    for (unsigned branch = 0; branch < 4; ++branch) {
        Fixture f;
        f.active();
        f.profile.index = 16;
        f.accumulator[7] = 1;
        if (branch == 0) { set(f.point, 0x1c, 2); f.accumulator[6] = 1; }
        if (branch == 1) { f.candidate[0xc0] = 0; f.accumulator[6] = 0; }
        if (branch == 2) { set(f.candidate, 0x8c, 4); f.accumulator[6] = 1; }
        if (branch == 3) { set(f.candidate, 0x8c, 2); f.accumulator[6] = 0; f.accumulator[7] = 0; }
        check(f.run() != Outcome::UnsupportedProfileIndex && f.profile.index_reads == 0,
              "profile was queried on a native bypass branch");
    }
    Fixture queried;
    queried.accumulator[6] = 1;
    queried.profile.index = 15;
    queried.profile.flags = 8;
    check(queried.run() == Outcome::FirstSelected && queried.profile.flag_reads == 1 &&
          queried.profile.received_index == 15, "valid profile read ordering/index differs");
}

void initial_profile_gates() {
    struct Case { std::uint32_t kind, flags, rank; std::uint8_t point25, policy138; bool allowed; };
    const std::array cases{
        Case{4,0,0,0,0,false}, Case{4,8,0,0,1,true}, Case{1,0,3,1,0,false},
        Case{1,4,3,0,0,false}, Case{1,4,2,1,1,false}, Case{1,4,3,1,1,true},
        Case{1,4,0xffffffffu,1,0,true}, Case{2,0,0,0,1,true}, Case{3,0,0,0,1,true},
    };
    for (const auto& item : cases) {
        Fixture f;
        f.accumulator[6] = 1;
        f.profile.flags = item.flags;
        f.candidate[0x138] = item.policy138;
        set(f.point, 0x1c, item.kind);
        set(f.point, 0x28, item.rank);
        f.point[0x25] = item.point25;
        real(f.point, 0x34, 1);
        real(f.point, 0x3c, 100);
        check(f.run() == (item.allowed ? Outcome::FirstSelected : Outcome::Retained),
              "initial profile-kind/flag/rank gating differs");
        check(f.counter == 1 &&
              (item.allowed || get(f.accumulator, 0x18) == 0),
              "pre-aggregation rejection still aggregated a result");
    }
    Fixture old_group;
    old_group.active();
    old_group.accumulator[6] = 1;
    set(old_group.candidate, 0x8c, 2);
    set(old_group.candidate, 0xa0, 10);
    set(old_group.point, 0x1c, 1);
    set(old_group.point, 0x30, 8);
    real(old_group.point, 0x3c, 5);
    old_group.profile.flags = 8;
    check(old_group.run() == Outcome::Replaced,
          "active group23 incumbent did not permit native special-distance branch");
    Fixture signed_wrap;
    signed_wrap.active();
    signed_wrap.accumulator[6] = 1;
    signed_wrap.profile.flags = 8;
    set(signed_wrap.candidate, 0x8c, 2);
    set(signed_wrap.candidate, 0xa0, 0x80000000u);
    set(signed_wrap.point, 0x30, 0x7ffffffeu);
    set(signed_wrap.point, 0x1c, 1);
    real(signed_wrap.point, 0x3c, 5);
    check(signed_wrap.run() == Outcome::Replaced,
          "profile signed wrapped difference was widened or saturated");
}

void profile_priority_and_raw_flags() {
    for (std::uint32_t entry_flags : {0u,4u}) {
        Fixture f;
        f.active();
        f.accumulator[8] = 1;
        f.entry_flags = entry_flags;
        f.point[0x25] = 1;
        set(f.point, 0x28, 2);
        set(f.candidate, 0x98, 3);
        check(f.run() == (entry_flags == 0 ? Outcome::Replaced : Outcome::Retained),
              "entry-bit4 did not reverse flag/rank precedence");
    }
    Fixture raw;
    raw.active();
    raw.accumulator[8] = 1;
    raw.point[0x25] = 2;
    raw.candidate[0x95] = 1;
    check(raw.run() == Outcome::Replaced,
          "raw nonzero flag-byte inequality was collapsed to boolean equality");

    Fixture group;
    group.active();
    group.accumulator[7] = 2;
    set(group.point, 0x1c, 3);
    check(group.run() == Outcome::Replaced,
          "nonzero priority byte did not prefer group23 result");
    Fixture reverse;
    reverse.active();
    reverse.accumulator[7] = 1;
    set(reverse.candidate, 0x8c, 2);
    real(reverse.point, 0x3c, 100);
    set(reverse.point, 0x30, 2);
    check(reverse.run() == Outcome::Retained,
          "group23 priority was displaced by later float comparison");
    Fixture disabled;
    disabled.active();
    set(disabled.candidate, 0x8c, 2);
    set(disabled.point, 0x30, 2);
    real(disabled.point, 0x3c, 100);
    check(disabled.run() == Outcome::Replaced && disabled.profile.index_reads == 0,
          "zero priority still preferred group23 or queried profile");

    Fixture composite;
    composite.active();
    composite.point[0x23] = 2;
    composite.point[0x25] = 3;
    real(composite.point, 0x34, -100);
    check(composite.run() == Outcome::Replaced,
          "result composite priority did not precede numeric comparisons");

    for (unsigned policy = 0; policy < 4; ++policy) {
        Fixture f;
        f.active();
        set(f.candidate, 0x8c, 2);
        f.accumulator[7] = 1;
        f.profile.flags = 4;
        f.point[0x25] = 1;
        set(f.point, 0x1c, 1);
        set(f.point, 0x30, 2);
        set(f.point, 0x28, policy == 2 ? 3u : 2u);
        f.candidate[0x138] = policy == 0 ? 0 : 1;
        if (policy == 3) f.point[0x25] = 0;
        real(f.point, 0x3c, 10);
        check(f.run() == ((policy == 0 || policy == 2) ? Outcome::Replaced : Outcome::Retained),
              "profile-bit4 did not compute the native conditional group priority");
    }
    for (std::uint32_t old30 : {9u,10u}) {
        Fixture f;
        f.active();
        set(f.candidate, 0x8c, 2);
        set(f.candidate, 0xa0, old30);
        f.accumulator[7] = 1;
        f.profile.flags = 8;
        set(f.point, 0x1c, 1);
        set(f.point, 0x30, 8);
        real(f.point, 0x3c, 10);
        check(f.run() == (old30 == 10 ? Outcome::Replaced : Outcome::Retained),
              "profile-bit8 signed-distance branch did not clear group priority exactly above one");
    }
}

void gaps_integer_order_and_ties() {
    for (bool close_gap : {false,true}) {
        Fixture f;
        f.active();
        f.accumulator[5] = close_gap ? 1 : 0;
        set(f.point, 0x30, 1);
        real(f.point, 0x3c, 10);
        real(f.point, 0x34, -10);
        check(f.run() == (close_gap ? Outcome::Retained : Outcome::Replaced),
              "gap threshold did not select the native float comparison stage");
    }
    Fixture modular;
    modular.active();
    modular.accumulator[5] = 1;
    set(modular.candidate, 0xa0, 0xffffffffu);
    real(modular.point, 0x34, -10);
    real(modular.point, 0x3c, 10);
    check(modular.run() == Outcome::Retained,
          "gap magnitude did not use modulo32 subtraction across wrap");
    Fixture int_min;
    int_min.active();
    int_min.accumulator[5] = 1;
    set(int_min.point, 0x30, 0x80000000u);
    real(int_min.point, 0x3c, 10);
    check(int_min.run() == Outcome::Replaced,
          "INT_MIN gap became negative/small instead of unsigned magnitude");

    for (float delta : {5.0f,6.0f}) {
        Fixture f;
        f.active();
        real(f.point, 0x34, delta);
        set(f.point, 0x2c, 0xffffffffu);
        check(f.run() == (delta == 5 ? Outcome::Retained : Outcome::Replaced),
              "strict float difference threshold5 or signed integer tie-break differs");
    }
    for (std::uint32_t flags : {0u,4u}) {
        Fixture f;
        f.active();
        f.entry_flags = flags;
        set(f.point, 0x28, 4); set(f.candidate, 0x98, 3);
        set(f.point, 0x2c, 1); set(f.candidate, 0x9c, 2);
        check(f.run() == (flags == 0 ? Outcome::Retained : Outcome::Replaced),
              "entry-bit4 did not reverse signed integer tie-break fields");
    }
    Fixture flag21;
    flag21.active(); flag21.point[0x21] = 1;
    check(flag21.run() == Outcome::Replaced, "point+21 tie-break missing");
    Fixture flag22;
    flag22.active(); flag22.point[0x22] = 2;
    check(flag22.run() == Outcome::Replaced, "point+22 tie-break missing");
    Fixture last;
    last.active();
    real(last.point, 0x38, 1); real(last.point, 0x3c, 2);
    check(last.run() == Outcome::Replaced, "final float38/3C fallback differs");
}

void unordered_maxima_and_signed_zero() {
    Fixture zero;
    zero.active();
    zero.point[0x25] = 1;
    real(zero.point, 0x3c, -0.0f);
    check(zero.run() == Outcome::Retained && get(zero.accumulator, 0x10) == 0x80000000u &&
          get(zero.accumulator, 0xc) == 0,
          "MAXSS equality selection or ordered conditional maximum erased signed zero");

    Fixture nan_max;
    nan_max.active();
    set(nan_max.point, 0x3c, 0x7fc12345u);
    (void)nan_max.run();
    check(get(nan_max.accumulator, 0x10) == 0x7fc12345u,
          "MAXSS unordered selection did not choose second operand bits");

    Fixture old_nan;
    old_nan.active();
    set(old_nan.accumulator, 0x14, 0x7fc12345u);
    real(old_nan.accumulator, 0x10, 9);
    real(old_nan.point, 0x34, 10);
    (void)old_nan.run();
    check(get(old_nan.accumulator, 0x14) == 0x7fc12345u &&
          get(old_nan.accumulator, 0x10) == std::bit_cast<std::uint32_t>(9.0f),
          "unordered float34 comparison incorrectly updated maxima");

    Fixture nan_delta;
    nan_delta.active();
    set(nan_delta.point, 0x34, 0x7fc12345u);
    nan_delta.point[0x21] = 1;
    check(nan_delta.run() == Outcome::Replaced,
          "UCOMISS unordered delta was treated as JNE instead of continuing ties");
    Fixture nan_tail;
    nan_tail.active();
    set(nan_tail.candidate, 0xa8, 0x7fc12345u);
    real(nan_tail.point, 0x3c, 1);
    check(nan_tail.run() == Outcome::Replaced,
          "unordered final float38 comparison did not reach float3C fallback");

    Fixture aggregate;
    aggregate.active();
    aggregate.point[0x25] = 1;
    real(aggregate.point, 0x3c, 0.3f);
    real(aggregate.point, 0x34, 0.7f);
    real(aggregate.candidate, 0xa4, 0.7f);
    real(aggregate.candidate, 0xa8, 1);
    real(aggregate.accumulator, 0x18, 0.1f);
    const auto old_candidate = aggregate.candidate;
    check(aggregate.run() == Outcome::Retained && aggregate.candidate == old_candidate &&
          get(aggregate.accumulator, 0x18) == 0x3dd119ceu &&
          get(aggregate.accumulator, 0xc) == std::bit_cast<std::uint32_t>(0.3f),
          "retained result failed to aggregate before final selection or changed incumbent storage");
}

} // namespace

int main() {
    try {
        check(std::fegetround() == FE_TONEAREST, "fixture requires nearest/even FP mode");
        check((_mm_getcsr() & 0xFFC0u) == 0x1F80u,
              "fixture requires masked SSE exceptions and gradual underflow");
        copies_counter_and_untouched_fields();
        unsupported_and_profile_timing();
        initial_profile_gates();
        profile_priority_and_raw_flags();
        gaps_integer_order_and_ties();
        unordered_maxima_and_signed_zero();
        live_context_aliases_and_acquisition_order();
        live_lazy_entry_flags_and_partial_writes();
        live_accumulator_overlap_rereads();
        std::cout << "candidate result reduction authored checks: " << checks << '\n';
        return 0;
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return 1;
    }
}
