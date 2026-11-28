#include "fc/candidate_history_time_native.hpp"
#include "fc/candidate_native_queries.hpp"
#include "fc/candidate_entry_state.hpp"
#include <array>
#include <bit>
#include <cstring>
#include <emmintrin.h>
#ifndef FC_HISTORY_TIME_SOURCE_TRACE
#define FC_HISTORY_TIME_SOURCE_TRACE(va) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using F=__m128;using Abi=CandidateNativeAbiState;
using Boundary=CandidateNativeCallBoundary;using Register=CandidateNativeRegister;
using Common=CandidateEntryCollectionEffects;using Components=CandidateHistoryTimeNativeComponents;
using Operands=WrapperInstructionOperands;
struct Flags {bool carry{},zero{},sign{},overflow{};};
[[maybe_unused]] U mask(unsigned width) noexcept{return width==8?0xFFu:width==16?0xFFFFu:0xFFFFFFFFu;}
[[maybe_unused]] Flags test_flags(U value,unsigned width=32) noexcept {value&=mask(width);return{false,value==0,(value&(U(1)<<(width-1)))!=0,false};}
[[maybe_unused]] Flags sub_flags(U left,U right,unsigned width=32) noexcept {
    const U m=mask(width),top=U(1)<<(width-1);left&=m;right&=m;const U result=(left-right)&m;
    return{left<right,result==0,(result&top)!=0,((left^right)&(left^result)&top)!=0};
}
[[maybe_unused]] Flags add_flags(U left,U right,unsigned width=32) noexcept {
    const U m=mask(width),top=U(1)<<(width-1);left&=m;right&=m;const U result=(left+right)&m;
    return{std::uint64_t(left)+right>m,result==0,(result&top)!=0,((~(left^right))&(left^result)&top)!=0};
}
[[maybe_unused]] U shift(U value,U count,unsigned width,bool left,bool arithmetic,Flags& flags) noexcept {
    count&=31u;value&=mask(width);if(!count)return value;U result{};
    if(left)result=count>=width?0u:(value<<count)&mask(width);
    else if(arithmetic){const U signed_value=(value&(U(1)<<(width-1)))?value|~mask(width):value;result=std::bit_cast<U>(std::bit_cast<std::int32_t>(signed_value)>>count)&mask(width);}
    else result=count>=width?0u:value>>count;
    const bool carry=count>width?false:((value>>(left?width-count:count-1))&1u)!=0;
    flags=test_flags(result,width);flags.carry=carry;
    flags.overflow=count==1&&(left?(((result>>(width-1))&1u)!=U(carry)):(!arithmetic&&((value>>(width-1))&1u)!=0));return result;
}
[[maybe_unused]] std::int32_t si(U x) noexcept{return std::bit_cast<std::int32_t>(x);}
[[maybe_unused]] U raw(std::int32_t x) noexcept{return std::bit_cast<U>(x);}
[[maybe_unused]] F scalar(U x) noexcept{return _mm_castsi128_ps(_mm_cvtsi32_si128(si(x)));}
[[maybe_unused]] U low(F x) noexcept{return raw(_mm_cvtsi128_si32(_mm_castps_si128(x)));}
[[maybe_unused]] std::uint64_t low64(F x) noexcept{const auto a=std::bit_cast<std::array<U,4>>(x);return a[0]|std::uint64_t(a[1])<<32;}
[[maybe_unused]] F pair(std::uint64_t x) noexcept{return _mm_castsi128_ps(_mm_set_epi32(0,0,si(U(x>>32)),si(U(x))));}
[[maybe_unused]] Flags float_flags(F left,F right,bool wide=false) noexcept {
    bool ge,equal;
    if(wide){const auto a=_mm_castps_pd(left),b=_mm_castps_pd(right);ge=(_mm_movemask_pd(_mm_cmpge_sd(a,b))&1)!=0;equal=(_mm_movemask_pd(_mm_or_pd(_mm_cmpeq_sd(a,b),_mm_cmpunord_sd(a,b)))&1)!=0;}
    else{ge=(_mm_movemask_ps(_mm_cmpge_ss(left,right))&1)!=0;equal=(_mm_movemask_ps(_mm_or_ps(_mm_cmpeq_ss(left,right),_mm_cmpunord_ss(left,right)))&1)!=0;}
    return{!ge,equal,false,false};
}

class Memory {
    Abi& abi_;
    std::span<const std::uint8_t> bytes(U a,U n,bool stack){auto view=stack?abi_.read_stack_bytes(a,n):storage.read_bytes(a,n);if(view.size()!=n)throw UnsupportedCandidateNativeAbiPath("native generator read extent");return view;}
    void write(U a,std::span<const std::uint8_t> value,bool stack){if(stack)abi_.write_stack_bytes(a,value);else storage.write_bytes(a,value);}
    U integer(U a,U n,bool stack){const auto v=bytes(a,n,stack);U x{};for(U i=0;i<n;++i)x|=U(v[i])<<(i*8u);return x;}
    void integer_put(U a,U x,U n,bool stack){std::array<std::uint8_t,4> b{};for(U i=0;i<n;++i)b[i]=static_cast<std::uint8_t>(x>>(i*8u));write(a,std::span(b).first(n),stack);}
    F pair_load(U a,bool stack){const auto v=bytes(a,8,stack);std::uint64_t x;std::memcpy(&x,v.data(),8);return pair(x);}
    F vector_load(U a,bool aligned,bool stack){if(aligned&&(a&15u))throw UnsupportedCandidateNativeAbiPath("unaligned native vector load");const auto v=bytes(a,16,stack);F x;std::memcpy(&x,v.data(),16);return x;}
    void pair_put(U a,std::uint64_t x,bool stack){const auto b=std::bit_cast<std::array<std::uint8_t,8>>(x);write(a,b,stack);}
    void vector_put(U a,F x,bool aligned,bool stack){if(aligned&&(a&15u))throw UnsupportedCandidateNativeAbiPath("unaligned native vector store");const auto b=std::bit_cast<std::array<std::uint8_t,16>>(x);write(a,b,stack);}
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

Flags borrow_flags(U a,U b,U carry,unsigned width=32)noexcept{
 const U m=mask(width),top=U(1)<<(width-1);a&=m;b&=m;const U out=(a-b-carry)&m;
 return {std::uint64_t(a)<std::uint64_t(b)+carry,out==0,(out&top)!=0,((a^b)&(a^out)&top)!=0};
}
void entered(const Boundary& call,Abi& abi){(void)abi.primitive_context(call);if(abi.reg(Register::Esp).read()!=call.entry_esp)throw UnsupportedCandidateNativeAbiPath("Time entry ESP differs from issued CALL");}
void tick_native(const Boundary&,Abi&,Common&,Components&,Operands&);
void predicate_native(const Boundary&,Abi&,Common&,Components&,Operands&);
void controller_native(const Boundary&,Abi&,Common&,Components&,Operands&);
void time_native(const Boundary&,Abi&,Common&,Components&,Operands&);
void tick_native(const Boundary& call,Abi& abi,Common& common,Components& components,Operands& operands){
    entered(call,abi);Memory m(abi);(void)common;(void)components;(void)operands;
    [[maybe_unused]] auto& eax=abi.reg(Register::Eax);
    [[maybe_unused]] auto& ebx=abi.reg(Register::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Register::Ecx);
    [[maybe_unused]] auto& edx=abi.reg(Register::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Register::Esi);
    [[maybe_unused]] auto& edi=abi.reg(Register::Edi);
    [[maybe_unused]] auto& ebp=abi.reg(Register::Ebp);
    [[maybe_unused]] auto& esp=abi.reg(Register::Esp);
    [[maybe_unused]] Flags flags{};[[maybe_unused]] U returned32{};[[maybe_unused]] U captured_table{};[[maybe_unused]] F xmm0{},xmm1{};
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E20F0u);abi.push_word(ebp.read()); //414E20F0
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E20F1u);ebp=esp; //414E20F1
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E20F3u);abi.push_word(ebx.read()); //414E20F3
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E20F4u);abi.push_word(edi.read()); //414E20F4
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E20F5u);abi.push_word(esi.read()); //414E20F5
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E20F6u);{const U left=esp.read(),right=0xFFFFFFF0u;const U out=(left&right);flags=test_flags(out,32);esp=out;} //414E20F6
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E20F9u);{const U left=esp.read(),right=0x90u;const U out=(left-right);flags=sub_flags(left,right,32);esp=out;} //414E20F9
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E20FFu);esi=esp; //414E20FF
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2101u);m.stack_put(esi.read()+0x78u,ebp.read()); //414E2101
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2104u);m.stack_put(esi.read()+0x7Cu,esp.read()); //414E2104
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2107u);m.stack_put(esi.read()+0x88u,0xFFFFFFFFu); //414E2107
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2111u);eax=esi.read()+0x80u; //414E2111
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2117u);m.stack_put(esi.read()+0x84u,0x414F2230u); //414E2117
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2121u);ecx=abi.exception_chain_head(); //414E2121
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2128u);m.stack_put(esi.read()+0x80u,ecx.read()); //414E2128
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E212Eu);abi.define_exception_chain_head(eax.read()); //414E212E
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2134u);edi=m.word(0x424B1C74u); //414E2134
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E213Au);{const U left=edi.read(),right=m.word(0x424F4B7Cu);const U out=(left+right);flags=add_flags(left,right,32);edi=out;} //414E213A
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2140u);eax=m.word(0x4223F428u); //414E2140
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2145u);ecx=m.word(eax.read()+0x4D2Cu); //414E2145
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E214Bu);edx=0x1B4E81B5u; //414E214B
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2150u);eax=ecx; //414E2150
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2152u);{const std::int64_t product=std::int64_t(si(eax.read()))*std::int64_t(si(edx.read()));const auto bits=std::bit_cast<std::uint64_t>(product);eax=U(bits);edx=U(bits>>32);const bool overflow=product!=std::int64_t(si(U(bits)));flags={overflow,false,false,overflow};} //414E2152
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2154u);eax=edx; //414E2154
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2156u);eax=shift(eax.read(),0x1Fu,32,false,false,flags); //414E2156
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2159u);edx=shift(edx.read(),0x4u,32,false,true,flags); //414E2159
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E215Cu);{const U left=edx.read(),right=eax.read();const U out=(left+right);flags=add_flags(left,right,32);edx=out;} //414E215C
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E215Eu);{const std::int64_t product=std::int64_t(si(edx.read()))*std::int64_t(si(0x96u));const U out=U(std::bit_cast<std::uint64_t>(product));const bool overflow=product!=std::int64_t(si(out));flags={overflow,false,false,overflow};eax=out;} //414E215E
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2164u);edx=ecx; //414E2164
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2166u);{const U left=edx.read(),right=eax.read();const U out=(left-right);flags=sub_flags(left,right,32);edx=out;} //414E2166
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2168u);ebx=m.stack_word(ebp.read()+0x8u); //414E2168
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E216Bu);{const std::int64_t product=std::int64_t(si(edx.read()))*std::int64_t(si(0x98u));const U out=U(std::bit_cast<std::uint64_t>(product));const bool overflow=product!=std::int64_t(si(out));flags={overflow,false,false,overflow};eax=out;} //414E216B
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2171u);flags=sub_flags(m.word(eax.read()+0x424F7E98u),ecx.read(),32); //414E2171
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2177u);if(!flags.zero){goto label_414E220B;} //414E2177
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E217Du);ebx=m.word(eax.read()+0x424F7E9Cu); //414E217D
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2183u);eax=m.word(0x425073E8u); //414E2183
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2188u);ecx=m.word(0x42518540u); //414E2188
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E218Eu);edx=components.data.tls_array_word_for_fs2c_load(0x414E218Eu); //414E218E
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2195u);ecx=m.word(edx.read()+ecx.read()*4u); //414E2195
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2198u);flags=sub_flags(eax.read(),m.word(ecx.read()+0x8u),32); //414E2198
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E219Eu);if(!flags.zero&&(flags.sign==flags.overflow)){throw UnsupportedCandidateNativeAbiPath("Time selected pointer/TLS boundary");} //414E219E
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21A4u);ecx=m.word(0x42506CC4u); //414E21A4
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21AAu);eax=m.word(ecx.read());captured_table=eax.read(); //414E21AA
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21ACu);eax=m.word(eax.read()+0x30u); //414E21AC
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21AFu);m.stack_put(esi.read()+0x88u,0xFFFFFFFFu); //414E21AF
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21B9u);{const U table=captured_table,target=eax.read();const auto child=abi.begin_call(0x414E21B9u,2);try{const CandidateNativePrimitiveEntry entry(child,abi);returned32=components.effects.float_virtual30_binary32_from_target(entry,table,target);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //414E21B9
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21BBu);m.stack_put(esi.read()+0x70u,returned32); //414E21BB
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21BEu);xmm0=scalar(m.stack_word(esi.read()+0x70u)); //414E21BE
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21C3u);xmm0=_mm_mul_ss(xmm0,scalar(m.word(0x4205AA00u))); //414E21C3
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21CBu);xmm1=_mm_setzero_ps(); //414E21CB
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21CEu);xmm1=_mm_max_ss(xmm1,xmm0); //414E21CE
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21D2u);xmm1=_mm_min_ss(xmm1,scalar(m.word(0x4205A554u))); //414E21D2
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21DAu);eax=m.word(0x4223CA04u); //414E21DA
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21DFu);xmm1=_mm_div_ss(xmm1,scalar(m.word(eax.read()+0x20u))); //414E21DF
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21E4u);xmm1=_mm_add_ss(xmm1,scalar(m.word(0x4205A518u))); //414E21E4
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21ECu);ecx=raw(_mm_cvttss_si32(xmm1)); //414E21EC
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21F0u);eax=edi.read()+ecx.read()*1u; //414E21F0
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21F3u);{const U left=ecx.read(),right=eax.read();const U out=(left+right);flags=add_flags(left,right,32);ecx=out;} //414E21F3
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21F5u);edx=m.stack_word(ebp.read()+0x8u); //414E21F5
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21F8u);{const U left=eax.read(),right=edx.read();const U out=(left-right);flags=sub_flags(left,right,32);eax=out;} //414E21F8
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21FAu);{const U left=edx.read(),right=ebx.read();const U out=(left+right);flags=add_flags(left,right,32);edx=out;} //414E21FA
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21FCu);{const bool carry=flags.carry;const U left=eax.read();const U out=left+1u;flags=add_flags(left,1u);flags.carry=carry;eax=out;} //414E21FC
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21FDu);flags=sub_flags(edx.read(),ecx.read(),32); //414E21FD
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E21FFu);if(!flags.zero&&(flags.sign==flags.overflow)){ebx=eax.read();} //414E21FF
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2202u);flags=sub_flags(edx.read(),edi.read(),32); //414E2202
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2204u);if(flags.sign!=flags.overflow){ebx=eax.read();} //414E2204
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2207u);edi=ebx; //414E2207
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2209u);goto label_414E227C; //414E2209
label_414E220B:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E220Bu);eax=m.word(0x425073E8u); //414E220B
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2210u);ecx=m.word(0x42518540u); //414E2210
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2216u);edx=components.data.tls_array_word_for_fs2c_load(0x414E2216u); //414E2216
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E221Du);ecx=m.word(edx.read()+ecx.read()*4u); //414E221D
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2220u);flags=sub_flags(eax.read(),m.word(ecx.read()+0x8u),32); //414E2220
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2226u);if(!flags.zero&&(flags.sign==flags.overflow)){throw UnsupportedCandidateNativeAbiPath("Time selected pointer/TLS boundary");} //414E2226
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E222Cu);ecx=m.word(0x42506CC4u); //414E222C
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2232u);eax=m.word(ecx.read());captured_table=eax.read(); //414E2232
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2234u);eax=m.word(eax.read()+0x30u); //414E2234
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2237u);m.stack_put(esi.read()+0x88u,0xFFFFFFFFu); //414E2237
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2241u);{const U table=captured_table,target=eax.read();const auto child=abi.begin_call(0x414E2241u,2);try{const CandidateNativePrimitiveEntry entry(child,abi);returned32=components.effects.float_virtual30_binary32_from_target(entry,table,target);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //414E2241
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2243u);m.stack_put(esi.read()+0x74u,returned32); //414E2243
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2246u);xmm0=scalar(m.stack_word(esi.read()+0x74u)); //414E2246
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E224Bu);xmm0=_mm_mul_ss(xmm0,scalar(m.word(0x4205AA00u))); //414E224B
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2253u);xmm1=_mm_setzero_ps(); //414E2253
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2256u);xmm1=_mm_max_ss(xmm1,xmm0); //414E2256
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E225Au);xmm1=_mm_min_ss(xmm1,scalar(m.word(0x4205A554u))); //414E225A
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2262u);eax=m.word(0x4223CA04u); //414E2262
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2267u);xmm1=_mm_div_ss(xmm1,scalar(m.word(eax.read()+0x20u))); //414E2267
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E226Cu);xmm1=_mm_add_ss(xmm1,scalar(m.word(0x4205A518u))); //414E226C
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2274u);eax=raw(_mm_cvttss_si32(xmm1)); //414E2274
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2278u);{const U left=edi.read(),right=ebx.read();const U out=(left-right);flags=sub_flags(left,right,32);edi=out;} //414E2278
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E227Au);{const U left=edi.read(),right=eax.read();const U out=(left+right);flags=add_flags(left,right,32);edi=out;} //414E227A
label_414E227C:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E227Cu);eax=m.stack_word(esi.read()+0x80u); //414E227C
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2282u);abi.define_exception_chain_head(eax.read()); //414E2282
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2288u);eax=edi; //414E2288
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E228Au);esp=ebp.read()+0xFFFFFFF4u; //414E228A
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E228Du);esi=abi.pop_word(); //414E228D
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E228Eu);edi=abi.pop_word(); //414E228E
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E228Fu);ebx=abi.pop_word(); //414E228F
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2290u);ebp=abi.pop_word(); //414E2290
    FC_HISTORY_TIME_SOURCE_TRACE(0x414E2291u);abi.return_from_closed(call.return_eip,0);return; //414E2291
}
void predicate_native(const Boundary& call,Abi& abi,Common& common,Components& components,Operands& operands){
    entered(call,abi);Memory m(abi);(void)common;(void)components;(void)operands;
    [[maybe_unused]] auto& eax=abi.reg(Register::Eax);
    [[maybe_unused]] auto& ebx=abi.reg(Register::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Register::Ecx);
    [[maybe_unused]] auto& edx=abi.reg(Register::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Register::Esi);
    [[maybe_unused]] auto& edi=abi.reg(Register::Edi);
    [[maybe_unused]] auto& ebp=abi.reg(Register::Ebp);
    [[maybe_unused]] auto& esp=abi.reg(Register::Esp);
    [[maybe_unused]] Flags flags{};[[maybe_unused]] U returned32{};[[maybe_unused]] U captured_table{};[[maybe_unused]] F xmm0{},xmm1{};
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2760u);abi.push_word(ebp.read()); //414F2760
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2761u);ebp=esp; //414F2761
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2763u);abi.push_word(ebx.read()); //414F2763
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2764u);abi.push_word(edi.read()); //414F2764
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2765u);abi.push_word(esi.read()); //414F2765
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2766u);{const U left=esp.read(),right=0x14u;const U out=(left-right);flags=sub_flags(left,right,32);esp=out;} //414F2766
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2769u);esi=m.stack_word(ebp.read()+0x8u); //414F2769
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F276Cu);m.stack_put(ebp.read()+0xFFFFFFE4u,esp.read()); //414F276C
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F276Fu);m.stack_put(ebp.read()+0xFFFFFFF0u,0xFFFFFFFFu); //414F276F
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2776u);eax=ebp.read()+0xFFFFFFE8u; //414F2776
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2779u);m.stack_put(ebp.read()+0xFFFFFFECu,0x414F2740u); //414F2779
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2780u);ecx=abi.exception_chain_head(); //414F2780
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2787u);m.stack_put(ebp.read()+0xFFFFFFE8u,ecx.read()); //414F2787
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F278Au);abi.define_exception_chain_head(eax.read()); //414F278A
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2790u);flags=test_flags((esi.read())&(esi.read()),32); //414F2790
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2792u);if(flags.zero){goto label_414F2803;} //414F2792
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2794u);eax=m.word(0x42518540u); //414F2794
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2799u);ecx=components.data.tls_array_word_for_fs2c_load(0x414F2799u); //414F2799
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27A0u);eax=m.word(ecx.read()+eax.read()*4u); //414F27A0
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27A3u);eax=m.word(eax.read()+0x8u); //414F27A3
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27A9u);flags=sub_flags(m.word(0x424B03B4u),eax.read(),32); //414F27A9
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27AFu);if(!flags.zero&&(flags.sign==flags.overflow)){throw UnsupportedCandidateNativeAbiPath("Time selected pointer/TLS boundary");} //414F27AF
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27B1u);ecx=m.word(0x424B0028u); //414F27B1
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27B7u);edi=m.half(ecx.read()+esi.read()*1u); //414F27B7
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27BBu);flags=sub_flags(m.word(0x42500A04u),eax.read(),32); //414F27BB
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27C1u);if(!flags.zero&&(flags.sign==flags.overflow)){throw UnsupportedCandidateNativeAbiPath("Time selected pointer/TLS boundary");} //414F27C1
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27C7u);eax=m.word(0x425009A8u); //414F27C7
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27CCu);flags=sub_flags(m.byte(eax.read()+esi.read()*1u),0x0u,8); //414F27CC
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27D0u);if(flags.zero){goto label_414F27DE;} //414F27D0
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27D2u);flags=test_flags(0,32);eax=0u; //414F27D2
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27D4u);flags=sub_flags(edi.read(),0x4u,32); //414F27D4
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27D7u);if(flags.zero){goto label_414F2805;} //414F27D7
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27D9u);flags=sub_flags(edi.read(),0xAu,32); //414F27D9
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27DCu);if(flags.zero){goto label_414F2805;} //414F27DC
label_414F27DE:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27DEu);m.stack_put(ebp.read()+0xFFFFFFF0u,0xFFFFFFFFu); //414F27DE
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27E5u);ecx=esi; //414F27E5
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27E7u);{const U parent=esp.read();const auto child=abi.begin_call(0x414F27E7u,5);query_candidate_actor_resource_with_abi_baseline_ordinary(child,parent,abi,common,components.generator,operands);} //414F27E7
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27ECu);flags=test_flags((eax.read())&(eax.read()),32); //414F27EC
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27EEu);if(flags.zero){goto label_414F2803;} //414F27EE
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27F0u);eax=m.word(eax.read()+0xC8u); //414F27F0
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27F6u);{const U left=eax.read(),right=0xFFFFFFF9u;const U out=(left+right);flags=add_flags(left,right,32);eax=out;} //414F27F6
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27F9u);flags=test_flags((eax.read())&(0xFFFFFFFDu),32); //414F27F9
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F27FEu);eax.write_masked(0xFFu,(U(!flags.zero))); //414F27FE
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2801u);goto label_414F2805; //414F2801
label_414F2803:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2803u);flags=test_flags(0,32);eax=0u; //414F2803
label_414F2805:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2805u);ecx=m.stack_word(ebp.read()+0xFFFFFFE8u); //414F2805
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2808u);abi.define_exception_chain_head(ecx.read()); //414F2808
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F280Fu);{const U left=esp.read(),right=0x14u;const U out=(left+right);flags=add_flags(left,right,32);esp=out;} //414F280F
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2812u);esi=abi.pop_word(); //414F2812
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2813u);edi=abi.pop_word(); //414F2813
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2814u);ebx=abi.pop_word(); //414F2814
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2815u);ebp=abi.pop_word(); //414F2815
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2816u);abi.return_from_closed(call.return_eip,0);return; //414F2816
}
void controller_native(const Boundary& call,Abi& abi,Common& common,Components& components,Operands& operands){
    entered(call,abi);Memory m(abi);(void)common;(void)components;(void)operands;
    [[maybe_unused]] auto& eax=abi.reg(Register::Eax);
    [[maybe_unused]] auto& ebx=abi.reg(Register::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Register::Ecx);
    [[maybe_unused]] auto& edx=abi.reg(Register::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Register::Esi);
    [[maybe_unused]] auto& edi=abi.reg(Register::Edi);
    [[maybe_unused]] auto& ebp=abi.reg(Register::Ebp);
    [[maybe_unused]] auto& esp=abi.reg(Register::Esp);
    [[maybe_unused]] Flags flags{};[[maybe_unused]] U returned32{};[[maybe_unused]] U captured_table{};[[maybe_unused]] F xmm0{},xmm1{};
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A50u);abi.push_word(ebp.read()); //414F2A50
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A51u);ebp=esp; //414F2A51
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A53u);abi.push_word(ebx.read()); //414F2A53
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A54u);abi.push_word(edi.read()); //414F2A54
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A55u);abi.push_word(esi.read()); //414F2A55
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A56u);{const U left=esp.read(),right=0x14u;const U out=(left-right);flags=sub_flags(left,right,32);esp=out;} //414F2A56
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A59u);m.stack_put(ebp.read()+0xFFFFFFE4u,esp.read()); //414F2A59
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A5Cu);m.stack_put(ebp.read()+0xFFFFFFF0u,0xFFFFFFFFu); //414F2A5C
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A63u);eax=ebp.read()+0xFFFFFFE8u; //414F2A63
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A66u);m.stack_put(ebp.read()+0xFFFFFFECu,0x414F2750u); //414F2A66
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A6Du);ecx=abi.exception_chain_head(); //414F2A6D
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A74u);m.stack_put(ebp.read()+0xFFFFFFE8u,ecx.read()); //414F2A74
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A77u);abi.define_exception_chain_head(eax.read()); //414F2A77
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A7Du);eax=m.word(0x424AFD68u); //414F2A7D
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A82u);esi=m.word(eax.read()); //414F2A82
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A84u);flags=test_flags((esi.read())&(esi.read()),32); //414F2A84
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A86u);if(flags.zero){goto label_414F2AAC;} //414F2A86
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A88u);flags=sub_flags(esi.read(),0x3FFFFu,32); //414F2A88
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2A8Eu);if(!flags.carry&&!flags.zero){goto label_414F2AAC;}throw UnsupportedCandidateNativeAbiPath("Time selected local-pointer boundary"); //414F2A8E
label_414F2AAC:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2AACu);eax=m.word(0x424B03BCu); //414F2AAC
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2AB1u);ecx=m.word(0x42518540u); //414F2AB1
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2AB7u);edx=components.data.tls_array_word_for_fs2c_load(0x414F2AB7u); //414F2AB7
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2ABEu);ecx=m.word(edx.read()+ecx.read()*4u); //414F2ABE
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2AC1u);flags=sub_flags(eax.read(),m.word(ecx.read()+0x8u),32); //414F2AC1
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2AC7u);if(!flags.zero&&(flags.sign==flags.overflow)){throw UnsupportedCandidateNativeAbiPath("Time selected pointer/TLS boundary");} //414F2AC7
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2ACDu);eax=m.word(0x424B03D4u); //414F2ACD
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2AD2u);esi=m.word(eax.read()+esi.read()*1u); //414F2AD2
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2AD5u);flags=sub_flags(m.byte(0x42500974u),0x0u,8); //414F2AD5
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2ADCu);if(flags.zero){goto label_414F2C24;} //414F2ADC
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2AE2u);flags=sub_flags(m.byte(0x424B1C9Cu),0x0u,8); //414F2AE2
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2AE9u);if(!flags.zero){goto label_414F2C24;} //414F2AE9
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2AEFu);flags=sub_flags(m.word(0x42500660u),0x0u,32); //414F2AEF
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2AF6u);if(flags.zero||(flags.sign!=flags.overflow)){goto label_414F2C24;} //414F2AF6
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2AFCu);flags=sub_flags(m.byte(0x425009DCu),0x0u,8); //414F2AFC
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B03u);if(!flags.zero){goto label_414F2C24;} //414F2B03
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B09u);eax=m.stack_word(ebp.read()+0x8u); //414F2B09
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B0Cu);ecx=m.word(0x424F639Cu); //414F2B0C
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B12u);flags=sub_flags(m.byte(ecx.read()+0xC7Eu),0x1u,8); //414F2B12
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B19u);edx=0xC7Du; //414F2B19
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B1Eu);{const U left=edx.read(),right=0x0u ,carry=U(flags.carry);const U out=(left-right-carry);flags=borrow_flags(left,right,carry,32);edx=out;} //414F2B1E
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B21u);flags=sub_flags(m.byte(ecx.read()+edx.read()*1u),0x0u,8); //414F2B21
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B25u);if(flags.zero){goto label_414F2B59;} //414F2B25
label_414F2B27:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B27u);ecx=m.word(0x4223F428u); //414F2B27
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B2Du);ecx=m.word(ecx.read()+0x4D2Cu); //414F2B2D
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B33u);flags=sub_flags(m.word(0x425007F8u),ecx.read(),32); //414F2B33
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B39u);if(flags.zero){goto label_414F2B47;} //414F2B39
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B3Bu);flags=sub_flags(m.word(0x4223FE28u),ecx.read(),32); //414F2B3B
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B41u);if(flags.sign==flags.overflow){goto label_414F2C24;} //414F2B41
label_414F2B47:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B47u);m.stack_put(ebp.read()+0xFFFFFFF0u,0xFFFFFFFFu); //414F2B47
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B4Eu);abi.push_word(eax.read()); //414F2B4E
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B4Fu);{const auto child=abi.begin_call(0x414F2B4Fu,5);predicate_native(child,abi,common,components,operands);} //414F2B4F
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B54u);{const U left=esp.read(),right=0x4u;const U out=(left+right);flags=add_flags(left,right,32);esp=out;} //414F2B54
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B57u);goto label_414F2BD0; //414F2B57
label_414F2B59:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B59u);flags=sub_flags(m.byte(0x4223F42Cu),0x0u,8); //414F2B59
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B60u);if(!flags.zero){goto label_414F2B79;} //414F2B60
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B62u);edx=m.word(ecx.read()+0xB48u); //414F2B62
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B68u);edi=m.byte(edx.read()+0x18Cu); //414F2B68
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B6Fu);flags=sub_flags(m.word(edx.read()+edi.read()*4u+0x184u),0x2u,32); //414F2B6F
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B77u);if(!flags.zero){goto label_414F2BA5;} //414F2B77
label_414F2B79:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B79u);flags=sub_flags(m.byte(ecx.read()+0xB8Eu),0x1u,8); //414F2B79
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B80u);edx=0xB8Du; //414F2B80
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B85u);{const U left=edx.read(),right=0x0u ,carry=U(flags.carry);const U out=(left-right-carry);flags=borrow_flags(left,right,carry,32);edx=out;} //414F2B85
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B88u);flags=sub_flags(m.byte(ecx.read()+edx.read()*1u),0x0u,8); //414F2B88
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B8Cu);if(flags.zero){goto label_414F2BA5;} //414F2B8C
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B8Eu);ecx=m.word(ecx.read()+0xB48u); //414F2B8E
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B94u);edx=m.byte(ecx.read()+0x18Cu); //414F2B94
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2B9Bu);flags=sub_flags(m.word(ecx.read()+edx.read()*4u+0x184u),0x2u,32); //414F2B9B
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BA3u);if(flags.zero){goto label_414F2B27;} //414F2BA3
label_414F2BA5:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BA5u);m.stack_put(ebp.read()+0xFFFFFFF0u,0xFFFFFFFFu); //414F2BA5
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BACu);abi.push_word(eax.read()); //414F2BAC
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BADu);{const auto child=abi.begin_call(0x414F2BADu,5);predicate_native(child,abi,common,components,operands);} //414F2BAD
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BB2u);{const U left=esp.read(),right=0x4u;const U out=(left+right);flags=add_flags(left,right,32);esp=out;} //414F2BB2
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BB5u);ecx=m.word(0x424F639Cu); //414F2BB5
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BBBu);flags=sub_flags(m.byte(ecx.read()+0xC7Eu),0x1u,8); //414F2BBB
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BC2u);edx=0xC7Du; //414F2BC2
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BC7u);{const U left=edx.read(),right=0x0u ,carry=U(flags.carry);const U out=(left-right-carry);flags=borrow_flags(left,right,carry,32);edx=out;} //414F2BC7
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BCAu);flags=sub_flags(m.byte(ecx.read()+edx.read()*1u),0x0u,8); //414F2BCA
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BCEu);if(flags.zero){goto label_414F2C37;} //414F2BCE
label_414F2BD0:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BD0u);eax=m.word(0x42500660u); //414F2BD0
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BD5u);flags=sub_flags(m.word(0x4250580Cu),0x0u,32); //414F2BD5
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BDCu);if(flags.zero){goto label_414F2BFB;} //414F2BDC
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BDEu);ecx=m.word(0x42505808u); //414F2BDE
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BE4u);{const bool carry=flags.carry;const U left=ecx.read();const U out=left-1u;flags=sub_flags(left,1u);flags.carry=carry;ecx=out;} //414F2BE4
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BE5u);{const U left=ecx.read(),right=0xFu;const U out=(left&right);flags=test_flags(out,32);ecx=out;} //414F2BE5
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BE8u);ecx=m.word(ecx.read()*4u+0x42505810u); //414F2BE8
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BEFu);flags=test_flags((ecx.read())&(ecx.read()),32); //414F2BEF
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BF1u);edx=eax; //414F2BF1
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BF3u);if(!flags.zero&&(flags.sign==flags.overflow)){edx=ecx.read();} //414F2BF3
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BF6u);flags=sub_flags(eax.read(),ecx.read(),32); //414F2BF6
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BF8u);if(!flags.zero&&(flags.sign==flags.overflow)){eax=edx.read();} //414F2BF8
label_414F2BFB:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BFBu);flags=test_flags((eax.read())&(eax.read()),32); //414F2BFB
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BFDu);if(flags.zero||(flags.sign!=flags.overflow)){goto label_414F2C24;} //414F2BFD
label_414F2BFF:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2BFFu);ecx=m.word(0x4223F428u); //414F2BFF
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C05u);ecx=m.word(ecx.read()+0x4D30u); //414F2C05
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C0Bu);{const U left=eax.read(),right=ecx.read();const U out=(left+right);flags=add_flags(left,right,32);eax=out;} //414F2C0B
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C0Du);{const bool carry=flags.carry;const U left=eax.read();const U out=left+1u;flags=add_flags(left,1u);flags.carry=carry;eax=out;} //414F2C0D
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C0Eu);abi.push_word(eax.read()); //414F2C0E
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C0Fu);{const auto child=abi.begin_call(0x414F2C0Fu,5);tick_native(child,abi,common,components,operands);} //414F2C0F
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C14u);{const U left=esp.read(),right=0x4u;const U out=(left+right);flags=add_flags(left,right,32);esp=out;} //414F2C14
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C17u);esi=eax; //414F2C17
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C19u);eax=m.word(0x4223F428u); //414F2C19
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C1Eu);{const U left=esi.read(),right=m.word(eax.read()+0x4D30u);const U out=(left+right);flags=add_flags(left,right,32);esi=out;} //414F2C1E
label_414F2C24:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C24u);eax=m.stack_word(ebp.read()+0xFFFFFFE8u); //414F2C24
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C27u);abi.define_exception_chain_head(eax.read()); //414F2C27
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C2Du);eax=esi; //414F2C2D
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C2Fu);{const U left=esp.read(),right=0x14u;const U out=(left+right);flags=add_flags(left,right,32);esp=out;} //414F2C2F
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C32u);esi=abi.pop_word(); //414F2C32
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C33u);edi=abi.pop_word(); //414F2C33
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C34u);ebx=abi.pop_word(); //414F2C34
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C35u);ebp=abi.pop_word(); //414F2C35
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C36u);abi.return_from_closed(call.return_eip,0);return; //414F2C36
label_414F2C37:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C37u);ecx=m.word(0x425057F4u); //414F2C37
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C3Du);flags=test_flags((ecx.read())&(ecx.read()),32); //414F2C3D
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C3Fu);edx.write_masked(0xFFu,(U(flags.zero||(flags.sign!=flags.overflow)))); //414F2C3F
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C42u);{const U left=eax.read_masked(0xFFu),right=0x1u;const U out=(left^right);flags=test_flags(out,8);eax.write_masked(0xFFu,(out));} //414F2C42
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C44u);{const U left=eax.read_masked(0xFFu),right=edx.read_masked(0xFFu);const U out=(left|right);flags=test_flags(out,8);eax.write_masked(0xFFu,(out));} //414F2C44
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C46u);if(!flags.zero){goto label_414F2C24;} //414F2C46
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C48u);eax=m.word(0x42500660u); //414F2C48
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C4Du);flags=sub_flags(ecx.read(),eax.read(),32); //414F2C4D
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C4Fu);if(flags.sign!=flags.overflow){eax=ecx.read();} //414F2C4F
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C52u);flags=test_flags((eax.read())&(eax.read()),32); //414F2C52
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C54u);if(!flags.zero&&(flags.sign==flags.overflow)){goto label_414F2BFF;} //414F2C54
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2C56u);goto label_414F2C24; //414F2C56
}
void time_native(const Boundary& call,Abi& abi,Common& common,Components& components,Operands& operands){
    entered(call,abi);Memory m(abi);(void)common;(void)components;(void)operands;
    [[maybe_unused]] auto& eax=abi.reg(Register::Eax);
    [[maybe_unused]] auto& ebx=abi.reg(Register::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Register::Ecx);
    [[maybe_unused]] auto& edx=abi.reg(Register::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Register::Esi);
    [[maybe_unused]] auto& edi=abi.reg(Register::Edi);
    [[maybe_unused]] auto& ebp=abi.reg(Register::Ebp);
    [[maybe_unused]] auto& esp=abi.reg(Register::Esp);
    [[maybe_unused]] Flags flags{};[[maybe_unused]] U returned32{};[[maybe_unused]] U captured_table{};[[maybe_unused]] F xmm0{},xmm1{};
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2D80u);abi.push_word(ebp.read()); //414F2D80
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2D81u);ebp=esp; //414F2D81
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2D83u);abi.push_word(ebx.read()); //414F2D83
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2D84u);abi.push_word(edi.read()); //414F2D84
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2D85u);abi.push_word(esi.read()); //414F2D85
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2D86u);{const U left=esp.read(),right=0x14u;const U out=(left-right);flags=sub_flags(left,right,32);esp=out;} //414F2D86
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2D89u);m.stack_put(ebp.read()+0xFFFFFFE4u,esp.read()); //414F2D89
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2D8Cu);m.stack_put(ebp.read()+0xFFFFFFF0u,0xFFFFFFFFu); //414F2D8C
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2D93u);eax=ebp.read()+0xFFFFFFE8u; //414F2D93
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2D96u);m.stack_put(ebp.read()+0xFFFFFFECu,0x414E1800u); //414F2D96
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2D9Du);ecx=abi.exception_chain_head(); //414F2D9D
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2DA4u);m.stack_put(ebp.read()+0xFFFFFFE8u,ecx.read()); //414F2DA4
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2DA7u);abi.define_exception_chain_head(eax.read()); //414F2DA7
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2DADu);eax=m.word(0x424AFD68u); //414F2DAD
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2DB2u);esi=m.word(eax.read()); //414F2DB2
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2DB4u);flags=test_flags((esi.read())&(esi.read()),32); //414F2DB4
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2DB6u);if(flags.zero){goto label_414F2DF5;} //414F2DB6
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2DB8u);flags=sub_flags(esi.read(),0x3FFFFu,32); //414F2DB8
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2DBEu);if(!flags.carry&&!flags.zero){goto label_414F2DF5;}throw UnsupportedCandidateNativeAbiPath("Time selected local-pointer boundary"); //414F2DBE
label_414F2DF5:;
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2DF5u);eax=m.word(0x424FD7A8u); //414F2DF5
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2DFAu);ecx=m.word(0x42518540u); //414F2DFA
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E00u);edx=components.data.tls_array_word_for_fs2c_load(0x414F2E00u); //414F2E00
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E07u);ecx=m.word(edx.read()+ecx.read()*4u); //414F2E07
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E0Au);flags=sub_flags(eax.read(),m.word(ecx.read()+0x8u),32); //414F2E0A
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E10u);if(!flags.zero&&(flags.sign==flags.overflow)){throw UnsupportedCandidateNativeAbiPath("Time selected pointer/TLS boundary");} //414F2E10
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E12u);{const U left=esi.read(),right=m.word(0x424B0020u);const U out=(left+right);flags=add_flags(left,right,32);esi=out;} //414F2E12
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E18u);m.stack_put(ebp.read()+0xFFFFFFF0u,0xFFFFFFFFu); //414F2E18
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E1Fu);ecx=esi; //414F2E1F
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E21u);{const U parent=esp.read();const auto child=abi.begin_call(0x414F2E21u,5);query_candidate_entity_handle_with_abi_baseline_ordinary(child,parent,abi,common,components.generator,operands);} //414F2E21
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E26u);{const U left=esp.read(),right=0x4u;const U out=(left-right);flags=sub_flags(left,right,32);esp=out;} //414F2E26
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E29u);abi.push_word(eax.read()); //414F2E29
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E2Au);{const auto child=abi.begin_call(0x414F2E2Au,5);controller_native(child,abi,common,components,operands);} //414F2E2A
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E2Fu);{const U left=esp.read(),right=0x8u;const U out=(left+right);flags=add_flags(left,right,32);esp=out;} //414F2E2F
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E32u);ecx=m.stack_word(ebp.read()+0xFFFFFFE8u); //414F2E32
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E35u);abi.define_exception_chain_head(ecx.read()); //414F2E35
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E3Cu);{const U left=esp.read(),right=0x14u;const U out=(left+right);flags=add_flags(left,right,32);esp=out;} //414F2E3C
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E3Fu);esi=abi.pop_word(); //414F2E3F
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E40u);edi=abi.pop_word(); //414F2E40
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E41u);ebx=abi.pop_word(); //414F2E41
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E42u);ebp=abi.pop_word(); //414F2E42
    FC_HISTORY_TIME_SOURCE_TRACE(0x414F2E43u);abi.return_from_closed(call.return_eip,0);return; //414F2E43
}
} // namespace
void candidate_history_time_with_abi_baseline_ordinary(const Boundary& call,Abi& abi,Common& common,Components& components,Operands& operands){time_native(call,abi,common,components,operands);}
} // namespace fc
