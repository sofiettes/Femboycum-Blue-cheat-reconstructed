#include "fc/candidate_entity_handle_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_native_cookie.hpp"
#include <array>
#include <bit>
#ifndef FC_ENTITY_HANDLE_NATIVE_TRACE
#define FC_ENTITY_HANDLE_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
class EntityHandleSource {
    CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;CandidateNativeConditionState& flags;
    CandidateEntryCollectionEffects& common;CandidateEntityHandleNativeEffects& effects;
    WrapperInstructionOperands& operands;
    U g(R r){return cpu.reg(r).read();}
    void set(R r,U value){cpu.define_register(r,value);}
    void copy(R to,R from){cpu.reg(to)=cpu.reg(from);}
    U load(U address,bool stack=false){
        const auto b=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(b.size()!=4)throw UnsupportedCandidateNativeAbiPath("entity handle short DWORD");
        U value=0;for(U n=0;n<4;++n)value|=U(b[n])<<(n*8u);return value;
    }
    void store(U address,U value,bool stack=false){
        std::array<std::uint8_t,4> b{};for(U n=0;n<4;++n)b[n]=static_cast<std::uint8_t>(value>>(n*8u));
        if(stack)cpu.write_stack_bytes(address,b);else cpu.storage().write_bytes(address,b);
    }
    void arithmetic(U left,U right,U out,bool addition){
        const bool carry=addition?W(left)+right>0xFFFFFFFFull:left<right;
        const bool overflow=addition?((~(left^right)&(left^out)&0x80000000u)!=0):(((left^right)&(left^out)&0x80000000u)!=0);
        flags.apply({All,(carry?CF:0)|(overflow?OF:0)|(out==0?ZF:0)|((out&0x80000000u)?SF:0)|
            ((left^right^out)&AF)|((std::popcount(out&0xFFu)%2==0)?PF:0),0});
    }
    void add(R r,U value){const U left=g(r),out=left+value;set(r,out);arithmetic(left,value,out,true);}
    void sub(R r,U value){const U left=g(r),out=left-value;set(r,out);arithmetic(left,value,out,false);}
    void xor_word(R r,U value){
        const U out=g(r)^value;set(r,out);flags.apply({All&~AF,(out==0?ZF:0)|((out&0x80000000u)?SF:0)|
            ((std::popcount(out&0xFFu)%2==0)?PF:0),AF});
    }
public:
    EntityHandleSource(const CandidateNativeCallBoundary& p,CandidateNativeAbiState& c,CandidateNativeFpState& f,
        CandidateNativeConditionState& conditions,CandidateEntryCollectionEffects& co,
        CandidateEntityHandleNativeEffects& e,WrapperInstructionOperands& o)
        :parent(p),cpu(c),fp(f),flags(conditions),common(co),effects(e),operands(o){
        (void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)
            throw UnsupportedCandidateNativeAbiPath("entity handle entry ESP differs from CALL");
    }
    void run(){
#define ROW(va) FC_ENTITY_HANDLE_NATIVE_TRACE(va,cpu,fp,flags)
        ROW(0x413130E0u);cpu.push_word(g(R::Ebp));
        ROW(0x413130E1u);copy(R::Ebp,R::Esp);
        ROW(0x413130E3u);cpu.push_word(g(R::Esi));
        ROW(0x413130E4u);sub(R::Esp,0xCu);
        ROW(0x413130E7u);set(R::Eax,load(0x42262700u));
        ROW(0x413130ECu);xor_word(R::Eax,g(R::Ebp));
        ROW(0x413130EEu);store(g(R::Ebp)-8u,g(R::Eax),true);
        ROW(0x413130F1u);set(R::Eax,common.peb_object());
        ROW(0x413130F7u);set(R::Edx,load(g(R::Eax)+0xA8u));
        ROW(0x413130FDu);add(R::Edx,load(g(R::Eax)+0xA4u));
        ROW(0x41313103u);add(R::Edx,load(g(R::Eax)+0xB8u));
        ROW(0x41313109u);add(R::Edx,load(g(R::Eax)+0xBCu));
        ROW(0x4131310Fu);add(R::Edx,load(g(R::Eax)+0x64u));
        ROW(0x41313112u);set(R::Eax,0xBD2C7ECBu);
        ROW(0x41313117u);{const U out=std::rotr(g(R::Eax),8);set(R::Eax,out);flags.apply({CF,(out&0x80000000u)?CF:0,OF});}
        ROW(0x4131311Au);xor_word(R::Eax,0x489493E8u);
        ROW(0x4131311Fu);sub(R::Eax,0x43F4248Au);
        ROW(0x41313124u);sub(R::Eax,0x6A880AA7u);
        ROW(0x41313129u);/* ROR EDX,32 has effective count zero. */
        ROW(0x4131312Cu);add(R::Eax,0x2B526FBBu);
        ROW(0x41313131u);ROW(0x41313132u);ROW(0x41313133u);ROW(0x41313134u);
        ROW(0x41313135u);store(g(R::Ebp)-0x10u,g(R::Eax),true);
        ROW(0x41313138u);{const U left=load(g(R::Ebp)-0x10u,true),right=g(R::Edx);arithmetic(left,right,left-right,false);}
        ROW(0x4131313Bu);if(!flags.read(ZF))throw UnsupportedCandidateNativeAbiPath("entity handle PEB guard alternative unsupported");
        ROW(0x41313164u);set(R::Eax,operands.instruction_operand_word(0x41313165u));
        // Successful wrapper setup replaces these26 bytes with NOPs.
        ROW(0x41313169u);ROW(0x4131316Au);ROW(0x4131316Bu);ROW(0x4131316Cu);ROW(0x4131316Du);
        ROW(0x4131316Eu);ROW(0x4131316Fu);ROW(0x41313170u);ROW(0x41313171u);ROW(0x41313172u);
        ROW(0x41313173u);ROW(0x41313174u);ROW(0x41313175u);ROW(0x41313176u);ROW(0x41313177u);
        ROW(0x41313178u);ROW(0x41313179u);ROW(0x4131317Au);ROW(0x4131317Bu);ROW(0x4131317Cu);
        ROW(0x4131317Du);ROW(0x4131317Eu);ROW(0x4131317Fu);ROW(0x41313180u);ROW(0x41313181u);ROW(0x41313182u);
        ROW(0x41313183u);ROW(0x41313184u);ROW(0x41313185u);ROW(0x41313186u);
        ROW(0x41313187u);store(g(R::Ebp)-0xCu,g(R::Eax),true);
        ROW(0x4131318Au);set(R::Eax,load(g(R::Ebp)-0xCu,true));
        ROW(0x4131318Du);cpu.push_word(g(R::Eax));
        ROW(0x4131318Eu);copy(R::Edx,R::Esp);
        ROW(0x41313190u);set(R::Ecx,load(g(R::Ecx)));
        ROW(0x41313192u);store(g(R::Edx),g(R::Ecx));
        ROW(0x41313194u);set(R::Edx,load(g(R::Eax)));
        ROW(0x41313196u);copy(R::Ecx,R::Eax);
        ROW(0x41313198u);{
            const U table=g(R::Edx),target=load(table+0x10u);const auto call=cpu.begin_call(0x41313198u,3);
            CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);
            effects.virtual10_from_target(entry,joint.context().entry_fp,table,target);joint.complete();
        }
        ROW(0x4131319Bu);copy(R::Esi,R::Eax);
        ROW(0x4131319Du);set(R::Ecx,load(g(R::Ebp)-8u,true));
        ROW(0x413131A0u);xor_word(R::Ecx,g(R::Ebp));
        ROW(0x413131A2u);{const auto call=cpu.begin_call(0x413131A2u,5);check_candidate_cookie_with_abi_ordinary(call,cpu,flags);}
        ROW(0x413131A7u);copy(R::Eax,R::Esi);
        ROW(0x413131A9u);set(R::Esp,g(R::Ebp)-4u);
        ROW(0x413131ACu);set(R::Esi,cpu.pop_word());
        ROW(0x413131ADu);set(R::Ebp,cpu.pop_word());
        ROW(0x413131AEu);cpu.return_from_closed(parent.return_eip,0);
#undef ROW
    }
};
}
void query_candidate_entity_handle_with_shared_fp_baseline_ordinary(const CandidateNativeCallBoundary& parent,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateEntryCollectionEffects& common,CandidateEntityHandleNativeEffects& effects,WrapperInstructionOperands& operands){
    EntityHandleSource(parent,cpu,fp,flags,common,effects,operands).run();
}
}
