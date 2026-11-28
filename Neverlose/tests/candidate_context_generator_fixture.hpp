#pragma once
#include "fc/candidate_context_generator.hpp"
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
#include <emmintrin.h>

namespace {
using U=std::uint32_t;
unsigned checks{};
void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
U bits(float x){return std::bit_cast<U>(x);}
float number(U x){return std::bit_cast<float>(x);}
float add(float a,float b){return _mm_cvtss_f32(_mm_add_ss(_mm_set_ss(a),_mm_set_ss(b)));}
float mul(float a,float b){return _mm_cvtss_f32(_mm_mul_ss(_mm_set_ss(a),_mm_set_ss(b)));}
template<class F> void unsupported(F f){bool failed=false;try{f();}catch(const fc::UnsupportedCandidateContextGeneratorPath&){failed=true;}check(failed,"expected generator unsupported");}
struct Fixture :fc::CandidateStorageEffects,fc::CandidateEntryCollectionEffects,
    fc::CandidateEntryStateEffects,fc::CandidateContextGeneratorCalls {
    static constexpr U G=0x100000u,B=0x200000u,S=0x300000u,PEB=0x500000u,TIME=0x501000u;
    static constexpr U ENTITY=0x600000u,ET=0x601000u,RESOURCE=0x602000u,RT=0x603000u,
        TRACE=0x604000u,TT=0x605000u,SURFACE=0x606000u,ST=0x607000u,ACTOR=0x608000u,AT=0x609000u,MODEL=0x60A000u;
    std::map<U,std::vector<std::uint8_t>> regions;
    std::vector<std::string> events;
    std::vector<U> sites,reads;
    std::optional<U> missing_byte;
    std::optional<U> missing_operand,fmod_result;
    std::optional<float> wall_x,wall_y;
    std::function<void(U)> at_call;
    std::function<void(U,U,U)> on_trace;
    std::function<void(double,double)> on_fmod;
    std::function<void()> on_fill,on_allocate,on_copy,on_dispose,on_entity,on_index,on_resource,on_handle;
    U allocation=0x800000u,actor_result=ACTOR,index_result=1u,resource_result=MODEL;
    U expected_entity_table=ET,expected_entity_target=0x100Cu,expected_resource_table=RT,expected_resource_target=0x1008u;
    bool player=true,floor=false,log_reads=false;
    unsigned traces{},angles{},resource_calls{},handle_calls{},surface_calls{};
    unsigned epochs_after_handle{};
    std::array<U,18> last_ray{};
    std::array<U,5> ray_padding_seed{};
    fc::CandidateContextGeneratorComponents components{*this,*this};
    Fixture();
    void region(U a,U n,std::uint8_t fill=0){regions.emplace(a,std::vector<std::uint8_t>(n,fill));}
    std::span<std::uint8_t> bind_bytes(U a,U n) override {
        if(log_reads)reads.push_back(a);
        if(missing_byte&&std::uint64_t(a)<=*missing_byte&&std::uint64_t(*missing_byte)<std::uint64_t(a)+n)throw fc::UnsupportedCandidateContextGeneratorPath("fixture missing actual raw bytes");
        auto it=regions.upper_bound(a);if(it==regions.begin()){std::cerr<<"missing "<<std::hex<<a<<" bytes "<<n<<std::dec<<'\n';throw fc::UnsupportedCandidateContextGeneratorPath("fixture raw token absent");}--it;
        const auto off=std::uint64_t(a)-it->first;if(off+n>it->second.size()){std::cerr<<"extent "<<std::hex<<a<<" bytes "<<n<<std::dec<<'\n';throw fc::UnsupportedCandidateContextGeneratorPath("fixture raw extent absent");}
        return std::span(it->second).subspan(static_cast<std::size_t>(off),n);
    }
    U word(U a){const auto v=bind_bytes(a,4);U x;std::memcpy(&x,v.data(),4);return x;}
    void put(U a,U x){const auto v=bind_bytes(a,4);std::memcpy(v.data(),&x,4);}
    void byte(U a,U x){bind_bytes(a,1)[0]=static_cast<std::uint8_t>(x);}
    void fp(U a,float x){put(a,bits(x));}
    U allocate_41da7b7c(U n) override {events.emplace_back("allocate");if(on_allocate)on_allocate();const U out=allocation;allocation+=(n+0xFFu)&~0xFFu;region(out,n,0xDD);return out;}
    void copy_4200c9a0(U dst,U src,U n) override {events.emplace_back("copy");if(on_copy)on_copy();if(n){const auto a=bind_bytes(src,n);const auto b=bind_bytes(dst,n);std::memmove(b.data(),a.data(),n);}}
    void dispose_41da7be5(U a,U n) override {events.emplace_back("dispose");if(on_dispose)on_dispose();check(regions.contains(a),"disposed actual allocation");check(n!=0,"actual dispose byte extent");regions.erase(a);}
    void dispose_aligned_41da7bf3(U,U,U) override {throw std::runtime_error("unused aligned-delete primitive");}
    fc::CandidateCollectionCallFrame frame_for_call(U callee,U site,U parent) override {
        sites.push_back(site);if(at_call)at_call(site);
        switch(callee){
        case 0x4134E3E0u:return{parent-0x18u,0};
        case 0x4146B2E0u:return{parent-0x194u,parent-8u};
        case 0x4146B100u:{const U s=((parent-0x24u)&~15u)-0x70u;for(U n=0;n<4;++n)ray_padding_seed[n]=word(s+0x1Cu+16u*n);ray_padding_seed[4]=word(s+0x54u)&0xFFFF0000u;return{s,parent-0x18u};}
        case 0x413130E0u:return{parent-0x18u,parent-8u};
        case 0x41B68FE0u:return{parent-0x30u,parent-8u};
        case 0x41574070u:return{parent-0x9Cu,0};
        default:throw std::runtime_error("unexpected real child frame");}
    }
    U thread_epoch(U i) override {check(i==0,"actual TLS index");if(handle_calls>0&&resource_calls==0)++epochs_after_handle;return 0;}
    U peb_object() override {return PEB;}
    U instruction_operand_word(U cell) override {
        events.emplace_back("operand");if(missing_operand==cell)throw fc::UnsupportedCandidateContextGeneratorPath("fixture missing actual wrapper operand");
        switch(cell){case 0x4146B591u:case 0x41313165u:return ENTITY;case 0x4146B288u:return TRACE;case 0x41B6908Cu:return RESOURCE;case 0x4146C714u:case 0x4146CA96u:return SURFACE;default:throw std::runtime_error("unexpected runtime operand");}
    }
    U actor_index_virtual28(U) override {throw std::runtime_error("unused common index");}
    U integer_virtual34(U) override {throw std::runtime_error("unused common integer");}
    U float_virtual30_return_bits(U) override {throw std::runtime_error("unused common float");}
    U context_41343b20(U) override {throw std::runtime_error("unused context lookup");}
    U history_index_413341e0(U,U) override {throw std::runtime_error("unused history index");}
    U history_4135f0e0(U,U) override {throw std::runtime_error("unused history lookup");}
    U fallback_414f2d80_eax() override {throw std::runtime_error("unused fallback");}
    void format_41bc0660(U,U,U,U) override {throw std::runtime_error("unused format");}
    void fill_4200cf20(U dst,std::uint8_t value,U n) override {events.emplace_back("fill");if(on_fill)on_fill();auto out=bind_bytes(dst,n);std::fill(out.begin(),out.end(),value);}
    U convar_integer_virtual34_from_target(U,U,U) override {throw std::runtime_error("unused angle convar");}
    std::uint8_t engine_virtual174_al_from_target(U,U,U) override {throw std::runtime_error("unused angle engine");}
    U sin_420338d0_binary32(double a) override {++angles;return bits(static_cast<float>(std::sin(a)));}
    U cos_42030390_binary32(double a) override {++angles;return bits(static_cast<float>(std::cos(a)));}
    U entity_list_virtual0c_from_target(U r,U t,U target,U index) override {check(r==ENTITY&&t==expected_entity_table&&target==expected_entity_target,"actual entity receiver/table/target");check(index==1,"actual entity index");events.emplace_back("entity");if(on_entity)on_entity();return actor_result;}
    U entity_list_virtual10_from_target(U r,U t,U target,U) override {check(r==ENTITY&&t==ET&&target==0x1010u,"captured handle receiver/table/target");++handle_calls;if(on_handle)on_handle();return ACTOR;}
    std::uint8_t actor_virtual278_al_from_target(U r,U t,U target) override {check(r==ACTOR&&t==AT&&target==0x1278u,"captured actor player target");return player?1u:0u;}
    U actor_index_virtual28_from_target(U r,U t,U target) override {check(r==ACTOR+8u&&t==AT&&target==0x1028u,"captured actor index target");if(on_index)on_index();return index_result;}
    U resource_virtual08_from_target(U r,U t,U target,U) override {check(r==RESOURCE&&t==expected_resource_table&&target==expected_resource_target,"captured resource target");++resource_calls;if(on_resource)on_resource();return resource_result;}
    void surface_virtual10_from_target(U r,U t,U target,U,U a1,U a2,U out,U a4) override {check(r==SURFACE&&t==ST&&target==0x2010u,"captured surface target");check(a1==0&&a2==0&&a4==0,"actual surface zero arguments");++surface_calls;fp(out,0.8f);}
    void trace_virtual14_from_target(U r,U t,U target,U ray,U mask,U filter,U out) override;
    U fmod_42031040_binary32(double x,double y) override {events.emplace_back("fmod");if(on_fmod)on_fmod(x,y);return fmod_result.value_or(bits(static_cast<float>(std::fmod(x,y))));}
    void run(U count){fc::generate_candidate_context_history_baseline_ordinary(G,count,{S,0},*this,*this,components,*this);}
    void simple(){byte(G+0x94u,1);}
};
Fixture::Fixture(){
    region(G,0x2000u);region(B,0x10000u,0xA5);region(S-0x10000u,0x20000u,0xA5);
    region(PEB,0x2000u);region(ENTITY,0x10000u);region(0x42000000u,0x530000u);region(0x7FFE0000u,0x1000u);
    put(PEB+0xA8u,0x20u);put(0x4223CA04u,TIME);fp(TIME+0x20u,0.015625f);put(TIME+0x18u,64u);put(0x4223DC24u,64u);put(0x42262700u,0x12345678u);
    put(G+0x25Cu,B);put(G+0x260u,B);put(G+0x264u,B+16u*0x38u);put(G,4);put(G+0x2Cu,1);put(G+0x38u,4);put(G+0x7Cu,1);
    put(ENTITY,ET);put(ET+0xCu,0x100Cu);put(ET+0x10u,0x1010u);put(ACTOR,AT);put(ACTOR+8u,AT);put(AT+0x278u,0x1278u);put(AT+0x28u,0x1028u);
    put(RESOURCE,RT);put(RT+8u,0x1008u);put(TRACE,TT);put(TT+0x14u,0x3014u);put(SURFACE,ST);put(ST+0x10u,0x2010u);
    put(0x424B0028u,0x100u);put(0x424B0020u,0x200u);put(0x42500358u,0x204u);put(0x425007DCu,0x208u);put(0x42500850u,0x20Cu);put(0x424FDD60u,0x210u);
    put(ACTOR+0x200u,0x123u);put(ACTOR+0x210u,0x456u);put(G+0x208u,1);
    fp(G+0x108u,-1);fp(G+0x10Cu,-1);fp(G+0x110u,0);fp(G+0x114u,1);fp(G+0x118u,1);fp(G+0x11Cu,2);
    fp(G+0x104u,10);fp(G+0x120u,10);fp(G+0x128u,0);put(G+0x174u,1);byte(G+0x187u,1);
    fp(G+0x13Cu,0.7f);fp(G+0x148u,18);fp(G+0x158u,100);fp(G+0x15Cu,0);fp(G+0x160u,0);fp(G+0x164u,0);fp(G+0x168u,0);fp(G+0x16Cu,100);
    fp(G+0x17Cu,100);fp(G+0x188u,1);fp(G+0x194u,64);fp(G+0x19Cu,1);
    const std::pair<U,std::vector<U>> literals[]={
        {0x4205A518u,{0x3F000000u}},{0x4205A520u,{0x3F000000u,0x3F000000u,0,0}},
        {0x4205A530u,{0xBF000000u}},{0x4205A534u,{0xC0400000u}},
        {0x4205A540u,{0x7FFFFFFFu,0x7FFFFFFFu,0x7FFFFFFFu,0x7FFFFFFFu}},
        {0x4205A550u,{0x00800000u}},{0x4205A554u,{0x3F800000u}},
        {0x4205A560u,{0x80000000u,0x80000000u,0x80000000u,0x80000000u}},
        {0x4205A584u,{0xC0000000u}},{0x4205A5CCu,{0x34000000u}},
        {0x4205A5D0u,{0x3F800000u,0,0,0}},{0x4205A620u,{0x41F00000u}},{0x4205A628u,{0x3FC00000u}},
        {0x4205A9F8u,{0x40000000u}},{0x4205AC74u,{0x42800000u}},{0x4205AC80u,{0x437A0000u}},
        {0x4205AEB0u,{0x40400000u}},{0x4205AF44u,{0x41900000u}},{0x4206CDBCu,{0x3DCCCCCDu}},
        {0x4206CDC8u,{0,0x40768000u}},{0x4206CDD0u,{0xC3B40000u}},{0x4206CDD4u,{0x43340000u}},
        {0x4206CDD8u,{0x43B40000u}},{0x4206CDDCu,{0xC3340000u}},{0x4206CDE4u,{0x3F8CCCCDu}},
        {0x4206CE04u,{0x3F051EB8u}},{0x4206CE08u,{0x42DC0000u}},{0x4206CE0Cu,{0x3B83126Fu}},
        {0x4206CE10u,{0x3EAE147Bu}},{0x4206CE14u,{0xC0A00000u}},{0x4206CE18u,{0xBE4CCCCDu}},
        {0x4206CF00u,{0x44536000u}},{0x4206CF04u,{0x42B40000u}},{0x4206CF08u,{0x43E10000u,0xC3E10000u}},
        {0x4206CF10u,{0x42580000u,0x42900000u}},{0x4206CFF8u,{0x41100000u}},{0x4206D000u,{0xC1100000u}},
        {0x4206D034u,{0x41000000u}},{0x4206D040u,{0x3C8EFA35u}},
        {0x4206D050u,{0xA0B5ED8Du,0x3EB0C6F7u}},{0x4206D060u,{0xBF000000u,0xBF000000u,0,0}},
        {0x4206DA30u,{0xBF28F5C2u}},{0x4206DB34u,{0x80000000u}},{0x4206DB58u,{0x3F400000u}},
        {0x4206DB5Cu,{0x3FA00000u}},{0x420709C4u,{0x3ECCCCCDu}},{0x420709CCu,{0xBC23D70Au}},
        {0x42072558u,{0x41C80000u}},{0x42076890u,{0x3D000000u}},{0x42076894u,{0xBD000000u}},
        {0x4207744Cu,{0x430C0000u}},{0x42077450u,{0x3EA3D70Bu,0x3F4CCCCDu}},
        {0x42077460u,{0x3F800000u,0x42380000u}},{0x42077470u,{0,0x42800000u}},{0x42077480u,{0x3C800000u}}};
    for(const auto& [a,v]:literals)for(U n=0;n<v.size();++n)put(a+4u*n,v[n]);
}
void Fixture::trace_virtual14_from_target(U r,U t,U target,U ray,U mask,U filter,U out){
    check(r==TRACE&&t==TT&&target==0x3014u,"captured trace receiver/table/target");check(mask!=0,"literal nonzero trace mask");check(filter==G+0x1F4u,"actual movement filter identity");
    ++traces;std::memcpy(last_ray.data(),bind_bytes(ray,72).data(),72);if(on_trace)on_trace(ray,out,traces);
    std::array<float,3> start{},end{},delta{},center{},extent{};for(U n=0;n<3;++n){center[n]=number(word(ray+4u*n));extent[n]=number(word(ray+0x30u+4u*n));start[n]=add(center[n],number(word(ray+0x20u+4u*n)));delta[n]=number(word(ray+0x10u+4u*n));end[n]=add(start[n],delta[n]);}
    auto outbytes=bind_bytes(out,0x54u);std::fill(outbytes.begin(),outbytes.end(),std::uint8_t(0));float fraction=1;
    if(floor&&delta[2]<0&&end[2]<0){fraction=std::clamp(-start[2]/delta[2],0.0f,1.0f);fp(out+0x20u,1);}
    for(U n=0;n<2;++n){const auto wall=n==0?wall_x:wall_y;if(wall&&delta[n]>0&&add(add(center[n],delta[n]),extent[n])>*wall){const float t0=std::clamp((*wall-extent[n]-center[n])/delta[n],0.0f,1.0f);if(t0<fraction){fraction=t0;fp(out+0x18u,0);fp(out+0x1Cu,0);fp(out+0x20u,0);fp(out+0x18u+4u*n,-1);}}}
    for(U n=0;n<3;++n){fp(out+4u*n,start[n]);fp(out+0xCu+4u*n,add(start[n],mul(delta[n],fraction)));}
    fp(out+0x2Cu,fraction);put(out+0x40u,7);
}
} // namespace
