#include "fc/candidate_vector_rotation_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_native_leaf.hpp"
#include "fc/candidate_property_lookup_native.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#ifndef FC_VECTOR_ROTATION_NATIVE_TRACE
#define FC_VECTOR_ROTATION_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
class RotationSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
 CandidateNativeConditionState& flags;CandidateVectorRotationNativeComponents& c;CandidateVectorRotationNativeOrigins origins;
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U a,U n,bool stack){const auto bytes=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(bytes.size()!=n)unsupported("rotation short integer operand");U value=0;for(U i=0;i<n;++i)value|=U(bytes[i])<<(i*8);return value;}
 void store(U a,U value,U n,bool stack){std::array<std::uint8_t,4> bytes{};for(U i=0;i<n;++i)bytes[i]=static_cast<std::uint8_t>(value>>(i*8));if(stack)cpu.write_stack_bytes(a,{bytes.data(),n});else cpu.storage().write_bytes(a,{bytes.data(),n});}
 void arithmetic(U a,U b,U result,bool addition,U width=32,U borrow=0,U written=All){const U mask=width==32?0xFFFFFFFFu:((U(1)<<width)-1),sign=U(1)<<(width-1);a&=mask;b&=mask;result&=mask;const bool carry=addition?W(a)+b>mask:W(a)<W(b)+borrow;const bool overflow=addition?((~(a^b)&(a^result)&sign)!=0):(((a^b)&(a^result)&sign)!=0);const U value=(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|((result&sign)?SF:0)|((a^b^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0);flags.apply({written,value&written,0});}
 void compare(U a,U b,U width){arithmetic(a,b,a-b,false,width);}
 void logical(U value,U width=32){value&=width==32?0xFFFFFFFFu:((U(1)<<width)-1);const U sign=U(1)<<(width-1);flags.apply({All&~AF,(value==0?ZF:0)|((value&sign)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});}
 void add(R r,U right){const U left=g(r),result=left+right;set(r,result);arithmetic(left,right,result,true);}
 void sub(R r,U right){const U left=g(r),result=left-right;set(r,result);arithmetic(left,right,result,false);}
 void change_one(R r,bool addition){const U left=g(r),result=addition?left+1:left-1;set(r,result);arithmetic(left,1,result,addition,32,0,All&~CF);}
 void shift(R r,U count,bool arithmetic_right){const U before=g(r);const U result=arithmetic_right?std::bit_cast<U>(std::bit_cast<std::int32_t>(before)>>count):before<<count;set(r,result);const U carry=(before>>(arithmetic_right?count-1:32-count))&1;const U bits=carry|(result==0?ZF:0)|((result&0x80000000u)?SF:0)|((std::popcount(result&0xFFu)%2==0)?PF:0);flags.apply({CF|PF|ZF|SF,bits,AF|OF});}
 void rotate(R r,U count,bool left){count&=31;if(!count)return;const U value=g(r),result=left?std::rotl(value,static_cast<int>(count)):std::rotr(value,static_cast<int>(count));set(r,result);flags.apply({CF,left?(result&1u):((result>>31)&1u),OF});}
 bool equal(){return flags.read(ZF)!=0;}bool above(){return flags.read(CF|ZF)==0;}bool below(){return flags.read(CF)!=0;}bool below_equal(){return flags.read(CF|ZF)!=0;}bool sign(){return flags.read(SF)!=0;}bool greater(){const U f=flags.read(ZF|SF|OF);return !(f&ZF)&&bool(f&SF)==bool(f&OF);}bool greater_equal(){const U f=flags.read(SF|OF);return bool(f&SF)==bool(f&OF);}bool less_equal(){const U f=flags.read(ZF|SF|OF);return bool(f&ZF)||bool(f&SF)!=bool(f&OF);}
 static Key xmm(U index){return {Field::XmmRegister,static_cast<std::uint8_t>(index)};}
 static void aligned(U address){if(address&15u)unsupported("rotation legacy packed memory requires16-byte alignment");}
 CandidateNativeFpBytes capture(U address,U count,bool stack){const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);if(bytes.size()!=count)unsupported("rotation short FP operand");CandidateNativeFpBytes out{};out.size=static_cast<std::uint8_t>(count);for(U n=0;n<count;++n)out.bytes[n]=bytes[n];return out;}
 void xmm_load(U address,U destination,U count,bool stack,bool packed){if(packed)aligned(address);const auto low=capture(address,count,stack);std::array<std::uint8_t,16> out{};for(U n=0;n<count;++n)out[n]=low.bytes[n];fp.write_field(xmm(destination),0,out);}
 void xmm_store(U address,U source,U count,bool stack,bool packed){if(packed)aligned(address);const auto value=fp.read_field(xmm(source),0,count);if(stack)cpu.write_stack_bytes(address,{value.bytes.data(),count});else cpu.storage().write_bytes(address,{value.bytes.data(),count});}
 enum class Bits {And,AndNot,Or,Xor};
 void bit_register(U destination,U source,Bits op){if(op==Bits::Xor&&destination==source){std::array<std::uint8_t,16> zero{};fp.write_field(xmm(destination),0,zero);return;}const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);bit_write(destination,left,right,op);}
 void bit_write(U destination,const CandidateNativeFpBytes& left,const CandidateNativeFpBytes& right,Bits op){std::array<std::uint8_t,16> result{};for(U n=0;n<16;++n){const auto a=left.bytes[n],b=right.bytes[n];result[n]=op==Bits::And?std::uint8_t(a&b):op==Bits::AndNot?std::uint8_t(std::uint8_t(~a)&b):op==Bits::Or?std::uint8_t(a|b):std::uint8_t(a^b);}fp.write_field(xmm(destination),0,result);}
 void bit_memory(U address,U destination,Bits op,bool stack){aligned(address);const auto right=capture(address,16,stack),left=fp.read_field(xmm(destination),0,16);bit_write(destination,left,right,op);}
 void shuffle(U destination,U source,U control){const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);std::array<std::uint8_t,16> result{};for(U lane=0;lane<4;++lane){const auto& in=lane<2?left:right;const U selected=(control>>(lane*2))&3u;for(U b=0;b<4;++b)result[lane*4+b]=in.bytes[selected*4+b];}fp.write_field(xmm(destination),0,result);}
 void numeric(U site,Op opcode,U destination,U source,Kind kind,U token=0,bool stack=false,U width=4){CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;request.xmm_destination=static_cast<std::uint8_t>(destination);request.xmm_source=static_cast<std::uint8_t>(source);request.operand_kind=kind;if(kind==Kind::CapturedMemory){request.captured_operand=capture(token,width,stack);request.origin.memory_token=token;}
  if(opcode==Op::Fstp32){constexpr std::array<U,6> sites{0x41574FE3,0x41574FF7,0x4157501B,0x4157503A,0x4157506B,0x4157508A};for(U n=0;n<sites.size();++n)if(site==sites[n])request.origin=origins.result_stores[n];request.origin.evidence_instruction=site;request.origin.memory_token=token;}
  auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();if(opcode==Op::Fstp32&&prepared.writeback()==CandidateNativeFpWriteback::Produced){const auto bytes=prepared.result_bytes();if(stack)cpu.write_stack_bytes(token,{bytes.bytes.data(),bytes.size});else cpu.storage().write_bytes(token,{bytes.bytes.data(),bytes.size});}fp.commit_instruction(prepared,flags);if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("rotation FP exception delivered; native OS continuation unavailable");}
 U fp_low_word(U source){const auto b=fp.read_field(xmm(source),0,4);U out=0;for(U n=0;n<4;++n)out|=U(b.bytes[n])<<(n*8);return out;}
 void unpack_low(U destination,U source){const auto left=fp.read_field(xmm(destination),0,8),right=fp.read_field(xmm(source),0,8);std::array<std::uint8_t,16> out{};for(U lane=0;lane<2;++lane)for(U b=0;b<4;++b){out[lane*8+b]=left.bytes[lane*4+b];out[lane*8+4+b]=right.bytes[lane*4+b];}fp.write_field(xmm(destination),0,out);}
 void primitive(U site,bool sine){const auto call=cpu.begin_call(site,5);CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);if(sine)c.algorithms.sin_420338d0(entry,joint.context().entry_fp);else c.algorithms.cos_42030390(entry,joint.context().entry_fp);joint.complete();}
 void sine(U site){primitive(site,true);}void cosine(U site){primitive(site,false);}
public:
 RotationSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateVectorRotationNativeComponents& components):parent(call),cpu(cpu),fp(fp),flags(flags),c(components),origins(components.origins){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("rotation entry ESP differs from issued CALL");}
 void run(){goto L41574FB0;
L41574FB0: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FB0u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L41574FB1;
L41574FB1: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FB1u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L41574FB2;
L41574FB2: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FB2u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L41574FB3;
L41574FB3: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FB3u,cpu,fp,flags); /* sub esp, 0x64 */ {const U left=g(R::Esp),right=0x64u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L41574FB6;
L41574FB6: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FB6u,cpu,fp,flags); /* mov esi, dword ptr [esp + 0x74] */ set(R::Esi,load((g(R::Esp)+0x74u),4u,true));
 goto L41574FBA;
L41574FBA: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FBAu,cpu,fp,flags); /* mov edi, dword ptr [esp + 0x78] */ set(R::Edi,load((g(R::Esp)+0x78u),4u,true));
 goto L41574FBE;
L41574FBE: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FBEu,cpu,fp,flags); /* mov ebx, dword ptr [esp + 0x7c] */ set(R::Ebx,load((g(R::Esp)+0x7Cu),4u,true));
 goto L41574FC2;
L41574FC2: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FC2u,cpu,fp,flags); /* movss xmm0, dword ptr [ebx + 4] */ xmm_load((g(R::Ebx)+0x4u),0,4u,false,false);
 goto L41574FC7;
L41574FC7: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FC7u,cpu,fp,flags); /* mulss xmm0, dword ptr [0x4206d040] */ numeric(0x41574FC7u,Op::Mulss,0u,0u,Kind::CapturedMemory,(0x4206D040u),false,4u);
 goto L41574FCF;
L41574FCF: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FCFu,cpu,fp,flags); /* cvtss2sd xmm0, xmm0 */ numeric(0x41574FCFu,Op::Cvtss2sd,0u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41574FD3;
L41574FD3: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FD3u,cpu,fp,flags); /* movsd qword ptr [esp + 0xc], xmm0 */ xmm_store((g(R::Esp)+0xCu),0,8u,true,false);
 goto L41574FD9;
L41574FD9: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FD9u,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L41574FDE;
L41574FDE: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FDEu,cpu,fp,flags); /* call 0x420338d0 */ sine(0x41574FDEu);
 goto L41574FE3;
L41574FE3: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FE3u,cpu,fp,flags); /* fstp dword ptr [esp + 0x1c] */ numeric(0x41574FE3u,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x1Cu),true);
 goto L41574FE7;
L41574FE7: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FE7u,cpu,fp,flags); /* movsd xmm0, qword ptr [esp + 0xc] */ xmm_load((g(R::Esp)+0xCu),0,8u,true,false);
 goto L41574FED;
L41574FED: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FEDu,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L41574FF2;
L41574FF2: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FF2u,cpu,fp,flags); /* call 0x42030390 */ cosine(0x41574FF2u);
 goto L41574FF7;
L41574FF7: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FF7u,cpu,fp,flags); /* fstp dword ptr [esp + 0x20] */ numeric(0x41574FF7u,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x20u),true);
 goto L41574FFB;
L41574FFB: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FFBu,cpu,fp,flags); /* movss xmm0, dword ptr [ebx] */ xmm_load((g(R::Ebx)),0,4u,false,false);
 goto L41574FFF;
L41574FFF: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41574FFFu,cpu,fp,flags); /* mulss xmm0, dword ptr [0x4206d040] */ numeric(0x41574FFFu,Op::Mulss,0u,0u,Kind::CapturedMemory,(0x4206D040u),false,4u);
 goto L41575007;
L41575007: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575007u,cpu,fp,flags); /* cvtss2sd xmm0, xmm0 */ numeric(0x41575007u,Op::Cvtss2sd,0u,0u,Kind::XmmRegister,0u,false,4u);
 goto L4157500B;
L4157500B: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157500Bu,cpu,fp,flags); /* movsd qword ptr [esp + 0xc], xmm0 */ xmm_store((g(R::Esp)+0xCu),0,8u,true,false);
 goto L41575011;
L41575011: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575011u,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L41575016;
L41575016: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575016u,cpu,fp,flags); /* call 0x420338d0 */ sine(0x41575016u);
 goto L4157501B;
L4157501B: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157501Bu,cpu,fp,flags); /* fstp dword ptr [esp + 0x2c] */ numeric(0x4157501Bu,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x2Cu),true);
 goto L4157501F;
L4157501F: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157501Fu,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x2c] */ xmm_load((g(R::Esp)+0x2Cu),0,4u,true,false);
 goto L41575025;
L41575025: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575025u,cpu,fp,flags); /* movups xmmword ptr [esp + 0x44], xmm0 */ xmm_store((g(R::Esp)+0x44u),0,16u,true,false);
 goto L4157502A;
L4157502A: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157502Au,cpu,fp,flags); /* movsd xmm0, qword ptr [esp + 0xc] */ xmm_load((g(R::Esp)+0xCu),0,8u,true,false);
 goto L41575030;
L41575030: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575030u,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L41575035;
L41575035: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575035u,cpu,fp,flags); /* call 0x42030390 */ cosine(0x41575035u);
 goto L4157503A;
L4157503A: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157503Au,cpu,fp,flags); /* fstp dword ptr [esp + 0x30] */ numeric(0x4157503Au,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x30u),true);
 goto L4157503E;
L4157503E: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157503Eu,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x30] */ xmm_load((g(R::Esp)+0x30u),0,4u,true,false);
 goto L41575044;
L41575044: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575044u,cpu,fp,flags); /* movss dword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,4u,true,false);
 goto L4157504A;
L4157504A: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157504Au,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206d040] */ xmm_load((0x4206D040u),0,4u,false,false);
 goto L41575052;
L41575052: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575052u,cpu,fp,flags); /* mulss xmm0, dword ptr [ebx + 8] */ numeric(0x41575052u,Op::Mulss,0u,0u,Kind::CapturedMemory,(g(R::Ebx)+0x8u),false,4u);
 goto L41575057;
L41575057: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575057u,cpu,fp,flags); /* cvtss2sd xmm0, xmm0 */ numeric(0x41575057u,Op::Cvtss2sd,0u,0u,Kind::XmmRegister,0u,false,4u);
 goto L4157505B;
L4157505B: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157505Bu,cpu,fp,flags); /* movsd qword ptr [esp + 0xc], xmm0 */ xmm_store((g(R::Esp)+0xCu),0,8u,true,false);
 goto L41575061;
L41575061: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575061u,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L41575066;
L41575066: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575066u,cpu,fp,flags); /* call 0x420338d0 */ sine(0x41575066u);
 goto L4157506B;
L4157506B: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157506Bu,cpu,fp,flags); /* fstp dword ptr [esp + 0x24] */ numeric(0x4157506Bu,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x24u),true);
 goto L4157506F;
L4157506F: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157506Fu,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x24] */ xmm_load((g(R::Esp)+0x24u),0,4u,true,false);
 goto L41575075;
L41575075: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575075u,cpu,fp,flags); /* movups xmmword ptr [esp + 0x34], xmm0 */ xmm_store((g(R::Esp)+0x34u),0,16u,true,false);
 goto L4157507A;
L4157507A: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157507Au,cpu,fp,flags); /* movsd xmm0, qword ptr [esp + 0xc] */ xmm_load((g(R::Esp)+0xCu),0,8u,true,false);
 goto L41575080;
L41575080: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575080u,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L41575085;
L41575085: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575085u,cpu,fp,flags); /* call 0x42030390 */ cosine(0x41575085u);
 goto L4157508A;
L4157508A: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157508Au,cpu,fp,flags); /* fstp dword ptr [esp + 0x28] */ numeric(0x4157508Au,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x28u),true);
 goto L4157508E;
L4157508E: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157508Eu,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x28] */ xmm_load((g(R::Esp)+0x28u),0,4u,true,false);
 goto L41575094;
L41575094: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575094u,cpu,fp,flags); /* movss xmm4, dword ptr [edi + 4] */ xmm_load((g(R::Edi)+0x4u),4,4u,false,false);
 goto L41575099;
L41575099: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575099u,cpu,fp,flags); /* movups xmmword ptr [esp + 0x54], xmm4 */ xmm_store((g(R::Esp)+0x54u),4,16u,true,false);
 goto L4157509E;
L4157509E: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157509Eu,cpu,fp,flags); /* movups xmm7, xmmword ptr [esp + 0x34] */ xmm_load((g(R::Esp)+0x34u),7,16u,true,false);
 goto L415750A3;
L415750A3: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750A3u,cpu,fp,flags); /* mulss xmm4, xmm7 */ numeric(0x415750A3u,Op::Mulss,4u,7u,Kind::XmmRegister,0u,false,4u);
 goto L415750A7;
L415750A7: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750A7u,cpu,fp,flags); /* movss xmm3, dword ptr [edi + 8] */ xmm_load((g(R::Edi)+0x8u),3,4u,false,false);
 goto L415750AC;
L415750AC: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750ACu,cpu,fp,flags); /* movups xmmword ptr [esp + 0xc], xmm3 */ xmm_store((g(R::Esp)+0xCu),3,16u,true,false);
 goto L415750B1;
L415750B1: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750B1u,cpu,fp,flags); /* mulss xmm3, xmm0 */ numeric(0x415750B1u,Op::Mulss,3u,0u,Kind::XmmRegister,0u,false,4u);
 goto L415750B5;
L415750B5: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750B5u,cpu,fp,flags); /* addss xmm3, xmm4 */ numeric(0x415750B5u,Op::Addss,3u,4u,Kind::XmmRegister,0u,false,4u);
 goto L415750B9;
L415750B9: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750B9u,cpu,fp,flags); /* movss xmm4, dword ptr [edi] */ xmm_load((g(R::Edi)),4,4u,false,false);
 goto L415750BD;
L415750BD: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750BDu,cpu,fp,flags); /* movaps xmm5, xmm4 */ fp.copy_field(xmm(5),0,xmm(4),0,16);
 goto L415750C0;
L415750C0: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750C0u,cpu,fp,flags); /* movups xmm1, xmmword ptr [esp + 0x44] */ xmm_load((g(R::Esp)+0x44u),1,16u,true,false);
 goto L415750C5;
L415750C5: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750C5u,cpu,fp,flags); /* mulss xmm5, xmm1 */ numeric(0x415750C5u,Op::Mulss,5u,1u,Kind::XmmRegister,0u,false,4u);
 goto L415750C9;
L415750C9: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750C9u,cpu,fp,flags); /* movss xmm2, dword ptr [esp + 8] */ xmm_load((g(R::Esp)+0x8u),2,4u,true,false);
 goto L415750CF;
L415750CF: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750CFu,cpu,fp,flags); /* mulss xmm3, xmm2 */ numeric(0x415750CFu,Op::Mulss,3u,2u,Kind::XmmRegister,0u,false,4u);
 goto L415750D3;
L415750D3: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750D3u,cpu,fp,flags); /* subss xmm3, xmm5 */ numeric(0x415750D3u,Op::Subss,3u,5u,Kind::XmmRegister,0u,false,4u);
 goto L415750D7;
L415750D7: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750D7u,cpu,fp,flags); /* mulss xmm4, xmm2 */ numeric(0x415750D7u,Op::Mulss,4u,2u,Kind::XmmRegister,0u,false,4u);
 goto L415750DB;
L415750DB: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750DBu,cpu,fp,flags); /* movss xmm6, dword ptr [esp + 0x20] */ xmm_load((g(R::Esp)+0x20u),6,4u,true,false);
 goto L415750E1;
L415750E1: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750E1u,cpu,fp,flags); /* movss xmm5, dword ptr [esp + 0x1c] */ xmm_load((g(R::Esp)+0x1Cu),5,4u,true,false);
 goto L415750E7;
L415750E7: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750E7u,cpu,fp,flags); /* unpcklps xmm5, xmm6 */ unpack_low(5,6);
 goto L415750EA;
L415750EA: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750EAu,cpu,fp,flags); /* shufps xmm0, xmm0, 0 */ shuffle(0,0,0x0u);
 goto L415750EE;
L415750EE: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750EEu,cpu,fp,flags); /* mulps xmm0, xmm5 */ numeric(0x415750EEu,Op::Mulps,0u,5u,Kind::XmmRegister,0u,false,16u);
 goto L415750F1;
L415750F1: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750F1u,cpu,fp,flags); /* movaps xmm2, xmm7 */ fp.copy_field(xmm(2),0,xmm(7),0,16);
 goto L415750F4;
L415750F4: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750F4u,cpu,fp,flags); /* shufps xmm2, xmm7, 0 */ shuffle(2,7,0x0u);
 goto L415750F8;
L415750F8: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750F8u,cpu,fp,flags); /* shufps xmm5, xmm5, 0xe1 */ shuffle(5,5,0xE1u);
 goto L415750FC;
L415750FC: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750FCu,cpu,fp,flags); /* mulps xmm2, xmm5 */ numeric(0x415750FCu,Op::Mulps,2u,5u,Kind::XmmRegister,0u,false,16u);
 goto L415750FF;
L415750FF: FC_VECTOR_ROTATION_NATIVE_TRACE(0x415750FFu,cpu,fp,flags); /* shufps xmm1, xmm1, 0 */ shuffle(1,1,0x0u);
 goto L41575103;
L41575103: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575103u,cpu,fp,flags); /* movaps xmm7, xmm2 */ fp.copy_field(xmm(7),0,xmm(2),0,16);
 goto L41575106;
L41575106: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575106u,cpu,fp,flags); /* mulps xmm7, xmm1 */ numeric(0x41575106u,Op::Mulps,7u,1u,Kind::XmmRegister,0u,false,16u);
 goto L41575109;
L41575109: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575109u,cpu,fp,flags); /* movaps xmm6, xmm7 */ fp.copy_field(xmm(6),0,xmm(7),0,16);
 goto L4157510C;
L4157510C: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157510Cu,cpu,fp,flags); /* subps xmm6, xmm0 */ numeric(0x4157510Cu,Op::Subps,6u,0u,Kind::XmmRegister,0u,false,16u);
 goto L4157510F;
L4157510F: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157510Fu,cpu,fp,flags); /* addps xmm7, xmm0 */ numeric(0x4157510Fu,Op::Addps,7u,0u,Kind::XmmRegister,0u,false,16u);
 goto L41575112;
L41575112: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575112u,cpu,fp,flags); /* shufps xmm7, xmm6, 1 */ shuffle(7,6,0x1u);
 goto L41575116;
L41575116: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575116u,cpu,fp,flags); /* shufps xmm7, xmm6, 0xe2 */ shuffle(7,6,0xE2u);
 goto L4157511A;
L4157511A: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157511Au,cpu,fp,flags); /* shufps xmm0, xmm0, 0xe1 */ shuffle(0,0,0xE1u);
 goto L4157511E;
L4157511E: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157511Eu,cpu,fp,flags); /* mulps xmm0, xmm1 */ numeric(0x4157511Eu,Op::Mulps,0u,1u,Kind::XmmRegister,0u,false,16u);
 goto L41575121;
L41575121: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575121u,cpu,fp,flags); /* shufps xmm2, xmm2, 0xe1 */ shuffle(2,2,0xE1u);
 goto L41575125;
L41575125: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575125u,cpu,fp,flags); /* movaps xmm6, xmm0 */ fp.copy_field(xmm(6),0,xmm(0),0,16);
 goto L41575128;
L41575128: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575128u,cpu,fp,flags); /* addps xmm6, xmm2 */ numeric(0x41575128u,Op::Addps,6u,2u,Kind::XmmRegister,0u,false,16u);
 goto L4157512B;
L4157512B: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157512Bu,cpu,fp,flags); /* subps xmm0, xmm2 */ numeric(0x4157512Bu,Op::Subps,0u,2u,Kind::XmmRegister,0u,false,16u);
 goto L4157512E;
L4157512E: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157512Eu,cpu,fp,flags); /* shufps xmm0, xmm6, 1 */ shuffle(0,6,0x1u);
 goto L41575132;
L41575132: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575132u,cpu,fp,flags); /* shufps xmm0, xmm6, 0xe2 */ shuffle(0,6,0xE2u);
 goto L41575136;
L41575136: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575136u,cpu,fp,flags); /* unpcklps xmm4, xmm4 */ unpack_low(4,4);
 goto L41575139;
L41575139: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575139u,cpu,fp,flags); /* mulps xmm4, xmm5 */ numeric(0x41575139u,Op::Mulps,4u,5u,Kind::XmmRegister,0u,false,16u);
 goto L4157513C;
L4157513C: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157513Cu,cpu,fp,flags); /* movups xmm1, xmmword ptr [esp + 0x54] */ xmm_load((g(R::Esp)+0x54u),1,16u,true,false);
 goto L41575141;
L41575141: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575141u,cpu,fp,flags); /* unpcklps xmm1, xmm1 */ unpack_low(1,1);
 goto L41575144;
L41575144: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575144u,cpu,fp,flags); /* mulps xmm1, xmm7 */ numeric(0x41575144u,Op::Mulps,1u,7u,Kind::XmmRegister,0u,false,16u);
 goto L41575147;
L41575147: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575147u,cpu,fp,flags); /* addps xmm1, xmm4 */ numeric(0x41575147u,Op::Addps,1u,4u,Kind::XmmRegister,0u,false,16u);
 goto L4157514A;
L4157514A: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157514Au,cpu,fp,flags); /* movups xmm2, xmmword ptr [esp + 0xc] */ xmm_load((g(R::Esp)+0xCu),2,16u,true,false);
 goto L4157514F;
L4157514F: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157514Fu,cpu,fp,flags); /* unpcklps xmm2, xmm2 */ unpack_low(2,2);
 goto L41575152;
L41575152: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575152u,cpu,fp,flags); /* mulps xmm2, xmm0 */ numeric(0x41575152u,Op::Mulps,2u,0u,Kind::XmmRegister,0u,false,16u);
 goto L41575155;
L41575155: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575155u,cpu,fp,flags); /* addps xmm2, xmm1 */ numeric(0x41575155u,Op::Addps,2u,1u,Kind::XmmRegister,0u,false,16u);
 goto L41575158;
L41575158: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575158u,cpu,fp,flags); /* movlps qword ptr [esi], xmm2 */ xmm_store((g(R::Esi)),2,8u,false,false);
 goto L4157515B;
L4157515B: FC_VECTOR_ROTATION_NATIVE_TRACE(0x4157515Bu,cpu,fp,flags); /* movss dword ptr [esi + 8], xmm3 */ xmm_store((g(R::Esi)+0x8u),3,4u,false,false);
 goto L41575160;
L41575160: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575160u,cpu,fp,flags); /* mov eax, esi */ cpu.reg(R::Eax)=cpu.reg(R::Esi);
 goto L41575162;
L41575162: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575162u,cpu,fp,flags); /* add esp, 0x64 */ {const U left=g(R::Esp),right=0x64u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41575165;
L41575165: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575165u,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L41575166;
L41575166: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575166u,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
 goto L41575167;
L41575167: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575167u,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());
 goto L41575168;
L41575168: FC_VECTOR_ROTATION_NATIVE_TRACE(0x41575168u,cpu,fp,flags); /* ret  */ cpu.return_from_closed(parent.return_eip,0);return;
 }
};
}
void rotate_candidate_vector_41574fb0_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateVectorRotationNativeComponents& components){RotationSource(call,cpu,fp,flags,components).run();}
}
