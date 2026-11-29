#include "fc/runtime_math_exception_frame_native.hpp"
#include <array>
#include <bit>

#ifndef FC_RUNTIME_MATH_EXCEPTION_FRAME_TRACE
#define FC_RUNTIME_MATH_EXCEPTION_FRAME_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

namespace fc { namespace {
using U=std::uint32_t;
using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;

[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}

class ExceptionFrameSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;

    void set(R reg,U value) { cpu.define_register(reg,value); }
    U word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("exception-frame source requires a checked DWORD operand");
        U value=0;
        for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);
        return value;
    }
    void store(U address,U value) {
        std::array<std::uint8_t,4> bytes{};
        for(U i=0;i<4;++i) bytes[i]=std::uint8_t(value>>(8*i));
        cpu.write_stack_bytes(address,bytes);
    }
    void load_stack(R destination,R base,U displacement) {
        const CandidateNativeDeferredWord saved_base(cpu.reg(base));
        const U address=saved_base.read()+displacement;
        set(destination,word(address,true));
    }
    void store_register(R base,U displacement,R source) {
        const CandidateNativeDeferredWord saved_base(cpu.reg(base)),saved_value(cpu.reg(source));
        const U address=saved_base.read()+displacement,value=saved_value.read();
        store(address,value);
    }
    void lea(R destination,R base,U displacement) {
        const CandidateNativeDeferredWord saved_base(cpu.reg(base));
        set(destination,saved_base.read()+displacement);
    }
    void push_immediate(U value) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void push_register(R source) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_value(cpu.reg(source));
        const U sp=saved_sp.read(),value=saved_value.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void push_stack(R base,U displacement) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_base(cpu.reg(base));
        const U sp=saved_sp.read(),address=saved_base.read()+displacement;
        const U value=word(address,true);
        cpu.push_word_with_captured_esp(sp,value);
    }
    void push_fs0() {
        // FS0 has no generic deferred-word descriptor. Capture its value
        // before resolving the copied ESP, under the existing FS0 API's
        // provider/cache/lifetime profile; this does not strengthen that API.
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U value=cpu.exception_chain_head();
        const U sp=saved_sp.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void logical(U result) {
        conditions.apply({All&~AF,(result==0?ZF:0)|((result&0x80000000u)?SF:0)|
            ((std::popcount(result&0xFFu)%2==0)?PF:0),AF});
    }
    void subtract_flags(U left,U right,U result) {
        const U flags=(left<right?CF:0)|
            ((((left^right)&(left^result)&0x80000000u)!=0)?OF:0)|
            (result==0?ZF:0)|((result&0x80000000u)?SF:0)|
            ((left^right^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0);
        conditions.apply({All,flags,0});
    }

public:
    ExceptionFrameSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("exception-frame entry ESP differs from its issued CALL");
    }
    void run() {
        U pc=0x41E02A10u;
        for(;;) {
            FC_RUNTIME_MATH_EXCEPTION_FRAME_TRACE(pc,cpu,fp,conditions);
            switch(pc) {
            case 0x41E02A10u: { // push 0x4200b030
                push_immediate(0x4200B030u);pc=0x41E02A15u;break;
            }
            case 0x41E02A15u: { // push dword ptr fs:[0]
                push_fs0();pc=0x41E02A1Cu;break;
            }
            case 0x41E02A1Cu: { // mov eax, dword ptr [esp + 0x10]
                load_stack(R::Eax,R::Esp,0x10u);pc=0x41E02A20u;break;
            }
            case 0x41E02A20u: { // mov dword ptr [esp + 0x10], ebp
                store_register(R::Esp,0x10u,R::Ebp);pc=0x41E02A24u;break;
            }
            case 0x41E02A24u: { // lea ebp, [esp + 0x10]
                lea(R::Ebp,R::Esp,0x10u);pc=0x41E02A28u;break;
            }
            case 0x41E02A28u: { // sub esp, eax
                const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_eax(cpu.reg(R::Eax));
                const U left=saved_sp.read(),right=saved_eax.read(),result=left-right;
                set(R::Esp,result);subtract_flags(left,right,result);pc=0x41E02A2Au;break;
            }
            case 0x41E02A2Au: { // push ebx
                push_register(R::Ebx);pc=0x41E02A2Bu;break;
            }
            case 0x41E02A2Bu: { // push esi
                push_register(R::Esi);pc=0x41E02A2Cu;break;
            }
            case 0x41E02A2Cu: { // push edi
                push_register(R::Edi);pc=0x41E02A2Du;break;
            }
            case 0x41E02A2Du: { // mov eax, dword ptr [0x42262700]
                set(R::Eax,word(0x42262700u,false));pc=0x41E02A32u;break;
            }
            case 0x41E02A32u: { // xor dword ptr [ebp - 4], eax
                const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp)),saved_eax(cpu.reg(R::Eax));
                const U address=saved_bp.read()+0xFFFFFFFCu,right=saved_eax.read();
                const U result=word(address,true)^right;
                store(address,result);logical(result);pc=0x41E02A35u;break;
            }
            case 0x41E02A35u: { // xor eax, ebp
                const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax)),saved_bp(cpu.reg(R::Ebp));
                const U left=saved_eax.read(),right=saved_bp.read(),result=left^right;
                set(R::Eax,result);logical(result);pc=0x41E02A37u;break;
            }
            case 0x41E02A37u: { // push eax
                push_register(R::Eax);pc=0x41E02A38u;break;
            }
            case 0x41E02A38u: { // mov dword ptr [ebp - 0x18], esp
                store_register(R::Ebp,0xFFFFFFE8u,R::Esp);pc=0x41E02A3Bu;break;
            }
            case 0x41E02A3Bu: { // push dword ptr [ebp - 8]
                push_stack(R::Ebp,0xFFFFFFF8u);pc=0x41E02A3Eu;break;
            }
            case 0x41E02A3Eu: { // mov eax, dword ptr [ebp - 4]
                load_stack(R::Eax,R::Ebp,0xFFFFFFFCu);pc=0x41E02A41u;break;
            }
            case 0x41E02A41u: { // mov dword ptr [ebp - 4], 0xfffffffe
                const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
                store(saved_bp.read()+0xFFFFFFFCu,0xFFFFFFFEu);pc=0x41E02A48u;break;
            }
            case 0x41E02A48u: { // mov dword ptr [ebp - 8], eax
                store_register(R::Ebp,0xFFFFFFF8u,R::Eax);pc=0x41E02A4Bu;break;
            }
            case 0x41E02A4Bu: { // lea eax, [ebp - 0x10]
                lea(R::Eax,R::Ebp,0xFFFFFFF0u);pc=0x41E02A4Eu;break;
            }
            case 0x41E02A4Eu: { // mov dword ptr fs:[0], eax
                const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
                const U captured=saved_eax.read();
                cpu.define_exception_chain_head(captured);pc=0x41E02A54u;break;
            }
            case 0x41E02A54u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default:
                unsupported("exception-frame source reached an unselected row");
            }
        }
    }
};
} // namespace

void apply_runtime_math_exception_frame_41e02a10_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions) {
    ExceptionFrameSource(call,cpu,fp,conditions).run();
}
} // namespace fc
