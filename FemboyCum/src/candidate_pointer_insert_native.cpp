#include "fc/candidate_pointer_insert_native.hpp"
#include <array>
#include <bit>

#ifndef FC_POINTER_INSERT_NATIVE_TRACE
#define FC_POINTER_INSERT_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
class InsertSource {
    CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;CandidateNativeConditionState& flags;
    CandidatePointerInsertNativeComponents& components;
    U g(R r){return cpu.reg(r).read();}
    void set(R r,U value){cpu.define_register(r,value);}
    U load(U address,bool stack=false){
        const auto b=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(b.size()!=4)throw UnsupportedCandidateNativeAbiPath("pointer insertion short current DWORD");
        U value=0;for(U n=0;n<4;++n)value|=U(b[n])<<(8*n);return value;
    }
    void store(U address,U value,bool stack=false){
        std::array<std::uint8_t,4>b{};for(U n=0;n<4;++n)b[n]=std::uint8_t(value>>(8*n));
        if(stack)cpu.write_stack_bytes(address,b);else cpu.storage().write_bytes(address,b);
    }
    void arithmetic(U a,U b,U out,bool addition,U written=All){
        const bool carry=addition?W(a)+b>0xFFFFFFFFull:a<b;
        const bool overflow=addition?((~(a^b)&(a^out)&0x80000000u)!=0):(((a^b)&(a^out)&0x80000000u)!=0);
        flags.apply({written,((carry?CF:0)|(overflow?OF:0)|(out==0?ZF:0)|((out&0x80000000u)?SF:0)|
            ((a^b^out)&AF)|((std::popcount(out&0xFFu)%2==0)?PF:0))&written,0});
    }
    void compare(U a,U b){arithmetic(a,b,a-b,false);}
    void logical(U value){flags.apply({All&~AF,(value==0?ZF:0)|((value&0x80000000u)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});}
    void add(R r,U value){const U a=g(r),out=a+value;set(r,out);arithmetic(a,value,out,true);}
    void sub(R r,U value){const U a=g(r),out=a-value;set(r,out);arithmetic(a,value,out,false);}
    void inc(R r){const U a=g(r),out=a+1;set(r,out);arithmetic(a,1,out,true,All&~CF);}
    void sar2(R r){const U value=g(r),out=(value>>2)|((value&0x80000000u)?0xC0000000u:0u);set(r,out);flags.apply({CF|PF|ZF|SF,((value>>1)&1u)|(out==0?ZF:0)|((out&0x80000000u)?SF:0)|((std::popcount(out&0xFFu)%2==0)?PF:0),AF|OF});}
    void shr1(R r){const U value=g(r),out=value>>1;set(r,out);flags.apply({CF|PF|ZF|SF|OF,(value&1u)|(out==0?ZF:0)|((out&0x80000000u)?SF:0)|((value&0x80000000u)?OF:0)|((std::popcount(out&0xFFu)%2==0)?PF:0),AF});}
    bool equal(){return flags.read(ZF)!=0;}bool below(){return flags.read(CF)!=0;}
    bool above(){return flags.read(CF|ZF)==0;}bool below_equal(){return flags.read(CF|ZF)!=0;}
    enum class External {Allocate,Copy,Release,Length,Invalid};
    void invoke(External algorithm,U site){
        const auto call=cpu.begin_call(site,5);CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);
        CandidateNativePrimitiveEntry entry(call,cpu);const auto& incoming=joint.context().entry_fp;
        switch(algorithm){
        case External::Allocate:components.effects.allocate_41da7b7c(entry,incoming);break;
        case External::Copy:components.effects.copy_4200c9a0(entry,incoming);break;
        case External::Release:components.effects.release_41da7be5(entry,incoming);break;
        case External::Length:components.effects.length_failure_412a24c0(entry,incoming);break;
        case External::Invalid:components.effects.invalid_header_42028cef(entry,incoming);break;
        }
        joint.complete();
    }
public:
    InsertSource(const CandidateNativeCallBoundary& p,CandidateNativeAbiState& c,
        CandidateNativeFpState& f,CandidateNativeConditionState& condition,CandidatePointerInsertNativeComponents& parts)
        :parent(p),cpu(c),fp(f),flags(condition),components(parts){
        (void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)throw UnsupportedCandidateNativeAbiPath("pointer insertion entry ESP differs from issued CALL");
    }
    void run(){
#define ROW(va) FC_POINTER_INSERT_NATIVE_TRACE(va,cpu,fp,flags)
        ROW(0x412F0F50u);cpu.push_word(g(R::Ebp));
        ROW(0x412F0F51u);cpu.push_word(g(R::Ebx));
        ROW(0x412F0F52u);cpu.push_word(g(R::Edi));
        ROW(0x412F0F53u);cpu.push_word(g(R::Esi));
        ROW(0x412F0F54u);sub(R::Esp,0xC);
        ROW(0x412F0F57u);cpu.reg(R::Esi)=cpu.reg(R::Ecx);
        ROW(0x412F0F59u);set(R::Ebp,load(g(R::Ecx)));
        ROW(0x412F0F5Bu);set(R::Edi,load(g(R::Ecx)+4));
        ROW(0x412F0F5Eu);sub(R::Edi,g(R::Ebp));
        ROW(0x412F0F60u);sar2(R::Edi);
        ROW(0x412F0F63u);inc(R::Edi);
        ROW(0x412F0F64u);set(R::Eax,load(g(R::Ecx)+8));
        ROW(0x412F0F67u);sub(R::Eax,g(R::Ebp));
        ROW(0x412F0F69u);sar2(R::Eax);
        ROW(0x412F0F6Cu);cpu.reg(R::Ebx)=cpu.reg(R::Eax);
        ROW(0x412F0F6Eu);shr1(R::Ebx);
        ROW(0x412F0F70u);set(R::Ecx,0x3FFFFFFF);
        ROW(0x412F0F75u);set(R::Edx,0x3FFFFFFF);
        ROW(0x412F0F7Au);sub(R::Edx,g(R::Ebx));
        ROW(0x412F0F7Cu);add(R::Ebx,g(R::Eax));
        ROW(0x412F0F7Eu);compare(g(R::Ebx),g(R::Edi));
        ROW(0x412F0F80u);if(below_equal())cpu.reg(R::Ebx)=cpu.reg(R::Edi);
        ROW(0x412F0F83u);compare(g(R::Eax),g(R::Edx));
        ROW(0x412F0F85u);if(above())cpu.reg(R::Ebx)=cpu.reg(R::Ecx);
        ROW(0x412F0F88u);compare(g(R::Ebx),0x40000000);
        ROW(0x412F0F8Eu);if(!below())goto length_failure;
        ROW(0x412F0F94u);set(R::Eax,g(R::Ebx)*4);
        ROW(0x412F0F9Bu);compare(g(R::Ebx),0x400);
        ROW(0x412F0FA1u);store(g(R::Esp)+8,g(R::Edi),true);
        ROW(0x412F0FA5u);store(g(R::Esp),g(R::Ebp),true);
        ROW(0x412F0FA8u);if(below())goto small_allocation;
        ROW(0x412F0FAAu);compare(g(R::Ebx),0x3FFFFFF8);
        ROW(0x412F0FB0u);if(!below())goto length_failure;
        ROW(0x412F0FB6u);add(R::Eax,0x23);
        ROW(0x412F0FB9u);cpu.push_word(g(R::Eax));
        ROW(0x412F0FBAu);invoke(External::Allocate,0x412F0FBA);
        ROW(0x412F0FBFu);add(R::Esp,4);
        ROW(0x412F0FC2u);set(R::Edi,g(R::Eax)+0x23);
        ROW(0x412F0FC5u);{const U out=g(R::Edi)&0xFFFFFFE0u;set(R::Edi,out);logical(out);}
        ROW(0x412F0FC8u);store(g(R::Edi)-4,g(R::Eax));
        ROW(0x412F0FCBu);goto insert;
    small_allocation:
        ROW(0x412F0FCDu);logical(g(R::Ebx));
        ROW(0x412F0FCFu);if(equal())goto null_allocation;
        ROW(0x412F0FD1u);cpu.push_word(g(R::Eax));
        ROW(0x412F0FD2u);invoke(External::Allocate,0x412F0FD2);
        ROW(0x412F0FD7u);add(R::Esp,4);
        ROW(0x412F0FDAu);cpu.reg(R::Edi)=cpu.reg(R::Eax);
        ROW(0x412F0FDCu);goto insert;
    null_allocation:
        ROW(0x412F0FDEu);set(R::Edi,0);logical(0);
    insert:
        ROW(0x412F0FE0u);set(R::Eax,load(g(R::Esp)+0x24,true));
        ROW(0x412F0FE4u);set(R::Ebp,load(g(R::Esp)+0x20,true));
        ROW(0x412F0FE8u);cpu.reg(R::Ecx)=cpu.reg(R::Ebp);
        ROW(0x412F0FEAu);sub(R::Ecx,load(g(R::Esp),true));
        ROW(0x412F0FEDu);sar2(R::Ecx);
        ROW(0x412F0FF0u);set(R::Edx,g(R::Edi)+g(R::Ecx)*4);
        ROW(0x412F0FF3u);set(R::Eax,load(g(R::Eax)));
        ROW(0x412F0FF5u);store(g(R::Edi)+g(R::Ecx)*4,g(R::Eax));
        ROW(0x412F0FF8u);{const U left=load(g(R::Esi)+4);const U right=g(R::Ebp);compare(left,right);}
        ROW(0x412F0FFBu);store(g(R::Esp),g(R::Edx),true);
        ROW(0x412F0FFEu);if(equal())goto copy_prefix_only;
        ROW(0x412F1000u);set(R::Eax,g(R::Edx)+4);
        ROW(0x412F1003u);store(g(R::Esp)+4,g(R::Eax),true);
        ROW(0x412F1007u);set(R::Eax,load(g(R::Esi)));
        ROW(0x412F1009u);cpu.reg(R::Ecx)=cpu.reg(R::Ebp);
        ROW(0x412F100Bu);sub(R::Ecx,g(R::Eax));
        ROW(0x412F100Du);cpu.push_word(g(R::Ecx));
        ROW(0x412F100Eu);cpu.push_word(g(R::Eax));
        ROW(0x412F100Fu);cpu.push_word(g(R::Edi));
        ROW(0x412F1010u);invoke(External::Copy,0x412F1010);
        ROW(0x412F1015u);add(R::Esp,0xC);
        ROW(0x412F1018u);set(R::Eax,load(g(R::Esi)+4));
        ROW(0x412F101Bu);sub(R::Eax,g(R::Ebp));
        ROW(0x412F101Du);cpu.push_word(g(R::Eax));
        ROW(0x412F101Eu);cpu.push_word(g(R::Ebp));
        ROW(0x412F101Fu);cpu.push_word(load(g(R::Esp)+0xC,true));
        ROW(0x412F1023u);goto copy_call;
    copy_prefix_only:
        ROW(0x412F1025u);set(R::Eax,load(g(R::Esi)));
        ROW(0x412F1027u);sub(R::Ebp,g(R::Eax));
        ROW(0x412F1029u);cpu.push_word(g(R::Ebp));
        ROW(0x412F102Au);cpu.push_word(g(R::Eax));
        ROW(0x412F102Bu);cpu.push_word(g(R::Edi));
    copy_call:
        ROW(0x412F102Cu);invoke(External::Copy,0x412F102C);
        ROW(0x412F1031u);add(R::Esp,0xC);
        ROW(0x412F1034u);set(R::Ecx,load(g(R::Esi)));
        ROW(0x412F1036u);logical(g(R::Ecx));
        ROW(0x412F1038u);set(R::Ebp,load(g(R::Esp)+8,true));
        ROW(0x412F103Cu);if(equal())goto publish;
        ROW(0x412F103Eu);set(R::Eax,load(g(R::Esi)+8));
        ROW(0x412F1041u);sub(R::Eax,g(R::Ecx));
        ROW(0x412F1043u);compare(g(R::Eax),0x1000);
        ROW(0x412F1048u);if(below())goto release;
        ROW(0x412F104Au);set(R::Edx,load(g(R::Ecx)-4));
        ROW(0x412F104Du);add(R::Ecx,0xFFFFFFFC);
        ROW(0x412F1050u);sub(R::Ecx,g(R::Edx));
        ROW(0x412F1052u);compare(g(R::Ecx),0x20);
        ROW(0x412F1055u);if(!below())goto invalid_header;
        ROW(0x412F1057u);add(R::Eax,0x23);
        ROW(0x412F105Au);cpu.reg(R::Ecx)=cpu.reg(R::Edx);
    release:
        ROW(0x412F105Cu);cpu.push_word(g(R::Eax));
        ROW(0x412F105Du);cpu.push_word(g(R::Ecx));
        ROW(0x412F105Eu);invoke(External::Release,0x412F105E);
        ROW(0x412F1063u);add(R::Esp,8);
    publish:
        ROW(0x412F1066u);store(g(R::Esi),g(R::Edi));
        ROW(0x412F1068u);set(R::Eax,g(R::Edi)+g(R::Ebp)*4);
        ROW(0x412F106Bu);store(g(R::Esi)+4,g(R::Eax));
        ROW(0x412F106Eu);set(R::Eax,g(R::Edi)+g(R::Ebx)*4);
        ROW(0x412F1071u);store(g(R::Esi)+8,g(R::Eax));
        ROW(0x412F1074u);set(R::Eax,load(g(R::Esp),true));
        ROW(0x412F1077u);add(R::Esp,0xC);
        ROW(0x412F107Au);set(R::Esi,cpu.pop_word());
        ROW(0x412F107Bu);set(R::Edi,cpu.pop_word());
        ROW(0x412F107Cu);set(R::Ebx,cpu.pop_word());
        ROW(0x412F107Du);set(R::Ebp,cpu.pop_word());
        ROW(0x412F107Eu);cpu.return_from_closed(parent.return_eip,8);return;
    length_failure:
        ROW(0x412F1081u);invoke(External::Length,0x412F1081);
    invalid_header:
        ROW(0x412F1086u);invoke(External::Invalid,0x412F1086);
        ROW(0x412F108Bu);throw UnsupportedCandidateNativeAbiPath("pointer insertion reached native INT3; OS continuation outside source scope");
#undef ROW
    }
};
}
void insert_candidate_entry_pointer_with_abi_ordinary(const CandidateNativeCallBoundary& parent,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidatePointerInsertNativeComponents& components){InsertSource(parent,cpu,fp,flags,components).run();}
}
