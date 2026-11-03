#include "fc/candidate_entry_test_native.hpp"
#include "fc/candidate_entry_test.hpp"
#include "fc/candidate_context_history_native.hpp"
#include "fc/candidate_context_lookup_native.hpp"
#include "fc/candidate_context_generator.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_native_leaf.hpp"
#include "fc/candidate_history_time_native.hpp"
#include <array>
#include <bit>
#include <cstring>
#include <emmintrin.h>
#ifndef FC_ENTRY_TEST_SOURCE_TRACE
#define FC_ENTRY_TEST_SOURCE_TRACE(va) ((void)0)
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
    std::span<const std::uint8_t> bytes(U a,U n,bool stack){auto view=stack?abi_.read_stack_bytes(a,n):storage.read_bytes(a,n);if(view.size()!=n)throw UnsupportedCandidateEntryTestPath("native EntryTest read extent");return view;}
    void write(U a,std::span<const std::uint8_t> value,bool stack){if(stack)abi_.write_stack_bytes(a,value);else storage.write_bytes(a,value);}
    U integer(U a,U n,bool stack){const auto v=bytes(a,n,stack);U x{};for(U i=0;i<n;++i)x|=U(v[i])<<(i*8u);return x;}
    void integer_put(U a,U x,U n,bool stack){std::array<std::uint8_t,4> b{};for(U i=0;i<n;++i)b[i]=static_cast<std::uint8_t>(x>>(i*8u));write(a,std::span(b).first(n),stack);}
    F pair_load(U a,bool stack){const auto v=bytes(a,8,stack);std::uint64_t x;std::memcpy(&x,v.data(),8);return wide(x);}
    F vector_load(U a,bool aligned,bool stack){if(aligned&&(a&15u))throw UnsupportedCandidateEntryTestPath("unaligned native vector load");const auto v=bytes(a,16,stack);F x;std::memcpy(&x,v.data(),16);return x;}
    void pair_put(U a,std::uint64_t x,bool stack){const auto b=std::bit_cast<std::array<std::uint8_t,8>>(x);write(a,b,stack);}
    void vector_put(U a,F x,bool aligned,bool stack){if(aligned&&(a&15u))throw UnsupportedCandidateEntryTestPath("unaligned native vector store");const auto b=std::bit_cast<std::array<std::uint8_t,16>>(x);write(a,b,stack);}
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
void candidate_entry_test_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary& call,Abi& abi,
    CandidateEntryCollectionEffects& common,CandidateEntryTestNativeComponents& components,
    WrapperInstructionOperands& operands){
    (void)abi.primitive_context(call);
    if(abi.reg(Reg::Esp).read()!=call.entry_esp)
        throw UnsupportedCandidateEntryTestPath("native EntryTest ESP differs from issued CALL");
    Memory m(abi);Flags flags{};F xmm0{},xmm1{},xmm2{},xmm3{},xmm4{};U parent_origin{},captured_integer_table{};
    auto& eax=abi.reg(Reg::Eax);
    auto& ebp=abi.reg(Reg::Ebp);
    auto& ebx=abi.reg(Reg::Ebx);
    auto& ecx=abi.reg(Reg::Ecx);
    auto& edi=abi.reg(Reg::Edi);
    auto& edx=abi.reg(Reg::Edx);
    auto& esi=abi.reg(Reg::Esi);
    auto& esp=abi.reg(Reg::Esp);
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFE80u);abi.push_word(ebp); //413FFE80
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFE81u);ebp=esp; //413FFE81
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFE83u);abi.push_word(ebx); //413FFE83
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFE84u);abi.push_word(edi); //413FFE84
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFE85u);abi.push_word(esi); //413FFE85
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFE86u);{const U left=esp,right=0xfffffff0u;const U result=left&right;flags=test_flags(result,32);esp=result;} //413FFE86
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFE89u);{const U left=esp,right=0x100u;const U result=left-right;flags=subtract_flags(left,right,0,32);esp=result;} //413FFE89
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFE8Fu);esi=esp;parent_origin=esp.read(); //413FFE8F
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFE91u);m.stack_put(esi+0xe8,ebp); //413FFE91
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFE97u);m.stack_put(esi+0xec,esp); //413FFE97
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFE9Du);m.stack_put(esi+0xf8,0xffffffffu); //413FFE9D
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFEA7u);eax=(esi+0xf0); //413FFEA7
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFEADu);m.stack_put(esi+0xf4,0x413f80e0u); //413FFEAD
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFEB7u);edx=abi.exception_chain_head(); //413FFEB7
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFEBEu);m.stack_put(esi+0xf0,edx); //413FFEBE
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFEC4u);abi.define_exception_chain_head(eax); //413FFEC4
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFECAu);eax=m.word(0x424b004c); //413FFECA
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFECFu);m.stack_put(esi+0x34,eax); //413FFECF
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFED2u);eax=m.word(ecx+0x3c); //413FFED2
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFED5u);edi=eax; //413FFED5
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFED7u);m.stack_put(esi+0x38,eax); //413FFED7
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFEDAu);{const U left=eax,right=0x41u;flags=subtract_flags(left,right,0,32);} //413FFEDA
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFEDDu);if(!(flags.carry))throw UnsupportedCandidateEntryTestPath("native EntryTest selected index/property/PEB boundary");goto label_413FFF11; //413FFEDD
label_413FFF11:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF11u);m.stack_put(esi+0xc,ecx); //413FFF11
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF14u);eax=0xa6f7eed3u; //413FFF14
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF19u);{const U left=eax,right=0x5848f957u;const U result=left-right;flags=subtract_flags(left,right,0,32);eax=result;} //413FFF19
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF1Eu);{const U left=eax,right=0x65f232au;const U result=left^right;flags=test_flags(result,32);eax=result;} //413FFF1E
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF23u);eax=rotate_word(eax,9u,true,flags); //413FFF23
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF26u);{const U left=eax,right=0x63aeac91u;const U result=left-right;flags=subtract_flags(left,right,0,32);eax=result;} //413FFF26
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF2Bu);goto label_413FFF2D; //413FFF2B
label_413FFF2D:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF2Du);ecx=m.word(eax+0x270); //413FFF2D
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF33u);{const U left=ecx,right=m.word(eax+0x26c);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //413FFF33
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF39u);{const U left=ecx,right=m.word(eax+0x30);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //413FFF39
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF3Cu);{const U left=ecx,right=m.word(eax+0x2e8);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //413FFF3C
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF42u);{const U left=ecx,right=m.word(eax+0x2bc);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //413FFF42
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF48u);{const U left=ecx,right=m.word(eax+0x23c);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //413FFF48
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF4Eu);xmm1=scalar(ecx); //413FFF4E
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF52u);xmm0=_mm_setzero_ps(); //413FFF52
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF56u);xmm2=scalar(m.word(eax+0x274)); //413FFF56
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF5Eu);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //413FFF5E
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF62u);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //413FFF62
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF66u);xmm3=scalar(m.word(eax+0x278)); //413FFF66
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF6Eu);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413FFF6E
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF72u);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413FFF72
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF76u);xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm2))); //413FFF76
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF7Au);xmm4=scalar(m.word(eax+0x27c)); //413FFF7A
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF82u);xmm4=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm4),_mm_castps_si128(xmm0))); //413FFF82
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF86u);xmm4=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm4),_mm_castps_si128(xmm0))); //413FFF86
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF8Au);xmm4=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm4),_mm_castps_si128(xmm3))); //413FFF8A
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF8Eu);xmm2=scalar(m.word(eax+0x280)); //413FFF8E
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF96u);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //413FFF96
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF9Au);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //413FFF9A
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFF9Eu);xmm2=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm2),_mm_castps_si128(xmm4))); //413FFF9E
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFA2u);xmm2=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm2),_mm_castps_si128(xmm1))); //413FFFA2
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFA6u);xmm1=scalar(m.word(eax+0x284)); //413FFFA6
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFAEu);xmm1=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //413FFFAE
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFB2u);xmm1=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //413FFFB2
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFB6u);xmm3=scalar(m.word(eax+0x288)); //413FFFB6
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFBEu);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413FFFBE
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFC2u);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413FFFC2
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFC6u);xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm1))); //413FFFC6
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFCAu);xmm1=scalar(m.word(eax+0x28c)); //413FFFCA
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFD2u);xmm1=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //413FFFD2
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFD6u);xmm1=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //413FFFD6
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFDAu);xmm1=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm1),_mm_castps_si128(xmm3))); //413FFFDA
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFDEu);xmm3=scalar(m.word(eax+0x290)); //413FFFDE
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFE6u);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413FFFE6
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFEAu);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //413FFFEA
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFEEu);xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm1))); //413FFFEE
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFF2u);xmm1=scalar(m.word(eax+0x294)); //413FFFF2
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFFAu);xmm1=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //413FFFFA
    FC_ENTRY_TEST_SOURCE_TRACE(0x413FFFFEu);xmm1=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //413FFFFE
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400002u);xmm1=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm1),_mm_castps_si128(xmm3))); //41400002
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400006u);xmm1=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm1),_mm_castps_si128(xmm2))); //41400006
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140000Au);xmm2=scalar(m.word(eax+0x298)); //4140000A
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400012u);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //41400012
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400016u);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //41400016
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140001Au);xmm3=scalar(m.word(eax+0x29c)); //4140001A
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400022u);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //41400022
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400026u);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //41400026
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140002Au);xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm2))); //4140002A
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140002Eu);xmm2=scalar(m.word(eax+0x2a0)); //4140002E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400036u);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //41400036
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140003Au);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //4140003A
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140003Eu);xmm2=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm2),_mm_castps_si128(xmm3))); //4140003E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400042u);xmm3=scalar(m.word(eax+0x2a4)); //41400042
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140004Au);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //4140004A
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140004Eu);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //4140004E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400052u);xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm2))); //41400052
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400056u);xmm2=scalar(m.word(eax+0x2a8)); //41400056
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140005Eu);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //4140005E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400062u);xmm2=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm2),_mm_castps_si128(xmm0))); //41400062
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400066u);xmm2=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm2),_mm_castps_si128(xmm3))); //41400066
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140006Au);xmm3=scalar(m.word(eax+0x2ac)); //4140006A
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400072u);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //41400072
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400076u);xmm3=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm3),_mm_castps_si128(xmm0))); //41400076
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140007Au);xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm2))); //4140007A
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140007Eu);xmm3=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm3),_mm_castps_si128(xmm1))); //4140007E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400082u);xmm1=scalar(m.word(eax+0x2b0)); //41400082
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140008Au);xmm1=_mm_castsi128_ps(_mm_unpacklo_epi8(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //4140008A
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140008Eu);xmm1=_mm_castsi128_ps(_mm_unpacklo_epi16(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //4140008E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400092u);xmm1=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm1),_mm_castps_si128(xmm3))); //41400092
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400096u);xmm0=_mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(xmm1),0xee)); //41400096
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140009Bu);xmm0=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm0),_mm_castps_si128(xmm1))); //4140009B
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140009Fu);xmm1=_mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(xmm0),0x55)); //4140009F
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000A4u);xmm1=_mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(xmm1),_mm_castps_si128(xmm0))); //414000A4
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000A8u);ecx=low(xmm1); //414000A8
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000ACu);eax=0x79a719u; //414000AC
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000B1u);(void)0; //414000B1
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000B2u);(void)0; //414000B2
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000B3u);(void)0; //414000B3
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000B4u);(void)0; //414000B4
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000B5u);(void)0; //414000B5
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000B6u);(void)0; //414000B6
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000B7u);(void)0; //414000B7
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000B8u);(void)0; //414000B8
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000B9u);(void)0; //414000B9
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000BAu);(void)0; //414000BA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000BBu);(void)0; //414000BB
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000BCu);(void)0; //414000BC
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000BDu);(void)0; //414000BD
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000BEu);(void)0; //414000BE
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000BFu);(void)0; //414000BF
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000C0u);(void)0; //414000C0
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000C1u);(void)0; //414000C1
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000C2u);(void)0; //414000C2
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000C3u);(void)0; //414000C3
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000C4u);(void)0; //414000C4
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000C5u);(void)0; //414000C5
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000C6u);(void)0; //414000C6
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000C7u);(void)0; //414000C7
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000C8u);(void)0; //414000C8
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000C9u);(void)0; //414000C9
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000CAu);(void)0; //414000CA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000CBu);(void)0; //414000CB
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000CCu);(void)0; //414000CC
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000CDu);goto label_414000CF; //414000CD
label_414000CF:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000CFu);m.stack_put(esi+0x90,eax); //414000CF
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000D5u);{const U left=m.stack_word(esi+0x90),right=ecx;flags=subtract_flags(left,right,0,32);} //414000D5
    FC_ENTRY_TEST_SOURCE_TRACE(0x414000DBu);goto label_41400105; //414000DB
label_41400105:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400105u);eax=common.peb_object(); //41400105
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140010Bu);ecx=m.word(eax+0xa8); //4140010B
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400111u);{const U left=ecx,right=m.word(eax+0xa4);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //41400111
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400117u);{const U left=ecx,right=m.word(eax+0xb8);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //41400117
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140011Du);{const U left=ecx,right=m.word(eax+0xbc);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //4140011D
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400123u);{const U left=ecx,right=m.word(eax+0x64);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //41400123
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400126u);eax=0xe9c1361cu; //41400126
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140012Bu);{const U left=eax,right=0x1e04dc24u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4140012B
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400130u);{const U left=eax,right=0xe445793u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //41400130
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400135u);eax=rotate_word(eax,0x15u,false,flags); //41400135
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400138u);(void)0; // zero-count metadata/flag identity //41400138
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140013Bu);(void)0; // zero-count metadata/flag identity //4140013B
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140013Eu);{const U left=eax,right=0x629c5bc6u;const U result=left^right;flags=test_flags(result,32);eax=result;} //4140013E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400143u);{const U left=eax,right=0x309203d6u;const U result=left-right;flags=subtract_flags(left,right,0,32);eax=result;} //41400143
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400148u);(void)0; //41400148
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400149u);m.stack_put(esi+0x90,eax); //41400149
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140014Fu);{const U left=m.stack_word(esi+0x90),right=ecx;flags=subtract_flags(left,right,0,32);} //4140014F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400155u);if(!(flags.zero))throw UnsupportedCandidateEntryTestPath("native EntryTest selected index/property/PEB boundary");goto label_41400187; //41400155
label_41400187:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400187u);eax=operands.instruction_operand_word(0x41400188u); //41400187
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140018Cu);(void)0; // zero-count metadata/flag identity //4140018C
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140018Fu);(void)0; //4140018F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400190u);(void)0; //41400190
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400191u);(void)0; //41400191
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400192u);(void)0; //41400192
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400193u);(void)0; //41400193
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400194u);(void)0; //41400194
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400195u);(void)0; //41400195
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400196u);(void)0; //41400196
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400197u);(void)0; //41400197
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400198u);(void)0; //41400198
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400199u);(void)0; //41400199
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140019Au);(void)0; // zero-count metadata/flag identity //4140019A
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140019Du);(void)0; //4140019D
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140019Eu);(void)0; //4140019E
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140019Fu);(void)0; //4140019F
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001A0u);(void)0; //414001A0
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001A1u);(void)0; //414001A1
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001A2u);(void)0; //414001A2
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001A3u);(void)0; //414001A3
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001A4u);(void)0; //414001A4
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001A5u);(void)0; //414001A5
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001A6u);(void)0; //414001A6
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001A7u);(void)0; //414001A7
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001A8u);(void)0; //414001A8
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001A9u);(void)0; //414001A9
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001AAu);m.stack_put(esi+0x90,eax); //414001AA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001B0u);ecx=m.stack_word(esi+0x90); //414001B0
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001B6u);eax=m.word(ecx); //414001B6
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001B8u);abi.push_word(edi); //414001B8
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001B9u);{const U table=eax.read(),target=m.word(table+0xCu);const auto child=abi.begin_call(0x414001B9u,3);try{const CandidateNativePrimitiveEntry entry(child,abi);const auto result=components.generator.calls.entity_list_virtual0c_from_target_with_abi(entry,table,target);abi.complete_opaque_call(child);eax=result;}catch(...){abi.fail_opaque_call(child);throw;}} //414001B9
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001BCu);{const U left=eax,right=eax;flags=test_flags(left&right,32);} //414001BC
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001BEu);ebx=m.stack_word(esi+0xc); //414001BE
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001C1u);if(flags.zero)goto label_4140035E; //414001C1
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001C7u);edi=eax; //414001C7
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001C9u);eax=m.word(eax); //414001C9
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001CBu);{const U left=eax,right=eax;flags=test_flags(left&right,32);} //414001CB
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001CDu);if(!(!flags.zero))throw UnsupportedCandidateEntryTestPath("native EntryTest selected index/property/PEB boundary");goto label_414001F5; //414001CD
label_414001F5:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001F5u);ecx=edi; //414001F5
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001F7u);{const U table=eax.read(),target=m.word(table+0x278u);const auto child=abi.begin_call(0x414001F7u,6);try{const CandidateNativePrimitiveEntry entry(child,abi);const auto result=components.generator.calls.actor_virtual278_al_from_target_with_abi(entry,table,target);abi.complete_opaque_call(child);eax.write_masked(0xFFu,result);}catch(...){abi.fail_opaque_call(child);throw;}} //414001F7
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001FDu);{const U left=eax.read_masked(0xFFu),right=eax.read_masked(0xFFu);flags=test_flags(left&right,8);} //414001FD
    FC_ENTRY_TEST_SOURCE_TRACE(0x414001FFu);if(flags.zero)goto label_4140035E; //414001FF
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400205u);ecx=edi; //41400205
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400207u);{const U left=ecx,right=8u;const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //41400207
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140020Au);eax=m.word(edi+8); //4140020A
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140020Du);{const U table=eax.read(),target=m.word(table+0x28u);const auto child=abi.begin_call(0x4140020Du,3);try{const CandidateNativePrimitiveEntry entry(child,abi);const auto result=components.generator.calls.actor_index_virtual28_from_target_with_abi(entry,table,target);abi.complete_opaque_call(child);eax=result;}catch(...){abi.fail_opaque_call(child);throw;}} //4140020D
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400210u);{const U left=eax,right=eax;flags=test_flags(left&right,32);} //41400210
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400212u);if(flags.zero||(flags.sign!=flags.overflow))throw UnsupportedCandidateEntryTestPath("native EntryTest selected index/property/PEB boundary"); //41400212
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400214u);ecx=m.word(0x4223ca04); //41400214
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140021Au);{const U left=eax,right=m.word(ecx+0x18);flags=subtract_flags(left,right,0,32);} //4140021A
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140021Du);if(!(flags.zero||(flags.sign!=flags.overflow)))throw UnsupportedCandidateEntryTestPath("native EntryTest selected index/property/PEB boundary");goto label_41400246; //4140021D
label_41400246:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400246u);abi.push_word(m.word(ebx+0x3c)); //41400246
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400249u);{const auto child=abi.begin_call(0x41400249u,5);candidate_context_with_abi_ordinary(child,abi);} //41400249
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140024Eu);{const U left=esp,right=4u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //4140024E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400251u);{const U left=eax,right=eax;flags=test_flags(left&right,32);} //41400251
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400253u);if(flags.zero)goto label_4140035E; //41400253
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400259u);m.stack_put(esi+0x3c,edi); //41400259
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140025Cu);edx=(m.stack_word(esi+0x38)*0x10940u); //4140025C
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400263u);edi=m.word(0x424b1c74); //41400263
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400269u);{const U left=edi,right=m.word(0x424f4b7c);const U result=left+right;flags=add_flags(left,right,32);edi=result;} //41400269
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140026Fu);ecx=m.stack_word(esi+0x34); //4140026F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400272u);ecx=m.word(ecx+edx+0x10930); //41400272
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400279u);{const U left=edi,right=ecx;flags=subtract_flags(left,right,0,32);} //41400279
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140027Bu);if(flags.zero||(flags.sign!=flags.overflow)){edi=ecx;} //4140027B
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140027Eu);{const U left=m.word(ebx+0xb4),right=edi;flags=subtract_flags(left,right,0,32);} //4140027E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400284u);if(!flags.zero)goto label_41400296; //41400284
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400286u);edx=m.word(eax+0x4c); //41400286
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400289u);{const U left=m.word(ebx+0xb8),right=edx;flags=subtract_flags(left,right,0,32);} //41400289
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140028Fu);if(!flags.zero)goto label_41400299; //4140028F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400291u);goto label_4140035E; //41400291
label_41400296:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400296u);edx=m.word(eax+0x4c); //41400296
label_41400299:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400299u);m.stack_put(esi+0x34,eax); //41400299
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140029Cu);ecx=edi; //4140029C
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140029Eu);{const U left=ecx,right=edx;const U result=left-right;flags=subtract_flags(left,right,0,32);ecx=result;} //4140029E
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002A0u);abi.push_word(m.word(ebx+0x3c)); //414002A0
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002A3u);abi.push_word(ecx); //414002A3
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002A4u);{const auto child=abi.begin_call(0x414002A4u,5);adjust_candidate_history_index_with_abi_baseline_ordinary(child,abi,common,components.index,operands);} //414002A4
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002A9u);{const U left=esp,right=8u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //414002A9
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002ACu);{const U left=eax,right=eax;flags=test_flags(left&right,32);} //414002AC
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002AEu);if(flags.sign)goto label_4140035E; //414002AE
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002B4u);ecx=m.stack_word(esi+0x34); //414002B4
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002B7u);abi.push_word(eax); //414002B7
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002B8u);{const auto child=abi.begin_call(0x414002B8u,5);find_candidate_history_with_abi_baseline_ordinary(child,abi,common,components.lookup,components.generator,operands);} //414002B8
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002BDu);{const U left=eax,right=eax;flags=test_flags(left&right,32);} //414002BD
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002BFu);if(flags.zero)goto label_4140035E; //414002BF
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002C5u);ecx=m.stack_word(esi+0x34); //414002C5
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002C8u);ecx=m.word(ecx+0x4c); //414002C8
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002CBu);m.put(ebx+0xb8,ecx); //414002CB
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002D1u);m.put(ebx+0xb4,edi); //414002D1
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002D7u);xmm0=_mm_setzero_ps(); //414002D7
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002DBu);m.stack_putf(esi+0x90,xmm0,true); //414002DB
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002E3u);m.stack_put(esi+0xa0,0u); //414002E3
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002EDu);xmm0=m.s(eax+0x24); //414002ED
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002F2u);m.stack_put(esi+0x98,low(xmm0)); //414002F2
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002FAu);xmm0=m.p(eax+0x28); //414002FA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414002FFu);xmm0=_mm_shuffle_ps(xmm0,xmm0,0xe1); //414002FF
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400303u);m.stack_put64(esi+0xb4,low64(xmm0)); //41400303
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140030Au);edx=m.word(0x42518540); //4140030A
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400310u);ecx=components.data.tls_array_word_for_fs2c_load(0x41400310u); //41400310
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400317u);edx=m.word(ecx+edx*4); //41400317
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140031Au);ecx=m.word(0x42500674); //4140031A
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400320u);{const U left=ecx,right=m.word(edx+8);flags=subtract_flags(left,right,0,32);} //41400320
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400326u);m.stack_put(esi+0x38,eax); //41400326
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400329u);if(!flags.zero&&(flags.sign==flags.overflow))throw UnsupportedCandidateEntryTestPath("native EntryTest selected index/property/PEB boundary"); //41400329
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140032Fu);edx=(ebp+8); //4140032F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400332u);ecx=m.word(0x42500650); //41400332
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400338u);edi=m.stack_word(esi+0x3c); //41400338
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140033Bu);xmm0=m.s(ecx+edi+8); //4140033B
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400341u);m.stack_put(esi+0xbc,low(xmm0)); //41400341
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400349u);ecx=m.byte(eax); //41400349
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140034Cu);m.stack_put_byte(esi+0x90,ecx.read_masked(0xFFu)); //4140034C
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400352u);{const U left=m.stack_byte(edx+4),right=0u;flags=subtract_flags(left,right,0,8);} //41400352
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400356u);if(flags.zero)goto label_41400377; //41400356
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400358u);xmm3=m.stack_s(edx); //41400358
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140035Cu);goto label_4140039E; //4140035C
label_4140035E:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140035Eu);flags=test_flags(0,32);eax=0u; //4140035E
label_41400360:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400360u);ecx=m.stack_word(esi+0xf0); //41400360
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400366u);abi.define_exception_chain_head(ecx); //41400366
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140036Du);esp=(ebp-0xc); //4140036D
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400370u);esi=abi.pop_word(); //41400370
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400371u);edi=abi.pop_word(); //41400371
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400372u);ebx=abi.pop_word(); //41400372
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400373u);ebp=abi.pop_word(); //41400373
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400374u);abi.return_from_closed(call.return_eip,8u);return; //41400374
label_41400377:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400377u);eax=m.word(0x4223ca04); //41400377
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140037Cu);xmm0=m.s(eax+0x20); //4140037C
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400381u);m.stack_put(esi+0x5c,low(xmm0)); //41400381
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400386u);m.stack_put(esi+0xf8,0xffffffffu); //41400386
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400390u);{const auto child=abi.begin_call(0x41400390u,5);candidate_history_time_with_abi_baseline_ordinary(child,abi,common,components.time,operands);} //41400390
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400395u);xmm3=_mm_cvtsi32_ss(xmm3,si(eax)); //41400395
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400399u);xmm3=_mm_mul_ss(xmm3,m.stack_s(esi+0x5c)); //41400399
label_4140039E:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140039Eu);m.stack_put(esi+0x94,low(xmm3)); //4140039E
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003A6u);xmm0=m.f(ebx+4); //414003A6
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003AAu);xmm1=m.s(ebx+0x38); //414003AA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003AFu);xmm2=xmm1; //414003AF
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003B2u);xmm2=_mm_shuffle_ps(xmm2,xmm0,0xd4); //414003B2
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003B6u);xmm0=_mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(xmm0),_mm_castps_pd(m.f(ebx,true)))); //414003B6
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003BAu);xmm0=_mm_shuffle_ps(xmm0,xmm2,0x22); //414003BA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003BEu);m.stack_putf(esi+0xa4,xmm0,false); //414003BE
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003C5u);ecx=m.word(0x42501ca4); //414003C5
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003CBu);{const U left=ecx,right=ecx;flags=test_flags(left&right,32);} //414003CB
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003CDu);if(flags.zero)goto label_414003F9; //414003CD
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003CFu);eax=m.word(ecx);captured_integer_table=eax.read(); //414003CF
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003D1u);eax=m.word(eax+0x34); //414003D1
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003D4u);m.stack_put(esi+0xf8,0xffffffffu); //414003D4
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003DEu);m.stack_put(esi+0x5c,low(xmm3)); //414003DE
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003E3u);{const U table=captured_integer_table,target=eax.read();const auto child=abi.begin_call(0x414003E3u,2);try{const CandidateNativePrimitiveEntry entry(child,abi);const U result=components.leaf.integer_virtual34_from_target(entry,table,target);abi.complete_opaque_call(child);eax=result;}catch(...){abi.fail_opaque_call(child);throw;}} //414003E3
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003E5u);xmm3=m.stack_s(esi+0x5c); //414003E5
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003EAu);{const U left=eax,right=m.word(0x42241c4c);const U result=left|right;flags=test_flags(result,32);eax=result;} //414003EA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003F0u);if(flags.zero)goto label_4140041E; //414003F0
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003F2u);xmm1=m.s(ebx+0x38); //414003F2
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003F7u);goto label_41400402; //414003F7
label_414003F9:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x414003F9u);{const U left=m.word(0x42241c4c),right=0u;flags=subtract_flags(left,right,0,32);} //414003F9
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400400u);if(flags.zero)goto label_4140041E; //41400400
label_41400402:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400402u);eax=m.stack_word(esi+0x38); //41400402
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400405u);xmm0=m.s(eax+0x20); //41400405
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140040Au);flags=float_flags(xmm1,xmm0); //4140040A
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140040Du);if(flags.zero)goto label_4140047D; //4140040D
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140040Fu);m.stack_put(esi+0xa0,low(xmm3)); //4140040F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400417u);xmm0=_mm_add_ss(xmm0,m.s(eax+0xc)); //41400417
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140041Cu);goto label_4140048F; //4140041C
label_4140041E:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140041Eu);edx=m.stack_word(esi+0x34); //4140041E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400421u);{const U left=m.word(edx+0xb0),right=0u;flags=subtract_flags(left,right,0,32);} //41400421
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400428u);ebx=m.stack_word(esi+0x38); //41400428
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140042Bu);if(flags.zero)goto label_41400469; //4140042B
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140042Du);eax=m.word(edx+0xa4); //4140042D
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400433u);ecx=m.word(edx+0xa8); //41400433
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400439u);{const U left=ecx;const bool carry=flags.carry;flags=subtract_flags(left,1u);flags.carry=carry;ecx=left-1u;} //41400439
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140043Au);{const U left=ecx,right=m.word(edx+0xac);const U result=left&right;flags=test_flags(result,32);ecx=result;} //4140043A
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400440u);eax=m.word(eax+ecx*4); //41400440
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400443u);xmm1=m.s(eax+0x90); //41400443
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140044Bu);xmm0=m.s(ebx+0x20); //4140044B
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400450u);flags=float_flags(xmm1,xmm0); //41400450
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400453u);if(flags.zero)goto label_41400469; //41400453
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400455u);xmm1=m.s(ebx+0x1c); //41400455
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140045Au);m.stack_put(esi+0xa0,low(xmm1)); //4140045A
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400462u);xmm0=_mm_add_ss(xmm0,m.s(ebx+0xc)); //41400462
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400467u);goto label_4140048F; //41400467
label_41400469:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400469u);xmm0=m.s(ebx+0x30); //41400469
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140046Eu);m.stack_put(esi+0xa0,low(xmm0)); //4140046E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400476u);xmm0=m.s(ebx+0x34); //41400476
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140047Bu);goto label_4140048F; //4140047B
label_4140047D:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140047Du);xmm0=m.s(eax+0x30); //4140047D
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400482u);m.stack_put(esi+0xa0,low(xmm0)); //41400482
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140048Au);xmm0=m.s(eax+0x34); //4140048A
label_4140048F:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140048Fu);m.stack_put(esi+0x9c,low(xmm0)); //4140048F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400497u);eax=m.word(0x424b03a8); //41400497
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140049Cu);ecx=m.word(0x42518540); //4140049C
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004A2u);edx=components.data.tls_array_word_for_fs2c_load(0x414004A2u); //414004A2
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004A9u);ecx=m.word(edx+ecx*4); //414004A9
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004ACu);{const U left=eax,right=m.word(ecx+8);flags=subtract_flags(left,right,0,32);} //414004AC
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004B2u);if(!flags.zero&&(flags.sign==flags.overflow))throw UnsupportedCandidateEntryTestPath("native EntryTest selected index/property/PEB boundary"); //414004B2
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004B8u);eax=m.word(0x424f4ae8); //414004B8
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004BDu);{const U left=eax,right=eax;flags=test_flags(left&right,32);} //414004BD
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004BFu);if(!flags.zero)goto label_4140081F; //414004BF
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004C5u);m.stack_put(esi+0x14,0x7e88b12u); //414004C5
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004CCu);m.stack_put(esi+0x10,0x19478b7cu); //414004CC
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004D3u);eax=m.stack_word(esi+0x10); //414004D3
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004D6u);ecx=m.stack_word(esi+0x14); //414004D6
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004D9u);m.stack_put(esi+0xc4,ecx); //414004D9
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004DFu);m.stack_put(esi+0xc0,eax); //414004DF
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004E5u);m.stack_put(esi+0x14,0xd72a9100u); //414004E5
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004ECu);m.stack_put(esi+0x10,0x6b13e33fu); //414004EC
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004F3u);eax=m.stack_word(esi+0x10); //414004F3
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004F6u);ecx=m.stack_word(esi+0x14); //414004F6
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004F9u);m.stack_put(esi+0xcc,ecx); //414004F9
    FC_ENTRY_TEST_SOURCE_TRACE(0x414004FFu);m.stack_put(esi+0xc8,eax); //414004FF
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400505u);m.stack_put(esi+0x14,0x54d79895u); //41400505
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140050Cu);m.stack_put(esi+0x10,0xa3910205u); //4140050C
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400513u);eax=m.stack_word(esi+0x10); //41400513
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400516u);ecx=m.stack_word(esi+0x14); //41400516
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400519u);m.stack_put(esi+0xd4,ecx); //41400519
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140051Fu);m.stack_put(esi+0xd0,eax); //4140051F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400525u);m.stack_put(esi+0x14,0xf19adca4u); //41400525
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140052Cu);m.stack_put(esi+0x10,0xf060f3d8u); //4140052C
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400533u);eax=m.stack_word(esi+0x10); //41400533
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400536u);ecx=m.stack_word(esi+0x14); //41400536
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400539u);m.stack_put(esi+0xdc,ecx); //41400539
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140053Fu);m.stack_put(esi+0xd8,eax); //4140053F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400545u);m.stack_put(esi+0x14,0x7380ec7bu); //41400545
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140054Cu);m.stack_put(esi+0x10,0x552fd411u); //4140054C
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400553u);eax=m.stack_word(esi+0x10); //41400553
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400556u);ecx=m.stack_word(esi+0x14); //41400556
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400559u);m.stack_put(esi+0x14,ecx); //41400559
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140055Cu);m.stack_put(esi+0x10,eax); //4140055C
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140055Fu);m.stack_put(esi+0x74,0xbe4df872u); //4140055F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400566u);m.stack_put(esi+0x70,0x24748d56u); //41400566
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140056Du);eax=m.stack_word(esi+0x70); //4140056D
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400570u);ecx=m.stack_word(esi+0x74); //41400570
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400573u);m.stack_put(esi+0x1c,ecx); //41400573
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400576u);m.stack_put(esi+0x18,eax); //41400576
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400579u);m.stack_put(esi+0x74,0x54d79895u); //41400579
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400580u);m.stack_put(esi+0x70,0xa391026bu); //41400580
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400587u);eax=m.stack_word(esi+0x70); //41400587
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140058Au);ecx=m.stack_word(esi+0x74); //4140058A
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140058Du);m.stack_put(esi+0x24,ecx); //4140058D
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400590u);m.stack_put(esi+0x20,eax); //41400590
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400593u);m.stack_put(esi+0x74,0xf19adca4u); //41400593
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140059Au);m.stack_put(esi+0x70,0xf060f3d8u); //4140059A
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005A1u);eax=m.stack_word(esi+0x70); //414005A1
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005A4u);ecx=m.stack_word(esi+0x74); //414005A4
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005A7u);m.stack_put(esi+0x2c,ecx); //414005A7
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005AAu);m.stack_put(esi+0x28,eax); //414005AA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005ADu);eax=(esi+0x10); //414005AD
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005B0u);m.stack_put(esi+0x70,eax); //414005B0
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005B3u);m.stack_put(esi+0x74,0u); //414005B3
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005BAu);ecx=m.stack_word(esi+0x70); //414005BA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005BDu);edx=m.stack_word(esi+0x74); //414005BD
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005C0u);xmm0=m.stack_f(esi+0xc0,true); //414005C0
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005C7u);xmm0=_mm_xor_ps(xmm0,m.stack_f(ecx,true)); //414005C7
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005CAu);m.stack_putf(esi+0xc0,xmm0,true); //414005CA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005D1u);xmm0=m.stack_f(esi+0xd0,true); //414005D1
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005D8u);xmm0=_mm_xor_ps(xmm0,m.stack_f(ecx+0x10,true)); //414005D8
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005DCu);m.stack_putf(esi+0xd0,xmm0,true); //414005DC
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005E3u);m.stack_put(esi+0x14,0x32e59f1au); //414005E3
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005EAu);m.stack_put(esi+0x10,0x17708055u); //414005EA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005F1u);ecx=m.stack_word(esi+0x10); //414005F1
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005F4u);edx=m.stack_word(esi+0x14); //414005F4
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005F7u);m.stack_put(esi+0x74,edx); //414005F7
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005FAu);m.stack_put(esi+0x70,ecx); //414005FA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414005FDu);m.stack_put(esi+0x14,0xd9239106u); //414005FD
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400604u);m.stack_put(esi+0x10,0x4519e438u); //41400604
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140060Bu);ecx=m.stack_word(esi+0x10); //4140060B
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140060Eu);edx=m.stack_word(esi+0x14); //4140060E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400611u);m.stack_put(esi+0x7c,edx); //41400611
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400614u);m.stack_put(esi+0x78,ecx); //41400614
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400617u);m.stack_put(esi+0x14,0x54d79895u); //41400617
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140061Eu);m.stack_put(esi+0x10,0xa391026bu); //4140061E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400625u);ecx=m.stack_word(esi+0x10); //41400625
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400628u);edx=m.stack_word(esi+0x14); //41400628
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140062Bu);m.stack_put(esi+0x84,edx); //4140062B
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400631u);m.stack_put(esi+0x80,ecx); //41400631
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400637u);m.stack_put(esi+0x14,0xf19adca4u); //41400637
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140063Eu);m.stack_put(esi+0x10,0xf060f3d8u); //4140063E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400645u);ecx=m.stack_word(esi+0x10); //41400645
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400648u);edx=m.stack_word(esi+0x14); //41400648
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140064Bu);m.stack_put(esi+0x8c,edx); //4140064B
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400651u);m.stack_put(esi+0x88,ecx); //41400651
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400657u);m.stack_put(esi+0x14,0x7380ec7bu); //41400657
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140065Eu);m.stack_put(esi+0x10,0x552fd411u); //4140065E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400665u);ecx=m.stack_word(esi+0x10); //41400665
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400668u);edx=m.stack_word(esi+0x14); //41400668
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140066Bu);m.stack_put(esi+0x14,edx); //4140066B
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140066Eu);m.stack_put(esi+0x10,ecx); //4140066E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400671u);m.stack_put(esi+0x44,0xbe4df872u); //41400671
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400678u);m.stack_put(esi+0x40,0x24748d56u); //41400678
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140067Fu);ecx=m.stack_word(esi+0x40); //4140067F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400682u);edx=m.stack_word(esi+0x44); //41400682
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400685u);m.stack_put(esi+0x1c,edx); //41400685
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400688u);m.stack_put(esi+0x18,ecx); //41400688
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140068Bu);m.stack_put(esi+0x44,0x54d79895u); //4140068B
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400692u);m.stack_put(esi+0x40,0xa391026bu); //41400692
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400699u);ecx=m.stack_word(esi+0x40); //41400699
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140069Cu);edx=m.stack_word(esi+0x44); //4140069C
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140069Fu);m.stack_put(esi+0x24,edx); //4140069F
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006A2u);m.stack_put(esi+0x20,ecx); //414006A2
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006A5u);m.stack_put(esi+0x44,0xf19adca4u); //414006A5
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006ACu);m.stack_put(esi+0x40,0xf060f3d8u); //414006AC
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006B3u);ecx=m.stack_word(esi+0x40); //414006B3
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006B6u);edx=m.stack_word(esi+0x44); //414006B6
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006B9u);m.stack_put(esi+0x2c,edx); //414006B9
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006BCu);m.stack_put(esi+0x28,ecx); //414006BC
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006BFu);m.stack_put(esi+0x40,eax); //414006BF
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006C2u);m.stack_put(esi+0x44,0u); //414006C2
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006C9u);ecx=m.stack_word(esi+0x40); //414006C9
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006CCu);edx=m.stack_word(esi+0x44); //414006CC
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006CFu);xmm0=m.stack_f(esi+0x70,true); //414006CF
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006D3u);xmm0=_mm_xor_ps(xmm0,m.stack_f(ecx,true)); //414006D3
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006D6u);m.stack_putf(esi+0x70,xmm0,true); //414006D6
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006DAu);xmm0=m.stack_f(esi+0x80,true); //414006DA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006E1u);xmm0=_mm_xor_ps(xmm0,m.stack_f(ecx+0x10,true)); //414006E1
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006E5u);m.stack_putf(esi+0x80,xmm0,true); //414006E5
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006ECu);m.stack_put(esi+0x14,0x1ae4990fu); //414006EC
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006F3u);m.stack_put(esi+0x10,0x65f8b7cu); //414006F3
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006FAu);ecx=m.stack_word(esi+0x10); //414006FA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414006FDu);edx=m.stack_word(esi+0x14); //414006FD
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400700u);m.stack_put(esi+0x44,edx); //41400700
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400703u);m.stack_put(esi+0x40,ecx); //41400703
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400706u);m.stack_put(esi+0x14,0xbe4df872u); //41400706
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140070Du);m.stack_put(esi+0x10,0x5610c539u); //4140070D
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400714u);ecx=m.stack_word(esi+0x10); //41400714
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400717u);edx=m.stack_word(esi+0x14); //41400717
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140071Au);m.stack_put(esi+0x4c,edx); //4140071A
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140071Du);m.stack_put(esi+0x48,ecx); //4140071D
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400720u);m.stack_put(esi+0x14,0x7380ec7bu); //41400720
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400727u);m.stack_put(esi+0x10,0x552fd411u); //41400727
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140072Eu);ecx=m.stack_word(esi+0x10); //4140072E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400731u);edx=m.stack_word(esi+0x14); //41400731
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400734u);m.stack_put(esi+0x14,edx); //41400734
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400737u);m.stack_put(esi+0x10,ecx); //41400737
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140073Au);m.stack_put(esi+0x64,0xbe4df872u); //4140073A
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400741u);m.stack_put(esi+0x60,0x24748d56u); //41400741
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400748u);ecx=m.stack_word(esi+0x60); //41400748
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140074Bu);edx=m.stack_word(esi+0x64); //4140074B
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140074Eu);m.stack_put(esi+0x1c,edx); //4140074E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400751u);m.stack_put(esi+0x18,ecx); //41400751
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400754u);m.stack_put(esi+0x60,eax); //41400754
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400757u);m.stack_put(esi+0x64,0u); //41400757
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140075Eu);ecx=m.stack_word(esi+0x60); //4140075E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400761u);edx=m.stack_word(esi+0x64); //41400761
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400764u);xmm0=m.stack_f(esi+0x40,true); //41400764
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400768u);xmm0=_mm_xor_ps(xmm0,m.stack_f(ecx,true)); //41400768
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140076Bu);m.stack_putf(esi+0x40,xmm0,true); //4140076B
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140076Fu);m.stack_put(esi+0x14,0xa5cc08u); //4140076F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400776u);m.stack_put(esi+0x10,0x700fa734u); //41400776
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140077Du);ecx=m.stack_word(esi+0x10); //4140077D
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400780u);edx=m.stack_word(esi+0x14); //41400780
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400783u);m.stack_put(esi+0x64,edx); //41400783
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400786u);m.stack_put(esi+0x60,ecx); //41400786
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400789u);m.stack_put(esi+0x14,0xbe4df242u); //41400789
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400790u);m.stack_put(esi+0x10,0x407e476u); //41400790
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400797u);ecx=m.stack_word(esi+0x10); //41400797
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140079Au);edx=m.stack_word(esi+0x14); //4140079A
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140079Du);m.stack_put(esi+0x6c,edx); //4140079D
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007A0u);m.stack_put(esi+0x68,ecx); //414007A0
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007A3u);m.stack_put(esi+0x14,0x7380ec7bu); //414007A3
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007AAu);m.stack_put(esi+0x10,0x552fd411u); //414007AA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007B1u);ecx=m.stack_word(esi+0x10); //414007B1
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007B4u);edx=m.stack_word(esi+0x14); //414007B4
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007B7u);m.stack_put(esi+0x14,edx); //414007B7
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007BAu);m.stack_put(esi+0x10,ecx); //414007BA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007BDu);m.stack_put(esi+0x54,0xbe4df872u); //414007BD
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007C4u);m.stack_put(esi+0x50,0x24748d56u); //414007C4
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007CBu);ecx=m.stack_word(esi+0x50); //414007CB
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007CEu);edx=m.stack_word(esi+0x54); //414007CE
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007D1u);m.stack_put(esi+0x1c,edx); //414007D1
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007D4u);m.stack_put(esi+0x18,ecx); //414007D4
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007D7u);m.stack_put(esi+0x50,eax); //414007D7
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007DAu);m.stack_put(esi+0x54,0u); //414007DA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007E1u);eax=m.stack_word(esi+0x50); //414007E1
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007E4u);ecx=m.stack_word(esi+0x54); //414007E4
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007E7u);xmm0=m.stack_f(esi+0x60,true); //414007E7
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007EBu);xmm0=_mm_xor_ps(xmm0,m.stack_f(eax,true)); //414007EB
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007EEu);m.stack_putf(esi+0x60,xmm0,true); //414007EE
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007F2u);m.stack_put(esi+0xf8,0xffffffffu); //414007F2
    FC_ENTRY_TEST_SOURCE_TRACE(0x414007FCu);eax=(esi+0xc0); //414007FC
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400802u);ecx=(esi+0x70); //41400802
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400805u);edx=(esi+0x40); //41400805
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400808u);edi=(esi+0x60); //41400808
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140080Bu);abi.push_word(eax); //4140080B
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140080Cu);abi.push_word(ecx); //4140080C
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140080Du);abi.push_word(edx); //4140080D
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140080Eu);abi.push_word(edi); //4140080E
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140080Fu);edi=m.stack_word(esi+0x3c); //4140080F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400812u);{const auto child=abi.begin_call(0x41400812u,5);try{const CandidateNativePrimitiveEntry entry(child,abi);components.state.format_41bc0660_with_native_entry(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //41400812
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400817u);{const U left=esp,right=0x10u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //41400817
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140081Au);eax=m.word(0x424f4ae8); //4140081A
label_4140081F:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140081Fu);eax=m.word(eax+edi); //4140081F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400822u);ecx=0x1800u; //41400822
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400827u);{const U left=eax,right=eax;flags=test_flags(left&right,32);} //41400827
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400829u);if(flags.zero)goto label_41400854; //41400829
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140082Bu);eax=m.word(eax); //4140082B
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140082Du);{const U left=eax,right=eax;flags=test_flags(left&right,32);} //4140082D
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140082Fu);if(flags.zero)goto label_41400854; //4140082F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400831u);eax=m.word(eax+0x9c); //41400831
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400837u);{const U left=eax,right=0x80u;flags=subtract_flags(left,right,0,32);} //41400837
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140083Cu);ecx=0x80u; //4140083C
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400841u);if(flags.sign!=flags.overflow){ecx=eax;} //41400841
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400844u);ecx=shifted_left(ecx,4u,flags); //41400844
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400847u);ecx=(ecx+ecx*2); //41400847
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140084Au);m.stack_put(esi+0xf8,0xffffffffu); //4140084A
label_41400854:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400854u);m.stack_put(esi+0x34,ecx); //41400854
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400857u);eax=m.stack_word(esi+0xc); //41400857
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140085Au);ebx=(eax+0x78c0); //4140085A
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400860u);eax=m.stack_word(esi+0xc); //41400860
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400863u);{const U left=eax,right=0xc0u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //41400863
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400868u);abi.push_word(ecx); //41400868
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400869u);abi.push_word(eax); //41400869
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140086Au);abi.push_word(ebx); //4140086A
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140086Bu);{const auto child=abi.begin_call(0x4140086Bu,5);try{const CandidateNativePrimitiveEntry entry(child,abi);components.generator.calls.copy_4200c9a0_with_abi(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //4140086B
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400870u);{const U left=esp,right=0xcu;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //41400870
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400873u);m.stack_put(esi+0xf8,0xffffffffu); //41400873
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140087Du);eax=(esi+0x90); //4140087D
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400883u);edi=m.stack_word(esi+0x3c); //41400883
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400886u);ecx=edi; //41400886
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400888u);abi.push_word(eax); //41400888
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400889u);abi.push_word(0x7ff00u); //41400889
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140088Eu);abi.push_word(ebx); //4140088E
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140088Fu);ebx=m.stack_word(esi+0xc); //4140088F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400892u);{const auto child=abi.begin_call(0x41400892u,5);process_candidate_entry_matrices_with_abi_ordinary(child,parent_origin,abi,common,components.state,components.leaf,components.data);} //41400892
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400897u);eax=m.word(ebx+0xb0); //41400897
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140089Du);{const U left=eax.read_masked(0xFFu),right=0x20u;flags=test_flags(left&right,8);} //4140089D
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140089Fu);if(flags.zero)goto label_41400951; //4140089F
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008A5u);eax=m.stack_word(esi+0xc); //414008A5
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008A8u);ebx=(eax+0x90c0); //414008A8
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008AEu);eax=m.stack_word(esi+0xc); //414008AE
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008B1u);{const U left=eax,right=0x18c0u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //414008B1
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008B6u);abi.push_word(m.stack_word(esi+0x34)); //414008B6
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008B9u);abi.push_word(eax); //414008B9
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008BAu);abi.push_word(ebx); //414008BA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008BBu);{const auto child=abi.begin_call(0x414008BBu,5);try{const CandidateNativePrimitiveEntry entry(child,abi);components.generator.calls.copy_4200c9a0_with_abi(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //414008BB
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008C0u);{const U left=esp,right=0xcu;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //414008C0
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008C3u);ecx=edi; //414008C3
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008C5u);eax=(esi+0x90); //414008C5
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008CBu);abi.push_word(eax); //414008CB
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008CCu);abi.push_word(0x7ff00u); //414008CC
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008D1u);abi.push_word(ebx); //414008D1
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008D2u);{const auto child=abi.begin_call(0x414008D2u,5);process_candidate_entry_matrices_with_abi_ordinary(child,parent_origin,abi,common,components.state,components.leaf,components.data);} //414008D2
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008D7u);eax=m.stack_word(esi+0xc); //414008D7
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008DAu);ebx=(eax+0xa8c0); //414008DA
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008E0u);eax=m.stack_word(esi+0xc); //414008E0
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008E3u);{const U left=eax,right=0x30c0u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //414008E3
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008E8u);abi.push_word(m.stack_word(esi+0x34)); //414008E8
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008EBu);abi.push_word(eax); //414008EB
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008ECu);abi.push_word(ebx); //414008EC
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008EDu);{const auto child=abi.begin_call(0x414008EDu,5);try{const CandidateNativePrimitiveEntry entry(child,abi);components.generator.calls.copy_4200c9a0_with_abi(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //414008ED
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008F2u);{const U left=esp,right=0xcu;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //414008F2
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008F5u);ecx=edi; //414008F5
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008F7u);eax=(esi+0x90); //414008F7
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008FDu);abi.push_word(eax); //414008FD
    FC_ENTRY_TEST_SOURCE_TRACE(0x414008FEu);abi.push_word(0x7ff00u); //414008FE
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400903u);abi.push_word(ebx); //41400903
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400904u);ebx=m.stack_word(esi+0xc); //41400904
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400907u);{const auto child=abi.begin_call(0x41400907u,5);process_candidate_entry_matrices_with_abi_ordinary(child,parent_origin,abi,common,components.state,components.leaf,components.data);} //41400907
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140090Cu);eax=m.word(ebx+0xb0); //4140090C
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400912u);{const U left=eax.read_masked(0xFFu),right=eax.read_masked(0xFFu);flags=test_flags(left&right,8);} //41400912
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400914u);if(!flags.sign)goto label_41400951; //41400914
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400916u);eax=m.stack_word(esi+0xc); //41400916
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400919u);ebx=(eax+0xc0c0); //41400919
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140091Fu);eax=m.stack_word(esi+0xc); //4140091F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400922u);{const U left=eax,right=0x48c0u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //41400922
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400927u);abi.push_word(m.stack_word(esi+0x34)); //41400927
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140092Au);abi.push_word(eax); //4140092A
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140092Bu);abi.push_word(ebx); //4140092B
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140092Cu);{const auto child=abi.begin_call(0x4140092Cu,5);try{const CandidateNativePrimitiveEntry entry(child,abi);components.generator.calls.copy_4200c9a0_with_abi(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //4140092C
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400931u);{const U left=esp,right=0xcu;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //41400931
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400934u);ecx=edi; //41400934
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400936u);eax=(esi+0x90); //41400936
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140093Cu);abi.push_word(eax); //4140093C
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140093Du);abi.push_word(0x7ff00u); //4140093D
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400942u);abi.push_word(ebx); //41400942
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400943u);ebx=m.stack_word(esi+0xc); //41400943
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400946u);{const auto child=abi.begin_call(0x41400946u,5);process_candidate_entry_matrices_with_abi_ordinary(child,parent_origin,abi,common,components.state,components.leaf,components.data);} //41400946
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140094Bu);eax=m.word(ebx+0xb0); //4140094B
label_41400951:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400951u);edi=(esi+0x90); //41400951
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400957u);ecx=m.stack_word(esi+0x34); //41400957
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140095Au);{const U left=eax.read_masked(0xFFu),right=0x40u;flags=test_flags(left&right,8);} //4140095A
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140095Cu);if(flags.zero)goto label_41400985; //4140095C
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140095Eu);eax=ebx; //4140095E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400960u);{const U left=ebx,right=0xd8c0u;const U result=left+right;flags=add_flags(left,right,32);ebx=result;} //41400960
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400966u);{const U left=eax,right=0x60c0u;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //41400966
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140096Bu);abi.push_word(ecx); //4140096B
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140096Cu);abi.push_word(eax); //4140096C
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140096Du);abi.push_word(ebx); //4140096D
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140096Eu);{const auto child=abi.begin_call(0x4140096Eu,5);try{const CandidateNativePrimitiveEntry entry(child,abi);components.generator.calls.copy_4200c9a0_with_abi(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //4140096E
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400973u);{const U left=esp,right=0xcu;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //41400973
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400976u);ecx=m.stack_word(esi+0x3c); //41400976
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400979u);abi.push_word(edi); //41400979
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140097Au);abi.push_word(0x7ff00u); //4140097A
    FC_ENTRY_TEST_SOURCE_TRACE(0x4140097Fu);abi.push_word(ebx); //4140097F
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400980u);{const auto child=abi.begin_call(0x41400980u,5);process_candidate_entry_matrices_with_abi_ordinary(child,parent_origin,abi,common,components.state,components.leaf,components.data);} //41400980
label_41400985:;
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400985u);eax.write_masked(0xFFu,1u); //41400985
    FC_ENTRY_TEST_SOURCE_TRACE(0x41400987u);goto label_41400360; //41400987
}
} // namespace fc
