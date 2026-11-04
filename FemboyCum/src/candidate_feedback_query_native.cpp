#include "fc/candidate_feedback_query_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_native_cookie.hpp"
#include <array>
#include <bit>

#ifndef FC_FEEDBACK_QUERY_SOURCE_TRACE
#define FC_FEEDBACK_QUERY_SOURCE_TRACE(va) ((void)0)
#endif
namespace fc {
namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* reason){throw UnsupportedCandidateNativeAbiPath(reason);}
class QuerySource {
public:
    QuerySource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
        CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
        CandidateEntryCollectionEffects& common,CandidateFeedbackQueryNativeEffects& effects,
        WrapperInstructionOperands& operands)
        :call(call),cpu(cpu),fp(fp),flags(flags),common(common),effects(effects),operands(operands){
        (void)cpu.primitive_context(call);
        if(g(R::Esp)!=call.entry_esp)unsupported("query entry ESP differs from issued CALL");
    }
    void run();
private:
    CandidateNativeCallBoundary call;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;CandidateEntryCollectionEffects& common;
    CandidateFeedbackQueryNativeEffects& effects;WrapperInstructionOperands& operands;
    U g(R r){return cpu.reg(r).read();}
    void set(R r,U value){cpu.define_register(r,value);}
    void copy(R to,R from){cpu.reg(to)=cpu.reg(from);}
    U word(U address,bool stack){
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4)unsupported("query consumed short DWORD");
        U out{};for(U i=0;i<4;++i)out|=U(bytes[i])<<(i*8u);return out;
    }
    void put_stack(U address,U value){
        std::array<std::uint8_t,4> bytes{};
        for(U i=0;i<4;++i)bytes[i]=static_cast<std::uint8_t>(value>>(i*8u));
        cpu.write_stack_bytes(address,bytes);
    }
    void arithmetic(U left,U right,U out,bool addition){
        const bool carry=addition?W(left)+right>0xFFFFFFFFull:left<right;
        const bool overflow=addition?((~(left^right)&(left^out)&0x80000000u)!=0):(((left^right)&(left^out)&0x80000000u)!=0);
        const U value=(carry?CF:0)|(overflow?OF:0)|(out==0?ZF:0)|((out&0x80000000u)?SF:0)|
            (((left^right^out)&0x10u)?AF:0)|((std::popcount(out&0xFFu)%2==0)?PF:0);
        flags.apply({All,value,0});
    }
    void add(R r,U right){const U left=g(r),out=left+right;set(r,out);arithmetic(left,right,out,true);}
    void sub(R r,U right){const U left=g(r),out=left-right;set(r,out);arithmetic(left,right,out,false);}
    void bit_xor(R r,U right){
        const U out=g(r)^right;set(r,out);
        const U value=(out==0?ZF:0)|((out&0x80000000u)?SF:0)|((std::popcount(out&0xFFu)%2==0)?PF:0);
        flags.apply({All&~AF,value,AF});
    }
    void rotate_eax(U count){
        const U out=std::rotr(g(R::Eax),static_cast<int>(count));set(R::Eax,out);
        flags.apply({CF,(out&0x80000000u)?CF:0,OF});
    }
    void invoke(bool second,U site,U table,U target){
        const auto child=cpu.begin_call(site,3);
        CandidateNativeOpaqueFpCall guard(child,cpu,fp,flags);
        CandidateNativePrimitiveEntry entry(child,cpu);
        if(second)effects.virtual20_from_target(entry,guard.context().entry_fp,table,target);
        else effects.virtual28_from_target(entry,guard.context().entry_fp,table,target);
        guard.complete();
    }
};
void QuerySource::run(){
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A10u);cpu.push_word(g(R::Edi));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A11u);cpu.push_word(g(R::Esi));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A12u);sub(R::Esp,0xCu);
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A15u);set(R::Eax,word(0x42262700u,false));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A1Au);bit_xor(R::Eax,g(R::Esp));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A1Cu);put_stack(g(R::Esp)+8u,g(R::Eax));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A20u);set(R::Eax,common.peb_object());
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A26u);set(R::Edx,word(g(R::Eax)+0xA8u,false));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A2Cu);add(R::Edx,word(g(R::Eax)+0xA4u,false));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A32u);add(R::Edx,word(g(R::Eax)+0xB8u,false));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A38u);add(R::Edx,word(g(R::Eax)+0xBCu,false));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A3Eu);add(R::Edx,word(g(R::Eax)+0x64u,false));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A41u);set(R::Esi,word(g(R::Esp)+0x18u,true));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A45u);set(R::Eax,0x395183A7u);
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A4Au);rotate_eax(2);
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A4Du);/* ROR EBX,32: effective count zero; no GP or flag acquisition. */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A50u);sub(R::Eax,0x7989F123u);
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A55u);add(R::Eax,0x5C01A775u);
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A5Au);rotate_eax(16);
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A5Du);/* ROR ECX,32: no operation. */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A60u);sub(R::Eax,0x173BB0ACu);
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A65u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A66u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A67u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A68u);put_stack(g(R::Esp),g(R::Eax));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A6Bu);{const U left=word(g(R::Esp),true),right=g(R::Edx);arithmetic(left,right,left-right,false);}
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A6Eu);if((flags.read(ZF)&ZF)==0)unsupported("query PEB guard-mismatch successor unsupported");
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A97u);set(R::Eax,operands.instruction_operand_word(0x41B72A98u));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A9Cu);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A9Du);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A9Eu);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72A9Fu);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AA0u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AA1u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AA2u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AA3u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AA4u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AA5u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AA6u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AA7u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AA8u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AA9u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AAAu);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AABu);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AACu);/* ROR EDI,32: no operation. */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AAFu);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AB0u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AB1u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AB2u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AB3u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AB4u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AB5u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AB6u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AB7u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AB8u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AB9u);/* native NOP */
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72ABAu);put_stack(g(R::Esp)+4u,g(R::Eax));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72ABEu);set(R::Edi,word(g(R::Esp)+4u,true));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AC2u);set(R::Eax,word(g(R::Ecx)+8u,false));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AC5u);add(R::Ecx,8u);
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AC8u);{const U table=g(R::Eax),target=word(table+0x28u,false);invoke(false,0x41B72AC8u,table,target);}
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72ACBu);set(R::Edx,word(g(R::Edi),false));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72ACDu);copy(R::Ecx,R::Edi);
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72ACFu);cpu.push_word(g(R::Esi));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AD0u);cpu.push_word(g(R::Eax));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AD1u);{const U table=g(R::Edx),target=word(table+0x20u,false);invoke(true,0x41B72AD1u,table,target);}
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AD4u);set(R::Ecx,word(g(R::Esp)+8u,true));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AD8u);bit_xor(R::Ecx,g(R::Esp));
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72ADAu);{const auto child=cpu.begin_call(0x41B72ADAu,5);flags.apply({0,0,All});check_candidate_cookie_with_abi_ordinary(child,cpu);}
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72ADFu);copy(R::Eax,R::Esi);
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AE1u);add(R::Esp,0xCu);
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AE4u);set(R::Esi,cpu.pop_word());
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AE5u);set(R::Edi,cpu.pop_word());
    FC_FEEDBACK_QUERY_SOURCE_TRACE(0x41B72AE6u);cpu.return_from_closed(call.return_eip,4);
}
} // namespace
void query_candidate_feedback_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateEntryCollectionEffects& common,CandidateFeedbackQueryNativeEffects& effects,
    WrapperInstructionOperands& operands){
    QuerySource(call,cpu,fp,flags,common,effects,operands).run();
}
} // namespace fc
