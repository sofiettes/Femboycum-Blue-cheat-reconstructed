#include "fc/candidate_entry_state_constructor_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include <array>
#include <bit>
#include <cstring>
#include <emmintrin.h>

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
    std::span<const std::uint8_t> bytes(U a,U n,bool stack){auto view=stack?abi_.read_stack_bytes(a,n):storage.read_bytes(a,n);if(view.size()!=n)throw UnsupportedCandidateEntryStatePath("native generator read extent");return view;}
    void write(U a,std::span<const std::uint8_t> value,bool stack){if(stack)abi_.write_stack_bytes(a,value);else storage.write_bytes(a,value);}
    U integer(U a,U n,bool stack){const auto v=bytes(a,n,stack);U x{};for(U i=0;i<n;++i)x|=U(v[i])<<(i*8u);return x;}
    void integer_put(U a,U x,U n,bool stack){std::array<std::uint8_t,4> b{};for(U i=0;i<n;++i)b[i]=static_cast<std::uint8_t>(x>>(i*8u));write(a,std::span(b).first(n),stack);}
    F pair_load(U a,bool stack){const auto v=bytes(a,8,stack);std::uint64_t x;std::memcpy(&x,v.data(),8);return wide(x);}
    F vector_load(U a,bool aligned,bool stack){if(aligned&&(a&15u))throw UnsupportedCandidateEntryStatePath("unaligned native vector load");const auto v=bytes(a,16,stack);F x;std::memcpy(&x,v.data(),16);return x;}
    void pair_put(U a,std::uint64_t x,bool stack){const auto b=std::bit_cast<std::array<std::uint8_t,8>>(x);write(a,b,stack);}
    void vector_put(U a,F x,bool aligned,bool stack){if(aligned&&(a&15u))throw UnsupportedCandidateEntryStatePath("unaligned native vector store");const auto b=std::bit_cast<std::array<std::uint8_t,16>>(x);write(a,b,stack);}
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
} // namespace

void construct_candidate_entry_state_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary& call,Abi& abi,
    CandidateEntryCollectionEffects& common,CandidateEntryStateEffects& extras,
    CandidateEntryStateNativeData& data,CandidateEntryStateConstructorNativeEffects& engine){
    (void)abi.primitive_context(call);
    if(abi.reg(Reg::Esp).read()!=call.entry_esp)
        throw UnsupportedCandidateEntryStatePath("native constructor ESP differs from issued CALL");
    Memory m(abi);Flags flags{};F xmm0{};bool argument_time=false;
    auto& eax=abi.reg(Reg::Eax);
    auto& ebp=abi.reg(Reg::Ebp);
    auto& ebx=abi.reg(Reg::Ebx);
    auto& ecx=abi.reg(Reg::Ecx);
    auto& edi=abi.reg(Reg::Edi);
    auto& edx=abi.reg(Reg::Edx);
    auto& esi=abi.reg(Reg::Esi);
    auto& esp=abi.reg(Reg::Esp);
    abi.push_word(ebp); //41B65AC0
    ebp=esp; //41B65AC1
    abi.push_word(ebx); //41B65AC3
    abi.push_word(edi); //41B65AC4
    abi.push_word(esi); //41B65AC5
    {const U left=esp,right=0xfffffff0u;const U result=left&right;flags=test_flags(result,32);esp=result;} //41B65AC6
    {const U left=esp,right=0xb0u;const U result=left-right;flags=subtract_flags(left,right,0,32);esp=result;} //41B65AC9
    esi=esp; //41B65ACF
    m.stack_put(esi+0x98,ebp); //41B65AD1
    ebx=ecx; //41B65AD7
    m.stack_put(esi+0x9c,esp); //41B65AD9
    m.stack_put(esi+0xa8,0xffffffffu); //41B65ADF
    eax=(esi+0xa0); //41B65AE9
    m.stack_put(esi+0xa4,0x41b73950u); //41B65AEF
    ecx=abi.exception_chain_head(); //41B65AF9
    m.stack_put(esi+0xa0,ecx); //41B65B00
    abi.define_exception_chain_head(eax); //41B65B06
    m.put_byte(ebx,0u); //41B65B0C
    xmm0=_mm_xor_ps(xmm0,xmm0); //41B65B0F
    m.putf(ebx+4,xmm0,false); //41B65B12
    m.putf(ebx+0x14,xmm0,false); //41B65B16
    m.putf(ebx+0x20,xmm0,false); //41B65B1A
    eax=m.word(0x424b0408); //41B65B1E
    ecx=m.word(0x42518540); //41B65B23
    edx=data.tls_array_word_for_fs2c_load(0x41B65B29u); //41B65B29
    ecx=m.word(edx+ecx*4); //41B65B30
    {const U left=eax,right=m.word(ecx+8);flags=subtract_flags(left,right,0,32);} //41B65B33
    if(!flags.zero&&(flags.sign==flags.overflow))throw UnsupportedCandidateEntryStatePath("native constructor selected cold/property/PEB boundary"); //41B65B39
    eax=(ebp+0xc); //41B65B3F
    edi=m.stack_word(ebp+8); //41B65B42
    ecx=m.word(0x424f6398); //41B65B45
    ecx=m.byte(ecx+edi); //41B65B4B
    {const U left=ecx.read_masked(0xFFu),right=1u;const U result=left&right;flags=test_flags(result,8);ecx.write_masked(0xFFu,result);} //41B65B4F
    m.put_byte(ebx,ecx.read_masked(0xFFu)); //41B65B52
    ecx=m.word(0x4223ca04); //41B65B54
    {const U left=ecx,right=0x10u;const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //41B65B5A
    {const U left=m.stack_byte(eax+4),right=0u;flags=subtract_flags(left,right,0,8);} //41B65B5D
    if(!flags.zero){ecx=eax;argument_time=true;} //41B65B61
    xmm0=argument_time?m.stack_s(ecx):m.s(ecx); //41B65B64
    m.put(ebx+4,low(xmm0)); //41B65B68
    eax=m.word(0x42518540); //41B65B6D
    ecx=data.tls_array_word_for_fs2c_load(0x41B65B72u); //41B65B72
    eax=m.word(ecx+eax*4); //41B65B79
    eax=m.word(eax+8); //41B65B7C
    {const U left=m.word(0x424b03c0),right=eax;flags=subtract_flags(left,right,0,32);} //41B65B82
    if(!flags.zero&&(flags.sign==flags.overflow))throw UnsupportedCandidateEntryStatePath("native constructor selected cold/property/PEB boundary"); //41B65B88
    ecx=m.word(0x424b03d0); //41B65B8E
    xmm0=m.s(ecx+edi+8); //41B65B94
    m.put(ebx+8,low(xmm0)); //41B65B9A
    {const U left=m.word(0x425006fc),right=eax;flags=subtract_flags(left,right,0,32);} //41B65B9F
    if(!flags.zero&&(flags.sign==flags.overflow))throw UnsupportedCandidateEntryStatePath("native constructor selected cold/property/PEB boundary"); //41B65BA5
    eax=m.word(0x42500658); //41B65BAB
    {const U left=eax,right=eax;flags=test_flags(left&right,32);} //41B65BB0
    if(!flags.zero)goto label_41B65E56; //41B65BB2
    m.stack_put(esi+4,0xa045d7fbu); //41B65BB8
    m.stack_put(esi,0x55f0ac0au); //41B65BBF
    eax=m.stack_word(esi); //41B65BC5
    ecx=m.stack_word(esi+4); //41B65BC7
    m.stack_put(esi+0x64,ecx); //41B65BCA
    m.stack_put(esi+0x60,eax); //41B65BCD
    m.stack_put(esi+4,0xca35df9du); //41B65BD0
    m.stack_put(esi,0x8c5239a0u); //41B65BD7
    eax=m.stack_word(esi); //41B65BDD
    ecx=m.stack_word(esi+4); //41B65BDF
    m.stack_put(esi+0x6c,ecx); //41B65BE2
    m.stack_put(esi+0x68,eax); //41B65BE5
    m.stack_put(esi+4,0xcf268488u); //41B65BE8
    m.stack_put(esi,0x1c92f367u); //41B65BEF
    eax=m.stack_word(esi); //41B65BF5
    ecx=m.stack_word(esi+4); //41B65BF7
    m.stack_put(esi+4,ecx); //41B65BFA
    m.stack_put(esi,eax); //41B65BFD
    m.stack_put(esi+0x74,0xca35df9du); //41B65BFF
    m.stack_put(esi+0x70,0x8c365cd0u); //41B65C06
    eax=m.stack_word(esi+0x70); //41B65C0D
    ecx=m.stack_word(esi+0x74); //41B65C10
    m.stack_put(esi+0xc,ecx); //41B65C13
    m.stack_put(esi+8,eax); //41B65C16
    eax=esi; //41B65C19
    m.stack_put(esi+0x70,eax); //41B65C1B
    m.stack_put(esi+0x74,0u); //41B65C1E
    ecx=m.stack_word(esi+0x70); //41B65C25
    edx=m.stack_word(esi+0x74); //41B65C28
    xmm0=m.stack_f(esi+0x60,true); //41B65C2B
    xmm0=_mm_xor_ps(xmm0,m.f(ecx,true)); //41B65C2F
    m.stack_putf(esi+0x60,xmm0,true); //41B65C32
    m.stack_put(esi+4,0xae4ad4dbu); //41B65C36
    m.stack_put(esi,0x5fcda723u); //41B65C3D
    ecx=m.stack_word(esi); //41B65C43
    edx=m.stack_word(esi+4); //41B65C45
    m.stack_put(esi+0x54,edx); //41B65C48
    m.stack_put(esi+0x50,ecx); //41B65C4B
    m.stack_put(esi+4,0xca35df9du); //41B65C4E
    m.stack_put(esi,0x8c4439a9u); //41B65C55
    ecx=m.stack_word(esi); //41B65C5B
    edx=m.stack_word(esi+4); //41B65C5D
    m.stack_put(esi+0x5c,edx); //41B65C60
    m.stack_put(esi+0x58,ecx); //41B65C63
    m.stack_put(esi+4,0xcf268488u); //41B65C66
    m.stack_put(esi,0x1c92f367u); //41B65C6D
    ecx=m.stack_word(esi); //41B65C73
    edx=m.stack_word(esi+4); //41B65C75
    m.stack_put(esi+4,edx); //41B65C78
    m.stack_put(esi,ecx); //41B65C7B
    m.stack_put(esi+0x74,0xca35df9du); //41B65C7D
    m.stack_put(esi+0x70,0x8c365cd0u); //41B65C84
    ecx=m.stack_word(esi+0x70); //41B65C8B
    edx=m.stack_word(esi+0x74); //41B65C8E
    m.stack_put(esi+0xc,edx); //41B65C91
    m.stack_put(esi+8,ecx); //41B65C94
    m.stack_put(esi+0x70,eax); //41B65C97
    m.stack_put(esi+0x74,0u); //41B65C9A
    ecx=m.stack_word(esi+0x70); //41B65CA1
    edx=m.stack_word(esi+0x74); //41B65CA4
    xmm0=m.stack_f(esi+0x50,true); //41B65CA7
    xmm0=_mm_xor_ps(xmm0,m.f(ecx,true)); //41B65CAB
    m.stack_putf(esi+0x50,xmm0,true); //41B65CAE
    m.stack_put(esi+4,0xa34aebcbu); //41B65CB2
    m.stack_put(esi,0x70f4ac0au); //41B65CB9
    ecx=m.stack_word(esi); //41B65CBF
    edx=m.stack_word(esi+4); //41B65CC1
    m.stack_put(esi+0x74,edx); //41B65CC4
    m.stack_put(esi+0x70,ecx); //41B65CC7
    m.stack_put(esi+4,0xab5d9cf3u); //41B65CCA
    m.stack_put(esi,0xe35f2fb9u); //41B65CD1
    ecx=m.stack_word(esi); //41B65CD7
    edx=m.stack_word(esi+4); //41B65CD9
    m.stack_put(esi+0x7c,edx); //41B65CDC
    m.stack_put(esi+0x78,ecx); //41B65CDF
    m.stack_put(esi+4,0x10090390u); //41B65CE2
    m.stack_put(esi,0x81168dd7u); //41B65CE9
    ecx=m.stack_word(esi); //41B65CEF
    edx=m.stack_word(esi+4); //41B65CF1
    m.stack_put(esi+0x84,edx); //41B65CF4
    m.stack_put(esi+0x80,ecx); //41B65CFA
    m.stack_put(esi+4,0xf61ceb27u); //41B65D00
    m.stack_put(esi,0xc07ad0ecu); //41B65D07
    ecx=m.stack_word(esi); //41B65D0D
    edx=m.stack_word(esi+4); //41B65D0F
    m.stack_put(esi+0x8c,edx); //41B65D12
    m.stack_put(esi+0x88,ecx); //41B65D18
    m.stack_put(esi+4,0xcf268488u); //41B65D1E
    m.stack_put(esi,0x1c92f367u); //41B65D25
    ecx=m.stack_word(esi); //41B65D2B
    edx=m.stack_word(esi+4); //41B65D2D
    m.stack_put(esi+4,edx); //41B65D30
    m.stack_put(esi,ecx); //41B65D33
    m.stack_put(esi+0x34,0xca35df9du); //41B65D35
    m.stack_put(esi+0x30,0x8c365cd0u); //41B65D3C
    ecx=m.stack_word(esi+0x30); //41B65D43
    edx=m.stack_word(esi+0x34); //41B65D46
    m.stack_put(esi+0xc,edx); //41B65D49
    m.stack_put(esi+8,ecx); //41B65D4C
    m.stack_put(esi+0x34,0x796e6ae2u); //41B65D4F
    m.stack_put(esi+0x30,0xce73eab9u); //41B65D56
    ecx=m.stack_word(esi+0x30); //41B65D5D
    edx=m.stack_word(esi+0x34); //41B65D60
    m.stack_put(esi+0x14,edx); //41B65D63
    m.stack_put(esi+0x10,ecx); //41B65D66
    m.stack_put(esi+0x34,0xf61ceb27u); //41B65D69
    m.stack_put(esi+0x30,0xc07ad082u); //41B65D70
    ecx=m.stack_word(esi+0x30); //41B65D77
    edx=m.stack_word(esi+0x34); //41B65D7A
    m.stack_put(esi+0x1c,edx); //41B65D7D
    m.stack_put(esi+0x18,ecx); //41B65D80
    m.stack_put(esi+0x30,eax); //41B65D83
    m.stack_put(esi+0x34,0u); //41B65D86
    ecx=m.stack_word(esi+0x30); //41B65D8D
    edx=m.stack_word(esi+0x34); //41B65D90
    xmm0=m.stack_f(esi+0x70,true); //41B65D93
    xmm0=_mm_xor_ps(xmm0,m.f(ecx,true)); //41B65D97
    m.stack_putf(esi+0x70,xmm0,true); //41B65D9A
    xmm0=m.stack_f(esi+0x80,true); //41B65D9E
    xmm0=_mm_xor_ps(xmm0,m.f(ecx+0x10,true)); //41B65DA5
    m.stack_putf(esi+0x80,xmm0,true); //41B65DA9
    m.stack_put(esi+4,0xbc03a4fbu); //41B65DB0
    m.stack_put(esi,0x39b28042u); //41B65DB7
    ecx=m.stack_word(esi); //41B65DBD
    edx=m.stack_word(esi+4); //41B65DBF
    m.stack_put(esi+0x34,edx); //41B65DC2
    m.stack_put(esi+0x30,ecx); //41B65DC5
    m.stack_put(esi+4,0xca35d5adu); //41B65DC8
    m.stack_put(esi,0xac4535f0u); //41B65DCF
    ecx=m.stack_word(esi); //41B65DD5
    edx=m.stack_word(esi+4); //41B65DD7
    m.stack_put(esi+0x3c,edx); //41B65DDA
    m.stack_put(esi+0x38,ecx); //41B65DDD
    m.stack_put(esi+4,0xcf268488u); //41B65DE0
    m.stack_put(esi,0x1c92f367u); //41B65DE7
    ecx=m.stack_word(esi); //41B65DED
    edx=m.stack_word(esi+4); //41B65DEF
    m.stack_put(esi+4,edx); //41B65DF2
    m.stack_put(esi,ecx); //41B65DF5
    m.stack_put(esi+0x4c,0xca35df9du); //41B65DF7
    m.stack_put(esi+0x48,0x8c365cd0u); //41B65DFE
    ecx=m.stack_word(esi+0x48); //41B65E05
    edx=m.stack_word(esi+0x4c); //41B65E08
    m.stack_put(esi+0xc,edx); //41B65E0B
    m.stack_put(esi+8,ecx); //41B65E0E
    m.stack_put(esi+0x48,eax); //41B65E11
    m.stack_put(esi+0x4c,0u); //41B65E14
    eax=m.stack_word(esi+0x48); //41B65E1B
    ecx=m.stack_word(esi+0x4c); //41B65E1E
    xmm0=m.stack_f(esi+0x30,true); //41B65E21
    xmm0=_mm_xor_ps(xmm0,m.f(eax,true)); //41B65E25
    m.stack_putf(esi+0x30,xmm0,true); //41B65E28
    m.stack_put(esi+0xa8,0xffffffffu); //41B65E2C
    eax=(esi+0x60); //41B65E36
    ecx=(esi+0x50); //41B65E39
    edx=(esi+0x70); //41B65E3C
    edi=(esi+0x30); //41B65E3F
    abi.push_word(eax); //41B65E42
    abi.push_word(ecx); //41B65E43
    abi.push_word(edx); //41B65E44
    abi.push_word(edi); //41B65E45
    edi=m.stack_word(ebp+8); //41B65E46
    {const auto child=abi.begin_call(0x41B65E49u,5);try{const CandidateNativePrimitiveEntry entry(child,abi);extras.format_41bc0660_with_native_entry(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //41B65E49
    {const U left=esp,right=0x10u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //41B65E4E
    eax=m.word(0x42500658); //41B65E51
label_41B65E56:;
    xmm0=m.s(eax+edi); //41B65E56
    m.put(ebx+0xc,low(xmm0)); //41B65E5B
    eax=m.word(0x42518540); //41B65E60
    ecx=data.tls_array_word_for_fs2c_load(0x41B65E65u); //41B65E65
    eax=m.word(ecx+eax*4); //41B65E6C
    ecx=m.word(0x4250070c); //41B65E6F
    {const U left=ecx,right=m.word(eax+8);flags=subtract_flags(left,right,0,32);} //41B65E75
    if(!flags.zero&&(flags.sign==flags.overflow))throw UnsupportedCandidateEntryStatePath("native constructor selected cold/property/PEB boundary"); //41B65E7B
    eax=m.word(0x425008d0); //41B65E81
    {const U left=eax,right=eax;flags=test_flags(left&right,32);} //41B65E86
    if(!flags.zero)goto label_41B6612C; //41B65E88
    m.stack_put(esi+4,0xa045d7fbu); //41B65E8E
    m.stack_put(esi,0x55f0ac0au); //41B65E95
    eax=m.stack_word(esi); //41B65E9B
    ecx=m.stack_word(esi+4); //41B65E9D
    m.stack_put(esi+0x64,ecx); //41B65EA0
    m.stack_put(esi+0x60,eax); //41B65EA3
    m.stack_put(esi+4,0xca35df9du); //41B65EA6
    m.stack_put(esi,0x8c5239a0u); //41B65EAD
    eax=m.stack_word(esi); //41B65EB3
    ecx=m.stack_word(esi+4); //41B65EB5
    m.stack_put(esi+0x6c,ecx); //41B65EB8
    m.stack_put(esi+0x68,eax); //41B65EBB
    m.stack_put(esi+4,0xcf268488u); //41B65EBE
    m.stack_put(esi,0x1c92f367u); //41B65EC5
    eax=m.stack_word(esi); //41B65ECB
    ecx=m.stack_word(esi+4); //41B65ECD
    m.stack_put(esi+4,ecx); //41B65ED0
    m.stack_put(esi,eax); //41B65ED3
    m.stack_put(esi+0x74,0xca35df9du); //41B65ED5
    m.stack_put(esi+0x70,0x8c365cd0u); //41B65EDC
    eax=m.stack_word(esi+0x70); //41B65EE3
    ecx=m.stack_word(esi+0x74); //41B65EE6
    m.stack_put(esi+0xc,ecx); //41B65EE9
    m.stack_put(esi+8,eax); //41B65EEC
    eax=esi; //41B65EEF
    m.stack_put(esi+0x70,eax); //41B65EF1
    m.stack_put(esi+0x74,0u); //41B65EF4
    ecx=m.stack_word(esi+0x70); //41B65EFB
    edx=m.stack_word(esi+0x74); //41B65EFE
    xmm0=m.stack_f(esi+0x60,true); //41B65F01
    xmm0=_mm_xor_ps(xmm0,m.f(ecx,true)); //41B65F05
    m.stack_putf(esi+0x60,xmm0,true); //41B65F08
    m.stack_put(esi+4,0xae4ad4dbu); //41B65F0C
    m.stack_put(esi,0x5fcda723u); //41B65F13
    ecx=m.stack_word(esi); //41B65F19
    edx=m.stack_word(esi+4); //41B65F1B
    m.stack_put(esi+0x54,edx); //41B65F1E
    m.stack_put(esi+0x50,ecx); //41B65F21
    m.stack_put(esi+4,0xca35df9du); //41B65F24
    m.stack_put(esi,0x8c4439a9u); //41B65F2B
    ecx=m.stack_word(esi); //41B65F31
    edx=m.stack_word(esi+4); //41B65F33
    m.stack_put(esi+0x5c,edx); //41B65F36
    m.stack_put(esi+0x58,ecx); //41B65F39
    m.stack_put(esi+4,0xcf268488u); //41B65F3C
    m.stack_put(esi,0x1c92f367u); //41B65F43
    ecx=m.stack_word(esi); //41B65F49
    edx=m.stack_word(esi+4); //41B65F4B
    m.stack_put(esi+4,edx); //41B65F4E
    m.stack_put(esi,ecx); //41B65F51
    m.stack_put(esi+0x74,0xca35df9du); //41B65F53
    m.stack_put(esi+0x70,0x8c365cd0u); //41B65F5A
    ecx=m.stack_word(esi+0x70); //41B65F61
    edx=m.stack_word(esi+0x74); //41B65F64
    m.stack_put(esi+0xc,edx); //41B65F67
    m.stack_put(esi+8,ecx); //41B65F6A
    m.stack_put(esi+0x70,eax); //41B65F6D
    m.stack_put(esi+0x74,0u); //41B65F70
    ecx=m.stack_word(esi+0x70); //41B65F77
    edx=m.stack_word(esi+0x74); //41B65F7A
    xmm0=m.stack_f(esi+0x50,true); //41B65F7D
    xmm0=_mm_xor_ps(xmm0,m.f(ecx,true)); //41B65F81
    m.stack_putf(esi+0x50,xmm0,true); //41B65F84
    m.stack_put(esi+4,0xa34aebcbu); //41B65F88
    m.stack_put(esi,0x70f4ac0au); //41B65F8F
    ecx=m.stack_word(esi); //41B65F95
    edx=m.stack_word(esi+4); //41B65F97
    m.stack_put(esi+0x74,edx); //41B65F9A
    m.stack_put(esi+0x70,ecx); //41B65F9D
    m.stack_put(esi+4,0xab5d9cf3u); //41B65FA0
    m.stack_put(esi,0xe35f2fb9u); //41B65FA7
    ecx=m.stack_word(esi); //41B65FAD
    edx=m.stack_word(esi+4); //41B65FAF
    m.stack_put(esi+0x7c,edx); //41B65FB2
    m.stack_put(esi+0x78,ecx); //41B65FB5
    m.stack_put(esi+4,0x790b078bu); //41B65FB8
    m.stack_put(esi,0x9a168dd7u); //41B65FBF
    ecx=m.stack_word(esi); //41B65FC5
    edx=m.stack_word(esi+4); //41B65FC7
    m.stack_put(esi+0x84,edx); //41B65FCA
    m.stack_put(esi+0x80,ecx); //41B65FD0
    m.stack_put(esi+4,0xf61ceb27u); //41B65FD6
    m.stack_put(esi,0xc07ad082u); //41B65FDD
    ecx=m.stack_word(esi); //41B65FE3
    edx=m.stack_word(esi+4); //41B65FE5
    m.stack_put(esi+0x8c,edx); //41B65FE8
    m.stack_put(esi+0x88,ecx); //41B65FEE
    m.stack_put(esi+4,0xcf268488u); //41B65FF4
    m.stack_put(esi,0x1c92f367u); //41B65FFB
    ecx=m.stack_word(esi); //41B66001
    edx=m.stack_word(esi+4); //41B66003
    m.stack_put(esi+4,edx); //41B66006
    m.stack_put(esi,ecx); //41B66009
    m.stack_put(esi+0x34,0xca35df9du); //41B6600B
    m.stack_put(esi+0x30,0x8c365cd0u); //41B66012
    ecx=m.stack_word(esi+0x30); //41B66019
    edx=m.stack_word(esi+0x34); //41B6601C
    m.stack_put(esi+0xc,edx); //41B6601F
    m.stack_put(esi+8,ecx); //41B66022
    m.stack_put(esi+0x34,0x796e6ae2u); //41B66025
    m.stack_put(esi+0x30,0xce73eab9u); //41B6602C
    ecx=m.stack_word(esi+0x30); //41B66033
    edx=m.stack_word(esi+0x34); //41B66036
    m.stack_put(esi+0x14,edx); //41B66039
    m.stack_put(esi+0x10,ecx); //41B6603C
    m.stack_put(esi+0x34,0xf61ceb27u); //41B6603F
    m.stack_put(esi+0x30,0xc07ad082u); //41B66046
    ecx=m.stack_word(esi+0x30); //41B6604D
    edx=m.stack_word(esi+0x34); //41B66050
    m.stack_put(esi+0x1c,edx); //41B66053
    m.stack_put(esi+0x18,ecx); //41B66056
    m.stack_put(esi+0x30,eax); //41B66059
    m.stack_put(esi+0x34,0u); //41B6605C
    ecx=m.stack_word(esi+0x30); //41B66063
    edx=m.stack_word(esi+0x34); //41B66066
    xmm0=m.stack_f(esi+0x70,true); //41B66069
    xmm0=_mm_xor_ps(xmm0,m.f(ecx,true)); //41B6606D
    m.stack_putf(esi+0x70,xmm0,true); //41B66070
    xmm0=m.stack_f(esi+0x80,true); //41B66074
    xmm0=_mm_xor_ps(xmm0,m.f(ecx+0x10,true)); //41B6607B
    m.stack_putf(esi+0x80,xmm0,true); //41B6607F
    m.stack_put(esi+4,0xbc03a4fbu); //41B66086
    m.stack_put(esi,0x39b28042u); //41B6608D
    ecx=m.stack_word(esi); //41B66093
    edx=m.stack_word(esi+4); //41B66095
    m.stack_put(esi+0x34,edx); //41B66098
    m.stack_put(esi+0x30,ecx); //41B6609B
    m.stack_put(esi+4,0xca35d5adu); //41B6609E
    m.stack_put(esi,0xac4535f0u); //41B660A5
    ecx=m.stack_word(esi); //41B660AB
    edx=m.stack_word(esi+4); //41B660AD
    m.stack_put(esi+0x3c,edx); //41B660B0
    m.stack_put(esi+0x38,ecx); //41B660B3
    m.stack_put(esi+4,0xcf268488u); //41B660B6
    m.stack_put(esi,0x1c92f367u); //41B660BD
    ecx=m.stack_word(esi); //41B660C3
    edx=m.stack_word(esi+4); //41B660C5
    m.stack_put(esi+4,edx); //41B660C8
    m.stack_put(esi,ecx); //41B660CB
    m.stack_put(esi+0x4c,0xca35df9du); //41B660CD
    m.stack_put(esi+0x48,0x8c365cd0u); //41B660D4
    ecx=m.stack_word(esi+0x48); //41B660DB
    edx=m.stack_word(esi+0x4c); //41B660DE
    m.stack_put(esi+0xc,edx); //41B660E1
    m.stack_put(esi+8,ecx); //41B660E4
    m.stack_put(esi+0x48,eax); //41B660E7
    m.stack_put(esi+0x4c,0u); //41B660EA
    eax=m.stack_word(esi+0x48); //41B660F1
    ecx=m.stack_word(esi+0x4c); //41B660F4
    xmm0=m.stack_f(esi+0x30,true); //41B660F7
    xmm0=_mm_xor_ps(xmm0,m.f(eax,true)); //41B660FB
    m.stack_putf(esi+0x30,xmm0,true); //41B660FE
    m.stack_put(esi+0xa8,0xffffffffu); //41B66102
    eax=(esi+0x60); //41B6610C
    ecx=(esi+0x50); //41B6610F
    edx=(esi+0x70); //41B66112
    edi=(esi+0x30); //41B66115
    abi.push_word(eax); //41B66118
    abi.push_word(ecx); //41B66119
    abi.push_word(edx); //41B6611A
    abi.push_word(edi); //41B6611B
    edi=m.stack_word(ebp+8); //41B6611C
    {const auto child=abi.begin_call(0x41B6611Fu,5);try{const CandidateNativePrimitiveEntry entry(child,abi);extras.format_41bc0660_with_native_entry(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //41B6611F
    {const U left=esp,right=0x10u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //41B66124
    eax=m.word(0x425008d0); //41B66127
label_41B6612C:;
    xmm0=m.s(eax+edi); //41B6612C
    m.put(ebx+0x10,low(xmm0)); //41B66131
    eax=m.word(0x42518540); //41B66136
    ecx=data.tls_array_word_for_fs2c_load(0x41B6613Bu); //41B6613B
    eax=m.word(ecx+eax*4); //41B66142
    eax=m.word(eax+8); //41B66145
    {const U left=m.word(0x424fd7ac),right=eax;flags=subtract_flags(left,right,0,32);} //41B6614B
    if(!flags.zero&&(flags.sign==flags.overflow))throw UnsupportedCandidateEntryStatePath("native constructor selected cold/property/PEB boundary"); //41B66151
    ecx=m.word(0x424f4b24); //41B66157
    xmm0=m.s(ecx+edi); //41B6615D
    m.put(ebx+0x14,low(xmm0)); //41B66162
    xmm0=m.s(ecx+edi+4); //41B66167
    m.put(ebx+0x18,low(xmm0)); //41B6616D
    xmm0=m.s(ecx+edi+8); //41B66172
    m.put(ebx+0x1c,low(xmm0)); //41B66178
    {const U left=m.word(0x424fdda0),right=eax;flags=subtract_flags(left,right,0,32);} //41B6617D
    if(!flags.zero&&(flags.sign==flags.overflow))throw UnsupportedCandidateEntryStatePath("native constructor selected cold/property/PEB boundary"); //41B66183
    eax=m.word(0x425006e8); //41B66189
    {const U left=eax,right=eax;flags=test_flags(left&right,32);} //41B6618E
    if(!flags.zero)goto label_41B663B2; //41B66190
    m.stack_put(esi+4,0xbc4fe8e4u); //41B66196
    m.stack_put(esi,0x73d1ac0au); //41B6619D
    eax=m.stack_word(esi); //41B661A3
    ecx=m.stack_word(esi+4); //41B661A5
    m.stack_put(esi+0x74,ecx); //41B661A8
    m.stack_put(esi+0x70,eax); //41B661AB
    m.stack_put(esi+4,0xca35df9du); //41B661AE
    m.stack_put(esi,0x8c5833b9u); //41B661B5
    eax=m.stack_word(esi); //41B661BB
    ecx=m.stack_word(esi+4); //41B661BD
    m.stack_put(esi+0x7c,ecx); //41B661C0
    m.stack_put(esi+0x78,eax); //41B661C3
    m.stack_put(esi+4,0xcf268488u); //41B661C6
    m.stack_put(esi,0x1c92f367u); //41B661CD
    eax=m.stack_word(esi); //41B661D3
    ecx=m.stack_word(esi+4); //41B661D5
    m.stack_put(esi+4,ecx); //41B661D8
    m.stack_put(esi,eax); //41B661DB
    m.stack_put(esi+0x64,0xca35df9du); //41B661DD
    m.stack_put(esi+0x60,0x8c365cd0u); //41B661E4
    eax=m.stack_word(esi+0x60); //41B661EB
    ecx=m.stack_word(esi+0x64); //41B661EE
    m.stack_put(esi+0xc,ecx); //41B661F1
    m.stack_put(esi+8,eax); //41B661F4
    eax=esi; //41B661F7
    m.stack_put(esi+0x60,eax); //41B661F9
    m.stack_put(esi+0x64,0u); //41B661FC
    ecx=m.stack_word(esi+0x60); //41B66203
    edx=m.stack_word(esi+0x64); //41B66206
    xmm0=m.stack_f(esi+0x70,true); //41B66209
    xmm0=_mm_xor_ps(xmm0,m.f(ecx,true)); //41B6620D
    m.stack_putf(esi+0x70,xmm0,true); //41B66210
    m.stack_put(esi+4,0x8a43f7e9u); //41B66214
    m.stack_put(esi,0x5ecda723u); //41B6621B
    ecx=m.stack_word(esi); //41B66221
    edx=m.stack_word(esi+4); //41B66223
    m.stack_put(esi+0x64,edx); //41B66226
    m.stack_put(esi+0x60,ecx); //41B66229
    m.stack_put(esi+4,0xca35dfe4u); //41B6622C
    m.stack_put(esi,0xf85f28beu); //41B66233
    ecx=m.stack_word(esi); //41B66239
    edx=m.stack_word(esi+4); //41B6623B
    m.stack_put(esi+0x6c,edx); //41B6623E
    m.stack_put(esi+0x68,ecx); //41B66241
    m.stack_put(esi+4,0xcf268488u); //41B66244
    m.stack_put(esi,0x1c92f367u); //41B6624B
    ecx=m.stack_word(esi); //41B66251
    edx=m.stack_word(esi+4); //41B66253
    m.stack_put(esi+4,edx); //41B66256
    m.stack_put(esi,ecx); //41B66259
    m.stack_put(esi+0x54,0xca35df9du); //41B6625B
    m.stack_put(esi+0x50,0x8c365cd0u); //41B66262
    ecx=m.stack_word(esi+0x50); //41B66269
    edx=m.stack_word(esi+0x54); //41B6626C
    m.stack_put(esi+0xc,edx); //41B6626F
    m.stack_put(esi+8,ecx); //41B66272
    m.stack_put(esi+0x50,eax); //41B66275
    m.stack_put(esi+0x54,0u); //41B66278
    ecx=m.stack_word(esi+0x50); //41B6627F
    edx=m.stack_word(esi+0x54); //41B66282
    xmm0=m.stack_f(esi+0x60,true); //41B66285
    xmm0=_mm_xor_ps(xmm0,m.f(ecx,true)); //41B66289
    m.stack_putf(esi+0x60,xmm0,true); //41B6628C
    m.stack_put(esi+4,0xbc4fe8e4u); //41B66290
    m.stack_put(esi,0x73d1ac0au); //41B66297
    ecx=m.stack_word(esi); //41B6629D
    edx=m.stack_word(esi+4); //41B6629F
    m.stack_put(esi+0x54,edx); //41B662A2
    m.stack_put(esi+0x50,ecx); //41B662A5
    m.stack_put(esi+4,0xca35df9du); //41B662A8
    m.stack_put(esi,0x8c5833b9u); //41B662AF
    ecx=m.stack_word(esi); //41B662B5
    edx=m.stack_word(esi+4); //41B662B7
    m.stack_put(esi+0x5c,edx); //41B662BA
    m.stack_put(esi+0x58,ecx); //41B662BD
    m.stack_put(esi+4,0xcf268488u); //41B662C0
    m.stack_put(esi,0x1c92f367u); //41B662C7
    ecx=m.stack_word(esi); //41B662CD
    edx=m.stack_word(esi+4); //41B662CF
    m.stack_put(esi+4,edx); //41B662D2
    m.stack_put(esi,ecx); //41B662D5
    m.stack_put(esi+0x34,0xca35df9du); //41B662D7
    m.stack_put(esi+0x30,0x8c365cd0u); //41B662DE
    ecx=m.stack_word(esi+0x30); //41B662E5
    edx=m.stack_word(esi+0x34); //41B662E8
    m.stack_put(esi+0xc,edx); //41B662EB
    m.stack_put(esi+8,ecx); //41B662EE
    m.stack_put(esi+0x30,eax); //41B662F1
    m.stack_put(esi+0x34,0u); //41B662F4
    ecx=m.stack_word(esi+0x30); //41B662FB
    edx=m.stack_word(esi+0x34); //41B662FE
    xmm0=m.stack_f(esi+0x50,true); //41B66301
    xmm0=_mm_xor_ps(xmm0,m.f(ecx,true)); //41B66305
    m.stack_putf(esi+0x50,xmm0,true); //41B66308
    m.stack_put(esi+4,0xbc03a4fbu); //41B6630C
    m.stack_put(esi,0x39b28042u); //41B66313
    ecx=m.stack_word(esi); //41B66319
    edx=m.stack_word(esi+4); //41B6631B
    m.stack_put(esi+0x34,edx); //41B6631E
    m.stack_put(esi+0x30,ecx); //41B66321
    m.stack_put(esi+4,0xca35d5adu); //41B66324
    m.stack_put(esi,0xac4535f0u); //41B6632B
    ecx=m.stack_word(esi); //41B66331
    edx=m.stack_word(esi+4); //41B66333
    m.stack_put(esi+0x3c,edx); //41B66336
    m.stack_put(esi+0x38,ecx); //41B66339
    m.stack_put(esi+4,0xcf268488u); //41B6633C
    m.stack_put(esi,0x1c92f367u); //41B66343
    ecx=m.stack_word(esi); //41B66349
    edx=m.stack_word(esi+4); //41B6634B
    m.stack_put(esi+4,edx); //41B6634E
    m.stack_put(esi,ecx); //41B66351
    m.stack_put(esi+0x4c,0xca35df9du); //41B66353
    m.stack_put(esi+0x48,0x8c365cd0u); //41B6635A
    ecx=m.stack_word(esi+0x48); //41B66361
    edx=m.stack_word(esi+0x4c); //41B66364
    m.stack_put(esi+0xc,edx); //41B66367
    m.stack_put(esi+8,ecx); //41B6636A
    m.stack_put(esi+0x48,eax); //41B6636D
    m.stack_put(esi+0x4c,0u); //41B66370
    eax=m.stack_word(esi+0x48); //41B66377
    ecx=m.stack_word(esi+0x4c); //41B6637A
    xmm0=m.stack_f(esi+0x30,true); //41B6637D
    xmm0=_mm_xor_ps(xmm0,m.f(eax,true)); //41B66381
    m.stack_putf(esi+0x30,xmm0,true); //41B66384
    m.stack_put(esi+0xa8,0xffffffffu); //41B66388
    eax=(esi+0x70); //41B66392
    ecx=(esi+0x60); //41B66395
    edx=(esi+0x50); //41B66398
    edi=(esi+0x30); //41B6639B
    abi.push_word(eax); //41B6639E
    abi.push_word(ecx); //41B6639F
    abi.push_word(edx); //41B663A0
    abi.push_word(edi); //41B663A1
    edi=m.stack_word(ebp+8); //41B663A2
    {const auto child=abi.begin_call(0x41B663A5u,5);try{const CandidateNativePrimitiveEntry entry(child,abi);extras.format_41bc0660_with_native_entry(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //41B663A5
    {const U left=esp,right=0x10u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //41B663AA
    eax=m.word(0x425006e8); //41B663AD
label_41B663B2:;
    xmm0=m.s(eax+edi+0x1c); //41B663B2
    m.put(ebx+0x20,low(xmm0)); //41B663B8
    eax=m.word(0x424afd68); //41B663BD
    eax=m.word(eax); //41B663C2
    {const U left=eax,right=eax;flags=test_flags(left&right,32);} //41B663C4
    if(flags.zero)goto label_41B663F4; //41B663C6
    {const U left=eax,right=0xfffu;flags=subtract_flags(left,right,0,32);} //41B663C8
    if(!(!flags.carry&&!flags.zero))throw UnsupportedCandidateEntryStatePath("native constructor selected cold/property/PEB boundary");goto label_41B663F4; //41B663CD
label_41B663F4:;
    ecx=m.word(0x42518540); //41B663F4
    edx=data.tls_array_word_for_fs2c_load(0x41B663FAu); //41B663FA
    ecx=m.word(edx+ecx*4); //41B66401
    ecx=m.word(ecx+8); //41B66404
    {const U left=eax,right=edi;flags=subtract_flags(left,right,0,32);} //41B6640A
    if(!flags.zero)goto label_41B66504; //41B6640C
    {const U left=m.word(0x42506c90),right=ecx;flags=subtract_flags(left,right,0,32);} //41B66412
    if(!flags.zero&&(flags.sign==flags.overflow))throw UnsupportedCandidateEntryStatePath("native constructor selected cold/property/PEB boundary"); //41B66418
    eax=m.word(0x42506c8c); //41B6641E
    {const U left=m.word(eax+edi),right=0u;flags=subtract_flags(left,right,0,32);} //41B66423
    if(flags.zero)goto label_41B66443; //41B66427
    eax=m.word(0x42518540); //41B66429
    ecx=data.tls_array_word_for_fs2c_load(0x41B6642Eu); //41B6642E
    eax=m.word(ecx+eax*4); //41B66435
    ecx=m.word(eax+8); //41B66438
    goto label_41B66504; //41B6643E
label_41B66443:;
    eax=common.peb_object(); //41B66443
    ecx=m.word(eax+0xa8); //41B66449
    {const U left=ecx,right=m.word(eax+0xa4);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //41B6644F
    {const U left=ecx,right=m.word(eax+0xb8);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //41B66455
    {const U left=ecx,right=m.word(eax+0xbc);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //41B6645B
    {const U left=ecx,right=m.word(eax+0x64);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //41B66461
    eax=0xe3515513u; //41B66464
    eax=rotate_word(eax,3u,false,flags); //41B66469
    {const U left=eax,right=0x1cd5ba1eu;const U result=left-right;flags=subtract_flags(left,right,0,32);eax=result;} //41B6646C
    eax=rotate_word(eax,0x13u,true,flags); //41B66471
    {const U left=eax,right=0x67805f96u;const U result=left^right;flags=test_flags(result,32);eax=result;} //41B66474
    (void)0; // real zero-count metadata/flag identity //41B66479
    (void)0; // real zero-count metadata/flag identity //41B6647C
    {const U left=eax,right=0x1c5d5cebu;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //41B6647F
    (void)0; //41B66484
    (void)0; //41B66485
    (void)0; //41B66486
    m.stack_put(esi,eax); //41B66487
    m.stack_put(esi+0xa8,0xffffffffu); //41B66489
    {const U left=m.stack_word(esi),right=ecx;flags=subtract_flags(left,right,0,32);} //41B66493
    if(!(flags.zero))throw UnsupportedCandidateEntryStatePath("native constructor selected cold/property/PEB boundary");goto label_41B664BB; //41B66495
label_41B664BB:;
    eax=extras.instruction_operand_word(0x41B664BCu); //41B664BB
    (void)0; //41B664C0
    (void)0; //41B664C3
    (void)0; //41B664C6
    (void)0; //41B664C9
    (void)0; //41B664CC
    (void)0; //41B664D1
    (void)0; // real zero-count metadata/flag identity //41B664D6
    (void)0; //41B664D9
    goto label_41B664DE; //41B664DC
label_41B664DE:;
    m.stack_put(esi,eax); //41B664DE
    ecx=m.stack_word(esi); //41B664E0
    eax=m.word(ecx); //41B664E2
    {const U table=eax.read(),target=m.word(table+0x174u);const auto child=abi.begin_call(0x41B664E4u,6);try{const CandidateNativePrimitiveEntry entry(child,abi);const auto al=engine.engine_virtual174_al_from_target(entry,table,target);abi.complete_opaque_call(child);eax.write_masked(0xFFu,al);}catch(...){abi.fail_opaque_call(child);throw;}} //41B664E4
    ecx=m.word(0x42518540); //41B664EA
    edx=data.tls_array_word_for_fs2c_load(0x41B664F0u); //41B664F0
    ecx=m.word(edx+ecx*4); //41B664F7
    ecx=m.word(ecx+8); //41B664FA
    {const U left=eax.read_masked(0xFFu),right=eax.read_masked(0xFFu);flags=test_flags(left&right,8);} //41B66500
    if(flags.zero)goto label_41B6654D; //41B66502
label_41B66504:;
    {const U left=m.word(0x42500674),right=ecx;flags=subtract_flags(left,right,0,32);} //41B66504
    if(!flags.zero&&(flags.sign==flags.overflow))throw UnsupportedCandidateEntryStatePath("native constructor selected cold/property/PEB boundary"); //41B6650A
    eax=m.word(0x42500650); //41B66510
label_41B66515:;
    xmm0=m.s(eax+edi); //41B66515
    m.put(ebx+0x24,low(xmm0)); //41B6651A
    xmm0=m.s(eax+edi+4); //41B6651F
    m.put(ebx+0x28,low(xmm0)); //41B66525
    xmm0=m.s(eax+edi+8); //41B6652A
    m.put(ebx+0x2c,low(xmm0)); //41B66530
    eax=m.stack_word(esi+0xa0); //41B66535
    abi.define_exception_chain_head(eax); //41B6653B
    eax=ebx; //41B66541
    esp=(ebp-0xc); //41B66543
    esi=abi.pop_word(); //41B66546
    edi=abi.pop_word(); //41B66547
    ebx=abi.pop_word(); //41B66548
    ebp=abi.pop_word(); //41B66549
    abi.return_from_closed(call.return_eip,0xCu);return; //41B6654A
label_41B6654D:;
    {const U left=m.word(0x425008c4),right=ecx;flags=subtract_flags(left,right,0,32);} //41B6654D
    if(!flags.zero&&(flags.sign==flags.overflow))throw UnsupportedCandidateEntryStatePath("native constructor selected cold/property/PEB boundary"); //41B66553
    eax=m.word(0x424fdd7c); //41B66559
    {const U left=eax,right=eax;flags=test_flags(left&right,32);} //41B6655E
    if(!flags.zero)goto label_41B66515; //41B66560
    m.stack_put(esi+4,0xa847e8eeu); //41B66562
    m.stack_put(esi,0x78f39603u); //41B66569
    eax=m.stack_word(esi); //41B6656F
    ecx=m.stack_word(esi+4); //41B66571
    m.stack_put(esi+0x74,ecx); //41B66574
    m.stack_put(esi+0x70,eax); //41B66577
    m.stack_put(esi+4,0xca35df9du); //41B6657A
    m.stack_put(esi,0x8c365cd0u); //41B66581
    eax=m.stack_word(esi); //41B66587
    ecx=m.stack_word(esi+4); //41B66589
    m.stack_put(esi+0x7c,ecx); //41B6658C
    m.stack_put(esi+0x78,eax); //41B6658F
    m.stack_put(esi+4,0xcf268488u); //41B66592
    m.stack_put(esi,0x1c92f367u); //41B66599
    eax=m.stack_word(esi); //41B6659F
    ecx=m.stack_word(esi+4); //41B665A1
    m.stack_put(esi+4,ecx); //41B665A4
    m.stack_put(esi,eax); //41B665A7
    m.stack_put(esi+0x64,0xca35df9du); //41B665A9
    m.stack_put(esi+0x60,0x8c365cd0u); //41B665B0
    eax=m.stack_word(esi+0x60); //41B665B7
    ecx=m.stack_word(esi+0x64); //41B665BA
    m.stack_put(esi+0xc,ecx); //41B665BD
    m.stack_put(esi+8,eax); //41B665C0
    eax=esi; //41B665C3
    m.stack_put(esi+0x60,eax); //41B665C5
    m.stack_put(esi+0x64,0u); //41B665C8
    ecx=m.stack_word(esi+0x60); //41B665CF
    edx=m.stack_word(esi+0x64); //41B665D2
    xmm0=m.stack_f(esi+0x70,true); //41B665D5
    xmm0=_mm_xor_ps(xmm0,m.f(ecx,true)); //41B665D9
    m.stack_putf(esi+0x70,xmm0,true); //41B665DC
    m.stack_put(esi+4,0x9f43f7e9u); //41B665E0
    m.stack_put(esi,0x5ecda723u); //41B665E7
    ecx=m.stack_word(esi); //41B665ED
    edx=m.stack_word(esi+4); //41B665EF
    m.stack_put(esi+0x64,edx); //41B665F2
    m.stack_put(esi+0x60,ecx); //41B665F5
    m.stack_put(esi+4,0xca35dfefu); //41B665F8
    m.stack_put(esi,0xe94f3dbcu); //41B665FF
    ecx=m.stack_word(esi); //41B66605
    edx=m.stack_word(esi+4); //41B66607
    m.stack_put(esi+0x6c,edx); //41B6660A
    m.stack_put(esi+0x68,ecx); //41B6660D
    m.stack_put(esi+4,0xcf268488u); //41B66610
    m.stack_put(esi,0x1c92f367u); //41B66617
    ecx=m.stack_word(esi); //41B6661D
    edx=m.stack_word(esi+4); //41B6661F
    m.stack_put(esi+4,edx); //41B66622
    m.stack_put(esi,ecx); //41B66625
    m.stack_put(esi+0x54,0xca35df9du); //41B66627
    m.stack_put(esi+0x50,0x8c365cd0u); //41B6662E
    ecx=m.stack_word(esi+0x50); //41B66635
    edx=m.stack_word(esi+0x54); //41B66638
    m.stack_put(esi+0xc,edx); //41B6663B
    m.stack_put(esi+8,ecx); //41B6663E
    m.stack_put(esi+0x50,eax); //41B66641
    m.stack_put(esi+0x54,0u); //41B66644
    ecx=m.stack_word(esi+0x50); //41B6664B
    edx=m.stack_word(esi+0x54); //41B6664E
    xmm0=m.stack_f(esi+0x60,true); //41B66651
    xmm0=_mm_xor_ps(xmm0,m.f(ecx,true)); //41B66655
    m.stack_putf(esi+0x60,xmm0,true); //41B66658
    m.stack_put(esi+4,0xae53f7e1u); //41B6665C
    m.stack_put(esi,0x4ae69620u); //41B66663
    ecx=m.stack_word(esi); //41B66669
    edx=m.stack_word(esi+4); //41B6666B
    m.stack_put(esi+0x54,edx); //41B6666E
    m.stack_put(esi+0x50,ecx); //41B66671
    m.stack_put(esi+4,0xca46baf1u); //41B66674
    m.stack_put(esi,0xeb581dbcu); //41B6667B
    ecx=m.stack_word(esi); //41B66681
    edx=m.stack_word(esi+4); //41B66683
    m.stack_put(esi+0x5c,edx); //41B66686
    m.stack_put(esi+0x58,ecx); //41B66689
    m.stack_put(esi+4,0xcf268488u); //41B6668C
    m.stack_put(esi,0x1c92f367u); //41B66693
    ecx=m.stack_word(esi); //41B66699
    edx=m.stack_word(esi+4); //41B6669B
    m.stack_put(esi+4,edx); //41B6669E
    m.stack_put(esi,ecx); //41B666A1
    m.stack_put(esi+0x34,0xca35df9du); //41B666A3
    m.stack_put(esi+0x30,0x8c365cd0u); //41B666AA
    ecx=m.stack_word(esi+0x30); //41B666B1
    edx=m.stack_word(esi+0x34); //41B666B4
    m.stack_put(esi+0xc,edx); //41B666B7
    m.stack_put(esi+8,ecx); //41B666BA
    m.stack_put(esi+0x30,eax); //41B666BD
    m.stack_put(esi+0x34,0u); //41B666C0
    ecx=m.stack_word(esi+0x30); //41B666C7
    edx=m.stack_word(esi+0x34); //41B666CA
    xmm0=m.stack_f(esi+0x50,true); //41B666CD
    xmm0=_mm_xor_ps(xmm0,m.f(ecx,true)); //41B666D1
    m.stack_putf(esi+0x50,xmm0,true); //41B666D4
    m.stack_put(esi+4,0xbc03a4fbu); //41B666D8
    m.stack_put(esi,0x39b28042u); //41B666DF
    ecx=m.stack_word(esi); //41B666E5
    edx=m.stack_word(esi+4); //41B666E7
    m.stack_put(esi+0x34,edx); //41B666EA
    m.stack_put(esi+0x30,ecx); //41B666ED
    m.stack_put(esi+4,0xca35d5adu); //41B666F0
    m.stack_put(esi,0xac4535f0u); //41B666F7
    ecx=m.stack_word(esi); //41B666FD
    edx=m.stack_word(esi+4); //41B666FF
    m.stack_put(esi+0x3c,edx); //41B66702
    m.stack_put(esi+0x38,ecx); //41B66705
    m.stack_put(esi+4,0xcf268488u); //41B66708
    m.stack_put(esi,0x1c92f367u); //41B6670F
    ecx=m.stack_word(esi); //41B66715
    edx=m.stack_word(esi+4); //41B66717
    m.stack_put(esi+4,edx); //41B6671A
    m.stack_put(esi,ecx); //41B6671D
    m.stack_put(esi+0x4c,0xca35df9du); //41B6671F
    m.stack_put(esi+0x48,0x8c365cd0u); //41B66726
    ecx=m.stack_word(esi+0x48); //41B6672D
    edx=m.stack_word(esi+0x4c); //41B66730
    m.stack_put(esi+0xc,edx); //41B66733
    m.stack_put(esi+8,ecx); //41B66736
    m.stack_put(esi+0x48,eax); //41B66739
    m.stack_put(esi+0x4c,0u); //41B6673C
    eax=m.stack_word(esi+0x48); //41B66743
    ecx=m.stack_word(esi+0x4c); //41B66746
    xmm0=m.stack_f(esi+0x30,true); //41B66749
    xmm0=_mm_xor_ps(xmm0,m.f(eax,true)); //41B6674D
    m.stack_putf(esi+0x30,xmm0,true); //41B66750
    m.stack_put(esi+0xa8,0xffffffffu); //41B66754
    eax=(esi+0x70); //41B6675E
    ecx=(esi+0x60); //41B66761
    edx=(esi+0x50); //41B66764
    edi=(esi+0x30); //41B66767
    abi.push_word(eax); //41B6676A
    abi.push_word(ecx); //41B6676B
    abi.push_word(edx); //41B6676C
    abi.push_word(edi); //41B6676D
    edi=m.stack_word(ebp+8); //41B6676E
    {const auto child=abi.begin_call(0x41B66771u,5);try{const CandidateNativePrimitiveEntry entry(child,abi);extras.format_41bc0660_with_native_entry(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //41B66771
    {const U left=esp,right=0x10u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //41B66776
    eax=m.word(0x424fdd7c); //41B66779
    goto label_41B66515; //41B6677E
}
} // namespace fc
