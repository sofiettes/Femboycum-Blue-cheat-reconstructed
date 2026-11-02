#include "fc/scalar_trace_x86.hpp"
#include "fc/scalar_trace.hpp"
#if !FC_SCALAR_TRACE_X86_SUPPORTED
#error This fixture requires Microsoft x86 on Windows.
#endif
#include <array>
#include <cfenv>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <xmmintrin.h>

namespace {
unsigned checks{};
void check(bool value,const char* text){if(!value)throw std::runtime_error(text);++checks;}
template<class To,class From> To pointer_bits(From from) noexcept {
    static_assert(sizeof(To)==sizeof(From));To result{};std::memcpy(&result,&from,sizeof(result));return result;
}
std::uint32_t word(const void* pointer,std::size_t offset) {
    std::uint32_t result{};std::memcpy(&result,static_cast<const std::uint8_t*>(pointer)+offset,4);return result;
}
void put(void* pointer,std::size_t offset,std::uint32_t value){std::memcpy(static_cast<std::uint8_t*>(pointer)+offset,&value,4);}
void contents_abi();void trace_abi();void clip_abi();void alternate_abi();
struct Fixture;
struct Object{const std::uintptr_t* table{};Fixture* owner{};};
struct Fixture {
    std::array<std::uintptr_t,6> table{};
    Object object;
    std::array<std::uint32_t,20> ray_words{
        0x3F800000,0x40000000,0x40400000,0,
        0xC0800000,0x40A00000,0xC0C00000,0,
        0x80000000,0x7F800001,0x7FC12345,0,
        0x3E800000,0x3F000000,0x3F400000,0,
        0x89ABCDEF,0x0000A580,0,0};
    fc::PointScalarBits3 point{0x80000000,0x7F800001,0x7FC12345};
    std::uint32_t mask{0xFEDCBA98},argument{0x12345678},contents_result{0x89ABCDEF};
    std::uint32_t* expected_entity_output{};
    void* expected_output{};
    bool bad{},partial{};
    unsigned trace_calls{},clip_calls{},alternate_calls{},contents_calls{};
    Fixture* nested{};
    Fixture(){table[0]=pointer_bits<std::uintptr_t>(&contents_abi);table[3]=pointer_bits<std::uintptr_t>(&clip_abi);
        table[5]=pointer_bits<std::uintptr_t>(&trace_abi);object.table=table.data();object.owner=this;}
    fc::PointScalarActorRay ray() const {
        fc::PointScalarActorRay value;
        value.start={ray_words[0],ray_words[1],ray_words[2]};value.delta={ray_words[4],ray_words[5],ray_words[6]};
        value.start_offset={ray_words[8],ray_words[9],ray_words[10]};value.extents={ray_words[12],ray_words[13],ray_words[14]};
        value.transform_token=ray_words[16];value.is_ray=0x80;value.swept=0xA5;return value;
    }
};
std::uint32_t __cdecl contents_helper(void* self,const void* point,std::uint32_t mask,void* output) noexcept {
    auto& object=*static_cast<Object*>(self);auto& f=*object.owner;++f.contents_calls;
    if(self!=&f.object||mask!=f.mask||output!=f.expected_entity_output)f.bad=true;
    for(std::size_t i=0;i<3;++i)if(word(point,i*4)!=f.point[i])f.bad=true;
    if(output)put(output,0,0xCAFEBABE);
    return f.contents_result;
}
void __cdecl trace_helper(void* self,const void* ray,std::uint32_t mask,void* argument,void* output,
                          std::uint32_t kind) noexcept {
    auto& object=*static_cast<Object*>(self);auto& f=*object.owner;
    if(kind==0)++f.trace_calls;else if(kind==1)++f.clip_calls;else ++f.alternate_calls;
    if(self!=&f.object||mask!=f.mask||reinterpret_cast<std::uintptr_t>(argument)!=f.argument||output!=f.expected_output||
       (reinterpret_cast<std::uintptr_t>(ray)&15u)!=0)f.bad=true;
    for(std::size_t i=0;i<f.ray_words.size();++i)if(word(ray,i*4)!=f.ray_words[i])f.bad=true;
    // The pinned clip implementation temporarily writes/restores Ray+40.
    const auto transform=word(ray,0x40);
    put(const_cast<void*>(ray),0x40,0xDEADBEEF);
    if(word(ray,0x40)!=0xDEADBEEF)f.bad=true;
    put(const_cast<void*>(ray),0x40,transform);
    if(f.nested){
        auto* nested=f.nested;f.nested=nullptr;
        std::array<std::uint8_t,0x54> inner{};nested->expected_output=inner.data();
        fc::ScalarTraceX86 backend(&nested->object);
        backend.trace_ray(nested->ray(),nested->mask,nested->argument,inner);
        for(std::size_t i=0;i<f.ray_words.size();++i)if(word(ray,i*4)!=f.ray_words[i])f.bad=true;
    }
    if(!f.partial)std::memset(output,0xA0+static_cast<int>(kind),0x54);
    put(output,0x2C,0x3E800000);put(output,0x4C,0x76543210);
}
__declspec(naked) void contents_abi(){__asm{
    mov eax,esp
    push dword ptr[eax+12]
    push dword ptr[eax+8]
    push dword ptr[eax+4]
    push ecx
    call contents_helper
    add esp,16
    ret 12
}}
__declspec(naked) void trace_abi(){__asm{
    mov eax,esp
    push 0
    push dword ptr[eax+16]
    push dword ptr[eax+12]
    push dword ptr[eax+8]
    push dword ptr[eax+4]
    push ecx
    call trace_helper
    add esp,24
    ret 16
}}
__declspec(naked) void clip_abi(){__asm{
    mov eax,esp
    push 1
    push dword ptr[eax+16]
    push dword ptr[eax+12]
    push dword ptr[eax+8]
    push dword ptr[eax+4]
    push ecx
    call trace_helper
    add esp,24
    ret 16
}}
__declspec(naked) void alternate_abi(){__asm{
    mov eax,esp
    push 2
    push dword ptr[eax+16]
    push dword ptr[eax+12]
    push dword ptr[eax+8]
    push dword ptr[eax+4]
    push ecx
    call trace_helper
    add esp,24
    ret 16
}}

void abi_and_outputs(){
    Fixture f;fc::ScalarTraceX86 backend(&f.object);auto ray=f.ray();std::array<std::uint8_t,0x64> output{};
    f.expected_output=output.data();
    std::uintptr_t before{},after{};
    __asm mov before,esp
    for(unsigned i=0;i<64;++i){
        output.fill(0xD7);backend.trace_ray(ray,f.mask,f.argument,output);
        check(word(output.data(),0x2C)==0x3E800000&&word(output.data(),0x4C)==0x76543210,"trace result pointer/order differs");
        for(std::size_t j=0x54;j<output.size();++j)check(output[j]==0xD7,"trace output exceeded caller capacity");
        backend.clip_ray_to_entity(ray,f.mask,f.argument,output);
        check(output[0]==0xA1,"clip used another vtable slot");
        check(backend.point_contents(f.point,f.mask)==f.contents_result,"contents return lost high bits");
    }
    __asm mov after,esp
    check(before==after,"thiscall stack cleanup differs");
    check(!f.bad&&f.trace_calls==64&&f.clip_calls==64&&f.contents_calls==64,"ECX/arguments/ray packing differ");
    check(ray.transform_token==0x89ABCDEF,"engine wire mutation changed the logical ray input");
    std::uint32_t entity{};f.expected_entity_output=&entity;
    check(backend.point_contents(f.point,f.mask,&entity)==f.contents_result&&entity==0xCAFEBABE,"contents entity output differs");
    f.partial=true;output.fill(0xD7);backend.trace_ray(ray,f.mask,f.argument,output);
    for(std::size_t i=0;i<0x54;++i)if(!(i>=0x2C&&i<0x30)&&!(i>=0x4C&&i<0x50))
        check(output[i]==0xD7,"adapter cleared untouched native output bytes");
    f.table[5]=pointer_bits<std::uintptr_t>(&alternate_abi);
    backend.trace_ray(ray,f.mask,f.argument,output);
    check(f.alternate_calls==1&&!f.bad,"adapter cached the original virtual entry");
}
void nested_and_invalid(){
    Fixture outer,inner;outer.nested=&inner;inner.mask=0x1234;inner.argument=0x98765432;
    inner.ray_words[0]=0x41200000;
    fc::ScalarTraceX86 backend(&outer.object);std::array<std::uint8_t,0x54> output{};outer.expected_output=output.data();
    backend.trace_ray(outer.ray(),outer.mask,outer.argument,output);
    check(outer.trace_calls==1&&inner.trace_calls==1&&!outer.bad&&!inner.bad,"nested calls reused wire storage");
    bool rejected{};try{fc::ScalarTraceX86 absent(nullptr);}catch(const std::invalid_argument&){rejected=true;}
    check(rejected,"null interface accepted");
    for(const auto slot : {0u,3u,5u}){
        Fixture missing;missing.table[slot]=0;rejected=false;
        try{fc::ScalarTraceX86 invalid(&missing.object);}catch(const std::invalid_argument&){rejected=true;}
        check(rejected,"missing interface capability accepted");
    }
    std::array<std::uint8_t,0x53> small{};rejected=false;
    try{backend.trace_ray(outer.ray(),outer.mask,outer.argument,small);}catch(const std::invalid_argument&){rejected=true;}
    check(rejected&&outer.trace_calls==1,"short output reached native call");
    outer.table[5]=0;rejected=false;
    try{backend.trace_ray(outer.ray(),outer.mask,outer.argument,output);}catch(const std::invalid_argument&){rejected=true;}
    check(rejected,"removed virtual target was used");
}

struct ControllerEffects final : fc::ScalarTraceEffects {
    Fixture& fixture;
    fc::ScalarTraceX86 backend;
    unsigned environment_calls{},lookups{},clips{},filters{};
    explicit ControllerEffects(Fixture& value):fixture(value),backend(&value.object){}
    bool environment_matches(fc::ScalarTraceEnvironment) override {++environment_calls;return true;}
    void engine_virtual14(const fc::PointScalarActorRay& ray,std::uint32_t mask,fc::PointScalarToken filter,
                           std::span<std::uint8_t> output) override {backend.trace_ray(ray,mask,filter,output);}
    std::int32_t maximum_entities() override {return 1;}
    bool external_checksum_matches() override {return true;}
    fc::PointScalarToken entity_by_index(std::uint32_t index) override {
        check(index==1,"controller lookup index differs");++lookups;return fixture.argument;
    }
    bool entity_vtable_present(fc::PointScalarToken) override {return true;}
    bool entity_virtual278(fc::PointScalarToken) override {return true;}
    std::int32_t entity_index(fc::PointScalarToken) override {return 1;}
    bool entity_virtual24(fc::PointScalarToken) override {return false;}
    bool entity_body_check(fc::PointScalarToken) override {return true;}
    bool filter_virtual0(fc::PointScalarToken filter,fc::PointScalarToken entity,std::uint32_t mask) override {
        check(filter==fixture.argument&&entity==fixture.argument&&mask==fixture.mask,"controller filter arguments differ");
        ++filters;return true;
    }
    std::uint32_t bounds_offset() override {return 0x100;}
    std::uint32_t origin_offset() override {return 0x200;}
    std::uint32_t read_word(fc::PointScalarToken,std::uint32_t offset) override {
        if(offset==0x11C||offset==0x110)return 0;
        if(offset==0x208)return 0x40400000;
        throw std::runtime_error("unexpected controller scalar property");
    }
    fc::PointScalarBits2 read_pair(fc::PointScalarToken,std::uint32_t offset) override {
        if(offset==0x108||offset==0x114)return {};
        if(offset==0x200)return {0x40400000,0x40000000};
        throw std::runtime_error("unexpected controller vector property");
    }
    void engine_virtual0c(const fc::PointScalarActorRay& ray,std::uint32_t mask,fc::PointScalarToken entity,
                           fc::ScalarTraceScratch& output) override {
        ++clips;fixture.expected_output=output.bytes.data();
        backend.clip_ray_to_entity(ray,mask,entity,output.bytes);
        // This authored engine target explicitly fills every output byte.
        fc::scalar_trace_mark_written(output,0,output.bytes.size());
    }
};
void real_controller_bridge(){
    Fixture f;
    f.ray_words={0x3F800000,0x40000000,0x40400000,0,
                 0x40800000,0,0,0,0,0,0,0,0,0,0,0,0,0x101,0,0};
    std::array<std::uint8_t,12> start{},end{};
    put(start.data(),0,0x3F800000);put(start.data(),4,0x40000000);put(start.data(),8,0x40400000);
    put(end.data(),0,0x40A00000);put(end.data(),4,0x40000000);put(end.data(),8,0x40400000);
    std::array<std::uint8_t,0x54> output{};f.expected_output=output.data();
    ControllerEffects effects(f);
    fc::ScalarTraceInputs inputs{start,end,f.mask,f.argument,output};
    fc::trace_scalar_ray_ordinary(inputs,effects);
    check(!f.bad&&f.trace_calls==1&&effects.environment_calls==1,"real primary controller did not reach ABI target");
    check(word(output.data(),0x2C)==0x3E800000,"real primary output did not reach caller");
    output.fill(0);put(output.data(),0xC,0x40400000);put(output.data(),0x10,0x40000000);
    put(output.data(),0x14,0x40400000);put(output.data(),0x2C,0x3DCCCCCD);
    fc::clip_scalar_entities_ordinary(inputs,effects);
    check(!f.bad&&f.clip_calls==1&&effects.clips==1&&effects.lookups==1&&effects.filters==1,
          "real clipping controller did not reach ABI target");
    check(output[0]==0xA1&&word(output.data(),0x2C)==0x3E800000,
          "real clipping controller lost accepted native output or used initial fraction instead of ratio");
}
}
int main(){try{
    check(std::fegetround()==FE_TONEAREST,"nearest/even is required");
    check((_mm_getcsr()&0xFFC0u)==0x1F80u,"masked SSE exceptions and gradual underflow are required");
    abi_and_outputs();nested_and_invalid();real_controller_bridge();std::cout<<"scalar trace x86 checks: "<<checks<<'\n';return 0;}
    catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}}
