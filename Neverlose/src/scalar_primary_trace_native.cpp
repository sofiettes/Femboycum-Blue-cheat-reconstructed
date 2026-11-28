#include "fc/scalar_primary_trace_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_native_cookie.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#ifndef FC_SCALAR_PRIMARY_NATIVE_TRACE
#define FC_SCALAR_PRIMARY_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
class PrimaryTraceSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
 CandidateNativeConditionState& flags;ScalarPrimaryTraceNativeComponents& c;
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U a,U n,bool stack){const auto bytes=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(bytes.size()!=n)unsupported("scalar short integer operand");U value=0;for(U i=0;i<n;++i)value|=U(bytes[i])<<(i*8);return value;}
 void store(U a,U value,U n,bool stack){std::array<std::uint8_t,4> bytes{};for(U i=0;i<n;++i)bytes[i]=static_cast<std::uint8_t>(value>>(i*8));if(stack)cpu.write_stack_bytes(a,{bytes.data(),n});else cpu.storage().write_bytes(a,{bytes.data(),n});}
 void arithmetic(U a,U b,U result,bool addition,U width=32,U borrow=0,U written=All){const U mask=width==32?0xFFFFFFFFu:((U(1)<<width)-1),sign=U(1)<<(width-1);a&=mask;b&=mask;result&=mask;const bool carry=addition?W(a)+b>mask:W(a)<W(b)+borrow;const bool overflow=addition?((~(a^b)&(a^result)&sign)!=0):(((a^b)&(a^result)&sign)!=0);const U value=(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|((result&sign)?SF:0)|((a^b^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0);flags.apply({written,value&written,0});}
 void compare(U a,U b,U width){arithmetic(a,b,a-b,false,width);}
 void logical(U value,U width=32){value&=width==32?0xFFFFFFFFu:((U(1)<<width)-1);const U sign=U(1)<<(width-1);flags.apply({All&~AF,(value==0?ZF:0)|((value&sign)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});}
 void add(R r,U right){const U left=g(r),result=left+right;set(r,result);arithmetic(left,right,result,true);}
 void sub(R r,U right){const U left=g(r),result=left-right;set(r,result);arithmetic(left,right,result,false);}
 void change_one(R r,bool addition){const U left=g(r),result=addition?left+1:left-1;set(r,result);arithmetic(left,1,result,addition,32,0,All&~CF);}
 void shift(R r,U count,bool arithmetic_right,bool logical_right=false){count&=31;if(!count)return;const U before=g(r);const U result=arithmetic_right?std::bit_cast<U>(std::bit_cast<std::int32_t>(before)>>count):logical_right?before>>count:before<<count;set(r,result);const U carry=(before>>((arithmetic_right||logical_right)?count-1:32-count))&1u;const U overflow=arithmetic_right?0:logical_right?(before&0x80000000u?OF:0):((bool(result&0x80000000u)!=bool(carry))?OF:0);flags.apply({CF|PF|ZF|SF|(count==1?OF:0),carry|(result==0?ZF:0)|((result&0x80000000u)?SF:0)|((std::popcount(result&0xFFu)%2==0)?PF:0)|(count==1?overflow:0),AF|(count==1?0:OF)});}
 void multiply_signed(U right){const auto product=std::int64_t(std::bit_cast<std::int32_t>(g(R::Eax)))*std::bit_cast<std::int32_t>(right);const auto bits=std::bit_cast<std::uint64_t>(product);set(R::Eax,static_cast<U>(bits));set(R::Edx,static_cast<U>(bits>>32));const bool overflow=product!=std::int64_t(std::bit_cast<std::int32_t>(static_cast<U>(bits)));flags.apply({CF|OF,overflow?CF|OF:0,PF|AF|ZF|SF});}
 void rotate(R r,U count,bool left){count&=31;if(!count)return;const U value=g(r),result=left?std::rotl(value,static_cast<int>(count)):std::rotr(value,static_cast<int>(count));set(r,result);flags.apply({CF,left?(result&1u):((result>>31)&1u),OF});}
 bool equal(){return flags.read(ZF)!=0;}bool above(){return flags.read(CF|ZF)==0;}bool below(){return flags.read(CF)!=0;}bool below_equal(){return flags.read(CF|ZF)!=0;}bool sign(){return flags.read(SF)!=0;}bool greater(){const U f=flags.read(ZF|SF|OF);return !(f&ZF)&&bool(f&SF)==bool(f&OF);}bool greater_equal(){const U f=flags.read(SF|OF);return bool(f&SF)==bool(f&OF);}bool less_equal(){const U f=flags.read(ZF|SF|OF);return bool(f&ZF)||bool(f&SF)!=bool(f&OF);}
 static Key xmm(U index){return {Field::XmmRegister,static_cast<std::uint8_t>(index)};}
 static void aligned(U address){if(address&15u)unsupported("scalar legacy packed memory requires16-byte alignment");}
 CandidateNativeFpBytes capture(U address,U count,bool stack){const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);if(bytes.size()!=count)unsupported("scalar short FP operand");CandidateNativeFpBytes out{};out.size=static_cast<std::uint8_t>(count);for(U n=0;n<count;++n)out.bytes[n]=bytes[n];return out;}
 void xmm_load(U address,U destination,U count,bool stack,bool packed){if(packed)aligned(address);const auto low=capture(address,count,stack);std::array<std::uint8_t,16> out{};for(U n=0;n<count;++n)out[n]=low.bytes[n];fp.write_field(xmm(destination),0,out);}
 void xmm_store(U address,U source,U count,bool stack,bool packed){if(packed)aligned(address);const auto value=fp.read_field(xmm(source),0,count);if(stack)cpu.write_stack_bytes(address,{value.bytes.data(),count});else cpu.storage().write_bytes(address,{value.bytes.data(),count});}
 enum class Bits {And,AndNot,Or,Xor};
 void bit_register(U destination,U source,Bits op){if(op==Bits::Xor&&destination==source){std::array<std::uint8_t,16> zero{};fp.write_field(xmm(destination),0,zero);return;}const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);bit_write(destination,left,right,op);}
 void bit_write(U destination,const CandidateNativeFpBytes& left,const CandidateNativeFpBytes& right,Bits op){std::array<std::uint8_t,16> result{};for(U n=0;n<16;++n){const auto a=left.bytes[n],b=right.bytes[n];result[n]=op==Bits::And?std::uint8_t(a&b):op==Bits::AndNot?std::uint8_t(std::uint8_t(~a)&b):op==Bits::Or?std::uint8_t(a|b):std::uint8_t(a^b);}fp.write_field(xmm(destination),0,result);}
 void bit_memory(U address,U destination,Bits op,bool stack){aligned(address);const auto right=capture(address,16,stack),left=fp.read_field(xmm(destination),0,16);bit_write(destination,left,right,op);}
 void shuffle(U destination,U source,U control){const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);std::array<std::uint8_t,16> result{};for(U lane=0;lane<4;++lane){const auto& in=lane<2?left:right;const U selected=(control>>(lane*2))&3u;for(U b=0;b<4;++b)result[lane*4+b]=in.bytes[selected*4+b];}fp.write_field(xmm(destination),0,result);}
 void numeric(U site,Op opcode,U destination,U source,Kind kind,U token=0,bool stack=false,U width=4){CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;request.xmm_destination=static_cast<std::uint8_t>(destination);request.xmm_source=static_cast<std::uint8_t>(source);request.operand_kind=kind;if(kind==Kind::CapturedMemory||kind==Kind::CapturedSigned32){if(width==16)aligned(token);request.captured_operand=capture(token,width,stack);request.origin.memory_token=token;}
  auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();if(opcode==Op::Fstp32&&prepared.writeback()==CandidateNativeFpWriteback::Produced){const auto bytes=prepared.result_bytes();if(stack)cpu.write_stack_bytes(token,{bytes.bytes.data(),bytes.size});else cpu.storage().write_bytes(token,{bytes.bytes.data(),bytes.size});}fp.commit_instruction(prepared,flags);if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("scalar FP exception delivered; native OS continuation unavailable");}


 void invoke(U site,U table,U target){const auto child=cpu.begin_call(site,3);CandidateNativeOpaqueFpCall joint(child,cpu,fp,flags);CandidateNativePrimitiveEntry entry(child,cpu);c.effects.engine_virtual14_from_target(entry,joint.context().entry_fp,table,target);joint.complete();}
 void cookie(U site){const auto child=cpu.begin_call(site,5);check_candidate_cookie_with_abi_ordinary(child,cpu,flags);}
public:
 PrimaryTraceSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,ScalarPrimaryTraceNativeComponents& components):parent(call),cpu(cpu),fp(fp),flags(flags),c(components){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("primary trace entry ESP differs from issued CALL");}
 void run(){goto L4136FFA0;
L4136FFA0: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFA0u,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L4136FFA1;
L4136FFA1: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFA1u,cpu,fp,flags); /* mov ebp, esp */ cpu.reg(R::Ebp)=cpu.reg(R::Esp);
 goto L4136FFA3;
L4136FFA3: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFA3u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L4136FFA4;
L4136FFA4: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFA4u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L4136FFA5;
L4136FFA5: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFA5u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L4136FFA6;
L4136FFA6: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFA6u,cpu,fp,flags); /* and esp, 0xfffffff0 */ {const U left=g(R::Esp),right=0xFFFFFFF0u,result=left&right;set(R::Esp,result);logical(result,32);}
 goto L4136FFA9;
L4136FFA9: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFA9u,cpu,fp,flags); /* sub esp, 0x70 */ {const U left=g(R::Esp),right=0x70u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L4136FFAC;
L4136FFAC: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFACu,cpu,fp,flags); /* mov eax, dword ptr [ebp + 8] */ set(R::Eax,load((g(R::Ebp)+0x8u),4u,true));
 goto L4136FFAF;
L4136FFAF: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFAFu,cpu,fp,flags); /* mov ecx, dword ptr [ebp + 0xc] */ set(R::Ecx,load((g(R::Ebp)+0xCu),4u,true));
 goto L4136FFB2;
L4136FFB2: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFB2u,cpu,fp,flags); /* mov edx, dword ptr [0x42262700] */ set(R::Edx,load((0x42262700u),4u,false));
 goto L4136FFB8;
L4136FFB8: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFB8u,cpu,fp,flags); /* xor edx, ebp */ {const U left=g(R::Edx),right=g(R::Ebp),result=left^right;set(R::Edx,result);logical(result,32);}
 goto L4136FFBA;
L4136FFBA: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFBAu,cpu,fp,flags); /* mov dword ptr [esp + 0x68], edx */ store((g(R::Esp)+0x68u),g(R::Edx),4u,true);
 goto L4136FFBE;
L4136FFBE: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFBEu,cpu,fp,flags); /* movss xmm2, dword ptr [ecx + 8] */ xmm_load((g(R::Ecx)+0x8u),2,4u,false,false);
 goto L4136FFC3;
L4136FFC3: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFC3u,cpu,fp,flags); /* movss xmm0, dword ptr [eax + 8] */ xmm_load((g(R::Eax)+0x8u),0,4u,false,false);
 goto L4136FFC8;
L4136FFC8: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFC8u,cpu,fp,flags); /* subss xmm2, xmm0 */ numeric(0x4136FFC8u,Op::Subss,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L4136FFCC;
L4136FFCC: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFCCu,cpu,fp,flags); /* movsd xmm3, qword ptr [ecx] */ xmm_load((g(R::Ecx)),3,8u,false,false);
 goto L4136FFD0;
L4136FFD0: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFD0u,cpu,fp,flags); /* movsd xmm1, qword ptr [eax] */ xmm_load((g(R::Eax)),1,8u,false,false);
 goto L4136FFD4;
L4136FFD4: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFD4u,cpu,fp,flags); /* subps xmm3, xmm1 */ numeric(0x4136FFD4u,Op::Subps,3u,1u,Kind::XmmRegister,0u,false,16u);
 goto L4136FFD7;
L4136FFD7: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFD7u,cpu,fp,flags); /* movlps qword ptr [esp + 0x20], xmm3 */ xmm_store((g(R::Esp)+0x20u),3,8u,true,false);
 goto L4136FFDC;
L4136FFDC: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFDCu,cpu,fp,flags); /* movss dword ptr [esp + 0x28], xmm2 */ xmm_store((g(R::Esp)+0x28u),2,4u,true,false);
 goto L4136FFE2;
L4136FFE2: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFE2u,cpu,fp,flags); /* mulps xmm3, xmm3 */ numeric(0x4136FFE2u,Op::Mulps,3u,3u,Kind::XmmRegister,0u,false,16u);
 goto L4136FFE5;
L4136FFE5: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFE5u,cpu,fp,flags); /* mulss xmm2, xmm2 */ numeric(0x4136FFE5u,Op::Mulss,2u,2u,Kind::XmmRegister,0u,false,4u);
 goto L4136FFE9;
L4136FFE9: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFE9u,cpu,fp,flags); /* addss xmm2, xmm3 */ numeric(0x4136FFE9u,Op::Addss,2u,3u,Kind::XmmRegister,0u,false,4u);
 goto L4136FFED;
L4136FFED: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFEDu,cpu,fp,flags); /* shufps xmm3, xmm3, 0x55 */ shuffle(3,3,0x55u);
 goto L4136FFF1;
L4136FFF1: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFF1u,cpu,fp,flags); /* addss xmm3, xmm2 */ numeric(0x4136FFF1u,Op::Addss,3u,2u,Kind::XmmRegister,0u,false,4u);
 goto L4136FFF5;
L4136FFF5: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFF5u,cpu,fp,flags); /* xorps xmm2, xmm2 */ bit_register(2,2,Bits::Xor);
 goto L4136FFF8;
L4136FFF8: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFF8u,cpu,fp,flags); /* ucomiss xmm3, xmm2 */ numeric(0x4136FFF8u,Op::Ucomiss,3u,2u,Kind::XmmRegister,0u,false,4u);
 goto L4136FFFB;
L4136FFFB: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFFBu,cpu,fp,flags); /* mov esi, dword ptr [ebp + 0x18] */ set(R::Esi,load((g(R::Ebp)+0x18u),4u,true));
 goto L4136FFFE;
L4136FFFE: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4136FFFEu,cpu,fp,flags); /* setne byte ptr [esp + 0x55] */ store((g(R::Esp)+0x55u),equal()?0u:1u,1u,true);
 goto L41370003;
L41370003: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370003u,cpu,fp,flags); /* mov edx, dword ptr [ebp + 0x14] */ set(R::Edx,load((g(R::Ebp)+0x14u),4u,true));
 goto L41370006;
L41370006: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370006u,cpu,fp,flags); /* xorps xmm2, xmm2 */ bit_register(2,2,Bits::Xor);
 goto L41370009;
L41370009: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370009u,cpu,fp,flags); /* movlps qword ptr [esp + 0x40], xmm2 */ xmm_store((g(R::Esp)+0x40u),2,8u,true,false);
 goto L4137000E;
L4137000E: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4137000Eu,cpu,fp,flags); /* mov dword ptr [esp + 0x48], 0 */ store((g(R::Esp)+0x48u),0x0u,4u,true);
 goto L41370016;
L41370016: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370016u,cpu,fp,flags); /* mov dword ptr [esp + 0x50], 0 */ store((g(R::Esp)+0x50u),0x0u,4u,true);
 goto L4137001E;
L4137001E: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4137001Eu,cpu,fp,flags); /* mov byte ptr [esp + 0x54], 1 */ store((g(R::Esp)+0x54u),0x1u,1u,true);
 goto L41370023;
L41370023: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370023u,cpu,fp,flags); /* movlps qword ptr [esp + 0x30], xmm2 */ xmm_store((g(R::Esp)+0x30u),2,8u,true,false);
 goto L41370028;
L41370028: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370028u,cpu,fp,flags); /* mov dword ptr [esp + 0x38], 0 */ store((g(R::Esp)+0x38u),0x0u,4u,true);
 goto L41370030;
L41370030: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370030u,cpu,fp,flags); /* movsd qword ptr [esp + 0x10], xmm1 */ xmm_store((g(R::Esp)+0x10u),1,8u,true,false);
 goto L41370036;
L41370036: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370036u,cpu,fp,flags); /* movss dword ptr [esp + 0x18], xmm0 */ xmm_store((g(R::Esp)+0x18u),0,4u,true,false);
 goto L4137003C;
L4137003C: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4137003Cu,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L41370042;
L41370042: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370042u,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L41370048;
L41370048: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370048u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L4137004E;
L4137004E: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4137004Eu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41370054;
L41370054: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370054u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L4137005A;
L4137005A: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4137005Au,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L4137005D;
L4137005D: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4137005Du,cpu,fp,flags); /* mov edi, dword ptr [ebp + 0x10] */ set(R::Edi,load((g(R::Ebp)+0x10u),4u,true));
 goto L41370060;
L41370060: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370060u,cpu,fp,flags); /* mov eax, 0x4b6908e7 */ set(R::Eax,0x4B6908E7u);
 goto L41370065;
L41370065: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370065u,cpu,fp,flags); /* sub eax, 0x3373a4c6 */ {const U left=g(R::Eax),right=0x3373A4C6u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L4137006A;
L4137006A: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4137006Au,cpu,fp,flags); /* xor eax, 0x28475ccf */ {const U left=g(R::Eax),right=0x28475CCFu,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L4137006F;
L4137006F: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4137006Fu,cpu,fp,flags); /* sub eax, 0x45c8b289 */ {const U left=g(R::Eax),right=0x45C8B289u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L41370074;
L41370074: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370074u,cpu,fp,flags); /* ror eax, 2 */ rotate(R::Eax,0x2u,false);
 goto L41370077;
L41370077: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370077u,cpu,fp,flags); /* xor eax, 0x4d64ae02 */ {const U left=g(R::Eax),right=0x4D64AE02u,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L4137007C;
L4137007C: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4137007Cu,cpu,fp,flags); /* xor eax, 0x331ecfbb */ {const U left=g(R::Eax),right=0x331ECFBBu,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L41370081;
L41370081: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370081u,cpu,fp,flags); /* jmp 0x41370083 */ goto L41370083;
L41370083: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370083u,cpu,fp,flags); /* mov dword ptr [esp + 0xc], eax */ store((g(R::Esp)+0xCu),g(R::Eax),4u,true);
 goto L41370087;
L41370087: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x41370087u,cpu,fp,flags); /* cmp dword ptr [esp + 0xc], ecx */ {const U left=load((g(R::Esp)+0xCu),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L4137008B;
L4137008B: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x4137008Bu,cpu,fp,flags); /* je 0x413700b1 */ if(!(equal()))unsupported("scalar opaque alternative at4137008B");goto L413700B1;
L413700B1: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700B1u,cpu,fp,flags); /* mov eax, 0x53adca64 */ set(R::Eax,c.operands.instruction_operand_word(0x413700B2u));
 goto L413700B6;
L413700B6: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700B6u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700B7;
L413700B7: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700B7u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700B8;
L413700B8: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700B8u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700B9;
L413700B9: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700B9u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700BA;
L413700BA: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700BAu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700BB;
L413700BB: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700BBu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700BC;
L413700BC: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700BCu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700BD;
L413700BD: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700BDu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700BE;
L413700BE: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700BEu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700BF;
L413700BF: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700BFu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700C0;
L413700C0: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700C0u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700C1;
L413700C1: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700C1u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700C2;
L413700C2: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700C2u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700C3;
L413700C3: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700C3u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700C4;
L413700C4: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700C4u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700C5;
L413700C5: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700C5u,cpu,fp,flags); /* ror ebx, 0x20 */ rotate(R::Ebx,0x20u,false);
 goto L413700C8;
L413700C8: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700C8u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700C9;
L413700C9: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700C9u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700CA;
L413700CA: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700CAu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700CB;
L413700CB: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700CBu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700CC;
L413700CC: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700CCu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700CD;
L413700CD: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700CDu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700CE;
L413700CE: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700CEu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700CF;
L413700CF: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700CFu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700D0;
L413700D0: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700D0u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700D1;
L413700D1: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700D1u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413700D2;
L413700D2: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700D2u,cpu,fp,flags); /* jmp 0x413700d4 */ goto L413700D4;
L413700D4: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700D4u,cpu,fp,flags); /* mov dword ptr [esp + 0xc], eax */ store((g(R::Esp)+0xCu),g(R::Eax),4u,true);
 goto L413700D8;
L413700D8: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700D8u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0xc] */ set(R::Ecx,load((g(R::Esp)+0xCu),4u,true));
 goto L413700DC;
L413700DC: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700DCu,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L413700DE;
L413700DE: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700DEu,cpu,fp,flags); /* lea ebx, [esp + 0x10] */ set(R::Ebx,(g(R::Esp)+0x10u));
 goto L413700E2;
L413700E2: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700E2u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L413700E3;
L413700E3: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700E3u,cpu,fp,flags); /* push edx */ cpu.push_word(g(R::Edx));
 goto L413700E4;
L413700E4: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700E4u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L413700E5;
L413700E5: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700E5u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L413700E6;
L413700E6: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700E6u,cpu,fp,flags); /* call dword ptr [eax + 0x14] */ {const U table=g(R::Eax),target=load(table+0x14u,4,false);invoke(0x413700E6u,table,target);}
 goto L413700E9;
L413700E9: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700E9u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x68] */ set(R::Ecx,load((g(R::Esp)+0x68u),4u,true));
 goto L413700ED;
L413700ED: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700EDu,cpu,fp,flags); /* xor ecx, ebp */ {const U left=g(R::Ecx),right=g(R::Ebp),result=left^right;set(R::Ecx,result);logical(result,32);}
 goto L413700EF;
L413700EF: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700EFu,cpu,fp,flags); /* call 0x41da7c5c */ cookie(0x413700EFu);
 goto L413700F4;
L413700F4: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700F4u,cpu,fp,flags); /* lea esp, [ebp - 0xc] */ set(R::Esp,(g(R::Ebp)+0xFFFFFFF4u));
 goto L413700F7;
L413700F7: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700F7u,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L413700F8;
L413700F8: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700F8u,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
 goto L413700F9;
L413700F9: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700F9u,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());
 goto L413700FA;
L413700FA: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700FAu,cpu,fp,flags); /* pop ebp */ set(R::Ebp,cpu.pop_word());
 goto L413700FB;
L413700FB: FC_SCALAR_PRIMARY_NATIVE_TRACE(0x413700FBu,cpu,fp,flags); /* ret  */ cpu.return_from_closed(parent.return_eip,0);return;
 }
};
}
void trace_scalar_primary_4136ffa0_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,ScalarPrimaryTraceNativeComponents& components){PrimaryTraceSource(call,cpu,fp,flags,components).run();}
}
