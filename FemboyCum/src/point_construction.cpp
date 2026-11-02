#include "fc/point_construction.hpp"

#include <bit>
#include <cstddef>
#include <cstring>
#include <emmintrin.h>

namespace fc {
namespace {
template<class T> std::uint32_t word(const T& a, std::size_t offset) {
    if (offset > a.size() || a.size() - offset < 4)
        throw UnsupportedPointConstructionPath("point-construction DWORD is unavailable");
    return static_cast<std::uint32_t>(a[offset]) | (static_cast<std::uint32_t>(a[offset + 1]) << 8) |
        (static_cast<std::uint32_t>(a[offset + 2]) << 16) | (static_cast<std::uint32_t>(a[offset + 3]) << 24);
}
template<class T> void store(T& a, std::size_t offset, std::uint32_t value) noexcept {
    for (unsigned i = 0; i != 4; ++i) a[offset + i] = static_cast<std::uint8_t>(value >> (8 * i));
}
std::int32_t signed_bits(std::uint32_t x) noexcept { return std::bit_cast<std::int32_t>(x); }
std::uint32_t raw(std::int32_t x) noexcept { return std::bit_cast<std::uint32_t>(x); }
__m128 scalar(std::uint32_t x) noexcept { return _mm_castsi128_ps(_mm_cvtsi32_si128(signed_bits(x))); }
__m128 pair(std::uint32_t x, std::uint32_t y) noexcept {
    return _mm_castsi128_ps(_mm_set_epi32(0, 0, signed_bits(y), signed_bits(x)));
}
std::uint32_t low(__m128 x) noexcept { return raw(_mm_cvtsi128_si32(_mm_castps_si128(x))); }
std::uint32_t returned_bits(__m128 x) noexcept {
    auto value=low(x);
    if((value&0x7F800000u)==0x7F800000u&&(value&0x007FFFFFu)!=0)value|=0x00400000u;
    return value;
}
PointScalarBits2 low_pair(__m128 x) noexcept { return {low(x), low(_mm_shuffle_ps(x, x, 0x55))}; }
bool ge(__m128 a, __m128 b) noexcept { return (_mm_movemask_ps(_mm_cmpge_ss(a, b)) & 1) != 0; }
double widened(__m128 x) noexcept { return _mm_cvtsd_f64(_mm_cvtss_sd(_mm_setzero_pd(), x)); }
std::uint32_t sar4(std::uint32_t x) noexcept { return (x >> 4) | ((x & 0x80000000u) != 0 ? 0xF0000000u : 0); }
void initialize(CandidatePointResult& point) noexcept {
    for (std::size_t base : {0x20u, 0x10u, 0u})
        for (std::size_t i = 0; i != 16; ++i) point[base + i] = 0;
    store(point, 0x2C, 0xFFFFFFFFu); store(point, 0x30, 0x7FFFFFFFu);
    store(point, 0x34, 0xBF800000u); store(point, 0x38, 0xBF800000u);
    store(point, 0x3C, 0xBF800000u);
    for (std::size_t i = 0x40; i != 0x50; ++i) point[i] = 0;
}
PointScalarToken emplace(PointConstructionVector& vector, PointConstructionEffects& effects) {
    const auto old_begin = vector.begin;
    const auto position = vector.end;
    const auto new_size = sar4(position - old_begin) * 0xCCCCCCCDu + 1u;
    const auto old_capacity = sar4(vector.capacity - old_begin) * 0xCCCCCCCDu;
    const auto half = old_capacity >> 1;
    auto capacity = old_capacity + half;
    if (capacity <= new_size) capacity = new_size;
    if (old_capacity > 0x03333333u - half) capacity = 0x03333333u;
    if (capacity >= 0x03333334u)
        throw UnsupportedPointConstructionPath("native vector length failure");
    const auto allocation_bytes = capacity * 80u;
    PointScalarToken allocation;
    if (capacity >= 0x34u) {
        if (capacity >= 0x03333333u)
            throw UnsupportedPointConstructionPath("native aligned vector length failure");
        const auto unaligned = effects.allocate_41da7b7c(allocation_bytes + 0x23u);
        allocation = (unaligned + 0x23u) & 0xFFFFFFE0u;
        effects.write_word(allocation, 0xFFFFFFFCu, unaligned);
    } else allocation = capacity == 0 ? 0u : effects.allocate_41da7b7c(allocation_bytes);
    const auto offset = sar4(position - old_begin) * 0xCCCCCCCDu * 80u;
    const auto slot = allocation + offset;
    initialize(effects.point_slot(slot));
    if (vector.end != position) {
        const auto begin = vector.begin;
        effects.copy_4200c9a0(allocation, begin, position - begin);
        const auto suffix = vector.end - position;
        effects.copy_4200c9a0(slot + 80u, position, suffix);
    } else {
        const auto begin = vector.begin;
        effects.copy_4200c9a0(allocation, begin, position - begin);
    }
    const auto begin = vector.begin;
    if (begin != 0) {
        auto bytes = vector.capacity - begin;
        auto disposed = begin;
        if (bytes >= 0x1000u) {
            const auto unaligned = effects.read_word(begin, 0xFFFFFFFCu);
            if (begin - 4u - unaligned >= 0x20u)
                throw UnsupportedPointConstructionPath("native aligned allocation header failure");
            bytes += 0x23u; disposed = unaligned;
        }
        effects.dispose_41da7be5(disposed, bytes);
    }
    vector.begin = allocation;
    vector.end = allocation + new_size * 80u;
    vector.capacity = allocation + capacity * 80u;
    return slot;
}
struct Center { __m128 xy; __m128 z; };
Center midpoint(const PointRayPrimitive& primitive) {
    auto z = _mm_add_ss(scalar(word(primitive, 0x38)), scalar(word(primitive, 0x44)));
    z = _mm_mul_ss(z, scalar(0x3F000000u));
    auto xy = _mm_add_ps(pair(word(primitive, 0x30), word(primitive, 0x34)),
        pair(word(primitive, 0x3C), word(primitive, 0x40)));
    xy = _mm_mul_ps(xy, pair(0x3F000000u, 0x3F000000u));
    return {xy, z};
}
void store_center(const PointRayPrimitive& primitive, PointConstructionVector& vector,
    const Center& center, PointConstructionEffects& effects) {
    const auto address = append_point_default_ordinary(vector, effects);
    auto& point = effects.point_slot(address);
    store(point, 0x18, word(primitive, 0x4C));
    const auto xy = low_pair(center.xy); store(point, 0, xy[0]); store(point, 4, xy[1]);
    store(point, 8, low(center.z)); point[0x21] = 1;
}
std::uint32_t profile_flags(const PointRayPrimitive& primitive, std::uint32_t& selector,
    PointConstructionEffects& effects) {
    const auto profile = effects.profile_object();
    const auto nested = effects.read_word(profile, 0x5D64);
    const auto index = effects.read_word(nested, 0x2CC);
    if (index >= 16u) throw UnsupportedPointConstructionPath("native profile index failure");
    selector = word(primitive, 0x4C);
    if (selector > 18u) return 0;
    const auto base = index * 0xA30u;
    const auto choice = effects.read_byte(profile, base + 0x6064u);
    return effects.read_word(profile, base + 0x605Cu + static_cast<std::uint32_t>(choice) * 4u);
}
std::uint32_t selector_mask(std::uint32_t selector) noexcept {
    switch (selector) {
    case 0: return 1; case 3: return 4; case 4: case 5: case 6: return 2;
    case 7: case 8: case 9: case 10: return 0x10; case 11: case 12: return 0x20;
    case 15: case 16: case 17: case 18: return 8; default: return 0;
    }
}
std::uint32_t candidate_cap(const CandidateResultRecord& candidate, PointConstructionEffects& effects) {
    const auto entry = word(candidate, 4);
    if (effects.read_byte(entry, 0xA5) != 0) return 0x3F4CCCCDu;
    const auto alternate = (effects.read_byte(entry, 0x80) & 1u) == 0;
    const auto multiplier = scalar(alternate ? 0x3DCCCCC8u : 0x3E199998u);
    const auto base = scalar(alternate ? 0x3F666666u : 0x3F733333u);
    return low(_mm_sub_ss(base, _mm_mul_ss(multiplier, scalar(effects.read_word(entry, 0x5C)))));
}
__m128 distance(const Center& center, std::span<const std::uint8_t> reference) {
    auto x = _mm_sub_ss(scalar(low(center.xy)), scalar(word(reference, 0)));
    x = _mm_mul_ss(x, x);
    const auto yz = pair(low(_mm_shuffle_ps(center.xy, center.xy, 0x55)), low(center.z));
    auto squared = _mm_sub_ps(yz, pair(word(reference, 4), word(reference, 8)));
    squared = _mm_mul_ps(squared, squared);
    x = _mm_add_ss(x, squared);
    x = _mm_add_ss(_mm_shuffle_ps(squared, squared, 0x55), x);
    return _mm_sqrt_ss(x);
}
__m128 scale_expression(const Center& center, std::span<const std::uint8_t> reference,
    __m128 radius, __m128 angular, PointConstructionEffects& effects) {
    const auto length = distance(center, reference);
    auto argument = _mm_mul_ss(scalar(0x3F7FFFFFu), angular);
    argument = _mm_add_ss(argument, scalar(0xBFC90FDBu));
    const auto first = effects.math_420338d0_return_bits(widened(argument));
    const auto second = effects.math_420338d0_return_bits(widened(angular));
    auto quotient = _mm_mul_ss(length, scalar(second));
    quotient = _mm_div_ss(quotient, scalar(first));
    quotient = _mm_add_ss(quotient, radius);
    return _mm_div_ss(quotient, radius);
}
__m128 cap_clamp(__m128 value, __m128 cap) noexcept {
    const auto lower = _mm_max_ss(_mm_setzero_ps(), value);
    const auto mask = _mm_cmplt_ss(cap, value);
    return _mm_or_ps(_mm_and_ps(mask, cap), _mm_andnot_ps(mask, lower));
}

__m128 constant4(std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t d) noexcept {
    return _mm_castsi128_ps(_mm_set_epi32(signed_bits(d),signed_bits(c),signed_bits(b),signed_bits(a)));
}
using ConstructionSpill=std::array<std::uint8_t,0x180>;
__m128 spill_scalar(const ConstructionSpill& s,std::size_t o) { return scalar(word(s,o)); }
__m128 spill_pair(const ConstructionSpill& s,std::size_t o) { return pair(word(s,o),word(s,o+4)); }
__m128 spill_vector(const ConstructionSpill& s,std::size_t o) noexcept {
    __m128 result;std::memcpy(&result,s.data()+o,sizeof(result));return result;
}
void spill_store(ConstructionSpill& s,std::size_t o,__m128 value,std::size_t count) noexcept {
    std::memcpy(s.data()+o,&value,count);
}
struct BoundaryCandidates { std::array<PointScalarBits3,6> positions;std::uint32_t count; };
// Literal packed construction of the two normalized axes and four/six search
// candidates. Individual shuffles, refinements and rounding steps stay separate.
// Spill is authored temporary storage; no native stack layout/ABI is supplied.
BoundaryCandidates capsule_boundaries(const PointRayPrimitive& primitive,const Center& center,
    std::span<const std::uint8_t> reference,std::uint32_t scale,std::uint8_t option) {
    ConstructionSpill spill{};
    spill_store(spill,0x24,center.xy,16);spill_store(spill,0x34,center.z,16);
    store(spill,0x74,scale);
    __m128 lane0{},lane1{},lane2{},lane3{},lane4{},lane5{},lane6{},lane7{};
    lane1=scalar(word(primitive,0x3C));
    lane0=spill_vector(spill,0x24);
    lane1=_mm_movelh_ps(lane1,lane0);
    lane1=_mm_shuffle_ps(lane1,lane0,0xe2);
    lane4=lane0;
    lane0=scalar(word(reference,0x0));
    lane2=scalar(word(reference,0x4));
    lane3=scalar(word(primitive,0x30));
    lane0=_mm_unpacklo_ps(lane0,lane3);
    lane1=_mm_sub_ps(lane1,lane0);
    lane3=scalar(word(primitive,0x34));
    lane0=scalar(word(primitive,0x44));
    lane4=_mm_move_ss(lane4,lane0);
    lane0=scalar(word(primitive,0x38));
    lane0=_mm_unpacklo_ps(lane0,lane2);
    lane4=_mm_sub_ps(lane4,lane0);
    lane2=scalar(word(primitive,0x40));
    lane0=spill_vector(spill,0x34);
    lane0=_mm_unpacklo_ps(lane0,lane2);
    lane2=scalar(word(reference,0x8));
    lane2=_mm_unpacklo_ps(lane2,lane3);
    lane0=_mm_sub_ps(lane0,lane2);
    lane2=lane1;
    lane2=_mm_mul_ps(lane2,lane1);
    lane5=lane0;
    lane5=_mm_mul_ps(lane5,lane0);
    lane3=lane4;
    lane3=_mm_mul_ps(lane3,lane4);
    lane3=_mm_shuffle_ps(lane3,lane3,0xe1);
    lane3=_mm_add_ps(lane3,lane5);
    lane3=_mm_add_ps(lane3,lane2);
    lane2=_mm_rsqrt_ps(lane3);
    lane5=lane3;
    lane5=_mm_mul_ps(lane5,lane2);
    lane6=constant4(0xBF000000u,0xBF000000u,0xBF000000u,0xBF000000u);
    lane6=_mm_mul_ps(lane6,lane5);
    lane5=_mm_mul_ps(lane5,lane2);
    lane5=_mm_add_ps(lane5,constant4(0xC0400000u,0xC0400000u,0xC0400000u,0xC0400000u));
    lane5=_mm_mul_ps(lane5,lane6);
    lane3=_mm_and_ps(lane3,constant4(0x7FFFFFFFu,0x7FFFFFFFu,0x7FFFFFFFu,0x7FFFFFFFu));
    lane2=constant4(0x00800000u,0x00800000u,0x00800000u,0x00800000u);
    lane2=_mm_cmple_ps(lane2,lane3);
    lane2=_mm_and_ps(lane2,lane5);
    spill_store(spill,0x14,lane2,16);
    lane5=constant4(0x34000000u,0x34000000u,0x00000000u,0x00000000u);
    lane5=_mm_add_ps(lane5,lane2);
    lane6=_mm_rcp_ps(lane5);
    lane5=_mm_mul_ps(lane5,lane6);
    lane3=constant4(0x3F800000u,0x3F800000u,0x00000000u,0x00000000u);
    lane3=_mm_sub_ps(lane3,lane5);
    lane3=_mm_mul_ps(lane3,lane6);
    lane3=_mm_add_ps(lane3,lane6);
    lane1=_mm_mul_ps(lane1,lane3);
    lane0=_mm_mul_ps(lane0,lane3);
    lane3=_mm_shuffle_ps(lane3,lane3,0xe1);
    lane3=_mm_mul_ps(lane3,lane4);
    lane5=lane0;
    lane5=_mm_shuffle_ps(lane5,lane0,0x55);
    lane5=_mm_mul_ss(lane5,lane0);
    lane2=lane3;
    lane2=_mm_shuffle_ps(lane2,lane3,0x55);
    lane4=lane3;
    lane4=_mm_mul_ss(lane4,lane2);
    lane5=_mm_sub_ss(lane5,lane4);
    lane6=lane1;
    lane6=_mm_mul_ps(lane6,lane3);
    lane1=_mm_shuffle_ps(lane1,lane1,0xe1);
    lane4=lane0;
    lane4=_mm_mul_ps(lane4,lane1);
    lane6=_mm_sub_ps(lane6,lane4);
    lane4=lane5;
    lane4=_mm_mul_ss(lane4,lane5);
    lane7=lane6;
    lane7=_mm_mul_ps(lane7,lane6);
    lane4=_mm_add_ss(lane4,lane7);
    lane7=_mm_shuffle_ps(lane7,lane7,0x55);
    lane7=_mm_add_ss(lane7,lane4);
    lane7=_mm_move_ss(lane7,_mm_sqrt_ss(lane7));
    lane7=_mm_add_ss(lane7,scalar(0x34000000u));
    lane4=scalar(0x3F800000u);
    lane4=_mm_div_ss(lane4,lane7);
    lane7=lane4;
    lane7=_mm_shuffle_ps(lane7,lane4,0);
    lane7=_mm_mul_ps(lane7,lane6);
    lane4=_mm_mul_ss(lane4,lane5);
    lane6=lane7;
    lane6=_mm_shuffle_ps(lane6,lane7,0x55);
    lane2=_mm_mul_ss(lane2,lane6);
    lane5=lane7;
    lane5=_mm_mul_ss(lane5,lane0);
    lane2=_mm_sub_ss(lane2,lane5);
    lane0=_mm_unpacklo_ps(lane0,lane7);
    lane1=_mm_move_ss(lane1,lane4);
    lane5=lane4;
    spill_store(spill,0x98,lane4,16);
    lane0=_mm_mul_ps(lane0,lane1);
    lane1=_mm_shuffle_ps(lane1,lane1,0xe1);
    lane3=_mm_shuffle_ps(lane3,lane7,0x11);
    lane3=_mm_shuffle_ps(lane3,lane7,0xe2);
    spill_store(spill,0xC8,lane7,16);
    lane3=_mm_mul_ps(lane3,lane1);
    lane0=_mm_sub_ps(lane0,lane3);
    lane1=lane2;
    lane1=_mm_mul_ss(lane1,lane2);
    lane3=lane0;
    lane3=_mm_mul_ps(lane3,lane0);
    lane1=_mm_add_ss(lane1,lane3);
    lane3=_mm_shuffle_ps(lane3,lane3,0x55);
    lane3=_mm_add_ss(lane3,lane1);
    lane1=_mm_xor_ps(lane1,lane1);
    lane1=_mm_move_ss(lane1,_mm_sqrt_ss(lane3));
    lane1=_mm_add_ss(lane1,scalar(0x34000000u));
    lane4=scalar(0x3F800000u);
    lane4=_mm_div_ss(lane4,lane1);
    lane2=_mm_mul_ss(lane2,lane4);
    spill_store(spill,0x54,lane2,16);
    lane4=_mm_shuffle_ps(lane4,lane4,0);
    lane4=_mm_mul_ps(lane4,lane0);
    spill_store(spill,0x44,lane4,16);
    lane0=spill_scalar(spill,0x74);
    spill_store(spill,0xD8,lane0,16);
    lane0=_mm_xor_ps(lane0,lane0);
    spill_store(spill,0x168,lane0,16);
    store(spill,0x17C,0x00000000u);
    store(spill,0x178,0x00000000u);
    lane0=scalar(word(primitive,0x48));
    lane1=scalar(0x4000A3D7u);
    lane1=_mm_mul_ss(lane1,lane0);
    lane2=spill_vector(spill,0x14);
    lane3=_mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(lane2),0x55));
    lane3=_mm_add_ss(lane3,lane1);
    spill_store(spill,0x78,lane3,16);
    lane2=lane7;
    lane2=_mm_shuffle_ps(lane2,lane7,0);
    lane2=_mm_move_ss(lane2,lane5);
    lane1=lane3;
    lane1=_mm_shuffle_ps(lane1,lane3,0);
    spill_store(spill,0x88,lane1,16);
    lane2=_mm_mul_ps(lane2,lane1);
    lane1=lane2;
    lane4=lane2;
    spill_store(spill,0x14,lane2,16);
    lane2=spill_vector(spill,0x24);
    lane1=_mm_add_ps(lane1,lane2);
    spill_store(spill,0x124,lane1,8);
    lane6=_mm_mul_ss(lane6,lane3);
    spill_store(spill,0x64,lane6,16);
    lane1=lane6;
    lane1=_mm_add_ss(lane1,spill_scalar(spill,0x34));
    store(spill,0x12C,low(lane1));
    lane2=constant4(0x80000000u,0x80000000u,0x80000000u,0x80000000u);
    lane1=lane4;
    lane1=_mm_xor_ps(lane1,lane2);
    spill_store(spill,0x118,lane1,8);
    lane1=lane6;
    lane1=_mm_xor_ps(lane1,lane2);
    store(spill,0x120,low(lane1));
    store(spill,0x130,0x3F800000u);
    spill[0x134]=0;
    store(spill,0x10,low(lane0));
    {
        PointCapsuleResult output{word(spill,0x130),spill[0x134]};
        const PointScalarBits3 start{word(spill,0x124),word(spill,0x128),word(spill,0x12C)};
        const PointScalarBits3 delta{word(spill,0x118),word(spill,0x11C),word(spill,0x120)};
        std::array<std::uint32_t,6> endpoints;
        for(std::size_t i=0;i!=6;++i) endpoints[i]=word(primitive,0x30+i*4);
        calculate_point_capsule_fraction_ordinary(output,start,delta,endpoints,word(spill,0x10));
        store(spill,0x130,output.fraction_bits); spill[0x134]=output.inside;
    }
    lane0=spill_scalar(spill,0x130);
    spill_store(spill,0xA8,lane0,16);
    lane4=spill_vector(spill,0x78);
    lane0=lane4;
    lane3=constant4(0x80000000u,0x80000000u,0x80000000u,0x80000000u);
    lane0=_mm_xor_ps(lane0,lane3);
    lane1=spill_vector(spill,0x98);
    lane1=_mm_mul_ss(lane1,lane0);
    lane5=lane0;
    spill_store(spill,0xB8,lane0,16);
    store(spill,0x130,0x3F800000u);
    spill[0x134]=0;
    lane0=scalar(word(primitive,0x48));
    lane2=lane1;
    lane2=_mm_xor_ps(lane2,lane3);
    lane6=lane3;
    store(spill,0x118,low(lane2));
    lane2=lane1;
    lane2=_mm_movelh_ps(lane2,spill_pair(spill,0x64));
    lane3=spill_vector(spill,0x14);
    lane3=_mm_shuffle_ps(lane3,lane2,0x24);
    spill_store(spill,0x14,lane3,16);
    lane2=lane4;
    lane2=_mm_movelh_ps(lane2,spill_pair(spill,0x44));
    lane3=spill_vector(spill,0xC8);
    lane3=_mm_shuffle_ps(lane3,lane2,0x84);
    lane2=spill_vector(spill,0x54);
    lane2=_mm_unpacklo_ps(lane2,lane4);
    lane4=lane5;
    lane4=_mm_shuffle_ps(lane4,lane2,0x40);
    lane5=spill_pair(spill,0x128);
    spill_store(spill,0xE8,lane5,16);
    lane4=_mm_mul_ps(lane4,lane3);
    spill_store(spill,0x64,lane4,16);
    lane3=spill_scalar(spill,0x124);
    lane1=_mm_unpacklo_ps(lane1,lane4);
    lane2=spill_vector(spill,0x24);
    lane1=_mm_add_ps(lane1,lane2);
    spill_store(spill,0x124,lane1,8);
    lane1=lane4;
    lane1=_mm_shuffle_ps(lane1,lane4,0x55);
    lane1=_mm_add_ss(lane1,spill_scalar(spill,0x34));
    store(spill,0x12C,low(lane1));
    lane1=lane4;
    lane1=_mm_xor_ps(lane1,lane6);
    spill_store(spill,0x11C,lane1,8);
    lane3=_mm_movelh_ps(lane3,lane5);
    spill_store(spill,0xF8,lane3,16);
    store(spill,0x10,low(lane0));
    {
        PointCapsuleResult output{word(spill,0x130),spill[0x134]};
        const PointScalarBits3 start{word(spill,0x124),word(spill,0x128),word(spill,0x12C)};
        const PointScalarBits3 delta{word(spill,0x118),word(spill,0x11C),word(spill,0x120)};
        std::array<std::uint32_t,6> endpoints;
        for(std::size_t i=0;i!=6;++i) endpoints[i]=word(primitive,0x30+i*4);
        calculate_point_capsule_fraction_ordinary(output,start,delta,endpoints,word(spill,0x10));
        store(spill,0x130,output.fraction_bits); spill[0x134]=output.inside;
    }
    lane0=spill_scalar(spill,0x130);
    spill_store(spill,0x108,lane0,16);
    lane1=spill_vector(spill,0xA8);
    lane1=_mm_unpacklo_ps(lane1,lane0);
    lane1=_mm_shuffle_ps(lane1,lane1,0x40);
    lane0=spill_vector(spill,0x14);
    lane1=_mm_mul_ps(lane1,lane0);
    lane0=spill_scalar(spill,0x124);
    lane2=spill_vector(spill,0xE8);
    lane0=_mm_shuffle_ps(lane0,lane2,0xd4);
    lane2=spill_vector(spill,0xF8);
    lane2=_mm_shuffle_ps(lane2,lane0,0x28);
    lane2=_mm_sub_ps(lane2,lane1);
    spill_store(spill,0x138,lane2,16);
    lane0=spill_pair(spill,0x128);
    spill_store(spill,0xA8,lane0,16);
    store(spill,0x130,0x3F800000u);
    spill[0x134]=0;
    lane1=spill_vector(spill,0x64);
    lane1=_mm_movehl_ps(lane1,lane1);
    lane0=lane1;
    lane2=spill_vector(spill,0x24);
    lane0=_mm_add_ps(lane0,lane2);
    spill_store(spill,0x124,lane0,8);
    lane0=scalar(word(primitive,0x48));
    lane3=constant4(0x80000000u,0x80000000u,0x80000000u,0x80000000u);
    lane1=_mm_xor_ps(lane1,lane3);
    spill_store(spill,0x118,lane1,8);
    lane4=spill_vector(spill,0x54);
    lane4=_mm_movelh_ps(lane4,spill_pair(spill,0x78));
    lane1=spill_vector(spill,0xB8);
    lane4=_mm_shuffle_ps(lane4,lane1,2);
    lane2=spill_vector(spill,0x44);
    lane1=_mm_shuffle_ps(lane1,lane2,0xd4);
    lane1=_mm_shuffle_ps(lane1,lane2,0x42);
    lane4=_mm_mul_ps(lane4,lane1);
    spill_store(spill,0x14,lane4,16);
    lane1=lane4;
    lane1=_mm_add_ss(lane1,spill_scalar(spill,0x34));
    store(spill,0x12C,low(lane1));
    lane1=lane4;
    lane1=_mm_xor_ps(lane1,lane3);
    store(spill,0x120,low(lane1));
    store(spill,0x10,low(lane0));
    {
        PointCapsuleResult output{word(spill,0x130),spill[0x134]};
        const PointScalarBits3 start{word(spill,0x124),word(spill,0x128),word(spill,0x12C)};
        const PointScalarBits3 delta{word(spill,0x118),word(spill,0x11C),word(spill,0x120)};
        std::array<std::uint32_t,6> endpoints;
        for(std::size_t i=0;i!=6;++i) endpoints[i]=word(primitive,0x30+i*4);
        calculate_point_capsule_fraction_ordinary(output,start,delta,endpoints,word(spill,0x10));
        store(spill,0x130,output.fraction_bits); spill[0x134]=output.inside;
    }
    lane0=spill_scalar(spill,0x130);
    spill_store(spill,0x78,lane0,16);
    lane1=spill_vector(spill,0x108);
    lane1=_mm_shuffle_ps(lane1,lane0,0);
    lane0=spill_vector(spill,0x64);
    lane1=_mm_mul_ps(lane1,lane0);
    lane0=spill_vector(spill,0xA8);
    lane0=_mm_movelh_ps(lane0,spill_pair(spill,0x124));
    lane0=_mm_sub_ps(lane0,lane1);
    spill_store(spill,0x148,lane0,16);
    lane0=spill_scalar(spill,0x12C);
    spill_store(spill,0xB8,lane0,16);
    store(spill,0x130,0x3F800000u);
    spill[0x134]=0;
    lane1=spill_vector(spill,0x14);
    lane0=lane1;
    lane0=_mm_shuffle_ps(lane0,lane1,0xff);
    lane1=_mm_shuffle_ps(lane1,lane1,0xe9);
    lane2=lane1;
    lane3=spill_vector(spill,0x24);
    lane2=_mm_add_ps(lane2,lane3);
    spill_store(spill,0x124,lane2,8);
    lane2=lane0;
    lane2=_mm_add_ss(lane2,spill_scalar(spill,0x34));
    store(spill,0x12C,low(lane2));
    lane2=scalar(word(primitive,0x48));
    lane3=constant4(0x80000000u,0x80000000u,0x80000000u,0x80000000u);
    lane1=_mm_xor_ps(lane1,lane3);
    spill_store(spill,0x118,lane1,8);
    lane0=_mm_xor_ps(lane0,lane3);
    store(spill,0x120,low(lane0));
    store(spill,0x10,low(lane2));
    {
        PointCapsuleResult output{word(spill,0x130),spill[0x134]};
        const PointScalarBits3 start{word(spill,0x124),word(spill,0x128),word(spill,0x12C)};
        const PointScalarBits3 delta{word(spill,0x118),word(spill,0x11C),word(spill,0x120)};
        std::array<std::uint32_t,6> endpoints;
        for(std::size_t i=0;i!=6;++i) endpoints[i]=word(primitive,0x30+i*4);
        calculate_point_capsule_fraction_ordinary(output,start,delta,endpoints,word(spill,0x10));
        store(spill,0x130,output.fraction_bits); spill[0x134]=output.inside;
    }
    lane0=spill_scalar(spill,0x130);
    lane1=spill_vector(spill,0x78);
    lane1=_mm_unpacklo_ps(lane1,lane0);
    lane1=_mm_shuffle_ps(lane1,lane1,0x54);
    lane0=spill_vector(spill,0x14);
    lane1=_mm_mul_ps(lane1,lane0);
    lane0=spill_scalar(spill,0x124);
    lane2=spill_vector(spill,0xB8);
    lane2=_mm_unpacklo_ps(lane2,lane0);
    lane2=_mm_movelh_ps(lane2,spill_pair(spill,0x128));
    lane2=_mm_sub_ps(lane2,lane1);
    spill_store(spill,0x158,lane2,16);
    if (option == 0) {
    lane7=spill_vector(spill,0x44);
    lane3=lane7;
    lane2=spill_vector(spill,0xC8);
    lane3=_mm_add_ps(lane3,lane2);
    lane5=spill_vector(spill,0x98);
    lane1=lane5;
    lane1=_mm_unpacklo_ps(lane1,lane7);
    lane6=spill_vector(spill,0x54);
    lane0=lane6;
    lane0=_mm_unpacklo_ps(lane0,lane2);
    lane0=_mm_add_ps(lane0,lane1);
    lane4=constant4(0x3F000000u,0x3F000000u,0x00000000u,0x00000000u);
    lane0=_mm_mul_ps(lane0,lane4);
    lane7=_mm_sub_ps(lane7,lane2);
    lane2=lane0;
    lane2=_mm_mul_ps(lane2,lane0);
    lane6=_mm_sub_ss(lane6,lane5);
    lane7=_mm_mul_ps(lane7,lane4);
    spill_store(spill,0x44,lane7,16);
    lane1=lane7;
    lane1=_mm_mul_ps(lane1,lane7);
    lane6=_mm_shuffle_ps(lane6,lane3,0xd4);
    lane6=_mm_shuffle_ps(lane6,lane3,0x52);
    lane6=_mm_mul_ps(lane6,lane4);
    lane3=lane6;
    lane3=_mm_mul_ps(lane3,lane6);
    lane4=lane1;
    lane4=_mm_shuffle_ps(lane4,lane2,0x10);
    lane4=_mm_shuffle_ps(lane4,lane2,0xe2);
    lane1=_mm_shuffle_ps(lane1,lane3,1);
    lane1=_mm_shuffle_ps(lane1,lane3,0xe2);
    lane3=_mm_shuffle_ps(lane3,lane2,1);
    lane3=_mm_shuffle_ps(lane3,lane2,0xe2);
    lane3=_mm_add_ps(lane3,lane4);
    lane1=_mm_add_ps(lane1,lane3);
    lane2=_mm_rsqrt_ps(lane1);
    lane3=lane1;
    lane3=_mm_mul_ps(lane3,lane2);
    lane4=constant4(0xBF000000u,0xBF000000u,0xBF000000u,0xBF000000u);
    lane4=_mm_mul_ps(lane4,lane3);
    lane3=_mm_mul_ps(lane3,lane2);
    lane3=_mm_add_ps(lane3,constant4(0xC0400000u,0xC0400000u,0xC0400000u,0xC0400000u));
    lane3=_mm_mul_ps(lane3,lane4);
    lane1=_mm_and_ps(lane1,constant4(0x7FFFFFFFu,0x7FFFFFFFu,0x7FFFFFFFu,0x7FFFFFFFu));
    lane4=constant4(0x00800000u,0x00800000u,0x00800000u,0x00800000u);
    lane4=_mm_cmple_ps(lane4,lane1);
    lane4=_mm_and_ps(lane4,lane3);
    lane4=_mm_add_ps(lane4,constant4(0x34000000u,0x34000000u,0x00000000u,0x00000000u));
    lane1=_mm_rcp_ps(lane4);
    lane3=spill_vector(spill,0x88);
    lane2=lane3;
    lane2=_mm_mul_ps(lane2,lane1);
    lane4=_mm_mul_ps(lane4,lane2);
    lane3=_mm_sub_ps(lane3,lane4);
    store(spill,0x130,0x3F800000u);
    spill[0x134]=0;
    lane3=_mm_mul_ps(lane3,lane1);
    lane1=scalar(word(primitive,0x48));
    lane3=_mm_add_ps(lane3,lane2);
    spill_store(spill,0x88,lane3,16);
    lane2=lane3;
    lane2=_mm_shuffle_ps(lane2,lane3,0);
    lane2=_mm_mul_ps(lane2,lane0);
    spill_store(spill,0x14,lane2,16);
    lane6=_mm_mul_ps(lane6,lane3);
    spill_store(spill,0x54,lane6,16);
    lane0=lane2;
    lane3=spill_vector(spill,0x24);
    lane0=_mm_add_ps(lane0,lane3);
    spill_store(spill,0x124,lane0,8);
    lane0=lane6;
    lane0=_mm_add_ss(lane0,spill_scalar(spill,0x34));
    store(spill,0x12C,low(lane0));
    lane0=lane2;
    lane2=constant4(0x80000000u,0x80000000u,0x80000000u,0x80000000u);
    lane0=_mm_xor_ps(lane0,lane2);
    spill_store(spill,0x118,lane0,8);
    lane0=lane6;
    lane0=_mm_xor_ps(lane0,lane2);
    store(spill,0x120,low(lane0));
    store(spill,0x10,low(lane1));
    {
        PointCapsuleResult output{word(spill,0x130),spill[0x134]};
        const PointScalarBits3 start{word(spill,0x124),word(spill,0x128),word(spill,0x12C)};
        const PointScalarBits3 delta{word(spill,0x118),word(spill,0x11C),word(spill,0x120)};
        std::array<std::uint32_t,6> endpoints;
        for(std::size_t i=0;i!=6;++i) endpoints[i]=word(primitive,0x30+i*4);
        calculate_point_capsule_fraction_ordinary(output,start,delta,endpoints,word(spill,0x10));
        store(spill,0x130,output.fraction_bits); spill[0x134]=output.inside;
    }
    lane5=spill_pair(spill,0x128);
    spill_store(spill,0x98,lane5,16);
    lane4=spill_scalar(spill,0x124);
    lane0=spill_scalar(spill,0x130);
    spill_store(spill,0x78,lane0,16);
    store(spill,0x130,0x3F800000u);
    spill[0x134]=0;
    lane0=scalar(word(primitive,0x48));
    lane3=spill_vector(spill,0x88);
    lane3=_mm_shuffle_ps(lane3,lane3,0x55);
    lane1=spill_vector(spill,0x44);
    lane3=_mm_mul_ps(lane3,lane1);
    lane1=lane3;
    lane2=spill_vector(spill,0x54);
    lane1=_mm_shuffle_ps(lane1,lane2,0xd4);
    lane1=_mm_shuffle_ps(lane1,lane2,0xe2);
    lane6=spill_vector(spill,0x24);
    lane1=_mm_add_ps(lane1,lane6);
    spill_store(spill,0x124,lane1,8);
    lane1=lane3;
    spill_store(spill,0x88,lane3,16);
    lane1=_mm_shuffle_ps(lane1,lane3,0x55);
    lane1=_mm_add_ss(lane1,spill_scalar(spill,0x34));
    store(spill,0x12C,low(lane1));
    lane1=lane2;
    lane1=_mm_shuffle_ps(lane1,lane2,0x55);
    lane2=constant4(0x80000000u,0x80000000u,0x80000000u,0x80000000u);
    lane1=_mm_xor_ps(lane1,lane2);
    store(spill,0x118,low(lane1));
    lane2=_mm_xor_ps(lane2,lane3);
    spill_store(spill,0x11C,lane2,8);
    lane4=_mm_movelh_ps(lane4,lane5);
    spill_store(spill,0x44,lane4,16);
    store(spill,0x10,low(lane0));
    {
        PointCapsuleResult output{word(spill,0x130),spill[0x134]};
        const PointScalarBits3 start{word(spill,0x124),word(spill,0x128),word(spill,0x12C)};
        const PointScalarBits3 delta{word(spill,0x118),word(spill,0x11C),word(spill,0x120)};
        std::array<std::uint32_t,6> endpoints;
        for(std::size_t i=0;i!=6;++i) endpoints[i]=word(primitive,0x30+i*4);
        calculate_point_capsule_fraction_ordinary(output,start,delta,endpoints,word(spill,0x10));
        store(spill,0x130,output.fraction_bits); spill[0x134]=output.inside;
    }
    lane0=spill_scalar(spill,0x130);
    lane2=spill_vector(spill,0x78);
    lane2=_mm_unpacklo_ps(lane2,lane0);
    lane0=_mm_unpacklo_ps(lane0,lane0);
    lane1=spill_vector(spill,0x88);
    lane0=_mm_mul_ps(lane0,lane1);
    lane1=spill_pair(spill,0x128);
    lane1=_mm_sub_ps(lane1,lane0);
    lane0=spill_vector(spill,0x14);
    lane0=_mm_movelh_ps(lane0,spill_pair(spill,0x54));
    lane2=_mm_shuffle_ps(lane2,lane2,0x40);
    lane0=_mm_mul_ps(lane0,lane2);
    lane2=lane0;
    lane0=spill_scalar(spill,0x124);
    lane3=spill_vector(spill,0x98);
    lane0=_mm_shuffle_ps(lane0,lane3,0xd4);
    lane3=spill_vector(spill,0x44);
    lane3=_mm_shuffle_ps(lane3,lane0,0x28);
    lane3=_mm_sub_ps(lane3,lane2);
    spill_store(spill,0x168,lane3,16);
    spill_store(spill,0x178,lane1,8);
    }
    BoundaryCandidates result{};result.count=option==0?6u:4u;
    for(std::size_t i=0;i!=result.count;++i)
        result.positions[i]={word(spill,0x138+i*12),word(spill,0x13C+i*12),word(spill,0x140+i*12)};
    return result;
}

// Complete inline reference-plane basis, ray assembly and output candidate
// collection. The actual client callee defaults to the real pure geometry.
BoundaryCandidates reference_boundaries(const PointRayPrimitive& primitive,const Center& center,
    std::span<const std::uint8_t> reference,std::uint32_t scale,PointConstructionEffects& effects) {
    ConstructionSpill spill{};
    spill_store(spill,0x84,center.xy,16);store(spill,0x98,low(center.z));store(spill,0x80,scale);
    __m128 lane0{},lane1{},lane2{},lane3{},lane4{},lane5{},lane6{},lane7{};
    std::uint32_t count=2;
    lane3=spill_scalar(spill,0x98);
    lane3=_mm_sub_ss(lane3,scalar(word(reference,0x8)));
    lane0=lane3;
    lane0=_mm_mul_ss(lane0,lane3);
    lane1=pair(word(reference,0x0),word(reference,0x4));
    lane5=spill_vector(spill,0x84);
    lane4=lane5;
    lane4=_mm_sub_ps(lane4,lane1);
    lane1=lane4;
    lane1=_mm_mul_ps(lane1,lane4);
    lane0=_mm_add_ss(lane0,lane1);
    lane1=_mm_shuffle_ps(lane1,lane1,0x55);
    lane1=_mm_add_ss(lane1,lane0);
    lane2=_mm_xor_ps(lane2,lane2);
    lane2=_mm_move_ss(lane2,_mm_sqrt_ss(lane1));
    lane2=_mm_add_ss(lane2,scalar(0x34000000u));
    lane7=scalar(0x3F800000u);
    lane0=lane7;
    lane0=_mm_div_ss(lane0,lane2);
    lane2=lane0;
    lane2=_mm_shuffle_ps(lane2,lane0,0);
    lane2=_mm_mul_ps(lane2,lane4);
    lane0=_mm_mul_ss(lane0,lane3);
    lane6=_mm_xor_ps(lane6,lane6);
    lane3=lane2;
    lane3=_mm_cmpeq_ps(lane3,lane6);
    lane4=lane2;
    lane4=_mm_shuffle_ps(lane4,lane2,0x55);
    lane4=_mm_cmpeq_ps(lane4,lane6);
    lane4=_mm_and_ps(lane4,lane3);
    if((_mm_movemask_ps(lane4)&1)!=0) {
    lane1=_mm_xor_ps(lane1,lane1);
    spill_store(spill,0x40,lane1,16);
    lane0=_mm_xor_ps(lane0,constant4(0x80000000u,0x80000000u,0x80000000u,0x80000000u));
    lane1=_mm_xor_ps(lane1,lane1);
    lane1=_mm_move_ss(lane1,lane0);
    spill_store(spill,0x50,lane1,16);
    lane6=constant4(0x00000000u,0xBF800000u,0x00000000u,0x00000000u);
    } else {
    lane6=constant4(0x80000000u,0x80000000u,0x80000000u,0x80000000u);
    lane6=_mm_xor_ps(lane6,lane2);
    lane0=_mm_shuffle_ps(lane0,lane0,0);
    lane0=_mm_mul_ps(lane0,lane6);
    lane4=lane2;
    lane4=_mm_mul_ps(lane4,lane2);
    lane3=lane4;
    lane3=_mm_shuffle_ps(lane3,lane4,0x55);
    lane3=_mm_add_ss(lane3,lane4);
    lane5=_mm_xor_ps(lane5,lane5);
    lane5=_mm_move_ss(lane5,_mm_sqrt_ss(lane3));
    lane4=scalar(0x34000000u);
    lane5=_mm_add_ss(lane5,lane4);
    lane1=lane7;
    lane1=_mm_div_ss(lane1,lane5);
    lane1=_mm_shuffle_ps(lane1,lane1,0);
    lane6=_mm_shuffle_ps(lane6,lane2,0x10);
    lane6=_mm_shuffle_ps(lane6,lane2,0xe2);
    lane6=_mm_mul_ps(lane6,lane1);
    lane2=lane0;
    lane2=_mm_mul_ps(lane2,lane0);
    lane5=lane3;
    lane5=_mm_mul_ss(lane5,lane3);
    lane5=_mm_add_ss(lane5,lane2);
    lane2=_mm_shuffle_ps(lane2,lane2,0x55);
    lane2=_mm_add_ss(lane2,lane5);
    lane5=spill_vector(spill,0x84);
    lane2=_mm_move_ss(lane2,_mm_sqrt_ss(lane2));
    lane2=_mm_add_ss(lane2,lane4);
    lane7=_mm_div_ss(lane7,lane2);
    lane1=lane7;
    lane1=_mm_shuffle_ps(lane1,lane7,0);
    lane1=_mm_mul_ps(lane1,lane0);
    spill_store(spill,0x50,lane1,16);
    lane7=_mm_mul_ss(lane7,lane3);
    spill_store(spill,0x40,lane7,16);
    }
    lane0=spill_scalar(spill,0x80);
    spill_store(spill,0x30,lane0,16);
    store(spill,0xF8,0x00000000u);
    store(spill,0xF4,0x00000000u);
    store(spill,0xFC,0x00000000u);
    lane0=scalar(word(primitive,0x44));
    lane0=_mm_sub_ss(lane0,scalar(word(primitive,0x38)));
    lane1=pair(word(primitive,0x30),word(primitive,0x34));
    lane2=pair(word(primitive,0x3C),word(primitive,0x40));
    lane2=_mm_sub_ps(lane2,lane1);
    lane2=_mm_mul_ps(lane2,lane2);
    lane0=_mm_mul_ss(lane0,lane0);
    lane1=lane2;
    lane1=_mm_shuffle_ps(lane1,lane2,0x55);
    lane1=_mm_add_ss(lane1,lane0);
    lane1=_mm_add_ss(lane1,lane2);
    lane1=_mm_move_ss(lane1,_mm_sqrt_ss(lane1));
    lane0=scalar(word(primitive,0x48));
    lane2=scalar(0x4000A3D7u);
    lane2=_mm_mul_ss(lane2,lane0);
    lane2=_mm_add_ss(lane2,lane1);
    store(spill,0xB4,0x3F800000u);
    spill_store(spill,0x10,lane2,16);
    lane2=_mm_shuffle_ps(lane2,lane2,0);
    spill_store(spill,0x20,lane2,16);
    lane6=_mm_mul_ps(lane6,lane2);
    spill_store(spill,0x0,lane6,16);
    lane1=constant4(0x80000000u,0x80000000u,0x80000000u,0x80000000u);
    lane1=_mm_xor_ps(lane1,lane6);
    spill_store(spill,0xA8,lane1,8);
    lane6=_mm_add_ps(lane6,lane5);
    spill_store(spill,0x9C,lane6,8);
    lane1=_mm_xor_ps(lane1,lane1);
    spill_store(spill,0xB8,lane1,16);
    spill_store(spill,0xC5,lane1,16);
    store(spill,0xB0,0x80000000u);
    lane1=spill_scalar(spill,0x98);
    store(spill,0xA4,low(lane1));
    {
        PointConstructionTracePrefix output;
        for(std::size_t i=0;i!=output.size();++i)output[i]=spill[0xB4+i];
        const PointScalarBits3 start{word(spill,0x9C),word(spill,0xA0),word(spill,0xA4)};
        const PointScalarBits3 delta{word(spill,0xA8),word(spill,0xAC),word(spill,0xB0)};
        std::array<std::uint32_t,6> endpoints;
        for(std::size_t i=0;i!=6;++i)endpoints[i]=word(primitive,0x30+i*4);
        effects.trace_client_capsule(output,start,delta,endpoints,low(lane0));
        for(std::size_t i=0;i!=output.size();++i)spill[0xB4+i]=output[i];
    }
    lane0=spill_vector(spill,0xB8);
    spill_store(spill,0x60,lane0,16);
    lane0=spill_vector(spill,0xBC);
    spill_store(spill,0x70,lane0,16);
    store(spill,0xB4,0x3F800000u);
    lane0=_mm_xor_ps(lane0,lane0);
    spill_store(spill,0xB8,lane0,16);
    spill_store(spill,0xC5,lane0,16);
    lane0=scalar(word(primitive,0x48));
    lane2=spill_vector(spill,0x0);
    spill_store(spill,0xA8,lane2,8);
    store(spill,0xB0,0x00000000u);
    lane1=spill_vector(spill,0x84);
    lane1=_mm_sub_ps(lane1,lane2);
    spill_store(spill,0x9C,lane1,8);
    lane1=spill_scalar(spill,0x98);
    store(spill,0xA4,low(lane1));
    {
        PointConstructionTracePrefix output;
        for(std::size_t i=0;i!=output.size();++i)output[i]=spill[0xB4+i];
        const PointScalarBits3 start{word(spill,0x9C),word(spill,0xA0),word(spill,0xA4)};
        const PointScalarBits3 delta{word(spill,0xA8),word(spill,0xAC),word(spill,0xB0)};
        std::array<std::uint32_t,6> endpoints;
        for(std::size_t i=0;i!=6;++i)endpoints[i]=word(primitive,0x30+i*4);
        effects.trace_client_capsule(output,start,delta,endpoints,low(lane0));
        for(std::size_t i=0;i!=output.size();++i)spill[0xB4+i]=output[i];
    }
    lane1=spill_vector(spill,0x60);
    lane2=spill_vector(spill,0x70);
    lane1=_mm_movelh_ps(lane1,lane2);
    lane0=spill_scalar(spill,0xB8);
    lane0=_mm_shuffle_ps(lane0,lane2,0xd4);
    lane1=_mm_shuffle_ps(lane1,lane0,0x28);
    spill_store(spill,0xDC,lane1,16);
    lane0=spill_pair(spill,0xBC);
    spill_store(spill,0xEC,lane0,8);
    if(word(primitive,0x4C)==6u) {
    lane3=spill_vector(spill,0x10);
    lane3=_mm_mul_ss(lane3,spill_scalar(spill,0x40));
    lane0=spill_vector(spill,0x50);
    lane4=spill_vector(spill,0x20);
    lane4=_mm_mul_ps(lane4,lane0);
    store(spill,0xB4,0x3F800000u);
    lane0=_mm_xor_ps(lane0,lane0);
    spill_store(spill,0xB8,lane0,16);
    spill_store(spill,0xC5,lane0,16);
    lane0=scalar(word(primitive,0x48));
    lane1=constant4(0x80000000u,0x80000000u,0x80000000u,0x80000000u);
    lane2=lane3;
    lane2=_mm_xor_ps(lane2,lane1);
    lane1=_mm_xor_ps(lane1,lane4);
    spill_store(spill,0xA8,lane1,8);
    store(spill,0xB0,low(lane2));
    lane3=_mm_add_ss(lane3,spill_scalar(spill,0x98));
    lane1=spill_vector(spill,0x84);
    lane4=_mm_add_ps(lane4,lane1);
    spill_store(spill,0x9C,lane4,8);
    store(spill,0xA4,low(lane3));
    {
        PointConstructionTracePrefix output;
        for(std::size_t i=0;i!=output.size();++i)output[i]=spill[0xB4+i];
        const PointScalarBits3 start{word(spill,0x9C),word(spill,0xA0),word(spill,0xA4)};
        const PointScalarBits3 delta{word(spill,0xA8),word(spill,0xAC),word(spill,0xB0)};
        std::array<std::uint32_t,6> endpoints;
        for(std::size_t i=0;i!=6;++i)endpoints[i]=word(primitive,0x30+i*4);
        effects.trace_client_capsule(output,start,delta,endpoints,low(lane0));
        for(std::size_t i=0;i!=output.size();++i)spill[0xB4+i]=output[i];
    }
    lane0=spill_pair(spill,0xB8);
    spill_store(spill,0xF4,lane0,8);
    lane0=spill_scalar(spill,0xC0);
    store(spill,0xFC,low(lane0));
    count=3;
    }
    BoundaryCandidates result{};result.count=count;
    for(std::size_t i=0;i!=count;++i)
        result.positions[i]={word(spill,0xDC+i*12),word(spill,0xE0+i*12),word(spill,0xE4+i*12)};
    return result;
}
}

UnsupportedPointConstructionPath::UnsupportedPointConstructionPath(const char* reason)
    : std::runtime_error(reason) {}

void PointConstructionEffects::trace_client_capsule(PointConstructionTracePrefix& output,
    const PointScalarBits3& start,const PointScalarBits3& delta,
    const std::array<std::uint32_t,6>& endpoints,std::uint32_t radius_bits) {
    trace_client_capsule_ordinary(output,start,delta,endpoints,radius_bits);
}

PointScalarToken append_point_default_ordinary(PointConstructionVector& vector, PointConstructionEffects& effects) {
    const auto address = vector.end;
    if (address == vector.capacity) return emplace(vector, effects);
    initialize(effects.point_slot(address));
    const auto fresh = vector.end;
    vector.end = fresh + 80u;
    return fresh;
}

std::uint32_t calculate_point_construction_scale_ordinary(const PointRayPrimitive& primitive,
    std::span<const std::uint8_t> reference, std::uint32_t cap_bits, PointConstructionEffects& effects) {
    const auto radius = scalar(word(primitive, 0x48));
    if (ge(_mm_setzero_ps(), radius)) return 0x3F000000u;
    const auto yz_max = pair(word(primitive, 0x40), word(primitive, 0x44));
    auto x = _mm_add_ss(scalar(word(primitive, 0x30)), scalar(word(primitive, 0x3C)));
    const auto selector = word(primitive, 0x4C);
    const auto yz_min = pair(word(primitive, 0x34), word(primitive, 0x38));
    const auto profile = effects.profile_object();
    const auto nested = effects.read_word(profile, 0x5D64);
    const auto index = effects.read_word(nested, 0x2CC);
    if (index >= 16u) throw UnsupportedPointConstructionPath("native construction-scale profile failure");
    const auto base = index * 0xA30u + (selector == 0 ? 0x60A8u : 0x61C0u);
    const auto cap = scalar(cap_bits);
    const auto yz = _mm_mul_ps(_mm_add_ps(yz_min, yz_max), pair(0x3F000000u, 0x3F000000u));
    x = _mm_mul_ss(x, scalar(0x3F000000u));
    const Center center{pair(low(x), low(yz)), scalar(low(_mm_shuffle_ps(yz, yz, 0x55)))};
    const auto choice = effects.read_byte(profile, base + 0xC4u);
    const auto setting = effects.read_word(profile, base + 0xBCu + static_cast<std::uint32_t>(choice) * 4u);
    if (signed_bits(setting) > 0) {
        auto lower = _mm_cvtsi32_ss(_mm_setzero_ps(), signed_bits(setting));
        lower = _mm_mul_ss(lower, scalar(0x3C23D70Au));
        const auto adjustment = effects.adjustment_object();
        const auto count = effects.angular_control_count();
        bool use_base = signed_bits(count) <= 0;
        const auto force_base = effects.force_base_angular_byte();
        if (force_base != 0) use_base = true;
        const auto e4 = scalar(effects.read_word(adjustment, 0xE4));
        const auto selected = use_base ? effects.read_word(adjustment, 0xE8) : effects.alternate_angular_bits();
        const auto angular = _mm_add_ss(e4, scalar(selected));
        lower = _mm_min_ss(lower, cap);
        auto value = scale_expression(center, reference, radius, angular, effects);
        const auto adjusted_cap = _mm_add_ss(cap, scalar(0xBDCCCCCDu));
        value = _mm_add_ss(value, scalar(0xBDCCCCCDu));
        return returned_bits(_mm_max_ss(cap_clamp(value, adjusted_cap), lower));
    }
    const auto adjustment = effects.adjustment_object();
    auto angular = scalar(effects.read_word(adjustment, 0xE4));
    angular = _mm_add_ss(angular, scalar(effects.read_word(adjustment, 0xE8)));
    auto value = scale_expression(center, reference, radius, angular, effects);
    if (!ge(value, _mm_setzero_ps())) {
        const auto parameters = effects.parameter_object();
        const auto identifier = effects.current_scalar_identifier();
        const auto fallback = effects.fallback_412c0bf0_return_bits(identifier, parameters);
        const auto fresh_adjustment = effects.adjustment_object();
        angular = _mm_add_ss(scalar(effects.read_word(fresh_adjustment, 0xE4)), scalar(fallback));
        value = scale_expression(center, reference, radius, angular, effects);
    }
    return returned_bits(cap_clamp(value, cap));
}

void construct_endpoint_points_ordinary(const PointRayPrimitive& primitive,
    PointConstructionVector& vector, PointConstructionEffects& effects) {
    store_center(primitive, vector, midpoint(primitive), effects);
    std::uint32_t selector;
    const auto flags = profile_flags(primitive, selector, effects);
    if ((flags & selector_mask(selector)) == 0) return;
    auto append_endpoint = [&](std::size_t base) {
        const auto address = append_point_default_ordinary(vector, effects);
        auto& point = effects.point_slot(address);
        store(point, 0x18, word(primitive, 0x4C));
        store(point, 0, word(primitive, base)); store(point, 4, word(primitive, base + 4));
        store(point, 8, word(primitive, base + 8)); point[0x21] = 0;
    };
    if (selector != 0 && selector != 3 && (selector | 2u) == 18u) { append_endpoint(0x3C); return; }
    append_endpoint(0x3C);
    if (word(primitive, 0x4C) - 9u < 2u) return;
    append_endpoint(0x30);
}

void construct_box_points_ordinary(const PointRayPrimitive& primitive,
    PointConstructionVector& vector, std::span<const std::uint8_t> reference,
    PointConstructionEffects& effects) {
    auto z = _mm_add_ss(scalar(word(primitive, 0x38)), scalar(word(primitive, 0x44)));
    auto y = _mm_add_ss(scalar(word(primitive, 0x34)), scalar(word(primitive, 0x40)));
    auto x = _mm_add_ss(scalar(word(primitive, 0x30)), scalar(word(primitive, 0x3C)));
    z = _mm_mul_ss(z, scalar(0x3F000000u)); y = _mm_mul_ss(y, scalar(0x3F000000u));
    x = _mm_mul_ss(x, scalar(0x3F000000u));
    const auto scale = calculate_point_construction_scale_ordinary(primitive, reference, 0x3F59999Au, effects);
    auto address = append_point_default_ordinary(vector, effects);
    auto& point = effects.point_slot(address);
    store(point, 0x18, word(primitive, 0x4C)); point[0x21] = 1;
    for (std::size_t row = 0; row != 3; ++row) {
        auto a = _mm_mul_ss(scalar(word(primitive, row * 16)), x);
        auto b = _mm_mul_ss(scalar(word(primitive, row * 16 + 4)), y);
        b = _mm_add_ss(b, a);
        a = _mm_mul_ss(scalar(word(primitive, row * 16 + 8)), z);
        a = _mm_add_ss(a, b);
        a = _mm_add_ss(a, scalar(word(primitive, row * 16 + 12)));
        store(point, row * 4, low(a));
    }
    std::uint32_t selector;
    const auto flags = profile_flags(primitive, selector, effects);
    if ((flags & selector_mask(selector)) == 0) return;
    for (const std::size_t endpoint : {0x3Cu, 0x30u}) {
        auto adjusted = _mm_sub_ss(scalar(word(primitive, endpoint)), x);
        adjusted = _mm_mul_ss(adjusted, scalar(scale)); adjusted = _mm_add_ss(adjusted, x);
        auto xy = _mm_mul_ps(pair(word(primitive, 0), word(primitive, 0x10)),
            _mm_shuffle_ps(adjusted, adjusted, 0));
        auto yz = _mm_mul_ps(pair(word(primitive, 4), word(primitive, 0x14)), _mm_shuffle_ps(y, y, 0));
        auto zz = _mm_mul_ps(pair(word(primitive, 8), word(primitive, 0x18)), _mm_shuffle_ps(z, z, 0));
        zz = _mm_add_ps(zz, yz);
        auto translation = pair(word(primitive, 0xC), word(primitive, 0x1C));
        translation = _mm_add_ps(translation, zz);
        auto out_z = _mm_mul_ss(adjusted, scalar(word(primitive, 0x20)));
        auto z_y = _mm_mul_ss(scalar(word(primitive, 0x24)), y);
        auto z_z = _mm_mul_ss(scalar(word(primitive, 0x28)), z);
        z_z = _mm_add_ss(z_z, z_y); z_z = _mm_add_ss(z_z, out_z);
        z_z = _mm_add_ss(z_z, scalar(word(primitive, 0x2C)));
        xy = _mm_add_ps(translation, xy);
        address = append_point_default_ordinary(vector, effects);
        auto& extra = effects.point_slot(address); store(extra, 0x18, word(primitive, 0x4C));
        const auto output = low_pair(xy); store(extra, 0, output[0]); store(extra, 4, output[1]);
        store(extra, 8, low(z_z));
    }
}


void construct_capsule_points_ordinary(const PointRayPrimitive& primitive,
    const CandidateResultRecord& candidate,PointConstructionVector& vector,
    std::span<const std::uint8_t> reference,std::uint8_t option,PointConstructionEffects& effects) {
    const auto center=midpoint(primitive);
    store_center(primitive,vector,center,effects);
    std::uint32_t selector;
    const auto flags=profile_flags(primitive,selector,effects);
    if((flags&selector_mask(selector))==0)return;
    const auto cap=candidate_cap(candidate,effects);
    const auto scale=calculate_point_construction_scale_ordinary(primitive,reference,cap,effects);
    const auto boundaries=capsule_boundaries(primitive,center,reference,scale,option);
    const auto multiplier=_mm_shuffle_ps(scalar(scale),scalar(scale),0);
    for(std::size_t i=0;i!=boundaries.count;++i) {
        const auto boundary=boundaries.positions[i];
        const auto address=append_point_default_ordinary(vector,effects);
        auto z=_mm_sub_ss(scalar(boundary[2]),center.z);
        z=_mm_mul_ss(z,scalar(scale));
        auto xy=_mm_sub_ps(pair(boundary[0],boundary[1]),center.xy);
        xy=_mm_mul_ps(xy,multiplier);
        z=_mm_add_ss(z,center.z);xy=_mm_add_ps(xy,center.xy);
        auto& point=effects.point_slot(address);store(point,0x18,word(primitive,0x4C));
        const auto output=low_pair(xy);store(point,0,output[0]);store(point,4,output[1]);store(point,8,low(z));
    }
}


void construct_reference_points_ordinary(const PointRayPrimitive& primitive,
    const CandidateResultRecord& candidate,PointConstructionVector& vector,
    std::span<const std::uint8_t> reference,PointConstructionEffects& effects) {
    const auto center=midpoint(primitive);store_center(primitive,vector,center,effects);
    std::uint32_t selector;
    const auto flags=profile_flags(primitive,selector,effects);
    if((flags&selector_mask(selector))==0)return;
    const auto cap=candidate_cap(candidate,effects);
    const auto scale=calculate_point_construction_scale_ordinary(primitive,reference,cap,effects);
    const auto boundaries=reference_boundaries(primitive,center,reference,scale,effects);
    const auto multiplier=_mm_shuffle_ps(scalar(scale),scalar(scale),0);
    for(std::size_t i=0;i!=boundaries.count;++i) {
        const auto boundary=boundaries.positions[i];
        const auto address=append_point_default_ordinary(vector,effects);
        auto z=_mm_sub_ss(scalar(boundary[2]),center.z);z=_mm_mul_ss(z,scalar(scale));
        auto xy=_mm_sub_ps(pair(boundary[0],boundary[1]),center.xy);xy=_mm_mul_ps(xy,multiplier);
        z=_mm_add_ss(z,center.z);xy=_mm_add_ps(xy,center.xy);
        auto& point=effects.point_slot(address);store(point,0x18,word(primitive,0x4C));
        const auto output=low_pair(xy);store(point,0,output[0]);store(point,4,output[1]);store(point,8,low(z));
    }
}

} // namespace fc
