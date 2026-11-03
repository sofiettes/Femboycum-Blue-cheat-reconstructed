#include "fc/candidate_history.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_entry_test.hpp"
#include <array>
#include <bit>
#include <cstring>
#include <emmintrin.h>

namespace fc {
namespace {
using U=std::uint32_t;
using F=__m128;
using Frame=CandidateCollectionCallFrame;
using Effects=CandidateHistoryEffects;
std::int32_t si(U value) noexcept { return std::bit_cast<std::int32_t>(value); }
U raw(std::int32_t value) noexcept { return std::bit_cast<U>(value); }
F scalar(U value) noexcept { return _mm_castsi128_ps(_mm_cvtsi32_si128(si(value))); }
F pair(U a,U b) noexcept { return _mm_castsi128_ps(_mm_set_epi32(0,0,si(b),si(a))); }
F quad(U a,U b,U c,U d) noexcept { return _mm_castsi128_ps(_mm_set_epi32(si(d),si(c),si(b),si(a))); }
U low(F value) noexcept { return raw(_mm_cvtsi128_si32(_mm_castps_si128(value))); }
std::uint64_t low64(F value) noexcept { auto bits=std::bit_cast<std::array<U,4>>(value);return bits[0]|std::uint64_t(bits[1])<<32; }
F wide(std::uint64_t value) noexcept { return pair(static_cast<U>(value),static_cast<U>(value>>32)); }
bool above(F a,F b) noexcept { return (_mm_movemask_ps(_mm_cmpgt_ss(a,b))&1)!=0; }
bool ge(F a,F b) noexcept { return (_mm_movemask_ps(_mm_cmpge_ss(a,b))&1)!=0; }
bool below(F a,F b) noexcept { return (_mm_movemask_ps(_mm_or_ps(_mm_cmplt_ss(a,b),_mm_cmpunord_ss(a,b)))&1)!=0; }
bool le(F a,F b) noexcept { return (_mm_movemask_ps(_mm_or_ps(_mm_cmple_ss(a,b),_mm_cmpunord_ss(a,b)))&1)!=0; }
bool equal_flags(F a,F b) noexcept { return (_mm_movemask_ps(_mm_or_ps(_mm_cmpeq_ss(a,b),_mm_cmpunord_ss(a,b)))&1)!=0; }
U magnitude(U value) noexcept { U neg=0u-value;return si(neg)<0?value:neg; }

class Memory {
public:
    CandidateStorageEffects& storage;
    explicit Memory(CandidateStorageEffects& value):storage(value) {}
    std::span<std::uint8_t> bytes(U address,U count) {
        auto out=storage.bind_bytes(address,count);
        if(out.size()!=count)throw UnsupportedCandidateHistoryPath("history binding has the wrong extent");
        return out;
    }
    U word(U address) {auto in=bytes(address,4);return U(in[0])|U(in[1])<<8|U(in[2])<<16|U(in[3])<<24;}
    U half(U address) {auto in=bytes(address,2);return U(in[0])|U(in[1])<<8;}
    std::uint8_t byte(U address) {return bytes(address,1)[0];}
    void put(U address,U value) {auto out=bytes(address,4);for(unsigned n=0;n<4;++n)out[n]=static_cast<std::uint8_t>(value>>(n*8));}
    void put_byte(U address,std::uint8_t value) {bytes(address,1)[0]=value;}
    void put64(U address,std::uint64_t value) {auto out=bytes(address,8);std::memcpy(out.data(),&value,8);}
    void putf(U address,F value,bool aligned=false) {if(aligned&&(address&15))throw UnsupportedCandidateHistoryPath("history MOVAPS store token is unaligned");auto out=bytes(address,16);std::memcpy(out.data(),&value,16);}
    F s(U address) {return scalar(word(address));}
    F p(U address) {auto in=bytes(address,8);std::uint64_t bits;std::memcpy(&bits,in.data(),8);return wide(bits);}
    F f(U address,bool aligned=false) {if(aligned&&(address&15))throw UnsupportedCandidateHistoryPath("history MOVAPS load token is unaligned");auto in=bytes(address,16);F out;std::memcpy(&out,in.data(),16);return out;}
};
F constant(U address) {
    switch(address) {
    case 0x420747E0u:return quad(0xC0000000u,0x40000000u,0x00000000u,0x00000000u);
    case 0x4205A554u:return quad(0x3F800000u,0x00000000u,0x00000000u,0x00000000u);
    case 0x4205A520u:return quad(0x3F000000u,0x3F000000u,0x00000000u,0x00000000u);
    case 0x4205A9FCu:return quad(0x3E4CCCCDu,0x00000000u,0x00000000u,0x00000000u);
    case 0x4205A540u:return quad(0x7FFFFFFFu,0x7FFFFFFFu,0x7FFFFFFFu,0x7FFFFFFFu);
    case 0x42070590u:return quad(0x45800000u,0x00000000u,0x00000000u,0x00000000u);
    case 0x4205A580u:return quad(0x40800000u,0x00000000u,0x00000000u,0x00000000u);
    case 0x4206D040u:return quad(0x3C8EFA35u,0x00000000u,0x00000000u,0x00000000u);
    case 0x4205A560u:return quad(0x80000000u,0x80000000u,0x80000000u,0x80000000u);
    case 0x4205AA00u:return quad(0x3A83126Fu,0x00000000u,0x00000000u,0x00000000u);
    case 0x4206CEE0u:return quad(0x42652EE0u,0x00000000u,0x00000000u,0x00000000u);
    case 0x4206CED0u:return quad(0x42652EE0u,0x42652EE0u,0x00000000u,0x00000000u);
    case 0x4206CDC8u:return quad(0x00000000u,0x40768000u,0x00000000u,0x00000000u);
    case 0x4206CDD0u:return quad(0xC3B40000u,0x00000000u,0x00000000u,0x00000000u);
    case 0x4206CDD4u:return quad(0x43340000u,0x00000000u,0x00000000u,0x00000000u);
    case 0x4206CDD8u:return quad(0x43B40000u,0x00000000u,0x00000000u,0x00000000u);
    case 0x4206CDDCu:return quad(0xC3340000u,0x00000000u,0x00000000u,0x00000000u);
    case 0x4209FBE0u:return quad(0x00000000u,0x00000000u,0x00000000u,0xFFFFFFFFu);
    default:throw UnsupportedCandidateHistoryPath("unknown fixed history constant");
    }
}
void cache(Memory& m,Effects& e,U address,bool thread_first=false) {
    U cached,current;
    if(thread_first) {U tls=m.word(0x42518540);current=e.thread_epoch(tls);cached=m.word(address);}
    else {cached=m.word(address);U tls=m.word(0x42518540);current=e.thread_epoch(tls);}
    if(si(cached)>si(current))throw UnsupportedCandidateHistoryPath("history enters a cold TLS initializer");
}

U classify(U pointer,Memory& m) {
    U high=m.half(pointer+2),exponent=high&0x7F80;
    if(exponent==0x7F80) {if(high&0x7F)return 2;return m.half(pointer)?2u:1u;}
    if(!(high&0x7FFF)&&!m.half(pointer))return 0;
    return exponent?0xFFFFFFFFu:0xFFFFFFFEu;
}
void angle_matrix(U output,U angles,Frame frame,Memory& m,Effects& e);
void translated_matrix(U output,U angles,U position,Frame frame,Memory& m,Effects& e);
void matrix_angles(U input,U output,Frame frame,Memory& m,Effects& e);
void matrix_adjust(U pitch,U yaw,U roll,U origin,U delta,U matrix,Frame frame,Memory& m,Effects& e);
U angular(U first,U second,Frame frame,Memory& m,Effects& e);

void angle_matrix(U output,U angles,Frame frame,Memory& m,Effects& e) {
    U esi{},edi{},esp=frame.stack_base;
    U returned32{};
    F xmm0{},xmm1{},xmm2{},xmm3{},xmm4{},xmm5{},xmm6{},xmm7{};

    m.put(esp+0x74,output);m.put(esp+0x78,angles);
    esi=m.word(esp+0x74); //41573525
    edi=m.word(esp+0x78); //41573529
    xmm0=m.s(edi+4); //4157352D
    xmm0=_mm_mul_ss(xmm0,constant(0x4206d040u)); //41573532
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //4157353A
    m.put64(esp+0x28,low64(xmm0)); //4157353E
    m.put64(esp,low64(xmm0)); //41573544
    returned32=e.sin_420338d0_binary32(std::bit_cast<double>(low64(m.p(esp)))); //41573549
    m.put(esp+0x10,returned32); //4157354E
    xmm0=m.s(esp+0x10); //41573552
    m.put(esp+0xc,low(xmm0)); //41573558
    xmm0=m.p(esp+0x28); //4157355E
    m.put64(esp,low64(xmm0)); //41573564
    returned32=e.cos_42030390_binary32(std::bit_cast<double>(low64(m.p(esp)))); //41573569
    m.put(esp+0x14,returned32); //4157356E
    xmm0=m.s(esp+0x14); //41573572
    m.put(esp+8,low(xmm0)); //41573578
    xmm0=m.s(edi); //4157357E
    xmm0=_mm_mul_ss(xmm0,constant(0x4206d040u)); //41573582
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //4157358A
    m.put64(esp+0x28,low64(xmm0)); //4157358E
    m.put64(esp,low64(xmm0)); //41573594
    returned32=e.sin_420338d0_binary32(std::bit_cast<double>(low64(m.p(esp)))); //41573599
    m.put(esp+0x20,returned32); //4157359E
    xmm0=m.s(esp+0x20); //415735A2
    m.putf(esp+0x58,xmm0,false); //415735A8
    xmm0=m.p(esp+0x28); //415735AD
    m.put64(esp,low64(xmm0)); //415735B3
    returned32=e.cos_42030390_binary32(std::bit_cast<double>(low64(m.p(esp)))); //415735B8
    m.put(esp+0x24,returned32); //415735BD
    xmm0=m.s(esp+0x24); //415735C1
    m.putf(esp+0x28,xmm0,false); //415735C7
    xmm0=constant(0x4206d040u); //415735CC
    xmm0=_mm_mul_ss(xmm0,m.s(edi+8)); //415735D4
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //415735D9
    m.put64(esp+0x38,low64(xmm0)); //415735DD
    m.put64(esp,low64(xmm0)); //415735E3
    returned32=e.sin_420338d0_binary32(std::bit_cast<double>(low64(m.p(esp)))); //415735E8
    m.put(esp+0x18,returned32); //415735ED
    xmm0=m.s(esp+0x18); //415735F1
    m.putf(esp+0x48,xmm0,false); //415735F7
    xmm0=m.p(esp+0x38); //415735FC
    m.put64(esp,low64(xmm0)); //41573602
    returned32=e.cos_42030390_binary32(std::bit_cast<double>(low64(m.p(esp)))); //41573607
    m.put(esp+0x1c,returned32); //4157360C
    xmm0=m.s(esp+0x1c); //41573610
    xmm2=m.f(esp+0x28); //41573616
    xmm1=xmm2; //4157361B
    xmm7=m.s(esp+8); //4157361E
    xmm1=_mm_mul_ss(xmm1,xmm7); //41573624
    m.put(esi,low(xmm1)); //41573628
    xmm1=xmm2; //4157362C
    xmm4=m.s(esp+0xc); //4157362F
    xmm1=_mm_mul_ss(xmm1,xmm4); //41573635
    m.put(esi+0x10,low(xmm1)); //41573639
    xmm1=constant(0x4205a560u); //4157363E
    xmm6=m.f(esp+0x58); //41573645
    xmm1=_mm_xor_ps(xmm1,xmm6); //4157364A
    m.put(esi+0x20,low(xmm1)); //4157364D
    xmm1=xmm0; //41573652
    m.putf(esp+0x38,xmm0,false); //41573655
    xmm2=xmm0; //4157365A
    xmm2=_mm_mul_ss(xmm2,xmm7); //4157365D
    xmm1=_mm_mul_ss(xmm1,xmm4); //41573661
    xmm0=m.f(esp+0x48); //41573665
    xmm7=_mm_mul_ss(xmm7,xmm0); //4157366A
    xmm3=xmm7; //4157366E
    xmm3=_mm_mul_ss(xmm3,xmm6); //41573671
    xmm3=_mm_sub_ss(xmm3,xmm1); //41573675
    m.put(esi+4,low(xmm3)); //41573679
    xmm4=_mm_mul_ss(xmm4,xmm0); //4157367E
    xmm3=xmm4; //41573682
    xmm3=_mm_mul_ss(xmm3,xmm6); //41573685
    xmm3=_mm_add_ss(xmm3,xmm2); //41573689
    m.put(esi+0x14,low(xmm3)); //4157368D
    xmm2=_mm_mul_ss(xmm2,xmm6); //41573692
    xmm2=_mm_add_ss(xmm2,xmm4); //41573696
    m.put(esi+8,low(xmm2)); //4157369A
    xmm1=_mm_mul_ss(xmm1,xmm6); //4157369F
    xmm1=_mm_sub_ss(xmm1,xmm7); //415736A3
    m.put(esi+0x18,low(xmm1)); //415736A7
    xmm5=xmm0; //415736AC
    xmm0=m.f(esp+0x38); //415736AF
    xmm5=_mm_unpacklo_ps(xmm5,xmm0); //415736B4
    xmm0=m.f(esp+0x28); //415736B7
    xmm0=_mm_unpacklo_ps(xmm0,xmm0); //415736BC
    xmm0=_mm_mul_ps(xmm0,xmm5); //415736BF
    m.put64(esi+0x24,low64(xmm0)); //415736C2
    m.put(esi+0xc, 0u); //415736C6
    m.put(esi+0x1c, 0u); //415736CD
    m.put(esi+0x2c, 0u); //415736D4
}

void translated_matrix(U output,U angles,U position,Frame frame,Memory& m,Effects& e) {
    U ebx{},esi{},edi{},esp=frame.stack_base;
    U returned32{};
    F xmm0{},xmm1{},xmm2{},xmm3{},xmm4{},xmm5{},xmm6{},xmm7{};

    m.put(esp+0x78,output);m.put(esp+0x7C,angles);m.put(esp+0x80,position);
    esi=m.word(esp+0x80); //415730C6
    edi=m.word(esp+0x78); //415730CD
    ebx=m.word(esp+0x7c); //415730D1
    xmm0=m.s(ebx+4); //415730D5
    xmm0=_mm_mul_ss(xmm0,constant(0x4206d040u)); //415730DA
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //415730E2
    m.put64(esp+0x28,low64(xmm0)); //415730E6
    m.put64(esp,low64(xmm0)); //415730EC
    returned32=e.sin_420338d0_binary32(std::bit_cast<double>(low64(m.p(esp)))); //415730F1
    m.put(esp+0x10,returned32); //415730F6
    xmm0=m.s(esp+0x10); //415730FA
    m.put(esp+0xc,low(xmm0)); //41573100
    xmm0=m.p(esp+0x28); //41573106
    m.put64(esp,low64(xmm0)); //4157310C
    returned32=e.cos_42030390_binary32(std::bit_cast<double>(low64(m.p(esp)))); //41573111
    m.put(esp+0x14,returned32); //41573116
    xmm0=m.s(esp+0x14); //4157311A
    m.put(esp+8,low(xmm0)); //41573120
    xmm0=m.s(ebx); //41573126
    xmm0=_mm_mul_ss(xmm0,constant(0x4206d040u)); //4157312A
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //41573132
    m.put64(esp+0x28,low64(xmm0)); //41573136
    m.put64(esp,low64(xmm0)); //4157313C
    returned32=e.sin_420338d0_binary32(std::bit_cast<double>(low64(m.p(esp)))); //41573141
    m.put(esp+0x20,returned32); //41573146
    xmm0=m.s(esp+0x20); //4157314A
    m.putf(esp+0x58,xmm0,false); //41573150
    xmm0=m.p(esp+0x28); //41573155
    m.put64(esp,low64(xmm0)); //4157315B
    returned32=e.cos_42030390_binary32(std::bit_cast<double>(low64(m.p(esp)))); //41573160
    m.put(esp+0x24,returned32); //41573165
    xmm0=m.s(esp+0x24); //41573169
    m.putf(esp+0x28,xmm0,false); //4157316F
    xmm0=constant(0x4206d040u); //41573174
    xmm0=_mm_mul_ss(xmm0,m.s(ebx+8)); //4157317C
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //41573181
    m.put64(esp+0x38,low64(xmm0)); //41573185
    m.put64(esp,low64(xmm0)); //4157318B
    returned32=e.sin_420338d0_binary32(std::bit_cast<double>(low64(m.p(esp)))); //41573190
    m.put(esp+0x18,returned32); //41573195
    xmm0=m.s(esp+0x18); //41573199
    m.putf(esp+0x48,xmm0,false); //4157319F
    xmm0=m.p(esp+0x38); //415731A4
    m.put64(esp,low64(xmm0)); //415731AA
    returned32=e.cos_42030390_binary32(std::bit_cast<double>(low64(m.p(esp)))); //415731AF
    m.put(esp+0x1c,returned32); //415731B4
    xmm0=m.s(esp+0x1c); //415731B8
    xmm2=m.f(esp+0x28); //415731BE
    xmm1=xmm2; //415731C3
    xmm7=m.s(esp+8); //415731C6
    xmm1=_mm_mul_ss(xmm1,xmm7); //415731CC
    m.put(edi,low(xmm1)); //415731D0
    xmm1=xmm2; //415731D4
    xmm4=m.s(esp+0xc); //415731D7
    xmm1=_mm_mul_ss(xmm1,xmm4); //415731DD
    m.put(edi+0x10,low(xmm1)); //415731E1
    xmm1=constant(0x4205a560u); //415731E6
    xmm6=m.f(esp+0x58); //415731ED
    xmm1=_mm_xor_ps(xmm1,xmm6); //415731F2
    m.put(edi+0x20,low(xmm1)); //415731F5
    xmm1=xmm0; //415731FA
    m.putf(esp+0x38,xmm0,false); //415731FD
    xmm2=xmm0; //41573202
    xmm2=_mm_mul_ss(xmm2,xmm7); //41573205
    xmm1=_mm_mul_ss(xmm1,xmm4); //41573209
    xmm0=m.f(esp+0x48); //4157320D
    xmm7=_mm_mul_ss(xmm7,xmm0); //41573212
    xmm3=xmm7; //41573216
    xmm3=_mm_mul_ss(xmm3,xmm6); //41573219
    xmm3=_mm_sub_ss(xmm3,xmm1); //4157321D
    m.put(edi+4,low(xmm3)); //41573221
    xmm4=_mm_mul_ss(xmm4,xmm0); //41573226
    xmm3=xmm4; //4157322A
    xmm3=_mm_mul_ss(xmm3,xmm6); //4157322D
    xmm3=_mm_add_ss(xmm3,xmm2); //41573231
    m.put(edi+0x14,low(xmm3)); //41573235
    xmm2=_mm_mul_ss(xmm2,xmm6); //4157323A
    xmm2=_mm_add_ss(xmm2,xmm4); //4157323E
    m.put(edi+8,low(xmm2)); //41573242
    xmm1=_mm_mul_ss(xmm1,xmm6); //41573247
    xmm1=_mm_sub_ss(xmm1,xmm7); //4157324B
    m.put(edi+0x18,low(xmm1)); //4157324F
    xmm5=xmm0; //41573254
    xmm0=m.f(esp+0x38); //41573257
    xmm5=_mm_unpacklo_ps(xmm5,xmm0); //4157325C
    xmm0=m.f(esp+0x28); //4157325F
    xmm0=_mm_unpacklo_ps(xmm0,xmm0); //41573264
    xmm0=_mm_mul_ps(xmm0,xmm5); //41573267
    m.put64(edi+0x24,low64(xmm0)); //4157326A
    m.put(edi+0xc, 0u); //4157326E
    m.put(edi+0x1c, 0u); //41573275
    m.put(edi+0x2c, 0u); //4157327C
    xmm0=m.s(esi); //41573283
    m.put(edi+0xc,low(xmm0)); //41573287
    xmm0=m.s(esi+4); //4157328C
    m.put(edi+0x1c,low(xmm0)); //41573291
    xmm0=m.s(esi+8); //41573296
    m.put(edi+0x2c,low(xmm0)); //4157329B
}

void matrix_angles(U input,U output,Frame frame,Memory& m,Effects& e) {
    U eax{},esi{},esp=frame.stack_base,ebp=frame.frame_pointer;
    U returned32{}; std::uint64_t returned64{};
    F xmm0{},xmm1{},xmm2{},xmm3{},compared_left{},compared_right{};

    m.put(ebp+8,input);m.put(ebp+0xC,output);
    esi=m.word(ebp+0xc); //4157499A
    eax=m.word(ebp+8); //4157499D
    xmm0=m.s(eax); //415749A0
    xmm1=m.s(eax+0x10); //415749A4
    xmm2=m.s(eax+0x20); //415749A9
    m.putf(esp+0x40,xmm2,true); //415749AE
    xmm2=xmm0; //415749B3
    xmm2=_mm_mul_ss(xmm2,xmm0); //415749B6
    xmm3=xmm1; //415749BA
    xmm3=_mm_mul_ss(xmm3,xmm1); //415749BD
    xmm3=_mm_add_ss(xmm3,xmm2); //415749C1
    xmm2=_mm_xor_ps(xmm2,xmm2); //415749C5
    xmm2=_mm_move_ss(xmm2,_mm_sqrt_ss(xmm3)); //415749C8
    m.put(esp+0x10,low(xmm2)); //415749CC
    compared_left=xmm2;compared_right=constant(0x4205aa00u); //415749D2
    if(le(compared_left,compared_right))goto label_41574A83; //415749D9
    xmm2=m.s(eax+0x24); //415749DF
    m.put(esp+0x18,low(xmm2)); //415749E4
    xmm2=m.s(eax+0x28); //415749EA
    m.put(esp+0x14,low(xmm2)); //415749EF
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //415749F5
    xmm1=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm1),xmm1)); //415749F9
    m.put64(esp+8,low64(xmm0)); //415749FD
    m.put64(esp,low64(xmm1)); //41574A03
    returned64=e.atan2_4202f7d0_binary64(std::bit_cast<double>(low64(m.p(esp))),std::bit_cast<double>(low64(m.p(esp+8)))); //41574A08
    m.put64(esp+0x28,returned64); //41574A0D
    xmm1=m.f(esp+0x40,true); //41574A11
    xmm1=_mm_xor_ps(xmm1,constant(0x4205a560u)); //41574A16
    xmm0=m.s(esp+0x10); //41574A1D
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //41574A23
    xmm1=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm1),xmm1)); //41574A27
    m.put64(esp+8,low64(xmm0)); //41574A2B
    m.put64(esp,low64(xmm1)); //41574A31
    returned64=e.atan2_4202f7d0_binary64(std::bit_cast<double>(low64(m.p(esp))),std::bit_cast<double>(low64(m.p(esp+8)))); //41574A36
    m.put64(esp+0x20,returned64); //41574A3B
    xmm0=m.s(esp+0x14); //41574A3F
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //41574A45
    xmm1=m.s(esp+0x18); //41574A49
    xmm1=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm1),xmm1)); //41574A4F
    m.put64(esp+8,low64(xmm0)); //41574A53
    m.put64(esp,low64(xmm1)); //41574A59
    returned32=e.atan2_4202f7d0_binary32(std::bit_cast<double>(low64(m.p(esp))),std::bit_cast<double>(low64(m.p(esp+8)))); //41574A5E
    m.put(esp+0x1c,returned32); //41574A63
    xmm0=m.s(esp+0x1c); //41574A67
    xmm0=_mm_mul_ss(xmm0,constant(0x4206cee0u)); //41574A6D
    xmm1=m.p(esp+0x20); //41574A75
    xmm1=_mm_movelh_ps(xmm1,m.p(esp+0x28)); //41574A7B
    goto label_41574AED; //41574A81
label_41574A83:
    xmm0=m.s(eax+0x14); //41574A83
    xmm1=m.s(eax+4); //41574A88
    xmm1=_mm_xor_ps(xmm1,constant(0x4205a560u)); //41574A8D
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //41574A94
    xmm1=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm1),xmm1)); //41574A98
    m.put64(esp+8,low64(xmm0)); //41574A9C
    m.put64(esp,low64(xmm1)); //41574AA2
    returned64=e.atan2_4202f7d0_binary64(std::bit_cast<double>(low64(m.p(esp))),std::bit_cast<double>(low64(m.p(esp+8)))); //41574AA7
    m.put64(esp+0x38,returned64); //41574AAC
    xmm1=m.f(esp+0x40,true); //41574AB0
    xmm1=_mm_xor_ps(xmm1,constant(0x4205a560u)); //41574AB5
    xmm0=m.s(esp+0x10); //41574ABC
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm0)); //41574AC2
    xmm1=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm1),xmm1)); //41574AC6
    m.put64(esp+8,low64(xmm0)); //41574ACA
    m.put64(esp,low64(xmm1)); //41574AD0
    returned64=e.atan2_4202f7d0_binary64(std::bit_cast<double>(low64(m.p(esp))),std::bit_cast<double>(low64(m.p(esp+8)))); //41574AD5
    m.put64(esp+0x30,returned64); //41574ADA
    xmm1=m.p(esp+0x30); //41574ADE
    xmm1=_mm_movelh_ps(xmm1,m.p(esp+0x38)); //41574AE4
    xmm0=_mm_xor_ps(xmm0,xmm0); //41574AEA
label_41574AED:
    xmm1=_mm_cvtpd_ps(_mm_castps_pd(xmm1)); //41574AED
    xmm1=_mm_mul_ps(xmm1,constant(0x4206ced0u)); //41574AF1
    m.put64(esi,low64(xmm1)); //41574AF8
    m.put(esi+8,low(xmm0)); //41574AFB
}

void matrix_adjust(U pitch,U yaw,U roll,U origin,U delta,U matrix,Frame frame,Memory& m,Effects& e) {
    U eax{},ebx{},esi{},edi{},esp=frame.stack_base,ebp=frame.frame_pointer;
    U returned32{};
    F xmm0{},xmm1{},xmm2{},xmm3{},xmm4{},xmm5{},xmm6{},xmm7{},compared_left{},compared_right{};
    U compared_u{};
    m.put(ebp+8,pitch);m.put(ebp+0xC,yaw);m.put(ebp+0x10,roll);m.put(ebp+0x14,origin);m.put(ebp+0x18,delta);m.put(ebp+0x1C,matrix);
    xmm2=m.s(ebp+0x18); //413F4A0F
    xmm0=m.s(ebp+0x10); //413F4A14
    xmm1=m.s(ebp+8); //413F4A19
    m.put(esp+0x64,low(xmm1)); //413F4A2C
    m.put(esp+0x6c,low(xmm0)); //413F4A32
    xmm0=_mm_xor_ps(xmm0,xmm0); //413F4A38
    compared_left=xmm0;compared_right=xmm2; //413F4A3B
    if(equal_flags(compared_left,compared_right))goto label_413F4D3F; //413F4A3E
    esi=m.word(ebp+0x1c); //413F4A44
    edi=m.word(ebp+0x14); //413F4A47
    xmm0=m.s(ebp+0xc); //413F4A4A
    xmm0=_mm_add_ss(xmm0,xmm2); //413F4A4F
    m.put(esp+0x10,low(xmm0)); //413F4A53
    m.put(esp+0xa0,low(xmm0)); //413F4A59
    ebx=(esp+0xa0); //413F4A62
    esp-=4;m.put(esp,ebx); //413F4A69
    eax=classify(m.word(esp),m); //413F4A6A
    xmm0=m.s(esp+0x14); //413F4A6F
    esp+=4u; //413F4A75
    compared_u=eax&0xFFFFu; //413F4A78
    if(compared_u == 2u)goto label_413F4A9C; //413F4A7C
    m.put(esp+0xa0,low(xmm0)); //413F4A7E
    esp-=4;m.put(esp,ebx); //413F4A87
    eax=classify(m.word(esp),m); //413F4A88
    xmm1=m.s(esp+0x14); //413F4A8D
    esp+=4u; //413F4A93
    compared_u=eax&0xFFFFu; //413F4A96
    if(compared_u != 1u)goto label_413F4A9F; //413F4A9A
label_413F4A9C:
    xmm1=_mm_xor_ps(xmm1,xmm1); //413F4A9C
label_413F4A9F:
    esp-=0x10u; //413F4A9F
    xmm0=constant(0x4206cdc8u); //413F4AA2
    m.put64(esp+8,low64(xmm0)); //413F4AAA
    xmm0=_mm_xor_ps(xmm0,xmm0); //413F4AB0
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm1)); //413F4AB3
    m.put64(esp,low64(xmm0)); //413F4AB7
    returned32=e.fmod_42031040_binary32(std::bit_cast<double>(low64(m.p(esp))),std::bit_cast<double>(low64(m.p(esp+8)))); //413F4ABC
    esp+=0x10u; //413F4AC1
    m.put(esp+0xc,returned32); //413F4AC4
    xmm1=m.s(esp+0xc); //413F4AC8
    xmm2=constant(0x4206cdd0u); //413F4ACE
    xmm2=_mm_add_ss(xmm2,xmm1); //413F4AD6
    xmm0=constant(0x4206cdd4u); //413F4ADA
    xmm0=_mm_cmplt_ss(xmm0,xmm1); //413F4AE2
    xmm2=_mm_and_ps(xmm2,xmm0); //413F4AE7
    xmm0=_mm_andnot_ps(xmm0,xmm1); //413F4AEA
    xmm0=_mm_or_ps(xmm0,xmm2); //413F4AED
    xmm1=constant(0x4206cdd8u); //413F4AF0
    xmm2=xmm0; //413F4AF8
    xmm2=_mm_cmplt_ss(xmm2,constant(0x4206cddcu)); //413F4AFB
    xmm1=_mm_add_ss(xmm1,xmm0); //413F4B04
    xmm1=_mm_and_ps(xmm1,xmm2); //413F4B08
    xmm2=_mm_andnot_ps(xmm2,xmm0); //413F4B0B
    xmm2=_mm_or_ps(xmm2,xmm1); //413F4B0E
    m.put(esp+0x68,low(xmm2)); //413F4B11
    m.put(esp+0x58, 0u); //413F4B17
    xmm0=m.s(ebp+0x18); //413F4B1F
    m.put(esp+0x5c,low(xmm0)); //413F4B24
    m.put(esp+0x60, 0u); //413F4B2A
    eax=(esp+0x58); //413F4B32
    esp-=4;m.put(esp,eax); //413F4B36
    esp-=4;m.put(esp,ebx); //413F4B37
    angle_matrix(m.word(esp),m.word(esp+4),e.frame_for_call(0x41573520u,0x413F4B38u,frame.stack_base),m,e); //413F4B38
    esp+=8u; //413F4B3D
    xmm4=m.f(esi+0xc); //413F4B40
    xmm1=m.s(esi+0x2c); //413F4B44
    xmm0=m.s(edi+8); //413F4B49
    m.put(esp+0x10,low(xmm0)); //413F4B4E
    xmm1=_mm_sub_ss(xmm1,xmm0); //413F4B54
    xmm2=m.s(esi+0x1c); //413F4B58
    xmm6=m.f(esp+0xa0,true); //413F4B5D
    xmm7=m.f(esp+0xa4); //413F4B65
    xmm5=m.f(esp+0xa8); //413F4B6D
    xmm3=m.p(edi); //413F4B75
    xmm2=_mm_movelh_ps(xmm2,xmm4); //413F4B79
    xmm2=_mm_shuffle_ps(xmm2,xmm4,0xe2); //413F4B7C
    xmm2=_mm_sub_ps(xmm2,xmm3); //413F4B80
    xmm0=m.s(esp+0xb0); //413F4B83
    xmm0=_mm_movelh_ps(xmm0,xmm7); //413F4B8C
    xmm0=_mm_shuffle_ps(xmm0,xmm7,0xe2); //413F4B8F
    xmm4=xmm2; //413F4B93
    xmm4=_mm_shuffle_ps(xmm4,xmm2,0xe1); //413F4B96
    xmm4=_mm_mul_ps(xmm4,xmm0); //413F4B9A
    xmm0=m.s(esp+0xb4); //413F4B9D
    xmm0=_mm_movelh_ps(xmm0,xmm6); //413F4BA6
    xmm0=_mm_shuffle_ps(xmm0,xmm6,0xe2); //413F4BA9
    xmm6=m.s(esp+0xb8); //413F4BAD
    xmm5=_mm_unpacklo_ps(xmm5,xmm6); //413F4BB6
    xmm6=m.s(esp+0xc8); //413F4BB9
    xmm6=_mm_mul_ss(xmm6,xmm1); //413F4BC2
    xmm1=_mm_unpacklo_ps(xmm1,xmm1); //413F4BC6
    xmm1=_mm_mul_ps(xmm1,xmm5); //413F4BC9
    xmm5=m.f(esp+0xac); //413F4BCC
    xmm0=_mm_mul_ps(xmm0,xmm2); //413F4BD4
    xmm1=_mm_add_ps(xmm1,xmm0); //413F4BD7
    xmm0=m.s(esp+0xbc); //413F4BDA
    xmm5=_mm_unpacklo_ps(xmm5,xmm0); //413F4BE3
    xmm0=m.s(esp+0xc0); //413F4BE6
    xmm0=_mm_mul_ss(xmm0,xmm2); //413F4BEF
    xmm2=_mm_shuffle_ps(xmm2,xmm2,0x55); //413F4BF3
    xmm2=_mm_mul_ss(xmm2,m.s(esp+0xc4)); //413F4BF7
    xmm0=_mm_add_ss(xmm0,xmm6); //413F4C00
    xmm2=_mm_add_ss(xmm2,xmm0); //413F4C04
    xmm2=_mm_add_ss(xmm2,m.s(esp+0xcc)); //413F4C08
    xmm5=_mm_add_ps(xmm5,xmm4); //413F4C11
    xmm1=_mm_add_ps(xmm1,xmm3); //413F4C14
    xmm1=_mm_add_ps(xmm1,xmm5); //413F4C17
    m.put64(esp+0x4c,low64(xmm1)); //413F4C1A
    xmm2=_mm_add_ss(xmm2,m.s(esp+0x10)); //413F4C1F
    m.put(esp+0x54,low(xmm2)); //413F4C25
    xmm5=m.f(esi,true); //413F4C2B
    xmm4=m.f(esi+0x10,true); //413F4C2E
    xmm2=m.f(esi+0x20,true); //413F4C32
    xmm0=_mm_xor_ps(xmm0,xmm0); //413F4C36
    xmm1=_mm_xor_ps(xmm1,xmm1); //413F4C39
    xmm1=_mm_shuffle_ps(xmm1,xmm5,0x20); //413F4C3C
    xmm5=_mm_shuffle_ps(xmm5,xmm1,0x24); //413F4C40
    xmm1=_mm_xor_ps(xmm1,xmm1); //413F4C44
    xmm1=_mm_shuffle_ps(xmm1,xmm4,0x20); //413F4C47
    xmm4=_mm_shuffle_ps(xmm4,xmm1,0x24); //413F4C4B
    xmm0=_mm_shuffle_ps(xmm0,xmm2,0x20); //413F4C4F
    xmm2=_mm_shuffle_ps(xmm2,xmm0,0x24); //413F4C53
    m.putf(esp+0x10,xmm2,true); //413F4C57
    xmm7=m.f(esp+0xa0,true); //413F4C5C
    xmm6=m.f(esp+0xb0,true); //413F4C64
    xmm1=xmm7; //413F4C6C
    xmm1=_mm_shuffle_ps(xmm1,xmm7,0); //413F4C6F
    xmm0=xmm7; //413F4C73
    xmm0=_mm_shuffle_ps(xmm0,xmm7,0x55); //413F4C76
    xmm1=_mm_mul_ps(xmm1,xmm5); //413F4C7A
    xmm0=_mm_mul_ps(xmm0,xmm4); //413F4C7D
    xmm0=_mm_add_ps(xmm0,xmm1); //413F4C80
    m.putf(esp+0x30,xmm0,true); //413F4C83
    xmm1=xmm6; //413F4C88
    xmm1=_mm_shuffle_ps(xmm1,xmm6,0); //413F4C8B
    xmm0=xmm6; //413F4C8F
    xmm0=_mm_shuffle_ps(xmm0,xmm6,0x55); //413F4C92
    xmm1=_mm_mul_ps(xmm1,xmm5); //413F4C96
    xmm0=_mm_mul_ps(xmm0,xmm4); //413F4C99
    xmm0=_mm_add_ps(xmm0,xmm1); //413F4C9C
    m.putf(esp+0x20,xmm0,true); //413F4C9F
    xmm0=m.f(esp+0xc0,true); //413F4CA4
    xmm1=xmm0; //413F4CAC
    xmm1=_mm_shuffle_ps(xmm1,xmm0,0); //413F4CAF
    xmm1=_mm_mul_ps(xmm1,xmm5); //413F4CB3
    xmm5=xmm0; //413F4CB6
    xmm5=_mm_shuffle_ps(xmm5,xmm0,0x55); //413F4CB9
    xmm5=_mm_mul_ps(xmm5,xmm4); //413F4CBD
    xmm5=_mm_add_ps(xmm5,xmm1); //413F4CC0
    xmm4=constant(0x4209fbe0u); //413F4CC3
    xmm3=xmm7; //413F4CCA
    xmm7=_mm_and_ps(xmm7,xmm4); //413F4CCD
    xmm2=xmm6; //413F4CD0
    xmm6=_mm_and_ps(xmm6,xmm4); //413F4CD3
    xmm4=_mm_and_ps(xmm4,xmm0); //413F4CD6
    xmm3=_mm_shuffle_ps(xmm3,xmm3,0xaa); //413F4CD9
    xmm1=m.f(esp+0x10,true); //413F4CDD
    xmm3=_mm_mul_ps(xmm3,xmm1); //413F4CE2
    xmm2=_mm_shuffle_ps(xmm2,xmm2,0xaa); //413F4CE5
    xmm2=_mm_mul_ps(xmm2,xmm1); //413F4CE9
    xmm0=_mm_shuffle_ps(xmm0,xmm0,0xaa); //413F4CEC
    xmm0=_mm_mul_ps(xmm0,xmm1); //413F4CF0
    xmm7=_mm_add_ps(xmm7,xmm3); //413F4CF3
    xmm7=_mm_add_ps(xmm7,m.f(esp+0x30)); //413F4CF6
    xmm6=_mm_add_ps(xmm6,xmm2); //413F4CFB
    xmm6=_mm_add_ps(xmm6,m.f(esp+0x20)); //413F4CFE
    xmm4=_mm_add_ps(xmm4,xmm0); //413F4D03
    xmm4=_mm_add_ps(xmm4,xmm5); //413F4D06
    m.putf(esp+0x70,xmm7,true); //413F4D09
    m.putf(esp+0x80,xmm6,true); //413F4D0E
    m.putf(esp+0x90,xmm4,true); //413F4D16
    edi=(esp+0x64); //413F4D1E
    eax=(esp+0x70); //413F4D22
    esp-=4;m.put(esp,edi); //413F4D26
    esp-=4;m.put(esp,eax); //413F4D27
    matrix_angles(m.word(esp),m.word(esp+4),e.frame_for_call(0x41574990u,0x413F4D28u,frame.stack_base),m,e); //413F4D28
    esp+=8u; //413F4D2D
    eax=(esp+0x4c); //413F4D30
    esp-=4;m.put(esp,eax); //413F4D34
    esp-=4;m.put(esp,edi); //413F4D35
    esp-=4;m.put(esp,esi); //413F4D36
    translated_matrix(m.word(esp),m.word(esp+4),m.word(esp+8),e.frame_for_call(0x415730C0u,0x413F4D37u,frame.stack_base),m,e); //413F4D37
    esp+=0xcu; //413F4D3C
label_413F4D3F:;
}

U angular(U first,U second,Frame frame,Memory& m,Effects& e) {
    U eax{},esi{},esp=frame.stack_base;
    U returned32{};
    F xmm0{},xmm1{},xmm2{};
    U compared_u{};
    m.put(esp+0x40,first);m.put(esp+0x44,second);
    xmm0=m.s(esp+0x40); //41573C44
    m.put(esp+0x30,low(xmm0)); //41573C55
    esi=(esp+0x30); //41573C5B
    m.put(esp, esi); //41573C5F
    eax=classify(m.word(esp),m); //41573C62
    xmm0=m.s(esp+0x40); //41573C67
    compared_u=eax&0xFFFFu; //41573C6D
    if(compared_u == 2u)goto label_41573C8D; //41573C71
    m.put(esp+0x30,low(xmm0)); //41573C73
    m.put(esp, esi); //41573C79
    eax=classify(m.word(esp),m); //41573C7C
    xmm1=m.s(esp+0x40); //41573C81
    compared_u=eax&0xFFFFu; //41573C87
    if(compared_u != 1u)goto label_41573C90; //41573C8B
label_41573C8D:
    xmm1=_mm_xor_ps(xmm1,xmm1); //41573C8D
label_41573C90:
    xmm0=constant(0x4206cdc8u); //41573C90
    m.put64(esp+8,low64(xmm0)); //41573C98
    xmm0=_mm_xor_ps(xmm0,xmm0); //41573C9E
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm1)); //41573CA1
    m.put64(esp,low64(xmm0)); //41573CA5
    returned32=e.fmod_42031040_binary32(std::bit_cast<double>(low64(m.p(esp))),std::bit_cast<double>(low64(m.p(esp+8)))); //41573CAA
    m.put(esp+0x1c,returned32); //41573CAF
    xmm1=m.s(esp+0x1c); //41573CB3
    xmm2=constant(0x4206cdd0u); //41573CB9
    xmm2=_mm_add_ss(xmm2,xmm1); //41573CC1
    xmm0=constant(0x4206cdd4u); //41573CC5
    xmm0=_mm_cmplt_ss(xmm0,xmm1); //41573CCD
    xmm2=_mm_and_ps(xmm2,xmm0); //41573CD2
    xmm0=_mm_andnot_ps(xmm0,xmm1); //41573CD5
    xmm0=_mm_or_ps(xmm0,xmm2); //41573CD8
    xmm1=constant(0x4206cdd8u); //41573CDB
    xmm1=_mm_add_ss(xmm1,xmm0); //41573CE3
    xmm2=xmm0; //41573CE7
    xmm2=_mm_cmplt_ss(xmm2,constant(0x4206cddcu)); //41573CEA
    xmm1=_mm_and_ps(xmm1,xmm2); //41573CF3
    xmm2=_mm_andnot_ps(xmm2,xmm0); //41573CF6
    xmm2=_mm_or_ps(xmm2,xmm1); //41573CF9
    m.putf(esp+0x20,xmm2,false); //41573CFC
    xmm0=m.s(esp+0x44); //41573D01
    m.put(esp+0x30,low(xmm0)); //41573D07
    m.put(esp, esi); //41573D0D
    eax=classify(m.word(esp),m); //41573D10
    xmm0=m.s(esp+0x44); //41573D15
    compared_u=eax&0xFFFFu; //41573D1B
    if(compared_u == 2u)goto label_41573D3B; //41573D1F
    m.put(esp+0x30,low(xmm0)); //41573D21
    m.put(esp, esi); //41573D27
    eax=classify(m.word(esp),m); //41573D2A
    xmm1=m.s(esp+0x44); //41573D2F
    compared_u=eax&0xFFFFu; //41573D35
    if(compared_u != 1u)goto label_41573D3E; //41573D39
label_41573D3B:
    xmm1=_mm_xor_ps(xmm1,xmm1); //41573D3B
label_41573D3E:
    xmm0=constant(0x4206cdc8u); //41573D3E
    m.put64(esp+8,low64(xmm0)); //41573D46
    xmm0=_mm_xor_ps(xmm0,xmm0); //41573D4C
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm1)); //41573D4F
    m.put64(esp,low64(xmm0)); //41573D53
    returned32=e.fmod_42031040_binary32(std::bit_cast<double>(low64(m.p(esp))),std::bit_cast<double>(low64(m.p(esp+8)))); //41573D58
    m.put(esp+0x18,returned32); //41573D5D
    xmm1=m.s(esp+0x18); //41573D61
    xmm2=constant(0x4206cdd0u); //41573D67
    xmm2=_mm_add_ss(xmm2,xmm1); //41573D6F
    xmm0=constant(0x4206cdd4u); //41573D73
    xmm0=_mm_cmplt_ss(xmm0,xmm1); //41573D7B
    xmm2=_mm_and_ps(xmm2,xmm0); //41573D80
    xmm0=_mm_andnot_ps(xmm0,xmm1); //41573D83
    xmm0=_mm_or_ps(xmm0,xmm2); //41573D86
    xmm1=constant(0x4206cdd8u); //41573D89
    xmm1=_mm_add_ss(xmm1,xmm0); //41573D91
    xmm2=xmm0; //41573D95
    xmm2=_mm_cmplt_ss(xmm2,constant(0x4206cddcu)); //41573D98
    xmm1=_mm_and_ps(xmm1,xmm2); //41573DA1
    xmm2=_mm_andnot_ps(xmm2,xmm0); //41573DA4
    xmm2=_mm_or_ps(xmm2,xmm1); //41573DA7
    xmm0=m.f(esp+0x20); //41573DAA
    xmm0=_mm_sub_ss(xmm0,xmm2); //41573DAF
    m.putf(esp+0x20,xmm0,false); //41573DB3
    m.put(esp+0x30,low(xmm0)); //41573DB8
    m.put(esp, esi); //41573DBE
    eax=classify(m.word(esp),m); //41573DC1
    xmm0=m.f(esp+0x20); //41573DC6
    compared_u=eax&0xFFFFu; //41573DCB
    if(compared_u == 2u)goto label_41573DEA; //41573DCF
    m.put(esp+0x30,low(xmm0)); //41573DD1
    m.put(esp, esi); //41573DD7
    eax=classify(m.word(esp),m); //41573DDA
    xmm1=m.f(esp+0x20); //41573DDF
    compared_u=eax&0xFFFFu; //41573DE4
    if(compared_u != 1u)goto label_41573DED; //41573DE8
label_41573DEA:
    xmm1=_mm_xor_ps(xmm1,xmm1); //41573DEA
label_41573DED:
    xmm0=constant(0x4206cdc8u); //41573DED
    m.put64(esp+8,low64(xmm0)); //41573DF5
    xmm0=_mm_xor_ps(xmm0,xmm0); //41573DFB
    xmm0=_mm_castpd_ps(_mm_cvtss_sd(_mm_castps_pd(xmm0),xmm1)); //41573DFE
    m.put64(esp,low64(xmm0)); //41573E02
    returned32=e.fmod_42031040_binary32(std::bit_cast<double>(low64(m.p(esp))),std::bit_cast<double>(low64(m.p(esp+8)))); //41573E07
    m.put(esp+0x10,returned32); //41573E0C
    xmm0=m.s(esp+0x10); //41573E10
    xmm1=constant(0x4206cdd0u); //41573E16
    xmm1=_mm_add_ss(xmm1,xmm0); //41573E1E
    xmm2=constant(0x4206cdd4u); //41573E22
    xmm2=_mm_cmplt_ss(xmm2,xmm0); //41573E2A
    xmm1=_mm_and_ps(xmm1,xmm2); //41573E2F
    xmm2=_mm_andnot_ps(xmm2,xmm0); //41573E32
    xmm2=_mm_or_ps(xmm2,xmm1); //41573E35
    xmm0=constant(0x4206cdd8u); //41573E38
    xmm1=xmm2; //41573E40
    xmm1=_mm_cmplt_ss(xmm1,constant(0x4206cddcu)); //41573E43
    xmm0=_mm_add_ss(xmm0,xmm2); //41573E4C
    xmm0=_mm_and_ps(xmm0,xmm1); //41573E50
    xmm1=_mm_andnot_ps(xmm1,xmm2); //41573E53
    xmm1=_mm_or_ps(xmm1,xmm0); //41573E56
    m.put(esp+0x14,low(xmm1)); //41573E59
    return m.word(frame.stack_base+0x14);
}

void selection_diagnostic( Frame frame,Memory& m,Effects&) {
    U eax{},ecx{},edx{},esi{},esp=frame.stack_base;

    F xmm0{};

    esi=esp;
    m.put(esi+4, 0x7e88b12u); //413F9F59
    m.put(esi, 0x19478b7cu); //413F9F60
    eax=m.word(esi); //413F9F66
    ecx=m.word(esi+4); //413F9F68
    m.put(esi+0xb4, ecx); //413F9F6B
    m.put(esi+0xb0, eax); //413F9F71
    m.put(esi+4, 0xd72a9100u); //413F9F77
    m.put(esi, 0x6b13e33fu); //413F9F7E
    eax=m.word(esi); //413F9F84
    ecx=m.word(esi+4); //413F9F86
    m.put(esi+0xbc, ecx); //413F9F89
    m.put(esi+0xb8, eax); //413F9F8F
    m.put(esi+4, 0x54d79895u); //413F9F95
    m.put(esi, 0xa3910205u); //413F9F9C
    eax=m.word(esi); //413F9FA2
    ecx=m.word(esi+4); //413F9FA4
    m.put(esi+0xc4, ecx); //413F9FA7
    m.put(esi+0xc0, eax); //413F9FAD
    m.put(esi+4, 0xf19adca4u); //413F9FB3
    m.put(esi, 0xf060f3d8u); //413F9FBA
    eax=m.word(esi); //413F9FC0
    ecx=m.word(esi+4); //413F9FC2
    m.put(esi+0xcc, ecx); //413F9FC5
    m.put(esi+0xc8, eax); //413F9FCB
    m.put(esi+4, 0x7380ec7bu); //413F9FD1
    m.put(esi, 0x552fd411u); //413F9FD8
    eax=m.word(esi); //413F9FDE
    ecx=m.word(esi+4); //413F9FE0
    m.put(esi+4, ecx); //413F9FE3
    m.put(esi, eax); //413F9FE6
    m.put(esi+0x64, 0xbe4df872u); //413F9FE8
    m.put(esi+0x60, 0x24748d56u); //413F9FEF
    eax=m.word(esi+0x60); //413F9FF6
    ecx=m.word(esi+0x64); //413F9FF9
    m.put(esi+0xc, ecx); //413F9FFC
    m.put(esi+8, eax); //413F9FFF
    m.put(esi+0x64, 0x54d79895u); //413FA002
    m.put(esi+0x60, 0xa391026bu); //413FA009
    eax=m.word(esi+0x60); //413FA010
    ecx=m.word(esi+0x64); //413FA013
    m.put(esi+0x14, ecx); //413FA016
    m.put(esi+0x10, eax); //413FA019
    m.put(esi+0x64, 0xf19adca4u); //413FA01C
    m.put(esi+0x60, 0xf060f3d8u); //413FA023
    eax=m.word(esi+0x60); //413FA02A
    ecx=m.word(esi+0x64); //413FA02D
    m.put(esi+0x1c, ecx); //413FA030
    m.put(esi+0x18, eax); //413FA033
    eax=esi; //413FA036
    m.put(esi+0x60, eax); //413FA038
    m.put(esi+0x64, 0u); //413FA03B
    ecx=m.word(esi+0x60); //413FA042
    edx=m.word(esi+0x64); //413FA045
    xmm0=m.f(esi+0xb0,true); //413FA048
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //413FA04F
    m.putf(esi+0xb0,xmm0,true); //413FA052
    xmm0=m.f(esi+0xc0,true); //413FA059
    xmm0=_mm_xor_ps(xmm0,m.f(ecx+0x10)); //413FA060
    m.putf(esi+0xc0,xmm0,true); //413FA064
    m.put(esi+4, 0x32e59f1au); //413FA06B
    m.put(esi, 0x17708055u); //413FA072
    ecx=m.word(esi); //413FA078
    edx=m.word(esi+4); //413FA07A
    m.put(esi+0x64, edx); //413FA07D
    m.put(esi+0x60, ecx); //413FA080
    m.put(esi+4, 0xd9239106u); //413FA083
    m.put(esi, 0x4519e438u); //413FA08A
    ecx=m.word(esi); //413FA090
    edx=m.word(esi+4); //413FA092
    m.put(esi+0x6c, edx); //413FA095
    m.put(esi+0x68, ecx); //413FA098
    m.put(esi+4, 0x54d79895u); //413FA09B
    m.put(esi, 0xa391026bu); //413FA0A2
    ecx=m.word(esi); //413FA0A8
    edx=m.word(esi+4); //413FA0AA
    m.put(esi+0x74, edx); //413FA0AD
    m.put(esi+0x70, ecx); //413FA0B0
    m.put(esi+4, 0xf19adca4u); //413FA0B3
    m.put(esi, 0xf060f3d8u); //413FA0BA
    ecx=m.word(esi); //413FA0C0
    edx=m.word(esi+4); //413FA0C2
    m.put(esi+0x7c, edx); //413FA0C5
    m.put(esi+0x78, ecx); //413FA0C8
    m.put(esi+4, 0x7380ec7bu); //413FA0CB
    m.put(esi, 0x552fd411u); //413FA0D2
    ecx=m.word(esi); //413FA0D8
    edx=m.word(esi+4); //413FA0DA
    m.put(esi+4, edx); //413FA0DD
    m.put(esi, ecx); //413FA0E0
    m.put(esi+0x34, 0xbe4df872u); //413FA0E2
    m.put(esi+0x30, 0x24748d56u); //413FA0E9
    ecx=m.word(esi+0x30); //413FA0F0
    edx=m.word(esi+0x34); //413FA0F3
    m.put(esi+0xc, edx); //413FA0F6
    m.put(esi+8, ecx); //413FA0F9
    m.put(esi+0x34, 0x54d79895u); //413FA0FC
    m.put(esi+0x30, 0xa391026bu); //413FA103
    ecx=m.word(esi+0x30); //413FA10A
    edx=m.word(esi+0x34); //413FA10D
    m.put(esi+0x14, edx); //413FA110
    m.put(esi+0x10, ecx); //413FA113
    m.put(esi+0x34, 0xf19adca4u); //413FA116
    m.put(esi+0x30, 0xf060f3d8u); //413FA11D
    ecx=m.word(esi+0x30); //413FA124
    edx=m.word(esi+0x34); //413FA127
    m.put(esi+0x1c, edx); //413FA12A
    m.put(esi+0x18, ecx); //413FA12D
    m.put(esi+0x30, eax); //413FA130
    m.put(esi+0x34, 0u); //413FA133
    ecx=m.word(esi+0x30); //413FA13A
    edx=m.word(esi+0x34); //413FA13D
    xmm0=m.f(esi+0x60,true); //413FA140
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //413FA144
    m.putf(esi+0x60,xmm0,true); //413FA147
    xmm0=m.f(esi+0x70,true); //413FA14B
    xmm0=_mm_xor_ps(xmm0,m.f(ecx+0x10)); //413FA14F
    m.putf(esi+0x70,xmm0,true); //413FA153
    m.put(esi+4, 0x1ae4990fu); //413FA157
    m.put(esi, 0x65f8b7cu); //413FA15E
    ecx=m.word(esi); //413FA164
    edx=m.word(esi+4); //413FA166
    m.put(esi+0x34, edx); //413FA169
    m.put(esi+0x30, ecx); //413FA16C
    m.put(esi+4, 0xbe4df872u); //413FA16F
    m.put(esi, 0x5610c539u); //413FA176
    ecx=m.word(esi); //413FA17C
    edx=m.word(esi+4); //413FA17E
    m.put(esi+0x3c, edx); //413FA181
    m.put(esi+0x38, ecx); //413FA184
    m.put(esi+4, 0x7380ec7bu); //413FA187
    m.put(esi, 0x552fd411u); //413FA18E
    ecx=m.word(esi); //413FA194
    edx=m.word(esi+4); //413FA196
    m.put(esi+4, edx); //413FA199
    m.put(esi, ecx); //413FA19C
    m.put(esi+0x54, 0xbe4df872u); //413FA19E
    m.put(esi+0x50, 0x24748d56u); //413FA1A5
    ecx=m.word(esi+0x50); //413FA1AC
    edx=m.word(esi+0x54); //413FA1AF
    m.put(esi+0xc, edx); //413FA1B2
    m.put(esi+8, ecx); //413FA1B5
    m.put(esi+0x50, eax); //413FA1B8
    m.put(esi+0x54, 0u); //413FA1BB
    ecx=m.word(esi+0x50); //413FA1C2
    edx=m.word(esi+0x54); //413FA1C5
    xmm0=m.f(esi+0x30,true); //413FA1C8
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //413FA1CC
    m.putf(esi+0x30,xmm0,true); //413FA1CF
    m.put(esi+4, 0xa5cc08u); //413FA1D3
    m.put(esi, 0x700fa734u); //413FA1DA
    ecx=m.word(esi); //413FA1E0
    edx=m.word(esi+4); //413FA1E2
    m.put(esi+0x54, edx); //413FA1E5
    m.put(esi+0x50, ecx); //413FA1E8
    m.put(esi+4, 0xbe4df242u); //413FA1EB
    m.put(esi, 0x407e476u); //413FA1F2
    ecx=m.word(esi); //413FA1F8
    edx=m.word(esi+4); //413FA1FA
    m.put(esi+0x5c, edx); //413FA1FD
    m.put(esi+0x58, ecx); //413FA200
    m.put(esi+4, 0x7380ec7bu); //413FA203
    m.put(esi, 0x552fd411u); //413FA20A
    ecx=m.word(esi); //413FA210
    edx=m.word(esi+4); //413FA212
    m.put(esi+4, edx); //413FA215
    m.put(esi, ecx); //413FA218
    m.put(esi+0x84, 0xbe4df872u); //413FA21A
    m.put(esi+0x80, 0x24748d56u); //413FA224
    ecx=m.word(esi+0x80); //413FA22E
    edx=m.word(esi+0x84); //413FA234
    m.put(esi+0xc, edx); //413FA23A
    m.put(esi+8, ecx); //413FA23D
    m.put(esi+0x80, eax); //413FA240
    m.put(esi+0x84, 0u); //413FA246
    eax=m.word(esi+0x80); //413FA250
    ecx=m.word(esi+0x84); //413FA256
    xmm0=m.f(esi+0x50,true); //413FA25C
    xmm0=_mm_xor_ps(xmm0,m.f(eax)); //413FA260
    m.putf(esi+0x50,xmm0,true); //413FA263
}

void prepare_diagnostic( Frame frame,Memory& m,Effects&) {
    U eax{},ecx{},edx{},esi{},esp=frame.stack_base;

    F xmm0{};

    esi=esp;
    m.put(esi+0x14, 0x7e88b12u); //413F3FB9
    m.put(esi+0x10, 0x19478b7cu); //413F3FC0
    eax=m.word(esi+0x10); //413F3FC7
    ecx=m.word(esi+0x14); //413F3FCA
    m.put(esi+0x94, ecx); //413F3FCD
    m.put(esi+0x90, eax); //413F3FD3
    m.put(esi+0x14, 0xd72a9100u); //413F3FD9
    m.put(esi+0x10, 0x6b13e33fu); //413F3FE0
    eax=m.word(esi+0x10); //413F3FE7
    ecx=m.word(esi+0x14); //413F3FEA
    m.put(esi+0x9c, ecx); //413F3FED
    m.put(esi+0x98, eax); //413F3FF3
    m.put(esi+0x14, 0x54d79895u); //413F3FF9
    m.put(esi+0x10, 0xa3910205u); //413F4000
    eax=m.word(esi+0x10); //413F4007
    ecx=m.word(esi+0x14); //413F400A
    m.put(esi+0xa4, ecx); //413F400D
    m.put(esi+0xa0, eax); //413F4013
    m.put(esi+0x14, 0xf19adca4u); //413F4019
    m.put(esi+0x10, 0xf060f3d8u); //413F4020
    eax=m.word(esi+0x10); //413F4027
    ecx=m.word(esi+0x14); //413F402A
    m.put(esi+0xac, ecx); //413F402D
    m.put(esi+0xa8, eax); //413F4033
    m.put(esi+0x14, 0x7380ec7bu); //413F4039
    m.put(esi+0x10, 0x552fd411u); //413F4040
    eax=m.word(esi+0x10); //413F4047
    ecx=m.word(esi+0x14); //413F404A
    m.put(esi+0x14, ecx); //413F404D
    m.put(esi+0x10, eax); //413F4050
    m.put(esi+0x74, 0xbe4df872u); //413F4053
    m.put(esi+0x70, 0x24748d56u); //413F405A
    eax=m.word(esi+0x70); //413F4061
    ecx=m.word(esi+0x74); //413F4064
    m.put(esi+0x1c, ecx); //413F4067
    m.put(esi+0x18, eax); //413F406A
    m.put(esi+0x74, 0x54d79895u); //413F406D
    m.put(esi+0x70, 0xa391026bu); //413F4074
    eax=m.word(esi+0x70); //413F407B
    ecx=m.word(esi+0x74); //413F407E
    m.put(esi+0x24, ecx); //413F4081
    m.put(esi+0x20, eax); //413F4084
    m.put(esi+0x74, 0xf19adca4u); //413F4087
    m.put(esi+0x70, 0xf060f3d8u); //413F408E
    eax=m.word(esi+0x70); //413F4095
    ecx=m.word(esi+0x74); //413F4098
    m.put(esi+0x2c, ecx); //413F409B
    m.put(esi+0x28, eax); //413F409E
    eax=(esi+0x10); //413F40A1
    m.put(esi+0x70, eax); //413F40A4
    m.put(esi+0x74, 0u); //413F40A7
    ecx=m.word(esi+0x70); //413F40AE
    edx=m.word(esi+0x74); //413F40B1
    xmm0=m.f(esi+0x90,true); //413F40B4
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //413F40BB
    m.putf(esi+0x90,xmm0,true); //413F40BE
    xmm0=m.f(esi+0xa0,true); //413F40C5
    xmm0=_mm_xor_ps(xmm0,m.f(ecx+0x10)); //413F40CC
    m.putf(esi+0xa0,xmm0,true); //413F40D0
    m.put(esi+0x14, 0x32e59f1au); //413F40D7
    m.put(esi+0x10, 0x17708055u); //413F40DE
    ecx=m.word(esi+0x10); //413F40E5
    edx=m.word(esi+0x14); //413F40E8
    m.put(esi+0x74, edx); //413F40EB
    m.put(esi+0x70, ecx); //413F40EE
    m.put(esi+0x14, 0xd9239106u); //413F40F1
    m.put(esi+0x10, 0x4519e438u); //413F40F8
    ecx=m.word(esi+0x10); //413F40FF
    edx=m.word(esi+0x14); //413F4102
    m.put(esi+0x7c, edx); //413F4105
    m.put(esi+0x78, ecx); //413F4108
    m.put(esi+0x14, 0x54d79895u); //413F410B
    m.put(esi+0x10, 0xa391026bu); //413F4112
    ecx=m.word(esi+0x10); //413F4119
    edx=m.word(esi+0x14); //413F411C
    m.put(esi+0x84, edx); //413F411F
    m.put(esi+0x80, ecx); //413F4125
    m.put(esi+0x14, 0xf19adca4u); //413F412B
    m.put(esi+0x10, 0xf060f3d8u); //413F4132
    ecx=m.word(esi+0x10); //413F4139
    edx=m.word(esi+0x14); //413F413C
    m.put(esi+0x8c, edx); //413F413F
    m.put(esi+0x88, ecx); //413F4145
    m.put(esi+0x14, 0x7380ec7bu); //413F414B
    m.put(esi+0x10, 0x552fd411u); //413F4152
    ecx=m.word(esi+0x10); //413F4159
    edx=m.word(esi+0x14); //413F415C
    m.put(esi+0x14, edx); //413F415F
    m.put(esi+0x10, ecx); //413F4162
    m.put(esi+0x44, 0xbe4df872u); //413F4165
    m.put(esi+0x40, 0x24748d56u); //413F416C
    ecx=m.word(esi+0x40); //413F4173
    edx=m.word(esi+0x44); //413F4176
    m.put(esi+0x1c, edx); //413F4179
    m.put(esi+0x18, ecx); //413F417C
    m.put(esi+0x44, 0x54d79895u); //413F417F
    m.put(esi+0x40, 0xa391026bu); //413F4186
    ecx=m.word(esi+0x40); //413F418D
    edx=m.word(esi+0x44); //413F4190
    m.put(esi+0x24, edx); //413F4193
    m.put(esi+0x20, ecx); //413F4196
    m.put(esi+0x44, 0xf19adca4u); //413F4199
    m.put(esi+0x40, 0xf060f3d8u); //413F41A0
    ecx=m.word(esi+0x40); //413F41A7
    edx=m.word(esi+0x44); //413F41AA
    m.put(esi+0x2c, edx); //413F41AD
    m.put(esi+0x28, ecx); //413F41B0
    m.put(esi+0x40, eax); //413F41B3
    m.put(esi+0x44, 0u); //413F41B6
    ecx=m.word(esi+0x40); //413F41BD
    edx=m.word(esi+0x44); //413F41C0
    xmm0=m.f(esi+0x70,true); //413F41C3
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //413F41C7
    m.putf(esi+0x70,xmm0,true); //413F41CA
    xmm0=m.f(esi+0x80,true); //413F41CE
    xmm0=_mm_xor_ps(xmm0,m.f(ecx+0x10)); //413F41D5
    m.putf(esi+0x80,xmm0,true); //413F41D9
    m.put(esi+0x14, 0x1ae4990fu); //413F41E0
    m.put(esi+0x10, 0x65f8b7cu); //413F41E7
    ecx=m.word(esi+0x10); //413F41EE
    edx=m.word(esi+0x14); //413F41F1
    m.put(esi+0x44, edx); //413F41F4
    m.put(esi+0x40, ecx); //413F41F7
    m.put(esi+0x14, 0xbe4df872u); //413F41FA
    m.put(esi+0x10, 0x5610c539u); //413F4201
    ecx=m.word(esi+0x10); //413F4208
    edx=m.word(esi+0x14); //413F420B
    m.put(esi+0x4c, edx); //413F420E
    m.put(esi+0x48, ecx); //413F4211
    m.put(esi+0x14, 0x7380ec7bu); //413F4214
    m.put(esi+0x10, 0x552fd411u); //413F421B
    ecx=m.word(esi+0x10); //413F4222
    edx=m.word(esi+0x14); //413F4225
    m.put(esi+0x14, edx); //413F4228
    m.put(esi+0x10, ecx); //413F422B
    m.put(esi+0x64, 0xbe4df872u); //413F422E
    m.put(esi+0x60, 0x24748d56u); //413F4235
    ecx=m.word(esi+0x60); //413F423C
    edx=m.word(esi+0x64); //413F423F
    m.put(esi+0x1c, edx); //413F4242
    m.put(esi+0x18, ecx); //413F4245
    m.put(esi+0x60, eax); //413F4248
    m.put(esi+0x64, 0u); //413F424B
    ecx=m.word(esi+0x60); //413F4252
    edx=m.word(esi+0x64); //413F4255
    xmm0=m.f(esi+0x40,true); //413F4258
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //413F425C
    m.putf(esi+0x40,xmm0,true); //413F425F
    m.put(esi+0x14, 0xa5cc08u); //413F4263
    m.put(esi+0x10, 0x700fa734u); //413F426A
    ecx=m.word(esi+0x10); //413F4271
    edx=m.word(esi+0x14); //413F4274
    m.put(esi+0x64, edx); //413F4277
    m.put(esi+0x60, ecx); //413F427A
    m.put(esi+0x14, 0xbe4df242u); //413F427D
    m.put(esi+0x10, 0x407e476u); //413F4284
    ecx=m.word(esi+0x10); //413F428B
    edx=m.word(esi+0x14); //413F428E
    m.put(esi+0x6c, edx); //413F4291
    m.put(esi+0x68, ecx); //413F4294
    m.put(esi+0x14, 0x7380ec7bu); //413F4297
    m.put(esi+0x10, 0x552fd411u); //413F429E
    ecx=m.word(esi+0x10); //413F42A5
    edx=m.word(esi+0x14); //413F42A8
    m.put(esi+0x14, edx); //413F42AB
    m.put(esi+0x10, ecx); //413F42AE
    m.put(esi+0x5c, 0xbe4df872u); //413F42B1
    m.put(esi+0x58, 0x24748d56u); //413F42B8
    ecx=m.word(esi+0x58); //413F42BF
    edx=m.word(esi+0x5c); //413F42C2
    m.put(esi+0x1c, edx); //413F42C5
    m.put(esi+0x18, ecx); //413F42C8
    m.put(esi+0x58, eax); //413F42CB
    m.put(esi+0x5c, 0u); //413F42CE
    eax=m.word(esi+0x58); //413F42D5
    ecx=m.word(esi+0x5c); //413F42D8
    xmm0=m.f(esi+0x60,true); //413F42DB
    xmm0=_mm_xor_ps(xmm0,m.f(eax)); //413F42DF
    m.putf(esi+0x60,xmm0,true); //413F42E2
}

U environment_sum(Memory& m,Effects& e) {
    U p=e.peb_object();U value=m.word(p+0xA8);value+=m.word(p+0xA4);value+=m.word(p+0xB8);value+=m.word(p+0xBC);value+=m.word(p+0x64);return value;
}
U index_of(U actor,Memory& m,Effects& e) { U table=m.word(actor+8);return e.actor_index_virtual28_from_vtable(actor+8,table); }
U integer(U object,Memory& m,Effects& e) {(void)m.word(object);return e.integer_virtual34(object);}
U latest(U slot,Memory& m) {U data=m.word(slot+4),mask=m.word(slot+8)-1;return m.word(data+(mask&m.word(slot+0xC))*4);}
U count38(U bytes) {return raw(si(bytes)>>3)*0xB6DB6DB7u;}
U div10(U value) {std::int64_t product=std::int64_t(si(value))*0x66666667;U high=static_cast<U>(std::bit_cast<std::uint64_t>(product)>>32);return raw(si(high)>>2)+(high>>31);}

U shared_checksum(Memory& m,U pointer) {
    U sum=m.word(pointer+0x270);sum+=m.word(pointer+0x26C);sum+=m.word(pointer+0x30);sum+=m.word(pointer+0x2E8);sum+=m.word(pointer+0x2BC);sum+=m.word(pointer+0x23C);
    for(U offset=0x274;offset<=0x2B0;offset+=4){U value=m.word(pointer+offset);sum+=(value&255)+((value>>8)&255)+((value>>16)&255)+(value>>24);}return sum;
}
U time_getter(Frame frame,Memory& m,Effects& e) {
    U s=frame.stack_base;
    U object=m.word(m.word(0x424AFD68));
    if(object&&object<=0x3FFFF)throw UnsupportedCandidateHistoryPath("history time getter local-pointer opaque successor");
    cache(m,e,0x424FD7A8);
    object+=m.word(0x424B0020);
    U value=e.query_413130e0(object);
    m.put(s-8,value);
    return e.conversion_414f2a50(value);
}
bool suppressed(Memory& m,Effects& e) {
    U receiver=m.word(0x42508430);
    return receiver?integer(receiver,m,e)!=0:false;
}
U updater(U slot,U input_a,U actor,U output,Frame frame,Memory& m,Effects& e,
    WrapperInstructionOperands* operands) {
    const U s=frame.stack_base;
    m.put(s+0x64,input_a);m.put(s+0x68,actor);m.put(s+0x6C,output);
    m.put(s+0x18,m.word(s+0x64));
    U original_actor=m.word(s+0x68);
    U index=index_of(original_actor,m,e);m.put(s,index);
    U context=e.context_41343b20(index);
    U entry=latest(slot,m);m.put(s+0x14,entry);
    (void)index_of(original_actor,m,e);
    U selected=m.word(0x424B1C74);selected+=m.word(0x424F4B7C);
    m.put(s+0x2C,slot);U floor=m.word(slot+0x10930);if(si(selected)<=si(floor))selected=floor;
    m.put(s+0x44,selected);U delta=selected-m.word(context+0x4C);
    U live_actor=m.word(s+0x68);U live_table=m.word(live_actor+8);index=e.actor_index_virtual28_from_vtable(original_actor+8,live_table);
    m.put(s+4,index);m.put(s,delta);
    U raw_index=e.history_index_413341e0(delta,index);m.put(s,raw_index);m.put(s+0x1C,context);
    U position=e.history_4135f0e0(context,raw_index);
    U receiver=m.word(0x42501CA4);
    if(receiver) {U value=integer(receiver,m,e);if(!(value|m.word(0x42241C4C)))return 1;}
    else if(!m.word(0x42241C4C))return 1;
    U env=environment_sum(m,e);m.put(s+0x48,0x20);
    if(env!=0x20)throw UnsupportedCandidateHistoryPath("history updater PEB sum differs from0x20");
    m.put(s+0x48,operands?operands->instruction_operand_word(0x413F96CF):0x2E18D9F8);receiver=m.word(s+0x48);(void)m.word(receiver);
    m.put(s+0x30,e.float_virtual30_return_bits(receiver));
    F x0=m.s(s+0x30);U owner=m.word(0x424B004C);F x4=m.s(owner+0x435940);m.put(s+0x24,owner);
    F x1=m.s(owner+0x435944);x1=_mm_add_ss(x1,x4);F x2=_mm_setzero_ps();x2=_mm_max_ss(x2,x1);
    F x5=x0;x5=_mm_cmplt_ss(x5,x1);x1=x5;x1=_mm_andnot_ps(x1,x2);x5=_mm_and_ps(x5,x0);x5=_mm_or_ps(x5,x1);
    U timing=m.word(0x4223CA04);F x6=m.s(timing+0x20);x1=_mm_setzero_ps();x1=_mm_cvtsi32_ss(x1,si(selected));x1=_mm_mul_ss(x1,x6);x1=_mm_sub_ss(x1,x0);
    x0=_mm_cvtepi32_ps(_mm_cvttps_epi32(x1));m.putf(s+0x34,x0);
    x1=_mm_setzero_ps();x1=_mm_cvtsi32_ss(x1,si(m.word(s+0x18)));x1=_mm_mul_ss(x1,x6);
    x2=x1;x2=_mm_shuffle_ps(x2,x1,0);x2=_mm_add_ps(x2,constant(0x420747E0));F x3=constant(0x4205A554);x3=_mm_div_ss(x3,x6);x3=_mm_shuffle_ps(x3,x3,0);x3=_mm_mul_ps(x3,x2);x3=_mm_add_ps(x3,constant(0x4205A520));
    __m128i bounds=_mm_cvttps_epi32(x3);entry=m.word(s+0x14);x0=m.s(entry+0x94);F x7=constant(0x4205A9FC);
    U begin=raw(_mm_cvtsi128_si32(bounds)),end=raw(_mm_cvtsi128_si32(_mm_shuffle_epi32(bounds,0x55)));
    m.put(s+0x18,low(x4));x1=_mm_add_ss(x1,x4);x5=_mm_sub_ss(x5,x1);x1=x0;
    U current_slot=m.word(s+0x2C);
    if(si(begin)<si(end)) {
        x2=constant(0x4205A540);U cursor=begin;
        for(;;) {x1=_mm_setzero_ps();x1=_mm_cvtsi32_ss(x1,si(cursor));x1=_mm_mul_ss(x1,x6);x3=x1;x3=_mm_add_ss(x3,x5);x3=_mm_and_ps(x3,x2);
            if(le(x3,x7)) {x1=_mm_sub_ss(x1,m.s(s+0x18));x1=_mm_max_ss(x1,x0);break;}
            ++cursor;if(end==cursor){x1=x0;break;}
        }
    }
    m.put(s+0x28,low(x0));x2=x7;x2=_mm_sub_ss(x2,x6);m.put(s+0x20,low(x2));x2=constant(0x4205A540);x0=m.f(s+0x34);
    while(si(end)>si(begin)) {--end;x4=_mm_setzero_ps();x4=_mm_cvtsi32_ss(x4,si(end));x4=_mm_mul_ss(x4,x6);x3=x4;x3=_mm_add_ss(x3,x5);x3=_mm_and_ps(x3,x2);
        if(above(x3,x7))continue;x4=_mm_sub_ss(x4,m.s(s+0x18));x1=_mm_min_ss(x1,x4);break;
    }
    U chosen{},latest_entry{},carried_al{};
    U previous_candidate=0;
    auto call_window=[&](U time,U site) {
        m.put(s+0x10,s+0x64);m.put(s+0xC,s+0x44);F window=m.s(s+0x20);m.put(s+4,low(window));m.put(s,time);m.put(s+8,0);
        U window_owner=m.word(s+0x24);Frame child=e.frame_for_call(0x41400BF0,site,s);
        if(operands)return candidate_collection_population_window_baseline_ordinary(window_owner,time,low(window),0,s+0x44,s+0x64,child,m.storage,e,*operands);
        return candidate_collection_population_window_ordinary(window_owner,time,low(window),0,s+0x44,s+0x64,child,m.storage,e);
    };
    if(position) {
        --delta;U ctx=m.word(s+0x1C),data=m.word(ctx+0xF3C),finish=m.word(ctx+0xF40);U count=count38(finish-data);
        if(si(count)<si(delta))delta=count;
        if(si(delta)>0) {
            x5=m.s(position+0xC);x7=m.p(position+4);U record=data+delta*0x38-0x38;U remaining=delta+1;
            while(remaining>1) {
                if(m.byte(record+1)) {x3=m.s(record+0x1C);
                    if(!above(x0,x3)) {x4=m.s(record+0xC);x2=x4;x2=_mm_sub_ss(x2,x5);F x6local=m.p(record+4);x5=x6local;x5=_mm_sub_ps(x5,x7);x5=_mm_mul_ps(x5,x5);x2=_mm_mul_ss(x2,x2);x2=_mm_add_ss(x2,x5);x5=_mm_shuffle_ps(x5,x5,0x55);x5=_mm_add_ss(x5,x2);
                        if(above(x5,constant(0x42070590))) {
                            if(previous_candidate) {chosen=previous_candidate;U time=m.word(chosen+0x1C);bool valid=call_window(time,0x413F9AC3);latest_entry=m.word(s+0x14);if(valid){carried_al=0;goto publish;} }
                            goto fallback_position;
                        }
                        previous_candidate=record;
                        if(!above(x3,x1)) {chosen=record;latest_entry=m.word(s+0x14);carried_al=0;goto publish;}
                        x5=x4;x7=x6local;
                    }
                }
                --remaining;record-=0x38;
            }
        }
    } else {position=m.word(s+0x1C)+0xF04;}
    {
        U count=m.word(current_slot+0x10);
        if(!count)goto fallback_position;
        U sequence=m.word(current_slot+0xC),object=m.word(current_slot),ring=m.word(object),data=m.word(ring+4),mask=m.word(ring+8)-1;
        U selected_ring=m.word(data+(sequence&mask)*4);F last_z=m.s(selected_ring+8);F difference=last_z;difference=_mm_sub_ss(difference,m.s(position+0xC));F last_xy=m.p(selected_ring);F position_xy=m.p(position+4);F distance=last_xy;distance=_mm_sub_ps(distance,position_xy);distance=_mm_mul_ps(distance,distance);difference=_mm_mul_ss(difference,difference);F grouped=distance;grouped=_mm_shuffle_ps(grouped,distance,0x55);grouped=_mm_add_ss(grouped,difference);grouped=_mm_add_ss(grouped,distance);
        if(above(grouped,constant(0x42070590))) {carried_al=ge(m.s(s+0x28),m.s(position+0x1C));latest_entry=m.word(s+0x14);chosen=position;goto publish;}
        m.put(s+0x1C,position);++sequence;--count;
        for(;;) {
            U before=selected_ring;F time=m.s(before+0x94);bool borrowed=count==0;--count;
            if(ge(x1,time)||below(time,x0)||borrowed) {m.put(m.word(s+0x6C),before);return 1;}
            selected_ring=m.word(data+(sequence&mask)*4);F next_z=m.s(selected_ring+8);F dz=next_z;dz=_mm_sub_ss(dz,last_z);F next_xy=m.p(selected_ring);F square=next_xy;square=_mm_sub_ps(square,last_xy);square=_mm_mul_ps(square,square);dz=_mm_mul_ss(dz,dz);dz=_mm_add_ss(dz,square);square=_mm_shuffle_ps(square,square,0x55);square=_mm_add_ss(square,dz);++sequence;last_z=next_z;last_xy=next_xy;
            if(le(square,constant(0x42070590)))continue;
            if(call_window(m.word(before+0x94),0x413F9A6B)) {m.put(m.word(s+0x6C),before);return 1;}
            latest_entry=m.word(s+0x14);m.put(s+0x28,m.word(latest_entry+0x94));current_slot=m.word(s+0x2C);position=m.word(s+0x1C);
            carried_al=ge(m.s(s+0x28),m.s(position+0x1C));chosen=position;goto publish;
        }
    }
fallback_position:
    latest_entry=m.word(s+0x14);carried_al=0;chosen=position;
publish:
    for(U i=0;i<3;++i)m.put(current_slot+0x1870+i*4,m.word(chosen+4+i*4));
    for(U i=0;i<3;++i)m.put(current_slot+0x1888+i*4,m.word(chosen+0x10+i*4));
    for(U i=0;i<3;++i)m.put(current_slot+0x187C+i*4,m.word(chosen+0x10+i*4));
    for(U i=0;i<3;++i)m.put(current_slot+0x18A0+i*4,m.word(latest_entry+0x30+i*4));
    m.put(current_slot+0x18A8,m.word(chosen+0x20));
    for(U i=0;i<3;++i)m.put(current_slot+0x1894+i*4,m.word(latest_entry+0x24+i*4));
    for(U i=0;i<3;++i)m.put(current_slot+0x18D4+i*4,m.word(latest_entry+0x64+i*4));
    m.put(current_slot+0x18D8,m.word(chosen+0x28));m.put(current_slot+0x18D4,m.word(chosen+0x2C));
    for(U i=0;i<3;++i)m.put(current_slot+0x18E0+i*4,m.word(latest_entry+0x70+i*4));
    if(m.byte(latest_entry+0xB0)&0x80)m.put(current_slot+0x18EC,m.word(latest_entry+0x7C));
    m.put(current_slot+0x18D0,m.word(latest_entry+0x60));
    U flags=m.word(latest_entry+0x80);m.put(current_slot+0x18F0,flags);U byte=m.byte(chosen);flags=(flags&0xFFFFFFFE)|byte;m.put(current_slot+0x18F0,flags);
    U value=m.word(s+0x44);m.put(current_slot+0x18F4,value);m.put(current_slot+0x18F8,value);
    m.put(current_slot+0x18FC,m.word(latest_entry+0x8C));m.put(current_slot+0x1900,m.word(latest_entry+0x90));m.put(current_slot+0x1904,m.word(chosen+0x1C));
    U loaded_edx=m.word(latest_entry+0x40);m.put(current_slot+0x18B0,loaded_edx);m.put(current_slot+0x1908,m.word(latest_entry+0x98));
    bool flag=true;
    if(!carried_al) {
        U state=m.word(0x4223F428);U current=m.word(state+0x16C);
        if(current==m.word(latest_entry+0x84))flag=false;
        else {U gap=m.word(0x424F4B7C)-m.word(0x42501CBC);
            if(magnitude(gap)<3)flag=false;
            else if(m.byte(0x42500974)&&si(m.word(0x42500660))<=0&&m.byte(0x42501CB4))flag=false;
            else {
                U convar=m.word(0x42501CA4);bool apply_speed=false;
                if(convar) {U mode=integer(convar,m,e);if(!(mode|m.word(0x42241C4C))){loaded_edx=m.word(current_slot+0x18B0);apply_speed=true;}}
                else apply_speed=m.word(0x42241C4C)==0;
                if(apply_speed&&si(loaded_edx)>=3) {F speed=m.p(current_slot+0x1888);speed=_mm_mul_ps(speed,speed);F y=speed;y=_mm_shuffle_ps(y,speed,0x55);y=_mm_add_ss(y,speed);if(above(y,constant(0x4205A580)))goto flags_done;}
                U distance=m.word(latest_entry+0x88)-m.word(0x424F4B7C);U bound=div10(m.word(0x4223DC24));flag=si(magnitude(distance))>si(bound);
            }
        }
    }
flags_done:
    m.put_byte(current_slot+0x1916,static_cast<std::uint8_t>(flag));m.put_byte(current_slot+0x1915,1);return 2;
}
void prepare(U entry,U input_value,U input_option,Frame frame,Memory& m,Effects& e,
    CandidateHistoryBaselineComponents* baseline) {
    const U s=frame.stack_base,bp=frame.frame_pointer;
    m.put(bp+8,input_value);m.put(bp+0xC,input_option);
    if(suppressed(m,e)||m.word(entry+0xB4)==0x7FFFFFFF)return;
    m.put_byte(s+0xF4,0);F test_pair=m.p(s+0xF0);m.put64(s-8,low64(test_pair));
    U test_value=low(test_pair),test_option=static_cast<U>(low64(test_pair)>>32);
    const auto tested=baseline?candidate_entry_test_with_processing_al_ordinary(entry,test_value,test_option,
        e.frame_for_call(0x413FFE80,0x413F3B50,s),m.storage,e,baseline->operands,baseline->state):
        e.test_413ffe80_al(entry,test_value,test_option,m.storage);
    if(tested||m.word(entry+0xB4)!=0xFFFFFFFF)return;
    m.put(s+0xC,entry);U index=m.word(entry+0x3C);
    U checksum=shared_checksum(m,0x7FFE0000);m.put(s+0xC0,baseline?0x79A719u:0xADB39A48u);
    const auto compared=m.word(s+0xC0);
    if(!baseline&&checksum!=compared)throw UnsupportedCandidateHistoryPath("history preparation shared-data checksum opaque successor");
    U env=environment_sum(m,e);m.put(s+0xC0,0x20);if(env!=m.word(s+0xC0))throw UnsupportedCandidateHistoryPath("history preparation PEB sum opaque successor");
    m.put(s+0xC0,baseline?baseline->operands.instruction_operand_word(0x413F3DDE):0x2CF551DC);U receiver=m.word(s+0xC0);U receiver_table=m.word(receiver);m.put(s-4,index);
    U actor=baseline?e.entity_virtual0c_from_target(receiver,m.word(receiver_table+0xC),index):e.entity_virtual0c(receiver,index);U cached_entry=m.word(s+0xC);if(!actor)return;
    if(!m.word(actor))throw UnsupportedCandidateHistoryPath("history preparation has zero actor vtable");
    if(!e.actor_virtual278_al(actor))return;
    U cached_actor=actor;m.put(s+0x3C,actor);U entity_index=index_of(actor,m,e);
    if(si(entity_index)<=0)throw UnsupportedCandidateHistoryPath("history preparation index is nonpositive");
    U timing=m.word(0x4223CA04);if(si(entity_index)>si(m.word(timing+0x18)))throw UnsupportedCandidateHistoryPath("history preparation index exceeds timing bound");
    F time;
    if(m.byte(bp+0xC))time=m.s(bp+8);
    else {timing=m.word(0x4223CA04);F interval=m.s(timing+0x20);m.put(s+0x38,low(interval));U value=time_getter(e.frame_for_call(0x414F2D80,0x413F3EB5,s),m,e);time=_mm_setzero_ps();time=_mm_cvtsi32_ss(time,si(value));time=_mm_mul_ss(time,m.s(s+0x38));}
    m.put(s+0xB8,low(time));m.put_byte(s+0xBC,1);F state_pair=m.p(s+0xB8);m.put64(s-8,low64(state_pair));cached_actor=m.word(s+0x3C);m.put(s-0xC,cached_actor);
    if(baseline)(void)construct_candidate_entry_state_ordinary(s+0xC0,cached_actor,low(state_pair),static_cast<U>(low64(state_pair)>>32),
        e.frame_for_call(0x41B65AC0,0x413F3EF2,s),m.storage,e,baseline->state);
    else e.state_41b65ac0(s+0xC0,cached_actor,low(state_pair),static_cast<U>(low64(state_pair)>>32),m.storage);
    index=m.word(cached_entry+0x3C);m.put(s-4,index);U context=e.context_41343b20(index);
    if(context&&m.word(context+0xB0)) {
        U data=m.word(context+0xA4),mask=m.word(context+0xA8)-1;U record=m.word(data+(mask&m.word(context+0xAC))*4);
        m.put_byte(s+0xC0,static_cast<std::uint8_t>(m.byte(record+0x38)&1));m.put(s+0xC8,m.word(record+0x94));
        F pair_value=m.p(context+0xB4);pair_value=_mm_shuffle_ps(pair_value,pair_value,0xE1);m.put64(s+0xCC,low64(pair_value));
        m.put(s+0xE8,m.word(record+0x2C));m.put(s+0xE4,m.word(record+0x28));
    }
    F x0=m.f(cached_entry+4),x1=m.s(cached_entry+0x38);x1=_mm_shuffle_ps(x1,x0,0xD4);x0=_mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(x0),_mm_castps_pd(m.f(cached_entry))));x0=_mm_shuffle_ps(x0,x1,0x22);m.putf(s+0xD4,x0);
    cache(m,e,0x424B03A8);U offset=m.word(0x424F4AE8);
    if(!offset) {
        prepare_diagnostic(frame,m,e);
        m.put(s-4,s+0x90);m.put(s-8,s+0x70);m.put(s-0xC,s+0x40);m.put(s-0x10,s+0x60);
        cached_actor=m.word(s+0x3C);
        e.format_41bc0660(s+0x60,s+0x40,s+0x70,s+0x90);offset=m.word(0x424F4AE8);
    }
    U header=m.word(offset+cached_actor),byte_count=0x1800;
    if(header) {header=m.word(header);if(header) {U count=m.word(header+0x9C);if(si(count)>128)count=128;byte_count=(count<<4)*3;}}
    m.put(s+0x38,byte_count);
    U live_entry=m.word(s+0xC),matrices=live_entry+0x78C0;U source=m.word(s+0xC)+0xC0;
    m.put(s-4,byte_count);m.put(s-8,source);m.put(s-0xC,matrices);m.storage.copy_4200c9a0(matrices,source,byte_count);
    cached_actor=m.word(s+0x3C);
    auto process=[&](U actor_value,U destination,U site) {m.put(s-4,s+0xC0);m.put(s-8,0x7FF00);m.put(s-0xC,destination);
        if(baseline)(void)process_candidate_entry_matrices_return_bits_ordinary(actor_value,destination,0x7FF00,s+0xC0,
            e.frame_for_call(0x41B6D170,site,s),m.storage,e,baseline->state);
        else e.process_41b6d170(actor_value,destination,0x7FF00,s+0xC0,m.storage);};
    live_entry=m.word(s+0xC);process(cached_actor,matrices,0x413F4386);U flags=m.word(live_entry+0xB0);
    if(flags&0x20) {
        matrices=m.word(s+0xC)+0x90C0;source=m.word(s+0xC)+0x18C0;U bytes=m.word(s+0x38);m.put(s-4,bytes);m.put(s-8,source);m.put(s-0xC,matrices);m.storage.copy_4200c9a0(matrices,source,bytes);process(cached_actor,matrices,0x413F43C6);
        matrices=m.word(s+0xC)+0xA8C0;source=m.word(s+0xC)+0x30C0;bytes=m.word(s+0x38);m.put(s-4,bytes);m.put(s-8,source);m.put(s-0xC,matrices);m.storage.copy_4200c9a0(matrices,source,bytes);live_entry=m.word(s+0xC);process(cached_actor,matrices,0x413F43FB);flags=m.word(live_entry+0xB0);
        if(flags&0x80) {matrices=m.word(s+0xC)+0xC0C0;source=m.word(s+0xC)+0x48C0;bytes=m.word(s+0x38);m.put(s-4,bytes);m.put(s-8,source);m.put(s-0xC,matrices);m.storage.copy_4200c9a0(matrices,source,bytes);live_entry=m.word(s+0xC);process(cached_actor,matrices,0x413F443A);flags=m.word(live_entry+0xB0);}
    }
    U bytes=m.word(s+0x38);
    if(flags&0x40) {matrices=m.word(s+0xC)+0xD8C0;source=m.word(s+0xC)+0x60C0;m.put(s-4,bytes);m.put(s-8,source);m.put(s-0xC,matrices);m.storage.copy_4200c9a0(matrices,source,bytes);cached_actor=m.word(s+0x3C);live_entry=m.word(s+0xC);process(cached_actor,matrices,0x413F447B);}
    m.put(live_entry+0xB4,0);
}
void rotate_matrix(U pitch,U yaw,U roll,U origin,U delta,U matrix,U site,Frame parent,Memory& m,Effects& e) {
    U sp=parent.stack_base-0x18;
    m.put(sp+0x14,matrix);m.put(sp+0x10,delta);m.put(sp+0xC,origin);m.put(sp+4,yaw);m.put(sp+8,roll);m.put(sp,pitch);
    matrix_adjust(pitch,yaw,roll,origin,delta,matrix,e.frame_for_call(0x413F4A00,site,parent.stack_base),m,e);
}
void add_translation(U difference,U matrix,Memory& m) {
    F z=m.s(difference+8);z=_mm_add_ss(z,m.s(matrix+0x2C));F x=m.s(difference),y=m.s(difference+4);y=_mm_add_ss(y,m.s(matrix+0x1C));x=_mm_add_ss(x,m.s(matrix+0xC));m.put(matrix+0xC,low(x));m.put(matrix+0x1C,low(y));m.put(matrix+0x2C,low(z));
}
void history_transform(U pointer_fields,U matrix,U yaw_base,Frame frame,Memory& m,Effects& e) {
    U difference=m.word(pointer_fields);add_translation(difference,matrix,m);
    U origin=m.word(pointer_fields+4),yaw_pointer=m.word(pointer_fields+8);U delta=m.word(yaw_pointer),s=frame.stack_base;
    m.put(s+0x14,matrix);m.put(s+0x10,delta);m.put(s+0xC,origin);m.put(s+4,yaw_base);m.put(s+8,0);m.put(s,0);
    matrix_adjust(0,yaw_base,0,origin,delta,matrix,e.frame_for_call(0x413F4A00,0x413F467E,s),m,e);
}

U selection(U slot,U input_a,U actor,Frame frame,Memory& m,Effects& e,
    CandidateHistoryBaselineComponents* baseline) {
    const U s=frame.stack_base,bp=frame.frame_pointer;
    m.put(bp+8,input_a);m.put(bp+0xC,actor);
    if(!m.word(slot+0x10))return 0;
    U entry_mask=m.word(slot+8)-1;entry_mask&=m.word(slot+0xC);U entry_data=m.word(slot+4);U entry=m.word(entry_data+entry_mask*4);
    if(m.byte(entry+0xB1)&8) {U state=m.word(0x4223F428);U difference=m.word(state+0x16C)-m.word(entry+0x84);if(magnitude(difference)>2)return 0;m.put(entry+0xAC,m.word(0x424F4B18));return entry;}
    m.put(s+0x2C,entry);U live_actor=m.word(bp+0xC);U network=live_actor+8;U captured_table=m.word(live_actor+8);m.put(s+0x4C,network);U index=e.actor_index_virtual28_from_vtable(network,captured_table);m.put(s-4,index);U context=e.context_41343b20(index);if(!context)return 0;
    U convar=m.word(0x42501CA4);bool gated;
    if(convar)gated=(integer(convar,m,e)|m.word(0x42241C4C))!=0;else gated=m.word(0x42241C4C)!=0;
    if(gated) {if(m.word(context+0xB0)<2)return 0;U ring=m.word(m.word(context+0xA0));U mask=m.word(ring+8)-1;U sequence=m.word(context+0xAC);U data=m.word(ring+4);U record=m.word(data+(mask&sequence)*4);if(m.byte(record+2))return 0;}
    cache(m,e,0x424B03A8);U offset=m.word(0x424F4AE8);entry=m.word(s+0x2C);
    if(!offset) {
        selection_diagnostic(frame,m,e);
        m.put(s-4,s+0xB0);m.put(s-8,s+0x60);m.put(s-0xC,s+0x30);m.put(s-0x10,s+0x50);
        entry=m.word(s+0x2C);
        e.format_41bc0660(s+0x50,s+0x30,s+0x60,s+0xB0);offset=m.word(0x424F4AE8);
    }
    U actor_value=m.word(bp+0xC);U metadata=m.word(offset+actor_value);if(!metadata)return 0;U header=m.word(metadata);m.put(s+0xAC,header);if(!header)return 0;m.put(s+0x8C,metadata);
    U a=m.word(bp+8);m.put(s+0x30,0);m.put(s-4,s+0x30);U actor_arg=m.word(bp+0xC);m.put(s-8,actor_arg);m.put(s-0xC,a);
    U result=updater(slot,a,actor_arg,s+0x30,e.frame_for_call(0x413F9580,0x413FA2D8,s),m,e,baseline?&baseline->operands:nullptr);U output=m.word(s+0x30);if(output)return output;if(!result)return 0;
    if(result==1) {m.put(entry+0xAC,m.word(0x424F4B18));return entry;}
    F dz=m.s(slot+0x1878);dz=_mm_sub_ss(dz,m.s(entry+8));F dxy=m.p(slot+0x1870);dxy=_mm_sub_ps(dxy,m.p(entry));m.putf(s+0x90,dxy,true);m.put64(s,low64(dxy));m.putf(s+0xE0,dz,true);m.put(s+8,low(dz));m.put(slot+0x1924,0xFFFFFFFF);
    network=m.word(s+0x4C);U network_table=m.word(network);index=e.actor_index_virtual28_from_vtable(network,network_table);m.put(slot+0x18AC,index);
    auto copy=[&](U destination,U source,U site_unused) {(void)site_unused;m.put(s-4,0x1800);m.put(s-8,source);m.put(s-0xC,destination);m.storage.copy_4200c9a0(destination,source,0x1800);};
    copy(slot+0x1930,entry+0xC0,0x413FA364);U flags=m.word(entry+0xB0);
    if(flags&0x20) {copy(slot+0x4930,entry+0x30C0,0x413FA389);copy(slot+0x3130,entry+0x18C0,0x413FA3A4);flags=m.word(entry+0xB0);if(flags&0x80){copy(slot+0x6130,entry+0x48C0,0x413FA3C9);flags=m.word(entry+0xB0);}}
    if(flags&0x40)copy(slot+0x7930,entry+0x60C0,0x413FA3EE);
    m.put(s+0x4C,slot+0x1870);F old_yaw=m.s(entry+0x68),new_yaw=m.s(slot+0x18D8);m.put(s-4,low(old_yaw));m.put(s-8,low(new_yaw));
    U angular_bits=angular(low(new_yaw),low(old_yaw),e.frame_for_call(0x41573C40,0x413FA41A,s),m,e);U origin=m.word(s+0x4C);m.put(s+0xD4,angular_bits);F yaw=m.s(s+0xD4);m.put(s+0x50,low(yaw));
    F zero=_mm_setzero_ps(),test=m.f(s+0x90,true);test=_mm_cmpneq_ps(test,zero);test=_mm_unpacklo_ps(test,test);bool changed=_mm_movemask_pd(_mm_castps_pd(test))!=0;
    if(!changed) {test=_mm_cmpneq_ps(yaw,zero);F z=m.f(s+0xE0,true);z=_mm_cmpneq_ps(z,zero);z=_mm_or_ps(z,test);changed=(low(z)&1)!=0;}
    U current_slot=slot;
    if(changed) {
        m.put(s+0x90,slot);m.put(s+0xB8,m.word(origin+8));m.put64(s+0xB0,low64(m.p(origin)));m.put(s+0x60,s);m.put(s+0x64,s+0xB0);m.put(s+0x68,s+0x50);
        U live_header=m.word(s+0xAC);U initial_count=m.word(live_header+0x9C);U live_metadata=m.word(s+0x8C);
        if(si(initial_count)>0) {
            U row= m.word(s+0x90),i=0;
            for(;;) {
                U bits=m.word(live_metadata+0x30);
                if(m.word(bits+i*4)&0x7FF00) {
                    U base=m.word(s+0x90);U yaw_base=m.word(base+0x18E0);U matrix=row+0x1930;add_translation(s,matrix,m);U delta_bits=m.word(s+0x50);rotate_matrix(0,yaw_base,0,s+0xB0,delta_bits,matrix,0x413FA573,frame,m,e);
                    U latest_entry=m.word(s+0x2C);U entry_flags=m.word(latest_entry+0xB0);
                    if(entry_flags&0x20) {
                        base=m.word(s+0x90);yaw_base=m.word(base+0x18E4);matrix=row+0x4930;add_translation(s,matrix,m);delta_bits=m.word(s+0x50);rotate_matrix(0,yaw_base,0,s+0xB0,delta_bits,matrix,0x413FA60F,frame,m,e);
                        base=m.word(s+0x90);yaw_base=m.word(base+0x18E8);matrix=row+0x3130;add_translation(s,matrix,m);delta_bits=m.word(s+0x50);rotate_matrix(0,yaw_base,0,s+0xB0,delta_bits,matrix,0x413FA69A,frame,m,e);
                        latest_entry=m.word(s+0x2C);entry_flags=m.word(latest_entry+0xB0);
                        if(entry_flags&0x80) {
                            base=m.word(s+0x90);yaw_base=m.word(base+0x18EC);matrix=row+0x6130;
                            history_transform(s+0x60,matrix,yaw_base,e.frame_for_call(0x413F4620,0x413FA6C6,s),m,e);
                            latest_entry=m.word(s+0x2C);entry_flags=m.word(latest_entry+0xB0);
                        }
                    }
                    live_metadata=m.word(s+0x8C);
                    if(entry_flags&0x40) {base=m.word(s+0x90);yaw_base=m.word(base+0x18E0);matrix=row+0x7930;add_translation(s,matrix,m);delta_bits=m.word(s+0x50);rotate_matrix(0,yaw_base,0,s+0xB0,delta_bits,matrix,0x413FA765,frame,m,e);live_metadata=m.word(s+0x8C);}
                }
                ++i;row+=0x30;live_header=m.word(s+0xAC);if(si(i)>=si(m.word(live_header+0x9C)))break;
            }
        }
        current_slot=m.word(s+0x90);entry=m.word(s+0x2C);
    }
    m.put(current_slot+0x1920,m.word(entry+0xB0));m.put_byte(s+0xDC,0);F prepare_pair=m.p(s+0xD8);m.put64(s-8,low64(prepare_pair));U prepared=m.word(s+0x4C);
    prepare(prepared,low(prepare_pair),static_cast<U>(low64(prepare_pair)>>32),e.frame_for_call(0x413F3AC0,0x413FA7B1,s),m,e,baseline);
    U final=m.word(s+0x4C);m.put(current_slot+0x1924,0x7FFFFFFF);return final;
}
} // namespace

UnsupportedCandidateHistoryPath::UnsupportedCandidateHistoryPath(const char* reason):std::runtime_error(reason) {}
std::uint32_t CandidateHistoryEffects::integer_virtual34_from_target(U,U) {
    throw UnsupportedCandidateHistoryPath("missing captured virtual34 target backend");
}
std::uint32_t CandidateHistoryEffects::entity_virtual0c_from_target(U,U,U) {
    throw UnsupportedCandidateHistoryPath("missing captured entity virtual0C target backend");
}
std::uint32_t candidate_history_time_return_bits_ordinary(Frame frame,CandidateStorageEffects& storage,Effects& effects) {Memory memory(storage);return time_getter(frame,memory,effects);}
std::uint32_t update_candidate_history_state_ordinary(U slot,U a,U actor,U output,Frame frame,CandidateStorageEffects& storage,Effects& effects) {Memory memory(storage);return updater(slot,a,actor,output,frame,memory,effects,nullptr);}
std::uint32_t update_candidate_history_state_baseline_ordinary(U slot,U a,U actor,U output,Frame frame,CandidateStorageEffects& storage,Effects& effects,WrapperInstructionOperands& operands) {Memory memory(storage);return updater(slot,a,actor,output,frame,memory,effects,&operands);}
std::uint32_t select_candidate_history_ordinary(U slot,U a,U actor,Frame frame,CandidateStorageEffects& storage,Effects& effects) {Memory memory(storage);return selection(slot,a,actor,frame,memory,effects,nullptr);}
std::uint32_t select_candidate_history_baseline_ordinary(U slot,U a,U actor,Frame frame,CandidateStorageEffects& storage,Effects& effects,CandidateHistoryBaselineComponents& components) {Memory memory(storage);return selection(slot,a,actor,frame,memory,effects,&components);}
std::uint32_t history_angular_delta_return_bits_ordinary(U first,U second,Frame frame,CandidateStorageEffects& storage,Effects& effects) {Memory memory(storage);return angular(first,second,frame,memory,effects);}
void prepare_candidate_history_entry_ordinary(U entry,U value,U option,Frame frame,CandidateStorageEffects& storage,Effects& effects) {Memory memory(storage);prepare(entry,value,option,frame,memory,effects,nullptr);}
void prepare_candidate_history_entry_baseline_ordinary(U entry,U value,U option,Frame frame,CandidateStorageEffects& storage,Effects& effects,CandidateHistoryBaselineComponents& components) {Memory memory(storage);prepare(entry,value,option,frame,memory,effects,&components);}
bool candidate_history_suppressed_ordinary(CandidateStorageEffects& storage,Effects& effects) {Memory memory(storage);return suppressed(memory,effects);}
bool candidate_history_suppressed_with_stack_ordinary(U entry_stack,CandidateStorageEffects& storage,Effects& effects) {
    Memory m(storage);const U receiver=m.word(0x42508430u);if(!receiver)return false;
    const U table=m.word(receiver);const U target=m.word(table+0x34u);
    m.put(entry_stack-4u,0x41B8AD9Fu);
    const U result=effects.integer_virtual34_from_target(receiver,target);
    if(m.word(entry_stack-4u)!=0x41B8AD9Fu)
        throw UnsupportedCandidateHistoryPath("suppression virtual return leaves its ordinary continuation");
    return result!=0;
}
} // namespace fc
