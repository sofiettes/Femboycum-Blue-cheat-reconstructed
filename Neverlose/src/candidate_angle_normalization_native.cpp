#include "fc/candidate_angle_normalization_native.hpp"
#include "fc/candidate_native_leaf.hpp"
#include "fc/candidate_native_cookie.hpp"
#include "fc/native_fmod_shared_native.hpp"
#include <bit>
#ifndef FC_ANGLE_NORMALIZATION_NATIVE_TRACE
#define FC_ANGLE_NORMALIZATION_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using F=CandidateNativeFpField;using O=CandidateNativeFpOpcode;using B=CandidateNativeFpBytes;
class NormalizationSource {
    CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;CandidateAngleNormalizationNativeComponents& components;
    NativeFmodSharedNativeComponents* fmod_source;
    U g(R r){return cpu.reg(r).read();}void set(R r,U v){cpu.define_register(r,v);}
    B load(U a,U n,bool stack=false){const auto b=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);
        if(b.size()!=n)throw UnsupportedCandidateNativeAbiPath("normalization short source operand");B out{};out.size=std::uint8_t(n);for(U i=0;i<n;++i)out.bytes[i]=b[i];return out;}
    U integer(U a,bool stack=false){const auto b=load(a,4,stack);U out=0;for(U n=0;n<4;++n)out|=U(b.bytes[n])<<(n*8);return out;}
    void store(U a,U value){std::array<std::uint8_t,4>b{};for(U n=0;n<4;++n)b[n]=std::uint8_t(value>>(n*8));cpu.write_stack_bytes(a,b);}
    B xmm(U n,U extent=16){return fp.read_field({F::XmmRegister,std::uint8_t(n)},0,extent);}
    void mov_memory(U n,U a,U extent,bool stack=false){const auto b=load(a,extent,stack);std::array<std::uint8_t,16> out{};for(U i=0;i<extent;++i)out[i]=b.bytes[i];fp.write_field({F::XmmRegister,std::uint8_t(n)},0,out);}
    void store_xmm(U a,U n,U extent,bool stack=false){const auto b=xmm(n,extent);if(stack)cpu.write_stack_bytes(a,{b.bytes.data(),extent});else cpu.storage().write_bytes(a,{b.bytes.data(),extent});}
    void zero(U n){std::array<std::uint8_t,16>b{};fp.write_field({F::XmmRegister,std::uint8_t(n)},0,b);}
    void bitwise(U d,U s,U kind){const auto a=xmm(d),b=xmm(s);std::array<std::uint8_t,16> out{};for(U n=0;n<16;++n)out[n]=std::uint8_t(kind==0?(a.bytes[n]&b.bytes[n]):kind==1?(~a.bytes[n]&b.bytes[n]):(a.bytes[n]|b.bytes[n]));fp.write_field({F::XmmRegister,std::uint8_t(d)},0,out);}
    void arithmetic(U a,U b,U out,bool add,U width=32){const U mask=width==16?0xFFFFu:0xFFFFFFFFu,sign=width==16?0x8000u:0x80000000u;a&=mask;b&=mask;out&=mask;
        const bool cf=add?W(a)+b>mask:a<b,of=add?((~(a^b)&(a^out)&sign)!=0):(((a^b)&(a^out)&sign)!=0);
        flags.apply({0x8D5,(cf?1u:0u)|(of?0x800u:0u)|(out==0?0x40u:0u)|((out&sign)?0x80u:0u)|((a^b^out)&0x10u)|((std::popcount(out&0xFFu)%2==0)?4u:0u),0});}
    void logical(U value){flags.apply({0x8C5,(value==0?0x40u:0u)|((value&0x80000000u)?0x80u:0u)|((std::popcount(value&0xFFu)%2==0)?4u:0u),0x10});}
    void stack_arithmetic(U n,bool add){const U a=g(R::Esp),out=add?a+n:a-n;set(R::Esp,out);arithmetic(a,n,out,add);}
    void compare_ax(U value){const U a=cpu.reg(R::Eax).read_masked(0xFFFF);arithmetic(a,value,a-value,false,16);}
    void numeric(U site,O opcode,U to,U from,U address=0,bool memory=false){CandidateNativeFpInstruction r{};r.opcode=opcode;r.origin.evidence_instruction=site;r.xmm_destination=std::uint8_t(to);r.xmm_source=std::uint8_t(from);
        r.operand_kind=memory?CandidateNativeFpOperandKind::CapturedMemory:CandidateNativeFpOperandKind::XmmRegister;if(memory){r.origin.memory_token=address;r.captured_operand=load(address,4);}
        auto prepared=fp.prepare_instruction(r,components.numeric,flags);const auto completion=prepared.completion();fp.commit_instruction(prepared,flags);
        if(completion==CandidateNativeFpCompletion::ExceptionDelivered)throw UnsupportedCandidateNativeAbiPath("normalization FP exception delivered; OS continuation unavailable");}
    void fstp(U site,U index,U address){CandidateNativeFpInstruction r{};r.opcode=O::Fstp32;r.origin=components.origins.result_stores[index];r.origin.evidence_instruction=site;r.origin.memory_token=address;
        auto prepared=fp.prepare_instruction(r,components.numeric,flags);const auto completion=prepared.completion();if(prepared.writeback()==CandidateNativeFpWriteback::Produced){const auto b=prepared.result_bytes();cpu.write_stack_bytes(address,{b.bytes.data(),b.size});}fp.commit_instruction(prepared,flags);
        if(completion==CandidateNativeFpCompletion::ExceptionDelivered)throw UnsupportedCandidateNativeAbiPath("normalization FP exception delivered; OS continuation unavailable");}
    void classify(U site){const auto call=cpu.begin_call(site,5);candidate_context_float_classification_with_abi_ordinary(call,cpu,flags);}
    void fmod(U site){const auto call=cpu.begin_call(site,5);if(fmod_source){evaluate_native_fmod_42031040_with_abi_ordinary(call,cpu,fp,flags,*fmod_source);return;}CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);components.algorithms.fmod_42031040(entry,joint.context().entry_fp);joint.complete();}
    void cookie(U site){const auto call=cpu.begin_call(site,5);check_candidate_cookie_with_abi_ordinary(call,cpu,flags);}
public:
    NormalizationSource(const CandidateNativeCallBoundary& p,CandidateNativeAbiState& c,CandidateNativeFpState& f,CandidateNativeConditionState& condition,CandidateAngleNormalizationNativeComponents& parts,NativeFmodSharedNativeComponents* source):parent(p),cpu(c),fp(f),flags(condition),components(parts),fmod_source(source){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)throw UnsupportedCandidateNativeAbiPath("normalization entry ESP differs from issued CALL");}
    void run(){
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573730u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573731u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573732u,cpu,fp,flags); /* sub esp, 0x24 */ stack_arithmetic(0x24u,false);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573735u,cpu,fp,flags); /* mov esi, ecx */ cpu.reg(R::Esi)=cpu.reg(R::Ecx);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573737u,cpu,fp,flags); /* mov eax, dword ptr [0x42262700] */ set(R::Eax,integer((0u+0x42262700u),false));
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157373Cu,cpu,fp,flags); /* xor eax, esp */ {const U value=g(R::Eax)^g(R::Esp);set(R::Eax,value);logical(value);}
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157373Eu,cpu,fp,flags); /* mov dword ptr [esp + 0x20], eax */ store((g(R::Esp)+0x20u),g(R::Eax));
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573742u,cpu,fp,flags); /* movss xmm0, dword ptr [ecx + 4] */ mov_memory(0u,(g(R::Ecx)+0x4u),4u,false);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573747u,cpu,fp,flags); /* movss dword ptr [esp + 0x10], xmm0 */ store_xmm((g(R::Esp)+0x10u),0u,4u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157374Du,cpu,fp,flags); /* movss dword ptr [esp + 0x1c], xmm0 */ store_xmm((g(R::Esp)+0x1Cu),0u,4u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573753u,cpu,fp,flags); /* lea edi, [esp + 0x1c] */ set(R::Edi,(g(R::Esp)+0x1Cu));
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573757u,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi));
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157375Au,cpu,fp,flags); /* call 0x42026d1b */ classify(0x4157375Au);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157375Fu,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x10] */ mov_memory(0u,(g(R::Esp)+0x10u),4u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573765u,cpu,fp,flags); /* cmp ax, 2 */ compare_ax(2u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573769u,cpu,fp,flags); /* je 0x41573785 */ if((flags.read(0x40u)!=0)==true)goto L41573785;
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157376Bu,cpu,fp,flags); /* movss dword ptr [esp + 0x1c], xmm0 */ store_xmm((g(R::Esp)+0x1Cu),0u,4u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573771u,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi));
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573774u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x41573774u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573779u,cpu,fp,flags); /* movss xmm1, dword ptr [esp + 0x10] */ mov_memory(1u,(g(R::Esp)+0x10u),4u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157377Fu,cpu,fp,flags); /* cmp ax, 1 */ compare_ax(1u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573783u,cpu,fp,flags); /* jne 0x41573788 */ if((flags.read(0x40u)!=0)==false)goto L41573788;
L41573785: FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573785u,cpu,fp,flags); /* xorps xmm1, xmm1 */ zero(1u);
L41573788: FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573788u,cpu,fp,flags); /* movsd xmm0, qword ptr [0x4206cdc8] */ mov_memory(0u,(0u+0x4206CDC8u),8u,false);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573790u,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ store_xmm((g(R::Esp)+0x8u),0u,8u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573796u,cpu,fp,flags); /* xorps xmm0, xmm0 */ zero(0u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573799u,cpu,fp,flags); /* cvtss2sd xmm0, xmm1 */ numeric(0x41573799u,O::Cvtss2sd,0u,1u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157379Du,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ store_xmm((g(R::Esp)),0u,8u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737A2u,cpu,fp,flags); /* call 0x42031040 */ fmod(0x415737A2u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737A7u,cpu,fp,flags); /* fstp dword ptr [esp + 0x18] */ fstp(0x415737A7u,0u,(g(R::Esp)+0x18u));
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737ABu,cpu,fp,flags); /* movss xmm1, dword ptr [esp + 0x18] */ mov_memory(1u,(g(R::Esp)+0x18u),4u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737B1u,cpu,fp,flags); /* movss xmm2, dword ptr [0x4206cdd0] */ mov_memory(2u,(0u+0x4206CDD0u),4u,false);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737B9u,cpu,fp,flags); /* addss xmm2, xmm1 */ numeric(0x415737B9u,O::Addss,2u,1u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737BDu,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206cdd4] */ mov_memory(0u,(0u+0x4206CDD4u),4u,false);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737C5u,cpu,fp,flags); /* cmpltss xmm0, xmm1 */ numeric(0x415737C5u,O::CmpLtSs,0u,1u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737CAu,cpu,fp,flags); /* andps xmm2, xmm0 */ bitwise(2u,0u,0u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737CDu,cpu,fp,flags); /* andnps xmm0, xmm1 */ bitwise(0u,1u,1u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737D0u,cpu,fp,flags); /* orps xmm0, xmm2 */ bitwise(0u,2u,2u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737D3u,cpu,fp,flags); /* movss xmm1, dword ptr [0x4206cdd8] */ mov_memory(1u,(0u+0x4206CDD8u),4u,false);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737DBu,cpu,fp,flags); /* addss xmm1, xmm0 */ numeric(0x415737DBu,O::Addss,1u,0u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737DFu,cpu,fp,flags); /* movaps xmm2, xmm0 */ fp.copy_field({F::XmmRegister,2},0,{F::XmmRegister,0},0,16);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737E2u,cpu,fp,flags); /* cmpltss xmm2, dword ptr [0x4206cddc] */ numeric(0x415737E2u,O::CmpLtSs,2u,0u,(0u+0x4206CDDCu),true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737EBu,cpu,fp,flags); /* andps xmm1, xmm2 */ bitwise(1u,2u,0u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737EEu,cpu,fp,flags); /* andnps xmm2, xmm0 */ bitwise(2u,0u,1u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737F1u,cpu,fp,flags); /* orps xmm2, xmm1 */ bitwise(2u,1u,2u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737F4u,cpu,fp,flags); /* movss dword ptr [esi + 4], xmm2 */ store_xmm((g(R::Esi)+0x4u),2u,4u,false);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737F9u,cpu,fp,flags); /* movss xmm0, dword ptr [esi] */ mov_memory(0u,(g(R::Esi)),4u,false);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415737FDu,cpu,fp,flags); /* movss dword ptr [esp + 0x10], xmm0 */ store_xmm((g(R::Esp)+0x10u),0u,4u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573803u,cpu,fp,flags); /* movss dword ptr [esp + 0x1c], xmm0 */ store_xmm((g(R::Esp)+0x1Cu),0u,4u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573809u,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi));
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157380Cu,cpu,fp,flags); /* call 0x42026d1b */ classify(0x4157380Cu);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573811u,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x10] */ mov_memory(0u,(g(R::Esp)+0x10u),4u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573817u,cpu,fp,flags); /* cmp ax, 2 */ compare_ax(2u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157381Bu,cpu,fp,flags); /* je 0x41573837 */ if((flags.read(0x40u)!=0)==true)goto L41573837;
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157381Du,cpu,fp,flags); /* movss dword ptr [esp + 0x1c], xmm0 */ store_xmm((g(R::Esp)+0x1Cu),0u,4u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573823u,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi));
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573826u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x41573826u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157382Bu,cpu,fp,flags); /* movss xmm1, dword ptr [esp + 0x10] */ mov_memory(1u,(g(R::Esp)+0x10u),4u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573831u,cpu,fp,flags); /* cmp ax, 1 */ compare_ax(1u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573835u,cpu,fp,flags); /* jne 0x4157383a */ if((flags.read(0x40u)!=0)==false)goto L4157383A;
L41573837: FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573837u,cpu,fp,flags); /* xorps xmm1, xmm1 */ zero(1u);
L4157383A: FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157383Au,cpu,fp,flags); /* movsd xmm0, qword ptr [0x4206cdc8] */ mov_memory(0u,(0u+0x4206CDC8u),8u,false);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573842u,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ store_xmm((g(R::Esp)+0x8u),0u,8u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573848u,cpu,fp,flags); /* xorps xmm0, xmm0 */ zero(0u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157384Bu,cpu,fp,flags); /* cvtss2sd xmm0, xmm1 */ numeric(0x4157384Bu,O::Cvtss2sd,0u,1u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157384Fu,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ store_xmm((g(R::Esp)),0u,8u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573854u,cpu,fp,flags); /* call 0x42031040 */ fmod(0x41573854u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573859u,cpu,fp,flags); /* fstp dword ptr [esp + 0x14] */ fstp(0x41573859u,1u,(g(R::Esp)+0x14u));
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157385Du,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x14] */ mov_memory(0u,(g(R::Esp)+0x14u),4u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573863u,cpu,fp,flags); /* movss xmm1, dword ptr [0x4206cdd0] */ mov_memory(1u,(0u+0x4206CDD0u),4u,false);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157386Bu,cpu,fp,flags); /* addss xmm1, xmm0 */ numeric(0x4157386Bu,O::Addss,1u,0u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157386Fu,cpu,fp,flags); /* movss xmm2, dword ptr [0x4206cdd4] */ mov_memory(2u,(0u+0x4206CDD4u),4u,false);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573877u,cpu,fp,flags); /* cmpltss xmm2, xmm0 */ numeric(0x41573877u,O::CmpLtSs,2u,0u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157387Cu,cpu,fp,flags); /* andps xmm1, xmm2 */ bitwise(1u,2u,0u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157387Fu,cpu,fp,flags); /* andnps xmm2, xmm0 */ bitwise(2u,0u,1u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573882u,cpu,fp,flags); /* orps xmm2, xmm1 */ bitwise(2u,1u,2u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573885u,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206cdd8] */ mov_memory(0u,(0u+0x4206CDD8u),4u,false);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157388Du,cpu,fp,flags); /* addss xmm0, xmm2 */ numeric(0x4157388Du,O::Addss,0u,2u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573891u,cpu,fp,flags); /* movaps xmm1, xmm2 */ fp.copy_field({F::XmmRegister,1},0,{F::XmmRegister,2},0,16);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x41573894u,cpu,fp,flags); /* cmpltss xmm1, dword ptr [0x4206cddc] */ numeric(0x41573894u,O::CmpLtSs,1u,0u,(0u+0x4206CDDCu),true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x4157389Du,cpu,fp,flags); /* andps xmm0, xmm1 */ bitwise(0u,1u,0u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738A0u,cpu,fp,flags); /* andnps xmm1, xmm2 */ bitwise(1u,2u,1u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738A3u,cpu,fp,flags); /* orps xmm1, xmm0 */ bitwise(1u,0u,2u);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738A6u,cpu,fp,flags); /* maxss xmm1, dword ptr [0x4206cdf0] */ numeric(0x415738A6u,O::Maxss,1u,0u,(0u+0x4206CDF0u),true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738AEu,cpu,fp,flags); /* minss xmm1, dword ptr [0x4206cdec] */ numeric(0x415738AEu,O::Minss,1u,0u,(0u+0x4206CDECu),true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738B6u,cpu,fp,flags); /* movss dword ptr [esi], xmm1 */ store_xmm((g(R::Esi)),1u,4u,false);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738BAu,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 8] */ mov_memory(0u,(g(R::Esi)+0x8u),4u,false);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738BFu,cpu,fp,flags); /* maxss xmm0, dword ptr [0x4206fc10] */ numeric(0x415738BFu,O::Maxss,0u,0u,(0u+0x4206FC10u),true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738C7u,cpu,fp,flags); /* minss xmm0, dword ptr [0x4206fc14] */ numeric(0x415738C7u,O::Minss,0u,0u,(0u+0x4206FC14u),true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738CFu,cpu,fp,flags); /* movss dword ptr [esi + 8], xmm0 */ store_xmm((g(R::Esi)+0x8u),0u,4u,false);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738D4u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x20] */ set(R::Ecx,integer((g(R::Esp)+0x20u),true));
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738D8u,cpu,fp,flags); /* xor ecx, esp */ {const U value=g(R::Ecx)^g(R::Esp);set(R::Ecx,value);logical(value);}
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738DAu,cpu,fp,flags); /* call 0x41da7c5c */ cookie(0x415738DAu);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738DFu,cpu,fp,flags); /* mov eax, esi */ cpu.reg(R::Eax)=cpu.reg(R::Esi);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738E1u,cpu,fp,flags); /* add esp, 0x24 */ stack_arithmetic(0x24u,true);
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738E4u,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738E5u,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
FC_ANGLE_NORMALIZATION_NATIVE_TRACE(0x415738E6u,cpu,fp,flags); /* ret  */ cpu.return_from_closed(parent.return_eip,0);return;
    }
};
} // namespace
void normalize_candidate_angles_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateAngleNormalizationNativeComponents& components){NormalizationSource(call,cpu,fp,flags,components,nullptr).run();}
void normalize_candidate_angles_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateAngleNormalizationNativeComponents& components,NativeFmodSharedNativeComponents& fmod){NormalizationSource(call,cpu,fp,flags,components,&fmod).run();}
} // namespace fc
