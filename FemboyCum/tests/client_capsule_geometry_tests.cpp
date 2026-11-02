#include "fc/client_capsule_geometry.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cfenv>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <xmmintrin.h>

namespace {
unsigned checks{};
void check(bool value,const char* message) { ++checks;if(!value)throw std::runtime_error(message); }
using Result=fc::ClientCapsuleResult;using Vector=fc::PointScalarBits3;
using Endpoints=std::array<std::uint32_t,6>;
std::uint32_t bits(float value) { return std::bit_cast<std::uint32_t>(value); }
float number(std::uint32_t value) { return std::bit_cast<float>(value); }
Vector xyz(float x,float y,float z) { return {bits(x),bits(y),bits(z)}; }
std::uint32_t word(const Result& r,std::size_t o) {
    return static_cast<std::uint32_t>(r[o])|(static_cast<std::uint32_t>(r[o+1])<<8)|
        (static_cast<std::uint32_t>(r[o+2])<<16)|(static_cast<std::uint32_t>(r[o+3])<<24);
}
void store(Result& r,std::size_t o,std::uint32_t value) { for(unsigned i=0;i!=4;++i)r[o+i]=static_cast<std::uint8_t>(value>>(8*i)); }
Endpoints endpoints(Vector a,Vector b) { return {a[0],a[1],a[2],b[0],b[1],b[2]}; }
Result seeded() { Result r;r.fill(0xA5);store(r,0,bits(0.125f));r[0x20]=0x37;return r; }
void trace(Result& r,Vector start,Vector delta,Endpoints e,std::uint32_t radius=bits(1)) {
    const auto controls=_mm_getcsr()&~0x3Fu;
    fc::trace_client_capsule_ordinary(r,start,delta,e,radius);
    check((_mm_getcsr()&~0x3Fu)==controls,"client geometry changed FP controls");
}
void preserved_padding(const Result& result,const Result& before) {
    for(std::size_t i=0x1C;i!=0x20;++i)check(result[i]==before[i],"client geometry changed untouched output padding");
}
void near_word(const Result& r,std::size_t o,float expected,const char* message,float epsilon=0.000003f) {
    check(std::fabs(number(word(r,o))-expected)<=epsilon,message);
}
void basic_sphere_body_and_endcaps() {
    for(const auto e:{endpoints(xyz(5,0,0),xyz(5,0,0)),endpoints(xyz(5,-2,0),xyz(5,2,0)),
        endpoints(xyz(5,0,0),xyz(7,0,0)),endpoints(xyz(7,0,0),xyz(5,0,0))}) {
        auto r=seeded();const auto old=r;trace(r,{},xyz(10,0,0),e);
        near_word(r,0,0.4f,"sphere/body/endcap entry fraction differs");
        near_word(r,4,4,"entry endpoint X differs");near_word(r,8,0,"entry endpoint Y differs");near_word(r,0xC,0,"entry endpoint Z differs");
        near_word(r,0x10,-1,"entry normal X differs");near_word(r,0x14,0,"entry normal Y differs");near_word(r,0x18,0,"entry normal Z differs");
        check(r[0x20]==0x37,"ordinary hit incorrectly normalized inside byte");preserved_padding(r,old);
    }
    auto beyond=seeded();trace(beyond,{},xyz(10,0,0),endpoints(xyz(20,0,0),xyz(20,0,0)));
    near_word(beyond,0,1.9f,"client geometry incorrectly clamped infinite forward ray to segment1");
    auto tangent=seeded();trace(tangent,{},xyz(10,0,0),endpoints(xyz(5,1,0),xyz(5,1,0)));
    near_word(tangent,0,0.5f,"sphere zero discriminant tangent was rejected");
    auto body_tangent=seeded();trace(body_tangent,{},xyz(10,0,0),endpoints(xyz(5,-2,1),xyz(5,2,1)));
    check(word(body_tangent,0)==0x7F7FFFFFu,"cylinder zero radial budget was accepted as sphere tangency");
}
void seed_and_partial_write_rules() {
    for(const auto radius:{bits(0.000001f),0u,0x80000000u,bits(-1)}) {
        auto r=seeded();const auto old=r;trace(r,{},xyz(10,0,0),endpoints(xyz(5,0,0),xyz(5,0,0)),radius);
        check(r==old,"tiny/nonpositive radius did not retain every caller seed");
    }
    for(const auto e:{endpoints(xyz(5,3,0),xyz(5,3,0)),endpoints(xyz(5,-2,3),xyz(5,2,3))}) {
        auto r=seeded();auto expected=r;store(expected,0,0x7F7FFFFFu);trace(r,{},xyz(10,0,0),e);
        check(r==expected,"early geometric miss changed more than fraction sentinel");
    }
    auto inside=seeded();const auto old=inside;trace(inside,xyz(5,0,0),{},endpoints(xyz(5,0,0),xyz(5,0,0)));
    check(word(inside,0)==0&&word(inside,4)==bits(5)&&word(inside,8)==0&&word(inside,0xC)==0,
        "zero-delta sphere inside endpoint/fraction differs");
    check(word(inside,0x10)==0&&word(inside,0x14)==0&&word(inside,0x18)==bits(1)&&inside[0x20]==0x37,
        "sphere inside fallback normal or retained inside byte differs");preserved_padding(inside,old);
    auto relative=seeded();trace(relative,xyz(5.5f,0,0),{},endpoints(xyz(5,0,0),xyz(5,0,0)));
    near_word(relative,0x10,1,"sphere zero-delta interior normal did not normalize relative position");
    auto short_miss=seeded();auto miss_expected=short_miss;store(miss_expected,0,bits(1));miss_expected[0x20]=0;
    trace(short_miss,xyz(5,0.4f,0),{},endpoints(xyz(0,0,0),xyz(10,0,0)),bits(0.25f));
    check(short_miss==miss_expected,"short-delta miss did not use raw endpoint residual or exact partial writes");
    auto raw_radius=seeded();trace(raw_radius,xyz(6,0.4f,0),{},endpoints(xyz(1,0,0),xyz(11,0,0)),bits(0.25f));
    check(word(raw_radius,0)==0&&raw_radius[0x20]==1&&word(raw_radius,4)==bits(6)&&word(raw_radius,8)==bits(0.4f),
        "short-delta inside changed raw radius comparison into radius squared");
    near_word(raw_radius,0x14,1,"short-delta interior normal differs");
    for(const auto start:{xyz(-0.5f,0,0),xyz(10.5f,0,0)}) {
        auto r=seeded();trace(r,start,{},endpoints(xyz(0,0,0),xyz(10,0,0)));
        check(word(r,0)==0&&r[0x20]==1,"short-delta endpoint-side inside case missed");
        near_word(r,0x10,number(start[0])<0?-1.0f:1.0f,"short-delta endpoint-side normal differs");
    }
}
Vector permute(Vector v,unsigned axis) {
    if(axis==0)return v;if(axis==1)return {v[2],v[0],v[1]};return {v[1],v[2],v[0]};
}
void independent_axis_capsule_grid() {
    // Analytic capsule cross-section for an orthogonal forward ray. This does
    // not reuse either recovered capsule implementation as an oracle.
    for(unsigned axis=0;axis!=3;++axis)for(const float radius:{0.5f,1.0f,2.0f})
        for(const float y:{-2.75f,-1.25f,-0.75f,0.0f,0.75f,1.25f,2.75f})
            for(const float z:{-5.0f,-3.0f,-2.5f,-1.0f,0.0f,1.0f,2.5f,3.0f,5.0f}) {
                const auto dz=std::max(std::fabs(static_cast<double>(z))-2.0,0.0);
                const auto radial=static_cast<double>(y)*y+dz*dz;
                const auto budget=static_cast<double>(radius)*radius-radial;
                if(budget==0)continue; //Literal tangency branches are tested separately.
                auto r=seeded();const auto old=r;
                const auto start=permute(xyz(-6,y,z),axis),delta=permute(xyz(10,0,0),axis);
                const auto a=permute(xyz(0,0,-2),axis),b=permute(xyz(0,0,2),axis);
                trace(r,start,delta,endpoints(a,b),bits(radius));
                if(budget<0)check(word(r,0)==0x7F7FFFFFu,"analytic outside capsule ray was accepted");
                else {
                    const auto expected=static_cast<float>((6.0-std::sqrt(budget))/10.0);
                    near_word(r,0,expected,"capsule grid fraction disagrees with analytic cross-section",0.00002f);
                    for(unsigned i=0;i!=3;++i)near_word(r,4+i*4,
                        number(start[i])+expected*number(delta[i]),"capsule grid endpoint disagrees with ray",0.0002f);
                    double norm=0;
                    for(unsigned i=0;i!=3;++i){const auto component=number(word(r,0x10+i*4));norm+=static_cast<double>(component)*component;}
                    check(std::fabs(norm-1.0)<0.0001,"ordinary capsule surface normal is not unit length");
                }
                check(r[0x20]==0x37,"ordinary capsule grid changed seeded inside byte");preserved_padding(r,old);
            }
}
void exceptional_inputs_and_degenerate_axes() {
    for(unsigned axis=0;axis!=3;++axis) {
        auto r=seeded();const auto old=r;
        const auto a=permute(xyz(0,0,0),axis),b=permute(xyz(10,0,0),axis);
        trace(r,{}, {},endpoints(a,b));
        check(word(r,0)==0&&r[0x20]==1,"short-delta zero residual inside flag differs");
        double norm=0,dot=0;
        for(unsigned i=0;i!=3;++i){const auto n=number(word(r,0x10+i*4));norm+=static_cast<double>(n)*n;dot+=n*number(b[i]);}
        check(std::fabs(norm-1)<0.00001&&std::fabs(dot)<0.00001,"zero residual fallback normal is not perpendicular/unit");
        preserved_padding(r,old);
    }
    auto nan_radius=seeded();trace(nan_radius,{},xyz(10,0,0),endpoints(xyz(5,0,0),xyz(5,0,0)),0x7FC01234u);
    check(std::isnan(number(word(nan_radius,0)))&&nan_radius[0x20]==0x37,"unordered sphere radius was replaced by finite validation/miss");
    auto nan_delta=seeded();trace(nan_delta,{}, {0x7FC00001u,0,0},endpoints(xyz(5,0,0),xyz(5,0,0)));
    check(std::isnan(number(word(nan_delta,0))),"unordered sphere delta did not follow COMISS branch flags");
    auto small_axis=seeded();trace(small_axis,{},xyz(10,0,0),endpoints(xyz(5,0,0),xyz(5,0.0001f,0)));
    near_word(small_axis,0,0.4f,"axis shorter than.001 did not use actual sphere helper");
}
}
int main() {
    try {
        std::fesetround(FE_TONEAREST);_mm_setcsr(0x1F80);
        basic_sphere_body_and_endcaps();seed_and_partial_write_rules();independent_axis_capsule_grid();
        exceptional_inputs_and_degenerate_axes();
        std::cout<<"client capsule geometry checks: "<<checks<<'\n';return 0;
    } catch(const std::exception& e) {std::cerr<<"client capsule failure after "<<checks<<" checks: "<<e.what()<<'\n';return 1;}
}
