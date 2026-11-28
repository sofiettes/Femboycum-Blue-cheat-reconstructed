#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_leaf.hpp"
#include <array>
#include <bit>
#include <cstring>
#include <emmintrin.h>

namespace fc {
namespace {
using U=std::uint32_t;using F=__m128;using Abi=CandidateNativeAbiState;
using Boundary=CandidateNativeCallBoundary;using Reg=CandidateNativeRegister;
using Frame=CandidateCollectionCallFrame;using Common=CandidateEntryCollectionEffects;
using Extras=CandidateEntryStateEffects;using NativeData=CandidateEntryStateNativeData;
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
Flags float_flags(F left,F right,bool wide_value=false) noexcept {
    bool greater_equal,equal;
    if(wide_value){const auto a=_mm_castps_pd(left),b=_mm_castps_pd(right);
        greater_equal=(_mm_movemask_pd(_mm_cmpge_sd(a,b))&1)!=0;
        equal=(_mm_movemask_pd(_mm_or_pd(_mm_cmpeq_sd(a,b),_mm_cmpunord_sd(a,b)))&1)!=0;
    }else{greater_equal=ge(left,right);equal=equal_flags(left,right);}
    return{!greater_equal,equal,false,false};
}
struct SimdBank {F words[8]{};}; // Unknown/dead carriers; liveness is separately proved.
Frame bind_frame(U callee,const Boundary& call,U parent,Abi& abi,Common& common,bool formal){
    const auto frame=common.frame_for_call(callee,call.instruction,parent);
    if(frame.stack_base!=abi.reg(Reg::Esp).read()||(formal&&frame.frame_pointer!=abi.reg(Reg::Ebp).read()))
        throw UnsupportedCandidateEntryStatePath("native State frame differs from source prefix");
    return frame;
}
void enter(const Boundary& call,Abi& abi){
    (void)abi.primitive_context(call);
    if(abi.reg(Reg::Esp).read()!=call.entry_esp)throw UnsupportedCandidateEntryStatePath("native State entry ESP differs from issued CALL");
}
void client_adjustment_native(const Boundary&,U,Abi&,Common&,SimdBank&);
void client_solve_native(const Boundary&,U,Abi&,Common&,SimdBank&);
void client_basis_native(const Boundary&,U,Abi&,Common&,SimdBank&);
void client_sqrt_native(const Boundary&,Abi&,SimdBank&);
void client_abs_native(const Boundary&,Abi&,SimdBank&);
void index_failure_native(const Boundary&,Abi&,Extras&);
void client_sqrt_native(const Boundary& call,Abi& abi,SimdBank& bank) {
    enter(call,abi);Memory m(abi);
    [[maybe_unused]] auto& eax=abi.reg(Reg::Eax);
    [[maybe_unused]] auto& ebp=abi.reg(Reg::Ebp);
    [[maybe_unused]] auto& ebx=abi.reg(Reg::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Reg::Ecx);
    [[maybe_unused]] auto& edi=abi.reg(Reg::Edi);
    [[maybe_unused]] auto& edx=abi.reg(Reg::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Reg::Esi);
    [[maybe_unused]] auto& esp=abi.reg(Reg::Esp);
    [[maybe_unused]] auto& xmm0=bank.words[0];
    [[maybe_unused]] auto& xmm1=bank.words[1];
    [[maybe_unused]] auto& xmm2=bank.words[2];
    [[maybe_unused]] auto& xmm3=bank.words[3];
    [[maybe_unused]] auto& xmm4=bank.words[4];
    [[maybe_unused]] auto& xmm5=bank.words[5];
    [[maybe_unused]] auto& xmm6=bank.words[6];
    [[maybe_unused]] auto& xmm7=bank.words[7];
    [[maybe_unused]] Flags flags{};
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] U origin{};
    [[maybe_unused]] U captured_index_table{};
    [[maybe_unused]] Frame frame{};
    abi.push_word(ebp); //101A72B0
    ebp=esp; //101A72B1
    {const U left=esp,right=0xfffffff8u;const U result=left&right;flags=test_flags(result,32);esp=result;} //101A72B3
    xmm0=_mm_move_ss(xmm0,_mm_sqrt_ss(xmm0)); //101A72B6
    esp=ebp; //101A72BA
    ebp=abi.pop_word(); //101A72BC
    abi.return_from_closed(call.return_eip,0u);return; //101A72BD
}
void client_abs_native(const Boundary& call,Abi& abi,SimdBank& bank) {
    enter(call,abi);Memory m(abi);
    [[maybe_unused]] auto& eax=abi.reg(Reg::Eax);
    [[maybe_unused]] auto& ebp=abi.reg(Reg::Ebp);
    [[maybe_unused]] auto& ebx=abi.reg(Reg::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Reg::Ecx);
    [[maybe_unused]] auto& edi=abi.reg(Reg::Edi);
    [[maybe_unused]] auto& edx=abi.reg(Reg::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Reg::Esi);
    [[maybe_unused]] auto& esp=abi.reg(Reg::Esp);
    [[maybe_unused]] auto& xmm0=bank.words[0];
    [[maybe_unused]] auto& xmm1=bank.words[1];
    [[maybe_unused]] auto& xmm2=bank.words[2];
    [[maybe_unused]] auto& xmm3=bank.words[3];
    [[maybe_unused]] auto& xmm4=bank.words[4];
    [[maybe_unused]] auto& xmm5=bank.words[5];
    [[maybe_unused]] auto& xmm6=bank.words[6];
    [[maybe_unused]] auto& xmm7=bank.words[7];
    [[maybe_unused]] Flags flags{};
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] U origin{};
    [[maybe_unused]] U captured_index_table{};
    [[maybe_unused]] Frame frame{};
    abi.push_word(ebp); //101A4210
    ebp=esp; //101A4211
    {const U left=esp,right=0xfffffff8u;const U result=left&right;flags=test_flags(result,32);esp=result;} //101A4213
    xmm0=_mm_and_ps(xmm0,m.f(0x10D2F780u,true)); //101A4216
    esp=ebp; //101A421D
    ebp=abi.pop_word(); //101A421F
    abi.return_from_closed(call.return_eip,0u);return; //101A4220
}
void client_basis_native(const Boundary& call,U parent_origin,Abi& abi,Common& common,SimdBank& bank) {
    enter(call,abi);Memory m(abi);
    [[maybe_unused]] auto& eax=abi.reg(Reg::Eax);
    [[maybe_unused]] auto& ebp=abi.reg(Reg::Ebp);
    [[maybe_unused]] auto& ebx=abi.reg(Reg::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Reg::Ecx);
    [[maybe_unused]] auto& edi=abi.reg(Reg::Edi);
    [[maybe_unused]] auto& edx=abi.reg(Reg::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Reg::Esi);
    [[maybe_unused]] auto& esp=abi.reg(Reg::Esp);
    [[maybe_unused]] auto& xmm0=bank.words[0];
    [[maybe_unused]] auto& xmm1=bank.words[1];
    [[maybe_unused]] auto& xmm2=bank.words[2];
    [[maybe_unused]] auto& xmm3=bank.words[3];
    [[maybe_unused]] auto& xmm4=bank.words[4];
    [[maybe_unused]] auto& xmm5=bank.words[5];
    [[maybe_unused]] auto& xmm6=bank.words[6];
    [[maybe_unused]] auto& xmm7=bank.words[7];
    [[maybe_unused]] Flags flags{};
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] U origin{};
    [[maybe_unused]] U captured_index_table{};
    [[maybe_unused]] Frame frame{};
    abi.push_word(ebp); //107E73A0
    ebp=esp; //107E73A1
    frame=bind_frame(0x107E73A0u,call,parent_origin,abi,common,true);origin=frame.stack_base;
    edx=m.stack_word(ebp+8); //107E73A3
    eax=m.word(edx); //107E73A6
    m.put(ecx+0x24,eax); //107E73A8
    eax=m.word(edx+4); //107E73AB
    m.put(ecx+0x28,eax); //107E73AE
    xmm2=m.s(edx+8); //107E73B1
    m.put(ecx+0x2c,low(xmm2)); //107E73B6
    xmm1=m.s(ecx+0x28); //107E73BB
    xmm0=m.s(ecx+0x24); //107E73C0
    xmm0=_mm_mul_ss(xmm0,xmm0); //107E73C5
    xmm1=_mm_mul_ss(xmm1,xmm1); //107E73C9
    xmm2=_mm_mul_ss(xmm2,xmm2); //107E73CD
    xmm0=_mm_add_ss(xmm0,xmm1); //107E73D1
    xmm0=_mm_add_ss(xmm0,xmm2); //107E73D5
    {const auto child=abi.begin_call(0x107E73D9u,5);client_sqrt_native(child,abi,bank);} //107E73D9
    xmm4=m.s(0x10D2E170u); //107E73DE
    xmm1=xmm4; //107E73E6
    eax=m.stack_word(ebp+0xc); //107E73E9
    xmm1=_mm_div_ss(xmm1,xmm0); //107E73EC
    xmm0=xmm1; //107E73F0
    xmm0=_mm_mul_ss(xmm0,m.s(ecx+0x24)); //107E73F3
    m.put(ecx+0x24,low(xmm0)); //107E73F8
    xmm0=xmm1; //107E73FD
    xmm0=_mm_mul_ss(xmm0,m.s(ecx+0x28)); //107E7400
    m.put(ecx+0x28,low(xmm0)); //107E7405
    xmm2=m.s(ecx+0x2c); //107E740A
    xmm2=_mm_mul_ss(xmm2,xmm1); //107E740F
    m.put(ecx+0x2c,low(xmm2)); //107E7413
    xmm1=m.s(eax); //107E7418
    xmm0=m.s(ecx+0x28); //107E741C
    xmm3=xmm1; //107E7421
    xmm0=_mm_mul_ss(xmm0,m.s(eax+4)); //107E7424
    xmm3=_mm_mul_ss(xmm3,m.s(ecx+0x24)); //107E7429
    xmm2=_mm_mul_ss(xmm2,m.s(eax+8)); //107E742E
    xmm3=_mm_add_ss(xmm3,xmm0); //107E7433
    xmm3=_mm_add_ss(xmm3,xmm2); //107E7437
    xmm0=xmm3; //107E743B
    xmm0=_mm_mul_ss(xmm0,m.s(ecx+0x24)); //107E743E
    xmm1=_mm_sub_ss(xmm1,xmm0); //107E7443
    m.put(ecx+0x30,low(xmm1)); //107E7447
    xmm1=xmm3; //107E744C
    xmm1=_mm_mul_ss(xmm1,m.s(ecx+0x28)); //107E744F
    xmm0=m.s(eax+4); //107E7454
    xmm0=_mm_sub_ss(xmm0,xmm1); //107E7459
    m.put(ecx+0x34,low(xmm0)); //107E745D
    xmm0=m.s(ecx+0x2c); //107E7462
    xmm2=m.s(eax+8); //107E7467
    xmm0=_mm_mul_ss(xmm0,xmm3); //107E746C
    xmm2=_mm_sub_ss(xmm2,xmm0); //107E7470
    m.put(ecx+0x38,low(xmm2)); //107E7474
    xmm1=m.s(ecx+0x34); //107E7479
    xmm0=m.s(ecx+0x30); //107E747E
    xmm0=_mm_mul_ss(xmm0,xmm0); //107E7483
    xmm1=_mm_mul_ss(xmm1,xmm1); //107E7487
    xmm2=_mm_mul_ss(xmm2,xmm2); //107E748B
    xmm0=_mm_add_ss(xmm0,xmm1); //107E748F
    xmm0=_mm_add_ss(xmm0,xmm2); //107E7493
    {const auto child=abi.begin_call(0x107E7497u,5);client_sqrt_native(child,abi,bank);} //107E7497
    xmm4=_mm_div_ss(xmm4,xmm0); //107E749C
    xmm0=xmm4; //107E74A0
    xmm0=_mm_mul_ss(xmm0,m.s(ecx+0x30)); //107E74A3
    m.put(ecx+0x30,low(xmm0)); //107E74A8
    xmm0=xmm4; //107E74AD
    xmm0=_mm_mul_ss(xmm0,m.s(ecx+0x34)); //107E74B0
    m.put(ecx+0x34,low(xmm0)); //107E74B5
    xmm4=_mm_mul_ss(xmm4,m.s(ecx+0x38)); //107E74BA
    m.put(ecx+0x38,low(xmm4)); //107E74BF
    xmm1=m.s(ecx+0x28); //107E74C4
    xmm0=m.s(ecx+0x2c); //107E74C9
    xmm0=_mm_mul_ss(xmm0,m.s(ecx+0x34)); //107E74CE
    xmm1=_mm_mul_ss(xmm1,xmm4); //107E74D3
    xmm1=_mm_sub_ss(xmm1,xmm0); //107E74D7
    m.put(ecx+0x3c,low(xmm1)); //107E74DB
    xmm1=m.s(ecx+0x2c); //107E74E0
    xmm1=_mm_mul_ss(xmm1,m.s(ecx+0x30)); //107E74E5
    xmm0=m.s(ecx+0x24); //107E74EA
    xmm0=_mm_mul_ss(xmm0,m.s(ecx+0x38)); //107E74EF
    xmm1=_mm_sub_ss(xmm1,xmm0); //107E74F4
    m.put(ecx+0x40,low(xmm1)); //107E74F8
    xmm1=m.s(ecx+0x24); //107E74FD
    xmm1=_mm_mul_ss(xmm1,m.s(ecx+0x34)); //107E7502
    xmm0=m.s(ecx+0x28); //107E7507
    xmm0=_mm_mul_ss(xmm0,m.s(ecx+0x30)); //107E750C
    xmm1=_mm_sub_ss(xmm1,xmm0); //107E7511
    m.put(ecx+0x44,low(xmm1)); //107E7515
    eax=m.word(ecx+0x24); //107E751A
    m.put(ecx,eax); //107E751D
    eax=m.word(ecx+0x30); //107E751F
    m.put(ecx+4,eax); //107E7522
    eax=m.word(ecx+0x3c); //107E7525
    m.put(ecx+8,eax); //107E7528
    eax=m.word(ecx+0x28); //107E752B
    m.put(ecx+0xc,eax); //107E752E
    eax=m.word(ecx+0x34); //107E7531
    m.put(ecx+0x10,eax); //107E7534
    eax=m.word(ecx+0x40); //107E7537
    m.put(ecx+0x14,eax); //107E753A
    eax=m.word(ecx+0x2c); //107E753D
    m.put(ecx+0x18,eax); //107E7540
    eax=m.word(ecx+0x38); //107E7543
    m.put(ecx+0x1c,eax); //107E7546
    eax=m.word(ecx+0x44); //107E7549
    m.put(ecx+0x20,eax); //107E754C
    ebp=abi.pop_word(); //107E754F
    abi.return_from_closed(call.return_eip,8u);return; //107E7550
}
void client_solve_native(const Boundary& call,U parent_origin,Abi& abi,Common& common,SimdBank& bank) {
    enter(call,abi);Memory m(abi);
    [[maybe_unused]] auto& eax=abi.reg(Reg::Eax);
    [[maybe_unused]] auto& ebp=abi.reg(Reg::Ebp);
    [[maybe_unused]] auto& ebx=abi.reg(Reg::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Reg::Ecx);
    [[maybe_unused]] auto& edi=abi.reg(Reg::Edi);
    [[maybe_unused]] auto& edx=abi.reg(Reg::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Reg::Esi);
    [[maybe_unused]] auto& esp=abi.reg(Reg::Esp);
    [[maybe_unused]] auto& xmm0=bank.words[0];
    [[maybe_unused]] auto& xmm1=bank.words[1];
    [[maybe_unused]] auto& xmm2=bank.words[2];
    [[maybe_unused]] auto& xmm3=bank.words[3];
    [[maybe_unused]] auto& xmm4=bank.words[4];
    [[maybe_unused]] auto& xmm5=bank.words[5];
    [[maybe_unused]] auto& xmm6=bank.words[6];
    [[maybe_unused]] auto& xmm7=bank.words[7];
    [[maybe_unused]] Flags flags{};
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] U origin{};
    [[maybe_unused]] U captured_index_table{};
    [[maybe_unused]] Frame frame{};
    abi.push_word(ebx); //107E7780
    ebx=esp; //107E7781
    {const U left=esp,right=8u;const U result=left-right;flags=subtract_flags(left,right,0,32);esp=result;} //107E7783
    {const U left=esp,right=0xfffffff0u;const U result=left&right;flags=test_flags(result,32);esp=result;} //107E7786
    {const U left=esp,right=4u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //107E7789
    abi.push_word(ebp); //107E778C
    ebp=m.stack_word(ebx+4); //107E778D
    m.stack_put(esp+4,ebp); //107E7790
    ebp=esp; //107E7794
    {const U left=esp,right=0xc8u;const U result=left-right;flags=subtract_flags(left,right,0,32);esp=result;} //107E7796
    eax=(ecx+ecx*2); //107E779C
    eax=shifted_left(eax,4u,flags); //107E779F
    abi.push_word(esi); //107E77A2
    esi=m.stack_word(ebx+0x18); //107E77A3
    m.stack_put(ebp-0x38,eax); //107E77A6
    abi.push_word(edi); //107E77A9
    frame=bind_frame(0x107E7780u,call,parent_origin,abi,common,true);origin=frame.stack_base;
    edi=(edx+edx*2); //107E77AA
    xmm7=m.s(eax+esi+0xc); //107E77AD
    {const U left=edi,right=edi;const U result=left+right;flags=add_flags(left,right,32);edi=result;} //107E77B3
    xmm2=m.s(eax+esi+0x1c); //107E77B5
    xmm6=m.s(eax+esi+0x2c); //107E77BB
    eax=m.stack_word(ebx+8); //107E77C1
    m.stack_put(ebp-0x24,low(xmm2)); //107E77C4
    m.stack_put(ebp-0x14,low(xmm6)); //107E77C9
    m.stack_put(ebp-0x20,low(xmm7)); //107E77CE
    ecx=(eax+eax*2); //107E77D3
    eax=m.stack_word(ebx+0xc); //107E77D6
    ecx=shifted_left(ecx,4u,flags); //107E77D9
    m.stack_put(ebp-0x3c,ecx); //107E77DC
    xmm1=m.s(eax+4); //107E77DF
    xmm0=m.s(eax); //107E77E4
    xmm1=_mm_sub_ss(xmm1,xmm2); //107E77E8
    xmm2=m.s(eax+8); //107E77EC
    xmm0=_mm_sub_ss(xmm0,xmm7); //107E77F1
    xmm2=_mm_sub_ss(xmm2,xmm6); //107E77F5
    m.stack_put(ebp-0xc,low(xmm1)); //107E77F9
    m.stack_put(ebp-0x10,low(xmm0)); //107E77FE
    xmm0=_mm_unpacklo_ps(xmm0,xmm1); //107E7803
    m.stack_put(ebp-0x40,low(xmm2)); //107E7806
    eax=m.stack_word(ebp-0x40); //107E780B
    xmm1=m.s(esi+edi*8+0x2c); //107E780E
    xmm1=_mm_sub_ss(xmm1,m.stack_s(ebp-0x14)); //107E7814
    m.stack_put64(ebp-0x30,low64(xmm0)); //107E7819
    m.stack_put(ebp-0x28,eax); //107E781E
    eax=m.stack_word(ebx+0x10); //107E7821
    m.stack_put(ebp-4,low(xmm2)); //107E7824
    xmm2=m.s(esi+edi*8+0xc); //107E7829
    xmm2=_mm_sub_ss(xmm2,m.stack_s(ebp-0x20)); //107E782F
    xmm0=m.s(eax+8); //107E7834
    xmm0=_mm_sub_ss(xmm0,m.stack_s(ebp-0x14)); //107E7839
    xmm1=_mm_mul_ss(xmm1,xmm1); //107E783E
    xmm2=_mm_mul_ss(xmm2,xmm2); //107E7842
    m.stack_put(ebp-8,low(xmm0)); //107E7846
    xmm0=m.s(esi+edi*8+0x1c); //107E784B
    xmm0=_mm_sub_ss(xmm0,m.stack_s(ebp-0x24)); //107E7851
    xmm6=m.s(eax); //107E7856
    xmm6=_mm_sub_ss(xmm6,xmm7); //107E785A
    xmm7=m.s(eax+4); //107E785E
    xmm7=_mm_sub_ss(xmm7,m.stack_s(ebp-0x24)); //107E7863
    xmm0=_mm_mul_ss(xmm0,xmm0); //107E7868
    xmm2=_mm_add_ss(xmm2,xmm0); //107E786C
    xmm2=_mm_add_ss(xmm2,xmm1); //107E7870
    xmm1=m.s(ecx+esi+0x2c); //107E7874
    xmm1=_mm_sub_ss(xmm1,m.s(esi+edi*8+0x2c)); //107E787A
    xmm0=xmm2; //107E7880
    xmm2=m.s(ecx+esi+0xc); //107E7883
    xmm0=_mm_move_ss(xmm0,_mm_sqrt_ss(xmm0)); //107E7889
    xmm2=_mm_sub_ss(xmm2,m.s(esi+edi*8+0xc)); //107E788D
    m.stack_putf(ebp-0xb0,xmm0,true); //107E7893
    xmm0=m.s(ecx+esi+0x1c); //107E789A
    xmm0=_mm_sub_ss(xmm0,m.s(esi+edi*8+0x1c)); //107E78A0
    xmm1=_mm_mul_ss(xmm1,xmm1); //107E78A6
    xmm2=_mm_mul_ss(xmm2,xmm2); //107E78AA
    xmm0=_mm_mul_ss(xmm0,xmm0); //107E78AE
    xmm2=_mm_add_ss(xmm2,xmm0); //107E78B2
    xmm0=m.stack_s(ebp-0xc); //107E78B6
    xmm0=_mm_mul_ss(xmm0,xmm0); //107E78BB
    xmm2=_mm_add_ss(xmm2,xmm1); //107E78BF
    xmm1=m.stack_s(ebp-0x10); //107E78C3
    xmm1=_mm_mul_ss(xmm1,xmm1); //107E78C8
    xmm5=xmm2; //107E78CC
    xmm1=_mm_add_ss(xmm1,xmm0); //107E78CF
    xmm5=_mm_move_ss(xmm5,_mm_sqrt_ss(xmm5)); //107E78D3
    xmm0=m.stack_s(ebp-4); //107E78D7
    xmm0=_mm_mul_ss(xmm0,xmm0); //107E78DC
    xmm4=xmm5; //107E78E0
    m.stack_putf(ebp-0xc0,xmm5,true); //107E78E3
    xmm1=_mm_add_ss(xmm1,xmm0); //107E78EA
    xmm0=m.stack_f(ebp-0xb0,true); //107E78EE
    xmm3=xmm1; //107E78F5
    xmm3=_mm_move_ss(xmm3,_mm_sqrt_ss(xmm3)); //107E78F8
    eax=m.stack_word(ebx+0x14); //107E78FC
    xmm4=_mm_add_ss(xmm4,xmm0); //107E78FF
    xmm1=xmm5; //107E7903
    xmm5=m.stack_s(ebp-0x28); //107E7906
    xmm1=_mm_min_ss(xmm1,xmm0); //107E790B
    xmm0=m.s(eax+8); //107E790F
    xmm2=m.s(eax); //107E7914
    xmm3=_mm_sub_ss(xmm3,xmm1); //107E7918
    m.stack_put(ebp-0x34,low(xmm1)); //107E791C
    xmm1=m.s(eax+4); //107E7921
    xmm3=_mm_max_ss(xmm3,xmm4); //107E7926
    xmm3=_mm_mul_ss(xmm3,m.s(0x10D2E9C4u)); //107E792A
    xmm1=_mm_mul_ss(xmm1,xmm3); //107E7932
    xmm0=_mm_mul_ss(xmm0,xmm3); //107E7936
    xmm1=_mm_add_ss(xmm1,xmm7); //107E793A
    xmm2=_mm_mul_ss(xmm2,xmm3); //107E793E
    xmm0=_mm_add_ss(xmm0,m.stack_s(ebp-8)); //107E7942
    xmm7=m.stack_s(ebp-0x2c); //107E7947
    xmm2=_mm_add_ss(xmm2,xmm6); //107E794C
    xmm3=m.s(0x10D2E170u); //107E7950
    xmm6=m.stack_s(ebp-0x30); //107E7958
    m.stack_put(ebp-0x44,low(xmm1)); //107E795D
    xmm1=xmm6; //107E7962
    m.stack_put(ebp-0x40,low(xmm0)); //107E7965
    xmm0=xmm7; //107E796A
    xmm1=_mm_mul_ss(xmm1,xmm6); //107E796D
    xmm0=_mm_mul_ss(xmm0,xmm7); //107E7971
    m.stack_put(ebp-0x48,low(xmm2)); //107E7975
    m.stack_put(ebp-0x18,low(xmm6)); //107E797A
    xmm1=_mm_add_ss(xmm1,xmm0); //107E797F
    m.stack_put(ebp-0x1c,low(xmm7)); //107E7983
    xmm0=xmm5; //107E7988
    m.stack_put(ebp-8,low(xmm5)); //107E798B
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7990
    xmm1=_mm_add_ss(xmm1,xmm0); //107E7994
    xmm0=xmm1; //107E7998
    xmm1=_mm_xor_ps(xmm1,xmm1); //107E799B
    xmm0=_mm_move_ss(xmm0,_mm_sqrt_ss(xmm0)); //107E799E
    xmm1=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm1),xmm4)); //107E79A2
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //107E79A6
    xmm1=_mm_castpd_ps(_mm_mul_sd(_mm_castps_pd(xmm1),_mm_castps_pd(m.p(0x10D2E4E8u)))); //107E79AA
    flags=float_flags(xmm0,xmm1,true); //107E79B2
    m.stack_put64(ebp-0x98,low64(xmm1)); //107E79B6
    if(flags.carry||flags.zero)goto label_107E7A59; //107E79BE
    xmm2=m.stack_s(ebp-0x10); //107E79C4
    xmm3=m.stack_s(ebp-0xc); //107E79C9
    xmm0=xmm2; //107E79CE
    xmm4=m.stack_s(ebp-4); //107E79D1
    xmm1=xmm3; //107E79D6
    xmm0=_mm_mul_ss(xmm0,xmm2); //107E79D9
    xmm1=_mm_mul_ss(xmm1,xmm3); //107E79DD
    xmm0=_mm_add_ss(xmm0,xmm1); //107E79E1
    xmm1=xmm4; //107E79E5
    xmm1=_mm_mul_ss(xmm1,xmm4); //107E79E8
    xmm0=_mm_add_ss(xmm0,xmm1); //107E79EC
    {const auto child=abi.begin_call(0x107E79F0u,5);client_sqrt_native(child,abi,bank);} //107E79F0
    xmm0=_mm_add_ss(xmm0,m.s(0x10D2DC9Cu)); //107E79F5
    xmm1=m.s(0x10D2E170u); //107E79FD
    xmm5=m.stack_p(ebp-0x98); //107E7A05
    xmm5=_mm_cvtpd_ps(_mm_castps_pd(xmm5)); //107E7A0D
    xmm1=_mm_div_ss(xmm1,xmm0); //107E7A11
    xmm6=xmm5; //107E7A15
    xmm7=xmm5; //107E7A18
    xmm3=_mm_mul_ss(xmm3,xmm1); //107E7A1B
    xmm2=_mm_mul_ss(xmm2,xmm1); //107E7A1F
    xmm4=_mm_mul_ss(xmm4,xmm1); //107E7A23
    xmm7=_mm_mul_ss(xmm7,xmm3); //107E7A27
    xmm3=m.s(0x10D2E170u); //107E7A2B
    xmm6=_mm_mul_ss(xmm6,xmm2); //107E7A33
    xmm5=_mm_mul_ss(xmm5,xmm4); //107E7A37
    m.stack_put(ebp-0x18,low(xmm6)); //107E7A3B
    m.stack_put(ebp-0x30,low(xmm6)); //107E7A40
    m.stack_put(ebp-0x1c,low(xmm7)); //107E7A45
    m.stack_put(ebp-0x2c,low(xmm7)); //107E7A4A
    m.stack_put(ebp-8,low(xmm5)); //107E7A4F
    m.stack_put(ebp-0x28,low(xmm5)); //107E7A54
label_107E7A59:;
    xmm0=m.stack_s(ebp-0xb0); //107E7A59
    xmm0=_mm_sub_ss(xmm0,m.stack_s(ebp-0xc0)); //107E7A61
    {const auto child=abi.begin_call(0x107E7A69u,5);client_abs_native(child,abi,bank);} //107E7A69
    xmm1=m.stack_s(ebp-0x34); //107E7A6E
    xmm1=_mm_castpd_ps(_mm_cvtps_pd(xmm1)); //107E7A73
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //107E7A76
    xmm1=_mm_castpd_ps(_mm_mul_sd(_mm_castps_pd(xmm1),_mm_castps_pd(m.p(0x10D2E338u)))); //107E7A7A
    xmm0=_mm_castpd_ps(_mm_mul_sd(_mm_castps_pd(xmm0),_mm_castps_pd(m.p(0x10D2E518u)))); //107E7A82
    flags=float_flags(xmm0,xmm1,true); //107E7A8A
    if(!flags.carry&&!flags.zero)goto label_107E7A93; //107E7A8E
    xmm0=xmm1; //107E7A90
label_107E7A93:;
    xmm2=_mm_xor_ps(xmm2,xmm2); //107E7A93
    xmm1=xmm6; //107E7A96
    xmm2=_mm_cvtsd_ss(xmm2,_mm_castps_pd(xmm0)); //107E7A99
    xmm0=xmm7; //107E7A9D
    xmm1=_mm_mul_ss(xmm1,xmm6); //107E7AA0
    xmm0=_mm_mul_ss(xmm0,xmm7); //107E7AA4
    xmm1=_mm_add_ss(xmm1,xmm0); //107E7AA8
    xmm0=xmm5; //107E7AAC
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7AAF
    xmm1=_mm_add_ss(xmm1,xmm0); //107E7AB3
    xmm0=xmm1; //107E7AB7
    xmm0=_mm_move_ss(xmm0,_mm_sqrt_ss(xmm0)); //107E7ABA
    flags=float_flags(xmm2,xmm0,false); //107E7ABE
    if(flags.carry||flags.zero)goto label_107E7B4F; //107E7AC1
    xmm6=m.s(ecx+esi+0xc); //107E7AC7
    xmm7=m.s(ecx+esi+0x1c); //107E7ACD
    xmm6=_mm_sub_ss(xmm6,m.stack_s(ebp-0x20)); //107E7AD3
    xmm7=_mm_sub_ss(xmm7,m.stack_s(ebp-0x24)); //107E7AD8
    xmm5=m.s(ecx+esi+0x2c); //107E7ADD
    xmm5=_mm_sub_ss(xmm5,m.stack_s(ebp-0x14)); //107E7AE3
    xmm1=xmm6; //107E7AE8
    xmm0=xmm7; //107E7AEB
    xmm1=_mm_mul_ss(xmm1,xmm6); //107E7AEE
    xmm0=_mm_mul_ss(xmm0,xmm7); //107E7AF2
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7AF6
    xmm1=xmm5; //107E7AFA
    xmm1=_mm_mul_ss(xmm1,xmm5); //107E7AFD
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7B01
    {const auto child=abi.begin_call(0x107E7B05u,5);client_sqrt_native(child,abi,bank);} //107E7B05
    xmm0=_mm_add_ss(xmm0,m.s(0x10D2DC9Cu)); //107E7B0A
    xmm1=xmm3; //107E7B12
    xmm1=_mm_div_ss(xmm1,xmm0); //107E7B15
    xmm6=_mm_mul_ss(xmm6,xmm1); //107E7B19
    xmm7=_mm_mul_ss(xmm7,xmm1); //107E7B1D
    xmm5=_mm_mul_ss(xmm5,xmm1); //107E7B21
    xmm6=_mm_mul_ss(xmm6,xmm2); //107E7B25
    xmm7=_mm_mul_ss(xmm7,xmm2); //107E7B29
    xmm5=_mm_mul_ss(xmm5,xmm2); //107E7B2D
    m.stack_put(ebp-0x18,low(xmm6)); //107E7B31
    m.stack_put(ebp-0x30,low(xmm6)); //107E7B36
    m.stack_put(ebp-0x1c,low(xmm7)); //107E7B3B
    m.stack_put(ebp-0x2c,low(xmm7)); //107E7B40
    m.stack_put(ebp-8,low(xmm5)); //107E7B45
    m.stack_put(ebp-0x28,low(xmm5)); //107E7B4A
label_107E7B4F:;
    eax=(ebp-0x48); //107E7B4F
    abi.push_word(eax); //107E7B52
    eax=(ebp-0x30); //107E7B53
    abi.push_word(eax); //107E7B56
    ecx=(ebp-0x90); //107E7B57
    {const auto child=abi.begin_call(0x107E7B5Du,5);client_basis_native(child,origin,abi,common,bank);} //107E7B5D
    xmm3=m.stack_s(ebp-0x68); //107E7B62
    xmm0=m.stack_s(ebp-0x6c); //107E7B67
    xmm2=m.stack_s(ebp-0x5c); //107E7B6C
    xmm0=_mm_mul_ss(xmm0,xmm6); //107E7B71
    xmm3=_mm_mul_ss(xmm3,xmm7); //107E7B75
    xmm1=m.stack_s(ebp-0x50); //107E7B79
    xmm2=_mm_mul_ss(xmm2,xmm7); //107E7B7E
    xmm3=_mm_add_ss(xmm3,xmm0); //107E7B82
    xmm1=_mm_mul_ss(xmm1,xmm7); //107E7B86
    xmm0=m.stack_s(ebp-0x64); //107E7B8A
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7B8F
    xmm3=_mm_add_ss(xmm3,xmm0); //107E7B93
    xmm0=m.stack_s(ebp-0x60); //107E7B97
    xmm0=_mm_mul_ss(xmm0,xmm6); //107E7B9C
    xmm2=_mm_add_ss(xmm2,xmm0); //107E7BA0
    xmm3=_mm_mul_ss(xmm3,xmm3); //107E7BA4
    xmm0=m.stack_s(ebp-0x58); //107E7BA8
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7BAD
    xmm2=_mm_add_ss(xmm2,xmm0); //107E7BB1
    xmm0=m.stack_s(ebp-0x54); //107E7BB5
    xmm0=_mm_mul_ss(xmm0,xmm6); //107E7BBA
    xmm1=_mm_add_ss(xmm1,xmm0); //107E7BBE
    xmm2=_mm_mul_ss(xmm2,xmm2); //107E7BC2
    xmm0=m.stack_s(ebp-0x4c); //107E7BC6
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7BCB
    xmm3=_mm_add_ss(xmm3,xmm2); //107E7BCF
    xmm1=_mm_add_ss(xmm1,xmm0); //107E7BD3
    xmm1=_mm_mul_ss(xmm1,xmm1); //107E7BD7
    xmm3=_mm_add_ss(xmm3,xmm1); //107E7BDB
    xmm0=xmm3; //107E7BDF
    {const auto child=abi.begin_call(0x107E7BE2u,5);client_sqrt_native(child,abi,bank);} //107E7BE2
    xmm6=m.stack_f(ebp-0xb0,true); //107E7BE7
    xmm4=xmm0; //107E7BEE
    xmm2=m.stack_f(ebp-0xc0,true); //107E7BF1
    xmm0=xmm6; //107E7BF8
    xmm0=_mm_mul_ss(xmm0,xmm6); //107E7BFB
    xmm1=xmm2; //107E7BFF
    xmm1=_mm_mul_ss(xmm1,xmm2); //107E7C02
    xmm5=xmm0; //107E7C06
    xmm5=_mm_sub_ss(xmm5,xmm1); //107E7C09
    xmm5=_mm_div_ss(xmm5,xmm4); //107E7C0D
    xmm5=_mm_add_ss(xmm5,xmm4); //107E7C11
    xmm5=_mm_mul_ss(xmm5,m.s(0x10D2DFD0u)); //107E7C15
    xmm1=xmm5; //107E7C1D
    xmm1=_mm_mul_ss(xmm1,xmm5); //107E7C20
    xmm0=_mm_sub_ss(xmm0,xmm1); //107E7C24
    {const auto child=abi.begin_call(0x107E7C28u,5);client_sqrt_native(child,abi,bank);} //107E7C28
    xmm1=m.stack_s(ebp-0x90); //107E7C2D
    xmm3=xmm0; //107E7C35
    xmm7=m.stack_s(ebp-0x8c); //107E7C38
    xmm2=_mm_xor_ps(xmm2,xmm2); //107E7C40
    xmm0=m.stack_s(ebp-0x84); //107E7C43
    xmm1=_mm_mul_ss(xmm1,xmm5); //107E7C4B
    xmm7=_mm_mul_ss(xmm7,xmm3); //107E7C4F
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7C53
    xmm7=_mm_add_ss(xmm7,xmm1); //107E7C57
    xmm1=m.stack_s(ebp-0x88); //107E7C5B
    xmm1=_mm_mul_ss(xmm1,xmm2); //107E7C63
    xmm7=_mm_add_ss(xmm7,xmm1); //107E7C67
    xmm1=m.stack_s(ebp-0x80); //107E7C6B
    xmm1=_mm_mul_ss(xmm1,xmm3); //107E7C70
    xmm1=_mm_add_ss(xmm1,xmm0); //107E7C74
    m.stack_put(ebp-0xc,low(xmm7)); //107E7C78
    xmm0=m.stack_s(ebp-0x7c); //107E7C7D
    xmm0=_mm_mul_ss(xmm0,xmm2); //107E7C82
    xmm1=_mm_add_ss(xmm1,xmm0); //107E7C86
    xmm0=m.stack_s(ebp-0x74); //107E7C8A
    xmm0=_mm_mul_ss(xmm0,xmm3); //107E7C8F
    m.stack_put(ebp-4,low(xmm0)); //107E7C93
    xmm0=m.stack_s(ebp-0x78); //107E7C98
    xmm3=m.stack_s(ebp-4); //107E7C9D
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7CA2
    m.stack_put(ebp-0x10,low(xmm1)); //107E7CA6
    xmm3=_mm_add_ss(xmm3,xmm0); //107E7CAB
    xmm0=m.stack_s(ebp-0x70); //107E7CAF
    xmm4=_mm_sub_ss(xmm4,m.stack_s(ebp-0xc0)); //107E7CB4
    xmm0=_mm_mul_ss(xmm0,xmm2); //107E7CBC
    flags=float_flags(xmm5,xmm4,false); //107E7CC0
    xmm3=_mm_add_ss(xmm3,xmm0); //107E7CC3
    m.stack_put(ebp-4,low(xmm3)); //107E7CC7
    if(flags.carry||flags.zero)goto label_107E7FBC; //107E7CCC
    flags=float_flags(xmm6,xmm5,false); //107E7CD2
    if(flags.carry||flags.zero)goto label_107E7FBC; //107E7CD5
    xmm0=xmm1; //107E7CDB
    xmm0=_mm_mul_ss(xmm0,xmm1); //107E7CDE
    xmm1=xmm7; //107E7CE2
    xmm1=_mm_mul_ss(xmm1,xmm7); //107E7CE5
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7CE9
    xmm1=xmm3; //107E7CED
    xmm1=_mm_mul_ss(xmm1,xmm3); //107E7CF0
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7CF4
    {const auto child=abi.begin_call(0x107E7CF8u,5);client_sqrt_native(child,abi,bank);} //107E7CF8
    xmm0=_mm_add_ss(xmm0,m.s(0x10D2DC9Cu)); //107E7CFD
    xmm5=m.s(0x10D2E170u); //107E7D05
    eax=m.stack_word(ebp-0x38); //107E7D0D
    xmm5=_mm_div_ss(xmm5,xmm0); //107E7D10
    xmm1=m.s(eax+esi+0x18); //107E7D14
    xmm4=m.s(eax+esi+0x28); //107E7D1A
    xmm6=xmm5; //107E7D20
    xmm6=_mm_mul_ss(xmm6,m.stack_s(ebp-0x10)); //107E7D23
    xmm7=xmm5; //107E7D28
    xmm7=_mm_mul_ss(xmm7,m.stack_s(ebp-0xc)); //107E7D2B
    xmm2=xmm1; //107E7D30
    xmm5=_mm_mul_ss(xmm5,xmm3); //107E7D33
    xmm0=xmm4; //107E7D37
    xmm3=m.s(eax+esi+8); //107E7D3A
    xmm0=_mm_mul_ss(xmm0,xmm6); //107E7D40
    xmm2=_mm_mul_ss(xmm2,xmm5); //107E7D44
    xmm4=_mm_mul_ss(xmm4,xmm7); //107E7D48
    xmm2=_mm_sub_ss(xmm2,xmm0); //107E7D4C
    xmm1=_mm_mul_ss(xmm1,xmm7); //107E7D50
    xmm0=xmm3; //107E7D54
    m.put(eax+esi,low(xmm7)); //107E7D57
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7D5C
    xmm3=_mm_mul_ss(xmm3,xmm6); //107E7D60
    xmm4=_mm_sub_ss(xmm4,xmm0); //107E7D64
    m.put(eax+esi+0x10,low(xmm6)); //107E7D68
    m.put(eax+esi+0x20,low(xmm5)); //107E7D6E
    xmm3=_mm_sub_ss(xmm3,xmm1); //107E7D74
    xmm1=xmm2; //107E7D78
    xmm1=_mm_mul_ss(xmm1,xmm2); //107E7D7B
    xmm0=xmm4; //107E7D7F
    xmm0=_mm_mul_ss(xmm0,xmm4); //107E7D82
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7D86
    xmm1=xmm3; //107E7D8A
    xmm1=_mm_mul_ss(xmm1,xmm3); //107E7D8D
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7D91
    {const auto child=abi.begin_call(0x107E7D95u,5);client_sqrt_native(child,abi,bank);} //107E7D95
    xmm0=_mm_add_ss(xmm0,m.s(0x10D2DC9Cu)); //107E7D9A
    xmm1=m.s(0x10D2E170u); //107E7DA2
    xmm1=_mm_div_ss(xmm1,xmm0); //107E7DAA
    xmm4=_mm_mul_ss(xmm4,xmm1); //107E7DAE
    xmm3=_mm_mul_ss(xmm3,xmm1); //107E7DB2
    xmm2=_mm_mul_ss(xmm2,xmm1); //107E7DB6
    xmm0=xmm4; //107E7DBA
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7DBD
    xmm1=xmm3; //107E7DC1
    xmm1=_mm_mul_ss(xmm1,xmm6); //107E7DC4
    m.put(eax+esi+0x24,low(xmm3)); //107E7DC8
    xmm3=_mm_mul_ss(xmm3,xmm7); //107E7DCE
    xmm1=_mm_sub_ss(xmm1,xmm0); //107E7DD2
    m.put(eax+esi+0x14,low(xmm4)); //107E7DD6
    xmm0=xmm2; //107E7DDC
    xmm4=_mm_mul_ss(xmm4,xmm7); //107E7DDF
    xmm7=m.stack_s(ebp-0x18); //107E7DE3
    xmm7=_mm_sub_ss(xmm7,m.stack_s(ebp-0xc)); //107E7DE8
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7DED
    xmm5=m.stack_s(ebp-8); //107E7DF1
    xmm5=_mm_sub_ss(xmm5,m.stack_s(ebp-4)); //107E7DF6
    m.put(eax+esi+4,low(xmm2)); //107E7DFB
    xmm0=_mm_sub_ss(xmm0,xmm3); //107E7E01
    xmm2=_mm_mul_ss(xmm2,xmm6); //107E7E05
    xmm6=m.stack_s(ebp-0x1c); //107E7E09
    xmm6=_mm_sub_ss(xmm6,m.stack_s(ebp-0x10)); //107E7E0E
    m.put(eax+esi+8,low(xmm1)); //107E7E13
    xmm4=_mm_sub_ss(xmm4,xmm2); //107E7E19
    m.put(eax+esi+0x18,low(xmm0)); //107E7E1D
    xmm1=xmm7; //107E7E23
    xmm1=_mm_mul_ss(xmm1,xmm7); //107E7E26
    xmm0=xmm6; //107E7E2A
    xmm0=_mm_mul_ss(xmm0,xmm6); //107E7E2D
    m.put(eax+esi+0x28,low(xmm4)); //107E7E31
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7E37
    xmm1=xmm5; //107E7E3B
    xmm1=_mm_mul_ss(xmm1,xmm5); //107E7E3E
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7E42
    {const auto child=abi.begin_call(0x107E7E46u,5);client_sqrt_native(child,abi,bank);} //107E7E46
    xmm0=_mm_add_ss(xmm0,m.s(0x10D2DC9Cu)); //107E7E4B
    xmm1=m.s(0x10D2E170u); //107E7E53
    xmm4=m.s(esi+edi*8+0x28); //107E7E5B
    xmm3=m.s(esi+edi*8+8); //107E7E61
    xmm1=_mm_div_ss(xmm1,xmm0); //107E7E67
    xmm0=xmm4; //107E7E6B
    xmm6=_mm_mul_ss(xmm6,xmm1); //107E7E6E
    xmm5=_mm_mul_ss(xmm5,xmm1); //107E7E72
    xmm7=_mm_mul_ss(xmm7,xmm1); //107E7E76
    xmm1=m.s(esi+edi*8+0x18); //107E7E7A
    xmm2=xmm1; //107E7E80
    xmm0=_mm_mul_ss(xmm0,xmm6); //107E7E83
    xmm2=_mm_mul_ss(xmm2,xmm5); //107E7E87
    xmm4=_mm_mul_ss(xmm4,xmm7); //107E7E8B
    xmm2=_mm_sub_ss(xmm2,xmm0); //107E7E8F
    xmm1=_mm_mul_ss(xmm1,xmm7); //107E7E93
    xmm0=xmm3; //107E7E97
    m.put(esi+edi*8,low(xmm7)); //107E7E9A
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7E9F
    xmm3=_mm_mul_ss(xmm3,xmm6); //107E7EA3
    xmm4=_mm_sub_ss(xmm4,xmm0); //107E7EA7
    m.put(esi+edi*8+0x10,low(xmm6)); //107E7EAB
    m.put(esi+edi*8+0x20,low(xmm5)); //107E7EB1
    xmm3=_mm_sub_ss(xmm3,xmm1); //107E7EB7
    xmm1=xmm2; //107E7EBB
    xmm1=_mm_mul_ss(xmm1,xmm2); //107E7EBE
    xmm0=xmm4; //107E7EC2
    xmm0=_mm_mul_ss(xmm0,xmm4); //107E7EC5
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7EC9
    xmm1=xmm3; //107E7ECD
    xmm1=_mm_mul_ss(xmm1,xmm3); //107E7ED0
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7ED4
    {const auto child=abi.begin_call(0x107E7ED8u,5);client_sqrt_native(child,abi,bank);} //107E7ED8
    xmm0=_mm_add_ss(xmm0,m.s(0x10D2DC9Cu)); //107E7EDD
    xmm1=m.s(0x10D2E170u); //107E7EE5
    eax=m.stack_word(ebp-0x3c); //107E7EED
    xmm1=_mm_div_ss(xmm1,xmm0); //107E7EF0
    xmm4=_mm_mul_ss(xmm4,xmm1); //107E7EF4
    xmm3=_mm_mul_ss(xmm3,xmm1); //107E7EF8
    xmm2=_mm_mul_ss(xmm2,xmm1); //107E7EFC
    xmm0=xmm4; //107E7F00
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7F03
    xmm1=xmm3; //107E7F07
    xmm1=_mm_mul_ss(xmm1,xmm6); //107E7F0A
    m.put(esi+edi*8+0x24,low(xmm3)); //107E7F0E
    xmm3=_mm_mul_ss(xmm3,xmm7); //107E7F14
    xmm1=_mm_sub_ss(xmm1,xmm0); //107E7F18
    m.put(esi+edi*8+0x14,low(xmm4)); //107E7F1C
    xmm0=xmm2; //107E7F22
    m.put(esi+edi*8+4,low(xmm2)); //107E7F25
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7F2B
    xmm4=_mm_mul_ss(xmm4,xmm7); //107E7F2F
    xmm0=_mm_sub_ss(xmm0,xmm3); //107E7F33
    xmm2=_mm_mul_ss(xmm2,xmm6); //107E7F37
    m.put(esi+edi*8+8,low(xmm1)); //107E7F3B
    xmm4=_mm_sub_ss(xmm4,xmm2); //107E7F41
    m.put(esi+edi*8+0x18,low(xmm0)); //107E7F45
    xmm0=m.stack_s(ebp-0x20); //107E7F4B
    xmm0=_mm_add_ss(xmm0,m.stack_s(ebp-0xc)); //107E7F50
    m.put(esi+edi*8+0x28,low(xmm4)); //107E7F55
    m.put(esi+edi*8+0xc,low(xmm0)); //107E7F5B
    xmm0=m.stack_s(ebp-0x24); //107E7F61
    xmm0=_mm_add_ss(xmm0,m.stack_s(ebp-0x10)); //107E7F66
    m.put(esi+edi*8+0x1c,low(xmm0)); //107E7F6B
    xmm0=m.stack_s(ebp-0x14); //107E7F71
    xmm0=_mm_add_ss(xmm0,m.stack_s(ebp-4)); //107E7F76
    m.put(esi+edi*8+0x2c,low(xmm0)); //107E7F7B
    xmm0=m.stack_s(ebp-0x18); //107E7F81
    xmm0=_mm_add_ss(xmm0,m.stack_s(ebp-0x20)); //107E7F86
    m.put(eax+esi+0xc,low(xmm0)); //107E7F8B
    xmm0=m.stack_s(ebp-0x1c); //107E7F91
    xmm0=_mm_add_ss(xmm0,m.stack_s(ebp-0x24)); //107E7F96
    m.put(eax+esi+0x1c,low(xmm0)); //107E7F9B
    xmm0=m.stack_s(ebp-8); //107E7FA1
    xmm0=_mm_add_ss(xmm0,m.stack_s(ebp-0x14)); //107E7FA6
    m.put(eax+esi+0x2c,low(xmm0)); //107E7FAB
    eax.write_masked(0xFFu,(1u)); //107E7FB1
    edi=abi.pop_word(); //107E7FB3
    esi=abi.pop_word(); //107E7FB4
    esp=ebp; //107E7FB5
    ebp=abi.pop_word(); //107E7FB7
    esp=ebx; //107E7FB8
    ebx=abi.pop_word(); //107E7FBA
    abi.return_from_closed(call.return_eip,0u);return; //107E7FBB
label_107E7FBC:;
    edi=abi.pop_word(); //107E7FBC
    flags=test_flags(0,8);eax.write_masked(0xFFu,(0u)); //107E7FBD
    esi=abi.pop_word(); //107E7FBF
    esp=ebp; //107E7FC0
    ebp=abi.pop_word(); //107E7FC2
    esp=ebx; //107E7FC3
    ebx=abi.pop_word(); //107E7FC5
    abi.return_from_closed(call.return_eip,0u);return; //107E7FC6
}
void client_adjustment_native(const Boundary& call,U parent_origin,Abi& abi,Common& common,SimdBank& bank) {
    enter(call,abi);Memory m(abi);
    [[maybe_unused]] auto& eax=abi.reg(Reg::Eax);
    [[maybe_unused]] auto& ebp=abi.reg(Reg::Ebp);
    [[maybe_unused]] auto& ebx=abi.reg(Reg::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Reg::Ecx);
    [[maybe_unused]] auto& edi=abi.reg(Reg::Edi);
    [[maybe_unused]] auto& edx=abi.reg(Reg::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Reg::Esi);
    [[maybe_unused]] auto& esp=abi.reg(Reg::Esp);
    [[maybe_unused]] auto& xmm0=bank.words[0];
    [[maybe_unused]] auto& xmm1=bank.words[1];
    [[maybe_unused]] auto& xmm2=bank.words[2];
    [[maybe_unused]] auto& xmm3=bank.words[3];
    [[maybe_unused]] auto& xmm4=bank.words[4];
    [[maybe_unused]] auto& xmm5=bank.words[5];
    [[maybe_unused]] auto& xmm6=bank.words[6];
    [[maybe_unused]] auto& xmm7=bank.words[7];
    [[maybe_unused]] Flags flags{};
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] U origin{};
    [[maybe_unused]] U captured_index_table{};
    [[maybe_unused]] Frame frame{};
    abi.push_word(ebx); //107E7560
    ebx=esp; //107E7561
    {const U left=esp,right=8u;const U result=left-right;flags=subtract_flags(left,right,0,32);esp=result;} //107E7563
    {const U left=esp,right=0xfffffff0u;const U result=left&right;flags=test_flags(result,32);esp=result;} //107E7566
    {const U left=esp,right=4u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //107E7569
    abi.push_word(ebp); //107E756C
    ebp=m.stack_word(ebx+4); //107E756D
    m.stack_put(esp+4,ebp); //107E7570
    ebp=esp; //107E7574
    {const U left=esp,right=0x48u;const U result=left-right;flags=subtract_flags(left,right,0,32);esp=result;} //107E7576
    abi.push_word(esi); //107E7579
    eax=(edx+edx*2); //107E757A
    {const U left=eax,right=eax;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //107E757D
    esi=(ecx+ecx*2); //107E757F
    abi.push_word(edi); //107E7582
    frame=bind_frame(0x107E7560u,call,parent_origin,abi,common,true);origin=frame.stack_base;
    edi=m.stack_word(ebx+0x10); //107E7583
    esi=shifted_left(esi,4u,flags); //107E7586
    {const U left=esi,right=edi;const U result=left+right;flags=add_flags(left,right,32);esi=result;} //107E7589
    xmm5=m.s(edi+eax*8+0x2c); //107E758B
    xmm3=m.s(edi+eax*8+0xc); //107E7591
    xmm1=xmm5; //107E7597
    xmm1=_mm_sub_ss(xmm1,m.s(esi+0x2c)); //107E759A
    xmm4=m.s(edi+eax*8+0x1c); //107E759F
    xmm0=xmm3; //107E75A5
    xmm0=_mm_sub_ss(xmm0,m.s(esi+0xc)); //107E75A8
    xmm2=xmm4; //107E75AD
    eax=m.stack_word(ebx+8); //107E75B0
    xmm2=_mm_sub_ss(xmm2,m.s(esi+0x1c)); //107E75B3
    m.stack_put(ebp-4,low(xmm1)); //107E75B8
    m.stack_put(ebp-0x2c,low(xmm3)); //107E75BD
    xmm1=xmm0; //107E75C2
    m.stack_put(ebp-8,low(xmm0)); //107E75C5
    xmm1=_mm_mul_ss(xmm1,xmm0); //107E75CA
    eax=(eax+eax*2); //107E75CE
    eax=shifted_left(eax,4u,flags); //107E75D1
    xmm0=xmm2; //107E75D4
    m.stack_put(ebp-0xc,low(xmm2)); //107E75D7
    xmm0=_mm_mul_ss(xmm0,xmm2); //107E75DC
    {const U left=eax,right=edi;const U result=left+right;flags=add_flags(left,right,32);eax=result;} //107E75E0
    m.stack_put(ebp-0x28,low(xmm4)); //107E75E2
    m.stack_put(ebp-0x24,low(xmm5)); //107E75E7
    xmm1=_mm_add_ss(xmm1,xmm0); //107E75EC
    xmm2=m.s(eax+0xc); //107E75F0
    xmm0=m.stack_s(ebp-4); //107E75F5
    xmm2=_mm_sub_ss(xmm2,xmm3); //107E75FA
    xmm0=_mm_mul_ss(xmm0,xmm0); //107E75FE
    xmm3=m.s(eax+0xc); //107E7602
    xmm3=_mm_sub_ss(xmm3,m.s(esi+0xc)); //107E7607
    xmm1=_mm_add_ss(xmm1,xmm0); //107E760C
    xmm2=_mm_mul_ss(xmm2,xmm2); //107E7610
    xmm0=xmm1; //107E7614
    xmm1=m.s(eax+0x2c); //107E7617
    xmm0=_mm_move_ss(xmm0,_mm_sqrt_ss(xmm0)); //107E761C
    xmm1=_mm_sub_ss(xmm1,xmm5); //107E7620
    xmm1=_mm_mul_ss(xmm1,xmm1); //107E7624
    m.stack_putf(ebp-0x40,xmm0,true); //107E7628
    xmm0=m.s(eax+0x1c); //107E762C
    xmm0=_mm_sub_ss(xmm0,xmm4); //107E7631
    xmm5=m.s(eax+0x2c); //107E7635
    xmm4=m.s(eax+0x1c); //107E763A
    xmm4=_mm_sub_ss(xmm4,m.s(esi+0x1c)); //107E763F
    xmm5=_mm_sub_ss(xmm5,m.s(esi+0x2c)); //107E7644
    xmm0=_mm_mul_ss(xmm0,xmm0); //107E7649
    xmm2=_mm_add_ss(xmm2,xmm0); //107E764D
    xmm2=_mm_add_ss(xmm2,xmm1); //107E7651
    xmm1=xmm3; //107E7655
    xmm1=_mm_mul_ss(xmm1,xmm3); //107E7658
    xmm0=xmm2; //107E765C
    xmm2=m.stack_f(ebp-0x40,true); //107E765F
    xmm0=_mm_move_ss(xmm0,_mm_sqrt_ss(xmm0)); //107E7663
    m.stack_putf(ebp-0x20,xmm0,true); //107E7667
    xmm0=xmm4; //107E766B
    xmm0=_mm_mul_ss(xmm0,xmm4); //107E766E
    xmm7=m.stack_f(ebp-0x20,true); //107E7672
    xmm1=_mm_add_ss(xmm1,xmm0); //107E7676
    xmm0=xmm5; //107E767A
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E767D
    xmm1=_mm_add_ss(xmm1,xmm0); //107E7681
    xmm0=xmm7; //107E7685
    xmm0=_mm_add_ss(xmm0,xmm2); //107E7688
    xmm6=xmm1; //107E768C
    xmm1=_mm_xor_ps(xmm1,xmm1); //107E768F
    xmm6=_mm_move_ss(xmm6,_mm_sqrt_ss(xmm6)); //107E7692
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //107E7696
    xmm1=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm1),xmm6)); //107E769A
    xmm0=_mm_castpd_ps(_mm_mul_sd(_mm_castps_pd(xmm0),_mm_castps_pd(m.p(0x10D2E4E8u)))); //107E769E
    flags=float_flags(xmm1,xmm0,true); //107E76A6
    if(!flags.carry&&!flags.zero)goto label_107E776A; //107E76AA
    xmm0=_mm_xor_ps(xmm0,xmm0); //107E76B0
    flags=float_flags(xmm0,xmm2,false); //107E76B3
    if(!flags.carry)goto label_107E776A; //107E76B6
    flags=float_flags(xmm0,xmm7,false); //107E76BC
    if(!flags.carry)goto label_107E776A; //107E76BF
    flags=float_flags(xmm0,xmm6,false); //107E76C5
    if(!flags.carry)goto label_107E776A; //107E76C8
    xmm2=_mm_div_ss(xmm2,xmm6); //107E76CE
    xmm3=_mm_mul_ss(xmm3,xmm2); //107E76D2
    xmm4=_mm_mul_ss(xmm4,xmm2); //107E76D6
    xmm5=_mm_mul_ss(xmm5,xmm2); //107E76DA
    xmm2=m.stack_s(ebp-8); //107E76DE
    xmm2=_mm_sub_ss(xmm2,xmm3); //107E76E3
    xmm3=m.stack_s(ebp-0xc); //107E76E7
    xmm3=_mm_sub_ss(xmm3,xmm4); //107E76EC
    xmm4=m.stack_s(ebp-4); //107E76F0
    xmm4=_mm_sub_ss(xmm4,xmm5); //107E76F5
    xmm1=xmm2; //107E76F9
    xmm0=xmm3; //107E76FC
    xmm1=_mm_mul_ss(xmm1,xmm2); //107E76FF
    xmm0=_mm_mul_ss(xmm0,xmm3); //107E7703
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7707
    xmm1=xmm4; //107E770B
    xmm1=_mm_mul_ss(xmm1,xmm4); //107E770E
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7712
    {const auto child=abi.begin_call(0x107E7716u,5);client_sqrt_native(child,abi,bank);} //107E7716
    xmm0=_mm_add_ss(xmm0,m.s(0x10D2DC9Cu)); //107E771B
    xmm1=m.s(0x10D2E170u); //107E7723
    eax=(ebp-0x1c); //107E772B
    abi.push_word(edi); //107E772E
    abi.push_word(eax); //107E772F
    eax=(ebp-0x2c); //107E7730
    xmm1=_mm_div_ss(xmm1,xmm0); //107E7733
    abi.push_word(eax); //107E7737
    abi.push_word(m.stack_word(ebx+0xc)); //107E7738
    xmm2=_mm_mul_ss(xmm2,xmm1); //107E773B
    abi.push_word(m.stack_word(ebx+8)); //107E773F
    xmm3=_mm_mul_ss(xmm3,xmm1); //107E7742
    xmm4=_mm_mul_ss(xmm4,xmm1); //107E7746
    m.stack_put(ebp-0x1c,low(xmm2)); //107E774A
    m.stack_put(ebp-0x18,low(xmm3)); //107E774F
    m.stack_put(ebp-0x14,low(xmm4)); //107E7754
    {const auto child=abi.begin_call(0x107E7759u,5);client_solve_native(child,origin,abi,common,bank);} //107E7759
    {const U left=esp,right=0x14u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //107E775E
    edi=abi.pop_word(); //107E7761
    esi=abi.pop_word(); //107E7762
    esp=ebp; //107E7763
    ebp=abi.pop_word(); //107E7765
    esp=ebx; //107E7766
    ebx=abi.pop_word(); //107E7768
    abi.return_from_closed(call.return_eip,0u);return; //107E7769
label_107E776A:;
    edi=abi.pop_word(); //107E776A
    flags=test_flags(0,8);eax.write_masked(0xFFu,(0u)); //107E776B
    esi=abi.pop_word(); //107E776D
    esp=ebp; //107E776E
    ebp=abi.pop_word(); //107E7770
    esp=ebx; //107E7771
    ebx=abi.pop_word(); //107E7773
    abi.return_from_closed(call.return_eip,0u);return; //107E7774
}
void index_failure_native(const Boundary& call,Abi& abi,Extras& extras) {
    enter(call,abi);Memory m(abi);
    [[maybe_unused]] auto& eax=abi.reg(Reg::Eax);
    [[maybe_unused]] auto& ebp=abi.reg(Reg::Ebp);
    [[maybe_unused]] auto& ebx=abi.reg(Reg::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Reg::Ecx);
    [[maybe_unused]] auto& edi=abi.reg(Reg::Edi);
    [[maybe_unused]] auto& edx=abi.reg(Reg::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Reg::Esi);
    [[maybe_unused]] auto& esp=abi.reg(Reg::Esp);
    [[maybe_unused]] Flags flags{};
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] U origin{};
    [[maybe_unused]] U captured_index_table{};
    [[maybe_unused]] Frame frame{};
    abi.push_word(0x42178811u); //41346890
    {const auto child=abi.begin_call(0x41346895u,5);try{const CandidateNativePrimitiveEntry entry(child,abi);extras.index_error_41da8d0d_with_native_entry(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //41346895
    throw UnsupportedCandidateEntryStatePath("native selected index failure INT3 terminal"); //4134689A
}
} // namespace
void candidate_entry_angle_vectors_with_native_entry_ordinary(const CandidateNativeCallBoundary& call,U parent_origin,CandidateNativeAbiState& abi,Common& common,Extras& extras) {
    enter(call,abi);Memory m(abi);
    [[maybe_unused]] auto& eax=abi.reg(Reg::Eax);
    [[maybe_unused]] auto& ebp=abi.reg(Reg::Ebp);
    [[maybe_unused]] auto& ebx=abi.reg(Reg::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Reg::Ecx);
    [[maybe_unused]] auto& edi=abi.reg(Reg::Edi);
    [[maybe_unused]] auto& edx=abi.reg(Reg::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Reg::Esi);
    [[maybe_unused]] auto& esp=abi.reg(Reg::Esp);
    [[maybe_unused]] Flags flags{};
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] U origin{};
    [[maybe_unused]] U captured_index_table{};
    [[maybe_unused]] Frame frame{};
    SimdBank bank;
    auto& xmm0=bank.words[0];
    auto& xmm1=bank.words[1];
    auto& xmm2=bank.words[2];
    auto& xmm3=bank.words[3];
    auto& xmm4=bank.words[4];
    auto& xmm5=bank.words[5];
    auto& xmm6=bank.words[6];
    auto& xmm7=bank.words[7];
    abi.push_word(ebp); //41574070
    abi.push_word(ebx); //41574071
    abi.push_word(edi); //41574072
    abi.push_word(esi); //41574073
    {const U left=esp,right=0x78u;const U result=left-right;flags=subtract_flags(left,right,0,32);esp=result;} //41574074
    frame=bind_frame(0x41574070u,call,parent_origin,abi,common,false);origin=frame.stack_base;
    esi=m.stack_word(esp+0x98); //41574077
    edi=m.stack_word(esp+0x94); //4157407E
    ebx=m.stack_word(esp+0x90); //41574085
    ebp=m.stack_word(esp+0x8c); //4157408C
    xmm0=m.s(ebp); //41574093
    xmm0=_mm_mul_ss(xmm0,m.s(0x4206D040u)); //41574098
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //415740A0
    m.stack_put64(esp+0x20,low64(xmm0)); //415740A4
    m.stack_put64(esp,low64(xmm0)); //415740AA
    {const auto child=abi.begin_call(0x415740AFu,5);try{const CandidateNativePrimitiveEntry entry(child,abi);returned32=extras.sin_420338d0_binary32_with_native_entry(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //415740AF
    m.stack_put(esp+0x18,returned32); //415740B4
    xmm0=m.stack_s(esp+0x18); //415740B8
    m.stack_putf(esp+0x68,xmm0,false); //415740BE
    xmm0=m.stack_p(esp+0x20); //415740C3
    m.stack_put64(esp,low64(xmm0)); //415740C9
    {const auto child=abi.begin_call(0x415740CEu,5);try{const CandidateNativePrimitiveEntry entry(child,abi);returned32=extras.cos_42030390_binary32_with_native_entry(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //415740CE
    m.stack_put(esp+0x1c,returned32); //415740D3
    xmm0=m.stack_s(esp+0x1c); //415740D7
    m.stack_putf(esp+0x38,xmm0,false); //415740DD
    xmm0=m.s(ebp+4); //415740E2
    xmm0=_mm_mul_ss(xmm0,m.s(0x4206D040u)); //415740E7
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //415740EF
    m.stack_put64(esp+0x20,low64(xmm0)); //415740F3
    m.stack_put64(esp,low64(xmm0)); //415740F9
    {const auto child=abi.begin_call(0x415740FEu,5);try{const CandidateNativePrimitiveEntry entry(child,abi);returned32=extras.sin_420338d0_binary32_with_native_entry(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //415740FE
    m.stack_put(esp+8,returned32); //41574103
    xmm0=m.stack_s(esp+8); //41574107
    m.stack_putf(esp+0x58,xmm0,false); //4157410D
    xmm0=m.stack_p(esp+0x20); //41574112
    m.stack_put64(esp,low64(xmm0)); //41574118
    {const auto child=abi.begin_call(0x4157411Du,5);try{const CandidateNativePrimitiveEntry entry(child,abi);returned32=extras.cos_42030390_binary32_with_native_entry(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //4157411D
    m.stack_put(esp+0xc,returned32); //41574122
    xmm0=m.stack_s(esp+0xc); //41574126
    m.stack_putf(esp+0x48,xmm0,false); //4157412C
    xmm0=m.s(0x4206D040u); //41574131
    xmm0=_mm_mul_ss(xmm0,m.s(ebp+8)); //41574139
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //4157413E
    m.stack_put64(esp+0x30,low64(xmm0)); //41574142
    m.stack_put64(esp,low64(xmm0)); //41574148
    {const auto child=abi.begin_call(0x4157414Du,5);try{const CandidateNativePrimitiveEntry entry(child,abi);returned32=extras.sin_420338d0_binary32_with_native_entry(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //4157414D
    m.stack_put(esp+0x10,returned32); //41574152
    xmm0=m.stack_s(esp+0x10); //41574156
    m.stack_putf(esp+0x20,xmm0,false); //4157415C
    xmm0=m.stack_p(esp+0x30); //41574161
    m.stack_put64(esp,low64(xmm0)); //41574167
    {const auto child=abi.begin_call(0x4157416Cu,5);try{const CandidateNativePrimitiveEntry entry(child,abi);returned32=extras.cos_42030390_binary32_with_native_entry(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //4157416C
    m.stack_put(esp+0x14,returned32); //41574171
    xmm0=m.stack_s(esp+0x14); //41574175
    xmm7=m.stack_f(esp+0x48); //4157417B
    xmm1=xmm7; //41574180
    xmm5=m.stack_f(esp+0x58); //41574183
    xmm1=_mm_unpacklo_ps(xmm1,xmm5); //41574188
    xmm2=m.stack_f(esp+0x38); //4157418B
    xmm2=_mm_unpacklo_ps(xmm2,xmm2); //41574190
    xmm2=_mm_mul_ps(xmm2,xmm1); //41574193
    m.put64(ebx,low64(xmm2)); //41574196
    xmm2=m.f(0x4205A560u,true); //41574199
    xmm6=m.stack_f(esp+0x68); //415741A0
    xmm1=xmm6; //415741A5
    xmm1=_mm_xor_ps(xmm1,xmm2); //415741A8
    m.put(ebx+8,low(xmm1)); //415741AB
    xmm1=m.stack_f(esp+0x20); //415741B0
    xmm2=_mm_xor_ps(xmm2,xmm1); //415741B5
    xmm1=xmm0; //415741B8
    xmm1=_mm_mul_ss(xmm1,xmm6); //415741BB
    xmm6=_mm_mul_ss(xmm6,xmm2); //415741BF
    xmm3=xmm6; //415741C3
    xmm3=_mm_mul_ss(xmm3,xmm7); //415741C6
    xmm4=xmm0; //415741CA
    xmm4=_mm_mul_ss(xmm4,xmm5); //415741CD
    xmm4=_mm_add_ss(xmm4,xmm3); //415741D1
    m.put(edi,low(xmm4)); //415741D5
    xmm4=xmm5; //415741D9
    xmm6=_mm_mul_ss(xmm6,xmm5); //415741DC
    xmm3=xmm0; //415741E0
    xmm3=_mm_mul_ss(xmm3,xmm7); //415741E3
    xmm6=_mm_sub_ss(xmm6,xmm3); //415741E7
    m.put(edi+4,low(xmm6)); //415741EB
    xmm5=m.stack_f(esp+0x38); //415741F0
    xmm2=_mm_mul_ss(xmm2,xmm5); //415741F5
    m.put(edi+8,low(xmm2)); //415741F9
    xmm2=xmm1; //415741FE
    xmm2=_mm_mul_ss(xmm2,xmm7); //41574201
    xmm6=m.stack_f(esp+0x20); //41574205
    xmm3=xmm6; //4157420A
    xmm3=_mm_mul_ss(xmm3,xmm4); //4157420D
    xmm3=_mm_add_ss(xmm3,xmm2); //41574211
    m.put(esi,low(xmm3)); //41574215
    xmm1=_mm_mul_ss(xmm1,xmm4); //41574219
    xmm6=_mm_mul_ss(xmm6,xmm7); //4157421D
    xmm1=_mm_sub_ss(xmm1,xmm6); //41574221
    m.put(esi+4,low(xmm1)); //41574225
    xmm0=_mm_mul_ss(xmm0,xmm5); //4157422A
    m.put(esi+8,low(xmm0)); //4157422E
    {const U left=esp,right=0x78u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //41574233
    esi=abi.pop_word(); //41574236
    edi=abi.pop_word(); //41574237
    ebx=abi.pop_word(); //41574238
    ebp=abi.pop_word(); //41574239
    abi.return_from_closed(call.return_eip,0u);return; //4157423A
}
void process_candidate_entry_matrices_with_abi_ordinary(const CandidateNativeCallBoundary& call,U parent_origin,CandidateNativeAbiState& abi,Common& common,Extras& extras,CandidateNativeLeafEffects& leaf,NativeData& data) {
    enter(call,abi);Memory m(abi);
    [[maybe_unused]] auto& eax=abi.reg(Reg::Eax);
    [[maybe_unused]] auto& ebp=abi.reg(Reg::Ebp);
    [[maybe_unused]] auto& ebx=abi.reg(Reg::Ebx);
    [[maybe_unused]] auto& ecx=abi.reg(Reg::Ecx);
    [[maybe_unused]] auto& edi=abi.reg(Reg::Edi);
    [[maybe_unused]] auto& edx=abi.reg(Reg::Edx);
    [[maybe_unused]] auto& esi=abi.reg(Reg::Esi);
    [[maybe_unused]] auto& esp=abi.reg(Reg::Esp);
    [[maybe_unused]] Flags flags{};
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] U origin{};
    [[maybe_unused]] U captured_index_table{};
    [[maybe_unused]] Frame frame{};
    SimdBank bank;
    auto& xmm0=bank.words[0];
    auto& xmm1=bank.words[1];
    auto& xmm2=bank.words[2];
    auto& xmm3=bank.words[3];
    auto& xmm4=bank.words[4];
    auto& xmm5=bank.words[5];
    auto& xmm6=bank.words[6];
    auto& xmm7=bank.words[7];
    abi.push_word(ebp); //41B6D170
    ebp=esp; //41B6D171
    abi.push_word(ebx); //41B6D173
    abi.push_word(edi); //41B6D174
    abi.push_word(esi); //41B6D175
    {const U left=esp,right=0xfffffff0u;const U result=left&right;flags=test_flags(result,32);esp=result;} //41B6D176
    {const U left=esp,right=0x140u;const U result=left-right;flags=subtract_flags(left,right,0,32);esp=result;} //41B6D179
    esi=esp; //41B6D17F
    m.stack_put(esi+0x128,ebp); //41B6D181
    ebx=ecx; //41B6D187
    m.stack_put(esi+0x12c,esp); //41B6D189
    m.stack_put(esi+0x138,0xffffffffu); //41B6D18F
    eax=(esi+0x130); //41B6D199
    m.stack_put(esi+0x134,0x41b74930u); //41B6D19F
    ecx=abi.exception_chain_head(); //41B6D1A9
    m.stack_put(esi+0x130,ecx); //41B6D1B0
    abi.define_exception_chain_head(eax); //41B6D1B6
    frame=bind_frame(0x41B6D170u,call,parent_origin,abi,common,true);origin=frame.stack_base;
    {const auto child=abi.begin_call(0x41B6D1BCu,5);candidate_history_suppressed_with_abi_ordinary(child,abi,leaf);} //41B6D1BC
    {const U left=eax.read_masked(0xFFu),right=eax.read_masked(0xFFu);flags=test_flags(left&right,8);} //41B6D1C1
    if(!flags.zero)goto label_41B6D84E; //41B6D1C3
    eax=m.word(0x424b03a8); //41B6D1C9
    ecx=m.word(0x42518540); //41B6D1CE
    edx=data.tls_array_word_for_fs2c_load(0x41B6D1D4u); //41B6D1D4
    ecx=m.word(edx+ecx*4); //41B6D1DB
    {const U left=eax,right=m.word(ecx+8);flags=subtract_flags(left,right,0,32);} //41B6D1DE
    if(!flags.zero&&(flags.sign==flags.overflow))throw UnsupportedCandidateEntryStatePath("cold metadata TLS initializer"); //41B6D1E4
    eax=m.word(0x424f4ae8); //41B6D1EA
    {const U left=eax,right=eax;flags=test_flags(left&right,32);} //41B6D1EF
    if(!flags.zero)goto label_41B6D517; //41B6D1F1
    m.stack_put(esi+4,0xbb4ee3e1u); //41B6D1F7
    m.stack_put(esi,0x50faac0au); //41B6D1FE
    eax=m.stack_word(esi); //41B6D204
    ecx=m.stack_word(esi+4); //41B6D206
    m.stack_put(esi+0xa4,ecx); //41B6D209
    m.stack_put(esi+0xa0,eax); //41B6D20F
    m.stack_put(esi+4,0xa352b6efu); //41B6D215
    m.stack_put(esi,0xc35132b9u); //41B6D21C
    eax=m.stack_word(esi); //41B6D222
    ecx=m.stack_word(esi+4); //41B6D224
    m.stack_put(esi+0xac,ecx); //41B6D227
    m.stack_put(esi+0xa8,eax); //41B6D22D
    m.stack_put(esi+4,0x796e6ae2u); //41B6D233
    m.stack_put(esi,0xce73ead7u); //41B6D23A
    eax=m.stack_word(esi); //41B6D240
    ecx=m.stack_word(esi+4); //41B6D242
    m.stack_put(esi+0xb4,ecx); //41B6D245
    m.stack_put(esi+0xb0,eax); //41B6D24B
    m.stack_put(esi+4,0xf61ceb27u); //41B6D251
    m.stack_put(esi,0xc07ad082u); //41B6D258
    eax=m.stack_word(esi); //41B6D25E
    ecx=m.stack_word(esi+4); //41B6D260
    m.stack_put(esi+0xbc,ecx); //41B6D263
    m.stack_put(esi+0xb8,eax); //41B6D269
    m.stack_put(esi+4,0xcf268488u); //41B6D26F
    m.stack_put(esi,0x1c92f367u); //41B6D276
    eax=m.stack_word(esi); //41B6D27C
    ecx=m.stack_word(esi+4); //41B6D27E
    m.stack_put(esi+4,ecx); //41B6D281
    m.stack_put(esi,eax); //41B6D284
    m.stack_put(esi+0x64,0xca35df9du); //41B6D286
    m.stack_put(esi+0x60,0x8c365cd0u); //41B6D28D
    eax=m.stack_word(esi+0x60); //41B6D294
    ecx=m.stack_word(esi+0x64); //41B6D297
    m.stack_put(esi+0xc,ecx); //41B6D29A
    m.stack_put(esi+8,eax); //41B6D29D
    m.stack_put(esi+0x64,0x796e6ae2u); //41B6D2A0
    m.stack_put(esi+0x60,0xce73eab9u); //41B6D2A7
    eax=m.stack_word(esi+0x60); //41B6D2AE
    ecx=m.stack_word(esi+0x64); //41B6D2B1
    m.stack_put(esi+0x14,ecx); //41B6D2B4
    m.stack_put(esi+0x10,eax); //41B6D2B7
    m.stack_put(esi+0x64,0xf61ceb27u); //41B6D2BA
    m.stack_put(esi+0x60,0xc07ad082u); //41B6D2C1
    eax=m.stack_word(esi+0x60); //41B6D2C8
    ecx=m.stack_word(esi+0x64); //41B6D2CB
    m.stack_put(esi+0x1c,ecx); //41B6D2CE
    m.stack_put(esi+0x18,eax); //41B6D2D1
    eax=esi; //41B6D2D4
    m.stack_put(esi+0x60,eax); //41B6D2D6
    m.stack_put(esi+0x64,0u); //41B6D2D9
    ecx=m.stack_word(esi+0x60); //41B6D2E0
    edx=m.stack_word(esi+0x64); //41B6D2E3
    xmm0=m.stack_f(esi+0xa0,true); //41B6D2E6
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B6D2ED
    m.stack_putf(esi+0xa0,xmm0,true); //41B6D2F0
    xmm0=m.stack_f(esi+0xb0,true); //41B6D2F7
    xmm0=_mm_xor_ps(xmm0,m.f(ecx+0x10)); //41B6D2FE
    m.stack_putf(esi+0xb0,xmm0,true); //41B6D302
    m.stack_put(esi+4,0x8e43f7e9u); //41B6D309
    m.stack_put(esi,0x5ecda723u); //41B6D310
    ecx=m.stack_word(esi); //41B6D316
    edx=m.stack_word(esi+4); //41B6D318
    m.stack_put(esi+0x64,edx); //41B6D31B
    m.stack_put(esi+0x60,ecx); //41B6D31E
    m.stack_put(esi+4,0xad5bb6e9u); //41B6D321
    m.stack_put(esi,0xed5b35beu); //41B6D328
    ecx=m.stack_word(esi); //41B6D32E
    edx=m.stack_word(esi+4); //41B6D330
    m.stack_put(esi+0x6c,edx); //41B6D333
    m.stack_put(esi+0x68,ecx); //41B6D336
    m.stack_put(esi+4,0x796e6ae2u); //41B6D339
    m.stack_put(esi,0xce73eab9u); //41B6D340
    ecx=m.stack_word(esi); //41B6D346
    edx=m.stack_word(esi+4); //41B6D348
    m.stack_put(esi+0x74,edx); //41B6D34B
    m.stack_put(esi+0x70,ecx); //41B6D34E
    m.stack_put(esi+4,0xf61ceb27u); //41B6D351
    m.stack_put(esi,0xc07ad082u); //41B6D358
    ecx=m.stack_word(esi); //41B6D35E
    edx=m.stack_word(esi+4); //41B6D360
    m.stack_put(esi+0x7c,edx); //41B6D363
    m.stack_put(esi+0x78,ecx); //41B6D366
    m.stack_put(esi+4,0xcf268488u); //41B6D369
    m.stack_put(esi,0x1c92f367u); //41B6D370
    ecx=m.stack_word(esi); //41B6D376
    edx=m.stack_word(esi+4); //41B6D378
    m.stack_put(esi+4,edx); //41B6D37B
    m.stack_put(esi,ecx); //41B6D37E
    m.stack_put(esi+0x34,0xca35df9du); //41B6D380
    m.stack_put(esi+0x30,0x8c365cd0u); //41B6D387
    ecx=m.stack_word(esi+0x30); //41B6D38E
    edx=m.stack_word(esi+0x34); //41B6D391
    m.stack_put(esi+0xc,edx); //41B6D394
    m.stack_put(esi+8,ecx); //41B6D397
    m.stack_put(esi+0x34,0x796e6ae2u); //41B6D39A
    m.stack_put(esi+0x30,0xce73eab9u); //41B6D3A1
    ecx=m.stack_word(esi+0x30); //41B6D3A8
    edx=m.stack_word(esi+0x34); //41B6D3AB
    m.stack_put(esi+0x14,edx); //41B6D3AE
    m.stack_put(esi+0x10,ecx); //41B6D3B1
    m.stack_put(esi+0x34,0xf61ceb27u); //41B6D3B4
    m.stack_put(esi+0x30,0xc07ad082u); //41B6D3BB
    ecx=m.stack_word(esi+0x30); //41B6D3C2
    edx=m.stack_word(esi+0x34); //41B6D3C5
    m.stack_put(esi+0x1c,edx); //41B6D3C8
    m.stack_put(esi+0x18,ecx); //41B6D3CB
    m.stack_put(esi+0x30,eax); //41B6D3CE
    m.stack_put(esi+0x34,0u); //41B6D3D1
    ecx=m.stack_word(esi+0x30); //41B6D3D8
    edx=m.stack_word(esi+0x34); //41B6D3DB
    xmm0=m.stack_f(esi+0x60,true); //41B6D3DE
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B6D3E2
    m.stack_putf(esi+0x60,xmm0,true); //41B6D3E5
    xmm0=m.stack_f(esi+0x70,true); //41B6D3E9
    xmm0=_mm_xor_ps(xmm0,m.f(ecx+0x10)); //41B6D3ED
    m.stack_putf(esi+0x70,xmm0,true); //41B6D3F1
    m.stack_put(esi+4,0xa642f1fcu); //41B6D3F5
    m.stack_put(esi,0x4fe2ac0au); //41B6D3FC
    ecx=m.stack_word(esi); //41B6D402
    edx=m.stack_word(esi+4); //41B6D404
    m.stack_put(esi+0x34,edx); //41B6D407
    m.stack_put(esi+0x30,ecx); //41B6D40A
    m.stack_put(esi+4,0xca35df9du); //41B6D40D
    m.stack_put(esi,0xfe5214bfu); //41B6D414
    ecx=m.stack_word(esi); //41B6D41A
    edx=m.stack_word(esi+4); //41B6D41C
    m.stack_put(esi+0x3c,edx); //41B6D41F
    m.stack_put(esi+0x38,ecx); //41B6D422
    m.stack_put(esi+4,0xcf268488u); //41B6D425
    m.stack_put(esi,0x1c92f367u); //41B6D42C
    ecx=m.stack_word(esi); //41B6D432
    edx=m.stack_word(esi+4); //41B6D434
    m.stack_put(esi+4,edx); //41B6D437
    m.stack_put(esi,ecx); //41B6D43A
    m.stack_put(esi+0x54,0xca35df9du); //41B6D43C
    m.stack_put(esi+0x50,0x8c365cd0u); //41B6D443
    ecx=m.stack_word(esi+0x50); //41B6D44A
    edx=m.stack_word(esi+0x54); //41B6D44D
    m.stack_put(esi+0xc,edx); //41B6D450
    m.stack_put(esi+8,ecx); //41B6D453
    m.stack_put(esi+0x50,eax); //41B6D456
    m.stack_put(esi+0x54,0u); //41B6D459
    ecx=m.stack_word(esi+0x50); //41B6D460
    edx=m.stack_word(esi+0x54); //41B6D463
    xmm0=m.stack_f(esi+0x30,true); //41B6D466
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B6D46A
    m.stack_putf(esi+0x30,xmm0,true); //41B6D46D
    m.stack_put(esi+4,0xbc03a4fbu); //41B6D471
    m.stack_put(esi,0x39b28042u); //41B6D478
    ecx=m.stack_word(esi); //41B6D47E
    edx=m.stack_word(esi+4); //41B6D480
    m.stack_put(esi+0x54,edx); //41B6D483
    m.stack_put(esi+0x50,ecx); //41B6D486
    m.stack_put(esi+4,0xca35d5adu); //41B6D489
    m.stack_put(esi,0xac4535f0u); //41B6D490
    ecx=m.stack_word(esi); //41B6D496
    edx=m.stack_word(esi+4); //41B6D498
    m.stack_put(esi+0x5c,edx); //41B6D49B
    m.stack_put(esi+0x58,ecx); //41B6D49E
    m.stack_put(esi+4,0xcf268488u); //41B6D4A1
    m.stack_put(esi,0x1c92f367u); //41B6D4A8
    ecx=m.stack_word(esi); //41B6D4AE
    edx=m.stack_word(esi+4); //41B6D4B0
    m.stack_put(esi+4,edx); //41B6D4B3
    m.stack_put(esi,ecx); //41B6D4B6
    m.stack_put(esi+0x44,0xca35df9du); //41B6D4B8
    m.stack_put(esi+0x40,0x8c365cd0u); //41B6D4BF
    ecx=m.stack_word(esi+0x40); //41B6D4C6
    edx=m.stack_word(esi+0x44); //41B6D4C9
    m.stack_put(esi+0xc,edx); //41B6D4CC
    m.stack_put(esi+8,ecx); //41B6D4CF
    m.stack_put(esi+0x40,eax); //41B6D4D2
    m.stack_put(esi+0x44,0u); //41B6D4D5
    eax=m.stack_word(esi+0x40); //41B6D4DC
    ecx=m.stack_word(esi+0x44); //41B6D4DF
    xmm0=m.stack_f(esi+0x50,true); //41B6D4E2
    xmm0=_mm_xor_ps(xmm0,m.f(eax)); //41B6D4E6
    m.stack_putf(esi+0x50,xmm0,true); //41B6D4E9
    m.stack_put(esi+0x138,0xffffffffu); //41B6D4ED
    eax=(esi+0xa0); //41B6D4F7
    ecx=(esi+0x60); //41B6D4FD
    edx=(esi+0x30); //41B6D500
    edi=(esi+0x50); //41B6D503
    abi.push_word(eax); //41B6D506
    abi.push_word(ecx); //41B6D507
    abi.push_word(edx); //41B6D508
    abi.push_word(edi); //41B6D509
    {const auto child=abi.begin_call(0x41B6D50Au,5);try{const CandidateNativePrimitiveEntry entry(child,abi);extras.format_41bc0660_with_native_entry(entry);abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} //41B6D50A
    {const U left=esp,right=0x10u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //41B6D50F
    eax=m.word(0x424f4ae8); //41B6D512
label_41B6D517:;
    edi=m.word(eax+ebx); //41B6D517
    {const U left=edi,right=edi;flags=test_flags(left&right,32);} //41B6D51A
    if(flags.zero)goto label_41B6D84E; //41B6D51C
    ecx=ebx; //41B6D522
    ebx=m.word(edi); //41B6D524
    {const U left=ebx,right=ebx;flags=test_flags(left&right,32);} //41B6D526
    if(flags.zero)goto label_41B6D84E; //41B6D528
    eax=m.word(ecx+8);captured_index_table=eax.read(); //41B6D52E
    {const U left=ecx,right=8u;const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //41B6D531
    eax=m.word(eax+0x28); //41B6D534
    m.stack_put(esi+0x138,0xffffffffu); //41B6D537
    {const U captured_target=eax.read();const auto child=abi.begin_call(0x41B6D541u,2);try{const CandidateNativePrimitiveEntry entry(child,abi);const U result=extras.actor_index_virtual28_from_target_with_native_entry(entry,captured_index_table,captured_target);abi.complete_opaque_call(child);eax=result;}catch(...){abi.fail_opaque_call(child);throw;}} //41B6D541
    {const U left=eax,right=0x41u;flags=subtract_flags(left,right,0,32);} //41B6D543
    if(!(flags.carry))throw UnsupportedCandidateEntryStatePath("actor index opaque successor");goto label_41B6D55F; //41B6D546
label_41B6D55F:;
    ecx=(eax+eax*8); //41B6D55F
    {const U left=m.byte(ecx*8+0x424b34c8),right=0u;flags=subtract_flags(left,right,0,8);} //41B6D562
    if(flags.zero)goto label_41B6D84E; //41B6D56A
    m.stack_put(esi+0x2c,ebx); //41B6D570
    ebx=m.word(ecx*8+0x424b34cc); //41B6D573
    {const U left=ebx,right=ebx;flags=test_flags(left&right,32);} //41B6D57A
    if(flags.sign)goto label_41B6D84E; //41B6D57C
    m.stack_put(esi+0x28,eax); //41B6D582
    m.stack_put(esi+0x4c,ecx); //41B6D585
    edx=m.stack_word(ebp+0x10); //41B6D588
    ecx=m.stack_word(ebp+8); //41B6D58B
    xmm0=m.p(edx+0x14); //41B6D58E
    m.stack_putf(esi+0x90,xmm0,true); //41B6D593
    xmm3=m.s(edx+0x1c); //41B6D59A
    xmm2=m.s(edx+0x20); //41B6D59F
    xmm0=m.s(edx+4); //41B6D5A4
    xmm0=_mm_sub_ss(xmm0,m.s(edx+0x10)); //41B6D5A9
    xmm2=_mm_add_ss(xmm2,xmm3); //41B6D5AE
    flags=float_flags(xmm0,m.s(0x4205A9FCu),false); //41B6D5B2
    m.stack_put(esi+0xdc,edi); //41B6D5B9
    if(!flags.carry)goto label_41B6D5E9; //41B6D5BF
    xmm0=_mm_mul_ss(xmm0,m.s(0x4205AC84u)); //41B6D5C1
    xmm1=_mm_xor_ps(xmm1,xmm1); //41B6D5C9
    xmm1=_mm_max_ss(xmm1,xmm0); //41B6D5CC
    xmm1=_mm_min_ss(xmm1,m.s(0x4205A554u)); //41B6D5D0
    xmm0=m.s(edx+0xc); //41B6D5D8
    xmm2=_mm_sub_ss(xmm2,xmm0); //41B6D5DD
    xmm2=_mm_mul_ss(xmm2,xmm1); //41B6D5E1
    xmm2=_mm_add_ss(xmm2,xmm0); //41B6D5E5
label_41B6D5E9:;
    m.stack_put(esi+0x24,low(xmm2)); //41B6D5E9
    eax=(ebx+ebx*2); //41B6D5EE
    eax=shifted_left(eax,4u,flags); //41B6D5F1
    xmm0=m.s(ecx+eax+0x1c); //41B6D5F4
    m.stack_putf(esi+0x110,xmm0,true); //41B6D5FA
    xmm0=m.s(ecx+eax+0x2c); //41B6D601
    m.stack_putf(esi+0xf0,xmm0,true); //41B6D607
    xmm0=m.s(ecx+eax+0xc); //41B6D60E
    m.stack_putf(esi+0xe0,xmm0,true); //41B6D614
    xmm0=_mm_xor_ps(xmm0,xmm0); //41B6D61B
    m.stack_put64(esi,low64(xmm0)); //41B6D61E
    m.stack_put(esi+8,0u); //41B6D621
    m.stack_put64(esi+0xa0,low64(xmm0)); //41B6D628
    m.stack_put(esi+0xa8,0u); //41B6D62F
    m.stack_put64(esi+0x60,low64(xmm0)); //41B6D639
    m.stack_put(esi+0x68,0u); //41B6D63D
    xmm3=_mm_add_ss(xmm3,m.s(edx+8)); //41B6D644
    m.stack_putf(esi+0x100,xmm3,true); //41B6D649
    eax=(edx+0x24); //41B6D650
    ecx=(esi+0x60); //41B6D653
    edx=(esi+0xa0); //41B6D656
    edi=esi; //41B6D65C
    abi.push_word(ecx); //41B6D65E
    abi.push_word(edx); //41B6D65F
    abi.push_word(edi); //41B6D660
    abi.push_word(eax); //41B6D661
    {const auto child=abi.begin_call(0x41B6D662u,5);candidate_entry_angle_vectors_with_native_entry_ordinary(child,origin,abi,common,extras);} //41B6D662
    xmm0=m.stack_f(esi+0xe0,true); //41B6D667
    xmm6=m.stack_f(esi+0xf0,true); //41B6D66E
    {const U left=esp,right=0x10u;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //41B6D675
    xmm1=m.stack_p(esi+0xa0); //41B6D678
    xmm4=m.stack_s(esi+0xa8); //41B6D680
    xmm7=m.stack_f(esi+0x110,true); //41B6D688
    xmm2=xmm7; //41B6D68F
    xmm5=m.stack_f(esi+0x90,true); //41B6D692
    xmm2=_mm_movelh_ps(xmm2,xmm5); //41B6D699
    xmm2=_mm_shuffle_ps(xmm2,xmm5,0xe8); //41B6D69C
    xmm3=xmm1; //41B6D6A0
    xmm3=_mm_shuffle_ps(xmm3,xmm1,0xe1); //41B6D6A3
    xmm3=_mm_mul_ps(xmm3,xmm2); //41B6D6A7
    xmm2=xmm6; //41B6D6AA
    xmm2=_mm_unpacklo_ps(xmm2,m.stack_f(esi+0x100)); //41B6D6AD
    m.stack_putf(esi+0x100,xmm4,true); //41B6D6B4
    xmm4=_mm_shuffle_ps(xmm4,xmm4,0); //41B6D6BB
    xmm2=_mm_mul_ps(xmm2,xmm4); //41B6D6BF
    xmm4=xmm5; //41B6D6C2
    xmm4=_mm_move_ss(xmm4,xmm0); //41B6D6C5
    xmm4=_mm_mul_ps(xmm4,xmm1); //41B6D6C9
    xmm2=_mm_add_ps(xmm2,xmm4); //41B6D6CC
    xmm2=_mm_add_ps(xmm2,xmm3); //41B6D6CF
    xmm3=xmm2; //41B6D6D2
    xmm3=_mm_shuffle_ps(xmm3,xmm2,0x55); //41B6D6D5
    xmm2=_mm_sub_ps(xmm2,xmm3); //41B6D6D9
    xmm3=m.f(0x4205A540u,true); //41B6D6DC
    xmm3=_mm_and_ps(xmm3,xmm2); //41B6D6E3
    flags=float_flags(xmm3,m.s(0x4205AEB0u),false); //41B6D6E6
    xmm3=xmm7; //41B6D6ED
    xmm7=xmm0; //41B6D6F0
    xmm7=_mm_unpacklo_ps(xmm7,xmm3); //41B6D6F3
    xmm4=xmm6; //41B6D6F6
    xmm3=xmm7; //41B6D6F9
    if(flags.carry||flags.zero)goto label_41B6D7A8; //41B6D6FC
    xmm5=xmm1; //41B6D702
    xmm0=xmm1; //41B6D705
    xmm3=xmm5; //41B6D708
    xmm3=_mm_mul_ps(xmm3,xmm5); //41B6D70B
    xmm4=xmm3; //41B6D70E
    xmm4=_mm_shuffle_ps(xmm4,xmm3,0x55); //41B6D711
    xmm4=_mm_add_ss(xmm4,xmm3); //41B6D715
    xmm1=m.stack_f(esi+0x100,true); //41B6D719
    xmm3=xmm1; //41B6D720
    xmm3=_mm_mul_ss(xmm3,xmm1); //41B6D723
    xmm3=_mm_add_ss(xmm3,xmm4); //41B6D727
    xmm3=_mm_move_ss(xmm3,_mm_sqrt_ss(xmm3)); //41B6D72B
    xmm3=_mm_add_ss(xmm3,m.s(0x4205A5CCu)); //41B6D72F
    xmm4=m.s(0x4205AEB0u); //41B6D737
    xmm4=_mm_div_ss(xmm4,xmm3); //41B6D73F
    xmm5=m.f(0x4205A560u,true); //41B6D743
    xmm5=_mm_xor_ps(xmm5,xmm4); //41B6D74A
    xmm3=_mm_xor_ps(xmm3,xmm3); //41B6D74D
    xmm6=xmm2; //41B6D750
    xmm6=_mm_cmplt_ss(xmm6,xmm3); //41B6D753
    xmm3=xmm6; //41B6D758
    xmm3=_mm_andnot_ps(xmm3,xmm4); //41B6D75B
    xmm6=_mm_and_ps(xmm6,xmm5); //41B6D75E
    xmm6=_mm_or_ps(xmm6,xmm3); //41B6D761
    xmm4=xmm0; //41B6D764
    xmm4=_mm_shuffle_ps(xmm4,xmm0,0x55); //41B6D767
    xmm4=_mm_mul_ss(xmm4,xmm2); //41B6D76B
    xmm3=m.stack_f(esi+0x110,true); //41B6D76F
    xmm3=_mm_sub_ss(xmm3,xmm4); //41B6D776
    xmm5=xmm6; //41B6D77A
    xmm5=_mm_sub_ss(xmm5,xmm2); //41B6D77D
    xmm5=_mm_unpacklo_ps(xmm5,xmm6); //41B6D781
    xmm6=_mm_mul_ss(xmm6,xmm1); //41B6D784
    xmm1=_mm_mul_ss(xmm1,xmm2); //41B6D788
    xmm4=m.stack_f(esi+0xf0,true); //41B6D78C
    xmm4=_mm_sub_ss(xmm4,xmm1); //41B6D793
    xmm4=_mm_add_ss(xmm4,xmm6); //41B6D797
    xmm5=_mm_mul_ps(xmm5,xmm0); //41B6D79B
    xmm3=_mm_movelh_ps(xmm3,xmm7); //41B6D79E
    xmm3=_mm_shuffle_ps(xmm3,xmm7,0xe2); //41B6D7A1
    xmm3=_mm_add_ps(xmm3,xmm5); //41B6D7A5
label_41B6D7A8:;
    xmm5=m.stack_s(esi+0x24); //41B6D7A8
    xmm5=_mm_add_ss(xmm5,m.s(0x4206DA70u)); //41B6D7AD
    xmm5=_mm_min_ss(xmm5,xmm4); //41B6D7B5
    xmm0=xmm3; //41B6D7B9
    xmm4=m.stack_f(esi+0x90,true); //41B6D7BC
    xmm0=_mm_sub_ps(xmm0,xmm4); //41B6D7C3
    xmm1=xmm0; //41B6D7C6
    xmm1=_mm_mul_ps(xmm1,xmm0); //41B6D7C9
    xmm2=xmm1; //41B6D7CC
    xmm2=_mm_shuffle_ps(xmm2,xmm1,0x55); //41B6D7CF
    xmm2=_mm_add_ss(xmm2,xmm1); //41B6D7D3
    xmm1=_mm_xor_ps(xmm1,xmm1); //41B6D7D7
    xmm1=_mm_move_ss(xmm1,_mm_sqrt_ss(xmm2)); //41B6D7DA
    flags=float_flags(xmm1,m.s(0x4206F178u),false); //41B6D7DE
    edx=m.stack_word(esi+0x28); //41B6D7E5
    if(flags.carry||flags.zero)goto label_41B6D810; //41B6D7E8
    xmm1=_mm_add_ss(xmm1,m.s(0x4205A5CCu)); //41B6D7EA
    xmm3=m.s(0x4205A554u); //41B6D7F2
    xmm3=_mm_div_ss(xmm3,xmm1); //41B6D7FA
    xmm3=_mm_mul_ss(xmm3,m.s(0x4206F178u)); //41B6D7FE
    xmm3=_mm_shuffle_ps(xmm3,xmm3,0); //41B6D806
    xmm3=_mm_mul_ps(xmm3,xmm0); //41B6D80A
    xmm3=_mm_add_ps(xmm3,xmm4); //41B6D80D
label_41B6D810:;
    xmm0=m.stack_f(esi+0xf0,true); //41B6D810
    xmm7=_mm_sub_ps(xmm7,xmm3); //41B6D817
    xmm1=m.f(0x4205A540u,true); //41B6D81A
    xmm2=xmm7; //41B6D821
    xmm2=_mm_and_ps(xmm2,xmm1); //41B6D824
    xmm2=_mm_cmple_ps(xmm2,m.f(0x420EF240u,true)); //41B6D827
    xmm0=_mm_sub_ss(xmm0,xmm5); //41B6D82F
    xmm2=_mm_unpacklo_ps(xmm2,xmm2); //41B6D833
    eax=U(_mm_movemask_pd(_mm_castps_pd(xmm2))); //41B6D836
    {const U left=eax.read_masked(0xFFu),right=1u;flags=test_flags(left&right,8);} //41B6D83A
    if(flags.zero)goto label_41B6D868; //41B6D83C
    eax.write_masked(0xFFu,(shifted_right(eax.read_masked(0xFFu),1u,flags,8))); //41B6D83E
    if(flags.zero)goto label_41B6D868; //41B6D840
    xmm1=_mm_and_ps(xmm1,xmm0); //41B6D842
    flags=float_flags(xmm1,m.s(0x4205AA00u),false); //41B6D845
    if(!flags.carry&&!flags.zero)goto label_41B6D868; //41B6D84C
label_41B6D84E:;
    flags=test_flags(0,32);ebx=0u; //41B6D84E
label_41B6D850:;
    eax=m.stack_word(esi+0x130); //41B6D850
    abi.define_exception_chain_head(eax); //41B6D856
    eax=ebx; //41B6D85C
    esp=(ebp-0xc); //41B6D85E
    esi=abi.pop_word(); //41B6D861
    edi=abi.pop_word(); //41B6D862
    ebx=abi.pop_word(); //41B6D863
    ebp=abi.pop_word(); //41B6D864
    abi.return_from_closed(call.return_eip,0xcu);return; //41B6D865
label_41B6D868:;
    xmm1=xmm7; //41B6D868
    xmm1=_mm_mul_ps(xmm1,xmm7); //41B6D86B
    xmm2=xmm0; //41B6D86E
    xmm2=_mm_mul_ss(xmm2,xmm0); //41B6D871
    xmm3=xmm1; //41B6D875
    xmm3=_mm_shuffle_ps(xmm3,xmm1,0x55); //41B6D878
    xmm3=_mm_add_ss(xmm3,xmm1); //41B6D87C
    xmm3=_mm_add_ss(xmm3,xmm2); //41B6D880
    flags=test_flags(0,32);ebx=0u; //41B6D884
    flags=float_flags(xmm3,m.s(0x420EF250u),false); //41B6D886
    if(!flags.carry)goto label_41B6D850; //41B6D88D
    edx=shifted_left(edx,3u,flags); //41B6D88F
    eax=m.word(edx+edx*8+0x424b34d4); //41B6D892
    m.stack_put(esi+0x28,eax); //41B6D899
    eax=(eax+eax*2); //41B6D89C
    eax=shifted_left(eax,4u,flags); //41B6D89F
    ecx=m.stack_word(ebp+8); //41B6D8A2
    xmm1=m.s(ecx+eax+0xc); //41B6D8A5
    xmm3=m.s(ecx+eax+0x1c); //41B6D8AB
    xmm2=m.s(ecx+eax+0x2c); //41B6D8B1
    m.stack_put(esi+0x30,low(xmm1)); //41B6D8B7
    m.stack_put(esi+0x34,low(xmm3)); //41B6D8BC
    m.stack_put(esi+0x38,low(xmm2)); //41B6D8C1
    eax=m.word(edx+edx*8+0x424b34d8); //41B6D8C6
    m.stack_put(esi+0x24,eax); //41B6D8CD
    eax=(eax+eax*2); //41B6D8D0
    eax=shifted_left(eax,4u,flags); //41B6D8D3
    xmm3=m.s(ecx+eax+0xc); //41B6D8D6
    xmm4=m.s(ecx+eax+0x1c); //41B6D8DC
    xmm1=m.s(ecx+eax+0x2c); //41B6D8E2
    m.stack_put(esi+0x50,low(xmm3)); //41B6D8E8
    m.stack_put(esi+0x54,low(xmm4)); //41B6D8ED
    m.stack_put(esi+0x58,low(xmm1)); //41B6D8F2
    eax=m.stack_word(esi+0x2c); //41B6D8F7
    edi=m.word(eax+0x11c); //41B6D8FA
    m.stack_put(esi+0x90,0u); //41B6D900
    {const U left=edi,right=edi;flags=test_flags(left&right,32);} //41B6D90A
    if(flags.zero||(flags.sign!=flags.overflow))goto label_41B6D96F; //41B6D90C
    eax=m.stack_word(esi+0x2c); //41B6D90E
    ecx=m.word(eax+0x120); //41B6D911
    {const U left=ecx,right=eax;const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //41B6D917
    {const U left=edi;const U result=left-1u;const bool carry=flags.carry;flags=subtract_flags(left,1u);flags.carry=carry;edi=result;} //41B6D919
    m.stack_put(esi+0x90,0u); //41B6D91A
    flags=test_flags(0,32);ebx=0u; //41B6D924
    (void)0; //41B6D926
label_41B6D930:;
    eax=ebx; //41B6D930
    edx=m.word(ecx+0xc); //41B6D932
    edx=m.word(edx+ecx+0x38); //41B6D935
    {const U left=m.stack_word(esi+0x24),right=edx;flags=subtract_flags(left,right,0,32);} //41B6D939
    {const U source=ecx;if(flags.zero){ebx=source;}} //41B6D93C
    {const U left=m.stack_word(esi+0x28),right=edx;flags=subtract_flags(left,right,0,32);} //41B6D93F
    {const U source=eax;if(flags.zero){ebx=source;}} //41B6D942
    eax=m.stack_word(esi+0x90); //41B6D945
    {const U source=ecx;if(flags.zero){eax=source;}} //41B6D94B
    m.stack_put(esi+0x90,eax); //41B6D94E
    {const U left=eax,right=eax;flags=test_flags(left&right,32);} //41B6D954
    edx.write_masked(0xFFu,(U(!flags.zero))); //41B6D956
    {const U left=ebx,right=ebx;flags=test_flags(left&right,32);} //41B6D959
    eax.write_masked(0xFF00u,(U(!flags.zero))<<8); //41B6D95B
    {const U left=edi,right=1u;const U result=left-right;flags=subtract_flags(left,right,0,32);edi=result;} //41B6D95E
    eax.write_masked(0xFFu,(U(flags.carry))); //41B6D961
    {const U left=edx.read_masked(0xFFu),right=eax.read_masked(0xFF00u)>>8;flags=test_flags(left&right,8);} //41B6D964
    if(!flags.zero)goto label_41B6D96F; //41B6D966
    {const U left=ecx,right=0x10u;const U result=left+right;flags=add_flags(left,right,32);ecx=result;} //41B6D968
    {const U left=eax.read_masked(0xFFu),right=eax.read_masked(0xFFu);flags=test_flags(left&right,8);} //41B6D96B
    if(flags.zero)goto label_41B6D930; //41B6D96D
label_41B6D96F:;
    flags=test_flags(0,32);ecx=0u; //41B6D96F
    {const U left=m.stack_word(esi+0x90),right=1u;flags=subtract_flags(left,right,0,32);} //41B6D971
    eax=m.stack_word(ebp+0x10); //41B6D978
    eax=m.byte(eax); //41B6D97B
    m.stack_put_byte(esi+0x100,eax.read_masked(0xFFu)); //41B6D97E
    eax=0u; //41B6D984
    {const U left=eax,right=eax,borrow=U(flags.carry);const U result=left-right-borrow;flags=subtract_flags(left,right,borrow);eax=result;} //41B6D989
    m.stack_put(esi+0xe0,eax); //41B6D98B
    {const U left=ebx,right=1u;flags=subtract_flags(left,right,0,32);} //41B6D991
    {const U left=ecx,right=ecx,borrow=U(flags.carry);const U result=left-right-borrow;flags=subtract_flags(left,right,borrow);ecx=result;} //41B6D994
    m.stack_put(esi+0x88,ecx); //41B6D996
    eax=m.stack_word(esi+0x2c); //41B6D99C
    ecx=m.word(eax+0x9c); //41B6D99F
    {const U left=ecx,right=0x101u;flags=subtract_flags(left,right,0,32);} //41B6D9A5
    if(!(flags.sign!=flags.overflow))throw UnsupportedCandidateEntryStatePath("metadata count opaque successor");goto label_41B6D9DF; //41B6D9AB
label_41B6D9DF:;
    {const U left=ecx,right=ecx;flags=test_flags(left&right,32);} //41B6D9DF
    eax=m.stack_word(esi+0x4c); //41B6D9E1
    if(flags.zero||(flags.sign!=flags.overflow))goto label_41B6DC81; //41B6D9E4
    m.stack_put(esi+0x110,ecx); //41B6D9EA
    xmm1=_mm_min_ss(xmm1,xmm2); //41B6D9F0
    ecx=m.stack_word(esi+0x28); //41B6D9F4
    {const U left=m.stack_word(esi+0xe0),right=ecx;const U result=left|right;flags=test_flags(result,32);m.stack_put(esi+0xe0,result);} //41B6D9F7
    ecx=m.stack_word(esi+0x24); //41B6D9FD
    {const U left=m.stack_word(esi+0x88),right=ecx;const U result=left|right;flags=test_flags(result,32);m.stack_put(esi+0x88,result);} //41B6DA00
    eax=(eax*8+0x424b34e0); //41B6DA06
    m.stack_put(esi+0x4c,eax); //41B6DA0D
    xmm5=m.stack_f(esi+0xf0,true); //41B6DA10
    m.stack_put(esi+0xd0,low(xmm1)); //41B6DA17
    xmm5=_mm_sub_ss(xmm5,xmm1); //41B6DA1F
    xmm2=xmm7; //41B6DA23
    xmm2=_mm_shuffle_ps(xmm2,xmm7,0x55); //41B6DA26
    xmm1=m.s(0x4205A554u); //41B6DA2A
    xmm1=_mm_div_ss(xmm1,xmm5); //41B6DA32
    m.stack_put(esi+0xcc,low(xmm1)); //41B6DA36
    eax=m.stack_word(ebp+8); //41B6DA3E
    edx=(eax+0x2c); //41B6DA41
    flags=test_flags(0,32);ecx=0u; //41B6DA44
    m.stack_put(esi+0x8c,0u); //41B6DA46
    m.stack_put(esi+0x2c,0u); //41B6DA50
    m.stack_put(esi+0xd4,ebx); //41B6DA57
    goto label_41B6DA97; //41B6DA5D
label_41B6DA5F:;
    xmm3=m.s(edx-0x20); //41B6DA5F
    xmm4=m.s(edx-0x10); //41B6DA64
    xmm5=m.s(edx); //41B6DA69
    xmm5=_mm_sub_ss(xmm5,xmm0); //41B6DA6D
    xmm4=_mm_sub_ss(xmm4,xmm2); //41B6DA71
    xmm3=_mm_sub_ss(xmm3,xmm7); //41B6DA75
    m.put(edx-0x20,low(xmm3)); //41B6DA79
    m.put(edx-0x10,low(xmm4)); //41B6DA7E
    m.put(edx,low(xmm5)); //41B6DA83
label_41B6DA87:;
    {const U left=ecx;const U result=left+1u;const bool carry=flags.carry;flags=add_flags(left,1u);flags.carry=carry;ecx=result;} //41B6DA87
    {const U left=edx,right=0x30u;const U result=left+right;flags=add_flags(left,right,32);edx=result;} //41B6DA88
    {const U left=m.stack_word(esi+0x110),right=ecx;flags=subtract_flags(left,right,0,32);} //41B6DA8B
    if(flags.zero)goto label_41B6DBCE; //41B6DA91
label_41B6DA97:;
    eax=m.stack_word(esi+0xdc); //41B6DA97
    eax=m.word(eax+0x30); //41B6DA9D
    edi=m.stack_word(ebp+0xc); //41B6DAA0
    {const U left=m.word(eax+ecx*4),right=edi;flags=test_flags(left&right,32);} //41B6DAA3
    if(flags.zero)goto label_41B6DA87; //41B6DAA6
    {const U left=m.stack_byte(esi+0x100),right=0u;flags=subtract_flags(left,right,0,8);} //41B6DAA8
    if(flags.zero)goto label_41B6DA5F; //41B6DAAF
    {const U left=m.stack_word(esi+0xe0),right=ecx;flags=subtract_flags(left,right,0,32);} //41B6DAB1
    if(!flags.zero)goto label_41B6DAC0; //41B6DAB7
    eax.write_masked(0xFFu,(1u)); //41B6DAB9
    m.stack_put(esi+0x2c,eax); //41B6DABB
    goto label_41B6DA87; //41B6DABE
label_41B6DAC0:;
    {const U left=m.stack_word(esi+0x88),right=ecx;flags=subtract_flags(left,right,0,32);} //41B6DAC0
    if(!flags.zero)goto label_41B6DAD2; //41B6DAC6
    eax.write_masked(0xFFu,(1u)); //41B6DAC8
    m.stack_put(esi+0x8c,eax); //41B6DACA
    goto label_41B6DA87; //41B6DAD0
label_41B6DAD2:;
    {const U left=ecx,right=0x80u;flags=subtract_flags(left,right,0,32);} //41B6DAD2
    if(!flags.carry)goto label_41B6DD27; //41B6DAD8
    flags=test_flags(0,32);edi=0u; //41B6DADE
    eax=1u; //41B6DAE0
    edi=double_shift_left(edi,eax,ecx.read_masked(0xFFu)); //41B6DAE5
    m.stack_put(esi+0x28,ecx); //41B6DAE8
    eax=shifted_left(eax,ecx.read_masked(0xFFu),flags); //41B6DAEB
    m.stack_put(esi+0x28,shifted_right(m.stack_word(esi+0x28),6u,flags,32)); //41B6DAED
    {const U left=ecx.read_masked(0xFFu),right=0x20u;flags=test_flags(left&right,8);} //41B6DAF1
    {const U source=eax;if(!flags.zero){edi=source;}} //41B6DAF4
    m.stack_put(esi+0x24,edi); //41B6DAF7
    edi=0u; //41B6DAFA
    {const U source=edi;if(!flags.zero){eax=source;}} //41B6DAFF
    m.stack_put(esi+0xd8,eax); //41B6DB02
    edi=m.stack_word(esi+0x24); //41B6DB08
    eax=m.stack_word(esi+0x4c); //41B6DB0B
    ebx=m.stack_word(esi+0x28); //41B6DB0E
    {const U left=edi,right=m.word(eax+ebx*8+4);const U result=left&right;flags=test_flags(result,32);edi=result;} //41B6DB11
    m.stack_put(esi+0x24,edi); //41B6DB15
    edi=m.stack_word(esi+0x4c); //41B6DB18
    eax=m.stack_word(esi+0xd8); //41B6DB1B
    ebx=m.stack_word(esi+0x28); //41B6DB21
    {const U left=eax,right=m.word(edi+ebx*8);const U result=left&right;flags=test_flags(result,32);eax=result;} //41B6DB24
    {const U left=eax,right=m.stack_word(esi+0x24);const U result=left|right;flags=test_flags(result,32);eax=result;} //41B6DB27
    ebx=m.stack_word(esi+0xd4); //41B6DB2A
    if(flags.zero)goto label_41B6DA5F; //41B6DB30
    xmm1=xmm7; //41B6DB36
    xmm4=m.stack_s(esi+0xd0); //41B6DB39
    xmm3=m.stack_f(esi+0xf0,true); //41B6DB41
    flags=float_flags(xmm4,xmm3,false); //41B6DB48
    xmm6=m.s(edx); //41B6DB4B
    xmm7=xmm6; //41B6DB4F
    xmm7=_mm_sub_ss(xmm7,xmm0); //41B6DB52
    if(!flags.zero)goto label_41B6DB71; //41B6DB56
    xmm7=_mm_sub_ss(xmm7,xmm3); //41B6DB58
    xmm4=_mm_xor_ps(xmm4,xmm4); //41B6DB5C
    xmm4=_mm_cmple_ss(xmm4,xmm7); //41B6DB5F
    xmm3=m.s(0x4205A554u); //41B6DB64
    xmm4=_mm_and_ps(xmm4,xmm3); //41B6DB6C
    goto label_41B6DB90; //41B6DB6F
label_41B6DB71:;
    xmm7=_mm_sub_ss(xmm7,xmm4); //41B6DB71
    xmm7=_mm_mul_ss(xmm7,m.stack_s(esi+0xcc)); //41B6DB75
    xmm7=_mm_max_ss(xmm7,m.s(0x4205A5C4u)); //41B6DB7D
    xmm7=_mm_min_ss(xmm7,m.s(0x4205A554u)); //41B6DB85
    xmm4=xmm7; //41B6DB8D
label_41B6DB90:;
    xmm7=m.s(edx-0x20); //41B6DB90
    xmm3=m.s(edx-0x10); //41B6DB95
    xmm5=xmm4; //41B6DB9A
    xmm5=_mm_mul_ss(xmm5,xmm2); //41B6DB9D
    xmm3=_mm_sub_ss(xmm3,xmm5); //41B6DBA1
    xmm5=xmm4; //41B6DBA5
    xmm4=_mm_mul_ss(xmm4,xmm1); //41B6DBA8
    xmm7=_mm_sub_ss(xmm7,xmm4); //41B6DBAC
    xmm5=_mm_mul_ss(xmm5,xmm0); //41B6DBB0
    xmm6=_mm_sub_ss(xmm6,xmm5); //41B6DBB4
    m.put(edx-0x20,low(xmm7)); //41B6DBB8
    m.put(edx-0x10,low(xmm3)); //41B6DBBD
    m.put(edx,low(xmm6)); //41B6DBC2
    xmm7=xmm1; //41B6DBC6
    goto label_41B6DA87; //41B6DBC9
label_41B6DBCE:;
    {const U left=m.stack_byte(esi+0x2c),right=1u;flags=test_flags(left&right,8);} //41B6DBCE
    if(flags.zero)goto label_41B6DC29; //41B6DBD2
    edx=m.stack_word(esi+0x90); //41B6DBD4
    eax=m.word(edx+0xc); //41B6DBDA
    ecx=m.word(edx+eax); //41B6DBDD
    edx=m.word(edx+eax+0x1c); //41B6DBE0
    eax=extras.instruction_operand_word(0x41B6DBE5u); //41B6DBE4
    (void)0; //41B6DBE9
    (void)0; //41B6DBEE
    (void)0; //41B6DBF1
    (void)0; //41B6DBF6
    (void)0; // actual count0 preserves register and flags without acquiring it //41B6DBF9
    (void)0; //41B6DBFC
    (void)0; //41B6DBFF
    (void)0; //41B6DC04
    (void)0; //41B6DC05
    (void)0; //41B6DC06
    m.stack_put(esi+0x40,eax); //41B6DC07
    eax=m.stack_word(esi+0x40); //41B6DC0A
    m.stack_put(esi+0x138,0xffffffffu); //41B6DC0D
    edi=(esi+0x30); //41B6DC17
    abi.push_word(m.stack_word(ebp+8)); //41B6DC1A
    abi.push_word(edi); //41B6DC1D
    abi.push_word(m.stack_word(esi+0xe0)); //41B6DC1E
    {const U captured_target=eax.read();(void)captured_target;const auto child=abi.begin_call(0x41B6DC24u,2);client_adjustment_native(child,origin,abi,common,bank);} //41B6DC24
    {const U left=esp,right=0xcu;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //41B6DC26
label_41B6DC29:;
    {const U left=m.stack_byte(esi+0x8c),right=1u;flags=test_flags(left&right,8);} //41B6DC29
    if(flags.zero)goto label_41B6DC81; //41B6DC30
    eax=m.word(ebx+0xc); //41B6DC32
    ecx=m.word(ebx+eax); //41B6DC35
    edx=m.word(ebx+eax+0x1c); //41B6DC38
    eax=extras.instruction_operand_word(0x41B6DC3Du); //41B6DC3C
    (void)0; //41B6DC41
    (void)0; //41B6DC44
    (void)0; //41B6DC49
    (void)0; // actual count0 preserves register and flags without acquiring it //41B6DC4E
    (void)0; //41B6DC51
    (void)0; //41B6DC56
    (void)0; //41B6DC5B
    (void)0; //41B6DC5C
    (void)0; //41B6DC5D
    (void)0; //41B6DC5E
    m.stack_put(esi+0x40,eax); //41B6DC5F
    eax=m.stack_word(esi+0x40); //41B6DC62
    m.stack_put(esi+0x138,0xffffffffu); //41B6DC65
    edi=(esi+0x50); //41B6DC6F
    abi.push_word(m.stack_word(ebp+8)); //41B6DC72
    abi.push_word(edi); //41B6DC75
    abi.push_word(m.stack_word(esi+0x88)); //41B6DC76
    {const U captured_target=eax.read();(void)captured_target;const auto child=abi.begin_call(0x41B6DC7Cu,2);client_adjustment_native(child,origin,abi,common,bank);} //41B6DC7C
    {const U left=esp,right=0xcu;const U result=left+right;flags=add_flags(left,right,32);esp=result;} //41B6DC7E
label_41B6DC81:;
    ebx.write_masked(0xFFu,(1u)); //41B6DC81
    goto label_41B6D850; //41B6DC83
label_41B6DD27:;
    m.stack_put(esi+0x138,0xffffffffu); //41B6DD27
    {const auto child=abi.begin_call(0x41B6DD31u,5);index_failure_native(child,abi,extras);} //41B6DD31
}
} // namespace fc
