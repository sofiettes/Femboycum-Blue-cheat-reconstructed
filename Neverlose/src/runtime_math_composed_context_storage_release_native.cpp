#include "fc/runtime_math_error_context_composed_source.hpp"
#include "runtime_math_error_context_composed_calls.hpp"
#include <array>
#include <bit>


#ifndef FC_RUNTIME_MATH_COMPOSED_TRACE
#define FC_RUNTIME_MATH_COMPOSED_TRACE(va,cpu,fp,conditions,entered) ((void)0)
#endif

namespace fc { namespace {
using U = std::uint32_t;
using R = CandidateNativeRegister;
constexpr U PF=4,AF=0x10,ZF=0x40,SF=0x80,All=0x8D5;

[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}
class ComposedContextStorageReleaseSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    const RuntimeMathErrorContextComposedSourceNativeComponents& components;

    void set(R destination,U value) { cpu.define_register(destination,value); }
    U word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("storage-release source requires an exact checked DWORD");
        U value=0;
        for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);
        return value;
    }
    U status(U result) {
        return (result==0?ZF:0)|((result&0x80000000u)?SF:0)|
            ((std::popcount(result&0xFFu)%2==0)?PF:0);
    }
    void push_register(R source) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_value(cpu.reg(source));
        const U sp=saved_sp.read(),value=saved_value.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void push_zero() {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        cpu.push_word_with_captured_esp(saved_sp.read(),0);
    }
    void push_formal() {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_bp(cpu.reg(R::Ebp));
        const U sp=saved_sp.read(),address=saved_bp.read()+8u;
        const U value=word(address,true);
        cpu.push_word_with_captured_esp(sp,value);
    }
    void push_current_global() {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read(),value=word(0x425288C8u,false);
        cpu.push_word_with_captured_esp(sp,value);
    }


    void store_current() {
        const CandidateNativeDeferredWord saved_address(cpu.reg(R::Eax)),saved_value(cpu.reg(R::Esi));
        const U address=saved_address.read(),value=saved_value.read();
        std::array<std::uint8_t,4> bytes{};
        for(U i=0;i<4;++i) bytes[i]=static_cast<std::uint8_t>(value>>(8*i));
        cpu.storage().write_bytes(address,bytes);
    }
    U composed_word(U address) {
        const auto bytes=cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("composed indirect CALL requires an exact checked DWORD");
        U value=0;for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);return value;
    }

public:
    ComposedContextStorageReleaseSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextComposedSourceNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),components(components) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("composed source entry ESP differs from its issued CALL");
    }
    void run() {
        U pc=0x4203D838u;
        for(;;) {
            FC_RUNTIME_MATH_COMPOSED_TRACE(pc,cpu,fp,conditions,entered);
            switch(pc) {
            case 0x4203D838u: { // mov edi, edi
                const CandidateNativeDeferredWord saved_edi(cpu.reg(R::Edi));
                cpu.reg(R::Edi)=saved_edi;pc=0x4203D83Au;break;
            }
            case 0x4203D83Au: { // push ebp
                push_register(R::Ebp);pc=0x4203D83Bu;break;
            }
            case 0x4203D83Bu: { // mov ebp, esp
                const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
                cpu.reg(R::Ebp)=saved_sp;pc=0x4203D83Du;break;
            }
            case 0x4203D83Du: { // cmp dword ptr [ebp + 8], 0
                const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
                const U value=word(saved_bp.read()+8u,true);
                conditions.apply({All,status(value),0});pc=0x4203D841u;break;
            }
            case 0x4203D841u: { // je 0x4203d870
                pc=(conditions.read(ZF)&ZF)!=0?0x4203D870u:0x4203D843u;break;
            }
            case 0x4203D843u: { // push dword ptr [ebp + 8]
                push_formal();pc=0x4203D846u;break;
            }
            case 0x4203D846u: { // push 0
                push_zero();pc=0x4203D848u;break;
            }
            case 0x4203D848u: { // push dword ptr [0x425288c8]
                push_current_global();pc=0x4203D84Eu;break;
            }
            case 0x4203D84Eu: { // call dword ptr [0x421b8e7c]
                const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
                const U sp=saved_sp.read(),target=composed_word(0x421B8E7Cu);
                FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_indirect_captured(pc,6u,sp,target,cpu,fp,conditions,components);pc=0x4203D854u;break;
            }
            case 0x4203D854u: { // test eax, eax
                const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
                conditions.apply({All&~AF,status(saved_eax.read()),AF});pc=0x4203D856u;break;
            }
            case 0x4203D856u: { // jne 0x4203d870
                pc=(conditions.read(ZF)&ZF)!=0?0x4203D858u:0x4203D870u;break;
            }
            case 0x4203D858u: { // push esi
                push_register(R::Esi);pc=0x4203D859u;break;
            }
            case 0x4203D859u: { // call dword ptr [0x421b8de8]
                const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
                const U sp=saved_sp.read(),target=composed_word(0x421B8DE8u);
                FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_indirect_captured(pc,6u,sp,target,cpu,fp,conditions,components);pc=0x4203D85Fu;break;
            }
            case 0x4203D85Fu: { // push eax
                push_register(R::Eax);pc=0x4203D860u;break;
            }
            case 0x4203D860u: { // call 0x42026ffd
                FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x42026FFDu,cpu,fp,conditions,components);pc=0x4203D865u;break;
            }
            case 0x4203D865u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4203D866u;break;
            }
            case 0x4203D866u: { // mov esi, eax
                const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
                cpu.reg(R::Esi)=saved_eax;pc=0x4203D868u;break;
            }
            case 0x4203D868u: { // call 0x42026fb4
                FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x42026FB4u,cpu,fp,conditions,components);pc=0x4203D86Du;break;
            }
            case 0x4203D86Du: { // mov dword ptr [eax], esi
                store_current();pc=0x4203D86Fu;break;
            }
            case 0x4203D86Fu: { // pop esi
                set(R::Esi,cpu.pop_word());pc=0x4203D870u;break;
            }
            case 0x4203D870u: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x4203D871u;break;
            }
            case 0x4203D871u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default: unsupported("storage-release PC outside selected own body");
            }
        }
    }
};
} // namespace

void apply_runtime_math_context_storage_release_4203d838_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextComposedSourceNativeComponents& components) {
    ComposedContextStorageReleaseSource(call,cpu,fp,conditions,components).run();
}
} // namespace fc
