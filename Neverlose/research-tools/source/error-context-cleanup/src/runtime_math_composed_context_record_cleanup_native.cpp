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
[[noreturn]] void unsupported(const char* why) { throw UnsupportedCandidateNativeAbiPath(why); }
class ComposedContextSlotUpdateSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    const RuntimeMathErrorContextComposedSourceNativeComponents& components;

    void set(R destination,U value) { cpu.define_register(destination,value); }
    U word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("context slot source requires an exact checked DWORD");
        U value=0;for(U n=0;n<4;++n)value|=U(bytes[n])<<(8*n);return value;
    }
    U status(U value) {
        return (value==0?ZF:0)|((value&0x80000000u)?SF:0)|
            ((std::popcount(value&255u)%2==0)?PF:0);
    }
    void compare(U left,U right) {
        const U result=left-right;
        const U flags=status(result)|(left<right?CF:0)|
            ((((left^right)&(left^result)&0x80000000u)!=0)?OF:0)|((left^right^result)&AF);
        conditions.apply({All,flags,0});
    }
    void push_register(R source) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_value(cpu.reg(source));
        const U sp=saved_sp.read(),value=saved_value.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void push_memory(R base,U offset,bool stack) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_base(cpu.reg(base));
        const U sp=saved_sp.read(),address=saved_base.read()+offset,value=word(address,stack);
        cpu.push_word_with_captured_esp(sp,value);
    }
    void load(R destination,R base,U offset,bool stack) {
        const CandidateNativeDeferredWord saved_base(cpu.reg(base));
        set(destination,word(saved_base.read()+offset,stack));
    }
    void store_slot() {
        const CandidateNativeDeferredWord saved_esi(cpu.reg(R::Esi)),saved_eax(cpu.reg(R::Eax));
        const U address=saved_esi.read()+0x4Cu,value=saved_eax.read();
        std::array<std::uint8_t,4> bytes{};
        for(U n=0;n<4;++n)bytes[n]=static_cast<std::uint8_t>(value>>(8*n));
        cpu.storage().write_bytes(address,bytes);
    }

public:
    ComposedContextSlotUpdateSource(const CandidateNativeCallBoundary& call,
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
            case 0x4203E007u: { // mov eax, dword ptr [ebp + 0x10]
                load(R::Eax,R::Ebp,16u,true);pc=0x4203E00Au;break;
            }
            case 0x4203E00Au: { // push dword ptr [eax]
                push_memory(R::Eax,0u,false);pc=0x4203E00Cu;break;
            }
            case 0x4203E00Cu: { // call 0x4202a19c
                FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4202A19Cu,cpu,fp,conditions,components);pc=0x4203E011u;break;
            }
            case 0x4203E011u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4203E012u;break;
            }
            case 0x4203E012u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default: unsupported("context slot helper PC outside its selected own bodies");
            }
        }
    }
};
} // namespace

void finish_runtime_math_context_record_4203e007_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextComposedSourceNativeComponents& components) {
    ComposedContextSlotUpdateSource(call,cpu,fp,conditions,components).run(0x4203E007u);
}
} // namespace fc
