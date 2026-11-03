#include "fc/point_scale_native.hpp"
#include "fc/point_scale.hpp"
#include <array>
#include <bit>
#include <cstring>

namespace fc {
namespace {
using U=std::uint32_t;
using Register=CandidateNativeRegister;
class Memory {
    CandidateNativeAbiState& abi_;
public:
    explicit Memory(CandidateNativeAbiState& abi):abi_(abi){}
    U word(U token,bool stack=false) {
        const auto bytes=stack?abi_.read_stack_bytes(token,4):abi_.storage().read_bytes(token,4);
        if(bytes.size()!=4)throw UnsupportedPointScalePath("native point-scale short DWORD read");
        U value;std::memcpy(&value,bytes.data(),4);return value;
    }
    void stack(U token,U value) {
        const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(value);
        abi_.write_stack_bytes(token,bytes);
    }
};
bool signed_greater(U left,U right) noexcept {
    return std::bit_cast<std::int32_t>(left)>std::bit_cast<std::int32_t>(right);
}
} // namespace

U point_scale_fstp32_with_abi_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& abi,PointScaleNativeData& data) {
    (void)abi.primitive_context(call);
    if(abi.reg(Register::Esp).read()!=call.entry_esp)
        throw UnsupportedPointScalePath("native point-scale ESP differs from its issued CALL");
    auto& eax=abi.reg(Register::Eax);auto& ebx=abi.reg(Register::Ebx);
    auto& ecx=abi.reg(Register::Ecx);auto& edx=abi.reg(Register::Edx);
    auto& esi=abi.reg(Register::Esi);auto& edi=abi.reg(Register::Edi);
    auto& ebp=abi.reg(Register::Ebp);auto& esp=abi.reg(Register::Esp);
    Memory memory(abi);U xmm0{},result{};bool state_zero{};
    abi.push_word(ebp.read());                              // 413F77E0
    ebp=esp;                                                // 413F77E1
    abi.push_word(ebx.read());                               // 413F77E3
    abi.push_word(edi.read());                               // 413F77E4
    abi.push_word(esi.read());                               // 413F77E5
    esp=esp.read()&0xFFFFFFF0u;                              // 413F77E6
    esp-=0xD0;                                              // 413F77E9
    esi=esp;                                                // 413F77EF
    memory.stack(esi.read()+0xB8,ebp.read());                 // 413F77F1
    ebx=ecx;                                                // 413F77F7
    memory.stack(esi.read()+0xBC,esp.read());                 // 413F77F9
    memory.stack(esi.read()+0xC8,0xFFFFFFFF);                 // 413F77FF
    eax=esi.read()+0xC0;                                     // 413F7809
    memory.stack(esi.read()+0xC4,0x41401180);                 // 413F780F
    ecx=abi.exception_chain_head();                          // 413F7819
    memory.stack(esi.read()+0xC0,ecx.read());                 // 413F7820
    abi.define_exception_chain_head(eax.read());              // 413F7826
    eax=memory.word(0x42501C9C);                             // 413F782C
    ecx=memory.word(0x42518540);                             // 413F7831
    edx=data.tls_array_word_for_fs2c_load(0x413F7837);          // 413F7837
    ecx=memory.word(edx.read()+ecx.read()*4);                  // 413F783E
    if(signed_greater(eax.read(),memory.word(ecx.read()+8)))   // 413F7841
        throw UnsupportedPointScalePath("native point-scale state-cache TLS initializer"); // 413F7847
    eax=memory.word(0x42501CA8);                             // 413F784D
    state_zero=memory.word(eax.read()+ebx.read())==0;          // 413F7852
    eax=memory.word(0x42518540);                             // 413F7856
    ecx=data.tls_array_word_for_fs2c_load(0x413F785B);          // 413F785B
    eax=memory.word(ecx.read()+eax.read()*4);                  // 413F7862
    eax=memory.word(eax.read()+8);                            // 413F7865
    if(state_zero)goto state_zero_path;                       // 413F786B
    if(signed_greater(memory.word(0x424B03A8),eax.read()))     // 413F7871
        throw UnsupportedPointScalePath("native point-scale metadata-cache TLS initializer"); // 413F7877
    eax=memory.word(0x424F4AE8);                             // 413F787D
    if(eax.read()==0)                                        // 413F7882
        throw UnsupportedPointScalePath("native point-scale metadata initializer"); // 413F7884
    eax=memory.word(eax.read()+ebx.read());                   // 413F7BAA
    xmm0=memory.word(0x4205A554);                            // 413F7BAD
    if(eax.read()==0)goto result_path;                        // 413F7BB5 413F7BB7
    eax=memory.word(eax.read());                             // 413F7BBD
    if(eax.read()==0)goto result_path;                        // 413F7BBF 413F7BC1
    if(memory.word(eax.read()+0x9C)!=1)goto result_path;      // 413F7BC7 413F7BCE
    eax=memory.word(0x42501CB8);                             // 413F7BD4
    ecx=memory.word(0x42518540);                             // 413F7BD9
    edx=data.tls_array_word_for_fs2c_load(0x413F7BDF);          // 413F7BDF
    ecx=memory.word(edx.read()+ecx.read()*4);                  // 413F7BE6
    if(!signed_greater(eax.read(),memory.word(ecx.read()+8)))  // 413F7BE9
        goto scale_path;                                    // 413F7BEF
    throw UnsupportedPointScalePath("native point-scale property-cache TLS initializer");
state_zero_path:
    if(signed_greater(memory.word(0x42501CB8),eax.read()))     // 413F7C77
        throw UnsupportedPointScalePath("native point-scale zero-state scale TLS initializer"); // 413F7C7D
scale_path:
    eax=memory.word(0x42501CB0);                             // 413F7C83
    xmm0=memory.word(eax.read()+ebx.read());                  // 413F7C88
result_path:
    eax=memory.word(esi.read()+0xC0,true);                    // 413F7C8D
    abi.define_exception_chain_head(eax.read());              // 413F7C93
    memory.stack(esi.read()+0x8C,xmm0);                       // 413F7C99
    result=point_scale_fstp32_bits_ordinary(
        memory.word(esi.read()+0x8C,true));                  // 413F7CA1
    esp=ebp.read()-0xC;                                      // 413F7CA7
    esi=abi.pop_word();                                      // 413F7CAA
    edi=abi.pop_word();                                      // 413F7CAB
    ebx=abi.pop_word();                                      // 413F7CAC
    ebp=abi.pop_word();                                      // 413F7CAD
    abi.return_from_closed(call.return_eip,0);                // 413F7CAE
    return result;
}
} // namespace fc
