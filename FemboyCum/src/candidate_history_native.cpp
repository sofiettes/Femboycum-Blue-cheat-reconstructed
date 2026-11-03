#include "fc/candidate_history_native.hpp"
#include "fc/candidate_history.hpp"
#include "fc/candidate_context_history_native.hpp"
#include "fc/candidate_entry_test_native.hpp"
#include "fc/candidate_entry_state_constructor_native.hpp"
#include "fc/candidate_context_generator.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_native_leaf.hpp"
#include "fc/candidate_history_time_native.hpp"
#include <array>
#include <bit>
#include <cstring>
#include <emmintrin.h>
#ifndef FC_HISTORY_SOURCE_TRACE
#define FC_HISTORY_SOURCE_TRACE(va) ((void)0)
#endif
namespace fc {
namespace {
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
    std::span<const std::uint8_t> bytes(U a,U n,bool stack){auto view=stack?abi_.read_stack_bytes(a,n):storage.read_bytes(a,n);if(view.size()!=n)throw UnsupportedCandidateHistoryPath("native History read extent");return view;}
    void write(U a,std::span<const std::uint8_t> value,bool stack){if(stack)abi_.write_stack_bytes(a,value);else storage.write_bytes(a,value);}
    U integer(U a,U n,bool stack){const auto v=bytes(a,n,stack);U x{};for(U i=0;i<n;++i)x|=U(v[i])<<(i*8u);return x;}
    void integer_put(U a,U x,U n,bool stack){std::array<std::uint8_t,4> b{};for(U i=0;i<n;++i)b[i]=static_cast<std::uint8_t>(x>>(i*8u));write(a,std::span(b).first(n),stack);}
    F pair_load(U a,bool stack){const auto v=bytes(a,8,stack);std::uint64_t x;std::memcpy(&x,v.data(),8);return wide(x);}
    F vector_load(U a,bool aligned,bool stack){if(aligned&&(a&15u))throw UnsupportedCandidateHistoryPath("unaligned native vector load");const auto v=bytes(a,16,stack);F x;std::memcpy(&x,v.data(),16);return x;}
    void pair_put(U a,std::uint64_t x,bool stack){const auto b=std::bit_cast<std::array<std::uint8_t,8>>(x);write(a,b,stack);}
    void vector_put(U a,F x,bool aligned,bool stack){if(aligned&&(a&15u))throw UnsupportedCandidateHistoryPath("unaligned native vector store");const auto b=std::bit_cast<std::array<std::uint8_t,16>>(x);write(a,b,stack);}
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
U rotate_word(U word,U count,bool left,Flags& flags) noexcept {
    count&=31u;if(!count)return word;
    const U result=left?std::rotl(word,int(count)):std::rotr(word,int(count));
    flags.carry=left?(result&1u)!=0:(result>>31)!=0;
    if(count==1)flags.overflow=left?((result>>31)!=U(flags.carry)):(((result>>31)^((result>>30)&1u))!=0);
    return result;
}
Flags float_flags(F a,F b) noexcept {
    return{!ge(a,b),equal_flags(a,b),false,false};
}
} // namespace
void prepare_candidate_history_entry_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary& call,Abi& abi,
    CandidateEntryCollectionEffects& common,CandidateHistoryEntryNativeComponents& components,
    WrapperInstructionOperands& operands){
    (void)abi.primitive_context(call);
    if(abi.reg(Reg::Esp).read()!=call.entry_esp)
        throw UnsupportedCandidateHistoryPath("native History ESP differs from issued CALL");
    Memory m(abi);Flags flags{};F xmm0{},xmm1{},xmm2{},xmm3{},xmm4{};U parent_origin{};
    auto& eax=abi.reg(Reg::Eax);
    auto& ebp=abi.reg(Reg::Ebp);
    auto& ebx=abi.reg(Reg::Ebx);
    auto& ecx=abi.reg(Reg::Ecx);
    auto& edi=abi.reg(Reg::Edi);
    auto& edx=abi.reg(Reg::Edx);
    auto& esi=abi.reg(Reg::Esi);
    auto& esp=abi.reg(Reg::Esp);
    FC_HISTORY_SOURCE_TRACE(0x413F3AC0u);abi.push_word(ebp); //413F3AC0
    FC_HISTORY_SOURCE_TRACE(0x413F3AC1u);ebp=esp; //413F3AC1
    FC_HISTORY_SOURCE_TRACE(0x413F3AC3u);abi.push_word(ebx); //413F3AC3
    FC_HISTORY_SOURCE_TRACE(0x413F3AC4u);abi.push_word(edi); //413F3AC4
    FC_HISTORY_SOURCE_TRACE(0x413F3AC5u);abi.push_word(esi); //413F3AC5
    FC_HISTORY_SOURCE_TRACE(0x413F3AC6u);{const U left=esp,right=0xfffffff0u;const U result=left&right;flags=test_flags(result,32);esp=result;} //413F3AC6
    FC_HISTORY_SOURCE_TRACE(0x413F3AC9u);{const U left=esp,right=0x110u;const U result=left-right;flags=subtract_flags(left,right,0,32);esp=result;} //413F3AC9
    FC_HISTORY_SOURCE_TRACE(0x413F3ACFu);esi=esp;parent_origin=esp.read(); //413F3ACF
    FC_HISTORY_SOURCE_TRACE(0x413F3AD1u);m.stack_put(esi+0xf8,ebp); //413F3AD1
    FC_HISTORY_SOURCE_TRACE(0x413F3AD7u);edi=ecx; //413F3AD7
    FC_HISTORY_SOURCE_TRACE(0x413F3AD9u);m.stack_put(esi+0xfc,esp); //413F3AD9
    FC_HISTORY_SOURCE_TRACE(0x413F3ADFu);m.stack_put(esi+0x108,0xffffffffu); //413F3ADF
    FC_HISTORY_SOURCE_TRACE(0x413F3AE9u);eax=(esi+0x100); //413F3AE9
    FC_HISTORY_SOURCE_TRACE(0x413F3AEFu);m.stack_put(esi+0x104,0x413f9dc0u); //413F3AEF
    FC_HISTORY_SOURCE_TRACE(0x413F3AF9u);ecx=abi.exception_chain_head(); //413F3AF9
    FC_HISTORY_SOURCE_TRACE(0x413F3B00u);m.stack_put(esi+0x100,ecx); //413F3B00
    FC_HISTORY_SOURCE_TRACE(0x413F3B06u);abi.define_exception_chain_head(eax); //413F3B06
    FC_HISTORY_SOURCE_TRACE(0x413F3B0Cu);{const auto child=abi.begin_call(0x413F3B0Cu,5);candidate_history_suppressed_with_abi_ordinary(child,abi,components.leaf);} //413F3B0C
    FC_HISTORY_SOURCE_TRACE(0x413F3B11u);{const U left=eax.read_masked(0xFFu),right=eax.read_masked(0xFFu);flags=test_flags(left&right,8);} //413F3B11
    FC_HISTORY_SOURCE_TRACE(0x413F3B13u);if(!flags.zero)goto label_413F3B21; //413F3B13
    FC_HISTORY_SOURCE_TRACE(0x413F3B15u);{const U left=m.word(edi+0xb4),right=0x7fffffffu;flags=subtract_flags(left,right,0,32);} //413F3B15
    FC_HISTORY_SOURCE_TRACE(0x413F3B1Fu);if(!flags.zero)goto label_413F3B37; //413F3B1F
label_413F3B21:;
    FC_HISTORY_SOURCE_TRACE(0x413F3B21u);eax=m.stack_word(esi+0x100); //413F3B21
    FC_HISTORY_SOURCE_TRACE(0x413F3B27u);abi.define_exception_chain_head(eax); //413F3B27
    FC_HISTORY_SOURCE_TRACE(0x413F3B2Du);esp=(ebp-0xc); //413F3B2D
    FC_HISTORY_SOURCE_TRACE(0x413F3B30u);esi=abi.pop_word(); //413F3B30
    FC_HISTORY_SOURCE_TRACE(0x413F3B31u);edi=abi.pop_word(); //413F3B31
    FC_HISTORY_SOURCE_TRACE(0x413F3B32u);ebx=abi.pop_word(); //413F3B32
    FC_HISTORY_SOURCE_TRACE(0x413F3B33u);ebp=abi.pop_word(); //413F3B33
    FC_HISTORY_SOURCE_TRACE(0x413F3B34u);abi.return_from_closed(call.return_eip,8u);return; //413F3B34
label_413F3B37:;
    FC_HISTORY_SOURCE_TRACE(0x413F3B37u);m.stack_put_byte(esi+0xf4,0u); //413F3B37
    FC_HISTORY_SOURCE_TRACE(0x413F3B3Eu);{const U left=esp,right=8u;const U result=left-right;flags=subtract_flags(left,right,0,32);esp=result;} //413F3B3E
    FC_HISTORY_SOURCE_TRACE(0x413F3B41u);xmm0=m.stack_p(esi+0xf0); //413F3B41
    FC_HISTORY_SOURCE_TRACE(0x413F3B49u);m.stack_put64(esp,low64(xmm0)); //413F3B49
    FC_HISTORY_SOURCE_TRACE(0x413F3B4Eu);ecx=edi; //413F3B4E
    FC_HISTORY_SOURCE_TRACE(0x413F3B50u);{const auto child=abi.begin_call(0x413F3B50u,5);candidate_entry_test_with_abi_baseline_ordinary(child,abi,common,components.test,operands);} //413F3B50
    FC_HISTORY_SOURCE_TRACE(0x413F3B55u);{const U left=eax.read_masked(0xFFu),right=eax.read_masked(0xFFu);flags=test_flags(left&right,8);} //413F3B55
    FC_HISTORY_SOURCE_TRACE(0x413F3B57u);if(!flags.zero)goto label_413F3B21; //413F3B57
    FC_HISTORY_SOURCE_TRACE(0x413F3B59u);{const U left=m.word(edi+0xb4),right=0xFFFFFFFFu;flags=subtract_flags(left,right,0,32);} //413F3B59
    FC_HISTORY_SOURCE_TRACE(0x413F3B60u);if(!flags.zero)goto label_413F3B21; //413F3B60
    FC_HISTORY_SOURCE_TRACE(0x413F3B62u);m.stack_put(esi+0xc,edi); //413F3B62
    FC_HISTORY_SOURCE_TRACE(0x413F3B65u);edi=m.word(edi+0x3c); //413F3B65
    FC_HISTORY_SOURCE_TRACE(0x413F3B68u);eax=0x735f031cu; //413F3B68
    FC_HISTORY_SOURCE_TRACE(0x413F3B6Du);(void)0; // zero-count metadata/flag identity //413F3B6D
    FC_HISTORY_SOURCE_TRACE(0x413F3B70u);(void)0; // zero-count metadata/flag identity //413F3B70
    FC_HISTORY_SOURCE_TRACE(0x413F3B73u);{const U left=eax,right=0x5c9de94bu;const U result=left^right;flags=test_flags(result,32);eax=result;} //413F3B73
    FC_HISTORY_SOURCE_TRACE(0x413F3B78u);{const U left=eax,right=0x503cea57u;const U result=left^right;flags=test_flags(result,32);eax=result;} //413F3B78
    FC_HISTORY_SOURCE_TRACE(0x413F3B7Du);(void)0; //413F3B7D
    FC_HISTORY_SOURCE_TRACE(0x413F3B7Eu);(void)0; //413F3B7E
    FC_HISTORY_SOURCE_TRACE(0x413F3B7Fu);(void)0; //413F3B7F
    FC_HISTORY_SOURCE_TRACE(0x413F3B80u);(void)0; //413F3B80
    FC_HISTORY_SOURCE_TRACE(0x413F3B81u);ecx=m.word(eax+0x270); //413F3B81
    FC_HISTORY_SOURCE_TRACE(0x413F3B87u);{const U left=ecx,right=m.word(eax+0x26c);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //413F3B87
    FC_HISTORY_SOURCE_TRACE(0x413F3B8Du);{const U left=ecx,right=m.word(eax+0x30);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //413F3B8D
    FC_HISTORY_SOURCE_TRACE(0x413F3B90u);{const U left=ecx,right=m.word(eax+0x2e8);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //413F3B90
    FC_HISTORY_SOURCE_TRACE(0x413F3B96u);{const U left=ecx,right=m.word(eax+0x2bc);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //413F3B96
    FC_HISTORY_SOURCE_TRACE(0x413F3B9Cu);{const U left=ecx,right=m.word(eax+0x23c);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //413F3B9C
    FC_HISTORY_SOURCE_TRACE(0x413F3BA2u);xmm1=scalar(ecx); //413F3BA2
    FC_HISTORY_SOURCE_TRACE(0x413F3BA6u);xmm0=_mm_setzero_ps(); //413F3BA6
    FC_HISTORY_SOURCE_TRACE(0x413F3BAAu);xmm2=scalar(m.word(eax+0x274)); //413F3BAA
    FC_HISTORY_SOURCE_TRACE(0x413F3BB2u);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //413F3BB2
    FC_HISTORY_SOURCE_TRACE(0x413F3BB6u);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //413F3BB6
    FC_HISTORY_SOURCE_TRACE(0x413F3BBAu);xmm3=scalar(m.word(eax+0x278)); //413F3BBA
    FC_HISTORY_SOURCE_TRACE(0x413F3BC2u);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413F3BC2
    FC_HISTORY_SOURCE_TRACE(0x413F3BC6u);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413F3BC6
    FC_HISTORY_SOURCE_TRACE(0x413F3BCAu);xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm2))); //413F3BCA
    FC_HISTORY_SOURCE_TRACE(0x413F3BCEu);xmm4=scalar(m.word(eax+0x27c)); //413F3BCE
    FC_HISTORY_SOURCE_TRACE(0x413F3BD6u);xmm4=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm4),_mm_castps_si128(xmm0))); //413F3BD6
    FC_HISTORY_SOURCE_TRACE(0x413F3BDAu);xmm4=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm4),_mm_castps_si128(xmm0))); //413F3BDA
    FC_HISTORY_SOURCE_TRACE(0x413F3BDEu);xmm4=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm4),_mm_castps_si128(xmm3))); //413F3BDE
    FC_HISTORY_SOURCE_TRACE(0x413F3BE2u);xmm2=scalar(m.word(eax+0x280)); //413F3BE2
    FC_HISTORY_SOURCE_TRACE(0x413F3BEAu);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //413F3BEA
    FC_HISTORY_SOURCE_TRACE(0x413F3BEEu);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //413F3BEE
    FC_HISTORY_SOURCE_TRACE(0x413F3BF2u);xmm2=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm2),_mm_castps_si128(xmm4))); //413F3BF2
    FC_HISTORY_SOURCE_TRACE(0x413F3BF6u);xmm2=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm2),_mm_castps_si128(xmm1))); //413F3BF6
    FC_HISTORY_SOURCE_TRACE(0x413F3BFAu);xmm1=scalar(m.word(eax+0x284)); //413F3BFA
    FC_HISTORY_SOURCE_TRACE(0x413F3C02u);xmm1=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //413F3C02
    FC_HISTORY_SOURCE_TRACE(0x413F3C06u);xmm1=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //413F3C06
    FC_HISTORY_SOURCE_TRACE(0x413F3C0Au);xmm3=scalar(m.word(eax+0x288)); //413F3C0A
    FC_HISTORY_SOURCE_TRACE(0x413F3C12u);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413F3C12
    FC_HISTORY_SOURCE_TRACE(0x413F3C16u);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413F3C16
    FC_HISTORY_SOURCE_TRACE(0x413F3C1Au);xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm1))); //413F3C1A
    FC_HISTORY_SOURCE_TRACE(0x413F3C1Eu);xmm1=scalar(m.word(eax+0x28c)); //413F3C1E
    FC_HISTORY_SOURCE_TRACE(0x413F3C26u);xmm1=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //413F3C26
    FC_HISTORY_SOURCE_TRACE(0x413F3C2Au);xmm1=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //413F3C2A
    FC_HISTORY_SOURCE_TRACE(0x413F3C2Eu);xmm1=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm1),_mm_castps_si128(xmm3))); //413F3C2E
    FC_HISTORY_SOURCE_TRACE(0x413F3C32u);xmm3=scalar(m.word(eax+0x290)); //413F3C32
    FC_HISTORY_SOURCE_TRACE(0x413F3C3Au);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413F3C3A
    FC_HISTORY_SOURCE_TRACE(0x413F3C3Eu);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413F3C3E
    FC_HISTORY_SOURCE_TRACE(0x413F3C42u);xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm1))); //413F3C42
    FC_HISTORY_SOURCE_TRACE(0x413F3C46u);xmm1=scalar(m.word(eax+0x294)); //413F3C46
    FC_HISTORY_SOURCE_TRACE(0x413F3C4Eu);xmm1=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //413F3C4E
    FC_HISTORY_SOURCE_TRACE(0x413F3C52u);xmm1=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //413F3C52
    FC_HISTORY_SOURCE_TRACE(0x413F3C56u);xmm1=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm1),_mm_castps_si128(xmm3))); //413F3C56
    FC_HISTORY_SOURCE_TRACE(0x413F3C5Au);xmm1=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm1),_mm_castps_si128(xmm2))); //413F3C5A
    FC_HISTORY_SOURCE_TRACE(0x413F3C5Eu);xmm2=scalar(m.word(eax+0x298)); //413F3C5E
    FC_HISTORY_SOURCE_TRACE(0x413F3C66u);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //413F3C66
    FC_HISTORY_SOURCE_TRACE(0x413F3C6Au);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //413F3C6A
    FC_HISTORY_SOURCE_TRACE(0x413F3C6Eu);xmm3=scalar(m.word(eax+0x29c)); //413F3C6E
    FC_HISTORY_SOURCE_TRACE(0x413F3C76u);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413F3C76
    FC_HISTORY_SOURCE_TRACE(0x413F3C7Au);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413F3C7A
    FC_HISTORY_SOURCE_TRACE(0x413F3C7Eu);xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm2))); //413F3C7E
    FC_HISTORY_SOURCE_TRACE(0x413F3C82u);xmm2=scalar(m.word(eax+0x2a0)); //413F3C82
    FC_HISTORY_SOURCE_TRACE(0x413F3C8Au);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //413F3C8A
    FC_HISTORY_SOURCE_TRACE(0x413F3C8Eu);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //413F3C8E
    FC_HISTORY_SOURCE_TRACE(0x413F3C92u);xmm2=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm2),_mm_castps_si128(xmm3))); //413F3C92
    FC_HISTORY_SOURCE_TRACE(0x413F3C96u);xmm3=scalar(m.word(eax+0x2a4)); //413F3C96
    FC_HISTORY_SOURCE_TRACE(0x413F3C9Eu);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413F3C9E
    FC_HISTORY_SOURCE_TRACE(0x413F3CA2u);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413F3CA2
    FC_HISTORY_SOURCE_TRACE(0x413F3CA6u);xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm2))); //413F3CA6
    FC_HISTORY_SOURCE_TRACE(0x413F3CAAu);xmm2=scalar(m.word(eax+0x2a8)); //413F3CAA
    FC_HISTORY_SOURCE_TRACE(0x413F3CB2u);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //413F3CB2
    FC_HISTORY_SOURCE_TRACE(0x413F3CB6u);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //413F3CB6
    FC_HISTORY_SOURCE_TRACE(0x413F3CBAu);xmm2=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm2),_mm_castps_si128(xmm3))); //413F3CBA
    FC_HISTORY_SOURCE_TRACE(0x413F3CBEu);xmm3=scalar(m.word(eax+0x2ac)); //413F3CBE
    FC_HISTORY_SOURCE_TRACE(0x413F3CC6u);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413F3CC6
    FC_HISTORY_SOURCE_TRACE(0x413F3CCAu);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413F3CCA
    FC_HISTORY_SOURCE_TRACE(0x413F3CCEu);xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm2))); //413F3CCE
    FC_HISTORY_SOURCE_TRACE(0x413F3CD2u);xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm1))); //413F3CD2
    FC_HISTORY_SOURCE_TRACE(0x413F3CD6u);xmm1=scalar(m.word(eax+0x2b0)); //413F3CD6
    FC_HISTORY_SOURCE_TRACE(0x413F3CDEu);xmm1=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //413F3CDE
    FC_HISTORY_SOURCE_TRACE(0x413F3CE2u);xmm1=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //413F3CE2
    FC_HISTORY_SOURCE_TRACE(0x413F3CE6u);xmm1=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm1),_mm_castps_si128(xmm3))); //413F3CE6
    FC_HISTORY_SOURCE_TRACE(0x413F3CEAu);xmm0=_mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(xmm1),0xee)); //413F3CEA
    FC_HISTORY_SOURCE_TRACE(0x413F3CEFu);xmm0=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm0),_mm_castps_si128(xmm1))); //413F3CEF
    FC_HISTORY_SOURCE_TRACE(0x413F3CF3u);xmm1=_mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(xmm0),0x55)); //413F3CF3
    FC_HISTORY_SOURCE_TRACE(0x413F3CF8u);xmm1=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //413F3CF8
    FC_HISTORY_SOURCE_TRACE(0x413F3CFCu);ecx=low(xmm1); //413F3CFC
    FC_HISTORY_SOURCE_TRACE(0x413F3D00u);eax=0x79a719u; //413F3D00
    FC_HISTORY_SOURCE_TRACE(0x413F3D05u);(void)0; //413F3D05
    FC_HISTORY_SOURCE_TRACE(0x413F3D06u);(void)0; //413F3D06
    FC_HISTORY_SOURCE_TRACE(0x413F3D07u);(void)0; //413F3D07
    FC_HISTORY_SOURCE_TRACE(0x413F3D08u);(void)0; //413F3D08
    FC_HISTORY_SOURCE_TRACE(0x413F3D09u);(void)0; //413F3D09
    FC_HISTORY_SOURCE_TRACE(0x413F3D0Au);(void)0; // zero-count metadata/flag identity //413F3D0A
    FC_HISTORY_SOURCE_TRACE(0x413F3D0Du);(void)0; // zero-count metadata/flag identity //413F3D0D
    FC_HISTORY_SOURCE_TRACE(0x413F3D10u);(void)0; //413F3D10
    FC_HISTORY_SOURCE_TRACE(0x413F3D11u);(void)0; //413F3D11
    FC_HISTORY_SOURCE_TRACE(0x413F3D12u);(void)0; //413F3D12
    FC_HISTORY_SOURCE_TRACE(0x413F3D13u);(void)0; //413F3D13
    FC_HISTORY_SOURCE_TRACE(0x413F3D14u);(void)0; //413F3D14
    FC_HISTORY_SOURCE_TRACE(0x413F3D15u);(void)0; //413F3D15
    FC_HISTORY_SOURCE_TRACE(0x413F3D16u);(void)0; //413F3D16
    FC_HISTORY_SOURCE_TRACE(0x413F3D17u);(void)0; //413F3D17
    FC_HISTORY_SOURCE_TRACE(0x413F3D18u);(void)0; //413F3D18
    FC_HISTORY_SOURCE_TRACE(0x413F3D19u);(void)0; //413F3D19
    FC_HISTORY_SOURCE_TRACE(0x413F3D1Au);(void)0; //413F3D1A
    FC_HISTORY_SOURCE_TRACE(0x413F3D1Bu);(void)0; //413F3D1B
    FC_HISTORY_SOURCE_TRACE(0x413F3D1Cu);(void)0; //413F3D1C
    FC_HISTORY_SOURCE_TRACE(0x413F3D1Du);(void)0; //413F3D1D
    FC_HISTORY_SOURCE_TRACE(0x413F3D1Eu);(void)0; //413F3D1E
    FC_HISTORY_SOURCE_TRACE(0x413F3D1Fu);(void)0; //413F3D1F
    FC_HISTORY_SOURCE_TRACE(0x413F3D20u);(void)0; //413F3D20
    FC_HISTORY_SOURCE_TRACE(0x413F3D21u);(void)0; //413F3D21
    FC_HISTORY_SOURCE_TRACE(0x413F3D22u);(void)0; //413F3D22
    FC_HISTORY_SOURCE_TRACE(0x413F3D23u);m.stack_put(esi+0xc0,eax); //413F3D23
    FC_HISTORY_SOURCE_TRACE(0x413F3D29u);{const U left=m.stack_word(esi+0xc0),right=ecx;flags=subtract_flags(left,right,0,32);} //413F3D29
    FC_HISTORY_SOURCE_TRACE(0x413F3D2Fu);goto label_413F3D60; //413F3D2F
label_413F3D60:;
    FC_HISTORY_SOURCE_TRACE(0x413F3D60u);eax=common.peb_object(); //413F3D60
    FC_HISTORY_SOURCE_TRACE(0x413F3D66u);ecx=m.word(eax+0xa8); //413F3D66
    FC_HISTORY_SOURCE_TRACE(0x413F3D6Cu);{const U left=ecx,right=m.word(eax+0xa4);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //413F3D6C
    FC_HISTORY_SOURCE_TRACE(0x413F3D72u);{const U left=ecx,right=m.word(eax+0xb8);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //413F3D72
    FC_HISTORY_SOURCE_TRACE(0x413F3D78u);{const U left=ecx,right=m.word(eax+0xbc);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //413F3D78
    FC_HISTORY_SOURCE_TRACE(0x413F3D7Eu);{const U left=ecx,right=m.word(eax+0x64);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //413F3D7E
    FC_HISTORY_SOURCE_TRACE(0x413F3D81u);eax=0x62d0e03eu; //413F3D81
    FC_HISTORY_SOURCE_TRACE(0x413F3D86u);(void)0; // zero-count metadata/flag identity //413F3D86
    FC_HISTORY_SOURCE_TRACE(0x413F3D89u);(void)0; // zero-count metadata/flag identity //413F3D89
    FC_HISTORY_SOURCE_TRACE(0x413F3D8Cu);{const U left=eax,right=0x2100a387u;const U result=left^right;flags=test_flags(result,32);eax=result;} //413F3D8C
    FC_HISTORY_SOURCE_TRACE(0x413F3D91u);{const U left=eax,right=0x655d4f6fu;const U result=left^right;flags=test_flags(result,32);eax=result;} //413F3D91
    FC_HISTORY_SOURCE_TRACE(0x413F3D96u);{const U left=eax,right=0x1cfdbc9cu;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //413F3D96
    FC_HISTORY_SOURCE_TRACE(0x413F3D9Bu);{const U left=eax,right=0x438ac952u;const U result=left-right;flags=subtract_flags(left,right,0,32);eax=result;} //413F3D9B
    FC_HISTORY_SOURCE_TRACE(0x413F3DA0u);(void)0; //413F3DA0
    FC_HISTORY_SOURCE_TRACE(0x413F3DA1u);(void)0; //413F3DA1
    FC_HISTORY_SOURCE_TRACE(0x413F3DA2u);(void)0; //413F3DA2
    FC_HISTORY_SOURCE_TRACE(0x413F3DA3u);(void)0; //413F3DA3
    FC_HISTORY_SOURCE_TRACE(0x413F3DA4u);m.stack_put(esi+0xc0,eax); //413F3DA4
    FC_HISTORY_SOURCE_TRACE(0x413F3DAAu);{const U left=m.stack_word(esi+0xc0),right=ecx;flags=subtract_flags(left,right,0,32);} //413F3DAA
    FC_HISTORY_SOURCE_TRACE(0x413F3DB0u);if(!(flags.zero))throw UnsupportedCandidateHistoryPath("native History selected index/property/PEB boundary");goto label_413F3DDD; //413F3DB0
label_413F3DDD:;
    FC_HISTORY_SOURCE_TRACE(0x413F3DDDu);eax=operands.instruction_operand_word(0x413F3DDEu); //413F3DDD
    FC_HISTORY_SOURCE_TRACE(0x413F3DE2u);(void)0; //413F3DE2
    FC_HISTORY_SOURCE_TRACE(0x413F3DE3u);(void)0; //413F3DE3
    FC_HISTORY_SOURCE_TRACE(0x413F3DE4u);(void)0; //413F3DE4
    FC_HISTORY_SOURCE_TRACE(0x413F3DE5u);(void)0; //413F3DE5
    FC_HISTORY_SOURCE_TRACE(0x413F3DE6u);(void)0; //413F3DE6
    FC_HISTORY_SOURCE_TRACE(0x413F3DE7u);(void)0; //413F3DE7
    FC_HISTORY_SOURCE_TRACE(0x413F3DE8u);(void)0; //413F3DE8
    FC_HISTORY_SOURCE_TRACE(0x413F3DE9u);(void)0; //413F3DE9
    FC_HISTORY_SOURCE_TRACE(0x413F3DEAu);(void)0; //413F3DEA
    FC_HISTORY_SOURCE_TRACE(0x413F3DEBu);(void)0; //413F3DEB
    FC_HISTORY_SOURCE_TRACE(0x413F3DECu);(void)0; // zero-count metadata/flag identity //413F3DEC
    FC_HISTORY_SOURCE_TRACE(0x413F3DEFu);(void)0; //413F3DEF
    FC_HISTORY_SOURCE_TRACE(0x413F3DF0u);(void)0; //413F3DF0
    FC_HISTORY_SOURCE_TRACE(0x413F3DF1u);(void)0; //413F3DF1
    FC_HISTORY_SOURCE_TRACE(0x413F3DF2u);(void)0; //413F3DF2
    FC_HISTORY_SOURCE_TRACE(0x413F3DF3u);(void)0; //413F3DF3
    FC_HISTORY_SOURCE_TRACE(0x413F3DF4u);(void)0; //413F3DF4
    FC_HISTORY_SOURCE_TRACE(0x413F3DF5u);(void)0; //413F3DF5
    FC_HISTORY_SOURCE_TRACE(0x413F3DF6u);(void)0; //413F3DF6
    FC_HISTORY_SOURCE_TRACE(0x413F3DF7u);(void)0; // zero-count metadata/flag identity //413F3DF7
    FC_HISTORY_SOURCE_TRACE(0x413F3DFAu);(void)0; //413F3DFA
    FC_HISTORY_SOURCE_TRACE(0x413F3DFBu);(void)0; //413F3DFB
    FC_HISTORY_SOURCE_TRACE(0x413F3DFCu);(void)0; //413F3DFC
    FC_HISTORY_SOURCE_TRACE(0x413F3DFDu);(void)0; //413F3DFD
    FC_HISTORY_SOURCE_TRACE(0x413F3DFEu);(void)0; //413F3DFE
    FC_HISTORY_SOURCE_TRACE(0x413F3DFFu);(void)0; //413F3DFF
    FC_HISTORY_SOURCE_TRACE(0x413F3E00u);m.stack_put(esi+0xc0,eax); //413F3E00
    FC_HISTORY_SOURCE_TRACE(0x413F3E06u);ecx=m.stack_word(esi+0xc0); //413F3E06
    FC_HISTORY_SOURCE_TRACE(0x413F3E0Cu);eax=m.word(ecx); //413F3E0C
    FC_HISTORY_SOURCE_TRACE(0x413F3E0Eu);abi.push_word(edi); //413F3E0E
    FC_HISTORY_SOURCE_TRACE(0x413F3E0Fu);{const U table=eax.read(),target=m.word(table+0xCu);const auto child=abi.begin_call(0x413F3E0Fu,3);try{const CandidateNativePrimitiveEntry entry(child,abi);const auto result=components.generator.calls.entity_list_virtual0c_from_target_with_abi(entry,table,target);abi.complete_opaque_call(child);eax=result;}catch(...){abi.fail_opaque_call(child);throw;}} //413F3E0F
    FC_HISTORY_SOURCE_TRACE(0x413F3E12u);{const U left=eax,right=eax;flags=test_flags(left&right,32);} //413F3E12
    FC_HISTORY_SOURCE_TRACE(0x413F3E14u);ebx=m.stack_word(esi+0xc); //413F3E14
    FC_HISTORY_SOURCE_TRACE(0x413F3E17u);if(flags.zero)goto label_413F3B21; //413F3E17
    FC_HISTORY_SOURCE_TRACE(0x413F3E1Du);edi=eax; //413F3E1D
    FC_HISTORY_SOURCE_TRACE(0x413F3E1Fu);eax=m.word(eax); //413F3E1F
    FC_HISTORY_SOURCE_TRACE(0x413F3E21u);{const U left=eax,right=eax;flags=test_flags(left&right,32);} //413F3E21
    FC_HISTORY_SOURCE_TRACE(0x413F3E23u);if(!(!flags.zero))throw UnsupportedCandidateHistoryPath("native History selected index/property/PEB boundary");goto label_413F3E44; //413F3E23
label_413F3E44:;
    FC_HISTORY_SOURCE_TRACE(0x413F3E44u);ecx=edi; //413F3E44
    FC_HISTORY_SOURCE_TRACE(0x413F3E46u);{const U table=eax.read(),target=m.word(table+0x278u);const auto child=abi.begin_call(0x413F3E46u,6);try{const CandidateNativePrimitiveEntry entry(child,abi);const auto result=components.generator.calls.actor_virtual278_al_from_target_with_abi(entry,table,target);abi.complete_opaque_call(child);eax.write_masked(0xFFu,result);}catch(...){abi.fail_opaque_call(child);throw;}} //413F3E46
    FC_HISTORY_SOURCE_TRACE(0x413F3E4Cu);{const U left=eax.read_masked(0xFFu),right=eax.read_masked(0xFFu);flags=test_flags(left&right,8);} //413F3E4C
    FC_HISTORY_SOURCE_TRACE(0x413F3E4Eu);if(flags.zero)goto label_413F3B21; //413F3E4E
    FC_HISTORY_SOURCE_TRACE(0x413F3E54u);eax=edi; //413F3E54
    FC_HISTORY_SOURCE_TRACE(0x413F3E56u);edi=(ebp+8); //413F3E56
    FC_HISTORY_SOURCE_TRACE(0x413F3E59u);ecx=eax; //413F3E59
    FC_HISTORY_SOURCE_TRACE(0x413F3E5Bu);{const U left=ecx,right=8u;const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //413F3E5B
    FC_HISTORY_SOURCE_TRACE(0x413F3E5Eu);m.stack_put(esi+0x3c,eax); //413F3E5E
    FC_HISTORY_SOURCE_TRACE(0x413F3E61u);eax=m.word(eax+8); //413F3E61
    FC_HISTORY_SOURCE_TRACE(0x413F3E64u);{const U table=eax.read(),target=m.word(table+0x28u);const auto child=abi.begin_call(0x413F3E64u,3);try{const CandidateNativePrimitiveEntry entry(child,abi);const auto result=components.generator.calls.actor_index_virtual28_from_target_with_abi(entry,table,target);abi.complete_opaque_call(child);eax=result;}catch(...){abi.fail_opaque_call(child);throw;}} //413F3E64
    FC_HISTORY_SOURCE_TRACE(0x413F3E67u);{const U left=eax,right=eax;flags=test_flags(left&right,32);} //413F3E67
    FC_HISTORY_SOURCE_TRACE(0x413F3E69u);if(flags.zero||(flags.sign!=flags.overflow))throw UnsupportedCandidateHistoryPath("native History selected index/property/PEB boundary"); //413F3E69
    FC_HISTORY_SOURCE_TRACE(0x413F3E6Bu);ecx=m.word(0x4223ca04); //413F3E6B
    FC_HISTORY_SOURCE_TRACE(0x413F3E71u);{const U left=eax,right=m.word(ecx+0x18);flags=subtract_flags(left,right,0,32);} //413F3E71
    FC_HISTORY_SOURCE_TRACE(0x413F3E74u);if(!(flags.zero||(flags.sign!=flags.overflow)))throw UnsupportedCandidateHistoryPath("native History selected index/property/PEB boundary");goto label_413F3E9A; //413F3E74
label_413F3E9A:;
    FC_HISTORY_SOURCE_TRACE(0x413F3E9Au);{const U left=m.stack_byte(edi+4),right=0u;flags=subtract_flags(left,right,0,8);} //413F3E9A
    FC_HISTORY_SOURCE_TRACE(0x413F3E9Eu);if(flags.zero)goto label_413F3EA6; //413F3E9E
    FC_HISTORY_SOURCE_TRACE(0x413F3EA0u);xmm0=m.stack_s(edi); //413F3EA0
    FC_HISTORY_SOURCE_TRACE(0x413F3EA4u);goto label_413F3EC6; //413F3EA4
label_413F3EA6:;
    FC_HISTORY_SOURCE_TRACE(0x413F3EA6u);eax=m.word(0x4223ca04); //413F3EA6
    FC_HISTORY_SOURCE_TRACE(0x413F3EABu);xmm0=m.s(eax+0x20); //413F3EAB
    FC_HISTORY_SOURCE_TRACE(0x413F3EB0u);m.stack_put(esi+0x38,low(xmm0)); //413F3EB0
    FC_HISTORY_SOURCE_TRACE(0x413F3EB5u);{const auto child=abi.begin_call(0x413F3EB5u,5);candidate_history_time_with_abi_baseline_ordinary(child,abi,common,components.time,operands);} //413F3EB5
    FC_HISTORY_SOURCE_TRACE(0x413F3EBAu);xmm0=_mm_setzero_ps(); //413F3EBA
    FC_HISTORY_SOURCE_TRACE(0x413F3EBDu);xmm0=_mm_cvtsi32_ss(xmm0,si(eax)); //413F3EBD
    FC_HISTORY_SOURCE_TRACE(0x413F3EC1u);xmm0=_mm_mul_ss(xmm0,m.stack_s(esi+0x38)); //413F3EC1
label_413F3EC6:;
    FC_HISTORY_SOURCE_TRACE(0x413F3EC6u);m.stack_put(esi+0xb8,low(xmm0)); //413F3EC6
    FC_HISTORY_SOURCE_TRACE(0x413F3ECEu);m.stack_put_byte(esi+0xbc,1u); //413F3ECE
    FC_HISTORY_SOURCE_TRACE(0x413F3ED5u);{const U left=esp,right=0xcu;const U result=left-right;flags=subtract_flags(left,right,0,32);esp=result;} //413F3ED5
    FC_HISTORY_SOURCE_TRACE(0x413F3ED8u);xmm0=m.stack_p(esi+0xb8); //413F3ED8
    FC_HISTORY_SOURCE_TRACE(0x413F3EE0u);m.stack_put64(esp+4,low64(xmm0)); //413F3EE0
    FC_HISTORY_SOURCE_TRACE(0x413F3EE6u);edi=m.stack_word(esi+0x3c); //413F3EE6
    FC_HISTORY_SOURCE_TRACE(0x413F3EE9u);m.stack_put(esp,edi); //413F3EE9
    FC_HISTORY_SOURCE_TRACE(0x413F3EECu);ecx=(esi+0xc0); //413F3EEC
    FC_HISTORY_SOURCE_TRACE(0x413F3EF2u);{const auto child=abi.begin_call(0x413F3EF2u,5);construct_candidate_entry_state_with_abi_baseline_ordinary(child,abi,common,components.state,components.data,components.constructor);} //413F3EF2
    FC_HISTORY_SOURCE_TRACE(0x413F3EF7u);abi.push_word(m.word(ebx+0x3c)); //413F3EF7
    FC_HISTORY_SOURCE_TRACE(0x413F3EFAu);{const auto child=abi.begin_call(0x413F3EFAu,5);candidate_context_with_abi_ordinary(child,abi);} //413F3EFA
    FC_HISTORY_SOURCE_TRACE(0x413F3EFFu);{const U left=esp,right=4u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //413F3EFF
    FC_HISTORY_SOURCE_TRACE(0x413F3F02u);{const U left=eax,right=eax;flags=test_flags(left&right,32);} //413F3F02
    FC_HISTORY_SOURCE_TRACE(0x413F3F04u);if(flags.zero)goto label_413F3F6F; //413F3F04
    FC_HISTORY_SOURCE_TRACE(0x413F3F06u);{const U left=m.word(eax+0xb0),right=0u;flags=subtract_flags(left,right,0,32);} //413F3F06
    FC_HISTORY_SOURCE_TRACE(0x413F3F0Du);if(flags.zero)goto label_413F3F6F; //413F3F0D
    FC_HISTORY_SOURCE_TRACE(0x413F3F0Fu);ecx=m.word(eax+0xa4); //413F3F0F
    FC_HISTORY_SOURCE_TRACE(0x413F3F15u);edx=m.word(eax+0xa8); //413F3F15
    FC_HISTORY_SOURCE_TRACE(0x413F3F1Bu);{const U left=edx;const bool carry=flags.carry;flags=subtract_flags(left,1u);flags.carry=carry;edx=left-1u;} //413F3F1B
    FC_HISTORY_SOURCE_TRACE(0x413F3F1Cu);{const U left=edx,right=m.word(eax+0xac);const U result=left&right;flags=test_flags(result,32);edx=result;} //413F3F1C
    FC_HISTORY_SOURCE_TRACE(0x413F3F22u);ecx=m.word(ecx+edx*4); //413F3F22
    FC_HISTORY_SOURCE_TRACE(0x413F3F25u);edx=m.byte(ecx+0x38); //413F3F25
    FC_HISTORY_SOURCE_TRACE(0x413F3F29u);{const U left=edx.read_masked(0xFFu),right=1u;const U result=left&right;flags=test_flags(result,8);edx.write_masked(0xFFu,result);} //413F3F29
    FC_HISTORY_SOURCE_TRACE(0x413F3F2Cu);m.stack_put_byte(esi+0xc0,edx.read_masked(0xFFu)); //413F3F2C
    FC_HISTORY_SOURCE_TRACE(0x413F3F32u);xmm0=m.s(ecx+0x94); //413F3F32
    FC_HISTORY_SOURCE_TRACE(0x413F3F3Au);m.stack_put(esi+0xc8,low(xmm0)); //413F3F3A
    FC_HISTORY_SOURCE_TRACE(0x413F3F42u);xmm0=m.p(eax+0xb4); //413F3F42
    FC_HISTORY_SOURCE_TRACE(0x413F3F4Au);xmm0=_mm_shuffle_ps(xmm0,xmm0,0xe1); //413F3F4A
    FC_HISTORY_SOURCE_TRACE(0x413F3F4Eu);m.stack_put64(esi+0xcc,low64(xmm0)); //413F3F4E
    FC_HISTORY_SOURCE_TRACE(0x413F3F55u);xmm0=m.s(ecx+0x2c); //413F3F55
    FC_HISTORY_SOURCE_TRACE(0x413F3F5Au);m.stack_put(esi+0xe8,low(xmm0)); //413F3F5A
    FC_HISTORY_SOURCE_TRACE(0x413F3F62u);xmm0=m.s(ecx+0x28); //413F3F62
    FC_HISTORY_SOURCE_TRACE(0x413F3F67u);m.stack_put(esi+0xe4,low(xmm0)); //413F3F67
label_413F3F6F:;
    FC_HISTORY_SOURCE_TRACE(0x413F3F6Fu);xmm0=m.f(ebx+4); //413F3F6F
    FC_HISTORY_SOURCE_TRACE(0x413F3F73u);xmm1=m.s(ebx+0x38); //413F3F73
    FC_HISTORY_SOURCE_TRACE(0x413F3F78u);xmm1=_mm_shuffle_ps(xmm1,xmm0,0xd4); //413F3F78
    FC_HISTORY_SOURCE_TRACE(0x413F3F7Cu);xmm0=_mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(xmm0),_mm_castps_pd(m.f(ebx,true)))); //413F3F7C
    FC_HISTORY_SOURCE_TRACE(0x413F3F80u);xmm0=_mm_shuffle_ps(xmm0,xmm1,0x22); //413F3F80
    FC_HISTORY_SOURCE_TRACE(0x413F3F84u);m.stack_putf(esi+0xd4,xmm0,false); //413F3F84
    FC_HISTORY_SOURCE_TRACE(0x413F3F8Bu);eax=m.word(0x424b03a8); //413F3F8B
    FC_HISTORY_SOURCE_TRACE(0x413F3F90u);ecx=m.word(0x42518540); //413F3F90
    FC_HISTORY_SOURCE_TRACE(0x413F3F96u);edx=components.data.tls_array_word_for_fs2c_load(0x413F3F96u); //413F3F96
    FC_HISTORY_SOURCE_TRACE(0x413F3F9Du);ecx=m.word(edx+ecx*4); //413F3F9D
    FC_HISTORY_SOURCE_TRACE(0x413F3FA0u);{const U left=eax,right=m.word(ecx+8);flags=subtract_flags(left,right,0,32);} //413F3FA0
    FC_HISTORY_SOURCE_TRACE(0x413F3FA6u);if(!flags.zero&&(flags.sign==flags.overflow))throw UnsupportedCandidateHistoryPath("native History selected index/property/PEB boundary"); //413F3FA6
    FC_HISTORY_SOURCE_TRACE(0x413F3FACu);eax=m.word(0x424f4ae8); //413F3FAC
    FC_HISTORY_SOURCE_TRACE(0x413F3FB1u);{const U left=eax,right=eax;flags=test_flags(left&right,32);} //413F3FB1
    FC_HISTORY_SOURCE_TRACE(0x413F3FB3u);if(!flags.zero)goto label_413F4313; //413F3FB3
    FC_HISTORY_SOURCE_TRACE(0x413F3FB9u);m.stack_put(esi+0x14,0x7e88b12u); //413F3FB9
    FC_HISTORY_SOURCE_TRACE(0x413F3FC0u);m.stack_put(esi+0x10,0x19478b7cu); //413F3FC0
    FC_HISTORY_SOURCE_TRACE(0x413F3FC7u);eax=m.stack_word(esi+0x10); //413F3FC7
    FC_HISTORY_SOURCE_TRACE(0x413F3FCAu);ecx=m.stack_word(esi+0x14); //413F3FCA
    FC_HISTORY_SOURCE_TRACE(0x413F3FCDu);m.stack_put(esi+0x94,ecx); //413F3FCD
    FC_HISTORY_SOURCE_TRACE(0x413F3FD3u);m.stack_put(esi+0x90,eax); //413F3FD3
    FC_HISTORY_SOURCE_TRACE(0x413F3FD9u);m.stack_put(esi+0x14,0xd72a9100u); //413F3FD9
    FC_HISTORY_SOURCE_TRACE(0x413F3FE0u);m.stack_put(esi+0x10,0x6b13e33fu); //413F3FE0
    FC_HISTORY_SOURCE_TRACE(0x413F3FE7u);eax=m.stack_word(esi+0x10); //413F3FE7
    FC_HISTORY_SOURCE_TRACE(0x413F3FEAu);ecx=m.stack_word(esi+0x14); //413F3FEA
    FC_HISTORY_SOURCE_TRACE(0x413F3FEDu);m.stack_put(esi+0x9c,ecx); //413F3FED
    FC_HISTORY_SOURCE_TRACE(0x413F3FF3u);m.stack_put(esi+0x98,eax); //413F3FF3
    FC_HISTORY_SOURCE_TRACE(0x413F3FF9u);m.stack_put(esi+0x14,0x54d79895u); //413F3FF9
    FC_HISTORY_SOURCE_TRACE(0x413F4000u);m.stack_put(esi+0x10,0xa3910205u); //413F4000
    FC_HISTORY_SOURCE_TRACE(0x413F4007u);eax=m.stack_word(esi+0x10); //413F4007
    FC_HISTORY_SOURCE_TRACE(0x413F400Au);ecx=m.stack_word(esi+0x14); //413F400A
    FC_HISTORY_SOURCE_TRACE(0x413F400Du);m.stack_put(esi+0xa4,ecx); //413F400D
    FC_HISTORY_SOURCE_TRACE(0x413F4013u);m.stack_put(esi+0xa0,eax); //413F4013
    FC_HISTORY_SOURCE_TRACE(0x413F4019u);m.stack_put(esi+0x14,0xf19adca4u); //413F4019
    FC_HISTORY_SOURCE_TRACE(0x413F4020u);m.stack_put(esi+0x10,0xf060f3d8u); //413F4020
    FC_HISTORY_SOURCE_TRACE(0x413F4027u);eax=m.stack_word(esi+0x10); //413F4027
    FC_HISTORY_SOURCE_TRACE(0x413F402Au);ecx=m.stack_word(esi+0x14); //413F402A
    FC_HISTORY_SOURCE_TRACE(0x413F402Du);m.stack_put(esi+0xac,ecx); //413F402D
    FC_HISTORY_SOURCE_TRACE(0x413F4033u);m.stack_put(esi+0xa8,eax); //413F4033
    FC_HISTORY_SOURCE_TRACE(0x413F4039u);m.stack_put(esi+0x14,0x7380ec7bu); //413F4039
    FC_HISTORY_SOURCE_TRACE(0x413F4040u);m.stack_put(esi+0x10,0x552fd411u); //413F4040
    FC_HISTORY_SOURCE_TRACE(0x413F4047u);eax=m.stack_word(esi+0x10); //413F4047
    FC_HISTORY_SOURCE_TRACE(0x413F404Au);ecx=m.stack_word(esi+0x14); //413F404A
    FC_HISTORY_SOURCE_TRACE(0x413F404Du);m.stack_put(esi+0x14,ecx); //413F404D
    FC_HISTORY_SOURCE_TRACE(0x413F4050u);m.stack_put(esi+0x10,eax); //413F4050
    FC_HISTORY_SOURCE_TRACE(0x413F4053u);m.stack_put(esi+0x74,0xbe4df872u); //413F4053
    FC_HISTORY_SOURCE_TRACE(0x413F405Au);m.stack_put(esi+0x70,0x24748d56u); //413F405A
    FC_HISTORY_SOURCE_TRACE(0x413F4061u);eax=m.stack_word(esi+0x70); //413F4061
    FC_HISTORY_SOURCE_TRACE(0x413F4064u);ecx=m.stack_word(esi+0x74); //413F4064
    FC_HISTORY_SOURCE_TRACE(0x413F4067u);m.stack_put(esi+0x1c,ecx); //413F4067
    FC_HISTORY_SOURCE_TRACE(0x413F406Au);m.stack_put(esi+0x18,eax); //413F406A
    FC_HISTORY_SOURCE_TRACE(0x413F406Du);m.stack_put(esi+0x74,0x54d79895u); //413F406D
    FC_HISTORY_SOURCE_TRACE(0x413F4074u);m.stack_put(esi+0x70,0xa391026bu); //413F4074
    FC_HISTORY_SOURCE_TRACE(0x413F407Bu);eax=m.stack_word(esi+0x70); //413F407B
    FC_HISTORY_SOURCE_TRACE(0x413F407Eu);ecx=m.stack_word(esi+0x74); //413F407E
    FC_HISTORY_SOURCE_TRACE(0x413F4081u);m.stack_put(esi+0x24,ecx); //413F4081
    FC_HISTORY_SOURCE_TRACE(0x413F4084u);m.stack_put(esi+0x20,eax); //413F4084
    FC_HISTORY_SOURCE_TRACE(0x413F4087u);m.stack_put(esi+0x74,0xf19adca4u); //413F4087
    FC_HISTORY_SOURCE_TRACE(0x413F408Eu);m.stack_put(esi+0x70,0xf060f3d8u); //413F408E
    FC_HISTORY_SOURCE_TRACE(0x413F4095u);eax=m.stack_word(esi+0x70); //413F4095
    FC_HISTORY_SOURCE_TRACE(0x413F4098u);ecx=m.stack_word(esi+0x74); //413F4098
    FC_HISTORY_SOURCE_TRACE(0x413F409Bu);m.stack_put(esi+0x2c,ecx); //413F409B
    FC_HISTORY_SOURCE_TRACE(0x413F409Eu);m.stack_put(esi+0x28,eax); //413F409E
    FC_HISTORY_SOURCE_TRACE(0x413F40A1u);eax=(esi+0x10); //413F40A1
    FC_HISTORY_SOURCE_TRACE(0x413F40A4u);m.stack_put(esi+0x70,eax); //413F40A4
    FC_HISTORY_SOURCE_TRACE(0x413F40A7u);m.stack_put(esi+0x74,0u); //413F40A7
    FC_HISTORY_SOURCE_TRACE(0x413F40AEu);ecx=m.stack_word(esi+0x70); //413F40AE
    FC_HISTORY_SOURCE_TRACE(0x413F40B1u);edx=m.stack_word(esi+0x74); //413F40B1
    FC_HISTORY_SOURCE_TRACE(0x413F40B4u);xmm0=m.stack_f(esi+0x90,true); //413F40B4
    FC_HISTORY_SOURCE_TRACE(0x413F40BBu);xmm0=_mm_xor_ps(xmm0,m.stack_f(ecx,true)); //413F40BB
    FC_HISTORY_SOURCE_TRACE(0x413F40BEu);m.stack_putf(esi+0x90,xmm0,true); //413F40BE
    FC_HISTORY_SOURCE_TRACE(0x413F40C5u);xmm0=m.stack_f(esi+0xa0,true); //413F40C5
    FC_HISTORY_SOURCE_TRACE(0x413F40CCu);xmm0=_mm_xor_ps(xmm0,m.stack_f(ecx+0x10,true)); //413F40CC
    FC_HISTORY_SOURCE_TRACE(0x413F40D0u);m.stack_putf(esi+0xa0,xmm0,true); //413F40D0
    FC_HISTORY_SOURCE_TRACE(0x413F40D7u);m.stack_put(esi+0x14,0x32e59f1au); //413F40D7
    FC_HISTORY_SOURCE_TRACE(0x413F40DEu);m.stack_put(esi+0x10,0x17708055u); //413F40DE
    FC_HISTORY_SOURCE_TRACE(0x413F40E5u);ecx=m.stack_word(esi+0x10); //413F40E5
    FC_HISTORY_SOURCE_TRACE(0x413F40E8u);edx=m.stack_word(esi+0x14); //413F40E8
    FC_HISTORY_SOURCE_TRACE(0x413F40EBu);m.stack_put(esi+0x74,edx); //413F40EB
    FC_HISTORY_SOURCE_TRACE(0x413F40EEu);m.stack_put(esi+0x70,ecx); //413F40EE
    FC_HISTORY_SOURCE_TRACE(0x413F40F1u);m.stack_put(esi+0x14,0xd9239106u); //413F40F1
    FC_HISTORY_SOURCE_TRACE(0x413F40F8u);m.stack_put(esi+0x10,0x4519e438u); //413F40F8
    FC_HISTORY_SOURCE_TRACE(0x413F40FFu);ecx=m.stack_word(esi+0x10); //413F40FF
    FC_HISTORY_SOURCE_TRACE(0x413F4102u);edx=m.stack_word(esi+0x14); //413F4102
    FC_HISTORY_SOURCE_TRACE(0x413F4105u);m.stack_put(esi+0x7c,edx); //413F4105
    FC_HISTORY_SOURCE_TRACE(0x413F4108u);m.stack_put(esi+0x78,ecx); //413F4108
    FC_HISTORY_SOURCE_TRACE(0x413F410Bu);m.stack_put(esi+0x14,0x54d79895u); //413F410B
    FC_HISTORY_SOURCE_TRACE(0x413F4112u);m.stack_put(esi+0x10,0xa391026bu); //413F4112
    FC_HISTORY_SOURCE_TRACE(0x413F4119u);ecx=m.stack_word(esi+0x10); //413F4119
    FC_HISTORY_SOURCE_TRACE(0x413F411Cu);edx=m.stack_word(esi+0x14); //413F411C
    FC_HISTORY_SOURCE_TRACE(0x413F411Fu);m.stack_put(esi+0x84,edx); //413F411F
    FC_HISTORY_SOURCE_TRACE(0x413F4125u);m.stack_put(esi+0x80,ecx); //413F4125
    FC_HISTORY_SOURCE_TRACE(0x413F412Bu);m.stack_put(esi+0x14,0xf19adca4u); //413F412B
    FC_HISTORY_SOURCE_TRACE(0x413F4132u);m.stack_put(esi+0x10,0xf060f3d8u); //413F4132
    FC_HISTORY_SOURCE_TRACE(0x413F4139u);ecx=m.stack_word(esi+0x10); //413F4139
    FC_HISTORY_SOURCE_TRACE(0x413F413Cu);edx=m.stack_word(esi+0x14); //413F413C
    FC_HISTORY_SOURCE_TRACE(0x413F413Fu);m.stack_put(esi+0x8c,edx); //413F413F
    FC_HISTORY_SOURCE_TRACE(0x413F4145u);m.stack_put(esi+0x88,ecx); //413F4145
    FC_HISTORY_SOURCE_TRACE(0x413F414Bu);m.stack_put(esi+0x14,0x7380ec7bu); //413F414B
    FC_HISTORY_SOURCE_TRACE(0x413F4152u);m.stack_put(esi+0x10,0x552fd411u); //413F4152
    FC_HISTORY_SOURCE_TRACE(0x413F4159u);ecx=m.stack_word(esi+0x10); //413F4159
    FC_HISTORY_SOURCE_TRACE(0x413F415Cu);edx=m.stack_word(esi+0x14); //413F415C
    FC_HISTORY_SOURCE_TRACE(0x413F415Fu);m.stack_put(esi+0x14,edx); //413F415F
    FC_HISTORY_SOURCE_TRACE(0x413F4162u);m.stack_put(esi+0x10,ecx); //413F4162
    FC_HISTORY_SOURCE_TRACE(0x413F4165u);m.stack_put(esi+0x44,0xbe4df872u); //413F4165
    FC_HISTORY_SOURCE_TRACE(0x413F416Cu);m.stack_put(esi+0x40,0x24748d56u); //413F416C
    FC_HISTORY_SOURCE_TRACE(0x413F4173u);ecx=m.stack_word(esi+0x40); //413F4173
    FC_HISTORY_SOURCE_TRACE(0x413F4176u);edx=m.stack_word(esi+0x44); //413F4176
    FC_HISTORY_SOURCE_TRACE(0x413F4179u);m.stack_put(esi+0x1c,edx); //413F4179
    FC_HISTORY_SOURCE_TRACE(0x413F417Cu);m.stack_put(esi+0x18,ecx); //413F417C
    FC_HISTORY_SOURCE_TRACE(0x413F417Fu);m.stack_put(esi+0x44,0x54d79895u); //413F417F
    FC_HISTORY_SOURCE_TRACE(0x413F4186u);m.stack_put(esi+0x40,0xa391026bu); //413F4186
    FC_HISTORY_SOURCE_TRACE(0x413F418Du);ecx=m.stack_word(esi+0x40); //413F418D
    FC_HISTORY_SOURCE_TRACE(0x413F4190u);edx=m.stack_word(esi+0x44); //413F4190
    FC_HISTORY_SOURCE_TRACE(0x413F4193u);m.stack_put(esi+0x24,edx); //413F4193
    FC_HISTORY_SOURCE_TRACE(0x413F4196u);m.stack_put(esi+0x20,ecx); //413F4196
    FC_HISTORY_SOURCE_TRACE(0x413F4199u);m.stack_put(esi+0x44,0xf19adca4u); //413F4199
    FC_HISTORY_SOURCE_TRACE(0x413F41A0u);m.stack_put(esi+0x40,0xf060f3d8u); //413F41A0
    FC_HISTORY_SOURCE_TRACE(0x413F41A7u);ecx=m.stack_word(esi+0x40); //413F41A7
    FC_HISTORY_SOURCE_TRACE(0x413F41AAu);edx=m.stack_word(esi+0x44); //413F41AA
    FC_HISTORY_SOURCE_TRACE(0x413F41ADu);m.stack_put(esi+0x2c,edx); //413F41AD
    FC_HISTORY_SOURCE_TRACE(0x413F41B0u);m.stack_put(esi+0x28,ecx); //413F41B0
    FC_HISTORY_SOURCE_TRACE(0x413F41B3u);m.stack_put(esi+0x40,eax); //413F41B3
    FC_HISTORY_SOURCE_TRACE(0x413F41B6u);m.stack_put(esi+0x44,0u); //413F41B6
    FC_HISTORY_SOURCE_TRACE(0x413F41BDu);ecx=m.stack_word(esi+0x40); //413F41BD
    FC_HISTORY_SOURCE_TRACE(0x413F41C0u);edx=m.stack_word(esi+0x44); //413F41C0
    FC_HISTORY_SOURCE_TRACE(0x413F41C3u);xmm0=m.stack_f(esi+0x70,true); //413F41C3
    FC_HISTORY_SOURCE_TRACE(0x413F41C7u);xmm0=_mm_xor_ps(xmm0,m.stack_f(ecx,true)); //413F41C7
    FC_HISTORY_SOURCE_TRACE(0x413F41CAu);m.stack_putf(esi+0x70,xmm0,true); //413F41CA
    FC_HISTORY_SOURCE_TRACE(0x413F41CEu);xmm0=m.stack_f(esi+0x80,true); //413F41CE
    FC_HISTORY_SOURCE_TRACE(0x413F41D5u);xmm0=_mm_xor_ps(xmm0,m.stack_f(ecx+0x10,true)); //413F41D5
    FC_HISTORY_SOURCE_TRACE(0x413F41D9u);m.stack_putf(esi+0x80,xmm0,true); //413F41D9
    FC_HISTORY_SOURCE_TRACE(0x413F41E0u);m.stack_put(esi+0x14,0x1ae4990fu); //413F41E0
    FC_HISTORY_SOURCE_TRACE(0x413F41E7u);m.stack_put(esi+0x10,0x65f8b7cu); //413F41E7
    FC_HISTORY_SOURCE_TRACE(0x413F41EEu);ecx=m.stack_word(esi+0x10); //413F41EE
    FC_HISTORY_SOURCE_TRACE(0x413F41F1u);edx=m.stack_word(esi+0x14); //413F41F1
    FC_HISTORY_SOURCE_TRACE(0x413F41F4u);m.stack_put(esi+0x44,edx); //413F41F4
    FC_HISTORY_SOURCE_TRACE(0x413F41F7u);m.stack_put(esi+0x40,ecx); //413F41F7
    FC_HISTORY_SOURCE_TRACE(0x413F41FAu);m.stack_put(esi+0x14,0xbe4df872u); //413F41FA
    FC_HISTORY_SOURCE_TRACE(0x413F4201u);m.stack_put(esi+0x10,0x5610c539u); //413F4201
    FC_HISTORY_SOURCE_TRACE(0x413F4208u);ecx=m.stack_word(esi+0x10); //413F4208
    FC_HISTORY_SOURCE_TRACE(0x413F420Bu);edx=m.stack_word(esi+0x14); //413F420B
    FC_HISTORY_SOURCE_TRACE(0x413F420Eu);m.stack_put(esi+0x4c,edx); //413F420E
    FC_HISTORY_SOURCE_TRACE(0x413F4211u);m.stack_put(esi+0x48,ecx); //413F4211
    FC_HISTORY_SOURCE_TRACE(0x413F4214u);m.stack_put(esi+0x14,0x7380ec7bu); //413F4214
    FC_HISTORY_SOURCE_TRACE(0x413F421Bu);m.stack_put(esi+0x10,0x552fd411u); //413F421B
    FC_HISTORY_SOURCE_TRACE(0x413F4222u);ecx=m.stack_word(esi+0x10); //413F4222
    FC_HISTORY_SOURCE_TRACE(0x413F4225u);edx=m.stack_word(esi+0x14); //413F4225
    FC_HISTORY_SOURCE_TRACE(0x413F4228u);m.stack_put(esi+0x14,edx); //413F4228
    FC_HISTORY_SOURCE_TRACE(0x413F422Bu);m.stack_put(esi+0x10,ecx); //413F422B
    FC_HISTORY_SOURCE_TRACE(0x413F422Eu);m.stack_put(esi+0x64,0xbe4df872u); //413F422E
    FC_HISTORY_SOURCE_TRACE(0x413F4235u);m.stack_put(esi+0x60,0x24748d56u); //413F4235
    FC_HISTORY_SOURCE_TRACE(0x413F423Cu);ecx=m.stack_word(esi+0x60); //413F423C
    FC_HISTORY_SOURCE_TRACE(0x413F423Fu);edx=m.stack_word(esi+0x64); //413F423F
    FC_HISTORY_SOURCE_TRACE(0x413F4242u);m.stack_put(esi+0x1c,edx); //413F4242
    FC_HISTORY_SOURCE_TRACE(0x413F4245u);m.stack_put(esi+0x18,ecx); //413F4245
    FC_HISTORY_SOURCE_TRACE(0x413F4248u);m.stack_put(esi+0x60,eax); //413F4248
    FC_HISTORY_SOURCE_TRACE(0x413F424Bu);m.stack_put(esi+0x64,0u); //413F424B
    FC_HISTORY_SOURCE_TRACE(0x413F4252u);ecx=m.stack_word(esi+0x60); //413F4252
    FC_HISTORY_SOURCE_TRACE(0x413F4255u);edx=m.stack_word(esi+0x64); //413F4255
    FC_HISTORY_SOURCE_TRACE(0x413F4258u);xmm0=m.stack_f(esi+0x40,true); //413F4258
    FC_HISTORY_SOURCE_TRACE(0x413F425Cu);xmm0=_mm_xor_ps(xmm0,m.stack_f(ecx,true)); //413F425C
    FC_HISTORY_SOURCE_TRACE(0x413F425Fu);m.stack_putf(esi+0x40,xmm0,true); //413F425F
    FC_HISTORY_SOURCE_TRACE(0x413F4263u);m.stack_put(esi+0x14,0xa5cc08u); //413F4263
    FC_HISTORY_SOURCE_TRACE(0x413F426Au);m.stack_put(esi+0x10,0x700fa734u); //413F426A
    FC_HISTORY_SOURCE_TRACE(0x413F4271u);ecx=m.stack_word(esi+0x10); //413F4271
    FC_HISTORY_SOURCE_TRACE(0x413F4274u);edx=m.stack_word(esi+0x14); //413F4274
    FC_HISTORY_SOURCE_TRACE(0x413F4277u);m.stack_put(esi+0x64,edx); //413F4277
    FC_HISTORY_SOURCE_TRACE(0x413F427Au);m.stack_put(esi+0x60,ecx); //413F427A
    FC_HISTORY_SOURCE_TRACE(0x413F427Du);m.stack_put(esi+0x14,0xbe4df242u); //413F427D
    FC_HISTORY_SOURCE_TRACE(0x413F4284u);m.stack_put(esi+0x10,0x407e476u); //413F4284
    FC_HISTORY_SOURCE_TRACE(0x413F428Bu);ecx=m.stack_word(esi+0x10); //413F428B
    FC_HISTORY_SOURCE_TRACE(0x413F428Eu);edx=m.stack_word(esi+0x14); //413F428E
    FC_HISTORY_SOURCE_TRACE(0x413F4291u);m.stack_put(esi+0x6c,edx); //413F4291
    FC_HISTORY_SOURCE_TRACE(0x413F4294u);m.stack_put(esi+0x68,ecx); //413F4294
    FC_HISTORY_SOURCE_TRACE(0x413F4297u);m.stack_put(esi+0x14,0x7380ec7bu); //413F4297
    FC_HISTORY_SOURCE_TRACE(0x413F429Eu);m.stack_put(esi+0x10,0x552fd411u); //413F429E
    FC_HISTORY_SOURCE_TRACE(0x413F42A5u);ecx=m.stack_word(esi+0x10); //413F42A5
    FC_HISTORY_SOURCE_TRACE(0x413F42A8u);edx=m.stack_word(esi+0x14); //413F42A8
    FC_HISTORY_SOURCE_TRACE(0x413F42ABu);m.stack_put(esi+0x14,edx); //413F42AB
    FC_HISTORY_SOURCE_TRACE(0x413F42AEu);m.stack_put(esi+0x10,ecx); //413F42AE
    FC_HISTORY_SOURCE_TRACE(0x413F42B1u);m.stack_put(esi+0x5c,0xbe4df872u); //413F42B1
    FC_HISTORY_SOURCE_TRACE(0x413F42B8u);m.stack_put(esi+0x58,0x24748d56u); //413F42B8
    FC_HISTORY_SOURCE_TRACE(0x413F42BFu);ecx=m.stack_word(esi+0x58); //413F42BF
    FC_HISTORY_SOURCE_TRACE(0x413F42C2u);edx=m.stack_word(esi+0x5c); //413F42C2
    FC_HISTORY_SOURCE_TRACE(0x413F42C5u);m.stack_put(esi+0x1c,edx); //413F42C5
    FC_HISTORY_SOURCE_TRACE(0x413F42C8u);m.stack_put(esi+0x18,ecx); //413F42C8
    FC_HISTORY_SOURCE_TRACE(0x413F42CBu);m.stack_put(esi+0x58,eax); //413F42CB
    FC_HISTORY_SOURCE_TRACE(0x413F42CEu);m.stack_put(esi+0x5c,0u); //413F42CE
    FC_HISTORY_SOURCE_TRACE(0x413F42D5u);eax=m.stack_word(esi+0x58); //413F42D5
    FC_HISTORY_SOURCE_TRACE(0x413F42D8u);ecx=m.stack_word(esi+0x5c); //413F42D8
    FC_HISTORY_SOURCE_TRACE(0x413F42DBu);xmm0=m.stack_f(esi+0x60,true); //413F42DB
    FC_HISTORY_SOURCE_TRACE(0x413F42DFu);xmm0=_mm_xor_ps(xmm0,m.stack_f(eax,true)); //413F42DF
    FC_HISTORY_SOURCE_TRACE(0x413F42E2u);m.stack_putf(esi+0x60,xmm0,true); //413F42E2
    FC_HISTORY_SOURCE_TRACE(0x413F42E6u);m.stack_put(esi+0x108,0xffffffffu); //413F42E6
    FC_HISTORY_SOURCE_TRACE(0x413F42F0u);eax=(esi+0x90); //413F42F0
    FC_HISTORY_SOURCE_TRACE(0x413F42F6u);ecx=(esi+0x70); //413F42F6
    FC_HISTORY_SOURCE_TRACE(0x413F42F9u);edx=(esi+0x40); //413F42F9
    FC_HISTORY_SOURCE_TRACE(0x413F42FCu);edi=(esi+0x60); //413F42FC
    FC_HISTORY_SOURCE_TRACE(0x413F42FFu);abi.push_word(eax); //413F42FF
    FC_HISTORY_SOURCE_TRACE(0x413F4300u);abi.push_word(ecx); //413F4300
    FC_HISTORY_SOURCE_TRACE(0x413F4301u);abi.push_word(edx); //413F4301
    FC_HISTORY_SOURCE_TRACE(0x413F4302u);abi.push_word(edi); //413F4302
    FC_HISTORY_SOURCE_TRACE(0x413F4303u);edi=m.stack_word(esi+0x3c); //413F4303
    FC_HISTORY_SOURCE_TRACE(0x413F4306u);{const auto child=abi.begin_call(0x413F4306u,5);try{const CandidateNativePrimitiveEntry entry(child,abi);components.state.format_41bc0660_with_native_entry(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //413F4306
    FC_HISTORY_SOURCE_TRACE(0x413F430Bu);{const U left=esp,right=0x10u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //413F430B
    FC_HISTORY_SOURCE_TRACE(0x413F430Eu);eax=m.word(0x424f4ae8); //413F430E
label_413F4313:;
    FC_HISTORY_SOURCE_TRACE(0x413F4313u);eax=m.word(eax+edi); //413F4313
    FC_HISTORY_SOURCE_TRACE(0x413F4316u);ecx=0x1800u; //413F4316
    FC_HISTORY_SOURCE_TRACE(0x413F431Bu);{const U left=eax,right=eax;flags=test_flags(left&right,32);} //413F431B
    FC_HISTORY_SOURCE_TRACE(0x413F431Du);if(flags.zero)goto label_413F4348; //413F431D
    FC_HISTORY_SOURCE_TRACE(0x413F431Fu);eax=m.word(eax); //413F431F
    FC_HISTORY_SOURCE_TRACE(0x413F4321u);{const U left=eax,right=eax;flags=test_flags(left&right,32);} //413F4321
    FC_HISTORY_SOURCE_TRACE(0x413F4323u);if(flags.zero)goto label_413F4348; //413F4323
    FC_HISTORY_SOURCE_TRACE(0x413F4325u);eax=m.word(eax+0x9c); //413F4325
    FC_HISTORY_SOURCE_TRACE(0x413F432Bu);{const U left=eax,right=0x80u;flags=subtract_flags(left,right,0,32);} //413F432B
    FC_HISTORY_SOURCE_TRACE(0x413F4330u);ecx=0x80u; //413F4330
    FC_HISTORY_SOURCE_TRACE(0x413F4335u);if(flags.sign!=flags.overflow){ecx=eax;} //413F4335
    FC_HISTORY_SOURCE_TRACE(0x413F4338u);ecx=shifted_left(ecx,4u,flags); //413F4338
    FC_HISTORY_SOURCE_TRACE(0x413F433Bu);ecx=(ecx+ecx*2); //413F433B
    FC_HISTORY_SOURCE_TRACE(0x413F433Eu);m.stack_put(esi+0x108,0xffffffffu); //413F433E
label_413F4348:;
    FC_HISTORY_SOURCE_TRACE(0x413F4348u);m.stack_put(esi+0x38,ecx); //413F4348
    FC_HISTORY_SOURCE_TRACE(0x413F434Bu);eax=m.stack_word(esi+0xc); //413F434B
    FC_HISTORY_SOURCE_TRACE(0x413F434Eu);ebx=(eax+0x78c0); //413F434E
    FC_HISTORY_SOURCE_TRACE(0x413F4354u);eax=m.stack_word(esi+0xc); //413F4354
    FC_HISTORY_SOURCE_TRACE(0x413F4357u);{const U left=eax,right=0xc0u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //413F4357
    FC_HISTORY_SOURCE_TRACE(0x413F435Cu);abi.push_word(ecx); //413F435C
    FC_HISTORY_SOURCE_TRACE(0x413F435Du);abi.push_word(eax); //413F435D
    FC_HISTORY_SOURCE_TRACE(0x413F435Eu);abi.push_word(ebx); //413F435E
    FC_HISTORY_SOURCE_TRACE(0x413F435Fu);{const auto child=abi.begin_call(0x413F435Fu,5);try{const CandidateNativePrimitiveEntry entry(child,abi);components.generator.calls.copy_4200c9a0_with_abi(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //413F435F
    FC_HISTORY_SOURCE_TRACE(0x413F4364u);{const U left=esp,right=0xcu;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //413F4364
    FC_HISTORY_SOURCE_TRACE(0x413F4367u);m.stack_put(esi+0x108,0xffffffffu); //413F4367
    FC_HISTORY_SOURCE_TRACE(0x413F4371u);edi=m.stack_word(esi+0x3c); //413F4371
    FC_HISTORY_SOURCE_TRACE(0x413F4374u);ecx=edi; //413F4374
    FC_HISTORY_SOURCE_TRACE(0x413F4376u);eax=(esi+0xc0); //413F4376
    FC_HISTORY_SOURCE_TRACE(0x413F437Cu);abi.push_word(eax); //413F437C
    FC_HISTORY_SOURCE_TRACE(0x413F437Du);abi.push_word(0x7ff00u); //413F437D
    FC_HISTORY_SOURCE_TRACE(0x413F4382u);abi.push_word(ebx); //413F4382
    FC_HISTORY_SOURCE_TRACE(0x413F4383u);ebx=m.stack_word(esi+0xc); //413F4383
    FC_HISTORY_SOURCE_TRACE(0x413F4386u);{const auto child=abi.begin_call(0x413F4386u,5);process_candidate_entry_matrices_with_abi_ordinary(child,parent_origin,abi,common,components.state,components.leaf,components.data);} //413F4386
    FC_HISTORY_SOURCE_TRACE(0x413F438Bu);eax=m.word(ebx+0xb0); //413F438B
    FC_HISTORY_SOURCE_TRACE(0x413F4391u);{const U left=eax.read_masked(0xFFu),right=0x20u;flags=test_flags(left&right,8);} //413F4391
    FC_HISTORY_SOURCE_TRACE(0x413F4393u);if(flags.zero)goto label_413F4445; //413F4393
    FC_HISTORY_SOURCE_TRACE(0x413F4399u);eax=m.stack_word(esi+0xc); //413F4399
    FC_HISTORY_SOURCE_TRACE(0x413F439Cu);ebx=(eax+0x90c0); //413F439C
    FC_HISTORY_SOURCE_TRACE(0x413F43A2u);eax=m.stack_word(esi+0xc); //413F43A2
    FC_HISTORY_SOURCE_TRACE(0x413F43A5u);{const U left=eax,right=0x18c0u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //413F43A5
    FC_HISTORY_SOURCE_TRACE(0x413F43AAu);abi.push_word(m.stack_word(esi+0x38)); //413F43AA
    FC_HISTORY_SOURCE_TRACE(0x413F43ADu);abi.push_word(eax); //413F43AD
    FC_HISTORY_SOURCE_TRACE(0x413F43AEu);abi.push_word(ebx); //413F43AE
    FC_HISTORY_SOURCE_TRACE(0x413F43AFu);{const auto child=abi.begin_call(0x413F43AFu,5);try{const CandidateNativePrimitiveEntry entry(child,abi);components.generator.calls.copy_4200c9a0_with_abi(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //413F43AF
    FC_HISTORY_SOURCE_TRACE(0x413F43B4u);{const U left=esp,right=0xcu;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //413F43B4
    FC_HISTORY_SOURCE_TRACE(0x413F43B7u);ecx=edi; //413F43B7
    FC_HISTORY_SOURCE_TRACE(0x413F43B9u);eax=(esi+0xc0); //413F43B9
    FC_HISTORY_SOURCE_TRACE(0x413F43BFu);abi.push_word(eax); //413F43BF
    FC_HISTORY_SOURCE_TRACE(0x413F43C0u);abi.push_word(0x7ff00u); //413F43C0
    FC_HISTORY_SOURCE_TRACE(0x413F43C5u);abi.push_word(ebx); //413F43C5
    FC_HISTORY_SOURCE_TRACE(0x413F43C6u);{const auto child=abi.begin_call(0x413F43C6u,5);process_candidate_entry_matrices_with_abi_ordinary(child,parent_origin,abi,common,components.state,components.leaf,components.data);} //413F43C6
    FC_HISTORY_SOURCE_TRACE(0x413F43CBu);eax=m.stack_word(esi+0xc); //413F43CB
    FC_HISTORY_SOURCE_TRACE(0x413F43CEu);ebx=(eax+0xa8c0); //413F43CE
    FC_HISTORY_SOURCE_TRACE(0x413F43D4u);eax=m.stack_word(esi+0xc); //413F43D4
    FC_HISTORY_SOURCE_TRACE(0x413F43D7u);{const U left=eax,right=0x30c0u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //413F43D7
    FC_HISTORY_SOURCE_TRACE(0x413F43DCu);abi.push_word(m.stack_word(esi+0x38)); //413F43DC
    FC_HISTORY_SOURCE_TRACE(0x413F43DFu);abi.push_word(eax); //413F43DF
    FC_HISTORY_SOURCE_TRACE(0x413F43E0u);abi.push_word(ebx); //413F43E0
    FC_HISTORY_SOURCE_TRACE(0x413F43E1u);{const auto child=abi.begin_call(0x413F43E1u,5);try{const CandidateNativePrimitiveEntry entry(child,abi);components.generator.calls.copy_4200c9a0_with_abi(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //413F43E1
    FC_HISTORY_SOURCE_TRACE(0x413F43E6u);{const U left=esp,right=0xcu;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //413F43E6
    FC_HISTORY_SOURCE_TRACE(0x413F43E9u);ecx=edi; //413F43E9
    FC_HISTORY_SOURCE_TRACE(0x413F43EBu);eax=(esi+0xc0); //413F43EB
    FC_HISTORY_SOURCE_TRACE(0x413F43F1u);abi.push_word(eax); //413F43F1
    FC_HISTORY_SOURCE_TRACE(0x413F43F2u);abi.push_word(0x7ff00u); //413F43F2
    FC_HISTORY_SOURCE_TRACE(0x413F43F7u);abi.push_word(ebx); //413F43F7
    FC_HISTORY_SOURCE_TRACE(0x413F43F8u);ebx=m.stack_word(esi+0xc); //413F43F8
    FC_HISTORY_SOURCE_TRACE(0x413F43FBu);{const auto child=abi.begin_call(0x413F43FBu,5);process_candidate_entry_matrices_with_abi_ordinary(child,parent_origin,abi,common,components.state,components.leaf,components.data);} //413F43FB
    FC_HISTORY_SOURCE_TRACE(0x413F4400u);eax=m.word(ebx+0xb0); //413F4400
    FC_HISTORY_SOURCE_TRACE(0x413F4406u);{const U left=eax.read_masked(0xFFu),right=eax.read_masked(0xFFu);flags=test_flags(left&right,8);} //413F4406
    FC_HISTORY_SOURCE_TRACE(0x413F4408u);if(!flags.sign)goto label_413F4445; //413F4408
    FC_HISTORY_SOURCE_TRACE(0x413F440Au);eax=m.stack_word(esi+0xc); //413F440A
    FC_HISTORY_SOURCE_TRACE(0x413F440Du);ebx=(eax+0xc0c0); //413F440D
    FC_HISTORY_SOURCE_TRACE(0x413F4413u);eax=m.stack_word(esi+0xc); //413F4413
    FC_HISTORY_SOURCE_TRACE(0x413F4416u);{const U left=eax,right=0x48c0u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //413F4416
    FC_HISTORY_SOURCE_TRACE(0x413F441Bu);abi.push_word(m.stack_word(esi+0x38)); //413F441B
    FC_HISTORY_SOURCE_TRACE(0x413F441Eu);abi.push_word(eax); //413F441E
    FC_HISTORY_SOURCE_TRACE(0x413F441Fu);abi.push_word(ebx); //413F441F
    FC_HISTORY_SOURCE_TRACE(0x413F4420u);{const auto child=abi.begin_call(0x413F4420u,5);try{const CandidateNativePrimitiveEntry entry(child,abi);components.generator.calls.copy_4200c9a0_with_abi(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //413F4420
    FC_HISTORY_SOURCE_TRACE(0x413F4425u);{const U left=esp,right=0xcu;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //413F4425
    FC_HISTORY_SOURCE_TRACE(0x413F4428u);ecx=edi; //413F4428
    FC_HISTORY_SOURCE_TRACE(0x413F442Au);eax=(esi+0xc0); //413F442A
    FC_HISTORY_SOURCE_TRACE(0x413F4430u);abi.push_word(eax); //413F4430
    FC_HISTORY_SOURCE_TRACE(0x413F4431u);abi.push_word(0x7ff00u); //413F4431
    FC_HISTORY_SOURCE_TRACE(0x413F4436u);abi.push_word(ebx); //413F4436
    FC_HISTORY_SOURCE_TRACE(0x413F4437u);ebx=m.stack_word(esi+0xc); //413F4437
    FC_HISTORY_SOURCE_TRACE(0x413F443Au);{const auto child=abi.begin_call(0x413F443Au,5);process_candidate_entry_matrices_with_abi_ordinary(child,parent_origin,abi,common,components.state,components.leaf,components.data);} //413F443A
    FC_HISTORY_SOURCE_TRACE(0x413F443Fu);eax=m.word(ebx+0xb0); //413F443F
label_413F4445:;
    FC_HISTORY_SOURCE_TRACE(0x413F4445u);ecx=m.stack_word(esi+0x38); //413F4445
    FC_HISTORY_SOURCE_TRACE(0x413F4448u);{const U left=eax.read_masked(0xFFu),right=0x40u;flags=test_flags(left&right,8);} //413F4448
    FC_HISTORY_SOURCE_TRACE(0x413F444Au);if(flags.zero)goto label_413F4480; //413F444A
    FC_HISTORY_SOURCE_TRACE(0x413F444Cu);eax=m.stack_word(esi+0xc); //413F444C
    FC_HISTORY_SOURCE_TRACE(0x413F444Fu);ebx=(eax+0xd8c0); //413F444F
    FC_HISTORY_SOURCE_TRACE(0x413F4455u);eax=m.stack_word(esi+0xc); //413F4455
    FC_HISTORY_SOURCE_TRACE(0x413F4458u);{const U left=eax,right=0x60c0u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //413F4458
    FC_HISTORY_SOURCE_TRACE(0x413F445Du);abi.push_word(ecx); //413F445D
    FC_HISTORY_SOURCE_TRACE(0x413F445Eu);abi.push_word(eax); //413F445E
    FC_HISTORY_SOURCE_TRACE(0x413F445Fu);abi.push_word(ebx); //413F445F
    FC_HISTORY_SOURCE_TRACE(0x413F4460u);{const auto child=abi.begin_call(0x413F4460u,5);try{const CandidateNativePrimitiveEntry entry(child,abi);components.generator.calls.copy_4200c9a0_with_abi(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //413F4460
    FC_HISTORY_SOURCE_TRACE(0x413F4465u);{const U left=esp,right=0xcu;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //413F4465
    FC_HISTORY_SOURCE_TRACE(0x413F4468u);ecx=m.stack_word(esi+0x3c); //413F4468
    FC_HISTORY_SOURCE_TRACE(0x413F446Bu);eax=(esi+0xc0); //413F446B
    FC_HISTORY_SOURCE_TRACE(0x413F4471u);abi.push_word(eax); //413F4471
    FC_HISTORY_SOURCE_TRACE(0x413F4472u);abi.push_word(0x7ff00u); //413F4472
    FC_HISTORY_SOURCE_TRACE(0x413F4477u);abi.push_word(ebx); //413F4477
    FC_HISTORY_SOURCE_TRACE(0x413F4478u);ebx=m.stack_word(esi+0xc); //413F4478
    FC_HISTORY_SOURCE_TRACE(0x413F447Bu);{const auto child=abi.begin_call(0x413F447Bu,5);process_candidate_entry_matrices_with_abi_ordinary(child,parent_origin,abi,common,components.state,components.leaf,components.data);} //413F447B
label_413F4480:;
    FC_HISTORY_SOURCE_TRACE(0x413F4480u);m.put(ebx+0xb4,0u); //413F4480
    FC_HISTORY_SOURCE_TRACE(0x413F448Au);goto label_413F3B21; //413F448A
}
} // namespace fc
