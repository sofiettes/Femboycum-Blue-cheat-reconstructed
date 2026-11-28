#include "fc/point_ray_test.hpp"

#include <algorithm>
#include <bit>
#include <cfenv>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <xmmintrin.h>

namespace {
unsigned checks{};
void check(bool value,const char* reason) { ++checks; if (!value) throw std::runtime_error(reason); }
using Primitive=fc::PointRayPrimitive;
using Result=fc::PointRayResult;
using Entry=fc::PointRayEntry;
using Ray=fc::PointRayInput;
using Vector=fc::PointScalarBits3;
using Thresholds=fc::PointRayThresholds;
std::uint32_t bits(float x) { return std::bit_cast<std::uint32_t>(x); }
float value(std::uint32_t x) { return std::bit_cast<float>(x); }
Vector xyz(float x,float y,float z) { return {bits(x),bits(y),bits(z)}; }
template<class T> std::uint32_t word(const T& a,std::size_t o) {
    return static_cast<std::uint32_t>(a[o]) | (static_cast<std::uint32_t>(a[o+1])<<8) |
        (static_cast<std::uint32_t>(a[o+2])<<16) | (static_cast<std::uint32_t>(a[o+3])<<24);
}
template<class T> void store(T& a,std::size_t o,std::uint32_t x) {
    for (unsigned i=0;i<4;++i) a[o+i]=static_cast<std::uint8_t>(x>>(8*i));
}
void put_vector(Primitive& p,std::size_t o,const Vector& v) {
    for (unsigned i=0;i<3;++i) store(p,o+i*4,v[i]);
}
Result output(float fraction=1) { Result r; r.fill(0xA5); store(r,0x14,bits(fraction)); return r; }
Primitive box(Vector minimum,Vector maximum,Vector translation={}) {
    Primitive p{}; store(p,0,bits(1)); store(p,0x14,bits(1)); store(p,0x28,bits(1));
    store(p,0x0C,translation[0]); store(p,0x1C,translation[1]); store(p,0x2C,translation[2]);
    put_vector(p,0x30,minimum); put_vector(p,0x3C,maximum); return p;
}
Primitive capsule(Vector first,Vector second,float radius) {
    Primitive p{}; put_vector(p,0x30,first); put_vector(p,0x3C,second); store(p,0x48,bits(radius)); return p;
}
Thresholds thresholds() { Thresholds t{}; t.fill(bits(100)); return t; }
bool test(const Ray& ray,const std::vector<Entry>& entries,const std::vector<Primitive>& primitives,
    Result& result,std::uint32_t mode=1,const Thresholds& bank=thresholds(),std::uint32_t scale=bits(1),Vector origin={}) {
    return fc::test_point_ray_ordinary(ray,entries,primitives,result,origin,scale,bank,mode);
}
bool one(const Ray& ray,const Primitive& primitive,Result& result) {
    return test(ray,{{0,0xFEDCBA98u,0}},{primitive},result);
}
void box_geometry_and_retained_fields() {
    const Ray ray{xyz(0,0,0),xyz(10,0,0)};
    auto result=output(); const auto before=result;
    check(one(ray,box(xyz(4,-1,-1),xyz(6,1,1)),result),"box ordinary crossing missed");
    check(word(result,0x14)==bits(0.4f) && word(result,0)==0 && word(result,4)==0xFEDCBA98u,"box fraction/index/raw metadata differs");
    for (std::size_t i=8;i<0x14;++i) check(result[i]==before[i],"geometry changed unrelated output bytes");
    for (unsigned axis=0;axis<3;++axis) {
        Vector delta{},minimum=xyz(-1,-1,-1),maximum=xyz(1,1,1);
        delta[axis]=bits(10); minimum[axis]=bits(4); maximum[axis]=bits(6);
        auto sample=output(); check(one({{},delta},box(minimum,maximum),sample) && word(sample,0x14)==bits(0.4f),"box coordinate projection mixed matrix lanes");
    }
    auto translated=output();
    check(one(ray,box(xyz(-1,-1,-1),xyz(1,1,1),xyz(5,0,0)),translated) && word(translated,0x14)==bits(0.4f),"translated box inverse projection differs");
    for (const auto miss: {box(xyz(4,2,-1),xyz(6,3,1)),box(xyz(11,-1,-1),xyz(12,1,1)),box(xyz(-4,-1,-1),xyz(-2,1,1))}) {
        auto sample=output(); const auto old=sample; check(!one(ray,miss,sample) && sample==old,"box miss modified caller result");
    }
    for (const auto delta: {xyz(0,0,0),xyz(10,0,0)}) {
        auto inside=output(-1); check(one({{},delta},box(xyz(-1,-1,-1),xyz(1,1,1)),inside) && word(inside,0x14)==0,
            "inside-box path did not overwrite fraction with zero");
    }
    auto tie=output(0.4f); const auto old=tie;
    check(!one(ray,box(xyz(4,-1,-1),xyz(6,1,1)),tie) && tie==old,"ordered equal incumbent was replaced");
}
void capsule_geometry() {
    const Ray ray{xyz(0,0,0),xyz(10,0,0)};
    struct Case { Primitive primitive; float expected; };
    const std::array cases{
        Case{capsule(xyz(5,0,0),xyz(5,0,0),1),0.4f},
        Case{capsule(xyz(5,-2,0),xyz(5,2,0),1),0.4f},
        Case{capsule(xyz(5,0,0),xyz(7,0,0),1),0.4f},
        Case{capsule(xyz(7,0,0),xyz(5,0,0),1),0.4f},
        Case{capsule(xyz(5,1,0),xyz(7,1,0),2),0.3267949f},
        Case{capsule(xyz(5,-2,1),xyz(5,2,1),2),0.3267949f},
    };
    for (const auto& c:cases) {
        auto result=output(); check(one(ray,c.primitive,result),"capsule sphere/parallel/skew/endcap path missed");
        check(std::fabs(value(word(result,0x14))-c.expected)<0.000002f,"capsule crossing fraction differs from independent geometry");
        check(word(result,4)==0xFEDCBA98u,"capsule raw metadata was normalized");
    }
    for (const auto primitive: {capsule(xyz(0,0,0),xyz(0,0,0),1),capsule(xyz(-2,0,0),xyz(2,0,0),1),
                                capsule(xyz(0,-2,0),xyz(0,2,0),1)}) {
        auto result=output(); check(one(ray,primitive,result) && word(result,0x14)==0,"inside capsule did not select zero");
    }
    for (const auto primitive: {capsule(xyz(5,3,0),xyz(5,3,0),1),capsule(xyz(5,3,0),xyz(7,3,0),1),
                                capsule(xyz(20,0,0),xyz(22,0,0),1)}) {
        auto result=output(); const auto before=result; check(!one(ray,primitive,result) && result==before,"capsule miss changed output");
    }
    auto tiny=output(); const auto before=tiny;
    check(!one(ray,capsule(xyz(5,0,0),xyz(5,0,0),0.000001f),tiny) && tiny==before,"tiny positive capsule radius did not retain default fraction");
    for (const auto origin: {xyz(0,0,0),xyz(5,0,0),xyz(5,0.5f,0),xyz(5,2,0)}) {
        auto result=output(); const bool expected=origin==xyz(5,0,0)||origin==xyz(5,0.5f,0);
        check(one({origin,{}},capsule(xyz(5,0,0),xyz(5,0,0),1),result)==expected,"zero ray sphere path differs");
        if (expected) check(word(result,0x14)==0,"zero ray inside sphere did not return zero");
    }
}
void exceptional_and_native_capsule_boundaries() {
    const Ray ray{{},xyz(10,0,0)};
    // Sphere quadratic accepts a zero discriminant; skew/parallel cylinder
    // branches reject their ordered zero radial budget before solving caps.
    auto sphere_tangent=output();
    check(one(ray,capsule(xyz(5,1,0),xyz(5,1,0),1),sphere_tangent) &&
        word(sphere_tangent,0x14)==bits(0.5f),"sphere tangent quadratic lost equality branch");
    for (const auto shape: {capsule(xyz(5,-2,1),xyz(5,2,1),1),capsule(xyz(5,1,0),xyz(7,1,0),1)}) {
        auto result=output(); const auto before=result;
        check(!one(ray,shape,result) && result==before,"zero cylinder radial budget was accepted as conventional tangent");
    }
    // The short-delta interior path subtracts endpoint components rather than
    // a normalized axis, then compares residual squared distance to raw radius.
    // This endpoint matches the axis so these cases isolate the latter rule.
    auto short_ray=output(); const auto short_before=short_ray;
    check(!one({xyz(6,1.5f,0),{}},capsule(xyz(1,0,0),xyz(11,0,0),2),short_ray) && short_ray==short_before,
        "short-delta capsule replaced native raw-radius comparison by radius squared");
    auto expanded=output();
    check(one({xyz(6,0.4f,0),{}},capsule(xyz(1,0,0),xyz(11,0,0),0.25f),expanded) && word(expanded,0x14)==0,
        "short-delta raw-radius inside branch differs");
    auto retained=output(); const auto retained_before=retained;
    check(!one({xyz(5,0.4f,0),{}},capsule(xyz(0,0,0),xyz(10,0,0),0.25f),retained) && retained==retained_before,
        "short-delta projection replaced endpoint components by the conventional axis");
    auto inside_tiny=output(); const auto tiny_before=inside_tiny;
    check(!one({{},{}},capsule({}, {},0.000001f),inside_tiny) && inside_tiny==tiny_before,
        "tiny-radius early return was replaced by inside success");
    auto unordered_radius_shape=capsule(xyz(0,0,0),xyz(10,0,0),1);
    store(unordered_radius_shape,0x48,0x7FC12345u); auto unordered_radius=output();
    check(one({xyz(5,100,0),{}},unordered_radius_shape,unordered_radius) && word(unordered_radius,0x14)==0,
        "unordered short-delta radius was rejected by a finite-domain shortcut");
    for (const auto shape: {box(xyz(4,-1,-1),xyz(6,1,1)),capsule(xyz(5,0,0),xyz(5,0,0),1)}) {
        auto result=output(); store(result,0x14,0x7FC12345u);
        check(one(ray,shape,result) && std::fabs(value(word(result,0x14))-0.4f)<0.000002f,
            "unordered incumbent did not allow native improving write");
    }
    auto nan_box=box(xyz(4,-1,-1),xyz(6,1,1)); store(nan_box,0,0x7FC12345u); auto unordered_box=output();
    check(one(ray,nan_box,unordered_box) && word(unordered_box,0x14)==0,
        "unordered slab comparisons did not preserve native inside flag path");
    auto zero_scale=output();
    check(test(ray,{{0,0,0}},{box(xyz(4,-1,-1),xyz(6,1,1))},zero_scale,1,thresholds(),0) && word(zero_scale,0x14)==0,
        "zero scale was rejected before native reciprocal/NaN slab behavior");
    auto bank=thresholds(); bank[2]=0x7FC12345u; auto unordered_bank=output();
    check(test(ray,{{0,2,1}},{box(xyz(4,-1,-1),xyz(6,1,1))},unordered_bank,0,bank),
        "unordered metadata threshold did not follow JBE continuation");
}

void ordered_policy_and_failure_retention() {
    const Ray ray{{},xyz(10,0,0)}; const auto primitive=box(xyz(4,-1,-1),xyz(6,1,1));
    auto result=output(); const auto before=result;
    check(!test(ray,{}, {},result) && result==before,"empty special-mode list changed result");
    check(!test(ray,{{999,0,1}}, {},result) && result==before,"special mode accessed nonzero category before category0");
    auto first=output(); check(test(ray,{{0,0,0},{999,0,100}}, {primitive},first),"special-mode category>=3 did not return before invalid primitive access");
    auto accepted_then_rejected=output();
    const std::vector<Primitive> shapes{box(xyz(4,-1,-1),xyz(6,1,1)),box(xyz(2,-1,-1),xyz(3,1,1))};
    check(!test(ray,{{0,10,0},{1,20,1}},shapes,accepted_then_rejected) && word(accepted_then_rejected,0)==1 &&
        word(accepted_then_rejected,4)==20 && word(accepted_then_rejected,0x14)==bits(0.2f),"false special-mode result lost newly accepted output");
    auto bank=thresholds(); bank[2]=bits(50);
    auto threshold_fail=output(); check(!test(ray,{{0,2,1}},{primitive},threshold_fail,0,bank) && word(threshold_fail,4)==2 &&
        word(threshold_fail,0x14)==bits(0.4f),"threshold rejection rolled back accepted output");
    for (const auto selected: {bits(50),bits(-1),0x7FC12345u}) {
        bank[0]=selected; auto sample=output(); check(test(ray,{{0,2,1}},{primitive},sample,0,bank),"ordered/unordered threshold continuation differs");
    }
    auto group=output(); check(test(ray,{{0,0,1},{999,0,2}},{primitive},group,0),"nonzero accepted category did not return before next-category access");
    auto raw_metadata=output(); check(test(ray,{{0,0xFFFFFFFFu,0}},{primitive},raw_metadata,0) && word(raw_metadata,4)==0xFFFFFFFFu,
        "category0 accessed noncanonical metadata as a threshold index");
}
void scales_and_unsupported_paths() {
    const Ray ray{{},xyz(10,0,0)}; const auto primitive=box(xyz(4,-1,-1),xyz(6,1,1));
    for (const auto scale: {bits(1),0x3F7FFFFEu,0x3F800001u,0x7FC12345u}) {
        auto result=output(); check(test(ray,{{0,0,0}},{primitive},result,1,thresholds(),scale) && word(result,0x14)==bits(0.4f),
            "scale tolerance/unordered path unexpectedly transformed ray");
    }
    auto half=output(); check(test(ray,{{0,0,0}},{primitive},half,1,thresholds(),bits(2)) && word(half,0x14)==bits(0.8f),"scaled ray did not use reciprocal delta");
    auto translated=output(); check(test({xyz(10,0,0),xyz(10,0,0)},{{0,0,0}},{box(xyz(14,-1,-1),xyz(16,1,1))},translated,
        1,thresholds(),bits(2),xyz(10,0,0)) && word(translated,0x14)==bits(0.8f),"scale origin was not used in affine start projection");
    for (unsigned kind=0;kind<3;++kind) {
        auto result=output(); const auto before=result; bool unsupported{};
        try {
            if (kind==0) (void)test(ray,{{0,0,0}}, {},result);
            if (kind==1) (void)test(ray,{{0,0,-1}}, {primitive},result,0);
            if (kind==2) (void)test(ray,{{0,0,0}}, {primitive},result,11);
        } catch (const fc::UnsupportedPointRayPath&) { unsupported=true; }
        check(unsupported && result==before,"invalid accessed input became a miss or changed result");
    }
    auto partial=output(); bool unsupported{};
    try { (void)test(ray,{{0,0xFFFFFFFFu,1}},{primitive},partial,0); }
    catch (const fc::UnsupportedPointRayPath&) { unsupported=true; }
    check(unsupported && word(partial,4)==0xFFFFFFFFu && word(partial,0x14)==bits(0.4f),"unsupported metadata lookup lost earlier accepted writes");
}
void direct_capsule_output_contract() {
    const std::array<std::uint32_t,6> sphere{bits(5),0,0,bits(5),0,0};
    fc::PointCapsuleResult output{0x7F801234u,0xA5};
    fc::calculate_point_capsule_fraction_ordinary(output, {}, xyz(10,0,0), sphere, 0);
    check(output.fraction_bits==0x7F801234u && output.inside==0xA5,
        "tiny-radius direct capsule changed raw caller seeds");
    output={bits(1),0xA5};
    fc::calculate_point_capsule_fraction_ordinary(output, {}, xyz(10,0,0), sphere, bits(1));
    check(std::abs(value(output.fraction_bits)-0.4f)<0.000001f && output.inside==0xA5,
        "direct capsule crossing lost fraction or retained inside byte");
    output={bits(.125f),0x80};
    fc::calculate_point_capsule_fraction_ordinary(output, xyz(0,10,0), xyz(10,0,0), sphere, bits(1));
    check(output.fraction_bits==bits(.125f) && output.inside==0x80,
        "direct capsule miss did not retain both caller cells");
    output={0xDEADBEEFu,0xA5};
    fc::calculate_point_capsule_fraction_ordinary(output, xyz(5,0,0), xyz(10,0,0), sphere, bits(1));
    check(output.fraction_bits==0 && output.inside==0xA5,
        "sphere inside path did not retain the separate output byte");
    const std::array<std::uint32_t,6> axis{bits(1),0,0,bits(11),0,0};
    output={bits(1),0xA5};
    fc::calculate_point_capsule_fraction_ordinary(output, xyz(6,.4f,0), {}, axis, bits(.25f));
    check(output.fraction_bits==0 && output.inside==1,
        "short-delta capsule branch did not write zero fraction and byte1");
}
}
int main() {
    try {
        check(std::fegetround()==FE_TONEAREST,"nearest/even rounding required");
        check((_mm_getcsr()&0xFFC0u)==0x1F80u,"masked exceptions and gradual underflow required");
        box_geometry_and_retained_fields(); capsule_geometry(); exceptional_and_native_capsule_boundaries(); ordered_policy_and_failure_retention(); scales_and_unsupported_paths(); direct_capsule_output_contract();
        std::cout<<"point ray checks: "<<checks<<'\n'; return 0;
    } catch(const std::exception& e) {std::cerr<<"point ray failure: "<<e.what()<<'\n';return 1;}
}
