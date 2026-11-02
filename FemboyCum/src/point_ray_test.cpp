#include "fc/point_ray_test.hpp"

#include <bit>
#include <cstddef>
#include <cstring>
#include <emmintrin.h>

namespace fc {
namespace {
using F = __m128;
F scalar(std::uint32_t value) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(std::bit_cast<std::int32_t>(value)));
}
F pair(std::uint32_t first, std::uint32_t second) noexcept {
    return _mm_castsi128_ps(_mm_setr_epi32(std::bit_cast<std::int32_t>(first),
        std::bit_cast<std::int32_t>(second), 0, 0));
}
std::uint32_t bits(F value) noexcept {
    return std::bit_cast<std::uint32_t>(_mm_cvtsi128_si32(_mm_castps_si128(value)));
}
template<class Storage>
std::uint32_t word(const Storage& bytes, std::size_t offset) noexcept {
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset+1]) << 8) |
        (static_cast<std::uint32_t>(bytes[offset+2]) << 16) |
        (static_cast<std::uint32_t>(bytes[offset+3]) << 24);
}
template<class Storage>
void store(Storage& bytes, std::size_t offset, std::uint32_t value) noexcept {
    for (unsigned i=0; i<4; ++i) bytes[offset+i]=static_cast<std::uint8_t>(value >> (i*8));
}
F primitive_scalar(const PointRayPrimitive& primitive, std::size_t offset) noexcept {
    return scalar(word(primitive, offset));
}
F primitive_pair(const PointRayPrimitive& primitive, std::size_t offset) noexcept {
    return pair(word(primitive,offset),word(primitive,offset+4));
}
F scratch_scalar(const std::array<std::uint8_t,0xB0>& bytes, std::size_t offset) noexcept {
    return scalar(word(bytes,offset));
}
F scratch_vector(const std::array<std::uint8_t,0xB0>& bytes, std::size_t offset) noexcept {
    F value; std::memcpy(&value,bytes.data()+offset,sizeof(value)); return value;
}
void scratch_store(std::array<std::uint8_t,0xB0>& bytes, std::size_t offset, F value) noexcept {
    std::memcpy(bytes.data()+offset,&value,sizeof(value));
}
bool above(F a,F b) noexcept { return (_mm_movemask_ps(_mm_cmpgt_ss(a,b)) & 1)!=0; }
bool above_equal(F a,F b) noexcept { return (_mm_movemask_ps(_mm_cmpge_ss(a,b)) & 1)!=0; }
bool below(F a,F b) noexcept {
    return (_mm_movemask_ps(_mm_or_ps(_mm_cmplt_ss(a,b),_mm_cmpunord_ss(a,b))) & 1)!=0;
}
using CapsuleResult = PointCapsuleResult;

// Branch-structured SSE projection of the complete capsule arithmetic. Vector
// temporaries keep native lane permutations and individual operation rounding.
// Internal spill bytes are authored storage, not a declaration of native stack.
void capsule_fraction(CapsuleResult& output,const PointScalarBits3& start,
    const PointScalarBits3& delta,const std::array<std::uint32_t,6>& endpoints,
    std::uint32_t radius_bits) noexcept {
    F lane0{},lane1{},lane2{},lane3{},lane4{},lane5{},lane6{},lane7{};
    F compared_left{},compared_right{};
    std::array<std::uint8_t,0xB0> spill{};
    lane5=scalar(radius_bits);
    lane0=scalar(0x3727C5ACu);
    compared_left=lane0; compared_right=lane5;
    if (above(compared_left,compared_right)) goto finish;
    lane0=pair(endpoints[0],endpoints[1]);
    lane1=pair(endpoints[1],endpoints[2]);
    lane3=lane1;
    lane3=_mm_shuffle_ps(lane3,lane1,0x55);
    lane2=scalar(endpoints[5]);
    scratch_store(spill,0x70,lane2);
    lane2=_mm_sub_ss(lane2,lane3);
    lane4=pair(endpoints[3],endpoints[4]);
    scratch_store(spill,0x50,lane4);
    lane4=_mm_sub_ps(lane4,lane0);
    lane0=lane4;
    lane0=_mm_mul_ps(lane0,lane4);
    scratch_store(spill,0x0,lane2);
    lane3=lane2;
    lane3=_mm_mul_ss(lane3,lane2);
    lane7=lane0;
    lane7=_mm_shuffle_ps(lane7,lane0,0x55);
    lane7=_mm_add_ss(lane7,lane3);
    lane3=pair(start[1],start[2]);
    lane7=_mm_add_ss(lane7,lane0);
    lane6=lane3;
    scratch_store(spill,0x30,lane1);
    lane6=_mm_sub_ps(lane6,lane1);
    lane0=scalar(start[0]);
    lane2=scalar(endpoints[0]);
    lane1=lane0;
    lane1=_mm_sub_ss(lane1,lane2);
    lane7=_mm_sqrt_ss(_mm_move_ss(lane7,lane7));
    compared_left=lane7; compared_right=scalar(0x3A83126Fu);
    if (above_equal(compared_left,compared_right)) goto long_axis;
    lane3=scalar(delta[0]);
    lane2=lane3;
    lane2=_mm_mul_ss(lane2,lane3);
    lane7=pair(delta[1],delta[2]);
    scratch_store(spill,0x0,lane7);
    lane7=_mm_mul_ps(lane7,lane7);
    lane2=_mm_add_ss(lane2,lane7);
    lane7=_mm_shuffle_ps(lane7,lane7,0x55);
    lane7=_mm_add_ss(lane7,lane2);
    lane2=lane6;
    lane2=_mm_mul_ps(lane2,lane6);
    lane4=lane2;
    lane4=_mm_shuffle_ps(lane4,lane2,0x55);
    lane5=_mm_mul_ss(lane5,lane5);
    lane4=_mm_sub_ss(lane4,lane5);
    lane5=lane1;
    lane5=_mm_mul_ss(lane5,lane1);
    lane2=_mm_add_ss(lane2,lane5);
    lane2=_mm_add_ss(lane2,lane4);
    compared_left=lane7; compared_right=scalar(0x28800000u);
    if (above_equal(compared_left,compared_right)) goto sphere_quadratic;
sphere_inside_test:
    lane3=_mm_xor_ps(lane3,lane3);
    compared_left=lane2; compared_right=lane3;
    if (!above(compared_left,compared_right)) goto commit_fraction;
    goto finish;
long_axis:
    store(spill,0x80,bits(lane0));
    store(spill,0x90,bits(lane2));
    scratch_store(spill,0xA0,lane3);
    scratch_store(spill,0x10,lane1);
    scratch_store(spill,0x20,lane6);
    lane0=scalar(0x3F800000u);
    lane6=lane7;
    lane7=lane0;
    scratch_store(spill,0x40,lane6);
    lane7=_mm_div_ss(lane7,lane6);
    lane2=scratch_vector(spill,0x0);
    lane2=_mm_mul_ss(lane2,lane7);
    lane7=_mm_shuffle_ps(lane7,lane7,0);
    lane4=_mm_mul_ps(lane4,lane7);
    lane1=scalar(delta[0]);
    lane7=lane1;
    lane7=_mm_mul_ss(lane7,lane1);
    lane6=pair(delta[1],delta[2]);
    lane5=lane6;
    lane6=_mm_mul_ps(lane6,lane6);
    lane7=_mm_add_ss(lane7,lane6);
    lane6=_mm_shuffle_ps(lane6,lane6,0x55);
    lane6=_mm_add_ss(lane6,lane7);
    lane7=_mm_xor_ps(lane7,lane7);
    lane7=_mm_sqrt_ss(_mm_move_ss(lane7,lane6));
    compared_left=lane7; compared_right=scalar(0x38D1B717u);
    lane3=lane4;
    if (!above(compared_left,compared_right)) goto short_delta;
    lane0=_mm_div_ss(lane0,lane7);
    lane7=lane1;
    lane7=_mm_mul_ss(lane7,lane0);
    lane0=_mm_shuffle_ps(lane0,lane0,0);
    lane4=lane5;
    lane0=_mm_mul_ps(lane0,lane5);
    store(spill,0x70,bits(lane1));
    lane1=lane0;
    lane5=lane0;
    lane0=_mm_shuffle_ps(lane0,lane0,0);
    lane0=_mm_move_ss(lane0,lane7);
    lane7=_mm_mul_ss(lane7,lane2);
    lane1=_mm_shuffle_ps(lane1,lane1,0x55);
    lane1=_mm_mul_ss(lane1,lane3);
    lane7=_mm_sub_ss(lane7,lane1);
    lane5=_mm_mul_ps(lane5,lane3);
    lane6=lane2;
    lane6=_mm_shuffle_ps(lane6,lane3,0xd4);
    lane1=lane6;
    lane1=_mm_shuffle_ps(lane1,lane3,0xe2);
    lane1=_mm_mul_ps(lane1,lane0);
    lane5=_mm_sub_ps(lane5,lane1);
    lane1=lane7;
    lane1=_mm_mul_ss(lane1,lane7);
    lane0=lane5;
    lane0=_mm_mul_ps(lane0,lane5);
    lane1=_mm_add_ss(lane1,lane0);
    lane0=_mm_shuffle_ps(lane0,lane0,0x55);
    lane0=_mm_add_ss(lane0,lane1);
    compared_left=lane0; compared_right=scalar(0x30800000u);
    lane1=lane4;
    lane4=scratch_scalar(spill,0x70);
    scratch_store(spill,0x60,lane3);
    if (!above(compared_left,compared_right)) goto parallel_axis;
    scratch_store(spill,0x0,lane2);
    scratch_store(spill,0x30,lane6);
    scratch_store(spill,0x50,lane1);
    lane1=_mm_xor_ps(lane1,lane1);
    lane1=_mm_rsqrt_ss(_mm_move_ss(lane1,lane0));
    lane0=_mm_mul_ss(lane0,lane1);
    lane0=_mm_mul_ss(lane0,lane1);
    lane0=_mm_add_ss(lane0,scalar(0xC0400000u));
    lane1=_mm_mul_ss(lane1,scalar(0xBF000000u));
    lane1=_mm_mul_ss(lane1,lane0);
    lane7=_mm_mul_ss(lane7,lane1);
    lane1=_mm_shuffle_ps(lane1,lane1,0);
    lane5=_mm_mul_ps(lane5,lane1);
    lane0=lane7;
    lane6=scratch_vector(spill,0x20);
    lane0=_mm_mul_ss(lane0,lane6);
    lane2=lane6;
    lane2=_mm_shuffle_ps(lane2,lane6,0x55);
    lane1=lane5;
    lane1=_mm_mul_ss(lane1,lane2);
    lane1=_mm_add_ss(lane1,lane0);
    lane0=lane5;
    lane0=_mm_shuffle_ps(lane0,lane5,0x55);
    lane0=_mm_mul_ss(lane0,scratch_scalar(spill,0x10));
    lane1=_mm_add_ss(lane1,lane0);
    lane0=scalar(radius_bits);
    lane0=_mm_mul_ss(lane0,lane0);
    lane1=_mm_mul_ss(lane1,lane1);
    lane0=_mm_sub_ss(lane0,lane1);
    lane3=_mm_xor_ps(lane3,lane3);
    compared_left=lane0; compared_right=lane3;
    if (!above(compared_left,compared_right)) goto finish;
    lane1=scratch_vector(spill,0x60);
    lane4=scratch_vector(spill,0x30);
    lane4=_mm_shuffle_ps(lane4,lane1,0x52);
    scratch_store(spill,0xA0,lane2);
    lane2=lane1;
    lane2=_mm_shuffle_ps(lane2,lane1,0x55);
    lane1=lane7;
    lane1=_mm_mul_ss(lane1,scratch_scalar(spill,0x0));
    store(spill,0x30,bits(lane0));
    lane0=lane5;
    lane6=lane2;
    lane0=_mm_mul_ss(lane0,lane2);
    lane1=_mm_sub_ss(lane1,lane0);
    lane2=scratch_vector(spill,0x60);
    lane0=lane2;
    lane0=_mm_shuffle_ps(lane0,lane4,0x10);
    lane0=_mm_shuffle_ps(lane0,lane4,0xe2);
    lane7=_mm_shuffle_ps(lane7,lane5,0xd4);
    lane7=_mm_shuffle_ps(lane7,lane5,0x52);
    lane5=_mm_mul_ps(lane5,lane2);
    lane0=_mm_mul_ps(lane0,lane7);
    lane5=_mm_sub_ps(lane5,lane0);
    scratch_store(spill,0x90,lane1);
    lane0=lane1;
    lane1=scratch_vector(spill,0x10);
    lane0=_mm_mul_ss(lane0,lane1);
    lane4=scratch_vector(spill,0x20);
    lane7=lane4;
    scratch_store(spill,0x80,lane5);
    lane7=_mm_mul_ps(lane7,lane5);
    lane0=_mm_add_ss(lane0,lane7);
    lane7=_mm_shuffle_ps(lane7,lane7,0x55);
    lane7=_mm_add_ss(lane7,lane0);
    lane1=_mm_mul_ss(lane1,lane2);
    lane2=scratch_vector(spill,0xA0);
    scratch_store(spill,0x10,lane6);
    lane6=_mm_mul_ss(lane6,lane4);
    lane2=_mm_mul_ss(lane2,scratch_scalar(spill,0x0));
    lane2=_mm_add_ss(lane2,lane1);
    lane2=_mm_add_ss(lane2,lane6);
    lane0=lane2;
    lane0=_mm_max_ss(lane0,lane3);
    lane4=scratch_vector(spill,0x40);
    lane5=lane4;
    lane5=_mm_cmplt_ss(lane5,lane2);
    lane1=lane5;
    lane1=_mm_andnot_ps(lane1,lane0);
    lane5=_mm_and_ps(lane5,lane4);
    lane5=_mm_or_ps(lane5,lane1);
    lane0=lane2;
    lane0=_mm_sub_ss(lane0,lane5);
    lane1=lane7;
    lane1=_mm_mul_ss(lane1,lane7);
    lane0=_mm_mul_ss(lane0,lane0);
    lane0=_mm_add_ss(lane0,lane1);
    compared_left=lane0; compared_right=scratch_scalar(spill,0x30);
    lane0=scratch_scalar(spill,0x30);
    if (below(compared_left,compared_right)) goto commit_fraction;
    scratch_store(spill,0x20,lane1);
    lane1=scratch_scalar(spill,0x70);
    lane5=scratch_vector(spill,0x90);
    lane5=_mm_mul_ss(lane5,lane1);
    lane6=lane0;
    lane3=scratch_vector(spill,0x60);
    lane3=_mm_mul_ss(lane3,lane1);
    lane4=scratch_vector(spill,0x50);
    lane1=scratch_vector(spill,0x10);
    lane1=_mm_mul_ss(lane1,lane4);
    lane0=scratch_vector(spill,0x80);
    lane0=_mm_mul_ps(lane0,lane4);
    lane4=_mm_shuffle_ps(lane4,lane4,0x55);
    lane4=_mm_mul_ss(lane4,scratch_scalar(spill,0x0));
    lane4=_mm_add_ss(lane4,lane3);
    lane4=_mm_add_ss(lane4,lane1);
    lane5=_mm_add_ss(lane5,lane0);
    lane0=_mm_shuffle_ps(lane0,lane0,0x55);
    lane0=_mm_add_ss(lane0,lane5);
    lane3=_mm_xor_ps(lane3,lane3);
    lane3=_mm_sqrt_ss(_mm_move_ss(lane3,lane6));
    scratch_store(spill,0x0,lane7);
    lane3=_mm_add_ss(lane3,lane7);
    lane3=_mm_xor_ps(lane3,_mm_castsi128_ps(_mm_setr_epi32(std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u))));
    lane6=lane2;
    lane2=lane0;
    lane3=_mm_div_ss(lane3,lane0);
    lane0=_mm_xor_ps(lane0,lane0);
    lane1=lane3;
    lane1=_mm_max_ss(lane1,lane0);
    lane7=lane4;
    lane1=_mm_mul_ss(lane1,lane4);
    lane1=_mm_add_ss(lane1,lane6);
    compared_left=lane1; compared_right=lane0;
    if (below(compared_left,compared_right)) goto solve_cap;
    lane5=scratch_vector(spill,0x40);
    compared_left=lane1; compared_right=lane5;
    if (above_equal(compared_left,compared_right)) goto upper_cap;
    compared_left=lane3; compared_right=lane0;
    if (above_equal(compared_left,compared_right)) goto commit_fraction;
    goto finish;
sphere_quadratic:
    lane3=_mm_mul_ss(lane3,lane1);
    lane0=scratch_vector(spill,0x0);
    lane0=_mm_mul_ps(lane0,lane6);
    lane3=_mm_add_ss(lane3,lane0);
    lane0=_mm_shuffle_ps(lane0,lane0,0x55);
    lane0=_mm_add_ss(lane0,lane3);
    lane1=lane0;
    lane1=_mm_mul_ss(lane1,lane0);
    lane4=lane7;
    lane4=_mm_mul_ss(lane4,lane2);
    lane1=_mm_sub_ss(lane1,lane4);
    lane4=_mm_xor_ps(lane4,lane4);
    compared_left=lane1; compared_right=lane4;
    if (below(compared_left,compared_right)) goto finish;
    lane3=_mm_xor_ps(lane3,lane3);
    lane3=_mm_sqrt_ss(_mm_move_ss(lane3,lane1));
    lane3=_mm_add_ss(lane3,lane0);
    lane3=_mm_xor_ps(lane3,_mm_castsi128_ps(_mm_setr_epi32(std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u))));
    lane3=_mm_div_ss(lane3,lane7);
    compared_left=lane3; compared_right=lane4;
    if (below(compared_left,compared_right)) goto sphere_inside_test;
    goto commit_fraction;
short_delta:
    lane6=lane3;
    lane6=_mm_mul_ss(lane6,scratch_scalar(spill,0x10));
    lane2=_mm_shuffle_ps(lane2,lane3,0xd4);
    lane2=_mm_shuffle_ps(lane2,lane3,0x52);
    lane3=scratch_vector(spill,0x20);
    lane2=_mm_mul_ps(lane2,lane3);
    lane6=_mm_add_ss(lane6,lane2);
    lane2=_mm_shuffle_ps(lane2,lane2,0x55);
    lane2=_mm_add_ss(lane2,lane6);
    lane6=_mm_xor_ps(lane6,lane6);
    compared_left=lane2; compared_right=lane6;
    if (above_equal(compared_left,compared_right)) goto short_delta_positive_axis;
    lane0=scalar(radius_bits);
    lane2=scratch_vector(spill,0x10);
    goto short_delta_distance;
parallel_axis:
    lane5=lane3;
    lane5=_mm_shuffle_ps(lane5,lane3,0xe1);
    lane4=_mm_mul_ss(lane4,lane3);
    lane7=lane3;
    lane7=_mm_shuffle_ps(lane7,lane3,0x55);
    lane0=lane1;
    lane0=_mm_mul_ss(lane0,lane7);
    lane1=_mm_shuffle_ps(lane1,lane1,0x55);
    lane1=_mm_mul_ss(lane1,lane2);
    lane1=_mm_add_ss(lane1,lane4);
    lane1=_mm_add_ss(lane1,lane0);
    lane0=lane3;
    lane0=_mm_mul_ss(lane0,scratch_scalar(spill,0x10));
    lane4=lane7;
    lane6=scratch_vector(spill,0x20);
    lane4=_mm_mul_ss(lane4,lane6);
    lane3=lane6;
    lane3=_mm_shuffle_ps(lane3,lane6,0x55);
    lane3=_mm_mul_ss(lane3,lane2);
    lane3=_mm_add_ss(lane3,lane0);
    lane3=_mm_add_ss(lane3,lane4);
    lane4=lane3;
    scratch_store(spill,0x0,lane7);
    lane4=_mm_mul_ss(lane4,lane7);
    lane7=lane3;
    lane0=lane6;
    lane0=_mm_sub_ss(lane0,lane4);
    lane3=_mm_shuffle_ps(lane3,lane3,0);
    lane5=_mm_move_ss(lane5,lane2);
    lane5=_mm_mul_ps(lane5,lane3);
    lane3=scratch_vector(spill,0x10);
    lane3=_mm_shuffle_ps(lane3,lane6,0xd4);
    lane3=_mm_shuffle_ps(lane3,lane6,0x52);
    lane3=_mm_sub_ps(lane3,lane5);
    lane4=lane0;
    lane4=_mm_mul_ss(lane4,lane0);
    lane5=lane3;
    lane5=_mm_mul_ps(lane5,lane3);
    lane4=_mm_add_ss(lane4,lane5);
    lane5=_mm_shuffle_ps(lane5,lane5,0x55);
    lane5=_mm_add_ss(lane5,lane4);
    compared_left=lane5; compared_right=scalar(0x28800000u);
    if (above_equal(compared_left,compared_right)) goto parallel_offset;
    lane0=lane7;
    lane2=scalar(radius_bits);
    lane0=_mm_add_ss(lane0,lane2);
    lane3=_mm_xor_ps(lane3,lane3);
    compared_left=lane0; compared_right=lane3;
    if (above_equal(compared_left,compared_right)) goto parallel_lower_root;
    lane0=_mm_xor_ps(lane0,_mm_castsi128_ps(_mm_setr_epi32(std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u))));
    compared_left=lane1; compared_right=lane0;
    if (below(compared_left,compared_right)) goto finish;
    lane2=lane1;
    lane0=_mm_div_ss(lane0,lane1);
    lane3=lane0;
    goto commit_fraction;
short_delta_positive_axis:
    compared_left=lane2; compared_right=scratch_scalar(spill,0x40);
    if (!above(compared_left,compared_right)) goto short_delta_interior;
    lane5=scratch_vector(spill,0x70);
    lane2=scratch_vector(spill,0x50);
    lane5=_mm_shuffle_ps(lane5,lane2,0xd4);
    lane5=_mm_shuffle_ps(lane5,lane2,0x52);
    lane3=scratch_vector(spill,0xA0);
    lane3=_mm_sub_ps(lane3,lane5);
    lane0=scratch_scalar(spill,0x80);
    lane0=_mm_sub_ss(lane0,lane2);
    lane2=lane0;
    goto short_delta_radius;
parallel_offset:
    lane4=_mm_xor_ps(lane4,lane4);
    lane4=_mm_rsqrt_ss(_mm_move_ss(lane4,lane5));
    scratch_store(spill,0x50,lane1);
    lane6=lane5;
    lane6=_mm_mul_ss(lane6,lane4);
    lane6=_mm_mul_ss(lane6,lane4);
    lane6=_mm_add_ss(lane6,scalar(0xC0400000u));
    lane4=_mm_mul_ss(lane4,scalar(0xBF000000u));
    lane4=_mm_mul_ss(lane4,lane6);
    lane6=scratch_vector(spill,0x50);
    lane0=_mm_mul_ss(lane0,lane4);
    lane4=_mm_shuffle_ps(lane4,lane4,0);
    lane3=_mm_mul_ps(lane3,lane4);
    lane4=lane0;
    lane4=_mm_mul_ss(lane4,lane2);
    lane1=scratch_vector(spill,0x0);
    lane1=_mm_mul_ss(lane1,lane3);
    lane4=_mm_sub_ss(lane4,lane1);
    lane1=lane3;
    lane3=_mm_move_ss(lane3,lane0);
    lane0=scratch_vector(spill,0x60);
    lane1=_mm_mul_ps(lane1,lane0);
    lane2=_mm_movelh_ps(lane2,lane0);
    lane2=_mm_shuffle_ps(lane2,lane0,0xe8);
    lane3=_mm_shuffle_ps(lane3,lane3,0xe1);
    lane2=_mm_mul_ps(lane2,lane3);
    lane1=_mm_sub_ps(lane1,lane2);
    lane4=_mm_mul_ss(lane4,scratch_scalar(spill,0x10));
    lane0=scratch_vector(spill,0x20);
    lane1=_mm_mul_ps(lane1,lane0);
    lane4=_mm_add_ss(lane4,lane1);
    lane1=_mm_shuffle_ps(lane1,lane1,0x55);
    lane1=_mm_add_ss(lane1,lane4);
    lane1=_mm_mul_ss(lane1,lane1);
    lane1=_mm_add_ss(lane1,lane5);
    lane0=scalar(radius_bits);
    lane0=_mm_mul_ss(lane0,lane0);
    lane0=_mm_sub_ss(lane0,lane1);
    lane2=_mm_xor_ps(lane2,lane2);
    compared_left=lane0; compared_right=lane2;
    if (!above(compared_left,compared_right)) goto finish;
    lane0=_mm_sqrt_ss(_mm_move_ss(lane0,lane0));
    lane3=lane0;
    lane3=_mm_add_ss(lane3,lane7);
    compared_left=lane3; compared_right=lane2;
    if (above_equal(compared_left,compared_right)) goto parallel_upper_root;
    lane3=_mm_xor_ps(lane3,_mm_castsi128_ps(_mm_setr_epi32(std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u))));
    compared_left=lane6; compared_right=lane3;
    if (below(compared_left,compared_right)) goto finish;
    lane3=_mm_div_ss(lane3,lane6);
    goto commit_fraction;
short_delta_interior:
    lane0=lane2;
    lane0=_mm_shuffle_ps(lane0,lane2,0);
    lane1=scratch_vector(spill,0x30);
    lane0=_mm_mul_ps(lane0,lane1);
    lane1=scratch_scalar(spill,0x90);
    lane1=_mm_mul_ss(lane1,lane2);
    lane3=_mm_sub_ps(lane3,lane0);
    lane2=scratch_vector(spill,0x10);
    lane2=_mm_sub_ss(lane2,lane1);
short_delta_radius:
    lane0=scalar(radius_bits);
short_delta_distance:
    lane2=_mm_mul_ss(lane2,lane2);
    lane3=_mm_mul_ps(lane3,lane3);
    lane2=_mm_add_ss(lane2,lane3);
    lane3=_mm_shuffle_ps(lane3,lane3,0x55);
    lane3=_mm_add_ss(lane3,lane2);
    compared_left=lane3; compared_right=lane0;
    if (above(compared_left,compared_right)) goto finish;
    output.inside=1;
    lane3=_mm_xor_ps(lane3,lane3);
commit_fraction:
    output.fraction_bits=bits(lane3);
finish:
    return;
parallel_lower_root:
    lane6=lane1;
    lane1=scratch_vector(spill,0x40);
    lane1=_mm_add_ss(lane1,lane2);
    compared_left=lane1; compared_right=lane7;
    if (above(compared_left,compared_right)) goto commit_fraction;
    lane0=lane1;
    lane7=_mm_sub_ss(lane7,lane1);
    lane6=_mm_xor_ps(lane6,_mm_castsi128_ps(_mm_setr_epi32(std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u))));
    compared_left=lane7; compared_right=lane6;
    if (above(compared_left,compared_right)) goto finish;
    lane0=lane6;
    goto parallel_fraction;
parallel_upper_root:
    lane0=_mm_add_ss(lane0,scratch_scalar(spill,0x40));
    lane3=_mm_xor_ps(lane3,lane3);
    compared_left=lane0; compared_right=lane7;
    if (above(compared_left,compared_right)) goto commit_fraction;
    lane7=_mm_sub_ss(lane7,lane0);
    lane6=_mm_xor_ps(lane6,_mm_castsi128_ps(_mm_setr_epi32(std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u))));
    compared_left=lane7; compared_right=lane6;
    if (above(compared_left,compared_right)) goto finish;
parallel_fraction:
    lane7=_mm_div_ss(lane7,lane6);
    lane3=lane7;
    goto commit_fraction;
upper_cap:
    lane6=_mm_sub_ss(lane6,lane5);
solve_cap:
    lane0=lane2;
    lane2=scratch_vector(spill,0x20);
    lane1=lane6;
    lane1=_mm_mul_ss(lane1,lane7);
    lane7=_mm_mul_ss(lane7,lane7);
    lane3=lane0;
    lane3=_mm_mul_ss(lane3,lane0);
    lane3=_mm_add_ss(lane3,lane7);
    lane4=scalar(0x3F800000u);
    lane4=_mm_div_ss(lane4,lane3);
    lane5=scratch_vector(spill,0x0);
    lane5=_mm_mul_ss(lane5,lane0);
    lane5=_mm_add_ss(lane5,lane1);
    lane3=scratch_scalar(spill,0x30);
    lane3=_mm_sub_ss(lane3,lane2);
    lane6=_mm_mul_ss(lane6,lane6);
    lane3=_mm_sub_ss(lane3,lane6);
    lane5=_mm_mul_ss(lane5,lane4);
    lane3=_mm_mul_ss(lane3,lane4);
    lane1=lane5;
    lane1=_mm_mul_ss(lane1,lane5);
    lane1=_mm_add_ss(lane1,lane3);
    compared_left=lane1; compared_right=scalar(0x00000000u);
    if (below(compared_left,compared_right)) goto finish;
    lane3=_mm_xor_ps(lane3,lane3);
    lane3=_mm_sqrt_ss(_mm_move_ss(lane3,lane1));
    lane3=_mm_add_ss(lane3,lane5);
    lane0=_mm_xor_ps(lane0,lane0);
    compared_left=lane3; compared_right=lane0;
    if (above(compared_left,compared_right)) goto finish;
    lane3=_mm_xor_ps(lane3,_mm_castsi128_ps(_mm_setr_epi32(std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u),std::bit_cast<std::int32_t>(0x80000000u))));
    goto commit_fraction;
}

std::int32_t primitive_fraction(const PointRayInput& ray,const PointRayPrimitive& primitive,
    PointRayResult& result,std::uint32_t& category_fraction) noexcept {
    const auto zero=_mm_setzero_ps();
    const auto radius=primitive_scalar(primitive,0x48);
    if (!above_equal(zero,radius)) {
        CapsuleResult output{0x3F800000u, 0};
        const auto bound=scalar(category_fraction);
        const auto delta_z=_mm_mul_ss(scalar(ray.delta[2]),bound);
        const auto delta_xy=_mm_mul_ps(_mm_shuffle_ps(bound,bound,0),pair(ray.delta[0],ray.delta[1]));
        const PointScalarBits3 delta{bits(delta_xy),bits(_mm_shuffle_ps(delta_xy,delta_xy,0x55)),bits(delta_z)};
        const std::array<std::uint32_t,6> endpoints{word(primitive,0x30),word(primitive,0x34),
            word(primitive,0x38),word(primitive,0x3C),word(primitive,0x40),word(primitive,0x44)};
        capsule_fraction(output,ray.start,delta,endpoints,bits(radius));
        auto fraction=scalar(output.fraction_bits);
        if (!above(scalar(0x3F800000u),fraction)) return -1;
        fraction=_mm_mul_ss(fraction,scalar(category_fraction));
        category_fraction=bits(fraction);
        if (above_equal(fraction,scalar(word(result,0x14)))) return -1;
        store(result,0x14,bits(fraction));
        return 0;
    }

    const auto dx=scalar(ray.delta[0]);
    const auto dy=scalar(ray.delta[1]);
    const auto dz=scalar(ray.delta[2]);
    const auto m_zx=primitive_scalar(primitive,8);
    const auto m_zy=primitive_scalar(primitive,0x18);
    const auto m_zz=primitive_scalar(primitive,0x28);
    auto local_delta_z=_mm_add_ss(_mm_mul_ss(m_zy,dy),_mm_mul_ss(m_zx,dx));
    local_delta_z=_mm_add_ss(_mm_mul_ss(m_zz,dz),local_delta_z);
    const auto relative_x=_mm_sub_ss(scalar(ray.start[0]),primitive_scalar(primitive,0x0C));
    const auto relative_y=_mm_sub_ss(scalar(ray.start[1]),primitive_scalar(primitive,0x1C));
    const auto relative_z=_mm_sub_ss(scalar(ray.start[2]),primitive_scalar(primitive,0x2C));
    const auto matrix_x=primitive_pair(primitive,0);
    const auto matrix_y=primitive_pair(primitive,0x10);
    const auto matrix_z=primitive_pair(primitive,0x20);
    auto local_start_xy=_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(relative_y,relative_y,0),matrix_y),
        _mm_mul_ps(_mm_shuffle_ps(relative_x,relative_x,0),matrix_x));
    local_start_xy=_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(relative_z,relative_z,0),matrix_z),local_start_xy);
    auto local_start_z=_mm_add_ss(_mm_mul_ss(m_zy,relative_y),_mm_mul_ss(m_zx,relative_x));
    local_start_z=_mm_add_ss(local_start_z,_mm_mul_ss(m_zz,relative_z));
    auto local_delta_xy=_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(dy,dy,0),matrix_y),
        _mm_mul_ps(_mm_shuffle_ps(dx,dx,0),matrix_x));
    local_delta_xy=_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(dz,dz,0),matrix_z),local_delta_xy);
    const auto bound=scalar(category_fraction);
    const auto half_bound=_mm_mul_ss(scalar(0x3F000000u),bound);
    local_delta_z=_mm_mul_ss(local_delta_z,half_bound);
    local_delta_xy=_mm_mul_ps(_mm_shuffle_ps(half_bound,half_bound,0),local_delta_xy);
    local_delta_xy=_mm_add_ps(local_delta_xy,local_delta_xy);
    local_delta_z=_mm_add_ss(local_delta_z,local_delta_z);
    const PointScalarBits3 start{bits(local_start_xy),bits(_mm_shuffle_ps(local_start_xy,local_start_xy,0x55)),bits(local_start_z)};
    const PointScalarBits3 delta{bits(local_delta_xy),bits(_mm_shuffle_ps(local_delta_xy,local_delta_xy,0x55)),bits(local_delta_z)};
    auto enter=scalar(0xBF800000u);
    auto leave=scalar(0x3F800000u);
    std::int32_t face=-1;
    bool inside=true;
    for (std::int32_t plane=0;plane<6;++plane) {
        const auto axis=static_cast<std::size_t>(plane%3);
        F distance{},end_distance{};
        if (plane<3) {
            distance=_mm_sub_ss(primitive_scalar(primitive,0x30+axis*4),scalar(start[axis]));
            end_distance=_mm_sub_ss(distance,scalar(delta[axis]));
        } else {
            distance=_mm_sub_ss(scalar(start[axis]),primitive_scalar(primitive,0x3C+axis*4));
            end_distance=_mm_add_ss(scalar(delta[axis]),distance);
        }
        if (above(distance,zero) && above(end_distance,zero)) return -1;
        if (!above(distance,zero) && !above(end_distance,zero)) continue;
        if (above(distance,zero)) inside=false;
        const auto difference=_mm_sub_ss(distance,end_distance);
        if (above(distance,end_distance)) {
            const auto fraction=_mm_div_ss(_mm_max_ss(distance,zero),difference);
            if (above(fraction,enter)) { face=plane; enter=fraction; }
        } else {
            const auto fraction=_mm_div_ss(distance,difference);
            if (!above_equal(fraction,leave)) leave=fraction;
        }
    }
    if (!inside && (above_equal(enter,leave) || below(enter,zero))) return -1;
    if (!above_equal(enter,leave) && !below(enter,zero)) {
        const auto fraction=_mm_mul_ss(enter,bound);
        category_fraction=bits(fraction);
        if (above_equal(fraction,scalar(word(result,0x14)))) return -1;
        store(result,0x14,bits(fraction));
        return face;
    }
    if (!inside) return -1;
    category_fraction=0;
    store(result,0x14,0);
    return 3;
}

PointRayInput scaled_ray(const PointRayInput& ray,const PointScalarBits3& origin,
                        std::uint32_t scale_bits) noexcept {
    const auto scale=scalar(scale_bits);
    if (!above(scalar(0x3F7FFFFEu),scale) && !above(scale,scalar(0x3F800001u))) return ray;
    PointRayInput output;
    const auto reciprocal=_mm_div_ss(scalar(0x3F800000u),scale);
    auto z=_mm_sub_ss(scalar(ray.start[2]),scalar(origin[2]));
    z=_mm_mul_ss(z,reciprocal);
    const auto delta_z=_mm_mul_ss(scalar(ray.delta[2]),reciprocal);
    const auto multiplier=_mm_shuffle_ps(reciprocal,reciprocal,0);
    const auto delta_xy=_mm_mul_ps(pair(ray.delta[0],ray.delta[1]),multiplier);
    auto xy=_mm_sub_ps(pair(ray.start[0],ray.start[1]),pair(origin[0],origin[1]));
    xy=_mm_mul_ps(xy,multiplier);
    xy=_mm_add_ps(xy,pair(origin[0],origin[1]));
    z=_mm_add_ss(z,scalar(origin[2]));
    output.start={bits(xy),bits(_mm_shuffle_ps(xy,xy,0x55)),bits(z)};
    output.delta={bits(delta_xy),bits(_mm_shuffle_ps(delta_xy,delta_xy,0x55)),bits(delta_z)};
    return output;
}
}

UnsupportedPointRayPath::UnsupportedPointRayPath(const char* reason):std::runtime_error(reason) {}

void calculate_point_capsule_fraction_ordinary(PointCapsuleResult& output,
    const PointScalarBits3& start, const PointScalarBits3& delta,
    const std::array<std::uint32_t, 6>& endpoints, std::uint32_t radius_bits) {
    capsule_fraction(output, start, delta, endpoints, radius_bits);
}

bool test_point_ray_ordinary(const PointRayInput& input,
    std::span<const PointRayEntry> entries,std::span<const PointRayPrimitive> primitives,
    PointRayResult& result,const PointScalarBits3& scale_origin,std::uint32_t scale_bits,
    const PointRayThresholds& thresholds,std::uint32_t mode) {
    const auto ray=scaled_ray(input,scale_origin,scale_bits);
    std::array<std::uint32_t,7> fractions{};
    fractions.fill(0x3F800000u);
    auto intersect=[&](const PointRayEntry& entry,std::size_t count) {
        if (entry.category<0 || static_cast<std::uint32_t>(entry.category)>=count)
            throw UnsupportedPointRayPath("uninitialized native category fraction cell");
        if (entry.primitive_index>=primitives.size())
            throw UnsupportedPointRayPath("unresolved native pose primitive index");
        const auto accepted=primitive_fraction(ray,primitives[entry.primitive_index],result,
            fractions[static_cast<std::size_t>(entry.category)])>=0;
        if (accepted) {
            store(result,0,entry.primitive_index);
            store(result,4,entry.metadata_value);
        }
        return accepted;
    };
    if (mode==1) {
        bool accepted_zero{};
        for (const auto& entry:entries) {
            if (entry.category!=0 && !accepted_zero) return false;
            if (entry.category>=3 && accepted_zero) return true;
            if (!intersect(entry,3)) continue;
            accepted_zero=true;
            if (entry.category!=0) return false;
        }
        return accepted_zero;
    }
    if (mode>=thresholds.size()) throw UnsupportedPointRayPath("unresolved native invocation threshold index");
    const auto threshold=scalar(thresholds[mode]);
    std::int32_t selected_category=7;
    bool accepted_zero{};
    for (const auto& entry:entries) {
        if (selected_category!=7 && selected_category!=entry.category) return true;
        if (entry.category>=3 && accepted_zero) return true;
        if (!intersect(entry,7)) continue;
        if (entry.category==0) { accepted_zero=true; continue; }
        if (entry.metadata_value>=thresholds.size())
            throw UnsupportedPointRayPath("unresolved native metadata threshold index");
        if (above(threshold,scalar(thresholds[entry.metadata_value]))) return false;
        selected_category=entry.category;
    }
    return selected_category!=7 || accepted_zero;
}

} // namespace fc
