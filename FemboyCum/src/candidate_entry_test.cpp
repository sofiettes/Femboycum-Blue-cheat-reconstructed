#include "fc/candidate_entry_test.hpp"
#include "fc/candidate_entry_state.hpp"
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
F scalar(U value) noexcept { return _mm_castsi128_ps(_mm_cvtsi32_si128(si(value))); }
F pair(U a,U b) noexcept { return _mm_castsi128_ps(_mm_set_epi32(0,0,si(b),si(a))); }
U low(F value) noexcept { return std::bit_cast<U>(_mm_cvtsi128_si32(_mm_castps_si128(value))); }
std::uint64_t low64(F value) noexcept { auto bits=std::bit_cast<std::array<U,4>>(value);return bits[0]|std::uint64_t(bits[1])<<32; }
bool equal_flags(F a,F b) noexcept { return (_mm_movemask_ps(_mm_or_ps(_mm_cmpeq_ss(a,b),_mm_cmpunord_ss(a,b)))&1)!=0; }
class Memory {
public:
    CandidateStorageEffects& storage;
    explicit Memory(CandidateStorageEffects& input):storage(input) {}
    std::span<std::uint8_t> bytes(U token,U count) {auto view=storage.bind_bytes(token,count);if(view.size()!=count)throw UnsupportedCandidateEntryTestPath("entry test storage has wrong extent");return view;}
    U word(U token) {auto in=bytes(token,4);return U(in[0])|U(in[1])<<8|U(in[2])<<16|U(in[3])<<24;}
    std::uint8_t byte(U token) {return bytes(token,1)[0];}
    void put(U token,U value) {auto out=bytes(token,4);for(unsigned n=0;n<4;++n)out[n]=static_cast<std::uint8_t>(value>>(n*8));}
    void put_byte(U token,std::uint8_t value) {bytes(token,1)[0]=value;}
    void put64(U token,std::uint64_t value) {auto out=bytes(token,8);std::memcpy(out.data(),&value,8);}
    void putf(U token,F value,bool aligned=false) {if(aligned&&(token&15))throw UnsupportedCandidateEntryTestPath("entry test aligned store token is unaligned");auto out=bytes(token,16);std::memcpy(out.data(),&value,16);}
    F s(U token) {return scalar(word(token));}
    F p(U token) {auto in=bytes(token,8);U a=U(in[0])|U(in[1])<<8|U(in[2])<<16|U(in[3])<<24;U b=U(in[4])|U(in[5])<<8|U(in[6])<<16|U(in[7])<<24;return pair(a,b);}
    F f(U token,bool aligned=false) {if(aligned&&(token&15))throw UnsupportedCandidateEntryTestPath("entry test aligned load token is unaligned");auto in=bytes(token,16);F result;std::memcpy(&result,in.data(),16);return result;}
};
void diagnostic(Frame frame,Memory& m);
U shared_sum(Memory& m) {
    constexpr U p=0x7FFE0000;
    U sum=m.word(p+0x270);sum+=m.word(p+0x26C);sum+=m.word(p+0x30);sum+=m.word(p+0x2E8);sum+=m.word(p+0x2BC);sum+=m.word(p+0x23C);
    for(U offset=0x274;offset<=0x2B0;offset+=4){U value=m.word(p+offset);sum+=(value&255)+((value>>8)&255)+((value>>16)&255)+(value>>24);}return sum;
}
U environment_sum(Memory& m,Effects& e) {U p=e.peb_object();U sum=m.word(p+0xA8);sum+=m.word(p+0xA4);sum+=m.word(p+0xB8);sum+=m.word(p+0xBC);sum+=m.word(p+0x64);return sum;}
void metadata_cache(Memory& m,Effects& e) {U cached=m.word(0x424B03A8);U tls=m.word(0x42518540);U current=e.thread_epoch(tls);if(si(cached)>si(current))throw UnsupportedCandidateEntryTestPath("entry test metadata cold TLS successor");}

void diagnostic(Frame frame,Memory& m) {
    U esi=frame.stack_base,eax{},ecx{},edx{};F xmm0{};
    m.put(esi+0x14,0x7e88b12u); //414004C5
    m.put(esi+0x10,0x19478b7cu); //414004CC
    eax=m.word(esi+0x10); //414004D3
    ecx=m.word(esi+0x14); //414004D6
    m.put(esi+0xc4,ecx); //414004D9
    m.put(esi+0xc0,eax); //414004DF
    m.put(esi+0x14,0xd72a9100u); //414004E5
    m.put(esi+0x10,0x6b13e33fu); //414004EC
    eax=m.word(esi+0x10); //414004F3
    ecx=m.word(esi+0x14); //414004F6
    m.put(esi+0xcc,ecx); //414004F9
    m.put(esi+0xc8,eax); //414004FF
    m.put(esi+0x14,0x54d79895u); //41400505
    m.put(esi+0x10,0xa3910205u); //4140050C
    eax=m.word(esi+0x10); //41400513
    ecx=m.word(esi+0x14); //41400516
    m.put(esi+0xd4,ecx); //41400519
    m.put(esi+0xd0,eax); //4140051F
    m.put(esi+0x14,0xf19adca4u); //41400525
    m.put(esi+0x10,0xf060f3d8u); //4140052C
    eax=m.word(esi+0x10); //41400533
    ecx=m.word(esi+0x14); //41400536
    m.put(esi+0xdc,ecx); //41400539
    m.put(esi+0xd8,eax); //4140053F
    m.put(esi+0x14,0x7380ec7bu); //41400545
    m.put(esi+0x10,0x552fd411u); //4140054C
    eax=m.word(esi+0x10); //41400553
    ecx=m.word(esi+0x14); //41400556
    m.put(esi+0x14,ecx); //41400559
    m.put(esi+0x10,eax); //4140055C
    m.put(esi+0x74,0xbe4df872u); //4140055F
    m.put(esi+0x70,0x24748d56u); //41400566
    eax=m.word(esi+0x70); //4140056D
    ecx=m.word(esi+0x74); //41400570
    m.put(esi+0x1c,ecx); //41400573
    m.put(esi+0x18,eax); //41400576
    m.put(esi+0x74,0x54d79895u); //41400579
    m.put(esi+0x70,0xa391026bu); //41400580
    eax=m.word(esi+0x70); //41400587
    ecx=m.word(esi+0x74); //4140058A
    m.put(esi+0x24,ecx); //4140058D
    m.put(esi+0x20,eax); //41400590
    m.put(esi+0x74,0xf19adca4u); //41400593
    m.put(esi+0x70,0xf060f3d8u); //4140059A
    eax=m.word(esi+0x70); //414005A1
    ecx=m.word(esi+0x74); //414005A4
    m.put(esi+0x2c,ecx); //414005A7
    m.put(esi+0x28,eax); //414005AA
    eax=(esi+0x10); //414005AD
    m.put(esi+0x70,eax); //414005B0
    m.put(esi+0x74,0u); //414005B3
    ecx=m.word(esi+0x70); //414005BA
    edx=m.word(esi+0x74); //414005BD
    xmm0=m.f(esi+0xc0,true); //414005C0
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //414005C7
    m.putf(esi+0xc0,xmm0,true); //414005CA
    xmm0=m.f(esi+0xd0,true); //414005D1
    xmm0=_mm_xor_ps(xmm0,m.f(ecx+0x10)); //414005D8
    m.putf(esi+0xd0,xmm0,true); //414005DC
    m.put(esi+0x14,0x32e59f1au); //414005E3
    m.put(esi+0x10,0x17708055u); //414005EA
    ecx=m.word(esi+0x10); //414005F1
    edx=m.word(esi+0x14); //414005F4
    m.put(esi+0x74,edx); //414005F7
    m.put(esi+0x70,ecx); //414005FA
    m.put(esi+0x14,0xd9239106u); //414005FD
    m.put(esi+0x10,0x4519e438u); //41400604
    ecx=m.word(esi+0x10); //4140060B
    edx=m.word(esi+0x14); //4140060E
    m.put(esi+0x7c,edx); //41400611
    m.put(esi+0x78,ecx); //41400614
    m.put(esi+0x14,0x54d79895u); //41400617
    m.put(esi+0x10,0xa391026bu); //4140061E
    ecx=m.word(esi+0x10); //41400625
    edx=m.word(esi+0x14); //41400628
    m.put(esi+0x84,edx); //4140062B
    m.put(esi+0x80,ecx); //41400631
    m.put(esi+0x14,0xf19adca4u); //41400637
    m.put(esi+0x10,0xf060f3d8u); //4140063E
    ecx=m.word(esi+0x10); //41400645
    edx=m.word(esi+0x14); //41400648
    m.put(esi+0x8c,edx); //4140064B
    m.put(esi+0x88,ecx); //41400651
    m.put(esi+0x14,0x7380ec7bu); //41400657
    m.put(esi+0x10,0x552fd411u); //4140065E
    ecx=m.word(esi+0x10); //41400665
    edx=m.word(esi+0x14); //41400668
    m.put(esi+0x14,edx); //4140066B
    m.put(esi+0x10,ecx); //4140066E
    m.put(esi+0x44,0xbe4df872u); //41400671
    m.put(esi+0x40,0x24748d56u); //41400678
    ecx=m.word(esi+0x40); //4140067F
    edx=m.word(esi+0x44); //41400682
    m.put(esi+0x1c,edx); //41400685
    m.put(esi+0x18,ecx); //41400688
    m.put(esi+0x44,0x54d79895u); //4140068B
    m.put(esi+0x40,0xa391026bu); //41400692
    ecx=m.word(esi+0x40); //41400699
    edx=m.word(esi+0x44); //4140069C
    m.put(esi+0x24,edx); //4140069F
    m.put(esi+0x20,ecx); //414006A2
    m.put(esi+0x44,0xf19adca4u); //414006A5
    m.put(esi+0x40,0xf060f3d8u); //414006AC
    ecx=m.word(esi+0x40); //414006B3
    edx=m.word(esi+0x44); //414006B6
    m.put(esi+0x2c,edx); //414006B9
    m.put(esi+0x28,ecx); //414006BC
    m.put(esi+0x40,eax); //414006BF
    m.put(esi+0x44,0u); //414006C2
    ecx=m.word(esi+0x40); //414006C9
    edx=m.word(esi+0x44); //414006CC
    xmm0=m.f(esi+0x70,true); //414006CF
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //414006D3
    m.putf(esi+0x70,xmm0,true); //414006D6
    xmm0=m.f(esi+0x80,true); //414006DA
    xmm0=_mm_xor_ps(xmm0,m.f(ecx+0x10)); //414006E1
    m.putf(esi+0x80,xmm0,true); //414006E5
    m.put(esi+0x14,0x1ae4990fu); //414006EC
    m.put(esi+0x10,0x65f8b7cu); //414006F3
    ecx=m.word(esi+0x10); //414006FA
    edx=m.word(esi+0x14); //414006FD
    m.put(esi+0x44,edx); //41400700
    m.put(esi+0x40,ecx); //41400703
    m.put(esi+0x14,0xbe4df872u); //41400706
    m.put(esi+0x10,0x5610c539u); //4140070D
    ecx=m.word(esi+0x10); //41400714
    edx=m.word(esi+0x14); //41400717
    m.put(esi+0x4c,edx); //4140071A
    m.put(esi+0x48,ecx); //4140071D
    m.put(esi+0x14,0x7380ec7bu); //41400720
    m.put(esi+0x10,0x552fd411u); //41400727
    ecx=m.word(esi+0x10); //4140072E
    edx=m.word(esi+0x14); //41400731
    m.put(esi+0x14,edx); //41400734
    m.put(esi+0x10,ecx); //41400737
    m.put(esi+0x64,0xbe4df872u); //4140073A
    m.put(esi+0x60,0x24748d56u); //41400741
    ecx=m.word(esi+0x60); //41400748
    edx=m.word(esi+0x64); //4140074B
    m.put(esi+0x1c,edx); //4140074E
    m.put(esi+0x18,ecx); //41400751
    m.put(esi+0x60,eax); //41400754
    m.put(esi+0x64,0u); //41400757
    ecx=m.word(esi+0x60); //4140075E
    edx=m.word(esi+0x64); //41400761
    xmm0=m.f(esi+0x40,true); //41400764
    xmm0=_mm_xor_ps(xmm0,m.f(ecx)); //41400768
    m.putf(esi+0x40,xmm0,true); //4140076B
    m.put(esi+0x14,0xa5cc08u); //4140076F
    m.put(esi+0x10,0x700fa734u); //41400776
    ecx=m.word(esi+0x10); //4140077D
    edx=m.word(esi+0x14); //41400780
    m.put(esi+0x64,edx); //41400783
    m.put(esi+0x60,ecx); //41400786
    m.put(esi+0x14,0xbe4df242u); //41400789
    m.put(esi+0x10,0x407e476u); //41400790
    ecx=m.word(esi+0x10); //41400797
    edx=m.word(esi+0x14); //4140079A
    m.put(esi+0x6c,edx); //4140079D
    m.put(esi+0x68,ecx); //414007A0
    m.put(esi+0x14,0x7380ec7bu); //414007A3
    m.put(esi+0x10,0x552fd411u); //414007AA
    ecx=m.word(esi+0x10); //414007B1
    edx=m.word(esi+0x14); //414007B4
    m.put(esi+0x14,edx); //414007B7
    m.put(esi+0x10,ecx); //414007BA
    m.put(esi+0x54,0xbe4df872u); //414007BD
    m.put(esi+0x50,0x24748d56u); //414007C4
    ecx=m.word(esi+0x50); //414007CB
    edx=m.word(esi+0x54); //414007CE
    m.put(esi+0x1c,edx); //414007D1
    m.put(esi+0x18,ecx); //414007D4
    m.put(esi+0x50,eax); //414007D7
    m.put(esi+0x54,0u); //414007DA
    eax=m.word(esi+0x50); //414007E1
    ecx=m.word(esi+0x54); //414007E4
    xmm0=m.f(esi+0x60,true); //414007E7
    xmm0=_mm_xor_ps(xmm0,m.f(eax)); //414007EB
    m.putf(esi+0x60,xmm0,true); //414007EE
}
std::uint8_t test(U entry,U value,U option,Frame frame,Memory& m,Effects& e,
    WrapperInstructionOperands& operands,CandidateEntryStateEffects* processing) {
    const U s=frame.stack_base,bp=frame.frame_pointer;
    m.put(bp+8,value);m.put(bp+0xC,option);
    m.put(s+0x34,m.word(0x424B004C));U entry_index=m.word(entry+0x3C);m.put(s+0x38,entry_index);
    if(entry_index>=65)throw UnsupportedCandidateEntryTestPath("entry test index opaque successor");
    m.put(s+0xC,entry);
    // The source wrapper retains these reads, NOPs the checksum arithmetic
    // after MOV79A719, and changes the branch to unconditional JMP40105.
    const U checksum=shared_sum(m);m.put(s+0x90,0x0079A719);const U compared=m.word(s+0x90);(void)checksum;(void)compared;
    // Effective result of the successful wrapper's hooked MOV at40105.
    U environment=environment_sum(m,e);m.put(s+0x90,0x20);
    if(environment!=m.word(s+0x90))throw UnsupportedCandidateEntryTestPath("entry test effective PEB guard leaves supported wrapper path");
    U receiver=operands.instruction_operand_word(0x41400188);m.put(s+0x90,receiver);receiver=m.word(s+0x90);U table=m.word(receiver);m.put(s-4,entry_index);U target=m.word(table+0xC);
    U actor=e.entity_virtual0c_from_target(receiver,target,entry_index);U cached_entry=m.word(s+0xC);if(!actor)return 0;
    if(!m.word(actor))throw UnsupportedCandidateEntryTestPath("entry test actor vtable opaque successor");
    if(!e.actor_virtual278_al(actor))return 0;
    U actor_table=m.word(actor+8);U queried_index=e.actor_index_virtual28_from_vtable(actor+8,actor_table);
    if(si(queried_index)<=0)throw UnsupportedCandidateEntryTestPath("entry test actor index is nonpositive");
    U timing=m.word(0x4223CA04);if(si(queried_index)>si(m.word(timing+0x18)))throw UnsupportedCandidateEntryTestPath("entry test actor index exceeds timing bound");
    U context_index=m.word(cached_entry+0x3C);m.put(s-4,context_index);U context=e.context_41343b20(context_index);if(!context)return 0;
    m.put(s+0x3C,actor);U slot_offset=m.word(s+0x38)*0x10940u;U selected=m.word(0x424B1C74);selected+=m.word(0x424F4B7C);U owner=m.word(s+0x34);U floor=m.word(owner+slot_offset+0x10930);if(si(selected)<=si(floor))selected=floor;
    U context_tick;
    if(m.word(cached_entry+0xB4)==selected) {context_tick=m.word(context+0x4C);if(m.word(cached_entry+0xB8)==context_tick)return 0;}
    else context_tick=m.word(context+0x4C);
    m.put(s+0x34,context);U delta=selected-context_tick;context_index=m.word(cached_entry+0x3C);m.put(s-4,context_index);m.put(s-8,delta);U history_index=e.history_index_413341e0(delta,context_index);if(si(history_index)<0)return 0;
    U history_context=m.word(s+0x34);m.put(s-4,history_index);U history=e.history_4135f0e0(history_context,history_index);if(!history)return 0;
    history_context=m.word(s+0x34);U fresh_tick=m.word(history_context+0x4C);m.put(cached_entry+0xB8,fresh_tick);m.put(cached_entry+0xB4,selected);
    m.putf(s+0x90,_mm_setzero_ps(),true);m.put(s+0xA0,0);m.put(s+0x98,m.word(history+0x24));F pair_value=m.p(history+0x28);pair_value=_mm_shuffle_ps(pair_value,pair_value,0xE1);m.put64(s+0xB4,low64(pair_value));
    // This guard loads current thread epoch before the cached global; its MOV
    // to local38 is between CMP and JG and survives the unsupported successor.
    U tls=m.word(0x42518540);U current_epoch=e.thread_epoch(tls);U cached_epoch=m.word(0x42500674);bool cold=si(cached_epoch)>si(current_epoch);m.put(s+0x38,history);if(cold)throw UnsupportedCandidateEntryTestPath("entry test state property cold TLS successor");
    U argument_pointer=bp+8;U property=m.word(0x42500650);U cached_actor=m.word(s+0x3C);m.put(s+0xBC,m.word(property+cached_actor+8));m.put_byte(s+0x90,m.byte(history));
    F time;
    if(m.byte(argument_pointer+4))time=m.s(argument_pointer);
    else {timing=m.word(0x4223CA04);m.put(s+0x5C,m.word(timing+0x20));U integer_time=candidate_history_time_return_bits_ordinary(e.frame_for_call(0x414F2D80,0x41400390,s),m.storage,e);time=_mm_cvtsi32_ss(_mm_setzero_ps(),si(integer_time));time=_mm_mul_ss(time,m.s(s+0x5C));}
    // Only the low32 of fallback XMM3 is consumed; native volatile high96 is
    // deliberately not promoted into a defined packed output.
    m.put(s+0x94,low(time));F packed=m.f(cached_entry+4),entry_angle=m.s(cached_entry+0x38);F work=entry_angle;work=_mm_shuffle_ps(work,packed,0xD4);packed=_mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(packed),_mm_castps_pd(m.f(cached_entry))));packed=_mm_shuffle_ps(packed,work,0x22);m.putf(s+0xA4,packed);
    U convar=m.word(0x42501CA4);bool mode;
    if(convar) {U vtable=m.word(convar);U captured_target=m.word(vtable+0x34);m.put(s+0x5C,low(time));U raw_mode=e.integer_virtual34_from_target(convar,captured_target);time=m.s(s+0x5C);mode=(raw_mode|m.word(0x42241C4C))!=0;if(mode)entry_angle=m.s(cached_entry+0x38);}
    else mode=m.word(0x42241C4C)!=0;
    F end_time=[&]() -> F {
        if(mode) {
            U selected_history=m.word(s+0x38);F end=m.s(selected_history+0x20);
            if(!equal_flags(entry_angle,end)) {m.put(s+0xA0,low(time));return _mm_add_ss(end,m.s(selected_history+0xC));}
            m.put(s+0xA0,m.word(selected_history+0x30));return m.s(selected_history+0x34);
        }
        U live_context=m.word(s+0x34);bool has_ring=m.word(live_context+0xB0)!=0;U selected_history=m.word(s+0x38);
        if(has_ring) {
            U data=m.word(live_context+0xA4);U mask=m.word(live_context+0xA8)-1;mask&=m.word(live_context+0xAC);U record=m.word(data+mask*4);F current=m.s(record+0x90);F end=m.s(selected_history+0x20);
            if(!equal_flags(current,end)) {m.put(s+0xA0,m.word(selected_history+0x1C));return _mm_add_ss(end,m.s(selected_history+0xC));}
        }
        m.put(s+0xA0,m.word(selected_history+0x30));return m.s(selected_history+0x34);
    }();
    m.put(s+0x9C,low(end_time));metadata_cache(m,e);U offset=m.word(0x424F4AE8);
    if(!offset) {diagnostic(frame,m);m.put(s-4,s+0xC0);m.put(s-8,s+0x70);m.put(s-0xC,s+0x40);m.put(s-0x10,s+0x60);cached_actor=m.word(s+0x3C);e.format_41bc0660(s+0x60,s+0x40,s+0x70,s+0xC0);offset=m.word(0x424F4AE8);}
    U header=m.word(offset+cached_actor),count_bytes=0x1800;
    if(header) {header=m.word(header);if(header){U count=m.word(header+0x9C);if(si(count)>=128)count=128;count_bytes=(count<<4)*3;}}
    m.put(s+0x34,count_bytes);U restored_entry=m.word(s+0xC),matrices=restored_entry+0x78C0;U source=m.word(s+0xC)+0xC0;
    auto copy=[&](U destination,U input,U count){m.put(s-4,count);m.put(s-8,input);m.put(s-0xC,destination);m.storage.copy_4200c9a0(destination,input,count);};
    auto process=[&](U actor_value,U destination,U site){
        m.put(s-4,s+0x90);m.put(s-8,0x7FF00);m.put(s-0xC,destination);
        if(processing) {
            const auto child=e.frame_for_call(0x41B6D170u,site,s);
            (void)process_candidate_entry_matrices_return_bits_ordinary(actor_value,destination,
                0x7FF00,s+0x90,child,m.storage,e,*processing);
        } else e.process_41b6d170(actor_value,destination,0x7FF00,s+0x90,m.storage);
    };
    copy(matrices,source,count_bytes);cached_actor=m.word(s+0x3C);restored_entry=m.word(s+0xC);process(cached_actor,matrices,0x41400892u);U flags=m.word(restored_entry+0xB0);
    if(flags&0x20) {
        matrices=m.word(s+0xC)+0x90C0;source=m.word(s+0xC)+0x18C0;U count=m.word(s+0x34);copy(matrices,source,count);process(cached_actor,matrices,0x414008D2u);
        matrices=m.word(s+0xC)+0xA8C0;source=m.word(s+0xC)+0x30C0;count=m.word(s+0x34);copy(matrices,source,count);restored_entry=m.word(s+0xC);process(cached_actor,matrices,0x41400907u);flags=m.word(restored_entry+0xB0);
        if(flags&0x80) {matrices=m.word(s+0xC)+0xC0C0;source=m.word(s+0xC)+0x48C0;count=m.word(s+0x34);copy(matrices,source,count);restored_entry=m.word(s+0xC);process(cached_actor,matrices,0x41400946u);flags=m.word(restored_entry+0xB0);}
    }
    U count=m.word(s+0x34);
    if(flags&0x40) {matrices=restored_entry+0xD8C0;source=restored_entry+0x60C0;copy(matrices,source,count);U final_actor=m.word(s+0x3C);process(final_actor,matrices,0x41400980u);}
    return 1;
}
} // namespace
UnsupportedCandidateEntryTestPath::UnsupportedCandidateEntryTestPath(const char* reason):std::runtime_error(reason) {}
std::uint8_t candidate_entry_test_al_ordinary(U entry,U value,U option,Frame frame,CandidateStorageEffects& storage,Effects& history,WrapperInstructionOperands& operands) {Memory memory(storage);return test(entry,value,option,frame,memory,history,operands,nullptr);}
std::uint8_t candidate_entry_test_with_processing_al_ordinary(U entry,U value,U option,Frame frame,
    CandidateStorageEffects& storage,Effects& history,WrapperInstructionOperands& operands,
    CandidateEntryStateEffects& processing) {Memory memory(storage);return test(entry,value,option,frame,memory,history,operands,&processing);}
} // namespace fc
