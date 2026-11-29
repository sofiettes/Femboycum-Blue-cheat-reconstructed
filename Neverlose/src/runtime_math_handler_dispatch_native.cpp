#include "fc/runtime_math_handler_dispatch_native.hpp"
#include <bit>

#ifndef FC_RUNTIME_MATH_HANDLER_DISPATCH_TRACE
#define FC_RUNTIME_MATH_HANDLER_DISPATCH_TRACE(va,cpu,fp,conditions) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
class HandlerDispatchSource {
    const CandidateNativeCallBoundary call;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;
    RuntimeMathHandlerDispatchNativeBindings& bindings;
    U word(U token,bool stack=false){
        // Both shared checked paths require the exact DWORD extent.
        const auto bytes=stack?cpu.read_stack_bytes(token,4):cpu.storage().read_bytes(token,4);
        U value=0;for(U n=0;n<4;++n)value|=U(bytes[n])<<(8*n);return value;
    }
    void logical(U value){
        flags.apply({All&~AF,(value==0?ZF:0)|((value&0x80000000u)?SF:0)|
            ((std::popcount(value&255u)%2==0)?PF:0),AF});
    }
    void rotate_esi_cl(){
        const CandidateNativeDeferredWord destination(cpu.reg(R::Esi));
        const CandidateNativeDeferredWord count(cpu.reg(R::Ecx));
        const U amount=count.read_masked(0x1Fu);
        if(amount==0)return; // No destination acquisition/write or flags write.
        const U value=destination.read(),result=std::rotr(value,int(amount));
        cpu.define_register(R::Esi,result);
        const U bits=((result&0x80000000u)?CF:0)|
            ((amount==1&&(((result>>31)^(result>>30))&1u))?OF:0);
        flags.apply({CF|(amount==1?OF:0),bits,amount==1?0u:OF});
    }
    void indirect_call(U site,U size,U captured_esp,U target){
        const auto nested=cpu.begin_call_with_captured_esp(site,size,captured_esp);
        CandidateNativeOpaqueFpCall joint(nested,cpu,fp,flags);
        if(site==0x42041D6Cu)bindings.call_42041d6c(target,joint.context());
        else bindings.call_42041d72(target,joint.context());
        joint.complete();
    }
public:
    HandlerDispatchSource(const CandidateNativeCallBoundary& issued,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& flags,RuntimeMathHandlerDispatchNativeBindings& bindings)
        :call(issued),cpu(cpu),fp(fp),flags(flags),bindings(bindings){
        (void)cpu.primitive_context(call);
        if(cpu.reg(R::Esp).read()!=call.entry_esp)
            throw UnsupportedCandidateNativeAbiPath("handler dispatch entry ESP differs from its issued CALL");
    }
    void run(){U pc=0x42041D42u;for(;;){
        FC_RUNTIME_MATH_HANDLER_DISPATCH_TRACE(pc,cpu,fp,flags);
        switch(pc){
        case 0x42041D42u: { // mov edi, edi
            pc=0x42041D44u;break; // Identity preserves even unavailable metadata.
        }
        case 0x42041D44u: { // push ebp
            const CandidateNativeDeferredWord stack(cpu.reg(R::Esp)),source(cpu.reg(R::Ebp));
            const U captured_esp=stack.read(),value=source.read();
            cpu.push_word_with_captured_esp(captured_esp,value);pc=0x42041D45u;break;
        }
        case 0x42041D45u: { // mov ebp, esp
            cpu.reg(R::Ebp)=cpu.reg(R::Esp);pc=0x42041D47u;break;
        }
        case 0x42041D47u: { // mov ecx, dword ptr [0x42262700]
            cpu.define_register(R::Ecx,word(0x42262700u));pc=0x42041D4Du;break;
        }
        case 0x42041D4Du: { // push esi
            const CandidateNativeDeferredWord stack(cpu.reg(R::Esp)),source(cpu.reg(R::Esi));
            const U captured_esp=stack.read(),value=source.read();
            cpu.push_word_with_captured_esp(captured_esp,value);pc=0x42041D4Eu;break;
        }
        case 0x42041D4Eu: { // mov esi, dword ptr [0x42528b00]
            cpu.define_register(R::Esi,word(0x42528B00u));pc=0x42041D54u;break;
        }
        case 0x42041D54u: { // and ecx, 0x1f
            const CandidateNativeDeferredWord left(cpu.reg(R::Ecx));
            const U value=left.read_masked(0x1Fu);
            cpu.define_register(R::Ecx,value);logical(value);pc=0x42041D57u;break;
        }
        case 0x42041D57u: { // xor esi, dword ptr [0x42262700]
            const CandidateNativeDeferredWord left(cpu.reg(R::Esi));const U token=0x42262700u;
            const U right=word(token),value=left.read()^right;
            cpu.define_register(R::Esi,value);logical(value);pc=0x42041D5Du;break;
        }
        case 0x42041D5Du: { // ror esi, cl
            rotate_esi_cl();pc=0x42041D5Fu;break;
        }
        case 0x42041D5Fu: { // test esi, esi
            const CandidateNativeDeferredWord left(cpu.reg(R::Esi));
            logical(left.read());pc=0x42041D61u;break;
        }
        case 0x42041D61u: { // jne 0x42041d67
            pc=(flags.read(ZF)&ZF)==0?0x42041D67u:0x42041D63u;break;
        }
        case 0x42041D63u: { // xor eax, eax
            cpu.define_register(R::Eax,0);logical(0);pc=0x42041D65u;break;
        }
        case 0x42041D65u: { // jmp 0x42041d75
            pc=0x42041D75u;break;
        }
        case 0x42041D67u: { // push dword ptr [ebp + 8]
            const CandidateNativeDeferredWord stack(cpu.reg(R::Esp)),frame(cpu.reg(R::Ebp));
            const U captured_esp=stack.read(),token=frame.read()+8u;
            const U value=word(token,true);
            cpu.push_word_with_captured_esp(captured_esp,value);pc=0x42041D6Au;break;
        }
        case 0x42041D6Au: { // mov ecx, esi
            cpu.reg(R::Ecx)=cpu.reg(R::Esi);pc=0x42041D6Cu;break;
        }
        case 0x42041D6Cu: { // call dword ptr [0x42529000]
            const CandidateNativeDeferredWord stack(cpu.reg(R::Esp));
            constexpr U token=0x42529000u;
            const U captured_esp=stack.read(),target=word(token);
            indirect_call(pc,6,captured_esp,target);pc=0x42041D72u;break;
        }
        case 0x42041D72u: { // call esi
            const CandidateNativeDeferredWord stack(cpu.reg(R::Esp)),destination(cpu.reg(R::Esi));
            const U captured_esp=stack.read(),target=destination.read();
            indirect_call(pc,2,captured_esp,target);pc=0x42041D74u;break;
        }
        case 0x42041D74u: { // pop ecx
            const U value=cpu.pop_word();cpu.define_register(R::Ecx,value);pc=0x42041D75u;break;
        }
        case 0x42041D75u: { // pop esi
            const U value=cpu.pop_word();cpu.define_register(R::Esi,value);pc=0x42041D76u;break;
        }
        case 0x42041D76u: { // pop ebp
            const U value=cpu.pop_word();cpu.define_register(R::Ebp,value);pc=0x42041D77u;break;
        }
        case 0x42041D77u: { // ret
            cpu.return_from_closed(call.return_eip,0);return;
        }
        default:throw UnsupportedCandidateNativeAbiPath("handler dispatch leaves its selected twenty-one local rows");
    }}}
};
} // namespace
void dispatch_runtime_math_handler_42041d42_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathHandlerDispatchNativeBindings& bindings){
    HandlerDispatchSource(call,cpu,fp,conditions,bindings).run();
}
} // namespace fc
