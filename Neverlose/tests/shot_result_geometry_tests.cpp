#include "fc/shot_result_geometry.hpp"

#include <array>
#include <bit>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <xmmintrin.h>

namespace {

unsigned checks{};
using V = fc::ShotResultGeometryVector3;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
    ++checks;
}

struct SupportedControls {
    unsigned saved{_mm_getcsr()};
    unsigned controls{(saved | 0x1F80u) & ~(0x6000u | 0x8000u | 0x40u | 0x3Fu)};
    SupportedControls() { _mm_setcsr(controls); }
    ~SupportedControls() { _mm_setcsr(saved); }
};

bool predicate(const V& point, const V& first, const V& last) {
    const auto before = _mm_getcsr() & ~0x3Fu;
    const bool result = fc::shot_result_geometry_predicate(point, first, last);
    check((_mm_getcsr() & ~0x3Fu) == before, "predicate changed FP controls");
    return result;
}

void geometry_and_strict_boundaries() {
    // Reassociating the native squared lengths/dot product changes this result
    // across the strict distance-one boundary (to approximately 0.99999857).
    const V rounding_point{std::bit_cast<float>(0x41FBBA66u),
                           std::bit_cast<float>(0x44DEC858u),
                           std::bit_cast<float>(0x44BF627Cu)};
    const V rounding_last{std::bit_cast<float>(0xC2F51884u),
                          std::bit_cast<float>(0xC5D23B07u),
                          std::bit_cast<float>(0xC5B49A82u)};
    check(predicate(rounding_point, {}, rounding_last),
          "native binary32 grouping crossed the strict distance-one boundary");
    const V first{};
    const V last{-8192.0f, 0.0f, 0.0f}; // Exact scaled length4096 in this axis fixture.
    check(predicate({2, 2, 0}, first, last), "inside interval with distance2 was rejected");
    check(!predicate({2, 0, 0}, first, last), "point on direction was accepted");
    check(!predicate({2, 1, 0}, first, last), "strict distance-one boundary was accepted");
    check(predicate({2, std::bit_cast<float>(0x3F800001u), 0}, first, last),
          "next binary32 distance above one was rejected");
    check(!predicate({2, 0.5f, 0}, first, last), "distance below one was accepted");
    check(predicate({0, 3, 4}, first, last), "first endpoint projection was excluded");
    check(predicate({4096, 2, 0}, first, last), "last endpoint projection was excluded");
    check(!predicate({std::bit_cast<float>(0x45800001u), 2, 0}, first, last),
          "projection beyond scaled endpoint was accepted");
    check(!predicate({-2, 2, 0}, first, last), "negative outside distance was accepted");
    check(!predicate({5000, 2, 0}, first, last), "positive outside distance was accepted");

    // Direction is A-B. Reversing the supplied impacts changes its supported side.
    check(predicate({-2, 2, 0}, first, {8192, 0, 0}), "reversed direction lost its valid side");
    check(!predicate({2, 2, 0}, first, {8192, 0, 0}), "direction was silently changed to B-A");
    check(predicate({12, -18, 30}, {10, -20, 30}, {-8182, -20, 30}),
          "translation changed exact axis geometry");

    const std::array radii{0.0f, 0.5f, 1.0f, std::bit_cast<float>(0x3F800001u), 2.0f, 100.0f};
    for (const float x : {0.0f, 2.0f, 1024.0f, 4096.0f})
        for (const float y : radii)
            check(predicate({x, y, 0}, first, last) == (y > 1.0f),
                  "axis radius/endpoint grid differs from strict geometric condition");
}

void all_coordinates() {
    constexpr std::array permutations{
        std::array{0u, 1u, 2u}, std::array{0u, 2u, 1u},
        std::array{1u, 0u, 2u}, std::array{1u, 2u, 0u},
        std::array{2u, 0u, 1u}, std::array{2u, 1u, 0u},
    };
    for (const auto& order : permutations) {
        const auto permute = [&order](V value) {
            const std::array coordinates{value.x, value.y, value.z};
            return V{coordinates[order[0]], coordinates[order[1]], coordinates[order[2]]};
        };
        const auto last = permute({-8192, 0, 0});
        check(predicate(permute({2, 2, 0}), {}, last), "coordinate permutation lost an interior point");
        check(!predicate(permute({-2, 2, 0}), {}, last), "coordinate permutation lost the outside sign");
        check(!predicate(permute({2, 0, 0}), {}, last), "coordinate permutation accepted a collinear point");
    }
    check(predicate({2, 2, 2}, {}, {-8192, -8192, 0}), "mixed xy direction lost perpendicular z distance");
    check(!predicate({2, 2, 0}, {}, {-8192, -8192, 0}), "mixed xy direction accepted a collinear point");
    check(predicate({2, 2, -4}, {}, {-8192, -8192, -8192}), "mixed xyz dot-product cancellation differs");
}

void degenerate_and_overflow_paths() {
    // Native zero scaled direction uses denominator1 and still measures to A.
    check(predicate({0, 2, 0}, {}, {}), "coincident impacts were replaced with a false shortcut");
    check(!predicate({0, 1, 0}, {}, {}), "coincident impacts lost the strict distance boundary");
    check(predicate({4, 5, 3}, {4, 3, 3}, {4, 3, 3}), "translated degenerate case differs");
    check(!predicate({}, {}, {}), "all-zero geometry was accepted");

    const float tiny = std::bit_cast<float>(1u);
    check(predicate({0, 2, 0}, {}, {-tiny, 0, 0}), "gradual-underflow perpendicular case differs");
    check(!predicate({1, 2, 0}, {}, {-tiny, 0, 0}),
          "underflowed scaled length was normalized as an ordinary direction");
    const float maximum = std::numeric_limits<float>::max();
    // Finite D can overflow its squared length to infinity: scale becomes0,
    // so this follows the same zero-direction path rather than rejecting input.
    check(predicate({0, 2, 0}, {}, {-maximum, 0, 0}), "overflow-to-zero scale was preemptively rejected");
    check(!predicate({maximum, 2, 0}, {maximum, 0, 0}, {-maximum, 0, 0}),
          "infinite difference multiplied by zero was treated as a valid direction");
    check(!predicate({0, maximum, 0}, {}, {-8192, 0, 0}), "infinite selected distance was accepted");
}

void unordered_and_input_preservation() {
    const std::array exceptional_bits{0x7FC12345u, 0xFFC54321u, 0x7F800001u, 0x7F800000u, 0xFF800000u};
    for (const auto bits : exceptional_bits) {
        const float special = std::bit_cast<float>(bits);
        for (unsigned input = 0; input < 3; ++input) {
            for (unsigned coordinate = 0; coordinate < 3; ++coordinate) {
                std::array<V, 3> values{{{2, 2, 0}, {}, {-8192, 0, 0}}};
                auto& value = values[input];
                if (coordinate == 0) value.x = special;
                else if (coordinate == 1) value.y = special;
                else value.z = special;
                const auto original = std::bit_cast<std::array<std::uint32_t, 9>>(values);
                check(!predicate(values[0], values[1], values[2]), "unordered/infinite input produced a true predicate");
                check(std::bit_cast<std::array<std::uint32_t, 9>>(values) == original,
                      "predicate modified input bits");
            }
        }
    }
    check(predicate({-0.0f, -2.0f, -0.0f}, {-0.0f, 0.0f, -0.0f}, {-8192, -0.0f, 0.0f}),
          "signed zero changed supported perpendicular geometry");
}

} // namespace

int main() {
    SupportedControls controls;
    try {
        geometry_and_strict_boundaries();
        all_coordinates();
        degenerate_and_overflow_paths();
        unordered_and_input_preservation();
        std::cout << "shot result geometry: " << checks << " checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "shot result geometry failure: " << error.what() << '\n';
        return 1;
    }
}
