#include "fc/runtime_math_error_context_composed_source.hpp"
#include "runtime_math_error_context_composed_calls.hpp"
#include <bit>


#ifndef FC_RUNTIME_MATH_COMPOSED_TRACE
#define FC_RUNTIME_MATH_COMPOSED_TRACE(va,cpu,fp,conditions,entered) ((void)0)
#endif

namespace fc { namespace {
using U=std::uint32_t;
using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]] void unsupported(const char* why) { throw UnsupportedCandidateNativeAbiPath(why); }
class ComposedIndexedStateCallsSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    const RuntimeMathErrorContextComposedSourceNativeComponents& components;

    void set(R destination,U value) { cpu.define_register(destination,value); }
    U word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("indexed state call requires an exact checked DWORD");
        U value=0;for(U n=0;n<4;++n) value|=U(bytes[n])<<(8*n);return value;
    }
    U status(U value) {
        return (value==0?ZF:0)|((value&0x80000000u)?SF:0)|
            ((std::popcount(value&255u)%2==0)?PF:0);
    }
    void push_register(R source) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_value(cpu.reg(source));
        const U sp=saved_sp.read(),value=saved_value.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void multiply_index() {
        const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
        const U operand=word(saved_bp.read()+8u,true);
        const std::int64_t signed_operand=operand<0x80000000u?
            static_cast<std::int64_t>(operand):static_cast<std::int64_t>(operand)-0x100000000LL;
        const std::int64_t full=signed_operand*24LL;
        const U result=static_cast<U>(full);
        const bool overflow=full < -0x80000000LL || full > 0x7FFFFFFFLL;
        set(R::Eax,result);
        conditions.apply({CF|OF,overflow?(CF|OF):0,All&~(CF|OF)});
    }
    void add_base() {
        const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
        const U left=saved_eax.read(),right=0x42528450u,result=left+right;
        const U flags=status(result)|(result<left?CF:0)|
            (((~(left^right)&(left^result)&0x80000000u)!=0)?OF:0)|((left^right^result)&AF);
        set(R::Eax,result);conditions.apply({All,flags,0});
    }

    U composed_word(U address) {
        const auto bytes=cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("composed indirect CALL requires an exact checked DWORD");
        U value=0;for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);return value;
    }

public:
    ComposedIndexedStateCallsSource(const CandidateNativeCallBoundary& call,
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
            case 0x4202A185u: { // mov edi, edi
                const CandidateNativeDeferredWord saved(cpu.reg(R::Edi));cpu.reg(R::Edi)=saved;pc=0x4202A187u;break;
            }
            case 0x4202A187u: { // push ebp
                push_register(R::Ebp);pc=0x4202A188u;break;
            }
            case 0x4202A188u: { // mov ebp, esp
                const CandidateNativeDeferredWord saved(cpu.reg(R::Esp));cpu.reg(R::Ebp)=saved;pc=0x4202A18Au;break;
            }
            case 0x4202A18Au: { // imul eax, dword ptr [ebp + 8], 0x18
                multiply_index();pc=0x4202A18Eu;break;
            }
            case 0x4202A18Eu: { // add eax, 0x42528450
                add_base();pc=0x4202A193u;break;
            }
            case 0x4202A193u: { // push eax
                push_register(R::Eax);pc=0x4202A194u;break;
            }
            case 0x4202A194u: { // call dword ptr [0x421b8d4c]
                const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
                const U sp=saved_sp.read(),target=composed_word(0x421B8D4Cu);
                FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_indirect_captured(pc,6u,sp,target,cpu,fp,conditions,components);pc=0x4202A19Au;break;
            }
            case 0x4202A19Au: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x4202A19Bu;break;
            }
            case 0x4202A19Bu: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            case 0x4202A19Cu: { // mov edi, edi
                const CandidateNativeDeferredWord saved(cpu.reg(R::Edi));cpu.reg(R::Edi)=saved;pc=0x4202A19Eu;break;
            }
            case 0x4202A19Eu: { // push ebp
                push_register(R::Ebp);pc=0x4202A19Fu;break;
            }
            case 0x4202A19Fu: { // mov ebp, esp
                const CandidateNativeDeferredWord saved(cpu.reg(R::Esp));cpu.reg(R::Ebp)=saved;pc=0x4202A1A1u;break;
            }
            case 0x4202A1A1u: { // imul eax, dword ptr [ebp + 8], 0x18
                multiply_index();pc=0x4202A1A5u;break;
            }
            case 0x4202A1A5u: { // add eax, 0x42528450
                add_base();pc=0x4202A1AAu;break;
            }
            case 0x4202A1AAu: { // push eax
                push_register(R::Eax);pc=0x4202A1ABu;break;
            }
            case 0x4202A1ABu: { // call dword ptr [0x421b8ec4]
                const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
                const U sp=saved_sp.read(),target=composed_word(0x421B8EC4u);
                FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_indirect_captured(pc,6u,sp,target,cpu,fp,conditions,components);pc=0x4202A1B1u;break;
            }
            case 0x4202A1B1u: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x4202A1B2u;break;
            }
            case 0x4202A1B2u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default: unsupported("indexed state wrapper PC outside its selected bodies");
            }
        }
    }
};
} // namespace

void apply_runtime_math_indexed_enter_4202a185_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextComposedSourceNativeComponents& components) {
    ComposedIndexedStateCallsSource(call,cpu,fp,conditions,components).run(0x4202A185u);
}
void apply_runtime_math_indexed_leave_4202a19c_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextComposedSourceNativeComponents& components) {
    ComposedIndexedStateCallsSource(call,cpu,fp,conditions,components).run(0x4202A19Cu);
}
} // namespace fc
