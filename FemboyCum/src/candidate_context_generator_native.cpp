#include "fc/candidate_context_generator.hpp"
#include <array>
#include <bit>
#include <cstring>
#include <emmintrin.h>
#include <limits>

namespace fc {
CandidateContextGeneratorPrimitiveEntry::CandidateContextGeneratorPrimitiveEntry(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& abi)
    :native_(abi.primitive_context(call)),abi_(abi),
    eax_(abi.reg(CandidateNativeRegister::Eax)),ebx_(abi.reg(CandidateNativeRegister::Ebx)),
    ecx_(abi.reg(CandidateNativeRegister::Ecx)),edx_(abi.reg(CandidateNativeRegister::Edx)),
    esi_(abi.reg(CandidateNativeRegister::Esi)),edi_(abi.reg(CandidateNativeRegister::Edi)),
    ebp_(abi.reg(CandidateNativeRegister::Ebp)),esp_(abi.reg(CandidateNativeRegister::Esp)){}
const CandidateNativePrimitiveCallContext& CandidateContextGeneratorPrimitiveEntry::native() const noexcept{return native_;}
const CandidateNativeDeferredWord& CandidateContextGeneratorPrimitiveEntry::reg(CandidateNativeRegister r) const{
    switch(r){
    case CandidateNativeRegister::Eax:return eax_;case CandidateNativeRegister::Ebx:return ebx_;
    case CandidateNativeRegister::Ecx:return ecx_;case CandidateNativeRegister::Edx:return edx_;
    case CandidateNativeRegister::Esi:return esi_;case CandidateNativeRegister::Edi:return edi_;
    case CandidateNativeRegister::Ebp:return ebp_;case CandidateNativeRegister::Esp:return esp_;
    }throw UnsupportedCandidateContextGeneratorPath("invalid native primitive register");
}
std::span<const std::uint8_t> CandidateContextGeneratorPrimitiveEntry::stack_bytes(std::uint32_t p,std::uint32_t n)const{return abi_.read_stack_bytes(p,n);}
class CandidateContextGeneratorNativeDispatch final {
public:
    static CandidateContextGeneratorPrimitiveEntry entry(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& abi){return CandidateContextGeneratorPrimitiveEntry(call,abi);}
};
std::uint32_t CandidateContextGeneratorCalls::allocate_41da7b7c_with_abi(const CandidateContextGeneratorPrimitiveEntry&){throw UnsupportedCandidateContextGeneratorPath("native generator actual primitive/data binding absent");}
void CandidateContextGeneratorCalls::fill_4200cf20_with_abi(const CandidateContextGeneratorPrimitiveEntry&){throw UnsupportedCandidateContextGeneratorPath("native generator actual primitive/data binding absent");}
void CandidateContextGeneratorCalls::copy_4200c9a0_with_abi(const CandidateContextGeneratorPrimitiveEntry&){throw UnsupportedCandidateContextGeneratorPath("native generator actual primitive/data binding absent");}
void CandidateContextGeneratorCalls::dispose_41da7be5_with_abi(const CandidateContextGeneratorPrimitiveEntry&){throw UnsupportedCandidateContextGeneratorPath("native generator actual primitive/data binding absent");}
std::uint32_t CandidateContextGeneratorCalls::entity_list_virtual0c_from_target_with_abi(const CandidateContextGeneratorPrimitiveEntry&,std::uint32_t,std::uint32_t){throw UnsupportedCandidateContextGeneratorPath("native generator actual primitive/data binding absent");}
std::uint32_t CandidateContextGeneratorCalls::entity_list_virtual10_from_target_with_abi(const CandidateContextGeneratorPrimitiveEntry&,std::uint32_t,std::uint32_t){throw UnsupportedCandidateContextGeneratorPath("native generator actual primitive/data binding absent");}
std::uint8_t CandidateContextGeneratorCalls::actor_virtual278_al_from_target_with_abi(const CandidateContextGeneratorPrimitiveEntry&,std::uint32_t,std::uint32_t){throw UnsupportedCandidateContextGeneratorPath("native generator actual primitive/data binding absent");}
std::uint32_t CandidateContextGeneratorCalls::actor_index_virtual28_from_target_with_abi(const CandidateContextGeneratorPrimitiveEntry&,std::uint32_t,std::uint32_t){throw UnsupportedCandidateContextGeneratorPath("native generator actual primitive/data binding absent");}
std::uint32_t CandidateContextGeneratorCalls::resource_virtual08_from_target_with_abi(const CandidateContextGeneratorPrimitiveEntry&,std::uint32_t,std::uint32_t){throw UnsupportedCandidateContextGeneratorPath("native generator actual primitive/data binding absent");}
void CandidateContextGeneratorCalls::surface_virtual10_from_target_with_abi(const CandidateContextGeneratorPrimitiveEntry&,std::uint32_t,std::uint32_t){throw UnsupportedCandidateContextGeneratorPath("native generator actual primitive/data binding absent");}
void CandidateContextGeneratorCalls::trace_virtual14_from_target_with_abi(const CandidateContextGeneratorPrimitiveEntry&,std::uint32_t,std::uint32_t){throw UnsupportedCandidateContextGeneratorPath("native generator actual primitive/data binding absent");}
std::uint32_t CandidateContextGeneratorCalls::fmod_42031040_binary32_with_abi(const CandidateContextGeneratorPrimitiveEntry&){throw UnsupportedCandidateContextGeneratorPath("native generator actual primitive/data binding absent");}
std::uint32_t CandidateContextGeneratorCalls::tls_array_word_for_fs2c_load(std::uint32_t){throw UnsupportedCandidateContextGeneratorPath("native generator actual primitive/data binding absent");}
namespace {
using U=std::uint32_t;using F=__m128;using Frame=CandidateCollectionCallFrame;
using Common=CandidateEntryCollectionEffects;using Components=CandidateContextGeneratorComponents;
using Operands=WrapperInstructionOperands;using Abi=CandidateNativeAbiState;
using Boundary=CandidateNativeCallBoundary;using Register=CandidateNativeRegister;
struct Flags {bool carry{},zero{},sign{},overflow{};};
U mask(unsigned width) noexcept{return width==8?0xFFu:width==16?0xFFFFu:0xFFFFFFFFu;}
Flags test_flags(U value,unsigned width=32) noexcept {value&=mask(width);return{false,value==0,(value&(U(1)<<(width-1)))!=0,false};}
Flags sub_flags(U left,U right,unsigned width=32) noexcept {
    const U m=mask(width),top=U(1)<<(width-1);left&=m;right&=m;const U result=(left-right)&m;
    return{left<right,result==0,(result&top)!=0,((left^right)&(left^result)&top)!=0};
}
Flags add_flags(U left,U right,unsigned width=32) noexcept {
    const U m=mask(width),top=U(1)<<(width-1);left&=m;right&=m;const U result=(left+right)&m;
    return{std::uint64_t(left)+right>m,result==0,(result&top)!=0,((~(left^right))&(left^result)&top)!=0};
}
U shift(U value,U count,unsigned width,bool left,bool arithmetic,Flags& flags) noexcept {
    count&=31u;value&=mask(width);if(!count)return value;U result{};
    if(left)result=count>=width?0u:(value<<count)&mask(width);
    else if(arithmetic){const U signed_value=(value&(U(1)<<(width-1)))?value|~mask(width):value;result=std::bit_cast<U>(std::bit_cast<std::int32_t>(signed_value)>>count)&mask(width);}
    else result=count>=width?0u:value>>count;
    const bool carry=count>width?false:((value>>(left?width-count:count-1))&1u)!=0;
    flags=test_flags(result,width);flags.carry=carry;
    flags.overflow=count==1&&(left?(((result>>(width-1))&1u)!=U(carry)):(!arithmetic&&((value>>(width-1))&1u)!=0));return result;
}
std::int32_t si(U x) noexcept{return std::bit_cast<std::int32_t>(x);}
U raw(std::int32_t x) noexcept{return std::bit_cast<U>(x);}
F scalar(U x) noexcept{return _mm_castsi128_ps(_mm_cvtsi32_si128(si(x)));}
U low(F x) noexcept{return raw(_mm_cvtsi128_si32(_mm_castps_si128(x)));}
std::uint64_t low64(F x) noexcept{const auto a=std::bit_cast<std::array<U,4>>(x);return a[0]|std::uint64_t(a[1])<<32;}
F pair(std::uint64_t x) noexcept{return _mm_castsi128_ps(_mm_set_epi32(0,0,si(U(x>>32)),si(U(x))));}
Flags float_flags(F left,F right,bool wide=false) noexcept {
    bool ge,equal;
    if(wide){const auto a=_mm_castps_pd(left),b=_mm_castps_pd(right);ge=(_mm_movemask_pd(_mm_cmpge_sd(a,b))&1)!=0;equal=(_mm_movemask_pd(_mm_or_pd(_mm_cmpeq_sd(a,b),_mm_cmpunord_sd(a,b)))&1)!=0;}
    else{ge=(_mm_movemask_ps(_mm_cmpge_ss(left,right))&1)!=0;equal=(_mm_movemask_ps(_mm_or_ps(_mm_cmpeq_ss(left,right),_mm_cmpunord_ss(left,right)))&1)!=0;}
    return{!ge,equal,false,false};
}

class Memory {
    Abi& abi_;
    std::span<const std::uint8_t> bytes(U a,U n,bool stack){auto view=stack?abi_.read_stack_bytes(a,n):storage.read_bytes(a,n);if(view.size()!=n)throw UnsupportedCandidateContextGeneratorPath("native generator read extent");return view;}
    void write(U a,std::span<const std::uint8_t> value,bool stack){if(stack)abi_.write_stack_bytes(a,value);else storage.write_bytes(a,value);}
    U integer(U a,U n,bool stack){const auto v=bytes(a,n,stack);U x{};for(U i=0;i<n;++i)x|=U(v[i])<<(i*8u);return x;}
    void integer_put(U a,U x,U n,bool stack){std::array<std::uint8_t,4> b{};for(U i=0;i<n;++i)b[i]=static_cast<std::uint8_t>(x>>(i*8u));write(a,std::span(b).first(n),stack);}
    F pair_load(U a,bool stack){const auto v=bytes(a,8,stack);std::uint64_t x;std::memcpy(&x,v.data(),8);return pair(x);}
    F vector_load(U a,bool aligned,bool stack){if(aligned&&(a&15u))throw UnsupportedCandidateContextGeneratorPath("unaligned native vector load");const auto v=bytes(a,16,stack);F x;std::memcpy(&x,v.data(),16);return x;}
    void pair_put(U a,std::uint64_t x,bool stack){const auto b=std::bit_cast<std::array<std::uint8_t,8>>(x);write(a,b,stack);}
    void vector_put(U a,F x,bool aligned,bool stack){if(aligned&&(a&15u))throw UnsupportedCandidateContextGeneratorPath("unaligned native vector store");const auto b=std::bit_cast<std::array<std::uint8_t,16>>(x);write(a,b,stack);}
public:
    CandidateStorageEffects& storage;
    explicit Memory(Abi& abi):abi_(abi),storage(abi.storage()){}
    U byte(U a){return integer(a,1,false);}U half(U a){return integer(a,2,false);}U word(U a){return integer(a,4,false);}
    U stack_byte(U a){return integer(a,1,true);}U stack_half(U a){return integer(a,2,true);}U stack_word(U a){return integer(a,4,true);}
    void put_byte(U a,U x){integer_put(a,x,1,false);}void put_half(U a,U x){integer_put(a,x,2,false);}void put(U a,U x){integer_put(a,x,4,false);}
    void stack_put_byte(U a,U x){integer_put(a,x,1,true);}void stack_put_half(U a,U x){integer_put(a,x,2,true);}void stack_put(U a,U x){integer_put(a,x,4,true);}
    F s(U a){return scalar(word(a));}F p(U a){return pair_load(a,false);}F f(U a,bool aligned=false){return vector_load(a,aligned,false);}
    F stack_s(U a){return scalar(stack_word(a));}F stack_p(U a){return pair_load(a,true);}F stack_f(U a,bool aligned=false){return vector_load(a,aligned,true);}
    void put64(U a,std::uint64_t x){pair_put(a,x,false);}void putf(U a,F x,bool aligned=false){vector_put(a,x,aligned,false);}
    void stack_put64(U a,std::uint64_t x){pair_put(a,x,true);}void stack_putf(U a,F x,bool aligned=false){vector_put(a,x,aligned,true);}
};
void divide(U& eax,U& edx,U divisor){const auto d=si(divisor);const auto v=std::bit_cast<std::int64_t>((std::uint64_t(edx)<<32)|eax);if(d==0||(v==std::numeric_limits<std::int64_t>::min()&&d==-1))throw UnsupportedCandidateContextGeneratorPath("native generator divide fault");const auto q=v/d;if(q<std::numeric_limits<std::int32_t>::min()||q>std::numeric_limits<std::int32_t>::max())throw UnsupportedCandidateContextGeneratorPath("native generator divide quotient overflow");eax=raw(static_cast<std::int32_t>(q));edx=raw(static_cast<std::int32_t>(v%d));}
void divide(CandidateNativeDeferredWord& eax,CandidateNativeDeferredWord& edx,U divisor){U a=eax.read(),d=edx.read();divide(a,d,divisor);eax=a;edx=d;}
Frame validate_frame(U callee,const Boundary& call,U parent,Abi& abi,Common& common,bool formal){
    const auto frame=common.frame_for_call(callee,call.instruction,parent);
    if(frame.stack_base!=abi.reg(Register::Esp).read()||(formal&&frame.frame_pointer!=abi.reg(Register::Ebp).read()))throw UnsupportedCandidateContextGeneratorPath("native child frame does not match source prefix");return frame;
}
void cookie_native(const Boundary& call,Abi& abi,Memory& m){
    (void)abi.primitive_context(call);
    if(abi.reg(Register::Ecx).read()!=m.word(0x42262700u))throw UnsupportedCandidateContextGeneratorPath("actual cookie comparison reaches nonreturning failure runtime");
    abi.return_from_closed(call.return_eip,0u);
}
void grow_native(const Boundary&,U,Abi&,Common&,Components&,Operands&);
void movement_native(const Boundary&,U,Abi&,Common&,Components&,Operands&);
void trace_native(const Boundary&,U,Abi&,Common&,Components&,Operands&);
void handle_native(const Boundary&,U,Abi&,Common&,Components&,Operands&);
void resource_native(const Boundary&,U,Abi&,Common&,Components&,Operands&);
void classify_native(const Boundary&,U,Abi&,Common&,Components&,Operands&);
void grow_native(const Boundary& call,U parent_origin,Abi& abi,Common& common,Components& components,Operands& operands) {
    (void)parent_origin;(void)common;(void)components;(void)operands;
    (void)abi.primitive_context(call);Memory m(abi);
    if(abi.reg(Register::Esp).read()!=call.entry_esp)throw UnsupportedCandidateContextGeneratorPath("native entry ESP differs from CALL boundary");
    [[maybe_unused]] auto& eax=abi.reg(Register::Eax);
    [[maybe_unused]] auto& ebx=abi.reg(Register::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Register::Ecx);
    [[maybe_unused]] auto& edx=abi.reg(Register::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Register::Esi);
    [[maybe_unused]] auto& edi=abi.reg(Register::Edi);
    [[maybe_unused]] auto& esp=abi.reg(Register::Esp);
    [[maybe_unused]] auto& ebp=abi.reg(Register::Ebp);
    Frame frame{};
    [[maybe_unused]] U epoch{};
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] U captured_resource_table{};
    [[maybe_unused]] F xmm0{};
    [[maybe_unused]] F xmm1{};
    [[maybe_unused]] F xmm2{};
    [[maybe_unused]] F xmm3{};
    [[maybe_unused]] F xmm4{};
    [[maybe_unused]] F xmm5{};
    [[maybe_unused]] F xmm6{};
    [[maybe_unused]] F xmm7{};
    [[maybe_unused]] Flags flags{};
    abi.push_word(ebp.read()); //4134E3E0
    abi.push_word(ebx.read()); //4134E3E1
    abi.push_word(edi.read()); //4134E3E2
    abi.push_word(esi.read()); //4134E3E3
    abi.push_word(eax.read());frame=validate_frame(0x4134E3E0u,call,parent_origin,abi,common,false); //4134E3E4
    ebp=m.stack_word(esp+0x18); //4134E3E5
    flags=sub_flags(ebp.read(),0x4924925u,32); //4134E3E9
    if(!flags.carry)goto label_4134E4FB; //4134E3EF
    esi=ecx; //4134E3F5
    ebx=m.word(ecx); //4134E3F7
    eax=m.word(ecx+8); //4134E3F9
    {const U left=eax.read(),right=ebx.read();const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4134E3FC
    eax=shift(eax.read(),3u,32,false,true,flags); //4134E3FE
    ecx=eax.read()*0xb6db6db7u; //4134E401
    eax=ecx; //4134E407
    eax=shift(eax.read(),1u,32,false,false,flags); //4134E409
    edx=0x4924924u; //4134E40B
    edi=0x4924924u; //4134E410
    {const U left=edi.read(),right=eax.read();const U result=left-right;flags=sub_flags(left,right,32);edi=result;} //4134E415
    {const U left=eax.read(),right=ecx.read();const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4134E417
    flags=sub_flags(eax.read(),ebp.read(),32); //4134E419
    if(flags.carry||flags.zero){eax=ebp;} //4134E41B
    flags=sub_flags(ecx.read(),edi.read(),32); //4134E41E
    if(!flags.carry&&!flags.zero){eax=edx;} //4134E420
    flags=sub_flags(eax.read(),0x4924925u,32); //4134E423
    if(!flags.carry)goto label_4134E4F6; //4134E428
    ebp=m.word(esi+4); //4134E42E
    ecx=eax.read()*0x38u; //4134E431
    flags=sub_flags(eax.read(),0x4au,32); //4134E434
    m.stack_put(esp,ecx.read()); //4134E437
    if(flags.carry)goto label_4134E45E; //4134E43A
    flags=sub_flags(eax.read(),0x4924924u,32); //4134E43C
    if(!flags.carry)goto label_4134E4F6; //4134E441
    eax=(ecx+0x23); //4134E447
    abi.push_word(eax.read()); //4134E44A
    {const auto nested=abi.begin_call(0x4134E44Bu,5u);try{auto entry=CandidateContextGeneratorNativeDispatch::entry(nested,abi);const auto result=components.calls.allocate_41da7b7c_with_abi(entry);abi.complete_opaque_call(nested);eax=result;}catch(...){abi.fail_opaque_call(nested);throw;}} //4134E44B
    {const U left=esp.read(),right=4u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //4134E450
    edi=(eax+0x23); //4134E453
    {const U result=(edi.read_masked(0xFFFFFFE0u)&4294967264u);flags=test_flags(result,32);edi=result;} //4134E456
    m.put(edi-4,eax.read()); //4134E459
    goto label_4134E471; //4134E45C
label_4134E45E:;
    flags=test_flags(eax.read()&eax.read(),32); //4134E45E
    if(flags.zero)goto label_4134E46F; //4134E460
    abi.push_word(ecx.read()); //4134E462
    {const auto nested=abi.begin_call(0x4134E463u,5u);try{auto entry=CandidateContextGeneratorNativeDispatch::entry(nested,abi);const auto result=components.calls.allocate_41da7b7c_with_abi(entry);abi.complete_opaque_call(nested);eax=result;}catch(...){abi.fail_opaque_call(nested);throw;}} //4134E463
    {const U left=esp.read(),right=4u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //4134E468
    edi=eax; //4134E46B
    goto label_4134E471; //4134E46D
label_4134E46F:;
    {flags=test_flags(0u,32);edi=0u;} //4134E46F
label_4134E471:;
    {const U left=ebp.read(),right=ebx.read();const U result=left-right;flags=sub_flags(left,right,32);ebp=result;} //4134E471
    ebp=shift(ebp.read(),3u,32,false,true,flags); //4134E473
    ecx=ebp.read()*0xb6db6db7u; //4134E476
    ebx=m.stack_word(esp+0x18); //4134E47C
    eax=ebx; //4134E480
    {const U left=eax.read(),right=ecx.read();const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4134E482
    if(flags.zero)goto label_4134E49A; //4134E484
    ecx=ecx.read()*0x38u; //4134E486
    {const U left=ecx.read(),right=edi.read();const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4134E489
    eax=eax.read()*0x38u; //4134E48B
    abi.push_word(eax.read()); //4134E48E
    abi.push_word(0u); //4134E48F
    abi.push_word(ecx.read()); //4134E491
    {const auto nested=abi.begin_call(0x4134E492u,5u);try{auto entry=CandidateContextGeneratorNativeDispatch::entry(nested,abi);components.calls.fill_4200cf20_with_abi(entry);abi.complete_opaque_call(nested);}catch(...){abi.fail_opaque_call(nested);throw;}} //4134E492
    {const U left=esp.read(),right=0xcu;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //4134E497
label_4134E49A:;
    eax=m.word(esi); //4134E49A
    ecx=m.word(esi+4); //4134E49C
    {const U left=ecx.read(),right=eax.read();const U result=left-right;flags=sub_flags(left,right,32);ecx=result;} //4134E49F
    abi.push_word(ecx.read()); //4134E4A1
    abi.push_word(eax.read()); //4134E4A2
    abi.push_word(edi.read()); //4134E4A3
    {const auto nested=abi.begin_call(0x4134E4A4u,5u);try{auto entry=CandidateContextGeneratorNativeDispatch::entry(nested,abi);components.calls.copy_4200c9a0_with_abi(entry);abi.complete_opaque_call(nested);}catch(...){abi.fail_opaque_call(nested);throw;}} //4134E4A4
    {const U left=esp.read(),right=0xcu;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //4134E4A9
    ecx=m.word(esi); //4134E4AC
    flags=test_flags(ecx.read()&ecx.read(),32); //4134E4AE
    if(flags.zero)goto label_4134E4DA; //4134E4B0
    eax=m.word(esi+8); //4134E4B2
    {const U left=eax.read(),right=ecx.read();const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4134E4B5
    flags=sub_flags(eax.read(),0x1000u,32); //4134E4B7
    if(flags.carry)goto label_4134E4D0; //4134E4BC
    edx=m.word(ecx-4); //4134E4BE
    {const U left=ecx.read(),right=U(-4);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4134E4C1
    {const U left=ecx.read(),right=edx.read();const U result=left-right;flags=sub_flags(left,right,32);ecx=result;} //4134E4C4
    flags=sub_flags(ecx.read(),0x20u,32); //4134E4C6
    if(!flags.carry)goto label_4134E500; //4134E4C9
    {const U left=eax.read(),right=0x23u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4134E4CB
    ecx=edx; //4134E4CE
label_4134E4D0:;
    abi.push_word(eax.read()); //4134E4D0
    abi.push_word(ecx.read()); //4134E4D1
    {const auto nested=abi.begin_call(0x4134E4D2u,5u);try{auto entry=CandidateContextGeneratorNativeDispatch::entry(nested,abi);components.calls.dispose_41da7be5_with_abi(entry);abi.complete_opaque_call(nested);}catch(...){abi.fail_opaque_call(nested);throw;}} //4134E4D2
    {const U left=esp.read(),right=8u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //4134E4D7
label_4134E4DA:;
    m.put(esi,edi.read()); //4134E4DA
    eax=ebx.read()*0x38u; //4134E4DC
    {const U left=eax.read(),right=edi.read();const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4134E4DF
    m.put(esi+4,eax.read()); //4134E4E1
    eax=m.stack_word(esp); //4134E4E4
    {const U left=eax.read(),right=edi.read();const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4134E4E7
    m.put(esi+8,eax.read()); //4134E4E9
    {const U left=esp.read(),right=4u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //4134E4EC
    esi=abi.pop_word(); //4134E4EF
    edi=abi.pop_word(); //4134E4F0
    ebx=abi.pop_word(); //4134E4F1
    ebp=abi.pop_word(); //4134E4F2
    abi.return_from_closed(call.return_eip,8u);return; //4134E4F3
label_4134E4F6:;
    {const auto nested=abi.begin_call(0x4134E4F6u,5u);(void)nested;throw UnsupportedCandidateContextGeneratorPath("actual history-vector length/header failure");} //4134E4F6
label_4134E4FB:;
    {const auto nested=abi.begin_call(0x4134E4FBu,5u);(void)nested;throw UnsupportedCandidateContextGeneratorPath("actual history-vector length/header failure");} //4134E4FB
label_4134E500:;
    {const auto nested=abi.begin_call(0x4134E500u,5u);(void)nested;throw UnsupportedCandidateContextGeneratorPath("actual history-vector length/header failure");} //4134E500
}
void trace_native(const Boundary& call,U parent_origin,Abi& abi,Common& common,Components& components,Operands& operands) {
    (void)parent_origin;(void)common;(void)components;(void)operands;
    (void)abi.primitive_context(call);Memory m(abi);
    if(abi.reg(Register::Esp).read()!=call.entry_esp)throw UnsupportedCandidateContextGeneratorPath("native entry ESP differs from CALL boundary");
    [[maybe_unused]] auto& eax=abi.reg(Register::Eax);
    [[maybe_unused]] auto& ebx=abi.reg(Register::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Register::Ecx);
    [[maybe_unused]] auto& edx=abi.reg(Register::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Register::Esi);
    [[maybe_unused]] auto& edi=abi.reg(Register::Edi);
    [[maybe_unused]] auto& esp=abi.reg(Register::Esp);
    [[maybe_unused]] auto& ebp=abi.reg(Register::Ebp);
    Frame frame{};
    [[maybe_unused]] U epoch{};
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] U captured_resource_table{};
    [[maybe_unused]] F xmm0{};
    [[maybe_unused]] F xmm1{};
    [[maybe_unused]] F xmm2{};
    [[maybe_unused]] F xmm3{};
    [[maybe_unused]] F xmm4{};
    [[maybe_unused]] F xmm5{};
    [[maybe_unused]] F xmm6{};
    [[maybe_unused]] F xmm7{};
    [[maybe_unused]] Flags flags{};
    abi.push_word(ebp.read()); //4146B100
    ebp=esp; //4146B101
    abi.push_word(ebx.read()); //4146B103
    abi.push_word(edi.read()); //4146B104
    abi.push_word(esi.read()); //4146B105
    {const U result=(esp.read_masked(0xFFFFFFF0u)&4294967280u);flags=test_flags(result,32);esp=result;} //4146B106
    {const U left=esp.read(),right=0x70u;const U result=left-right;flags=sub_flags(left,right,32);esp=result;}frame=validate_frame(0x4146B100u,call,parent_origin,abi,common,true); //4146B109
    edx=ecx; //4146B10C
    esi=m.stack_word(ebp+0x14); //4146B10E
    eax=m.stack_word(ebp+8); //4146B111
    ecx=m.stack_word(ebp+0xc); //4146B114
    edi=m.word(0x42262700); //4146B117
    {const U left=edi.read(),right=ebp.read();const U result=left^right;flags=test_flags(result,32);edi=result;} //4146B11D
    m.stack_put(esp+0x68,edi.read()); //4146B11F
    xmm5=m.s(ecx+8); //4146B123
    xmm4=m.s(eax+8); //4146B128
    xmm5=_mm_sub_ss(xmm5,xmm4); //4146B12D
    m.stack_put(esp+0x28,low(xmm5)); //4146B131
    m.stack_put(esp+0x50,0u); //4146B137
    xmm5=_mm_mul_ss(xmm5,xmm5); //4146B13F
    xmm0=m.s(edx+0x14); //4146B143
    xmm3=m.s(edx+0x20); //4146B148
    xmm2=xmm3; //4146B14D
    xmm2=_mm_sub_ss(xmm2,xmm0); //4146B150
    xmm1=m.s(0x4205a518); //4146B154
    xmm2=_mm_mul_ss(xmm2,xmm1); //4146B15C
    m.stack_put(esp+0x48,low(xmm2)); //4146B160
    xmm2=_mm_mul_ss(xmm2,xmm2); //4146B166
    xmm0=_mm_add_ss(xmm0,xmm3); //4146B16A
    xmm3=m.p(eax); //4146B16E
    xmm6=m.p(ecx); //4146B172
    xmm6=_mm_sub_ps(xmm6,xmm3); //4146B176
    m.stack_put64(esp+0x20,low64(xmm6)); //4146B179
    xmm6=_mm_mul_ps(xmm6,xmm6); //4146B17E
    xmm5=_mm_add_ss(xmm5,xmm6); //4146B181
    xmm6=_mm_shuffle_ps(xmm6,xmm6,0x55); //4146B185
    xmm6=_mm_add_ss(xmm6,xmm5); //4146B189
    xmm5=_mm_xor_ps(xmm5,xmm5); //4146B18D
    flags=float_flags(xmm6,xmm5,false); //4146B190
    xmm1=_mm_mul_ss(xmm1,xmm0); //4146B193
    m.stack_put_byte(esp+0x55,U(!flags.zero)); //4146B197
    xmm1=_mm_add_ss(xmm1,xmm4); //4146B19C
    xmm4=m.p(edx+0xc); //4146B1A0
    xmm6=m.p(edx+0x18); //4146B1A5
    xmm7=xmm6; //4146B1AA
    xmm7=_mm_sub_ps(xmm7,xmm4); //4146B1AD
    xmm5=m.f(0x4205a520,true); //4146B1B0
    xmm7=_mm_mul_ps(xmm7,xmm5); //4146B1B7
    m.stack_put64(esp+0x40,low64(xmm7)); //4146B1BA
    xmm7=_mm_mul_ps(xmm7,xmm7); //4146B1BF
    xmm2=_mm_add_ss(xmm2,xmm7); //4146B1C2
    xmm7=_mm_shuffle_ps(xmm7,xmm7,0x55); //4146B1C6
    xmm7=_mm_add_ss(xmm7,xmm2); //4146B1CA
    xmm2=_mm_xor_ps(xmm2,xmm2); //4146B1CE
    xmm2=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm2),xmm7)); //4146B1D1
    flags=float_flags(xmm2,m.p(0x4206d050),true); //4146B1D5
    m.stack_put_byte(esp+0x54,U(flags.carry)); //4146B1DD
    xmm4=_mm_add_ps(xmm4,xmm6); //4146B1E2
    xmm5=_mm_mul_ps(xmm5,xmm4); //4146B1E5
    xmm5=_mm_add_ps(xmm5,xmm3); //4146B1E8
    m.stack_put64(esp+0x10,low64(xmm5)); //4146B1EB
    m.stack_put(esp+0x18,low(xmm1)); //4146B1F0
    xmm4=_mm_mul_ps(xmm4,m.f(0x4206d060)); //4146B1F6
    xmm0=_mm_mul_ss(xmm0,m.s(0x4205a530)); //4146B1FD
    m.stack_put64(esp+0x30,low64(xmm4)); //4146B205
    m.stack_put(esp+0x38,low(xmm0)); //4146B20A
    eax=common.peb_object(); //4146B210
    ecx=m.word(eax+0xa8); //4146B216
    {const U left=ecx.read(),right=m.word(eax+0xa4);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4146B21C
    {const U left=ecx.read(),right=m.word(eax+0xb8);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4146B222
    {const U left=ecx.read(),right=m.word(eax+0xbc);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4146B228
    {const U left=ecx.read(),right=m.word(eax+0x64);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4146B22E
    edi=m.stack_word(ebp+0x10); //4146B231
    eax=0x8c2b81f4u; //4146B234
    {const U left=eax.read(),right=0x6dac3bu;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146B239
    {const U left=eax.read(),right=0x14b15126u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146B23E
    {const U left=eax.read(),right=0x23bb5b28u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146B243
    {const U left=eax.read(),right=0x28610214u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146B248
    {const U left=eax.read(),right=0x74bda648u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146B24D
    {const U left=eax.read(),right=0x77cdddf3u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146B252
    m.stack_put(esp+0xc,eax.read()); //4146B257
    flags=sub_flags(m.stack_word(esp+0xc),ecx.read(),32); //4146B25B
    if(!(flags.zero))throw UnsupportedCandidateContextGeneratorPath("reached generator dependency cold/pointer/index branch"); //4146B25F
    eax=operands.instruction_operand_word(0x4146B288u); //4146B287
    goto label_4146B2AA; //4146B2A8
label_4146B2AA:;
    m.stack_put(esp+0xc,eax.read()); //4146B2AA
    ecx=m.stack_word(esp+0xc); //4146B2AE
    {const U left=edx.read(),right=0xf8u;const U result=left+right;flags=add_flags(left,right,32);edx=result;} //4146B2B2
    eax=m.word(ecx); //4146B2B8
    ebx=(esp+0x10); //4146B2BA
    abi.push_word(esi.read()); //4146B2BE
    abi.push_word(edx.read()); //4146B2BF
    abi.push_word(edi.read()); //4146B2C0
    abi.push_word(ebx.read()); //4146B2C1
    {const U table=eax;const U target=m.word(table+0x14u);const auto nested=abi.begin_call(0x4146B2C2u,3u);try{auto entry=CandidateContextGeneratorNativeDispatch::entry(nested,abi);components.calls.trace_virtual14_from_target_with_abi(entry,table,target);abi.complete_opaque_call(nested);}catch(...){abi.fail_opaque_call(nested);throw;}} //4146B2C2
    ecx=m.stack_word(esp+0x68); //4146B2C5
    {const U left=ecx.read(),right=ebp.read();const U result=left^right;flags=test_flags(result,32);ecx=result;} //4146B2C9
    {const auto nested=abi.begin_call(0x4146B2CBu,5u);cookie_native(nested,abi,m);} //4146B2CB
    esp=(ebp-0xc); //4146B2D0
    esi=abi.pop_word(); //4146B2D3
    edi=abi.pop_word(); //4146B2D4
    ebx=abi.pop_word(); //4146B2D5
    ebp=abi.pop_word(); //4146B2D6
    abi.return_from_closed(call.return_eip,0x10u);return; //4146B2D7
}
void handle_native(const Boundary& call,U parent_origin,Abi& abi,Common& common,Components& components,Operands& operands) {
    (void)parent_origin;(void)common;(void)components;(void)operands;
    (void)abi.primitive_context(call);Memory m(abi);
    if(abi.reg(Register::Esp).read()!=call.entry_esp)throw UnsupportedCandidateContextGeneratorPath("native entry ESP differs from CALL boundary");
    [[maybe_unused]] auto& eax=abi.reg(Register::Eax);
    [[maybe_unused]] auto& ebx=abi.reg(Register::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Register::Ecx);
    [[maybe_unused]] auto& edx=abi.reg(Register::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Register::Esi);
    [[maybe_unused]] auto& edi=abi.reg(Register::Edi);
    [[maybe_unused]] auto& esp=abi.reg(Register::Esp);
    [[maybe_unused]] auto& ebp=abi.reg(Register::Ebp);
    Frame frame{};
    [[maybe_unused]] U epoch{};
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] U captured_resource_table{};
    [[maybe_unused]] F xmm0{};
    [[maybe_unused]] F xmm1{};
    [[maybe_unused]] F xmm2{};
    [[maybe_unused]] F xmm3{};
    [[maybe_unused]] F xmm4{};
    [[maybe_unused]] F xmm5{};
    [[maybe_unused]] F xmm6{};
    [[maybe_unused]] F xmm7{};
    [[maybe_unused]] Flags flags{};
    abi.push_word(ebp.read()); //413130E0
    ebp=esp; //413130E1
    abi.push_word(esi.read()); //413130E3
    {const U left=esp.read(),right=0xcu;const U result=left-right;flags=sub_flags(left,right,32);esp=result;}frame=validate_frame(0x413130E0u,call,parent_origin,abi,common,true); //413130E4
    eax=m.word(0x42262700); //413130E7
    {const U left=eax.read(),right=ebp.read();const U result=left^right;flags=test_flags(result,32);eax=result;} //413130EC
    m.stack_put(ebp-8,eax.read()); //413130EE
    eax=common.peb_object(); //413130F1
    edx=m.word(eax+0xa8); //413130F7
    {const U left=edx.read(),right=m.word(eax+0xa4);const U result=left+right;flags=add_flags(left,right,32);edx=result;} //413130FD
    {const U left=edx.read(),right=m.word(eax+0xb8);const U result=left+right;flags=add_flags(left,right,32);edx=result;} //41313103
    {const U left=edx.read(),right=m.word(eax+0xbc);const U result=left+right;flags=add_flags(left,right,32);edx=result;} //41313109
    {const U left=edx.read(),right=m.word(eax+0x64);const U result=left+right;flags=add_flags(left,right,32);edx=result;} //4131310F
    eax=0xbd2c7ecbu; //41313112
    eax=std::rotr(eax.read(),int(8u&31u)); //41313117
    {const U left=eax.read(),right=0x489493e8u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4131311A
    {const U left=eax.read(),right=0x43f4248au;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4131311F
    {const U left=eax.read(),right=0x6a880aa7u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //41313124
    (void)0; //41313129
    {const U left=eax.read(),right=0x2b526fbbu;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4131312C
    m.stack_put(ebp-0x10,eax.read()); //41313135
    flags=sub_flags(m.stack_word(ebp-0x10),edx.read(),32); //41313138
    if(!(flags.zero))throw UnsupportedCandidateContextGeneratorPath("reached generator dependency cold/pointer/index branch"); //4131313B
    eax=operands.instruction_operand_word(0x41313165u); //41313164
    m.stack_put(ebp-0xc,eax.read()); //41313187
    eax=m.stack_word(ebp-0xc); //4131318A
    abi.push_word(eax.read()); //4131318D
    edx=esp; //4131318E
    ecx=m.word(ecx); //41313190
    m.put(edx,ecx.read()); //41313192
    edx=m.word(eax); //41313194
    ecx=eax; //41313196
    {const U table=edx;const U target=m.word(table+0x10u);const auto nested=abi.begin_call(0x41313198u,3u);try{auto entry=CandidateContextGeneratorNativeDispatch::entry(nested,abi);const auto result=components.calls.entity_list_virtual10_from_target_with_abi(entry,table,target);abi.complete_opaque_call(nested);eax=result;}catch(...){abi.fail_opaque_call(nested);throw;}} //41313198
    esi=eax; //4131319B
    ecx=m.stack_word(ebp-8); //4131319D
    {const U left=ecx.read(),right=ebp.read();const U result=left^right;flags=test_flags(result,32);ecx=result;} //413131A0
    {const auto nested=abi.begin_call(0x413131A2u,5u);cookie_native(nested,abi,m);} //413131A2
    eax=esi; //413131A7
    esp=(ebp-4); //413131A9
    esi=abi.pop_word(); //413131AC
    ebp=abi.pop_word(); //413131AD
    abi.return_from_closed(call.return_eip,0u);return; //413131AE
}
void resource_native(const Boundary& call,U parent_origin,Abi& abi,Common& common,Components& components,Operands& operands) {
    (void)parent_origin;(void)common;(void)components;(void)operands;
    (void)abi.primitive_context(call);Memory m(abi);
    if(abi.reg(Register::Esp).read()!=call.entry_esp)throw UnsupportedCandidateContextGeneratorPath("native entry ESP differs from CALL boundary");
    [[maybe_unused]] auto& eax=abi.reg(Register::Eax);
    [[maybe_unused]] auto& ebx=abi.reg(Register::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Register::Ecx);
    [[maybe_unused]] auto& edx=abi.reg(Register::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Register::Esi);
    [[maybe_unused]] auto& edi=abi.reg(Register::Edi);
    [[maybe_unused]] auto& esp=abi.reg(Register::Esp);
    [[maybe_unused]] auto& ebp=abi.reg(Register::Ebp);
    Frame frame{};
    [[maybe_unused]] U epoch{};
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] U captured_resource_table{};
    [[maybe_unused]] F xmm0{};
    [[maybe_unused]] F xmm1{};
    [[maybe_unused]] F xmm2{};
    [[maybe_unused]] F xmm3{};
    [[maybe_unused]] F xmm4{};
    [[maybe_unused]] F xmm5{};
    [[maybe_unused]] F xmm6{};
    [[maybe_unused]] F xmm7{};
    [[maybe_unused]] Flags flags{};
    abi.push_word(ebp.read()); //41B68FE0
    ebp=esp; //41B68FE1
    abi.push_word(ebx.read()); //41B68FE3
    abi.push_word(edi.read()); //41B68FE4
    abi.push_word(esi.read()); //41B68FE5
    {const U left=esp.read(),right=0x1cu;const U result=left-right;flags=sub_flags(left,right,32);esp=result;} //41B68FE6
    m.stack_put(ebp-0x1c,esp.read()); //41B68FE9
    m.stack_put(ebp-0x10,0xffffffffu); //41B68FEC
    eax=(ebp-0x18); //41B68FF3
    m.stack_put(ebp-0x14,0x41b72900u); //41B68FF6
    edx=abi.exception_chain_head(); //41B68FFD
    m.stack_put(ebp-0x18,edx.read()); //41B69004
    abi.define_exception_chain_head(eax.read());frame=validate_frame(0x41B68FE0u,call,parent_origin,abi,common,true); //41B69007
    eax=common.peb_object(); //41B6900D
    edx=m.word(eax+0xa8); //41B69013
    {const U left=edx.read(),right=m.word(eax+0xa4);const U result=left+right;flags=add_flags(left,right,32);edx=result;} //41B69019
    {const U left=edx.read(),right=m.word(eax+0xb8);const U result=left+right;flags=add_flags(left,right,32);edx=result;} //41B6901F
    {const U left=edx.read(),right=m.word(eax+0xbc);const U result=left+right;flags=add_flags(left,right,32);edx=result;} //41B69025
    {const U left=edx.read(),right=m.word(eax+0x64);const U result=left+right;flags=add_flags(left,right,32);edx=result;} //41B6902B
    esi=ecx; //41B6902E
    eax=0x47b43c70u; //41B69030
    eax=std::rotl(eax.read(),int(0xfu&31u)); //41B69035
    {const U left=eax.read(),right=0x69c3cea4u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //41B69038
    eax=std::rotr(eax.read(),int(1u&31u)); //41B6903D
    eax=std::rotr(eax.read(),int(0x1eu&31u)); //41B69040
    {const U left=eax.read(),right=0x6ff69791u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //41B69043
    eax=std::rotl(eax.read(),int(8u&31u)); //41B69048
    {const U left=eax.read(),right=0x118371a1u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //41B6904B
    m.stack_put(ebp-0x20,eax.read()); //41B69053
    flags=sub_flags(m.stack_word(ebp-0x20),edx.read(),32); //41B69056
    if(!(flags.zero))throw UnsupportedCandidateContextGeneratorPath("reached generator dependency cold/pointer/index branch"); //41B69059
    eax=operands.instruction_operand_word(0x41B6908Cu); //41B6908B
    m.stack_put(ebp-0x20,eax.read()); //41B690AE
    edi=m.stack_word(ebp-0x20); //41B690B1
    eax=m.word(0x424b03b4); //41B690B4
    ecx=m.word(0x42518540); //41B690B9
    edx=components.calls.tls_array_word_for_fs2c_load(0x41B690BFu); //41B690BF
    ecx=m.word(edx+ecx*4); //41B690C6
    flags=sub_flags(eax.read(),m.word(ecx+8),32); //41B690C9
    if(!(!(!flags.zero&&(flags.sign==flags.overflow))))throw UnsupportedCandidateContextGeneratorPath("reached generator dependency cold/pointer/index branch"); //41B690CF
    eax=m.word(0x424b0028); //41B690D1
    eax=raw(static_cast<std::int32_t>(std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(m.half(eax+esi))))); //41B690D6
    ecx=m.word(edi);captured_resource_table=ecx; //41B690DA
    edx=m.word(ecx+8); //41B690DC
    m.stack_put(ebp-0x10,0xffffffffu); //41B690DF
    ecx=edi; //41B690E6
    abi.push_word(eax.read()); //41B690E8
    {const U table=captured_resource_table;const U target=edx.read();const auto nested=abi.begin_call(0x41B690E9u,2u);try{auto entry=CandidateContextGeneratorNativeDispatch::entry(nested,abi);const auto result=components.calls.resource_virtual08_from_target_with_abi(entry,table,target);abi.complete_opaque_call(nested);eax=result;}catch(...){abi.fail_opaque_call(nested);throw;}} //41B690E9
    ecx=m.stack_word(ebp-0x18); //41B690EB
    abi.define_exception_chain_head(ecx.read()); //41B690EE
    {const U left=esp.read(),right=0x1cu;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //41B690F5
    esi=abi.pop_word(); //41B690F8
    edi=abi.pop_word(); //41B690F9
    ebx=abi.pop_word(); //41B690FA
    ebp=abi.pop_word(); //41B690FB
    abi.return_from_closed(call.return_eip,0u);return; //41B690FC
}
void movement_native(const Boundary& call,U parent_origin,Abi& abi,Common& common,Components& components,Operands& operands) {
    (void)parent_origin;(void)common;(void)components;(void)operands;
    (void)abi.primitive_context(call);Memory m(abi);
    if(abi.reg(Register::Esp).read()!=call.entry_esp)throw UnsupportedCandidateContextGeneratorPath("native entry ESP differs from CALL boundary");
    [[maybe_unused]] auto& eax=abi.reg(Register::Eax);
    [[maybe_unused]] auto& ebx=abi.reg(Register::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Register::Ecx);
    [[maybe_unused]] auto& edx=abi.reg(Register::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Register::Esi);
    [[maybe_unused]] auto& edi=abi.reg(Register::Edi);
    [[maybe_unused]] auto& esp=abi.reg(Register::Esp);
    [[maybe_unused]] auto& ebp=abi.reg(Register::Ebp);
    Frame frame{};
    [[maybe_unused]] U epoch{};
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] U captured_resource_table{};
    [[maybe_unused]] F xmm0{};
    [[maybe_unused]] F xmm1{};
    [[maybe_unused]] F xmm2{};
    [[maybe_unused]] F xmm3{};
    [[maybe_unused]] F xmm4{};
    [[maybe_unused]] F xmm5{};
    [[maybe_unused]] F xmm6{};
    [[maybe_unused]] F xmm7{};
    [[maybe_unused]] Flags flags{};
    abi.push_word(ebp.read()); //4146B2E0
    ebp=esp; //4146B2E1
    abi.push_word(ebx.read()); //4146B2E3
    abi.push_word(edi.read()); //4146B2E4
    abi.push_word(esi.read()); //4146B2E5
    {const U left=esp.read(),right=0x180u;const U result=left-right;flags=sub_flags(left,right,32);esp=result;} //4146B2E6
    edi=ecx; //4146B2EC
    m.stack_put(ebp-0x1c,esp.read()); //4146B2EE
    m.stack_put(ebp-0x10,0xffffffffu); //4146B2F1
    eax=(ebp-0x18); //4146B2F8
    m.stack_put(ebp-0x14,0x4146b0f0u); //4146B2FB
    ecx=abi.exception_chain_head(); //4146B302
    m.stack_put(ebp-0x18,ecx.read()); //4146B309
    abi.define_exception_chain_head(eax.read());frame=validate_frame(0x4146B2E0u,call,parent_origin,abi,common,true); //4146B30C
    eax=m.word(edi+0x78); //4146B312
    m.stack_put(ebp-0xf0,eax.read()); //4146B315
    esi=m.word(edi+0x10c); //4146B31B
    eax=0xc83eda48u; //4146B321
    eax=std::rotr(eax.read(),int(0x11u&31u)); //4146B326
    {const U left=eax.read(),right=0x3646b0e2u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146B329
    eax=std::rotl(eax.read(),int(0x1bu&31u)); //4146B32E
    {const U left=eax.read(),right=0x6add16a7u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146B331
    ecx=m.word(eax+0x270); //4146B33A
    {const U left=ecx.read(),right=m.word(eax+0x26c);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4146B340
    {const U left=ecx.read(),right=m.word(eax+0x30);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4146B346
    {const U left=ecx.read(),right=m.word(eax+0x2e8);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4146B349
    {const U left=ecx.read(),right=m.word(eax+0x2bc);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4146B34F
    {const U left=ecx.read(),right=m.word(eax+0x23c);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4146B355
    xmm1=scalar(ecx.read()); //4146B35B
    xmm0=_mm_castsi128_ps(_mm_xor_si128(_mm_castps_si128(xmm0),_mm_castps_si128(xmm0))); //4146B35F
    xmm2=scalar(m.word(eax+0x274)); //4146B363
    xmm2=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //4146B36B
    xmm2=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //4146B36F
    xmm3=scalar(m.word(eax+0x278)); //4146B373
    xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //4146B37B
    xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //4146B37F
    xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm2))); //4146B383
    xmm4=scalar(m.word(eax+0x27c)); //4146B387
    xmm4=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm4),_mm_castps_si128(xmm0))); //4146B38F
    xmm4=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm4),_mm_castps_si128(xmm0))); //4146B393
    xmm4=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm4),_mm_castps_si128(xmm3))); //4146B397
    xmm2=scalar(m.word(eax+0x280)); //4146B39B
    xmm2=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //4146B3A3
    xmm2=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //4146B3A7
    xmm2=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm2),_mm_castps_si128(xmm4))); //4146B3AB
    xmm2=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm2),_mm_castps_si128(xmm1))); //4146B3AF
    xmm1=scalar(m.word(eax+0x284)); //4146B3B3
    xmm1=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //4146B3BB
    xmm1=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //4146B3BF
    xmm3=scalar(m.word(eax+0x288)); //4146B3C3
    xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //4146B3CB
    xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //4146B3CF
    xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm1))); //4146B3D3
    xmm1=scalar(m.word(eax+0x28c)); //4146B3D7
    xmm1=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //4146B3DF
    xmm1=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //4146B3E3
    xmm1=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm1),_mm_castps_si128(xmm3))); //4146B3E7
    xmm3=scalar(m.word(eax+0x290)); //4146B3EB
    xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //4146B3F3
    xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //4146B3F7
    xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm1))); //4146B3FB
    xmm1=scalar(m.word(eax+0x294)); //4146B3FF
    xmm1=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //4146B407
    xmm1=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //4146B40B
    xmm1=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm1),_mm_castps_si128(xmm3))); //4146B40F
    xmm1=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm1),_mm_castps_si128(xmm2))); //4146B413
    xmm2=scalar(m.word(eax+0x298)); //4146B417
    xmm2=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //4146B41F
    xmm2=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //4146B423
    xmm3=scalar(m.word(eax+0x29c)); //4146B427
    xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //4146B42F
    xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //4146B433
    xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm2))); //4146B437
    xmm2=scalar(m.word(eax+0x2a0)); //4146B43B
    xmm2=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //4146B443
    xmm2=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //4146B447
    xmm2=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm2),_mm_castps_si128(xmm3))); //4146B44B
    xmm3=scalar(m.word(eax+0x2a4)); //4146B44F
    xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //4146B457
    xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //4146B45B
    xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm2))); //4146B45F
    xmm2=scalar(m.word(eax+0x2a8)); //4146B463
    xmm2=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //4146B46B
    xmm2=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //4146B46F
    xmm2=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm2),_mm_castps_si128(xmm3))); //4146B473
    xmm3=scalar(m.word(eax+0x2ac)); //4146B477
    xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //4146B47F
    xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //4146B483
    xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm2))); //4146B487
    xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm1))); //4146B48B
    xmm1=scalar(m.word(eax+0x2b0)); //4146B48F
    xmm1=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //4146B497
    xmm1=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //4146B49B
    xmm1=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm1),_mm_castps_si128(xmm3))); //4146B49F
    xmm0=_mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(xmm1),0xee)); //4146B4A3
    xmm0=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm0),_mm_castps_si128(xmm1))); //4146B4A8
    xmm1=_mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(xmm0),0x55)); //4146B4AC
    xmm1=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //4146B4B1
    ecx=low(xmm1); //4146B4B5
    eax=0x79a719u; //4146B4B9
    (void)0; //4146B4D7
    goto label_4146B4DC; //4146B4DA
label_4146B4DC:;
    m.stack_put(ebp-0xa0,eax.read()); //4146B4DC
    flags=sub_flags(m.stack_word(ebp-0xa0),ecx.read(),32); //4146B4E2
    goto label_4146B51A; //4146B4E8
label_4146B51A:;
    eax=common.peb_object(); //4146B51A
    ecx=m.word(eax+0xa8); //4146B520
    {const U left=ecx.read(),right=m.word(eax+0xa4);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4146B526
    {const U left=ecx.read(),right=m.word(eax+0xb8);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4146B52C
    {const U left=ecx.read(),right=m.word(eax+0xbc);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4146B532
    {const U left=ecx.read(),right=m.word(eax+0x64);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4146B538
    eax=0x92bcc12du; //4146B53B
    (void)0; //4146B540
    eax=std::rotl(eax.read(),int(0xeu&31u)); //4146B543
    {const U left=eax.read(),right=0x15f9bf08u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146B546
    eax=std::rotl(eax.read(),int(0x1au&31u)); //4146B54B
    eax=std::rotl(eax.read(),int(1u&31u)); //4146B54E
    {const U left=eax.read(),right=0x24a356dcu;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146B551
    {const U left=eax.read(),right=0x5d75e3e9u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146B556
    m.stack_put(ebp-0xa0,eax.read()); //4146B55E
    flags=sub_flags(m.stack_word(ebp-0xa0),ecx.read(),32); //4146B564
    if(!(flags.zero))throw UnsupportedCandidateContextGeneratorPath("reached generator dependency cold/pointer/index branch"); //4146B56A
    eax=operands.instruction_operand_word(0x4146B591u); //4146B590
    (void)0; //4146B595
    (void)0; //4146B598
    (void)0; //4146B5A5
    m.stack_put(ebp-0xa0,eax.read()); //4146B5B3
    ecx=m.stack_word(ebp-0xa0); //4146B5B9
    eax=m.word(ecx); //4146B5BF
    abi.push_word(esi.read()); //4146B5C1
    {const U table=eax;const U target=m.word(table+0xCu);const auto nested=abi.begin_call(0x4146B5C2u,3u);try{auto entry=CandidateContextGeneratorNativeDispatch::entry(nested,abi);const auto result=components.calls.entity_list_virtual0c_from_target_with_abi(entry,table,target);abi.complete_opaque_call(nested);eax=result;}catch(...){abi.fail_opaque_call(nested);throw;}} //4146B5C2
    flags=test_flags(eax.read()&eax.read(),32); //4146B5C5
    if(flags.zero)goto label_4146B6A1; //4146B5C7
    esi=eax; //4146B5CD
    eax=m.word(eax); //4146B5CF
    flags=test_flags(eax.read()&eax.read(),32); //4146B5D1
    if(!(!flags.zero))throw UnsupportedCandidateContextGeneratorPath("reached generator dependency cold/pointer/index branch"); //4146B5D3
    ecx=esi; //4146B5E8
    {const U table=eax;const U target=m.word(table+0x278u);const auto nested=abi.begin_call(0x4146B5EAu,6u);try{auto entry=CandidateContextGeneratorNativeDispatch::entry(nested,abi);const auto result=components.calls.actor_virtual278_al_from_target_with_abi(entry,table,target);abi.complete_opaque_call(nested);eax.write_masked(0xFFu,(result)<<0);}catch(...){abi.fail_opaque_call(nested);throw;}} //4146B5EA
    flags=test_flags((eax.read_masked(0xFFu)>>0)&(eax.read_masked(0xFFu)>>0),8); //4146B5F0
    if(flags.zero)goto label_4146B6A1; //4146B5F2
    ebx=m.stack_word(ebp+8); //4146B5F8
    ecx=esi; //4146B5FB
    {const U left=ecx.read(),right=8u;const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4146B5FD
    eax=m.word(esi+8); //4146B600
    {const U table=eax;const U target=m.word(table+0x28u);const auto nested=abi.begin_call(0x4146B603u,3u);try{auto entry=CandidateContextGeneratorNativeDispatch::entry(nested,abi);const auto result=components.calls.actor_index_virtual28_from_target_with_abi(entry,table,target);abi.complete_opaque_call(nested);eax=result;}catch(...){abi.fail_opaque_call(nested);throw;}} //4146B603
    flags=test_flags(eax.read()&eax.read(),32); //4146B606
    if(!(!(flags.zero||(flags.sign!=flags.overflow))))throw UnsupportedCandidateContextGeneratorPath("reached generator dependency cold/pointer/index branch"); //4146B608
    ecx=m.word(0x4223ca04); //4146B60A
    flags=sub_flags(eax.read(),m.word(ecx+0x18),32); //4146B610
    if(!(flags.zero||(flags.sign!=flags.overflow)))throw UnsupportedCandidateContextGeneratorPath("reached generator dependency cold/pointer/index branch"); //4146B613
    m.put(edi+0x108,esi.read()); //4146B635
    m.put(edi+0xfc,esi.read()); //4146B63B
    xmm0=m.s(ebx+0x2c); //4146B641
    xmm1=m.p(ebx+0x24); //4146B646
    m.put64(edi+0x30,low64(xmm1)); //4146B64B
    m.put(edi+0x38,low(xmm0)); //4146B650
    flags=sub_flags(m.byte(edi+0x8b),0u,8); //4146B655
    esi=ebx; //4146B65C
    if(!flags.zero)goto label_4146B75E; //4146B65E
    m.put_byte(edi+0x8b,1u); //4146B664
    flags=test_flags(m.stack_byte(ebp-0xf0)&1u,8); //4146B66B
    if(!flags.zero)goto label_4146B6B0; //4146B672
    xmm0=m.s(edi+0x2c); //4146B674
    xmm1=_mm_xor_ps(xmm1,xmm1); //4146B679
    flags=float_flags(xmm1,xmm0,false); //4146B67C
    if(!flags.carry)goto label_4146B751; //4146B67F
    flags=float_flags(xmm0,m.s(0x4207744c),false); //4146B685
    if(!flags.carry&&!flags.zero)goto label_4146B751; //4146B68C
    m.put(edi+0xa0,0x3e800000u); //4146B692
    goto label_4146B75B; //4146B69C
label_4146B6A1:;
    m.put(edi+0x108,0u); //4146B6A1
    goto label_4146CA72; //4146B6AB
label_4146B6B0:;
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146B6B0
    m.stack_putf(ebp-0x90,xmm0,false); //4146B6B3
    m.stack_putf(ebp-0xa0,xmm0,false); //4146B6BA
    m.stack_put(ebp-0x80,0u); //4146B6C1
    xmm1=m.f(0x4205a5d0,true); //4146B6C8
    m.stack_putf(ebp-0x74,xmm1,false); //4146B6CF
    m.stack_putf(ebp-0x5c,xmm0,false); //4146B6D3
    eax=0x7a6f89ceu; //4146B6D7
    {const U left=eax.read(),right=0x715a9c4u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146B6DC
    eax=std::rotl(eax.read(),int(9u&31u)); //4146B6E1
    eax=std::rotl(eax.read(),int(0x10u&31u)); //4146B6E4
    eax=std::rotl(eax.read(),int(0xeu&31u)); //4146B6E7
    {const U left=eax.read(),right=0x3f6776cbu;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146B6EA
    xmm0=m.s(edi+8); //4146B6F0
    xmm0=_mm_add_ss(xmm0,m.s(0x4205a584)); //4146B6F5
    xmm1=m.p(edi); //4146B6FD
    m.stack_put64(ebp-0x154,low64(xmm1)); //4146B701
    m.stack_put(ebp-0x14c,low(xmm0)); //4146B709
    edx=(ebp-0xa0); //4146B711
    esi=(ebp-0x154); //4146B717
    ecx=edi; //4146B71D
    abi.push_word(edx.read()); //4146B71F
    abi.push_word(eax.read()); //4146B720
    abi.push_word(esi.read()); //4146B721
    abi.push_word(edi.read()); //4146B722
    {const auto nested=abi.begin_call(0x4146B723u,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146B723
    xmm0=m.s(0x4205a554); //4146B728
    flags=float_flags(xmm0,m.stack_s(ebp-0x74),false); //4146B730
    if(!flags.carry&&!flags.zero)goto label_4146B742; //4146B734
    flags=sub_flags(m.stack_byte(ebp-0x6a),0u,8); //4146B736
    if(!flags.zero)goto label_4146B742; //4146B73A
    flags=sub_flags(m.stack_byte(ebp-0x69),0u,8); //4146B73C
    if(flags.zero)goto label_4146B751; //4146B740
label_4146B742:;
    xmm0=m.stack_s(ebp-0x80); //4146B742
    flags=float_flags(xmm0,m.s(edi+0x40),false); //4146B747
    if(!flags.carry)goto label_4146C713; //4146B74B
label_4146B751:;
    m.put(edi+0xa0,0x3f800000u); //4146B751
label_4146B75B:;
    esi=m.stack_word(ebp+8); //4146B75B
label_4146B75E:;
    xmm0=m.s(edi+0x2c); //4146B75E
    m.stack_put(ebp-0x100,low(xmm0)); //4146B763
    xmm0=m.s(edi+0x80); //4146B76B
    m.put_byte(edi+0x89,0u); //4146B773
    m.put(edi+0x84,low(xmm0)); //4146B77A
    eax=0x3a027046u; //4146B782
    {const U left=eax.read(),right=0x44e21098u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146B787
    {const U left=eax.read(),right=0x4afbfe16u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146B78C
    {const U left=eax.read(),right=0x4893ac87u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146B791
    {const U left=eax.read(),right=0x14b149bfu;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146B796
    m.stack_put(ebp-0xc0,eax.read()); //4146B79B
    esi=m.word(esi+0x30); //4146B7A1
    eax=0x40a99b1bu; //4146B7A4
    (void)0; //4146B7A9
    eax=std::rotr(eax.read(),int(0x1cu&31u)); //4146B7AC
    {const U left=eax.read(),right=0x68923f32u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146B7AF
    eax=std::rotr(eax.read(),int(0x15u&31u)); //4146B7B4
    {const U left=eax.read(),right=0x5f87339du;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146B7B7
    flags=test_flags(eax.read()&esi.read(),32); //4146B7BD
    if(flags.zero)goto label_4146B9A8; //4146B7BF
    eax=m.word(edi+0x78); //4146B7C5
    ecx=m.stack_word(ebp+8); //4146B7C8
label_4146B7CB:;
    flags=test_flags(((eax.read_masked(0x1u)>>0)&1u),8); //4146B7CB
    if(flags.zero)goto label_4146B7E7; //4146B7CD
    xmm0=m.s(edi+0x84); //4146B7CF
    xmm0=_mm_mul_ss(xmm0,m.s(edi+0x8c)); //4146B7D7
    m.put(edi+0x84,low(xmm0)); //4146B7DF
label_4146B7E7:;
    m.stack_put(ebp-0xc0,eax.read()); //4146B7E7
    xmm1=m.s(edi+0x9c); //4146B7ED
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146B7F5
    flags=float_flags(xmm0,xmm1,false); //4146B7F8
    if(!flags.carry)goto label_4146B850; //4146B7FB
    xmm2=m.s(0x420709cc); //4146B7FD
    xmm2=_mm_mul_ss(xmm2,xmm1); //4146B805
    xmm3=m.s(0x4205a554); //4146B809
    xmm2=_mm_add_ss(xmm2,xmm3); //4146B811
    xmm2=_mm_max_ss(xmm2,xmm0); //4146B815
    xmm2=_mm_min_ss(xmm2,xmm3); //4146B819
    xmm2=_mm_mul_ss(xmm2,xmm2); //4146B81D
    xmm2=_mm_mul_ss(xmm2,m.s(edi+0x84)); //4146B821
    m.put(edi+0x84,low(xmm2)); //4146B829
    eax=m.word(0x4223ca04); //4146B831
    xmm2=m.s(edi+0x50); //4146B836
    xmm2=_mm_mul_ss(xmm2,m.s(eax+0x20)); //4146B83B
    xmm1=_mm_sub_ss(xmm1,xmm2); //4146B840
    xmm1=_mm_max_ss(xmm1,xmm0); //4146B844
    m.put(edi+0x9c,low(xmm1)); //4146B848
label_4146B850:;
    xmm1=m.p(edi+0x30); //4146B850
    xmm2=xmm1; //4146B855
    xmm2=_mm_mul_ps(xmm2,xmm1); //4146B858
    xmm4=xmm2; //4146B85B
    xmm4=_mm_shuffle_ps(xmm4,xmm2,0x55); //4146B85E
    xmm4=_mm_add_ss(xmm4,xmm2); //4146B862
    xmm2=m.s(edi+0x38); //4146B866
    xmm3=xmm2; //4146B86B
    xmm3=_mm_mul_ss(xmm3,xmm2); //4146B86E
    xmm3=_mm_add_ss(xmm3,xmm4); //4146B872
    flags=float_flags(xmm3,xmm0,false); //4146B876
    if(flags.zero)goto label_4146B8CC; //4146B879
    xmm0=m.s(edi+0x84); //4146B87B
    xmm4=xmm0; //4146B883
    xmm4=_mm_mul_ss(xmm4,xmm0); //4146B886
    flags=float_flags(xmm3,xmm4,false); //4146B88A
    if(flags.carry||flags.zero)goto label_4146B8CC; //4146B88D
    xmm4=_mm_xor_ps(xmm4,xmm4); //4146B88F
    xmm4=_mm_move_ss(xmm4,_mm_rsqrt_ss(xmm3)); //4146B892
    xmm3=_mm_mul_ss(xmm3,xmm4); //4146B896
    xmm3=_mm_mul_ss(xmm3,xmm4); //4146B89A
    xmm3=_mm_add_ss(xmm3,m.s(0x4205a534)); //4146B89E
    xmm4=_mm_mul_ss(xmm4,m.s(0x4205a530)); //4146B8A6
    xmm0=_mm_mul_ss(xmm0,xmm4); //4146B8AE
    xmm0=_mm_mul_ss(xmm0,xmm3); //4146B8B2
    xmm3=xmm0; //4146B8B6
    xmm3=_mm_unpacklo_ps(xmm3,xmm0); //4146B8B9
    xmm3=_mm_mul_ps(xmm3,xmm1); //4146B8BC
    m.put64(edi+0x30,low64(xmm3)); //4146B8BF
    xmm0=_mm_mul_ss(xmm0,xmm2); //4146B8C3
    m.put(edi+0x38,low(xmm0)); //4146B8C7
label_4146B8CC:;
    eax=m.word(0x4223ca04); //4146B8CC
    xmm0=m.s(eax+0x20); //4146B8D1
    xmm0=_mm_mul_ss(xmm0,m.s(0x4205aeb0)); //4146B8D6
    xmm1=m.s(edi+0x90); //4146B8DE
    xmm2=m.s(0x4206d034); //4146B8E6
    xmm3=xmm2; //4146B8EE
    xmm3=_mm_sub_ss(xmm3,xmm1); //4146B8F1
    flags=float_flags(xmm3,xmm0,false); //4146B8F5
    if(flags.carry||flags.zero)goto label_4146B903; //4146B8F8
    xmm0=_mm_add_ss(xmm0,xmm1); //4146B8FA
    xmm2=xmm0; //4146B8FE
    goto label_4146B919; //4146B901
label_4146B903:;
    xmm4=m.f(0x4205a560,true); //4146B903
    xmm4=_mm_xor_ps(xmm4,xmm0); //4146B90A
    flags=float_flags(xmm3,xmm4,false); //4146B90D
    if(!flags.carry)goto label_4146B919; //4146B910
    xmm1=_mm_sub_ss(xmm1,xmm0); //4146B912
    xmm2=xmm1; //4146B916
label_4146B919:;
    m.put(edi+0x90,low(xmm2)); //4146B919
    esi=m.word(ecx+0x30); //4146B921
    eax=0x6d4cd5c5u; //4146B924
    {const U left=eax.read(),right=0x6d4cc5c5u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146B929
    (void)0; //4146B92E
    (void)0; //4146B931
    eax=std::rotl(eax.read(),int(8u&31u)); //4146B934
    eax=std::rotl(eax.read(),int(0xeu&31u)); //4146B937
    xmm0=m.s(edi+0x94); //4146B93D
    flags=test_flags(eax.read()&esi.read(),32); //4146B945
    if(flags.zero)goto label_4146BA18; //4146B947
    flags=float_flags(xmm0,m.s(0x4205a554),false); //4146B94D
    if(!flags.carry)goto label_4146BA70; //4146B954
    {flags=test_flags(0u,32);eax=0u;} //4146B95A
    flags=sub_flags(m.byte(edi+0x88),0u,8); //4146B95C
    eax.write_masked(0xFFu,(U(flags.zero))<<0); //4146B963
    xmm2=m.s(eax*4+0x42077450); //4146B966
    xmm2=_mm_mul_ss(xmm2,m.s(edi+0x90)); //4146B96F
    eax=m.word(0x4223ca04); //4146B977
    xmm2=_mm_mul_ss(xmm2,m.s(eax+0x20)); //4146B97C
    xmm1=m.s(0x4205a554); //4146B981
    xmm3=xmm1; //4146B989
    xmm3=_mm_sub_ss(xmm3,xmm0); //4146B98C
    flags=float_flags(xmm3,xmm2,false); //4146B990
    ecx=m.stack_word(ebp+8); //4146B993
    if(flags.carry||flags.zero)goto label_4146BA7A; //4146B996
    xmm2=_mm_add_ss(xmm2,xmm0); //4146B99C
    xmm1=xmm2; //4146B9A0
    goto label_4146BA94; //4146B9A3
label_4146B9A8:;
    edx=m.stack_word(ebp-0xc0); //4146B9A8
    eax=m.word(edi+0x78); //4146B9AE
    ecx=m.stack_word(ebp+8); //4146B9B1
    flags=test_flags(((eax.read_masked(0x2u)>>0)&2u),8); //4146B9B4
    if(!flags.zero)goto label_4146B7CB; //4146B9B6
    {const U left=edx.read(),right=m.word(ecx+0x30);const U result=left&right;flags=test_flags(result,32);edx=result;} //4146B9BC
    if(flags.zero)goto label_4146B7CB; //4146B9BF
    xmm0=m.s(edi+0x24); //4146B9C5
    xmm0=_mm_mul_ss(xmm0,xmm0); //4146B9CA
    xmm1=m.p(edi+0x28); //4146B9CE
    xmm1=_mm_mul_ps(xmm1,xmm1); //4146B9D3
    xmm0=_mm_add_ss(xmm0,xmm1); //4146B9D6
    xmm1=_mm_shuffle_ps(xmm1,xmm1,0x55); //4146B9DA
    xmm1=_mm_add_ss(xmm1,xmm0); //4146B9DE
    xmm1=_mm_move_ss(xmm1,_mm_sqrt_ss(xmm1)); //4146B9E2
    xmm0=m.s(edi+0x84); //4146B9E6
    xmm0=_mm_mul_ss(xmm0,m.s(0x4206ce04)); //4146B9EE
    xmm2=m.s(0x42072558); //4146B9F6
    xmm2=_mm_add_ss(xmm2,xmm0); //4146B9FE
    flags=float_flags(xmm1,xmm2,false); //4146BA02
    if(!flags.carry)goto label_4146B7CB; //4146BA05
    m.put(edi+0x84,low(xmm0)); //4146BA0B
    goto label_4146B7CB; //4146BA13
label_4146BA18:;
    xmm1=_mm_xor_ps(xmm1,xmm1); //4146BA18
    flags=float_flags(xmm0,xmm1,false); //4146BA1B
    if(flags.carry||flags.zero)goto label_4146BA70; //4146BA1E
    xmm1=m.s(edi+0x90); //4146BA20
    xmm1=_mm_max_ss(xmm1,m.s(0x4205a628)); //4146BA28
    flags=sub_flags(m.byte(edi+0x88),0u,8); //4146BA30
    ecx=m.stack_word(ebp+8); //4146BA37
    if(flags.zero)goto label_4146BA44; //4146BA3A
    xmm1=_mm_mul_ss(xmm1,m.s(0x420709c4)); //4146BA3C
label_4146BA44:;
    eax=m.word(0x4223ca04); //4146BA44
    xmm1=_mm_mul_ss(xmm1,m.s(eax+0x20)); //4146BA49
    xmm2=m.f(0x4205a560,true); //4146BA4E
    xmm2=_mm_xor_ps(xmm2,xmm0); //4146BA55
    flags=float_flags(xmm1,xmm2,false); //4146BA58
    if(!flags.carry)goto label_4146BAEF; //4146BA5B
    xmm0=_mm_add_ss(xmm0,xmm1); //4146BA61
    eax=m.stack_word(ebp-0xc0); //4146BA65
    goto label_4146BAFE; //4146BA6B
label_4146BA70:;
    {flags=test_flags(0u,32);eax=0u;} //4146BA70
    ecx=m.stack_word(ebp+8); //4146BA72
    goto label_4146BC0D; //4146BA75
label_4146BA7A:;
    xmm4=m.f(0x4205a560,true); //4146BA7A
    xmm4=_mm_xor_ps(xmm4,xmm2); //4146BA81
    flags=float_flags(xmm3,xmm4,false); //4146BA84
    if(!flags.carry)goto label_4146BBA0; //4146BA87
    xmm0=_mm_sub_ss(xmm0,xmm2); //4146BA8D
    xmm1=xmm0; //4146BA91
label_4146BA94:;
    eax=m.stack_word(ebp-0xc0); //4146BA94
    m.put(edi+0x94,low(xmm1)); //4146BA9A
    flags=float_flags(xmm1,m.s(0x4205a554),false); //4146BAA2
    if(!flags.carry)goto label_4146BBAA; //4146BAA9
    {const U result=(eax.read_masked(0x1u)&1u);flags=test_flags(result,32);eax=result;} //4146BAAF
    if(flags.zero)goto label_4146BBAA; //4146BAB2
    xmm0=xmm1; //4146BAB8
    xmm0=_mm_add_ss(xmm0,xmm1); //4146BABB
    xmm0=_mm_add_ss(xmm0,m.s(0x4205a534)); //4146BABF
    xmm2=xmm1; //4146BAC7
    xmm2=_mm_mul_ss(xmm2,xmm1); //4146BACA
    xmm2=_mm_mul_ss(xmm2,m.s(0x4205af44)); //4146BACE
    xmm2=_mm_mul_ss(xmm2,xmm0); //4146BAD6
    xmm2=_mm_add_ss(xmm2,m.s(0x4205ac74)); //4146BADA
    m.put(edi+0x98,low(xmm2)); //4146BAE2
    goto label_4146BBEF; //4146BAEA
label_4146BAEF:;
    flags=float_flags(xmm0,xmm1,false); //4146BAEF
    eax=m.stack_word(ebp-0xc0); //4146BAF2
    if(flags.carry||flags.zero)goto label_4146BB65; //4146BAF8
    xmm0=_mm_sub_ss(xmm0,xmm1); //4146BAFA
label_4146BAFE:;
    m.put(edi+0x94,low(xmm0)); //4146BAFE
    xmm1=_mm_xor_ps(xmm1,xmm1); //4146BB06
    flags=float_flags(xmm0,xmm1,false); //4146BB09
    if(flags.carry||flags.zero)goto label_4146BB65; //4146BB0C
    eax=m.stack_word(ebp-0xc0); //4146BB0E
    {const U result=(eax.read_masked(0x1u)&1u);flags=test_flags(result,32);eax=result;} //4146BB14
    eax=m.stack_word(ebp-0xc0); //4146BB17
    if(flags.zero)goto label_4146BB65; //4146BB1D
    xmm1=xmm0; //4146BB1F
    xmm1=_mm_add_ss(xmm1,xmm0); //4146BB22
    xmm1=_mm_add_ss(xmm1,m.s(0x4205a534)); //4146BB26
    xmm2=xmm0; //4146BB2E
    xmm2=_mm_mul_ss(xmm2,xmm0); //4146BB31
    xmm2=_mm_mul_ss(xmm2,m.s(0x4205af44)); //4146BB35
    xmm2=_mm_mul_ss(xmm2,xmm1); //4146BB3D
    xmm2=_mm_add_ss(xmm2,m.s(0x4205ac74)); //4146BB41
    m.put(edi+0x98,low(xmm2)); //4146BB49
    eax.write_masked(0xFFu,(1u)<<0); //4146BB51
    flags=float_flags(xmm0,m.s(0x4206db58),false); //4146BB53
    if(!flags.carry&&!flags.zero)goto label_4146BC0D; //4146BB5A
    eax=m.word(edi+0x78); //4146BB60
    goto label_4146BB97; //4146BB63
label_4146BB65:;
    flags=test_flags(((eax.read_masked(0x1u)>>0)&1u),8); //4146BB65
    if(!flags.zero)goto label_4146BB7B; //4146BB67
    xmm0=m.s(edi+8); //4146BB69
    xmm0=_mm_add_ss(xmm0,m.s(0x4206d000)); //4146BB6E
    m.put(edi+8,low(xmm0)); //4146BB76
label_4146BB7B:;
    eax=m.word(edi+0x78); //4146BB7B
    {const U result=(eax.read_masked(0xFFFFFFF9u)&4294967289u);flags=test_flags(result,32);eax=result;} //4146BB7E
    m.put(edi+0x78,eax.read()); //4146BB81
    xmm0=m.p(0x42077470); //4146BB84
    m.put64(edi+0x94,low64(xmm0)); //4146BB8C
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146BB94
label_4146BB97:;
    flags=test_flags(((eax.read_masked(0x6u)>>0)&6u),8); //4146BB97
    if(flags.zero)goto label_4146BC0B; //4146BB99
    {const U result=(eax.read_masked(0xFFFFFFF9u)&4294967289u);flags=test_flags(result,32);eax=result;} //4146BB9B
    goto label_4146BC08; //4146BB9E
label_4146BBA0:;
    m.put(edi+0x94,0x3f800000u); //4146BBA0
label_4146BBAA:;
    eax=m.word(edi+0x78); //4146BBAA
    flags=test_flags(((eax.read_masked(0x2u)>>0)&2u),8); //4146BBAD
    if(!flags.zero)goto label_4146BBEF; //4146BBAF
    xmm0=m.p(0x42077460); //4146BBB1
    m.put64(edi+0x94,low64(xmm0)); //4146BBB9
    {const U result=(eax.read_masked(0xFFFFFFF9u)|6u);flags=test_flags(result,32);eax=result;} //4146BBC1
    m.put(edi+0x78,eax.read()); //4146BBC4
    xmm0=m.s(0x4205a554); //4146BBC7
    flags=test_flags(m.stack_byte(ebp-0xc0)&1u,8); //4146BBCF
    if(!flags.zero)goto label_4146BC08; //4146BBD6
    xmm1=m.s(edi+8); //4146BBD8
    xmm1=_mm_add_ss(xmm1,m.s(0x4206cff8)); //4146BBDD
    m.put(edi+8,low(xmm1)); //4146BBE5
    {const U result=(eax.read_masked(0xFFFFFFFBu)|4u);flags=test_flags(result,32);eax=result;} //4146BBEA
    goto label_4146BC08; //4146BBED
label_4146BBEF:;
    eax.write_masked(0xFFu,(1u)<<0); //4146BBEF
    flags=float_flags(xmm1,m.s(0x4206cdbc),false); //4146BBF1
    if(!flags.carry)goto label_4146BBFF; //4146BBF8
    xmm0=xmm1; //4146BBFA
    goto label_4146BC0D; //4146BBFD
label_4146BBFF:;
    eax=m.word(edi+0x78); //4146BBFF
    {const U result=(eax.read_masked(0xFFFFFFFBu)|4u);flags=test_flags(result,32);eax=result;} //4146BC02
    xmm0=xmm1; //4146BC05
label_4146BC08:;
    m.put(edi+0x78,eax.read()); //4146BC08
label_4146BC0B:;
    eax.write_masked(0xFFu,(1u)<<0); //4146BC0B
label_4146BC0D:;
    xmm1=_mm_xor_ps(xmm1,xmm1); //4146BC0D
    flags=float_flags(xmm0,xmm1,false); //4146BC10
    if(!flags.carry&&!flags.zero)goto label_4146BC19; //4146BC13
    {const U left=m.byte(edi+0x78),right=0xfbu;const U result=left&right;flags=test_flags(result,8);m.put_byte(edi+0x78,result);} //4146BC15
label_4146BC19:;
    flags=sub_flags(m.byte(edi+0x89),0u,8); //4146BC19
    if(!flags.zero)goto label_4146BC9E; //4146BC20
    flags=test_flags((eax.read_masked(0xFFu)>>0)&(eax.read_masked(0xFFu)>>0),8); //4146BC22
    if(!flags.zero)goto label_4146BC4F; //4146BC24
    esi=m.word(ecx+0x30); //4146BC26
    eax=0xb5ae0f0fu; //4146BC29
    eax=std::rotr(eax.read(),int(8u&31u)); //4146BC2E
    {const U left=eax.read(),right=0x1cba8c5eu;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146BC31
    (void)0; //4146BC36
    {const U left=eax.read(),right=0x2c703a69u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146BC39
    ecx=m.stack_word(ebp+8); //4146BC42
    flags=test_flags(eax.read()&esi.read(),32); //4146BC45
    if(!flags.zero)goto label_4146BC4F; //4146BC47
    flags=test_flags(m.byte(edi+0x78)&2u,8); //4146BC49
    if(flags.zero)goto label_4146BC9E; //4146BC4D
label_4146BC4F:;
    xmm0=m.s(edi+0x94); //4146BC4F
    xmm0=_mm_mul_ss(xmm0,m.s(0x4206da30)); //4146BC57
    xmm0=_mm_add_ss(xmm0,m.s(0x4205a554)); //4146BC5F
    xmm1=m.p(edi+0x30); //4146BC67
    xmm2=xmm0; //4146BC6C
    xmm2=_mm_unpacklo_ps(xmm2,xmm0); //4146BC6F
    xmm2=_mm_mul_ps(xmm2,xmm1); //4146BC72
    m.put64(edi+0x30,low64(xmm2)); //4146BC75
    xmm1=m.s(edi+0x38); //4146BC79
    xmm1=_mm_mul_ss(xmm1,xmm0); //4146BC7E
    m.put(edi+0x38,low(xmm1)); //4146BC82
    xmm0=_mm_mul_ss(xmm0,m.s(edi+0x84)); //4146BC87
    m.put(edi+0x84,low(xmm0)); //4146BC8F
    m.put_byte(edi+0x89,1u); //4146BC97
label_4146BC9E:;
    xmm0=m.s(edi+0x2c); //4146BC9E
    xmm0=_mm_sub_ss(xmm0,m.s(edi+0x7c)); //4146BCA3
    m.put(edi+0x2c,low(xmm0)); //4146BCA8
    esi=m.word(ecx+0x30); //4146BCAD
    eax=0x4e566023u; //4146BCB0
    {const U left=eax.read(),right=0x7fff12ddu;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146BCB5
    {const U left=eax.read(),right=0x23099d49u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146BCBA
    {const U left=eax.read(),right=0x50b31047u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146BCBF
    eax=std::rotl(eax.read(),int(7u&31u)); //4146BCC4
    goto label_4146BCC9; //4146BCC7
label_4146BCC9:;
    ecx=m.word(edi+0x78); //4146BCC9
    flags=test_flags(eax.read()&esi.read(),32); //4146BCCC
    if(flags.zero)goto label_4146BCEE; //4146BCCE
    eax=ecx; //4146BCD0
    {const U result=(eax.read_masked(0x1u)&1u);flags=test_flags(result,32);eax=result;} //4146BCD2
    ebx=m.stack_word(ebp+8); //4146BCD5
    if(flags.zero)goto label_4146BCF1; //4146BCD8
    flags=sub_flags(m.byte(edi+0x3c),0u,8); //4146BCDA
    if(flags.zero)goto label_4146C1B9; //4146BCDE
    xmm0=m.s(edi+0x2c); //4146BCE4
    goto label_4146C243; //4146BCE9
label_4146BCEE:;
    ebx=m.stack_word(ebp+8); //4146BCEE
label_4146BCF1:;
    flags=test_flags(((ecx.read_masked(0x1u)>>0)&1u),8); //4146BCF1
    if(!flags.zero)goto label_4146C2E5; //4146BCF4
label_4146BCFA:;
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146BCFA
    m.stack_put64(ebp-0x48,low64(xmm0)); //4146BCFD
    m.stack_put(ebp-0x40,0u); //4146BD01
    m.stack_put64(ebp-0xb0,low64(xmm0)); //4146BD08
    m.stack_put(ebp-0xa8,0u); //4146BD0F
    m.stack_put64(ebp-0xec,low64(xmm0)); //4146BD19
    m.stack_put(ebp-0xe4,0u); //4146BD20
    {const U left=ebx.read(),right=0xcu;const U result=left+right;flags=add_flags(left,right,32);ebx=result;} //4146BD2A
    m.stack_put(ebp-0x10,0xffffffffu); //4146BD2D
    eax=(ebp-0xec); //4146BD34
    ecx=(ebp-0xb0); //4146BD3A
    edx=(ebp-0x48); //4146BD40
    abi.push_word(eax.read()); //4146BD43
    abi.push_word(ecx.read()); //4146BD44
    abi.push_word(edx.read()); //4146BD45
    abi.push_word(ebx.read()); //4146BD46
    {const auto nested=abi.begin_call(0x4146BD47u,5u);candidate_entry_angle_vectors_with_abi_ordinary(nested,frame.stack_base,abi,common,components.angles);} //4146BD47
    {const U left=esp.read(),right=0x10u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //4146BD4C
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146BD4F
    flags=float_flags(xmm0,m.stack_s(ebp-0x40),false); //4146BD52
    if(flags.zero)goto label_4146BD9A; //4146BD56
    xmm1=m.stack_p(ebp-0x48); //4146BD58
    xmm2=xmm1; //4146BD5D
    xmm2=_mm_mul_ps(xmm2,xmm1); //4146BD60
    xmm3=xmm2; //4146BD63
    xmm3=_mm_shuffle_ps(xmm3,xmm2,0x55); //4146BD66
    xmm3=_mm_add_ss(xmm3,xmm2); //4146BD6A
    xmm2=_mm_xor_ps(xmm2,xmm2); //4146BD6E
    xmm2=_mm_move_ss(xmm2,_mm_sqrt_ss(xmm3)); //4146BD71
    xmm2=_mm_add_ss(xmm2,m.s(0x4205a5cc)); //4146BD75
    xmm3=m.s(0x4205a554); //4146BD7D
    xmm3=_mm_div_ss(xmm3,xmm2); //4146BD85
    xmm3=_mm_unpacklo_ps(xmm3,xmm3); //4146BD89
    xmm3=_mm_mul_ps(xmm3,xmm1); //4146BD8C
    m.stack_put64(ebp-0x48,low64(xmm3)); //4146BD8F
    m.stack_put(ebp-0x40,0u); //4146BD93
label_4146BD9A:;
    flags=float_flags(xmm0,m.stack_s(ebp-0xa8),false); //4146BD9A
    xmm0=m.stack_p(ebp-0xb0); //4146BDA1
    if(flags.zero)goto label_4146BDEF; //4146BDA9
    xmm1=xmm0; //4146BDAB
    xmm1=_mm_mul_ps(xmm1,xmm0); //4146BDAE
    xmm2=xmm1; //4146BDB1
    xmm2=_mm_shuffle_ps(xmm2,xmm1,0x55); //4146BDB4
    xmm2=_mm_add_ss(xmm2,xmm1); //4146BDB8
    xmm1=_mm_xor_ps(xmm1,xmm1); //4146BDBC
    xmm1=_mm_move_ss(xmm1,_mm_sqrt_ss(xmm2)); //4146BDBF
    xmm1=_mm_add_ss(xmm1,m.s(0x4205a5cc)); //4146BDC3
    xmm2=m.s(0x4205a554); //4146BDCB
    xmm2=_mm_div_ss(xmm2,xmm1); //4146BDD3
    xmm2=_mm_shuffle_ps(xmm2,xmm2,0); //4146BDD7
    xmm0=_mm_mul_ps(xmm0,xmm2); //4146BDDB
    m.stack_put64(ebp-0xb0,low64(xmm0)); //4146BDDE
    m.stack_put(ebp-0xa8,0u); //4146BDE5
label_4146BDEF:;
    xmm2=m.f(edi+0x30); //4146BDEF
    xmm1=m.f(edi+0x34); //4146BDF3
    xmm3=m.stack_p(ebp-0x48); //4146BDF7
    xmm2=_mm_shuffle_ps(xmm2,xmm2,0); //4146BDFC
    xmm2=_mm_mul_ps(xmm2,xmm3); //4146BE00
    xmm1=_mm_shuffle_ps(xmm1,xmm1,0); //4146BE03
    xmm1=_mm_mul_ps(xmm1,xmm0); //4146BE07
    xmm1=_mm_add_ps(xmm1,xmm2); //4146BE0A
    xmm0=xmm1; //4146BE0D
    xmm0=_mm_mul_ps(xmm0,xmm1); //4146BE10
    xmm2=xmm0; //4146BE13
    xmm2=_mm_shuffle_ps(xmm2,xmm0,0x55); //4146BE16
    xmm2=_mm_add_ss(xmm2,xmm0); //4146BE1A
    xmm2=_mm_move_ss(xmm2,_mm_sqrt_ss(xmm2)); //4146BE1E
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146BE22
    xmm4=_mm_xor_ps(xmm4,xmm4); //4146BE25
    xmm4=_mm_cmplt_ss(xmm4,xmm2); //4146BE28
    xmm3=xmm4; //4146BE2D
    xmm3=_mm_and_ps(xmm3,xmm2); //4146BE30
    xmm5=m.s(0x4205a554); //4146BE33
    xmm4=_mm_andnot_ps(xmm4,xmm5); //4146BE3B
    xmm4=_mm_or_ps(xmm4,xmm3); //4146BE3E
    xmm3=xmm5; //4146BE41
    xmm3=_mm_div_ss(xmm3,xmm4); //4146BE44
    xmm3=_mm_shuffle_ps(xmm3,xmm3,0); //4146BE48
    xmm2=_mm_min_ss(xmm2,m.s(edi+0x84)); //4146BE4C
    xmm3=_mm_mul_ps(xmm3,xmm1); //4146BE54
    xmm4=m.s(edi+0x70); //4146BE57
    xmm4=_mm_min_ss(xmm4,xmm2); //4146BE5C
    xmm1=m.p(edi+0x24); //4146BE60
    xmm5=xmm3; //4146BE65
    xmm5=_mm_mul_ps(xmm5,xmm1); //4146BE68
    xmm6=xmm5; //4146BE6B
    xmm6=_mm_shuffle_ps(xmm6,xmm5,0x55); //4146BE6E
    xmm6=_mm_add_ss(xmm6,xmm5); //4146BE72
    xmm4=_mm_sub_ss(xmm4,xmm6); //4146BE76
    flags=float_flags(xmm4,xmm0,false); //4146BE7A
    if(flags.carry||flags.zero)goto label_4146BEA8; //4146BE7D
    xmm2=_mm_mul_ss(xmm2,m.s(edi+0x6c)); //4146BE7F
    eax=m.word(0x4223ca04); //4146BE84
    xmm2=_mm_mul_ss(xmm2,m.s(eax+0x20)); //4146BE89
    xmm2=_mm_mul_ss(xmm2,m.s(edi+0xa0)); //4146BE8E
    xmm4=_mm_min_ss(xmm4,xmm2); //4146BE96
    xmm4=_mm_shuffle_ps(xmm4,xmm4,0); //4146BE9A
    xmm4=_mm_mul_ps(xmm4,xmm3); //4146BE9E
    xmm1=_mm_add_ps(xmm1,xmm4); //4146BEA1
    m.put64(edi+0x24,low64(xmm1)); //4146BEA4
label_4146BEA8:;
    xmm2=xmm1; //4146BEA8
    xmm2=_mm_mul_ps(xmm2,xmm1); //4146BEAB
    xmm3=xmm2; //4146BEAE
    xmm3=_mm_shuffle_ps(xmm3,xmm2,0x55); //4146BEB1
    xmm3=_mm_add_ss(xmm3,xmm2); //4146BEB5
    xmm2=m.s(edi+0x2c); //4146BEB9
    xmm4=xmm2; //4146BEBE
    xmm4=_mm_mul_ss(xmm4,xmm2); //4146BEC1
    xmm4=_mm_add_ss(xmm4,xmm3); //4146BEC5
    xmm3=_mm_xor_ps(xmm3,xmm3); //4146BEC9
    xmm3=_mm_move_ss(xmm3,_mm_sqrt_ss(xmm4)); //4146BECC
    flags=float_flags(xmm3,xmm0,false); //4146BED0
    if(flags.carry||flags.zero)goto label_4146C99F; //4146BED3
    eax=m.word(edi+8); //4146BED9
    m.stack_put(ebp-0x14c,eax.read()); //4146BEDC
    xmm0=m.p(edi); //4146BEE2
    m.stack_put64(ebp-0x154,low64(xmm0)); //4146BEE6
    eax=m.word(0x4223ca04); //4146BEEE
    xmm3=m.s(eax+0x20); //4146BEF3
    xmm2=_mm_mul_ss(xmm2,xmm3); //4146BEF8
    xmm2=_mm_add_ss(xmm2,m.stack_s(ebp-0x14c)); //4146BEFC
    xmm3=_mm_unpacklo_ps(xmm3,xmm3); //4146BF04
    xmm3=_mm_mul_ps(xmm3,xmm1); //4146BF07
    xmm3=_mm_add_ps(xmm3,xmm0); //4146BF0A
    m.stack_put64(ebp-0x34,low64(xmm3)); //4146BF0D
    m.stack_put(ebp-0x2c,low(xmm2)); //4146BF11
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146BF16
    m.stack_putf(ebp-0x90,xmm0,false); //4146BF19
    m.stack_putf(ebp-0xa0,xmm0,false); //4146BF20
    m.stack_put(ebp-0x80,0u); //4146BF27
    xmm1=m.f(0x4205a5d0,true); //4146BF2E
    m.stack_putf(ebp-0x74,xmm1,false); //4146BF35
    m.stack_putf(ebp-0x5c,xmm0,false); //4146BF39
    eax=0x3b57865fu; //4146BF3D
    eax=std::rotr(eax.read(),int(0x16u&31u)); //4146BF42
    {const U left=eax.read(),right=0x406f852au;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146BF45
    {const U left=eax.read(),right=0x650050au;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146BF4A
    {const U left=eax.read(),right=0x19f8b2c2u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146BF4F
    goto label_4146BF56; //4146BF54
label_4146BF56:;
    esi=(ebp-0xa0); //4146BF56
    ebx=(ebp-0x34); //4146BF5C
    edx=(ebp-0x154); //4146BF5F
    ecx=edi; //4146BF65
    abi.push_word(esi.read()); //4146BF67
    abi.push_word(eax.read()); //4146BF68
    abi.push_word(ebx.read()); //4146BF69
    abi.push_word(edx.read()); //4146BF6A
    {const auto nested=abi.begin_call(0x4146BF6Bu,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146BF6B
    xmm1=m.stack_s(ebp-0x74); //4146BF70
    xmm0=m.s(0x4205a554); //4146BF75
    flags=float_flags(xmm0,xmm1,false); //4146BF7D
    if(flags.zero)goto label_4146C19B; //4146BF80
    m.put_byte(edi+0x8a,1u); //4146BF86
    xmm0=m.s(edi+0x2c); //4146BF8D
    xmm3=m.stack_s(ebp-0x80); //4146BF92
    xmm5=xmm3; //4146BF97
    xmm5=_mm_mul_ss(xmm5,xmm0); //4146BF9A
    xmm2=m.p(edi+0x24); //4146BF9E
    xmm4=m.stack_p(ebp-0x88); //4146BFA3
    xmm6=xmm4; //4146BFAB
    xmm6=_mm_mul_ps(xmm6,xmm2); //4146BFAE
    xmm7=xmm6; //4146BFB1
    xmm7=_mm_shuffle_ps(xmm7,xmm6,0x55); //4146BFB4
    xmm7=_mm_add_ss(xmm7,xmm6); //4146BFB8
    xmm7=_mm_add_ss(xmm7,xmm5); //4146BFBC
    xmm5=xmm7; //4146BFC0
    xmm5=_mm_mul_ss(xmm5,xmm3); //4146BFC3
    xmm7=_mm_shuffle_ps(xmm7,xmm7,0); //4146BFC7
    xmm7=_mm_mul_ps(xmm7,xmm4); //4146BFCB
    xmm2=_mm_sub_ps(xmm2,xmm7); //4146BFCE
    m.put64(edi+0x24,low64(xmm2)); //4146BFD1
    xmm0=_mm_sub_ss(xmm0,xmm5); //4146BFD5
    m.put(edi+0x2c,low(xmm0)); //4146BFD9
    xmm5=xmm2; //4146BFDE
    xmm5=_mm_mul_ps(xmm5,xmm4); //4146BFE1
    xmm6=xmm5; //4146BFE4
    xmm6=_mm_shuffle_ps(xmm6,xmm5,0x55); //4146BFE7
    xmm6=_mm_add_ss(xmm6,xmm5); //4146BFEB
    xmm5=xmm0; //4146BFEF
    xmm5=_mm_mul_ss(xmm5,xmm3); //4146BFF2
    xmm5=_mm_add_ss(xmm5,xmm6); //4146BFF6
    xmm6=_mm_xor_ps(xmm6,xmm6); //4146BFFA
    flags=float_flags(xmm5,xmm6,false); //4146BFFD
    if(!flags.carry)goto label_4146C020; //4146C000
    xmm6=xmm5; //4146C002
    xmm6=_mm_shuffle_ps(xmm6,xmm5,0); //4146C005
    xmm6=_mm_mul_ps(xmm6,xmm4); //4146C009
    xmm2=_mm_sub_ps(xmm2,xmm6); //4146C00C
    m.put64(edi+0x24,low64(xmm2)); //4146C00F
    xmm3=_mm_mul_ss(xmm3,xmm5); //4146C013
    xmm0=_mm_sub_ss(xmm0,xmm3); //4146C017
    m.put(edi+0x2c,low(xmm0)); //4146C01B
label_4146C020:;
    eax=m.word(0x4223ca04); //4146C020
    xmm3=m.s(0x4205a554); //4146C025
    xmm3=_mm_sub_ss(xmm3,xmm1); //4146C02D
    xmm3=_mm_mul_ss(xmm3,m.s(eax+0x20)); //4146C031
    xmm0=_mm_mul_ss(xmm0,xmm3); //4146C036
    xmm0=_mm_add_ss(xmm0,m.stack_s(ebp-0x8c)); //4146C03A
    xmm3=_mm_unpacklo_ps(xmm3,xmm3); //4146C042
    xmm3=_mm_mul_ps(xmm3,xmm2); //4146C045
    xmm1=m.stack_p(ebp-0x94); //4146C048
    xmm1=_mm_add_ps(xmm1,xmm3); //4146C050
    m.stack_put64(ebp-0x34,low64(xmm1)); //4146C053
    m.stack_put(ebp-0x2c,low(xmm0)); //4146C057
    eax=0x92308855u; //4146C05C
    {const U left=eax.read(),right=0x6cf72191u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146C061
    {const U left=eax.read(),right=0xa2de0d6u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146C066
    {const U left=eax.read(),right=0x2d15c619u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146C06B
    (void)0; //4146C070
    goto label_4146C075; //4146C073
label_4146C075:;
    ecx=edi; //4146C075
    abi.push_word(esi.read()); //4146C077
    abi.push_word(eax.read()); //4146C078
    eax=(ebp-0x34); //4146C079
    abi.push_word(eax.read()); //4146C07C
    eax=(ebp-0x94); //4146C07D
    abi.push_word(eax.read()); //4146C083
    {const auto nested=abi.begin_call(0x4146C084u,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146C084
    xmm2=m.stack_s(ebp-0x74); //4146C089
    xmm0=m.s(0x4205a554); //4146C08E
    flags=float_flags(xmm0,xmm2,false); //4146C096
    if(flags.zero)goto label_4146C19B; //4146C099
    xmm0=m.s(edi+0x2c); //4146C09F
    xmm3=m.stack_s(ebp-0x80); //4146C0A4
    xmm5=xmm3; //4146C0A9
    xmm5=_mm_mul_ss(xmm5,xmm0); //4146C0AC
    xmm1=m.p(edi+0x24); //4146C0B0
    xmm4=m.stack_p(ebp-0x88); //4146C0B5
    xmm6=xmm4; //4146C0BD
    xmm6=_mm_mul_ps(xmm6,xmm1); //4146C0C0
    xmm7=xmm6; //4146C0C3
    xmm7=_mm_shuffle_ps(xmm7,xmm6,0x55); //4146C0C6
    xmm7=_mm_add_ss(xmm7,xmm6); //4146C0CA
    xmm7=_mm_add_ss(xmm7,xmm5); //4146C0CE
    xmm5=xmm7; //4146C0D2
    xmm5=_mm_mul_ss(xmm5,xmm3); //4146C0D5
    xmm7=_mm_shuffle_ps(xmm7,xmm7,0); //4146C0D9
    xmm7=_mm_mul_ps(xmm7,xmm4); //4146C0DD
    xmm1=_mm_sub_ps(xmm1,xmm7); //4146C0E0
    m.put64(edi+0x24,low64(xmm1)); //4146C0E3
    xmm0=_mm_sub_ss(xmm0,xmm5); //4146C0E7
    m.put(edi+0x2c,low(xmm0)); //4146C0EB
    xmm5=xmm1; //4146C0F0
    xmm5=_mm_mul_ps(xmm5,xmm4); //4146C0F3
    xmm6=xmm5; //4146C0F6
    xmm6=_mm_shuffle_ps(xmm6,xmm5,0x55); //4146C0F9
    xmm6=_mm_add_ss(xmm6,xmm5); //4146C0FD
    xmm5=xmm0; //4146C101
    xmm5=_mm_mul_ss(xmm5,xmm3); //4146C104
    xmm5=_mm_add_ss(xmm5,xmm6); //4146C108
    xmm6=_mm_xor_ps(xmm6,xmm6); //4146C10C
    flags=float_flags(xmm5,xmm6,false); //4146C10F
    if(!flags.carry)goto label_4146C132; //4146C112
    xmm6=xmm5; //4146C114
    xmm6=_mm_shuffle_ps(xmm6,xmm5,0); //4146C117
    xmm6=_mm_mul_ps(xmm6,xmm4); //4146C11B
    xmm1=_mm_sub_ps(xmm1,xmm6); //4146C11E
    m.put64(edi+0x24,low64(xmm1)); //4146C121
    xmm3=_mm_mul_ss(xmm3,xmm5); //4146C125
    xmm0=_mm_sub_ss(xmm0,xmm3); //4146C129
    m.put(edi+0x2c,low(xmm0)); //4146C12D
label_4146C132:;
    eax=m.word(0x4223ca04); //4146C132
    xmm3=m.s(0x4205a554); //4146C137
    xmm3=_mm_sub_ss(xmm3,xmm2); //4146C13F
    xmm3=_mm_mul_ss(xmm3,m.s(eax+0x20)); //4146C143
    xmm0=_mm_mul_ss(xmm0,xmm3); //4146C148
    xmm0=_mm_add_ss(xmm0,m.stack_s(ebp-0x8c)); //4146C14C
    xmm3=_mm_unpacklo_ps(xmm3,xmm3); //4146C154
    xmm3=_mm_mul_ps(xmm3,xmm1); //4146C157
    xmm1=m.stack_p(ebp-0x94); //4146C15A
    xmm1=_mm_add_ps(xmm1,xmm3); //4146C162
    m.stack_put64(ebp-0x34,low64(xmm1)); //4146C165
    m.stack_put(ebp-0x2c,low(xmm0)); //4146C169
    eax=0x95d69964u; //4146C16E
    {const U left=eax.read(),right=0x4096cfd2u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146C173
    eax=std::rotl(eax.read(),int(0x10u&31u)); //4146C178
    eax=std::rotr(eax.read(),int(0xfu&31u)); //4146C17B
    eax=std::rotr(eax.read(),int(3u&31u)); //4146C17E
    {const U left=eax.read(),right=0x4c65e5beu;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146C181
    ecx=edi; //4146C187
    abi.push_word(esi.read()); //4146C189
    abi.push_word(eax.read()); //4146C18A
    eax=(ebp-0x34); //4146C18B
    abi.push_word(eax.read()); //4146C18E
    eax=(ebp-0x94); //4146C18F
    abi.push_word(eax.read()); //4146C195
    {const auto nested=abi.begin_call(0x4146C196u,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146C196
label_4146C19B:;
    xmm0=m.stack_p(ebp-0x94); //4146C19B
    m.put64(edi,low64(xmm0)); //4146C1A3
    xmm0=m.stack_s(ebp-0x8c); //4146C1A7
    m.put(edi+8,low(xmm0)); //4146C1AF
    goto label_4146C99F; //4146C1B4
label_4146C1B9:;
    esi=m.word(edi+0x108); //4146C1B9
    eax=m.word(0x425006f4); //4146C1BF
    ecx=m.word(0x42518540); //4146C1C4
    edx=components.calls.tls_array_word_for_fs2c_load(0x4146C1CAu); //4146C1CA
    ecx=m.word(edx+ecx*4); //4146C1D1
    flags=sub_flags(eax.read(),m.word(ecx+8),32); //4146C1D4
    if(!(!(!flags.zero&&(flags.sign==flags.overflow))))throw UnsupportedCandidateContextGeneratorPath("reached generator dependency cold/pointer/index branch"); //4146C1DA
    eax=m.word(0x425007fc); //4146C1E0
    xmm1=m.s(eax+esi); //4146C1E5
    xmm1=_mm_mul_ss(xmm1,m.s(0x4206cde4)); //4146C1EA
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146C1F2
    flags=float_flags(xmm1,xmm0,false); //4146C1F5
    xmm0=m.s(edi+0x2c); //4146C1F8
    if(flags.carry||flags.zero)goto label_4146C243; //4146C1FD
    xmm2=m.p(edi+0x24); //4146C1FF
    xmm3=xmm2; //4146C204
    xmm3=_mm_mul_ps(xmm3,xmm2); //4146C207
    xmm4=xmm3; //4146C20A
    xmm4=_mm_shuffle_ps(xmm4,xmm3,0x55); //4146C20D
    xmm4=_mm_add_ss(xmm4,xmm3); //4146C211
    xmm3=xmm0; //4146C215
    xmm3=_mm_mul_ss(xmm3,xmm0); //4146C218
    xmm3=_mm_add_ss(xmm3,xmm4); //4146C21C
    xmm3=_mm_move_ss(xmm3,_mm_sqrt_ss(xmm3)); //4146C220
    flags=float_flags(xmm3,xmm1,false); //4146C224
    if(flags.carry||flags.zero)goto label_4146C243; //4146C227
    xmm1=_mm_div_ss(xmm1,xmm3); //4146C229
    xmm3=xmm1; //4146C22D
    xmm3=_mm_unpacklo_ps(xmm3,xmm1); //4146C230
    xmm3=_mm_mul_ps(xmm3,xmm2); //4146C233
    m.put64(edi+0x24,low64(xmm3)); //4146C236
    xmm0=_mm_mul_ss(xmm0,xmm1); //4146C23A
    m.put(edi+0x2c,low(xmm0)); //4146C23E
label_4146C243:;
    eax=m.word(edi+0x78); //4146C243
    ecx=eax; //4146C246
    {const U result=(ecx.read_masked(0xFFFFFFFEu)&4294967294u);flags=test_flags(result,32);ecx=result;} //4146C248
    m.put(edi+0x78,ecx.read()); //4146C24B
    xmm1=xmm0; //4146C24E
    flags=test_flags(((eax.read_masked(0x6u)>>0)&6u),8); //4146C251
    if(flags.zero)goto label_4146C25D; //4146C253
    xmm1=m.s(0x4206db34); //4146C255
label_4146C25D:;
    xmm1=_mm_add_ss(xmm1,m.s(edi+0x48)); //4146C25D
    m.put(edi+0x2c,low(xmm1)); //4146C262
    xmm3=m.s(edi+0x9c); //4146C267
    xmm2=_mm_xor_ps(xmm2,xmm2); //4146C26F
    flags=float_flags(xmm2,xmm3,false); //4146C272
    if(!flags.carry)goto label_4146C2A0; //4146C275
    xmm4=m.s(0x420709cc); //4146C277
    xmm4=_mm_mul_ss(xmm4,xmm3); //4146C27F
    xmm5=m.s(0x4205a554); //4146C283
    xmm4=_mm_add_ss(xmm4,xmm5); //4146C28B
    xmm4=_mm_max_ss(xmm4,xmm2); //4146C28F
    xmm4=_mm_min_ss(xmm4,xmm5); //4146C293
    xmm1=_mm_mul_ss(xmm1,xmm4); //4146C297
    m.put(edi+0x2c,low(xmm1)); //4146C29B
label_4146C2A0:;
    xmm1=_mm_sub_ss(xmm1,m.s(edi+0x7c)); //4146C2A0
    m.put(edi+0x2c,low(xmm1)); //4146C2A5
    xmm1=_mm_sub_ss(xmm1,xmm0); //4146C2AA
    xmm1=_mm_mul_ss(xmm1,m.s(edi+0x58)); //4146C2AE
    xmm1=_mm_add_ss(xmm1,xmm3); //4146C2B3
    xmm0=m.s(edi+0x5c); //4146C2B7
    xmm2=_mm_max_ss(xmm2,xmm1); //4146C2BC
    xmm3=xmm0; //4146C2C0
    xmm3=_mm_cmplt_ss(xmm3,xmm1); //4146C2C3
    xmm1=xmm3; //4146C2C8
    xmm1=_mm_andnot_ps(xmm1,xmm2); //4146C2CB
    xmm3=_mm_and_ps(xmm3,xmm0); //4146C2CE
    xmm3=_mm_or_ps(xmm3,xmm1); //4146C2D1
    m.put(edi+0x9c,low(xmm3)); //4146C2D4
    flags=test_flags(((ecx.read_masked(0x1u)>>0)&1u),8); //4146C2DC
    if(flags.zero)goto label_4146BCFA; //4146C2DF
label_4146C2E5:;
    m.put(edi+0x2c,0u); //4146C2E5
    xmm0=m.p(edi+0x24); //4146C2EC
    xmm1=xmm0; //4146C2F1
    xmm1=_mm_mul_ps(xmm1,xmm0); //4146C2F4
    xmm2=xmm1; //4146C2F7
    xmm2=_mm_shuffle_ps(xmm2,xmm1,0x55); //4146C2FA
    xmm2=_mm_add_ss(xmm2,xmm1); //4146C2FE
    xmm1=_mm_xor_ps(xmm1,xmm1); //4146C302
    xmm1=_mm_move_ss(xmm1,_mm_sqrt_ss(xmm2)); //4146C305
    flags=float_flags(xmm1,m.s(0x4206cdbc),false); //4146C309
    if(flags.carry||flags.zero)goto label_4146C357; //4146C310
    xmm2=m.s(edi+0x60); //4146C312
    xmm2=_mm_max_ss(xmm2,xmm1); //4146C317
    xmm2=_mm_mul_ss(xmm2,m.s(edi+0x64)); //4146C31B
    eax=m.word(0x4223ca04); //4146C320
    xmm2=_mm_mul_ss(xmm2,m.s(eax+0x20)); //4146C325
    xmm3=xmm1; //4146C32A
    xmm3=_mm_sub_ss(xmm3,xmm2); //4146C32D
    xmm2=_mm_xor_ps(xmm2,xmm2); //4146C331
    xmm2=_mm_max_ss(xmm2,xmm3); //4146C334
    flags=float_flags(xmm2,xmm1,false); //4146C338
    if(flags.zero)goto label_4146C374; //4146C33B
    xmm2=_mm_div_ss(xmm2,xmm1); //4146C33D
    xmm1=xmm2; //4146C341
    xmm1=_mm_mul_ss(xmm1,xmm0); //4146C344
    m.put(edi+0x24,low(xmm1)); //4146C348
    xmm0=_mm_shuffle_ps(xmm0,xmm0,0x55); //4146C34D
    xmm0=_mm_mul_ss(xmm0,xmm2); //4146C351
    goto label_4146C361; //4146C355
label_4146C357:;
    m.put(edi+0x24,0u); //4146C357
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146C35E
label_4146C361:;
    m.put(edi+0x28,low(xmm0)); //4146C361
    m.put(edi+0x2c,0u); //4146C366
    m.stack_put(ebp-0x10,0xffffffffu); //4146C36D
label_4146C374:;
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146C374
    m.stack_put64(ebp-0xb0,low64(xmm0)); //4146C377
    m.stack_put(ebp-0xa8,0u); //4146C37E
    m.stack_put64(ebp-0xec,low64(xmm0)); //4146C388
    m.stack_put(ebp-0xe4,0u); //4146C38F
    m.stack_put64(ebp-0x18c,low64(xmm0)); //4146C399
    m.stack_put(ebp-0x184,0u); //4146C3A0
    eax=(ebx+0xc); //4146C3AA
    m.stack_put(ebp-0x10,0xffffffffu); //4146C3AD
    ecx=(ebp-0x18c); //4146C3B4
    edx=(ebp-0xec); //4146C3BA
    esi=(ebp-0xb0); //4146C3C0
    abi.push_word(ecx.read()); //4146C3C6
    abi.push_word(edx.read()); //4146C3C7
    abi.push_word(esi.read()); //4146C3C8
    abi.push_word(eax.read()); //4146C3C9
    {const auto nested=abi.begin_call(0x4146C3CAu,5u);candidate_entry_angle_vectors_with_abi_ordinary(nested,frame.stack_base,abi,common,components.angles);} //4146C3CA
    {const U left=esp.read(),right=0x10u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //4146C3CF
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146C3D2
    flags=float_flags(xmm0,m.stack_s(ebp-0xa8),false); //4146C3D5
    if(flags.zero)goto label_4146C429; //4146C3DC
    xmm1=m.stack_p(ebp-0xb0); //4146C3DE
    xmm2=xmm1; //4146C3E6
    xmm2=_mm_mul_ps(xmm2,xmm1); //4146C3E9
    xmm3=xmm2; //4146C3EC
    xmm3=_mm_shuffle_ps(xmm3,xmm2,0x55); //4146C3EF
    xmm3=_mm_add_ss(xmm3,xmm2); //4146C3F3
    xmm2=_mm_xor_ps(xmm2,xmm2); //4146C3F7
    xmm2=_mm_move_ss(xmm2,_mm_sqrt_ss(xmm3)); //4146C3FA
    xmm2=_mm_add_ss(xmm2,m.s(0x4205a5cc)); //4146C3FE
    xmm3=m.s(0x4205a554); //4146C406
    xmm3=_mm_div_ss(xmm3,xmm2); //4146C40E
    xmm3=_mm_unpacklo_ps(xmm3,xmm3); //4146C412
    xmm3=_mm_mul_ps(xmm3,xmm1); //4146C415
    m.stack_put64(ebp-0xb0,low64(xmm3)); //4146C418
    m.stack_put(ebp-0xa8,0u); //4146C41F
label_4146C429:;
    flags=float_flags(xmm0,m.stack_s(ebp-0xe4),false); //4146C429
    xmm0=m.stack_p(ebp-0xec); //4146C430
    if(flags.zero)goto label_4146C47E; //4146C438
    xmm1=xmm0; //4146C43A
    xmm1=_mm_mul_ps(xmm1,xmm0); //4146C43D
    xmm2=xmm1; //4146C440
    xmm2=_mm_shuffle_ps(xmm2,xmm1,0x55); //4146C443
    xmm2=_mm_add_ss(xmm2,xmm1); //4146C447
    xmm1=_mm_xor_ps(xmm1,xmm1); //4146C44B
    xmm1=_mm_move_ss(xmm1,_mm_sqrt_ss(xmm2)); //4146C44E
    xmm1=_mm_add_ss(xmm1,m.s(0x4205a5cc)); //4146C452
    xmm2=m.s(0x4205a554); //4146C45A
    xmm2=_mm_div_ss(xmm2,xmm1); //4146C462
    xmm2=_mm_shuffle_ps(xmm2,xmm2,0); //4146C466
    xmm0=_mm_mul_ps(xmm0,xmm2); //4146C46A
    m.stack_put64(ebp-0xec,low64(xmm0)); //4146C46D
    m.stack_put(ebp-0xe4,0u); //4146C474
label_4146C47E:;
    xmm3=m.f(edi+0x30); //4146C47E
    xmm2=m.f(edi+0x34); //4146C482
    xmm1=m.s(edi+0x84); //4146C486
    m.put(edi+0x2c,0u); //4146C48E
    xmm4=m.stack_p(ebp-0xb0); //4146C495
    xmm3=_mm_shuffle_ps(xmm3,xmm3,0); //4146C49D
    xmm3=_mm_mul_ps(xmm3,xmm4); //4146C4A1
    xmm2=_mm_shuffle_ps(xmm2,xmm2,0); //4146C4A4
    xmm2=_mm_mul_ps(xmm2,xmm0); //4146C4A8
    xmm2=_mm_add_ps(xmm2,xmm3); //4146C4AB
    xmm0=xmm2; //4146C4AE
    xmm0=_mm_mul_ps(xmm0,xmm2); //4146C4B1
    xmm3=xmm0; //4146C4B4
    xmm3=_mm_shuffle_ps(xmm3,xmm0,0x55); //4146C4B7
    xmm3=_mm_add_ss(xmm3,xmm0); //4146C4BB
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146C4BF
    xmm0=_mm_move_ss(xmm0,_mm_sqrt_ss(xmm3)); //4146C4C2
    xmm3=m.s(0x4205a554); //4146C4C6
    xmm5=xmm1; //4146C4CE
    xmm5=_mm_min_ss(xmm5,xmm0); //4146C4D1
    xmm0=_mm_max_ss(xmm0,xmm3); //4146C4D5
    xmm3=_mm_div_ss(xmm3,xmm0); //4146C4D9
    xmm3=_mm_shuffle_ps(xmm3,xmm3,0); //4146C4DD
    xmm3=_mm_mul_ps(xmm3,xmm2); //4146C4E1
    xmm0=m.p(edi+0x24); //4146C4E4
    m.stack_putf(ebp-0xc0,xmm3,false); //4146C4E9
    xmm2=xmm3; //4146C4F0
    xmm2=_mm_mul_ps(xmm2,xmm0); //4146C4F3
    xmm3=xmm2; //4146C4F6
    xmm3=_mm_shuffle_ps(xmm3,xmm2,0x55); //4146C4F9
    xmm3=_mm_add_ss(xmm3,xmm2); //4146C4FD
    xmm2=xmm5; //4146C501
    xmm2=_mm_sub_ss(xmm2,xmm3); //4146C504
    xmm4=_mm_xor_ps(xmm4,xmm4); //4146C508
    m.stack_putf(ebp-0x174,xmm2,false); //4146C50B
    flags=float_flags(xmm2,xmm4,false); //4146C512
    if(flags.carry||flags.zero)goto label_4146C92E; //4146C515
    esi=m.word(ebx+0x30); //4146C51B
    eax=0x7eab1db7u; //4146C51E
    {const U left=eax.read(),right=0x605c9128u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146C523
    eax=std::rotl(eax.read(),int(0x1au&31u)); //4146C528
    {const U left=eax.read(),right=0xf954c1bu;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146C52B
    {const U left=eax.read(),right=0x73eed5b7u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146C530
    goto label_4146C537; //4146C535
label_4146C537:;
    ecx.write_masked(0xFFu,(1u)<<0); //4146C537
    flags=test_flags(eax.read()&esi.read(),32); //4146C539
    if(!flags.zero)goto label_4146C554; //4146C53B
    eax=m.byte(edi+0x78); //4146C53D
    {const U result=((eax.read_masked(0x2u)>>0)&2u);flags=test_flags(result,8);eax.write_masked(0xFFu,(result)<<0);} //4146C541
    eax.write_masked(0xFFu,(shift((eax.read_masked(0xFFu)>>0),1u,8,false,false,flags))<<0); //4146C543
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146C545
    flags=float_flags(xmm0,m.s(edi+0x94),false); //4146C548
    ecx.write_masked(0xFFu,(U(flags.carry))<<0); //4146C54F
    {const U left=(ecx.read_masked(0xFFu)>>0),right=(eax.read_masked(0xFFu)>>0);const U result=left|right;flags=test_flags(result,8);ecx.write_masked(0xFFu,(result)<<0);} //4146C552
label_4146C554:;
    m.stack_put_byte(ebp-0xd0,(ecx.read_masked(0xFFu)>>0)); //4146C554
    m.stack_putf(ebp-0xe0,xmm3,false); //4146C55A
    xmm0=m.s(edi+0x68); //4146C561
    m.stack_putf(ebp-0x164,xmm0,false); //4146C566
    eax=0x256308efu; //4146C56D
    {const U left=eax.read(),right=0x1dc31fbau;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146C572
    {const U left=eax.read(),right=0x3c7ddd30u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146C577
    eax=std::rotl(eax.read(),int(0x1au&31u)); //4146C57C
    {const U left=eax.read(),right=0x172a8830u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146C57F
    goto label_4146C586; //4146C584
label_4146C586:;
    m.stack_put(ebp-0x3c,eax.read()); //4146C586
    flags=test_flags(eax.read()&esi.read(),32); //4146C589
    ebx.write_masked(0xFFu,(U(flags.zero))<<0); //4146C58B
    ecx=m.word(edi+0x108); //4146C58E
    eax=m.word(0x42518540); //4146C594
    edx=components.calls.tls_array_word_for_fs2c_load(0x4146C599u); //4146C599
    eax=m.word(edx+eax*4); //4146C5A0
    edx=m.word(0x424fd7a8); //4146C5A3
    flags=sub_flags(edx.read(),m.word(eax+8),32); //4146C5A9
    if(!(!(!flags.zero&&(flags.sign==flags.overflow))))throw UnsupportedCandidateContextGeneratorPath("reached generator dependency cold/pointer/index branch"); //4146C5AF
    xmm5=_mm_max_ss(xmm5,m.s(0x4205ac80)); //4146C5B5
    m.stack_put(ebp-0x24,low(xmm5)); //4146C5BD
    {const U left=ecx.read(),right=m.word(0x424b0020);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4146C5C2
    m.stack_put(ebp-0x10,0xffffffffu); //4146C5C8
    {const auto nested=abi.begin_call(0x4146C5CFu,5u);handle_native(nested,frame.stack_base,abi,common,components,operands);} //4146C5CF
    ecx=eax; //4146C5D4
    {flags=test_flags(0u,32);eax=0u;} //4146C5D6
    flags=test_flags(ecx.read()&ecx.read(),32); //4146C5D8
    if(flags.zero)goto label_4146C6CE; //4146C5DA
    flags=sub_flags(m.byte(edi+0x3d),0u,8); //4146C5E0
    xmm1=m.stack_s(ebp-0x24); //4146C5E4
    xmm4=xmm1; //4146C5E9
    xmm5=m.s(0x4205a554); //4146C5EC
    xmm2=m.stack_f(ebp-0xe0); //4146C5F4
    xmm3=xmm1; //4146C5FB
    ebx.write_masked(0xFF00u,(m.stack_byte(ebp-0xd0))<<8); //4146C5FE
    if(flags.zero)goto label_4146C7B4; //4146C604
    m.stack_put_byte(ebp-0x1d,(ebx.read_masked(0xFFu)>>0)); //4146C60A
    m.stack_put(ebp-0xa4,esi.read()); //4146C60D
    esi=ecx; //4146C613
    {const auto nested=abi.begin_call(0x4146C615u,5u);resource_native(nested,frame.stack_base,abi,common,components,operands);} //4146C615
    ebx=eax; //4146C61A
    eax=m.word(0x424fdd68); //4146C61C
    ecx=m.word(0x42518540); //4146C621
    edx=components.calls.tls_array_word_for_fs2c_load(0x4146C627u); //4146C627
    ecx=m.word(edx+ecx*4); //4146C62E
    flags=sub_flags(eax.read(),m.word(ecx+8),32); //4146C631
    if(!(!(!flags.zero&&(flags.sign==flags.overflow))))throw UnsupportedCandidateContextGeneratorPath("reached generator dependency cold/pointer/index branch"); //4146C637
    eax=m.word(0x42500358); //4146C63D
    {flags=test_flags(0u,32);ecx=0u;} //4146C642
    flags=sub_flags(m.word(eax+esi),0u,32); //4146C644
    ecx.write_masked(0xFFu,(U(!flags.zero))<<0); //4146C648
    xmm4=m.s(ebx+ecx*4+0x134); //4146C64B
    flags=sub_flags(m.word(ebx+0x1d0),2u,32); //4146C654
    if(flags.sign!=flags.overflow)goto label_4146C6F3; //4146C65B
    m.stack_put(ebp-0x4c,esi.read()); //4146C661
    eax=m.word(0x424fdd70); //4146C664
    ecx=m.word(0x42518540); //4146C669
    edx=components.calls.tls_array_word_for_fs2c_load(0x4146C66Fu); //4146C66F
    ecx=m.word(edx+ecx*4); //4146C676
    flags=sub_flags(eax.read(),m.word(ecx+8),32); //4146C679
    ebx=m.stack_byte(ebp-0x1d); //4146C67F
    ebx.write_masked(0xFF00u,(m.stack_byte(ebp-0xd0))<<8); //4146C683
    if(!(!(!flags.zero&&(flags.sign==flags.overflow))))throw UnsupportedCandidateContextGeneratorPath("reached generator dependency cold/pointer/index branch"); //4146C689
    eax=m.word(0x425007dc); //4146C68F
    ecx=m.stack_word(ebp-0x4c); //4146C694
    flags=sub_flags(m.word(eax+ecx),0u,32); //4146C697
    xmm2=m.stack_f(ebp-0xe0); //4146C69B
    xmm3=m.stack_s(ebp-0x24); //4146C6A2
    ecx=m.stack_word(ebp-0xa4); //4146C6A7
    if(flags.zero||(flags.sign!=flags.overflow))goto label_4146C77E; //4146C6AD
    xmm0=m.s(0x4206ce04); //4146C6B3
    xmm0=_mm_mul_ss(xmm0,xmm4); //4146C6BB
    flags=float_flags(xmm0,m.s(0x4206ce08),false); //4146C6BF
    eax.write_masked(0xFFu,(U(flags.carry))<<0); //4146C6C6
    goto label_4146C780; //4146C6C9
label_4146C6CE:;
    xmm1=m.stack_s(ebp-0x24); //4146C6CE
    xmm4=xmm1; //4146C6D3
    xmm5=m.s(0x4205a554); //4146C6D6
    xmm2=m.stack_f(ebp-0xe0); //4146C6DE
    xmm3=xmm1; //4146C6E5
    ebx.write_masked(0xFF00u,(m.stack_byte(ebp-0xd0))<<8); //4146C6E8
    goto label_4146C7B4; //4146C6EE
label_4146C6F3:;
    {flags=test_flags(0u,32);eax=0u;} //4146C6F3
    xmm2=m.stack_f(ebp-0xe0); //4146C6F5
    xmm3=m.stack_s(ebp-0x24); //4146C6FC
    ecx=m.stack_word(ebp-0xa4); //4146C701
    ebx=m.stack_byte(ebp-0x1d); //4146C707
    ebx.write_masked(0xFF00u,(m.stack_byte(ebp-0xd0))<<8); //4146C70B
    goto label_4146C780; //4146C711
label_4146C713:;
    eax=operands.instruction_operand_word(0x4146C714u); //4146C713
    (void)0; //4146C722
    m.stack_put(ebp-0x154,eax.read()); //4146C736
    ecx=m.stack_word(ebp-0x154); //4146C73C
    eax=(edi+0xa0); //4146C742
    edx=raw(static_cast<std::int32_t>(std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(m.stack_half(ebp-0x60))))); //4146C748
    esi=m.word(ecx); //4146C74C
    abi.push_word(0u); //4146C74E
    abi.push_word(eax.read()); //4146C750
    abi.push_word(0u); //4146C751
    abi.push_word(0u); //4146C753
    abi.push_word(edx.read()); //4146C755
    {const U table=esi;const U target=m.word(table+0x10u);const auto nested=abi.begin_call(0x4146C756u,3u);try{auto entry=CandidateContextGeneratorNativeDispatch::entry(nested,abi);components.calls.surface_virtual10_from_target_with_abi(entry,table,target);abi.complete_opaque_call(nested);}catch(...){abi.fail_opaque_call(nested);throw;}} //4146C756
    xmm0=m.s(edi+0xa0); //4146C759
    xmm0=_mm_mul_ss(xmm0,m.s(0x4206db5c)); //4146C761
    xmm0=_mm_min_ss(xmm0,m.s(0x4205a554)); //4146C769
    m.put(edi+0xa0,low(xmm0)); //4146C771
    goto label_4146B75B; //4146C779
label_4146C77E:;
    {flags=test_flags(0u,32);eax=0u;} //4146C77E
label_4146C780:;
    xmm4=_mm_mul_ss(xmm4,m.s(0x4206ce0c)); //4146C780
    xmm1=m.s(0x4205a554); //4146C788
    xmm4=_mm_min_ss(xmm4,xmm1); //4146C790
    xmm0=xmm4; //4146C794
    flags=test_flags((eax.read_masked(0xFFu)>>0)&(eax.read_masked(0xFFu)>>0),8); //4146C797
    if(!flags.zero)goto label_4146C79E; //4146C799
    xmm0=xmm1; //4146C79B
label_4146C79E:;
    xmm5=xmm0; //4146C79E
    flags=test_flags((ebx.read_masked(0xFF00u)>>8)&(ebx.read_masked(0xFF00u)>>8),8); //4146C7A1
    if(!flags.zero)goto label_4146C7A8; //4146C7A3
    xmm5=xmm4; //4146C7A5
label_4146C7A8:;
    flags=test_flags(m.stack_word(ebp-0x3c)&ecx.read(),32); //4146C7A8
    if(flags.zero)goto label_4146C7B0; //4146C7AB
    xmm5=xmm0; //4146C7AD
label_4146C7B0:;
    xmm4=_mm_mul_ss(xmm4,xmm3); //4146C7B0
label_4146C7B4:;
    {const U left=(ebx.read_masked(0xFFu)>>0),right=(ebx.read_masked(0xFF00u)>>8);const U result=left|right;flags=test_flags(result,8);ebx.write_masked(0xFFu,(result)<<0);} //4146C7B4
    flags=test_flags((ebx.read_masked(0xFF00u)>>8)&(ebx.read_masked(0xFF00u)>>8),8); //4146C7B6
    if(flags.zero)goto label_4146C7CA; //4146C7B8
    xmm0=m.s(0x4206ce10); //4146C7BA
    xmm5=_mm_min_ss(xmm5,xmm0); //4146C7C2
    xmm4=_mm_mul_ss(xmm4,xmm0); //4146C7C6
label_4146C7CA:;
    xmm5=_mm_mul_ss(xmm5,xmm3); //4146C7CA
    flags=test_flags((ebx.read_masked(0xFFu)>>0)&(ebx.read_masked(0xFFu)>>0),8); //4146C7CE
    if(!flags.zero)goto label_4146C8E4; //4146C7D0
    m.stack_put(ebp-0x24,eax.read()); //4146C7D6
    esi=m.word(edi+0x108); //4146C7D9
    eax=m.word(0x42500884); //4146C7DF
    ecx=m.word(0x42518540); //4146C7E4
    edx=components.calls.tls_array_word_for_fs2c_load(0x4146C7EAu); //4146C7EA
    ecx=m.word(edx+ecx*4); //4146C7F1
    flags=sub_flags(eax.read(),m.word(ecx+8),32); //4146C7F4
    if(!(!(!flags.zero&&(flags.sign==flags.overflow))))throw UnsupportedCandidateContextGeneratorPath("reached generator dependency cold/pointer/index branch"); //4146C7FA
    eax=m.word(0x42500850); //4146C800
    flags=sub_flags(m.byte(eax+esi),0u,8); //4146C805
    if(!flags.zero)goto label_4146C893; //4146C809
    m.stack_put(ebp-0xd0,low(xmm5)); //4146C80F
    m.stack_put(ebp-0x38,low(xmm4)); //4146C817
    esi=m.word(edi+0x108); //4146C81C
    eax=m.word(0x425007f4); //4146C822
    ecx=m.word(0x42518540); //4146C827
    edx=components.calls.tls_array_word_for_fs2c_load(0x4146C82Du); //4146C82D
    ecx=m.word(edx+ecx*4); //4146C834
    flags=sub_flags(eax.read(),m.word(ecx+8),32); //4146C837
    if(!(!(!flags.zero&&(flags.sign==flags.overflow))))throw UnsupportedCandidateContextGeneratorPath("reached generator dependency cold/pointer/index branch"); //4146C83D
    {const U left=esi.read(),right=m.word(0x424fdd60);const U result=left+right;flags=add_flags(left,right,32);esi=result;} //4146C843
    m.stack_put(ebp-0x10,0xffffffffu); //4146C849
    ecx=esi; //4146C850
    {const auto nested=abi.begin_call(0x4146C852u,5u);handle_native(nested,frame.stack_base,abi,common,components,operands);} //4146C852
    flags=test_flags(eax.read()&eax.read(),32); //4146C857
    eax.write_masked(0xFFu,(U(!flags.zero))<<0); //4146C859
    {const U left=(eax.read_masked(0xFFu)>>0),right=m.stack_byte(ebp-0x24);const U result=left|right;flags=test_flags(result,8);eax.write_masked(0xFFu,(result)<<0);} //4146C85C
    if(flags.zero)goto label_4146C877; //4146C85F
    xmm2=m.stack_f(ebp-0xe0); //4146C861
    xmm4=m.stack_s(ebp-0x38); //4146C868
    xmm5=m.stack_s(ebp-0xd0); //4146C86D
    goto label_4146C893; //4146C875
label_4146C877:;
    xmm5=m.stack_s(ebp-0xd0); //4146C877
    xmm5=_mm_mul_ss(xmm5,m.s(0x4206ce04)); //4146C87F
    xmm2=m.stack_f(ebp-0xe0); //4146C887
    xmm4=m.stack_s(ebp-0x38); //4146C88E
label_4146C893:;
    xmm2=_mm_max_ss(xmm2,m.s(0x4205a5c4)); //4146C893
    xmm4=_mm_mul_ss(xmm4,m.s(0x4206ce04)); //4146C89B
    xmm4=_mm_add_ss(xmm4,m.s(0x4206ce14)); //4146C8A3
    flags=float_flags(xmm2,xmm4,false); //4146C8AB
    if(flags.carry||flags.zero)goto label_4146C8E4; //4146C8AE
    xmm2=_mm_sub_ss(xmm2,xmm4); //4146C8B0
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146C8B4
    xmm2=_mm_max_ss(xmm2,xmm0); //4146C8B7
    xmm2=_mm_mul_ss(xmm2,m.s(0x4206ce18)); //4146C8BB
    xmm1=m.s(0x4205a554); //4146C8C3
    xmm2=_mm_add_ss(xmm2,xmm1); //4146C8CB
    xmm2=_mm_max_ss(xmm2,xmm0); //4146C8CF
    xmm2=_mm_min_ss(xmm2,xmm1); //4146C8D3
    xmm0=m.stack_f(ebp-0x164); //4146C8D7
    xmm0=_mm_mul_ss(xmm0,xmm2); //4146C8DE
    goto label_4146C8EB; //4146C8E2
label_4146C8E4:;
    xmm0=m.stack_f(ebp-0x164); //4146C8E4
label_4146C8EB:;
    xmm5=_mm_mul_ss(xmm5,xmm0); //4146C8EB
    eax=m.word(0x4223ca04); //4146C8EF
    xmm5=_mm_mul_ss(xmm5,m.s(eax+0x20)); //4146C8F4
    xmm5=_mm_mul_ss(xmm5,m.s(edi+0xa0)); //4146C8F9
    xmm1=m.stack_f(ebp-0x174); //4146C901
    xmm1=_mm_min_ss(xmm1,xmm5); //4146C908
    xmm1=_mm_shuffle_ps(xmm1,xmm1,0); //4146C90C
    xmm0=m.stack_f(ebp-0xc0); //4146C910
    xmm1=_mm_mul_ps(xmm1,xmm0); //4146C917
    xmm0=m.p(edi+0x24); //4146C91A
    xmm0=_mm_add_ps(xmm0,xmm1); //4146C91F
    m.put64(edi+0x24,low64(xmm0)); //4146C922
    xmm1=m.s(edi+0x84); //4146C926
label_4146C92E:;
    m.put(edi+0x2c,0u); //4146C92E
    xmm2=xmm0; //4146C935
    xmm2=_mm_mul_ps(xmm2,xmm0); //4146C938
    xmm3=xmm2; //4146C93B
    xmm3=_mm_shuffle_ps(xmm3,xmm2,0x55); //4146C93E
    xmm3=_mm_add_ss(xmm3,xmm2); //4146C942
    xmm2=_mm_xor_ps(xmm2,xmm2); //4146C946
    xmm2=_mm_move_ss(xmm2,_mm_sqrt_ss(xmm3)); //4146C949
    flags=float_flags(xmm2,xmm1,false); //4146C94D
    if(flags.carry||flags.zero)goto label_4146C97D; //4146C950
    xmm1=_mm_div_ss(xmm1,xmm2); //4146C952
    xmm1=_mm_shuffle_ps(xmm1,xmm1,0); //4146C956
    xmm0=_mm_mul_ps(xmm0,xmm1); //4146C95A
    m.put64(edi+0x24,low64(xmm0)); //4146C95D
    m.put(edi+0x2c,0u); //4146C961
    xmm1=xmm0; //4146C968
    xmm1=_mm_mul_ps(xmm1,xmm0); //4146C96B
    xmm2=xmm1; //4146C96E
    xmm2=_mm_shuffle_ps(xmm2,xmm1,0x55); //4146C971
    xmm2=_mm_add_ss(xmm2,xmm1); //4146C975
    xmm2=_mm_move_ss(xmm2,_mm_sqrt_ss(xmm2)); //4146C979
label_4146C97D:;
    flags=float_flags(xmm2,m.s(0x4205a554),false); //4146C97D
    if(!flags.carry)goto label_4146CB4D; //4146C984
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146C98A
    m.put64(edi+0x24,low64(xmm0)); //4146C98D
    m.put(edi+0x2c,0u); //4146C991
label_4146C998:;
    m.stack_put(ebp-0x10,0xffffffffu); //4146C998
label_4146C99F:;
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146C99F
    m.stack_putf(ebp-0x90,xmm0,false); //4146C9A2
    m.stack_putf(ebp-0xa0,xmm0,false); //4146C9A9
    m.stack_put(ebp-0x80,0u); //4146C9B0
    xmm1=m.f(0x4205a5d0,true); //4146C9B7
    m.stack_putf(ebp-0x74,xmm1,false); //4146C9BE
    m.stack_putf(ebp-0x5c,xmm0,false); //4146C9C2
    eax=0x27ee4b43u; //4146C9C6
    (void)0; //4146C9CB
    {const U left=eax.read(),right=0x1d346bcbu;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146C9CE
    eax=std::rotr(eax.read(),int(0xau&31u)); //4146C9D3
    eax=std::rotr(eax.read(),int(0x1bu&31u)); //4146C9D6
    {const U left=eax.read(),right=0x3fd590f9u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146C9D9
    xmm0=m.s(edi+8); //4146C9DF
    xmm0=_mm_add_ss(xmm0,m.s(0x4205a584)); //4146C9E4
    xmm1=m.p(edi); //4146C9EC
    m.stack_put64(ebp-0x154,low64(xmm1)); //4146C9F0
    m.stack_put(ebp-0x14c,low(xmm0)); //4146C9F8
    edx=(ebp-0xa0); //4146CA00
    esi=(ebp-0x154); //4146CA06
    ecx=edi; //4146CA0C
    abi.push_word(edx.read()); //4146CA0E
    abi.push_word(eax.read()); //4146CA0F
    abi.push_word(esi.read()); //4146CA10
    abi.push_word(edi.read()); //4146CA11
    {const auto nested=abi.begin_call(0x4146CA12u,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146CA12
    xmm1=m.s(0x4205a554); //4146CA17
    flags=float_flags(xmm1,m.stack_s(ebp-0x74),false); //4146CA1F
    if(!flags.carry&&!flags.zero)goto label_4146CA31; //4146CA23
    flags=sub_flags(m.stack_byte(ebp-0x6a),0u,8); //4146CA25
    if(!flags.zero)goto label_4146CA31; //4146CA29
    flags=sub_flags(m.stack_byte(ebp-0x69),0u,8); //4146CA2B
    if(flags.zero)goto label_4146CA3C; //4146CA2F
label_4146CA31:;
    xmm0=m.stack_s(ebp-0x80); //4146CA31
    flags=float_flags(xmm0,m.s(edi+0x40),false); //4146CA36
    if(!flags.carry)goto label_4146CA88; //4146CA3A
label_4146CA3C:;
    {const U left=m.byte(edi+0x78),right=0xfeu;const U result=left&right;flags=test_flags(result,8);m.put_byte(edi+0x78,result);} //4146CA3C
    xmm0=m.s(edi+0x2c); //4146CA40
    xmm1=_mm_xor_ps(xmm1,xmm1); //4146CA45
    flags=float_flags(xmm1,xmm0,false); //4146CA48
    if(!flags.carry)goto label_4146CA60; //4146CA4B
    flags=float_flags(xmm0,m.s(0x4207744c),false); //4146CA4D
    if(!flags.carry&&!flags.zero)goto label_4146CA60; //4146CA54
    m.put(edi+0xa0,0x3e800000u); //4146CA56
label_4146CA60:;
    xmm0=m.s(edi+0x2c); //4146CA60
    xmm0=_mm_sub_ss(xmm0,m.s(edi+0x7c)); //4146CA65
    m.put(edi+0x2c,low(xmm0)); //4146CA6A
label_4146CA6F:;
    {const U left=m.word(edi+0x74);const bool carry=flags.carry;flags=add_flags(left,1u,32);flags.carry=carry;m.put(edi+0x74,left+1u);} //4146CA6F
label_4146CA72:;
    eax=m.stack_word(ebp-0x18); //4146CA72
    abi.define_exception_chain_head(eax.read()); //4146CA75
    {const U left=esp.read(),right=0x180u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //4146CA7B
    esi=abi.pop_word(); //4146CA81
    edi=abi.pop_word(); //4146CA82
    ebx=abi.pop_word(); //4146CA83
    ebp=abi.pop_word(); //4146CA84
    abi.return_from_closed(call.return_eip,4u);return; //4146CA85
label_4146CA88:;
    flags=test_flags(m.stack_byte(ebp-0xf0)&1u,8); //4146CA88
    if(!flags.zero)goto label_4146CD08; //4146CA8F
    eax=operands.instruction_operand_word(0x4146CA96u); //4146CA95
    m.stack_put(ebp-0x154,eax.read()); //4146CAB8
    ecx=m.stack_word(ebp-0x154); //4146CABE
    eax=(edi+0xa0); //4146CAC4
    edx=raw(static_cast<std::int32_t>(std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(m.stack_half(ebp-0x60))))); //4146CACA
    esi=m.word(ecx); //4146CACE
    abi.push_word(0u); //4146CAD0
    abi.push_word(eax.read()); //4146CAD2
    abi.push_word(0u); //4146CAD3
    abi.push_word(0u); //4146CAD5
    abi.push_word(edx.read()); //4146CAD7
    {const U table=esi;const U target=m.word(table+0x10u);const auto nested=abi.begin_call(0x4146CAD8u,3u);try{auto entry=CandidateContextGeneratorNativeDispatch::entry(nested,abi);components.calls.surface_virtual10_from_target_with_abi(entry,table,target);abi.complete_opaque_call(nested);}catch(...){abi.fail_opaque_call(nested);throw;}} //4146CAD8
    xmm0=m.s(edi+0xa0); //4146CADB
    xmm0=_mm_mul_ss(xmm0,m.s(0x4206db5c)); //4146CAE3
    xmm0=_mm_min_ss(xmm0,m.s(0x4205a554)); //4146CAEB
    m.put(edi+0xa0,low(xmm0)); //4146CAF3
    {const U left=m.byte(edi+0x78),right=1u;const U result=left|right;flags=test_flags(result,8);m.put_byte(edi+0x78,result);} //4146CAFB
    xmm0=m.s(edi+0x5c); //4146CAFF
    xmm1=m.s(edi+0x9c); //4146CB04
    xmm2=m.stack_s(ebp-0x100); //4146CB0C
    xmm2=_mm_mul_ss(xmm2,m.s(edi+0x54)); //4146CB14
    xmm1=_mm_sub_ss(xmm1,xmm2); //4146CB19
    xmm2=_mm_xor_ps(xmm2,xmm2); //4146CB1D
    xmm2=_mm_max_ss(xmm2,xmm1); //4146CB20
    xmm3=xmm0; //4146CB24
    xmm3=_mm_cmplt_ss(xmm3,xmm1); //4146CB27
    xmm1=xmm3; //4146CB2C
    xmm1=_mm_andnot_ps(xmm1,xmm2); //4146CB2F
    xmm3=_mm_and_ps(xmm3,xmm0); //4146CB32
    xmm3=_mm_or_ps(xmm3,xmm1); //4146CB35
    xmm1=m.s(0x4205a554); //4146CB38
    m.put(edi+0x9c,low(xmm3)); //4146CB40
    goto label_4146CD0C; //4146CB48
label_4146CB4D:;
    eax=m.word(0x4223ca04); //4146CB4D
    xmm1=m.s(edi+8); //4146CB52
    xmm2=m.p(edi); //4146CB57
    xmm3=m.s(eax+0x20); //4146CB5B
    xmm3=_mm_unpacklo_ps(xmm3,xmm3); //4146CB60
    xmm3=_mm_mul_ps(xmm3,xmm0); //4146CB63
    xmm3=_mm_add_ps(xmm3,xmm2); //4146CB66
    m.stack_put64(ebp-0x180,low64(xmm3)); //4146CB69
    m.stack_put(ebp-0x178,low(xmm1)); //4146CB70
    esi=(edi+0xa4); //4146CB78
    eax=0x8bfc2707u; //4146CB7E
    {const U left=eax.read(),right=0x1ac938ccu;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146CB83
    {const U left=eax.read(),right=0x4391fe7du;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146CB88
    {const U left=eax.read(),right=0x2fdba302u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146CB8D
    {const U left=eax.read(),right=0x4c88415fu;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146CB92
    m.stack_put(ebp-0x10,0xffffffffu); //4146CB97
    edx=(ebp-0x180); //4146CB9E
    ecx=edi; //4146CBA4
    abi.push_word(esi.read()); //4146CBA6
    abi.push_word(eax.read()); //4146CBA7
    abi.push_word(edx.read()); //4146CBA8
    abi.push_word(edi.read()); //4146CBA9
    {const auto nested=abi.begin_call(0x4146CBAAu,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146CBAA
    xmm0=m.s(0x4205a554); //4146CBAF
    flags=float_flags(xmm0,m.s(edi+0xd0),false); //4146CBB7
    if(!flags.zero)goto label_4146CD56; //4146CBBE
    xmm0=m.p(edi+0xb0); //4146CBC4
    m.put64(edi,low64(xmm0)); //4146CBCC
    xmm0=m.s(edi+0xb8); //4146CBD0
    m.put(edi+8,low(xmm0)); //4146CBD8
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146CBDD
    m.stack_putf(ebp-0x90,xmm0,false); //4146CBE0
    m.stack_putf(ebp-0xa0,xmm0,false); //4146CBE7
    m.stack_put(ebp-0x80,0u); //4146CBEE
    xmm1=m.f(0x4205a5d0,true); //4146CBF5
    m.stack_putf(ebp-0x74,xmm1,false); //4146CBFC
    m.stack_putf(ebp-0x5c,xmm0,false); //4146CC00
    eax=m.word(edi+8); //4146CC04
    m.stack_put(ebp-0x14c,eax.read()); //4146CC07
    xmm0=m.p(edi); //4146CC0D
    m.stack_put64(ebp-0x154,low64(xmm0)); //4146CC11
    eax=m.word(edi+8); //4146CC19
    m.stack_put(ebp-0x2c,eax.read()); //4146CC1C
    xmm0=m.p(edi); //4146CC1F
    m.stack_put64(ebp-0x34,low64(xmm0)); //4146CC23
    xmm0=m.stack_s(ebp-0x14c); //4146CC28
    xmm0=_mm_add_ss(xmm0,m.s(0x4205a9f8)); //4146CC30
    m.stack_put(ebp-0x14c,low(xmm0)); //4146CC38
    xmm0=m.stack_s(ebp-0x2c); //4146CC40
    xmm0=_mm_sub_ss(xmm0,m.s(edi+0x4c)); //4146CC45
    m.stack_put(ebp-0x2c,low(xmm0)); //4146CC4A
    eax=0xe21d8e5bu; //4146CC4F
    (void)0; //4146CC54
    {const U left=eax.read(),right=0x33e67425u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146CC57
    (void)0; //4146CC5C
    eax=std::rotr(eax.read(),int(0x19u&31u)); //4146CC5F
    (void)0; //4146CC62
    esi=(ebp-0xa0); //4146CC68
    edx=(ebp-0x154); //4146CC6E
    ecx=edi; //4146CC74
    abi.push_word(esi.read()); //4146CC76
    abi.push_word(eax.read()); //4146CC77
    abi.push_word(edx.read()); //4146CC78
    abi.push_word(edi.read()); //4146CC79
    {const auto nested=abi.begin_call(0x4146CC7Au,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146CC7A
    xmm0=m.stack_p(ebp-0x94); //4146CC7F
    m.stack_put64(ebp-0x154,low64(xmm0)); //4146CC87
    xmm0=m.stack_s(ebp-0x8c); //4146CC8F
    m.stack_put(ebp-0x14c,low(xmm0)); //4146CC97
    eax=0x9aa53742u; //4146CC9F
    eax=std::rotl(eax.read(),int(1u&31u)); //4146CCA4
    {const U left=eax.read(),right=0x3b513fa9u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146CCA7
    (void)0; //4146CCAC
    eax=std::rotl(eax.read(),int(0xeu&31u)); //4146CCAF
    {const U left=eax.read(),right=0x49b67e75u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146CCB2
    edx=(ebp-0x34); //4146CCB8
    ecx=edi; //4146CCBB
    abi.push_word(esi.read()); //4146CCBD
    abi.push_word(eax.read()); //4146CCBE
    abi.push_word(edx.read()); //4146CCBF
    eax=(ebp-0x154); //4146CCC0
    abi.push_word(eax.read()); //4146CCC6
    {const auto nested=abi.begin_call(0x4146CCC7u,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146CCC7
    xmm0=m.stack_s(ebp-0x74); //4146CCCC
    xmm1=_mm_xor_ps(xmm1,xmm1); //4146CCD1
    flags=float_flags(xmm1,xmm0,false); //4146CCD4
    if(!flags.carry)goto label_4146C998; //4146CCD7
    flags=float_flags(xmm0,m.s(0x4205a554),false); //4146CCDD
    if(!flags.carry)goto label_4146C998; //4146CCE4
    flags=sub_flags(m.stack_byte(ebp-0x69),0u,8); //4146CCEA
    if(!flags.zero)goto label_4146C998; //4146CCEE
    xmm0=m.stack_s(ebp-0x80); //4146CCF4
    flags=float_flags(xmm0,m.s(edi+0x40),false); //4146CCF9
    if(!flags.carry)goto label_4146D6F3; //4146CCFD
    goto label_4146C998; //4146CD03
label_4146CD08:;
    {const U left=m.byte(edi+0x78),right=1u;const U result=left|right;flags=test_flags(result,8);m.put_byte(edi+0x78,result);} //4146CD08
label_4146CD0C:;
    m.put(edi+0x2c,0u); //4146CD0C
    xmm0=m.s(edi+0x8c); //4146CD13
    flags=float_flags(xmm1,xmm0,false); //4146CD1B
    if(flags.carry||flags.zero)goto label_4146CA6F; //4146CD1E
    eax=m.word(0x4223ca04); //4146CD24
    xmm1=m.s(eax+0x20); //4146CD29
    xmm1=_mm_mul_ss(xmm1,m.s(0x420709c4)); //4146CD2E
    xmm1=_mm_add_ss(xmm1,xmm0); //4146CD36
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146CD3A
    xmm0=_mm_max_ss(xmm0,xmm1); //4146CD3D
    xmm0=_mm_min_ss(xmm0,m.s(0x4205a554)); //4146CD41
    m.put(edi+0x8c,low(xmm0)); //4146CD49
    goto label_4146CA6F; //4146CD51
label_4146CD56:;
    xmm3=m.s(edi); //4146CD56
    xmm2=m.p(edi+4); //4146CD5A
    xmm4=m.p(edi+0x24); //4146CD5F
    xmm5=m.s(edi+0x2c); //4146CD64
    xmm0=xmm4; //4146CD69
    xmm0=_mm_mul_ps(xmm0,xmm4); //4146CD6C
    xmm1=xmm0; //4146CD6F
    xmm1=_mm_shuffle_ps(xmm1,xmm0,0x55); //4146CD72
    xmm1=_mm_add_ss(xmm1,xmm0); //4146CD76
    xmm0=xmm5; //4146CD7A
    xmm0=_mm_mul_ss(xmm0,xmm5); //4146CD7D
    xmm0=_mm_add_ss(xmm0,xmm1); //4146CD81
    xmm0=_mm_move_ss(xmm0,_mm_sqrt_ss(xmm0)); //4146CD85
    xmm1=_mm_xor_ps(xmm1,xmm1); //4146CD89
    flags=float_flags(xmm0,xmm1,false); //4146CD8C
    xmm0=xmm5; //4146CD8F
    m.stack_putf(ebp-0x174,xmm3,false); //4146CD92
    m.stack_putf(ebp-0xc0,xmm2,false); //4146CD99
    xmm1=xmm4; //4146CDA0
    if(flags.carry||flags.zero)goto label_4146D0A9; //4146CDA3
    eax=m.word(edi+8); //4146CDA9
    m.stack_put(ebp-0x14c,eax.read()); //4146CDAC
    xmm0=m.p(edi); //4146CDB2
    m.stack_put64(ebp-0x154,low64(xmm0)); //4146CDB6
    eax=m.word(0x4223ca04); //4146CDBE
    xmm1=m.s(eax+0x20); //4146CDC3
    xmm2=xmm1; //4146CDC8
    m.stack_put(ebp-0x24,low(xmm5)); //4146CDCB
    xmm2=_mm_mul_ss(xmm2,xmm5); //4146CDD0
    xmm2=_mm_add_ss(xmm2,m.stack_s(ebp-0x14c)); //4146CDD4
    xmm1=_mm_unpacklo_ps(xmm1,xmm1); //4146CDDC
    m.stack_putf(ebp-0xe0,xmm4,false); //4146CDDF
    xmm1=_mm_mul_ps(xmm1,xmm4); //4146CDE6
    xmm1=_mm_add_ps(xmm1,xmm0); //4146CDE9
    m.stack_put64(ebp-0x34,low64(xmm1)); //4146CDEC
    m.stack_put(ebp-0x2c,low(xmm2)); //4146CDF0
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146CDF5
    m.stack_putf(ebp-0x90,xmm0,false); //4146CDF8
    m.stack_putf(ebp-0xa0,xmm0,false); //4146CDFF
    m.stack_put(ebp-0x80,0u); //4146CE06
    xmm1=m.f(0x4205a5d0,true); //4146CE0D
    m.stack_putf(ebp-0x74,xmm1,false); //4146CE14
    m.stack_putf(ebp-0x5c,xmm0,false); //4146CE18
    eax=0xc069f2dbu; //4146CE1C
    (void)0; //4146CE21
    eax=std::rotl(eax.read(),int(0x14u&31u)); //4146CE24
    eax=std::rotl(eax.read(),int(6u&31u)); //4146CE27
    {const U left=eax.read(),right=0x2075c445u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146CE2A
    {const U left=eax.read(),right=0x4d732383u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146CE2F
    esi=(ebp-0xa0); //4146CE35
    ebx=(ebp-0x34); //4146CE3B
    edx=(ebp-0x154); //4146CE3E
    ecx=edi; //4146CE44
    abi.push_word(esi.read()); //4146CE46
    abi.push_word(eax.read()); //4146CE47
    abi.push_word(ebx.read()); //4146CE48
    abi.push_word(edx.read()); //4146CE49
    {const auto nested=abi.begin_call(0x4146CE4Au,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146CE4A
    xmm1=m.stack_s(ebp-0x74); //4146CE4F
    xmm0=m.s(0x4205a554); //4146CE54
    flags=float_flags(xmm0,xmm1,false); //4146CE5C
    if(flags.zero)goto label_4146D07A; //4146CE5F
    m.put_byte(edi+0x8a,1u); //4146CE65
    xmm0=m.s(edi+0x2c); //4146CE6C
    xmm3=m.stack_s(ebp-0x80); //4146CE71
    xmm5=xmm3; //4146CE76
    xmm5=_mm_mul_ss(xmm5,xmm0); //4146CE79
    xmm2=m.p(edi+0x24); //4146CE7D
    xmm4=m.stack_p(ebp-0x88); //4146CE82
    xmm6=xmm4; //4146CE8A
    xmm6=_mm_mul_ps(xmm6,xmm2); //4146CE8D
    xmm7=xmm6; //4146CE90
    xmm7=_mm_shuffle_ps(xmm7,xmm6,0x55); //4146CE93
    xmm7=_mm_add_ss(xmm7,xmm6); //4146CE97
    xmm7=_mm_add_ss(xmm7,xmm5); //4146CE9B
    xmm5=xmm7; //4146CE9F
    xmm5=_mm_mul_ss(xmm5,xmm3); //4146CEA2
    xmm7=_mm_shuffle_ps(xmm7,xmm7,0); //4146CEA6
    xmm7=_mm_mul_ps(xmm7,xmm4); //4146CEAA
    xmm2=_mm_sub_ps(xmm2,xmm7); //4146CEAD
    m.put64(edi+0x24,low64(xmm2)); //4146CEB0
    xmm0=_mm_sub_ss(xmm0,xmm5); //4146CEB4
    m.put(edi+0x2c,low(xmm0)); //4146CEB8
    xmm5=xmm2; //4146CEBD
    xmm5=_mm_mul_ps(xmm5,xmm4); //4146CEC0
    xmm6=xmm5; //4146CEC3
    xmm6=_mm_shuffle_ps(xmm6,xmm5,0x55); //4146CEC6
    xmm6=_mm_add_ss(xmm6,xmm5); //4146CECA
    xmm5=xmm0; //4146CECE
    xmm5=_mm_mul_ss(xmm5,xmm3); //4146CED1
    xmm5=_mm_add_ss(xmm5,xmm6); //4146CED5
    xmm6=_mm_xor_ps(xmm6,xmm6); //4146CED9
    flags=float_flags(xmm5,xmm6,false); //4146CEDC
    if(!flags.carry)goto label_4146CEFF; //4146CEDF
    xmm6=xmm5; //4146CEE1
    xmm6=_mm_shuffle_ps(xmm6,xmm5,0); //4146CEE4
    xmm6=_mm_mul_ps(xmm6,xmm4); //4146CEE8
    xmm2=_mm_sub_ps(xmm2,xmm6); //4146CEEB
    m.put64(edi+0x24,low64(xmm2)); //4146CEEE
    xmm3=_mm_mul_ss(xmm3,xmm5); //4146CEF2
    xmm0=_mm_sub_ss(xmm0,xmm3); //4146CEF6
    m.put(edi+0x2c,low(xmm0)); //4146CEFA
label_4146CEFF:;
    xmm3=m.s(0x4205a554); //4146CEFF
    eax=m.word(0x4223ca04); //4146CF07
    xmm3=_mm_sub_ss(xmm3,xmm1); //4146CF0C
    xmm3=_mm_mul_ss(xmm3,m.s(eax+0x20)); //4146CF10
    xmm0=_mm_mul_ss(xmm0,xmm3); //4146CF15
    xmm0=_mm_add_ss(xmm0,m.stack_s(ebp-0x8c)); //4146CF19
    xmm3=_mm_unpacklo_ps(xmm3,xmm3); //4146CF21
    xmm3=_mm_mul_ps(xmm3,xmm2); //4146CF24
    xmm1=m.stack_p(ebp-0x94); //4146CF27
    xmm1=_mm_add_ps(xmm1,xmm3); //4146CF2F
    m.stack_put64(ebp-0x34,low64(xmm1)); //4146CF32
    m.stack_put(ebp-0x2c,low(xmm0)); //4146CF36
    eax=0xf02132e2u; //4146CF3B
    eax=std::rotl(eax.read(),int(0xau&31u)); //4146CF40
    {const U left=eax.read(),right=0x44c089bfu;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146CF43
    (void)0; //4146CF48
    eax=std::rotr(eax.read(),int(0xeu&31u)); //4146CF4B
    eax=std::rotl(eax.read(),int(0x1eu&31u)); //4146CF4E
    ecx=edi; //4146CF54
    abi.push_word(esi.read()); //4146CF56
    abi.push_word(eax.read()); //4146CF57
    eax=(ebp-0x34); //4146CF58
    abi.push_word(eax.read()); //4146CF5B
    eax=(ebp-0x94); //4146CF5C
    abi.push_word(eax.read()); //4146CF62
    {const auto nested=abi.begin_call(0x4146CF63u,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146CF63
    xmm2=m.stack_s(ebp-0x74); //4146CF68
    xmm0=m.s(0x4205a554); //4146CF6D
    flags=float_flags(xmm0,xmm2,false); //4146CF75
    if(flags.zero)goto label_4146D07A; //4146CF78
    xmm0=m.s(edi+0x2c); //4146CF7E
    xmm3=m.stack_s(ebp-0x80); //4146CF83
    xmm5=xmm3; //4146CF88
    xmm5=_mm_mul_ss(xmm5,xmm0); //4146CF8B
    xmm1=m.p(edi+0x24); //4146CF8F
    xmm4=m.stack_p(ebp-0x88); //4146CF94
    xmm6=xmm4; //4146CF9C
    xmm6=_mm_mul_ps(xmm6,xmm1); //4146CF9F
    xmm7=xmm6; //4146CFA2
    xmm7=_mm_shuffle_ps(xmm7,xmm6,0x55); //4146CFA5
    xmm7=_mm_add_ss(xmm7,xmm6); //4146CFA9
    xmm7=_mm_add_ss(xmm7,xmm5); //4146CFAD
    xmm5=xmm7; //4146CFB1
    xmm5=_mm_mul_ss(xmm5,xmm3); //4146CFB4
    xmm7=_mm_shuffle_ps(xmm7,xmm7,0); //4146CFB8
    xmm7=_mm_mul_ps(xmm7,xmm4); //4146CFBC
    xmm1=_mm_sub_ps(xmm1,xmm7); //4146CFBF
    m.put64(edi+0x24,low64(xmm1)); //4146CFC2
    xmm0=_mm_sub_ss(xmm0,xmm5); //4146CFC6
    m.put(edi+0x2c,low(xmm0)); //4146CFCA
    xmm5=xmm1; //4146CFCF
    xmm5=_mm_mul_ps(xmm5,xmm4); //4146CFD2
    xmm6=xmm5; //4146CFD5
    xmm6=_mm_shuffle_ps(xmm6,xmm5,0x55); //4146CFD8
    xmm6=_mm_add_ss(xmm6,xmm5); //4146CFDC
    xmm5=xmm0; //4146CFE0
    xmm5=_mm_mul_ss(xmm5,xmm3); //4146CFE3
    xmm5=_mm_add_ss(xmm5,xmm6); //4146CFE7
    xmm6=_mm_xor_ps(xmm6,xmm6); //4146CFEB
    flags=float_flags(xmm5,xmm6,false); //4146CFEE
    if(!flags.carry)goto label_4146D011; //4146CFF1
    xmm6=xmm5; //4146CFF3
    xmm6=_mm_shuffle_ps(xmm6,xmm5,0); //4146CFF6
    xmm6=_mm_mul_ps(xmm6,xmm4); //4146CFFA
    xmm1=_mm_sub_ps(xmm1,xmm6); //4146CFFD
    m.put64(edi+0x24,low64(xmm1)); //4146D000
    xmm3=_mm_mul_ss(xmm3,xmm5); //4146D004
    xmm0=_mm_sub_ss(xmm0,xmm3); //4146D008
    m.put(edi+0x2c,low(xmm0)); //4146D00C
label_4146D011:;
    xmm3=m.s(0x4205a554); //4146D011
    eax=m.word(0x4223ca04); //4146D019
    xmm3=_mm_sub_ss(xmm3,xmm2); //4146D01E
    xmm3=_mm_mul_ss(xmm3,m.s(eax+0x20)); //4146D022
    xmm0=_mm_mul_ss(xmm0,xmm3); //4146D027
    xmm0=_mm_add_ss(xmm0,m.stack_s(ebp-0x8c)); //4146D02B
    xmm3=_mm_unpacklo_ps(xmm3,xmm3); //4146D033
    xmm3=_mm_mul_ps(xmm3,xmm1); //4146D036
    xmm1=m.stack_p(ebp-0x94); //4146D039
    xmm1=_mm_add_ps(xmm1,xmm3); //4146D041
    m.stack_put64(ebp-0x34,low64(xmm1)); //4146D044
    m.stack_put(ebp-0x2c,low(xmm0)); //4146D048
    eax=0xde3de8c6u; //4146D04D
    {const U left=eax.read(),right=0x4ee44cd3u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146D052
    {const U left=eax.read(),right=0x41318e9bu;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146D057
    eax=std::rotl(eax.read(),int(0x13u&31u)); //4146D05C
    {const U left=eax.read(),right=0x35f61f7au;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146D05F
    goto label_4146D066; //4146D064
label_4146D066:;
    ecx=edi; //4146D066
    abi.push_word(esi.read()); //4146D068
    abi.push_word(eax.read()); //4146D069
    eax=(ebp-0x34); //4146D06A
    abi.push_word(eax.read()); //4146D06D
    eax=(ebp-0x94); //4146D06E
    abi.push_word(eax.read()); //4146D074
    {const auto nested=abi.begin_call(0x4146D075u,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146D075
label_4146D07A:;
    xmm3=m.stack_s(ebp-0x94); //4146D07A
    m.put(edi,low(xmm3)); //4146D082
    xmm2=m.stack_p(ebp-0x90); //4146D086
    m.put64(edi+4,low64(xmm2)); //4146D08E
    xmm1=m.p(edi+0x24); //4146D093
    xmm0=m.s(edi+0x2c); //4146D098
    xmm4=m.stack_f(ebp-0xe0); //4146D09D
    xmm5=m.stack_s(ebp-0x24); //4146D0A4
label_4146D0A9:;
    m.stack_putf(ebp-0x164,xmm1,false); //4146D0A9
    m.stack_putf(ebp-0xd0,xmm2,false); //4146D0B0
    m.stack_put(ebp-0x24,low(xmm3)); //4146D0B7
    m.stack_put(ebp-0xe0,low(xmm0)); //4146D0BC
    xmm1=m.stack_f(ebp-0x174); //4146D0C4
    m.put(edi,low(xmm1)); //4146D0CB
    xmm0=m.stack_f(ebp-0xc0); //4146D0CF
    m.put64(edi+4,low64(xmm0)); //4146D0D6
    m.put64(edi+0x24,low64(xmm4)); //4146D0DA
    m.put(edi+0x2c,low(xmm5)); //4146D0DE
    m.stack_put(ebp-0xfc,low(xmm1)); //4146D0E3
    m.stack_put(ebp-0xf8,low(xmm0)); //4146D0EB
    xmm0=_mm_shuffle_ps(xmm0,xmm0,0x55); //4146D0F3
    xmm0=_mm_add_ss(xmm0,m.s(0x42076890)); //4146D0F7
    xmm0=_mm_add_ss(xmm0,m.s(edi+0x4c)); //4146D0FF
    m.stack_put(ebp-0xf4,low(xmm0)); //4146D104
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146D10C
    m.stack_putf(ebp-0x144,xmm0,false); //4146D10F
    m.stack_putf(ebp-0x154,xmm0,false); //4146D116
    m.stack_put(ebp-0x134,0u); //4146D11D
    xmm1=m.f(0x4205a5d0,true); //4146D127
    m.stack_putf(ebp-0x128,xmm1,false); //4146D12E
    m.stack_putf(ebp-0x110,xmm0,false); //4146D135
    eax=0x5c5c39a2u; //4146D13C
    eax=std::rotl(eax.read(),int(3u&31u)); //4146D141
    {const U left=eax.read(),right=0x32dcf21du;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146D144
    {const U left=eax.read(),right=0x2bb749d1u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146D149
    {const U left=eax.read(),right=0x5d7b4acdu;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146D14E
    goto label_4146D155; //4146D153
label_4146D155:;
    esi=(ebp-0x154); //4146D155
    edx=(ebp-0xfc); //4146D15B
    ecx=edi; //4146D161
    abi.push_word(esi.read()); //4146D163
    abi.push_word(eax.read()); //4146D164
    abi.push_word(edx.read()); //4146D165
    abi.push_word(edi.read()); //4146D166
    {const auto nested=abi.begin_call(0x4146D167u,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146D167
    eax=m.stack_byte(ebp-0x11d); //4146D16C
    {const U left=(eax.read_masked(0xFFu)>>0),right=m.stack_byte(ebp-0x11e);const U result=left|right;flags=test_flags(result,8);eax.write_masked(0xFFu,(result)<<0);} //4146D173
    if(!flags.zero)goto label_4146D194; //4146D179
    xmm0=m.stack_p(ebp-0x148); //4146D17B
    m.put64(edi,low64(xmm0)); //4146D183
    xmm0=m.stack_s(ebp-0x140); //4146D187
    m.put(edi+8,low(xmm0)); //4146D18F
label_4146D194:;
    xmm0=m.p(edi+0x24); //4146D194
    xmm1=xmm0; //4146D199
    xmm1=_mm_mul_ps(xmm1,xmm0); //4146D19C
    xmm2=xmm1; //4146D19F
    xmm2=_mm_shuffle_ps(xmm2,xmm1,0x55); //4146D1A2
    xmm2=_mm_add_ss(xmm2,xmm1); //4146D1A6
    xmm1=m.s(edi+0x2c); //4146D1AA
    xmm3=xmm1; //4146D1AF
    xmm3=_mm_mul_ss(xmm3,xmm1); //4146D1B2
    xmm3=_mm_add_ss(xmm3,xmm2); //4146D1B6
    xmm2=_mm_xor_ps(xmm2,xmm2); //4146D1BA
    xmm2=_mm_move_ss(xmm2,_mm_sqrt_ss(xmm3)); //4146D1BD
    xmm3=_mm_xor_ps(xmm3,xmm3); //4146D1C1
    flags=float_flags(xmm2,xmm3,false); //4146D1C4
    if(flags.carry||flags.zero)goto label_4146D4AE; //4146D1C7
    eax=m.word(edi+8); //4146D1CD
    m.stack_put(ebp-0x2c,eax.read()); //4146D1D0
    xmm2=m.p(edi); //4146D1D3
    m.stack_put64(ebp-0x34,low64(xmm2)); //4146D1D7
    eax=m.word(0x4223ca04); //4146D1DC
    xmm3=m.s(eax+0x20); //4146D1E1
    xmm1=_mm_mul_ss(xmm1,xmm3); //4146D1E6
    xmm1=_mm_add_ss(xmm1,m.stack_s(ebp-0x2c)); //4146D1EA
    xmm3=_mm_unpacklo_ps(xmm3,xmm3); //4146D1EF
    xmm3=_mm_mul_ps(xmm3,xmm0); //4146D1F2
    xmm3=_mm_add_ps(xmm3,xmm2); //4146D1F5
    m.stack_put64(ebp-0x48,low64(xmm3)); //4146D1F8
    m.stack_put(ebp-0x40,low(xmm1)); //4146D1FC
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146D201
    m.stack_putf(ebp-0x90,xmm0,false); //4146D204
    m.stack_putf(ebp-0xa0,xmm0,false); //4146D20B
    m.stack_put(ebp-0x80,0u); //4146D212
    xmm1=m.f(0x4205a5d0,true); //4146D219
    m.stack_putf(ebp-0x74,xmm1,false); //4146D220
    m.stack_putf(ebp-0x5c,xmm0,false); //4146D224
    eax=0xc92a97ccu; //4146D228
    {const U left=eax.read(),right=0x626730f1u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146D22D
    {const U left=eax.read(),right=0x6f53c791u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146D232
    eax=std::rotr(eax.read(),int(0x16u&31u)); //4146D237
    {const U left=eax.read(),right=0x7b83f31bu;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146D23A
    goto label_4146D241; //4146D23F
label_4146D241:;
    edx=esi; //4146D241
    esi=(ebp-0xa0); //4146D243
    ebx=(ebp-0x48); //4146D249
    ecx=edi; //4146D24C
    abi.push_word(esi.read()); //4146D24E
    esi=edx; //4146D24F
    abi.push_word(eax.read()); //4146D251
    abi.push_word(ebx.read()); //4146D252
    eax=(ebp-0x34); //4146D253
    abi.push_word(eax.read()); //4146D256
    {const auto nested=abi.begin_call(0x4146D257u,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146D257
    xmm1=m.stack_s(ebp-0x74); //4146D25C
    xmm0=m.s(0x4205a554); //4146D261
    flags=float_flags(xmm0,xmm1,false); //4146D269
    if(flags.zero)goto label_4146D493; //4146D26C
    m.put_byte(edi+0x8a,1u); //4146D272
    xmm0=m.s(edi+0x2c); //4146D279
    xmm3=m.stack_s(ebp-0x80); //4146D27E
    xmm5=xmm3; //4146D283
    xmm5=_mm_mul_ss(xmm5,xmm0); //4146D286
    xmm2=m.p(edi+0x24); //4146D28A
    xmm4=m.stack_p(ebp-0x88); //4146D28F
    xmm6=xmm4; //4146D297
    xmm6=_mm_mul_ps(xmm6,xmm2); //4146D29A
    xmm7=xmm6; //4146D29D
    xmm7=_mm_shuffle_ps(xmm7,xmm6,0x55); //4146D2A0
    xmm7=_mm_add_ss(xmm7,xmm6); //4146D2A4
    xmm7=_mm_add_ss(xmm7,xmm5); //4146D2A8
    xmm5=xmm7; //4146D2AC
    xmm5=_mm_mul_ss(xmm5,xmm3); //4146D2AF
    xmm7=_mm_shuffle_ps(xmm7,xmm7,0); //4146D2B3
    xmm7=_mm_mul_ps(xmm7,xmm4); //4146D2B7
    xmm2=_mm_sub_ps(xmm2,xmm7); //4146D2BA
    m.put64(edi+0x24,low64(xmm2)); //4146D2BD
    xmm0=_mm_sub_ss(xmm0,xmm5); //4146D2C1
    m.put(edi+0x2c,low(xmm0)); //4146D2C5
    xmm5=xmm2; //4146D2CA
    xmm5=_mm_mul_ps(xmm5,xmm4); //4146D2CD
    xmm6=xmm5; //4146D2D0
    xmm6=_mm_shuffle_ps(xmm6,xmm5,0x55); //4146D2D3
    xmm6=_mm_add_ss(xmm6,xmm5); //4146D2D7
    xmm5=xmm0; //4146D2DB
    xmm5=_mm_mul_ss(xmm5,xmm3); //4146D2DE
    xmm5=_mm_add_ss(xmm5,xmm6); //4146D2E2
    xmm6=_mm_xor_ps(xmm6,xmm6); //4146D2E6
    flags=float_flags(xmm5,xmm6,false); //4146D2E9
    if(!flags.carry)goto label_4146D30C; //4146D2EC
    xmm6=xmm5; //4146D2EE
    xmm6=_mm_shuffle_ps(xmm6,xmm5,0); //4146D2F1
    xmm6=_mm_mul_ps(xmm6,xmm4); //4146D2F5
    xmm2=_mm_sub_ps(xmm2,xmm6); //4146D2F8
    m.put64(edi+0x24,low64(xmm2)); //4146D2FB
    xmm3=_mm_mul_ss(xmm3,xmm5); //4146D2FF
    xmm0=_mm_sub_ss(xmm0,xmm3); //4146D303
    m.put(edi+0x2c,low(xmm0)); //4146D307
label_4146D30C:;
    xmm3=m.s(0x4205a554); //4146D30C
    eax=m.word(0x4223ca04); //4146D314
    xmm3=_mm_sub_ss(xmm3,xmm1); //4146D319
    xmm3=_mm_mul_ss(xmm3,m.s(eax+0x20)); //4146D31D
    xmm0=_mm_mul_ss(xmm0,xmm3); //4146D322
    xmm0=_mm_add_ss(xmm0,m.stack_s(ebp-0x8c)); //4146D326
    xmm3=_mm_unpacklo_ps(xmm3,xmm3); //4146D32E
    xmm3=_mm_mul_ps(xmm3,xmm2); //4146D331
    xmm1=m.stack_p(ebp-0x94); //4146D334
    xmm1=_mm_add_ps(xmm1,xmm3); //4146D33C
    m.stack_put64(ebp-0x48,low64(xmm1)); //4146D33F
    m.stack_put(ebp-0x40,low(xmm0)); //4146D343
    eax=0x91eb294u; //4146D348
    {const U left=eax.read(),right=0x74801487u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146D34D
    (void)0; //4146D352
    {const U left=eax.read(),right=0x7f9fe618u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146D355
    (void)0; //4146D35A
    ecx=edi; //4146D361
    edx=(ebp-0xa0); //4146D363
    abi.push_word(edx.read()); //4146D369
    abi.push_word(eax.read()); //4146D36A
    eax=(ebp-0x48); //4146D36B
    abi.push_word(eax.read()); //4146D36E
    eax=(ebp-0x94); //4146D36F
    abi.push_word(eax.read()); //4146D375
    {const auto nested=abi.begin_call(0x4146D376u,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146D376
    xmm2=m.stack_s(ebp-0x74); //4146D37B
    xmm0=m.s(0x4205a554); //4146D380
    flags=float_flags(xmm0,xmm2,false); //4146D388
    if(flags.zero)goto label_4146D493; //4146D38B
    xmm0=m.s(edi+0x2c); //4146D391
    xmm3=m.stack_s(ebp-0x80); //4146D396
    xmm5=xmm3; //4146D39B
    xmm5=_mm_mul_ss(xmm5,xmm0); //4146D39E
    xmm1=m.p(edi+0x24); //4146D3A2
    xmm4=m.stack_p(ebp-0x88); //4146D3A7
    xmm6=xmm4; //4146D3AF
    xmm6=_mm_mul_ps(xmm6,xmm1); //4146D3B2
    xmm7=xmm6; //4146D3B5
    xmm7=_mm_shuffle_ps(xmm7,xmm6,0x55); //4146D3B8
    xmm7=_mm_add_ss(xmm7,xmm6); //4146D3BC
    xmm7=_mm_add_ss(xmm7,xmm5); //4146D3C0
    xmm5=xmm7; //4146D3C4
    xmm5=_mm_mul_ss(xmm5,xmm3); //4146D3C7
    xmm7=_mm_shuffle_ps(xmm7,xmm7,0); //4146D3CB
    xmm7=_mm_mul_ps(xmm7,xmm4); //4146D3CF
    xmm1=_mm_sub_ps(xmm1,xmm7); //4146D3D2
    m.put64(edi+0x24,low64(xmm1)); //4146D3D5
    xmm0=_mm_sub_ss(xmm0,xmm5); //4146D3D9
    m.put(edi+0x2c,low(xmm0)); //4146D3DD
    xmm5=xmm1; //4146D3E2
    xmm5=_mm_mul_ps(xmm5,xmm4); //4146D3E5
    xmm6=xmm5; //4146D3E8
    xmm6=_mm_shuffle_ps(xmm6,xmm5,0x55); //4146D3EB
    xmm6=_mm_add_ss(xmm6,xmm5); //4146D3EF
    xmm5=xmm0; //4146D3F3
    xmm5=_mm_mul_ss(xmm5,xmm3); //4146D3F6
    xmm5=_mm_add_ss(xmm5,xmm6); //4146D3FA
    xmm6=_mm_xor_ps(xmm6,xmm6); //4146D3FE
    flags=float_flags(xmm5,xmm6,false); //4146D401
    if(!flags.carry)goto label_4146D424; //4146D404
    xmm6=xmm5; //4146D406
    xmm6=_mm_shuffle_ps(xmm6,xmm5,0); //4146D409
    xmm6=_mm_mul_ps(xmm6,xmm4); //4146D40D
    xmm1=_mm_sub_ps(xmm1,xmm6); //4146D410
    m.put64(edi+0x24,low64(xmm1)); //4146D413
    xmm3=_mm_mul_ss(xmm3,xmm5); //4146D417
    xmm0=_mm_sub_ss(xmm0,xmm3); //4146D41B
    m.put(edi+0x2c,low(xmm0)); //4146D41F
label_4146D424:;
    xmm3=m.s(0x4205a554); //4146D424
    eax=m.word(0x4223ca04); //4146D42C
    xmm3=_mm_sub_ss(xmm3,xmm2); //4146D431
    xmm3=_mm_mul_ss(xmm3,m.s(eax+0x20)); //4146D435
    xmm0=_mm_mul_ss(xmm0,xmm3); //4146D43A
    xmm0=_mm_add_ss(xmm0,m.stack_s(ebp-0x8c)); //4146D43E
    xmm3=_mm_unpacklo_ps(xmm3,xmm3); //4146D446
    xmm3=_mm_mul_ps(xmm3,xmm1); //4146D449
    xmm1=m.stack_p(ebp-0x94); //4146D44C
    xmm1=_mm_add_ps(xmm1,xmm3); //4146D454
    m.stack_put64(ebp-0x48,low64(xmm1)); //4146D457
    m.stack_put(ebp-0x40,low(xmm0)); //4146D45B
    eax=0x5acbd7c4u; //4146D460
    eax=std::rotl(eax.read(),int(0x14u&31u)); //4146D465
    {const U left=eax.read(),right=0x2fa450cbu;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146D468
    eax=std::rotr(eax.read(),int(0x1cu&31u)); //4146D46D
    eax=std::rotr(eax.read(),int(9u&31u)); //4146D470
    {const U left=eax.read(),right=0x435e0fe1u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146D473
    ecx=edi; //4146D479
    edx=(ebp-0xa0); //4146D47B
    abi.push_word(edx.read()); //4146D481
    abi.push_word(eax.read()); //4146D482
    eax=(ebp-0x48); //4146D483
    abi.push_word(eax.read()); //4146D486
    eax=(ebp-0x94); //4146D487
    abi.push_word(eax.read()); //4146D48D
    {const auto nested=abi.begin_call(0x4146D48Eu,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146D48E
label_4146D493:;
    xmm1=m.stack_p(ebp-0x94); //4146D493
    m.put64(edi,low64(xmm1)); //4146D49B
    xmm0=m.stack_s(ebp-0x8c); //4146D49F
    m.put(edi+8,low(xmm0)); //4146D4A7
    goto label_4146D4B7; //4146D4AC
label_4146D4AE:;
    xmm1=m.p(edi); //4146D4AE
    xmm0=m.s(edi+8); //4146D4B2
label_4146D4B7:;
    m.stack_put64(ebp-0xfc,low64(xmm1)); //4146D4B7
    xmm0=_mm_add_ss(xmm0,m.s(0x42076894)); //4146D4BE
    xmm0=_mm_sub_ss(xmm0,m.s(edi+0x4c)); //4146D4C6
    m.stack_put(ebp-0xf4,low(xmm0)); //4146D4CB
    eax=0x93a682dbu; //4146D4D3
    {const U left=eax.read(),right=0x7f3441beu;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146D4D8
    {const U left=eax.read(),right=0x126ae48du;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146D4DD
    eax=std::rotr(eax.read(),int(1u&31u)); //4146D4E2
    eax=std::rotr(eax.read(),int(0x13u&31u)); //4146D4E5
    ecx=edi; //4146D4EC
    abi.push_word(esi.read()); //4146D4EE
    abi.push_word(eax.read()); //4146D4EF
    eax=(ebp-0xfc); //4146D4F0
    abi.push_word(eax.read()); //4146D4F6
    abi.push_word(edi.read()); //4146D4F7
    {const auto nested=abi.begin_call(0x4146D4F8u,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146D4F8
    eax=m.stack_byte(ebp-0x11d); //4146D4FD
    {const U left=(eax.read_masked(0xFFu)>>0),right=m.stack_byte(ebp-0x11e);const U result=left|right;flags=test_flags(result,8);eax.write_masked(0xFFu,(result)<<0);} //4146D504
    if(!flags.zero)goto label_4146D54C; //4146D50A
    xmm0=m.stack_p(ebp-0x148); //4146D50C
    m.put64(edi,low64(xmm0)); //4146D514
    xmm1=m.stack_s(ebp-0x140); //4146D518
    m.put(edi+8,low(xmm1)); //4146D520
    xmm2=m.stack_s(ebp-0x134); //4146D525
    eax=(edi+0x40); //4146D52D
    flags=float_flags(xmm2,m.s(edi+0x40),false); //4146D530
    xmm5=m.stack_s(ebp-0x24); //4146D534
    xmm6=m.stack_f(ebp-0xd0); //4146D539
    if(flags.carry)goto label_4146D569; //4146D540
    m.put64(edi,low64(xmm0)); //4146D542
    m.put(edi+8,low(xmm1)); //4146D545
    goto label_4146D57A; //4146D54A
label_4146D54C:;
    xmm0=m.stack_s(ebp-0x134); //4146D54C
    eax=(edi+0x40); //4146D554
    flags=float_flags(xmm0,m.s(edi+0x40),false); //4146D557
    xmm5=m.stack_s(ebp-0x24); //4146D55B
    xmm6=m.stack_f(ebp-0xd0); //4146D560
    if(!flags.carry)goto label_4146D576; //4146D567
label_4146D569:;
    m.stack_put(ebp-0x3c,eax.read()); //4146D569
    xmm0=m.stack_s(ebp-0xe0); //4146D56C
    goto label_4146D5CB; //4146D574
label_4146D576:;
    xmm0=m.p(edi); //4146D576
label_4146D57A:;
    m.stack_put(ebp-0x3c,eax.read()); //4146D57A
    xmm2=xmm5; //4146D57D
    xmm4=m.stack_f(ebp-0x174); //4146D580
    xmm2=_mm_sub_ss(xmm2,xmm4); //4146D587
    xmm2=_mm_mul_ss(xmm2,xmm2); //4146D58B
    xmm1=xmm6; //4146D58F
    xmm3=m.stack_f(ebp-0xc0); //4146D592
    xmm1=_mm_sub_ss(xmm1,xmm3); //4146D599
    xmm1=_mm_mul_ss(xmm1,xmm1); //4146D59D
    xmm1=_mm_add_ss(xmm1,xmm2); //4146D5A1
    xmm3=_mm_shuffle_ps(xmm3,xmm3,0); //4146D5A5
    xmm3=_mm_move_ss(xmm3,xmm4); //4146D5A9
    xmm0=_mm_sub_ps(xmm0,xmm3); //4146D5AD
    xmm0=_mm_mul_ps(xmm0,xmm0); //4146D5B0
    xmm2=xmm0; //4146D5B3
    xmm2=_mm_shuffle_ps(xmm2,xmm0,0x55); //4146D5B6
    xmm2=_mm_add_ss(xmm2,xmm0); //4146D5BA
    flags=float_flags(xmm1,xmm2,false); //4146D5BE
    xmm0=m.stack_s(ebp-0xe0); //4146D5C1
    if(flags.carry||flags.zero)goto label_4146D5DE; //4146D5C9
label_4146D5CB:;
    m.put(edi,low(xmm5)); //4146D5CB
    m.put64(edi+4,low64(xmm6)); //4146D5CF
    xmm1=m.stack_f(ebp-0x164); //4146D5D3
    m.put64(edi+0x24,low64(xmm1)); //4146D5DA
label_4146D5DE:;
    m.put(edi+0x2c,low(xmm0)); //4146D5DE
    xmm0=_mm_xor_ps(xmm0,xmm0); //4146D5E3
    m.stack_putf(ebp-0x90,xmm0,false); //4146D5E6
    m.stack_putf(ebp-0xa0,xmm0,false); //4146D5ED
    m.stack_put(ebp-0x80,0u); //4146D5F4
    xmm1=m.f(0x4205a5d0,true); //4146D5FB
    m.stack_putf(ebp-0x74,xmm1,false); //4146D602
    m.stack_putf(ebp-0x5c,xmm0,false); //4146D606
    eax=m.word(edi+8); //4146D60A
    m.stack_put(ebp-0x2c,eax.read()); //4146D60D
    xmm0=m.p(edi); //4146D610
    m.stack_put64(ebp-0x34,low64(xmm0)); //4146D614
    eax=m.word(edi+8); //4146D619
    m.stack_put(ebp-0x40,eax.read()); //4146D61C
    xmm0=m.p(edi); //4146D61F
    m.stack_put64(ebp-0x48,low64(xmm0)); //4146D623
    xmm0=m.stack_s(ebp-0x2c); //4146D628
    xmm0=_mm_add_ss(xmm0,m.s(0x4205a9f8)); //4146D62D
    m.stack_put(ebp-0x2c,low(xmm0)); //4146D635
    xmm0=m.stack_s(ebp-0x40); //4146D63A
    xmm0=_mm_sub_ss(xmm0,m.s(edi+0x4c)); //4146D63F
    m.stack_put(ebp-0x40,low(xmm0)); //4146D644
    eax=0x679b9e66u; //4146D649
    {const U left=eax.read(),right=0x73abc29du;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //4146D64E
    {const U left=eax.read(),right=0xcb029b8u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146D653
    eax=std::rotl(eax.read(),int(2u&31u)); //4146D658
    eax=std::rotl(eax.read(),int(0x17u&31u)); //4146D65B
    esi=(ebp-0xa0); //4146D662
    edx=(ebp-0x34); //4146D668
    ecx=edi; //4146D66B
    abi.push_word(esi.read()); //4146D66D
    abi.push_word(eax.read()); //4146D66E
    abi.push_word(edx.read()); //4146D66F
    abi.push_word(edi.read()); //4146D670
    {const auto nested=abi.begin_call(0x4146D671u,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146D671
    xmm0=m.stack_p(ebp-0x94); //4146D676
    m.stack_put64(ebp-0x34,low64(xmm0)); //4146D67E
    xmm0=m.stack_s(ebp-0x8c); //4146D683
    m.stack_put(ebp-0x2c,low(xmm0)); //4146D68B
    eax=0x5061b36cu; //4146D690
    eax=std::rotr(eax.read(),int(0x19u&31u)); //4146D695
    eax=std::rotr(eax.read(),int(1u&31u)); //4146D698
    {const U left=eax.read(),right=0x5eadc41eu;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4146D69B
    {const U left=eax.read(),right=0x751bdf39u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4146D6A0
    edx=(ebp-0x48); //4146D6A9
    ecx=edi; //4146D6AC
    abi.push_word(esi.read()); //4146D6AE
    abi.push_word(eax.read()); //4146D6AF
    abi.push_word(edx.read()); //4146D6B0
    eax=(ebp-0x34); //4146D6B1
    abi.push_word(eax.read()); //4146D6B4
    {const auto nested=abi.begin_call(0x4146D6B5u,5u);trace_native(nested,frame.stack_base,abi,common,components,operands);} //4146D6B5
    xmm0=m.stack_s(ebp-0x74); //4146D6BA
    xmm1=_mm_xor_ps(xmm1,xmm1); //4146D6BF
    flags=float_flags(xmm1,xmm0,false); //4146D6C2
    if(!flags.carry)goto label_4146C998; //4146D6C5
    flags=float_flags(xmm0,m.s(0x4205a554),false); //4146D6CB
    if(!flags.carry)goto label_4146C998; //4146D6D2
    flags=sub_flags(m.stack_byte(ebp-0x69),0u,8); //4146D6D8
    if(!flags.zero)goto label_4146C998; //4146D6DC
    xmm0=m.stack_s(ebp-0x80); //4146D6E2
    eax=m.stack_word(ebp-0x3c); //4146D6E7
    flags=float_flags(xmm0,m.s(eax),false); //4146D6EA
    if(flags.carry)goto label_4146C998; //4146D6ED
label_4146D6F3:;
    xmm1=m.s(edi+8); //4146D6F3
    xmm0=m.stack_s(ebp-0x8c); //4146D6F8
    xmm1=_mm_sub_ss(xmm1,xmm0); //4146D700
    xmm1=_mm_and_ps(xmm1,m.f(0x4205a540)); //4146D704
    flags=float_flags(xmm1,m.s(0x42077480),false); //4146D70B
    if(flags.carry||flags.zero)goto label_4146C998; //4146D712
    xmm1=m.stack_p(ebp-0x94); //4146D718
    m.put64(edi,low64(xmm1)); //4146D720
    m.put(edi+8,low(xmm0)); //4146D724
    goto label_4146C998; //4146D729
}
void generate_native(const Boundary& call,U parent_origin,Abi& abi,Common& common,Components& components,Operands& operands) {
    (void)parent_origin;(void)common;(void)components;(void)operands;
    (void)abi.primitive_context(call);Memory m(abi);
    if(abi.reg(Register::Esp).read()!=call.entry_esp)throw UnsupportedCandidateContextGeneratorPath("native entry ESP differs from CALL boundary");
    [[maybe_unused]] auto& eax=abi.reg(Register::Eax);
    [[maybe_unused]] auto& ebx=abi.reg(Register::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Register::Ecx);
    [[maybe_unused]] auto& edx=abi.reg(Register::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Register::Esi);
    [[maybe_unused]] auto& edi=abi.reg(Register::Edi);
    [[maybe_unused]] auto& esp=abi.reg(Register::Esp);
    [[maybe_unused]] auto& ebp=abi.reg(Register::Ebp);
    Frame frame{};
    [[maybe_unused]] U epoch{};
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] U captured_resource_table{};
    [[maybe_unused]] F xmm0{};
    [[maybe_unused]] F xmm1{};
    [[maybe_unused]] F xmm2{};
    [[maybe_unused]] F xmm3{};
    [[maybe_unused]] F xmm4{};
    [[maybe_unused]] F xmm5{};
    [[maybe_unused]] F xmm6{};
    [[maybe_unused]] F xmm7{};
    [[maybe_unused]] Flags flags{};
    abi.push_word(ebp.read()); //41343200
    abi.push_word(ebx.read()); //41343201
    abi.push_word(edi.read()); //41343202
    abi.push_word(esi.read()); //41343203
    {const U left=esp.read(),right=0x6cu;const U result=left-right;flags=sub_flags(left,right,32);esp=result;}frame=validate_frame(0x41343200u,call,parent_origin,abi,common,false); //41343204
    esi=ecx; //41343207
    edi=m.stack_word(esp+0x80); //41343209
    eax=m.word(ecx+0x25c); //41343210
    ebx=m.word(ecx+0x260); //41343216
    ebp=ebx; //4134321C
    {const U left=ebp.read(),right=eax.read();const U result=left-right;flags=sub_flags(left,right,32);ebp=result;} //4134321E
    ecx=ebp; //41343220
    ecx=shift(ecx.read(),3u,32,false,true,flags); //41343222
    edx=ecx.read()*0xb6db6db7u; //41343225
    ecx=m.word(0x4223dc24); //4134322B
    ecx=(ecx+ecx*4); //41343231
    flags=sub_flags(ecx.read(),edi.read(),32); //41343234
    if(flags.sign!=flags.overflow){edi=ecx;} //41343236
    flags=sub_flags(edi.read(),edx.read(),32); //41343239
    if(flags.zero||(flags.sign!=flags.overflow))goto label_4134394B; //4134323B
    ecx=(ebx-0x38); //41343241
    m.stack_put(esp+0x18,edx.read()); //41343244
    edx=(esi+0x224); //41343248
    flags=sub_flags(ebx.read(),eax.read(),32); //4134324E
    if(!flags.zero){edx=ecx;} //41343250
    ecx=(esi+0x25c); //41343253
    m.stack_put(esp+0x1c,ecx.read()); //41343259
    xmm7=m.s(edx+0x1c); //4134325D
    edx=m.stack_word(esp+0x18); //41343262
    ecx=edi; //41343266
    {const U left=edi.read(),right=edx.read();const U result=left-right;flags=sub_flags(left,right,32);edi=result;} //41343268
    m.stack_put(esp+0x10,ecx.read()); //4134326A
    if(!flags.carry)goto label_4134327D; //4134326E
    ecx=ecx.read()*0x38u; //41343270
    {const U left=eax.read(),right=ecx.read();const U result=left+right;flags=add_flags(left,right,32);eax=result;} //41343273
    m.put(esi+0x260,eax.read()); //41343275
    goto label_413432E4; //4134327B
label_4134327D:;
    if(flags.carry||flags.zero)goto label_413432E4; //4134327D
    m.stack_putf(esp+0x30,xmm7,false); //4134327F
    ecx=m.word(esi+0x264); //41343284
    {const U left=ecx.read(),right=eax.read();const U result=left-right;flags=sub_flags(left,right,32);ecx=result;} //4134328A
    ecx=shift(ecx.read(),3u,32,false,true,flags); //4134328C
    eax=ecx.read()*0xb6db6db7u; //4134328F
    ecx=m.stack_word(esp+0x10); //41343295
    flags=sub_flags(eax.read(),ecx.read(),32); //41343299
    if(!flags.carry)goto label_413432B6; //4134329B
    eax=(esp+0x24); //4134329D
    m.stack_put(esp+4,eax.read()); //413432A1
    m.stack_put(esp,ecx.read()); //413432A5
    ecx=m.stack_word(esp+0x1c); //413432A8
    {const auto nested=abi.begin_call(0x413432ACu,5u);grow_native(nested,frame.stack_base,abi,common,components,operands);} //413432AC
    {const U left=esp.read(),right=8u;const U result=left-right;flags=sub_flags(left,right,32);esp=result;} //413432B1
    goto label_413432DB; //413432B4
label_413432B6:;
    eax=edi.read()*0x38u; //413432B6
    m.stack_put(esp+0x14,eax.read()); //413432B9
    m.stack_put(esp,ebx.read()); //413432BD
    m.stack_put(esp+8,eax.read()); //413432C0
    m.stack_put(esp+4,0u); //413432C4
    {const auto nested=abi.begin_call(0x413432CCu,5u);try{auto entry=CandidateContextGeneratorNativeDispatch::entry(nested,abi);components.calls.fill_4200cf20_with_abi(entry);abi.complete_opaque_call(nested);}catch(...){abi.fail_opaque_call(nested);throw;}} //413432CC
    {const U left=ebx.read(),right=m.stack_word(esp+0x14);const U result=left+right;flags=add_flags(left,right,32);ebx=result;} //413432D1
    m.put(esi+0x260,ebx.read()); //413432D5
label_413432DB:;
    xmm7=m.stack_f(esp+0x30); //413432DB
    edx=m.stack_word(esp+0x18); //413432E0
label_413432E4:;
    flags=sub_flags(m.byte(esi+0x94),0u,8); //413432E4
    if(flags.zero)goto label_413434ED; //413432EB
    eax=m.half(esi+0x224); //413432F1
    xmm1=m.f(esi+0x228); //413432F8
    xmm2=m.p(esi+0x238); //413432FF
    ecx=m.word(esi+0x248); //41343307
    m.stack_put(esp+0x10,ecx.read()); //4134330D
    ecx=m.word(esi+0x244); //41343311
    m.stack_put(esp+0x18,ecx.read()); //41343317
    ecx=m.word(esi+0x258); //4134331B
    m.stack_put(esp+0x2c,ecx.read()); //41343321
    xmm0=m.p(esi+0x250); //41343325
    m.stack_put64(esp+0x24,low64(xmm0)); //4134332D
    ecx=(eax.read_masked(0xFFu)>>0); //41343333
    {const U left=ebp.read(),right=0x2cu;const U result=left+right;flags=add_flags(left,right,32);ebp=result;} //41343336
    ebx=(ecx.read_masked(0xFFFFu)>>0); //41343339
    m.stack_putf(esp+0x5c,xmm1,false); //4134333C
    m.stack_putf(esp+0x4c,xmm2,false); //41343341
    goto label_413433B4; //41343346
label_41343348:;
    eax=ecx; //41343348
    edx=(eax&0x80000000u)?0xFFFFFFFFu:0u; //4134334A
    divide(eax,edx,m.word(esi+0x7c)); //4134334B
    xmm0=m.s(esi+edx*4+0x3c); //4134334E
label_41343354:;
    m.put(esi+0x88,low(xmm0)); //41343354
    eax.write_masked(0xFF00u,(1u)<<8); //4134335C
label_4134335E:;
    ecx=m.stack_word(esp+0x1c); //4134335E
    ecx=m.word(ecx); //41343362
    edx=(eax.read_masked(0xFF00u)>>8); //41343364
    edx=shift(edx.read(),8u,32,true,false,flags); //41343367
    {const U left=edx.read(),right=ebx.read();const U result=left|right;flags=test_flags(result,32);edx=result;} //4134336A
    m.put_half(ecx+ebp-0x2c,(edx.read_masked(0xFFFFu)>>0)); //4134336C
    m.putf(ecx+ebp-0x28,xmm1,false); //41343371
    m.put64(ecx+ebp-0x18,low64(xmm2)); //41343376
    m.put(ecx+ebp-0x10,low(xmm7)); //4134337B
    edx=m.stack_word(esp+0x10); //41343381
    m.put(ecx+ebp-8,edx.read()); //41343385
    edx=m.stack_word(esp+0x18); //41343389
    m.put(ecx+ebp-0xc,edx.read()); //4134338D
    m.put(ecx+ebp-4,low(xmm3)); //41343391
    xmm0=m.stack_p(esp+0x24); //41343397
    m.put64(ecx+ebp,low64(xmm0)); //4134339D
    edx=m.stack_word(esp+0x2c); //413433A2
    m.put(ecx+ebp+8,edx.read()); //413433A6
    {const U left=ebp.read(),right=0x38u;const U result=left+right;flags=add_flags(left,right,32);ebp=result;} //413433AA
    {const U left=edi.read();const bool carry=flags.carry;flags=sub_flags(left,1u,32);flags.carry=carry;edi=left-1u;} //413433AD
    if(flags.zero)goto label_4134394B; //413433AE
label_413433B4:;
    ecx=m.word(0x4223ca04); //413433B4
    xmm7=_mm_add_ss(xmm7,m.s(ecx+0x20)); //413433BA
    xmm3=m.s(esi+0x88); //413433BF
    ecx=m.word(esi+0x34); //413433C7
    {const U left=ecx.read();const bool carry=flags.carry;flags=add_flags(left,1u,32);flags.carry=carry;ecx=left+1u;} //413433CA
    m.put(esi+0x34,ecx.read()); //413433CB
    flags=sub_flags(ecx.read(),m.word(esi+0x38),32); //413433CE
    if(flags.sign!=flags.overflow)goto label_4134335E; //413433D1
    m.put(esi+0x34,0u); //413433D3
    eax=m.word(esi+0x30); //413433DA
    ecx=m.word(esi+0x80); //413433DD
    {const U left=eax.read();const bool carry=flags.carry;flags=add_flags(left,1u,32);flags.carry=carry;eax=left+1u;} //413433E3
    m.put(esi+0x30,eax.read()); //413433E4
    edx=(eax&0x80000000u)?0xFFFFFFFFu:0u; //413433E7
    divide(eax,edx,m.word(esi+0x2c)); //413433E8
    eax=m.word(esi+edx*4); //413433EB
    m.put(esi+0x38,eax.read()); //413433EE
    {const U left=ecx.read();const bool carry=flags.carry;flags=add_flags(left,1u,32);flags.carry=carry;ecx=left+1u;} //413433F1
    m.put(esi+0x80,ecx.read()); //413433F2
    flags=sub_flags(m.byte(esi+0x84),0u,8); //413433F8
    if(flags.zero)goto label_41343348; //413433FF
    m.stack_put(esp+0x40,low(xmm3)); //41343405
    m.stack_putf(esp+0x30,xmm7,false); //4134340B
    eax=ecx; //41343410
    edx=(eax&0x80000000u)?0xFFFFFFFFu:0u; //41343412
    divide(eax,edx,m.word(esi+0x7c)); //41343413
    xmm0=m.s(esi+edx*4+0x3c); //41343416
    xmm0=_mm_add_ss(xmm0,m.s(esi+0x24c)); //4134341C
    m.stack_put(esp+0x14,low(xmm0)); //41343424
    m.stack_put(esp+0x20,low(xmm0)); //4134342A
    eax=(esp+0x20); //41343430
    m.stack_put(esp,eax.read()); //41343434
    {const auto nested=abi.begin_call(0x41343437u,5u);classify_native(nested,frame.stack_base,abi,common,components,operands);} //41343437
    xmm0=m.stack_s(esp+0x14); //4134343C
    flags=sub_flags((eax.read_masked(0xFFFFu)>>0),2u,16); //41343442
    if(flags.zero)goto label_41343466; //41343446
    m.stack_put(esp+0x20,low(xmm0)); //41343448
    eax=(esp+0x20); //4134344E
    m.stack_put(esp,eax.read()); //41343452
    {const auto nested=abi.begin_call(0x41343455u,5u);classify_native(nested,frame.stack_base,abi,common,components,operands);} //41343455
    xmm1=m.stack_s(esp+0x14); //4134345A
    flags=sub_flags((eax.read_masked(0xFFFFu)>>0),1u,16); //41343460
    if(!flags.zero)goto label_41343469; //41343464
label_41343466:;
    xmm1=_mm_xor_ps(xmm1,xmm1); //41343466
label_41343469:;
    xmm0=m.p(0x4206cdc8); //41343469
    m.stack_put64(esp+8,low64(xmm0)); //41343471
    xmm0=_mm_xor_ps(xmm0,xmm0); //41343477
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm1)); //4134347A
    m.stack_put64(esp,low64(xmm0)); //4134347E
    {const auto nested=abi.begin_call(0x41343483u,5u);try{auto entry=CandidateContextGeneratorNativeDispatch::entry(nested,abi);const auto result=components.calls.fmod_42031040_binary32_with_abi(entry);abi.complete_opaque_call(nested);returned32=result;}catch(...){abi.fail_opaque_call(nested);throw;}} //41343483
    m.stack_put(esp+0x48,returned32); //41343488
    xmm0=m.stack_s(esp+0x48); //4134348C
    xmm1=xmm0; //41343492
    xmm1=_mm_add_ss(xmm1,m.s(0x4206cdd0)); //41343495
    xmm2=m.s(0x4206cdd4); //4134349D
    xmm2=_mm_cmplt_ss(xmm2,xmm0); //413434A5
    xmm1=_mm_and_ps(xmm1,xmm2); //413434AA
    xmm2=_mm_andnot_ps(xmm2,xmm0); //413434AD
    xmm2=_mm_or_ps(xmm2,xmm1); //413434B0
    xmm1=xmm2; //413434B3
    xmm1=_mm_add_ss(xmm1,m.s(0x4206cdd8)); //413434B6
    xmm0=xmm2; //413434BE
    xmm0=_mm_cmplt_ss(xmm0,m.s(0x4206cddc)); //413434C1
    xmm1=_mm_and_ps(xmm1,xmm0); //413434CA
    xmm0=_mm_andnot_ps(xmm0,xmm2); //413434CD
    xmm0=_mm_or_ps(xmm0,xmm1); //413434D0
    xmm7=m.stack_f(esp+0x30); //413434D3
    xmm1=m.stack_f(esp+0x5c); //413434D8
    xmm2=m.stack_f(esp+0x4c); //413434DD
    xmm3=m.stack_s(esp+0x40); //413434E2
    goto label_41343354; //413434E8
label_413434ED:;
    ebx=(esi+0xfc); //413434ED
    eax=(esi+0x98); //413434F3
    m.stack_put(esp+0x1c,eax.read()); //413434F9
    edi=m.stack_word(esp+0x10); //413434FD
    {const U left=edi.read(),right=edx.read();const U result=left-right;flags=sub_flags(left,right,32);edi=result;} //41343501
    m.stack_put(esp+0x14,ebx.read()); //41343503
    goto label_41343532; //41343507
label_41343509:;
    eax=ecx; //41343509
    edx=(eax&0x80000000u)?0xFFFFFFFFu:0u; //4134350B
    divide(eax,edx,m.word(esi+0x7c)); //4134350C
    xmm0=m.s(esi+edx*4+0x3c); //4134350F
label_41343515:;
    m.put(esi+0x88,low(xmm0)); //41343515
    eax=m.word(esi+0x25c); //4134351D
    m.put_byte(eax+ebp+1,1u); //41343523
label_41343528:;
    {const U left=ebp.read(),right=0x38u;const U result=left+right;flags=add_flags(left,right,32);ebp=result;} //41343528
    {const U left=edi.read();const bool carry=flags.carry;flags=sub_flags(left,1u,32);flags.carry=carry;edi=left-1u;} //4134352B
    if(flags.zero)goto label_4134394B; //4134352C
label_41343532:;
    flags=sub_flags(m.byte(esi+0x91),0u,8); //41343532
    if(flags.zero)goto label_4134359E; //41343539
    flags=test_flags(m.byte(esi+0x174)&1u,8); //4134353B
    if(!flags.zero)goto label_41343550; //41343542
    m.put_byte(esi+0x91,0u); //41343544
    goto label_4134359E; //4134354B
label_41343550:;
    m.stack_put(esp+0x10,edi.read()); //41343550
    eax=m.word(esi+0x34); //41343554
    m.stack_put(esp+0x18,eax.read()); //41343557
    eax=m.word(esi+0x38); //4134355B
    edi=eax; //4134355E
    edi=shift(edi.read(),0x1fu,32,false,false,flags); //41343560
    {const U left=edi.read(),right=eax.read();const U result=left+right;flags=add_flags(left,right,32);edi=result;} //41343563
    edi=shift(edi.read(),1u,32,false,true,flags); //41343565
    eax=0x84ab05ffu; //41343567
    (void)0; //4134356C
    {const U left=eax.read(),right=0xfbd6df0u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //4134356F
    eax=std::rotl(eax.read(),int(0xdu&31u)); //41343574
    {const U left=eax.read(),right=0xe7df289u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //41343577
    flags=sub_flags(m.stack_word(esp+0x18),edi.read(),32); //41343580
    if(flags.sign==flags.overflow)goto label_41343590; //41343584
    eax=~eax.read(); //41343586
    {const U left=m.word(esi+0xc8),right=eax.read();const U result=left&right;flags=test_flags(result,32);m.put(esi+0xc8,result);} //41343588
    goto label_41343596; //4134358E
label_41343590:;
    {const U left=m.word(esi+0xc8),right=eax.read();const U result=left|right;flags=test_flags(result,32);m.put(esi+0xc8,result);} //41343590
label_41343596:;
    edi=m.stack_word(esp+0x10); //41343596
    ebx=m.stack_word(esp+0x14); //4134359A
label_4134359E:;
    flags=test_flags(m.byte(esi+0x174)&1u,8); //4134359E
    m.stack_putf(esp+0x30,xmm7,false); //413435A5
    if(!flags.zero)goto label_413436A0; //413435AA
    flags=sub_flags(m.byte(esi+0x93),0u,8); //413435B0
    if(!flags.zero)goto label_413435C9; //413435B7
    xmm0=m.s(esi+0xbc); //413435B9
    m.put(esi+0x20c,low(xmm0)); //413435C1
label_413435C9:;
    m.put(esi+0xbc,0u); //413435C9
    xmm0=m.p(esi+0x120); //413435D3
    xmm0=_mm_mul_ps(xmm0,xmm0); //413435DB
    xmm2=xmm0; //413435DE
    xmm2=_mm_shuffle_ps(xmm2,xmm0,0x55); //413435E1
    xmm2=_mm_add_ss(xmm2,xmm0); //413435E5
    xmm1=_mm_xor_ps(xmm1,xmm1); //413435E9
    xmm1=_mm_move_ss(xmm1,_mm_rsqrt_ss(xmm2)); //413435EC
    xmm0=xmm2; //413435F0
    xmm0=_mm_mul_ss(xmm0,xmm1); //413435F3
    xmm3=xmm0; //413435F7
    xmm4=m.s(0x4205a530); //413435FA
    xmm3=_mm_mul_ss(xmm3,xmm4); //41343602
    xmm0=_mm_mul_ss(xmm0,xmm1); //41343606
    xmm0=_mm_add_ss(xmm0,m.s(0x4205a534)); //4134360A
    xmm3=_mm_mul_ss(xmm3,xmm0); //41343612
    xmm5=m.f(0x4205a540,true); //41343616
    xmm2=_mm_and_ps(xmm2,xmm5); //4134361D
    xmm2=_mm_cmplt_ss(xmm2,m.s(0x4205a550)); //41343620
    xmm2=_mm_andnot_ps(xmm2,xmm3); //41343629
    xmm1=_mm_mul_ss(xmm1,xmm4); //4134362C
    xmm1=_mm_mul_ss(xmm1,xmm0); //41343630
    xmm1=_mm_mul_ss(xmm1,m.s(0x4206cf00)); //41343634
    xmm3=m.s(0x4206cf04); //4134363C
    xmm1=_mm_min_ss(xmm1,xmm3); //41343644
    xmm0=_mm_xor_ps(xmm0,xmm0); //41343648
    xmm0=_mm_cmplt_ss(xmm0,xmm2); //4134364B
    xmm1=_mm_and_ps(xmm1,xmm0); //41343650
    xmm0=_mm_andnot_ps(xmm0,xmm3); //41343653
    xmm0=_mm_or_ps(xmm0,xmm1); //41343656
    xmm0=_mm_min_ss(xmm0,xmm3); //41343659
    xmm1=m.s(esi+0x21c); //4134365D
    xmm2=xmm1; //41343665
    xmm2=_mm_and_ps(xmm2,xmm5); //41343668
    flags=float_flags(xmm2,xmm0,false); //4134366B
    if(flags.carry||flags.zero)goto label_413436D0; //4134366E
    flags=float_flags(xmm2,m.s(0x4205a620),false); //41343670
    if(!flags.carry)goto label_413436D0; //41343677
    flags=float_flags(xmm1,m.s(0x4205a5c4),false); //41343679
    if(flags.carry||flags.zero)goto label_41343739; //41343680
    m.put(esi+0xc0,0xc3e10000u); //41343686
    goto label_41343743; //41343690
label_413436A0:;
    xmm0=m.s(esi+0x220); //413436A0
    m.put(esi+0xa8,low(xmm0)); //413436A8
    flags=sub_flags(m.byte(esi+0x97),0u,8); //413436B0
    if(flags.zero)goto label_41343714; //413436B7
    m.put(esi+0xbc,0x43e10000u); //413436B9
    flags=sub_flags(m.byte(esi+0x93),0u,8); //413436C3
    if(!flags.zero)goto label_4134372D; //413436CA
    goto label_4134374A; //413436CC
label_413436D0:;
    eax=m.byte(esi+0x96); //413436D0
    {flags=test_flags(0u,32);ecx=0u;} //413436D7
    flags=test_flags((eax.read_masked(0xFFu)>>0)&(eax.read_masked(0xFFu)>>0),8); //413436D9
    edx.write_masked(0xFFu,(U(flags.zero))<<0); //413436DB
    if(!flags.zero)goto label_413436E7; //413436DE
    xmm0=_mm_xor_ps(xmm0,m.f(0x4205a560)); //413436E0
label_413436E7:;
    xmm0=_mm_add_ss(xmm0,m.s(esi+0xa8)); //413436E7
    ecx.write_masked(0xFFu,((edx.read_masked(0xFFu)>>0))<<0); //413436EF
    xmm1=m.s(ecx*4+0x4206cf08); //413436F1
    m.put(esi+0xa8,low(xmm0)); //413436FA
    m.put(esi+0xc0,low(xmm1)); //41343702
    {const U left=(eax.read_masked(0xFFu)>>0),right=1u;const U result=left^right;flags=test_flags(result,8);eax.write_masked(0xFFu,(result)<<0);} //4134370A
    m.put_byte(esi+0x96,(eax.read_masked(0xFFu)>>0)); //4134370C
    goto label_41343743; //41343712
label_41343714:;
    flags=sub_flags(m.byte(esi+0x93),0u,8); //41343714
    if(flags.zero)goto label_4134374A; //4134371B
    xmm0=m.s(esi+0x20c); //4134371D
    m.put(esi+0xbc,low(xmm0)); //41343725
label_4134372D:;
    m.put(esi+0xc0,0u); //4134372D
    goto label_4134374A; //41343737
label_41343739:;
    m.put(esi+0xc0,0x43e10000u); //41343739
label_41343743:;
    m.put_byte(esi+0x93,1u); //41343743
label_4134374A:;
    eax=m.stack_word(esp+0x1c); //4134374A
    m.stack_put(esp,eax.read()); //4134374E
    ecx=ebx; //41343751
    {const auto nested=abi.begin_call(0x41343753u,5u);movement_native(nested,frame.stack_base,abi,common,components,operands);} //41343753
    {const U left=esp.read(),right=4u;const U result=left-right;flags=sub_flags(left,right,32);esp=result;} //41343758
    eax=m.word(0x4223ca04); //4134375B
    xmm7=m.stack_f(esp+0x30); //41343760
    xmm7=_mm_add_ss(xmm7,m.s(eax+0x20)); //41343765
    eax=m.word(esi+0x174); //4134376A
    {flags=test_flags(0u,32);ecx=0u;} //41343770
    flags=test_flags(((eax.read_masked(0x2u)>>0)&2u),8); //41343772
    ecx.write_masked(0xFFu,(U(flags.zero))<<0); //41343774
    xmm3=m.s(ecx*4+0x4206cf10); //41343777
    xmm0=m.s(esi+0x218); //41343780
    flags=float_flags(xmm0,xmm3,false); //41343788
    if(flags.zero)goto label_413437C0; //4134378B
    m.put(esi+0x210,low(xmm7)); //4134378D
    xmm1=m.s(esi+0x104); //41343795
    xmm0=_mm_add_ss(xmm0,xmm1); //4134379D
    m.put(esi+0x214,low(xmm0)); //413437A1
    m.put(esi+0x218,low(xmm3)); //413437A9
    xmm2=xmm7; //413437B1
    xmm2=_mm_unpacklo_ps(xmm2,xmm0); //413437B4
    xmm0=xmm3; //413437B7
    goto label_413437D0; //413437BA
label_413437C0:;
    xmm2=m.p(esi+0x210); //413437C0
    xmm1=m.s(esi+0x104); //413437C8
label_413437D0:;
    xmm4=m.s(esi+0x128); //413437D0
    xmm3=m.s(esi+0x194); //413437D8
    {const U result=(eax.read_masked(0x1u)&1u);flags=test_flags(result,32);eax=result;} //413437E0
    ecx=m.word(esi+0x25c); //413437E3
    xmm5=m.p(esi+0xfc); //413437E9
    xmm6=m.p(esi+0x88); //413437F1
    xmm6=_mm_movelh_ps(xmm6,xmm2); //413437F9
    xmm2=m.p(esi+0x120); //413437FC
    m.put_half(ecx+ebp,(eax.read_masked(0xFFFFu)>>0)); //41343804
    m.put64(ecx+ebp+4,low64(xmm5)); //41343808
    m.put(ecx+ebp+0xc,low(xmm1)); //4134380E
    m.put64(ecx+ebp+0x10,low64(xmm2)); //41343814
    m.put(ecx+ebp+0x18,low(xmm4)); //4134381A
    m.put(ecx+ebp+0x1c,low(xmm7)); //41343820
    m.put(ecx+ebp+0x20,low(xmm0)); //41343826
    m.put(ecx+ebp+0x24,low(xmm3)); //4134382C
    m.putf(ecx+ebp+0x28,xmm6,false); //41343832
    eax=m.word(esi+0x34); //41343837
    {const U left=eax.read();const bool carry=flags.carry;flags=add_flags(left,1u,32);flags.carry=carry;eax=left+1u;} //4134383A
    m.put(esi+0x34,eax.read()); //4134383B
    flags=sub_flags(eax.read(),m.word(esi+0x38),32); //4134383E
    if(flags.sign!=flags.overflow)goto label_41343528; //41343841
    m.put(esi+0x34,0u); //41343847
    eax=m.word(esi+0x30); //4134384E
    ecx=m.word(esi+0x80); //41343851
    {const U left=eax.read();const bool carry=flags.carry;flags=add_flags(left,1u,32);flags.carry=carry;eax=left+1u;} //41343857
    m.put(esi+0x30,eax.read()); //41343858
    edx=(eax&0x80000000u)?0xFFFFFFFFu:0u; //4134385B
    divide(eax,edx,m.word(esi+0x2c)); //4134385C
    eax=m.word(esi+edx*4); //4134385F
    m.put(esi+0x38,eax.read()); //41343862
    {const U left=ecx.read();const bool carry=flags.carry;flags=add_flags(left,1u,32);flags.carry=carry;ecx=left+1u;} //41343865
    m.put(esi+0x80,ecx.read()); //41343866
    flags=sub_flags(m.byte(esi+0x84),0u,8); //4134386C
    if(flags.zero)goto label_41343509; //41343873
    m.stack_putf(esp+0x30,xmm7,false); //41343879
    eax=ecx; //4134387E
    edx=(eax&0x80000000u)?0xFFFFFFFFu:0u; //41343880
    divide(eax,edx,m.word(esi+0x7c)); //41343881
    xmm0=m.s(esi+edx*4+0x3c); //41343884
    xmm0=_mm_add_ss(xmm0,m.s(esi+0x24c)); //4134388A
    m.stack_put(esp+0x10,low(xmm0)); //41343892
    m.stack_put(esp+0x24,low(xmm0)); //41343898
    eax=(esp+0x24); //4134389E
    m.stack_put(esp,eax.read()); //413438A2
    {const auto nested=abi.begin_call(0x413438A5u,5u);classify_native(nested,frame.stack_base,abi,common,components,operands);} //413438A5
    xmm0=m.stack_s(esp+0x10); //413438AA
    flags=sub_flags((eax.read_masked(0xFFFFu)>>0),2u,16); //413438B0
    if(flags.zero)goto label_413438D4; //413438B4
    m.stack_put(esp+0x24,low(xmm0)); //413438B6
    eax=(esp+0x24); //413438BC
    m.stack_put(esp,eax.read()); //413438C0
    {const auto nested=abi.begin_call(0x413438C3u,5u);classify_native(nested,frame.stack_base,abi,common,components,operands);} //413438C3
    xmm1=m.stack_s(esp+0x10); //413438C8
    flags=sub_flags((eax.read_masked(0xFFFFu)>>0),1u,16); //413438CE
    if(!flags.zero)goto label_413438D7; //413438D2
label_413438D4:;
    xmm1=_mm_xor_ps(xmm1,xmm1); //413438D4
label_413438D7:;
    xmm0=m.p(0x4206cdc8); //413438D7
    m.stack_put64(esp+8,low64(xmm0)); //413438DF
    xmm0=_mm_xor_ps(xmm0,xmm0); //413438E5
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm1)); //413438E8
    m.stack_put64(esp,low64(xmm0)); //413438EC
    {const auto nested=abi.begin_call(0x413438F1u,5u);try{auto entry=CandidateContextGeneratorNativeDispatch::entry(nested,abi);const auto result=components.calls.fmod_42031040_binary32_with_abi(entry);abi.complete_opaque_call(nested);returned32=result;}catch(...){abi.fail_opaque_call(nested);throw;}} //413438F1
    m.stack_put(esp+0x44,returned32); //413438F6
    xmm0=m.stack_s(esp+0x44); //413438FA
    xmm1=xmm0; //41343900
    xmm1=_mm_add_ss(xmm1,m.s(0x4206cdd0)); //41343903
    xmm2=m.s(0x4206cdd4); //4134390B
    xmm2=_mm_cmplt_ss(xmm2,xmm0); //41343913
    xmm1=_mm_and_ps(xmm1,xmm2); //41343918
    xmm2=_mm_andnot_ps(xmm2,xmm0); //4134391B
    xmm2=_mm_or_ps(xmm2,xmm1); //4134391E
    xmm1=xmm2; //41343921
    xmm1=_mm_add_ss(xmm1,m.s(0x4206cdd8)); //41343924
    xmm0=xmm2; //4134392C
    xmm0=_mm_cmplt_ss(xmm0,m.s(0x4206cddc)); //4134392F
    xmm1=_mm_and_ps(xmm1,xmm0); //41343938
    xmm0=_mm_andnot_ps(xmm0,xmm2); //4134393B
    xmm0=_mm_or_ps(xmm0,xmm1); //4134393E
    xmm7=m.stack_f(esp+0x30); //41343941
    goto label_41343515; //41343946
label_4134394B:;
    {const U left=esp.read(),right=0x6cu;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //4134394B
    esi=abi.pop_word(); //4134394E
    edi=abi.pop_word(); //4134394F
    ebx=abi.pop_word(); //41343950
    ebp=abi.pop_word(); //41343951
    abi.return_from_closed(call.return_eip,4u);return; //41343952
}
void classify_native(const Boundary& call,U parent_origin,Abi& abi,Common& common,Components& components,Operands& operands) {
    (void)parent_origin;(void)common;(void)components;(void)operands;
    (void)abi.primitive_context(call);Memory m(abi);
    if(abi.reg(Register::Esp).read()!=call.entry_esp)throw UnsupportedCandidateContextGeneratorPath("native entry ESP differs from CALL boundary");
    [[maybe_unused]] auto& eax=abi.reg(Register::Eax);
    [[maybe_unused]] auto& ebx=abi.reg(Register::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Register::Ecx);
    [[maybe_unused]] auto& edx=abi.reg(Register::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Register::Esi);
    [[maybe_unused]] auto& edi=abi.reg(Register::Edi);
    [[maybe_unused]] auto& esp=abi.reg(Register::Esp);
    [[maybe_unused]] auto& ebp=abi.reg(Register::Ebp);
    [[maybe_unused]] const auto frame=Frame{};
    [[maybe_unused]] U epoch{};
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] U captured_resource_table{};
    [[maybe_unused]] F xmm0{};
    [[maybe_unused]] F xmm1{};
    [[maybe_unused]] F xmm2{};
    [[maybe_unused]] F xmm3{};
    [[maybe_unused]] F xmm4{};
    [[maybe_unused]] F xmm5{};
    [[maybe_unused]] F xmm6{};
    [[maybe_unused]] F xmm7{};
    [[maybe_unused]] Flags flags{};
    edi=edi; //42026D1B
    abi.push_word(ebp.read()); //42026D1D
    ebp=esp; //42026D1E
    ecx=m.stack_word(ebp+8); //42026D20
    abi.push_word(esi.read()); //42026D23
    esi=0x7f80u; //42026D24
    eax=m.half(ecx+2); //42026D29
    edx=eax; //42026D2D
    {const U left=edx.read(),right=esi.read();const U result=left&right;flags=test_flags(result,32);edx=result;} //42026D2F
    flags=sub_flags((edx.read_masked(0xFFFFu)>>0),(esi.read_masked(0xFFFFu)>>0),16); //42026D31
    esi=abi.pop_word(); //42026D34
    if(!flags.zero)goto label_42026D4B; //42026D35
    flags=test_flags(((eax.read_masked(0x7Fu)>>0)&127u),8); //42026D37
    if(!flags.zero)goto label_42026D46; //42026D39
    flags=sub_flags(m.half(ecx),0u,16); //42026D3B
    if(!flags.zero)goto label_42026D46; //42026D3F
    {flags=test_flags(0u,32);eax=0u;} //42026D41
    {const U left=eax.read();const bool carry=flags.carry;flags=add_flags(left,1u,32);flags.carry=carry;eax=left+1u;} //42026D43
    ebp=abi.pop_word(); //42026D44
    abi.return_from_closed(call.return_eip,0u);return; //42026D45
label_42026D46:;
    abi.push_word(2u); //42026D46
    eax=abi.pop_word(); //42026D48
    ebp=abi.pop_word(); //42026D49
    abi.return_from_closed(call.return_eip,0u);return; //42026D4A
label_42026D4B:;
    flags=test_flags((eax.read_masked(0xFFFF7FFFu)&4294934527u),32); //42026D4B
    if(!flags.zero)goto label_42026D5C; //42026D50
    flags=sub_flags(m.half(ecx),0u,16); //42026D52
    if(!flags.zero)goto label_42026D5C; //42026D56
    {flags=test_flags(0u,32);eax=0u;} //42026D58
    ebp=abi.pop_word(); //42026D5A
    abi.return_from_closed(call.return_eip,0u);return; //42026D5B
label_42026D5C:;
    {flags=test_flags(0u,32);eax=0u;} //42026D5C
    flags=test_flags((edx.read_masked(0xFFFFu)>>0)&(edx.read_masked(0xFFFFu)>>0),16); //42026D5E
    eax.write_masked(0xFFu,(U(!flags.zero))<<0); //42026D61
    {const U left=eax.read(),right=2u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //42026D64
    ebp=abi.pop_word(); //42026D67
    abi.return_from_closed(call.return_eip,0u);return; //42026D68
}

} // namespace
void generate_candidate_context_history_with_abi_ordinary(const Boundary& call,U parent_origin,Abi& abi,Common& common,Components& components,Operands& operands){generate_native(call,parent_origin,abi,common,components,operands);}
} // namespace fc
