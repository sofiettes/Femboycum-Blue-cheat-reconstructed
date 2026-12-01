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
class ComposedNestedCleanupSource {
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
    ComposedNestedCleanupSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,const RuntimeMathErrorContextComposedSourceNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),components(components){
        (void)cpu.primitive_context(entered);if(cpu.reg(R::Esp).read()!=entered.entry_esp)unsupported("cleanup entry ESP differs from issued CALL");
    }
    void run(){U pc=0x4204CA19u;for(;;){FC_RUNTIME_MATH_COMPOSED_TRACE(pc,cpu,fp,conditions,entered);switch(pc){
        case 0x4204CA19u: { // mov edi, edi
            cpu.reg(R::Edi)=cpu.reg(R::Edi);pc=0x4204CA1Bu;break;
        }
        case 0x4204CA1Bu: { // push ebp
            push_register(R::Ebp);pc=0x4204CA1Cu;break;
        }
        case 0x4204CA1Cu: { // mov ebp, esp
            cpu.reg(R::Ebp)=cpu.reg(R::Esp);pc=0x4204CA1Eu;break;
        }
        case 0x4204CA1Eu: { // push ecx
            push_register(R::Ecx);pc=0x4204CA1Fu;break;
        }
        case 0x4204CA1Fu: { // push ebx
            push_register(R::Ebx);pc=0x4204CA20u;break;
        }
        case 0x4204CA20u: { // push esi
            push_register(R::Esi);pc=0x4204CA21u;break;
        }
        case 0x4204CA21u: { // mov esi, dword ptr [ebp + 8]
            load(R::Esi,R::Ebp,0x8u,true);pc=0x4204CA24u;break;
        }
        case 0x4204CA24u: { // push edi
            push_register(R::Edi);pc=0x4204CA25u;break;
        }
        case 0x4204CA25u: { // mov eax, dword ptr [esi + 0x88]
            load(R::Eax,R::Esi,0x88u,false);pc=0x4204CA2Bu;break;
        }
        case 0x4204CA2Bu: { // test eax, eax
            test_register(R::Eax);pc=0x4204CA2Du;break;
        }
        case 0x4204CA2Du: { // je 0x4204ca9b
            pc=zero()?0x4204CA9Bu:0x4204CA2Fu;break;
        }
        case 0x4204CA2Fu: { // cmp eax, 0x424ae040
            compare_register(R::Eax,0x424AE040u);pc=0x4204CA34u;break;
        }
        case 0x4204CA34u: { // je 0x4204ca9b
            pc=zero()?0x4204CA9Bu:0x4204CA36u;break;
        }
        case 0x4204CA36u: { // mov eax, dword ptr [esi + 0x7c]
            load(R::Eax,R::Esi,0x7Cu,false);pc=0x4204CA39u;break;
        }
        case 0x4204CA39u: { // test eax, eax
            test_register(R::Eax);pc=0x4204CA3Bu;break;
        }
        case 0x4204CA3Bu: { // je 0x4204ca9b
            pc=zero()?0x4204CA9Bu:0x4204CA3Du;break;
        }
        case 0x4204CA3Du: { // cmp dword ptr [eax], 0
            compare_memory(R::Eax,0x0u,0x0u,false);pc=0x4204CA40u;break;
        }
        case 0x4204CA40u: { // jne 0x4204ca9b
            pc=zero()?0x4204CA42u:0x4204CA9Bu;break;
        }
        case 0x4204CA42u: { // mov eax, dword ptr [esi + 0x84]
            load(R::Eax,R::Esi,0x84u,false);pc=0x4204CA48u;break;
        }
        case 0x4204CA48u: { // test eax, eax
            test_register(R::Eax);pc=0x4204CA4Au;break;
        }
        case 0x4204CA4Au: { // je 0x4204ca64
            pc=zero()?0x4204CA64u:0x4204CA4Cu;break;
        }
        case 0x4204CA4Cu: { // cmp dword ptr [eax], 0
            compare_memory(R::Eax,0x0u,0x0u,false);pc=0x4204CA4Fu;break;
        }
        case 0x4204CA4Fu: { // jne 0x4204ca64
            pc=zero()?0x4204CA51u:0x4204CA64u;break;
        }
        case 0x4204CA51u: { // push eax
            push_register(R::Eax);pc=0x4204CA52u;break;
        }
        case 0x4204CA52u: { // call 0x4203d838
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4203D838u,cpu,fp,conditions,components);pc=0x4204CA57u;break;
        }
        case 0x4204CA57u: { // push dword ptr [esi + 0x88]
            push_memory(R::Esi,0x88u,false);pc=0x4204CA5Du;break;
        }
        case 0x4204CA5Du: { // call 0x4204d016
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4204D016u,cpu,fp,conditions,components);pc=0x4204CA62u;break;
        }
        case 0x4204CA62u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x4204CA63u;break;
        }
        case 0x4204CA63u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x4204CA64u;break;
        }
        case 0x4204CA64u: { // mov eax, dword ptr [esi + 0x80]
            load(R::Eax,R::Esi,0x80u,false);pc=0x4204CA6Au;break;
        }
        case 0x4204CA6Au: { // test eax, eax
            test_register(R::Eax);pc=0x4204CA6Cu;break;
        }
        case 0x4204CA6Cu: { // je 0x4204ca86
            pc=zero()?0x4204CA86u:0x4204CA6Eu;break;
        }
        case 0x4204CA6Eu: { // cmp dword ptr [eax], 0
            compare_memory(R::Eax,0x0u,0x0u,false);pc=0x4204CA71u;break;
        }
        case 0x4204CA71u: { // jne 0x4204ca86
            pc=zero()?0x4204CA73u:0x4204CA86u;break;
        }
        case 0x4204CA73u: { // push eax
            push_register(R::Eax);pc=0x4204CA74u;break;
        }
        case 0x4204CA74u: { // call 0x4203d838
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4203D838u,cpu,fp,conditions,components);pc=0x4204CA79u;break;
        }
        case 0x4204CA79u: { // push dword ptr [esi + 0x88]
            push_memory(R::Esi,0x88u,false);pc=0x4204CA7Fu;break;
        }
        case 0x4204CA7Fu: { // call 0x4204d331
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4204D331u,cpu,fp,conditions,components);pc=0x4204CA84u;break;
        }
        case 0x4204CA84u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x4204CA85u;break;
        }
        case 0x4204CA85u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x4204CA86u;break;
        }
        case 0x4204CA86u: { // push dword ptr [esi + 0x7c]
            push_memory(R::Esi,0x7Cu,false);pc=0x4204CA89u;break;
        }
        case 0x4204CA89u: { // call 0x4203d838
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4203D838u,cpu,fp,conditions,components);pc=0x4204CA8Eu;break;
        }
        case 0x4204CA8Eu: { // push dword ptr [esi + 0x88]
            push_memory(R::Esi,0x88u,false);pc=0x4204CA94u;break;
        }
        case 0x4204CA94u: { // call 0x4203d838
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4203D838u,cpu,fp,conditions,components);pc=0x4204CA99u;break;
        }
        case 0x4204CA99u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x4204CA9Au;break;
        }
        case 0x4204CA9Au: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x4204CA9Bu;break;
        }
        case 0x4204CA9Bu: { // mov eax, dword ptr [esi + 0x8c]
            load(R::Eax,R::Esi,0x8Cu,false);pc=0x4204CAA1u;break;
        }
        case 0x4204CAA1u: { // test eax, eax
            test_register(R::Eax);pc=0x4204CAA3u;break;
        }
        case 0x4204CAA3u: { // je 0x4204caea
            pc=zero()?0x4204CAEAu:0x4204CAA5u;break;
        }
        case 0x4204CAA5u: { // cmp dword ptr [eax], 0
            compare_memory(R::Eax,0x0u,0x0u,false);pc=0x4204CAA8u;break;
        }
        case 0x4204CAA8u: { // jne 0x4204caea
            pc=zero()?0x4204CAAAu:0x4204CAEAu;break;
        }
        case 0x4204CAAAu: { // mov eax, dword ptr [esi + 0x90]
            load(R::Eax,R::Esi,0x90u,false);pc=0x4204CAB0u;break;
        }
        case 0x4204CAB0u: { // sub eax, 0xfe
            arithmetic(R::Eax,0xFEu,false);pc=0x4204CAB5u;break;
        }
        case 0x4204CAB5u: { // push eax
            push_register(R::Eax);pc=0x4204CAB6u;break;
        }
        case 0x4204CAB6u: { // call 0x4203d838
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4203D838u,cpu,fp,conditions,components);pc=0x4204CABBu;break;
        }
        case 0x4204CABBu: { // mov eax, dword ptr [esi + 0x94]
            load(R::Eax,R::Esi,0x94u,false);pc=0x4204CAC1u;break;
        }
        case 0x4204CAC1u: { // mov edi, 0x80
            set(R::Edi,0x80u);pc=0x4204CAC6u;break;
        }
        case 0x4204CAC6u: { // sub eax, edi
            arithmetic(R::Eax,R::Edi,false);pc=0x4204CAC8u;break;
        }
        case 0x4204CAC8u: { // push eax
            push_register(R::Eax);pc=0x4204CAC9u;break;
        }
        case 0x4204CAC9u: { // call 0x4203d838
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4203D838u,cpu,fp,conditions,components);pc=0x4204CACEu;break;
        }
        case 0x4204CACEu: { // mov eax, dword ptr [esi + 0x98]
            load(R::Eax,R::Esi,0x98u,false);pc=0x4204CAD4u;break;
        }
        case 0x4204CAD4u: { // sub eax, edi
            arithmetic(R::Eax,R::Edi,false);pc=0x4204CAD6u;break;
        }
        case 0x4204CAD6u: { // push eax
            push_register(R::Eax);pc=0x4204CAD7u;break;
        }
        case 0x4204CAD7u: { // call 0x4203d838
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4203D838u,cpu,fp,conditions,components);pc=0x4204CADCu;break;
        }
        case 0x4204CADCu: { // push dword ptr [esi + 0x8c]
            push_memory(R::Esi,0x8Cu,false);pc=0x4204CAE2u;break;
        }
        case 0x4204CAE2u: { // call 0x4203d838
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4203D838u,cpu,fp,conditions,components);pc=0x4204CAE7u;break;
        }
        case 0x4204CAE7u: { // add esp, 0x10
            arithmetic(R::Esp,0x10u,true);pc=0x4204CAEAu;break;
        }
        case 0x4204CAEAu: { // push dword ptr [esi + 0x9c]
            push_memory(R::Esi,0x9Cu,false);pc=0x4204CAF0u;break;
        }
        case 0x4204CAF0u: { // call 0x4204cbb3
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4204CBB3u,cpu,fp,conditions,components);pc=0x4204CAF5u;break;
        }
        case 0x4204CAF5u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x4204CAF6u;break;
        }
        case 0x4204CAF6u: { // push 6
            push_literal(0x6u);pc=0x4204CAF8u;break;
        }
        case 0x4204CAF8u: { // pop eax
            set(R::Eax,cpu.pop_word());pc=0x4204CAF9u;break;
        }
        case 0x4204CAF9u: { // lea ebx, [esi + 0xa0]
            lea(R::Ebx,R::Esi,0xA0u);pc=0x4204CAFFu;break;
        }
        case 0x4204CAFFu: { // mov dword ptr [ebp - 4], eax
            store(R::Ebp,0xFFFFFFFCu,R::Eax,true);pc=0x4204CB02u;break;
        }
        case 0x4204CB02u: { // lea edi, [esi + 0x28]
            lea(R::Edi,R::Esi,0x28u);pc=0x4204CB05u;break;
        }
        case 0x4204CB05u: { // cmp dword ptr [edi - 8], 0x424ae198
            compare_memory(R::Edi,0xFFFFFFF8u,0x424AE198u,false);pc=0x4204CB0Cu;break;
        }
        case 0x4204CB0Cu: { // je 0x4204cb2b
            pc=zero()?0x4204CB2Bu:0x4204CB0Eu;break;
        }
        case 0x4204CB0Eu: { // mov eax, dword ptr [edi]
            load(R::Eax,R::Edi,0x0u,false);pc=0x4204CB10u;break;
        }
        case 0x4204CB10u: { // test eax, eax
            test_register(R::Eax);pc=0x4204CB12u;break;
        }
        case 0x4204CB12u: { // je 0x4204cb28
            pc=zero()?0x4204CB28u:0x4204CB14u;break;
        }
        case 0x4204CB14u: { // cmp dword ptr [eax], 0
            compare_memory(R::Eax,0x0u,0x0u,false);pc=0x4204CB17u;break;
        }
        case 0x4204CB17u: { // jne 0x4204cb28
            pc=zero()?0x4204CB19u:0x4204CB28u;break;
        }
        case 0x4204CB19u: { // push eax
            push_register(R::Eax);pc=0x4204CB1Au;break;
        }
        case 0x4204CB1Au: { // call 0x4203d838
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4203D838u,cpu,fp,conditions,components);pc=0x4204CB1Fu;break;
        }
        case 0x4204CB1Fu: { // push dword ptr [ebx]
            push_memory(R::Ebx,0x0u,false);pc=0x4204CB21u;break;
        }
        case 0x4204CB21u: { // call 0x4203d838
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4203D838u,cpu,fp,conditions,components);pc=0x4204CB26u;break;
        }
        case 0x4204CB26u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x4204CB27u;break;
        }
        case 0x4204CB27u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x4204CB28u;break;
        }
        case 0x4204CB28u: { // mov eax, dword ptr [ebp - 4]
            load(R::Eax,R::Ebp,0xFFFFFFFCu,true);pc=0x4204CB2Bu;break;
        }
        case 0x4204CB2Bu: { // cmp dword ptr [edi - 0xc], 0
            compare_memory(R::Edi,0xFFFFFFF4u,0x0u,false);pc=0x4204CB2Fu;break;
        }
        case 0x4204CB2Fu: { // je 0x4204cb47
            pc=zero()?0x4204CB47u:0x4204CB31u;break;
        }
        case 0x4204CB31u: { // mov eax, dword ptr [edi - 4]
            load(R::Eax,R::Edi,0xFFFFFFFCu,false);pc=0x4204CB34u;break;
        }
        case 0x4204CB34u: { // test eax, eax
            test_register(R::Eax);pc=0x4204CB36u;break;
        }
        case 0x4204CB36u: { // je 0x4204cb44
            pc=zero()?0x4204CB44u:0x4204CB38u;break;
        }
        case 0x4204CB38u: { // cmp dword ptr [eax], 0
            compare_memory(R::Eax,0x0u,0x0u,false);pc=0x4204CB3Bu;break;
        }
        case 0x4204CB3Bu: { // jne 0x4204cb44
            pc=zero()?0x4204CB3Du:0x4204CB44u;break;
        }
        case 0x4204CB3Du: { // push eax
            push_register(R::Eax);pc=0x4204CB3Eu;break;
        }
        case 0x4204CB3Eu: { // call 0x4203d838
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4203D838u,cpu,fp,conditions,components);pc=0x4204CB43u;break;
        }
        case 0x4204CB43u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x4204CB44u;break;
        }
        case 0x4204CB44u: { // mov eax, dword ptr [ebp - 4]
            load(R::Eax,R::Ebp,0xFFFFFFFCu,true);pc=0x4204CB47u;break;
        }
        case 0x4204CB47u: { // add ebx, 4
            arithmetic(R::Ebx,0x4u,true);pc=0x4204CB4Au;break;
        }
        case 0x4204CB4Au: { // add edi, 0x10
            arithmetic(R::Edi,0x10u,true);pc=0x4204CB4Du;break;
        }
        case 0x4204CB4Du: { // sub eax, 1
            arithmetic(R::Eax,0x1u,false);pc=0x4204CB50u;break;
        }
        case 0x4204CB50u: { // mov dword ptr [ebp - 4], eax
            store(R::Ebp,0xFFFFFFFCu,R::Eax,true);pc=0x4204CB53u;break;
        }
        case 0x4204CB53u: { // jne 0x4204cb05
            pc=zero()?0x4204CB55u:0x4204CB05u;break;
        }
        case 0x4204CB55u: { // push esi
            push_register(R::Esi);pc=0x4204CB56u;break;
        }
        case 0x4204CB56u: { // call 0x4203d838
            FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE::call_direct(pc,0x4203D838u,cpu,fp,conditions,components);pc=0x4204CB5Bu;break;
        }
        case 0x4204CB5Bu: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x4204CB5Cu;break;
        }
        case 0x4204CB5Cu: { // pop edi
            set(R::Edi,cpu.pop_word());pc=0x4204CB5Du;break;
        }
        case 0x4204CB5Du: { // pop esi
            set(R::Esi,cpu.pop_word());pc=0x4204CB5Eu;break;
        }
        case 0x4204CB5Eu: { // pop ebx
            set(R::Ebx,cpu.pop_word());pc=0x4204CB5Fu;break;
        }
        case 0x4204CB5Fu: { // leave
            cpu.reg(R::Esp)=cpu.reg(R::Ebp);set(R::Ebp,cpu.pop_word());pc=0x4204CB60u;break;
        }
        case 0x4204CB60u: { // ret
            cpu.return_from_closed(entered.return_eip,0);return;
        }
        default:unsupported("cleanup source reached an unselected row");
    }}}
};
} // namespace
void apply_runtime_math_context_nested_cleanup_4204ca19_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
    CandidateNativeConditionState& conditions,const RuntimeMathErrorContextComposedSourceNativeComponents& components){
    ComposedNestedCleanupSource(call,cpu,fp,conditions,components).run();
}
} // namespace fc
