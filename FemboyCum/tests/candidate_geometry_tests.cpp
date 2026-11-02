#include "fc/candidate_geometry.hpp"

#include <array>
#include <bit>
#include <cfenv>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <xmmintrin.h>

namespace {

unsigned checks{};
void check(bool value, const char* message) {
    ++checks;
    if (!value) throw std::runtime_error(message);
}
std::uint32_t bits(float value) { return std::bit_cast<std::uint32_t>(value); }
std::uint32_t word(const fc::CandidateGeometryRecord& record, std::size_t offset) {
    return static_cast<std::uint32_t>(record[offset]) |
           (static_cast<std::uint32_t>(record[offset + 1]) << 8) |
           (static_cast<std::uint32_t>(record[offset + 2]) << 16) |
           (static_cast<std::uint32_t>(record[offset + 3]) << 24);
}
float field(const fc::CandidateGeometryRecord& record, std::size_t offset) {
    return std::bit_cast<float>(word(record, offset));
}
bool close(float first, float second) { return std::fabs(first - second) < 0.0001f; }

enum class Operation { Atan2, Fmod, Sqrt };
struct Call {
    Operation operation{};
    double first{};
    double second{};
    std::uint32_t distance_before{};
    std::uint32_t metric_before{};
};

// Authored ordinary-data math fixture, not a production native-CRT adapter.
class Math final : public fc::CandidateGeometryMath {
public:
    std::array<Call, 32> calls{};
    std::size_t count{};
    std::size_t atan_count{};
    std::size_t fmod_count{};
    bool overflow{};
    bool scripted_atan{};
    bool scripted_fmod{};
    std::array<double, 2> atan_results{};
    std::array<double, 2> fmod_results{};
    const fc::CandidateGeometryRecord* record{};

    double atan2_value(double y, double x) noexcept override {
        note(Operation::Atan2, y, x);
        const auto index = atan_count++;
        return scripted_atan && index < atan_results.size()
            ? atan_results[index] : std::atan2(y, x);
    }
    double fmod_value(double value, double modulus) noexcept override {
        note(Operation::Fmod, value, modulus);
        const auto index = fmod_count++;
        return scripted_fmod && index < fmod_results.size()
            ? fmod_results[index] : std::fmod(value, modulus);
    }
    float sqrt_value(float value) noexcept override {
        note(Operation::Sqrt, value, 0);
        return std::sqrt(value);
    }
private:
    void note(Operation operation, double first, double second) noexcept {
        if (count == calls.size()) { overflow = true; return; }
        auto& call = calls[count++];
        call = {operation, first, second,
                record ? word(*record, 0xd0) : 0,
                record ? word(*record, 0xd4) : 0};
    }
};

fc::CandidateGeometryRecord sentinel_record() {
    fc::CandidateGeometryRecord record;
    record.fill(0xa7);
    return record;
}

void field_projection_and_effect_order() {
    auto record = sentinel_record();
    Math math;
    math.record = &record;
    const fc::CandidateGeometryEntry entry{
        0x87654321u, {10,20,30}, {-2,-4,-6}, {4,8,10}, 0x80,
    };
    fc::populate_candidate_geometry_prefix(record, entry, {8,18,32}, {}, math);
    check(word(record, 4) == entry.address, "entry address token projection differs");
    check(field(record, 8) == 11 && field(record, 0xc) == 22 && field(record, 0x10) == 32,
          "midpoint translation differs");
    check(field(record, 0xd0) == 5 && close(field(record, 0xd4), 53.1301f),
          "distance or angular metric differs for authored ordinary data");
    check(word(record, 0xd8) == 4, "masked native mode did not become four");
    for (std::size_t index = 0; index < record.size(); ++index) {
        const bool touched = (index >= 4 && index < 0x14) ||
                             (index >= 0xd0 && index < 0xdc);
        if (!touched) check(record[index] == 0xa7, "geometry prefix modified an unrelated field");
    }
    const std::array expected{
        Operation::Sqrt, Operation::Atan2, Operation::Sqrt, Operation::Atan2,
        Operation::Fmod, Operation::Fmod, Operation::Sqrt,
    };
    check(!math.overflow && math.count == expected.size(), "math effect count differs");
    for (std::size_t index = 0; index < expected.size(); ++index)
        check(math.calls[index].operation == expected[index], "math effect ordering differs");
    check(math.calls[0].first == 25 && math.calls[0].distance_before == 0xa7a7a7a7u,
          "distance was written before its square-root result");
    check(math.calls[1].distance_before == bits(5) &&
          math.calls[6].metric_before == 0xa7a7a7a7u,
          "record fields were not projected in native stage order");
    check(math.calls[1].first == static_cast<double>(std::bit_cast<float>(0x3f4ccccdu)) &&
          math.calls[1].second == static_cast<double>(std::bit_cast<float>(0x3f19999au)),
          "direction reciprocal/multiplication did not round to binary32");
    check(math.calls[3].first == 0 && std::signbit(math.calls[3].first),
          "native sign-bit negation did not pass negative zero to atan2");
}

void vertical_zero_and_small_direction() {
    for (float z : {0.0f, -0.0f, 1.0f, -1.0f}) {
        Math math;
        const auto angles = fc::candidate_direction_angles({-0.0f,0,z}, math);
        check(angles.x == (z > 0 ? 270 : 90) && angles.y == 0 && angles.z == 0,
              "vertical direction or zero-vector native quirk differs");
        check(math.count == 0, "vertical direction unexpectedly invoked transcendental effects");
        auto record = sentinel_record();
        const fc::CandidateGeometryEntry entry{1, {0,0,z}, {}, {}, 0};
        fc::populate_candidate_geometry_prefix(record, entry, {}, {}, math);
        check(field(record, 0xd0) == std::fabs(z) && field(record, 0xd4) == 89,
              "zero/vertical prefix did not preserve native metric89");
    }
    Math small;
    auto record = sentinel_record();
    fc::populate_candidate_geometry_prefix(record, {1,{0.25f,0.5f,0},{},{},0}, {}, {}, small);
    check(small.calls[1].operation == Operation::Atan2 &&
          small.calls[1].first == 0.5 && small.calls[1].second == 0.25,
          "subunit direction was normalized despite native distance>1 threshold");
    Math unordered;
    const auto angles = fc::candidate_direction_angles(
        {0,0,std::numeric_limits<float>::quiet_NaN()}, unordered);
    check(angles.x == 270 && unordered.count == 0,
          "selected unordered vertical comparison did not follow UCOMISS/SETB");
}

void wrap_clamp_and_difference_checks() {
    Math math;
    const auto metric = fc::candidate_angle_metric({}, {120,190,999}, math);
    check(close(metric, std::sqrt(36821.0f)) && math.calls[2].first == 36821,
          "yaw wrap or pitch clamp arithmetic differs");
    check(math.calls[0].operation == Operation::Fmod && math.calls[0].first == 190 &&
          math.calls[1].first == 120 && math.calls[0].second == 360,
          "metric did not wrap yaw before pitch with double modulus360");
    Math turns;
    const auto reduced = fc::candidate_angle_metric({720,-720,1}, {-10,10,-123}, turns);
    check(close(reduced, std::sqrt(200.0f)) && turns.calls[2].first == 200,
          "multiple turns or ignored roll changed the metric");
    for (float yaw : {180.0f,-180.0f}) {
        Math boundary;
        check(fc::candidate_angle_metric({}, {0,yaw,0}, boundary) == 180,
              "inclusive wrap boundary differs");
    }
    Math zero;
    (void)fc::candidate_angle_metric({}, {-0.0f,-0.0f,0}, zero);
    check(std::signbit(zero.calls[0].first) && std::signbit(zero.calls[1].first),
          "signed zero was erased before fmod");
    Math nonfinite;
    const auto result = fc::candidate_angle_metric({}, {
        std::numeric_limits<float>::infinity(),
        std::numeric_limits<float>::quiet_NaN(), 0}, nonfinite);
    check(result == 0 && nonfinite.calls[0].first == 0 && nonfinite.calls[1].first == 0,
          "observed nonfinite-difference classification did not select zero");
}

void binary32_boundaries_and_modes() {
    Math order;
    auto record = sentinel_record();
    fc::populate_candidate_geometry_prefix(record, {1,{4096,1,1},{},{},0}, {}, {}, order);
    check(bits(static_cast<float>(order.calls[0].first)) == 0x4b800001u,
          "native (dy squared + dz squared) + dx squared grouping was changed");

    Math cast;
    cast.scripted_atan = true;
    cast.atan_results = {1.0000000596055543, -0.50000002980277715};
    (void)fc::candidate_direction_angles({3,4,1}, cast);
    check(cast.count == 3, "scripted angle fixture effect count differs");
    Math angle_cast;
    angle_cast.scripted_atan = true;
    angle_cast.atan_results = cast.atan_results;
    const auto angles = fc::candidate_direction_angles({3,4,1}, angle_cast);
    check(bits(angles.y) == 0x42652ee2u && bits(angles.x) == 0x43a5ad12u,
          "atan2 return was not narrowed before float degree multiplication/wrap");

    Math fmod_cast;
    fmod_cast.scripted_fmod = true;
    fmod_cast.fmod_results = {180.00000763032585, -100.0};
    (void)fc::candidate_angle_metric({}, {1,1,0}, fmod_cast);
    check(bits(static_cast<float>(fmod_cast.calls[2].first)) == 0x471d80feu,
          "fmod result was not narrowed before wrap, clamp and binary32 sum");

    for (std::uint32_t flags : {0u,1u,0x80u,0x81u,0xfffffffeu,0xffffffffu}) {
        Math mode;
        fc::populate_candidate_geometry_prefix(record, {1,{},{},{},flags}, {}, {}, mode);
        check(word(record, 0xd8) == ((flags == 0x80u || flags == 0xfffffffeu) ? 4u : 3u),
              "native 0x81 mode mask was replaced with a single-bit check");
    }
    Math midpoint;
    fc::populate_candidate_geometry_prefix(record,
        {1,{1,0,0},{16777216.0f,0,0},{-16777215.0f,0,0},0}, {}, {}, midpoint);
    check(field(record, 8) == 1.5f, "midpoint addition/multiplication order differs");
}

} // namespace

int main() {
    try {
        check(std::fegetround() == FE_TONEAREST, "fixture requires supported nearest/even FP mode");
        check((_mm_getcsr() & 0xFFC0u) == 0x1F80u,
              "fixture requires masked SSE exceptions and gradual underflow without DAZ/FTZ");
        field_projection_and_effect_order();
        vertical_zero_and_small_direction();
        wrap_clamp_and_difference_checks();
        binary32_boundaries_and_modes();
        std::cout << "candidate geometry prefix authored checks: " << checks << '\n';
        return 0;
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return 1;
    }
}
