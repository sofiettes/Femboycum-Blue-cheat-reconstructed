#include "fc/runtime_math_context_allocation_native.hpp"
#include "fc/runtime_math_context_allocation_mode_native.hpp"
#include "fc/runtime_math_error_slot_native.hpp"
#include <array>
#include <bit>

#ifndef FC_RUNTIME_MATH_CONTEXT_ALLOCATION_TRACE
#define FC_RUNTIME_MATH_CONTEXT_ALLOCATION_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

namespace fc { namespace {
using U=std::uint32_t;
using W=std::uint64_t;
using R=CandidateNativeRegister;
using Direct=RuntimeMathContextAllocationNativeEvidenceCallee;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}
class ContextAllocationSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    const RuntimeMathErrorContextAllocationSourceNativeComponents& components;
    void set(R destination,U value) { cpu.define_register(destination,value); }
    U status(U result) {
        return (result==0?ZF:0)|((result&0x80000000u)?SF:0)|
            ((std::popcount(result&0xFFu)%2==0)?PF:0);
    }
    U word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("context allocation requires an exact checked DWORD");
        U value=0;
        for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);
        return value;
    }
    void logical(U value) { conditions.apply({All&~AF,status(value),AF}); }
    void push_register(R source) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_value(cpu.reg(source));
        const U sp=saved_sp.read(),value=saved_value.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void push_literal(U value) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        cpu.push_word_with_captured_esp(saved_sp.read(),value);
    }
    void push_global() {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read(),value=word(0x425288C8u,false);
        cpu.push_word_with_captured_esp(sp,value);
    }
    void call_mode(U site) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const auto call=cpu.begin_call_with_captured_esp(site,5,saved_sp.read());
        query_runtime_math_allocation_mode_4204c914_ordinary(call,cpu,fp,conditions);
    }
    void call_slot(U site) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const auto call=cpu.begin_call_with_captured_esp(site,5,saved_sp.read());
        resolve_runtime_math_error_slot_42026fb4_ordinary(call,cpu,fp,conditions,components);
    }
    void call_handler(U site) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const auto call=cpu.begin_call_with_captured_esp(site,5,saved_sp.read());
        CandidateNativeOpaqueFpCall joint(call,cpu,fp,conditions);
        components.allocation_calls.unresolved_direct_call(Direct::Direct42025f67,joint.context());
        joint.complete();
    }
    void call_indirect(U site) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read(),target=word(0x421B8E78u,false);
        const auto call=cpu.begin_call_with_captured_esp(site,6,sp);
        CandidateNativeOpaqueFpCall joint(call,cpu,fp,conditions);
        components.allocation_calls.unresolved_indirect_call(target,joint.context());
        joint.complete();
    }
    void divide() {
        const CandidateNativeDeferredWord saved_high(cpu.reg(R::Edx)),saved_low(cpu.reg(R::Eax)),saved_divisor(cpu.reg(R::Esi));
        const U high=saved_high.read(),low=saved_low.read(),divisor=saved_divisor.read();
        const W dividend=(W(high)<<32)|low;
        if(divisor==0 || dividend/divisor>0xFFFFFFFFULL)
            unsupported("context allocation DIV leaves the selected ordinary path through #DE");
        const U quotient=static_cast<U>(dividend/divisor),remainder=static_cast<U>(dividend%divisor);
        set(R::Eax,quotient);set(R::Edx,remainder);conditions.apply({0,0,All});
    }
    void compare_count() {
        const CandidateNativeDeferredWord saved_left(cpu.reg(R::Eax)),saved_bp(cpu.reg(R::Ebp));
        const U left=saved_left.read(),address=saved_bp.read()+0xCu;
        const U right=word(address,true),result=left-right;
        const U flags=status(result)|(left<right?CF:0)|
            ((((left^right)&(left^result)&0x80000000u)!=0)?OF:0)|((left^right^result)&AF);
        conditions.apply({All,flags,0});
    }
    void multiply_count() {
        const CandidateNativeDeferredWord saved_left(cpu.reg(R::Esi)),saved_bp(cpu.reg(R::Ebp));
        const U left=saved_left.read(),address=saved_bp.read()+0xCu;
        const U right=word(address,true);
        const std::int64_t product=std::int64_t(std::bit_cast<std::int32_t>(left))*
            std::int64_t(std::bit_cast<std::int32_t>(right));
        const U result=static_cast<U>(static_cast<W>(product));
        const bool overflow=product!=std::int64_t(std::bit_cast<std::int32_t>(result));
        set(R::Esi,result);conditions.apply({CF|OF,overflow?(CF|OF):0,All&~(CF|OF)});
    }
    void increment_size() {
        const CandidateNativeDeferredWord saved_esi(cpu.reg(R::Esi));
        const U left=saved_esi.read(),result=left+1u;
        const U flags=status(result)|((left==0x7FFFFFFFu)?OF:0)|((left^1u^result)&AF);
        set(R::Esi,result);conditions.apply({All&~CF,flags,0});
    }
    void store_error() {
        const CandidateNativeDeferredWord saved_address(cpu.reg(R::Eax));
        const U address=saved_address.read();
        const std::array<std::uint8_t,4> bytes{12,0,0,0};
        cpu.storage().write_bytes(address,bytes);
    }
public:
    ContextAllocationSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextAllocationSourceNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),components(components) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("context allocation entry ESP differs from its issued CALL");
    }
    void run() {
        U pc=0x42040C56u;
        for(;;) {
            FC_RUNTIME_MATH_CONTEXT_ALLOCATION_TRACE(pc,cpu,fp,conditions);
            switch(pc) {
            case 0x42040C56u: { // mov edi, edi
                const CandidateNativeDeferredWord saved_edi(cpu.reg(R::Edi));
                cpu.reg(R::Edi)=saved_edi;pc=0x42040C58u;break;
            }
            case 0x42040C58u: { // push ebp
                push_register(R::Ebp);pc=0x42040C59u;break;
            }
            case 0x42040C59u: { // mov ebp, esp
                const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
                cpu.reg(R::Ebp)=saved_sp;pc=0x42040C5Bu;break;
            }
            case 0x42040C5Bu: { // push esi
                push_register(R::Esi);pc=0x42040C5Cu;break;
            }
            case 0x42040C5Cu: { // mov esi, dword ptr [ebp + 8]
                const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
                set(R::Esi,word(saved_bp.read()+8u,true));pc=0x42040C5Fu;break;
            }
            case 0x42040C5Fu: { // test esi, esi
                const CandidateNativeDeferredWord saved_esi(cpu.reg(R::Esi));
                logical(saved_esi.read());pc=0x42040C61u;break;
            }
            case 0x42040C61u: { // je 0x42040c6f
                pc=(conditions.read(ZF)&ZF)!=0?0x42040C6Fu:0x42040C63u;break;
            }
            case 0x42040C63u: { // push -0x20
                push_literal(0xFFFFFFE0u);pc=0x42040C65u;break;
            }
            case 0x42040C65u: { // xor edx, edx
                set(R::Edx,0);logical(0);pc=0x42040C67u;break;
            }
            case 0x42040C67u: { // pop eax
                set(R::Eax,cpu.pop_word());pc=0x42040C68u;break;
            }
            case 0x42040C68u: { // div esi
                divide();pc=0x42040C6Au;break;
            }
            case 0x42040C6Au: { // cmp eax, dword ptr [ebp + 0xc]
                compare_count();pc=0x42040C6Du;break;
            }
            case 0x42040C6Du: { // jb 0x42040ca3
                pc=(conditions.read(CF)&CF)!=0?0x42040CA3u:0x42040C6Fu;break;
            }
            case 0x42040C6Fu: { // imul esi, dword ptr [ebp + 0xc]
                multiply_count();pc=0x42040C73u;break;
            }
            case 0x42040C73u: { // test esi, esi
                const CandidateNativeDeferredWord saved_esi(cpu.reg(R::Esi));
                logical(saved_esi.read());pc=0x42040C75u;break;
            }
            case 0x42040C75u: { // jne 0x42040c8e
                pc=(conditions.read(ZF)&ZF)!=0?0x42040C77u:0x42040C8Eu;break;
            }
            case 0x42040C77u: { // inc esi
                increment_size();pc=0x42040C78u;break;
            }
            case 0x42040C78u: { // jmp 0x42040c8e
                pc=0x42040C8Eu;break;
            }
            case 0x42040C7Au: { // call 0x4204c914
                call_mode(pc);pc=0x42040C7Fu;break;
            }
            case 0x42040C7Fu: { // test eax, eax
                const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
                logical(saved_eax.read());pc=0x42040C81u;break;
            }
            case 0x42040C81u: { // je 0x42040ca3
                pc=(conditions.read(ZF)&ZF)!=0?0x42040CA3u:0x42040C83u;break;
            }
            case 0x42040C83u: { // push esi
                push_register(R::Esi);pc=0x42040C84u;break;
            }
            case 0x42040C84u: { // call 0x42025f67
                call_handler(pc);pc=0x42040C89u;break;
            }
            case 0x42040C89u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x42040C8Au;break;
            }
            case 0x42040C8Au: { // test eax, eax
                const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
                logical(saved_eax.read());pc=0x42040C8Cu;break;
            }
            case 0x42040C8Cu: { // je 0x42040ca3
                pc=(conditions.read(ZF)&ZF)!=0?0x42040CA3u:0x42040C8Eu;break;
            }
            case 0x42040C8Eu: { // push esi
                push_register(R::Esi);pc=0x42040C8Fu;break;
            }
            case 0x42040C8Fu: { // push 8
                push_literal(8);pc=0x42040C91u;break;
            }
            case 0x42040C91u: { // push dword ptr [0x425288c8]
                push_global();pc=0x42040C97u;break;
            }
            case 0x42040C97u: { // call dword ptr [0x421b8e78]
                call_indirect(pc);pc=0x42040C9Du;break;
            }
            case 0x42040C9Du: { // test eax, eax
                const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
                logical(saved_eax.read());pc=0x42040C9Fu;break;
            }
            case 0x42040C9Fu: { // je 0x42040c7a
                pc=(conditions.read(ZF)&ZF)!=0?0x42040C7Au:0x42040CA1u;break;
            }
            case 0x42040CA1u: { // jmp 0x42040cb0
                pc=0x42040CB0u;break;
            }
            case 0x42040CA3u: { // call 0x42026fb4
                call_slot(pc);pc=0x42040CA8u;break;
            }
            case 0x42040CA8u: { // mov dword ptr [eax], 0xc
                store_error();pc=0x42040CAEu;break;
            }
            case 0x42040CAEu: { // xor eax, eax
                set(R::Eax,0);logical(0);pc=0x42040CB0u;break;
            }
            case 0x42040CB0u: { // pop esi
                set(R::Esi,cpu.pop_word());pc=0x42040CB1u;break;
            }
            case 0x42040CB1u: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x42040CB2u;break;
            }
            case 0x42040CB2u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default: unsupported("context allocation PC outside selected own body");
            }
        }
    }
};
} // namespace
void allocate_runtime_math_context_42040c56_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathErrorContextAllocationSourceNativeComponents& components) {
    ContextAllocationSource(call,cpu,fp,conditions,components).run();
}
} // namespace fc
