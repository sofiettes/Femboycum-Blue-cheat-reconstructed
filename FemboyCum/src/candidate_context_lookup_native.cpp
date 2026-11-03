#include "fc/candidate_context_lookup_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#include <cstring>

namespace fc {
// Recovered generator implementation owns its full entry and RET4. The lookup
// caller never duplicates its prologue or substitutes a successful policy call.
void generate_candidate_context_history_with_abi_ordinary(
    const CandidateNativeCallBoundary&, std::uint32_t parent_stack_origin,
    CandidateNativeAbiState&, CandidateEntryCollectionEffects&,
    CandidateContextGeneratorComponents&, WrapperInstructionOperands&);

namespace {
using U=std::uint32_t;
using S=std::int32_t;
using R=CandidateNativeRegister;
using Call=CandidateNativeCallBoundary;
S signed_word(U word) noexcept { return std::bit_cast<S>(word); }
U sar(U word,unsigned count) noexcept {return std::bit_cast<U>(signed_word(word)>>count);}
class Memory {
    CandidateNativeAbiState& abi_;
    static U decode(std::span<const std::uint8_t> bytes) {
        U word;std::memcpy(&word,bytes.data(),4);return word;
    }
public:
    explicit Memory(CandidateNativeAbiState& abi):abi_(abi){}
    U word(U token) {
        const auto bytes=abi_.storage().read_bytes(token,4);
        if(bytes.size()!=4)throw UnsupportedCandidateNativeAbiPath("short native lookup DWORD");
        return decode(bytes);
    }
    std::uint8_t byte(U token) {
        const auto bytes=abi_.storage().read_bytes(token,1);
        if(bytes.size()!=1)throw UnsupportedCandidateNativeAbiPath("short native lookup byte");
        return bytes[0];
    }
    void put(U token,U word) {
        const std::array<std::uint8_t,4> bytes{static_cast<std::uint8_t>(word),
            static_cast<std::uint8_t>(word>>8),static_cast<std::uint8_t>(word>>16),static_cast<std::uint8_t>(word>>24)};
        abi_.storage().write_bytes(token,bytes);
    }
    U stack(U offset) {
        return decode(abi_.read_stack_bytes(abi_.reg(R::Esp).read()+offset,4));
    }
    void stack(U offset,U word) {
        const std::array<std::uint8_t,4> bytes{static_cast<std::uint8_t>(word),
            static_cast<std::uint8_t>(word>>8),static_cast<std::uint8_t>(word>>16),static_cast<std::uint8_t>(word>>24)};
        abi_.write_stack_bytes(abi_.reg(R::Esp).read()+offset,bytes);
    }
};
void cookie(CandidateNativeAbiState& abi,Memory& memory,U site) {
    const auto call=abi.begin_call(site,5);
    if(abi.reg(R::Ecx).read()!=memory.word(0x42262700u))
        throw UnsupportedCandidateNativeAbiPath("native lookup cookie failure transfers to 41E025E4");
    abi.return_from_closed(call.return_eip,0);
}
void require_entry(const Call& call,CandidateNativeAbiState& abi) {
    (void)abi.primitive_context(call);
    if(abi.reg(R::Esp).read()!=call.entry_esp)
        throw UnsupportedCandidateNativeAbiPath("native lookup entry does not match its issued CALL stack");
}
}

void find_candidate_history_with_abi_baseline_ordinary(const Call& entry,
    CandidateNativeAbiState& abi,CandidateEntryCollectionEffects& common,
    CandidateContextLookupNativeEffects& calls,CandidateContextGeneratorComponents& generator,
    WrapperInstructionOperands& operands) {
    require_entry(entry,abi);
    auto& eax=abi.reg(R::Eax);auto& ecx=abi.reg(R::Ecx);auto& edx=abi.reg(R::Edx);
    auto& ebp=abi.reg(R::Ebp);auto& ebx=abi.reg(R::Ebx);auto& edi=abi.reg(R::Edi);
    auto& esi=abi.reg(R::Esi);auto& esp=abi.reg(R::Esp);
    Memory m(abi);
    abi.push_word(ebp.read()); //4135F0E0
    abi.push_word(ebx.read()); //4135F0E1
    abi.push_word(edi.read()); //4135F0E2
    abi.push_word(esi.read()); //4135F0E3
    esp-=0x10; //4135F0E4
    const U original_stack=esp.read();
    esi=ecx; //4135F0E7: retained value metadata, not an eager GP acquisition.
    eax=m.word(0x42262700u); //4135F0E9
    eax=eax.read()^esp.read(); //4135F0EE
    m.stack(0xC,eax.read()); //4135F0F0
    edi=m.word(ecx.read()+4); //4135F0F4
    eax=0x7FFE0000u; //4135F0F7..4135F109 literal fold.
    ecx=m.word(eax.read()+0x270); //4135F110
    ecx+=m.word(eax.read()+0x26C); //4135F116
    ecx+=m.word(eax.read()+0x30); //4135F11C
    ecx+=m.word(eax.read()+0x2E8); //4135F11F
    ecx+=m.word(eax.read()+0x2BC); //4135F125
    ecx+=m.word(eax.read()+0x23C); //4135F12B
    U packed_sum=ecx.read();
    // MOVD/unpack/PADDD/PSHUFD reduction: each original DWORD load occurs
    // before the only final GP write at F28B. No input SIMD lane is needed.
    for(U offset=0x274;offset<=0x2B0;offset+=4) {
        const U packed=m.word(eax.read()+offset);
        packed_sum+=packed&0xFFu;packed_sum+=(packed>>8)&0xFFu;
        packed_sum+=(packed>>16)&0xFFu;packed_sum+=packed>>24;
    }
    ecx=packed_sum; //4135F28B
    eax=0x79A719u; //4135F28F surviving MOV; F297..F2B1 are baseline NOPs.
    m.stack(8,eax.read()); //4135F2B2
    (void)m.stack(8); //4135F2B6 retained CMP load; forced EB at F2BA.
    eax=common.peb_object(); //4135F2E9 successful baseline hook result.
    ecx=m.word(eax.read()+0xA8); //4135F2EF
    ecx+=m.word(eax.read()+0xA4); //4135F2F5
    ecx+=m.word(eax.read()+0xB8); //4135F2FB
    ecx+=m.word(eax.read()+0xBC); //4135F301
    ecx+=m.word(eax.read()+0x64); //4135F307
    eax=0x20; //4135F30A..4135F327 literal fold.
    m.stack(8,eax.read()); //4135F32D
    if(m.stack(8)!=ecx.read()) //4135F331
        throw UnsupportedCandidateNativeAbiPath("native lookup retained PEB guard enters opaque successor");
    ebp=m.stack(0x24); //4135F361
    eax=operands.instruction_operand_word(0x4135F366u); //4135F365 surviving MOV.
    m.stack(8,eax.read()); //4135F388
    ecx=m.stack(8); //4135F38C
    eax=m.word(ecx.read()); //4135F390: table captured before argument PUSH.
    const U pushed_actor_index=edi.read();
    abi.push_word(pushed_actor_index); //4135F392
    {
        const U receiver=ecx.read(),table=eax.read();
        const U target=m.word(table+0xC); //4135F393: target follows argument PUSH.
        const auto call=abi.begin_call(0x4135F393u,3);
        try {
            const U result=calls.entity_virtual0c_from_target(receiver,table,target,pushed_actor_index,abi.primitive_context(call));
            abi.complete_opaque_call(call);eax=result;
        }catch(...){abi.fail_opaque_call(call);throw;}
    }
    ecx=0; //4135F396
    if(eax.read()!=0) { //4135F39B
        edi=eax; //4135F39F
        eax=m.word(eax.read()); //4135F3A1
        if(eax.read()==0) //4135F3A3
            throw UnsupportedCandidateNativeAbiPath("native lookup null actor table enters opaque successor");
        ecx=edi; //4135F3CC
        {
            const U receiver=ecx.read(),table=eax.read();
            const U target=m.word(table+0x278); //4135F3CE
            const auto call=abi.begin_call(0x4135F3CEu,6);
            try {
                const auto result=calls.actor_virtual278_al_from_target(receiver,table,target,abi.primitive_context(call));
                abi.complete_opaque_call(call);eax.write_masked(0xFF,result);
            }catch(...){abi.fail_opaque_call(call);throw;}
        }
        ecx=0; //4135F3D4
        if(eax.read_masked(0xFF)!=0) { //4135F3D9
            ecx=edi; //4135F3DD
            ecx+=8; //4135F3DF
            eax=m.word(edi.read()+8); //4135F3E2
            {
                const U receiver=ecx.read(),table=eax.read();
                const U target=m.word(table+0x28); //4135F3E5
                const auto call=abi.begin_call(0x4135F3E5u,3);
                try {
                    const U result=calls.actor_network_virtual28_from_target(receiver,table,target,abi.primitive_context(call));
                    abi.complete_opaque_call(call);eax=result;
                }catch(...){abi.fail_opaque_call(call);throw;}
            }
            if(signed_word(eax.read())<=0) //4135F3E8
                throw UnsupportedCandidateNativeAbiPath("native lookup nonpositive actor index enters opaque successor");
            ecx=m.word(0x4223CA04u); //4135F3EC
            if(signed_word(eax.read())>signed_word(m.word(ecx.read()+0x18))) //4135F3F2
                throw UnsupportedCandidateNativeAbiPath("native lookup actor index maximum enters opaque successor");
            ecx=edi; //4135F40C
        }
    }
    m.put(esi.read()+0xEE4,ecx.read()); //4135F40E, before late nonpositive limit.
    if(signed_word(ebp.read())>0) { //4135F414
        eax=m.word(esi.read()+0xD0C); //4135F41C
        m.stack(4,eax.read()); //4135F422
        if(signed_word(eax.read())>0) { //4135F426
            eax=m.word(esi.read()+0xF3C); //4135F42E
            ecx=m.word(esi.read()+0xF40); //4135F434
            edx=ecx; //4135F43A
            edx-=eax.read(); //4135F43C
            edx=sar(edx.read(),3); //4135F43E
            edx=edx.read()*0xB6DB6DB7u; //4135F441
            if(signed_word(edx.read())<signed_word(ebp.read())) { //4135F447
                m.stack(0,esi.read()); //4135F44B
                ecx=esi.read()+0xCE0; //4135F44E
                eax=m.word(ecx.read()); //4135F454
                edx=1; //4135F459
                if(signed_word(eax.read())<2)eax=edx; //4135F456/F45E
                edx=0; //4135F461
                ebx=ebp; //4135F463
                esi=0; //4135F465
                edi=0; //4135F467
                for(;;) {
                    ++edx; //4135F473
                    if(signed_word(edx.read())>=signed_word(eax.read())) { //4135F474
                        esi+=edx.read(); //4135F478
                        ++edi; //4135F47A
                        eax=edi; //4135F47B
                        edx=sar(eax.read(),31); //4135F47D CDQ.
                        const U divisor=m.stack(4); //4135F47E IDIV memory operand.
                        const U dividend=eax.read();
                        if(divisor==0||(dividend==0x80000000u&&divisor==0xFFFFFFFFu))
                            throw UnsupportedCandidateNativeAbiPath("native lookup IDIV fault boundary");
                        eax=std::bit_cast<U>(signed_word(dividend)/signed_word(divisor));
                        edx=std::bit_cast<U>(signed_word(dividend)%signed_word(divisor));
                        eax=m.word(ecx.read()+edx.read()*4); //4135F482
                        edx=1; //4135F488
                        if(signed_word(eax.read())<2)eax=edx; //4135F485/F48D
                        edx=0; //4135F490
                    }
                    --ebx; //4135F470
                    if(ebx.read()==0)break; //4135F471
                }
                abi.push_word(esi.read()); //4135F494
                const auto call=abi.begin_call(0x4135F495u,5);
                generate_candidate_context_history_with_abi_ordinary(call,original_stack,abi,common,generator,operands);
                ecx=m.stack(0); //4135F49A uses physical returned ESP.
                eax=m.word(ecx.read()+0xF3C); //4135F49D
                ecx=m.word(ecx.read()+0xF40); //4135F4A3
            }
            if(eax.read()!=ecx.read()) { //4135F4A9
                ecx-=eax.read(); //4135F4AD
                ecx=sar(ecx.read(),3); //4135F4AF
                ecx=ecx.read()*0xB6DB6DB7u; //4135F4B2
                if(signed_word(ecx.read())<signed_word(ebp.read()))ebp=ecx; //4135F4B8/F4BA
                ecx=ebp.read()*0x38; //4135F4BD
                ecx+=eax.read(); //4135F4C0
                ++ebp; //4135F4C2
                for(;;) {
                    const U before=ebp.read();--ebp; //4135F4D0
                    if(signed_word(before)<=1)break; //4135F4D1 includes DEC overflow.
                    esi=ecx.read()-0x38; //4135F4D3
                    const auto flag=m.byte(ecx.read()-0x37); //4135F4D6
                    ecx=esi; //4135F4DA, leaves comparison flags intact.
                    if(flag!=0)goto found; //4135F4DC/F4DE
                }
            }
        }
    }
    esi=0; //4135F4E0
found:
    ecx=m.stack(0xC); //4135F4E2
    ecx=ecx.read()^esp.read(); //4135F4E6
    cookie(abi,m,0x4135F4E8u);
    eax=esi; //4135F4ED before restored ESI.
    esp+=0x10; //4135F4EF
    esi=abi.pop_word(); //4135F4F2
    edi=abi.pop_word(); //4135F4F3
    ebx=abi.pop_word(); //4135F4F4
    ebp=abi.pop_word(); //4135F4F5
    abi.return_from_closed(entry.return_eip,4); //4135F4F6
}
} // namespace fc
