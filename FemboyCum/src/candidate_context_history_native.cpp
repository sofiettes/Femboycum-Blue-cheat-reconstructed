#include "fc/candidate_context_history_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>

namespace fc {
namespace {
using U=std::uint32_t;
using Reg=CandidateNativeRegister;
[[noreturn]] void unsupported(const char* reason) { throw UnsupportedCandidateNativeAbiPath(reason); }
U decode(std::span<const std::uint8_t> bytes) {
    if(bytes.size()!=4) unsupported("native context/history DWORD input has the wrong extent");
    return U(bytes[0])|U(bytes[1])<<8|U(bytes[2])<<16|U(bytes[3])<<24;
}
U word(CandidateNativeAbiState& abi,U token) { return decode(abi.storage().read_bytes(token,4)); }
U stack_word(CandidateNativeAbiState& abi,U token) { return decode(abi.read_stack_bytes(token,4)); }
std::uint8_t byte(CandidateNativeAbiState& abi,U token) {
    const auto bytes=abi.storage().read_bytes(token,1);
    if(bytes.size()!=1) unsupported("native context/history byte input has the wrong extent");
    return bytes[0];
}
void put_stack(CandidateNativeAbiState& abi,U token,U value) {
    const std::array<std::uint8_t,4> bytes{static_cast<std::uint8_t>(value),static_cast<std::uint8_t>(value>>8),
        static_cast<std::uint8_t>(value>>16),static_cast<std::uint8_t>(value>>24)};
    abi.write_stack_bytes(token,bytes);
}
void entered(CandidateNativeAbiState& abi,const CandidateNativeCallBoundary& call) {
    (void)abi.primitive_context(call);
    if(abi.reg(Reg::Esp).read()!=call.entry_esp) unsupported("native context/history entry ESP does not match the issued CALL");
}
void cookie_closed(CandidateNativeAbiState& abi) {
    const auto call=abi.begin_call(0x413342CDu,5);
    // 41DA7C5C CMP, JNE, RET or JMP failure. The comparator reads the fresh
    // global AFTER CALL's return-word store, defines no GP word and has no
    // Boolean result. All existing register metadata remains source-owned.
    if(abi.reg(Reg::Ecx).read()!=word(abi,0x42262700u))
        unsupported("native context/history nonreturning security-cookie failure boundary");
    abi.return_from_closed(call.return_eip,0);
}
} // namespace

void candidate_context_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& abi) {
    entered(abi,call);
    abi.reg(Reg::Ecx)=stack_word(abi,abi.reg(Reg::Esp).read()+4u); //41343B20
    abi.reg(Reg::Eax)=0; //41343B24
    if(abi.reg(Reg::Ecx).read()<=64u) //unsigned CMP/JA
        abi.reg(Reg::Eax)=word(abi,0x424F45B0u+abi.reg(Reg::Ecx).read()*4u); //41343B2B
    abi.return_from_closed(call.return_eip,0); //plain RET, caller owns argument
}

void adjust_candidate_history_index_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& abi,CandidateEntryCollectionEffects& common,
    CandidateContextHistoryNativeEffects& effects,WrapperInstructionOperands& operands) {
    entered(abi,call);
    auto& eax=abi.reg(Reg::Eax);auto& ecx=abi.reg(Reg::Ecx);auto& edi=abi.reg(Reg::Edi);
    auto& esi=abi.reg(Reg::Esi);auto& esp=abi.reg(Reg::Esp);
    abi.push_word(edi.read()); //413341E0
    abi.push_word(esi.read()); //413341E1
    esp-=0xCu; //413341E2
    edi=stack_word(abi,esp.read()+0x1Cu); //target first,413341E5
    esi=stack_word(abi,esp.read()+0x18u); //413341E9
    eax=word(abi,0x42262700u); //413341ED
    eax=eax.read()^esp.read(); //413341F2
    put_stack(abi,esp.read()+8u,eax.read()); //413341F4
    eax=word(abi,0x424B1C98u); //413341F8
    ecx=edi; //413341FD
    ecx=ecx.read()<<6; //413341FF
    ecx=ecx.read()+edi.read()*4u; //41334202
    if(byte(abi,eax.read()+ecx.read()+8u)!=0) { //41334205/0A
        const bool nonzero=byte(abi,eax.read()+ecx.read()+9u)!=0; //4133420C
        eax.write_masked(0xFFu,U(nonzero)); //SETNE AL,41334211
    } else {
        eax=common.peb_object(); //successful wrapper hook at41334219
        ecx=word(abi,eax.read()+0xA8u); //4133421F
        ecx=ecx.read()+word(abi,eax.read()+0xA4u); //41334225
        ecx=ecx.read()+word(abi,eax.read()+0xB8u); //4133422B
        ecx=ecx.read()+word(abi,eax.read()+0xBCu); //41334231
        ecx=ecx.read()+word(abi,eax.read()+0x64u); //41334237
        eax=0xEF3A7364u; //4133423A
        eax=std::rotr(eax.read(),1); //4133423F
        eax=eax.read()+0x6EDABEA1u; //41334242
        eax=std::rotl(eax.read(),10); //41334247
        eax=eax.read()^0x3F72B299u; //4133424A
        eax=std::rotl(eax.read(),22); //4133424F
        // ROR EBX,32 at41334252 is an architectural identity. It consumes
        // no unknown EBX value and preserves its deferred/unbound metadata.
        eax=std::rotl(eax.read(),8); //41334255
        eax=eax.read()^0x3824FF60u; //41334258
        put_stack(abi,esp.read(),eax.read()); //4133425D
        if(stack_word(abi,esp.read())!=ecx.read()) //41334260/63
            unsupported("native context/history index ordinary PEB guard failed");
        eax=operands.instruction_operand_word(0x4133428Cu); //surviving MOV4133428B
        // Effective90..9F/A3..A7 are NOPs; A0 ROR EBX,32 and A8 ROR EDI,32
        // preserve even unknown register metadata without acquiring its value.
        put_stack(abi,esp.read()+4u,eax.read()); //413342AE
        ecx=stack_word(abi,esp.read()+4u); //413342B2
        eax=word(abi,ecx.read()); //413342B6
        const U receiver=ecx.read(),table=eax.read();
        const U target=word(abi,table+0x30u); //implicit target before own CALL push
        const auto primitive=abi.begin_call(0x413342B8u,3);
        U result;
        try {
            result=effects.engine_integer_virtual30_from_target(receiver,table,target,abi.primitive_context(primitive));
            abi.complete_opaque_call(primitive);
        } catch(...) { abi.fail_opaque_call(primitive);throw; }
        eax=result; //actual integer EAX result after captured opaque completion
        const bool less=std::bit_cast<std::int32_t>(eax.read())<std::bit_cast<std::int32_t>(edi.read()); //413342BB
        eax.write_masked(0xFFu,U(less)); //SETL AL,413342BD
    }
    eax.write_masked(0xFFu,eax.read_masked(0xFFu)^1u); //413342C0
    eax=eax.read_masked(0xFFu); //MOVZX EAX,AL,413342C2
    esi=esi.read()-eax.read(); //CURRENT returned ESI,413342C5
    ecx=stack_word(abi,esp.read()+8u); //CURRENT physical ESP,413342C7
    ecx=ecx.read()^esp.read(); //413342CB
    cookie_closed(abi); //own CALL413342CD, closed comparator
    eax=esi; //413342D2, before saved-cell restoration
    esp+=0xCu; //413342D4
    esi=abi.pop_word(); //413342D7
    edi=abi.pop_word(); //413342D8
    abi.return_from_closed(call.return_eip,0); //plain RET413342D9
}
} // namespace fc
