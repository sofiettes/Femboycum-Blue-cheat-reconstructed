#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_native_abi.hpp"
#include <array>
#include <bit>
#include <cstring>
#include <emmintrin.h>

namespace fc {
namespace {
using U=std::uint32_t;
using F=__m128;
using Frame=CandidateCollectionCallFrame;
using ClientFrame=CandidateEntryClientFrame;
using Common=CandidateEntryCollectionEffects;
using Extras=CandidateEntryStateEffects;
struct Flags {bool carry{},zero{},sign{},overflow{};};
Flags subtract_flags(U left,U right,U borrow=0,unsigned width=32) noexcept {
    const U mask=width==8?0xFFu:0xFFFFFFFFu,top=width==8?0x80u:0x80000000u;
    left&=mask;right&=mask;const U result=(left-right-borrow)&mask;
    return{std::uint64_t(left)<std::uint64_t(right)+borrow,result==0,(result&top)!=0,((left^right)&(left^result)&top)!=0};
}
Flags test_flags(U value,unsigned width=32) noexcept {
    const U mask=width==8?0xFFu:0xFFFFFFFFu,top=width==8?0x80u:0x80000000u;
    value&=mask;return{false,value==0,(value&top)!=0,false};
}
U shifted_right(U value,U amount,Flags& flags,unsigned width=32) noexcept {
    const U mask=width==8?0xFFu:0xFFFFFFFFu;value&=mask;amount&=31u;
    if(amount==0)return value;const U result=amount>=width?0u:value>>amount;
    const bool carry=amount>width?false:((value>>(amount-1u))&1u)!=0;
    flags=test_flags(result,width);flags.carry=carry;flags.overflow=amount==1u&&((value>>(width-1u))&1u)!=0;return result;
}
U shifted_left(U value,U amount,Flags& flags) noexcept {
    amount&=31u;if(amount==0)return value;const U result=value<<amount;
    const bool carry=((value>>(32u-amount))&1u)!=0;flags=test_flags(result);flags.carry=carry;flags.overflow=amount==1u&&(((result>>31)!=0)!=carry);return result;
}
U double_shift_left(U left,U right,U amount) noexcept {
    amount&=31u;return amount==0?left:(left<<amount)|(right>>(32u-amount));
}
U low_byte(U value) noexcept{return value&0xFFu;}
U high_byte(U value) noexcept{return(value>>8)&0xFFu;}
void set_low_byte(U& value,U byte) noexcept{value=(value&0xFFFFFF00u)|(byte&0xFFu);}
void set_high_byte(U& value,U byte) noexcept{value=(value&0xFFFF00FFu)|((byte&0xFFu)<<8);}
std::int32_t si(U value) noexcept {return std::bit_cast<std::int32_t>(value);}
U raw(std::int32_t value) noexcept {return std::bit_cast<U>(value);}
F scalar(U value) noexcept {return _mm_castsi128_ps(_mm_cvtsi32_si128(si(value)));}
F quad(U a,U b,U c,U d) noexcept {return _mm_castsi128_ps(_mm_setr_epi32(si(a),si(b),si(c),si(d)));}
U low(F value) noexcept {return raw(_mm_cvtsi128_si32(_mm_castps_si128(value)));}
std::uint64_t low64(F value) noexcept {const auto v=std::bit_cast<std::array<U,4>>(value);return v[0]|std::uint64_t(v[1])<<32;}
F wide(std::uint64_t value) noexcept {return quad(static_cast<U>(value),static_cast<U>(value>>32),0,0);}
bool above(F a,F b) noexcept {return (_mm_movemask_ps(_mm_cmpgt_ss(a,b))&1)!=0;}
bool ge(F a,F b) noexcept {return (_mm_movemask_ps(_mm_cmpge_ss(a,b))&1)!=0;}
bool le(F a,F b) noexcept {return (_mm_movemask_ps(_mm_or_ps(_mm_cmple_ss(a,b),_mm_cmpunord_ss(a,b)))&1)!=0;}
bool equal_flags(F a,F b) noexcept {return (_mm_movemask_ps(_mm_or_ps(_mm_cmpeq_ss(a,b),_mm_cmpunord_ss(a,b)))&1)!=0;}
bool above64(F a,F b) noexcept {return (_mm_movemask_pd(_mm_cmpgt_sd(_mm_castps_pd(a),_mm_castps_pd(b)))&1)!=0;}
bool le64(F a,F b) noexcept {return (_mm_movemask_pd(_mm_or_pd(_mm_cmple_sd(_mm_castps_pd(a),_mm_castps_pd(b)),_mm_cmpunord_sd(_mm_castps_pd(a),_mm_castps_pd(b))))&1)!=0;}
class Memory {
public:
    CandidateStorageEffects& storage;
    explicit Memory(CandidateStorageEffects& value):storage(value){}
    std::span<const std::uint8_t> bytes(U address,U count) {
        auto out=storage.read_bytes(address,count);
        if(out.size()!=count)throw UnsupportedCandidateEntryStatePath("state binding has the wrong extent");
        return out;
    }
    U word(U address) {const auto in=bytes(address,4);return U(in[0])|U(in[1])<<8|U(in[2])<<16|U(in[3])<<24;}
    std::uint8_t byte(U address) {return bytes(address,1)[0];}
    void put(U address,U value) {
        std::array<std::uint8_t,4> captured{};
        for(unsigned i=0;i<4;++i)captured[i]=static_cast<std::uint8_t>(value>>(i*8));
        storage.write_bytes(address,captured);
    }
    void put_byte(U address,std::uint8_t value) {const std::array<std::uint8_t,1> captured{value};storage.write_bytes(address,captured);}
    void put64(U address,std::uint64_t value) {
        std::array<std::uint8_t,8> captured{};std::memcpy(captured.data(),&value,8);
        storage.write_bytes(address,captured);
    }
    void putf(U address,F value,bool aligned=false) {
        if(aligned&&(address&15u))throw UnsupportedCandidateEntryStatePath("unaligned state vector store token");
        std::array<std::uint8_t,16> captured{};std::memcpy(captured.data(),&value,16);
        storage.write_bytes(address,captured);
    }
    F s(U address) {return scalar(word(address));}
    F p(U address) {const auto in=bytes(address,8);std::uint64_t value;std::memcpy(&value,in.data(),8);return wide(value);}
    F f(U address,bool aligned=false) {
        if(aligned&&(address&15u))throw UnsupportedCandidateEntryStatePath("unaligned state vector load token");
        const auto in=bytes(address,16);F value;std::memcpy(&value,in.data(),16);return value;
    }
};
// Fixed read-only literal bits from the two pinned images. Scalar/pair memory
// loads explicitly zero their upper lanes, as legacy MOVSS/MOVSD do.
F constant(U address);
F constant_s(U address) {return scalar(low(constant(address)));}
F constant_p(U address) {return wide(low64(constant(address)));}
U client_adjust(U index0,U index1,U index2,U target,U matrices,ClientFrame frame,Memory& m,Common& common);
U client_solve(U index0,U index1,U index2,U target,U base,U perpendicular,U matrices,ClientFrame frame,Memory& m,Common& common);
U client_basis(U output,U vector0,U vector1,Frame frame,Memory& m);
void angle_vectors(U angles,U output0,U output1,U output2,Frame frame,Memory& m,Extras& extras);
U state_diagnostic0(Frame frame,Memory& m,Common& common);
U state_diagnostic1(Frame frame,Memory& m,Common& common);
U state_diagnostic2(Frame frame,Memory& m,Common& common);
U state_diagnostic3(Frame frame,Memory& m,Common& common);
void process_diagnostic(Frame frame,Memory& m,Common& common);
U suppression(Memory& m,Extras& extras) {
    const U receiver=m.word(0x42508430u);if(receiver==0)return 0;
    const U table=m.word(receiver);const U target=m.word(table+0x34u);
    const U value=extras.convar_integer_virtual34_from_target(receiver,table,target);
    return(value&0xFFFFFF00u)|U(value!=0);
}
F constant(U address) {
    switch(address) {
    case 0x4205A9FCu:return quad(0x3E4CCCCDu,0x3A83126Fu,0x00000000u,0x00000000u);
    case 0x4205AC84u:return quad(0x40A00000u,0x00000000u,0x00000000u,0x86D811A2u);
    case 0x4205A554u:return quad(0x3F800000u,0x00000000u,0x00000000u,0x80000000u);
    case 0x4205A540u:return quad(0x7FFFFFFFu,0x7FFFFFFFu,0x7FFFFFFFu,0x7FFFFFFFu);
    case 0x4205AEB0u:return quad(0x40400000u,0x00000000u,0x00000000u,0x00000000u);
    case 0x4205A5CCu:return quad(0x34000000u,0x3F800000u,0x00000000u,0x00000000u);
    case 0x4205A560u:return quad(0x80000000u,0x80000000u,0x80000000u,0x80000000u);
    case 0x4206DA70u:return quad(0xC0800000u,0xC0C00000u,0xC0E00000u,0xC1000000u);
    case 0x4206F178u:return quad(0x41300000u,0x3B808081u,0x000000FFu,0x000000FFu);
    case 0x420EF240u:return quad(0x3A83126Fu,0x3A83126Fu,0x00000000u,0x00000000u);
    case 0x4205AA00u:return quad(0x3A83126Fu,0x00000000u,0x00000000u,0x00000000u);
    case 0x420EF250u:return quad(0x44610000u,0x00000000u,0x48E8A71Eu,0x3FEFFF2Eu);
    case 0x4205A5C4u:return quad(0x00000000u,0x47AFC800u,0x34000000u,0x3F800000u);
    case 0x4206D040u:return quad(0x3C8EFA35u,0x3A23D70Au,0xBEB3333Fu,0x3F66666Cu);
    case 0x10D2E4E8u:return quad(0x91D14E3Cu,0x3FEFFE5Cu,0x48E8A71Eu,0x3FEFFF2Eu);
    case 0x10D2DC9Cu:return quad(0x34000000u,0x357FFFF8u,0x358637BDu,0x35A00000u);
    case 0x10D2E170u:return quad(0x3F800000u,0x00000000u,0x00000000u,0x3F800000u);
    case 0x10D2E9C4u:return quad(0x42C80000u,0x42CC0000u,0x42CC999Au,0x42DC0000u);
    case 0x10D2E338u:return quad(0x33333333u,0x3FC33333u,0x40000000u,0x3FC33333u);
    case 0x10D2E518u:return quad(0x66666666u,0x3FF26666u,0xEF6C11AAu,0x3FF2D062u);
    case 0x10D2DFD0u:return quad(0x3F000000u,0x3F002008u,0x3F004189u,0x3F006060u);
    case 0x10D2F780u:return quad(0x7FFFFFFFu,0x7FFFFFFFu,0x7FFFFFFFu,0x7FFFFFFFu);
    default:throw UnsupportedCandidateEntryStatePath("unproved fixed state constant");
    }
}
U client_basis(U output,U vector0,U vector1,Frame frame,Memory& m) {
    [[maybe_unused]] U eax{};
    [[maybe_unused]] U ebx{};
    [[maybe_unused]] U ecx{};
    [[maybe_unused]] U edx{};
    [[maybe_unused]] U esi{};
    [[maybe_unused]] U edi{};
    [[maybe_unused]] U esp=frame.stack_base;
    [[maybe_unused]] U ebp=frame.frame_pointer;
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] F xmm0{},xmm1{},xmm2{},xmm3{},xmm4{},xmm5{},xmm6{},xmm7{},compared_left{},compared_right{};
    [[maybe_unused]] bool compared_double=false;
    m.put(ebp+8,vector0);m.put(ebp+0xC,vector1);ecx=output;
    edx=m.word(ebp+8); //107E73A3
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
    xmm0=_mm_sqrt_ss(xmm0); //107E73D9
    xmm4=constant_s(0x10d2e170u); //107E73DE
    xmm1=xmm4; //107E73E6
    eax=m.word(ebp+0xc); //107E73E9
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
    xmm0=_mm_sqrt_ss(xmm0); //107E7497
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
    return eax; //107E7550
}
U client_solve(U index0,U index1,U index2,U target,U base,U perpendicular,U matrices,ClientFrame input,Memory& m,Common& common) {
    const auto frame=input.native;
    [[maybe_unused]] U eax{};
    [[maybe_unused]] U ebx{};
    [[maybe_unused]] U ecx{};
    [[maybe_unused]] U edx{};
    [[maybe_unused]] U esi{};
    [[maybe_unused]] U edi{};
    [[maybe_unused]] U esp=frame.stack_base;
    [[maybe_unused]] U ebp=frame.frame_pointer;
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] F xmm0{},xmm1{},xmm2{},xmm3{},xmm4{},xmm5{},xmm6{},xmm7{},compared_left{},compared_right{};
    [[maybe_unused]] bool compared_double=false;
    ebx=input.argument_base;ecx=index0;edx=index1;
    m.put(ebx+8,index2);m.put(ebx+0xC,target);m.put(ebx+0x10,base);m.put(ebx+0x14,perpendicular);m.put(ebx+0x18,matrices);
    eax=(ecx+ecx*2); //107E779C
    eax<<=4u; //107E779F
    esi=m.word(ebx+0x18); //107E77A3
    m.put(ebp-0x38,eax); //107E77A6
    edi=(edx+edx*2); //107E77AA
    xmm7=m.s(eax+esi+0xc); //107E77AD
    edi+=edi; //107E77B3
    xmm2=m.s(eax+esi+0x1c); //107E77B5
    xmm6=m.s(eax+esi+0x2c); //107E77BB
    eax=m.word(ebx+8); //107E77C1
    m.put(ebp-0x24,low(xmm2)); //107E77C4
    m.put(ebp-0x14,low(xmm6)); //107E77C9
    m.put(ebp-0x20,low(xmm7)); //107E77CE
    ecx=(eax+eax*2); //107E77D3
    eax=m.word(ebx+0xc); //107E77D6
    ecx<<=4u; //107E77D9
    m.put(ebp-0x3c,ecx); //107E77DC
    xmm1=m.s(eax+4); //107E77DF
    xmm0=m.s(eax); //107E77E4
    xmm1=_mm_sub_ss(xmm1,xmm2); //107E77E8
    xmm2=m.s(eax+8); //107E77EC
    xmm0=_mm_sub_ss(xmm0,xmm7); //107E77F1
    xmm2=_mm_sub_ss(xmm2,xmm6); //107E77F5
    m.put(ebp-0xc,low(xmm1)); //107E77F9
    m.put(ebp-0x10,low(xmm0)); //107E77FE
    xmm0=_mm_unpacklo_ps(xmm0,xmm1); //107E7803
    m.put(ebp-0x40,low(xmm2)); //107E7806
    eax=m.word(ebp-0x40); //107E780B
    xmm1=m.s(esi+edi*8+0x2c); //107E780E
    xmm1=_mm_sub_ss(xmm1,m.s(ebp-0x14)); //107E7814
    m.put64(ebp-0x30,low64(xmm0)); //107E7819
    m.put(ebp-0x28,eax); //107E781E
    eax=m.word(ebx+0x10); //107E7821
    m.put(ebp-4,low(xmm2)); //107E7824
    xmm2=m.s(esi+edi*8+0xc); //107E7829
    xmm2=_mm_sub_ss(xmm2,m.s(ebp-0x20)); //107E782F
    xmm0=m.s(eax+8); //107E7834
    xmm0=_mm_sub_ss(xmm0,m.s(ebp-0x14)); //107E7839
    xmm1=_mm_mul_ss(xmm1,xmm1); //107E783E
    xmm2=_mm_mul_ss(xmm2,xmm2); //107E7842
    m.put(ebp-8,low(xmm0)); //107E7846
    xmm0=m.s(esi+edi*8+0x1c); //107E784B
    xmm0=_mm_sub_ss(xmm0,m.s(ebp-0x24)); //107E7851
    xmm6=m.s(eax); //107E7856
    xmm6=_mm_sub_ss(xmm6,xmm7); //107E785A
    xmm7=m.s(eax+4); //107E785E
    xmm7=_mm_sub_ss(xmm7,m.s(ebp-0x24)); //107E7863
    xmm0=_mm_mul_ss(xmm0,xmm0); //107E7868
    xmm2=_mm_add_ss(xmm2,xmm0); //107E786C
    xmm2=_mm_add_ss(xmm2,xmm1); //107E7870
    xmm1=m.s(ecx+esi+0x2c); //107E7874
    xmm1=_mm_sub_ss(xmm1,m.s(esi+edi*8+0x2c)); //107E787A
    xmm0=xmm2; //107E7880
    xmm2=m.s(ecx+esi+0xc); //107E7883
    xmm0=_mm_move_ss(xmm0,_mm_sqrt_ss(xmm0)); //107E7889
    xmm2=_mm_sub_ss(xmm2,m.s(esi+edi*8+0xc)); //107E788D
    m.putf(ebp-0xb0,xmm0,true); //107E7893
    xmm0=m.s(ecx+esi+0x1c); //107E789A
    xmm0=_mm_sub_ss(xmm0,m.s(esi+edi*8+0x1c)); //107E78A0
    xmm1=_mm_mul_ss(xmm1,xmm1); //107E78A6
    xmm2=_mm_mul_ss(xmm2,xmm2); //107E78AA
    xmm0=_mm_mul_ss(xmm0,xmm0); //107E78AE
    xmm2=_mm_add_ss(xmm2,xmm0); //107E78B2
    xmm0=m.s(ebp-0xc); //107E78B6
    xmm0=_mm_mul_ss(xmm0,xmm0); //107E78BB
    xmm2=_mm_add_ss(xmm2,xmm1); //107E78BF
    xmm1=m.s(ebp-0x10); //107E78C3
    xmm1=_mm_mul_ss(xmm1,xmm1); //107E78C8
    xmm5=xmm2; //107E78CC
    xmm1=_mm_add_ss(xmm1,xmm0); //107E78CF
    xmm5=_mm_move_ss(xmm5,_mm_sqrt_ss(xmm5)); //107E78D3
    xmm0=m.s(ebp-4); //107E78D7
    xmm0=_mm_mul_ss(xmm0,xmm0); //107E78DC
    xmm4=xmm5; //107E78E0
    m.putf(ebp-0xc0,xmm5,true); //107E78E3
    xmm1=_mm_add_ss(xmm1,xmm0); //107E78EA
    xmm0=m.f(ebp-0xb0,true); //107E78EE
    xmm3=xmm1; //107E78F5
    xmm3=_mm_move_ss(xmm3,_mm_sqrt_ss(xmm3)); //107E78F8
    eax=m.word(ebx+0x14); //107E78FC
    xmm4=_mm_add_ss(xmm4,xmm0); //107E78FF
    xmm1=xmm5; //107E7903
    xmm5=m.s(ebp-0x28); //107E7906
    xmm1=_mm_min_ss(xmm1,xmm0); //107E790B
    xmm0=m.s(eax+8); //107E790F
    xmm2=m.s(eax); //107E7914
    xmm3=_mm_sub_ss(xmm3,xmm1); //107E7918
    m.put(ebp-0x34,low(xmm1)); //107E791C
    xmm1=m.s(eax+4); //107E7921
    xmm3=_mm_max_ss(xmm3,xmm4); //107E7926
    xmm3=_mm_mul_ss(xmm3,constant_s(0x10d2e9c4u)); //107E792A
    xmm1=_mm_mul_ss(xmm1,xmm3); //107E7932
    xmm0=_mm_mul_ss(xmm0,xmm3); //107E7936
    xmm1=_mm_add_ss(xmm1,xmm7); //107E793A
    xmm2=_mm_mul_ss(xmm2,xmm3); //107E793E
    xmm0=_mm_add_ss(xmm0,m.s(ebp-8)); //107E7942
    xmm7=m.s(ebp-0x2c); //107E7947
    xmm2=_mm_add_ss(xmm2,xmm6); //107E794C
    xmm3=constant_s(0x10d2e170u); //107E7950
    xmm6=m.s(ebp-0x30); //107E7958
    m.put(ebp-0x44,low(xmm1)); //107E795D
    xmm1=xmm6; //107E7962
    m.put(ebp-0x40,low(xmm0)); //107E7965
    xmm0=xmm7; //107E796A
    xmm1=_mm_mul_ss(xmm1,xmm6); //107E796D
    xmm0=_mm_mul_ss(xmm0,xmm7); //107E7971
    m.put(ebp-0x48,low(xmm2)); //107E7975
    m.put(ebp-0x18,low(xmm6)); //107E797A
    xmm1=_mm_add_ss(xmm1,xmm0); //107E797F
    m.put(ebp-0x1c,low(xmm7)); //107E7983
    xmm0=xmm5; //107E7988
    m.put(ebp-8,low(xmm5)); //107E798B
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7990
    xmm1=_mm_add_ss(xmm1,xmm0); //107E7994
    xmm0=xmm1; //107E7998
    xmm1=_mm_xor_ps(xmm1,xmm1); //107E799B
    xmm0=_mm_move_ss(xmm0,_mm_sqrt_ss(xmm0)); //107E799E
    xmm1=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm1),xmm4)); //107E79A2
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //107E79A6
    xmm1=_mm_castpd_ps(_mm_mul_sd(_mm_castps_pd(xmm1),_mm_castps_pd(constant_p(0x10d2e4e8u)))); //107E79AA
    compared_left=xmm0;compared_right=xmm1;compared_double=true; //107E79B2
    m.put64(ebp-0x98,low64(xmm1)); //107E79B6
    if(compared_double?le64(compared_left,compared_right):le(compared_left,compared_right))goto label_107E7A59; //107E79BE
    xmm2=m.s(ebp-0x10); //107E79C4
    xmm3=m.s(ebp-0xc); //107E79C9
    xmm0=xmm2; //107E79CE
    xmm4=m.s(ebp-4); //107E79D1
    xmm1=xmm3; //107E79D6
    xmm0=_mm_mul_ss(xmm0,xmm2); //107E79D9
    xmm1=_mm_mul_ss(xmm1,xmm3); //107E79DD
    xmm0=_mm_add_ss(xmm0,xmm1); //107E79E1
    xmm1=xmm4; //107E79E5
    xmm1=_mm_mul_ss(xmm1,xmm4); //107E79E8
    xmm0=_mm_add_ss(xmm0,xmm1); //107E79EC
    xmm0=_mm_sqrt_ss(xmm0); //107E79F0
    xmm0=_mm_add_ss(xmm0,constant_s(0x10d2dc9cu)); //107E79F5
    xmm1=constant_s(0x10d2e170u); //107E79FD
    xmm5=m.p(ebp-0x98); //107E7A05
    xmm5=_mm_cvtpd_ps(_mm_castps_pd(xmm5)); //107E7A0D
    xmm1=_mm_div_ss(xmm1,xmm0); //107E7A11
    xmm6=xmm5; //107E7A15
    xmm7=xmm5; //107E7A18
    xmm3=_mm_mul_ss(xmm3,xmm1); //107E7A1B
    xmm2=_mm_mul_ss(xmm2,xmm1); //107E7A1F
    xmm4=_mm_mul_ss(xmm4,xmm1); //107E7A23
    xmm7=_mm_mul_ss(xmm7,xmm3); //107E7A27
    xmm3=constant_s(0x10d2e170u); //107E7A2B
    xmm6=_mm_mul_ss(xmm6,xmm2); //107E7A33
    xmm5=_mm_mul_ss(xmm5,xmm4); //107E7A37
    m.put(ebp-0x18,low(xmm6)); //107E7A3B
    m.put(ebp-0x30,low(xmm6)); //107E7A40
    m.put(ebp-0x1c,low(xmm7)); //107E7A45
    m.put(ebp-0x2c,low(xmm7)); //107E7A4A
    m.put(ebp-8,low(xmm5)); //107E7A4F
    m.put(ebp-0x28,low(xmm5)); //107E7A54
label_107E7A59:;
    xmm0=m.s(ebp-0xb0); //107E7A59
    xmm0=_mm_sub_ss(xmm0,m.s(ebp-0xc0)); //107E7A61
    xmm0=_mm_and_ps(xmm0,constant(0x10D2F780u)); //107E7A69
    xmm1=m.s(ebp-0x34); //107E7A6E
    xmm1=_mm_castpd_ps(_mm_cvtps_pd(xmm1)); //107E7A73
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //107E7A76
    xmm1=_mm_castpd_ps(_mm_mul_sd(_mm_castps_pd(xmm1),_mm_castps_pd(constant_p(0x10d2e338u)))); //107E7A7A
    xmm0=_mm_castpd_ps(_mm_mul_sd(_mm_castps_pd(xmm0),_mm_castps_pd(constant_p(0x10d2e518u)))); //107E7A82
    compared_left=xmm0;compared_right=xmm1;compared_double=true; //107E7A8A
    if(compared_double?above64(compared_left,compared_right):above(compared_left,compared_right))goto label_107E7A93; //107E7A8E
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
    compared_left=xmm2;compared_right=xmm0;compared_double=false; //107E7ABE
    if(compared_double?le64(compared_left,compared_right):le(compared_left,compared_right))goto label_107E7B4F; //107E7AC1
    xmm6=m.s(ecx+esi+0xc); //107E7AC7
    xmm7=m.s(ecx+esi+0x1c); //107E7ACD
    xmm6=_mm_sub_ss(xmm6,m.s(ebp-0x20)); //107E7AD3
    xmm7=_mm_sub_ss(xmm7,m.s(ebp-0x24)); //107E7AD8
    xmm5=m.s(ecx+esi+0x2c); //107E7ADD
    xmm5=_mm_sub_ss(xmm5,m.s(ebp-0x14)); //107E7AE3
    xmm1=xmm6; //107E7AE8
    xmm0=xmm7; //107E7AEB
    xmm1=_mm_mul_ss(xmm1,xmm6); //107E7AEE
    xmm0=_mm_mul_ss(xmm0,xmm7); //107E7AF2
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7AF6
    xmm1=xmm5; //107E7AFA
    xmm1=_mm_mul_ss(xmm1,xmm5); //107E7AFD
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7B01
    xmm0=_mm_sqrt_ss(xmm0); //107E7B05
    xmm0=_mm_add_ss(xmm0,constant_s(0x10d2dc9cu)); //107E7B0A
    xmm1=xmm3; //107E7B12
    xmm1=_mm_div_ss(xmm1,xmm0); //107E7B15
    xmm6=_mm_mul_ss(xmm6,xmm1); //107E7B19
    xmm7=_mm_mul_ss(xmm7,xmm1); //107E7B1D
    xmm5=_mm_mul_ss(xmm5,xmm1); //107E7B21
    xmm6=_mm_mul_ss(xmm6,xmm2); //107E7B25
    xmm7=_mm_mul_ss(xmm7,xmm2); //107E7B29
    xmm5=_mm_mul_ss(xmm5,xmm2); //107E7B2D
    m.put(ebp-0x18,low(xmm6)); //107E7B31
    m.put(ebp-0x30,low(xmm6)); //107E7B36
    m.put(ebp-0x1c,low(xmm7)); //107E7B3B
    m.put(ebp-0x2c,low(xmm7)); //107E7B40
    m.put(ebp-8,low(xmm5)); //107E7B45
    m.put(ebp-0x28,low(xmm5)); //107E7B4A
label_107E7B4F:;
    eax=(ebp-0x48); //107E7B4F
    esp-=4u;m.put(esp,eax); //107E7B52
    eax=(ebp-0x30); //107E7B53
    esp-=4u;m.put(esp,eax); //107E7B56
    ecx=(ebp-0x90); //107E7B57
    {const U a0=m.word(esp),a1=m.word(esp+4);const auto child=common.frame_for_call(0x107E73A0u,0x107E7B5Du,frame.stack_base);eax=client_basis(ecx,a0,a1,child,m);esp+=8u;} //107E7B5D
    xmm3=m.s(ebp-0x68); //107E7B62
    xmm0=m.s(ebp-0x6c); //107E7B67
    xmm2=m.s(ebp-0x5c); //107E7B6C
    xmm0=_mm_mul_ss(xmm0,xmm6); //107E7B71
    xmm3=_mm_mul_ss(xmm3,xmm7); //107E7B75
    xmm1=m.s(ebp-0x50); //107E7B79
    xmm2=_mm_mul_ss(xmm2,xmm7); //107E7B7E
    xmm3=_mm_add_ss(xmm3,xmm0); //107E7B82
    xmm1=_mm_mul_ss(xmm1,xmm7); //107E7B86
    xmm0=m.s(ebp-0x64); //107E7B8A
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7B8F
    xmm3=_mm_add_ss(xmm3,xmm0); //107E7B93
    xmm0=m.s(ebp-0x60); //107E7B97
    xmm0=_mm_mul_ss(xmm0,xmm6); //107E7B9C
    xmm2=_mm_add_ss(xmm2,xmm0); //107E7BA0
    xmm3=_mm_mul_ss(xmm3,xmm3); //107E7BA4
    xmm0=m.s(ebp-0x58); //107E7BA8
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7BAD
    xmm2=_mm_add_ss(xmm2,xmm0); //107E7BB1
    xmm0=m.s(ebp-0x54); //107E7BB5
    xmm0=_mm_mul_ss(xmm0,xmm6); //107E7BBA
    xmm1=_mm_add_ss(xmm1,xmm0); //107E7BBE
    xmm2=_mm_mul_ss(xmm2,xmm2); //107E7BC2
    xmm0=m.s(ebp-0x4c); //107E7BC6
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7BCB
    xmm3=_mm_add_ss(xmm3,xmm2); //107E7BCF
    xmm1=_mm_add_ss(xmm1,xmm0); //107E7BD3
    xmm1=_mm_mul_ss(xmm1,xmm1); //107E7BD7
    xmm3=_mm_add_ss(xmm3,xmm1); //107E7BDB
    xmm0=xmm3; //107E7BDF
    xmm0=_mm_sqrt_ss(xmm0); //107E7BE2
    xmm6=m.f(ebp-0xb0,true); //107E7BE7
    xmm4=xmm0; //107E7BEE
    xmm2=m.f(ebp-0xc0,true); //107E7BF1
    xmm0=xmm6; //107E7BF8
    xmm0=_mm_mul_ss(xmm0,xmm6); //107E7BFB
    xmm1=xmm2; //107E7BFF
    xmm1=_mm_mul_ss(xmm1,xmm2); //107E7C02
    xmm5=xmm0; //107E7C06
    xmm5=_mm_sub_ss(xmm5,xmm1); //107E7C09
    xmm5=_mm_div_ss(xmm5,xmm4); //107E7C0D
    xmm5=_mm_add_ss(xmm5,xmm4); //107E7C11
    xmm5=_mm_mul_ss(xmm5,constant_s(0x10d2dfd0u)); //107E7C15
    xmm1=xmm5; //107E7C1D
    xmm1=_mm_mul_ss(xmm1,xmm5); //107E7C20
    xmm0=_mm_sub_ss(xmm0,xmm1); //107E7C24
    xmm0=_mm_sqrt_ss(xmm0); //107E7C28
    xmm1=m.s(ebp-0x90); //107E7C2D
    xmm3=xmm0; //107E7C35
    xmm7=m.s(ebp-0x8c); //107E7C38
    xmm2=_mm_xor_ps(xmm2,xmm2); //107E7C40
    xmm0=m.s(ebp-0x84); //107E7C43
    xmm1=_mm_mul_ss(xmm1,xmm5); //107E7C4B
    xmm7=_mm_mul_ss(xmm7,xmm3); //107E7C4F
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7C53
    xmm7=_mm_add_ss(xmm7,xmm1); //107E7C57
    xmm1=m.s(ebp-0x88); //107E7C5B
    xmm1=_mm_mul_ss(xmm1,xmm2); //107E7C63
    xmm7=_mm_add_ss(xmm7,xmm1); //107E7C67
    xmm1=m.s(ebp-0x80); //107E7C6B
    xmm1=_mm_mul_ss(xmm1,xmm3); //107E7C70
    xmm1=_mm_add_ss(xmm1,xmm0); //107E7C74
    m.put(ebp-0xc,low(xmm7)); //107E7C78
    xmm0=m.s(ebp-0x7c); //107E7C7D
    xmm0=_mm_mul_ss(xmm0,xmm2); //107E7C82
    xmm1=_mm_add_ss(xmm1,xmm0); //107E7C86
    xmm0=m.s(ebp-0x74); //107E7C8A
    xmm0=_mm_mul_ss(xmm0,xmm3); //107E7C8F
    m.put(ebp-4,low(xmm0)); //107E7C93
    xmm0=m.s(ebp-0x78); //107E7C98
    xmm3=m.s(ebp-4); //107E7C9D
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7CA2
    m.put(ebp-0x10,low(xmm1)); //107E7CA6
    xmm3=_mm_add_ss(xmm3,xmm0); //107E7CAB
    xmm0=m.s(ebp-0x70); //107E7CAF
    xmm4=_mm_sub_ss(xmm4,m.s(ebp-0xc0)); //107E7CB4
    xmm0=_mm_mul_ss(xmm0,xmm2); //107E7CBC
    compared_left=xmm5;compared_right=xmm4;compared_double=false; //107E7CC0
    xmm3=_mm_add_ss(xmm3,xmm0); //107E7CC3
    m.put(ebp-4,low(xmm3)); //107E7CC7
    if(compared_double?le64(compared_left,compared_right):le(compared_left,compared_right))goto label_107E7FBC; //107E7CCC
    compared_left=xmm6;compared_right=xmm5;compared_double=false; //107E7CD2
    if(compared_double?le64(compared_left,compared_right):le(compared_left,compared_right))goto label_107E7FBC; //107E7CD5
    xmm0=xmm1; //107E7CDB
    xmm0=_mm_mul_ss(xmm0,xmm1); //107E7CDE
    xmm1=xmm7; //107E7CE2
    xmm1=_mm_mul_ss(xmm1,xmm7); //107E7CE5
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7CE9
    xmm1=xmm3; //107E7CED
    xmm1=_mm_mul_ss(xmm1,xmm3); //107E7CF0
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7CF4
    xmm0=_mm_sqrt_ss(xmm0); //107E7CF8
    xmm0=_mm_add_ss(xmm0,constant_s(0x10d2dc9cu)); //107E7CFD
    xmm5=constant_s(0x10d2e170u); //107E7D05
    eax=m.word(ebp-0x38); //107E7D0D
    xmm5=_mm_div_ss(xmm5,xmm0); //107E7D10
    xmm1=m.s(eax+esi+0x18); //107E7D14
    xmm4=m.s(eax+esi+0x28); //107E7D1A
    xmm6=xmm5; //107E7D20
    xmm6=_mm_mul_ss(xmm6,m.s(ebp-0x10)); //107E7D23
    xmm7=xmm5; //107E7D28
    xmm7=_mm_mul_ss(xmm7,m.s(ebp-0xc)); //107E7D2B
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
    xmm0=_mm_sqrt_ss(xmm0); //107E7D95
    xmm0=_mm_add_ss(xmm0,constant_s(0x10d2dc9cu)); //107E7D9A
    xmm1=constant_s(0x10d2e170u); //107E7DA2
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
    xmm7=m.s(ebp-0x18); //107E7DE3
    xmm7=_mm_sub_ss(xmm7,m.s(ebp-0xc)); //107E7DE8
    xmm0=_mm_mul_ss(xmm0,xmm5); //107E7DED
    xmm5=m.s(ebp-8); //107E7DF1
    xmm5=_mm_sub_ss(xmm5,m.s(ebp-4)); //107E7DF6
    m.put(eax+esi+4,low(xmm2)); //107E7DFB
    xmm0=_mm_sub_ss(xmm0,xmm3); //107E7E01
    xmm2=_mm_mul_ss(xmm2,xmm6); //107E7E05
    xmm6=m.s(ebp-0x1c); //107E7E09
    xmm6=_mm_sub_ss(xmm6,m.s(ebp-0x10)); //107E7E0E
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
    xmm0=_mm_sqrt_ss(xmm0); //107E7E46
    xmm0=_mm_add_ss(xmm0,constant_s(0x10d2dc9cu)); //107E7E4B
    xmm1=constant_s(0x10d2e170u); //107E7E53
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
    xmm0=_mm_sqrt_ss(xmm0); //107E7ED8
    xmm0=_mm_add_ss(xmm0,constant_s(0x10d2dc9cu)); //107E7EDD
    xmm1=constant_s(0x10d2e170u); //107E7EE5
    eax=m.word(ebp-0x3c); //107E7EED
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
    xmm0=m.s(ebp-0x20); //107E7F4B
    xmm0=_mm_add_ss(xmm0,m.s(ebp-0xc)); //107E7F50
    m.put(esi+edi*8+0x28,low(xmm4)); //107E7F55
    m.put(esi+edi*8+0xc,low(xmm0)); //107E7F5B
    xmm0=m.s(ebp-0x24); //107E7F61
    xmm0=_mm_add_ss(xmm0,m.s(ebp-0x10)); //107E7F66
    m.put(esi+edi*8+0x1c,low(xmm0)); //107E7F6B
    xmm0=m.s(ebp-0x14); //107E7F71
    xmm0=_mm_add_ss(xmm0,m.s(ebp-4)); //107E7F76
    m.put(esi+edi*8+0x2c,low(xmm0)); //107E7F7B
    xmm0=m.s(ebp-0x18); //107E7F81
    xmm0=_mm_add_ss(xmm0,m.s(ebp-0x20)); //107E7F86
    m.put(eax+esi+0xc,low(xmm0)); //107E7F8B
    xmm0=m.s(ebp-0x1c); //107E7F91
    xmm0=_mm_add_ss(xmm0,m.s(ebp-0x24)); //107E7F96
    m.put(eax+esi+0x1c,low(xmm0)); //107E7F9B
    xmm0=m.s(ebp-8); //107E7FA1
    xmm0=_mm_add_ss(xmm0,m.s(ebp-0x14)); //107E7FA6
    m.put(eax+esi+0x2c,low(xmm0)); //107E7FAB
    eax=(eax&0xFFFFFF00u)|(1u&0xFFu); //107E7FB1
    return eax; //107E7FBB
label_107E7FBC:;
    eax&=0xFFFFFF00u; //107E7FBD
    return eax; //107E7FC6
}
U client_adjust(U index0,U index1,U index2,U target,U matrices,ClientFrame input,Memory& m,Common& common) {
    const auto frame=input.native;
    [[maybe_unused]] U eax{};
    [[maybe_unused]] U ebx{};
    [[maybe_unused]] U ecx{};
    [[maybe_unused]] U edx{};
    [[maybe_unused]] U esi{};
    [[maybe_unused]] U edi{};
    [[maybe_unused]] U esp=frame.stack_base;
    [[maybe_unused]] U ebp=frame.frame_pointer;
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] F xmm0{},xmm1{},xmm2{},xmm3{},xmm4{},xmm5{},xmm6{},xmm7{},compared_left{},compared_right{};
    [[maybe_unused]] bool compared_double=false;
    ebx=input.argument_base;ecx=index0;edx=index1;
    m.put(ebx+8,index2);m.put(ebx+0xC,target);m.put(ebx+0x10,matrices);
    eax=(edx+edx*2); //107E757A
    eax+=eax; //107E757D
    esi=(ecx+ecx*2); //107E757F
    edi=m.word(ebx+0x10); //107E7583
    esi<<=4u; //107E7586
    esi+=edi; //107E7589
    xmm5=m.s(edi+eax*8+0x2c); //107E758B
    xmm3=m.s(edi+eax*8+0xc); //107E7591
    xmm1=xmm5; //107E7597
    xmm1=_mm_sub_ss(xmm1,m.s(esi+0x2c)); //107E759A
    xmm4=m.s(edi+eax*8+0x1c); //107E759F
    xmm0=xmm3; //107E75A5
    xmm0=_mm_sub_ss(xmm0,m.s(esi+0xc)); //107E75A8
    xmm2=xmm4; //107E75AD
    eax=m.word(ebx+8); //107E75B0
    xmm2=_mm_sub_ss(xmm2,m.s(esi+0x1c)); //107E75B3
    m.put(ebp-4,low(xmm1)); //107E75B8
    m.put(ebp-0x2c,low(xmm3)); //107E75BD
    xmm1=xmm0; //107E75C2
    m.put(ebp-8,low(xmm0)); //107E75C5
    xmm1=_mm_mul_ss(xmm1,xmm0); //107E75CA
    eax=(eax+eax*2); //107E75CE
    eax<<=4u; //107E75D1
    xmm0=xmm2; //107E75D4
    m.put(ebp-0xc,low(xmm2)); //107E75D7
    xmm0=_mm_mul_ss(xmm0,xmm2); //107E75DC
    eax+=edi; //107E75E0
    m.put(ebp-0x28,low(xmm4)); //107E75E2
    m.put(ebp-0x24,low(xmm5)); //107E75E7
    xmm1=_mm_add_ss(xmm1,xmm0); //107E75EC
    xmm2=m.s(eax+0xc); //107E75F0
    xmm0=m.s(ebp-4); //107E75F5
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
    m.putf(ebp-0x40,xmm0,true); //107E7628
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
    xmm2=m.f(ebp-0x40,true); //107E765F
    xmm0=_mm_move_ss(xmm0,_mm_sqrt_ss(xmm0)); //107E7663
    m.putf(ebp-0x20,xmm0,true); //107E7667
    xmm0=xmm4; //107E766B
    xmm0=_mm_mul_ss(xmm0,xmm4); //107E766E
    xmm7=m.f(ebp-0x20,true); //107E7672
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
    xmm0=_mm_castpd_ps(_mm_mul_sd(_mm_castps_pd(xmm0),_mm_castps_pd(constant_p(0x10d2e4e8u)))); //107E769E
    compared_left=xmm1;compared_right=xmm0;compared_double=true; //107E76A6
    if(compared_double?above64(compared_left,compared_right):above(compared_left,compared_right))goto label_107E776A; //107E76AA
    xmm0=_mm_xor_ps(xmm0,xmm0); //107E76B0
    compared_left=xmm0;compared_right=xmm2;compared_double=false; //107E76B3
    if(ge(compared_left,compared_right))goto label_107E776A; //107E76B6
    compared_left=xmm0;compared_right=xmm7;compared_double=false; //107E76BC
    if(ge(compared_left,compared_right))goto label_107E776A; //107E76BF
    compared_left=xmm0;compared_right=xmm6;compared_double=false; //107E76C5
    if(ge(compared_left,compared_right))goto label_107E776A; //107E76C8
    xmm2=_mm_div_ss(xmm2,xmm6); //107E76CE
    xmm3=_mm_mul_ss(xmm3,xmm2); //107E76D2
    xmm4=_mm_mul_ss(xmm4,xmm2); //107E76D6
    xmm5=_mm_mul_ss(xmm5,xmm2); //107E76DA
    xmm2=m.s(ebp-8); //107E76DE
    xmm2=_mm_sub_ss(xmm2,xmm3); //107E76E3
    xmm3=m.s(ebp-0xc); //107E76E7
    xmm3=_mm_sub_ss(xmm3,xmm4); //107E76EC
    xmm4=m.s(ebp-4); //107E76F0
    xmm4=_mm_sub_ss(xmm4,xmm5); //107E76F5
    xmm1=xmm2; //107E76F9
    xmm0=xmm3; //107E76FC
    xmm1=_mm_mul_ss(xmm1,xmm2); //107E76FF
    xmm0=_mm_mul_ss(xmm0,xmm3); //107E7703
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7707
    xmm1=xmm4; //107E770B
    xmm1=_mm_mul_ss(xmm1,xmm4); //107E770E
    xmm0=_mm_add_ss(xmm0,xmm1); //107E7712
    xmm0=_mm_sqrt_ss(xmm0); //107E7716
    xmm0=_mm_add_ss(xmm0,constant_s(0x10d2dc9cu)); //107E771B
    xmm1=constant_s(0x10d2e170u); //107E7723
    eax=(ebp-0x1c); //107E772B
    esp-=4u;m.put(esp,edi); //107E772E
    esp-=4u;m.put(esp,eax); //107E772F
    eax=(ebp-0x2c); //107E7730
    xmm1=_mm_div_ss(xmm1,xmm0); //107E7733
    esp-=4u;m.put(esp,eax); //107E7737
    esp-=4u;m.put(esp,m.word(ebx+0xc)); //107E7738
    xmm2=_mm_mul_ss(xmm2,xmm1); //107E773B
    esp-=4u;m.put(esp,m.word(ebx+8)); //107E773F
    xmm3=_mm_mul_ss(xmm3,xmm1); //107E7742
    xmm4=_mm_mul_ss(xmm4,xmm1); //107E7746
    m.put(ebp-0x1c,low(xmm2)); //107E774A
    m.put(ebp-0x18,low(xmm3)); //107E774F
    m.put(ebp-0x14,low(xmm4)); //107E7754
    {const U a2=m.word(esp),a3=m.word(esp+4),a4=m.word(esp+8),a5=m.word(esp+12),a6=m.word(esp+16);const auto child=common.frame_for_call(0x107E7780u,0x107E7759u,frame.stack_base);eax=client_solve(ecx,edx,a2,a3,a4,a5,a6,{child,esp-8u},m,common);} //107E7759
    esp+=0x14u; //107E775E
    return eax; //107E7769
label_107E776A:;
    eax&=0xFFFFFF00u; //107E776B
    return eax; //107E7774
}
enum class AngleMath { Sin, Cos };
class AngleMemoryView {
    Memory& memory_;
    CandidateNativeAbiState* abi_;
    std::span<const std::uint8_t> stack_bytes(U token,U count) {
        return abi_?abi_->read_stack_bytes(token,count):memory_.bytes(token,count);
    }
public:
    explicit AngleMemoryView(Memory& memory,CandidateNativeAbiState* abi=nullptr)
        :memory_(memory),abi_(abi){}
    U stack_word(U token) {
        const auto value=stack_bytes(token,4);
        return U(value[0])|U(value[1])<<8|U(value[2])<<16|U(value[3])<<24;
    }
    F stack_s(U token){return scalar(stack_word(token));}
    F stack_p(U token) {
        const auto value=stack_bytes(token,8);std::uint64_t bits;
        std::memcpy(&bits,value.data(),8);return wide(bits);
    }
    F stack_f(U token,bool aligned=false) {
        if(aligned&&(token&15u))throw UnsupportedCandidateEntryStatePath("unaligned angle stack vector load");
        const auto value=stack_bytes(token,16);F bits;std::memcpy(&bits,value.data(),16);return bits;
    }
    void stack_put(U token,U value) {
        if(!abi_){memory_.put(token,value);return;}
        std::array<std::uint8_t,4> captured{};
        for(unsigned i=0;i<4;++i)captured[i]=static_cast<std::uint8_t>(value>>(i*8));
        abi_->write_stack_bytes(token,captured);
    }
    void stack_put64(U token,std::uint64_t value) {
        if(!abi_){memory_.put64(token,value);return;}
        std::array<std::uint8_t,8> captured{};std::memcpy(captured.data(),&value,8);
        abi_->write_stack_bytes(token,captured);
    }
    void stack_putf(U token,F value,bool aligned=false) {
        if(!abi_){memory_.putf(token,value,aligned);return;}
        if(aligned&&(token&15u))throw UnsupportedCandidateEntryStatePath("unaligned angle stack vector store");
        std::array<std::uint8_t,16> captured{};std::memcpy(captured.data(),&value,16);
        abi_->write_stack_bytes(token,captured);
    }
    F s(U token){return memory_.s(token);}
    void put(U token,U value){memory_.put(token,value);}
    void put64(U token,std::uint64_t value){memory_.put64(token,value);}
};
struct LocalAngleRegisters {U esp,ebp,ebx{},edi{},esi{};};
struct NativeAngleRegisters {
    CandidateNativeDeferredWord& esp;
    CandidateNativeDeferredWord& ebp;
    CandidateNativeDeferredWord& ebx;
    CandidateNativeDeferredWord& edi;
    CandidateNativeDeferredWord& esi;
};
template<class Registers,class Math>
void angle_vector_arithmetic(Registers& registers,AngleMemoryView& m,Math&& math) {
    auto& esp=registers.esp;auto& ebp=registers.ebp;auto& ebx=registers.ebx;
    auto& edi=registers.edi;auto& esi=registers.esi;
    U returned32{};
    F xmm0{},xmm1{},xmm2{},xmm3{},xmm4{},xmm5{},xmm6{},xmm7{};
    esi=m.stack_word(esp+0x98); //41574077
    edi=m.stack_word(esp+0x94); //4157407E
    ebx=m.stack_word(esp+0x90); //41574085
    ebp=m.stack_word(esp+0x8c); //4157408C
    xmm0=m.s(ebp); //41574093
    xmm0=_mm_mul_ss(xmm0,constant_s(0x4206d040u)); //41574098
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //415740A0
    m.stack_put64(esp+0x20,low64(xmm0)); //415740A4
    m.stack_put64(esp,low64(xmm0)); //415740AA
    returned32=math(AngleMath::Sin,0x415740AFu,std::bit_cast<double>(low64(xmm0))); //415740AF
    m.stack_put(esp+0x18,returned32); //415740B4
    xmm0=m.stack_s(esp+0x18); //415740B8
    m.stack_putf(esp+0x68,xmm0,false); //415740BE
    xmm0=m.stack_p(esp+0x20); //415740C3
    m.stack_put64(esp,low64(xmm0)); //415740C9
    returned32=math(AngleMath::Cos,0x415740CEu,std::bit_cast<double>(low64(xmm0))); //415740CE
    m.stack_put(esp+0x1c,returned32); //415740D3
    xmm0=m.stack_s(esp+0x1c); //415740D7
    m.stack_putf(esp+0x38,xmm0,false); //415740DD
    xmm0=m.s(ebp+4); //415740E2
    xmm0=_mm_mul_ss(xmm0,constant_s(0x4206d040u)); //415740E7
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //415740EF
    m.stack_put64(esp+0x20,low64(xmm0)); //415740F3
    m.stack_put64(esp,low64(xmm0)); //415740F9
    returned32=math(AngleMath::Sin,0x415740FEu,std::bit_cast<double>(low64(xmm0))); //415740FE
    m.stack_put(esp+8,returned32); //41574103
    xmm0=m.stack_s(esp+8); //41574107
    m.stack_putf(esp+0x58,xmm0,false); //4157410D
    xmm0=m.stack_p(esp+0x20); //41574112
    m.stack_put64(esp,low64(xmm0)); //41574118
    returned32=math(AngleMath::Cos,0x4157411Du,std::bit_cast<double>(low64(xmm0))); //4157411D
    m.stack_put(esp+0xc,returned32); //41574122
    xmm0=m.stack_s(esp+0xc); //41574126
    m.stack_putf(esp+0x48,xmm0,false); //4157412C
    xmm0=constant_s(0x4206d040u); //41574131
    xmm0=_mm_mul_ss(xmm0,m.s(ebp+8)); //41574139
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //4157413E
    m.stack_put64(esp+0x30,low64(xmm0)); //41574142
    m.stack_put64(esp,low64(xmm0)); //41574148
    returned32=math(AngleMath::Sin,0x4157414Du,std::bit_cast<double>(low64(xmm0))); //4157414D
    m.stack_put(esp+0x10,returned32); //41574152
    xmm0=m.stack_s(esp+0x10); //41574156
    m.stack_putf(esp+0x20,xmm0,false); //4157415C
    xmm0=m.stack_p(esp+0x30); //41574161
    m.stack_put64(esp,low64(xmm0)); //41574167
    returned32=math(AngleMath::Cos,0x4157416Cu,std::bit_cast<double>(low64(xmm0))); //4157416C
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
    xmm2=constant(0x4205a560u); //41574199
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
}
void angle_vectors(U angles,U output0,U output1,U output2,Frame frame,Memory& m,Extras& extras) {
    LocalAngleRegisters registers{frame.stack_base,frame.frame_pointer};
    m.put(registers.esp+0x8C,angles);m.put(registers.esp+0x90,output0);
    m.put(registers.esp+0x94,output1);m.put(registers.esp+0x98,output2);
    AngleMemoryView memory(m);
    angle_vector_arithmetic(registers,memory,[&](AngleMath operation,U,double argument){
        return operation==AngleMath::Sin?extras.sin_420338d0_binary32(argument):extras.cos_42030390_binary32(argument);
    });
    registers.esp+=0x78u; //41574233; existing body-policy API has no native POP/RET projection.
}
U angle_math_with_abi(AngleMath operation,U site,double argument,
    CandidateNativeAbiState& abi,Extras& extras) {
    const auto call=abi.begin_call(site,5);
    try {
        const auto context=abi.primitive_context(call);
        const U result=operation==AngleMath::Sin?
            extras.sin_420338d0_binary32_with_abi(argument,context):
            extras.cos_42030390_binary32_with_abi(argument,context);
        abi.complete_opaque_call(call);
        return result; // x87 ST0->FSTP32 representation; not a native EAX assignment.
    } catch(...) {abi.fail_opaque_call(call);throw;}
}
void angle_vectors_with_abi(const CandidateNativeCallBoundary& call,U parent_stack_origin,
    CandidateNativeAbiState& abi,Common& common,Extras& extras) {
    using Register=CandidateNativeRegister;
    (void)abi.primitive_context(call); // Validate the current issued source CALL.
    if(abi.reg(Register::Esp).read()!=call.entry_esp)
        throw UnsupportedCandidateEntryStatePath("angle entry does not share its actual CALL stack");
    abi.push_word(abi.reg(Register::Ebp).read()); //41574070
    abi.push_word(abi.reg(Register::Ebx).read()); //41574071
    abi.push_word(abi.reg(Register::Edi).read()); //41574072
    abi.push_word(abi.reg(Register::Esi).read()); //41574073
    abi.reg(Register::Esp)-=0x78u; //41574074
    const auto frame=common.frame_for_call(0x41574070u,call.instruction,parent_stack_origin);
    if(frame.stack_base!=abi.reg(Register::Esp).read()||frame.stack_base+0x8Cu!=call.pre_call_esp)
        throw UnsupportedCandidateEntryStatePath("angle frame does not share its actual argument cells");
    Memory ordinary_memory(abi.storage());AngleMemoryView memory(ordinary_memory,&abi);
    NativeAngleRegisters registers{abi.reg(Register::Esp),abi.reg(Register::Ebp),
        abi.reg(Register::Ebx),abi.reg(Register::Edi),abi.reg(Register::Esi)};
    angle_vector_arithmetic(registers,memory,[&](AngleMath operation,U site,double argument){
        return angle_math_with_abi(operation,site,argument,abi,extras);
    });
    abi.reg(Register::Esp)+=0x78u; //41574233
    abi.reg(Register::Esi)=abi.pop_word(); //41574236
    abi.reg(Register::Edi)=abi.pop_word(); //41574237
    abi.reg(Register::Ebx)=abi.pop_word(); //41574238
    abi.reg(Register::Ebp)=abi.pop_word(); //41574239
    abi.return_from_closed(call.return_eip,0); //4157423A, plain RET; caller owns ADD ESP,10.
}
U state_diagnostic0(Frame frame,Memory& m,Common& common) {
    [[maybe_unused]] U eax{};
    [[maybe_unused]] U ebx{};
    [[maybe_unused]] U ecx{};
    [[maybe_unused]] U edx{};
    [[maybe_unused]] U esi{};
    [[maybe_unused]] U edi{};
    [[maybe_unused]] U esp=frame.stack_base;
    [[maybe_unused]] U ebp=frame.frame_pointer;
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] F xmm0{},xmm1{},xmm2{},xmm3{},xmm4{},xmm5{},xmm6{},xmm7{},compared_left{},compared_right{};
    [[maybe_unused]] bool compared_double=false;
    esi=esp;
    m.put(esi+4,0xa045d7fbu); //41B65BB8
    m.put(esi,0x55f0ac0au); //41B65BBF
    eax=m.word(esi); //41B65BC5
    ecx=m.word(esi+4); //41B65BC7
    m.put(esi+0x64,ecx); //41B65BCA
    m.put(esi+0x60,eax); //41B65BCD
    m.put(esi+4,0xca35df9du); //41B65BD0
    m.put(esi,0x8c5239a0u); //41B65BD7
    eax=m.word(esi); //41B65BDD
    ecx=m.word(esi+4); //41B65BDF
    m.put(esi+0x6c,ecx); //41B65BE2
    m.put(esi+0x68,eax); //41B65BE5
    m.put(esi+4,0xcf268488u); //41B65BE8
    m.put(esi,0x1c92f367u); //41B65BEF
    eax=m.word(esi); //41B65BF5
    ecx=m.word(esi+4); //41B65BF7
    m.put(esi+4,ecx); //41B65BFA
    m.put(esi,eax); //41B65BFD
    m.put(esi+0x74,0xca35df9du); //41B65BFF
    m.put(esi+0x70,0x8c365cd0u); //41B65C06
    eax=m.word(esi+0x70); //41B65C0D
    ecx=m.word(esi+0x74); //41B65C10
    m.put(esi+0xc,ecx); //41B65C13
    m.put(esi+8,eax); //41B65C16
    eax=esi; //41B65C19
    m.put(esi+0x70,eax); //41B65C1B
    m.put(esi+0x74,0u); //41B65C1E
    ecx=m.word(esi+0x70); //41B65C25
    edx=m.word(esi+0x74); //41B65C28
    xmm0=m.f(esi+0x60,true); //41B65C2B
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B65C2F
    m.putf(esi+0x60,xmm0,true); //41B65C32
    m.put(esi+4,0xae4ad4dbu); //41B65C36
    m.put(esi,0x5fcda723u); //41B65C3D
    ecx=m.word(esi); //41B65C43
    edx=m.word(esi+4); //41B65C45
    m.put(esi+0x54,edx); //41B65C48
    m.put(esi+0x50,ecx); //41B65C4B
    m.put(esi+4,0xca35df9du); //41B65C4E
    m.put(esi,0x8c4439a9u); //41B65C55
    ecx=m.word(esi); //41B65C5B
    edx=m.word(esi+4); //41B65C5D
    m.put(esi+0x5c,edx); //41B65C60
    m.put(esi+0x58,ecx); //41B65C63
    m.put(esi+4,0xcf268488u); //41B65C66
    m.put(esi,0x1c92f367u); //41B65C6D
    ecx=m.word(esi); //41B65C73
    edx=m.word(esi+4); //41B65C75
    m.put(esi+4,edx); //41B65C78
    m.put(esi,ecx); //41B65C7B
    m.put(esi+0x74,0xca35df9du); //41B65C7D
    m.put(esi+0x70,0x8c365cd0u); //41B65C84
    ecx=m.word(esi+0x70); //41B65C8B
    edx=m.word(esi+0x74); //41B65C8E
    m.put(esi+0xc,edx); //41B65C91
    m.put(esi+8,ecx); //41B65C94
    m.put(esi+0x70,eax); //41B65C97
    m.put(esi+0x74,0u); //41B65C9A
    ecx=m.word(esi+0x70); //41B65CA1
    edx=m.word(esi+0x74); //41B65CA4
    xmm0=m.f(esi+0x50,true); //41B65CA7
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B65CAB
    m.putf(esi+0x50,xmm0,true); //41B65CAE
    m.put(esi+4,0xa34aebcbu); //41B65CB2
    m.put(esi,0x70f4ac0au); //41B65CB9
    ecx=m.word(esi); //41B65CBF
    edx=m.word(esi+4); //41B65CC1
    m.put(esi+0x74,edx); //41B65CC4
    m.put(esi+0x70,ecx); //41B65CC7
    m.put(esi+4,0xab5d9cf3u); //41B65CCA
    m.put(esi,0xe35f2fb9u); //41B65CD1
    ecx=m.word(esi); //41B65CD7
    edx=m.word(esi+4); //41B65CD9
    m.put(esi+0x7c,edx); //41B65CDC
    m.put(esi+0x78,ecx); //41B65CDF
    m.put(esi+4,0x10090390u); //41B65CE2
    m.put(esi,0x81168dd7u); //41B65CE9
    ecx=m.word(esi); //41B65CEF
    edx=m.word(esi+4); //41B65CF1
    m.put(esi+0x84,edx); //41B65CF4
    m.put(esi+0x80,ecx); //41B65CFA
    m.put(esi+4,0xf61ceb27u); //41B65D00
    m.put(esi,0xc07ad0ecu); //41B65D07
    ecx=m.word(esi); //41B65D0D
    edx=m.word(esi+4); //41B65D0F
    m.put(esi+0x8c,edx); //41B65D12
    m.put(esi+0x88,ecx); //41B65D18
    m.put(esi+4,0xcf268488u); //41B65D1E
    m.put(esi,0x1c92f367u); //41B65D25
    ecx=m.word(esi); //41B65D2B
    edx=m.word(esi+4); //41B65D2D
    m.put(esi+4,edx); //41B65D30
    m.put(esi,ecx); //41B65D33
    m.put(esi+0x34,0xca35df9du); //41B65D35
    m.put(esi+0x30,0x8c365cd0u); //41B65D3C
    ecx=m.word(esi+0x30); //41B65D43
    edx=m.word(esi+0x34); //41B65D46
    m.put(esi+0xc,edx); //41B65D49
    m.put(esi+8,ecx); //41B65D4C
    m.put(esi+0x34,0x796e6ae2u); //41B65D4F
    m.put(esi+0x30,0xce73eab9u); //41B65D56
    ecx=m.word(esi+0x30); //41B65D5D
    edx=m.word(esi+0x34); //41B65D60
    m.put(esi+0x14,edx); //41B65D63
    m.put(esi+0x10,ecx); //41B65D66
    m.put(esi+0x34,0xf61ceb27u); //41B65D69
    m.put(esi+0x30,0xc07ad082u); //41B65D70
    ecx=m.word(esi+0x30); //41B65D77
    edx=m.word(esi+0x34); //41B65D7A
    m.put(esi+0x1c,edx); //41B65D7D
    m.put(esi+0x18,ecx); //41B65D80
    m.put(esi+0x30,eax); //41B65D83
    m.put(esi+0x34,0u); //41B65D86
    ecx=m.word(esi+0x30); //41B65D8D
    edx=m.word(esi+0x34); //41B65D90
    xmm0=m.f(esi+0x70,true); //41B65D93
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B65D97
    m.putf(esi+0x70,xmm0,true); //41B65D9A
    xmm0=m.f(esi+0x80,true); //41B65D9E
    xmm0=_mm_xor_ps(xmm0,m.f(ecx+0x10)); //41B65DA5
    m.putf(esi+0x80,xmm0,true); //41B65DA9
    m.put(esi+4,0xbc03a4fbu); //41B65DB0
    m.put(esi,0x39b28042u); //41B65DB7
    ecx=m.word(esi); //41B65DBD
    edx=m.word(esi+4); //41B65DBF
    m.put(esi+0x34,edx); //41B65DC2
    m.put(esi+0x30,ecx); //41B65DC5
    m.put(esi+4,0xca35d5adu); //41B65DC8
    m.put(esi,0xac4535f0u); //41B65DCF
    ecx=m.word(esi); //41B65DD5
    edx=m.word(esi+4); //41B65DD7
    m.put(esi+0x3c,edx); //41B65DDA
    m.put(esi+0x38,ecx); //41B65DDD
    m.put(esi+4,0xcf268488u); //41B65DE0
    m.put(esi,0x1c92f367u); //41B65DE7
    ecx=m.word(esi); //41B65DED
    edx=m.word(esi+4); //41B65DEF
    m.put(esi+4,edx); //41B65DF2
    m.put(esi,ecx); //41B65DF5
    m.put(esi+0x4c,0xca35df9du); //41B65DF7
    m.put(esi+0x48,0x8c365cd0u); //41B65DFE
    ecx=m.word(esi+0x48); //41B65E05
    edx=m.word(esi+0x4c); //41B65E08
    m.put(esi+0xc,edx); //41B65E0B
    m.put(esi+8,ecx); //41B65E0E
    m.put(esi+0x48,eax); //41B65E11
    m.put(esi+0x4c,0u); //41B65E14
    eax=m.word(esi+0x48); //41B65E1B
    ecx=m.word(esi+0x4c); //41B65E1E
    xmm0=m.f(esi+0x30,true); //41B65E21
    xmm0=_mm_xor_ps(xmm0,m.f(eax)); //41B65E25
    m.putf(esi+0x30,xmm0,true); //41B65E28
    m.put(esi+0xa8,0xffffffffu); //41B65E2C
    eax=(esi+0x60); //41B65E36
    ecx=(esi+0x50); //41B65E39
    edx=(esi+0x70); //41B65E3C
    edi=(esi+0x30); //41B65E3F
    esp-=4u;m.put(esp,eax); //41B65E42
    esp-=4u;m.put(esp,ecx); //41B65E43
    esp-=4u;m.put(esp,edx); //41B65E44
    esp-=4u;m.put(esp,edi); //41B65E45
    edi=m.word(ebp+8); //41B65E46
    {const U a0=m.word(esp),a1=m.word(esp+4),a2=m.word(esp+8),a3=m.word(esp+12);common.format_41bc0660(a0,a1,a2,a3);} //41B65E49
    return edi;
}
U state_diagnostic1(Frame frame,Memory& m,Common& common) {
    [[maybe_unused]] U eax{};
    [[maybe_unused]] U ebx{};
    [[maybe_unused]] U ecx{};
    [[maybe_unused]] U edx{};
    [[maybe_unused]] U esi{};
    [[maybe_unused]] U edi{};
    [[maybe_unused]] U esp=frame.stack_base;
    [[maybe_unused]] U ebp=frame.frame_pointer;
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] F xmm0{},xmm1{},xmm2{},xmm3{},xmm4{},xmm5{},xmm6{},xmm7{},compared_left{},compared_right{};
    [[maybe_unused]] bool compared_double=false;
    esi=esp;
    m.put(esi+4,0xa045d7fbu); //41B65E8E
    m.put(esi,0x55f0ac0au); //41B65E95
    eax=m.word(esi); //41B65E9B
    ecx=m.word(esi+4); //41B65E9D
    m.put(esi+0x64,ecx); //41B65EA0
    m.put(esi+0x60,eax); //41B65EA3
    m.put(esi+4,0xca35df9du); //41B65EA6
    m.put(esi,0x8c5239a0u); //41B65EAD
    eax=m.word(esi); //41B65EB3
    ecx=m.word(esi+4); //41B65EB5
    m.put(esi+0x6c,ecx); //41B65EB8
    m.put(esi+0x68,eax); //41B65EBB
    m.put(esi+4,0xcf268488u); //41B65EBE
    m.put(esi,0x1c92f367u); //41B65EC5
    eax=m.word(esi); //41B65ECB
    ecx=m.word(esi+4); //41B65ECD
    m.put(esi+4,ecx); //41B65ED0
    m.put(esi,eax); //41B65ED3
    m.put(esi+0x74,0xca35df9du); //41B65ED5
    m.put(esi+0x70,0x8c365cd0u); //41B65EDC
    eax=m.word(esi+0x70); //41B65EE3
    ecx=m.word(esi+0x74); //41B65EE6
    m.put(esi+0xc,ecx); //41B65EE9
    m.put(esi+8,eax); //41B65EEC
    eax=esi; //41B65EEF
    m.put(esi+0x70,eax); //41B65EF1
    m.put(esi+0x74,0u); //41B65EF4
    ecx=m.word(esi+0x70); //41B65EFB
    edx=m.word(esi+0x74); //41B65EFE
    xmm0=m.f(esi+0x60,true); //41B65F01
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B65F05
    m.putf(esi+0x60,xmm0,true); //41B65F08
    m.put(esi+4,0xae4ad4dbu); //41B65F0C
    m.put(esi,0x5fcda723u); //41B65F13
    ecx=m.word(esi); //41B65F19
    edx=m.word(esi+4); //41B65F1B
    m.put(esi+0x54,edx); //41B65F1E
    m.put(esi+0x50,ecx); //41B65F21
    m.put(esi+4,0xca35df9du); //41B65F24
    m.put(esi,0x8c4439a9u); //41B65F2B
    ecx=m.word(esi); //41B65F31
    edx=m.word(esi+4); //41B65F33
    m.put(esi+0x5c,edx); //41B65F36
    m.put(esi+0x58,ecx); //41B65F39
    m.put(esi+4,0xcf268488u); //41B65F3C
    m.put(esi,0x1c92f367u); //41B65F43
    ecx=m.word(esi); //41B65F49
    edx=m.word(esi+4); //41B65F4B
    m.put(esi+4,edx); //41B65F4E
    m.put(esi,ecx); //41B65F51
    m.put(esi+0x74,0xca35df9du); //41B65F53
    m.put(esi+0x70,0x8c365cd0u); //41B65F5A
    ecx=m.word(esi+0x70); //41B65F61
    edx=m.word(esi+0x74); //41B65F64
    m.put(esi+0xc,edx); //41B65F67
    m.put(esi+8,ecx); //41B65F6A
    m.put(esi+0x70,eax); //41B65F6D
    m.put(esi+0x74,0u); //41B65F70
    ecx=m.word(esi+0x70); //41B65F77
    edx=m.word(esi+0x74); //41B65F7A
    xmm0=m.f(esi+0x50,true); //41B65F7D
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B65F81
    m.putf(esi+0x50,xmm0,true); //41B65F84
    m.put(esi+4,0xa34aebcbu); //41B65F88
    m.put(esi,0x70f4ac0au); //41B65F8F
    ecx=m.word(esi); //41B65F95
    edx=m.word(esi+4); //41B65F97
    m.put(esi+0x74,edx); //41B65F9A
    m.put(esi+0x70,ecx); //41B65F9D
    m.put(esi+4,0xab5d9cf3u); //41B65FA0
    m.put(esi,0xe35f2fb9u); //41B65FA7
    ecx=m.word(esi); //41B65FAD
    edx=m.word(esi+4); //41B65FAF
    m.put(esi+0x7c,edx); //41B65FB2
    m.put(esi+0x78,ecx); //41B65FB5
    m.put(esi+4,0x790b078bu); //41B65FB8
    m.put(esi,0x9a168dd7u); //41B65FBF
    ecx=m.word(esi); //41B65FC5
    edx=m.word(esi+4); //41B65FC7
    m.put(esi+0x84,edx); //41B65FCA
    m.put(esi+0x80,ecx); //41B65FD0
    m.put(esi+4,0xf61ceb27u); //41B65FD6
    m.put(esi,0xc07ad082u); //41B65FDD
    ecx=m.word(esi); //41B65FE3
    edx=m.word(esi+4); //41B65FE5
    m.put(esi+0x8c,edx); //41B65FE8
    m.put(esi+0x88,ecx); //41B65FEE
    m.put(esi+4,0xcf268488u); //41B65FF4
    m.put(esi,0x1c92f367u); //41B65FFB
    ecx=m.word(esi); //41B66001
    edx=m.word(esi+4); //41B66003
    m.put(esi+4,edx); //41B66006
    m.put(esi,ecx); //41B66009
    m.put(esi+0x34,0xca35df9du); //41B6600B
    m.put(esi+0x30,0x8c365cd0u); //41B66012
    ecx=m.word(esi+0x30); //41B66019
    edx=m.word(esi+0x34); //41B6601C
    m.put(esi+0xc,edx); //41B6601F
    m.put(esi+8,ecx); //41B66022
    m.put(esi+0x34,0x796e6ae2u); //41B66025
    m.put(esi+0x30,0xce73eab9u); //41B6602C
    ecx=m.word(esi+0x30); //41B66033
    edx=m.word(esi+0x34); //41B66036
    m.put(esi+0x14,edx); //41B66039
    m.put(esi+0x10,ecx); //41B6603C
    m.put(esi+0x34,0xf61ceb27u); //41B6603F
    m.put(esi+0x30,0xc07ad082u); //41B66046
    ecx=m.word(esi+0x30); //41B6604D
    edx=m.word(esi+0x34); //41B66050
    m.put(esi+0x1c,edx); //41B66053
    m.put(esi+0x18,ecx); //41B66056
    m.put(esi+0x30,eax); //41B66059
    m.put(esi+0x34,0u); //41B6605C
    ecx=m.word(esi+0x30); //41B66063
    edx=m.word(esi+0x34); //41B66066
    xmm0=m.f(esi+0x70,true); //41B66069
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B6606D
    m.putf(esi+0x70,xmm0,true); //41B66070
    xmm0=m.f(esi+0x80,true); //41B66074
    xmm0=_mm_xor_ps(xmm0,m.f(ecx+0x10)); //41B6607B
    m.putf(esi+0x80,xmm0,true); //41B6607F
    m.put(esi+4,0xbc03a4fbu); //41B66086
    m.put(esi,0x39b28042u); //41B6608D
    ecx=m.word(esi); //41B66093
    edx=m.word(esi+4); //41B66095
    m.put(esi+0x34,edx); //41B66098
    m.put(esi+0x30,ecx); //41B6609B
    m.put(esi+4,0xca35d5adu); //41B6609E
    m.put(esi,0xac4535f0u); //41B660A5
    ecx=m.word(esi); //41B660AB
    edx=m.word(esi+4); //41B660AD
    m.put(esi+0x3c,edx); //41B660B0
    m.put(esi+0x38,ecx); //41B660B3
    m.put(esi+4,0xcf268488u); //41B660B6
    m.put(esi,0x1c92f367u); //41B660BD
    ecx=m.word(esi); //41B660C3
    edx=m.word(esi+4); //41B660C5
    m.put(esi+4,edx); //41B660C8
    m.put(esi,ecx); //41B660CB
    m.put(esi+0x4c,0xca35df9du); //41B660CD
    m.put(esi+0x48,0x8c365cd0u); //41B660D4
    ecx=m.word(esi+0x48); //41B660DB
    edx=m.word(esi+0x4c); //41B660DE
    m.put(esi+0xc,edx); //41B660E1
    m.put(esi+8,ecx); //41B660E4
    m.put(esi+0x48,eax); //41B660E7
    m.put(esi+0x4c,0u); //41B660EA
    eax=m.word(esi+0x48); //41B660F1
    ecx=m.word(esi+0x4c); //41B660F4
    xmm0=m.f(esi+0x30,true); //41B660F7
    xmm0=_mm_xor_ps(xmm0,m.f(eax)); //41B660FB
    m.putf(esi+0x30,xmm0,true); //41B660FE
    m.put(esi+0xa8,0xffffffffu); //41B66102
    eax=(esi+0x60); //41B6610C
    ecx=(esi+0x50); //41B6610F
    edx=(esi+0x70); //41B66112
    edi=(esi+0x30); //41B66115
    esp-=4u;m.put(esp,eax); //41B66118
    esp-=4u;m.put(esp,ecx); //41B66119
    esp-=4u;m.put(esp,edx); //41B6611A
    esp-=4u;m.put(esp,edi); //41B6611B
    edi=m.word(ebp+8); //41B6611C
    {const U a0=m.word(esp),a1=m.word(esp+4),a2=m.word(esp+8),a3=m.word(esp+12);common.format_41bc0660(a0,a1,a2,a3);} //41B6611F
    return edi;
}
U state_diagnostic2(Frame frame,Memory& m,Common& common) {
    [[maybe_unused]] U eax{};
    [[maybe_unused]] U ebx{};
    [[maybe_unused]] U ecx{};
    [[maybe_unused]] U edx{};
    [[maybe_unused]] U esi{};
    [[maybe_unused]] U edi{};
    [[maybe_unused]] U esp=frame.stack_base;
    [[maybe_unused]] U ebp=frame.frame_pointer;
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] F xmm0{},xmm1{},xmm2{},xmm3{},xmm4{},xmm5{},xmm6{},xmm7{},compared_left{},compared_right{};
    [[maybe_unused]] bool compared_double=false;
    esi=esp;
    m.put(esi+4,0xbc4fe8e4u); //41B66196
    m.put(esi,0x73d1ac0au); //41B6619D
    eax=m.word(esi); //41B661A3
    ecx=m.word(esi+4); //41B661A5
    m.put(esi+0x74,ecx); //41B661A8
    m.put(esi+0x70,eax); //41B661AB
    m.put(esi+4,0xca35df9du); //41B661AE
    m.put(esi,0x8c5833b9u); //41B661B5
    eax=m.word(esi); //41B661BB
    ecx=m.word(esi+4); //41B661BD
    m.put(esi+0x7c,ecx); //41B661C0
    m.put(esi+0x78,eax); //41B661C3
    m.put(esi+4,0xcf268488u); //41B661C6
    m.put(esi,0x1c92f367u); //41B661CD
    eax=m.word(esi); //41B661D3
    ecx=m.word(esi+4); //41B661D5
    m.put(esi+4,ecx); //41B661D8
    m.put(esi,eax); //41B661DB
    m.put(esi+0x64,0xca35df9du); //41B661DD
    m.put(esi+0x60,0x8c365cd0u); //41B661E4
    eax=m.word(esi+0x60); //41B661EB
    ecx=m.word(esi+0x64); //41B661EE
    m.put(esi+0xc,ecx); //41B661F1
    m.put(esi+8,eax); //41B661F4
    eax=esi; //41B661F7
    m.put(esi+0x60,eax); //41B661F9
    m.put(esi+0x64,0u); //41B661FC
    ecx=m.word(esi+0x60); //41B66203
    edx=m.word(esi+0x64); //41B66206
    xmm0=m.f(esi+0x70,true); //41B66209
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B6620D
    m.putf(esi+0x70,xmm0,true); //41B66210
    m.put(esi+4,0x8a43f7e9u); //41B66214
    m.put(esi,0x5ecda723u); //41B6621B
    ecx=m.word(esi); //41B66221
    edx=m.word(esi+4); //41B66223
    m.put(esi+0x64,edx); //41B66226
    m.put(esi+0x60,ecx); //41B66229
    m.put(esi+4,0xca35dfe4u); //41B6622C
    m.put(esi,0xf85f28beu); //41B66233
    ecx=m.word(esi); //41B66239
    edx=m.word(esi+4); //41B6623B
    m.put(esi+0x6c,edx); //41B6623E
    m.put(esi+0x68,ecx); //41B66241
    m.put(esi+4,0xcf268488u); //41B66244
    m.put(esi,0x1c92f367u); //41B6624B
    ecx=m.word(esi); //41B66251
    edx=m.word(esi+4); //41B66253
    m.put(esi+4,edx); //41B66256
    m.put(esi,ecx); //41B66259
    m.put(esi+0x54,0xca35df9du); //41B6625B
    m.put(esi+0x50,0x8c365cd0u); //41B66262
    ecx=m.word(esi+0x50); //41B66269
    edx=m.word(esi+0x54); //41B6626C
    m.put(esi+0xc,edx); //41B6626F
    m.put(esi+8,ecx); //41B66272
    m.put(esi+0x50,eax); //41B66275
    m.put(esi+0x54,0u); //41B66278
    ecx=m.word(esi+0x50); //41B6627F
    edx=m.word(esi+0x54); //41B66282
    xmm0=m.f(esi+0x60,true); //41B66285
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B66289
    m.putf(esi+0x60,xmm0,true); //41B6628C
    m.put(esi+4,0xbc4fe8e4u); //41B66290
    m.put(esi,0x73d1ac0au); //41B66297
    ecx=m.word(esi); //41B6629D
    edx=m.word(esi+4); //41B6629F
    m.put(esi+0x54,edx); //41B662A2
    m.put(esi+0x50,ecx); //41B662A5
    m.put(esi+4,0xca35df9du); //41B662A8
    m.put(esi,0x8c5833b9u); //41B662AF
    ecx=m.word(esi); //41B662B5
    edx=m.word(esi+4); //41B662B7
    m.put(esi+0x5c,edx); //41B662BA
    m.put(esi+0x58,ecx); //41B662BD
    m.put(esi+4,0xcf268488u); //41B662C0
    m.put(esi,0x1c92f367u); //41B662C7
    ecx=m.word(esi); //41B662CD
    edx=m.word(esi+4); //41B662CF
    m.put(esi+4,edx); //41B662D2
    m.put(esi,ecx); //41B662D5
    m.put(esi+0x34,0xca35df9du); //41B662D7
    m.put(esi+0x30,0x8c365cd0u); //41B662DE
    ecx=m.word(esi+0x30); //41B662E5
    edx=m.word(esi+0x34); //41B662E8
    m.put(esi+0xc,edx); //41B662EB
    m.put(esi+8,ecx); //41B662EE
    m.put(esi+0x30,eax); //41B662F1
    m.put(esi+0x34,0u); //41B662F4
    ecx=m.word(esi+0x30); //41B662FB
    edx=m.word(esi+0x34); //41B662FE
    xmm0=m.f(esi+0x50,true); //41B66301
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B66305
    m.putf(esi+0x50,xmm0,true); //41B66308
    m.put(esi+4,0xbc03a4fbu); //41B6630C
    m.put(esi,0x39b28042u); //41B66313
    ecx=m.word(esi); //41B66319
    edx=m.word(esi+4); //41B6631B
    m.put(esi+0x34,edx); //41B6631E
    m.put(esi+0x30,ecx); //41B66321
    m.put(esi+4,0xca35d5adu); //41B66324
    m.put(esi,0xac4535f0u); //41B6632B
    ecx=m.word(esi); //41B66331
    edx=m.word(esi+4); //41B66333
    m.put(esi+0x3c,edx); //41B66336
    m.put(esi+0x38,ecx); //41B66339
    m.put(esi+4,0xcf268488u); //41B6633C
    m.put(esi,0x1c92f367u); //41B66343
    ecx=m.word(esi); //41B66349
    edx=m.word(esi+4); //41B6634B
    m.put(esi+4,edx); //41B6634E
    m.put(esi,ecx); //41B66351
    m.put(esi+0x4c,0xca35df9du); //41B66353
    m.put(esi+0x48,0x8c365cd0u); //41B6635A
    ecx=m.word(esi+0x48); //41B66361
    edx=m.word(esi+0x4c); //41B66364
    m.put(esi+0xc,edx); //41B66367
    m.put(esi+8,ecx); //41B6636A
    m.put(esi+0x48,eax); //41B6636D
    m.put(esi+0x4c,0u); //41B66370
    eax=m.word(esi+0x48); //41B66377
    ecx=m.word(esi+0x4c); //41B6637A
    xmm0=m.f(esi+0x30,true); //41B6637D
    xmm0=_mm_xor_ps(xmm0,m.f(eax)); //41B66381
    m.putf(esi+0x30,xmm0,true); //41B66384
    m.put(esi+0xa8,0xffffffffu); //41B66388
    eax=(esi+0x70); //41B66392
    ecx=(esi+0x60); //41B66395
    edx=(esi+0x50); //41B66398
    edi=(esi+0x30); //41B6639B
    esp-=4u;m.put(esp,eax); //41B6639E
    esp-=4u;m.put(esp,ecx); //41B6639F
    esp-=4u;m.put(esp,edx); //41B663A0
    esp-=4u;m.put(esp,edi); //41B663A1
    edi=m.word(ebp+8); //41B663A2
    {const U a0=m.word(esp),a1=m.word(esp+4),a2=m.word(esp+8),a3=m.word(esp+12);common.format_41bc0660(a0,a1,a2,a3);} //41B663A5
    return edi;
}
U state_diagnostic3(Frame frame,Memory& m,Common& common) {
    [[maybe_unused]] U eax{};
    [[maybe_unused]] U ebx{};
    [[maybe_unused]] U ecx{};
    [[maybe_unused]] U edx{};
    [[maybe_unused]] U esi{};
    [[maybe_unused]] U edi{};
    [[maybe_unused]] U esp=frame.stack_base;
    [[maybe_unused]] U ebp=frame.frame_pointer;
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] F xmm0{},xmm1{},xmm2{},xmm3{},xmm4{},xmm5{},xmm6{},xmm7{},compared_left{},compared_right{};
    [[maybe_unused]] bool compared_double=false;
    esi=esp;
    m.put(esi+4,0xa847e8eeu); //41B66562
    m.put(esi,0x78f39603u); //41B66569
    eax=m.word(esi); //41B6656F
    ecx=m.word(esi+4); //41B66571
    m.put(esi+0x74,ecx); //41B66574
    m.put(esi+0x70,eax); //41B66577
    m.put(esi+4,0xca35df9du); //41B6657A
    m.put(esi,0x8c365cd0u); //41B66581
    eax=m.word(esi); //41B66587
    ecx=m.word(esi+4); //41B66589
    m.put(esi+0x7c,ecx); //41B6658C
    m.put(esi+0x78,eax); //41B6658F
    m.put(esi+4,0xcf268488u); //41B66592
    m.put(esi,0x1c92f367u); //41B66599
    eax=m.word(esi); //41B6659F
    ecx=m.word(esi+4); //41B665A1
    m.put(esi+4,ecx); //41B665A4
    m.put(esi,eax); //41B665A7
    m.put(esi+0x64,0xca35df9du); //41B665A9
    m.put(esi+0x60,0x8c365cd0u); //41B665B0
    eax=m.word(esi+0x60); //41B665B7
    ecx=m.word(esi+0x64); //41B665BA
    m.put(esi+0xc,ecx); //41B665BD
    m.put(esi+8,eax); //41B665C0
    eax=esi; //41B665C3
    m.put(esi+0x60,eax); //41B665C5
    m.put(esi+0x64,0u); //41B665C8
    ecx=m.word(esi+0x60); //41B665CF
    edx=m.word(esi+0x64); //41B665D2
    xmm0=m.f(esi+0x70,true); //41B665D5
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B665D9
    m.putf(esi+0x70,xmm0,true); //41B665DC
    m.put(esi+4,0x9f43f7e9u); //41B665E0
    m.put(esi,0x5ecda723u); //41B665E7
    ecx=m.word(esi); //41B665ED
    edx=m.word(esi+4); //41B665EF
    m.put(esi+0x64,edx); //41B665F2
    m.put(esi+0x60,ecx); //41B665F5
    m.put(esi+4,0xca35dfefu); //41B665F8
    m.put(esi,0xe94f3dbcu); //41B665FF
    ecx=m.word(esi); //41B66605
    edx=m.word(esi+4); //41B66607
    m.put(esi+0x6c,edx); //41B6660A
    m.put(esi+0x68,ecx); //41B6660D
    m.put(esi+4,0xcf268488u); //41B66610
    m.put(esi,0x1c92f367u); //41B66617
    ecx=m.word(esi); //41B6661D
    edx=m.word(esi+4); //41B6661F
    m.put(esi+4,edx); //41B66622
    m.put(esi,ecx); //41B66625
    m.put(esi+0x54,0xca35df9du); //41B66627
    m.put(esi+0x50,0x8c365cd0u); //41B6662E
    ecx=m.word(esi+0x50); //41B66635
    edx=m.word(esi+0x54); //41B66638
    m.put(esi+0xc,edx); //41B6663B
    m.put(esi+8,ecx); //41B6663E
    m.put(esi+0x50,eax); //41B66641
    m.put(esi+0x54,0u); //41B66644
    ecx=m.word(esi+0x50); //41B6664B
    edx=m.word(esi+0x54); //41B6664E
    xmm0=m.f(esi+0x60,true); //41B66651
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B66655
    m.putf(esi+0x60,xmm0,true); //41B66658
    m.put(esi+4,0xae53f7e1u); //41B6665C
    m.put(esi,0x4ae69620u); //41B66663
    ecx=m.word(esi); //41B66669
    edx=m.word(esi+4); //41B6666B
    m.put(esi+0x54,edx); //41B6666E
    m.put(esi+0x50,ecx); //41B66671
    m.put(esi+4,0xca46baf1u); //41B66674
    m.put(esi,0xeb581dbcu); //41B6667B
    ecx=m.word(esi); //41B66681
    edx=m.word(esi+4); //41B66683
    m.put(esi+0x5c,edx); //41B66686
    m.put(esi+0x58,ecx); //41B66689
    m.put(esi+4,0xcf268488u); //41B6668C
    m.put(esi,0x1c92f367u); //41B66693
    ecx=m.word(esi); //41B66699
    edx=m.word(esi+4); //41B6669B
    m.put(esi+4,edx); //41B6669E
    m.put(esi,ecx); //41B666A1
    m.put(esi+0x34,0xca35df9du); //41B666A3
    m.put(esi+0x30,0x8c365cd0u); //41B666AA
    ecx=m.word(esi+0x30); //41B666B1
    edx=m.word(esi+0x34); //41B666B4
    m.put(esi+0xc,edx); //41B666B7
    m.put(esi+8,ecx); //41B666BA
    m.put(esi+0x30,eax); //41B666BD
    m.put(esi+0x34,0u); //41B666C0
    ecx=m.word(esi+0x30); //41B666C7
    edx=m.word(esi+0x34); //41B666CA
    xmm0=m.f(esi+0x50,true); //41B666CD
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B666D1
    m.putf(esi+0x50,xmm0,true); //41B666D4
    m.put(esi+4,0xbc03a4fbu); //41B666D8
    m.put(esi,0x39b28042u); //41B666DF
    ecx=m.word(esi); //41B666E5
    edx=m.word(esi+4); //41B666E7
    m.put(esi+0x34,edx); //41B666EA
    m.put(esi+0x30,ecx); //41B666ED
    m.put(esi+4,0xca35d5adu); //41B666F0
    m.put(esi,0xac4535f0u); //41B666F7
    ecx=m.word(esi); //41B666FD
    edx=m.word(esi+4); //41B666FF
    m.put(esi+0x3c,edx); //41B66702
    m.put(esi+0x38,ecx); //41B66705
    m.put(esi+4,0xcf268488u); //41B66708
    m.put(esi,0x1c92f367u); //41B6670F
    ecx=m.word(esi); //41B66715
    edx=m.word(esi+4); //41B66717
    m.put(esi+4,edx); //41B6671A
    m.put(esi,ecx); //41B6671D
    m.put(esi+0x4c,0xca35df9du); //41B6671F
    m.put(esi+0x48,0x8c365cd0u); //41B66726
    ecx=m.word(esi+0x48); //41B6672D
    edx=m.word(esi+0x4c); //41B66730
    m.put(esi+0xc,edx); //41B66733
    m.put(esi+8,ecx); //41B66736
    m.put(esi+0x48,eax); //41B66739
    m.put(esi+0x4c,0u); //41B6673C
    eax=m.word(esi+0x48); //41B66743
    ecx=m.word(esi+0x4c); //41B66746
    xmm0=m.f(esi+0x30,true); //41B66749
    xmm0=_mm_xor_ps(xmm0,m.f(eax)); //41B6674D
    m.putf(esi+0x30,xmm0,true); //41B66750
    m.put(esi+0xa8,0xffffffffu); //41B66754
    eax=(esi+0x70); //41B6675E
    ecx=(esi+0x60); //41B66761
    edx=(esi+0x50); //41B66764
    edi=(esi+0x30); //41B66767
    esp-=4u;m.put(esp,eax); //41B6676A
    esp-=4u;m.put(esp,ecx); //41B6676B
    esp-=4u;m.put(esp,edx); //41B6676C
    esp-=4u;m.put(esp,edi); //41B6676D
    edi=m.word(ebp+8); //41B6676E
    {const U a0=m.word(esp),a1=m.word(esp+4),a2=m.word(esp+8),a3=m.word(esp+12);common.format_41bc0660(a0,a1,a2,a3);} //41B66771
    return edi;
}
void process_diagnostic(Frame frame,Memory& m,Common& common) {
    [[maybe_unused]] U eax{};
    [[maybe_unused]] U ebx{};
    [[maybe_unused]] U ecx{};
    [[maybe_unused]] U edx{};
    [[maybe_unused]] U esi{};
    [[maybe_unused]] U edi{};
    [[maybe_unused]] U esp=frame.stack_base;
    [[maybe_unused]] U ebp=frame.frame_pointer;
    [[maybe_unused]] U returned32{};
    [[maybe_unused]] F xmm0{},xmm1{},xmm2{},xmm3{},xmm4{},xmm5{},xmm6{},xmm7{},compared_left{},compared_right{};
    [[maybe_unused]] bool compared_double=false;
    esi=esp;
    m.put(esi+4,0xbb4ee3e1u); //41B6D1F7
    m.put(esi,0x50faac0au); //41B6D1FE
    eax=m.word(esi); //41B6D204
    ecx=m.word(esi+4); //41B6D206
    m.put(esi+0xa4,ecx); //41B6D209
    m.put(esi+0xa0,eax); //41B6D20F
    m.put(esi+4,0xa352b6efu); //41B6D215
    m.put(esi,0xc35132b9u); //41B6D21C
    eax=m.word(esi); //41B6D222
    ecx=m.word(esi+4); //41B6D224
    m.put(esi+0xac,ecx); //41B6D227
    m.put(esi+0xa8,eax); //41B6D22D
    m.put(esi+4,0x796e6ae2u); //41B6D233
    m.put(esi,0xce73ead7u); //41B6D23A
    eax=m.word(esi); //41B6D240
    ecx=m.word(esi+4); //41B6D242
    m.put(esi+0xb4,ecx); //41B6D245
    m.put(esi+0xb0,eax); //41B6D24B
    m.put(esi+4,0xf61ceb27u); //41B6D251
    m.put(esi,0xc07ad082u); //41B6D258
    eax=m.word(esi); //41B6D25E
    ecx=m.word(esi+4); //41B6D260
    m.put(esi+0xbc,ecx); //41B6D263
    m.put(esi+0xb8,eax); //41B6D269
    m.put(esi+4,0xcf268488u); //41B6D26F
    m.put(esi,0x1c92f367u); //41B6D276
    eax=m.word(esi); //41B6D27C
    ecx=m.word(esi+4); //41B6D27E
    m.put(esi+4,ecx); //41B6D281
    m.put(esi,eax); //41B6D284
    m.put(esi+0x64,0xca35df9du); //41B6D286
    m.put(esi+0x60,0x8c365cd0u); //41B6D28D
    eax=m.word(esi+0x60); //41B6D294
    ecx=m.word(esi+0x64); //41B6D297
    m.put(esi+0xc,ecx); //41B6D29A
    m.put(esi+8,eax); //41B6D29D
    m.put(esi+0x64,0x796e6ae2u); //41B6D2A0
    m.put(esi+0x60,0xce73eab9u); //41B6D2A7
    eax=m.word(esi+0x60); //41B6D2AE
    ecx=m.word(esi+0x64); //41B6D2B1
    m.put(esi+0x14,ecx); //41B6D2B4
    m.put(esi+0x10,eax); //41B6D2B7
    m.put(esi+0x64,0xf61ceb27u); //41B6D2BA
    m.put(esi+0x60,0xc07ad082u); //41B6D2C1
    eax=m.word(esi+0x60); //41B6D2C8
    ecx=m.word(esi+0x64); //41B6D2CB
    m.put(esi+0x1c,ecx); //41B6D2CE
    m.put(esi+0x18,eax); //41B6D2D1
    eax=esi; //41B6D2D4
    m.put(esi+0x60,eax); //41B6D2D6
    m.put(esi+0x64,0u); //41B6D2D9
    ecx=m.word(esi+0x60); //41B6D2E0
    edx=m.word(esi+0x64); //41B6D2E3
    xmm0=m.f(esi+0xa0,true); //41B6D2E6
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B6D2ED
    m.putf(esi+0xa0,xmm0,true); //41B6D2F0
    xmm0=m.f(esi+0xb0,true); //41B6D2F7
    xmm0=_mm_xor_ps(xmm0,m.f(ecx+0x10)); //41B6D2FE
    m.putf(esi+0xb0,xmm0,true); //41B6D302
    m.put(esi+4,0x8e43f7e9u); //41B6D309
    m.put(esi,0x5ecda723u); //41B6D310
    ecx=m.word(esi); //41B6D316
    edx=m.word(esi+4); //41B6D318
    m.put(esi+0x64,edx); //41B6D31B
    m.put(esi+0x60,ecx); //41B6D31E
    m.put(esi+4,0xad5bb6e9u); //41B6D321
    m.put(esi,0xed5b35beu); //41B6D328
    ecx=m.word(esi); //41B6D32E
    edx=m.word(esi+4); //41B6D330
    m.put(esi+0x6c,edx); //41B6D333
    m.put(esi+0x68,ecx); //41B6D336
    m.put(esi+4,0x796e6ae2u); //41B6D339
    m.put(esi,0xce73eab9u); //41B6D340
    ecx=m.word(esi); //41B6D346
    edx=m.word(esi+4); //41B6D348
    m.put(esi+0x74,edx); //41B6D34B
    m.put(esi+0x70,ecx); //41B6D34E
    m.put(esi+4,0xf61ceb27u); //41B6D351
    m.put(esi,0xc07ad082u); //41B6D358
    ecx=m.word(esi); //41B6D35E
    edx=m.word(esi+4); //41B6D360
    m.put(esi+0x7c,edx); //41B6D363
    m.put(esi+0x78,ecx); //41B6D366
    m.put(esi+4,0xcf268488u); //41B6D369
    m.put(esi,0x1c92f367u); //41B6D370
    ecx=m.word(esi); //41B6D376
    edx=m.word(esi+4); //41B6D378
    m.put(esi+4,edx); //41B6D37B
    m.put(esi,ecx); //41B6D37E
    m.put(esi+0x34,0xca35df9du); //41B6D380
    m.put(esi+0x30,0x8c365cd0u); //41B6D387
    ecx=m.word(esi+0x30); //41B6D38E
    edx=m.word(esi+0x34); //41B6D391
    m.put(esi+0xc,edx); //41B6D394
    m.put(esi+8,ecx); //41B6D397
    m.put(esi+0x34,0x796e6ae2u); //41B6D39A
    m.put(esi+0x30,0xce73eab9u); //41B6D3A1
    ecx=m.word(esi+0x30); //41B6D3A8
    edx=m.word(esi+0x34); //41B6D3AB
    m.put(esi+0x14,edx); //41B6D3AE
    m.put(esi+0x10,ecx); //41B6D3B1
    m.put(esi+0x34,0xf61ceb27u); //41B6D3B4
    m.put(esi+0x30,0xc07ad082u); //41B6D3BB
    ecx=m.word(esi+0x30); //41B6D3C2
    edx=m.word(esi+0x34); //41B6D3C5
    m.put(esi+0x1c,edx); //41B6D3C8
    m.put(esi+0x18,ecx); //41B6D3CB
    m.put(esi+0x30,eax); //41B6D3CE
    m.put(esi+0x34,0u); //41B6D3D1
    ecx=m.word(esi+0x30); //41B6D3D8
    edx=m.word(esi+0x34); //41B6D3DB
    xmm0=m.f(esi+0x60,true); //41B6D3DE
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B6D3E2
    m.putf(esi+0x60,xmm0,true); //41B6D3E5
    xmm0=m.f(esi+0x70,true); //41B6D3E9
    xmm0=_mm_xor_ps(xmm0,m.f(ecx+0x10)); //41B6D3ED
    m.putf(esi+0x70,xmm0,true); //41B6D3F1
    m.put(esi+4,0xa642f1fcu); //41B6D3F5
    m.put(esi,0x4fe2ac0au); //41B6D3FC
    ecx=m.word(esi); //41B6D402
    edx=m.word(esi+4); //41B6D404
    m.put(esi+0x34,edx); //41B6D407
    m.put(esi+0x30,ecx); //41B6D40A
    m.put(esi+4,0xca35df9du); //41B6D40D
    m.put(esi,0xfe5214bfu); //41B6D414
    ecx=m.word(esi); //41B6D41A
    edx=m.word(esi+4); //41B6D41C
    m.put(esi+0x3c,edx); //41B6D41F
    m.put(esi+0x38,ecx); //41B6D422
    m.put(esi+4,0xcf268488u); //41B6D425
    m.put(esi,0x1c92f367u); //41B6D42C
    ecx=m.word(esi); //41B6D432
    edx=m.word(esi+4); //41B6D434
    m.put(esi+4,edx); //41B6D437
    m.put(esi,ecx); //41B6D43A
    m.put(esi+0x54,0xca35df9du); //41B6D43C
    m.put(esi+0x50,0x8c365cd0u); //41B6D443
    ecx=m.word(esi+0x50); //41B6D44A
    edx=m.word(esi+0x54); //41B6D44D
    m.put(esi+0xc,edx); //41B6D450
    m.put(esi+8,ecx); //41B6D453
    m.put(esi+0x50,eax); //41B6D456
    m.put(esi+0x54,0u); //41B6D459
    ecx=m.word(esi+0x50); //41B6D460
    edx=m.word(esi+0x54); //41B6D463
    xmm0=m.f(esi+0x30,true); //41B6D466
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41B6D46A
    m.putf(esi+0x30,xmm0,true); //41B6D46D
    m.put(esi+4,0xbc03a4fbu); //41B6D471
    m.put(esi,0x39b28042u); //41B6D478
    ecx=m.word(esi); //41B6D47E
    edx=m.word(esi+4); //41B6D480
    m.put(esi+0x54,edx); //41B6D483
    m.put(esi+0x50,ecx); //41B6D486
    m.put(esi+4,0xca35d5adu); //41B6D489
    m.put(esi,0xac4535f0u); //41B6D490
    ecx=m.word(esi); //41B6D496
    edx=m.word(esi+4); //41B6D498
    m.put(esi+0x5c,edx); //41B6D49B
    m.put(esi+0x58,ecx); //41B6D49E
    m.put(esi+4,0xcf268488u); //41B6D4A1
    m.put(esi,0x1c92f367u); //41B6D4A8
    ecx=m.word(esi); //41B6D4AE
    edx=m.word(esi+4); //41B6D4B0
    m.put(esi+4,edx); //41B6D4B3
    m.put(esi,ecx); //41B6D4B6
    m.put(esi+0x44,0xca35df9du); //41B6D4B8
    m.put(esi+0x40,0x8c365cd0u); //41B6D4BF
    ecx=m.word(esi+0x40); //41B6D4C6
    edx=m.word(esi+0x44); //41B6D4C9
    m.put(esi+0xc,edx); //41B6D4CC
    m.put(esi+8,ecx); //41B6D4CF
    m.put(esi+0x40,eax); //41B6D4D2
    m.put(esi+0x44,0u); //41B6D4D5
    eax=m.word(esi+0x40); //41B6D4DC
    ecx=m.word(esi+0x44); //41B6D4DF
    xmm0=m.f(esi+0x50,true); //41B6D4E2
    xmm0=_mm_xor_ps(xmm0,m.f(eax)); //41B6D4E6
    m.putf(esi+0x50,xmm0,true); //41B6D4E9
    m.put(esi+0x138,0xffffffffu); //41B6D4ED
    eax=(esi+0xa0); //41B6D4F7
    ecx=(esi+0x60); //41B6D4FD
    edx=(esi+0x30); //41B6D500
    edi=(esi+0x50); //41B6D503
    esp-=4u;m.put(esp,eax); //41B6D506
    esp-=4u;m.put(esp,ecx); //41B6D507
    esp-=4u;m.put(esp,edx); //41B6D508
    esp-=4u;m.put(esp,edi); //41B6D509
    {const U a0=m.word(esp),a1=m.word(esp+4),a2=m.word(esp+8),a3=m.word(esp+12);common.format_41bc0660(a0,a1,a2,a3);} //41B6D50A
    return;
}
U process(U actor,U matrices,U mask,U state,Frame frame,Memory& m,Common& common,Extras& extras) {
    U eax{},ebx=actor,ecx{},edx{},esi=frame.stack_base,edi{},esp=frame.stack_base,ebp=frame.frame_pointer;
    U captured_index_table{};Flags flags{};
    F xmm0{},xmm1{},xmm2{},xmm3{},xmm4{},xmm5{},xmm6{},xmm7{},compared_left{},compared_right{};
    m.put(ebp+8,matrices);m.put(ebp+0xC,mask);m.put(ebp+0x10,state);
    eax=suppression(m,extras);if(low_byte(eax)!=0)return 0;
    eax=m.word(0x424B03A8u);ecx=m.word(0x42518540u);
    if(si(eax)>si(common.thread_epoch(ecx)))throw UnsupportedCandidateEntryStatePath("cold metadata TLS initializer");
    eax=m.word(0x424F4AE8u);if(eax==0){process_diagnostic(frame,m,common);eax=m.word(0x424F4AE8u);}
    edi=m.word(eax+ebx); //41B6D517
    {const U left=edi,right=edi;flags=test_flags(left&right,32);} //41B6D51A
    if(flags.zero)goto label_41B6D84E; //41B6D51C
    ecx=ebx; //41B6D522
    ebx=m.word(edi); //41B6D524
    {const U left=ebx,right=ebx;flags=test_flags(left&right,32);} //41B6D526
    if(flags.zero)goto label_41B6D84E; //41B6D528
    eax=m.word(ecx+8u);captured_index_table=eax; //41B6D52E
    {const U left=ecx,right=8u;const U result=left+right;flags=test_flags(result,32);ecx=result;} //41B6D531
    eax=m.word(eax+0x28); //41B6D534
    m.put(esi+0x138,0xffffffffu); //41B6D537
    eax=extras.actor_index_virtual28_from_target(ecx,captured_index_table,eax); //41B6D541
    {const U left=eax,right=0x41u;flags=subtract_flags(left,right,0,32);} //41B6D543
    if(!flags.carry)throw UnsupportedCandidateEntryStatePath("actor index opaque successor"); //41B6D546
    ecx=(eax+eax*8); //41B6D55F
    {const U left=m.byte(ecx*8+0x424b34c8),right=0u;flags=subtract_flags(left,right,0,8);} //41B6D562
    if(flags.zero)goto label_41B6D84E; //41B6D56A
    m.put(esi+0x2c,ebx); //41B6D570
    ebx=m.word(ecx*8+0x424b34cc); //41B6D573
    {const U left=ebx,right=ebx;flags=test_flags(left&right,32);} //41B6D57A
    if(flags.sign)goto label_41B6D84E; //41B6D57C
    m.put(esi+0x28,eax); //41B6D582
    m.put(esi+0x4c,ecx); //41B6D585
    edx=m.word(ebp+0x10); //41B6D588
    ecx=m.word(ebp+8); //41B6D58B
    xmm0=m.p(edx+0x14); //41B6D58E
    m.putf(esi+0x90,xmm0,true); //41B6D593
    xmm3=m.s(edx+0x1c); //41B6D59A
    xmm2=m.s(edx+0x20); //41B6D59F
    xmm0=m.s(edx+4); //41B6D5A4
    xmm0=_mm_sub_ss(xmm0,m.s(edx+0x10)); //41B6D5A9
    xmm2=_mm_add_ss(xmm2,xmm3); //41B6D5AE
    compared_left=xmm0;compared_right=constant_s(0x4205a9fcu);flags={!ge(compared_left,compared_right),equal_flags(compared_left,compared_right),false,false}; //41B6D5B2
    m.put(esi+0xdc,edi); //41B6D5B9
    if(!flags.carry)goto label_41B6D5E9; //41B6D5BF
    xmm0=_mm_mul_ss(xmm0,constant_s(0x4205ac84u)); //41B6D5C1
    xmm1=_mm_xor_ps(xmm1,xmm1); //41B6D5C9
    xmm1=_mm_max_ss(xmm1,xmm0); //41B6D5CC
    xmm1=_mm_min_ss(xmm1,constant_s(0x4205a554u)); //41B6D5D0
    xmm0=m.s(edx+0xc); //41B6D5D8
    xmm2=_mm_sub_ss(xmm2,xmm0); //41B6D5DD
    xmm2=_mm_mul_ss(xmm2,xmm1); //41B6D5E1
    xmm2=_mm_add_ss(xmm2,xmm0); //41B6D5E5
label_41B6D5E9:;
    m.put(esi+0x24,low(xmm2)); //41B6D5E9
    eax=(ebx+ebx*2); //41B6D5EE
    eax=shifted_left(eax,4u,flags); //41B6D5F1
    xmm0=m.s(ecx+eax+0x1c); //41B6D5F4
    m.putf(esi+0x110,xmm0,true); //41B6D5FA
    xmm0=m.s(ecx+eax+0x2c); //41B6D601
    m.putf(esi+0xf0,xmm0,true); //41B6D607
    xmm0=m.s(ecx+eax+0xc); //41B6D60E
    m.putf(esi+0xe0,xmm0,true); //41B6D614
    xmm0=_mm_xor_ps(xmm0,xmm0); //41B6D61B
    m.put64(esi,low64(xmm0)); //41B6D61E
    m.put(esi+8,0u); //41B6D621
    m.put64(esi+0xa0,low64(xmm0)); //41B6D628
    m.put(esi+0xa8,0u); //41B6D62F
    m.put64(esi+0x60,low64(xmm0)); //41B6D639
    m.put(esi+0x68,0u); //41B6D63D
    xmm3=_mm_add_ss(xmm3,m.s(edx+8)); //41B6D644
    m.putf(esi+0x100,xmm3,true); //41B6D649
    eax=(edx+0x24); //41B6D650
    ecx=(esi+0x60); //41B6D653
    edx=(esi+0xa0); //41B6D656
    edi=esi; //41B6D65C
    esp-=4u;m.put(esp,ecx); //41B6D65E
    esp-=4u;m.put(esp,edx); //41B6D65F
    esp-=4u;m.put(esp,edi); //41B6D660
    esp-=4u;m.put(esp,eax); //41B6D661
    {const U a0=m.word(esp),a1=m.word(esp+4),a2=m.word(esp+8),a3=m.word(esp+12);angle_vectors(a0,a1,a2,a3,common.frame_for_call(0x41574070u,0x41B6D662u,frame.stack_base),m,extras);} //41B6D662
    xmm0=m.f(esi+0xe0,true); //41B6D667
    xmm6=m.f(esi+0xf0,true); //41B6D66E
    {const U left=esp,right=0x10u;const U result=left+right;flags=test_flags(result,32);esp=result;} //41B6D675
    xmm1=m.p(esi+0xa0); //41B6D678
    xmm4=m.s(esi+0xa8); //41B6D680
    xmm7=m.f(esi+0x110,true); //41B6D688
    xmm2=xmm7; //41B6D68F
    xmm5=m.f(esi+0x90,true); //41B6D692
    xmm2=_mm_movelh_ps(xmm2,xmm5); //41B6D699
    xmm2=_mm_shuffle_ps(xmm2,xmm5,0xe8); //41B6D69C
    xmm3=xmm1; //41B6D6A0
    xmm3=_mm_shuffle_ps(xmm3,xmm1,0xe1); //41B6D6A3
    xmm3=_mm_mul_ps(xmm3,xmm2); //41B6D6A7
    xmm2=xmm6; //41B6D6AA
    xmm2=_mm_unpacklo_ps(xmm2,m.f(esi+0x100)); //41B6D6AD
    m.putf(esi+0x100,xmm4,true); //41B6D6B4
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
    xmm3=constant(0x4205a540u); //41B6D6DC
    xmm3=_mm_and_ps(xmm3,xmm2); //41B6D6E3
    compared_left=xmm3;compared_right=constant_s(0x4205aeb0u);flags={!ge(compared_left,compared_right),equal_flags(compared_left,compared_right),false,false}; //41B6D6E6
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
    xmm1=m.f(esi+0x100,true); //41B6D719
    xmm3=xmm1; //41B6D720
    xmm3=_mm_mul_ss(xmm3,xmm1); //41B6D723
    xmm3=_mm_add_ss(xmm3,xmm4); //41B6D727
    xmm3=_mm_move_ss(xmm3,_mm_sqrt_ss(xmm3)); //41B6D72B
    xmm3=_mm_add_ss(xmm3,constant_s(0x4205a5ccu)); //41B6D72F
    xmm4=constant_s(0x4205aeb0u); //41B6D737
    xmm4=_mm_div_ss(xmm4,xmm3); //41B6D73F
    xmm5=constant(0x4205a560u); //41B6D743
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
    xmm3=m.f(esi+0x110,true); //41B6D76F
    xmm3=_mm_sub_ss(xmm3,xmm4); //41B6D776
    xmm5=xmm6; //41B6D77A
    xmm5=_mm_sub_ss(xmm5,xmm2); //41B6D77D
    xmm5=_mm_unpacklo_ps(xmm5,xmm6); //41B6D781
    xmm6=_mm_mul_ss(xmm6,xmm1); //41B6D784
    xmm1=_mm_mul_ss(xmm1,xmm2); //41B6D788
    xmm4=m.f(esi+0xf0,true); //41B6D78C
    xmm4=_mm_sub_ss(xmm4,xmm1); //41B6D793
    xmm4=_mm_add_ss(xmm4,xmm6); //41B6D797
    xmm5=_mm_mul_ps(xmm5,xmm0); //41B6D79B
    xmm3=_mm_movelh_ps(xmm3,xmm7); //41B6D79E
    xmm3=_mm_shuffle_ps(xmm3,xmm7,0xe2); //41B6D7A1
    xmm3=_mm_add_ps(xmm3,xmm5); //41B6D7A5
label_41B6D7A8:;
    xmm5=m.s(esi+0x24); //41B6D7A8
    xmm5=_mm_add_ss(xmm5,constant_s(0x4206da70u)); //41B6D7AD
    xmm5=_mm_min_ss(xmm5,xmm4); //41B6D7B5
    xmm0=xmm3; //41B6D7B9
    xmm4=m.f(esi+0x90,true); //41B6D7BC
    xmm0=_mm_sub_ps(xmm0,xmm4); //41B6D7C3
    xmm1=xmm0; //41B6D7C6
    xmm1=_mm_mul_ps(xmm1,xmm0); //41B6D7C9
    xmm2=xmm1; //41B6D7CC
    xmm2=_mm_shuffle_ps(xmm2,xmm1,0x55); //41B6D7CF
    xmm2=_mm_add_ss(xmm2,xmm1); //41B6D7D3
    xmm1=_mm_xor_ps(xmm1,xmm1); //41B6D7D7
    xmm1=_mm_move_ss(xmm1,_mm_sqrt_ss(xmm2)); //41B6D7DA
    compared_left=xmm1;compared_right=constant_s(0x4206f178u);flags={!ge(compared_left,compared_right),equal_flags(compared_left,compared_right),false,false}; //41B6D7DE
    edx=m.word(esi+0x28); //41B6D7E5
    if(flags.carry||flags.zero)goto label_41B6D810; //41B6D7E8
    xmm1=_mm_add_ss(xmm1,constant_s(0x4205a5ccu)); //41B6D7EA
    xmm3=constant_s(0x4205a554u); //41B6D7F2
    xmm3=_mm_div_ss(xmm3,xmm1); //41B6D7FA
    xmm3=_mm_mul_ss(xmm3,constant_s(0x4206f178u)); //41B6D7FE
    xmm3=_mm_shuffle_ps(xmm3,xmm3,0); //41B6D806
    xmm3=_mm_mul_ps(xmm3,xmm0); //41B6D80A
    xmm3=_mm_add_ps(xmm3,xmm4); //41B6D80D
label_41B6D810:;
    xmm0=m.f(esi+0xf0,true); //41B6D810
    xmm7=_mm_sub_ps(xmm7,xmm3); //41B6D817
    xmm1=constant(0x4205a540u); //41B6D81A
    xmm2=xmm7; //41B6D821
    xmm2=_mm_and_ps(xmm2,xmm1); //41B6D824
    xmm2=_mm_cmple_ps(xmm2,constant(0x420ef240u)); //41B6D827
    xmm0=_mm_sub_ss(xmm0,xmm5); //41B6D82F
    xmm2=_mm_unpacklo_ps(xmm2,xmm2); //41B6D833
    eax=U(_mm_movemask_pd(_mm_castps_pd(xmm2))); //41B6D836
    {const U left=low_byte(eax),right=1u;flags=test_flags(left&right,8);} //41B6D83A
    if(flags.zero)goto label_41B6D868; //41B6D83C
    set_low_byte(eax,shifted_right(low_byte(eax),1u,flags,8)); //41B6D83E
    if(flags.zero)goto label_41B6D868; //41B6D840
    xmm1=_mm_and_ps(xmm1,xmm0); //41B6D842
    compared_left=xmm1;compared_right=constant_s(0x4205aa00u);flags={!ge(compared_left,compared_right),equal_flags(compared_left,compared_right),false,false}; //41B6D845
    if(!flags.carry&&!flags.zero)goto label_41B6D868; //41B6D84C
label_41B6D84E:;
    {const U left=ebx,right=ebx;const U result=left^right;flags=test_flags(result,32);ebx=result;} //41B6D84E
label_41B6D850:;
    return ebx; //41B6D865
label_41B6D868:;
    xmm1=xmm7; //41B6D868
    xmm1=_mm_mul_ps(xmm1,xmm7); //41B6D86B
    xmm2=xmm0; //41B6D86E
    xmm2=_mm_mul_ss(xmm2,xmm0); //41B6D871
    xmm3=xmm1; //41B6D875
    xmm3=_mm_shuffle_ps(xmm3,xmm1,0x55); //41B6D878
    xmm3=_mm_add_ss(xmm3,xmm1); //41B6D87C
    xmm3=_mm_add_ss(xmm3,xmm2); //41B6D880
    {const U left=ebx,right=ebx;const U result=left^right;flags=test_flags(result,32);ebx=result;} //41B6D884
    compared_left=xmm3;compared_right=constant_s(0x420ef250u);flags={!ge(compared_left,compared_right),equal_flags(compared_left,compared_right),false,false}; //41B6D886
    if(!flags.carry)goto label_41B6D850; //41B6D88D
    edx=shifted_left(edx,3u,flags); //41B6D88F
    eax=m.word(edx+edx*8+0x424b34d4); //41B6D892
    m.put(esi+0x28,eax); //41B6D899
    eax=(eax+eax*2); //41B6D89C
    eax=shifted_left(eax,4u,flags); //41B6D89F
    ecx=m.word(ebp+8); //41B6D8A2
    xmm1=m.s(ecx+eax+0xc); //41B6D8A5
    xmm3=m.s(ecx+eax+0x1c); //41B6D8AB
    xmm2=m.s(ecx+eax+0x2c); //41B6D8B1
    m.put(esi+0x30,low(xmm1)); //41B6D8B7
    m.put(esi+0x34,low(xmm3)); //41B6D8BC
    m.put(esi+0x38,low(xmm2)); //41B6D8C1
    eax=m.word(edx+edx*8+0x424b34d8); //41B6D8C6
    m.put(esi+0x24,eax); //41B6D8CD
    eax=(eax+eax*2); //41B6D8D0
    eax=shifted_left(eax,4u,flags); //41B6D8D3
    xmm3=m.s(ecx+eax+0xc); //41B6D8D6
    xmm4=m.s(ecx+eax+0x1c); //41B6D8DC
    xmm1=m.s(ecx+eax+0x2c); //41B6D8E2
    m.put(esi+0x50,low(xmm3)); //41B6D8E8
    m.put(esi+0x54,low(xmm4)); //41B6D8ED
    m.put(esi+0x58,low(xmm1)); //41B6D8F2
    eax=m.word(esi+0x2c); //41B6D8F7
    edi=m.word(eax+0x11c); //41B6D8FA
    m.put(esi+0x90,0u); //41B6D900
    {const U left=edi,right=edi;flags=test_flags(left&right,32);} //41B6D90A
    if(flags.zero||(flags.sign!=flags.overflow))goto label_41B6D96F; //41B6D90C
    eax=m.word(esi+0x2c); //41B6D90E
    ecx=m.word(eax+0x120); //41B6D911
    {const U left=ecx,right=eax;const U result=left+right;flags=test_flags(result,32);ecx=result;} //41B6D917
    {const U left=edi;const U result=left-1u;const bool carry=flags.carry;flags=subtract_flags(left,1u);flags.carry=carry;edi=result;} //41B6D919
    m.put(esi+0x90,0u); //41B6D91A
    {const U left=ebx,right=ebx;const U result=left^right;flags=test_flags(result,32);ebx=result;} //41B6D924
label_41B6D930:;
    eax=ebx; //41B6D930
    edx=m.word(ecx+0xc); //41B6D932
    edx=m.word(edx+ecx+0x38); //41B6D935
    {const U left=m.word(esi+0x24),right=edx;flags=subtract_flags(left,right,0,32);} //41B6D939
    {const U source=ecx;if(flags.zero){ebx=source;}} //41B6D93C
    {const U left=m.word(esi+0x28),right=edx;flags=subtract_flags(left,right,0,32);} //41B6D93F
    {const U source=eax;if(flags.zero){ebx=source;}} //41B6D942
    eax=m.word(esi+0x90); //41B6D945
    {const U source=ecx;if(flags.zero){eax=source;}} //41B6D94B
    m.put(esi+0x90,eax); //41B6D94E
    {const U left=eax,right=eax;flags=test_flags(left&right,32);} //41B6D954
    set_low_byte(edx,U(!flags.zero)); //41B6D956
    {const U left=ebx,right=ebx;flags=test_flags(left&right,32);} //41B6D959
    set_high_byte(eax,U(!flags.zero)); //41B6D95B
    {const U left=edi,right=1u;const U result=left-right;flags=subtract_flags(left,right,0,32);edi=result;} //41B6D95E
    set_low_byte(eax,U(flags.carry)); //41B6D961
    {const U left=low_byte(edx),right=high_byte(eax);flags=test_flags(left&right,8);} //41B6D964
    if(!flags.zero)goto label_41B6D96F; //41B6D966
    {const U left=ecx,right=0x10u;const U result=left+right;flags=test_flags(result,32);ecx=result;} //41B6D968
    {const U left=low_byte(eax),right=low_byte(eax);flags=test_flags(left&right,8);} //41B6D96B
    if(flags.zero)goto label_41B6D930; //41B6D96D
label_41B6D96F:;
    {const U left=ecx,right=ecx;const U result=left^right;flags=test_flags(result,32);ecx=result;} //41B6D96F
    {const U left=m.word(esi+0x90),right=1u;flags=subtract_flags(left,right,0,32);} //41B6D971
    eax=m.word(ebp+0x10); //41B6D978
    eax=m.byte(eax); //41B6D97B
    m.put_byte(esi+0x100,static_cast<std::uint8_t>(low_byte(eax))); //41B6D97E
    eax=0u; //41B6D984
    {const U left=eax,right=eax,borrow=U(flags.carry);const U result=left-right-borrow;flags=subtract_flags(left,right,borrow);eax=result;} //41B6D989
    m.put(esi+0xe0,eax); //41B6D98B
    {const U left=ebx,right=1u;flags=subtract_flags(left,right,0,32);} //41B6D991
    {const U left=ecx,right=ecx,borrow=U(flags.carry);const U result=left-right-borrow;flags=subtract_flags(left,right,borrow);ecx=result;} //41B6D994
    m.put(esi+0x88,ecx); //41B6D996
    eax=m.word(esi+0x2c); //41B6D99C
    ecx=m.word(eax+0x9c); //41B6D99F
    {const U left=ecx,right=0x101u;flags=subtract_flags(left,right,0,32);} //41B6D9A5
    if(flags.sign==flags.overflow)throw UnsupportedCandidateEntryStatePath("metadata count opaque successor"); //41B6D9AB
    {const U left=ecx,right=ecx;flags=test_flags(left&right,32);} //41B6D9DF
    eax=m.word(esi+0x4c); //41B6D9E1
    if(flags.zero||(flags.sign!=flags.overflow))goto label_41B6DC81; //41B6D9E4
    m.put(esi+0x110,ecx); //41B6D9EA
    xmm1=_mm_min_ss(xmm1,xmm2); //41B6D9F0
    ecx=m.word(esi+0x28); //41B6D9F4
    {const U left=m.word(esi+0xe0),right=ecx;const U result=left|right;flags=test_flags(result,32);m.put(esi+0xe0,result);} //41B6D9F7
    ecx=m.word(esi+0x24); //41B6D9FD
    {const U left=m.word(esi+0x88),right=ecx;const U result=left|right;flags=test_flags(result,32);m.put(esi+0x88,result);} //41B6DA00
    eax=(eax*8+0x424b34e0); //41B6DA06
    m.put(esi+0x4c,eax); //41B6DA0D
    xmm5=m.f(esi+0xf0,true); //41B6DA10
    m.put(esi+0xd0,low(xmm1)); //41B6DA17
    xmm5=_mm_sub_ss(xmm5,xmm1); //41B6DA1F
    xmm2=xmm7; //41B6DA23
    xmm2=_mm_shuffle_ps(xmm2,xmm7,0x55); //41B6DA26
    xmm1=constant_s(0x4205a554u); //41B6DA2A
    xmm1=_mm_div_ss(xmm1,xmm5); //41B6DA32
    m.put(esi+0xcc,low(xmm1)); //41B6DA36
    eax=m.word(ebp+8); //41B6DA3E
    edx=(eax+0x2c); //41B6DA41
    {const U left=ecx,right=ecx;const U result=left^right;flags=test_flags(result,32);ecx=result;} //41B6DA44
    m.put(esi+0x8c,0u); //41B6DA46
    m.put(esi+0x2c,0u); //41B6DA50
    m.put(esi+0xd4,ebx); //41B6DA57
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
    {const U left=ecx;const U result=left+1u;const bool carry=flags.carry;flags=test_flags(result);flags.carry=carry;ecx=result;} //41B6DA87
    {const U left=edx,right=0x30u;const U result=left+right;flags=test_flags(result,32);edx=result;} //41B6DA88
    {const U left=m.word(esi+0x110),right=ecx;flags=subtract_flags(left,right,0,32);} //41B6DA8B
    if(flags.zero)goto label_41B6DBCE; //41B6DA91
label_41B6DA97:;
    eax=m.word(esi+0xdc); //41B6DA97
    eax=m.word(eax+0x30); //41B6DA9D
    edi=m.word(ebp+0xc); //41B6DAA0
    {const U left=m.word(eax+ecx*4),right=edi;flags=test_flags(left&right,32);} //41B6DAA3
    if(flags.zero)goto label_41B6DA87; //41B6DAA6
    {const U left=m.byte(esi+0x100),right=0u;flags=subtract_flags(left,right,0,8);} //41B6DAA8
    if(flags.zero)goto label_41B6DA5F; //41B6DAAF
    {const U left=m.word(esi+0xe0),right=ecx;flags=subtract_flags(left,right,0,32);} //41B6DAB1
    if(!flags.zero)goto label_41B6DAC0; //41B6DAB7
    set_low_byte(eax,1u); //41B6DAB9
    m.put(esi+0x2c,eax); //41B6DABB
    goto label_41B6DA87; //41B6DABE
label_41B6DAC0:;
    {const U left=m.word(esi+0x88),right=ecx;flags=subtract_flags(left,right,0,32);} //41B6DAC0
    if(!flags.zero)goto label_41B6DAD2; //41B6DAC6
    set_low_byte(eax,1u); //41B6DAC8
    m.put(esi+0x8c,eax); //41B6DACA
    goto label_41B6DA87; //41B6DAD0
label_41B6DAD2:;
    {const U left=ecx,right=0x80u;flags=subtract_flags(left,right,0,32);} //41B6DAD2
    if(!flags.carry)goto label_41B6DD27; //41B6DAD8
    {const U left=edi,right=edi;const U result=left^right;flags=test_flags(result,32);edi=result;} //41B6DADE
    eax=1u; //41B6DAE0
    edi=double_shift_left(edi,eax,low_byte(ecx)); //41B6DAE5
    m.put(esi+0x28,ecx); //41B6DAE8
    eax=shifted_left(eax,low_byte(ecx),flags); //41B6DAEB
    m.put(esi+0x28,shifted_right(m.word(esi+0x28),6u,flags,32)); //41B6DAED
    {const U left=low_byte(ecx),right=0x20u;flags=test_flags(left&right,8);} //41B6DAF1
    {const U source=eax;if(!flags.zero){edi=source;}} //41B6DAF4
    m.put(esi+0x24,edi); //41B6DAF7
    edi=0u; //41B6DAFA
    {const U source=edi;if(!flags.zero){eax=source;}} //41B6DAFF
    m.put(esi+0xd8,eax); //41B6DB02
    edi=m.word(esi+0x24); //41B6DB08
    eax=m.word(esi+0x4c); //41B6DB0B
    ebx=m.word(esi+0x28); //41B6DB0E
    {const U left=edi,right=m.word(eax+ebx*8+4);const U result=left&right;flags=test_flags(result,32);edi=result;} //41B6DB11
    m.put(esi+0x24,edi); //41B6DB15
    edi=m.word(esi+0x4c); //41B6DB18
    eax=m.word(esi+0xd8); //41B6DB1B
    ebx=m.word(esi+0x28); //41B6DB21
    {const U left=eax,right=m.word(edi+ebx*8);const U result=left&right;flags=test_flags(result,32);eax=result;} //41B6DB24
    {const U left=eax,right=m.word(esi+0x24);const U result=left|right;flags=test_flags(result,32);eax=result;} //41B6DB27
    ebx=m.word(esi+0xd4); //41B6DB2A
    if(flags.zero)goto label_41B6DA5F; //41B6DB30
    xmm1=xmm7; //41B6DB36
    xmm4=m.s(esi+0xd0); //41B6DB39
    xmm3=m.f(esi+0xf0,true); //41B6DB41
    compared_left=xmm4;compared_right=xmm3;flags={!ge(compared_left,compared_right),equal_flags(compared_left,compared_right),false,false}; //41B6DB48
    xmm6=m.s(edx); //41B6DB4B
    xmm7=xmm6; //41B6DB4F
    xmm7=_mm_sub_ss(xmm7,xmm0); //41B6DB52
    if(!flags.zero)goto label_41B6DB71; //41B6DB56
    xmm7=_mm_sub_ss(xmm7,xmm3); //41B6DB58
    xmm4=_mm_xor_ps(xmm4,xmm4); //41B6DB5C
    xmm4=_mm_cmple_ss(xmm4,xmm7); //41B6DB5F
    xmm3=constant_s(0x4205a554u); //41B6DB64
    xmm4=_mm_and_ps(xmm4,xmm3); //41B6DB6C
    goto label_41B6DB90; //41B6DB6F
label_41B6DB71:;
    xmm7=_mm_sub_ss(xmm7,xmm4); //41B6DB71
    xmm7=_mm_mul_ss(xmm7,m.s(esi+0xcc)); //41B6DB75
    xmm7=_mm_max_ss(xmm7,constant_s(0x4205a5c4u)); //41B6DB7D
    xmm7=_mm_min_ss(xmm7,constant_s(0x4205a554u)); //41B6DB85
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
    {const U left=m.byte(esi+0x2c),right=1u;flags=test_flags(left&right,8);} //41B6DBCE
    if(flags.zero)goto label_41B6DC29; //41B6DBD2
    edx=m.word(esi+0x90); //41B6DBD4
    eax=m.word(edx+0xc); //41B6DBDA
    ecx=m.word(edx+eax); //41B6DBDD
    edx=m.word(edx+eax+0x1c); //41B6DBE0
    eax=extras.instruction_operand_word(0x41B6DBE5u); //41B6DBE4
    edi=std::rotr(edi,int(0x20u&31u)); //41B6DBF9
    m.put(esi+0x40,eax); //41B6DC07
    eax=m.word(esi+0x40); //41B6DC0A
    m.put(esi+0x138,0xffffffffu); //41B6DC0D
    edi=(esi+0x30); //41B6DC17
    esp-=4u;m.put(esp,m.word(ebp+8)); //41B6DC1A
    esp-=4u;m.put(esp,edi); //41B6DC1D
    esp-=4u;m.put(esp,m.word(esi+0xe0)); //41B6DC1E
    {const U a0=m.word(esp),a1=m.word(esp+4),a2=m.word(esp+8);const auto child=common.frame_for_call(0x107E7560u,0x41B6DC24u,frame.stack_base);eax=client_adjust(ecx,edx,a0,a1,a2,{child,esp-8u},m,common);} //41B6DC24
    {const U left=esp,right=0xcu;const U result=left+right;flags=test_flags(result,32);esp=result;} //41B6DC26
label_41B6DC29:;
    {const U left=m.byte(esi+0x8c),right=1u;flags=test_flags(left&right,8);} //41B6DC29
    if(flags.zero)goto label_41B6DC81; //41B6DC30
    eax=m.word(ebx+0xc); //41B6DC32
    ecx=m.word(ebx+eax); //41B6DC35
    edx=m.word(ebx+eax+0x1c); //41B6DC38
    eax=extras.instruction_operand_word(0x41B6DC3Du); //41B6DC3C
    edi=std::rotr(edi,int(0x20u&31u)); //41B6DC4E
    m.put(esi+0x40,eax); //41B6DC5F
    eax=m.word(esi+0x40); //41B6DC62
    m.put(esi+0x138,0xffffffffu); //41B6DC65
    edi=(esi+0x50); //41B6DC6F
    esp-=4u;m.put(esp,m.word(ebp+8)); //41B6DC72
    esp-=4u;m.put(esp,edi); //41B6DC75
    esp-=4u;m.put(esp,m.word(esi+0x88)); //41B6DC76
    {const U a0=m.word(esp),a1=m.word(esp+4),a2=m.word(esp+8);const auto child=common.frame_for_call(0x107E7560u,0x41B6DC7Cu,frame.stack_base);eax=client_adjust(ecx,edx,a0,a1,a2,{child,esp-8u},m,common);} //41B6DC7C
    {const U left=esp,right=0xcu;const U result=left+right;flags=test_flags(result,32);esp=result;} //41B6DC7E
label_41B6DC81:;
    set_low_byte(ebx,1u); //41B6DC81
    goto label_41B6D850; //41B6DC83
label_41B6DD27:;
    m.put(esi+0x138,0xffffffffu); //41B6DD27
    throw UnsupportedCandidateEntryStatePath("selected matrix index reaches128-bit bank terminal"); //41B6DD31
}
U construct_state(U output,U actor,U time,U option,Frame frame,Memory& m,Common& common,Extras& extras) {
    const U s=frame.stack_base,bp=frame.frame_pointer;
    m.put(bp+8,actor);m.put(bp+0xC,time);m.put(bp+0x10,option);
    m.put_byte(output,0);const F zero=_mm_setzero_ps();
    m.putf(output+4,zero);m.putf(output+0x14,zero);m.putf(output+0x20,zero);
    U cached=m.word(0x424B0408u),tls=m.word(0x42518540u);
    U epoch=common.thread_epoch(tls);
    if(si(cached)>si(epoch))throw UnsupportedCandidateEntryStatePath("cold state flag TLS initializer");
    U retained_actor=m.word(bp+8);U offset=m.word(0x424F6398u);
    m.put_byte(output,static_cast<std::uint8_t>(m.byte(offset+retained_actor)&1u));
    U selected=m.word(0x4223CA04u)+0x10u;
    if(m.byte(bp+0x10)!=0)selected=bp+0xCu;
    m.put(output+4,low(m.s(selected)));
    tls=m.word(0x42518540u);epoch=common.thread_epoch(tls);
    cached=m.word(0x424B03C0u);
    if(si(cached)>si(epoch))throw UnsupportedCandidateEntryStatePath("cold state scalar TLS initializer");
    offset=m.word(0x424B03D0u);m.put(output+8,low(m.s(offset+retained_actor+8u)));
    cached=m.word(0x425006FCu);
    if(si(cached)>si(epoch))throw UnsupportedCandidateEntryStatePath("cold first state diagnostic TLS initializer");
    offset=m.word(0x42500658u);
    if(offset==0){retained_actor=state_diagnostic0(frame,m,common);offset=m.word(0x42500658u);}
    m.put(output+0xC,low(m.s(offset+retained_actor)));
    tls=m.word(0x42518540u);epoch=common.thread_epoch(tls);cached=m.word(0x4250070Cu);
    if(si(cached)>si(epoch))throw UnsupportedCandidateEntryStatePath("cold second state diagnostic TLS initializer");
    offset=m.word(0x425008D0u);
    if(offset==0){retained_actor=state_diagnostic1(frame,m,common);offset=m.word(0x425008D0u);}
    m.put(output+0x10,low(m.s(offset+retained_actor)));
    tls=m.word(0x42518540u);epoch=common.thread_epoch(tls);cached=m.word(0x424FD7ACu);
    if(si(cached)>si(epoch))throw UnsupportedCandidateEntryStatePath("cold origin TLS initializer");
    offset=m.word(0x424F4B24u);
    m.put(output+0x14,low(m.s(offset+retained_actor)));
    m.put(output+0x18,low(m.s(offset+retained_actor+4u)));
    m.put(output+0x1C,low(m.s(offset+retained_actor+8u)));
    cached=m.word(0x424FDDA0u);
    if(si(cached)>si(epoch))throw UnsupportedCandidateEntryStatePath("cold third state diagnostic TLS initializer");
    offset=m.word(0x425006E8u);
    if(offset==0){retained_actor=state_diagnostic2(frame,m,common);offset=m.word(0x425006E8u);}
    m.put(output+0x20,low(m.s(offset+retained_actor+0x1Cu)));
    const U local_cell=m.word(0x424AFD68u);const U local_actor=m.word(local_cell);
    if(local_actor!=0&&local_actor<=0xFFFu)throw UnsupportedCandidateEntryStatePath("local actor opaque pointer successor");
    tls=m.word(0x42518540u);epoch=common.thread_epoch(tls);
    bool alternative=false;
    if(local_actor==retained_actor){
        cached=m.word(0x42506C90u);
        if(si(cached)>si(epoch))throw UnsupportedCandidateEntryStatePath("cold local state property TLS initializer");
        offset=m.word(0x42506C8Cu);
        if(m.word(offset+retained_actor)!=0){tls=m.word(0x42518540u);epoch=common.thread_epoch(tls);}
        else{
            const U peb=common.peb_object();U sum=m.word(peb+0xA8u);sum+=m.word(peb+0xA4u);
            sum+=m.word(peb+0xB8u);sum+=m.word(peb+0xBCu);sum+=m.word(peb+0x64u);
            m.put(s,0x20u);m.put(s+0xA8u,0xFFFFFFFFu);
            if(m.word(s)!=sum)throw UnsupportedCandidateEntryStatePath("supplied wrapper PEB block enters opaque successor");
            const U bound=extras.instruction_operand_word(0x41B664BCu);m.put(s,bound);
            const U receiver=m.word(s);const U table=m.word(receiver);const U target=m.word(table+0x174u);
            const auto result=extras.engine_virtual174_al_from_target(receiver,table,target);
            tls=m.word(0x42518540u);epoch=common.thread_epoch(tls);alternative=result==0;
        }
    }
    if(alternative){
        cached=m.word(0x425008C4u);
        if(si(cached)>si(epoch))throw UnsupportedCandidateEntryStatePath("cold alternative state orientation TLS initializer");
        offset=m.word(0x424FDD7Cu);
        if(offset==0){retained_actor=state_diagnostic3(frame,m,common);offset=m.word(0x424FDD7Cu);}
    }else{
        cached=m.word(0x42500674u);
        if(si(cached)>si(epoch))throw UnsupportedCandidateEntryStatePath("cold state orientation TLS initializer");
        offset=m.word(0x42500650u);
    }
    m.put(output+0x24,low(m.s(offset+retained_actor)));
    m.put(output+0x28,low(m.s(offset+retained_actor+4u)));
    m.put(output+0x2C,low(m.s(offset+retained_actor+8u)));
    return output;
}

} // namespace

UnsupportedCandidateEntryStatePath::UnsupportedCandidateEntryStatePath(const char* reason):std::runtime_error(reason){}

std::uint32_t construct_candidate_entry_state_ordinary(U output,U actor,U time,U option,Frame frame,
    CandidateStorageEffects& storage,Common& common,Extras& extras) {
    Memory memory(storage);return construct_state(output,actor,time,option,frame,memory,common,extras);
}
std::uint32_t process_candidate_entry_matrices_return_bits_ordinary(U actor,U matrices,U mask,U state,Frame frame,
    CandidateStorageEffects& storage,Common& common,Extras& extras) {
    Memory memory(storage);return process(actor,matrices,mask,state,frame,memory,common,extras);
}
void candidate_entry_angle_vectors_ordinary(U angles,U output0,U output1,U output2,Frame frame,
    CandidateStorageEffects& storage,Extras& extras) {
    Memory memory(storage);angle_vectors(angles,output0,output1,output2,frame,memory,extras);
}
void candidate_entry_angle_vectors_with_abi_ordinary(const CandidateNativeCallBoundary& call,
    U parent_stack_origin,CandidateNativeAbiState& abi,Common& common,Extras& extras) {
    angle_vectors_with_abi(call,parent_stack_origin,abi,common,extras);
}
std::uint32_t adjust_candidate_entry_chain_return_bits_ordinary(U index0,U index1,U index2,U target,U matrices,
    ClientFrame frame,CandidateStorageEffects& storage,Common& common) {
    Memory memory(storage);return client_adjust(index0,index1,index2,target,matrices,frame,memory,common);
}

} // namespace fc
