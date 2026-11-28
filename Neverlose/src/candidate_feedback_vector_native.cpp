#include "fc/candidate_feedback_vector_native.hpp"
#include <array>
#include <bit>

#ifndef FC_FEEDBACK_VECTOR_NATIVE_TRACE
#define FC_FEEDBACK_VECTOR_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
class VectorSource {
    CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;CandidateNativeConditionState& flags;
    CandidatePointerInsertNativeComponents& components;
    U g(R r){return cpu.reg(r).read();}
    void set(R r,U value){cpu.define_register(r,value);}
    U load(U address,bool stack=false){
        const auto b=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(b.size()!=4)throw UnsupportedCandidateNativeAbiPath("feedback vector short current DWORD");
        U value=0;for(U n=0;n<4;++n)value|=U(b[n])<<(8*n);return value;
    }
    void store(U address,U value){
        std::array<std::uint8_t,4>b{};for(U n=0;n<4;++n)b[n]=std::uint8_t(value>>(8*n));
        cpu.storage().write_bytes(address,b);
    }
    void arithmetic(U a,U b,U out,bool addition){
        const bool carry=addition?W(a)+b>0xFFFFFFFFull:a<b;
        const bool overflow=addition?((~(a^b)&(a^out)&0x80000000u)!=0):(((a^b)&(a^out)&0x80000000u)!=0);
        flags.apply({All,(carry?CF:0)|(overflow?OF:0)|(out==0?ZF:0)|((out&0x80000000u)?SF:0)|
            ((a^b^out)&AF)|((std::popcount(out&0xFFu)%2==0)?PF:0),0});
    }
    void compare(U a,U b){arithmetic(a,b,a-b,false);}
    void logical(U value){flags.apply({All&~AF,(value==0?ZF:0)|((value&0x80000000u)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});}
    void add(R r,U value){const U a=g(r),out=a+value;set(r,out);arithmetic(a,value,out,true);}
    void sub(R r,U value){const U a=g(r),out=a-value;set(r,out);arithmetic(a,value,out,false);}
    bool equal(){return flags.read(ZF)!=0;}bool below(){return flags.read(CF)!=0;}
    void invoke(bool invalid,U site){
        const auto call=cpu.begin_call(site,5);CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);
        CandidateNativePrimitiveEntry entry(call,cpu);
        if(invalid)components.effects.invalid_header_42028cef(entry,joint.context().entry_fp);
        else components.effects.release_41da7be5(entry,joint.context().entry_fp);
        joint.complete();
    }
public:
    VectorSource(const CandidateNativeCallBoundary& p,CandidateNativeAbiState& c,
        CandidateNativeFpState& f,CandidateNativeConditionState& condition,CandidatePointerInsertNativeComponents& parts)
        :parent(p),cpu(c),fp(f),flags(condition),components(parts){
        (void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)throw UnsupportedCandidateNativeAbiPath("feedback vector entry ESP differs from issued CALL");
    }
    void append(){
#define ROW(va) FC_FEEDBACK_VECTOR_NATIVE_TRACE(va,cpu,fp,flags)
        ROW(0x41335240u);set(R::Edx,load(g(R::Esp)+4,true));
        ROW(0x41335244u);set(R::Eax,load(g(R::Ecx)+4));
        ROW(0x41335247u);compare(g(R::Eax),load(g(R::Ecx)+8));
        ROW(0x4133524Au);if(equal())goto full;
        ROW(0x4133524Cu);set(R::Edx,load(g(R::Edx)));
        ROW(0x4133524Eu);store(g(R::Eax),g(R::Edx));
        ROW(0x41335250u);{const U address=g(R::Ecx)+4,a=load(address),out=a+4;store(address,out);arithmetic(a,4,out,true);}
        ROW(0x41335254u);cpu.return_from_closed(parent.return_eip,4);return;
    full:
        ROW(0x41335257u);cpu.push_word(g(R::Edx));
        ROW(0x41335258u);cpu.push_word(g(R::Eax));
        ROW(0x41335259u);{const auto call=cpu.begin_call(0x41335259,5);insert_candidate_entry_pointer_with_abi_ordinary(call,cpu,fp,flags,components);}
        ROW(0x4133525Eu);cpu.return_from_closed(parent.return_eip,4);
#undef ROW
    }
    void destroy(){
#define ROW(va) FC_FEEDBACK_VECTOR_NATIVE_TRACE(va,cpu,fp,flags)
        ROW(0x412A25C0u);cpu.push_word(g(R::Esi));
        ROW(0x412A25C1u);cpu.reg(R::Esi)=cpu.reg(R::Ecx);
        ROW(0x412A25C3u);set(R::Ecx,load(g(R::Ecx)));
        ROW(0x412A25C5u);logical(g(R::Ecx));
        ROW(0x412A25C7u);if(equal())goto finish;
        ROW(0x412A25C9u);set(R::Eax,load(g(R::Esi)+8));
        ROW(0x412A25CCu);sub(R::Eax,g(R::Ecx));
        ROW(0x412A25CEu);compare(g(R::Eax),0x1000);
        ROW(0x412A25D3u);if(below())goto release;
        ROW(0x412A25D5u);set(R::Edx,load(g(R::Ecx)-4));
        ROW(0x412A25D8u);add(R::Ecx,0xFFFFFFFC);
        ROW(0x412A25DBu);sub(R::Ecx,g(R::Edx));
        ROW(0x412A25DDu);compare(g(R::Ecx),0x20);
        ROW(0x412A25E0u);if(!below())goto invalid;
        ROW(0x412A25E2u);add(R::Eax,0x23);
        ROW(0x412A25E5u);cpu.reg(R::Ecx)=cpu.reg(R::Edx);
    release:
        ROW(0x412A25E7u);cpu.push_word(g(R::Eax));
        ROW(0x412A25E8u);cpu.push_word(g(R::Ecx));
        ROW(0x412A25E9u);invoke(false,0x412A25E9);
        ROW(0x412A25EEu);add(R::Esp,8);
        ROW(0x412A25F1u);store(g(R::Esi),0);
        ROW(0x412A25F7u);store(g(R::Esi)+4,0);
        ROW(0x412A25FEu);store(g(R::Esi)+8,0);
    finish:
        ROW(0x412A2605u);set(R::Esi,cpu.pop_word());
        ROW(0x412A2606u);cpu.return_from_closed(parent.return_eip,0);return;
    invalid:
        ROW(0x412A2607u);invoke(true,0x412A2607);
        ROW(0x412A260Cu);throw UnsupportedCandidateNativeAbiPath("feedback vector reached native INT3; OS continuation outside source scope");
#undef ROW
    }
};
}
void append_candidate_entry_pointer_with_abi_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidatePointerInsertNativeComponents& components){VectorSource(call,cpu,fp,flags,components).append();}
void destroy_candidate_entry_pointer_vector_with_abi_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidatePointerInsertNativeComponents& components){VectorSource(call,cpu,fp,flags,components).destroy();}
}
