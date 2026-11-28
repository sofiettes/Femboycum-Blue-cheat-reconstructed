#include "fc/candidate_preparation_native.hpp"
#include "fc/candidate_preparation.hpp"
#include "fc/candidate_history_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_native_leaf.hpp"
#include "fc/candidate_native_cookie.hpp"
#include "fc/candidate_primitive_bank_native.hpp"
#include "fc/point_scale_native.hpp"
#include <array>
#include <bit>
#include <cstring>
#include <emmintrin.h>
#ifndef FC_PREPARATION_NATIVE_SOURCE_TRACE
#define FC_PREPARATION_NATIVE_SOURCE_TRACE(va) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using F=__m128;using Abi=CandidateNativeAbiState;
using Reg=CandidateNativeRegister;
struct Flags {bool carry{},zero{},sign{},overflow{};};
[[maybe_unused]] Flags subtract_flags(U left,U right,U borrow=0,unsigned width=32) noexcept {
    const U mask=width==8?0xFFu:0xFFFFFFFFu,top=width==8?0x80u:0x80000000u;
    left&=mask;right&=mask;const U result=(left-right-borrow)&mask;
    return{std::uint64_t(left)<std::uint64_t(right)+borrow,result==0,(result&top)!=0,((left^right)&(left^result)&top)!=0};
}
[[maybe_unused]] Flags test_flags(U value,unsigned width=32) noexcept {
    const U mask=width==8?0xFFu:0xFFFFFFFFu,top=width==8?0x80u:0x80000000u;
    value&=mask;return{false,value==0,(value&top)!=0,false};
}
[[maybe_unused]] U shifted_right(U value,U amount,Flags& flags,unsigned width=32) noexcept {
    const U mask=width==8?0xFFu:0xFFFFFFFFu;value&=mask;amount&=31u;
    if(amount==0)return value;const U result=amount>=width?0u:value>>amount;
    const bool carry=amount>width?false:((value>>(amount-1u))&1u)!=0;
    flags=test_flags(result,width);flags.carry=carry;flags.overflow=amount==1u&&((value>>(width-1u))&1u)!=0;return result;
}
[[maybe_unused]] U shifted_left(U value,U amount,Flags& flags) noexcept {
    amount&=31u;if(amount==0)return value;const U result=value<<amount;
    const bool carry=((value>>(32u-amount))&1u)!=0;flags=test_flags(result);flags.carry=carry;flags.overflow=amount==1u&&(((result>>31)!=0)!=carry);return result;
}
[[maybe_unused]] U double_shift_left(U left,U right,U amount) noexcept {
    amount&=31u;return amount==0?left:(left<<amount)|(right>>(32u-amount));
}
[[maybe_unused]] U low_byte(const CandidateNativeDeferredWord& value){return value.read_masked(0xFFu);}
[[maybe_unused]] U high_byte(const CandidateNativeDeferredWord& value){return value.read_masked(0xFF00u)>>8;}
[[maybe_unused]] void set_low_byte(CandidateNativeDeferredWord& value,U byte){value.write_masked(0xFFu,byte);}
[[maybe_unused]] void set_high_byte(CandidateNativeDeferredWord& value,U byte){value.write_masked(0xFF00u,byte<<8);}
[[maybe_unused]] std::int32_t si(U value) noexcept {return std::bit_cast<std::int32_t>(value);}
[[maybe_unused]] U raw(std::int32_t value) noexcept {return std::bit_cast<U>(value);}
[[maybe_unused]] F scalar(U value) noexcept {return _mm_castsi128_ps(_mm_cvtsi32_si128(si(value)));}
[[maybe_unused]] F quad(U a,U b,U c,U d) noexcept {return _mm_castsi128_ps(_mm_setr_epi32(si(a),si(b),si(c),si(d)));}
[[maybe_unused]] U low(F value) noexcept {return raw(_mm_cvtsi128_si32(_mm_castps_si128(value)));}
[[maybe_unused]] std::uint64_t low64(F value) noexcept {const auto v=std::bit_cast<std::array<U,4>>(value);return v[0]|std::uint64_t(v[1])<<32;}
[[maybe_unused]] F wide(std::uint64_t value) noexcept {return quad(static_cast<U>(value),static_cast<U>(value>>32),0,0);}
[[maybe_unused]] bool above(F a,F b) noexcept {return (_mm_movemask_ps(_mm_cmpgt_ss(a,b))&1)!=0;}
[[maybe_unused]] bool ge(F a,F b) noexcept {return (_mm_movemask_ps(_mm_cmpge_ss(a,b))&1)!=0;}
[[maybe_unused]] bool le(F a,F b) noexcept {return (_mm_movemask_ps(_mm_or_ps(_mm_cmple_ss(a,b),_mm_cmpunord_ss(a,b)))&1)!=0;}
[[maybe_unused]] bool equal_flags(F a,F b) noexcept {return (_mm_movemask_ps(_mm_or_ps(_mm_cmpeq_ss(a,b),_mm_cmpunord_ss(a,b)))&1)!=0;}
[[maybe_unused]] bool above64(F a,F b) noexcept {return (_mm_movemask_pd(_mm_cmpgt_sd(_mm_castps_pd(a),_mm_castps_pd(b)))&1)!=0;}
[[maybe_unused]] bool le64(F a,F b) noexcept {return (_mm_movemask_pd(_mm_or_pd(_mm_cmple_sd(_mm_castps_pd(a),_mm_castps_pd(b)),_mm_cmpunord_sd(_mm_castps_pd(a),_mm_castps_pd(b))))&1)!=0;}
class Memory {
    Abi& abi_;
    std::span<const std::uint8_t> bytes(U a,U n,bool stack){auto view=stack?abi_.read_stack_bytes(a,n):storage.read_bytes(a,n);if(view.size()!=n)throw UnsupportedCandidatePreparationPath("native preparation read extent");return view;}
    void write(U a,std::span<const std::uint8_t> value,bool stack){if(stack)abi_.write_stack_bytes(a,value);else storage.write_bytes(a,value);}
    U integer(U a,U n,bool stack){const auto v=bytes(a,n,stack);U x{};for(U i=0;i<n;++i)x|=U(v[i])<<(i*8u);return x;}
    void integer_put(U a,U x,U n,bool stack){std::array<std::uint8_t,4> b{};for(U i=0;i<n;++i)b[i]=static_cast<std::uint8_t>(x>>(i*8u));write(a,std::span(b).first(n),stack);}
    F pair_load(U a,bool stack){const auto v=bytes(a,8,stack);std::uint64_t x;std::memcpy(&x,v.data(),8);return wide(x);}
    F vector_load(U a,bool aligned,bool stack){if(aligned&&(a&15u))throw UnsupportedCandidatePreparationPath("unaligned native vector load");const auto v=bytes(a,16,stack);F x;std::memcpy(&x,v.data(),16);return x;}
    void pair_put(U a,std::uint64_t x,bool stack){const auto b=std::bit_cast<std::array<std::uint8_t,8>>(x);write(a,b,stack);}
    void vector_put(U a,F x,bool aligned,bool stack){if(aligned&&(a&15u))throw UnsupportedCandidatePreparationPath("unaligned native vector store");const auto b=std::bit_cast<std::array<std::uint8_t,16>>(x);write(a,b,stack);}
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
Flags add_flags(U left,U right,unsigned width=32) noexcept {
    const U mask=width==8?0xFFu:0xFFFFFFFFu,top=width==8?0x80u:0x80000000u;
    left&=mask;right&=mask;const U result=(left+right)&mask;
    return{std::uint64_t(left)+right>mask,result==0,(result&top)!=0,((~(left^right))&(left^result)&top)!=0};
}
[[maybe_unused]] U rotate_word(U word,U count,bool left,Flags& flags) noexcept {
    count&=31u;if(!count)return word;
    const U result=left?std::rotl(word,int(count)):std::rotr(word,int(count));
    flags.carry=left?(result&1u)!=0:(result>>31)!=0;
    if(count==1)flags.overflow=left?((result>>31)!=U(flags.carry)):(((result>>31)^((result>>30)&1u))!=0);
    return result;
}
} // namespace
void prepare_candidate_primitive_banks_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,Abi& abi,
    CandidateEntryCollectionEffects& common,CandidatePrimitivePreparationNativeComponents& components,WrapperInstructionOperands& operands){
    (void)abi.primitive_context(call);
    if(abi.reg(Reg::Esp).read()!=call.entry_esp)throw UnsupportedCandidatePreparationPath("native preparation ESP differs from issued CALL");
    Memory m(abi);Flags flags{};F xmm0{};[[maybe_unused]] U scale_fstp{};
    [[maybe_unused]] auto& eax=abi.reg(Reg::Eax);
    [[maybe_unused]] auto& ebp=abi.reg(Reg::Ebp);
    [[maybe_unused]] auto& ebx=abi.reg(Reg::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Reg::Ecx);
    [[maybe_unused]] auto& edi=abi.reg(Reg::Edi);
    [[maybe_unused]] auto& edx=abi.reg(Reg::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Reg::Esi);
    [[maybe_unused]] auto& esp=abi.reg(Reg::Esp);
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BCF0u);abi.push_word(ebp); //4148BCF0
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BCF1u);ebp=esp; //4148BCF1
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BCF3u);abi.push_word(ebx); //4148BCF3
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BCF4u);abi.push_word(edi); //4148BCF4
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BCF5u);abi.push_word(esi); //4148BCF5
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BCF6u);{const U left=esp,right=0xFFFFFFF0u;const U result=left&right;flags=test_flags(result,32);esp=result;} //4148BCF6
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BCF9u);{const U left=esp,right=0xE0u;const U result=left-right;flags=subtract_flags(left,right,0,32);esp=result;} //4148BCF9
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BCFFu);esi=esp; //4148BCFF
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD01u);m.stack_put(esi+0xc8,ebp); //4148BD01
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD07u);m.stack_put(esi+0xcc,esp); //4148BD07
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD0Du);m.stack_put(esi+0xd8,0xFFFFFFFFu); //4148BD0D
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD17u);eax=(esi+0xd0); //4148BD17
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD1Du);m.stack_put(esi+0xd4,0x414741D0u); //4148BD1D
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD27u);edx=abi.exception_chain_head(); //4148BD27
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD2Eu);m.stack_put(esi+0xd0,edx); //4148BD2E
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD34u);abi.define_exception_chain_head(eax); //4148BD34
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD3Au);m.stack_put(esi+0x28,ecx); //4148BD3A
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD3Du);ebx=m.word(ecx+0x4c); //4148BD3D
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD40u);{const U left=ebx,right=0x41u;flags=subtract_flags(left,right,0,32);} //4148BD40
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD43u);if(!(flags.carry))throw UnsupportedCandidatePreparationPath("native first selected index or initialized epoch boundary");goto label_4148BD57; //4148BD43
label_4148BD57:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD57u);edi=m.stack_word(esi+0x28); //4148BD57
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD5Au);ecx=m.word(edi); //4148BD5A
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD5Cu);{const auto child=abi.begin_call(0x4148BD5Cu,5);scale_fstp=point_scale_fstp32_with_abi_ordinary(child,abi,components.scale_data);} //4148BD5C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD61u);m.stack_put(esi+0x8c,scale_fstp); //4148BD61
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD67u);xmm0=m.stack_s(esi+0x8c); //4148BD67
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD6Fu);m.stack_put(esi+0x88,low(xmm0)); //4148BD6F
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD77u);eax=m.word(edi+4); //4148BD77
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD7Au);ecx=m.word(eax+8); //4148BD7A
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD7Du);m.stack_put(esi+0xb8,ecx); //4148BD7D
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD83u);xmm0=m.p(eax); //4148BD83
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD87u);m.stack_put64(esi+0xb0,low64(xmm0)); //4148BD87
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD8Fu);eax=m.word(0x424b03a8); //4148BD8F
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD94u);ecx=m.word(0x42518540); //4148BD94
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BD9Au);edx=components.history.data.tls_array_word_for_fs2c_load(0x4148BD9Au); //4148BD9A
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDA1u);ecx=m.word(edx+ecx*4); //4148BDA1
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDA4u);{const U left=eax,right=m.word(ecx+8);flags=subtract_flags(left,right,0,32);} //4148BDA4
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDAAu);if(!flags.zero&&(flags.sign==flags.overflow))throw UnsupportedCandidatePreparationPath("native first selected index or initialized epoch boundary"); //4148BDAA
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDB0u);{const U left=m.word(0x424f4ae8),right=0x0u;flags=subtract_flags(left,right,0,32);} //4148BDB0
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDB7u);if(!flags.zero)goto label_4148C0D8; //4148BDB7
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDBDu);m.stack_put(esi+4,0x57013D07u); //4148BDBD
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDC4u);m.stack_put(esi,0x28EA046Au); //4148BDC4
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDCAu);eax=m.stack_word(esi); //4148BDCA
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDCCu);ecx=m.stack_word(esi+4); //4148BDCC
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDCFu);m.stack_put(esi+0x94,ecx); //4148BDCF
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDD5u);m.stack_put(esi+0x90,eax); //4148BDD5
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDDBu);m.stack_put(esi+4,0x6AD0CFDu); //4148BDDB
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDE2u);m.stack_put(esi,0x287C29EDu); //4148BDE2
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDE8u);eax=m.stack_word(esi); //4148BDE8
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDEAu);ecx=m.stack_word(esi+4); //4148BDEA
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDEDu);m.stack_put(esi+0x9c,ecx); //4148BDED
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDF3u);m.stack_put(esi+0x98,eax); //4148BDF3
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BDF9u);m.stack_put(esi+4,0x680FAB6Cu); //4148BDF9
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE00u);m.stack_put(esi,0x710512E7u); //4148BE00
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE06u);eax=m.stack_word(esi); //4148BE06
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE08u);ecx=m.stack_word(esi+4); //4148BE08
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE0Bu);m.stack_put(esi+0xa4,ecx); //4148BE0B
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE11u);m.stack_put(esi+0xa0,eax); //4148BE11
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE17u);m.stack_put(esi+4,0xDE62C9CDu); //4148BE17
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE1Eu);m.stack_put(esi,0x70D25146u); //4148BE1E
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE24u);eax=m.stack_word(esi); //4148BE24
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE26u);ecx=m.stack_word(esi+4); //4148BE26
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE29u);m.stack_put(esi+0xac,ecx); //4148BE29
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE2Fu);m.stack_put(esi+0xa8,eax); //4148BE2F
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE35u);m.stack_put(esi+4,0x23695A6Eu); //4148BE35
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE3Cu);m.stack_put(esi,0x64825B07u); //4148BE3C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE42u);eax=m.stack_word(esi); //4148BE42
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE44u);ecx=m.stack_word(esi+4); //4148BE44
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE47u);m.stack_put(esi+4,ecx); //4148BE47
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE4Au);m.stack_put(esi,eax); //4148BE4A
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE4Cu);m.stack_put(esi+0x64,0x6FCA658Fu); //4148BE4C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE53u);m.stack_put(esi+0x60,0x671B4784u); //4148BE53
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE5Au);eax=m.stack_word(esi+0x60); //4148BE5A
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE5Du);ecx=m.stack_word(esi+0x64); //4148BE5D
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE60u);m.stack_put(esi+0xc,ecx); //4148BE60
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE63u);m.stack_put(esi+8,eax); //4148BE63
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE66u);m.stack_put(esi+0x64,0x680FAB6Cu); //4148BE66
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE6Du);m.stack_put(esi+0x60,0x71051289u); //4148BE6D
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE74u);eax=m.stack_word(esi+0x60); //4148BE74
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE77u);ecx=m.stack_word(esi+0x64); //4148BE77
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE7Au);m.stack_put(esi+0x14,ecx); //4148BE7A
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE7Du);m.stack_put(esi+0x10,eax); //4148BE7D
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE80u);m.stack_put(esi+0x64,0xDE62C9CDu); //4148BE80
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE87u);m.stack_put(esi+0x60,0x70D25146u); //4148BE87
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE8Eu);eax=m.stack_word(esi+0x60); //4148BE8E
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE91u);ecx=m.stack_word(esi+0x64); //4148BE91
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE94u);m.stack_put(esi+0x1c,ecx); //4148BE94
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE97u);m.stack_put(esi+0x18,eax); //4148BE97
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE9Au);eax=esi; //4148BE9A
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE9Cu);m.stack_put(esi+0x60,eax); //4148BE9C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BE9Fu);m.stack_put(esi+0x64,0x0u); //4148BE9F
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEA6u);ecx=m.stack_word(esi+0x60); //4148BEA6
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEA9u);edx=m.stack_word(esi+0x64); //4148BEA9
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEACu);xmm0=m.stack_f(esi+0x90,true); //4148BEAC
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEB3u);xmm0=_mm_xor_ps(xmm0,m.stack_f(ecx,true)); //4148BEB3
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEB6u);m.stack_putf(esi+0x90,xmm0,true); //4148BEB6
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEBDu);xmm0=m.stack_f(esi+0xa0,true); //4148BEBD
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEC4u);xmm0=_mm_xor_ps(xmm0,m.stack_f(ecx+0x10,true)); //4148BEC4
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEC8u);m.stack_putf(esi+0xa0,xmm0,true); //4148BEC8
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BECFu);m.stack_put(esi+4,0x620C290Fu); //4148BECF
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BED6u);m.stack_put(esi,0x26DD0F43u); //4148BED6
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEDCu);ecx=m.stack_word(esi); //4148BEDC
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEDEu);edx=m.stack_word(esi+4); //4148BEDE
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEE1u);m.stack_put(esi+0x64,edx); //4148BEE1
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEE4u);m.stack_put(esi+0x60,ecx); //4148BEE4
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEE7u);m.stack_put(esi+4,0x8A40CFBu); //4148BEE7
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEEEu);m.stack_put(esi,0x6762EEAu); //4148BEEE
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEF4u);ecx=m.stack_word(esi); //4148BEF4
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEF6u);edx=m.stack_word(esi+4); //4148BEF6
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEF9u);m.stack_put(esi+0x6c,edx); //4148BEF9
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEFCu);m.stack_put(esi+0x68,ecx); //4148BEFC
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BEFFu);m.stack_put(esi+4,0x680FAB6Cu); //4148BEFF
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF06u);m.stack_put(esi,0x71051289u); //4148BF06
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF0Cu);ecx=m.stack_word(esi); //4148BF0C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF0Eu);edx=m.stack_word(esi+4); //4148BF0E
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF11u);m.stack_put(esi+0x74,edx); //4148BF11
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF14u);m.stack_put(esi+0x70,ecx); //4148BF14
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF17u);m.stack_put(esi+4,0xDE62C9CDu); //4148BF17
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF1Eu);m.stack_put(esi,0x70D25146u); //4148BF1E
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF24u);ecx=m.stack_word(esi); //4148BF24
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF26u);edx=m.stack_word(esi+4); //4148BF26
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF29u);m.stack_put(esi+0x7c,edx); //4148BF29
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF2Cu);m.stack_put(esi+0x78,ecx); //4148BF2C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF2Fu);m.stack_put(esi+4,0x23695A6Eu); //4148BF2F
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF36u);m.stack_put(esi,0x64825B07u); //4148BF36
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF3Cu);ecx=m.stack_word(esi); //4148BF3C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF3Eu);edx=m.stack_word(esi+4); //4148BF3E
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF41u);m.stack_put(esi+4,edx); //4148BF41
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF44u);m.stack_put(esi,ecx); //4148BF44
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF46u);m.stack_put(esi+0x34,0x6FCA658Fu); //4148BF46
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF4Du);m.stack_put(esi+0x30,0x671B4784u); //4148BF4D
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF54u);ecx=m.stack_word(esi+0x30); //4148BF54
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF57u);edx=m.stack_word(esi+0x34); //4148BF57
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF5Au);m.stack_put(esi+0xc,edx); //4148BF5A
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF5Du);m.stack_put(esi+8,ecx); //4148BF5D
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF60u);m.stack_put(esi+0x34,0x680FAB6Cu); //4148BF60
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF67u);m.stack_put(esi+0x30,0x71051289u); //4148BF67
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF6Eu);ecx=m.stack_word(esi+0x30); //4148BF6E
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF71u);edx=m.stack_word(esi+0x34); //4148BF71
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF74u);m.stack_put(esi+0x14,edx); //4148BF74
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF77u);m.stack_put(esi+0x10,ecx); //4148BF77
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF7Au);m.stack_put(esi+0x34,0xDE62C9CDu); //4148BF7A
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF81u);m.stack_put(esi+0x30,0x70D25146u); //4148BF81
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF88u);ecx=m.stack_word(esi+0x30); //4148BF88
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF8Bu);edx=m.stack_word(esi+0x34); //4148BF8B
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF8Eu);m.stack_put(esi+0x1c,edx); //4148BF8E
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF91u);m.stack_put(esi+0x18,ecx); //4148BF91
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF94u);m.stack_put(esi+0x30,eax); //4148BF94
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF97u);m.stack_put(esi+0x34,0x0u); //4148BF97
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BF9Eu);ecx=m.stack_word(esi+0x30); //4148BF9E
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFA1u);edx=m.stack_word(esi+0x34); //4148BFA1
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFA4u);xmm0=m.stack_f(esi+0x60,true); //4148BFA4
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFA8u);xmm0=_mm_xor_ps(xmm0,m.stack_f(ecx,true)); //4148BFA8
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFABu);m.stack_putf(esi+0x60,xmm0,true); //4148BFAB
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFAFu);xmm0=m.stack_f(esi+0x70,true); //4148BFAF
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFB3u);xmm0=_mm_xor_ps(xmm0,m.stack_f(ecx+0x10,true)); //4148BFB3
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFB7u);m.stack_putf(esi+0x70,xmm0,true); //4148BFB7
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFBBu);m.stack_put(esi+4,0x4A0D2F1Au); //4148BFBB
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFC2u);m.stack_put(esi,0x37F2046Au); //4148BFC2
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFC8u);ecx=m.stack_word(esi); //4148BFC8
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFCAu);edx=m.stack_word(esi+4); //4148BFCA
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFCDu);m.stack_put(esi+0x34,edx); //4148BFCD
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFD0u);m.stack_put(esi+0x30,ecx); //4148BFD0
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFD3u);m.stack_put(esi+4,0x6FCA658Fu); //4148BFD3
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFDAu);m.stack_put(esi,0x157F0FEBu); //4148BFDA
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFE0u);ecx=m.stack_word(esi); //4148BFE0
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFE2u);edx=m.stack_word(esi+4); //4148BFE2
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFE5u);m.stack_put(esi+0x3c,edx); //4148BFE5
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFE8u);m.stack_put(esi+0x38,ecx); //4148BFE8
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFEBu);m.stack_put(esi+4,0x23695A6Eu); //4148BFEB
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFF2u);m.stack_put(esi,0x64825B07u); //4148BFF2
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFF8u);ecx=m.stack_word(esi); //4148BFF8
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFFAu);edx=m.stack_word(esi+4); //4148BFFA
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148BFFDu);m.stack_put(esi+4,edx); //4148BFFD
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C000u);m.stack_put(esi,ecx); //4148C000
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C002u);m.stack_put(esi+0x54,0x6FCA658Fu); //4148C002
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C009u);m.stack_put(esi+0x50,0x671B4784u); //4148C009
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C010u);ecx=m.stack_word(esi+0x50); //4148C010
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C013u);edx=m.stack_word(esi+0x54); //4148C013
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C016u);m.stack_put(esi+0xc,edx); //4148C016
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C019u);m.stack_put(esi+8,ecx); //4148C019
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C01Cu);m.stack_put(esi+0x50,eax); //4148C01C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C01Fu);m.stack_put(esi+0x54,0x0u); //4148C01F
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C026u);ecx=m.stack_word(esi+0x50); //4148C026
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C029u);edx=m.stack_word(esi+0x54); //4148C029
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C02Cu);xmm0=m.stack_f(esi+0x30,true); //4148C02C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C030u);xmm0=_mm_xor_ps(xmm0,m.stack_f(ecx,true)); //4148C030
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C033u);m.stack_putf(esi+0x30,xmm0,true); //4148C033
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C037u);m.stack_put(esi+4,0x504C7A1Du); //4148C037
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C03Eu);m.stack_put(esi,0x41A22822u); //4148C03E
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C044u);ecx=m.stack_word(esi); //4148C044
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C046u);edx=m.stack_word(esi+4); //4148C046
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C049u);m.stack_put(esi+0x54,edx); //4148C049
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C04Cu);m.stack_put(esi+0x50,ecx); //4148C04C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C04Fu);m.stack_put(esi+4,0x6FCA6FBFu); //4148C04F
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C056u);m.stack_put(esi,0x47682EA4u); //4148C056
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C05Cu);ecx=m.stack_word(esi); //4148C05C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C05Eu);edx=m.stack_word(esi+4); //4148C05E
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C061u);m.stack_put(esi+0x5c,edx); //4148C061
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C064u);m.stack_put(esi+0x58,ecx); //4148C064
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C067u);m.stack_put(esi+4,0x23695A6Eu); //4148C067
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C06Eu);m.stack_put(esi,0x64825B07u); //4148C06E
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C074u);ecx=m.stack_word(esi); //4148C074
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C076u);edx=m.stack_word(esi+4); //4148C076
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C079u);m.stack_put(esi+4,edx); //4148C079
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C07Cu);m.stack_put(esi,ecx); //4148C07C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C07Eu);m.stack_put(esi+0x4c,0x6FCA658Fu); //4148C07E
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C085u);m.stack_put(esi+0x48,0x671B4784u); //4148C085
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C08Cu);ecx=m.stack_word(esi+0x48); //4148C08C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C08Fu);edx=m.stack_word(esi+0x4c); //4148C08F
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C092u);m.stack_put(esi+0xc,edx); //4148C092
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C095u);m.stack_put(esi+8,ecx); //4148C095
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C098u);m.stack_put(esi+0x48,eax); //4148C098
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C09Bu);m.stack_put(esi+0x4c,0x0u); //4148C09B
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0A2u);eax=m.stack_word(esi+0x48); //4148C0A2
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0A5u);ecx=m.stack_word(esi+0x4c); //4148C0A5
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0A8u);xmm0=m.stack_f(esi+0x50,true); //4148C0A8
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0ACu);xmm0=_mm_xor_ps(xmm0,m.stack_f(eax,true)); //4148C0AC
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0AFu);m.stack_putf(esi+0x50,xmm0,true); //4148C0AF
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0B3u);m.stack_put(esi+0xd8,0xFFFFFFFFu); //4148C0B3
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0BDu);eax=(esi+0x90); //4148C0BD
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0C3u);ecx=(esi+0x60); //4148C0C3
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0C6u);edx=(esi+0x30); //4148C0C6
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0C9u);edi=(esi+0x50); //4148C0C9
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0CCu);abi.push_word(eax); //4148C0CC
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0CDu);abi.push_word(ecx); //4148C0CD
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0CEu);abi.push_word(edx); //4148C0CE
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0CFu);abi.push_word(edi); //4148C0CF
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0D0u);{const auto child=abi.begin_call(0x4148C0D0u,5);try{const CandidateNativePrimitiveEntry entry(child,abi);components.history.state.format_41bc0660_with_native_entry(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //4148C0D0
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0D5u);{const U left=esp,right=0x10u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //4148C0D5
label_4148C0D8:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0D8u);eax=m.word(0x424f46dc); //4148C0D8
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0DDu);ecx=m.word(0x42518540); //4148C0DD
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0E3u);edx=components.history.data.tls_array_word_for_fs2c_load(0x4148C0E3u); //4148C0E3
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0EAu);ecx=m.word(edx+ecx*4); //4148C0EA
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0EDu);{const U left=eax,right=m.word(ecx+8);flags=subtract_flags(left,right,0,32);} //4148C0ED
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0F3u);if(!flags.zero&&(flags.sign==flags.overflow))throw UnsupportedCandidatePreparationPath("native first selected index or initialized epoch boundary"); //4148C0F3
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0F9u);eax=(ebx+ebx*8); //4148C0F9
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C0FCu);eax=(eax*8+0x424b34f0); //4148C0FC
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C103u);m.stack_put(esi+0x84,eax); //4148C103
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C109u);edi=m.stack_word(esi+0x28); //4148C109
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C10Cu);ecx=m.word(edi+4); //4148C10C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C10Fu);m.stack_put_byte(esi+0xc4,0x0u); //4148C10F
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C116u);m.stack_put(esi+0xd8,0xFFFFFFFFu); //4148C116
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C120u);{const U left=esp,right=0x8u;const U result=left-right;flags=subtract_flags(left,right,0,32);esp=result;} //4148C120
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C123u);xmm0=m.stack_p(esi+0xc0); //4148C123
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C12Bu);m.stack_put64(esp,low64(xmm0)); //4148C12B
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C130u);{const auto child=abi.begin_call(0x4148C130u,5);prepare_candidate_history_entry_with_abi_baseline_ordinary(child,abi,common,components.history,operands);} //4148C130
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C135u);ebx=(edi+0xf8); //4148C135
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C13Bu);flags=test_flags(0,32);edi=0u; //4148C13B
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C13Du);goto label_4148C1AE; //4148C13D
label_4148C13F:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C13Fu);eax=m.stack_word(esi+0x28); //4148C13F
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C142u);ecx=m.word(eax+4); //4148C142
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C145u);m.stack_put(esi+0xd8,0xFFFFFFFFu); //4148C145
label_4148C14F:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C14Fu);flags=test_flags(0,32);eax=0u; //4148C14F
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C151u);{const U left=edi,right=0x4u;flags=subtract_flags(left,right,0,32);} //4148C151
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C154u);eax.write_masked(0xFFu,(U(flags.zero))<<0); //4148C154
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C157u);edx=edi; //4148C157
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C159u);m.stack_put(esi+0x2c,ebx); //4148C159
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C15Cu);ebx=0x0u; //4148C15C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C161u);if(!flags.carry){edx=ebx;} //4148C161
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C164u);ebx=m.stack_word(esi+0x2c); //4148C164
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C167u);m.stack_put(esi+0xd8,0xFFFFFFFFu); //4148C167
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C171u);abi.push_word(eax); //4148C171
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C172u);abi.push_word(edx); //4148C172
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C173u);{const auto child=abi.begin_call(0x4148C173u,5);select_candidate_preparation_matrix_bank_with_abi_baseline_ordinary(child,abi,common,components.history,operands);} //4148C173
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C178u);{const U left=esp,right=0x10u;const U result=left-right;flags=subtract_flags(left,right,0,32);esp=result;} //4148C178
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C17Bu);xmm0=m.stack_s(esi+0x88); //4148C17B
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C183u);m.stack_put(esp+0xc,low(xmm0)); //4148C183
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C189u);ecx=(esi+0xb0); //4148C189
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C18Fu);m.stack_put(esp+8,ecx); //4148C18F
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C193u);m.stack_put(esp+4,eax); //4148C193
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C197u);m.stack_put(esp,ebx); //4148C197
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C19Au);ecx=m.stack_word(esi+0x84); //4148C19A
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1A0u);{const auto child=abi.begin_call(0x4148C1A0u,5);build_candidate_primitive_bank_with_abi_ordinary(child,abi,components.bank);} //4148C1A0
label_4148C1A5:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1A5u);{const U left=edi;const bool carry=flags.carry;flags=add_flags(left,1u);flags.carry=carry;edi=left+1u;} //4148C1A5
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1A6u);{const U left=ebx,right=0xCu;const U result=left+right;flags=add_flags(left,right,32);ebx=result;} //4148C1A6
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1A9u);{const U left=edi,right=0x5u;flags=subtract_flags(left,right,0,32);} //4148C1A9
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1ACu);if(flags.zero)goto label_4148C208; //4148C1AC
label_4148C1AE:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1AEu);eax=(edi-1); //4148C1AE
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1B1u);{const U left=eax,right=0x1u;flags=subtract_flags(left,right,0,32);} //4148C1B1
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1B4u);if(!flags.carry&&!flags.zero)goto label_4148C1D0; //4148C1B4
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1B6u);eax=m.stack_word(esi+0x28); //4148C1B6
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1B9u);ecx=m.word(eax+4); //4148C1B9
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1BCu);{const U left=m.byte(ecx+0xb0),right=0x20u;flags=test_flags(left&right,8);} //4148C1BC
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1C3u);if(!flags.zero)goto label_4148C14F; //4148C1C3
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1C5u);goto label_4148C1A5; //4148C1C5
label_4148C1D0:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1D0u);{const U left=edi,right=0x3u;flags=subtract_flags(left,right,0,32);} //4148C1D0
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1D3u);if(flags.zero)goto label_4148C1F3; //4148C1D3
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1D5u);{const U left=edi,right=0x4u;flags=subtract_flags(left,right,0,32);} //4148C1D5
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1D8u);if(!flags.zero)goto label_4148C13F; //4148C1D8
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1DEu);eax=m.stack_word(esi+0x28); //4148C1DE
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1E1u);ecx=m.word(eax+4); //4148C1E1
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1E4u);{const U left=m.byte(ecx+0xb0),right=0x40u;flags=test_flags(left&right,8);} //4148C1E4
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1EBu);if(!flags.zero)goto label_4148C14F; //4148C1EB
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1F1u);goto label_4148C208; //4148C1F1
label_4148C1F3:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1F3u);eax=m.stack_word(esi+0x28); //4148C1F3
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1F6u);ecx=m.word(eax+4); //4148C1F6
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C1F9u);{const U left=m.byte(ecx+0xb0),right=0x80u;flags=test_flags(left&right,8);} //4148C1F9
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C200u);if(!flags.zero)goto label_4148C14F; //4148C200
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C206u);goto label_4148C1A5; //4148C206
label_4148C208:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C208u);eax=m.stack_word(esi+0xd0); //4148C208
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C20Eu);abi.define_exception_chain_head(eax); //4148C20E
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C214u);esp=(ebp-0xc); //4148C214
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C217u);esi=abi.pop_word(); //4148C217
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C218u);edi=abi.pop_word(); //4148C218
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C219u);ebx=abi.pop_word(); //4148C219
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C21Au);ebp=abi.pop_word(); //4148C21A
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x4148C21Bu);abi.return_from_closed(call.return_eip,0u);return; //4148C21B
}
void select_candidate_preparation_matrix_bank_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,Abi& abi,
    CandidateEntryCollectionEffects& common,CandidateHistoryEntryNativeComponents& history,WrapperInstructionOperands& operands){
    (void)abi.primitive_context(call);
    if(abi.reg(Reg::Esp).read()!=call.entry_esp)throw UnsupportedCandidatePreparationPath("native preparation ESP differs from issued CALL");
    Memory m(abi);Flags flags{};F xmm0{};[[maybe_unused]] U scale_fstp{};
    [[maybe_unused]] auto& eax=abi.reg(Reg::Eax);
    [[maybe_unused]] auto& ebp=abi.reg(Reg::Ebp);
    [[maybe_unused]] auto& ebx=abi.reg(Reg::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Reg::Ecx);
    [[maybe_unused]] auto& edi=abi.reg(Reg::Edi);
    [[maybe_unused]] auto& edx=abi.reg(Reg::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Reg::Esi);
    [[maybe_unused]] auto& esp=abi.reg(Reg::Esp);
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89C0u);abi.push_word(ebx); //413F89C0
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89C1u);abi.push_word(edi); //413F89C1
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89C2u);abi.push_word(esi); //413F89C2
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89C3u);{const U left=esp,right=0x14u;const U result=left-right;flags=subtract_flags(left,right,0,32);esp=result;} //413F89C3
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89C6u);esi=ecx; //413F89C6
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89C8u);edi=m.stack_word(esp+0x24); //413F89C8
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89CCu);ebx=m.stack_word(esp+0x28); //413F89CC
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89D0u);eax=m.word(0x42262700); //413F89D0
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89D5u);{const U left=eax,right=esp;const U result=left^right;flags=test_flags(result,32);eax=result;} //413F89D5
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89D7u);m.stack_put(esp+0x10,eax); //413F89D7
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89DBu);m.stack_put_byte(esp+0xc,0x0u); //413F89DB
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89E0u);xmm0=m.stack_p(esp+8); //413F89E0
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89E6u);m.stack_put64(esp,low64(xmm0)); //413F89E6
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89EBu);{const auto child=abi.begin_call(0x413F89EBu,5);prepare_candidate_history_entry_with_abi_baseline_ordinary(child,abi,common,history,operands);} //413F89EB
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89F0u);{const U left=esp,right=0x8u;const U result=left-right;flags=subtract_flags(left,right,0,32);esp=result;} //413F89F0
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89F3u);{const auto child=abi.begin_call(0x413F89F3u,5);candidate_history_suppressed_with_abi_ordinary(child,abi,history.leaf);} //413F89F3
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89F8u);ecx=m.word(esi+0xb0); //413F89F8
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F89FEu);edx=ecx; //413F89FE
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A00u);{const U left=edx,right=0x40u;const U result=left&right;flags=test_flags(result,32);edx=result;} //413F8A00
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A03u);edx=shifted_right(edx,0x6u,flags); //413F8A03
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A06u);{const U left=ebx,right=0x1u;flags=subtract_flags(left,right,0,32);} //413F8A06
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A09u);eax.write_masked(0xFF00u,(U(flags.zero))<<8); //413F8A09
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A0Cu);{const U left=(eax.read_masked(0xFF00u)>>8),right=edx.read_masked(0xFFu);const U result=left&right;flags=test_flags(result,8);eax.write_masked(0xFF00u,(result)<<8);} //413F8A0C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A0Eu);{const U left=eax.read_masked(0xFFu),right=eax.read_masked(0xFFu);flags=test_flags(left&right,8);} //413F8A0E
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A10u);if(flags.zero)goto label_413F8A1E; //413F8A10
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A12u);{const U left=(eax.read_masked(0xFF00u)>>8),right=(eax.read_masked(0xFF00u)>>8);flags=test_flags(left&right,8);} //413F8A12
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A14u);if(flags.zero)goto label_413F8A2A; //413F8A14
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A16u);{const U left=esi,right=0x60C0u;const U result=left+right;flags=add_flags(left,right,32);esi=result;} //413F8A16
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A1Cu);goto label_413F8A42; //413F8A1C
label_413F8A1E:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A1Eu);{const U left=(eax.read_masked(0xFF00u)>>8),right=(eax.read_masked(0xFF00u)>>8);flags=test_flags(left&right,8);} //413F8A1E
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A20u);if(flags.zero)goto label_413F8A37; //413F8A20
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A22u);{const U left=esi,right=0xD8C0u;const U result=left+right;flags=add_flags(left,right,32);esi=result;} //413F8A22
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A28u);goto label_413F8A42; //413F8A28
label_413F8A2A:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A2Au);{const U left=ecx.read_masked(0xFFu),right=0x20u;flags=test_flags(left&right,8);} //413F8A2A
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A2Du);if(!flags.zero)goto label_413F8A58; //413F8A2D
label_413F8A2F:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A2Fu);{const U left=esi,right=0xC0u;const U result=left+right;flags=add_flags(left,right,32);esi=result;} //413F8A2F
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A35u);goto label_413F8A42; //413F8A35
label_413F8A37:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A37u);{const U left=ecx.read_masked(0xFFu),right=0x20u;flags=test_flags(left&right,8);} //413F8A37
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A3Au);if(!flags.zero)goto label_413F8A6C; //413F8A3A
label_413F8A3C:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A3Cu);{const U left=esi,right=0x78C0u;const U result=left+right;flags=add_flags(left,right,32);esi=result;} //413F8A3C
label_413F8A42:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A42u);ecx=m.stack_word(esp+0x10); //413F8A42
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A46u);{const U left=ecx,right=esp;const U result=left^right;flags=test_flags(result,32);ecx=result;} //413F8A46
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A48u);{const auto child=abi.begin_call(0x413F8A48u,5);check_candidate_cookie_with_abi_ordinary(child,abi);} //413F8A48
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A4Du);eax=esi; //413F8A4D
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A4Fu);{const U left=esp,right=0x14u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //413F8A4F
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A52u);esi=abi.pop_word(); //413F8A52
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A53u);edi=abi.pop_word(); //413F8A53
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A54u);ebx=abi.pop_word(); //413F8A54
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A55u);abi.return_from_closed(call.return_eip,8u);return; //413F8A55
label_413F8A58:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A58u);{const U left=edi,right=0x3u;flags=subtract_flags(left,right,0,32);} //413F8A58
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A5Bu);if(!flags.carry&&!flags.zero)goto label_413F8A2F; //413F8A5B
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A5Du);{const U target=m.word(edi*4+0x42074888);switch(target){case 0x413F8A2Fu:goto label_413F8A2F;case 0x413F8A3Cu:goto label_413F8A3C;case 0x413F8A64u:goto label_413F8A64;case 0x413F8A78u:goto label_413F8A78;case 0x413F8A80u:goto label_413F8A80;case 0x413F8A84u:goto label_413F8A84;case 0x413F8A8Cu:goto label_413F8A8C;case 0x413F8A90u:goto label_413F8A90;default:throw UnsupportedCandidatePreparationPath("native selector leaves covered switch targets");}} //413F8A5D
label_413F8A64:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A64u);{const U left=esi,right=0x30C0u;const U result=left+right;flags=add_flags(left,right,32);esi=result;} //413F8A64
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A6Au);goto label_413F8A42; //413F8A6A
label_413F8A6C:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A6Cu);{const U left=edi,right=0x3u;flags=subtract_flags(left,right,0,32);} //413F8A6C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A6Fu);if(!flags.carry&&!flags.zero)goto label_413F8A3C; //413F8A6F
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A71u);{const U target=m.word(edi*4+0x42074878);switch(target){case 0x413F8A2Fu:goto label_413F8A2F;case 0x413F8A3Cu:goto label_413F8A3C;case 0x413F8A64u:goto label_413F8A64;case 0x413F8A78u:goto label_413F8A78;case 0x413F8A80u:goto label_413F8A80;case 0x413F8A84u:goto label_413F8A84;case 0x413F8A8Cu:goto label_413F8A8C;case 0x413F8A90u:goto label_413F8A90;default:throw UnsupportedCandidatePreparationPath("native selector leaves covered switch targets");}} //413F8A71
label_413F8A78:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A78u);{const U left=esi,right=0xA8C0u;const U result=left+right;flags=add_flags(left,right,32);esi=result;} //413F8A78
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A7Eu);goto label_413F8A42; //413F8A7E
label_413F8A80:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A80u);{const U left=ecx.read_masked(0xFFu),right=ecx.read_masked(0xFFu);flags=test_flags(left&right,8);} //413F8A80
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A82u);if(flags.sign)goto label_413F8A98; //413F8A82
label_413F8A84:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A84u);{const U left=esi,right=0x18C0u;const U result=left+right;flags=add_flags(left,right,32);esi=result;} //413F8A84
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A8Au);goto label_413F8A42; //413F8A8A
label_413F8A8C:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A8Cu);{const U left=ecx.read_masked(0xFFu),right=ecx.read_masked(0xFFu);flags=test_flags(left&right,8);} //413F8A8C
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A8Eu);if(flags.sign)goto label_413F8AA0; //413F8A8E
label_413F8A90:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A90u);{const U left=esi,right=0x90C0u;const U result=left+right;flags=add_flags(left,right,32);esi=result;} //413F8A90
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A96u);goto label_413F8A42; //413F8A96
label_413F8A98:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A98u);{const U left=esi,right=0x48C0u;const U result=left+right;flags=add_flags(left,right,32);esi=result;} //413F8A98
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8A9Eu);goto label_413F8A42; //413F8A9E
label_413F8AA0:;
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8AA0u);{const U left=esi,right=0xC0C0u;const U result=left+right;flags=add_flags(left,right,32);esi=result;} //413F8AA0
    FC_PREPARATION_NATIVE_SOURCE_TRACE(0x413F8AA6u);goto label_413F8A42; //413F8AA6
}
} // namespace fc
