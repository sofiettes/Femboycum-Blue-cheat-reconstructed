#include "fc/target_feedback_compact_native.hpp"
#include "fc/target_feedback_collection_native.hpp"
#include <array>
#include <bit>
#ifndef FC_COMPACT_NATIVE_TRACE
#define FC_COMPACT_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* reason){throw UnsupportedCandidateNativeAbiPath(reason);}
enum class Algorithm {Collect,Release,Terminal};
class CompactSource {
    CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;CandidateNativeConditionState& flags;
    TargetFeedbackCompactNativeEffects& effects;
    TargetFeedbackCollectionNativeComponents* collection;
    CandidatePointerInsertNativeComponents* growth;
    NativeFmodSharedNativeComponents* fmod_source;
    U g(R r){return cpu.reg(r).read();}
    void set(R r,U value){cpu.define_register(r,value);}
    U load(U address,U count,bool stack){
        const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);
        if(bytes.size()!=count)unsupported("compact native short integer input");
        U value=0;for(U n=0;n<count;++n)value|=U(bytes[n])<<(8*n);return value;
    }
    void store(U address,U value,bool stack){
        std::array<std::uint8_t,4> bytes{};for(U n=0;n<4;++n)bytes[n]=static_cast<std::uint8_t>(value>>(8*n));
        if(stack)cpu.write_stack_bytes(address,bytes);else cpu.storage().write_bytes(address,bytes);
    }
    void arithmetic(U a,U b,U result,bool addition,U width=32,U written=All){
        const U mask=width==8?0xFFu:0xFFFFFFFFu,sign=width==8?0x80u:0x80000000u;
        a&=mask;b&=mask;result&=mask;
        const bool carry=addition?W(a)+b>mask:a<b;
        const bool over=addition?((~(a^b)&(a^result)&sign)!=0):(((a^b)&(a^result)&sign)!=0);
        const U value=(carry?CF:0)|(over?OF:0)|(result==0?ZF:0)|((result&sign)?SF:0)|
            (((a^b^result)&0x10u)?AF:0)|((std::popcount(result&0xFFu)%2==0)?PF:0);
        flags.apply({written,value&written,0});
    }
    void compare(U a,U b,U width){arithmetic(a,b,a-b,false,width);}
    void logical(U value,U width){
        value&=width==8?0xFFu:0xFFFFFFFFu;
        const U sign=width==8?0x80u:0x80000000u;
        flags.apply({All&~AF,(value==0?ZF:0)|((value&sign)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});
    }
    void add(R r,U value){const U a=g(r),result=a+value;set(r,result);arithmetic(a,value,result,true);}
    void sub(R r,U value){const U a=g(r),result=a-value;set(r,result);arithmetic(a,value,result,false);}
    void inc(R r){const U a=g(r),result=a+1;set(r,result);arithmetic(a,1,result,true,32,All&~CF);}
    void dec(R r){const U a=g(r),result=a-1;set(r,result);arithmetic(a,1,result,false,32,All&~CF);}
    void shl(R r,U count){
        const U value=g(r),result=value<<count;set(r,result);
        const U known=CF|PF|ZF|SF;
        const U bits=((value>>(32-count))&1u)|((result==0)?ZF:0)|((result&0x80000000u)?SF:0)|((std::popcount(result&0xFFu)%2==0)?PF:0);
        flags.apply({known,bits,AF|OF});
    }
    bool equal(){return flags.read(ZF)!=0;}
    bool below(){return flags.read(CF)!=0;}
    bool below_equal(){return flags.read(CF|ZF)!=0;}
    bool greater(){const U f=flags.read(ZF|SF|OF);return !(f&ZF)&&bool(f&SF)==bool(f&OF);}
    void invoke(Algorithm algorithm,U site){
        const auto call=cpu.begin_call(site,5);
        if(algorithm==Algorithm::Collect&&collection){
            TargetFeedbackCollectionBaselineNativeComponents source{*collection,*growth};
            if(fmod_source)collect_target_feedback_414c3840_with_abi_ordinary(call,cpu,fp,flags,source,*fmod_source);
            else collect_target_feedback_414c3840_with_abi_ordinary(call,cpu,fp,flags,source);
            return;
        }
        CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);
        CandidateNativePrimitiveEntry entry(call,cpu);const auto& before=joint.context().entry_fp;
        switch(algorithm){
        case Algorithm::Collect:effects.collect_414c3840(entry,before);break;
        case Algorithm::Release:effects.release_41da7be5(entry,before);break;
        case Algorithm::Terminal:effects.terminal_42028cef(entry,before);unsupported("compact terminal call returned normally");
        }
        joint.complete();
    }
public:
    CompactSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& c,
        CandidateNativeFpState& f,CandidateNativeConditionState& conditions,TargetFeedbackCompactNativeEffects& e,
        TargetFeedbackCollectionNativeComponents* source_collection,CandidatePointerInsertNativeComponents* source_growth,NativeFmodSharedNativeComponents* source_fmod)
        :parent(call),cpu(c),fp(f),flags(conditions),effects(e),collection(source_collection),growth(source_growth),fmod_source(source_fmod){
        (void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("compact entry ESP differs from issued CALL");
    }
    void run(){goto L413FE770;
L413FE770: FC_COMPACT_NATIVE_TRACE(0x413FE770u,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));goto L413FE771;
L413FE771: FC_COMPACT_NATIVE_TRACE(0x413FE771u,cpu,fp,flags); /* mov ebp, esp */ cpu.reg(R::Ebp)=cpu.reg(R::Esp);goto L413FE773;
L413FE773: FC_COMPACT_NATIVE_TRACE(0x413FE773u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));goto L413FE774;
L413FE774: FC_COMPACT_NATIVE_TRACE(0x413FE774u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));goto L413FE775;
L413FE775: FC_COMPACT_NATIVE_TRACE(0x413FE775u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));goto L413FE776;
L413FE776: FC_COMPACT_NATIVE_TRACE(0x413FE776u,cpu,fp,flags); /* sub esp, 0x1c */ sub(R::Esp,0x1Cu);goto L413FE779;
L413FE779: FC_COMPACT_NATIVE_TRACE(0x413FE779u,cpu,fp,flags); /* mov eax, ecx */ cpu.reg(R::Eax)=cpu.reg(R::Ecx);goto L413FE77B;
L413FE77B: FC_COMPACT_NATIVE_TRACE(0x413FE77Bu,cpu,fp,flags); /* mov ecx, dword ptr [ebp + 0xc] */ set(R::Ecx,load((g(R::Ebp)+0xCu),4u,true));goto L413FE77E;
L413FE77E: FC_COMPACT_NATIVE_TRACE(0x413FE77Eu,cpu,fp,flags); /* mov dword ptr [ebp - 0x1c], esp */ store((g(R::Ebp)+0xFFFFFFE4u),g(R::Esp),true);goto L413FE781;
L413FE781: FC_COMPACT_NATIVE_TRACE(0x413FE781u,cpu,fp,flags); /* mov dword ptr [ebp - 0x10], 0xffffffff */ store((g(R::Ebp)+0xFFFFFFF0u),0xFFFFFFFFu,true);goto L413FE788;
L413FE788: FC_COMPACT_NATIVE_TRACE(0x413FE788u,cpu,fp,flags); /* lea edx, [ebp - 0x18] */ set(R::Edx,(g(R::Ebp)+0xFFFFFFE8u));goto L413FE78B;
L413FE78B: FC_COMPACT_NATIVE_TRACE(0x413FE78Bu,cpu,fp,flags); /* mov dword ptr [ebp - 0x14], 0x413f4d60 */ store((g(R::Ebp)+0xFFFFFFECu),0x413F4D60u,true);goto L413FE792;
L413FE792: FC_COMPACT_NATIVE_TRACE(0x413FE792u,cpu,fp,flags); /* mov esi, dword ptr fs:[0] */ set(R::Esi,cpu.exception_chain_head());goto L413FE799;
L413FE799: FC_COMPACT_NATIVE_TRACE(0x413FE799u,cpu,fp,flags); /* mov dword ptr [ebp - 0x18], esi */ store((g(R::Ebp)+0xFFFFFFE8u),g(R::Esi),true);goto L413FE79C;
L413FE79C: FC_COMPACT_NATIVE_TRACE(0x413FE79Cu,cpu,fp,flags); /* mov dword ptr fs:[0], edx */ cpu.define_exception_chain_head(g(R::Edx));goto L413FE7A3;
L413FE7A3: FC_COMPACT_NATIVE_TRACE(0x413FE7A3u,cpu,fp,flags); /* mov dword ptr [ebp - 0x28], 0 */ store((g(R::Ebp)+0xFFFFFFD8u),0x0u,true);goto L413FE7AA;
L413FE7AA: FC_COMPACT_NATIVE_TRACE(0x413FE7AAu,cpu,fp,flags); /* mov dword ptr [ebp - 0x24], 0 */ store((g(R::Ebp)+0xFFFFFFDCu),0x0u,true);goto L413FE7B1;
L413FE7B1: FC_COMPACT_NATIVE_TRACE(0x413FE7B1u,cpu,fp,flags); /* mov dword ptr [ebp - 0x20], 0 */ store((g(R::Ebp)+0xFFFFFFE0u),0x0u,true);goto L413FE7B8;
L413FE7B8: FC_COMPACT_NATIVE_TRACE(0x413FE7B8u,cpu,fp,flags); /* mov edx, ecx */ cpu.reg(R::Edx)=cpu.reg(R::Ecx);goto L413FE7BA;
L413FE7BA: FC_COMPACT_NATIVE_TRACE(0x413FE7BAu,cpu,fp,flags); /* shl edx, 6 */ shl(R::Edx,6u);goto L413FE7BD;
L413FE7BD: FC_COMPACT_NATIVE_TRACE(0x413FE7BDu,cpu,fp,flags); /* lea ecx, [edx + ecx*4] */ set(R::Ecx,(g(R::Edx)+g(R::Ecx)*0x4u));goto L413FE7C0;
L413FE7C0: FC_COMPACT_NATIVE_TRACE(0x413FE7C0u,cpu,fp,flags); /* add ecx, dword ptr [0x424b1c98] */ add(R::Ecx,load((0x424B1C98u),4u,false));goto L413FE7C6;
L413FE7C6: FC_COMPACT_NATIVE_TRACE(0x413FE7C6u,cpu,fp,flags); /* mov dword ptr [ebp - 0x10], 0 */ store((g(R::Ebp)+0xFFFFFFF0u),0x0u,true);goto L413FE7CD;
L413FE7CD: FC_COMPACT_NATIVE_TRACE(0x413FE7CDu,cpu,fp,flags); /* lea edx, [ebp - 0x28] */ set(R::Edx,(g(R::Ebp)+0xFFFFFFD8u));goto L413FE7D0;
L413FE7D0: FC_COMPACT_NATIVE_TRACE(0x413FE7D0u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);goto L413FE7D2;
L413FE7D2: FC_COMPACT_NATIVE_TRACE(0x413FE7D2u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));goto L413FE7D3;
L413FE7D3: FC_COMPACT_NATIVE_TRACE(0x413FE7D3u,cpu,fp,flags); /* push edx */ cpu.push_word(g(R::Edx));goto L413FE7D4;
L413FE7D4: FC_COMPACT_NATIVE_TRACE(0x413FE7D4u,cpu,fp,flags); /* call 0x414c3840 */ invoke(Algorithm::Collect,0x413FE7D4u);goto L413FE7D9;
L413FE7D9: FC_COMPACT_NATIVE_TRACE(0x413FE7D9u,cpu,fp,flags); /* mov eax, dword ptr [ebp - 0x28] */ set(R::Eax,load((g(R::Ebp)+0xFFFFFFD8u),4u,true));goto L413FE7DC;
L413FE7DC: FC_COMPACT_NATIVE_TRACE(0x413FE7DCu,cpu,fp,flags); /* mov ecx, dword ptr [ebp - 0x24] */ set(R::Ecx,load((g(R::Ebp)+0xFFFFFFDCu),4u,true));goto L413FE7DF;
L413FE7DF: FC_COMPACT_NATIVE_TRACE(0x413FE7DFu,cpu,fp,flags); /* xor esi, esi */ set(R::Esi,0);logical(0,32);goto L413FE7E1;
L413FE7E1: FC_COMPACT_NATIVE_TRACE(0x413FE7E1u,cpu,fp,flags); /* cmp eax, ecx */ {const U left=g(R::Eax);const U right=g(R::Ecx);compare(left,right,32u);}goto L413FE7E3;
L413FE7E3: FC_COMPACT_NATIVE_TRACE(0x413FE7E3u,cpu,fp,flags); /* je 0x413fe812 */ if(equal())goto L413FE812;goto L413FE7E5;
L413FE7E5: FC_COMPACT_NATIVE_TRACE(0x413FE7E5u,cpu,fp,flags); /* mov edi, eax */ cpu.reg(R::Edi)=cpu.reg(R::Eax);goto L413FE7E7;
L413FE7E7: FC_COMPACT_NATIVE_TRACE(0x413FE7E7u,cpu,fp,flags); /* jmp 0x413fe7f7 */ goto L413FE7F7;
L413FE7F0: FC_COMPACT_NATIVE_TRACE(0x413FE7F0u,cpu,fp,flags); /* add edi, 4 */ add(R::Edi,0x4u);goto L413FE7F3;
L413FE7F3: FC_COMPACT_NATIVE_TRACE(0x413FE7F3u,cpu,fp,flags); /* cmp edi, ecx */ {const U left=g(R::Edi);const U right=g(R::Ecx);compare(left,right,32u);}goto L413FE7F5;
L413FE7F5: FC_COMPACT_NATIVE_TRACE(0x413FE7F5u,cpu,fp,flags); /* je 0x413fe812 */ if(equal())goto L413FE812;goto L413FE7F7;
L413FE7F7: FC_COMPACT_NATIVE_TRACE(0x413FE7F7u,cpu,fp,flags); /* mov edx, dword ptr [edi] */ set(R::Edx,load((g(R::Edi)),4u,false));goto L413FE7F9;
L413FE7F9: FC_COMPACT_NATIVE_TRACE(0x413FE7F9u,cpu,fp,flags); /* cmp dword ptr [edx + 0x14], 0 */ {const U left=load((g(R::Edx)+0x14u),4u,false);const U right=0x0u;compare(left,right,32u);}goto L413FE7FD;
L413FE7FD: FC_COMPACT_NATIVE_TRACE(0x413FE7FDu,cpu,fp,flags); /* je 0x413fe7f0 */ if(equal())goto L413FE7F0;goto L413FE7FF;
L413FE7FF: FC_COMPACT_NATIVE_TRACE(0x413FE7FFu,cpu,fp,flags); /* cmp byte ptr [edx + 0x1c], 0 */ {const U left=load((g(R::Edx)+0x1Cu),1u,false);const U right=0x0u;compare(left,right,8u);}goto L413FE803;
L413FE803: FC_COMPACT_NATIVE_TRACE(0x413FE803u,cpu,fp,flags); /* je 0x413fe7f0 */ if(equal())goto L413FE7F0;goto L413FE805;
L413FE805: FC_COMPACT_NATIVE_TRACE(0x413FE805u,cpu,fp,flags); /* cmp edi, ecx */ {const U left=g(R::Edi);const U right=g(R::Ecx);compare(left,right,32u);}goto L413FE807;
L413FE807: FC_COMPACT_NATIVE_TRACE(0x413FE807u,cpu,fp,flags); /* je 0x413fe812 */ if(equal())goto L413FE812;goto L413FE809;
L413FE809: FC_COMPACT_NATIVE_TRACE(0x413FE809u,cpu,fp,flags); /* cmp byte ptr [edx + 0x28], 0 */ {const U left=load((g(R::Edx)+0x28u),1u,false);const U right=0x0u;compare(left,right,8u);}goto L413FE80D;
L413FE80D: FC_COMPACT_NATIVE_TRACE(0x413FE80Du,cpu,fp,flags); /* je 0x413fe858 */ if(equal())goto L413FE858;goto L413FE80F;
L413FE80F: FC_COMPACT_NATIVE_TRACE(0x413FE80Fu,cpu,fp,flags); /* mov esi, dword ptr [edx + 0x30] */ set(R::Esi,load((g(R::Edx)+0x30u),4u,false));goto L413FE812;
L413FE812: FC_COMPACT_NATIVE_TRACE(0x413FE812u,cpu,fp,flags); /* test eax, eax */ logical(g(R::Eax)&g(R::Eax),32u);goto L413FE814;
L413FE814: FC_COMPACT_NATIVE_TRACE(0x413FE814u,cpu,fp,flags); /* je 0x413fe843 */ if(equal())goto L413FE843;goto L413FE816;
L413FE816: FC_COMPACT_NATIVE_TRACE(0x413FE816u,cpu,fp,flags); /* mov ecx, dword ptr [ebp - 0x20] */ set(R::Ecx,load((g(R::Ebp)+0xFFFFFFE0u),4u,true));goto L413FE819;
L413FE819: FC_COMPACT_NATIVE_TRACE(0x413FE819u,cpu,fp,flags); /* sub ecx, eax */ sub(R::Ecx,g(R::Eax));goto L413FE81B;
L413FE81B: FC_COMPACT_NATIVE_TRACE(0x413FE81Bu,cpu,fp,flags); /* cmp ecx, 0x1000 */ {const U left=g(R::Ecx);const U right=0x1000u;compare(left,right,32u);}goto L413FE821;
L413FE821: FC_COMPACT_NATIVE_TRACE(0x413FE821u,cpu,fp,flags); /* jb 0x413fe839 */ if(below())goto L413FE839;goto L413FE823;
L413FE823: FC_COMPACT_NATIVE_TRACE(0x413FE823u,cpu,fp,flags); /* mov edx, dword ptr [eax - 4] */ set(R::Edx,load((g(R::Eax)+0xFFFFFFFCu),4u,false));goto L413FE826;
L413FE826: FC_COMPACT_NATIVE_TRACE(0x413FE826u,cpu,fp,flags); /* add eax, -4 */ add(R::Eax,0xFFFFFFFCu);goto L413FE829;
L413FE829: FC_COMPACT_NATIVE_TRACE(0x413FE829u,cpu,fp,flags); /* sub eax, edx */ sub(R::Eax,g(R::Edx));goto L413FE82B;
L413FE82B: FC_COMPACT_NATIVE_TRACE(0x413FE82Bu,cpu,fp,flags); /* cmp eax, 0x20 */ {const U left=g(R::Eax);const U right=0x20u;compare(left,right,32u);}goto L413FE82E;
L413FE82E: FC_COMPACT_NATIVE_TRACE(0x413FE82Eu,cpu,fp,flags); /* jae 0x413fe941 */ if(!below())goto L413FE941;goto L413FE834;
L413FE834: FC_COMPACT_NATIVE_TRACE(0x413FE834u,cpu,fp,flags); /* add ecx, 0x23 */ add(R::Ecx,0x23u);goto L413FE837;
L413FE837: FC_COMPACT_NATIVE_TRACE(0x413FE837u,cpu,fp,flags); /* mov eax, edx */ cpu.reg(R::Eax)=cpu.reg(R::Edx);goto L413FE839;
L413FE839: FC_COMPACT_NATIVE_TRACE(0x413FE839u,cpu,fp,flags); /* push ecx */ cpu.push_word(g(R::Ecx));goto L413FE83A;
L413FE83A: FC_COMPACT_NATIVE_TRACE(0x413FE83Au,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));goto L413FE83B;
L413FE83B: FC_COMPACT_NATIVE_TRACE(0x413FE83Bu,cpu,fp,flags); /* call 0x41da7be5 */ invoke(Algorithm::Release,0x413FE83Bu);goto L413FE840;
L413FE840: FC_COMPACT_NATIVE_TRACE(0x413FE840u,cpu,fp,flags); /* add esp, 8 */ add(R::Esp,0x8u);goto L413FE843;
L413FE843: FC_COMPACT_NATIVE_TRACE(0x413FE843u,cpu,fp,flags); /* mov eax, dword ptr [ebp - 0x18] */ set(R::Eax,load((g(R::Ebp)+0xFFFFFFE8u),4u,true));goto L413FE846;
L413FE846: FC_COMPACT_NATIVE_TRACE(0x413FE846u,cpu,fp,flags); /* mov dword ptr fs:[0], eax */ cpu.define_exception_chain_head(g(R::Eax));goto L413FE84C;
L413FE84C: FC_COMPACT_NATIVE_TRACE(0x413FE84Cu,cpu,fp,flags); /* mov eax, esi */ cpu.reg(R::Eax)=cpu.reg(R::Esi);goto L413FE84E;
L413FE84E: FC_COMPACT_NATIVE_TRACE(0x413FE84Eu,cpu,fp,flags); /* add esp, 0x1c */ add(R::Esp,0x1Cu);goto L413FE851;
L413FE851: FC_COMPACT_NATIVE_TRACE(0x413FE851u,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());goto L413FE852;
L413FE852: FC_COMPACT_NATIVE_TRACE(0x413FE852u,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());goto L413FE853;
L413FE853: FC_COMPACT_NATIVE_TRACE(0x413FE853u,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());goto L413FE854;
L413FE854: FC_COMPACT_NATIVE_TRACE(0x413FE854u,cpu,fp,flags); /* pop ebp */ set(R::Ebp,cpu.pop_word());goto L413FE855;
L413FE855: FC_COMPACT_NATIVE_TRACE(0x413FE855u,cpu,fp,flags); /* ret 8 */ cpu.return_from_closed(parent.return_eip,8);return;
L413FE858: FC_COMPACT_NATIVE_TRACE(0x413FE858u,cpu,fp,flags); /* mov edi, dword ptr [edx + 0x3c] */ set(R::Edi,load((g(R::Edx)+0x3Cu),4u,false));goto L413FE85B;
L413FE85B: FC_COMPACT_NATIVE_TRACE(0x413FE85Bu,cpu,fp,flags); /* mov esi, dword ptr [edx + 0x40] */ set(R::Esi,load((g(R::Edx)+0x40u),4u,false));goto L413FE85E;
L413FE85E: FC_COMPACT_NATIVE_TRACE(0x413FE85Eu,cpu,fp,flags); /* sub esi, edi */ sub(R::Esi,g(R::Edi));goto L413FE860;
L413FE860: FC_COMPACT_NATIVE_TRACE(0x413FE860u,cpu,fp,flags); /* mov edx, eax */ cpu.reg(R::Edx)=cpu.reg(R::Eax);goto L413FE862;
L413FE862: FC_COMPACT_NATIVE_TRACE(0x413FE862u,cpu,fp,flags); /* cmp esi, 8 */ {const U left=g(R::Esi);const U right=0x8u;compare(left,right,32u);}goto L413FE865;
L413FE865: FC_COMPACT_NATIVE_TRACE(0x413FE865u,cpu,fp,flags); /* jne 0x413fe880 */ if(!equal())goto L413FE880;goto L413FE867;
L413FE867: FC_COMPACT_NATIVE_TRACE(0x413FE867u,cpu,fp,flags); /* mov esi, 1 */ set(R::Esi,0x1u);goto L413FE86C;
L413FE86C: FC_COMPACT_NATIVE_TRACE(0x413FE86Cu,cpu,fp,flags); /* cmp dword ptr [edi], 1 */ {const U left=load((g(R::Edi)),4u,false);const U right=0x1u;compare(left,right,32u);}goto L413FE86F;
L413FE86F: FC_COMPACT_NATIVE_TRACE(0x413FE86Fu,cpu,fp,flags); /* mov edx, eax */ cpu.reg(R::Edx)=cpu.reg(R::Eax);goto L413FE871;
L413FE871: FC_COMPACT_NATIVE_TRACE(0x413FE871u,cpu,fp,flags); /* je 0x413fe812 */ if(equal())goto L413FE812;goto L413FE873;
L413FE873: FC_COMPACT_NATIVE_TRACE(0x413FE873u,cpu,fp,flags); /* nop word ptr cs:[eax + eax] */ /* Architectural NOP: no operand read. */goto L413FE880;
L413FE880: FC_COMPACT_NATIVE_TRACE(0x413FE880u,cpu,fp,flags); /* mov esi, dword ptr [edx] */ set(R::Esi,load((g(R::Edx)),4u,false));goto L413FE882;
L413FE882: FC_COMPACT_NATIVE_TRACE(0x413FE882u,cpu,fp,flags); /* cmp byte ptr [esi + 0x1c], 0 */ {const U left=load((g(R::Esi)+0x1Cu),1u,false);const U right=0x0u;compare(left,right,8u);}goto L413FE886;
L413FE886: FC_COMPACT_NATIVE_TRACE(0x413FE886u,cpu,fp,flags); /* jne 0x413fe891 */ if(!equal())goto L413FE891;goto L413FE888;
L413FE888: FC_COMPACT_NATIVE_TRACE(0x413FE888u,cpu,fp,flags); /* add edx, 4 */ add(R::Edx,0x4u);goto L413FE88B;
L413FE88B: FC_COMPACT_NATIVE_TRACE(0x413FE88Bu,cpu,fp,flags); /* cmp edx, ecx */ {const U left=g(R::Edx);const U right=g(R::Ecx);compare(left,right,32u);}goto L413FE88D;
L413FE88D: FC_COMPACT_NATIVE_TRACE(0x413FE88Du,cpu,fp,flags); /* jne 0x413fe880 */ if(!equal())goto L413FE880;goto L413FE88F;
L413FE88F: FC_COMPACT_NATIVE_TRACE(0x413FE88Fu,cpu,fp,flags); /* jmp 0x413fe8ab */ goto L413FE8AB;
L413FE891: FC_COMPACT_NATIVE_TRACE(0x413FE891u,cpu,fp,flags); /* cmp dword ptr [esi + 0x10], 1 */ {const U left=load((g(R::Esi)+0x10u),4u,false);const U right=0x1u;compare(left,right,32u);}goto L413FE895;
L413FE895: FC_COMPACT_NATIVE_TRACE(0x413FE895u,cpu,fp,flags); /* jne 0x413fe8ab */ if(!equal())goto L413FE8AB;goto L413FE897;
L413FE897: FC_COMPACT_NATIVE_TRACE(0x413FE897u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x14] */ set(R::Edx,load((g(R::Esi)+0x14u),4u,false));goto L413FE89A;
L413FE89A: FC_COMPACT_NATIVE_TRACE(0x413FE89Au,cpu,fp,flags); /* and edx, 0xfffffffe */ {const U result=g(R::Edx)&0xFFFFFFFEu;set(R::Edx,result);logical(result,32);}goto L413FE89D;
L413FE89D: FC_COMPACT_NATIVE_TRACE(0x413FE89Du,cpu,fp,flags); /* mov esi, 1 */ set(R::Esi,0x1u);goto L413FE8A2;
L413FE8A2: FC_COMPACT_NATIVE_TRACE(0x413FE8A2u,cpu,fp,flags); /* cmp edx, 4 */ {const U left=g(R::Edx);const U right=0x4u;compare(left,right,32u);}goto L413FE8A5;
L413FE8A5: FC_COMPACT_NATIVE_TRACE(0x413FE8A5u,cpu,fp,flags); /* jne 0x413fe812 */ if(!equal())goto L413FE812;goto L413FE8AB;
L413FE8AB: FC_COMPACT_NATIVE_TRACE(0x413FE8ABu,cpu,fp,flags); /* xor edx, edx */ set(R::Edx,0);logical(0,32);goto L413FE8AD;
L413FE8AD: FC_COMPACT_NATIVE_TRACE(0x413FE8ADu,cpu,fp,flags); /* mov esi, eax */ cpu.reg(R::Esi)=cpu.reg(R::Eax);goto L413FE8AF;
L413FE8AF: FC_COMPACT_NATIVE_TRACE(0x413FE8AFu,cpu,fp,flags); /* jmp 0x413fe8d7 */ goto L413FE8D7;
L413FE8C0: FC_COMPACT_NATIVE_TRACE(0x413FE8C0u,cpu,fp,flags); /* mov edi, dword ptr [edi + 0x14] */ set(R::Edi,load((g(R::Edi)+0x14u),4u,false));goto L413FE8C3;
L413FE8C3: FC_COMPACT_NATIVE_TRACE(0x413FE8C3u,cpu,fp,flags); /* and edi, 0xfffffffe */ {const U result=g(R::Edi)&0xFFFFFFFEu;set(R::Edi,result);logical(result,32);}goto L413FE8C6;
L413FE8C6: FC_COMPACT_NATIVE_TRACE(0x413FE8C6u,cpu,fp,flags); /* xor ebx, ebx */ set(R::Ebx,0);logical(0,32);goto L413FE8C8;
L413FE8C8: FC_COMPACT_NATIVE_TRACE(0x413FE8C8u,cpu,fp,flags); /* cmp edi, 4 */ {const U left=g(R::Edi);const U right=0x4u;compare(left,right,32u);}goto L413FE8CB;
L413FE8CB: FC_COMPACT_NATIVE_TRACE(0x413FE8CBu,cpu,fp,flags); /* sete bl */ cpu.reg(R::Ebx).write_masked(0xFFu,equal()?1u:0u);goto L413FE8CE;
L413FE8CE: FC_COMPACT_NATIVE_TRACE(0x413FE8CEu,cpu,fp,flags); /* add edx, ebx */ add(R::Edx,g(R::Ebx));goto L413FE8D0;
L413FE8D0: FC_COMPACT_NATIVE_TRACE(0x413FE8D0u,cpu,fp,flags); /* add esi, 4 */ add(R::Esi,0x4u);goto L413FE8D3;
L413FE8D3: FC_COMPACT_NATIVE_TRACE(0x413FE8D3u,cpu,fp,flags); /* cmp esi, ecx */ {const U left=g(R::Esi);const U right=g(R::Ecx);compare(left,right,32u);}goto L413FE8D5;
L413FE8D5: FC_COMPACT_NATIVE_TRACE(0x413FE8D5u,cpu,fp,flags); /* je 0x413fe8e5 */ if(equal())goto L413FE8E5;goto L413FE8D7;
L413FE8D7: FC_COMPACT_NATIVE_TRACE(0x413FE8D7u,cpu,fp,flags); /* mov edi, dword ptr [esi] */ set(R::Edi,load((g(R::Esi)),4u,false));goto L413FE8D9;
L413FE8D9: FC_COMPACT_NATIVE_TRACE(0x413FE8D9u,cpu,fp,flags); /* cmp byte ptr [edi + 0x1c], 0 */ {const U left=load((g(R::Edi)+0x1Cu),1u,false);const U right=0x0u;compare(left,right,8u);}goto L413FE8DD;
L413FE8DD: FC_COMPACT_NATIVE_TRACE(0x413FE8DDu,cpu,fp,flags); /* je 0x413fe8d0 */ if(equal())goto L413FE8D0;goto L413FE8DF;
L413FE8DF: FC_COMPACT_NATIVE_TRACE(0x413FE8DFu,cpu,fp,flags); /* cmp dword ptr [edi + 0x10], 1 */ {const U left=load((g(R::Edi)+0x10u),4u,false);const U right=0x1u;compare(left,right,32u);}goto L413FE8E3;
L413FE8E3: FC_COMPACT_NATIVE_TRACE(0x413FE8E3u,cpu,fp,flags); /* je 0x413fe8c0 */ if(equal())goto L413FE8C0;goto L413FE8E5;
L413FE8E5: FC_COMPACT_NATIVE_TRACE(0x413FE8E5u,cpu,fp,flags); /* xor esi, esi */ set(R::Esi,0);logical(0,32);goto L413FE8E7;
L413FE8E7: FC_COMPACT_NATIVE_TRACE(0x413FE8E7u,cpu,fp,flags); /* cmp edx, 2 */ {const U left=g(R::Edx);const U right=0x2u;compare(left,right,32u);}goto L413FE8EA;
L413FE8EA: FC_COMPACT_NATIVE_TRACE(0x413FE8EAu,cpu,fp,flags); /* jg 0x413fe812 */ if(greater())goto L413FE812;goto L413FE8F0;
L413FE8F0: FC_COMPACT_NATIVE_TRACE(0x413FE8F0u,cpu,fp,flags); /* xor edx, edx */ set(R::Edx,0);logical(0,32);goto L413FE8F2;
L413FE8F2: FC_COMPACT_NATIVE_TRACE(0x413FE8F2u,cpu,fp,flags); /* mov edi, eax */ cpu.reg(R::Edi)=cpu.reg(R::Eax);goto L413FE8F4;
L413FE8F4: FC_COMPACT_NATIVE_TRACE(0x413FE8F4u,cpu,fp,flags); /* jmp 0x413fe90d */ goto L413FE90D;
L413FE8F6: FC_COMPACT_NATIVE_TRACE(0x413FE8F6u,cpu,fp,flags); /* cmp edx, 1 */ {const U left=g(R::Edx);const U right=0x1u;compare(left,right,32u);}goto L413FE8F9;
L413FE8F9: FC_COMPACT_NATIVE_TRACE(0x413FE8F9u,cpu,fp,flags); /* jg 0x413fe937 */ if(greater())goto L413FE937;goto L413FE8FB;
L413FE8FB: FC_COMPACT_NATIVE_TRACE(0x413FE8FBu,cpu,fp,flags); /* inc edx */ inc(R::Edx);goto L413FE8FC;
L413FE8FC: FC_COMPACT_NATIVE_TRACE(0x413FE8FCu,cpu,fp,flags); /* nop dword ptr [eax] */ /* Architectural NOP: no operand read. */goto L413FE900;
L413FE900: FC_COMPACT_NATIVE_TRACE(0x413FE900u,cpu,fp,flags); /* add edi, 4 */ add(R::Edi,0x4u);goto L413FE903;
L413FE903: FC_COMPACT_NATIVE_TRACE(0x413FE903u,cpu,fp,flags); /* xor esi, esi */ set(R::Esi,0);logical(0,32);goto L413FE905;
L413FE905: FC_COMPACT_NATIVE_TRACE(0x413FE905u,cpu,fp,flags); /* cmp edi, ecx */ {const U left=g(R::Edi);const U right=g(R::Ecx);compare(left,right,32u);}goto L413FE907;
L413FE907: FC_COMPACT_NATIVE_TRACE(0x413FE907u,cpu,fp,flags); /* je 0x413fe812 */ if(equal())goto L413FE812;goto L413FE90D;
L413FE90D: FC_COMPACT_NATIVE_TRACE(0x413FE90Du,cpu,fp,flags); /* mov esi, dword ptr [edi] */ set(R::Esi,load((g(R::Edi)),4u,false));goto L413FE90F;
L413FE90F: FC_COMPACT_NATIVE_TRACE(0x413FE90Fu,cpu,fp,flags); /* cmp byte ptr [esi + 0x1c], 0 */ {const U left=load((g(R::Esi)+0x1Cu),1u,false);const U right=0x0u;compare(left,right,8u);}goto L413FE913;
L413FE913: FC_COMPACT_NATIVE_TRACE(0x413FE913u,cpu,fp,flags); /* je 0x413fe900 */ if(equal())goto L413FE900;goto L413FE915;
L413FE915: FC_COMPACT_NATIVE_TRACE(0x413FE915u,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x14] */ set(R::Ebx,load((g(R::Esi)+0x14u),4u,false));goto L413FE918;
L413FE918: FC_COMPACT_NATIVE_TRACE(0x413FE918u,cpu,fp,flags); /* and ebx, 0xfffffffe */ {const U result=g(R::Ebx)&0xFFFFFFFEu;set(R::Ebx,result);logical(result,32);}goto L413FE91B;
L413FE91B: FC_COMPACT_NATIVE_TRACE(0x413FE91Bu,cpu,fp,flags); /* cmp ebx, 4 */ {const U left=g(R::Ebx);const U right=0x4u;compare(left,right,32u);}goto L413FE91E;
L413FE91E: FC_COMPACT_NATIVE_TRACE(0x413FE91Eu,cpu,fp,flags); /* je 0x413fe900 */ if(equal())goto L413FE900;goto L413FE920;
L413FE920: FC_COMPACT_NATIVE_TRACE(0x413FE920u,cpu,fp,flags); /* cmp dword ptr [esi + 0x10], 1 */ {const U left=load((g(R::Esi)+0x10u),4u,false);const U right=0x1u;compare(left,right,32u);}goto L413FE924;
L413FE924: FC_COMPACT_NATIVE_TRACE(0x413FE924u,cpu,fp,flags); /* je 0x413fe900 */ if(equal())goto L413FE900;goto L413FE926;
L413FE926: FC_COMPACT_NATIVE_TRACE(0x413FE926u,cpu,fp,flags); /* cmp byte ptr [esi + 0x1b], 0 */ {const U left=load((g(R::Esi)+0x1Bu),1u,false);const U right=0x0u;compare(left,right,8u);}goto L413FE92A;
L413FE92A: FC_COMPACT_NATIVE_TRACE(0x413FE92Au,cpu,fp,flags); /* je 0x413fe8f6 */ if(equal())goto L413FE8F6;goto L413FE92C;
L413FE92C: FC_COMPACT_NATIVE_TRACE(0x413FE92Cu,cpu,fp,flags); /* mov esi, dword ptr [esi + 0xc] */ set(R::Esi,load((g(R::Esi)+0xCu),4u,false));goto L413FE92F;
L413FE92F: FC_COMPACT_NATIVE_TRACE(0x413FE92Fu,cpu,fp,flags); /* dec esi */ dec(R::Esi);goto L413FE930;
L413FE930: FC_COMPACT_NATIVE_TRACE(0x413FE930u,cpu,fp,flags); /* cmp esi, 1 */ {const U left=g(R::Esi);const U right=0x1u;compare(left,right,32u);}goto L413FE933;
L413FE933: FC_COMPACT_NATIVE_TRACE(0x413FE933u,cpu,fp,flags); /* jbe 0x413fe8f6 */ if(below_equal())goto L413FE8F6;goto L413FE935;
L413FE935: FC_COMPACT_NATIVE_TRACE(0x413FE935u,cpu,fp,flags); /* jmp 0x413fe900 */ goto L413FE900;
L413FE937: FC_COMPACT_NATIVE_TRACE(0x413FE937u,cpu,fp,flags); /* mov esi, 1 */ set(R::Esi,0x1u);goto L413FE93C;
L413FE93C: FC_COMPACT_NATIVE_TRACE(0x413FE93Cu,cpu,fp,flags); /* jmp 0x413fe812 */ goto L413FE812;
L413FE941: FC_COMPACT_NATIVE_TRACE(0x413FE941u,cpu,fp,flags); /* call 0x42028cef */ invoke(Algorithm::Terminal,0x413FE941u);unsupported("compact terminal call returned normally");
    }
};
} // namespace
void read_target_feedback_compact_413fe770_with_abi_ordinary(const CandidateNativeCallBoundary& parent,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    TargetFeedbackCompactNativeEffects& effects){CompactSource(parent,cpu,fp,flags,effects,nullptr,nullptr,nullptr).run();}
void read_target_feedback_compact_413fe770_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& parent,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    TargetFeedbackCompactNativeComponents& components){CompactSource(parent,cpu,fp,flags,components.allocation,&components.collection,&components.growth,nullptr).run();}
void read_target_feedback_compact_413fe770_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& parent,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    TargetFeedbackCompactNativeComponents& components,NativeFmodSharedNativeComponents& fmod){CompactSource(parent,cpu,fp,flags,components.allocation,&components.collection,&components.growth,&fmod).run();}
} // namespace fc
