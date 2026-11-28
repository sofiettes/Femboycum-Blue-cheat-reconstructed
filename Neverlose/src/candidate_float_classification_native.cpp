#include "fc/candidate_native_leaf.hpp"
#include "fc/candidate_native_fp.hpp"
#include <bit>
#ifndef FC_FLOAT_CLASSIFICATION_NATIVE_TRACE
#define FC_FLOAT_CLASSIFICATION_NATIVE_TRACE(va,cpu,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
class ClassificationSource {
    CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeConditionState& flags;
    U g(R r){return cpu.reg(r).read();}U low(R r,U mask){return cpu.reg(r).read_masked(mask);}
    void set(R r,U value){cpu.define_register(r,value);}
    U load(U address,U count,bool stack){const auto b=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);if(b.size()!=count)throw UnsupportedCandidateNativeAbiPath("classification short source operand");U value=0;for(U n=0;n<count;++n)value|=U(b[n])<<(8*n);return value;}
    void arithmetic(U a,U b,U result,U width,U written=All){const U mask=width==16?0xFFFFu:0xFFFFFFFFu,sign=width==16?0x8000u:0x80000000u;a&=mask;b&=mask;result&=mask;const U value=(a<b?CF:0)|(((a^b)&(a^result)&sign)?OF:0)|(result==0?ZF:0)|((result&sign)?SF:0)|((a^b^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0);flags.apply({written,value&written,0});}
    void compare(U a,U b,U width){arithmetic(a,b,a-b,width);}
    void logical(U value,U width){const U mask=width==8?0xFFu:width==16?0xFFFFu:0xFFFFFFFFu,sign=width==8?0x80u:width==16?0x8000u:0x80000000u;value&=mask;flags.apply({All&~AF,(value==0?ZF:0)|((value&sign)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});}
    bool equal(){return flags.read(ZF)!=0;}
public:
    ClassificationSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& state,CandidateNativeConditionState& conditions):parent(call),cpu(state),flags(conditions){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)throw UnsupportedCandidateNativeAbiPath("classification entryESP differs from issued CALL");}
    void run(){
#define ROW(va) FC_FLOAT_CLASSIFICATION_NATIVE_TRACE(va,cpu,flags)
        ROW(0x42026D1Bu);cpu.reg(R::Edi)=cpu.reg(R::Edi);
        ROW(0x42026D1Du);cpu.push_word(g(R::Ebp));
        ROW(0x42026D1Eu);cpu.reg(R::Ebp)=cpu.reg(R::Esp);
        ROW(0x42026D20u);set(R::Ecx,load(g(R::Ebp)+8,4,true));
        ROW(0x42026D23u);cpu.push_word(g(R::Esi));
        ROW(0x42026D24u);set(R::Esi,0x7F80u);
        ROW(0x42026D29u);set(R::Eax,load(g(R::Ecx)+2,2,false));
        ROW(0x42026D2Du);cpu.reg(R::Edx)=cpu.reg(R::Eax);
        ROW(0x42026D2Fu);{const U result=g(R::Edx)&g(R::Esi);set(R::Edx,result);logical(result,32);}
        ROW(0x42026D31u);compare(low(R::Edx,0xFFFFu),low(R::Esi,0xFFFFu),16);
        ROW(0x42026D34u);set(R::Esi,cpu.pop_word());
        ROW(0x42026D35u);if(!equal())goto finite;
        ROW(0x42026D37u);logical(low(R::Eax,0x7Fu),8);
        ROW(0x42026D39u);if(!equal())goto nan;
        ROW(0x42026D3Bu);compare(load(g(R::Ecx),2,false),0,16);
        ROW(0x42026D3Fu);if(!equal())goto nan;
        ROW(0x42026D41u);set(R::Eax,0);logical(0,32);
        ROW(0x42026D43u);{const U a=g(R::Eax),result=a+1;set(R::Eax,result);const U value=(a==0x7FFFFFFFu?OF:0)|(result==0?ZF:0)|((result&0x80000000u)?SF:0)|((a^1u^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0);flags.apply({All&~CF,value,0});}
        ROW(0x42026D44u);set(R::Ebp,cpu.pop_word());
        ROW(0x42026D45u);cpu.return_from_closed(parent.return_eip,0);return;
    nan:
        ROW(0x42026D46u);cpu.push_word(2);
        ROW(0x42026D48u);set(R::Eax,cpu.pop_word());
        ROW(0x42026D49u);set(R::Ebp,cpu.pop_word());
        ROW(0x42026D4Au);cpu.return_from_closed(parent.return_eip,0);return;
    finite:
        ROW(0x42026D4Bu);logical(low(R::Eax,0xFFFF7FFFu),32);
        ROW(0x42026D50u);if(!equal())goto nonzero;
        ROW(0x42026D52u);compare(load(g(R::Ecx),2,false),0,16);
        ROW(0x42026D56u);if(!equal())goto nonzero;
        ROW(0x42026D58u);set(R::Eax,0);logical(0,32);
        ROW(0x42026D5Au);set(R::Ebp,cpu.pop_word());
        ROW(0x42026D5Bu);cpu.return_from_closed(parent.return_eip,0);return;
    nonzero:
        ROW(0x42026D5Cu);set(R::Eax,0);logical(0,32);
        ROW(0x42026D5Eu);logical(low(R::Edx,0xFFFFu),16);
        ROW(0x42026D61u);cpu.reg(R::Eax).write_masked(0xFFu,equal()?0u:1u);
        ROW(0x42026D64u);{const U a=g(R::Eax),result=a-2;set(R::Eax,result);arithmetic(a,2,result,32);}
        ROW(0x42026D67u);set(R::Ebp,cpu.pop_word());
        ROW(0x42026D68u);cpu.return_from_closed(parent.return_eip,0);
#undef ROW
    }
};
}
void candidate_context_float_classification_with_abi_ordinary(const CandidateNativeCallBoundary& parent,
    CandidateNativeAbiState& cpu,CandidateNativeConditionState& flags){ClassificationSource(parent,cpu,flags).run();}
}
