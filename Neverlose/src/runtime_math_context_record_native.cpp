#include "fc/runtime_math_context_record_native.hpp"
// FC_RECORD_FRAME_INCLUDE_BEGIN
#include "fc/runtime_math_exception_frame_native.hpp"
// FC_RECORD_FRAME_INCLUDE_END
#include <array>
#include <bit>

#ifndef FC_RUNTIME_MATH_CONTEXT_RECORD_TRACE
#define FC_RUNTIME_MATH_CONTEXT_RECORD_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

namespace fc { namespace {
using U=std::uint32_t;
using R=CandidateNativeRegister;
using Direct=RuntimeMathContextRecordNativeEvidenceCallee;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;

[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}

class ContextRecordCallerSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    RuntimeMathContextRecordNativeUnresolvedCallBindings& unresolved;
// FC_RECORD_FRAME_SELECTOR_BEGIN
    bool use_frame_source{false};
// FC_RECORD_FRAME_SELECTOR_END

    void set(R reg,U value) { cpu.define_register(reg,value); }
    void copy(R destination,R source) { cpu.reg(destination)=cpu.reg(source); }
    U memory_word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("context-record caller requires a checked DWORD operand");
        U result=0;
        for(U i=0;i<4;++i) result|=U(bytes[i])<<(8*i);
        return result;
    }
    void store_word(U address,U captured,bool stack) {
        std::array<std::uint8_t,4> bytes{};
        for(U i=0;i<4;++i) bytes[i]=std::uint8_t(captured>>(8*i));
        if(stack) cpu.write_stack_bytes(address,bytes);
        else cpu.storage().write_bytes(address,bytes);
    }
    void load(R destination,R base,U displacement,bool stack) {
        const CandidateNativeDeferredWord saved_base(cpu.reg(base));
        const U address=saved_base.read()+displacement;
        const U value=memory_word(address,stack);
        set(destination,value);
    }
    void push_immediate(U value) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void push_memory(R base) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_base(cpu.reg(base));
        const U sp=saved_sp.read(),address=saved_base.read();
        const U value=memory_word(address,false);
        cpu.push_word_with_captured_esp(sp,value);
    }
    void call_direct(U site,Direct evidence_callee) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read();
        const auto call=cpu.begin_call_with_captured_esp(site,5,sp);
// FC_RECORD_FRAME_DIRECT_ROUTE_BEGIN
        if(use_frame_source&&evidence_callee==Direct::Direct41e02a10) {
            apply_runtime_math_exception_frame_41e02a10_ordinary(call,cpu,fp,conditions);
            return;
        }
// FC_RECORD_FRAME_DIRECT_ROUTE_END
        CandidateNativeOpaqueFpCall joint(call,cpu,fp,conditions);
        unresolved.unresolved_direct_call(evidence_callee,joint.context());
        joint.complete();
    }
    void logical(U result) {
        conditions.apply({All&~AF,(result==0?ZF:0)|((result&0x80000000u)?SF:0)|
            ((std::popcount(result&0xFFu)%2==0)?PF:0),AF});
    }

public:
    ContextRecordCallerSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        RuntimeMathContextRecordNativeUnresolvedCallBindings& unresolved)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),unresolved(unresolved) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("context-record caller entry ESP differs from its issued CALL");
    }
// FC_RECORD_FRAME_CTOR_BEGIN
    ContextRecordCallerSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathContextRecordFrameSourceNativeComponents& components)
        :ContextRecordCallerSource(call,cpu,fp,conditions,components.remaining_calls) {
        use_frame_source=true;
    }
// FC_RECORD_FRAME_CTOR_END
    void run() {
        U pc=0x4203DFB9u;
        for(;;) {
            FC_RUNTIME_MATH_CONTEXT_RECORD_TRACE(pc,cpu,fp,conditions);
            switch(pc) {
            case 0x4203DFB9u: { // push 8
                push_immediate(8);pc=0x4203DFBBu;break;
            }
            case 0x4203DFBBu: { // push 0x422381e0
                push_immediate(0x422381E0u);pc=0x4203DFC0u;break;
            }
            case 0x4203DFC0u: { // call 0x41e02a10
                call_direct(pc,Direct::Direct41e02a10);pc=0x4203DFC5u;break;
            }
            case 0x4203DFC5u: { // mov eax, dword ptr [ebp + 8]
                load(R::Eax,R::Ebp,8,true);pc=0x4203DFC8u;break;
            }
            case 0x4203DFC8u: { // push dword ptr [eax]
                push_memory(R::Eax);pc=0x4203DFCAu;break;
            }
            case 0x4203DFCAu: { // call 0x4202a185
                call_direct(pc,Direct::Direct4202a185);pc=0x4203DFCFu;break;
            }
            case 0x4203DFCFu: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4203DFD0u;break;
            }
            case 0x4203DFD0u: { // and dword ptr [ebp - 4], 0
                const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
                const U address=saved_bp.read()+0xFFFFFFFCu;
                (void)memory_word(address,true);
                store_word(address,0,true);logical(0);pc=0x4203DFD4u;break;
            }
            case 0x4203DFD4u: { // mov ecx, dword ptr [ebp + 0xc]
                load(R::Ecx,R::Ebp,0xCu,true);pc=0x4203DFD7u;break;
            }
            case 0x4203DFD7u: { // mov eax, dword ptr [ecx + 4]
                load(R::Eax,R::Ecx,4,false);pc=0x4203DFDAu;break;
            }
            case 0x4203DFDAu: { // mov eax, dword ptr [eax]
                load(R::Eax,R::Eax,0,false);pc=0x4203DFDCu;break;
            }
            case 0x4203DFDCu: { // push dword ptr [eax]
                push_memory(R::Eax);pc=0x4203DFDEu;break;
            }
            case 0x4203DFDEu: { // mov eax, dword ptr [ecx]
                load(R::Eax,R::Ecx,0,false);pc=0x4203DFE0u;break;
            }
            case 0x4203DFE0u: { // push dword ptr [eax]
                push_memory(R::Eax);pc=0x4203DFE2u;break;
            }
            case 0x4203DFE2u: { // call 0x4203ddb6
                call_direct(pc,Direct::Direct4203ddb6);pc=0x4203DFE7u;break;
            }
            case 0x4203DFE7u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4203DFE8u;break;
            }
            case 0x4203DFE8u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4203DFE9u;break;
            }
            case 0x4203DFE9u: { // mov dword ptr [ebp - 4], 0xfffffffe
                const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
                const U address=saved_bp.read()+0xFFFFFFFCu;
                store_word(address,0xFFFFFFFEu,true);pc=0x4203DFF0u;break;
            }
            case 0x4203DFF0u: { // call 0x4203e007
                call_direct(pc,Direct::Direct4203e007);pc=0x4203DFF5u;break;
            }
            case 0x4203DFF5u: { // mov ecx, dword ptr [ebp - 0x10]
                load(R::Ecx,R::Ebp,0xFFFFFFF0u,true);pc=0x4203DFF8u;break;
            }
            case 0x4203DFF8u: { // mov dword ptr fs:[0], ecx
                const CandidateNativeDeferredWord saved_ecx(cpu.reg(R::Ecx));
                const U captured=saved_ecx.read();
                cpu.define_exception_chain_head(captured);pc=0x4203DFFFu;break;
            }
            case 0x4203DFFFu: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4203E000u;break;
            }
            case 0x4203E000u: { // pop edi
                set(R::Edi,cpu.pop_word());pc=0x4203E001u;break;
            }
            case 0x4203E001u: { // pop esi
                set(R::Esi,cpu.pop_word());pc=0x4203E002u;break;
            }
            case 0x4203E002u: { // pop ebx
                set(R::Ebx,cpu.pop_word());pc=0x4203E003u;break;
            }
            case 0x4203E003u: { // leave
                copy(R::Esp,R::Ebp);set(R::Ebp,cpu.pop_word());pc=0x4203E004u;break;
            }
            case 0x4203E004u: { // ret 0xc
                cpu.return_from_closed(entered.return_eip,0xCu);return;
            }
            default:
                unsupported("context-record caller reached an unselected source row");
            }
        }
    }
};
} // namespace

void apply_runtime_math_context_record_4203dfb9_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathContextRecordNativeUnresolvedCallBindings& bindings) {
    ContextRecordCallerSource(call,cpu,fp,conditions,bindings).run();
}
// FC_RECORD_FRAME_OVERLOAD_DEF_BEGIN
void apply_runtime_math_context_record_4203dfb9_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathContextRecordFrameSourceNativeComponents& components) {
    ContextRecordCallerSource(call,cpu,fp,conditions,components).run();
}
// FC_RECORD_FRAME_OVERLOAD_DEF_END
} // namespace fc
