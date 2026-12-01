#include "fc/runtime_math_context_range_native.hpp"
#include <bit>

#ifndef FC_RUNTIME_MATH_CONTEXT_RANGE_TRACE
#define FC_RUNTIME_MATH_CONTEXT_RANGE_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

namespace fc { namespace {
using U = std::uint32_t;
using R = CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;

[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}

class ContextRangeSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    const RuntimeMathErrorContextAllocationSourceNativeComponents* const allocation_components = nullptr;
    const RuntimeMathErrorContextNativeComponents* const storage_calls;
    RuntimeMathContextRangeNativeUnresolvedCallBindings* const unresolved;

    void set(R destination,U value) { cpu.define_register(destination,value); }
    U word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("context-range source requires an exact checked DWORD");
        U value=0;
        for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);
        return value;
    }
    void load(R destination,R base,U displacement) {
        const CandidateNativeDeferredWord saved_base(cpu.reg(base));
        const U address=saved_base.read()+displacement;
        set(destination,word(address,true));
    }
    void push_register(R source) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_value(cpu.reg(source));
        const U sp=saved_sp.read(),value=saved_value.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void push_current_pointee() {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_esi(cpu.reg(R::Esi));
        const U sp=saved_sp.read(),address=saved_esi.read();
        const U value=word(address,false);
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
        unresolved->unresolved_direct_call(RuntimeMathContextRangeNativeEvidenceCallee::Direct4203d838,joint.context());
        joint.complete();
    }
    U result_flags(U result) {
        return (result==0?ZF:0)|((result&0x80000000u)?SF:0)|
            ((std::popcount(result&0xFFu)%2==0)?PF:0);
    }
    void add_current_esi() {
        const CandidateNativeDeferredWord saved_esi(cpu.reg(R::Esi));
        const U left=saved_esi.read(),right=4,result=left+right;
        const U flags=(left>0xFFFFFFFBu?CF:0)|
            (((~(left^right)&(left^result)&0x80000000u)!=0)?OF:0)|
            ((left^right^result)&AF)|result_flags(result);
        set(R::Esi,result);conditions.apply({All,flags,0});
    }
    void compare_current() {
        const CandidateNativeDeferredWord saved_esi(cpu.reg(R::Esi)),saved_edi(cpu.reg(R::Edi));
        const U left=saved_esi.read(),right=saved_edi.read(),result=left-right;
        const U flags=(left<right?CF:0)|
            ((((left^right)&(left^result)&0x80000000u)!=0)?OF:0)|
            ((left^right^result)&AF)|result_flags(result);
        conditions.apply({All,flags,0});
    }
public:
    ContextRangeSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathContextRangeNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),storage_calls(&components.storage_calls),unresolved(nullptr) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("context-range entry ESP differs from its issued CALL");
    }
    ContextRangeSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        RuntimeMathContextRangeNativeUnresolvedCallBindings& bindings)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),storage_calls(nullptr),unresolved(&bindings) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("context-range entry ESP differs from its issued CALL");
    }
    ContextRangeSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextAllocationSourceNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),allocation_components(&components),storage_calls(&components.context_calls),unresolved(nullptr) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("context-range entry ESP differs from its issued CALL");
    }
    void run() {
        U pc=0x4204D775u;
        for(;;) {
            FC_RUNTIME_MATH_CONTEXT_RANGE_TRACE(pc,cpu,fp,conditions);
            switch(pc) {
            case 0x4204D775u: { // mov edi, edi
                const CandidateNativeDeferredWord saved_edi(cpu.reg(R::Edi));
                cpu.reg(R::Edi)=saved_edi;pc=0x4204D777u;break;
            }
            case 0x4204D777u: { // push ebp
                push_register(R::Ebp);pc=0x4204D778u;break;
            }
            case 0x4204D778u: { // mov ebp, esp
                cpu.reg(R::Ebp)=cpu.reg(R::Esp);pc=0x4204D77Au;break;
            }
            case 0x4204D77Au: { // mov eax, dword ptr [ebp + 0xc]
                load(R::Eax,R::Ebp,0xCu);pc=0x4204D77Du;break;
            }
            case 0x4204D77Du: { // push esi
                push_register(R::Esi);pc=0x4204D77Eu;break;
            }
            case 0x4204D77Eu: { // mov esi, dword ptr [ebp + 8]
                load(R::Esi,R::Ebp,8);pc=0x4204D781u;break;
            }
            case 0x4204D781u: { // push edi
                push_register(R::Edi);pc=0x4204D782u;break;
            }
            case 0x4204D782u: { // lea edi, [esi + eax*4]
                const CandidateNativeDeferredWord saved_esi(cpu.reg(R::Esi)),saved_eax(cpu.reg(R::Eax));
                const U base=saved_esi.read(),index=saved_eax.read();
                set(R::Edi,base+index*4u);pc=0x4204D785u;break;
            }
            case 0x4204D785u: { // jmp 0x4204d792
                pc=0x4204D792u;break;
            }
            case 0x4204D787u: { // push dword ptr [esi]
                push_current_pointee();pc=0x4204D789u;break;
            }
            case 0x4204D789u: { // call 0x4203d838
                call_lower(pc);pc=0x4204D78Eu;break;
            }
            case 0x4204D78Eu: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4204D78Fu;break;
            }
            case 0x4204D78Fu: { // add esi, 4
                add_current_esi();pc=0x4204D792u;break;
            }
            case 0x4204D792u: { // cmp esi, edi
                compare_current();pc=0x4204D794u;break;
            }
            case 0x4204D794u: { // jne 0x4204d787
                pc=(conditions.read(ZF)&ZF)==0?0x4204D787u:0x4204D796u;break;
            }
            case 0x4204D796u: { // pop edi
                set(R::Edi,cpu.pop_word());pc=0x4204D797u;break;
            }
            case 0x4204D797u: { // pop esi
                set(R::Esi,cpu.pop_word());pc=0x4204D798u;break;
            }
            case 0x4204D798u: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x4204D799u;break;
            }
            case 0x4204D799u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default:
                unsupported("context-range source reached an unselected row");
            }
        }
    }
};
} // namespace

void apply_runtime_math_context_range_4204d775_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathContextRangeNativeComponents& components) {
    ContextRangeSource(call,cpu,fp,conditions,components).run();
}

void apply_runtime_math_context_range_4204d775_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathContextRangeNativeUnresolvedCallBindings& bindings) {
    ContextRangeSource(call,cpu,fp,conditions,bindings).run();
}

void apply_runtime_math_context_range_4204d775_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathErrorContextAllocationSourceNativeComponents& components) {
    ContextRangeSource(call,cpu,fp,conditions,components).run();
}
} // namespace fc
