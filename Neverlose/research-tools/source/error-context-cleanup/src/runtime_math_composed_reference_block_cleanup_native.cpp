#include "fc/runtime_math_error_context_composed_source.hpp"
#include "runtime_math_error_context_composed_calls.hpp"
#include <array>
#include <bit>
#ifndef FC_RUNTIME_MATH_COMPOSED_TRACE
#define FC_RUNTIME_MATH_COMPOSED_TRACE(va,cpu,fp,conditions,entered) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]] void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
class ComposedReferenceBlockCleanupSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;CandidateNativeConditionState& conditions;
    const RuntimeMathErrorContextComposedSourceNativeComponents& components;
    void set(R reg,U value){cpu.define_register(reg,value);}
    U word(U address,bool stack){
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4)unsupported("cleanup source requires one checked DWORD");
        U value=0;for(U i=0;i<4;++i)value|=U(bytes[i])<<(8*i);return value;
    }
    void load(R destination,R base,U displacement,bool stack){
        const CandidateNativeDeferredWord saved_base(cpu.reg(base));
        const U address=saved_base.read()+displacement;set(destination,word(address,stack));
    }
    void store(R base,U displacement,R source,bool stack){
        const CandidateNativeDeferredWord saved_base(cpu.reg(base)),saved_value(cpu.reg(source));
        const U address=saved_base.read()+displacement,value=saved_value.read();
        std::array<std::uint8_t,4> bytes{};for(U i=0;i<4;++i)bytes[i]=std::uint8_t(value>>(8*i));
        if(stack)cpu.write_stack_bytes(address,bytes);else cpu.storage().write_bytes(address,bytes);
    }
    void lea(R destination,R base,U displacement){
        const CandidateNativeDeferredWord saved_base(cpu.reg(base));set(destination,saved_base.read()+displacement);
    }
    void push_literal(U value){
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));cpu.push_word_with_captured_esp(saved_sp.read(),value);
    }
    void push_register(R source){
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_value(cpu.reg(source));
        const U sp=saved_sp.read(),value=saved_value.read();cpu.push_word_with_captured_esp(sp,value);
    }
    void push_memory(R base,U displacement,bool stack){
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_base(cpu.reg(base));
        const U sp=saved_sp.read(),address=saved_base.read()+displacement,value=word(address,stack);
        cpu.push_word_with_captured_esp(sp,value);
    }
    void arithmetic_flags(U left,U right,U result,bool addition){
        const bool carry=addition?result<left:left<right;
        const bool overflow=addition?((~(left^right)&(left^result)&0x80000000u)!=0):(((left^right)&(left^result)&0x80000000u)!=0);
        conditions.apply({All,(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|((result&0x80000000u)?SF:0)|((left^right^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0),0});
    }
    void arithmetic(R destination,U right,bool addition){
        const CandidateNativeDeferredWord saved_left(cpu.reg(destination));const U left=saved_left.read(),result=addition?left+right:left-right;
        set(destination,result);arithmetic_flags(left,right,result,addition);
    }
    void arithmetic(R destination,R source,bool addition){
        const CandidateNativeDeferredWord saved_left(cpu.reg(destination)),saved_right(cpu.reg(source));
        const U left=saved_left.read(),right=saved_right.read(),result=addition?left+right:left-right;
        set(destination,result);arithmetic_flags(left,right,result,addition);
    }
    void compare_register(R source,U right){
        const CandidateNativeDeferredWord saved_left(cpu.reg(source));const U left=saved_left.read();arithmetic_flags(left,right,left-right,false);
    }
    void compare_memory(R base,U displacement,U right,bool stack){
        const CandidateNativeDeferredWord saved_base(cpu.reg(base));const U address=saved_base.read()+displacement,left=word(address,stack);
        arithmetic_flags(left,right,left-right,false);
    }
    void test_register(R source){
        const CandidateNativeDeferredWord saved_value(cpu.reg(source));const U value=saved_value.read();
        conditions.apply({All&~AF,(value==0?ZF:0)|((value&0x80000000u)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});
    }
    bool zero(){return (conditions.read(ZF)&ZF)!=0;}
public:
    ComposedReferenceBlockCleanupSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,const RuntimeMathErrorContextComposedSourceNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),components(components){
        (void)cpu.primitive_context(entered);if(cpu.reg(R::Esp).read()!=entered.entry_esp)unsupported("cleanup entry ESP differs from issued CALL");
    }
    void run(){U pc=0x4204CBB3u;for(;;){FC_RUNTIME_MATH_COMPOSED_TRACE(pc,cpu,fp,conditions,entered);switch(pc){
        case 0x4204CBB3u: { // mov edi, edi
            cpu.reg(R::Edi)=cpu.reg(R::Edi);pc=0x4204CBB5u;break;
        }
        case 0x4204CBB5u: { // push ebp
            push_register(R::Ebp);pc=0x4204CBB6u;break;
        }
        case 0x4204CBB6u: { // mov ebp, esp
            cpu.reg(R::Ebp)=cpu.reg(R::Esp);pc=0x4204CBB8u;break;
        }
        case 0x4204CBB8u: { // push esi
            push_register(R::Esi);pc=0x4204CBB9u;break;
        }
        case 0x4204CBB9u: { // mov esi, dword ptr [ebp + 8]
            load(R::Esi,R::Ebp,0x8u,true);pc=0x4204CBBCu;break;
        }
        case 0x4204CBBCu: { // test esi, esi
            test_register(R::Esi);pc=0x4204CBBEu;break;
        }
        case 0x4204CBBEu: { // je 0x4204cbe1
            pc=zero()?0x4204CBE1u:0x4204CBC0u;break;
        }
        case 0x4204CBC0u: { // cmp esi, 0x42165d88
            compare_register(R::Esi,0x42165D88u);pc=0x4204CBC6u;break;
        }
        case 0x4204CBC6u: { // je 0x4204cbe1
            pc=zero()?0x4204CBE1u:0x4204CBC8u;break;
        }
        case 0x4204CBC8u: { // mov eax, dword ptr [esi + 0xb0]
            load(R::Eax,R::Esi,0xB0u,false);pc=0x4204CBCEu;break;
        }
        case 0x4204CBCEu: { // nop
            pc=0x4204CBCFu;break;
        }
        case 0x4204CBCFu: { // test eax, eax
            test_register(R::Eax);pc=0x4204CBD1u;break;
        }
        case 0x4204CBD1u: { // jne 0x4204cbe1
            pc=zero()?0x4204CBD3u:0x4204CBE1u;break;
        }
        case 0x4204CBD3u: { // push esi
            push_register(R::Esi);pc=0x4204CBD4u;break;
        }
        case 0x4204CBD4u: { // call 0x4204d415
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4204D415u,cpu,fp,conditions,components);pc=0x4204CBD9u;break;
        }
        case 0x4204CBD9u: { // push esi
            push_register(R::Esi);pc=0x4204CBDAu;break;
        }
        case 0x4204CBDAu: { // call 0x4203d838
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4203D838u,cpu,fp,conditions,components);pc=0x4204CBDFu;break;
        }
        case 0x4204CBDFu: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x4204CBE0u;break;
        }
        case 0x4204CBE0u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x4204CBE1u;break;
        }
        case 0x4204CBE1u: { // pop esi
            set(R::Esi,cpu.pop_word());pc=0x4204CBE2u;break;
        }
        case 0x4204CBE2u: { // pop ebp
            set(R::Ebp,cpu.pop_word());pc=0x4204CBE3u;break;
        }
        case 0x4204CBE3u: { // ret
            cpu.return_from_closed(entered.return_eip,0);return;
        }
        default:unsupported("cleanup source reached an unselected row");
    }}}
};
} // namespace
void apply_runtime_math_reference_block_cleanup_4204cbb3_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
    CandidateNativeConditionState& conditions,const RuntimeMathErrorContextComposedSourceNativeComponents& components){
    ComposedReferenceBlockCleanupSource(call,cpu,fp,conditions,components).run();
}
} // namespace fc
