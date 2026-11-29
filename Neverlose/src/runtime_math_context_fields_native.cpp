#include "fc/runtime_math_context_fields_native.hpp"
#include <array>
#include <bit>

#ifndef FC_RUNTIME_MATH_CONTEXT_FIELDS_TRACE
#define FC_RUNTIME_MATH_CONTEXT_FIELDS_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

namespace fc { namespace {
using U=std::uint32_t;
using W=std::uint64_t;
using R=CandidateNativeRegister;
using Direct=RuntimeMathContextFieldsNativeEvidenceCallee;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;

[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}

class ContextFieldsSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    RuntimeMathContextFieldsNativeUnresolvedCallBindings& unresolved;

    void set(R reg,U value) { cpu.define_register(reg,value); }
    void copy(R destination,R source) { cpu.reg(destination)=cpu.reg(source); }
    U decode(std::span<const std::uint8_t> bytes) {
        if(bytes.size()!=4) unsupported("context-fields requires a checked DWORD operand");
        U result=0;
        for(U i=0;i<4;++i) result|=U(bytes[i])<<(8*i);
        return result;
    }
    void store(U address,U captured_value,U width,bool stack) {
        if(width!=2&&width!=4) unsupported("context-fields has an unsupported store width");
        std::array<std::uint8_t,4> bytes{};
        for(U i=0;i<width;++i) bytes[i]=std::uint8_t(captured_value>>(8*i));
        const std::span<const std::uint8_t> captured(bytes.data(),width);
        if(stack) cpu.write_stack_bytes(address,captured);
        else cpu.storage().write_bytes(address,captured);
    }
    void register_store(R base,U displacement,R value,U width,bool stack) {
        const CandidateNativeDeferredWord saved_base(cpu.reg(base)),saved_value(cpu.reg(value));
        const U address=saved_base.read()+displacement;
        const U captured=saved_value.read_masked(width==2?0xFFFFu:~U(0));
        store(address,captured,width,stack);
    }
    void immediate_store(R base,U displacement,U value) {
        const CandidateNativeDeferredWord saved_base(cpu.reg(base));
        const U address=saved_base.read()+displacement;
        store(address,value,4,false);
    }
    void load_formal_pointer() {
        const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
        const U address=saved_bp.read()+8u;
        const U captured=decode(cpu.read_stack_bytes(address,4));
        set(R::Eax,captured);
    }
    void lea(R destination,U displacement) {
        const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
        set(destination,saved_bp.read()+displacement);
    }
    void logical(U result) {
        conditions.apply({All&~AF,(result==0?ZF:0)|((result&0x80000000u)?SF:0)|
            ((std::popcount(result&0xFFu)%2==0)?PF:0),AF});
    }
    U arithmetic_flags(U left,U right,U result,bool addition) {
        const bool carry=addition?W(left)+right>0xFFFFFFFFULL:left<right;
        const bool overflow=addition?((~(left^right)&(left^result)&0x80000000u)!=0):
            (((left^right)&(left^result)&0x80000000u)!=0);
        return (carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|
            ((result&0x80000000u)?SF:0)|((left^right^result)&AF)|
            ((std::popcount(result&0xFFu)%2==0)?PF:0);
    }
    void push_register(R reg) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_value(cpu.reg(reg));
        const U sp=saved_sp.read(),value=saved_value.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void push_immediate(U value) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read();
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
    ContextFieldsSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        RuntimeMathContextFieldsNativeUnresolvedCallBindings& unresolved)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),unresolved(unresolved) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("context-fields entry ESP differs from its issued CALL");
    }
    void run() {
        U pc=0x4203DE01u;
        for(;;) {
            FC_RUNTIME_MATH_CONTEXT_FIELDS_TRACE(pc,cpu,fp,conditions);
            switch(pc) {
            case 0x4203DE01u: { // mov edi, edi
                copy(R::Edi,R::Edi);pc=0x4203DE03u;break;
            }
            case 0x4203DE03u: { // push ebp
                push_register(R::Ebp);pc=0x4203DE04u;break;
            }
            case 0x4203DE04u: { // mov ebp, esp
                copy(R::Ebp,R::Esp);pc=0x4203DE06u;break;
            }
            case 0x4203DE06u: { // sub esp, 0x14
                const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
                const U left=saved_sp.read(),right=0x14u,result=left-right;
                set(R::Esp,result);conditions.apply({All,arithmetic_flags(left,right,result,false),0});
                pc=0x4203DE09u;break;
            }
            case 0x4203DE09u: { // mov eax, dword ptr [ebp + 8]
                load_formal_pointer();pc=0x4203DE0Cu;break;
            }
            case 0x4203DE0Cu: { // xor ecx, ecx
                set(R::Ecx,0);logical(0);pc=0x4203DE0Eu;break;
            }
            case 0x4203DE0Eu: { // inc ecx
                const CandidateNativeDeferredWord saved_ecx(cpu.reg(R::Ecx));
                const U left=saved_ecx.read(),result=left+1u;
                set(R::Ecx,result);conditions.apply({All&~CF,arithmetic_flags(left,1,result,true)&~CF,0});
                pc=0x4203DE0Fu;break;
            }
            case 0x4203DE0Fu: { // push 0x43
                push_immediate(0x43u);pc=0x4203DE11u;break;
            }
            case 0x4203DE11u: { // mov dword ptr [eax + 0x18], ecx
                register_store(R::Eax,0x18u,R::Ecx,4,false);pc=0x4203DE14u;break;
            }
            case 0x4203DE14u: { // mov eax, dword ptr [ebp + 8]
                load_formal_pointer();pc=0x4203DE17u;break;
            }
            case 0x4203DE17u: { // mov dword ptr [eax], 0x421655b8
                immediate_store(R::Eax,0,0x421655B8u);pc=0x4203DE1Du;break;
            }
            case 0x4203DE1Du: { // mov eax, dword ptr [ebp + 8]
                load_formal_pointer();pc=0x4203DE20u;break;
            }
            case 0x4203DE20u: { // mov dword ptr [eax + 0x350], ecx
                register_store(R::Eax,0x350u,R::Ecx,4,false);pc=0x4203DE26u;break;
            }
            case 0x4203DE26u: { // mov eax, dword ptr [ebp + 8]
                load_formal_pointer();pc=0x4203DE29u;break;
            }
            case 0x4203DE29u: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4203DE2Au;break;
            }
            case 0x4203DE2Au: { // push 5
                push_immediate(5);pc=0x4203DE2Cu;break;
            }
            case 0x4203DE2Cu: { // mov dword ptr [eax + 0x48], 0x424ae380
                immediate_store(R::Eax,0x48u,0x424AE380u);pc=0x4203DE33u;break;
            }
            case 0x4203DE33u: { // mov eax, dword ptr [ebp + 8]
                load_formal_pointer();pc=0x4203DE36u;break;
            }
            case 0x4203DE36u: { // mov word ptr [eax + 0x6c], cx
                register_store(R::Eax,0x6Cu,R::Ecx,2,false);pc=0x4203DE3Au;break;
            }
            case 0x4203DE3Au: { // mov eax, dword ptr [ebp + 8]
                load_formal_pointer();pc=0x4203DE3Du;break;
            }
            case 0x4203DE3Du: { // mov word ptr [eax + 0x172], cx
                register_store(R::Eax,0x172u,R::Ecx,2,false);pc=0x4203DE44u;break;
            }
            case 0x4203DE44u: { // lea ecx, [ebp - 1]
                lea(R::Ecx,0xFFFFFFFFu);pc=0x4203DE47u;break;
            }
            case 0x4203DE47u: { // mov eax, dword ptr [ebp + 8]
                load_formal_pointer();pc=0x4203DE4Au;break;
            }
            case 0x4203DE4Au: { // and dword ptr [eax + 0x34c], 0
                const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
                const U address=saved_eax.read()+0x34Cu;
                (void)decode(cpu.storage().read_bytes(address,4));
                store(address,0,4,false);logical(0);pc=0x4203DE51u;break;
            }
            case 0x4203DE51u: { // lea eax, [ebp + 8]
                lea(R::Eax,8);pc=0x4203DE54u;break;
            }
            case 0x4203DE54u: { // mov dword ptr [ebp - 0x10], eax
                register_store(R::Ebp,0xFFFFFFF0u,R::Eax,4,true);pc=0x4203DE57u;break;
            }
            case 0x4203DE57u: { // pop eax
                set(R::Eax,cpu.pop_word());pc=0x4203DE58u;break;
            }
            case 0x4203DE58u: { // mov dword ptr [ebp - 8], eax
                register_store(R::Ebp,0xFFFFFFF8u,R::Eax,4,true);pc=0x4203DE5Bu;break;
            }
            case 0x4203DE5Bu: { // mov dword ptr [ebp - 0x14], eax
                register_store(R::Ebp,0xFFFFFFECu,R::Eax,4,true);pc=0x4203DE5Eu;break;
            }
            case 0x4203DE5Eu: { // lea eax, [ebp - 8]
                lea(R::Eax,0xFFFFFFF8u);pc=0x4203DE61u;break;
            }
            case 0x4203DE61u: { // push eax
                push_register(R::Eax);pc=0x4203DE62u;break;
            }
            case 0x4203DE62u: { // lea eax, [ebp - 0x10]
                lea(R::Eax,0xFFFFFFF0u);pc=0x4203DE65u;break;
            }
            case 0x4203DE65u: { // push eax
                push_register(R::Eax);pc=0x4203DE66u;break;
            }
            case 0x4203DE66u: { // lea eax, [ebp - 0x14]
                lea(R::Eax,0xFFFFFFECu);pc=0x4203DE69u;break;
            }
            case 0x4203DE69u: { // push eax
                push_register(R::Eax);pc=0x4203DE6Au;break;
            }
            case 0x4203DE6Au: { // call 0x4203df67
                call_direct(pc,Direct::Direct4203df67);pc=0x4203DE6Fu;break;
            }
            case 0x4203DE6Fu: { // lea eax, [ebp + 8]
                lea(R::Eax,8);pc=0x4203DE72u;break;
            }
            case 0x4203DE72u: { // mov dword ptr [ebp - 0xc], eax
                register_store(R::Ebp,0xFFFFFFF4u,R::Eax,4,true);pc=0x4203DE75u;break;
            }
            case 0x4203DE75u: { // lea ecx, [ebp - 1]
                lea(R::Ecx,0xFFFFFFFFu);pc=0x4203DE78u;break;
            }
            case 0x4203DE78u: { // push 4
                push_immediate(4);pc=0x4203DE7Au;break;
            }
            case 0x4203DE7Au: { // lea eax, [ebp + 0xc]
                lea(R::Eax,0xCu);pc=0x4203DE7Du;break;
            }
            case 0x4203DE7Du: { // mov dword ptr [ebp - 8], eax
                register_store(R::Ebp,0xFFFFFFF8u,R::Eax,4,true);pc=0x4203DE80u;break;
            }
            case 0x4203DE80u: { // pop eax
                set(R::Eax,cpu.pop_word());pc=0x4203DE81u;break;
            }
            case 0x4203DE81u: { // mov dword ptr [ebp - 0x14], eax
                register_store(R::Ebp,0xFFFFFFECu,R::Eax,4,true);pc=0x4203DE84u;break;
            }
            case 0x4203DE84u: { // mov dword ptr [ebp - 0x10], eax
                register_store(R::Ebp,0xFFFFFFF0u,R::Eax,4,true);pc=0x4203DE87u;break;
            }
            case 0x4203DE87u: { // lea eax, [ebp - 0x14]
                lea(R::Eax,0xFFFFFFECu);pc=0x4203DE8Au;break;
            }
            case 0x4203DE8Au: { // push eax
                push_register(R::Eax);pc=0x4203DE8Bu;break;
            }
            case 0x4203DE8Bu: { // lea eax, [ebp - 0xc]
                lea(R::Eax,0xFFFFFFF4u);pc=0x4203DE8Eu;break;
            }
            case 0x4203DE8Eu: { // push eax
                push_register(R::Eax);pc=0x4203DE8Fu;break;
            }
            case 0x4203DE8Fu: { // lea eax, [ebp - 0x10]
                lea(R::Eax,0xFFFFFFF0u);pc=0x4203DE92u;break;
            }
            case 0x4203DE92u: { // push eax
                push_register(R::Eax);pc=0x4203DE93u;break;
            }
            case 0x4203DE93u: { // call 0x4203dfb9
                call_direct(pc,Direct::Direct4203dfb9);pc=0x4203DE98u;break;
            }
            case 0x4203DE98u: { // leave
                copy(R::Esp,R::Ebp);set(R::Ebp,cpu.pop_word());pc=0x4203DE99u;break;
            }
            case 0x4203DE99u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default:
                unsupported("context-fields source reached an unselected row");
            }
        }
    }
};
} // namespace

void apply_runtime_math_context_fields_4203de01_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathContextFieldsNativeUnresolvedCallBindings& bindings) {
    ContextFieldsSource(call,cpu,fp,conditions,bindings).run();
}
} // namespace fc
