#include "fc/runtime_math_context_link_native.hpp"
#include <array>
#include <bit>

#ifndef FC_RUNTIME_MATH_CONTEXT_LINK_TRACE
#define FC_RUNTIME_MATH_CONTEXT_LINK_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

namespace fc { namespace {
using U=std::uint32_t;
using R=CandidateNativeRegister;
using Direct=RuntimeMathContextLinkNativeEvidenceCallee;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;

[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}

class ContextLinkSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    RuntimeMathContextLinkNativeUnresolvedCallBindings& unresolved;

    void set(R reg,U value) { cpu.define_register(reg,value); }
    U word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("context-link source requires a checked DWORD operand");
        U value=0;
        for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);
        return value;
    }
    void load(R destination,R base,U displacement,bool stack) {
        const CandidateNativeDeferredWord saved_base(cpu.reg(base));
        const U address=saved_base.read()+displacement;
        set(destination,word(address,stack));
    }
    void store_current_field() {
        const CandidateNativeDeferredWord saved_esi(cpu.reg(R::Esi)),saved_eax(cpu.reg(R::Eax));
        const U address=saved_esi.read()+0x4Cu,value=saved_eax.read();
        std::array<std::uint8_t,4> bytes{};
        for(U i=0;i<4;++i) bytes[i]=std::uint8_t(value>>(8*i));
        cpu.storage().write_bytes(address,bytes);
    }
    void compare(U left,U right) {
        const U result=left-right;
        const U flags=(left<right?CF:0)|
            ((((left^right)&(left^result)&0x80000000u)!=0)?OF:0)|
            (result==0?ZF:0)|((result&0x80000000u)?SF:0)|
            ((left^right^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0);
        conditions.apply({All,flags,0});
    }
    void compare_memory_zero(R base,U displacement) {
        const CandidateNativeDeferredWord saved_base(cpu.reg(base));
        const U address=saved_base.read()+displacement;
        const U value=word(address,false);
        compare(value,0);
    }
    void compare_register_global(R source,U address) {
        const CandidateNativeDeferredWord saved_source(cpu.reg(source));
        const U left=saved_source.read(),right=word(address,false);
        compare(left,right);
    }
    void compare_register_immediate(R source,U immediate) {
        const CandidateNativeDeferredWord saved_source(cpu.reg(source));
        const U left=saved_source.read();
        compare(left,immediate);
    }
    void test_current_eax() {
        const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
        const U value=saved_eax.read();
        conditions.apply({All&~AF,(value==0?ZF:0)|((value&0x80000000u)?SF:0)|
            ((std::popcount(value&0xFFu)%2==0)?PF:0),AF});
    }
    bool zero() { return (conditions.read(ZF)&ZF)!=0; }
    void push_register(R source) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_value(cpu.reg(source));
        const U sp=saved_sp.read(),value=saved_value.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void push_memory(R base,U displacement) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_base(cpu.reg(base));
        const U sp=saved_sp.read(),address=saved_base.read()+displacement;
        const U value=word(address,false);
        cpu.push_word_with_captured_esp(sp,value);
    }
    void call_direct(U site,Direct evidence_callee) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read();
        const auto call=cpu.begin_call_with_captured_esp(site,5,sp);
        CandidateNativeOpaqueFpCall joint(call,cpu,fp,conditions);
        unresolved.unresolved_direct_call(evidence_callee,joint.context());
        joint.complete();
    }

public:
    ContextLinkSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        RuntimeMathContextLinkNativeUnresolvedCallBindings& unresolved)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),unresolved(unresolved) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("context-link entry ESP differs from its issued CALL");
    }
    void run() {
        U pc=0x4203DDB6u;
        for(;;) {
            FC_RUNTIME_MATH_CONTEXT_LINK_TRACE(pc,cpu,fp,conditions);
            switch(pc) {
            case 0x4203DDB6u: { // mov edi, edi
                const CandidateNativeDeferredWord saved_edi(cpu.reg(R::Edi));
                const U value=saved_edi.read();
                set(R::Edi,value);pc=0x4203DDB8u;break;
            }
            case 0x4203DDB8u: { // push ebp
                push_register(R::Ebp);pc=0x4203DDB9u;break;
            }
            case 0x4203DDB9u: { // mov ebp, esp
                cpu.reg(R::Ebp)=cpu.reg(R::Esp);pc=0x4203DDBBu;break;
            }
            case 0x4203DDBBu: { // push esi
                push_register(R::Esi);pc=0x4203DDBCu;break;
            }
            case 0x4203DDBCu: { // mov esi, dword ptr [ebp + 8]
                load(R::Esi,R::Ebp,8,true);pc=0x4203DDBFu;break;
            }
            case 0x4203DDBFu: { // cmp dword ptr [esi + 0x4c], 0
                compare_memory_zero(R::Esi,0x4Cu);pc=0x4203DDC3u;break;
            }
            case 0x4203DDC3u: { // je 0x4203dded
                pc=zero()?0x4203DDEDu:0x4203DDC5u;break;
            }
            case 0x4203DDC5u: { // push dword ptr [esi + 0x4c]
                push_memory(R::Esi,0x4Cu);pc=0x4203DDC8u;break;
            }
            case 0x4203DDC8u: { // call 0x4204c998
                call_direct(pc,Direct::Direct4204c998);pc=0x4203DDCDu;break;
            }
            case 0x4203DDCDu: { // mov eax, dword ptr [esi + 0x4c]
                load(R::Eax,R::Esi,0x4Cu,false);pc=0x4203DDD0u;break;
            }
            case 0x4203DDD0u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4203DDD1u;break;
            }
            case 0x4203DDD1u: { // cmp eax, dword ptr [0x4252870c]
                compare_register_global(R::Eax,0x4252870Cu);pc=0x4203DDD7u;break;
            }
            case 0x4203DDD7u: { // je 0x4203dded
                pc=zero()?0x4203DDEDu:0x4203DDD9u;break;
            }
            case 0x4203DDD9u: { // cmp eax, 0x424ae0d8
                compare_register_immediate(R::Eax,0x424AE0D8u);pc=0x4203DDDEu;break;
            }
            case 0x4203DDDEu: { // je 0x4203dded
                pc=zero()?0x4203DDEDu:0x4203DDE0u;break;
            }
            case 0x4203DDE0u: { // cmp dword ptr [eax + 0xc], 0
                compare_memory_zero(R::Eax,0xCu);pc=0x4203DDE4u;break;
            }
            case 0x4203DDE4u: { // jne 0x4203dded
                pc=zero()?0x4203DDE6u:0x4203DDEDu;break;
            }
            case 0x4203DDE6u: { // push eax
                push_register(R::Eax);pc=0x4203DDE7u;break;
            }
            case 0x4203DDE7u: { // call 0x4204ca19
                call_direct(pc,Direct::Direct4204ca19);pc=0x4203DDECu;break;
            }
            case 0x4203DDECu: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4203DDEDu;break;
            }
            case 0x4203DDEDu: { // mov eax, dword ptr [ebp + 0xc]
                load(R::Eax,R::Ebp,0xCu,true);pc=0x4203DDF0u;break;
            }
            case 0x4203DDF0u: { // mov dword ptr [esi + 0x4c], eax
                store_current_field();pc=0x4203DDF3u;break;
            }
            case 0x4203DDF3u: { // pop esi
                set(R::Esi,cpu.pop_word());pc=0x4203DDF4u;break;
            }
            case 0x4203DDF4u: { // test eax, eax
                test_current_eax();pc=0x4203DDF6u;break;
            }
            case 0x4203DDF6u: { // je 0x4203ddff
                pc=zero()?0x4203DDFFu:0x4203DDF8u;break;
            }
            case 0x4203DDF8u: { // push eax
                push_register(R::Eax);pc=0x4203DDF9u;break;
            }
            case 0x4203DDF9u: { // call 0x4204c91b
                call_direct(pc,Direct::Direct4204c91b);pc=0x4203DDFEu;break;
            }
            case 0x4203DDFEu: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4203DDFFu;break;
            }
            case 0x4203DDFFu: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x4203DE00u;break;
            }
            case 0x4203DE00u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default:
                unsupported("context-link source reached an unselected row");
            }
        }
    }
};
} // namespace

void apply_runtime_math_context_link_4203ddb6_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathContextLinkNativeUnresolvedCallBindings& bindings) {
    ContextLinkSource(call,cpu,fp,conditions,bindings).run();
}
} // namespace fc
