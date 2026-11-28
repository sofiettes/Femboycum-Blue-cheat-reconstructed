#include "fc/candidate_movement_trace_shared_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_native_cookie.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#ifndef FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE
#define FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void movement_trace_unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
class MovementTraceSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;CandidateNativeConditionState& flags;CandidateMovementTraceSharedNativeComponents& c;
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U a,U n,bool stack=false){const auto b=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(b.size()!=n)movement_trace_unsupported("movement trace short integer operand");U value=0;for(U i=0;i<n;++i)value|=U(b[i])<<(i*8);return value;}
 void store(U a,U value,U n,bool stack=false){std::array<std::uint8_t,4>b{};for(U i=0;i<n;++i)b[i]=std::uint8_t(value>>(i*8));if(stack)cpu.write_stack_bytes(a,{b.data(),n});else cpu.storage().write_bytes(a,{b.data(),n});}
 void arithmetic(U a,U b,U result,bool addition){const bool carry=addition?W(a)+b>0xFFFFFFFFu:a<b,overflow=addition?((~(a^b)&(a^result)&0x80000000u)!=0):(((a^b)&(a^result)&0x80000000u)!=0);flags.apply({All,(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|((result&0x80000000u)?SF:0)|((a^b^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0),0});}
 void adjust(R r,U b,bool addition){const U a=g(r),result=addition?a+b:a-b;set(r,result);arithmetic(a,b,result,addition);}
 void logical(U value){flags.apply({All&~AF,(value==0?ZF:0)|((value&0x80000000u)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});}
 static Key xmm(U index){return{Field::XmmRegister,std::uint8_t(index)};}
 static void aligned(U a){if(a&15u)movement_trace_unsupported("movement trace legacy packed memory requires16-byte alignment");}
 CandidateNativeFpBytes capture(U a,U n,bool stack){const auto b=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(b.size()!=n)movement_trace_unsupported("movement trace short FP operand");CandidateNativeFpBytes out{};out.size=std::uint8_t(n);for(U i=0;i<n;++i)out.bytes[i]=b[i];return out;}
 void xmm_load(U a,U to,U n,bool stack,bool packed){if(packed)aligned(a);const auto b=capture(a,n,stack);std::array<std::uint8_t,16> out{};for(U i=0;i<n;++i)out[i]=b.bytes[i];fp.write_field(xmm(to),0,out);}
 void xmm_store(U a,U from,U n,bool stack){const auto b=fp.read_field(xmm(from),0,n);if(stack)cpu.write_stack_bytes(a,{b.bytes.data(),n});else cpu.storage().write_bytes(a,{b.bytes.data(),n});}
 void shuffle(U to,U from,U control){std::array<std::uint8_t,16> out{};for(U lane=0;lane<4;++lane){const U selected=(control>>(lane*2))&3u;const auto b=fp.read_field(xmm(lane<2?to:from),selected*4,4);for(U n=0;n<4;++n)out[lane*4+n]=b.bytes[n];}fp.write_field(xmm(to),0,out);}
 void numeric(U site,Op opcode,U to,U from,Kind kind,U token=0,U width=4,bool stack=false){CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;request.xmm_destination=std::uint8_t(to);request.xmm_source=std::uint8_t(from);request.operand_kind=kind;if(kind==Kind::CapturedMemory){if(width==16)aligned(token);request.origin.memory_token=token;request.captured_operand=capture(token,width,stack);}auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();fp.commit_instruction(prepared,flags);if(completion==CandidateNativeFpCompletion::ExceptionDelivered)movement_trace_unsupported("movement trace FP exception delivered; native OS continuation unavailable");}
 void engine(U table,U target){const auto call=cpu.begin_call(0x4146B2C2,3);CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);c.effects.engine_virtual14_from_target(entry,joint.context().entry_fp,table,target);joint.complete();}
 void cookie(){const auto call=cpu.begin_call(0x4146B2CB,5);check_candidate_cookie_with_abi_ordinary(call,cpu,flags);}
public:
 MovementTraceSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateMovementTraceSharedNativeComponents& c):parent(call),cpu(cpu),fp(fp),flags(flags),c(c){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)movement_trace_unsupported("movement trace entry ESP differs from issued CALL");}
 void run(){goto L4146B100;
L4146B100: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B100u,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L4146B101;
L4146B101: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B101u,cpu,fp,flags); /* mov ebp, esp */ cpu.reg(R::Ebp)=cpu.reg(R::Esp);
 goto L4146B103;
L4146B103: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B103u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L4146B104;
L4146B104: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B104u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L4146B105;
L4146B105: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B105u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L4146B106;
L4146B106: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B106u,cpu,fp,flags); /* and esp, 0xfffffff0 */ {const U result=g(R::Esp)&0xFFFFFFF0u;set(R::Esp,result);logical(result);}
 goto L4146B109;
L4146B109: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B109u,cpu,fp,flags); /* sub esp, 0x70 */ adjust(R::Esp,0x70u,false);
 goto L4146B10C;
L4146B10C: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B10Cu,cpu,fp,flags); /* mov edx, ecx */ cpu.reg(R::Edx)=cpu.reg(R::Ecx);
 goto L4146B10E;
L4146B10E: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B10Eu,cpu,fp,flags); /* mov esi, dword ptr [ebp + 0x14] */ set(R::Esi,load((g(R::Ebp)+0x14u),4u,true));
 goto L4146B111;
L4146B111: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B111u,cpu,fp,flags); /* mov eax, dword ptr [ebp + 8] */ set(R::Eax,load((g(R::Ebp)+0x8u),4u,true));
 goto L4146B114;
L4146B114: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B114u,cpu,fp,flags); /* mov ecx, dword ptr [ebp + 0xc] */ set(R::Ecx,load((g(R::Ebp)+0xCu),4u,true));
 goto L4146B117;
L4146B117: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B117u,cpu,fp,flags); /* mov edi, dword ptr [0x42262700] */ set(R::Edi,load((0x42262700u),4u,false));
 goto L4146B11D;
L4146B11D: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B11Du,cpu,fp,flags); /* xor edi, ebp */ {const U result=g(R::Edi)^g(R::Ebp);set(R::Edi,result);logical(result);}
 goto L4146B11F;
L4146B11F: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B11Fu,cpu,fp,flags); /* mov dword ptr [esp + 0x68], edi */ store((g(R::Esp)+0x68u),g(R::Edi),4u,true);
 goto L4146B123;
L4146B123: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B123u,cpu,fp,flags); /* movss xmm5, dword ptr [ecx + 8] */ xmm_load((g(R::Ecx)+0x8u),5u,4u,false,false);
 goto L4146B128;
L4146B128: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B128u,cpu,fp,flags); /* movss xmm4, dword ptr [eax + 8] */ xmm_load((g(R::Eax)+0x8u),4u,4u,false,false);
 goto L4146B12D;
L4146B12D: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B12Du,cpu,fp,flags); /* subss xmm5, xmm4 */ numeric(0x4146B12Du,Op::Subss,5u,4u,Kind::XmmRegister);
 goto L4146B131;
L4146B131: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B131u,cpu,fp,flags); /* movss dword ptr [esp + 0x28], xmm5 */ xmm_store((g(R::Esp)+0x28u),5u,4u,true);
 goto L4146B137;
L4146B137: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B137u,cpu,fp,flags); /* mov dword ptr [esp + 0x50], 0 */ store((g(R::Esp)+0x50u),0x0u,4u,true);
 goto L4146B13F;
L4146B13F: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B13Fu,cpu,fp,flags); /* mulss xmm5, xmm5 */ numeric(0x4146B13Fu,Op::Mulss,5u,5u,Kind::XmmRegister);
 goto L4146B143;
L4146B143: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B143u,cpu,fp,flags); /* movss xmm0, dword ptr [edx + 0x14] */ xmm_load((g(R::Edx)+0x14u),0u,4u,false,false);
 goto L4146B148;
L4146B148: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B148u,cpu,fp,flags); /* movss xmm3, dword ptr [edx + 0x20] */ xmm_load((g(R::Edx)+0x20u),3u,4u,false,false);
 goto L4146B14D;
L4146B14D: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B14Du,cpu,fp,flags); /* movaps xmm2, xmm3 */ fp.copy_field(xmm(2u),0,xmm(3u),0,16);
 goto L4146B150;
L4146B150: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B150u,cpu,fp,flags); /* subss xmm2, xmm0 */ numeric(0x4146B150u,Op::Subss,2u,0u,Kind::XmmRegister);
 goto L4146B154;
L4146B154: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B154u,cpu,fp,flags); /* movss xmm1, dword ptr [0x4205a518] */ xmm_load((0x4205A518u),1u,4u,false,false);
 goto L4146B15C;
L4146B15C: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B15Cu,cpu,fp,flags); /* mulss xmm2, xmm1 */ numeric(0x4146B15Cu,Op::Mulss,2u,1u,Kind::XmmRegister);
 goto L4146B160;
L4146B160: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B160u,cpu,fp,flags); /* movss dword ptr [esp + 0x48], xmm2 */ xmm_store((g(R::Esp)+0x48u),2u,4u,true);
 goto L4146B166;
L4146B166: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B166u,cpu,fp,flags); /* mulss xmm2, xmm2 */ numeric(0x4146B166u,Op::Mulss,2u,2u,Kind::XmmRegister);
 goto L4146B16A;
L4146B16A: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B16Au,cpu,fp,flags); /* addss xmm0, xmm3 */ numeric(0x4146B16Au,Op::Addss,0u,3u,Kind::XmmRegister);
 goto L4146B16E;
L4146B16E: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B16Eu,cpu,fp,flags); /* movsd xmm3, qword ptr [eax] */ xmm_load((g(R::Eax)),3u,8u,false,false);
 goto L4146B172;
L4146B172: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B172u,cpu,fp,flags); /* movsd xmm6, qword ptr [ecx] */ xmm_load((g(R::Ecx)),6u,8u,false,false);
 goto L4146B176;
L4146B176: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B176u,cpu,fp,flags); /* subps xmm6, xmm3 */ numeric(0x4146B176u,Op::Subps,6u,3u,Kind::XmmRegister);
 goto L4146B179;
L4146B179: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B179u,cpu,fp,flags); /* movlps qword ptr [esp + 0x20], xmm6 */ xmm_store((g(R::Esp)+0x20u),6u,8u,true);
 goto L4146B17E;
L4146B17E: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B17Eu,cpu,fp,flags); /* mulps xmm6, xmm6 */ numeric(0x4146B17Eu,Op::Mulps,6u,6u,Kind::XmmRegister);
 goto L4146B181;
L4146B181: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B181u,cpu,fp,flags); /* addss xmm5, xmm6 */ numeric(0x4146B181u,Op::Addss,5u,6u,Kind::XmmRegister);
 goto L4146B185;
L4146B185: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B185u,cpu,fp,flags); /* shufps xmm6, xmm6, 0x55 */ shuffle(6u,6u,0x55u);
 goto L4146B189;
L4146B189: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B189u,cpu,fp,flags); /* addss xmm6, xmm5 */ numeric(0x4146B189u,Op::Addss,6u,5u,Kind::XmmRegister);
 goto L4146B18D;
L4146B18D: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B18Du,cpu,fp,flags); /* xorps xmm5, xmm5 */ {std::array<std::uint8_t,16> zero{};fp.write_field(xmm(5u),0,zero);}
 goto L4146B190;
L4146B190: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B190u,cpu,fp,flags); /* ucomiss xmm6, xmm5 */ numeric(0x4146B190u,Op::Ucomiss,6u,5u,Kind::XmmRegister);
 goto L4146B193;
L4146B193: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B193u,cpu,fp,flags); /* mulss xmm1, xmm0 */ numeric(0x4146B193u,Op::Mulss,1u,0u,Kind::XmmRegister);
 goto L4146B197;
L4146B197: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B197u,cpu,fp,flags); /* setne byte ptr [esp + 0x55] */ store((g(R::Esp)+0x55u),U(flags.read(ZF)==0),1u,true);
 goto L4146B19C;
L4146B19C: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B19Cu,cpu,fp,flags); /* addss xmm1, xmm4 */ numeric(0x4146B19Cu,Op::Addss,1u,4u,Kind::XmmRegister);
 goto L4146B1A0;
L4146B1A0: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1A0u,cpu,fp,flags); /* movsd xmm4, qword ptr [edx + 0xc] */ xmm_load((g(R::Edx)+0xCu),4u,8u,false,false);
 goto L4146B1A5;
L4146B1A5: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1A5u,cpu,fp,flags); /* movsd xmm6, qword ptr [edx + 0x18] */ xmm_load((g(R::Edx)+0x18u),6u,8u,false,false);
 goto L4146B1AA;
L4146B1AA: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1AAu,cpu,fp,flags); /* movaps xmm7, xmm6 */ fp.copy_field(xmm(7u),0,xmm(6u),0,16);
 goto L4146B1AD;
L4146B1AD: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1ADu,cpu,fp,flags); /* subps xmm7, xmm4 */ numeric(0x4146B1ADu,Op::Subps,7u,4u,Kind::XmmRegister);
 goto L4146B1B0;
L4146B1B0: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1B0u,cpu,fp,flags); /* movaps xmm5, xmmword ptr [0x4205a520] */ xmm_load((0x4205A520u),5u,16u,false,true);
 goto L4146B1B7;
L4146B1B7: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1B7u,cpu,fp,flags); /* mulps xmm7, xmm5 */ numeric(0x4146B1B7u,Op::Mulps,7u,5u,Kind::XmmRegister);
 goto L4146B1BA;
L4146B1BA: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1BAu,cpu,fp,flags); /* movlps qword ptr [esp + 0x40], xmm7 */ xmm_store((g(R::Esp)+0x40u),7u,8u,true);
 goto L4146B1BF;
L4146B1BF: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1BFu,cpu,fp,flags); /* mulps xmm7, xmm7 */ numeric(0x4146B1BFu,Op::Mulps,7u,7u,Kind::XmmRegister);
 goto L4146B1C2;
L4146B1C2: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1C2u,cpu,fp,flags); /* addss xmm2, xmm7 */ numeric(0x4146B1C2u,Op::Addss,2u,7u,Kind::XmmRegister);
 goto L4146B1C6;
L4146B1C6: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1C6u,cpu,fp,flags); /* shufps xmm7, xmm7, 0x55 */ shuffle(7u,7u,0x55u);
 goto L4146B1CA;
L4146B1CA: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1CAu,cpu,fp,flags); /* addss xmm7, xmm2 */ numeric(0x4146B1CAu,Op::Addss,7u,2u,Kind::XmmRegister);
 goto L4146B1CE;
L4146B1CE: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1CEu,cpu,fp,flags); /* xorps xmm2, xmm2 */ {std::array<std::uint8_t,16> zero{};fp.write_field(xmm(2u),0,zero);}
 goto L4146B1D1;
L4146B1D1: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1D1u,cpu,fp,flags); /* cvtss2sd xmm2, xmm7 */ numeric(0x4146B1D1u,Op::Cvtss2sd,2u,7u,Kind::XmmRegister);
 goto L4146B1D5;
L4146B1D5: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1D5u,cpu,fp,flags); /* ucomisd xmm2, qword ptr [0x4206d050] */ numeric(0x4146B1D5u,Op::Ucomisd,2u,0u,Kind::CapturedMemory,(0x4206D050u),8u,false);
 goto L4146B1DD;
L4146B1DD: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1DDu,cpu,fp,flags); /* setb byte ptr [esp + 0x54] */ store((g(R::Esp)+0x54u),U(flags.read(CF)!=0),1u,true);
 goto L4146B1E2;
L4146B1E2: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1E2u,cpu,fp,flags); /* addps xmm4, xmm6 */ numeric(0x4146B1E2u,Op::Addps,4u,6u,Kind::XmmRegister);
 goto L4146B1E5;
L4146B1E5: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1E5u,cpu,fp,flags); /* mulps xmm5, xmm4 */ numeric(0x4146B1E5u,Op::Mulps,5u,4u,Kind::XmmRegister);
 goto L4146B1E8;
L4146B1E8: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1E8u,cpu,fp,flags); /* addps xmm5, xmm3 */ numeric(0x4146B1E8u,Op::Addps,5u,3u,Kind::XmmRegister);
 goto L4146B1EB;
L4146B1EB: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1EBu,cpu,fp,flags); /* movlps qword ptr [esp + 0x10], xmm5 */ xmm_store((g(R::Esp)+0x10u),5u,8u,true);
 goto L4146B1F0;
L4146B1F0: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1F0u,cpu,fp,flags); /* movss dword ptr [esp + 0x18], xmm1 */ xmm_store((g(R::Esp)+0x18u),1u,4u,true);
 goto L4146B1F6;
L4146B1F6: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1F6u,cpu,fp,flags); /* mulps xmm4, xmmword ptr [0x4206d060] */ numeric(0x4146B1F6u,Op::Mulps,4u,0u,Kind::CapturedMemory,(0x4206D060u),16u,false);
 goto L4146B1FD;
L4146B1FD: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B1FDu,cpu,fp,flags); /* mulss xmm0, dword ptr [0x4205a530] */ numeric(0x4146B1FDu,Op::Mulss,0u,0u,Kind::CapturedMemory,(0x4205A530u),4u,false);
 goto L4146B205;
L4146B205: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B205u,cpu,fp,flags); /* movlps qword ptr [esp + 0x30], xmm4 */ xmm_store((g(R::Esp)+0x30u),4u,8u,true);
 goto L4146B20A;
L4146B20A: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B20Au,cpu,fp,flags); /* movss dword ptr [esp + 0x38], xmm0 */ xmm_store((g(R::Esp)+0x38u),0u,4u,true);
 goto L4146B210;
L4146B210: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B210u,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L4146B216;
L4146B216: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B216u,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L4146B21C;
L4146B21C: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B21Cu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ adjust(R::Ecx,load((g(R::Eax)+0xA4u),4u,false),true);
 goto L4146B222;
L4146B222: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B222u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ adjust(R::Ecx,load((g(R::Eax)+0xB8u),4u,false),true);
 goto L4146B228;
L4146B228: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B228u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ adjust(R::Ecx,load((g(R::Eax)+0xBCu),4u,false),true);
 goto L4146B22E;
L4146B22E: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B22Eu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ adjust(R::Ecx,load((g(R::Eax)+0x64u),4u,false),true);
 goto L4146B231;
L4146B231: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B231u,cpu,fp,flags); /* mov edi, dword ptr [ebp + 0x10] */ set(R::Edi,load((g(R::Ebp)+0x10u),4u,true));
 goto L4146B234;
L4146B234: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B234u,cpu,fp,flags); /* mov eax, 0x8c2b81f4 */ set(R::Eax,0x8C2B81F4u);
 goto L4146B239;
L4146B239: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B239u,cpu,fp,flags); /* sub eax, 0x6dac3b */ adjust(R::Eax,0x6DAC3Bu,false);
 goto L4146B23E;
L4146B23E: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B23Eu,cpu,fp,flags); /* add eax, 0x14b15126 */ adjust(R::Eax,0x14B15126u,true);
 goto L4146B243;
L4146B243: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B243u,cpu,fp,flags); /* add eax, 0x23bb5b28 */ adjust(R::Eax,0x23BB5B28u,true);
 goto L4146B248;
L4146B248: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B248u,cpu,fp,flags); /* add eax, 0x28610214 */ adjust(R::Eax,0x28610214u,true);
 goto L4146B24D;
L4146B24D: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B24Du,cpu,fp,flags); /* sub eax, 0x74bda648 */ adjust(R::Eax,0x74BDA648u,false);
 goto L4146B252;
L4146B252: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B252u,cpu,fp,flags); /* xor eax, 0x77cdddf3 */ {const U result=g(R::Eax)^0x77CDDDF3u;set(R::Eax,result);logical(result);}
 goto L4146B257;
L4146B257: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B257u,cpu,fp,flags); /* mov dword ptr [esp + 0xc], eax */ store((g(R::Esp)+0xCu),g(R::Eax),4u,true);
 goto L4146B25B;
L4146B25B: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B25Bu,cpu,fp,flags); /* cmp dword ptr [esp + 0xc], ecx */ {const U a=load((g(R::Esp)+0xCu),4u,true),b=g(R::Ecx);arithmetic(a,b,a-b,false);}
 goto L4146B25F;
L4146B25F: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B25Fu,cpu,fp,flags); /* je 0x4146b287 */ if(flags.read(ZF)==0)movement_trace_unsupported("movement trace PEB guard reached opaque alternative");
 goto L4146B287;
L4146B287: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B287u,cpu,fp,flags); /* mov eax, 0xcdfd0ae1 */ set(R::Eax,c.operands.instruction_operand_word(0x4146B288));
 goto L4146B28C;
L4146B28C: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B28Cu,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B28D;
L4146B28D: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B28Du,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B28E;
L4146B28E: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B28Eu,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B28F;
L4146B28F: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B28Fu,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B290;
L4146B290: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B290u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B291;
L4146B291: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B291u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B292;
L4146B292: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B292u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B293;
L4146B293: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B293u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B294;
L4146B294: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B294u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B295;
L4146B295: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B295u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B296;
L4146B296: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B296u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B297;
L4146B297: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B297u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B298;
L4146B298: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B298u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B299;
L4146B299: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B299u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B29A;
L4146B29A: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B29Au,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B29B;
L4146B29B: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B29Bu,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B29C;
L4146B29C: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B29Cu,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B29D;
L4146B29D: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B29Du,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B29E;
L4146B29E: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B29Eu,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B29F;
L4146B29F: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B29Fu,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B2A0;
L4146B2A0: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2A0u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B2A1;
L4146B2A1: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2A1u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B2A2;
L4146B2A2: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2A2u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B2A3;
L4146B2A3: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2A3u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B2A4;
L4146B2A4: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2A4u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B2A5;
L4146B2A5: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2A5u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B2A6;
L4146B2A6: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2A6u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B2A7;
L4146B2A7: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2A7u,cpu,fp,flags); /* nop  */ /* actual wrapper NOP */
 goto L4146B2A8;
L4146B2A8: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2A8u,cpu,fp,flags); /* jmp 0x4146b2aa */ goto L4146B2AA;
L4146B2AA: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2AAu,cpu,fp,flags); /* mov dword ptr [esp + 0xc], eax */ store((g(R::Esp)+0xCu),g(R::Eax),4u,true);
 goto L4146B2AE;
L4146B2AE: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2AEu,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0xc] */ set(R::Ecx,load((g(R::Esp)+0xCu),4u,true));
 goto L4146B2B2;
L4146B2B2: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2B2u,cpu,fp,flags); /* add edx, 0xf8 */ adjust(R::Edx,0xF8u,true);
 goto L4146B2B8;
L4146B2B8: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2B8u,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L4146B2BA;
L4146B2BA: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2BAu,cpu,fp,flags); /* lea ebx, [esp + 0x10] */ set(R::Ebx,(g(R::Esp)+0x10u));
 goto L4146B2BE;
L4146B2BE: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2BEu,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L4146B2BF;
L4146B2BF: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2BFu,cpu,fp,flags); /* push edx */ cpu.push_word(g(R::Edx));
 goto L4146B2C0;
L4146B2C0: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2C0u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L4146B2C1;
L4146B2C1: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2C1u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L4146B2C2;
L4146B2C2: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2C2u,cpu,fp,flags); /* call dword ptr [eax + 0x14] */ {const U table=g(R::Eax),target=load(table+0x14,4);engine(table,target);}
 goto L4146B2C5;
L4146B2C5: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2C5u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x68] */ set(R::Ecx,load((g(R::Esp)+0x68u),4u,true));
 goto L4146B2C9;
L4146B2C9: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2C9u,cpu,fp,flags); /* xor ecx, ebp */ {const U result=g(R::Ecx)^g(R::Ebp);set(R::Ecx,result);logical(result);}
 goto L4146B2CB;
L4146B2CB: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2CBu,cpu,fp,flags); /* call 0x41da7c5c */ cookie();
 goto L4146B2D0;
L4146B2D0: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2D0u,cpu,fp,flags); /* lea esp, [ebp - 0xc] */ set(R::Esp,(g(R::Ebp)+0xFFFFFFF4u));
 goto L4146B2D3;
L4146B2D3: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2D3u,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L4146B2D4;
L4146B2D4: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2D4u,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
 goto L4146B2D5;
L4146B2D5: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2D5u,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());
 goto L4146B2D6;
L4146B2D6: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2D6u,cpu,fp,flags); /* pop ebp */ set(R::Ebp,cpu.pop_word());
 goto L4146B2D7;
L4146B2D7: FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(0x4146B2D7u,cpu,fp,flags); /* ret 0x10 */ cpu.return_from_closed(parent.return_eip,16);return;
 }
};
}
void trace_candidate_movement_4146b100_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateMovementTraceSharedNativeComponents& c){MovementTraceSource(call,cpu,fp,flags,c).run();}
}
