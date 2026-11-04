#include "fc/candidate_resource_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#ifndef FC_RESOURCE_SOURCE_TRACE
#define FC_RESOURCE_SOURCE_TRACE(va,cpu,flags) ((void)0)
#endif
namespace fc {
namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
class ResourceSource {
    CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;CandidateEntryStateNativeData& data;
    CandidateResourceCrtNativeEffects& effects;WrapperInstructionOperands& operands;
    U g(R r){return cpu.reg(r).read();}
    void set(R r,U value){cpu.define_register(r,value);}
    U word(U address,bool stack=false){
        const auto b=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(b.size()!=4)unsupported("resource consumed short DWORD");
        U value{};for(U n=0;n<4;++n)value|=U(b[n])<<(n*8u);return value;
    }
    void put(U address,U value,bool stack=false){
        std::array<std::uint8_t,4>b{};for(U n=0;n<4;++n)b[n]=static_cast<std::uint8_t>(value>>(n*8u));
        if(stack)cpu.write_stack_bytes(address,b);else cpu.storage().write_bytes(address,b);
    }
    void arithmetic(U left,U right,bool addition){
        const U out=addition?left+right:left-right;
        const bool carry=addition?W(left)+right>0xFFFFFFFFull:left<right;
        const bool overflow=addition?((~(left^right)&(left^out)&0x80000000u)!=0):(((left^right)&(left^out)&0x80000000u)!=0);
        const U value=(carry?CF:0)|(overflow?OF:0)|(out==0?ZF:0)|((out&0x80000000u)?SF:0)|
            (((left^right^out)&0x10u)?AF:0)|((std::popcount(out&0xFFu)%2==0)?PF:0);
        flags.apply({All,value,0});
    }
    void add_esp(){const U old=g(R::Esp);set(R::Esp,old+4u);arithmetic(old,4,true);}
    void test(U value){flags.apply({All&~AF,(value==0?ZF:0)|((value&0x80000000u)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});}
    void invoke(bool footer,U site){
        const auto child=cpu.begin_call(site,5);
        CandidateNativeOpaqueFpCall guard(child,cpu,fp,flags);
        CandidateNativePrimitiveEntry entry(child,cpu);
        if(footer)effects.thread_footer_41da7ce4(entry,guard.context().entry_fp);
        else effects.thread_header_41da7c6a(entry,guard.context().entry_fp);
        guard.complete();
    }
public:
    ResourceSource(const CandidateNativeCallBoundary& parent,CandidateNativeAbiState& cpu,
        CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateEntryStateNativeData& data,
        CandidateResourceCrtNativeEffects& effects,WrapperInstructionOperands& operands)
        :parent(parent),cpu(cpu),fp(fp),flags(flags),data(data),effects(effects),operands(operands){
        (void)cpu.primitive_context(parent);
        if(g(R::Esp)!=parent.entry_esp)unsupported("resource entry ESP differs from issued CALL");
    }
    void run(){
        FC_RESOURCE_SOURCE_TRACE(0x41B6C670u,cpu,flags);cpu.push_word(g(R::Eax));
        FC_RESOURCE_SOURCE_TRACE(0x41B6C671u,cpu,flags);set(R::Eax,word(0x42515CE0u));
        FC_RESOURCE_SOURCE_TRACE(0x41B6C676u,cpu,flags);set(R::Ecx,word(0x42518540u));
        FC_RESOURCE_SOURCE_TRACE(0x41B6C67Cu,cpu,flags);set(R::Edx,data.tls_array_word_for_fs2c_load(0x41B6C67Cu));
        FC_RESOURCE_SOURCE_TRACE(0x41B6C683u,cpu,flags);set(R::Ecx,word(g(R::Edx)+g(R::Ecx)*4u));
        FC_RESOURCE_SOURCE_TRACE(0x41B6C686u,cpu,flags);arithmetic(g(R::Eax),word(g(R::Ecx)+8u),false);
        FC_RESOURCE_SOURCE_TRACE(0x41B6C68Cu,cpu,flags);
        const U condition=flags.read(ZF|SF|OF);
        if((condition&ZF)==0&&((condition&SF)!=0)==((condition&OF)!=0)){
            FC_RESOURCE_SOURCE_TRACE(0x41B6C69Fu,cpu,flags);cpu.push_word(0x42515CE0u);
            FC_RESOURCE_SOURCE_TRACE(0x41B6C6A4u,cpu,flags);invoke(false,0x41B6C6A4u);
            FC_RESOURCE_SOURCE_TRACE(0x41B6C6A9u,cpu,flags);add_esp();
            FC_RESOURCE_SOURCE_TRACE(0x41B6C6ACu,cpu,flags);arithmetic(word(0x42515CE0u),0xFFFFFFFFu,false);
            FC_RESOURCE_SOURCE_TRACE(0x41B6C6B3u,cpu,flags);
            if((flags.read(ZF)&ZF)!=0){
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6B5u,cpu,flags);set(R::Eax,operands.instruction_operand_word(0x41B6C6B6u));
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6BAu,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6BBu,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6BCu,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6BDu,cpu,flags);/* ROR EDI,32: zero masked count; no demand. */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6C0u,cpu,flags);/* ROR EDX,32: zero masked count; no demand. */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6C3u,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6C4u,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6C5u,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6C6u,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6C7u,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6C8u,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6C9u,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6CAu,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6CBu,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6CCu,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6CDu,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6CEu,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6CFu,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6D0u,cpu,flags);/* ROR EDI,32: no demand or flag change. */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6D3u,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6D4u,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6D5u,cpu,flags);/* NOP */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6D6u,cpu,flags);/* JMP next instruction. */
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6D8u,cpu,flags);put(g(R::Esp),g(R::Eax),true);
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6DBu,cpu,flags);set(R::Eax,word(g(R::Esp),true));
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6DEu,cpu,flags);set(R::Eax,word(g(R::Eax)));
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6E0u,cpu,flags);put(0x42515C80u,g(R::Eax));
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6E5u,cpu,flags);cpu.push_word(0x42515CE0u);
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6EAu,cpu,flags);invoke(true,0x41B6C6EAu);
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6EFu,cpu,flags);add_esp();
                FC_RESOURCE_SOURCE_TRACE(0x41B6C6F2u,cpu,flags);/* JMP warm join. */
            }
        }
        FC_RESOURCE_SOURCE_TRACE(0x41B6C68Eu,cpu,flags);set(R::Eax,word(0x42515C80u));
        FC_RESOURCE_SOURCE_TRACE(0x41B6C693u,cpu,flags);test(g(R::Eax));
        FC_RESOURCE_SOURCE_TRACE(0x41B6C695u,cpu,flags);
        if((flags.read(ZF)&ZF)==0){
            FC_RESOURCE_SOURCE_TRACE(0x41B6C697u,cpu,flags);set(R::Eax,word(g(R::Eax)));
            FC_RESOURCE_SOURCE_TRACE(0x41B6C699u,cpu,flags);set(R::Ecx,cpu.pop_word());
            FC_RESOURCE_SOURCE_TRACE(0x41B6C69Au,cpu,flags);cpu.return_from_closed(parent.return_eip,0);
        }else{
            FC_RESOURCE_SOURCE_TRACE(0x41B6C69Bu,cpu,flags);set(R::Eax,0);test(0);
            FC_RESOURCE_SOURCE_TRACE(0x41B6C69Du,cpu,flags);set(R::Ecx,cpu.pop_word());
            FC_RESOURCE_SOURCE_TRACE(0x41B6C69Eu,cpu,flags);cpu.return_from_closed(parent.return_eip,0);
        }
    }
};
}
void acquire_resource_41b6c670_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& parent,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateEntryStateNativeData& data,CandidateResourceCrtNativeEffects& effects,WrapperInstructionOperands& operands){
    ResourceSource(parent,cpu,fp,flags,data,effects,operands).run();
}
}
