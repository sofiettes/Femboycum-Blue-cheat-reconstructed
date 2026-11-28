#include "fc/candidate_angle_vectors_native.hpp"
#include <array>
#include <bit>
#ifndef FC_ANGLE_VECTORS_NATIVE_TRACE
#define FC_ANGLE_VECTORS_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using F=CandidateNativeFpField;using O=CandidateNativeFpOpcode;using B=CandidateNativeFpBytes;
class AngleSource {
    CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;CandidateAngleVectorsNativeComponents& components;
    U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
    B load(U a,U n,bool stack=false){const auto b=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);
        if(b.size()!=n)throw UnsupportedCandidateNativeAbiPath("angle vectors short current operand");
        B out{};out.size=std::uint8_t(n);for(U k=0;k<n;++k)out.bytes[k]=b[k];return out;}
    U word(U a){const auto b=load(a,4,true);U out=0;for(U n=0;n<4;++n)out|=U(b.bytes[n])<<(8*n);return out;}
    B xmm(U n,U extent=16){return fp.read_field({F::XmmRegister,std::uint8_t(n)},0,extent);}
    void mov_memory(U n,U a,U extent,bool stack=false){const auto b=load(a,extent,stack);std::array<std::uint8_t,16> out{};
        for(U k=0;k<extent;++k)out[k]=b.bytes[k];fp.write_field({F::XmmRegister,std::uint8_t(n)},0,out);}
    void mov_register(U to,U from){fp.copy_field({F::XmmRegister,std::uint8_t(to)},0,{F::XmmRegister,std::uint8_t(from)},0,16);}
    void store_xmm(U a,U n,U extent,bool stack=false){const auto b=xmm(n,extent);if(stack)cpu.write_stack_bytes(a,{b.bytes.data(),extent});else cpu.storage().write_bytes(a,{b.bytes.data(),extent});}
    void unpack(U to,U from){const auto a=xmm(to,8),b=xmm(from,8);std::array<std::uint8_t,16> out{};
        for(U n=0;n<4;++n){out[n]=a.bytes[n];out[n+4]=b.bytes[n];out[n+8]=a.bytes[n+4];out[n+12]=b.bytes[n+4];}fp.write_field({F::XmmRegister,std::uint8_t(to)},0,out);}
    void bitxor(U to,U from){const auto a=xmm(to),b=xmm(from);std::array<std::uint8_t,16> out{};
        for(U n=0;n<16;++n)out[n]=std::uint8_t(a.bytes[n]^b.bytes[n]);fp.write_field({F::XmmRegister,std::uint8_t(to)},0,out);}
    void arithmetic(U a,U b,U out,bool addition){constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800;
        const bool carry=addition?W(a)+b>0xFFFFFFFFull:a<b;
        const bool overflow=addition?((~(a^b)&(a^out)&0x80000000u)!=0):(((a^b)&(a^out)&0x80000000u)!=0);
        flags.apply({0x8D5,(carry?CF:0)|(overflow?OF:0)|(out==0?ZF:0)|((out&0x80000000u)?SF:0)|((a^b^out)&AF)|((std::popcount(out&0xFFu)%2==0)?PF:0),0});}
    void stack_arithmetic(U value,bool addition){const U a=g(R::Esp),out=addition?a+value:a-value;set(R::Esp,out);arithmetic(a,value,out,addition);}
    void numeric(U site,O opcode,U to=0,U from=0){CandidateNativeFpInstruction r{};r.opcode=opcode;r.origin.evidence_instruction=site;r.xmm_destination=std::uint8_t(to);r.xmm_source=std::uint8_t(from);r.operand_kind=CandidateNativeFpOperandKind::XmmRegister;
        auto prepared=fp.prepare_instruction(r,components.numeric,flags);const auto completion=prepared.completion();fp.commit_instruction(prepared,flags);
        if(completion==CandidateNativeFpCompletion::ExceptionDelivered)throw UnsupportedCandidateNativeAbiPath("angle vectors FP exception delivered; OS continuation unavailable");}
    void numeric_memory(U site,O opcode,U a){CandidateNativeFpInstruction r{};r.opcode=opcode;r.origin.evidence_instruction=site;r.origin.memory_token=a;
        r.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;r.captured_operand=load(a,4);
        auto prepared=fp.prepare_instruction(r,components.numeric,flags);const auto completion=prepared.completion();fp.commit_instruction(prepared,flags);
        if(completion==CandidateNativeFpCompletion::ExceptionDelivered)throw UnsupportedCandidateNativeAbiPath("angle vectors FP exception delivered; OS continuation unavailable");}
    void fstp(U site,U index,U a){CandidateNativeFpInstruction r{};r.opcode=O::Fstp32;r.origin=components.origins.result_stores[index];r.origin.evidence_instruction=site;r.origin.memory_token=a;
        auto prepared=fp.prepare_instruction(r,components.numeric,flags);const auto completion=prepared.completion();
        if(prepared.writeback()==CandidateNativeFpWriteback::Produced){const auto b=prepared.result_bytes();cpu.write_stack_bytes(a,{b.bytes.data(),b.size});}
        fp.commit_instruction(prepared,flags);if(completion==CandidateNativeFpCompletion::ExceptionDelivered)throw UnsupportedCandidateNativeAbiPath("angle vectors FP exception delivered; OS continuation unavailable");}
    void invoke(U site,bool sine){const auto call=cpu.begin_call(site,5);CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);
        if(sine)components.algorithms.sin_420338d0(entry,joint.context().entry_fp);else components.algorithms.cos_42030390(entry,joint.context().entry_fp);joint.complete();}
public:
    AngleSource(const CandidateNativeCallBoundary& p,CandidateNativeAbiState& c,CandidateNativeFpState& f,
        CandidateNativeConditionState& condition,CandidateAngleVectorsNativeComponents& parts):parent(p),cpu(c),fp(f),flags(condition),components(parts){
        (void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)throw UnsupportedCandidateNativeAbiPath("angle vectors entry ESP differs from issued CALL");}
    void run(){
#define ROW(va) FC_ANGLE_VECTORS_NATIVE_TRACE(va,cpu,fp,flags)
        ROW(0x41574070u);cpu.push_word(g(R::Ebp));
        ROW(0x41574071u);cpu.push_word(g(R::Ebx));
        ROW(0x41574072u);cpu.push_word(g(R::Edi));
        ROW(0x41574073u);cpu.push_word(g(R::Esi));
        ROW(0x41574074u);stack_arithmetic(0x78,false);
        ROW(0x41574077u);set(R::Esi,word(g(R::Esp)+0x98));
        ROW(0x4157407Eu);set(R::Edi,word(g(R::Esp)+0x94));
        ROW(0x41574085u);set(R::Ebx,word(g(R::Esp)+0x90));
        ROW(0x4157408Cu);set(R::Ebp,word(g(R::Esp)+0x8C));
        ROW(0x41574093u);mov_memory(0,g(R::Ebp),4);
        ROW(0x41574098u);numeric_memory(0x41574098,O::Mulss,0x4206D040);
        ROW(0x415740A0u);numeric(0x415740A0,O::Cvtss2sd);
        ROW(0x415740A4u);store_xmm(g(R::Esp)+0x20,0,8,true);
        ROW(0x415740AAu);store_xmm(g(R::Esp),0,8,true);
        ROW(0x415740AFu);invoke(0x415740AF,true);
        ROW(0x415740B4u);fstp(0x415740B4,0,g(R::Esp)+0x18);
        ROW(0x415740B8u);mov_memory(0,g(R::Esp)+0x18,4,true);
        ROW(0x415740BEu);store_xmm(g(R::Esp)+0x68,0,16,true);
        ROW(0x415740C3u);mov_memory(0,g(R::Esp)+0x20,8,true);
        ROW(0x415740C9u);store_xmm(g(R::Esp),0,8,true);
        ROW(0x415740CEu);invoke(0x415740CE,false);
        ROW(0x415740D3u);fstp(0x415740D3,1,g(R::Esp)+0x1C);
        ROW(0x415740D7u);mov_memory(0,g(R::Esp)+0x1C,4,true);
        ROW(0x415740DDu);store_xmm(g(R::Esp)+0x38,0,16,true);
        ROW(0x415740E2u);mov_memory(0,g(R::Ebp)+4,4);
        ROW(0x415740E7u);numeric_memory(0x415740E7,O::Mulss,0x4206D040);
        ROW(0x415740EFu);numeric(0x415740EF,O::Cvtss2sd);
        ROW(0x415740F3u);store_xmm(g(R::Esp)+0x20,0,8,true);
        ROW(0x415740F9u);store_xmm(g(R::Esp),0,8,true);
        ROW(0x415740FEu);invoke(0x415740FE,true);
        ROW(0x41574103u);fstp(0x41574103,2,g(R::Esp)+8);
        ROW(0x41574107u);mov_memory(0,g(R::Esp)+8,4,true);
        ROW(0x4157410Du);store_xmm(g(R::Esp)+0x58,0,16,true);
        ROW(0x41574112u);mov_memory(0,g(R::Esp)+0x20,8,true);
        ROW(0x41574118u);store_xmm(g(R::Esp),0,8,true);
        ROW(0x4157411Du);invoke(0x4157411D,false);
        ROW(0x41574122u);fstp(0x41574122,3,g(R::Esp)+0xC);
        ROW(0x41574126u);mov_memory(0,g(R::Esp)+0xC,4,true);
        ROW(0x4157412Cu);store_xmm(g(R::Esp)+0x48,0,16,true);
        ROW(0x41574131u);mov_memory(0,0x4206D040,4);
        ROW(0x41574139u);numeric_memory(0x41574139,O::Mulss,g(R::Ebp)+8);
        ROW(0x4157413Eu);numeric(0x4157413E,O::Cvtss2sd);
        ROW(0x41574142u);store_xmm(g(R::Esp)+0x30,0,8,true);
        ROW(0x41574148u);store_xmm(g(R::Esp),0,8,true);
        ROW(0x4157414Du);invoke(0x4157414D,true);
        ROW(0x41574152u);fstp(0x41574152,4,g(R::Esp)+0x10);
        ROW(0x41574156u);mov_memory(0,g(R::Esp)+0x10,4,true);
        ROW(0x4157415Cu);store_xmm(g(R::Esp)+0x20,0,16,true);
        ROW(0x41574161u);mov_memory(0,g(R::Esp)+0x30,8,true);
        ROW(0x41574167u);store_xmm(g(R::Esp),0,8,true);
        ROW(0x4157416Cu);invoke(0x4157416C,false);
        ROW(0x41574171u);fstp(0x41574171,5,g(R::Esp)+0x14);
        ROW(0x41574175u);mov_memory(0,g(R::Esp)+0x14,4,true);
        ROW(0x4157417Bu);mov_memory(7,g(R::Esp)+0x48,16,true);
        ROW(0x41574180u);mov_register(1,7);
        ROW(0x41574183u);mov_memory(5,g(R::Esp)+0x58,16,true);
        ROW(0x41574188u);unpack(1,5);
        ROW(0x4157418Bu);mov_memory(2,g(R::Esp)+0x38,16,true);
        ROW(0x41574190u);unpack(2,2);
        ROW(0x41574193u);numeric(0x41574193,O::Mulps,2,1);
        ROW(0x41574196u);store_xmm(g(R::Ebx),2,8);
        ROW(0x41574199u);mov_memory(2,0x4205A560,16);
        ROW(0x415741A0u);mov_memory(6,g(R::Esp)+0x68,16,true);
        ROW(0x415741A5u);mov_register(1,6);
        ROW(0x415741A8u);bitxor(1,2);
        ROW(0x415741ABu);store_xmm(g(R::Ebx)+8,1,4);
        ROW(0x415741B0u);mov_memory(1,g(R::Esp)+0x20,16,true);
        ROW(0x415741B5u);bitxor(2,1);
        ROW(0x415741B8u);mov_register(1,0);
        ROW(0x415741BBu);numeric(0x415741BB,O::Mulss,1,6);
        ROW(0x415741BFu);numeric(0x415741BF,O::Mulss,6,2);
        ROW(0x415741C3u);mov_register(3,6);
        ROW(0x415741C6u);numeric(0x415741C6,O::Mulss,3,7);
        ROW(0x415741CAu);mov_register(4,0);
        ROW(0x415741CDu);numeric(0x415741CD,O::Mulss,4,5);
        ROW(0x415741D1u);numeric(0x415741D1,O::Addss,4,3);
        ROW(0x415741D5u);store_xmm(g(R::Edi),4,4);
        ROW(0x415741D9u);mov_register(4,5);
        ROW(0x415741DCu);numeric(0x415741DC,O::Mulss,6,5);
        ROW(0x415741E0u);mov_register(3,0);
        ROW(0x415741E3u);numeric(0x415741E3,O::Mulss,3,7);
        ROW(0x415741E7u);numeric(0x415741E7,O::Subss,6,3);
        ROW(0x415741EBu);store_xmm(g(R::Edi)+4,6,4);
        ROW(0x415741F0u);mov_memory(5,g(R::Esp)+0x38,16,true);
        ROW(0x415741F5u);numeric(0x415741F5,O::Mulss,2,5);
        ROW(0x415741F9u);store_xmm(g(R::Edi)+8,2,4);
        ROW(0x415741FEu);mov_register(2,1);
        ROW(0x41574201u);numeric(0x41574201,O::Mulss,2,7);
        ROW(0x41574205u);mov_memory(6,g(R::Esp)+0x20,16,true);
        ROW(0x4157420Au);mov_register(3,6);
        ROW(0x4157420Du);numeric(0x4157420D,O::Mulss,3,4);
        ROW(0x41574211u);numeric(0x41574211,O::Addss,3,2);
        ROW(0x41574215u);store_xmm(g(R::Esi),3,4);
        ROW(0x41574219u);numeric(0x41574219,O::Mulss,1,4);
        ROW(0x4157421Du);numeric(0x4157421D,O::Mulss,6,7);
        ROW(0x41574221u);numeric(0x41574221,O::Subss,1,6);
        ROW(0x41574225u);store_xmm(g(R::Esi)+4,1,4);
        ROW(0x4157422Au);numeric(0x4157422A,O::Mulss,0,5);
        ROW(0x4157422Eu);store_xmm(g(R::Esi)+8,0,4);
        ROW(0x41574233u);stack_arithmetic(0x78,true);
        ROW(0x41574236u);set(R::Esi,cpu.pop_word());
        ROW(0x41574237u);set(R::Edi,cpu.pop_word());
        ROW(0x41574238u);set(R::Ebx,cpu.pop_word());
        ROW(0x41574239u);set(R::Ebp,cpu.pop_word());
        ROW(0x4157423Au);cpu.return_from_closed(parent.return_eip,0);
#undef ROW
    }
};
}
void candidate_entry_angle_vectors_with_native_entry_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateAngleVectorsNativeComponents& components){AngleSource(call,cpu,fp,flags,components).run();}
}
