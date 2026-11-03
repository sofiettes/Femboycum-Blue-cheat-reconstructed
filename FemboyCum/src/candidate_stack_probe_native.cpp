#include "fc/candidate_stack_probe_native.hpp"

namespace fc {
namespace {
using U=std::uint32_t;
struct Flags {bool carry{},zero{},sign{},overflow{};};
Flags subtract_flags(U left,U right,U borrow=0) noexcept {
    const U result=left-right-borrow;
    return{std::uint64_t(left)<std::uint64_t(right)+borrow,result==0,
        (result&0x80000000u)!=0,((left^right)&(left^result)&0x80000000u)!=0};
}
Flags test_flags(U value) noexcept {return{false,value==0,(value&0x80000000u)!=0,false};}
U stack_word(CandidateNativeAbiState& abi,U token) {
    const auto bytes=abi.read_stack_bytes(token,4);
    if(bytes.size()!=4)throw UnsupportedCandidateStackProbePath("native probe DWORD read has the wrong extent");
    return U(bytes[0])|U(bytes[1])<<8|U(bytes[2])<<16|U(bytes[3])<<24;
}
void stack_put(CandidateNativeAbiState& abi,U token,U captured) {
    const std::uint8_t bytes[]{static_cast<std::uint8_t>(captured),
        static_cast<std::uint8_t>(captured>>8),static_cast<std::uint8_t>(captured>>16),
        static_cast<std::uint8_t>(captured>>24)};
    abi.write_stack_bytes(token,bytes);
}
} // namespace

void candidate_stack_probe_with_abi_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& abi) {
    (void)abi.primitive_context(call);
    if(abi.reg(CandidateNativeRegister::Esp).read()!=call.entry_esp)
        throw UnsupportedCandidateStackProbePath("native probe ESP differs from its issued CALL");
    auto& eax=abi.reg(CandidateNativeRegister::Eax);
    auto& ecx=abi.reg(CandidateNativeRegister::Ecx);
    auto& esp=abi.reg(CandidateNativeRegister::Esp);
    Flags flags{};
    abi.push_word(ecx.read()); //41DA7E70
    ecx=esp.read()+4u; //41DA7E71
    {const U left=ecx.read(),right=eax.read();flags=subtract_flags(left,right);ecx=left-right;} //41DA7E75
    {const U left=eax.read(),right=eax.read(),borrow=U(flags.carry);flags=subtract_flags(left,right,borrow);eax=left-right-borrow;} //41DA7E77
    eax=~eax.read(); //41DA7E79
    {const U value=ecx.read()&eax.read();flags=test_flags(value);ecx=value;} //41DA7E7B
    eax=esp; //41DA7E7D
    {const U value=eax.read()&0xFFFFF000u;flags=test_flags(value);eax=value;} //41DA7E7F
label_41DA7E84:;
    flags=subtract_flags(ecx.read(),eax.read()); //41DA7E84
    if(flags.carry)goto label_41DA7E92; //41DA7E86
    eax=ecx; //41DA7E88
    ecx=abi.pop_word(); //41DA7E8A
    {const auto previous_esp=esp;esp=eax;eax=previous_esp;} //41DA7E8B
    eax=stack_word(abi,eax.read()); //41DA7E8C
    stack_put(abi,esp.read(),eax.read()); //41DA7E8E
    abi.return_from_closed(call.return_eip,0);return; //41DA7E91
label_41DA7E92:;
    {const U left=eax.read();flags=subtract_flags(left,0x1000u);eax=left-0x1000u;} //41DA7E92
    flags=test_flags(stack_word(abi,eax.read())&eax.read()); //41DA7E97
    goto label_41DA7E84; //41DA7E99
}
} // namespace fc
