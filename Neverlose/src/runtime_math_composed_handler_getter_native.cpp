#include "fc/runtime_math_error_context_composed_source.hpp"
#include "runtime_math_error_context_composed_calls.hpp"
#include <array>


#ifndef FC_RUNTIME_MATH_COMPOSED_TRACE
#define FC_RUNTIME_MATH_COMPOSED_TRACE(va,cpu,fp,conditions,entered) ((void)0)
#endif

namespace fc { namespace {
using U=std::uint32_t;
using R=CandidateNativeRegister;
constexpr U PF=4,AF=0x10,ZF=0x40,All=0x8D5;
[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}
class ComposedHandlerGetterSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    const RuntimeMathErrorContextComposedSourceNativeComponents& components;

    void set(R destination,U value) { cpu.define_register(destination,value); }
    U word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("handler getter requires an exact checked DWORD");
        U value=0;
        for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);
        return value;
    }
    void store_word(U address,U value,bool stack) {
        std::array<std::uint8_t,4> bytes{};
        for(U i=0;i<4;++i) bytes[i]=static_cast<std::uint8_t>(value>>(8*i));
        if(stack) cpu.write_stack_bytes(address,bytes);
        else cpu.storage().write_bytes(address,bytes);
    }
    void push_literal(U value) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        cpu.push_word_with_captured_esp(saved_sp.read(),value);
    }
    void push_current_handler() {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read(),value=word(0x42528304u,false);
        cpu.push_word_with_captured_esp(sp,value);
    }
    void clear_local(U displacement) {
        const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
        const U address=saved_bp.read()+displacement;
        (void)word(address,true);store_word(address,0,true);
        conditions.apply({All&~AF,PF|ZF,AF});
    }
    void store_local(U displacement,U value) {
        const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
        store_word(saved_bp.read()+displacement,value,true);
    }
    void store_local_esi(U displacement) {
        const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp)),saved_esi(cpu.reg(R::Esi));
        const U address=saved_bp.read()+displacement,value=saved_esi.read();
        store_word(address,value,true);
    }

public:
    ComposedHandlerGetterSource(const CandidateNativeCallBoundary& call,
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
            case 0x42025FA2u: { // push 0xc
                push_literal(0xCu);pc=0x42025FA4u;break;
            }
            case 0x42025FA4u: { // push 0x42237aa0
                push_literal(0x42237AA0u);pc=0x42025FA9u;break;
            }
            case 0x42025FA9u: { // call 0x41e02a10
                FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x41E02A10u,cpu,fp,conditions,components);pc=0x42025FAEu;break;
            }
            case 0x42025FAEu: { // and dword ptr [ebp - 0x1c], 0
                clear_local(0xFFFFFFE4u);pc=0x42025FB2u;break;
            }
            case 0x42025FB2u: { // push 0
                push_literal(0);pc=0x42025FB4u;break;
            }
            case 0x42025FB4u: { // call 0x4202a185
                FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4202A185u,cpu,fp,conditions,components);pc=0x42025FB9u;break;
            }
            case 0x42025FB9u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x42025FBAu;break;
            }
            case 0x42025FBAu: { // and dword ptr [ebp - 4], 0
                clear_local(0xFFFFFFFCu);pc=0x42025FBEu;break;
            }
            case 0x42025FBEu: { // push dword ptr [0x42528304]
                push_current_handler();pc=0x42025FC4u;break;
            }
            case 0x42025FC4u: { // call 0x4202605e
                FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4202605Eu,cpu,fp,conditions,components);pc=0x42025FC9u;break;
            }
            case 0x42025FC9u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x42025FCAu;break;
            }
            case 0x42025FCAu: { // mov esi, eax
                const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
                cpu.reg(R::Esi)=saved_eax;pc=0x42025FCCu;break;
            }
            case 0x42025FCCu: { // mov dword ptr [ebp - 0x1c], esi
                store_local_esi(0xFFFFFFE4u);pc=0x42025FCFu;break;
            }
            case 0x42025FCFu: { // mov dword ptr [ebp - 4], 0xfffffffe
                store_local(0xFFFFFFFCu,0xFFFFFFFEu);pc=0x42025FD6u;break;
            }
            case 0x42025FD6u: { // call 0x42025ff0
                FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x42025FF0u,cpu,fp,conditions,components);pc=0x42025FDBu;break;
            }
            case 0x42025FDBu: { // mov eax, esi
                const CandidateNativeDeferredWord saved_esi(cpu.reg(R::Esi));
                cpu.reg(R::Eax)=saved_esi;pc=0x42025FDDu;break;
            }
            case 0x42025FDDu: { // mov ecx, dword ptr [ebp - 0x10]
                const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
                set(R::Ecx,word(saved_bp.read()+0xFFFFFFF0u,true));pc=0x42025FE0u;break;
            }
            case 0x42025FE0u: { // mov dword ptr fs:[0], ecx
                const CandidateNativeDeferredWord saved_ecx(cpu.reg(R::Ecx));
                cpu.define_exception_chain_head(saved_ecx.read());pc=0x42025FE7u;break;
            }
            case 0x42025FE7u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x42025FE8u;break;
            }
            case 0x42025FE8u: { // pop edi
                set(R::Edi,cpu.pop_word());pc=0x42025FE9u;break;
            }
            case 0x42025FE9u: { // pop esi
                set(R::Esi,cpu.pop_word());pc=0x42025FEAu;break;
            }
            case 0x42025FEAu: { // pop ebx
                set(R::Ebx,cpu.pop_word());pc=0x42025FEBu;break;
            }
            case 0x42025FEBu: { // leave
                cpu.reg(R::Esp)=cpu.reg(R::Ebp);
                set(R::Ebp,cpu.pop_word());pc=0x42025FECu;break;
            }
            case 0x42025FECu: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            case 0x42025FF0u: { // push 0
                push_literal(0);pc=0x42025FF2u;break;
            }
            case 0x42025FF2u: { // call 0x4202a19c
                FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4202A19Cu,cpu,fp,conditions,components);pc=0x42025FF7u;break;
            }
            case 0x42025FF7u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x42025FF8u;break;
            }
            case 0x42025FF8u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default: unsupported("handler getter PC outside selected own rows");
            }
        }
    }
};
} // namespace

void get_runtime_math_allocation_handler_42025fa2_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextComposedSourceNativeComponents& components) {
    ComposedHandlerGetterSource(call,cpu,fp,conditions,components).run(0x42025FA2u);
}
void finish_runtime_math_handler_lookup_42025ff0_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextComposedSourceNativeComponents& components) {
    ComposedHandlerGetterSource(call,cpu,fp,conditions,components).run(0x42025FF0u);
}
} // namespace fc
