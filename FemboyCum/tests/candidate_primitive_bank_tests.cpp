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
struct Fixture final : fc::CandidatePrimitiveStorageEffects {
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
    std::function<void(Fixture&)> allocate_hook,fill_hook,copy_hook,free_hook;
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
    Fixture(U count=1,U active=1,U capacity=1,U scale=0x3F800000u) {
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
void exact_record(Fixture& f,U token,const std::array<U,20>& expected) {
    for(U i=0;i<20;++i) check(f.word(token+i*4)==expected[i],"independent scalar primitive oracle");
}
template<class F> void expect_failure(F&& call) {
    bool caught=false;
    try { call(); } catch(const Failure&) { caught=true; }
    check(caught,"expected reached fixture failure");
}

void arithmetic_and_scale_cases() {
    constexpr std::array<U,9> scales{0x3F7FFFFDu,0x3F7FFFFEu,0x3F7FFFFFu,0x3F800000u,0x3F800001u,0x3F800002u,0x40000000u,0xBF800000u,0x3E800000u};
    constexpr std::array<U,7> radii{0u,0x80000000u,0xBF800000u,0x3F800000u,0x7F800000u,0x7FC12345u,0xFFC12345u};
    for(U scale:scales) for(U radius:radii) {
        Fixture f(2,2,2,scale); f.matrix(Fixture::matrices,bone);
        for(U i=0;i<2;++i) { f.matrix(Fixture::entries+i*64,local); f.put(Fixture::shapes+i*64+0x30,radius); }
        f.run();
        for(U i=0;i<2;++i) exact_record(f,Fixture::data+i*80,oracle(bone,local,bounds,reference,scale,radius,i));
        check(f.events.empty(),"equal size does not allocate/fill");
        check(f.raw(Fixture::s+3,1)[0]==0xA5,"unused incoming tag byte retained");
        check(f.binding_count(Fixture::s+0xB4,4)==1,"equal path retains initial scale");
    }
    for(U scale:std::array<U,6>{0u,0x80000000u,0x7F800000u,0xFF800000u,0x7FC12345u,0x7FA12345u}) {
        Fixture f(1,1,1,scale); f.real(Fixture::shapes+0x30,-1); f.run();
        for(U i=0;i<6;++i) check(f.word(Fixture::data+0x30+i*4)==bits(bounds[i]),"nonfinite scale box keeps raw endpoints");
        check(f.word(Fixture::data+0x48)==bits(-1),"nonfinite scale raw radius");
        check(f.word(Fixture::s-4)==3 && f.word(Fixture::s-8)==Fixture::s+0x68,"nonfinite scale took real column helper route");
        if(std::isnan(number(scale))) check(std::isnan(number(f.word(Fixture::data))),"NaN reciprocal propagates through matrix");
    }
}

void resize_and_real_growth() {
    for(U count=0;count<=4;++count) for(U active=0;active<=4;++active) {
        Fixture f(count,active,4); const auto tail=f.saved(Fixture::data+count*80,(4-count)*80);
        f.run(); check(f.word(Fixture::output+4)==Fixture::data+count*80,"resize publishes exact active end");
        check(f.saved(Fixture::data+count*80,(4-count)*80)==tail,"resize retains inactive bytes");
        check(f.fills.size()==(count>active?1u:0u),"only in-capacity growth calls fill");
        if(count>active) {
            check(f.fills[0]==std::array<U,3>{Fixture::data+active*80,0,(count-active)*80},"fill cached old end/raw byte count");
            check(f.binding_count(Fixture::s+0xB4,4)==2,"fill path reloads scale");
        } else check(f.binding_count(Fixture::s+0xB4,4)==1,"shrink/equal does not reload scale");
        for(U i=0;i<count;++i) exact_record(f,Fixture::data+i*80,oracle(identity,identity,bounds,reference,bits(1),bits(1),i));
    }
    Fixture growth(2,1,1); growth.run();
    check(growth.events==std::vector<std::string>{"allocate","fill","copy","free"},"bank uses complete real growth order");
    check(growth.allocations[0]==std::array<U,2>{160,16},"real growth count/alignment");
    check(growth.fills[0]==std::array<U,3>{0x700000+80,0,80},"real growth zeros new range");
    check(growth.copies[0]==std::array<U,3>{0x700000,Fixture::data,80},"real growth copies active old bytes");
    check(growth.frees[0]==std::array<U,3>{Fixture::data,80,16},"real growth disposes old allocation");
    check(growth.word(Fixture::output)==0x700000 && growth.word(Fixture::output+4)==0x700000+160,"new descriptor is used by matrix policy");
    check(growth.word(Fixture::s-4)==Fixture::s+3 && growth.word(Fixture::s-8)==2,"exact native growth push cells");
    check(growth.raw(Fixture::s+3,1)[0]==0xA5,"growth never dereferences unused tag");
    for(U i=0;i<2;++i) exact_record(growth,0x700000+i*80,oracle(identity,identity,bounds,reference,bits(1),bits(1),i));

    Fixture changed(1,0,1); changed.fill_hook=[](Fixture& f){f.put(Fixture::s+0xB4,bits(2));}; changed.run();
    exact_record(changed,Fixture::data,oracle(identity,identity,bounds,reference,bits(2),bits(1),0));
    check(changed.word(Fixture::s-4)==3 && changed.word(Fixture::s-8)==Fixture::s+0x68 && changed.word(Fixture::s-12)==Fixture::data,"column exact outgoing argument cells");
}

void rounding_and_raw_counts() {
    constexpr Matrix cancellation{1.0e20f,-1.0e20f,3,0, 1.0e20f,-1.0e20f,3,0, 1.0e20f,-1.0e20f,3,0};
    constexpr Matrix repeated{1,0,0,1, 1,0,0,1, 1,0,0,1};
    for(U scale:std::array<U,2>{bits(1),bits(2)}) {
        Fixture f(1,1,1,scale); f.matrix(Fixture::matrices,cancellation); f.matrix(Fixture::entries,repeated); f.real(Fixture::shapes+0x30,-1);
        f.run(); exact_record(f,Fixture::data,oracle(cancellation,repeated,bounds,reference,scale,bits(-1),0));
        check(f.word(Fixture::data)==bits(0),"row0 retains native cancellation grouping");
        check(f.word(Fixture::data+0x20)==bits(scale==bits(1)?3.0f:1.5f),"row2 uses distinct grouping before reciprocal scale");
    }
    for(U scale:std::array<U,2>{bits(1),bits(2)}) {
        Fixture f(1,1,1,scale); f.matrix(Fixture::matrices,cancellation);
        std::array<float,6> same{1,1,1,1,1,1};
        for(U i=0;i<6;++i) f.real(Fixture::shapes+8+i*4,same[i]);
        f.run(); exact_record(f,Fixture::data,oracle(cancellation,identity,same,reference,scale,bits(1),0));
        check(f.word(Fixture::data+0x30)==bits(scale==bits(1)?3.0f:0.0f),"minimum grouping differs across scale routes");
    }
    for(U seed=1;seed<=17;++seed) {
        Matrix b{},l{};
        for(U i=0;i<12;++i) {
            const auto signed_i=static_cast<int>(i);
            b[i]=static_cast<float>(signed_i-5)*0.10203041f+static_cast<float>(seed)*0.07182819f;
            l[i]=static_cast<float>(7-signed_i)*0.31916273f-static_cast<float>(seed)*0.01314159f;
        }
        for(U scale:std::array<U,3>{0x3F7FFFFDu,bits(1),0x3F800002u}) {
            Fixture f(1,1,1,scale); f.matrix(Fixture::matrices,b); f.matrix(Fixture::entries,l); f.run();
            exact_record(f,Fixture::data,oracle(b,l,bounds,reference,scale,bits(1),0));
        }
    }
    Fixture signed_length; signed_length.put(Fixture::output+4,Fixture::data-80); signed_length.run();
    check(signed_length.events.empty() && signed_length.word(Fixture::output+4)==Fixture::data+80,"negative SAR count selects unsigned shrink");
    Fixture signed_capacity(1,0,1); signed_capacity.put(Fixture::output+8,Fixture::data-80); signed_capacity.run();
    check(signed_capacity.events==std::vector<std::string>{"fill"},"negative capacity raw count remains unsigned sufficient");
    Fixture negative_source; negative_source.put(Fixture::source+4,Fixture::entries-64);
    bool rejected=false;
    try{negative_source.run();}catch(const fc::UnsupportedCandidateStoragePath&){rejected=true;}
    check(rejected && negative_source.events.empty(),"wrapped desired count reaches real growth length boundary");
    check(negative_source.word(Fixture::s-8)==0xFFFFFFFFu && negative_source.word(Fixture::output+4)==Fixture::data+80,"raw desired request and earlier descriptor retained");
    Fixture unread_tag(2,1,1); unread_tag.fail_binding=Fixture::s+3; unread_tag.run();
    check(unread_tag.allocations.size()==1,"otherwise-uninitialized tag byte needs no readable binding");
    check((reinterpret_cast<std::uintptr_t>(unread_tag.raw(0x700000,16).data())&15u)!=0,"aligned x86 token uses deliberately unaligned host backing");
}

void sequential_aliases() {
    for(U vector_offset:std::array<U,2>{8,0x14}) {
        Fixture f; const U args=Fixture::s-0x20;
        f.put(args,Fixture::data); f.put(args+4,Fixture::data+vector_offset); f.put(args+8,3);
        f.real(Fixture::data+vector_offset,1); f.real(Fixture::data+vector_offset+4,2); f.real(Fixture::data+vector_offset+8,3);
        check(fc::write_candidate_primitive_column_return_bits_ordinary(args,f)==3,"column full EAX return");
        check(f.word(Fixture::data+0xC)==bits(1),"column first live read");
        check(f.word(Fixture::data+0x1C)==bits(vector_offset==8?1.0f:2.0f),"column X store precedes Y read");
        check(f.word(Fixture::data+0x2C)==bits(vector_offset==8?3.0f:2.0f),"column Y store precedes Z read");
    }
    Fixture shifted; shifted.matrix(Fixture::matrices,bone);
    shifted.put(Fixture::output,Fixture::matrices+0x10); shifted.put(Fixture::output+4,Fixture::matrices+0x10+80); shifted.put(Fixture::output+8,Fixture::matrices+0x10+80);
    Matrix overwritten=bone; std::copy_n(bone.begin()+4,4,overwritten.begin()+8); shifted.run();
    exact_record(shifted,Fixture::matrices+0x10,oracle(overwritten,identity,bounds,reference,bits(1),bits(1),0));

    Fixture radius_alias; const U aliased_shape=Fixture::data+0x1C;
    radius_alias.put(Fixture::entries+0x30,aliased_shape); radius_alias.put(aliased_shape,0);
    radius_alias.real(aliased_shape+0x30,1);
    constexpr Matrix diagonal{2,0,0,0, 0,3,0,0, 0,0,4,5}; radius_alias.matrix(Fixture::matrices,diagonal);
    radius_alias.run();
    check(radius_alias.word(Fixture::data+0x48)==bits(1) && radius_alias.word(Fixture::data+0x4C)==0,"radius copied before index overwrites fresh radius cell");
    for(U i=0;i<2;++i) {
        check(radius_alias.word(Fixture::data+0x30+i*12)==bits(0),"fresh nonpositive radius selects raw endpoint X");
        check(radius_alias.word(Fixture::data+0x34+i*12)==bits(4),"fresh shape/max reads observe earlier endpoint writes");
        check(radius_alias.word(Fixture::data+0x38+i*12)==bits(5),"raw aliased endpoint Z");
    }
}

void cached_and_fresh_descriptors() {
    for(U scale:std::array<U,2>{bits(1),bits(2)}) {
        Fixture f(2,0,2,scale);
        constexpr U changed_descriptor=0x330000, changed_data=0x340000;
        f.map(changed_descriptor,12); f.map(changed_data,160);
        f.put(changed_descriptor,changed_data); f.put(changed_descriptor+4,changed_data+160); f.put(changed_descriptor+8,changed_data+160);
        f.fill_hook=[](Fixture& state){state.put(Fixture::s+0xA8,changed_descriptor);};
        f.run();
        exact_record(f,Fixture::data,oracle(identity,identity,bounds,reference,scale,bits(1),0));
        check(f.word(Fixture::output+4)==Fixture::data+160,"fill still publishes cached original destination end");
        if(scale==bits(1)) {
            exact_record(f,Fixture::data+80,oracle(identity,identity,bounds,reference,scale,bits(1),1));
            check(f.word(changed_data+80)==0xD3D3D3D3u,"unscaled iteration retains original descriptor");
            check(f.binding_count(Fixture::s+0xA8,4)==1 && f.binding_count(Fixture::s+0x14,4)==0,"unscaled path caches descriptor and register end");
        } else {
            exact_record(f,changed_data+80,oracle(identity,identity,bounds,reference,scale,bits(1),1));
            check(f.word(Fixture::data+80)==0 && f.word(changed_data)==0xD3D3D3D3u,"reciprocal backedge reload redirects only second primitive");
            check(f.binding_count(Fixture::s+0xA8,4)==3,"reciprocal path reloads descriptor even on final exit");
            check(f.binding_count(Fixture::s+0x14,4)==3,"reciprocal end has one native store and two live reads");
        }
        check(f.binding_count(Fixture::source+4,4)==2,"both paths capture source end after resize");
    }
    Fixture changed_scale(2,1,1);
    changed_scale.allocate_hook=[](Fixture& state){state.put(Fixture::s+0xB4,bits(0.25f));};
    changed_scale.run();
    for(U i=0;i<2;++i) exact_record(changed_scale,0x700000+i*80,oracle(identity,identity,bounds,reference,bits(0.25f),bits(1),i));
    check(changed_scale.binding_count(Fixture::s+0xB4,4)==2,"real growth return reloads current scale");
}

void failure_prefixes() {
    Fixture initial; initial.fail_binding=Fixture::s+0xA8;
    const auto original=initial.saved(Fixture::data,80); expect_failure([&]{initial.run();});
    check(initial.bindings.front()==std::pair<U,U>{Fixture::s+0xB4,4},"scale precedes destination-argument acquisition");
    check(initial.saved(Fixture::data,80)==original && initial.events.empty(),"missing first descriptor keeps prefix");

    Fixture rows; rows.matrix(Fixture::matrices,bone); rows.fail_binding=Fixture::matrices+0x10;
    const auto untouched=rows.saved(Fixture::data,80); expect_failure([&]{rows.run();});
    check(rows.saved(Fixture::data,80)==untouched,"both initial rows load before either output store");
    rows.fail_binding=Fixture::matrices+0x20; expect_failure([&]{rows.run();});
    for(U i=0;i<8;++i) check(rows.word(Fixture::data+i*4)==bits(bone[i]),"first two copied rows survive third-row failure");
    check(rows.word(Fixture::data+0x20)==0xD3D3D3D3u,"third row remains incoming on failed read");

    Fixture alignment(1,0,1); alignment.put(Fixture::s+0xAC,Fixture::matrices+4);
    bool unaligned=false; try{alignment.run();}catch(const fc::UnsupportedCandidatePrimitiveBankPath&){unaligned=true;}
    check(unaligned && alignment.events==std::vector<std::string>{"fill"},"alignment failure follows actual resize");
    check(alignment.word(Fixture::output+4)==Fixture::data+80 && alignment.word(Fixture::data)==0,"resize writes precede native MOVAPS rejection");

    Fixture fill(1,0,1); fill.fill_hook=[](Fixture& f){f.put(Fixture::data,0x12345678);throw Failure();};
    expect_failure([&]{fill.run();});
    check(fill.word(Fixture::data)==0x12345678 && fill.word(Fixture::output+4)==Fixture::data,"partial actual fill retains write before end publication");
    check(fill.word(Fixture::s-4)==80 && fill.word(Fixture::s-8)==0 && fill.word(Fixture::s-12)==Fixture::data,"failed fill keeps native pushes");

    Fixture allocation(2,1,1); allocation.allocate_hook=[](Fixture&){throw Failure();};
    expect_failure([&]{allocation.run();});
    check(allocation.word(Fixture::output)==Fixture::data && allocation.word(Fixture::output+4)==Fixture::data+80,"failed real growth leaves old descriptor");
    check(allocation.word(Fixture::s-4)==Fixture::s+3 && allocation.word(Fixture::s-8)==2,"failed allocation retains growth call cells");

    Fixture reference_z(1,1,1,bits(2)); reference_z.fail_binding=Fixture::ref+8;
    expect_failure([&]{reference_z.run();});
    check(reference_z.word(Fixture::s+0x68)==0xA5A5A5A5 && reference_z.word(Fixture::s+0x70)==0xA5A5A5A5,"reference Z read precedes XY and Z scratch publication");
    check(reference_z.word(Fixture::data)==bits(1) && reference_z.word(Fixture::data+0x48)==0xD3D3D3D3u,"composed matrix precedes reference failure and radius write");

    Fixture column; const U args=Fixture::s-0x20; column.put(args,Fixture::data);column.put(args+4,Fixture::ref);column.put(args+8,3);column.fail_binding=Fixture::ref+4;
    expect_failure([&]{fc::write_candidate_primitive_column_return_bits_ordinary(args,column);});
    check(column.word(Fixture::data+0xC)==bits(reference[0]) && column.word(Fixture::data+0x1C)==0xD3D3D3D3u,"column throw exposes only first store");

    Fixture short_input; short_input.short_binding=true; bool incomplete=false;
    try{short_input.run();}catch(const fc::UnsupportedCandidatePrimitiveBankPath&){incomplete=true;}
    check(incomplete && short_input.events.empty(),"incomplete pure storage binding is explicit unsupported");
}
} // namespace

int main() {
    try {
        const auto saved=_mm_getcsr();
        check((saved&0xFFC0u)==0x1F80u,"strict masked nearest/even gradual-underflow SSE environment");
        arithmetic_and_scale_cases(); resize_and_real_growth(); rounding_and_raw_counts(); sequential_aliases(); cached_and_fresh_descriptors(); failure_prefixes();
        std::cout<<checks<<" checks passed\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr<<"check "<<checks<<": "<<error.what()<<'\n'; return 1;
    }
}
