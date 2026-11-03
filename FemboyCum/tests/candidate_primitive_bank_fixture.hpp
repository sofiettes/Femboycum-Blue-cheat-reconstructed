#pragma once
#include "fc/candidate_primitive_bank.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
using U = std::uint32_t;
unsigned checks = 0;
void check(bool value, const char* message) {
    ++checks;
    if (!value) throw std::runtime_error(message);
}
U bits(float value) { return std::bit_cast<U>(value); }
float number(U value) { return std::bit_cast<float>(value); }
float plus(float a, float b) { volatile float r = a + b; return r; }
float minus(float a, float b) { volatile float r = a - b; return r; }
float times(float a, float b) { volatile float r = a * b; return r; }
float quotient(float a, float b) { volatile float r = a / b; return r; }
using Matrix = std::array<float, 12>;
constexpr Matrix identity{1,0,0,0, 0,1,0,0, 0,0,1,0};
constexpr Matrix bone{0.125f,-3.5f,2.25f,11, 4,-0.75f,0.0625f,-9, -2,1.5f,3.25f,6};
constexpr Matrix local{2,0.5f,-1,7, -0.25f,3,0.75f,-5, 1.25f,-2,4,8};
constexpr std::array<float,6> bounds{-1.25f,2.5f,-3.75f, 4.125f,-5.25f,6.5f};
constexpr std::array<float,3> reference{3,-4,7};

struct Failure : std::runtime_error { Failure() : std::runtime_error("fixture binding/call failure") {} };
struct BaseFixture : fc::CandidatePrimitiveStorageEffects {
    static constexpr U s=0x100000, source=0x200000, entries=0x210000;
    static constexpr U output=0x300000, data=0x310000, matrices=0x400000;
    static constexpr U shapes=0x500000, ref=0x600000;
    struct Block { std::vector<std::uint8_t> bytes; bool live=true; };
    std::map<U,Block> blocks;
    std::vector<std::string> events;
    std::vector<std::pair<U,U>> bindings;
    std::vector<std::array<U,3>> fills, copies, frees;
    std::vector<std::array<U,2>> allocations;
    std::optional<U> fail_binding;
    bool short_binding=false;
    std::function<void(BaseFixture&)> allocate_hook,fill_hook,copy_hook,free_hook;
    U next=0x700000;

    void map(U token,U bytes,std::uint8_t seed=0xD3) {
        check(blocks.emplace(token,Block{std::vector<std::uint8_t>(bytes+1,seed),true}).second,"duplicate fixture block");
    }
    std::span<std::uint8_t> raw(U token,U count) {
        for (auto& [base,block] : blocks) {
            const auto offset=static_cast<std::uint64_t>(token)-base;
            if (token>=base && offset+count<block.bytes.size() && block.live)
                return {block.bytes.data()+1+static_cast<std::size_t>(offset),count};
        }
        throw Failure();
    }
    U word(U token) { U value; const auto bytes=raw(token,4); std::memcpy(&value,bytes.data(),4); return value; }
    void put(U token,U value) { const auto bytes=raw(token,4); std::memcpy(bytes.data(),&value,4); }
    void real(U token,float value) { put(token,bits(value)); }
    void matrix(U token,const Matrix& value) { for(U i=0;i<12;++i) real(token+i*4,value[i]); }
    std::vector<std::uint8_t> saved(U token,U count) { const auto b=raw(token,count); return {b.begin(),b.end()}; }
    std::span<std::uint8_t> bind_bytes(U token,U count) override {
        bindings.emplace_back(token,count);
        if(fail_binding && token==*fail_binding) throw Failure();
        auto bytes=raw(token,count);
        if(short_binding && count!=0) return bytes.first(count-1);
        return bytes;
    }
    U allocate_41da7b7c(U) override { throw Failure(); }
    U allocate_aligned_41da7bac(U count,U alignment) override {
        events.emplace_back("allocate"); allocations.push_back({count,alignment});
        if(allocate_hook) allocate_hook(*this);
        const U result=next; next+=0x10000;
        map(result,count,0xCC); return result;
    }
    void fill_4200cf20(U destination,U value,U count) override {
        events.emplace_back("fill"); fills.push_back({destination,value,count});
        if(fill_hook) fill_hook(*this);
        auto bytes=raw(destination,count); std::fill(bytes.begin(),bytes.end(),static_cast<std::uint8_t>(value));
    }
    void copy_4200c9a0(U destination,U source_token,U count) override {
        events.emplace_back("copy"); copies.push_back({destination,source_token,count});
        if(copy_hook) copy_hook(*this);
        const auto input=saved(source_token,count); auto bytes=raw(destination,count);
        std::copy(input.begin(),input.end(),bytes.begin());
    }
    void dispose_41da7be5(U,U) override { throw Failure(); }
    void dispose_aligned_41da7bf3(U allocation,U count,U alignment) override {
        events.emplace_back("free"); frees.push_back({allocation,count,alignment});
        if(free_hook) free_hook(*this);
        blocks.at(allocation).live=false;
    }
    BaseFixture(U count=1,U active=1,U capacity=1,U scale=0x3F800000u) {
        map(s-0x40,0x240,0xA5); map(source,12); map(entries,std::max(count,1u)*64);
        map(output,12); map(data,std::max(capacity,1u)*80); map(matrices,0x300);
        map(shapes,std::max(count,1u)*64); map(ref,12);
        put(source,entries); put(source+4,entries+count*64); put(source+8,entries+count*64);
        put(output,data); put(output+4,data+active*80); put(output+8,data+capacity*80);
        put(s+0xA8,output); put(s+0xAC,matrices); put(s+0xB0,ref); put(s+0xB4,scale);
        for(U i=0;i<count;++i) {
            matrix(entries+i*64,identity); put(entries+i*64+0x30,shapes+i*64); put(entries+i*64+0x34,i);
            put(shapes+i*64,0); for(U j=0;j<6;++j) real(shapes+i*64+8+j*4,bounds[j]); real(shapes+i*64+0x30,1);
        }
        matrix(matrices,identity); for(U i=0;i<3;++i) real(ref+i*4,reference[i]);
    }
    void run() { fc::build_candidate_primitive_bank_ordinary(source,{s},*this); }
    unsigned binding_count(U token,U count) const {
        return static_cast<unsigned>(std::count(bindings.begin(),bindings.end(),std::pair{token,count}));
    }
};

std::array<U,20> oracle(const Matrix& b,const Matrix& l,const std::array<float,6>& endpoints,
    const std::array<float,3>& origin,U scale,U radius,U index) {
    std::array<U,20> result{}; Matrix r{};
    const float sc=number(scale); const bool alternate=std::isnan(sc)||sc<number(0x3F7FFFFEu)||sc>number(0x3F800001u);
    for(unsigned row=0;row<3;++row) for(unsigned lane=0;lane<4;++lane) {
        const float translation=lane==3?b[row*4+3]:0;
        const float x=times(b[row*4],l[lane]);
        const float y=times(b[row*4+1],l[4+lane]);
        const float z=times(b[row*4+2],l[8+lane]);
        r[row*4+lane]=row<2?plus(plus(translation,x),plus(z,y)):plus(plus(z,translation),plus(y,x));
    }
    if(alternate) {
        const float reciprocal=quotient(1,sc);
        for(unsigned row=0;row<3;++row) {
            r[row*4+3]=plus(times(minus(r[row*4+3],origin[row]),reciprocal),origin[row]);
            for(unsigned lane=0;lane<3;++lane) r[row*4+lane]=times(r[row*4+lane],reciprocal);
        }
    }
    for(unsigned i=0;i<12;++i) result[i]=bits(r[i]);
    const float radius_value=number(radius); const bool transformed=std::isnan(radius_value)||radius_value>0;
    for(unsigned row=0;row<3;++row) {
        if(!transformed) { result[12+row]=bits(endpoints[row]); result[15+row]=bits(endpoints[3+row]); continue; }
        const float x=times(endpoints[0],r[row*4]);
        const float y=times(endpoints[1],r[row*4+1]);
        const float z=times(endpoints[2],r[row*4+2]);
        result[12+row]=bits(alternate?plus(plus(y,r[row*4+3]),plus(z,x)):plus(plus(z,r[row*4+3]),plus(y,x)));
        const float maximum_x=alternate?times(endpoints[3],r[row*4]):times(r[row*4],endpoints[3]);
        result[15+row]=bits(plus(plus(maximum_x,r[row*4+3]),plus(times(r[row*4+2],endpoints[5]),times(r[row*4+1],endpoints[4]))));
    }
    result[18]=radius; result[19]=index; return result;
}
void exact_record(BaseFixture& f,U token,const std::array<U,20>& expected) {
    for(U i=0;i<20;++i) check(f.word(token+i*4)==expected[i],"independent scalar primitive oracle");
}
template<class F> void expect_failure(F&& call) {
    bool caught=false;
    try { call(); } catch(const Failure&) { caught=true; }
    check(caught,"expected reached fixture failure");
}


} // namespace
