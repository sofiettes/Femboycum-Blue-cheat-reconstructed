#include "fc/point_scalar_loss_shared_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_native_cookie.hpp"
#include "fc/point_scalar_exit_shared_native.hpp"
#include "fc/candidate_relation_shared_native.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#ifndef FC_SCALAR_LOSS_SHARED_NATIVE_TRACE
#define FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
enum class Algorithm {Relation,Exit,Float,Trace,Surface};
// Capture the four selected lanes before the single destination write. Unused
// source bytes remain lazy, including when both register operands alias.
void loss_shuffle_lanes(CandidateNativeFpState& fp,U destination,U source,U control){
 std::array<std::uint8_t,16> result{};
 for(U lane=0;lane<4;++lane){const U selected=(control>>(lane*2))&3u;const auto bytes=fp.read_field({Field::XmmRegister,std::uint8_t(lane<2?destination:source)},selected*4,4);for(U n=0;n<4;++n)result[lane*4+n]=bytes.bytes[n];}
 fp.write_field({Field::XmmRegister,std::uint8_t(destination)},0,result);
}
class LossSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
 CandidateNativeConditionState& flags;PointScalarLossSharedNativeComponents& c;PointScalarLossSharedNativeOrigins origins;
 PointScalarExitSharedNativeComponents* exit_components;
 CandidateRelationSharedNativeComponents* relation_components;
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U a,U n,bool stack){const auto bytes=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(bytes.size()!=n)unsupported("scalar loss short integer operand");U value=0;for(U i=0;i<n;++i)value|=U(bytes[i])<<(i*8);return value;}
 void store(U a,U value,U n,bool stack){std::array<std::uint8_t,4> bytes{};for(U i=0;i<n;++i)bytes[i]=static_cast<std::uint8_t>(value>>(i*8));if(stack)cpu.write_stack_bytes(a,{bytes.data(),n});else cpu.storage().write_bytes(a,{bytes.data(),n});}
 void arithmetic(U a,U b,U result,bool addition,U width=32,U borrow=0,U written=All){const U mask=width==32?0xFFFFFFFFu:((U(1)<<width)-1),sign=U(1)<<(width-1);a&=mask;b&=mask;result&=mask;const bool carry=addition?W(a)+b>mask:W(a)<W(b)+borrow;const bool overflow=addition?((~(a^b)&(a^result)&sign)!=0):(((a^b)&(a^result)&sign)!=0);const U value=(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|((result&sign)?SF:0)|((a^b^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0);flags.apply({written,value&written,0});}
 void compare(U a,U b,U width){arithmetic(a,b,a-b,false,width);}
 void logical(U value,U width=32){value&=width==32?0xFFFFFFFFu:((U(1)<<width)-1);const U sign=U(1)<<(width-1);flags.apply({All&~AF,(value==0?ZF:0)|((value&sign)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});}
 void rotate(R r,U count,bool left){count&=31;if(!count)return;const U value=g(r),result=left?std::rotl(value,static_cast<int>(count)):std::rotr(value,static_cast<int>(count));set(r,result);flags.apply({count==1?CF|OF:CF,(left?(result&1u):((result>>31)&1u))|(count==1?((left?((result>>31)^(result&1u)):((result>>31)^((result>>30)&1u)))<<11):0),count==1?0:OF});}
 bool equal(){return flags.read(ZF)!=0;}bool above(){return flags.read(CF|ZF)==0;}bool below(){return flags.read(CF)!=0;}bool below_equal(){return flags.read(CF|ZF)!=0;}bool sign(){return flags.read(SF)!=0;}bool greater(){const U f=flags.read(ZF|SF|OF);return !(f&ZF)&&bool(f&SF)==bool(f&OF);}bool greater_equal(){const U f=flags.read(SF|OF);return bool(f&SF)==bool(f&OF);}bool less_equal(){const U f=flags.read(ZF|SF|OF);return bool(f&ZF)||bool(f&SF)!=bool(f&OF);}
 static Key xmm(U index){return {Field::XmmRegister,static_cast<std::uint8_t>(index)};}
 static void aligned(U address){if(address&15u)unsupported("scalar loss legacy packed memory requires16-byte alignment");}
 CandidateNativeFpBytes capture(U address,U count,bool stack){const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);if(bytes.size()!=count)unsupported("scalar loss short FP operand");CandidateNativeFpBytes out{};out.size=static_cast<std::uint8_t>(count);for(U n=0;n<count;++n)out.bytes[n]=bytes[n];return out;}
 void xmm_load(U address,U destination,U count,bool stack,bool packed){if(packed)aligned(address);const auto low=capture(address,count,stack);std::array<std::uint8_t,16> out{};for(U n=0;n<count;++n)out[n]=low.bytes[n];fp.write_field(xmm(destination),0,out);}
 void xmm_store(U address,U source,U count,bool stack,bool packed){if(packed)aligned(address);const auto value=fp.read_field(xmm(source),0,count);if(stack)cpu.write_stack_bytes(address,{value.bytes.data(),count});else cpu.storage().write_bytes(address,{value.bytes.data(),count});}
 enum class Bits {And,AndNot,Or,Xor};
 void bit_register(U destination,U source,Bits op){if(op==Bits::Xor&&destination==source){std::array<std::uint8_t,16> zero{};fp.write_field(xmm(destination),0,zero);return;}const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);bit_write(destination,left,right,op);}
 void bit_write(U destination,const CandidateNativeFpBytes& left,const CandidateNativeFpBytes& right,Bits op){std::array<std::uint8_t,16> result{};for(U n=0;n<16;++n){const auto a=left.bytes[n],b=right.bytes[n];result[n]=op==Bits::And?std::uint8_t(a&b):op==Bits::AndNot?std::uint8_t(std::uint8_t(~a)&b):op==Bits::Or?std::uint8_t(a|b):std::uint8_t(a^b);}fp.write_field(xmm(destination),0,result);}
 void bit_memory(U address,U destination,Bits op,bool stack){aligned(address);const auto right=capture(address,16,stack),left=fp.read_field(xmm(destination),0,16);bit_write(destination,left,right,op);}
 void shuffle(U destination,U source,U control){loss_shuffle_lanes(fp,destination,source,control);}
 void numeric(U site,Op opcode,U destination,U source,Kind kind,U token=0,bool stack=false,U width=4){
  CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;request.xmm_destination=static_cast<std::uint8_t>(destination);request.xmm_source=static_cast<std::uint8_t>(source);request.operand_kind=kind;
  if(kind==Kind::CapturedMemory){if(width==16)aligned(token);request.captured_operand=capture(token,width,stack);request.origin.memory_token=token;}
  if(opcode==Op::Fstp32){constexpr std::array<U,4> stores{0x41371ECB,0x41371EFE,0x41372342,0x41372392};for(U n=0;n<stores.size();++n)if(site==stores[n])request.origin=origins.result_stores[n];request.origin.evidence_instruction=site;request.origin.memory_token=token;}
  auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();if(opcode==Op::Fstp32&&prepared.writeback()==CandidateNativeFpWriteback::Produced){const auto result=prepared.result_bytes();cpu.write_stack_bytes(token,{result.bytes.data(),result.size});}fp.commit_instruction(prepared,flags);
  if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("scalar loss FP exception delivered; native OS continuation unavailable");
 }
 void unpack_low(U destination,U source){const auto left=fp.read_field(xmm(destination),0,8),right=fp.read_field(xmm(source),0,8);std::array<std::uint8_t,16> out{};for(U lane=0;lane<2;++lane)for(U b=0;b<4;++b){out[lane*8+b]=left.bytes[lane*4+b];out[lane*8+4+b]=right.bytes[lane*4+b];}fp.write_field(xmm(destination),0,out);}
 void invoke(Algorithm kind,U site,U size=5,U table=0,U target=0){const auto call=cpu.begin_call(site,size);if(kind==Algorithm::Exit&&exit_components){find_point_scalar_exit_413715b0_with_abi_ordinary(call,cpu,fp,flags,*exit_components);return;}if(kind==Algorithm::Relation&&relation_components){candidate_relation_41b70a30_with_abi_ordinary(call,cpu,fp,flags,*relation_components);return;}CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);const auto& before=joint.context().entry_fp;
 switch(kind){case Algorithm::Relation:c.effects.relation_41b70a30(entry,before);break;case Algorithm::Exit:c.effects.find_exit_413715b0(entry,before);break;case Algorithm::Float:c.effects.float_virtual30_from_target(entry,before,table,target);break;case Algorithm::Trace:c.effects.trace_virtual00_from_target(entry,before,table,target);break;case Algorithm::Surface:c.effects.surface_virtual14_from_target(entry,before,table,target);break;}joint.complete();}
 void cookie(U site){const auto call=cpu.begin_call(site,5);check_candidate_cookie_with_abi_ordinary(call,cpu,flags);}
public:
 LossSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,PointScalarLossSharedNativeComponents& c,PointScalarLossSharedNativeOrigins origins,PointScalarExitSharedNativeComponents* exit=nullptr,CandidateRelationSharedNativeComponents* relation=nullptr):parent(call),cpu(cpu),fp(fp),flags(flags),c(c),origins(origins),exit_components(exit),relation_components(relation){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("loss entry ESP differs from issued CALL");}
 void run(){goto L41371D00;
L41371D00: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D00u,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L41371D01;
L41371D01: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D01u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L41371D02;
L41371D02: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D02u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L41371D03;
L41371D03: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D03u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L41371D04;
L41371D04: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D04u,cpu,fp,flags); /* sub esp, 0x78 */ {const U left=g(R::Esp),right=0x78u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L41371D07;
L41371D07: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D07u,cpu,fp,flags); /* mov eax, dword ptr [0x42262700] */ set(R::Eax,load((0x42262700u),4u,false));
 goto L41371D0C;
L41371D0C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D0Cu,cpu,fp,flags); /* xor eax, esp */ {const U left=g(R::Eax),right=g(R::Esp),result=left^right;set(R::Eax,result);logical(result,32);}
 goto L41371D0E;
L41371D0E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D0Eu,cpu,fp,flags); /* mov dword ptr [esp + 0x74], eax */ store((g(R::Esp)+0x74u),g(R::Eax),4u,true);
 goto L41371D12;
L41371D12: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D12u,cpu,fp,flags); /* mov eax, dword ptr [ecx + 8] */ set(R::Eax,load((g(R::Ecx)+0x8u),4u,false));
 goto L41371D15;
L41371D15: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D15u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L41371D18;
L41371D18: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D18u,cpu,fp,flags); /* ucomiss xmm0, dword ptr [eax + 0x100] */ numeric(0x41371D18u,Op::Ucomiss,0u,0u,Kind::CapturedMemory,(g(R::Eax)+0x100u),false,4u);
 goto L41371D1F;
L41371D1F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D1Fu,cpu,fp,flags); /* jae 0x41371fdf */ if(!below())goto L41371FDF;goto L41371D25;
L41371D25: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D25u,cpu,fp,flags); /* xor ebx, ebx */ {set(R::Ebx,0);logical(0,32);}
 goto L41371D27;
L41371D27: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D27u,cpu,fp,flags); /* cmp dword ptr [esp + 0x8c], 0 */ {const U left=load((g(R::Esp)+0x8Cu),4u,true),right=0x0u;compare(left,right,32);}
 goto L41371D2F;
L41371D2F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D2Fu,cpu,fp,flags); /* je 0x41371fe1 */ if(equal())goto L41371FE1;goto L41371D35;
L41371D35: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D35u,cpu,fp,flags); /* mov esi, ecx */ cpu.reg(R::Esi)=cpu.reg(R::Ecx);
 goto L41371D37;
L41371D37: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D37u,cpu,fp,flags); /* cmp dword ptr [ecx + 0x10], 0 */ {const U left=load((g(R::Ecx)+0x10u),4u,false),right=0x0u;compare(left,right,32);}
 goto L41371D3B;
L41371D3B: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D3Bu,cpu,fp,flags); /* jle 0x41371fe1 */ if(less_equal())goto L41371FE1;goto L41371D41;
L41371D41: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D41u,cpu,fp,flags); /* mov ebp, dword ptr [esi + 0x74] */ set(R::Ebp,load((g(R::Esi)+0x74u),4u,false));
 goto L41371D44;
L41371D44: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D44u,cpu,fp,flags); /* mov eax, 0x1f19e533 */ set(R::Eax,0x1F19E533u);
 goto L41371D49;
L41371D49: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D49u,cpu,fp,flags); /* sub eax, 0x7a87c146 */ {const U left=g(R::Eax),right=0x7A87C146u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L41371D4E;
L41371D4E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D4Eu,cpu,fp,flags); /* ror ebx, 0x20 */ rotate(R::Ebx,0x20u,false);
 goto L41371D51;
L41371D51: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D51u,cpu,fp,flags); /* rol eax, 0x10 */ rotate(R::Eax,0x10u,true);
 goto L41371D54;
L41371D54: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D54u,cpu,fp,flags); /* sub eax, 0x23eda48a */ {const U left=g(R::Eax),right=0x23EDA48Au,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L41371D59;
L41371D59: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D59u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371D5A;
L41371D5A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D5Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371D5B;
L41371D5B: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D5Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371D5C;
L41371D5C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D5Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371D5D;
L41371D5D: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D5Du,cpu,fp,flags); /* and eax, ebp */ {const U left=g(R::Eax),right=g(R::Ebp),result=left&right;set(R::Eax,result);logical(result,32);}
 goto L41371D5F;
L41371D5F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D5Fu,cpu,fp,flags); /* mov dword ptr [esp + 4], eax */ store((g(R::Esp)+0x4u),g(R::Eax),4u,true);
 goto L41371D63;
L41371D63: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D63u,cpu,fp,flags); /* movzx edi, word ptr [esi + 0x86] */ set(R::Edi,load((g(R::Esi)+0x86u),2u,false));
 goto L41371D6A;
L41371D6A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D6Au,cpu,fp,flags); /* mov eax, 0xb1860497 */ set(R::Eax,0xB1860497u);
 goto L41371D6F;
L41371D6F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D6Fu,cpu,fp,flags); /* xor eax, 0x29a0444 */ {const U left=g(R::Eax),right=0x29A0444u,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L41371D74;
L41371D74: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D74u,cpu,fp,flags); /* ror eax, 0x14 */ rotate(R::Eax,0x14u,false);
 goto L41371D77;
L41371D77: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D77u,cpu,fp,flags); /* add eax, 0x762ff946 */ {const U left=g(R::Eax),right=0x762FF946u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41371D7C;
L41371D7C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D7Cu,cpu,fp,flags); /* xor eax, 0x363d34f7 */ {const U left=g(R::Eax),right=0x363D34F7u,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L41371D81;
L41371D81: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D81u,cpu,fp,flags); /* jmp 0x41371d83 */ goto L41371D83;
L41371D83: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D83u,cpu,fp,flags); /* mov edx, dword ptr [esp + 0x8c] */ set(R::Edx,load((g(R::Esp)+0x8Cu),4u,true));
 goto L41371D8A;
L41371D8A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D8Au,cpu,fp,flags); /* mov ebp, eax */ cpu.reg(R::Ebp)=cpu.reg(R::Eax);
 goto L41371D8C;
L41371D8C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D8Cu,cpu,fp,flags); /* and ebp, edi */ {const U left=g(R::Ebp),right=g(R::Edi),result=left&right;set(R::Ebp,result);logical(result,32);}
 goto L41371D8E;
L41371D8E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D8Eu,cpu,fp,flags); /* movzx edi, word ptr [edx + 0x60] */ set(R::Edi,load((g(R::Edx)+0x60u),2u,false));
 goto L41371D92;
L41371D92: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D92u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L41371D95;
L41371D95: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D95u,cpu,fp,flags); /* movups xmmword ptr [esp + 0x30], xmm0 */ xmm_store((g(R::Esp)+0x30u),0,16u,true,false);
 goto L41371D9A;
L41371D9A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D9Au,cpu,fp,flags); /* movups xmmword ptr [esp + 0x20], xmm0 */ xmm_store((g(R::Esp)+0x20u),0,16u,true,false);
 goto L41371D9F;
L41371D9F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371D9Fu,cpu,fp,flags); /* mov dword ptr [esp + 0x40], 0 */ store((g(R::Esp)+0x40u),0x0u,4u,true);
 goto L41371DA7;
L41371DA7: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DA7u,cpu,fp,flags); /* movaps xmm5, xmmword ptr [0x4205a5d0] */ xmm_load((0x4205A5D0u),5,16u,false,true);
 goto L41371DAE;
L41371DAE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DAEu,cpu,fp,flags); /* movups xmmword ptr [esp + 0x4c], xmm5 */ xmm_store((g(R::Esp)+0x4Cu),5,16u,true,false);
 goto L41371DB3;
L41371DB3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DB3u,cpu,fp,flags); /* movups xmmword ptr [esp + 0x64], xmm0 */ xmm_store((g(R::Esp)+0x64u),0,16u,true,false);
 goto L41371DB8;
L41371DB8: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DB8u,cpu,fp,flags); /* lea eax, [edi - 0x46] */ set(R::Eax,(g(R::Edi)+0xFFFFFFBAu));
 goto L41371DBB;
L41371DBB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DBBu,cpu,fp,flags); /* cmp eax, 0x13 */ {const U left=g(R::Eax),right=0x13u;compare(left,right,32);}
 goto L41371DBE;
L41371DBE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DBEu,cpu,fp,flags); /* ja 0x41371f25 */ if(above())goto L41371F25;goto L41371DC4;
L41371DC4: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DC4u,cpu,fp,flags); /* movss xmm1, dword ptr [0x4205aeb0] */ xmm_load((0x4205AEB0u),1,4u,false,false);
 goto L41371DCC;
L41371DCC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DCCu,cpu,fp,flags); /* jmp dword ptr [eax*4 + 0x4206dc4c] */ switch(g(R::Eax)){case 0u:goto L41371DED;case 1u:goto L41371DD3;case 2u:goto L41371F25;case 3u:goto L41371F25;case 4u:goto L41371F25;case 5u:goto L41371F25;case 6u:goto L41371F3F;case 7u:goto L41371F25;case 8u:goto L41371F25;case 9u:goto L41371F25;case 10u:goto L41371F25;case 11u:goto L41371F25;case 12u:goto L41371F25;case 13u:goto L41371F25;case 14u:goto L41371F25;case 15u:goto L41371DE0;case 16u:goto L41371F25;case 17u:goto L41371DE0;case 18u:goto L41371F25;case 19u:goto L41371DD3;default:unsupported("loss material table index outside preceding native guard");}
L41371DD3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DD3u,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206db90] */ xmm_load((0x4206DB90u),0,4u,false,false);
 goto L41371DDB;
L41371DDB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DDBu,cpu,fp,flags); /* jmp 0x41371f66 */ goto L41371F66;
L41371DE0: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DE0u,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206db94] */ xmm_load((0x4206DB94u),0,4u,false,false);
 goto L41371DE8;
L41371DE8: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DE8u,cpu,fp,flags); /* jmp 0x41371f66 */ goto L41371F66;
L41371DED: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DEDu,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,false));
 goto L41371DEF;
L41371DEF: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DEFu,cpu,fp,flags); /* test ecx, ecx */ {const U left=g(R::Ecx),right=g(R::Ecx),result=left&right;logical(result,32);}
 goto L41371DF1;
L41371DF1: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DF1u,cpu,fp,flags); /* je 0x41371f25 */ if(equal())goto L41371F25;goto L41371DF7;
L41371DF7: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DF7u,cpu,fp,flags); /* push dword ptr [esi + 0x90] */ cpu.push_word(load((g(R::Esi)+0x90u),4u,false));
 goto L41371DFD;
L41371DFD: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371DFDu,cpu,fp,flags); /* call 0x41b70a30 */ invoke(Algorithm::Relation,0x41371DFDu);
 goto L41371E02;
L41371E02: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E02u,cpu,fp,flags); /* movaps xmm5, xmmword ptr [0x4205a5d0] */ xmm_load((0x4205A5D0u),5,16u,false,true);
 goto L41371E09;
L41371E09: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E09u,cpu,fp,flags); /* mov edx, dword ptr [esp + 0x8c] */ set(R::Edx,load((g(R::Esp)+0x8Cu),4u,true));
 goto L41371E10;
L41371E10: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E10u,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu)),result=left&right;logical(result,8);}
 goto L41371E12;
L41371E12: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E12u,cpu,fp,flags); /* je 0x41371f25 */ if(equal())goto L41371F25;goto L41371E18;
L41371E18: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E18u,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L41371E1E;
L41371E1E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E1Eu,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L41371E24;
L41371E24: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E24u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41371E2A;
L41371E2A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E2Au,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41371E30;
L41371E30: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E30u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41371E36;
L41371E36: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E36u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41371E39;
L41371E39: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E39u,cpu,fp,flags); /* mov eax, 0x9e6227b7 */ set(R::Eax,0x9E6227B7u);
 goto L41371E3E;
L41371E3E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E3Eu,cpu,fp,flags); /* rol eax, 0xf */ rotate(R::Eax,0xFu,true);
 goto L41371E41;
L41371E41: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E41u,cpu,fp,flags); /* xor eax, 0x189aea34 */ {const U left=g(R::Eax),right=0x189AEA34u,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L41371E46;
L41371E46: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E46u,cpu,fp,flags); /* ror esi, 0x20 */ rotate(R::Esi,0x20u,false);
 goto L41371E49;
L41371E49: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E49u,cpu,fp,flags); /* ror eax, 0xd */ rotate(R::Eax,0xDu,false);
 goto L41371E4C;
L41371E4C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E4Cu,cpu,fp,flags); /* rol eax, 0x11 */ rotate(R::Eax,0x11u,true);
 goto L41371E4F;
L41371E4F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E4Fu,cpu,fp,flags); /* sub eax, 0x6fa6f959 */ {const U left=g(R::Eax),right=0x6FA6F959u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L41371E54;
L41371E54: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E54u,cpu,fp,flags); /* sub eax, 0x446b56d7 */ {const U left=g(R::Eax),right=0x446B56D7u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L41371E59;
L41371E59: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E59u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371E5A;
L41371E5A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E5Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371E5B;
L41371E5B: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E5Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371E5C;
L41371E5C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E5Cu,cpu,fp,flags); /* mov dword ptr [esp + 0x1c], eax */ store((g(R::Esp)+0x1Cu),g(R::Eax),4u,true);
 goto L41371E60;
L41371E60: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E60u,cpu,fp,flags); /* cmp dword ptr [esp + 0x1c], ecx */ {const U left=load((g(R::Esp)+0x1Cu),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L41371E64;
L41371E64: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E64u,cpu,fp,flags); /* je 0x41371e9b */ if(!(equal()))unsupported("loss opaque alternative at41371E64");goto L41371E9B;
L41371E9B: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371E9Bu,cpu,fp,flags); /* mov eax, 0xa6b4beac */ set(R::Eax,c.operands.instruction_operand_word(0x41371E9Cu));
 goto L41371EA0;
L41371EA0: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EA0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EA1;
L41371EA1: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EA1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EA2;
L41371EA2: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EA2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EA3;
L41371EA3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EA3u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EA4;
L41371EA4: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EA4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EA5;
L41371EA5: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EA5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EA6;
L41371EA6: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EA6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EA7;
L41371EA7: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EA7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EA8;
L41371EA8: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EA8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EA9;
L41371EA9: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EA9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EAA;
L41371EAA: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EAAu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EAB;
L41371EAB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EABu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EAC;
L41371EAC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EACu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EAD;
L41371EAD: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EADu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EAE;
L41371EAE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EAEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EAF;
L41371EAF: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EAFu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EB0;
L41371EB0: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EB0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EB1;
L41371EB1: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EB1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EB2;
L41371EB2: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EB2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EB3;
L41371EB3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EB3u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EB4;
L41371EB4: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EB4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EB5;
L41371EB5: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EB5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EB6;
L41371EB6: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EB6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EB7;
L41371EB7: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EB7u,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L41371EBA;
L41371EBA: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EBAu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EBB;
L41371EBB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EBBu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EBC;
L41371EBC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EBCu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EBD;
L41371EBD: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EBDu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371EBE;
L41371EBE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EBEu,cpu,fp,flags); /* mov dword ptr [esp + 0x1c], eax */ store((g(R::Esp)+0x1Cu),g(R::Eax),4u,true);
 goto L41371EC2;
L41371EC2: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EC2u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x1c] */ set(R::Ecx,load((g(R::Esp)+0x1Cu),4u,true));
 goto L41371EC6;
L41371EC6: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EC6u,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L41371EC8;
L41371EC8: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EC8u,cpu,fp,flags); /* call dword ptr [eax + 0x30] */ {const U table=g(R::Eax),target=load(table+0x30u,4,false);invoke(Algorithm::Float,0x41371EC8u,3u,table,target);}
 goto L41371ECB;
L41371ECB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371ECBu,cpu,fp,flags); /* fstp dword ptr [esp + 0x18] */ numeric(0x41371ECBu,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x18u),true,4);
 goto L41371ECF;
L41371ECF: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371ECFu,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x18] */ xmm_load((g(R::Esp)+0x18u),0,4u,true,false);
 goto L41371ED5;
L41371ED5: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371ED5u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L41371ED8;
L41371ED8: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371ED8u,cpu,fp,flags); /* ucomiss xmm0, xmm1 */ numeric(0x41371ED8u,Op::Ucomiss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41371EDB;
L41371EDB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EDBu,cpu,fp,flags); /* mov edx, dword ptr [esp + 0x8c] */ set(R::Edx,load((g(R::Esp)+0x8Cu),4u,true));
 goto L41371EE2;
L41371EE2: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EE2u,cpu,fp,flags); /* movaps xmm5, xmmword ptr [0x4205a5d0] */ xmm_load((0x4205A5D0u),5,16u,false,true);
 goto L41371EE9;
L41371EE9: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EE9u,cpu,fp,flags); /* je 0x41371f25 */ if(equal())goto L41371F25;goto L41371EEB;
L41371EEB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EEBu,cpu,fp,flags); /* mov ecx, dword ptr [0x42500a1c] */ set(R::Ecx,load((0x42500A1Cu),4u,false));
 goto L41371EF1;
L41371EF1: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EF1u,cpu,fp,flags); /* test ecx, ecx */ {const U left=g(R::Ecx),right=g(R::Ecx),result=left&right;logical(result,32);}
 goto L41371EF3;
L41371EF3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EF3u,cpu,fp,flags); /* je 0x41371fdf */ if(equal())goto L41371FDF;goto L41371EF9;
L41371EF9: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EF9u,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L41371EFB;
L41371EFB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EFBu,cpu,fp,flags); /* call dword ptr [eax + 0x30] */ {const U table=g(R::Eax),target=load(table+0x30u,4,false);invoke(Algorithm::Float,0x41371EFBu,3u,table,target);}
 goto L41371EFE;
L41371EFE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371EFEu,cpu,fp,flags); /* fstp dword ptr [esp + 0x14] */ numeric(0x41371EFEu,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x14u),true,4);
 goto L41371F02;
L41371F02: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F02u,cpu,fp,flags); /* movss xmm1, dword ptr [esp + 0x14] */ xmm_load((g(R::Esp)+0x14u),1,4u,true,false);
 goto L41371F08;
L41371F08: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F08u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L41371F0B;
L41371F0B: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F0Bu,cpu,fp,flags); /* ucomiss xmm1, xmm0 */ numeric(0x41371F0Bu,Op::Ucomiss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41371F0E;
L41371F0E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F0Eu,cpu,fp,flags); /* je 0x41371fdf */ if(equal())goto L41371FDF;goto L41371F14;
L41371F14: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F14u,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206db94] */ xmm_load((0x4206DB94u),0,4u,false,false);
 goto L41371F1C;
L41371F1C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F1Cu,cpu,fp,flags); /* movaps xmm5, xmmword ptr [0x4205a5d0] */ xmm_load((0x4205A5D0u),5,16u,false,true);
 goto L41371F23;
L41371F23: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F23u,cpu,fp,flags); /* jmp 0x41371f66 */ goto L41371F66;
L41371F25: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F25u,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206db94] */ xmm_load((0x4206DB94u),0,4u,false,false);
 goto L41371F2D;
L41371F2D: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F2Du,cpu,fp,flags); /* mov eax, dword ptr [esp + 4] */ set(R::Eax,load((g(R::Esp)+0x4u),4u,true));
 goto L41371F31;
L41371F31: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F31u,cpu,fp,flags); /* or eax, ebp */ {const U left=g(R::Eax),right=g(R::Ebp),result=left|right;set(R::Eax,result);logical(result,32);}
 goto L41371F33;
L41371F33: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F33u,cpu,fp,flags); /* je 0x41371f51 */ if(equal())goto L41371F51;goto L41371F35;
L41371F35: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F35u,cpu,fp,flags); /* movss xmm1, dword ptr [0x4205a554] */ xmm_load((0x4205A554u),1,4u,false,false);
 goto L41371F3D;
L41371F3D: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F3Du,cpu,fp,flags); /* jmp 0x41371f66 */ goto L41371F66;
L41371F3F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F3Fu,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206db94] */ xmm_load((0x4206DB94u),0,4u,false,false);
 goto L41371F47;
L41371F47: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F47u,cpu,fp,flags); /* movss xmm1, dword ptr [0x4205a9f8] */ xmm_load((0x4205A9F8u),1,4u,false,false);
 goto L41371F4F;
L41371F4F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F4Fu,cpu,fp,flags); /* jmp 0x41371f66 */ goto L41371F66;
L41371F51: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F51u,cpu,fp,flags); /* movss xmm2, dword ptr [0x4205a518] */ xmm_load((0x4205A518u),2,4u,false,false);
 goto L41371F59;
L41371F59: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F59u,cpu,fp,flags); /* movss xmm1, dword ptr [edx + 0x58] */ xmm_load((g(R::Edx)+0x58u),1,4u,false,false);
 goto L41371F5E;
L41371F5E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F5Eu,cpu,fp,flags); /* mulss xmm1, xmm2 */ numeric(0x41371F5Eu,Op::Mulss,1u,2u,Kind::XmmRegister,0u,false,4u);
 goto L41371F62;
L41371F62: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F62u,cpu,fp,flags); /* addss xmm1, xmm2 */ numeric(0x41371F62u,Op::Addss,1u,2u,Kind::XmmRegister,0u,false,4u);
 goto L41371F66;
L41371F66: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F66u,cpu,fp,flags); /* movss xmm2, dword ptr [0x4205a554] */ xmm_load((0x4205A554u),2,4u,false,false);
 goto L41371F6E;
L41371F6E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F6Eu,cpu,fp,flags); /* divss xmm2, xmm1 */ numeric(0x41371F6Eu,Op::Divss,2u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41371F72;
L41371F72: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F72u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L41371F75;
L41371F75: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F75u,cpu,fp,flags); /* maxss xmm2, xmm1 */ numeric(0x41371F75u,Op::Maxss,2u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41371F79;
L41371F79: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F79u,cpu,fp,flags); /* mov eax, dword ptr [esi + 8] */ set(R::Eax,load((g(R::Esi)+0x8u),4u,false));
 goto L41371F7C;
L41371F7C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F7Cu,cpu,fp,flags); /* movss xmm4, dword ptr [0x4206db98] */ xmm_load((0x4206DB98u),4,4u,false,false);
 goto L41371F84;
L41371F84: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F84u,cpu,fp,flags); /* divss xmm4, dword ptr [eax + 0x100] */ numeric(0x41371F84u,Op::Divss,4u,0u,Kind::CapturedMemory,(g(R::Eax)+0x100u),false,4u);
 goto L41371F8C;
L41371F8C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F8Cu,cpu,fp,flags); /* maxss xmm4, xmm1 */ numeric(0x41371F8Cu,Op::Maxss,4u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41371F90;
L41371F90: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F90u,cpu,fp,flags); /* movss xmm3, dword ptr [0x4205a534] */ xmm_load((0x4205A534u),3,4u,false,false);
 goto L41371F98;
L41371F98: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F98u,cpu,fp,flags); /* mulss xmm3, xmm2 */ numeric(0x41371F98u,Op::Mulss,3u,2u,Kind::XmmRegister,0u,false,4u);
 goto L41371F9C;
L41371F9C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371F9Cu,cpu,fp,flags); /* mulss xmm3, xmm4 */ numeric(0x41371F9Cu,Op::Mulss,3u,4u,Kind::XmmRegister,0u,false,4u);
 goto L41371FA0;
L41371FA0: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FA0u,cpu,fp,flags); /* movsd xmm4, qword ptr [esi + 0x20] */ xmm_load((g(R::Esi)+0x20u),4,8u,false,false);
 goto L41371FA5;
L41371FA5: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FA5u,cpu,fp,flags); /* mulss xmm0, xmm4 */ numeric(0x41371FA5u,Op::Mulss,0u,4u,Kind::XmmRegister,0u,false,4u);
 goto L41371FA9;
L41371FA9: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FA9u,cpu,fp,flags); /* unpcklps xmm5, xmm0 */ unpack_low(5,0);
 goto L41371FAC;
L41371FAC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FACu,cpu,fp,flags); /* addps xmm5, xmm4 */ numeric(0x41371FACu,Op::Addps,5u,4u,Kind::XmmRegister,0u,false,16u);
 goto L41371FAF;
L41371FAF: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FAFu,cpu,fp,flags); /* movaps xmm0, xmm5 */ fp.copy_field(xmm(0),0,xmm(5),0,16);
 goto L41371FB2;
L41371FB2: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FB2u,cpu,fp,flags); /* shufps xmm0, xmm5, 0x55 */ shuffle(0,5,0x55u);
 goto L41371FB6;
L41371FB6: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FB6u,cpu,fp,flags); /* subss xmm5, xmm0 */ numeric(0x41371FB6u,Op::Subss,5u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41371FBA;
L41371FBA: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FBAu,cpu,fp,flags); /* addss xmm5, xmm3 */ numeric(0x41371FBAu,Op::Addss,5u,3u,Kind::XmmRegister,0u,false,4u);
 goto L41371FBE;
L41371FBE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FBEu,cpu,fp,flags); /* ucomiss xmm5, xmm1 */ numeric(0x41371FBEu,Op::Ucomiss,5u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41371FC1;
L41371FC1: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FC1u,cpu,fp,flags); /* jbe 0x41371fdf */ if(below_equal())goto L41371FDF;goto L41371FC3;
L41371FC3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FC3u,cpu,fp,flags); /* mulss xmm5, dword ptr [0x4206db9c] */ numeric(0x41371FC3u,Op::Mulss,5u,0u,Kind::CapturedMemory,(0x4206DB9Cu),false,4u);
 goto L41371FCB;
L41371FCB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FCBu,cpu,fp,flags); /* divss xmm5, xmm2 */ numeric(0x41371FCBu,Op::Divss,5u,2u,Kind::XmmRegister,0u,false,4u);
 goto L41371FCF;
L41371FCF: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FCFu,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L41371FD2;
L41371FD2: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FD2u,cpu,fp,flags); /* sqrtss xmm1, xmm5 */ numeric(0x41371FD2u,Op::Sqrtss,1u,5u,Kind::XmmRegister,0u,false,4u);
 goto L41371FD6;
L41371FD6: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FD6u,cpu,fp,flags); /* ucomiss xmm1, dword ptr [0x4205aeb0] */ numeric(0x41371FD6u,Op::Ucomiss,1u,0u,Kind::CapturedMemory,(0x4205AEB0u),false,4u);
 goto L41371FDD;
L41371FDD: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FDDu,cpu,fp,flags); /* jae 0x41371ff8 */ if(!below())goto L41371FF8;goto L41371FDF;
L41371FDF: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FDFu,cpu,fp,flags); /* xor ebx, ebx */ {set(R::Ebx,0);logical(0,32);}
 goto L41371FE1;
L41371FE1: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FE1u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x74] */ set(R::Ecx,load((g(R::Esp)+0x74u),4u,true));
 goto L41371FE5;
L41371FE5: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FE5u,cpu,fp,flags); /* xor ecx, esp */ {const U left=g(R::Ecx),right=g(R::Esp),result=left^right;set(R::Ecx,result);logical(result,32);}
 goto L41371FE7;
L41371FE7: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FE7u,cpu,fp,flags); /* call 0x41da7c5c */ cookie(0x41371FE7u);
 goto L41371FEC;
L41371FEC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FECu,cpu,fp,flags); /* mov eax, ebx */ cpu.reg(R::Eax)=cpu.reg(R::Ebx);
 goto L41371FEE;
L41371FEE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FEEu,cpu,fp,flags); /* add esp, 0x78 */ {const U left=g(R::Esp),right=0x78u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41371FF1;
L41371FF1: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FF1u,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L41371FF2;
L41371FF2: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FF2u,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
 goto L41371FF3;
L41371FF3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FF3u,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());
 goto L41371FF4;
L41371FF4: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FF4u,cpu,fp,flags); /* pop ebp */ set(R::Ebp,cpu.pop_word());
 goto L41371FF5;
L41371FF5: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FF5u,cpu,fp,flags); /* ret 4 */ cpu.return_from_closed(parent.return_eip,4);return;
L41371FF8: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41371FF8u,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206cf04] */ xmm_load((0x4206CF04u),0,4u,false,false);
 goto L41372000;
L41372000: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372000u,cpu,fp,flags); /* movss dword ptr [esp], xmm1 */ xmm_store((g(R::Esp)),1,4u,true,false);
 goto L41372005;
L41372005: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372005u,cpu,fp,flags); /* minss xmm0, xmm1 */ numeric(0x41372005u,Op::Minss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41372009;
L41372009: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372009u,cpu,fp,flags); /* lea eax, [esi + 0x38] */ set(R::Eax,(g(R::Esi)+0x38u));
 goto L4137200C;
L4137200C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137200Cu,cpu,fp,flags); /* lea ebx, [esi + 0x50] */ set(R::Ebx,(g(R::Esi)+0x50u));
 goto L4137200F;
L4137200F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137200Fu,cpu,fp,flags); /* sub esp, 0x10 */ {const U left=g(R::Esp),right=0x10u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L41372012;
L41372012: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372012u,cpu,fp,flags); /* movss dword ptr [esp + 0xc], xmm0 */ xmm_store((g(R::Esp)+0xCu),0,4u,true,false);
 goto L41372018;
L41372018: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372018u,cpu,fp,flags); /* lea ecx, [esp + 0x30] */ set(R::Ecx,(g(R::Esp)+0x30u));
 goto L4137201C;
L4137201C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137201Cu,cpu,fp,flags); /* mov dword ptr [esp + 8], ecx */ store((g(R::Esp)+0x8u),g(R::Ecx),4u,true);
 goto L41372020;
L41372020: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372020u,cpu,fp,flags); /* mov dword ptr [esp + 4], eax */ store((g(R::Esp)+0x4u),g(R::Eax),4u,true);
 goto L41372024;
L41372024: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372024u,cpu,fp,flags); /* mov dword ptr [esp], ebx */ store((g(R::Esp)),g(R::Ebx),4u,true);
 goto L41372027;
L41372027: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372027u,cpu,fp,flags); /* mov ecx, esi */ cpu.reg(R::Ecx)=cpu.reg(R::Esi);
 goto L41372029;
L41372029: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372029u,cpu,fp,flags); /* call 0x413715b0 */ invoke(Algorithm::Exit,0x41372029u);
 goto L4137202E;
L4137202E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137202Eu,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu)),result=left&right;logical(result,8);}
 goto L41372030;
L41372030: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372030u,cpu,fp,flags); /* jne 0x41372138 */ if(!equal())goto L41372138;goto L41372036;
L41372036: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372036u,cpu,fp,flags); /* movss xmm0, dword ptr [esp] */ xmm_load((g(R::Esp)),0,4u,true,false);
 goto L4137203B;
L4137203B: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137203Bu,cpu,fp,flags); /* ucomiss xmm0, dword ptr [0x4206cf04] */ numeric(0x4137203Bu,Op::Ucomiss,0u,0u,Kind::CapturedMemory,(0x4206CF04u),false,4u);
 goto L41372042;
L41372042: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372042u,cpu,fp,flags); /* jb 0x41371fdf */ if(below())goto L41371FDF;goto L41372044;
L41372044: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372044u,cpu,fp,flags); /* mov dword ptr [esp], ebx */ store((g(R::Esp)),g(R::Ebx),4u,true);
 goto L41372047;
L41372047: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372047u,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L4137204D;
L4137204D: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137204Du,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L41372053;
L41372053: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372053u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41372059;
L41372059: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372059u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L4137205F;
L4137205F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137205Fu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41372065;
L41372065: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372065u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41372068;
L41372068: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372068u,cpu,fp,flags); /* mov eax, 0x38fc92d9 */ set(R::Eax,0x38FC92D9u);
 goto L4137206D;
L4137206D: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137206Du,cpu,fp,flags); /* ror eax, 0x12 */ rotate(R::Eax,0x12u,false);
 goto L41372070;
L41372070: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372070u,cpu,fp,flags); /* xor eax, 0x71a837c */ {const U left=g(R::Eax),right=0x71A837Cu,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L41372075;
L41372075: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372075u,cpu,fp,flags); /* rol eax, 7 */ rotate(R::Eax,0x7u,true);
 goto L41372078;
L41372078: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372078u,cpu,fp,flags); /* add eax, 0x2a195e6f */ {const U left=g(R::Eax),right=0x2A195E6Fu,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L4137207D;
L4137207D: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137207Du,cpu,fp,flags); /* ror eax, 3 */ rotate(R::Eax,0x3u,false);
 goto L41372080;
L41372080: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372080u,cpu,fp,flags); /* rol eax, 0x1a */ rotate(R::Eax,0x1Au,true);
 goto L41372083;
L41372083: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372083u,cpu,fp,flags); /* rol eax, 0x17 */ rotate(R::Eax,0x17u,true);
 goto L41372086;
L41372086: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372086u,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L41372089;
L41372089: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372089u,cpu,fp,flags); /* jmp 0x4137208b */ goto L4137208B;
L4137208B: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137208Bu,cpu,fp,flags); /* mov dword ptr [esp + 0x1c], eax */ store((g(R::Esp)+0x1Cu),g(R::Eax),4u,true);
 goto L4137208F;
L4137208F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137208Fu,cpu,fp,flags); /* cmp dword ptr [esp + 0x1c], ecx */ {const U left=load((g(R::Esp)+0x1Cu),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L41372093;
L41372093: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372093u,cpu,fp,flags); /* je 0x413720bc */ if(!(equal()))unsupported("loss opaque alternative at41372093");goto L413720BC;
L413720BC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720BCu,cpu,fp,flags); /* mov eax, 0xb16ece28 */ set(R::Eax,c.operands.instruction_operand_word(0x413720BDu));
 goto L413720C1;
L413720C1: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720C1u,cpu,fp,flags); /* ror edx, 0x20 */ rotate(R::Edx,0x20u,false);
 goto L413720C4;
L413720C4: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720C4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720C5;
L413720C5: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720C5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720C6;
L413720C6: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720C6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720C7;
L413720C7: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720C7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720C8;
L413720C8: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720C8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720C9;
L413720C9: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720C9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720CA;
L413720CA: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720CAu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720CB;
L413720CB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720CBu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720CC;
L413720CC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720CCu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720CD;
L413720CD: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720CDu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720CE;
L413720CE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720CEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720CF;
L413720CF: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720CFu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720D0;
L413720D0: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720D0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720D1;
L413720D1: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720D1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720D2;
L413720D2: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720D2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720D3;
L413720D3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720D3u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720D4;
L413720D4: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720D4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720D5;
L413720D5: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720D5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720D6;
L413720D6: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720D6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720D7;
L413720D7: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720D7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720D8;
L413720D8: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720D8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720D9;
L413720D9: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720D9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720DA;
L413720DA: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720DAu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720DB;
L413720DB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720DBu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720DC;
L413720DC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720DCu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720DD;
L413720DD: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720DDu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720DE;
L413720DE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720DEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413720DF;
L413720DF: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720DFu,cpu,fp,flags); /* mov dword ptr [esp + 0x1c], eax */ store((g(R::Esp)+0x1Cu),g(R::Eax),4u,true);
 goto L413720E3;
L413720E3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720E3u,cpu,fp,flags); /* mov eax, dword ptr [esp + 0x1c] */ set(R::Eax,load((g(R::Esp)+0x1Cu),4u,true));
 goto L413720E7;
L413720E7: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720E7u,cpu,fp,flags); /* mov dword ptr [esp + 8], eax */ store((g(R::Esp)+0x8u),g(R::Eax),4u,true);
 goto L413720EB;
L413720EB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720EBu,cpu,fp,flags); /* mov eax, 0xc6e5546f */ set(R::Eax,0xC6E5546Fu);
 goto L413720F0;
L413720F0: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720F0u,cpu,fp,flags); /* rol eax, 0xa */ rotate(R::Eax,0xAu,true);
 goto L413720F3;
L413720F3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720F3u,cpu,fp,flags); /* xor eax, 0x4faa7281 */ {const U left=g(R::Eax),right=0x4FAA7281u,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L413720F8;
L413720F8: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720F8u,cpu,fp,flags); /* ror ecx, 0x20 */ rotate(R::Ecx,0x20u,false);
 goto L413720FB;
L413720FB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413720FBu,cpu,fp,flags); /* add eax, 0x2b047271 */ {const U left=g(R::Eax),right=0x2B047271u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41372100;
L41372100: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372100u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372101;
L41372101: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372101u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372102;
L41372102: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372102u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372103;
L41372103: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372103u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372104;
L41372104: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372104u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 8] */ set(R::Ecx,load((g(R::Esp)+0x8u),4u,true));
 goto L41372108;
L41372108: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372108u,cpu,fp,flags); /* mov edx, dword ptr [ecx] */ set(R::Edx,load((g(R::Ecx)),4u,false));
 goto L4137210A;
L4137210A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137210Au,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L4137210C;
L4137210C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137210Cu,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L4137210D;
L4137210D: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137210Du,cpu,fp,flags); /* push dword ptr [esp + 8] */ cpu.push_word(load((g(R::Esp)+0x8u),4u,true));
 goto L41372111;
L41372111: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372111u,cpu,fp,flags); /* call dword ptr [edx] */ {const U table=g(R::Edx),target=load(table+0x0u,4,false);invoke(Algorithm::Trace,0x41372111u,2u,table,target);}
 goto L41372113;
L41372113: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372113u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L41372116;
L41372116: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372116u,cpu,fp,flags); /* mov eax, 0x72475d38 */ set(R::Eax,0x72475D38u);
 goto L4137211B;
L4137211B: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137211Bu,cpu,fp,flags); /* ror eax, 0x1b */ rotate(R::Eax,0x1Bu,false);
 goto L4137211E;
L4137211E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137211Eu,cpu,fp,flags); /* add eax, 0x792fae31 */ {const U left=g(R::Eax),right=0x792FAE31u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41372123;
L41372123: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372123u,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L41372126;
L41372126: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372126u,cpu,fp,flags); /* add eax, 0x43e4eacc */ {const U left=g(R::Eax),right=0x43E4EACCu,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L4137212B;
L4137212B: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137212Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137212C;
L4137212C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137212Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137212D;
L4137212D: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137212Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137212E;
L4137212E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137212Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137212F;
L4137212F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137212Fu,cpu,fp,flags); /* test dword ptr [esp], eax */ {const U left=load((g(R::Esp)),4u,true),right=g(R::Eax),result=left&right;logical(result,32);}
 goto L41372132;
L41372132: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372132u,cpu,fp,flags); /* je 0x41371fdf */ if(equal())goto L41371FDF;goto L41372138;
L41372138: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372138u,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L4137213E;
L4137213E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137213Eu,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L41372144;
L41372144: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372144u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L4137214A;
L4137214A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137214Au,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41372150;
L41372150: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372150u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41372156;
L41372156: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372156u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41372159;
L41372159: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372159u,cpu,fp,flags); /* mov eax, 0xeacb6003 */ set(R::Eax,0xEACB6003u);
 goto L4137215E;
L4137215E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137215Eu,cpu,fp,flags); /* ror ecx, 0x20 */ rotate(R::Ecx,0x20u,false);
 goto L41372161;
L41372161: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372161u,cpu,fp,flags); /* sub eax, 0x1d46a7a */ {const U left=g(R::Eax),right=0x1D46A7Au,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L41372166;
L41372166: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372166u,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L41372169;
L41372169: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372169u,cpu,fp,flags); /* rol eax, 0x13 */ rotate(R::Eax,0x13u,true);
 goto L4137216C;
L4137216C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137216Cu,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L4137216F;
L4137216F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137216Fu,cpu,fp,flags); /* ror esi, 0x20 */ rotate(R::Esi,0x20u,false);
 goto L41372172;
L41372172: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372172u,cpu,fp,flags); /* add eax, 0x53b0b869 */ {const U left=g(R::Eax),right=0x53B0B869u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41372177;
L41372177: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372177u,cpu,fp,flags); /* ror esi, 0x20 */ rotate(R::Esi,0x20u,false);
 goto L4137217A;
L4137217A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137217Au,cpu,fp,flags); /* jmp 0x4137217c */ goto L4137217C;
L4137217C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137217Cu,cpu,fp,flags); /* mov dword ptr [esp + 0x1c], eax */ store((g(R::Esp)+0x1Cu),g(R::Eax),4u,true);
 goto L41372180;
L41372180: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372180u,cpu,fp,flags); /* cmp dword ptr [esp + 0x1c], ecx */ {const U left=load((g(R::Esp)+0x1Cu),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L41372184;
L41372184: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372184u,cpu,fp,flags); /* je 0x413721ac */ if(!(equal()))unsupported("loss opaque alternative at41372184");goto L413721AC;
L413721AC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721ACu,cpu,fp,flags); /* mov eax, 0x17842268 */ set(R::Eax,c.operands.instruction_operand_word(0x413721ADu));
 goto L413721B1;
L413721B1: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721B1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721B2;
L413721B2: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721B2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721B3;
L413721B3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721B3u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721B4;
L413721B4: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721B4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721B5;
L413721B5: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721B5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721B6;
L413721B6: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721B6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721B7;
L413721B7: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721B7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721B8;
L413721B8: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721B8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721B9;
L413721B9: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721B9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721BA;
L413721BA: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721BAu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721BB;
L413721BB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721BBu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721BC;
L413721BC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721BCu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721BD;
L413721BD: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721BDu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721BE;
L413721BE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721BEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721BF;
L413721BF: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721BFu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721C0;
L413721C0: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721C0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721C1;
L413721C1: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721C1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721C2;
L413721C2: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721C2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721C3;
L413721C3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721C3u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721C4;
L413721C4: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721C4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721C5;
L413721C5: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721C5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721C6;
L413721C6: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721C6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721C7;
L413721C7: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721C7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721C8;
L413721C8: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721C8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721C9;
L413721C9: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721C9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721CA;
L413721CA: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721CAu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721CB;
L413721CB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721CBu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721CC;
L413721CC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721CCu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721CD;
L413721CD: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721CDu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721CE;
L413721CE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721CEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413721CF;
L413721CF: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721CFu,cpu,fp,flags); /* mov dword ptr [esp + 0x1c], eax */ store((g(R::Esp)+0x1Cu),g(R::Eax),4u,true);
 goto L413721D3;
L413721D3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721D3u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x1c] */ set(R::Ecx,load((g(R::Esp)+0x1Cu),4u,true));
 goto L413721D7;
L413721D7: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721D7u,cpu,fp,flags); /* movsx eax, word ptr [esp + 0x60] */ set(R::Eax,std::bit_cast<U>(std::int32_t(std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(load((g(R::Esp)+0x60u),2u,true))))));
 goto L413721DC;
L413721DC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721DCu,cpu,fp,flags); /* mov edx, dword ptr [ecx] */ set(R::Edx,load((g(R::Ecx)),4u,false));
 goto L413721DE;
L413721DE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721DEu,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L413721DF;
L413721DF: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721DFu,cpu,fp,flags); /* call dword ptr [edx + 0x14] */ {const U table=g(R::Edx),target=load(table+0x14u,4,false);invoke(Algorithm::Surface,0x413721DFu,3u,table,target);}
 goto L413721E2;
L413721E2: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721E2u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax),result=left&right;logical(result,32);}
 goto L413721E4;
L413721E4: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721E4u,cpu,fp,flags); /* je 0x41371fdf */ if(equal())goto L41371FDF;goto L413721EA;
L413721EA: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721EAu,cpu,fp,flags); /* movzx ebx, word ptr [eax + 0x60] */ set(R::Ebx,load((g(R::Eax)+0x60u),2u,false));
 goto L413721EE;
L413721EE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721EEu,cpu,fp,flags); /* movss xmm1, dword ptr [0x4205aeb0] */ xmm_load((0x4205AEB0u),1,4u,false,false);
 goto L413721F6;
L413721F6: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721F6u,cpu,fp,flags); /* movss xmm7, dword ptr [0x4206db90] */ xmm_load((0x4206DB90u),7,4u,false,false);
 goto L413721FE;
L413721FE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413721FEu,cpu,fp,flags); /* cmp edi, 0x47 */ {const U left=g(R::Edi),right=0x47u;compare(left,right,32);}
 goto L41372201;
L41372201: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372201u,cpu,fp,flags); /* je 0x4137222f */ if(equal())goto L4137222F;goto L41372203;
L41372203: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372203u,cpu,fp,flags); /* cmp edi, 0x59 */ {const U left=g(R::Edi),right=0x59u;compare(left,right,32);}
 goto L41372206;
L41372206: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372206u,cpu,fp,flags); /* movss xmm6, dword ptr [0x4206db98] */ xmm_load((0x4206DB98u),6,4u,false,false);
 goto L4137220E;
L4137220E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137220Eu,cpu,fp,flags); /* je 0x413723b6 */ if(equal())goto L413723B6;goto L41372214;
L41372214: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372214u,cpu,fp,flags); /* movss xmm7, dword ptr [0x4206db94] */ xmm_load((0x4206DB94u),7,4u,false,false);
 goto L4137221C;
L4137221C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137221Cu,cpu,fp,flags); /* or dword ptr [esp + 4], ebp */ {const U left=load((g(R::Esp)+0x4u),4u,true),right=g(R::Ebp),result=left|right;store((g(R::Esp)+0x4u),result,4u,true);logical(result,32);}
 goto L41372220;
L41372220: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372220u,cpu,fp,flags); /* je 0x4137223c */ if(equal())goto L4137223C;goto L41372222;
L41372222: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372222u,cpu,fp,flags); /* movss xmm1, dword ptr [0x4205a554] */ xmm_load((0x4205A554u),1,4u,false,false);
 goto L4137222A;
L4137222A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137222Au,cpu,fp,flags); /* jmp 0x413723b6 */ goto L413723B6;
L4137222F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137222Fu,cpu,fp,flags); /* movss xmm6, dword ptr [0x4206db98] */ xmm_load((0x4206DB98u),6,4u,false,false);
 goto L41372237;
L41372237: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372237u,cpu,fp,flags); /* jmp 0x413723b6 */ goto L413723B6;
L4137223C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137223Cu,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x8c] */ set(R::Ecx,load((g(R::Esp)+0x8Cu),4u,true));
 goto L41372243;
L41372243: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372243u,cpu,fp,flags); /* movss xmm0, dword ptr [ecx + 0x58] */ xmm_load((g(R::Ecx)+0x58u),0,4u,false,false);
 goto L41372248;
L41372248: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372248u,cpu,fp,flags); /* movss xmm1, dword ptr [eax + 0x58] */ xmm_load((g(R::Eax)+0x58u),1,4u,false,false);
 goto L4137224D;
L4137224D: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137224Du,cpu,fp,flags); /* cmp edi, 0x46 */ {const U left=g(R::Edi),right=0x46u;compare(left,right,32);}
 goto L41372250;
L41372250: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372250u,cpu,fp,flags); /* jne 0x413723aa */ if(!equal())goto L413723AA;goto L41372256;
L41372256: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372256u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,false));
 goto L41372258;
L41372258: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372258u,cpu,fp,flags); /* test ecx, ecx */ {const U left=g(R::Ecx),right=g(R::Ecx),result=left&right;logical(result,32);}
 goto L4137225A;
L4137225A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137225Au,cpu,fp,flags); /* je 0x413723aa */ if(equal())goto L413723AA;goto L41372260;
L41372260: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372260u,cpu,fp,flags); /* push dword ptr [esi + 0x90] */ cpu.push_word(load((g(R::Esi)+0x90u),4u,false));
 goto L41372266;
L41372266: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372266u,cpu,fp,flags); /* movss dword ptr [esp + 8], xmm1 */ xmm_store((g(R::Esp)+0x8u),1,4u,true,false);
 goto L4137226C;
L4137226C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137226Cu,cpu,fp,flags); /* movss dword ptr [esp + 4], xmm0 */ xmm_store((g(R::Esp)+0x4u),0,4u,true,false);
 goto L41372272;
L41372272: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372272u,cpu,fp,flags); /* call 0x41b70a30 */ invoke(Algorithm::Relation,0x41372272u);
 goto L41372277;
L41372277: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372277u,cpu,fp,flags); /* movss xmm0, dword ptr [esp] */ xmm_load((g(R::Esp)),0,4u,true,false);
 goto L4137227C;
L4137227C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137227Cu,cpu,fp,flags); /* movss xmm1, dword ptr [esp + 4] */ xmm_load((g(R::Esp)+0x4u),1,4u,true,false);
 goto L41372282;
L41372282: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372282u,cpu,fp,flags); /* movss xmm7, dword ptr [0x4206db94] */ xmm_load((0x4206DB94u),7,4u,false,false);
 goto L4137228A;
L4137228A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137228Au,cpu,fp,flags); /* movss xmm6, dword ptr [0x4206db98] */ xmm_load((0x4206DB98u),6,4u,false,false);
 goto L41372292;
L41372292: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372292u,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu)),result=left&right;logical(result,8);}
 goto L41372294;
L41372294: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372294u,cpu,fp,flags); /* je 0x413723aa */ if(equal())goto L413723AA;goto L4137229A;
L4137229A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137229Au,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L413722A0;
L413722A0: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722A0u,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L413722A6;
L413722A6: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722A6u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413722AC;
L413722AC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722ACu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413722B2;
L413722B2: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722B2u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413722B8;
L413722B8: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722B8u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413722BB;
L413722BB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722BBu,cpu,fp,flags); /* mov eax, 0x9c0aff6f */ set(R::Eax,0x9C0AFF6Fu);
 goto L413722C0;
L413722C0: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722C0u,cpu,fp,flags); /* rol eax, 0x1c */ rotate(R::Eax,0x1Cu,true);
 goto L413722C3;
L413722C3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722C3u,cpu,fp,flags); /* add eax, 0x6e84de0f */ {const U left=g(R::Eax),right=0x6E84DE0Fu,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413722C8;
L413722C8: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722C8u,cpu,fp,flags); /* rol eax, 0x16 */ rotate(R::Eax,0x16u,true);
 goto L413722CB;
L413722CB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722CBu,cpu,fp,flags); /* ror eax, 0x13 */ rotate(R::Eax,0x13u,false);
 goto L413722CE;
L413722CE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722CEu,cpu,fp,flags); /* sub eax, 0x422b702b */ {const U left=g(R::Eax),right=0x422B702Bu,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L413722D3;
L413722D3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722D3u,cpu,fp,flags); /* ror ebx, 0x20 */ rotate(R::Ebx,0x20u,false);
 goto L413722D6;
L413722D6: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722D6u,cpu,fp,flags); /* rol eax, 0x14 */ rotate(R::Eax,0x14u,true);
 goto L413722D9;
L413722D9: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722D9u,cpu,fp,flags); /* rol eax, 1 */ rotate(R::Eax,0x1u,true);
 goto L413722DC;
L413722DC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722DCu,cpu,fp,flags); /* jmp 0x413722de */ goto L413722DE;
L413722DE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722DEu,cpu,fp,flags); /* mov dword ptr [esp + 0x1c], eax */ store((g(R::Esp)+0x1Cu),g(R::Eax),4u,true);
 goto L413722E2;
L413722E2: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722E2u,cpu,fp,flags); /* cmp dword ptr [esp + 0x1c], ecx */ {const U left=load((g(R::Esp)+0x1Cu),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L413722E6;
L413722E6: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413722E6u,cpu,fp,flags); /* je 0x41372312 */ if(!(equal()))unsupported("loss opaque alternative at413722E6");goto L41372312;
L41372312: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372312u,cpu,fp,flags); /* mov eax, 0x5134546e */ set(R::Eax,c.operands.instruction_operand_word(0x41372313u));
 goto L41372317;
L41372317: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372317u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372318;
L41372318: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372318u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372319;
L41372319: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372319u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137231A;
L4137231A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137231Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137231B;
L4137231B: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137231Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137231C;
L4137231C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137231Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137231D;
L4137231D: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137231Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137231E;
L4137231E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137231Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137231F;
L4137231F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137231Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372320;
L41372320: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372320u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372321;
L41372321: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372321u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372322;
L41372322: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372322u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372323;
L41372323: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372323u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372324;
L41372324: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372324u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372325;
L41372325: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372325u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372326;
L41372326: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372326u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372327;
L41372327: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372327u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372328;
L41372328: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372328u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372329;
L41372329: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372329u,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L4137232C;
L4137232C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137232Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137232D;
L4137232D: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137232Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137232E;
L4137232E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137232Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137232F;
L4137232F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137232Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372330;
L41372330: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372330u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372331;
L41372331: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372331u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372332;
L41372332: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372332u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372333;
L41372333: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372333u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372334;
L41372334: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372334u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41372335;
L41372335: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372335u,cpu,fp,flags); /* mov dword ptr [esp + 0x1c], eax */ store((g(R::Esp)+0x1Cu),g(R::Eax),4u,true);
 goto L41372339;
L41372339: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372339u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x1c] */ set(R::Ecx,load((g(R::Esp)+0x1Cu),4u,true));
 goto L4137233D;
L4137233D: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137233Du,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L4137233F;
L4137233F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137233Fu,cpu,fp,flags); /* call dword ptr [eax + 0x30] */ {const U table=g(R::Eax),target=load(table+0x30u,4,false);invoke(Algorithm::Float,0x4137233Fu,3u,table,target);}
 goto L41372342;
L41372342: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372342u,cpu,fp,flags); /* fstp dword ptr [esp + 0x10] */ numeric(0x41372342u,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x10u),true,4);
 goto L41372346;
L41372346: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372346u,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x10] */ xmm_load((g(R::Esp)+0x10u),0,4u,true,false);
 goto L4137234C;
L4137234C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137234Cu,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L4137234F;
L4137234F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137234Fu,cpu,fp,flags); /* ucomiss xmm0, xmm1 */ numeric(0x4137234Fu,Op::Ucomiss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41372352;
L41372352: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372352u,cpu,fp,flags); /* movss xmm6, dword ptr [0x4206db98] */ xmm_load((0x4206DB98u),6,4u,false,false);
 goto L4137235A;
L4137235A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137235Au,cpu,fp,flags); /* movss xmm7, dword ptr [0x4206db94] */ xmm_load((0x4206DB94u),7,4u,false,false);
 goto L41372362;
L41372362: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372362u,cpu,fp,flags); /* movss xmm1, dword ptr [esp + 4] */ xmm_load((g(R::Esp)+0x4u),1,4u,true,false);
 goto L41372368;
L41372368: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372368u,cpu,fp,flags); /* movss xmm0, dword ptr [esp] */ xmm_load((g(R::Esp)),0,4u,true,false);
 goto L4137236D;
L4137236D: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137236Du,cpu,fp,flags); /* je 0x413723aa */ if(equal())goto L413723AA;goto L4137236F;
L4137236F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137236Fu,cpu,fp,flags); /* mov ecx, dword ptr [0x42500a1c] */ set(R::Ecx,load((0x42500A1Cu),4u,false));
 goto L41372375;
L41372375: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372375u,cpu,fp,flags); /* test ecx, ecx */ {const U left=g(R::Ecx),right=g(R::Ecx),result=left&right;logical(result,32);}
 goto L41372377;
L41372377: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372377u,cpu,fp,flags); /* je 0x41371fdf */ if(equal())goto L41371FDF;goto L4137237D;
L4137237D: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137237Du,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L4137237F;
L4137237F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137237Fu,cpu,fp,flags); /* call dword ptr [eax + 0x30] */ {const U table=g(R::Eax),target=load(table+0x30u,4,false);invoke(Algorithm::Float,0x4137237Fu,3u,table,target);}
 goto L41372382;
L41372382: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372382u,cpu,fp,flags); /* movss xmm7, dword ptr [0x4206db94] */ xmm_load((0x4206DB94u),7,4u,false,false);
 goto L4137238A;
L4137238A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137238Au,cpu,fp,flags); /* movss xmm6, dword ptr [0x4206db98] */ xmm_load((0x4206DB98u),6,4u,false,false);
 goto L41372392;
L41372392: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372392u,cpu,fp,flags); /* fstp dword ptr [esp + 0xc] */ numeric(0x41372392u,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0xCu),true,4);
 goto L41372396;
L41372396: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372396u,cpu,fp,flags); /* movss xmm1, dword ptr [esp + 0xc] */ xmm_load((g(R::Esp)+0xCu),1,4u,true,false);
 goto L4137239C;
L4137239C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137239Cu,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L4137239F;
L4137239F: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137239Fu,cpu,fp,flags); /* ucomiss xmm1, xmm0 */ numeric(0x4137239Fu,Op::Ucomiss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413723A2;
L413723A2: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723A2u,cpu,fp,flags); /* je 0x41371fdf */ if(equal())goto L41371FDF;goto L413723A8;
L413723A8: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723A8u,cpu,fp,flags); /* jmp 0x413723b6 */ goto L413723B6;
L413723AA: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723AAu,cpu,fp,flags); /* addss xmm1, xmm0 */ numeric(0x413723AAu,Op::Addss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413723AE;
L413723AE: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723AEu,cpu,fp,flags); /* mulss xmm1, dword ptr [0x4205a518] */ numeric(0x413723AEu,Op::Mulss,1u,0u,Kind::CapturedMemory,(0x4205A518u),false,4u);
 goto L413723B6;
L413723B6: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723B6u,cpu,fp,flags); /* cmp di, bx */ {const U left=(cpu.reg(R::Edi).read_masked(0xFFFFu)),right=(cpu.reg(R::Ebx).read_masked(0xFFFFu));compare(left,right,16);}
 goto L413723B9;
L413723B9: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723B9u,cpu,fp,flags); /* movss dword ptr [esp + 4], xmm7 */ xmm_store((g(R::Esp)+0x4u),7,4u,true,false);
 goto L413723BF;
L413723BF: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723BFu,cpu,fp,flags); /* jne 0x413723e3 */ if(!equal())goto L413723E3;goto L413723C1;
L413723C1: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723C1u,cpu,fp,flags); /* mov eax, edi */ cpu.reg(R::Eax)=cpu.reg(R::Edi);
 goto L413723C3;
L413723C3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723C3u,cpu,fp,flags); /* and eax, 0xfffffffd */ {const U left=g(R::Eax),right=0xFFFFFFFDu,result=left&right;set(R::Eax,result);logical(result,32);}
 goto L413723C6;
L413723C6: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723C6u,cpu,fp,flags); /* cmp ax, 0x55 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x55u;compare(left,right,16);}
 goto L413723CA;
L413723CA: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723CAu,cpu,fp,flags); /* jne 0x413723d6 */ if(!equal())goto L413723D6;goto L413723CC;
L413723CC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723CCu,cpu,fp,flags); /* movss xmm1, dword ptr [0x4205aeb0] */ xmm_load((0x4205AEB0u),1,4u,false,false);
 goto L413723D4;
L413723D4: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723D4u,cpu,fp,flags); /* jmp 0x413723e3 */ goto L413723E3;
L413723D6: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723D6u,cpu,fp,flags); /* cmp edi, 0x4c */ {const U left=g(R::Edi),right=0x4Cu;compare(left,right,32);}
 goto L413723D9;
L413723D9: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723D9u,cpu,fp,flags); /* jne 0x413723e3 */ if(!equal())goto L413723E3;goto L413723DB;
L413723DB: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723DBu,cpu,fp,flags); /* movss xmm1, dword ptr [0x4205a9f8] */ xmm_load((0x4205A9F8u),1,4u,false,false);
 goto L413723E3;
L413723E3: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723E3u,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x34] */ xmm_load((g(R::Esp)+0x34u),0,4u,true,false);
 goto L413723E9;
L413723E9: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723E9u,cpu,fp,flags); /* movaps xmm3, xmm0 */ fp.copy_field(xmm(3),0,xmm(0),0,16);
 goto L413723EC;
L413723EC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723ECu,cpu,fp,flags); /* subss xmm3, dword ptr [esi + 0x58] */ numeric(0x413723ECu,Op::Subss,3u,0u,Kind::CapturedMemory,(g(R::Esi)+0x58u),false,4u);
 goto L413723F1;
L413723F1: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723F1u,cpu,fp,flags); /* movsd xmm7, qword ptr [esp + 0x2c] */ xmm_load((g(R::Esp)+0x2Cu),7,8u,true,false);
 goto L413723F7;
L413723F7: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723F7u,cpu,fp,flags); /* movsd xmm2, qword ptr [esi + 0x50] */ xmm_load((g(R::Esi)+0x50u),2,8u,false,false);
 goto L413723FC;
L413723FC: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723FCu,cpu,fp,flags); /* movaps xmm4, xmm7 */ fp.copy_field(xmm(4),0,xmm(7),0,16);
 goto L413723FF;
L413723FF: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x413723FFu,cpu,fp,flags); /* subps xmm4, xmm2 */ numeric(0x413723FFu,Op::Subps,4u,2u,Kind::XmmRegister,0u,false,16u);
 goto L41372402;
L41372402: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372402u,cpu,fp,flags); /* mulps xmm4, xmm4 */ numeric(0x41372402u,Op::Mulps,4u,4u,Kind::XmmRegister,0u,false,16u);
 goto L41372405;
L41372405: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372405u,cpu,fp,flags); /* mulss xmm3, xmm3 */ numeric(0x41372405u,Op::Mulss,3u,3u,Kind::XmmRegister,0u,false,4u);
 goto L41372409;
L41372409: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372409u,cpu,fp,flags); /* movaps xmm2, xmm4 */ fp.copy_field(xmm(2),0,xmm(4),0,16);
 goto L4137240C;
L4137240C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137240Cu,cpu,fp,flags); /* shufps xmm2, xmm4, 0x55 */ shuffle(2,4,0x55u);
 goto L41372410;
L41372410: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372410u,cpu,fp,flags); /* addss xmm2, xmm3 */ numeric(0x41372410u,Op::Addss,2u,3u,Kind::XmmRegister,0u,false,4u);
 goto L41372414;
L41372414: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372414u,cpu,fp,flags); /* xorps xmm3, xmm3 */ bit_register(3,3,Bits::Xor);
 goto L41372417;
L41372417: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372417u,cpu,fp,flags); /* mov eax, dword ptr [esi + 8] */ set(R::Eax,load((g(R::Esi)+0x8u),4u,false));
 goto L4137241A;
L4137241A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137241Au,cpu,fp,flags); /* divss xmm6, dword ptr [eax + 0x100] */ numeric(0x4137241Au,Op::Divss,6u,0u,Kind::CapturedMemory,(g(R::Eax)+0x100u),false,4u);
 goto L41372422;
L41372422: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372422u,cpu,fp,flags); /* addss xmm2, xmm4 */ numeric(0x41372422u,Op::Addss,2u,4u,Kind::XmmRegister,0u,false,4u);
 goto L41372426;
L41372426: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372426u,cpu,fp,flags); /* maxss xmm6, xmm3 */ numeric(0x41372426u,Op::Maxss,6u,3u,Kind::XmmRegister,0u,false,4u);
 goto L4137242A;
L4137242A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137242Au,cpu,fp,flags); /* mulss xmm6, dword ptr [0x4205aeb0] */ numeric(0x4137242Au,Op::Mulss,6u,0u,Kind::CapturedMemory,(0x4205AEB0u),false,4u);
 goto L41372432;
L41372432: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372432u,cpu,fp,flags); /* movss xmm4, dword ptr [0x4205a554] */ xmm_load((0x4205A554u),4,4u,false,false);
 goto L4137243A;
L4137243A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137243Au,cpu,fp,flags); /* mulss xmm2, dword ptr [0x4206dba0] */ numeric(0x4137243Au,Op::Mulss,2u,0u,Kind::CapturedMemory,(0x4206DBA0u),false,4u);
 goto L41372442;
L41372442: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372442u,cpu,fp,flags); /* movaps xmm5, xmm4 */ fp.copy_field(xmm(5),0,xmm(4),0,16);
 goto L41372445;
L41372445: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372445u,cpu,fp,flags); /* divss xmm5, xmm1 */ numeric(0x41372445u,Op::Divss,5u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41372449;
L41372449: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372449u,cpu,fp,flags); /* addss xmm2, xmm6 */ numeric(0x41372449u,Op::Addss,2u,6u,Kind::XmmRegister,0u,false,4u);
 goto L4137244D;
L4137244D: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137244Du,cpu,fp,flags); /* maxss xmm5, xmm3 */ numeric(0x4137244Du,Op::Maxss,5u,3u,Kind::XmmRegister,0u,false,4u);
 goto L41372451;
L41372451: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372451u,cpu,fp,flags); /* mulss xmm2, xmm5 */ numeric(0x41372451u,Op::Mulss,2u,5u,Kind::XmmRegister,0u,false,4u);
 goto L41372455;
L41372455: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372455u,cpu,fp,flags); /* movss xmm5, dword ptr [esi + 0x20] */ xmm_load((g(R::Esi)+0x20u),5,4u,false,false);
 goto L4137245A;
L4137245A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137245Au,cpu,fp,flags); /* movss xmm1, dword ptr [esp + 4] */ xmm_load((g(R::Esp)+0x4u),1,4u,true,false);
 goto L41372460;
L41372460: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372460u,cpu,fp,flags); /* mulss xmm1, xmm5 */ numeric(0x41372460u,Op::Mulss,1u,5u,Kind::XmmRegister,0u,false,4u);
 goto L41372464;
L41372464: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372464u,cpu,fp,flags); /* addss xmm2, xmm1 */ numeric(0x41372464u,Op::Addss,2u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41372468;
L41372468: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372468u,cpu,fp,flags); /* maxss xmm2, xmm3 */ numeric(0x41372468u,Op::Maxss,2u,3u,Kind::XmmRegister,0u,false,4u);
 goto L4137246C;
L4137246C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137246Cu,cpu,fp,flags); /* subss xmm5, xmm2 */ numeric(0x4137246Cu,Op::Subss,5u,2u,Kind::XmmRegister,0u,false,4u);
 goto L41372470;
L41372470: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372470u,cpu,fp,flags); /* ucomiss xmm5, xmm4 */ numeric(0x41372470u,Op::Ucomiss,5u,4u,Kind::XmmRegister,0u,false,4u);
 goto L41372473;
L41372473: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372473u,cpu,fp,flags); /* movss dword ptr [esi + 0x20], xmm5 */ xmm_store((g(R::Esi)+0x20u),5,4u,false,false);
 goto L41372478;
L41372478: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372478u,cpu,fp,flags); /* jb 0x41371fdf */ if(below())goto L41371FDF;goto L4137247E;
L4137247E: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137247Eu,cpu,fp,flags); /* movlps qword ptr [esi + 0x2c], xmm7 */ xmm_store((g(R::Esi)+0x2Cu),7,8u,false,false);
 goto L41372482;
L41372482: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372482u,cpu,fp,flags); /* movss dword ptr [esi + 0x34], xmm0 */ xmm_store((g(R::Esi)+0x34u),0,4u,false,false);
 goto L41372487;
L41372487: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x41372487u,cpu,fp,flags); /* dec dword ptr [esi + 0x10] */ {const U before=load((g(R::Esi)+0x10u),4u,false),result=before-1;store((g(R::Esi)+0x10u),result,4u,false);arithmetic(before,1,result,false,32,0,All&~CF);}
 goto L4137248A;
L4137248A: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137248Au,cpu,fp,flags); /* mov bl, 1 */ cpu.reg(R::Ebx).write_masked(0xFFu,(0x1u));
 goto L4137248C;
L4137248C: FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(0x4137248Cu,cpu,fp,flags); /* jmp 0x41371fe1 */ goto L41371FE1;
 }
};
}
void apply_point_scalar_loss_41371d00_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,PointScalarLossSharedNativeComponents& c,PointScalarLossSharedNativeOrigins origins){LossSource(call,cpu,fp,flags,c,origins).run();}
void apply_point_scalar_loss_41371d00_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,PointScalarLossSourceNativeComponents& c,PointScalarLossSharedNativeOrigins origins){LossSource(call,cpu,fp,flags,c.common,origins,&c.exit,&c.relation).run();}
}
