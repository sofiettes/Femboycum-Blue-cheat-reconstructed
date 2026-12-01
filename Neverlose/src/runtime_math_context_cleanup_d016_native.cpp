#include "fc/runtime_math_context_cleanup_d016_native.hpp"
#include <bit>

#ifndef FC_RUNTIME_MATH_CONTEXT_CLEANUP_D016_TRACE
#define FC_RUNTIME_MATH_CONTEXT_CLEANUP_D016_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

namespace fc { namespace {
using U = std::uint32_t;
using R = CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;

[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}
class ContextCleanupD016Source {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    const RuntimeMathErrorContextAllocationSourceNativeComponents* const allocation_components = nullptr;
    const RuntimeMathErrorContextNativeComponents* const storage_calls;
    RuntimeMathContextCleanupD016NativeUnresolvedCallBindings* const unresolved;

    void set(R destination,U value) { cpu.define_register(destination,value); }
    U word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("context-cleanup-d016 source requires an exact checked DWORD");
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
        unresolved->unresolved_direct_call(RuntimeMathContextCleanupD016NativeEvidenceCallee::Direct4203d838,joint.context());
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
    ContextCleanupD016Source(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathContextCleanupD016NativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),storage_calls(&components.storage_calls),unresolved(nullptr) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("context-cleanup-d016 entry ESP differs from its issued CALL");
    }
    ContextCleanupD016Source(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        RuntimeMathContextCleanupD016NativeUnresolvedCallBindings& bindings)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),storage_calls(nullptr),unresolved(&bindings) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("context-cleanup-d016 entry ESP differs from its issued CALL");
    }
    ContextCleanupD016Source(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextAllocationSourceNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),allocation_components(&components),storage_calls(&components.context_calls),unresolved(nullptr) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("context-cleanup-d016 entry ESP differs from its issued CALL");
    }
    void run() {
        U pc=0x4204D016u;
        for(;;) {
            FC_RUNTIME_MATH_CONTEXT_CLEANUP_D016_TRACE(pc,cpu,fp,conditions);
            switch(pc) {
            case 0x4204D016u: { // mov edi, edi
                const CandidateNativeDeferredWord saved_edi(cpu.reg(R::Edi));
                cpu.reg(R::Edi)=saved_edi;pc=0x4204D018u;break;
            }
            case 0x4204D018u: { // push ebp
                push_register(R::Ebp);pc=0x4204D019u;break;
            }
            case 0x4204D019u: { // mov ebp, esp
                cpu.reg(R::Ebp)=cpu.reg(R::Esp);pc=0x4204D01Bu;break;
            }
            case 0x4204D01Bu: { // push esi
                push_register(R::Esi);pc=0x4204D01Cu;break;
            }
            case 0x4204D01Cu: { // mov esi, dword ptr [ebp + 8]
                load(R::Esi,R::Ebp,8,true);pc=0x4204D01Fu;break;
            }
            case 0x4204D01Fu: { // test esi, esi
                test_current_esi();pc=0x4204D021u;break;
            }
            case 0x4204D021u: { // je 0x4204d111
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D111u:0x4204D027u;break;
            }
            case 0x4204D027u: { // mov eax, dword ptr [esi + 0xc]
                load(R::Eax,R::Esi,0xCu,false);pc=0x4204D02Au;break;
            }
            case 0x4204D02Au: { // cmp eax, dword ptr [0x424ae04c]
                compare_current_eax(0x424AE04Cu);pc=0x4204D030u;break;
            }
            case 0x4204D030u: { // je 0x4204d039
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D039u:0x4204D032u;break;
            }
            case 0x4204D032u: { // push eax
                push_register(R::Eax);pc=0x4204D033u;break;
            }
            case 0x4204D033u: { // call 0x4203d838
                call_lower(pc);pc=0x4204D038u;break;
            }
            case 0x4204D038u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D039u;break;
            }
            case 0x4204D039u: { // mov eax, dword ptr [esi + 0x10]
                load(R::Eax,R::Esi,0x10u,false);pc=0x4204D03Cu;break;
            }
            case 0x4204D03Cu: { // cmp eax, dword ptr [0x424ae050]
                compare_current_eax(0x424AE050u);pc=0x4204D042u;break;
            }
            case 0x4204D042u: { // je 0x4204d04b
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D04Bu:0x4204D044u;break;
            }
            case 0x4204D044u: { // push eax
                push_register(R::Eax);pc=0x4204D045u;break;
            }
            case 0x4204D045u: { // call 0x4203d838
                call_lower(pc);pc=0x4204D04Au;break;
            }
            case 0x4204D04Au: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D04Bu;break;
            }
            case 0x4204D04Bu: { // mov eax, dword ptr [esi + 0x14]
                load(R::Eax,R::Esi,0x14u,false);pc=0x4204D04Eu;break;
            }
            case 0x4204D04Eu: { // cmp eax, dword ptr [0x424ae054]
                compare_current_eax(0x424AE054u);pc=0x4204D054u;break;
            }
            case 0x4204D054u: { // je 0x4204d05d
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D05Du:0x4204D056u;break;
            }
            case 0x4204D056u: { // push eax
                push_register(R::Eax);pc=0x4204D057u;break;
            }
            case 0x4204D057u: { // call 0x4203d838
                call_lower(pc);pc=0x4204D05Cu;break;
            }
            case 0x4204D05Cu: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D05Du;break;
            }
            case 0x4204D05Du: { // mov eax, dword ptr [esi + 0x18]
                load(R::Eax,R::Esi,0x18u,false);pc=0x4204D060u;break;
            }
            case 0x4204D060u: { // cmp eax, dword ptr [0x424ae058]
                compare_current_eax(0x424AE058u);pc=0x4204D066u;break;
            }
            case 0x4204D066u: { // je 0x4204d06f
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D06Fu:0x4204D068u;break;
            }
            case 0x4204D068u: { // push eax
                push_register(R::Eax);pc=0x4204D069u;break;
            }
            case 0x4204D069u: { // call 0x4203d838
                call_lower(pc);pc=0x4204D06Eu;break;
            }
            case 0x4204D06Eu: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D06Fu;break;
            }
            case 0x4204D06Fu: { // mov eax, dword ptr [esi + 0x1c]
                load(R::Eax,R::Esi,0x1Cu,false);pc=0x4204D072u;break;
            }
            case 0x4204D072u: { // cmp eax, dword ptr [0x424ae05c]
                compare_current_eax(0x424AE05Cu);pc=0x4204D078u;break;
            }
            case 0x4204D078u: { // je 0x4204d081
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D081u:0x4204D07Au;break;
            }
            case 0x4204D07Au: { // push eax
                push_register(R::Eax);pc=0x4204D07Bu;break;
            }
            case 0x4204D07Bu: { // call 0x4203d838
                call_lower(pc);pc=0x4204D080u;break;
            }
            case 0x4204D080u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D081u;break;
            }
            case 0x4204D081u: { // mov eax, dword ptr [esi + 0x20]
                load(R::Eax,R::Esi,0x20u,false);pc=0x4204D084u;break;
            }
            case 0x4204D084u: { // cmp eax, dword ptr [0x424ae060]
                compare_current_eax(0x424AE060u);pc=0x4204D08Au;break;
            }
            case 0x4204D08Au: { // je 0x4204d093
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D093u:0x4204D08Cu;break;
            }
            case 0x4204D08Cu: { // push eax
                push_register(R::Eax);pc=0x4204D08Du;break;
            }
            case 0x4204D08Du: { // call 0x4203d838
                call_lower(pc);pc=0x4204D092u;break;
            }
            case 0x4204D092u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D093u;break;
            }
            case 0x4204D093u: { // mov eax, dword ptr [esi + 0x24]
                load(R::Eax,R::Esi,0x24u,false);pc=0x4204D096u;break;
            }
            case 0x4204D096u: { // cmp eax, dword ptr [0x424ae064]
                compare_current_eax(0x424AE064u);pc=0x4204D09Cu;break;
            }
            case 0x4204D09Cu: { // je 0x4204d0a5
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D0A5u:0x4204D09Eu;break;
            }
            case 0x4204D09Eu: { // push eax
                push_register(R::Eax);pc=0x4204D09Fu;break;
            }
            case 0x4204D09Fu: { // call 0x4203d838
                call_lower(pc);pc=0x4204D0A4u;break;
            }
            case 0x4204D0A4u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D0A5u;break;
            }
            case 0x4204D0A5u: { // mov eax, dword ptr [esi + 0x38]
                load(R::Eax,R::Esi,0x38u,false);pc=0x4204D0A8u;break;
            }
            case 0x4204D0A8u: { // cmp eax, dword ptr [0x424ae078]
                compare_current_eax(0x424AE078u);pc=0x4204D0AEu;break;
            }
            case 0x4204D0AEu: { // je 0x4204d0b7
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D0B7u:0x4204D0B0u;break;
            }
            case 0x4204D0B0u: { // push eax
                push_register(R::Eax);pc=0x4204D0B1u;break;
            }
            case 0x4204D0B1u: { // call 0x4203d838
                call_lower(pc);pc=0x4204D0B6u;break;
            }
            case 0x4204D0B6u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D0B7u;break;
            }
            case 0x4204D0B7u: { // mov eax, dword ptr [esi + 0x3c]
                load(R::Eax,R::Esi,0x3Cu,false);pc=0x4204D0BAu;break;
            }
            case 0x4204D0BAu: { // cmp eax, dword ptr [0x424ae07c]
                compare_current_eax(0x424AE07Cu);pc=0x4204D0C0u;break;
            }
            case 0x4204D0C0u: { // je 0x4204d0c9
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D0C9u:0x4204D0C2u;break;
            }
            case 0x4204D0C2u: { // push eax
                push_register(R::Eax);pc=0x4204D0C3u;break;
            }
            case 0x4204D0C3u: { // call 0x4203d838
                call_lower(pc);pc=0x4204D0C8u;break;
            }
            case 0x4204D0C8u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D0C9u;break;
            }
            case 0x4204D0C9u: { // mov eax, dword ptr [esi + 0x40]
                load(R::Eax,R::Esi,0x40u,false);pc=0x4204D0CCu;break;
            }
            case 0x4204D0CCu: { // cmp eax, dword ptr [0x424ae080]
                compare_current_eax(0x424AE080u);pc=0x4204D0D2u;break;
            }
            case 0x4204D0D2u: { // je 0x4204d0db
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D0DBu:0x4204D0D4u;break;
            }
            case 0x4204D0D4u: { // push eax
                push_register(R::Eax);pc=0x4204D0D5u;break;
            }
            case 0x4204D0D5u: { // call 0x4203d838
                call_lower(pc);pc=0x4204D0DAu;break;
            }
            case 0x4204D0DAu: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D0DBu;break;
            }
            case 0x4204D0DBu: { // mov eax, dword ptr [esi + 0x44]
                load(R::Eax,R::Esi,0x44u,false);pc=0x4204D0DEu;break;
            }
            case 0x4204D0DEu: { // cmp eax, dword ptr [0x424ae084]
                compare_current_eax(0x424AE084u);pc=0x4204D0E4u;break;
            }
            case 0x4204D0E4u: { // je 0x4204d0ed
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D0EDu:0x4204D0E6u;break;
            }
            case 0x4204D0E6u: { // push eax
                push_register(R::Eax);pc=0x4204D0E7u;break;
            }
            case 0x4204D0E7u: { // call 0x4203d838
                call_lower(pc);pc=0x4204D0ECu;break;
            }
            case 0x4204D0ECu: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D0EDu;break;
            }
            case 0x4204D0EDu: { // mov eax, dword ptr [esi + 0x48]
                load(R::Eax,R::Esi,0x48u,false);pc=0x4204D0F0u;break;
            }
            case 0x4204D0F0u: { // cmp eax, dword ptr [0x424ae088]
                compare_current_eax(0x424AE088u);pc=0x4204D0F6u;break;
            }
            case 0x4204D0F6u: { // je 0x4204d0ff
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D0FFu:0x4204D0F8u;break;
            }
            case 0x4204D0F8u: { // push eax
                push_register(R::Eax);pc=0x4204D0F9u;break;
            }
            case 0x4204D0F9u: { // call 0x4203d838
                call_lower(pc);pc=0x4204D0FEu;break;
            }
            case 0x4204D0FEu: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D0FFu;break;
            }
            case 0x4204D0FFu: { // mov eax, dword ptr [esi + 0x4c]
                load(R::Eax,R::Esi,0x4Cu,false);pc=0x4204D102u;break;
            }
            case 0x4204D102u: { // cmp eax, dword ptr [0x424ae08c]
                compare_current_eax(0x424AE08Cu);pc=0x4204D108u;break;
            }
            case 0x4204D108u: { // je 0x4204d111
                pc=(conditions.read(ZF)&ZF)!=0?0x4204D111u:0x4204D10Au;break;
            }
            case 0x4204D10Au: { // push eax
                push_register(R::Eax);pc=0x4204D10Bu;break;
            }
            case 0x4204D10Bu: { // call 0x4203d838
                call_lower(pc);pc=0x4204D110u;break;
            }
            case 0x4204D110u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D111u;break;
            }
            case 0x4204D111u: { // pop esi
                set(R::Esi,cpu.pop_word());pc=0x4204D112u;break;
            }
            case 0x4204D112u: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x4204D113u;break;
            }
            case 0x4204D113u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default:
                unsupported("context-cleanup-d016 source reached an unselected row");
            }
        }
    }
};
} // namespace

void apply_runtime_math_context_cleanup_4204d016_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathContextCleanupD016NativeComponents& components) {
    ContextCleanupD016Source(call,cpu,fp,conditions,components).run();
}

void apply_runtime_math_context_cleanup_4204d016_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathContextCleanupD016NativeUnresolvedCallBindings& bindings) {
    ContextCleanupD016Source(call,cpu,fp,conditions,bindings).run();
}

void apply_runtime_math_context_cleanup_4204d016_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathErrorContextAllocationSourceNativeComponents& components) {
    ContextCleanupD016Source(call,cpu,fp,conditions,components).run();
}
} // namespace fc
