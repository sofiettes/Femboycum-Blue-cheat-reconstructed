#include "fc/runtime_math_error_context_composed_source.hpp"
#include "runtime_math_error_context_composed_calls.hpp"
#include <array>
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
class ComposedAllocationHandlerSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    const RuntimeMathErrorContextComposedSourceNativeComponents& components;

    void set(R destination,U value) { cpu.define_register(destination,value); }
    U status(U result) {
        return (result==0?ZF:0)|((result&0x80000000u)?SF:0)|
            ((std::popcount(result&0xFFu)%2==0)?PF:0);
    }
    U word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("allocation-handler source requires an exact checked DWORD");
        U value=0;
        for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);
        return value;
    }
    void push_register(R source) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_value(cpu.reg(source));
        const U sp=saved_sp.read(),value=saved_value.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void push_formal() {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_bp(cpu.reg(R::Ebp));
        const U sp=saved_sp.read(),address=saved_bp.read()+8u,value=word(address,true);
        cpu.push_word_with_captured_esp(sp,value);
    }



    void negate_eax() {
        const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
        const U right=saved_eax.read(),result=0u-right;
        const U flags=status(result)|(right!=0?CF:0)|
            (right==0x80000000u?OF:0)|((right^result)&AF);
        set(R::Eax,result);conditions.apply({All,flags,0});
    }
    void store_handler() {
        const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
        const U value=saved_eax.read();std::array<std::uint8_t,4> bytes{};
        for(U i=0;i<4;++i) bytes[i]=static_cast<std::uint8_t>(value>>(8*i));
        cpu.storage().write_bytes(0x42528304u,bytes);
    }
    U composed_word(U address) {
        const auto bytes=cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("composed indirect CALL requires an exact checked DWORD");
        U value=0;for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);return value;
    }

public:
    ComposedAllocationHandlerSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextComposedSourceNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),components(components) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("composed source entry ESP differs from its issued CALL");
    }
    void run(U pc) {
        for(;;) {
            FC_RUNTIME_MATH_COMPOSED_TRACE(pc,cpu,fp,conditions,entered);
            switch(pc) {
            case 0x42025F67u: { // mov edi, edi
                const CandidateNativeDeferredWord saved_edi(cpu.reg(R::Edi));
                cpu.reg(R::Edi)=saved_edi;pc=0x42025F69u;break;
            }
            case 0x42025F69u: { // push ebp
                push_register(R::Ebp);pc=0x42025F6Au;break;
            }
            case 0x42025F6Au: { // mov ebp, esp
                const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
                cpu.reg(R::Ebp)=saved_sp;pc=0x42025F6Cu;break;
            }
            case 0x42025F6Cu: { // push esi
                push_register(R::Esi);pc=0x42025F6Du;break;
            }
            case 0x42025F6Du: { // call 0x42025fa2
                FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x42025FA2u,cpu,fp,conditions,components);pc=0x42025F72u;break;
            }
            case 0x42025F72u: { // mov esi, eax
                const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
                cpu.reg(R::Esi)=saved_eax;pc=0x42025F74u;break;
            }
            case 0x42025F74u: { // test esi, esi
                const CandidateNativeDeferredWord saved_esi(cpu.reg(R::Esi));
                conditions.apply({All&~AF,status(saved_esi.read()),AF});pc=0x42025F76u;break;
            }
            case 0x42025F76u: { // je 0x42025f8e
                pc=(conditions.read(ZF)&ZF)!=0?0x42025F8Eu:0x42025F78u;break;
            }
            case 0x42025F78u: { // push dword ptr [ebp + 8]
                push_formal();pc=0x42025F7Bu;break;
            }
            case 0x42025F7Bu: { // mov ecx, esi
                const CandidateNativeDeferredWord saved_esi(cpu.reg(R::Esi));
                cpu.reg(R::Ecx)=saved_esi;pc=0x42025F7Du;break;
            }
            case 0x42025F7Du: { // call dword ptr [0x42529000]
                const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
                const U sp=saved_sp.read(),target=composed_word(0x42529000u);
                FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_indirect_captured(pc,6u,sp,target,cpu,fp,conditions,components);pc=0x42025F83u;break;
            }
            case 0x42025F83u: { // call esi
                const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_target(cpu.reg(R::Esi));
                const U sp=saved_sp.read(),target=saved_target.read();
                FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_indirect_captured(pc,2u,sp,target,cpu,fp,conditions,components);pc=0x42025F85u;break;
            }
            case 0x42025F85u: { // neg eax
                negate_eax();pc=0x42025F87u;break;
            }
            case 0x42025F87u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x42025F88u;break;
            }
            case 0x42025F88u: { // sbb eax, eax
                const U borrow=conditions.read(CF)&CF;
                set(R::Eax,0u-borrow);conditions.apply({All,borrow?(CF|PF|AF|SF):(PF|ZF),0});
                pc=0x42025F8Au;break;
            }
            case 0x42025F8Au: { // neg eax
                negate_eax();pc=0x42025F8Cu;break;
            }
            case 0x42025F8Cu: { // jmp 0x42025f90
                pc=0x42025F90u;break;
            }
            case 0x42025F8Eu: { // xor eax, eax
                set(R::Eax,0);conditions.apply({All&~AF,PF|ZF,AF});pc=0x42025F90u;break;
            }
            case 0x42025F90u: { // pop esi
                set(R::Esi,cpu.pop_word());pc=0x42025F91u;break;
            }
            case 0x42025F91u: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x42025F92u;break;
            }
            case 0x42025F92u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default: unsupported("allocation-handler PC outside selected own bodies");
            }
        }
    }
};
} // namespace

void handle_runtime_math_allocation_42025f67_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextComposedSourceNativeComponents& components) {
    ComposedAllocationHandlerSource(call,cpu,fp,conditions,components).run(0x42025F67u);
}
} // namespace fc
