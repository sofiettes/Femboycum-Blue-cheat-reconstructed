#include "fc/runtime_math_context_cleanup_native.hpp"
#include <bit>

#ifndef FC_RUNTIME_MATH_CONTEXT_CLEANUP_TRACE
#define FC_RUNTIME_MATH_CONTEXT_CLEANUP_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

namespace fc { namespace {
using U = std::uint32_t;
using R = CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;

[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}
class ContextCleanupSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    const RuntimeMathErrorContextAllocationSourceNativeComponents* const allocation_components = nullptr;
    const RuntimeMathErrorContextNativeComponents* const storage_calls;
    RuntimeMathContextCleanupNativeUnresolvedCallBindings* const unresolved;

    void set(R destination,U value) { cpu.define_register(destination,value); }
    U word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("context-cleanup source requires an exact checked DWORD");
        U value=0;
        for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);
        return value;
    }
    void load(R destination,R base,U displacement,bool stack) {
        const CandidateNativeDeferredWord saved_base(cpu.reg(base));
        const U address=saved_base.read()+displacement;
        set(destination,word(address,stack));
    }
    void push_register(R source) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_value(cpu.reg(source));
        const U sp=saved_sp.read(),value=saved_value.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void call_lower(U site) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read();
        const auto call=cpu.begin_call_with_captured_esp(site,5,sp);
        if(allocation_components) {
            apply_runtime_math_context_storage_release_4203d838_ordinary(
                call,cpu,fp,conditions,*allocation_components);
            return;
        }
        if(storage_calls) {
            apply_runtime_math_context_storage_release_4203d838_ordinary(
                call,cpu,fp,conditions,*storage_calls);
            return;
        }
        CandidateNativeOpaqueFpCall joint(call,cpu,fp,conditions);
        unresolved->unresolved_direct_call(RuntimeMathContextCleanupNativeEvidenceCallee::Direct4203d838,joint.context());
        joint.complete();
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
    void compare_current_eax(U address) {
        const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
        const U left=saved_eax.read();
        const U right=word(address,false),result=left-right;
        const U flags=(left<right?CF:0)|
            ((((left^right)&(left^result)&0x80000000u)!=0)?OF:0)|
            ((left^right^result)&AF)|result_flags(result);
        conditions.apply({All,flags,0});
    }
public:
    ContextCleanupSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathContextCleanupNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),storage_calls(&components.storage_calls),unresolved(nullptr) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("context-cleanup entry ESP differs from its issued CALL");
    }
    ContextCleanupSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        RuntimeMathContextCleanupNativeUnresolvedCallBindings& bindings)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),storage_calls(nullptr),unresolved(&bindings) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("context-cleanup entry ESP differs from its issued CALL");
    }
    ContextCleanupSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextAllocationSourceNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),allocation_components(&components),storage_calls(&components.context_calls),unresolved(nullptr) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("context-cleanup entry ESP differs from its issued CALL");
    }
    void run() {
        U pc=0x4204D331u;
        for(;;) {
            FC_RUNTIME_MATH_CONTEXT_CLEANUP_TRACE(pc,cpu,fp,conditions);
            switch(pc) {
            case 0x4204D331u: { // mov edi, edi
                const CandidateNativeDeferredWord saved_edi(cpu.reg(R::Edi));
                cpu.reg(R::Edi)=saved_edi;pc=0x4204D333u;break;
            }
            case 0x4204D333u: { // push ebp
                push_register(R::Ebp);pc=0x4204D334u;break;
            }
            case 0x4204D334u: { // mov ebp, esp
                cpu.reg(R::Ebp)=cpu.reg(R::Esp);pc=0x4204D336u;break;
            }
            case 0x4204D336u: { // push esi
                push_register(R::Esi);pc=0x4204D337u;break;
            }
            case 0x4204D337u: { // mov esi, dword ptr [ebp + 8]
                load(R::Esi,R::Ebp,8,true);pc=0x4204D33Au;break;
            }
            case 0x4204D33Au: { // test esi, esi
                test_current_esi();pc=0x4204D33Cu;break;
            }
            case 0x4204D33Cu: { // je 0x4204d397
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D397u:0x4204D33Eu;break;
            }
            case 0x4204D33Eu: { // mov eax, dword ptr [esi]
                load(R::Eax,R::Esi,0x0u,false);pc=0x4204D340u;break;
            }
            case 0x4204D340u: { // cmp eax, dword ptr [0x424ae040]
                compare_current_eax(0x424AE040u);pc=0x4204D346u;break;
            }
            case 0x4204D346u: { // je 0x4204d34f
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D34Fu:0x4204D348u;break;
            }
            case 0x4204D348u: { // push eax
                push_register(R::Eax);pc=0x4204D349u;break;
            }
            case 0x4204D349u: { // call 0x4203d838
                call_lower(pc);pc=0x4204D34Eu;break;
            }
            case 0x4204D34Eu: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D34Fu;break;
            }
            case 0x4204D34Fu: { // mov eax, dword ptr [esi + 4]
                load(R::Eax,R::Esi,0x4u,false);pc=0x4204D352u;break;
            }
            case 0x4204D352u: { // cmp eax, dword ptr [0x424ae044]
                compare_current_eax(0x424AE044u);pc=0x4204D358u;break;
            }
            case 0x4204D358u: { // je 0x4204d361
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D361u:0x4204D35Au;break;
            }
            case 0x4204D35Au: { // push eax
                push_register(R::Eax);pc=0x4204D35Bu;break;
            }
            case 0x4204D35Bu: { // call 0x4203d838
                call_lower(pc);pc=0x4204D360u;break;
            }
            case 0x4204D360u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D361u;break;
            }
            case 0x4204D361u: { // mov eax, dword ptr [esi + 8]
                load(R::Eax,R::Esi,0x8u,false);pc=0x4204D364u;break;
            }
            case 0x4204D364u: { // cmp eax, dword ptr [0x424ae048]
                compare_current_eax(0x424AE048u);pc=0x4204D36Au;break;
            }
            case 0x4204D36Au: { // je 0x4204d373
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D373u:0x4204D36Cu;break;
            }
            case 0x4204D36Cu: { // push eax
                push_register(R::Eax);pc=0x4204D36Du;break;
            }
            case 0x4204D36Du: { // call 0x4203d838
                call_lower(pc);pc=0x4204D372u;break;
            }
            case 0x4204D372u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D373u;break;
            }
            case 0x4204D373u: { // mov eax, dword ptr [esi + 0x30]
                load(R::Eax,R::Esi,0x30u,false);pc=0x4204D376u;break;
            }
            case 0x4204D376u: { // cmp eax, dword ptr [0x424ae070]
                compare_current_eax(0x424AE070u);pc=0x4204D37Cu;break;
            }
            case 0x4204D37Cu: { // je 0x4204d385
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D385u:0x4204D37Eu;break;
            }
            case 0x4204D37Eu: { // push eax
                push_register(R::Eax);pc=0x4204D37Fu;break;
            }
            case 0x4204D37Fu: { // call 0x4203d838
                call_lower(pc);pc=0x4204D384u;break;
            }
            case 0x4204D384u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D385u;break;
            }
            case 0x4204D385u: { // mov eax, dword ptr [esi + 0x34]
                load(R::Eax,R::Esi,0x34u,false);pc=0x4204D388u;break;
            }
            case 0x4204D388u: { // cmp eax, dword ptr [0x424ae074]
                compare_current_eax(0x424AE074u);pc=0x4204D38Eu;break;
            }
            case 0x4204D38Eu: { // je 0x4204d397
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D397u:0x4204D390u;break;
            }
            case 0x4204D390u: { // push eax
                push_register(R::Eax);pc=0x4204D391u;break;
            }
            case 0x4204D391u: { // call 0x4203d838
                call_lower(pc);pc=0x4204D396u;break;
            }
            case 0x4204D396u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D397u;break;
            }
            case 0x4204D397u: { // pop esi
                set(R::Esi,cpu.pop_word());pc=0x4204D398u;break;
            }
            case 0x4204D398u: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x4204D399u;break;
            }
            case 0x4204D399u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default:
                unsupported("context-cleanup source reached an unselected row");
            }
        }
    }
};
} // namespace

void apply_runtime_math_context_cleanup_4204d331_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathContextCleanupNativeComponents& components) {
    ContextCleanupSource(call,cpu,fp,conditions,components).run();
}

void apply_runtime_math_context_cleanup_4204d331_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathContextCleanupNativeUnresolvedCallBindings& bindings) {
    ContextCleanupSource(call,cpu,fp,conditions,bindings).run();
}

void apply_runtime_math_context_cleanup_4204d331_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathErrorContextAllocationSourceNativeComponents& components) {
    ContextCleanupSource(call,cpu,fp,conditions,components).run();
}
} // namespace fc
