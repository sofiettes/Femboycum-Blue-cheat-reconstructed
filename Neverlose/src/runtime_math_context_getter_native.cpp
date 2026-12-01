#include "fc/runtime_math_context_getter_native.hpp"
// FC_GETTER_FIELDS_SOURCE_INCLUDE_BEGIN
#include "fc/runtime_math_context_fields_native.hpp"
// FC_GETTER_FIELDS_SOURCE_INCLUDE_END
#include "fc/runtime_math_context_storage_release_native.hpp"
#include "fc/runtime_math_context_allocation_native.hpp"
#include <bit>

#ifndef FC_RUNTIME_MATH_CONTEXT_GETTER_TRACE
#define FC_RUNTIME_MATH_CONTEXT_GETTER_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

namespace fc {
void resolve_runtime_math_context_4203dc15_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    const RuntimeMathErrorContextNativeComponents&);
} // namespace fc
namespace fc { namespace {
using U=std::uint32_t;
using W=std::uint64_t;
using R=CandidateNativeRegister;
using Direct=RuntimeMathContextGetterNativeEvidenceCallee;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;

[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}

class ContextGetterCallerSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    RuntimeMathContextGetterNativeUnresolvedCallBindings& unresolved;
    // FC_GETTER_FIELDS_SOURCE_MODE_FIELD_BEGIN
    RuntimeMathContextGetterSourceNativeComponents* fields_components = nullptr;
    const RuntimeMathErrorContextAllocationSourceNativeComponents* const allocation_components = nullptr;
    const RuntimeMathErrorContextNativeComponents* runtime_components = nullptr;
    // FC_GETTER_FIELDS_SOURCE_MODE_FIELD_END

    U g(R reg) { return cpu.reg(reg).read(); }
    void set(R reg,U value) { cpu.define_register(reg,value); }
    void copy(R destination,R source) { cpu.reg(destination)=cpu.reg(source); }
    U data_word(U captured_address) {
        const auto bytes=cpu.storage().read_bytes(captured_address,4);
        if(bytes.size()!=4)
            unsupported("context-getter caller requires an actual DWORD data operand");
        U result=0;
        for(U i=0;i<4;++i) result|=U(bytes[i])<<(8*i);
        return result;
    }
    void logical(U result) {
        conditions.apply({All&~AF,(result==0?ZF:0)|
            ((result&0x80000000u)?SF:0)|
            ((std::popcount(result&0xFFu)%2==0)?PF:0),AF});
    }
    void arithmetic(U left,U right,U result,bool addition) {
        const bool carry=addition?W(left)+right>0xFFFFFFFFULL:left<right;
        const bool overflow=addition?((~(left^right)&(left^result)&0x80000000u)!=0):
            (((left^right)&(left^result)&0x80000000u)!=0);
        const U flags=(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|
            ((result&0x80000000u)?SF:0)|((left^right^result)&AF)|
            ((std::popcount(result&0xFFu)%2==0)?PF:0);
        conditions.apply({All,flags,0});
    }
    void push_register(R source) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),
            saved_value(cpu.reg(source));
        const U sp=saved_sp.read(),value=saved_value.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void push_immediate(U value) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void push_data(U captured_address) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read(),value=data_word(captured_address);
        cpu.push_word_with_captured_esp(sp,value);
    }
    void call_direct(U site,Direct evidence_callee) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read();
        const auto call=cpu.begin_call_with_captured_esp(site,5,sp);
        if(allocation_components && evidence_callee==Direct::Direct42040c56) {
            allocate_runtime_math_context_42040c56_ordinary(call,cpu,fp,conditions,*allocation_components);
            return;
        }
        if(allocation_components && evidence_callee==Direct::Direct4203d838) {
            apply_runtime_math_context_storage_release_4203d838_ordinary(call,cpu,fp,conditions,*allocation_components);
            return;
        }
        if(runtime_components && evidence_callee==Direct::Direct4203d838) {
            apply_runtime_math_context_storage_release_4203d838_ordinary(
                call,cpu,fp,conditions,*runtime_components);
            return;
        }
        CandidateNativeOpaqueFpCall joint(call,cpu,fp,conditions);
        unresolved.unresolved_direct_call(evidence_callee,joint.context());
        joint.complete();
    }
    void call_indirect(U site,U captured_target_cell) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read(),target=data_word(captured_target_cell);
        const auto call=cpu.begin_call_with_captured_esp(site,6,sp);
        CandidateNativeOpaqueFpCall joint(call,cpu,fp,conditions);
        unresolved.unresolved_indirect_call(target,joint.context());
        joint.complete();
    }

    // FC_GETTER_FIELDS_SOURCE_CALL_HELPER_BEGIN
    void call_fields_or_unresolved(U site) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read();
        const auto call=cpu.begin_call_with_captured_esp(site,5,sp);
        if(runtime_components) {
            apply_runtime_math_context_fields_4203de01_ordinary(
                call,cpu,fp,conditions,runtime_components->fields_calls);
            return;
        }
        if(fields_components) {
            apply_runtime_math_context_fields_4203de01_ordinary(
                call,cpu,fp,conditions,fields_components->fields);
            return;
        }
        CandidateNativeOpaqueFpCall joint(call,cpu,fp,conditions);
        unresolved.unresolved_direct_call(Direct::Direct4203de01,joint.context());
        joint.complete();
    }
    // FC_GETTER_FIELDS_SOURCE_CALL_HELPER_END

public:
    ContextGetterCallerSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        RuntimeMathContextGetterNativeUnresolvedCallBindings& unresolved)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),unresolved(unresolved) {
        (void)cpu.primitive_context(entered);
        if(g(R::Esp)!=entered.entry_esp)
            unsupported("context-getter caller entry ESP differs from issued CALL");
    }

    // FC_GETTER_FIELDS_SOURCE_CONSTRUCTOR_BEGIN
    ContextGetterCallerSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        RuntimeMathContextGetterSourceNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),
         unresolved(components.remaining_calls),fields_components(&components) {
        (void)cpu.primitive_context(entered);
        if(g(R::Esp)!=entered.entry_esp)
            unsupported("context-getter caller entry ESP differs from issued CALL");
    }
    // FC_GETTER_FIELDS_SOURCE_CONSTRUCTOR_END

    ContextGetterCallerSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),
         unresolved(components.getter_calls),runtime_components(&components) {
        (void)cpu.primitive_context(entered);
        if(g(R::Esp)!=entered.entry_esp)
            unsupported("context-getter caller entry ESP differs from issued CALL");
    }

    ContextGetterCallerSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextAllocationSourceNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),
         unresolved(components.context_calls.getter_calls),allocation_components(&components),runtime_components(&components.context_calls) {
        (void)cpu.primitive_context(entered);
        if(g(R::Esp)!=entered.entry_esp)
            unsupported("context-getter caller entry ESP differs from issued CALL");
    }
    void run() {
        U pc=0x4203DC15u;
        for(;;) {
            FC_RUNTIME_MATH_CONTEXT_GETTER_TRACE(pc,cpu,fp,conditions);
            switch(pc) {
            case 0x4203DC15u: { // mov edi, edi
                copy(R::Edi,R::Edi);pc=0x4203DC17u;break;
            }
            case 0x4203DC17u: { // push ebx
                push_register(R::Ebx);pc=0x4203DC18u;break;
            }
            case 0x4203DC18u: { // push edi
                push_register(R::Edi);pc=0x4203DC19u;break;
            }
            case 0x4203DC19u: { // call dword ptr [0x421b8de8]
                call_indirect(pc,0x421B8DE8u);pc=0x4203DC1Fu;break;
            }
            case 0x4203DC1Fu: { // mov edi, eax
                copy(R::Edi,R::Eax);pc=0x4203DC21u;break;
            }
            case 0x4203DC21u: { // mov eax, dword ptr [0x424ae0d0]
                set(R::Eax,data_word(0x424AE0D0u));pc=0x4203DC26u;break;
            }
            case 0x4203DC26u: { // cmp eax, -1
                const U left=g(R::Eax),right=0xFFFFFFFFu,result=left-right;
                arithmetic(left,right,result,false);pc=0x4203DC29u;break;
            }
            case 0x4203DC29u: { // je 0x4203dc45
                pc=(conditions.read(ZF)&ZF)?0x4203DC45u:0x4203DC2Bu;break;
            }
            case 0x4203DC2Bu: { // push eax
                push_register(R::Eax);pc=0x4203DC2Cu;break;
            }
            case 0x4203DC2Cu: { // call 0x4203fa50
                call_direct(pc,Direct::Direct4203fa50);pc=0x4203DC31u;break;
            }
            case 0x4203DC31u: { // test eax, eax
                logical(g(R::Eax));pc=0x4203DC33u;break;
            }
            case 0x4203DC33u: { // je 0x4203dc40
                pc=(conditions.read(ZF)&ZF)?0x4203DC40u:0x4203DC35u;break;
            }
            case 0x4203DC35u: { // lea ebx, [eax + 1]
                set(R::Ebx,g(R::Eax)+1u);pc=0x4203DC38u;break;
            }
            case 0x4203DC38u: { // neg ebx
                const U right=g(R::Ebx),result=0u-right;
                set(R::Ebx,result);arithmetic(0,right,result,false);
                pc=0x4203DC3Au;break;
            }
            case 0x4203DC3Au: { // sbb ebx, ebx
                const U borrow=conditions.read(CF)&CF,result=0u-borrow;
                set(R::Ebx,result);
                conditions.apply({All,borrow?(CF|PF|AF|SF):(PF|ZF),0});
                pc=0x4203DC3Cu;break;
            }
            case 0x4203DC3Cu: { // and ebx, eax
                const CandidateNativeDeferredWord saved_left(cpu.reg(R::Ebx)),
                    saved_right(cpu.reg(R::Eax));
                const U right=saved_right.read(),result=saved_left.read_masked(right)&right;
                set(R::Ebx,result);logical(result);pc=0x4203DC3Eu;break;
            }
            case 0x4203DC3Eu: { // jmp 0x4203dcba
                pc=0x4203DCBAu;break;
            }
            case 0x4203DC40u: { // mov eax, dword ptr [0x424ae0d0]
                set(R::Eax,data_word(0x424AE0D0u));pc=0x4203DC45u;break;
            }
            case 0x4203DC45u: { // push -1
                push_immediate(0xFFFFFFFFu);pc=0x4203DC47u;break;
            }
            case 0x4203DC47u: { // push eax
                push_register(R::Eax);pc=0x4203DC48u;break;
            }
            case 0x4203DC48u: { // call 0x4203fa8f
                call_direct(pc,Direct::Direct4203fa8f);pc=0x4203DC4Du;break;
            }
            case 0x4203DC4Du: { // test eax, eax
                logical(g(R::Eax));pc=0x4203DC4Fu;break;
            }
            case 0x4203DC4Fu: { // jne 0x4203dc55
                pc=(conditions.read(ZF)&ZF)?0x4203DC51u:0x4203DC55u;break;
            }
            case 0x4203DC51u: { // xor ebx, ebx
                set(R::Ebx,0);logical(0);pc=0x4203DC53u;break;
            }
            case 0x4203DC53u: { // jmp 0x4203dcba
                pc=0x4203DCBAu;break;
            }
            case 0x4203DC55u: { // push esi
                push_register(R::Esi);pc=0x4203DC56u;break;
            }
            case 0x4203DC56u: { // push 0x364
                push_immediate(0x364u);pc=0x4203DC5Bu;break;
            }
            case 0x4203DC5Bu: { // push 1
                push_immediate(1);pc=0x4203DC5Du;break;
            }
            case 0x4203DC5Du: { // call 0x42040c56
                call_direct(pc,Direct::Direct42040c56);pc=0x4203DC62u;break;
            }
            case 0x4203DC62u: { // mov esi, eax
                copy(R::Esi,R::Eax);pc=0x4203DC64u;break;
            }
            case 0x4203DC64u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4203DC65u;break;
            }
            case 0x4203DC65u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4203DC66u;break;
            }
            case 0x4203DC66u: { // test esi, esi
                logical(g(R::Esi));pc=0x4203DC68u;break;
            }
            case 0x4203DC68u: { // jne 0x4203dc7b
                pc=(conditions.read(ZF)&ZF)?0x4203DC6Au:0x4203DC7Bu;break;
            }
            case 0x4203DC6Au: { // xor ebx, ebx
                set(R::Ebx,0);logical(0);pc=0x4203DC6Cu;break;
            }
            case 0x4203DC6Cu: { // push ebx
                push_register(R::Ebx);pc=0x4203DC6Du;break;
            }
            case 0x4203DC6Du: { // push dword ptr [0x424ae0d0]
                push_data(0x424AE0D0u);pc=0x4203DC73u;break;
            }
            case 0x4203DC73u: { // call 0x4203fa8f
                call_direct(pc,Direct::Direct4203fa8f);pc=0x4203DC78u;break;
            }
            case 0x4203DC78u: { // push ebx
                push_register(R::Ebx);pc=0x4203DC79u;break;
            }
            case 0x4203DC79u: { // jmp 0x4203dc9a
                pc=0x4203DC9Au;break;
            }
            case 0x4203DC7Bu: { // push esi
                push_register(R::Esi);pc=0x4203DC7Cu;break;
            }
            case 0x4203DC7Cu: { // push dword ptr [0x424ae0d0]
                push_data(0x424AE0D0u);pc=0x4203DC82u;break;
            }
            case 0x4203DC82u: { // call 0x4203fa8f
                call_direct(pc,Direct::Direct4203fa8f);pc=0x4203DC87u;break;
            }
            case 0x4203DC87u: { // test eax, eax
                logical(g(R::Eax));pc=0x4203DC89u;break;
            }
            case 0x4203DC89u: { // jne 0x4203dca2
                pc=(conditions.read(ZF)&ZF)?0x4203DC8Bu:0x4203DCA2u;break;
            }
            case 0x4203DC8Bu: { // xor ebx, ebx
                set(R::Ebx,0);logical(0);pc=0x4203DC8Du;break;
            }
            case 0x4203DC8Du: { // push ebx
                push_register(R::Ebx);pc=0x4203DC8Eu;break;
            }
            case 0x4203DC8Eu: { // push dword ptr [0x424ae0d0]
                push_data(0x424AE0D0u);pc=0x4203DC94u;break;
            }
            case 0x4203DC94u: { // call 0x4203fa8f
                call_direct(pc,Direct::Direct4203fa8f);pc=0x4203DC99u;break;
            }
            case 0x4203DC99u: { // push esi
                push_register(R::Esi);pc=0x4203DC9Au;break;
            }
            case 0x4203DC9Au: { // call 0x4203d838
                call_direct(pc,Direct::Direct4203d838);pc=0x4203DC9Fu;break;
            }
            case 0x4203DC9Fu: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4203DCA0u;break;
            }
            case 0x4203DCA0u: { // jmp 0x4203dcb9
                pc=0x4203DCB9u;break;
            }
            case 0x4203DCA2u: { // push 0x4252870c
                push_immediate(0x4252870Cu);pc=0x4203DCA7u;break;
            }
            case 0x4203DCA7u: { // push esi
                push_register(R::Esi);pc=0x4203DCA8u;break;
            }
            case 0x4203DCA8u: { // call 0x4203de01
                call_fields_or_unresolved(pc);pc=0x4203DCADu;break;
            }
            case 0x4203DCADu: { // push 0
                push_immediate(0);pc=0x4203DCAFu;break;
            }
            case 0x4203DCAFu: { // call 0x4203d838
                call_direct(pc,Direct::Direct4203d838);pc=0x4203DCB4u;break;
            }
            case 0x4203DCB4u: { // add esp, 0xc
                const U left=g(R::Esp),right=0xCu,result=left+right;
                set(R::Esp,result);arithmetic(left,right,result,true);
                pc=0x4203DCB7u;break;
            }
            case 0x4203DCB7u: { // mov ebx, esi
                copy(R::Ebx,R::Esi);pc=0x4203DCB9u;break;
            }
            case 0x4203DCB9u: { // pop esi
                set(R::Esi,cpu.pop_word());pc=0x4203DCBAu;break;
            }
            case 0x4203DCBAu: { // push edi
                push_register(R::Edi);pc=0x4203DCBBu;break;
            }
            case 0x4203DCBBu: { // call dword ptr [0x421b8f50]
                call_indirect(pc,0x421B8F50u);pc=0x4203DCC1u;break;
            }
            case 0x4203DCC1u: { // pop edi
                set(R::Edi,cpu.pop_word());pc=0x4203DCC2u;break;
            }
            case 0x4203DCC2u: { // mov eax, ebx
                copy(R::Eax,R::Ebx);pc=0x4203DCC4u;break;
            }
            case 0x4203DCC4u: { // pop ebx
                set(R::Ebx,cpu.pop_word());pc=0x4203DCC5u;break;
            }
            case 0x4203DCC5u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default:
                unsupported("context-getter caller reached an unselected source row");
            }
        }
    }
};
} // namespace

void resolve_runtime_math_context_4203dc15_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathContextGetterNativeUnresolvedCallBindings& bindings) {
    ContextGetterCallerSource(call,cpu,fp,conditions,bindings).run();
}
// FC_GETTER_FIELDS_SOURCE_OVERLOAD_BEGIN
void resolve_runtime_math_context_4203dc15_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathContextGetterSourceNativeComponents& components) {
    ContextGetterCallerSource(call,cpu,fp,conditions,components).run();
}
// FC_GETTER_FIELDS_SOURCE_OVERLOAD_END
void resolve_runtime_math_context_4203dc15_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathErrorContextNativeComponents& components) {
    ContextGetterCallerSource(call,cpu,fp,conditions,components).run();
}

void resolve_runtime_math_context_4203dc15_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathErrorContextAllocationSourceNativeComponents& components) {
    ContextGetterCallerSource(call,cpu,fp,conditions,components).run();
}
} // namespace fc
