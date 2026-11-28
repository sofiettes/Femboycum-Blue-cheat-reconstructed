#include "fc/candidate_worker_final_native.hpp"
#include "fc/candidate_stack_probe_native.hpp"
#include "fc/candidate_context_history_native.hpp"
#include "fc/candidate_context_lookup_native.hpp"
#include "fc/candidate_primitive_bank_native.hpp"
#include <array>
#include <bit>
#include <cstring>
#include <emmintrin.h>

namespace fc {
namespace {
using U=std::uint32_t;using F=__m128;using Abi=CandidateNativeAbiState;
using Register=CandidateNativeRegister;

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
    std::span<const std::uint8_t> bytes(U a,U n,bool stack){auto view=stack?abi_.read_stack_bytes(a,n):storage.read_bytes(a,n);if(view.size()!=n)throw UnsupportedCandidateWorkerFinalPath("native generator read extent");return view;}
    void write(U a,std::span<const std::uint8_t> value,bool stack){if(stack)abi_.write_stack_bytes(a,value);else storage.write_bytes(a,value);}
    U integer(U a,U n,bool stack){const auto v=bytes(a,n,stack);U x{};for(U i=0;i<n;++i)x|=U(v[i])<<(i*8u);return x;}
    void integer_put(U a,U x,U n,bool stack){std::array<std::uint8_t,4> b{};for(U i=0;i<n;++i)b[i]=static_cast<std::uint8_t>(x>>(i*8u));write(a,std::span(b).first(n),stack);}
    F pair_load(U a,bool stack){const auto v=bytes(a,8,stack);std::uint64_t x;std::memcpy(&x,v.data(),8);return pair(x);}
    F vector_load(U a,bool aligned,bool stack){if(aligned&&(a&15u))throw UnsupportedCandidateWorkerFinalPath("unaligned native vector load");const auto v=bytes(a,16,stack);F x;std::memcpy(&x,v.data(),16);return x;}
    void pair_put(U a,std::uint64_t x,bool stack){const auto b=std::bit_cast<std::array<std::uint8_t,8>>(x);write(a,b,stack);}
    void vector_put(U a,F x,bool aligned,bool stack){if(aligned&&(a&15u))throw UnsupportedCandidateWorkerFinalPath("unaligned native vector store");const auto b=std::bit_cast<std::array<std::uint8_t,16>>(x);write(a,b,stack);}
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

} // namespace
void prepare_candidate_worker_final_with_abi_ordinary(
    const CandidateNativeCallBoundary& call,Abi& abi,
    CandidateEntryCollectionEffects& common,CandidateWorkerFinalNativeComponents& components,
    WrapperInstructionOperands& operands) {
    (void)abi.primitive_context(call);Memory m(abi);
    if(abi.reg(Register::Esp).read()!=call.entry_esp)
        throw UnsupportedCandidateWorkerFinalPath("native final-preparation ESP differs from its issued CALL");

    auto& eax=abi.reg(Register::Eax);
    auto& ebx=abi.reg(Register::Ebx);
    auto& ecx=abi.reg(Register::Ecx);
    auto& edx=abi.reg(Register::Edx);
    auto& esi=abi.reg(Register::Esi);
    auto& edi=abi.reg(Register::Edi);
    auto& ebp=abi.reg(Register::Ebp);
    auto& esp=abi.reg(Register::Esp);
    U parent_origin{},returned32{};F xmm0{},xmm1{},xmm2{};Flags flags{};
    abi.push_word(ebp.read()); // 41478530
    ebp=esp; // 41478531
    abi.push_word(ebx.read()); // 41478533
    abi.push_word(edi.read()); // 41478534
    abi.push_word(esi.read()); // 41478535
    {const U left=esp.read(),right=U(0xfffffff0);const U result=left&right;flags=test_flags(result,32);esp=result;} // 41478536
    eax=U(0x18f0); // 41478539
    {const auto child=abi.begin_call(0x4147853Eu,5);candidate_stack_probe_with_abi_ordinary(child,abi);} // 4147853E
    esi=esp; // 41478543
    m.stack_put(esi+0x18d8,ebp.read());parent_origin=esi.read(); // 41478545
    edi=ecx; // 4147854B
    m.stack_put(esi+0x18dc,esp.read()); // 4147854D
    m.stack_put(esi+0x18e8,U(0xffffffff)); // 41478553
    eax=(esi+0x18e0); // 4147855D
    m.stack_put(esi+0x18e4,U(0x4149bfd0)); // 41478563
    ecx=abi.exception_chain_head(); // 4147856D
    m.stack_put(esi+0x18e0,ecx.read()); // 41478574
    abi.define_exception_chain_head(eax.read()); // 4147857A
    {const auto child=abi.begin_call(0x41478580u,5);candidate_history_suppressed_with_abi_ordinary(child,abi,components.calls);} // 41478580
    flags=test_flags(eax.read_masked(0xFFu)&eax.read_masked(0xFFu),8); // 41478585
    if(!flags.zero)goto label_41478EAD; // 41478587
    eax=m.word(0x424b004c); // 4147858D
    m.stack_put(esi+8,eax.read()); // 41478592
    ebx=m.word(edi+0x4c); // 41478595
    eax=ebx; // 41478598
    flags=sub_flags(ebx.read(),U(0x41),32); // 4147859A
    if(!(flags.carry))throw UnsupportedCandidateWorkerFinalPath("native final-preparation selected cold/index boundary"); // 4147859D
    abi.push_word(eax.read()); // 414785C6
    {const auto child=abi.begin_call(0x414785C7u,5);candidate_context_with_abi_ordinary(child,abi);} // 414785C7
    {const U left=esp.read(),right=U(4);const U result=left+right;flags=add_flags(left,right,32);esp=result;} // 414785CC
    flags=test_flags(eax.read()&eax.read(),32); // 414785CF
    if(flags.zero)goto label_41478EAD; // 414785D1
    ecx=ebx.read()*U(0x10940); // 414785D7
    edx=m.word(0x424b1c74); // 414785DD
    {const U left=edx.read(),right=m.word(0x424f4b7c);const U result=left+right;flags=add_flags(left,right,32);edx=result;} // 414785E3
    ebx=m.stack_word(esi+8); // 414785E9
    ecx=m.word(ebx+ecx+0x10930); // 414785EC
    flags=sub_flags(edx.read(),ecx.read(),32); // 414785F3
    {const U source=ecx.read();if(flags.zero||(flags.sign!=flags.overflow)){edx=source;}} // 414785F5
    {const U left=edx.read(),right=m.word(eax+0x4c);const U result=left-right;flags=sub_flags(left,right,32);edx=result;} // 414785F8
    abi.push_word(m.word(edi+0x4c)); // 414785FB
    abi.push_word(edx.read()); // 414785FE
    m.stack_put(esi+8,eax.read()); // 414785FF
    {const auto child=abi.begin_call(0x41478602u,5);adjust_candidate_history_index_with_abi_baseline_ordinary(child,abi,common,components.index,operands);} // 41478602
    ecx=m.stack_word(esi+8); // 41478607
    {const U left=esp.read(),right=U(8);const U result=left+right;flags=add_flags(left,right,32);esp=result;} // 4147860A
    flags=sub_flags(eax.read(),U(-1),32); // 4147860D
    if(flags.sign!=flags.overflow)goto label_41478EAD; // 41478610
    abi.push_word(eax.read()); // 41478616
    ebx=ecx; // 41478617
    {const auto child=abi.begin_call(0x41478619u,5);find_candidate_history_with_abi_baseline_ordinary(child,abi,common,components.lookup,components.generator,operands);} // 41478619
    {const U left=ebx.read(),right=U(0xf04);const U result=left+right;flags=add_flags(left,right,32);ebx=result;} // 4147861E
    flags=test_flags(eax.read()&eax.read(),32); // 41478624
    {const U source=eax.read();if(!flags.zero){ebx=source;}} // 41478626
    xmm0=_mm_xor_ps(xmm0,xmm0); // 41478629
    m.stack_putf(esi+0xa0,xmm0,true); // 4147862C
    m.stack_put(esi+0xb0,U(0)); // 41478633
    xmm0=m.s(ebx+0x24); // 4147863D
    m.stack_put(esi+0xa8,low(xmm0)); // 41478642
    eax=m.word(edi+4); // 4147864A
    xmm0=m.s(eax+0x68); // 4147864D
    m.stack_put(esi+0xc8,low(xmm0)); // 41478652
    xmm0=m.s(ebx+0x2c); // 4147865A
    m.stack_put(esi+0xc4,low(xmm0)); // 4147865F
    edx=m.word(edi); // 41478667
    eax=m.word(0x42518540); // 41478669
    ecx=components.data.tls_array_word_for_fs2c_load(0x4147866Eu); // 4147866E
    eax=m.word(ecx+eax*4); // 41478675
    ecx=m.word(0x42500674); // 41478678
    flags=sub_flags(ecx.read(),m.word(eax+8),32); // 4147867E
    m.stack_put(esi+4,edi.read()); // 41478684
    if(!(!(!flags.zero&&(flags.sign==flags.overflow))))throw UnsupportedCandidateWorkerFinalPath("native final-preparation selected cold/index boundary"); // 41478687
    eax=m.word(0x42500650); // 4147868D
    xmm0=m.s(eax+edx+8); // 41478692
    eax=m.stack_word(ebp+8); // 41478698
    m.stack_put(esi+0xcc,low(xmm0)); // 4147869B
    xmm0=_mm_xor_ps(xmm0,xmm0); // 414786A3
    xmm0=_mm_cvtsi32_ss(xmm0,si(eax.read())); // 414786A6
    eax=m.byte(ebx); // 414786AA
    m.stack_put_byte(esi+0xa0,eax.read_masked(0xFFu)); // 414786AD
    eax=m.word(0x4223ca04); // 414786B3
    xmm0=_mm_mul_ss(xmm0,m.s(eax+0x20)); // 414786B8
    m.stack_put(esi+0xc,low(xmm0)); // 414786BD
    m.stack_put(esi+0xa4,low(xmm0)); // 414786C2
    eax=m.word(edi+4); // 414786CA
    xmm0=m.s(eax); // 414786CD
    m.stack_put(esi+0xb4,low(xmm0)); // 414786D1
    xmm0=m.s(eax+4); // 414786D9
    m.stack_put(esi+0xb8,low(xmm0)); // 414786DE
    xmm0=m.s(eax+8); // 414786E6
    m.stack_put(esi+0xbc,low(xmm0)); // 414786EB
    xmm0=m.s(eax+0x38); // 414786F3
    m.stack_put(esi+0xc0,low(xmm0)); // 414786F8
    ecx=m.word(0x424b004c); // 41478700
    m.stack_put(esi+0x18e8,U(0xffffffff)); // 41478706
    {const auto child=abi.begin_call(0x41478710u,5);candidate_population_fast_gate_with_abi_ordinary(child,abi,components.calls);} // 41478710
    flags=test_flags(eax.read_masked(0xFFu)&eax.read_masked(0xFFu),8); // 41478715
    if(flags.zero)goto label_41478764; // 41478717
    edx=m.stack_word(esi+8); // 41478719
    flags=sub_flags(m.word(edx+0xb0),U(0),32); // 4147871C
    if(flags.zero)goto label_4147878A; // 41478723
    eax=m.word(edx+0xa4); // 41478725
    ecx=m.word(edx+0xa8); // 4147872B
    {const U left=ecx.read();const bool carry=flags.carry;flags=sub_flags(left,1,32);flags.carry=carry;ecx=left-1u;} // 41478731
    {const U left=ecx.read(),right=m.word(edx+0xac);const U result=left&right;flags=test_flags(result,32);ecx=result;} // 41478732
    eax=m.word(eax+ecx*4); // 41478738
    xmm1=m.s(eax+0x90); // 4147873B
    xmm0=m.s(ebx+0x20); // 41478743
    flags=float_flags(xmm1,xmm0); // 41478748
    if(flags.zero)goto label_4147878A; // 4147874B
    xmm1=m.s(ebx+0x1c); // 4147874D
    m.stack_put(esi+0xb0,low(xmm1)); // 41478752
    xmm0=_mm_add_ss(xmm0,m.s(ebx+0xc)); // 4147875A
    edi=m.stack_word(esi+4); // 4147875F
    goto label_414787B3; // 41478762
label_41478764:;
    eax=m.word(edi+4); // 41478764
    xmm1=m.s(eax+0x38); // 41478767
    xmm0=m.s(ebx+0x20); // 4147876C
    flags=float_flags(xmm1,xmm0); // 41478771
    if(flags.zero)goto label_414787A1; // 41478774
    xmm1=m.stack_s(esi+0xc); // 41478776
    m.stack_put(esi+0xb0,low(xmm1)); // 4147877B
    xmm0=_mm_add_ss(xmm0,m.s(ebx+0xc)); // 41478783
    goto label_414787B3; // 41478788
label_4147878A:;
    xmm0=m.s(ebx+0x30); // 4147878A
    m.stack_put(esi+0xb0,low(xmm0)); // 4147878F
    xmm0=m.s(ebx+0x34); // 41478797
    edi=m.stack_word(esi+4); // 4147879C
    goto label_414787B3; // 4147879F
label_414787A1:;
    xmm0=m.s(ebx+0x30); // 414787A1
    m.stack_put(esi+0xb0,low(xmm0)); // 414787A6
    xmm0=m.s(ebx+0x34); // 414787AE
label_414787B3:;
    m.stack_put(esi+0xac,low(xmm0)); // 414787B3
    ebx=m.word(edi); // 414787BB
    eax=m.word(0x42518540); // 414787BD
    ecx=components.data.tls_array_word_for_fs2c_load(0x414787C2u); // 414787C2
    eax=m.word(ecx+eax*4); // 414787C9
    ecx=m.word(0x424b03a8); // 414787CC
    flags=sub_flags(ecx.read(),m.word(eax+8),32); // 414787D2
    if(!(!(!flags.zero&&(flags.sign==flags.overflow))))throw UnsupportedCandidateWorkerFinalPath("native final-preparation selected cold/index boundary"); // 414787D8
    eax=m.word(0x424f4ae8); // 414787DE
    flags=test_flags(eax.read()&eax.read(),32); // 414787E3
    if(!flags.zero)goto label_41478C29; // 414787E5
    m.stack_put(esi+0xd4,U(0x57013d07)); // 414787EB
    m.stack_put(esi+0xd0,U(0x28ea046a)); // 414787F5
    eax=m.stack_word(esi+0xd0); // 414787FF
    ecx=m.stack_word(esi+0xd4); // 41478805
    m.stack_put(esi+0x74,ecx.read()); // 4147880B
    m.stack_put(esi+0x70,eax.read()); // 4147880E
    m.stack_put(esi+0xd4,U(0x6ad0cfd)); // 41478811
    m.stack_put(esi+0xd0,U(0x287c29ed)); // 4147881B
    eax=m.stack_word(esi+0xd0); // 41478825
    ecx=m.stack_word(esi+0xd4); // 4147882B
    m.stack_put(esi+0x7c,ecx.read()); // 41478831
    m.stack_put(esi+0x78,eax.read()); // 41478834
    m.stack_put(esi+0xd4,U(0x680fab6c)); // 41478837
    m.stack_put(esi+0xd0,U(0x710512e7)); // 41478841
    eax=m.stack_word(esi+0xd0); // 4147884B
    ecx=m.stack_word(esi+0xd4); // 41478851
    m.stack_put(esi+0x84,ecx.read()); // 41478857
    m.stack_put(esi+0x80,eax.read()); // 4147885D
    m.stack_put(esi+0xd4,U(0xde62c9cd)); // 41478863
    m.stack_put(esi+0xd0,U(0x70d25146)); // 4147886D
    eax=m.stack_word(esi+0xd0); // 41478877
    ecx=m.stack_word(esi+0xd4); // 4147887D
    m.stack_put(esi+0x8c,ecx.read()); // 41478883
    m.stack_put(esi+0x88,eax.read()); // 41478889
    m.stack_put(esi+0xd4,U(0x23695a6e)); // 4147888F
    m.stack_put(esi+0xd0,U(0x64825b07)); // 41478899
    eax=m.stack_word(esi+0xd0); // 414788A3
    ecx=m.stack_word(esi+0xd4); // 414788A9
    m.stack_put(esi+0xd4,ecx.read()); // 414788AF
    m.stack_put(esi+0xd0,eax.read()); // 414788B5
    m.stack_put(esi+0x24,U(0x6fca658f)); // 414788BB
    m.stack_put(esi+0x20,U(0x671b4784)); // 414788C2
    eax=m.stack_word(esi+0x20); // 414788C9
    ecx=m.stack_word(esi+0x24); // 414788CC
    m.stack_put(esi+0xdc,ecx.read()); // 414788CF
    m.stack_put(esi+0xd8,eax.read()); // 414788D5
    m.stack_put(esi+0x24,U(0x680fab6c)); // 414788DB
    m.stack_put(esi+0x20,U(0x71051289)); // 414788E2
    eax=m.stack_word(esi+0x20); // 414788E9
    ecx=m.stack_word(esi+0x24); // 414788EC
    m.stack_put(esi+0xe4,ecx.read()); // 414788EF
    m.stack_put(esi+0xe0,eax.read()); // 414788F5
    m.stack_put(esi+0x24,U(0xde62c9cd)); // 414788FB
    m.stack_put(esi+0x20,U(0x70d25146)); // 41478902
    eax=m.stack_word(esi+0x20); // 41478909
    ecx=m.stack_word(esi+0x24); // 4147890C
    m.stack_put(esi+0xec,ecx.read()); // 4147890F
    m.stack_put(esi+0xe8,eax.read()); // 41478915
    eax=(esi+0xd0); // 4147891B
    m.stack_put(esi+0x20,eax.read()); // 41478921
    m.stack_put(esi+0x24,U(0)); // 41478924
    ecx=m.stack_word(esi+0x20); // 4147892B
    edx=m.stack_word(esi+0x24); // 4147892E
    xmm0=m.stack_f(esi+0x70,true); // 41478931
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); // 41478935
    m.stack_putf(esi+0x70,xmm0,true); // 41478938
    xmm0=m.stack_f(esi+0x80,true); // 4147893C
    xmm0=_mm_xor_ps(xmm0,m.f(ecx+0x10)); // 41478943
    m.stack_putf(esi+0x80,xmm0,true); // 41478947
    m.stack_put(esi+0xd4,U(0x620c290f)); // 4147894E
    m.stack_put(esi+0xd0,U(0x26dd0f43)); // 41478958
    ecx=m.stack_word(esi+0xd0); // 41478962
    edx=m.stack_word(esi+0xd4); // 41478968
    m.stack_put(esi+0x24,edx.read()); // 4147896E
    m.stack_put(esi+0x20,ecx.read()); // 41478971
    m.stack_put(esi+0xd4,U(0x8a40cfb)); // 41478974
    m.stack_put(esi+0xd0,U(0x6762eea)); // 4147897E
    ecx=m.stack_word(esi+0xd0); // 41478988
    edx=m.stack_word(esi+0xd4); // 4147898E
    m.stack_put(esi+0x2c,edx.read()); // 41478994
    m.stack_put(esi+0x28,ecx.read()); // 41478997
    m.stack_put(esi+0xd4,U(0x680fab6c)); // 4147899A
    m.stack_put(esi+0xd0,U(0x71051289)); // 414789A4
    ecx=m.stack_word(esi+0xd0); // 414789AE
    edx=m.stack_word(esi+0xd4); // 414789B4
    m.stack_put(esi+0x34,edx.read()); // 414789BA
    m.stack_put(esi+0x30,ecx.read()); // 414789BD
    m.stack_put(esi+0xd4,U(0xde62c9cd)); // 414789C0
    m.stack_put(esi+0xd0,U(0x70d25146)); // 414789CA
    ecx=m.stack_word(esi+0xd0); // 414789D4
    edx=m.stack_word(esi+0xd4); // 414789DA
    m.stack_put(esi+0x3c,edx.read()); // 414789E0
    m.stack_put(esi+0x38,ecx.read()); // 414789E3
    m.stack_put(esi+0xd4,U(0x23695a6e)); // 414789E6
    m.stack_put(esi+0xd0,U(0x64825b07)); // 414789F0
    ecx=m.stack_word(esi+0xd0); // 414789FA
    edx=m.stack_word(esi+0xd4); // 41478A00
    m.stack_put(esi+0xd4,edx.read()); // 41478A06
    m.stack_put(esi+0xd0,ecx.read()); // 41478A0C
    m.stack_put(esi+0x14,U(0x6fca658f)); // 41478A12
    m.stack_put(esi+0x10,U(0x671b4784)); // 41478A19
    ecx=m.stack_word(esi+0x10); // 41478A20
    edx=m.stack_word(esi+0x14); // 41478A23
    m.stack_put(esi+0xdc,edx.read()); // 41478A26
    m.stack_put(esi+0xd8,ecx.read()); // 41478A2C
    m.stack_put(esi+0x14,U(0x680fab6c)); // 41478A32
    m.stack_put(esi+0x10,U(0x71051289)); // 41478A39
    ecx=m.stack_word(esi+0x10); // 41478A40
    edx=m.stack_word(esi+0x14); // 41478A43
    m.stack_put(esi+0xe4,edx.read()); // 41478A46
    m.stack_put(esi+0xe0,ecx.read()); // 41478A4C
    m.stack_put(esi+0x14,U(0xde62c9cd)); // 41478A52
    m.stack_put(esi+0x10,U(0x70d25146)); // 41478A59
    ecx=m.stack_word(esi+0x10); // 41478A60
    edx=m.stack_word(esi+0x14); // 41478A63
    m.stack_put(esi+0xec,edx.read()); // 41478A66
    m.stack_put(esi+0xe8,ecx.read()); // 41478A6C
    m.stack_put(esi+0x10,eax.read()); // 41478A72
    m.stack_put(esi+0x14,U(0)); // 41478A75
    ecx=m.stack_word(esi+0x10); // 41478A7C
    edx=m.stack_word(esi+0x14); // 41478A7F
    xmm0=m.stack_f(esi+0x20,true); // 41478A82
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); // 41478A86
    m.stack_putf(esi+0x20,xmm0,true); // 41478A89
    xmm0=m.stack_f(esi+0x30,true); // 41478A8D
    xmm0=_mm_xor_ps(xmm0,m.f(ecx+0x10)); // 41478A91
    m.stack_putf(esi+0x30,xmm0,true); // 41478A95
    m.stack_put(esi+0xd4,U(0x4a0d2f1a)); // 41478A99
    m.stack_put(esi+0xd0,U(0x37f2046a)); // 41478AA3
    ecx=m.stack_word(esi+0xd0); // 41478AAD
    edx=m.stack_word(esi+0xd4); // 41478AB3
    m.stack_put(esi+0x14,edx.read()); // 41478AB9
    m.stack_put(esi+0x10,ecx.read()); // 41478ABC
    m.stack_put(esi+0xd4,U(0x6fca658f)); // 41478ABF
    m.stack_put(esi+0xd0,U(0x157f0feb)); // 41478AC9
    ecx=m.stack_word(esi+0xd0); // 41478AD3
    edx=m.stack_word(esi+0xd4); // 41478AD9
    m.stack_put(esi+0x1c,edx.read()); // 41478ADF
    m.stack_put(esi+0x18,ecx.read()); // 41478AE2
    m.stack_put(esi+0xd4,U(0x23695a6e)); // 41478AE5
    m.stack_put(esi+0xd0,U(0x64825b07)); // 41478AEF
    ecx=m.stack_word(esi+0xd0); // 41478AF9
    edx=m.stack_word(esi+0xd4); // 41478AFF
    m.stack_put(esi+0xd4,edx.read()); // 41478B05
    m.stack_put(esi+0xd0,ecx.read()); // 41478B0B
    m.stack_put(esi+0x54,U(0x6fca658f)); // 41478B11
    m.stack_put(esi+0x50,U(0x671b4784)); // 41478B18
    ecx=m.stack_word(esi+0x50); // 41478B1F
    edx=m.stack_word(esi+0x54); // 41478B22
    m.stack_put(esi+0xdc,edx.read()); // 41478B25
    m.stack_put(esi+0xd8,ecx.read()); // 41478B2B
    m.stack_put(esi+0x50,eax.read()); // 41478B31
    m.stack_put(esi+0x54,U(0)); // 41478B34
    ecx=m.stack_word(esi+0x50); // 41478B3B
    edx=m.stack_word(esi+0x54); // 41478B3E
    xmm0=m.stack_f(esi+0x10,true); // 41478B41
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); // 41478B45
    m.stack_putf(esi+0x10,xmm0,true); // 41478B48
    m.stack_put(esi+0xd4,U(0x504c7a1d)); // 41478B4C
    m.stack_put(esi+0xd0,U(0x41a22822)); // 41478B56
    ecx=m.stack_word(esi+0xd0); // 41478B60
    edx=m.stack_word(esi+0xd4); // 41478B66
    m.stack_put(esi+0x54,edx.read()); // 41478B6C
    m.stack_put(esi+0x50,ecx.read()); // 41478B6F
    m.stack_put(esi+0xd4,U(0x6fca6fbf)); // 41478B72
    m.stack_put(esi+0xd0,U(0x47682ea4)); // 41478B7C
    ecx=m.stack_word(esi+0xd0); // 41478B86
    edx=m.stack_word(esi+0xd4); // 41478B8C
    m.stack_put(esi+0x5c,edx.read()); // 41478B92
    m.stack_put(esi+0x58,ecx.read()); // 41478B95
    m.stack_put(esi+0xd4,U(0x23695a6e)); // 41478B98
    m.stack_put(esi+0xd0,U(0x64825b07)); // 41478BA2
    ecx=m.stack_word(esi+0xd0); // 41478BAC
    edx=m.stack_word(esi+0xd4); // 41478BB2
    m.stack_put(esi+0xd4,edx.read()); // 41478BB8
    m.stack_put(esi+0xd0,ecx.read()); // 41478BBE
    m.stack_put(esi+0x44,U(0x6fca658f)); // 41478BC4
    m.stack_put(esi+0x40,U(0x671b4784)); // 41478BCB
    ecx=m.stack_word(esi+0x40); // 41478BD2
    edx=m.stack_word(esi+0x44); // 41478BD5
    m.stack_put(esi+0xdc,edx.read()); // 41478BD8
    m.stack_put(esi+0xd8,ecx.read()); // 41478BDE
    m.stack_put(esi+0x40,eax.read()); // 41478BE4
    m.stack_put(esi+0x44,U(0)); // 41478BE7
    eax=m.stack_word(esi+0x40); // 41478BEE
    ecx=m.stack_word(esi+0x44); // 41478BF1
    xmm0=m.stack_f(esi+0x50,true); // 41478BF4
    xmm0=_mm_xor_ps(xmm0,m.f(eax)); // 41478BF8
    m.stack_putf(esi+0x50,xmm0,true); // 41478BFB
    m.stack_put(esi+0x18e8,U(0xffffffff)); // 41478BFF
    eax=(esi+0x70); // 41478C09
    ecx=(esi+0x20); // 41478C0C
    edx=(esi+0x10); // 41478C0F
    edi=(esi+0x50); // 41478C12
    abi.push_word(eax.read()); // 41478C15
    abi.push_word(ecx.read()); // 41478C16
    abi.push_word(edx.read()); // 41478C17
    abi.push_word(edi.read()); // 41478C18
    {const auto child=abi.begin_call(0x41478C19u,5);try{components.calls.format_41bc0660(CandidateNativePrimitiveEntry(child,abi));abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} // 41478C19
    edi=m.stack_word(esi+4); // 41478C1E
    {const U left=esp.read(),right=U(0x10);const U result=left+right;flags=add_flags(left,right,32);esp=result;} // 41478C21
    eax=m.word(0x424f4ae8); // 41478C24
label_41478C29:;
    eax=m.word(eax+ebx); // 41478C29
    m.stack_put(esi+0x48,U(0x1800)); // 41478C2C
    flags=test_flags(eax.read()&eax.read(),32); // 41478C33
    if(flags.zero)goto label_41478C59; // 41478C35
    eax=m.word(eax); // 41478C37
    flags=test_flags(eax.read()&eax.read(),32); // 41478C39
    if(flags.zero)goto label_41478C59; // 41478C3B
    eax=m.word(eax+0x9c); // 41478C3D
    flags=sub_flags(eax.read(),U(0x80),32); // 41478C43
    ecx=U(0x80); // 41478C48
    {const U source=eax.read();if(flags.sign!=flags.overflow){ecx=source;}} // 41478C4D
    ecx=shift(ecx.read(),U(4),32,true,false,flags); // 41478C50
    eax=(ecx+ecx*2); // 41478C53
    m.stack_put(esi+0x48,eax.read()); // 41478C56
label_41478C59:;
    eax=m.word(edi+0x4c); // 41478C59
    m.stack_put(esi+0x18e8,U(0xffffffff)); // 41478C5C
    flags=sub_flags(eax.read(),U(0x41),32); // 41478C66
    if(!(flags.carry))throw UnsupportedCandidateWorkerFinalPath("native final-preparation selected cold/index boundary"); // 41478C69
    eax=(eax+eax*8); // 41478C82
    ebx=(eax*8+0x424b34f0); // 41478C85
    ecx=m.word(edi); // 41478C8C
    {const auto child=abi.begin_call(0x41478C8Eu,5);returned32=point_scale_fstp32_with_abi_ordinary(child,abi,components.data);} // 41478C8E
    m.stack_put(esi+0x9c,returned32); // 41478C93
    xmm0=m.stack_s(esi+0x9c); // 41478C99
    m.stack_put(esi+0x6c,low(xmm0)); // 41478CA1
    eax=m.stack_word(esi+4); // 41478CA6
    ecx=m.word(eax+4); // 41478CA9
    eax=m.word(ecx+8); // 41478CAC
    m.stack_put(esi+0x78,eax.read()); // 41478CAF
    xmm0=m.p(ecx); // 41478CB2
    m.stack_put64(esi+0x70,low64(xmm0)); // 41478CB6
    eax=m.stack_word(esi+4); // 41478CBB
    {const U left=eax.read(),right=U(0x13c);const U result=left+right;flags=add_flags(left,right,32);eax=result;} // 41478CBE
    m.stack_put(esi+8,eax.read()); // 41478CC3
    xmm0=m.s(ecx+0x68); // 41478CC6
    m.stack_put(esi+0xc8,low(xmm0)); // 41478CCB
    abi.push_word(U(0)); // 41478CD3
    eax=m.stack_word(esi+4); // 41478CD5
    abi.push_word(m.word(eax+0xdc)); // 41478CD8
    {const auto child=abi.begin_call(0x41478CDEu,5);candidate_entry_geometry_with_abi_ordinary(child,abi);} // 41478CDE
    edi=(esi+0xd0); // 41478CE3
    abi.push_word(m.stack_word(esi+0x48)); // 41478CE9
    abi.push_word(eax.read()); // 41478CEC
    abi.push_word(edi.read()); // 41478CED
    {const auto child=abi.begin_call(0x41478CEEu,5);try{components.calls.copy_4200c9a0(CandidateNativePrimitiveEntry(child,abi));abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} // 41478CEE
    {const U left=esp.read(),right=U(0xc);const U result=left+right;flags=add_flags(left,right,32);esp=result;} // 41478CF3
    eax=m.stack_word(esi+4); // 41478CF6
    ecx=m.word(eax); // 41478CF9
    eax=(esi+0xa0); // 41478CFB
    abi.push_word(eax.read()); // 41478D01
    abi.push_word(U(0x100)); // 41478D02
    abi.push_word(edi.read()); // 41478D07
    {const auto child=abi.begin_call(0x41478D08u,5);process_candidate_entry_matrices_with_abi_ordinary(child,parent_origin,abi,common,components.state,components.calls,components.data);} // 41478D08
    {const U left=esp.read(),right=U(0x10);const U result=left-right;flags=sub_flags(left,right,32);esp=result;} // 41478D0D
    xmm0=m.stack_s(esi+0x6c); // 41478D10
    m.stack_put(esp+0xc,low(xmm0)); // 41478D15
    eax=(esi+0x70); // 41478D1B
    m.stack_put(esp+8,eax.read()); // 41478D1E
    m.stack_put(esp+4,edi.read()); // 41478D22
    eax=m.stack_word(esi+8); // 41478D26
    m.stack_put(esp,eax.read()); // 41478D29
    m.stack_put(esi+0x94,ebx.read()); // 41478D2C
    ecx=ebx; // 41478D32
    {const auto child=abi.begin_call(0x41478D34u,5);build_candidate_primitive_bank_with_abi_ordinary(child,abi,components.banks);} // 41478D34
    edi=m.stack_word(esi+4); // 41478D39
    eax=(edi+0x148); // 41478D3C
    m.stack_put(esi+0xc,eax.read()); // 41478D42
    ecx=U(0xfffffff4); // 41478D45
    goto label_41478E41; // 41478D4A
label_41478D50:;
    xmm1=_mm_xor_ps(xmm1,xmm1); // 41478D50
label_41478D53:;
    {const U left=esp.read(),right=U(0x10);const U result=left-right;flags=sub_flags(left,right,32);esp=result;} // 41478D53
    xmm0=m.p(0x4206cdc8); // 41478D56
    m.stack_put64(esp+8,low64(xmm0)); // 41478D5E
    xmm0=_mm_xor_ps(xmm0,xmm0); // 41478D64
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm1)); // 41478D67
    m.stack_put64(esp,low64(xmm0)); // 41478D6B
    {const auto child=abi.begin_call(0x41478D70u,5);try{returned32=components.calls.fmod_42031040_binary32(CandidateNativePrimitiveEntry(child,abi));abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} // 41478D70
    {const U left=esp.read(),right=U(0x10);const U result=left+right;flags=add_flags(left,right,32);esp=result;} // 41478D75
    m.stack_put(esi+0x98,returned32); // 41478D78
    xmm0=m.stack_s(esi+0x98); // 41478D7E
    xmm1=xmm0; // 41478D86
    xmm1=_mm_add_ss(xmm1,m.s(0x4206cdd0)); // 41478D89
    xmm2=m.s(0x4206cdd4); // 41478D91
    xmm2=_mm_cmplt_ss(xmm2,xmm0); // 41478D99
    xmm1=_mm_and_ps(xmm1,xmm2); // 41478D9E
    xmm2=_mm_andnot_ps(xmm2,xmm0); // 41478DA1
    xmm2=_mm_or_ps(xmm2,xmm1); // 41478DA4
    xmm0=xmm2; // 41478DA7
    xmm0=_mm_add_ss(xmm0,m.s(0x4206cdd8)); // 41478DAA
    xmm1=xmm2; // 41478DB2
    xmm1=_mm_cmplt_ss(xmm1,m.s(0x4206cddc)); // 41478DB5
    xmm0=_mm_and_ps(xmm0,xmm1); // 41478DBE
    xmm1=_mm_andnot_ps(xmm1,xmm2); // 41478DC1
    xmm1=_mm_or_ps(xmm1,xmm0); // 41478DC4
    m.stack_put(esi+0xc8,low(xmm1)); // 41478DC7
    edi=m.stack_word(esi+4); // 41478DCF
    ecx=m.word(edi+4); // 41478DD2
    abi.push_word(U(0)); // 41478DD5
    abi.push_word(m.word(edi+0xdc)); // 41478DD7
    {const auto child=abi.begin_call(0x41478DDDu,5);candidate_entry_geometry_with_abi_ordinary(child,abi);} // 41478DDD
    abi.push_word(m.stack_word(esi+0x48)); // 41478DE2
    abi.push_word(eax.read()); // 41478DE5
    ebx=(esi+0xd0); // 41478DE6
    abi.push_word(ebx.read()); // 41478DEC
    {const auto child=abi.begin_call(0x41478DEDu,5);try{components.calls.copy_4200c9a0(CandidateNativePrimitiveEntry(child,abi));abi.complete_opaque_call(child);}catch(...){abi.fail_opaque_call(child);throw;}} // 41478DED
    {const U left=esp.read(),right=U(0xc);const U result=left+right;flags=add_flags(left,right,32);esp=result;} // 41478DF2
    ecx=m.word(edi); // 41478DF5
    eax=(esi+0xa0); // 41478DF7
    abi.push_word(eax.read()); // 41478DFD
    abi.push_word(U(0x100)); // 41478DFE
    abi.push_word(ebx.read()); // 41478E03
    {const auto child=abi.begin_call(0x41478E04u,5);process_candidate_entry_matrices_with_abi_ordinary(child,parent_origin,abi,common,components.state,components.calls,components.data);} // 41478E04
    {const U left=esp.read(),right=U(0x10);const U result=left-right;flags=sub_flags(left,right,32);esp=result;} // 41478E09
    xmm0=m.stack_s(esi+0x6c); // 41478E0C
    m.stack_put(esp+0xc,low(xmm0)); // 41478E11
    eax=(esi+0x70); // 41478E17
    m.stack_put(esp+8,eax.read()); // 41478E1A
    m.stack_put(esp+4,ebx.read()); // 41478E1E
    ebx=m.stack_word(esi+0xc); // 41478E22
    m.stack_put(esp,ebx.read()); // 41478E25
    ecx=m.stack_word(esi+0x94); // 41478E28
    {const auto child=abi.begin_call(0x41478E2Eu,5);build_candidate_primitive_bank_with_abi_ordinary(child,abi,components.banks);} // 41478E2E
    {const U left=ebx.read(),right=U(0xc);const U result=left+right;flags=add_flags(left,right,32);ebx=result;} // 41478E33
    m.stack_put(esi+0xc,ebx.read()); // 41478E36
    ecx=m.stack_word(esi+0x4c); // 41478E39
    {const U left=ecx.read(),right=U(4);const U result=left+right;flags=add_flags(left,right,32);ecx=result;} // 41478E3C
    if(flags.zero)goto label_41478EA6; // 41478E3F
label_41478E41:;
    eax=m.word(edi+4); // 41478E41
    m.stack_put(esi+0x4c,ecx.read()); // 41478E44
    xmm0=m.s(ecx+0x42077eb4); // 41478E47
    xmm0=_mm_add_ss(xmm0,m.s(eax+0x68)); // 41478E4F
    m.stack_put(esi+8,low(xmm0)); // 41478E54
    m.stack_put(esi+0xc8,low(xmm0)); // 41478E59
    m.stack_put(esi+0x20,low(xmm0)); // 41478E61
    eax=(esi+0x20); // 41478E66
    abi.push_word(eax.read()); // 41478E69
    {const auto child=abi.begin_call(0x41478E6Au,5);candidate_context_float_classification_with_abi_ordinary(child,abi);} // 41478E6A
    xmm0=m.stack_s(esi+8); // 41478E6F
    {const U left=esp.read(),right=U(4);const U result=left+right;flags=add_flags(left,right,32);esp=result;} // 41478E74
    flags=sub_flags(eax.read_masked(0xFFFFu),U(2),16); // 41478E77
    if(flags.zero)goto label_41478D50; // 41478E7B
    m.stack_put(esi+0x20,low(xmm0)); // 41478E81
    eax=(esi+0x20); // 41478E86
    abi.push_word(eax.read()); // 41478E89
    {const auto child=abi.begin_call(0x41478E8Au,5);candidate_context_float_classification_with_abi_ordinary(child,abi);} // 41478E8A
    xmm1=m.stack_s(esi+8); // 41478E8F
    {const U left=esp.read(),right=U(4);const U result=left+right;flags=add_flags(left,right,32);esp=result;} // 41478E94
    flags=sub_flags(eax.read_masked(0xFFFFu),U(1),16); // 41478E97
    if(flags.zero)goto label_41478D50; // 41478E9B
    goto label_41478D53; // 41478EA1
label_41478EA6:;
    m.put_byte(edi+0x138,U(1)); // 41478EA6
label_41478EAD:;
    eax=m.stack_word(esi+0x18e0); // 41478EAD
    abi.define_exception_chain_head(eax.read()); // 41478EB3
    esp=(ebp-0xc); // 41478EB9
    esi=abi.pop_word(); // 41478EBC
    edi=abi.pop_word(); // 41478EBD
    ebx=abi.pop_word(); // 41478EBE
    ebp=abi.pop_word(); // 41478EBF
    abi.return_from_closed(call.return_eip,4);return; // 41478EC0
}
} // namespace fc
