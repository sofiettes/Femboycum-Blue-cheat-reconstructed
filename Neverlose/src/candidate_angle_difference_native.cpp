#include "fc/candidate_angle_difference_native.hpp"
#include "fc/candidate_native_leaf.hpp"
#include "fc/candidate_native_cookie.hpp"
#include "fc/native_fmod_shared_native.hpp"
#include <array>
#include <bit>
#ifndef FC_ANGLE_DIFFERENCE_NATIVE_TRACE
#define FC_ANGLE_DIFFERENCE_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;using F=CandidateNativeFpField;
using O=CandidateNativeFpOpcode;using B=CandidateNativeFpBytes;
class DifferenceSource {
    CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;CandidateAngleDifferenceNativeComponents& components;
    NativeFmodSharedNativeComponents* fmod_source;
    U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
    B load(U a,U count,bool stack=false){const auto b=stack?cpu.read_stack_bytes(a,count):cpu.storage().read_bytes(a,count);
        if(b.size()!=count)throw UnsupportedCandidateNativeAbiPath("angle difference short current operand");B out{};out.size=std::uint8_t(count);for(U n=0;n<count;++n)out.bytes[n]=b[n];return out;}
    U word(U a,bool stack=false){const auto b=load(a,4,stack);U out=0;for(U n=0;n<4;++n)out|=U(b.bytes[n])<<(8*n);return out;}
    void put(U a,U value){std::array<std::uint8_t,4>b{};for(U n=0;n<4;++n)b[n]=std::uint8_t(value>>(n*8));cpu.write_stack_bytes(a,b);}
    B xmm(U n,U count=16){return fp.read_field({F::XmmRegister,std::uint8_t(n)},0,count);}
    void mov_memory(U n,U a,U count,bool stack=false){const auto b=load(a,count,stack);std::array<std::uint8_t,16> out{};for(U k=0;k<count;++k)out[k]=b.bytes[k];fp.write_field({F::XmmRegister,std::uint8_t(n)},0,out);}
    void mov_register(U to,U from){fp.copy_field({F::XmmRegister,std::uint8_t(to)},0,{F::XmmRegister,std::uint8_t(from)},0,16);}
    void store_xmm(U a,U n,U count){const auto b=xmm(n,count);cpu.write_stack_bytes(a,{b.bytes.data(),count});}
    void zero(U n){std::array<std::uint8_t,16>b{};fp.write_field({F::XmmRegister,std::uint8_t(n)},0,b);}
    enum class Bits{And,AndNot,Or};
    void bitwise(U to,U from,Bits operation){const auto a=xmm(to),b=xmm(from);std::array<std::uint8_t,16> out{};for(U n=0;n<16;++n){switch(operation){case Bits::And:out[n]=std::uint8_t(a.bytes[n]&b.bytes[n]);break;case Bits::AndNot:out[n]=std::uint8_t(std::uint8_t(~a.bytes[n])&b.bytes[n]);break;case Bits::Or:out[n]=std::uint8_t(a.bytes[n]|b.bytes[n]);break;}}fp.write_field({F::XmmRegister,std::uint8_t(to)},0,out);}
    void arithmetic(U a,U b,U out,bool addition,U width=32){const U mask=width==16?0xFFFFu:0xFFFFFFFFu,sign=width==16?0x8000u:0x80000000u;a&=mask;b&=mask;out&=mask;
        const bool carry=addition?W(a)+b>mask:a<b,overflow=addition?((~(a^b)&(a^out)&sign)!=0):(((a^b)&(a^out)&sign)!=0);
        flags.apply({0x8D5,(carry?1u:0u)|(overflow?0x800u:0u)|(out==0?0x40u:0u)|((out&sign)?0x80u:0u)|((a^b^out)&0x10u)|((std::popcount(out&0xFFu)%2==0)?4u:0u),0});}
    void stack_arithmetic(U b,bool addition){const U a=g(R::Esp),out=addition?a+b:a-b;set(R::Esp,out);arithmetic(a,b,out,addition);}
    void compare_ax(U right){const U left=cpu.reg(R::Eax).read_masked(0xFFFF);arithmetic(left,right,left-right,false,16);}
    void gp_xor(R to,R from){const U out=g(to)^g(from);set(to,out);flags.apply({0x8C5,(out==0?0x40u:0u)|((out&0x80000000u)?0x80u:0u)|((std::popcount(out&0xFFu)%2==0)?4u:0u),0x10});}
    bool equal(){return flags.read(0x40)!=0;}
    void numeric(U site,O opcode,U to=0,U from=0){CandidateNativeFpInstruction r{};r.opcode=opcode;r.origin.evidence_instruction=site;r.xmm_destination=std::uint8_t(to);r.xmm_source=std::uint8_t(from);r.operand_kind=CandidateNativeFpOperandKind::XmmRegister;execute(r);}
    void numeric_memory(U site,O opcode,U to,U a,U count,bool stack=false){CandidateNativeFpInstruction r{};r.opcode=opcode;r.origin.evidence_instruction=site;r.origin.memory_token=a;r.xmm_destination=std::uint8_t(to);r.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;r.captured_operand=load(a,count,stack);execute(r);}
    void memory_numeric(U site,O opcode,U index,U a,U input_count=0){CandidateNativeFpInstruction r{};r.opcode=opcode;r.origin=components.origins.memory_instructions[index];r.origin.evidence_instruction=site;r.origin.memory_token=a;if(input_count){r.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;r.captured_operand=load(a,input_count,true);}execute(r);}
    void execute(const CandidateNativeFpInstruction& r){auto p=fp.prepare_instruction(r,components.numeric,flags);const auto completion=p.completion();if(p.writeback()==CandidateNativeFpWriteback::Produced){const auto b=p.result_bytes();cpu.write_stack_bytes(*r.origin.memory_token,{b.bytes.data(),b.size});}fp.commit_instruction(p,flags);if(completion==CandidateNativeFpCompletion::ExceptionDelivered)throw UnsupportedCandidateNativeAbiPath("angle difference FP exception delivered; OS continuation unavailable");}
    enum class Algorithm{Classify,Fmod,Cookie};
    void invoke(U site,Algorithm operation){const auto call=cpu.begin_call(site,5);if(operation==Algorithm::Classify){candidate_context_float_classification_with_abi_ordinary(call,cpu,flags);return;}if(operation==Algorithm::Cookie){check_candidate_cookie_with_abi_ordinary(call,cpu,flags);return;}if(fmod_source){evaluate_native_fmod_42031040_with_abi_ordinary(call,cpu,fp,flags,*fmod_source);return;}CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);components.algorithms.fmod_42031040(entry,joint.context().entry_fp);joint.complete();}
public:
    DifferenceSource(const CandidateNativeCallBoundary& p,CandidateNativeAbiState& c,CandidateNativeFpState& f,CandidateNativeConditionState& condition,CandidateAngleDifferenceNativeComponents& parts,NativeFmodSharedNativeComponents* source):parent(p),cpu(c),fp(f),flags(condition),components(parts),fmod_source(source){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)throw UnsupportedCandidateNativeAbiPath("angle difference entry ESP differs from issued CALL");}
    void run(){
#define ROW(va) FC_ANGLE_DIFFERENCE_NATIVE_TRACE(va,cpu,fp,flags)
        ROW(0x41573C40u);cpu.push_word(g(R::Esi));
        ROW(0x41573C41u);stack_arithmetic(0x38,false);
        ROW(0x41573C44u);mov_memory(0,g(R::Esp)+0x40,4,true);
        ROW(0x41573C4Au);set(R::Eax,word(0x42262700,false));
        ROW(0x41573C4Fu);gp_xor(R::Eax,R::Esp);
        ROW(0x41573C51u);put(g(R::Esp)+0x34,g(R::Eax));
        ROW(0x41573C55u);store_xmm(g(R::Esp)+0x30,0,4);
        ROW(0x41573C5Bu);set(R::Esi,g(R::Esp)+0x30);
        ROW(0x41573C5Fu);put(g(R::Esp)+0x0,g(R::Esi));
        ROW(0x41573C62u);invoke(0x41573C62,Algorithm::Classify);
        ROW(0x41573C67u);mov_memory(0,g(R::Esp)+0x40,4,true);
        ROW(0x41573C6Du);compare_ax(2);
        ROW(0x41573C71u);if(equal())goto L41573C8D;
        ROW(0x41573C73u);store_xmm(g(R::Esp)+0x30,0,4);
        ROW(0x41573C79u);put(g(R::Esp)+0x0,g(R::Esi));
        ROW(0x41573C7Cu);invoke(0x41573C7C,Algorithm::Classify);
        ROW(0x41573C81u);mov_memory(1,g(R::Esp)+0x40,4,true);
        ROW(0x41573C87u);compare_ax(1);
        ROW(0x41573C8Bu);if(!equal())goto L41573C90;
    L41573C8D:
        ROW(0x41573C8Du);zero(1);
    L41573C90:
        ROW(0x41573C90u);mov_memory(0,0x4206CDC8,8,false);
        ROW(0x41573C98u);store_xmm(g(R::Esp)+0x8,0,8);
        ROW(0x41573C9Eu);zero(0);
        ROW(0x41573CA1u);numeric(0x41573CA1,O::Cvtss2sd,0,1);
        ROW(0x41573CA5u);store_xmm(g(R::Esp)+0x0,0,8);
        ROW(0x41573CAAu);invoke(0x41573CAA,Algorithm::Fmod);
        ROW(0x41573CAFu);memory_numeric(0x41573CAF,O::Fstp32,0,g(R::Esp)+0x1C,0);
        ROW(0x41573CB3u);mov_memory(1,g(R::Esp)+0x1C,4,true);
        ROW(0x41573CB9u);mov_memory(2,0x4206CDD0,4,false);
        ROW(0x41573CC1u);numeric(0x41573CC1,O::Addss,2,1);
        ROW(0x41573CC5u);mov_memory(0,0x4206CDD4,4,false);
        ROW(0x41573CCDu);numeric(0x41573CCD,O::CmpLtSs,0,1);
        ROW(0x41573CD2u);bitwise(2,0,Bits::And);
        ROW(0x41573CD5u);bitwise(0,1,Bits::AndNot);
        ROW(0x41573CD8u);bitwise(0,2,Bits::Or);
        ROW(0x41573CDBu);mov_memory(1,0x4206CDD8,4,false);
        ROW(0x41573CE3u);numeric(0x41573CE3,O::Addss,1,0);
        ROW(0x41573CE7u);mov_register(2,0);
        ROW(0x41573CEAu);numeric_memory(0x41573CEA,O::CmpLtSs,2,0x4206CDDC,4,false);
        ROW(0x41573CF3u);bitwise(1,2,Bits::And);
        ROW(0x41573CF6u);bitwise(2,0,Bits::AndNot);
        ROW(0x41573CF9u);bitwise(2,1,Bits::Or);
        ROW(0x41573CFCu);store_xmm(g(R::Esp)+0x20,2,16);
        ROW(0x41573D01u);mov_memory(0,g(R::Esp)+0x44,4,true);
        ROW(0x41573D07u);store_xmm(g(R::Esp)+0x30,0,4);
        ROW(0x41573D0Du);put(g(R::Esp)+0x0,g(R::Esi));
        ROW(0x41573D10u);invoke(0x41573D10,Algorithm::Classify);
        ROW(0x41573D15u);mov_memory(0,g(R::Esp)+0x44,4,true);
        ROW(0x41573D1Bu);compare_ax(2);
        ROW(0x41573D1Fu);if(equal())goto L41573D3B;
        ROW(0x41573D21u);store_xmm(g(R::Esp)+0x30,0,4);
        ROW(0x41573D27u);put(g(R::Esp)+0x0,g(R::Esi));
        ROW(0x41573D2Au);invoke(0x41573D2A,Algorithm::Classify);
        ROW(0x41573D2Fu);mov_memory(1,g(R::Esp)+0x44,4,true);
        ROW(0x41573D35u);compare_ax(1);
        ROW(0x41573D39u);if(!equal())goto L41573D3E;
    L41573D3B:
        ROW(0x41573D3Bu);zero(1);
    L41573D3E:
        ROW(0x41573D3Eu);mov_memory(0,0x4206CDC8,8,false);
        ROW(0x41573D46u);store_xmm(g(R::Esp)+0x8,0,8);
        ROW(0x41573D4Cu);zero(0);
        ROW(0x41573D4Fu);numeric(0x41573D4F,O::Cvtss2sd,0,1);
        ROW(0x41573D53u);store_xmm(g(R::Esp)+0x0,0,8);
        ROW(0x41573D58u);invoke(0x41573D58,Algorithm::Fmod);
        ROW(0x41573D5Du);memory_numeric(0x41573D5D,O::Fstp32,1,g(R::Esp)+0x18,0);
        ROW(0x41573D61u);mov_memory(1,g(R::Esp)+0x18,4,true);
        ROW(0x41573D67u);mov_memory(2,0x4206CDD0,4,false);
        ROW(0x41573D6Fu);numeric(0x41573D6F,O::Addss,2,1);
        ROW(0x41573D73u);mov_memory(0,0x4206CDD4,4,false);
        ROW(0x41573D7Bu);numeric(0x41573D7B,O::CmpLtSs,0,1);
        ROW(0x41573D80u);bitwise(2,0,Bits::And);
        ROW(0x41573D83u);bitwise(0,1,Bits::AndNot);
        ROW(0x41573D86u);bitwise(0,2,Bits::Or);
        ROW(0x41573D89u);mov_memory(1,0x4206CDD8,4,false);
        ROW(0x41573D91u);numeric(0x41573D91,O::Addss,1,0);
        ROW(0x41573D95u);mov_register(2,0);
        ROW(0x41573D98u);numeric_memory(0x41573D98,O::CmpLtSs,2,0x4206CDDC,4,false);
        ROW(0x41573DA1u);bitwise(1,2,Bits::And);
        ROW(0x41573DA4u);bitwise(2,0,Bits::AndNot);
        ROW(0x41573DA7u);bitwise(2,1,Bits::Or);
        ROW(0x41573DAAu);mov_memory(0,g(R::Esp)+0x20,16,true);
        ROW(0x41573DAFu);numeric(0x41573DAF,O::Subss,0,2);
        ROW(0x41573DB3u);store_xmm(g(R::Esp)+0x20,0,16);
        ROW(0x41573DB8u);store_xmm(g(R::Esp)+0x30,0,4);
        ROW(0x41573DBEu);put(g(R::Esp)+0x0,g(R::Esi));
        ROW(0x41573DC1u);invoke(0x41573DC1,Algorithm::Classify);
        ROW(0x41573DC6u);mov_memory(0,g(R::Esp)+0x20,16,true);
        ROW(0x41573DCBu);compare_ax(2);
        ROW(0x41573DCFu);if(equal())goto L41573DEA;
        ROW(0x41573DD1u);store_xmm(g(R::Esp)+0x30,0,4);
        ROW(0x41573DD7u);put(g(R::Esp)+0x0,g(R::Esi));
        ROW(0x41573DDAu);invoke(0x41573DDA,Algorithm::Classify);
        ROW(0x41573DDFu);mov_memory(1,g(R::Esp)+0x20,16,true);
        ROW(0x41573DE4u);compare_ax(1);
        ROW(0x41573DE8u);if(!equal())goto L41573DED;
    L41573DEA:
        ROW(0x41573DEAu);zero(1);
    L41573DED:
        ROW(0x41573DEDu);mov_memory(0,0x4206CDC8,8,false);
        ROW(0x41573DF5u);store_xmm(g(R::Esp)+0x8,0,8);
        ROW(0x41573DFBu);zero(0);
        ROW(0x41573DFEu);numeric(0x41573DFE,O::Cvtss2sd,0,1);
        ROW(0x41573E02u);store_xmm(g(R::Esp)+0x0,0,8);
        ROW(0x41573E07u);invoke(0x41573E07,Algorithm::Fmod);
        ROW(0x41573E0Cu);memory_numeric(0x41573E0C,O::Fstp32,2,g(R::Esp)+0x10,0);
        ROW(0x41573E10u);mov_memory(0,g(R::Esp)+0x10,4,true);
        ROW(0x41573E16u);mov_memory(1,0x4206CDD0,4,false);
        ROW(0x41573E1Eu);numeric(0x41573E1E,O::Addss,1,0);
        ROW(0x41573E22u);mov_memory(2,0x4206CDD4,4,false);
        ROW(0x41573E2Au);numeric(0x41573E2A,O::CmpLtSs,2,0);
        ROW(0x41573E2Fu);bitwise(1,2,Bits::And);
        ROW(0x41573E32u);bitwise(2,0,Bits::AndNot);
        ROW(0x41573E35u);bitwise(2,1,Bits::Or);
        ROW(0x41573E38u);mov_memory(0,0x4206CDD8,4,false);
        ROW(0x41573E40u);mov_register(1,2);
        ROW(0x41573E43u);numeric_memory(0x41573E43,O::CmpLtSs,1,0x4206CDDC,4,false);
        ROW(0x41573E4Cu);numeric(0x41573E4C,O::Addss,0,2);
        ROW(0x41573E50u);bitwise(0,1,Bits::And);
        ROW(0x41573E53u);bitwise(1,2,Bits::AndNot);
        ROW(0x41573E56u);bitwise(1,0,Bits::Or);
        ROW(0x41573E59u);store_xmm(g(R::Esp)+0x14,1,4);
        ROW(0x41573E5Fu);memory_numeric(0x41573E5F,O::Fld32,3,g(R::Esp)+0x14,4);
        ROW(0x41573E63u);memory_numeric(0x41573E63,O::Fstp80,4,g(R::Esp)+0x20,0);
        ROW(0x41573E67u);set(R::Ecx,word(g(R::Esp)+0x34,true));
        ROW(0x41573E6Bu);gp_xor(R::Ecx,R::Esp);
        ROW(0x41573E6Du);invoke(0x41573E6D,Algorithm::Cookie);
        ROW(0x41573E72u);memory_numeric(0x41573E72,O::Fld80,5,g(R::Esp)+0x20,10);
        ROW(0x41573E76u);stack_arithmetic(0x38,true);
        ROW(0x41573E79u);set(R::Esi,cpu.pop_word());
        ROW(0x41573E7Au);cpu.return_from_closed(parent.return_eip,0);return;
#undef ROW
    }
};
}
void history_angular_delta_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateAngleDifferenceNativeComponents& components){DifferenceSource(call,cpu,fp,flags,components,nullptr).run();}
void history_angular_delta_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateAngleDifferenceNativeComponents& components,NativeFmodSharedNativeComponents& fmod){DifferenceSource(call,cpu,fp,flags,components,&fmod).run();}
}
