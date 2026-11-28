#include "fc/point_scalar_target_gate_shared_native.hpp"
#include <array>
#include <bit>
#ifndef FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE
#define FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
class TargetGateSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
 CandidateNativeConditionState& flags;PointScalarTargetGateSharedNativeComponents& c;
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U a,U n,bool stack){const auto bytes=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(bytes.size()!=n)unsupported("target-gate short integer operand");U value=0;for(U i=0;i<n;++i)value|=U(bytes[i])<<(i*8);return value;}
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
 static void aligned(U address){if(address&15u)unsupported("target-gate legacy packed memory requires16-byte alignment");}
 CandidateNativeFpBytes capture(U address,U count,bool stack){const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);if(bytes.size()!=count)unsupported("target-gate short FP operand");CandidateNativeFpBytes out{};out.size=static_cast<std::uint8_t>(count);for(U n=0;n<count;++n)out.bytes[n]=bytes[n];return out;}
 void xmm_load(U address,U destination,U count,bool stack,bool packed){if(packed)aligned(address);const auto low=capture(address,count,stack);std::array<std::uint8_t,16> out{};for(U n=0;n<count;++n)out[n]=low.bytes[n];fp.write_field(xmm(destination),0,out);}
 void xmm_store(U address,U source,U count,bool stack,bool packed){if(packed)aligned(address);const auto value=fp.read_field(xmm(source),0,count);if(stack)cpu.write_stack_bytes(address,{value.bytes.data(),count});else cpu.storage().write_bytes(address,{value.bytes.data(),count});}
 enum class Bits {And,AndNot,Or,Xor};
 void bit_register(U destination,U source,Bits op){if(op==Bits::Xor&&destination==source){std::array<std::uint8_t,16> zero{};fp.write_field(xmm(destination),0,zero);return;}const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);bit_write(destination,left,right,op);}
 void bit_write(U destination,const CandidateNativeFpBytes& left,const CandidateNativeFpBytes& right,Bits op){std::array<std::uint8_t,16> result{};for(U n=0;n<16;++n){const auto a=left.bytes[n],b=right.bytes[n];result[n]=op==Bits::And?std::uint8_t(a&b):op==Bits::AndNot?std::uint8_t(std::uint8_t(~a)&b):op==Bits::Or?std::uint8_t(a|b):std::uint8_t(a^b);}fp.write_field(xmm(destination),0,result);}
 void bit_memory(U address,U destination,Bits op,bool stack){aligned(address);const auto right=capture(address,16,stack),left=fp.read_field(xmm(destination),0,16);bit_write(destination,left,right,op);}
 void shuffle(U destination,U source,U control){const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);std::array<std::uint8_t,16> result{};for(U lane=0;lane<4;++lane){const auto& in=lane<2?left:right;const U selected=(control>>(lane*2))&3u;for(U b=0;b<4;++b)result[lane*4+b]=in.bytes[selected*4+b];}fp.write_field(xmm(destination),0,result);}
 void numeric(U site,Op opcode,U destination,U source,Kind kind,U token=0,bool stack=false,U width=4){CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;request.xmm_destination=static_cast<std::uint8_t>(destination);request.xmm_source=static_cast<std::uint8_t>(source);request.operand_kind=kind;if(kind==Kind::CapturedMemory||kind==Kind::CapturedSigned32){if(width==16)aligned(token);request.captured_operand=capture(token,width,stack);request.origin.memory_token=token;}
  if(opcode==Op::Fstp32){request.origin=c.origins.result_store;request.origin.evidence_instruction=site;request.origin.memory_token=token;}
  auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();if(opcode==Op::Fstp32&&prepared.writeback()==CandidateNativeFpWriteback::Produced){const auto bytes=prepared.result_bytes();if(stack)cpu.write_stack_bytes(token,{bytes.bytes.data(),bytes.size});else cpu.storage().write_bytes(token,{bytes.bytes.data(),bytes.size});}fp.commit_instruction(prepared,flags);if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("target-gate FP exception delivered; native OS continuation unavailable");}


 void unpack_low(U destination,U source){const auto left=fp.read_field(xmm(destination),0,8),right=fp.read_field(xmm(source),0,8);std::array<std::uint8_t,16> out{};for(U lane=0;lane<2;++lane)for(U b=0;b<4;++b){out[lane*8+b]=left.bytes[lane*4+b];out[lane*8+4+b]=right.bytes[lane*4+b];}fp.write_field(xmm(destination),0,out);}
 void shuffle_words(U destination,U source,U control){std::array<std::uint8_t,16> out{};for(U lane=0;lane<4;++lane){const U selected=(control>>(lane*2))&3u;const auto value=fp.read_field(xmm(source),selected*4,4);for(U b=0;b<4;++b)out[lane*4+b]=value.bytes[b];}fp.write_field(xmm(destination),0,out);}
 void invoke(){const auto child=cpu.begin_call(0x413725F1,5);CandidateNativeOpaqueFpCall joint(child,cpu,fp,flags);CandidateNativePrimitiveEntry entry(child,cpu);c.effects.pow_42032780(entry,joint.context().entry_fp);joint.complete();}
public:
 TargetGateSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,PointScalarTargetGateSharedNativeComponents& c):parent(call),cpu(cpu),fp(fp),flags(flags),c(c){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("target-gate entry ESP differs from issued CALL");}
 void run(){goto L413724B0;
L413724B0: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724B0u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L413724B1;
L413724B1: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724B1u,cpu,fp,flags); /* sub esp, 0x14 */ {const U left=g(R::Esp),right=0x14u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413724B4;
L413724B4: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724B4u,cpu,fp,flags); /* mov esi, ecx */ cpu.reg(R::Esi)=cpu.reg(R::Ecx);
 goto L413724B6;
L413724B6: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724B6u,cpu,fp,flags); /* mov eax, dword ptr [esp + 0x1c] */ set(R::Eax,load((g(R::Esp)+0x1Cu),4u,true));
 goto L413724BA;
L413724BA: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724BAu,cpu,fp,flags); /* cmp byte ptr [ecx + 0x1b], 0 */ {const U left=load((g(R::Ecx)+0x1Bu),1u,false),right=0x0u;compare(left,right,8);}
 goto L413724BE;
L413724BE: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724BEu,cpu,fp,flags); /* je 0x4137260c */ if(equal())goto L4137260C;goto L413724C4;
L413724C4: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724C4u,cpu,fp,flags); /* lea ecx, [esp + 0x2c] */ set(R::Ecx,(g(R::Esp)+0x2Cu));
 goto L413724C8;
L413724C8: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724C8u,cpu,fp,flags); /* cmp byte ptr [ecx + 0xc], 0 */ {const U left=load((g(R::Ecx)+0xCu),1u,false),right=0x0u;compare(left,right,8);}
 goto L413724CC;
L413724CC: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724CCu,cpu,fp,flags); /* je 0x4137260c */ if(equal())goto L4137260C;goto L413724D2;
L413724D2: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724D2u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x90] */ set(R::Edx,load((g(R::Esi)+0x90u),4u,false));
 goto L413724D8;
L413724D8: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724D8u,cpu,fp,flags); /* cmp edx, dword ptr [esi + 4] */ {const U left=g(R::Edx),right=load((g(R::Esi)+0x4u),4u,false);compare(left,right,32);}
 goto L413724DB;
L413724DB: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724DBu,cpu,fp,flags); /* je 0x41372517 */ if(equal())goto L41372517;goto L413724DD;
L413724DD: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724DDu,cpu,fp,flags); /* movss xmm0, dword ptr [eax] */ xmm_load((g(R::Eax)),0,4u,false,false);
 goto L413724E1;
L413724E1: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724E1u,cpu,fp,flags); /* subss xmm0, dword ptr [esi + 0x50] */ numeric(0x413724E1u,Op::Subss,0u,0u,Kind::CapturedMemory,(g(R::Esi)+0x50u),false,4u);
 goto L413724E6;
L413724E6: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724E6u,cpu,fp,flags); /* mulss xmm0, xmm0 */ numeric(0x413724E6u,Op::Mulss,0u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413724EA;
L413724EA: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724EAu,cpu,fp,flags); /* movsd xmm1, qword ptr [eax + 4] */ xmm_load((g(R::Eax)+0x4u),1,8u,false,false);
 goto L413724EF;
L413724EF: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724EFu,cpu,fp,flags); /* movsd xmm2, qword ptr [esi + 0x54] */ xmm_load((g(R::Esi)+0x54u),2,8u,false,false);
 goto L413724F4;
L413724F4: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724F4u,cpu,fp,flags); /* subps xmm1, xmm2 */ numeric(0x413724F4u,Op::Subps,1u,2u,Kind::XmmRegister,0u,false,16u);
 goto L413724F7;
L413724F7: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724F7u,cpu,fp,flags); /* mulps xmm1, xmm1 */ numeric(0x413724F7u,Op::Mulps,1u,1u,Kind::XmmRegister,0u,false,16u);
 goto L413724FA;
L413724FA: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724FAu,cpu,fp,flags); /* addss xmm0, xmm1 */ numeric(0x413724FAu,Op::Addss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413724FE;
L413724FE: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413724FEu,cpu,fp,flags); /* shufps xmm1, xmm1, 0x55 */ shuffle(1,1,0x55u);
 goto L41372502;
L41372502: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372502u,cpu,fp,flags); /* addss xmm1, xmm0 */ numeric(0x41372502u,Op::Addss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41372506;
L41372506: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372506u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L41372509;
L41372509: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372509u,cpu,fp,flags); /* sqrtss xmm0, xmm1 */ numeric(0x41372509u,Op::Sqrtss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L4137250D;
L4137250D: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137250Du,cpu,fp,flags); /* ucomiss xmm0, dword ptr [esi + 0x28] */ numeric(0x4137250Du,Op::Ucomiss,0u,0u,Kind::CapturedMemory,(g(R::Esi)+0x28u),false,4u);
 goto L41372511;
L41372511: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372511u,cpu,fp,flags); /* jb 0x41372650 */ if(below())goto L41372650;goto L41372517;
L41372517: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372517u,cpu,fp,flags); /* mov eax, dword ptr [esp + 0x20] */ set(R::Eax,load((g(R::Esp)+0x20u),4u,true));
 goto L4137251B;
L4137251B: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137251Bu,cpu,fp,flags); /* movups xmm2, xmmword ptr [esi + 0x34] */ xmm_load((g(R::Esi)+0x34u),2,16u,false,false);
 goto L4137251F;
L4137251F: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137251Fu,cpu,fp,flags); /* movups xmm1, xmmword ptr [esi + 0x2c] */ xmm_load((g(R::Esi)+0x2Cu),1,16u,false,false);
 goto L41372523;
L41372523: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372523u,cpu,fp,flags); /* movups xmm0, xmmword ptr [ecx] */ xmm_load((g(R::Ecx)),0,16u,false,false);
 goto L41372526;
L41372526: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372526u,cpu,fp,flags); /* movss xmm5, dword ptr [eax + 8] */ xmm_load((g(R::Eax)+0x8u),5,4u,false,false);
 goto L4137252B;
L4137252B: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137252Bu,cpu,fp,flags); /* movss xmm3, dword ptr [eax] */ xmm_load((g(R::Eax)),3,4u,false,false);
 goto L4137252F;
L4137252F: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137252Fu,cpu,fp,flags); /* movss xmm4, dword ptr [eax + 4] */ xmm_load((g(R::Eax)+0x4u),4,4u,false,false);
 goto L41372534;
L41372534: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372534u,cpu,fp,flags); /* shufps xmm4, xmm0, 0xd4 */ shuffle(4,0,0xD4u);
 goto L41372538;
L41372538: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372538u,cpu,fp,flags); /* shufps xmm4, xmm0, 0x52 */ shuffle(4,0,0x52u);
 goto L4137253C;
L4137253C: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137253Cu,cpu,fp,flags); /* movlhps xmm3, xmm0 */ fp.copy_field(xmm(3),8,xmm(0),0,8);
 goto L4137253F;
L4137253F: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137253Fu,cpu,fp,flags); /* shufps xmm3, xmm0, 0xe2 */ shuffle(3,0,0xE2u);
 goto L41372543;
L41372543: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372543u,cpu,fp,flags); /* movhlps xmm0, xmm0 */ fp.copy_field(xmm(0),0,xmm(0),8,8);
 goto L41372546;
L41372546: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372546u,cpu,fp,flags); /* unpcklps xmm0, xmm5 */ unpack_low(0,5);
 goto L41372549;
L41372549: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372549u,cpu,fp,flags); /* movups xmm5, xmmword ptr [esi + 0x30] */ xmm_load((g(R::Esi)+0x30u),5,16u,false,false);
 goto L4137254D;
L4137254D: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137254Du,cpu,fp,flags); /* shufps xmm2, xmm2, 0 */ shuffle(2,2,0x0u);
 goto L41372551;
L41372551: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372551u,cpu,fp,flags); /* subps xmm0, xmm2 */ numeric(0x41372551u,Op::Subps,0u,2u,Kind::XmmRegister,0u,false,16u);
 goto L41372554;
L41372554: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372554u,cpu,fp,flags); /* shufps xmm5, xmm5, 0 */ shuffle(5,5,0x0u);
 goto L41372558;
L41372558: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372558u,cpu,fp,flags); /* subps xmm4, xmm5 */ numeric(0x41372558u,Op::Subps,4u,5u,Kind::XmmRegister,0u,false,16u);
 goto L4137255B;
L4137255B: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137255Bu,cpu,fp,flags); /* shufps xmm1, xmm1, 0 */ shuffle(1,1,0x0u);
 goto L4137255F;
L4137255F: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137255Fu,cpu,fp,flags); /* subps xmm3, xmm1 */ numeric(0x4137255Fu,Op::Subps,3u,1u,Kind::XmmRegister,0u,false,16u);
 goto L41372562;
L41372562: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372562u,cpu,fp,flags); /* mulps xmm3, xmm3 */ numeric(0x41372562u,Op::Mulps,3u,3u,Kind::XmmRegister,0u,false,16u);
 goto L41372565;
L41372565: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372565u,cpu,fp,flags); /* mulps xmm4, xmm4 */ numeric(0x41372565u,Op::Mulps,4u,4u,Kind::XmmRegister,0u,false,16u);
 goto L41372568;
L41372568: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372568u,cpu,fp,flags); /* mulps xmm0, xmm0 */ numeric(0x41372568u,Op::Mulps,0u,0u,Kind::XmmRegister,0u,false,16u);
 goto L4137256B;
L4137256B: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137256Bu,cpu,fp,flags); /* addps xmm0, xmm4 */ numeric(0x4137256Bu,Op::Addps,0u,4u,Kind::XmmRegister,0u,false,16u);
 goto L4137256E;
L4137256E: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137256Eu,cpu,fp,flags); /* addps xmm0, xmm3 */ numeric(0x4137256Eu,Op::Addps,0u,3u,Kind::XmmRegister,0u,false,16u);
 goto L41372571;
L41372571: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372571u,cpu,fp,flags); /* rsqrtps xmm1, xmm0 */ numeric(0x41372571u,Op::Rsqrtps,1u,0u,Kind::XmmRegister,0u,false,16u);
 goto L41372574;
L41372574: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372574u,cpu,fp,flags); /* movaps xmm2, xmm0 */ fp.copy_field(xmm(2),0,xmm(0),0,16);
 goto L41372577;
L41372577: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372577u,cpu,fp,flags); /* mulps xmm2, xmm1 */ numeric(0x41372577u,Op::Mulps,2u,1u,Kind::XmmRegister,0u,false,16u);
 goto L4137257A;
L4137257A: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137257Au,cpu,fp,flags); /* movaps xmm3, xmmword ptr [0x4206ce60] */ xmm_load((0x4206CE60u),3,16u,false,true);
 goto L41372581;
L41372581: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372581u,cpu,fp,flags); /* mulps xmm3, xmm2 */ numeric(0x41372581u,Op::Mulps,3u,2u,Kind::XmmRegister,0u,false,16u);
 goto L41372584;
L41372584: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372584u,cpu,fp,flags); /* mulps xmm2, xmm1 */ numeric(0x41372584u,Op::Mulps,2u,1u,Kind::XmmRegister,0u,false,16u);
 goto L41372587;
L41372587: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372587u,cpu,fp,flags); /* addps xmm2, xmmword ptr [0x4206ce70] */ numeric(0x41372587u,Op::Addps,2u,0u,Kind::CapturedMemory,(0x4206CE70u),false,16u);
 goto L4137258E;
L4137258E: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137258Eu,cpu,fp,flags); /* mulps xmm2, xmm3 */ numeric(0x4137258Eu,Op::Mulps,2u,3u,Kind::XmmRegister,0u,false,16u);
 goto L41372591;
L41372591: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372591u,cpu,fp,flags); /* andps xmm0, xmmword ptr [0x4205a540] */ bit_memory((0x4205A540u),0,Bits::And,false);
 goto L41372598;
L41372598: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372598u,cpu,fp,flags); /* movaps xmm1, xmmword ptr [0x4206ce80] */ xmm_load((0x4206CE80u),1,16u,false,true);
 goto L4137259F;
L4137259F: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137259Fu,cpu,fp,flags); /* cmpleps xmm1, xmm0 */ numeric(0x4137259Fu,Op::CmpLePs,1u,0u,Kind::XmmRegister,0u,false,16u);
 goto L413725A3;
L413725A3: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725A3u,cpu,fp,flags); /* andps xmm1, xmm2 */ bit_register(1,2,Bits::And);
 goto L413725A6;
L413725A6: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725A6u,cpu,fp,flags); /* pshufd xmm0, xmm1, 0x55 */ shuffle_words(0,1,0x55u);
 goto L413725AB;
L413725AB: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725ABu,cpu,fp,flags); /* divss xmm1, xmm0 */ numeric(0x413725ABu,Op::Divss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413725AF;
L413725AF: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725AFu,cpu,fp,flags); /* ucomiss xmm1, dword ptr [0x4205a554] */ numeric(0x413725AFu,Op::Ucomiss,1u,0u,Kind::CapturedMemory,(0x4205A554u),false,4u);
 goto L413725B6;
L413725B6: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725B6u,cpu,fp,flags); /* ja 0x4137265e */ if(above())goto L4137265E;goto L413725BC;
L413725BC: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725BCu,cpu,fp,flags); /* mulss xmm1, dword ptr [esp + 0x28] */ numeric(0x413725BCu,Op::Mulss,1u,0u,Kind::CapturedMemory,(g(R::Esp)+0x28u),true,4u);
 goto L413725C2;
L413725C2: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725C2u,cpu,fp,flags); /* addss xmm1, dword ptr [esp + 0x24] */ numeric(0x413725C2u,Op::Addss,1u,0u,Kind::CapturedMemory,(g(R::Esp)+0x24u),true,4u);
 goto L413725C8;
L413725C8: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725C8u,cpu,fp,flags); /* mov eax, dword ptr [esi + 8] */ set(R::Eax,load((g(R::Esi)+0x8u),4u,false));
 goto L413725CB;
L413725CB: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725CBu,cpu,fp,flags); /* movss xmm0, dword ptr [eax + 0x110] */ xmm_load((g(R::Eax)+0x110u),0,4u,false,false);
 goto L413725D3;
L413725D3: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725D3u,cpu,fp,flags); /* mulss xmm1, dword ptr [0x4206db50] */ numeric(0x413725D3u,Op::Mulss,1u,0u,Kind::CapturedMemory,(0x4206DB50u),false,4u);
 goto L413725DB;
L413725DB: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725DBu,cpu,fp,flags); /* cvtss2sd xmm0, xmm0 */ numeric(0x413725DBu,Op::Cvtss2sd,0u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413725DF;
L413725DF: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725DFu,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413725E4;
L413725E4: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725E4u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413725E7;
L413725E7: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725E7u,cpu,fp,flags); /* cvtss2sd xmm0, xmm1 */ numeric(0x413725E7u,Op::Cvtss2sd,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413725EB;
L413725EB: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725EBu,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,8u,true,false);
 goto L413725F1;
L413725F1: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725F1u,cpu,fp,flags); /* call 0x42032780 */ invoke();
 goto L413725F6;
L413725F6: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725F6u,cpu,fp,flags); /* fstp dword ptr [esp + 0x10] */ numeric(0x413725F6u,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x10u),true,4);
 goto L413725FA;
L413725FA: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725FAu,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x20] */ xmm_load((g(R::Esi)+0x20u),0,4u,false,false);
 goto L413725FF;
L413725FF: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x413725FFu,cpu,fp,flags); /* mulss xmm0, dword ptr [esp + 0x10] */ numeric(0x413725FFu,Op::Mulss,0u,0u,Kind::CapturedMemory,(g(R::Esp)+0x10u),true,4u);
 goto L41372605;
L41372605: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372605u,cpu,fp,flags); /* movss dword ptr [esi + 0x20], xmm0 */ xmm_store((g(R::Esi)+0x20u),0,4u,false,false);
 goto L4137260A;
L4137260A: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137260Au,cpu,fp,flags); /* jmp 0x41372665 */ goto L41372665;
L4137260C: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137260Cu,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x28] */ xmm_load((g(R::Esi)+0x28u),0,4u,false,false);
 goto L41372611;
L41372611: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372611u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L41372614;
L41372614: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372614u,cpu,fp,flags); /* ucomiss xmm1, xmm0 */ numeric(0x41372614u,Op::Ucomiss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41372617;
L41372617: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372617u,cpu,fp,flags); /* je 0x41372650 */ if(equal())goto L41372650;goto L41372619;
L41372619: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372619u,cpu,fp,flags); /* movss xmm1, dword ptr [eax] */ xmm_load((g(R::Eax)),1,4u,false,false);
 goto L4137261D;
L4137261D: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137261Du,cpu,fp,flags); /* subss xmm1, dword ptr [esi + 0x50] */ numeric(0x4137261Du,Op::Subss,1u,0u,Kind::CapturedMemory,(g(R::Esi)+0x50u),false,4u);
 goto L41372622;
L41372622: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372622u,cpu,fp,flags); /* mulss xmm1, xmm1 */ numeric(0x41372622u,Op::Mulss,1u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41372626;
L41372626: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372626u,cpu,fp,flags); /* movsd xmm2, qword ptr [eax + 4] */ xmm_load((g(R::Eax)+0x4u),2,8u,false,false);
 goto L4137262B;
L4137262B: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137262Bu,cpu,fp,flags); /* movsd xmm3, qword ptr [esi + 0x54] */ xmm_load((g(R::Esi)+0x54u),3,8u,false,false);
 goto L41372630;
L41372630: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372630u,cpu,fp,flags); /* subps xmm2, xmm3 */ numeric(0x41372630u,Op::Subps,2u,3u,Kind::XmmRegister,0u,false,16u);
 goto L41372633;
L41372633: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372633u,cpu,fp,flags); /* mulps xmm2, xmm2 */ numeric(0x41372633u,Op::Mulps,2u,2u,Kind::XmmRegister,0u,false,16u);
 goto L41372636;
L41372636: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372636u,cpu,fp,flags); /* addss xmm1, xmm2 */ numeric(0x41372636u,Op::Addss,1u,2u,Kind::XmmRegister,0u,false,4u);
 goto L4137263A;
L4137263A: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137263Au,cpu,fp,flags); /* shufps xmm2, xmm2, 0x55 */ shuffle(2,2,0x55u);
 goto L4137263E;
L4137263E: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137263Eu,cpu,fp,flags); /* addss xmm2, xmm1 */ numeric(0x4137263Eu,Op::Addss,2u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41372642;
L41372642: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372642u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L41372645;
L41372645: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372645u,cpu,fp,flags); /* sqrtss xmm1, xmm2 */ numeric(0x41372645u,Op::Sqrtss,1u,2u,Kind::XmmRegister,0u,false,4u);
 goto L41372649;
L41372649: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372649u,cpu,fp,flags); /* mov al, 1 */ cpu.reg(R::Eax).write_masked(0xFFu,(0x1u));
 goto L4137264B;
L4137264B: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137264Bu,cpu,fp,flags); /* ucomiss xmm1, xmm0 */ numeric(0x4137264Bu,Op::Ucomiss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L4137264E;
L4137264E: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137264Eu,cpu,fp,flags); /* jae 0x4137266b */ if(!below())goto L4137266B;goto L41372650;
L41372650: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372650u,cpu,fp,flags); /* movss xmm0, dword ptr [0x4205a554] */ xmm_load((0x4205A554u),0,4u,false,false);
 goto L41372658;
L41372658: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372658u,cpu,fp,flags); /* ucomiss xmm0, dword ptr [esi + 0x70] */ numeric(0x41372658u,Op::Ucomiss,0u,0u,Kind::CapturedMemory,(g(R::Esi)+0x70u),false,4u);
 goto L4137265C;
L4137265C: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137265Cu,cpu,fp,flags); /* jne 0x41372669 */ if(!equal())goto L41372669;goto L4137265E;
L4137265E: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137265Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x20], 0xbf800000 */ store((g(R::Esi)+0x20u),0xBF800000u,4u,false);
 goto L41372665;
L41372665: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372665u,cpu,fp,flags); /* mov al, 1 */ cpu.reg(R::Eax).write_masked(0xFFu,(0x1u));
 goto L41372667;
L41372667: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372667u,cpu,fp,flags); /* jmp 0x4137266b */ goto L4137266B;
L41372669: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x41372669u,cpu,fp,flags); /* xor eax, eax */ {const U left=g(R::Eax),right=g(R::Eax),result=left^right;set(R::Eax,result);logical(result,32);}
 goto L4137266B;
L4137266B: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137266Bu,cpu,fp,flags); /* add esp, 0x14 */ {const U left=g(R::Esp),right=0x14u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L4137266E;
L4137266E: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137266Eu,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L4137266F;
L4137266F: FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(0x4137266Fu,cpu,fp,flags); /* ret 0x20 */ cpu.return_from_closed(parent.return_eip,32);return;
 }
};
}
void apply_point_scalar_target_gate_413724b0_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,PointScalarTargetGateSharedNativeComponents& c){TargetGateSource(call,cpu,fp,flags,c).run();}
}
