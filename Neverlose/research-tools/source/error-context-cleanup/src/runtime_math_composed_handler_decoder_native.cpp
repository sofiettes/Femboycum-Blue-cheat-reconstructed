#include "fc/runtime_math_error_context_composed_source.hpp"
#include "runtime_math_error_context_composed_calls.hpp"
#include <bit>


#ifndef FC_RUNTIME_MATH_COMPOSED_TRACE
#define FC_RUNTIME_MATH_COMPOSED_TRACE(va,cpu,fp,conditions,entered) ((void)0)
#endif

namespace fc { namespace {
using U=std::uint32_t;
using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}
class ComposedHandlerDecoderSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;

    void set(R destination,U value) { cpu.define_register(destination,value); }
    U word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("handler decoder requires an exact checked DWORD");
        U value=0;
        for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);
        return value;
    }
    void logical(U result) {
        const U flags=(result==0?ZF:0)|((result&0x80000000u)?SF:0)|
            ((std::popcount(result&0xFFu)%2==0)?PF:0);
        conditions.apply({All&~AF,flags,AF});
    }
    void push_ebp() {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_bp(cpu.reg(R::Ebp));
        const U sp=saved_sp.read(),value=saved_bp.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void rotate_eax() {
        const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax)),saved_cl(cpu.reg(R::Ecx));
        const U count=saved_cl.read_masked(0x1Fu);
        if(count==0) return;
        const U result=std::rotr(saved_eax.read(),static_cast<int>(count));
        const U carry=(result>>31)&1u;
        set(R::Eax,result);
        if(count==1) {
            const U overflow=((result>>31)^(result>>30))&1u;
            conditions.apply({CF|OF,(carry?CF:0)|(overflow?OF:0),0});
        } else {
            conditions.apply({CF,carry?CF:0,OF});
        }
    }
public:
    ComposedHandlerDecoderSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("composed source entry ESP differs from its issued CALL");
    }
    void run() {
        U pc=0x4202605Eu;
        for(;;) {
            FC_RUNTIME_MATH_COMPOSED_TRACE(pc,cpu,fp,conditions,entered);
            switch(pc) {
            case 0x4202605Eu: { // mov edi, edi
                const CandidateNativeDeferredWord saved_edi(cpu.reg(R::Edi));
                cpu.reg(R::Edi)=saved_edi;pc=0x42026060u;break;
            }
            case 0x42026060u: { // push ebp
                push_ebp();pc=0x42026061u;break;
            }
            case 0x42026061u: { // mov ebp, esp
                const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
                cpu.reg(R::Ebp)=saved_sp;pc=0x42026063u;break;
            }
            case 0x42026063u: { // mov ecx, dword ptr [0x42262700]
                set(R::Ecx,word(0x42262700u,false));pc=0x42026069u;break;
            }
            case 0x42026069u: { // mov eax, dword ptr [ebp + 8]
                const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
                set(R::Eax,word(saved_bp.read()+8u,true));pc=0x4202606Cu;break;
            }
            case 0x4202606Cu: { // and ecx, 0x1f
                const CandidateNativeDeferredWord saved_ecx(cpu.reg(R::Ecx));
                const U value=saved_ecx.read_masked(0x1Fu);
                set(R::Ecx,value);logical(value);pc=0x4202606Fu;break;
            }
            case 0x4202606Fu: { // xor eax, dword ptr [0x42262700]
                const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
                const U left=saved_eax.read(),right=word(0x42262700u,false),result=left^right;
                set(R::Eax,result);logical(result);pc=0x42026075u;break;
            }
            case 0x42026075u: { // ror eax, cl
                rotate_eax();pc=0x42026077u;break;
            }
            case 0x42026077u: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x42026078u;break;
            }
            case 0x42026078u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default: unsupported("handler decoder PC outside selected own body");
            }
        }
    }
};
} // namespace

void decode_runtime_math_handler_4202605e_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions) {
    ComposedHandlerDecoderSource(call,cpu,fp,conditions).run();
}
} // namespace fc
