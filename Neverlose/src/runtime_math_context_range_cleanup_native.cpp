#include "fc/runtime_math_context_range_cleanup_native.hpp"
#include "fc/runtime_math_context_range_native.hpp"
#include <bit>

#ifndef FC_RUNTIME_MATH_CONTEXT_RANGE_CLEANUP_TRACE
#define FC_RUNTIME_MATH_CONTEXT_RANGE_CLEANUP_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

namespace fc { namespace {
using U = std::uint32_t;
using W = std::uint64_t;
using R = CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;

[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}
class ContextRangeCleanupSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    const RuntimeMathErrorContextAllocationSourceNativeComponents* const allocation_components = nullptr;
    RuntimeMathContextRangeNativeComponents range_components;
    const RuntimeMathErrorContextNativeComponents& storage_calls;

    void set(R destination,U value) { cpu.define_register(destination,value); }
    U word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("context-range-cleanup source requires an exact checked DWORD");
        U value=0;
        for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);
        return value;
    }
    void load_formal_esi() {
        const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
        const U address=saved_bp.read()+8u;
        set(R::Esi,word(address,true));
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
    void push_memory_esi(U displacement) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_esi(cpu.reg(R::Esi));
        const U sp=saved_sp.read(),address=saved_esi.read()+displacement;
        const U value=word(address,false);
        cpu.push_word_with_captured_esp(sp,value);
    }
    void lea_current_esi(U displacement) {
        const CandidateNativeDeferredWord saved_esi(cpu.reg(R::Esi));
        const U address=saved_esi.read()+displacement;
        set(R::Eax,address);
    }
    void call_range(U site) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read();
        const auto call=cpu.begin_call_with_captured_esp(site,5,sp);
        if(allocation_components) {
            apply_runtime_math_context_range_4204d775_ordinary(call,cpu,fp,conditions,*allocation_components);
            return;
        }
        apply_runtime_math_context_range_4204d775_ordinary(
            call,cpu,fp,conditions,range_components);
    }
    void call_direct(U site) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read();
        const auto call=cpu.begin_call_with_captured_esp(site,5,sp);
        if(allocation_components) {
            apply_runtime_math_context_storage_release_4203d838_ordinary(call,cpu,fp,conditions,*allocation_components);
            return;
        }
        apply_runtime_math_context_storage_release_4203d838_ordinary(
            call,cpu,fp,conditions,storage_calls);
    }
    U result_flags(U result) {
        return (result==0?ZF:0)|((result&0x80000000u)?SF:0)|
            ((std::popcount(result&0xFFu)%2==0)?PF:0);
    }
    void test_current_esi() {
        const CandidateNativeDeferredWord saved_esi(cpu.reg(R::Esi));
        const U value=saved_esi.read();
        conditions.apply({All&~AF,result_flags(value),AF});
    }
    void add_current_esp(U right) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U left=saved_sp.read(),result=left+right;
        const U flags=(W(left)+W(right)>0xFFFFFFFFULL?CF:0)|
            (((~(left^right)&(left^result)&0x80000000u)!=0)?OF:0)|
            ((left^right^result)&AF)|result_flags(result);
        set(R::Esp,result);conditions.apply({All,flags,0});
    }
public:
    ContextRangeCleanupSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathContextRangeCleanupNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),
         range_components{components.storage_calls},storage_calls(components.storage_calls) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("context-range-cleanup entry ESP differs from its issued CALL");
    }
    ContextRangeCleanupSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextAllocationSourceNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),
         allocation_components(&components),range_components{components.context_calls},storage_calls(components.context_calls) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("context-range-cleanup entry ESP differs from its issued CALL");
    }
    void run() {
        U pc=0x4204D415u;
        for(;;) {
            FC_RUNTIME_MATH_CONTEXT_RANGE_CLEANUP_TRACE(pc,cpu,fp,conditions);
            switch(pc) {
            case 0x4204D415u: { // mov edi, edi
                const CandidateNativeDeferredWord saved_edi(cpu.reg(R::Edi));
                cpu.reg(R::Edi)=saved_edi;pc=0x4204D417u;break;
            }
            case 0x4204D417u: { // push ebp
                push_register(R::Ebp);pc=0x4204D418u;break;
            }
            case 0x4204D418u: { // mov ebp, esp
                cpu.reg(R::Ebp)=cpu.reg(R::Esp);pc=0x4204D41Au;break;
            }
            case 0x4204D41Au: { // push esi
                push_register(R::Esi);pc=0x4204D41Bu;break;
            }
            case 0x4204D41Bu: { // mov esi, dword ptr [ebp + 8]
                load_formal_esi();pc=0x4204D41Eu;break;
            }
            case 0x4204D41Eu: { // test esi, esi
                test_current_esi();pc=0x4204D420u;break;
            }
            case 0x4204D420u: { // je 0x4204d4f6
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D4F6u:0x4204D426u;break;
            }
            case 0x4204D426u: { // push 7
                push_immediate(0x7u);pc=0x4204D428u;break;
            }
            case 0x4204D428u: { // push esi
                push_register(R::Esi);pc=0x4204D429u;break;
            }
            case 0x4204D429u: { // call 0x4204d775
                call_range(pc);pc=0x4204D42Eu;break;
            }
            case 0x4204D42Eu: { // lea eax, [esi + 0x1c]
                lea_current_esi(0x1Cu);pc=0x4204D431u;break;
            }
            case 0x4204D431u: { // push 7
                push_immediate(0x7u);pc=0x4204D433u;break;
            }
            case 0x4204D433u: { // push eax
                push_register(R::Eax);pc=0x4204D434u;break;
            }
            case 0x4204D434u: { // call 0x4204d775
                call_range(pc);pc=0x4204D439u;break;
            }
            case 0x4204D439u: { // lea eax, [esi + 0x38]
                lea_current_esi(0x38u);pc=0x4204D43Cu;break;
            }
            case 0x4204D43Cu: { // push 0xc
                push_immediate(0xCu);pc=0x4204D43Eu;break;
            }
            case 0x4204D43Eu: { // push eax
                push_register(R::Eax);pc=0x4204D43Fu;break;
            }
            case 0x4204D43Fu: { // call 0x4204d775
                call_range(pc);pc=0x4204D444u;break;
            }
            case 0x4204D444u: { // lea eax, [esi + 0x68]
                lea_current_esi(0x68u);pc=0x4204D447u;break;
            }
            case 0x4204D447u: { // push 0xc
                push_immediate(0xCu);pc=0x4204D449u;break;
            }
            case 0x4204D449u: { // push eax
                push_register(R::Eax);pc=0x4204D44Au;break;
            }
            case 0x4204D44Au: { // call 0x4204d775
                call_range(pc);pc=0x4204D44Fu;break;
            }
            case 0x4204D44Fu: { // lea eax, [esi + 0x98]
                lea_current_esi(0x98u);pc=0x4204D455u;break;
            }
            case 0x4204D455u: { // push 2
                push_immediate(0x2u);pc=0x4204D457u;break;
            }
            case 0x4204D457u: { // push eax
                push_register(R::Eax);pc=0x4204D458u;break;
            }
            case 0x4204D458u: { // call 0x4204d775
                call_range(pc);pc=0x4204D45Du;break;
            }
            case 0x4204D45Du: { // push dword ptr [esi + 0xa0]
                push_memory_esi(0xA0u);pc=0x4204D463u;break;
            }
            case 0x4204D463u: { // call 0x4203d838
                call_direct(pc);pc=0x4204D468u;break;
            }
            case 0x4204D468u: { // push dword ptr [esi + 0xa4]
                push_memory_esi(0xA4u);pc=0x4204D46Eu;break;
            }
            case 0x4204D46Eu: { // call 0x4203d838
                call_direct(pc);pc=0x4204D473u;break;
            }
            case 0x4204D473u: { // push dword ptr [esi + 0xa8]
                push_memory_esi(0xA8u);pc=0x4204D479u;break;
            }
            case 0x4204D479u: { // call 0x4203d838
                call_direct(pc);pc=0x4204D47Eu;break;
            }
            case 0x4204D47Eu: { // lea eax, [esi + 0xb4]
                lea_current_esi(0xB4u);pc=0x4204D484u;break;
            }
            case 0x4204D484u: { // push 7
                push_immediate(0x7u);pc=0x4204D486u;break;
            }
            case 0x4204D486u: { // push eax
                push_register(R::Eax);pc=0x4204D487u;break;
            }
            case 0x4204D487u: { // call 0x4204d775
                call_range(pc);pc=0x4204D48Cu;break;
            }
            case 0x4204D48Cu: { // lea eax, [esi + 0xd0]
                lea_current_esi(0xD0u);pc=0x4204D492u;break;
            }
            case 0x4204D492u: { // push 7
                push_immediate(0x7u);pc=0x4204D494u;break;
            }
            case 0x4204D494u: { // push eax
                push_register(R::Eax);pc=0x4204D495u;break;
            }
            case 0x4204D495u: { // call 0x4204d775
                call_range(pc);pc=0x4204D49Au;break;
            }
            case 0x4204D49Au: { // add esp, 0x44
                add_current_esp(0x44u);pc=0x4204D49Du;break;
            }
            case 0x4204D49Du: { // lea eax, [esi + 0xec]
                lea_current_esi(0xECu);pc=0x4204D4A3u;break;
            }
            case 0x4204D4A3u: { // push 0xc
                push_immediate(0xCu);pc=0x4204D4A5u;break;
            }
            case 0x4204D4A5u: { // push eax
                push_register(R::Eax);pc=0x4204D4A6u;break;
            }
            case 0x4204D4A6u: { // call 0x4204d775
                call_range(pc);pc=0x4204D4ABu;break;
            }
            case 0x4204D4ABu: { // lea eax, [esi + 0x11c]
                lea_current_esi(0x11Cu);pc=0x4204D4B1u;break;
            }
            case 0x4204D4B1u: { // push 0xc
                push_immediate(0xCu);pc=0x4204D4B3u;break;
            }
            case 0x4204D4B3u: { // push eax
                push_register(R::Eax);pc=0x4204D4B4u;break;
            }
            case 0x4204D4B4u: { // call 0x4204d775
                call_range(pc);pc=0x4204D4B9u;break;
            }
            case 0x4204D4B9u: { // lea eax, [esi + 0x14c]
                lea_current_esi(0x14Cu);pc=0x4204D4BFu;break;
            }
            case 0x4204D4BFu: { // push 2
                push_immediate(0x2u);pc=0x4204D4C1u;break;
            }
            case 0x4204D4C1u: { // push eax
                push_register(R::Eax);pc=0x4204D4C2u;break;
            }
            case 0x4204D4C2u: { // call 0x4204d775
                call_range(pc);pc=0x4204D4C7u;break;
            }
            case 0x4204D4C7u: { // push dword ptr [esi + 0x154]
                push_memory_esi(0x154u);pc=0x4204D4CDu;break;
            }
            case 0x4204D4CDu: { // call 0x4203d838
                call_direct(pc);pc=0x4204D4D2u;break;
            }
            case 0x4204D4D2u: { // push dword ptr [esi + 0x158]
                push_memory_esi(0x158u);pc=0x4204D4D8u;break;
            }
            case 0x4204D4D8u: { // call 0x4203d838
                call_direct(pc);pc=0x4204D4DDu;break;
            }
            case 0x4204D4DDu: { // push dword ptr [esi + 0x15c]
                push_memory_esi(0x15Cu);pc=0x4204D4E3u;break;
            }
            case 0x4204D4E3u: { // call 0x4203d838
                call_direct(pc);pc=0x4204D4E8u;break;
            }
            case 0x4204D4E8u: { // push dword ptr [esi + 0x160]
                push_memory_esi(0x160u);pc=0x4204D4EEu;break;
            }
            case 0x4204D4EEu: { // call 0x4203d838
                call_direct(pc);pc=0x4204D4F3u;break;
            }
            case 0x4204D4F3u: { // add esp, 0x28
                add_current_esp(0x28u);pc=0x4204D4F6u;break;
            }
            case 0x4204D4F6u: { // pop esi
                set(R::Esi,cpu.pop_word());pc=0x4204D4F7u;break;
            }
            case 0x4204D4F7u: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x4204D4F8u;break;
            }
            case 0x4204D4F8u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default:
                unsupported("context-range-cleanup source reached an unselected row");
            }
        }
    }
};
} // namespace

void apply_runtime_math_context_range_cleanup_4204d415_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathContextRangeCleanupNativeComponents& components) {
    ContextRangeCleanupSource(call,cpu,fp,conditions,components).run();
}

void apply_runtime_math_context_range_cleanup_4204d415_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathErrorContextAllocationSourceNativeComponents& components) {
    ContextRangeCleanupSource(call,cpu,fp,conditions,components).run();
}
} // namespace fc
