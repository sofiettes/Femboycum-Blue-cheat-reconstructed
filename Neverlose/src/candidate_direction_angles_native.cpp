#include "fc/candidate_direction_angles_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_native_leaf.hpp"
#include "fc/candidate_property_lookup_native.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#ifndef FC_DIRECTION_ANGLES_NATIVE_TRACE
#define FC_DIRECTION_ANGLES_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
class DirectionSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
 CandidateNativeConditionState& flags;CandidateDirectionAnglesNativeComponents& c;CandidateDirectionAnglesNativeOrigins origins;
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U a,U n,bool stack){const auto bytes=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(bytes.size()!=n)unsupported("direction short integer operand");U value=0;for(U i=0;i<n;++i)value|=U(bytes[i])<<(i*8);return value;}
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
 static void aligned(U address){if(address&15u)unsupported("direction legacy packed memory requires16-byte alignment");}
 CandidateNativeFpBytes capture(U address,U count,bool stack){const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);if(bytes.size()!=count)unsupported("direction short FP operand");CandidateNativeFpBytes out{};out.size=static_cast<std::uint8_t>(count);for(U n=0;n<count;++n)out.bytes[n]=bytes[n];return out;}
 void xmm_load(U address,U destination,U count,bool stack,bool packed){if(packed)aligned(address);const auto low=capture(address,count,stack);std::array<std::uint8_t,16> out{};for(U n=0;n<count;++n)out[n]=low.bytes[n];fp.write_field(xmm(destination),0,out);}
 void xmm_store(U address,U source,U count,bool stack,bool packed){if(packed)aligned(address);const auto value=fp.read_field(xmm(source),0,count);if(stack)cpu.write_stack_bytes(address,{value.bytes.data(),count});else cpu.storage().write_bytes(address,{value.bytes.data(),count});}
 enum class Bits {And,AndNot,Or,Xor};
 void bit_register(U destination,U source,Bits op){if(op==Bits::Xor&&destination==source){std::array<std::uint8_t,16> zero{};fp.write_field(xmm(destination),0,zero);return;}const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);bit_write(destination,left,right,op);}
 void bit_write(U destination,const CandidateNativeFpBytes& left,const CandidateNativeFpBytes& right,Bits op){std::array<std::uint8_t,16> result{};for(U n=0;n<16;++n){const auto a=left.bytes[n],b=right.bytes[n];result[n]=op==Bits::And?std::uint8_t(a&b):op==Bits::AndNot?std::uint8_t(std::uint8_t(~a)&b):op==Bits::Or?std::uint8_t(a|b):std::uint8_t(a^b);}fp.write_field(xmm(destination),0,result);}
 void bit_memory(U address,U destination,Bits op,bool stack){aligned(address);const auto right=capture(address,16,stack),left=fp.read_field(xmm(destination),0,16);bit_write(destination,left,right,op);}
 void shuffle(U destination,U source,U control){const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);std::array<std::uint8_t,16> result{};for(U lane=0;lane<4;++lane){const auto& in=lane<2?left:right;const U selected=(control>>(lane*2))&3u;for(U b=0;b<4;++b)result[lane*4+b]=in.bytes[selected*4+b];}fp.write_field(xmm(destination),0,result);}
 void numeric(U site,Op opcode,U destination,U source,Kind kind,U token=0,bool stack=false,U width=4){CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;request.xmm_destination=static_cast<std::uint8_t>(destination);request.xmm_source=static_cast<std::uint8_t>(source);request.operand_kind=kind;if(kind==Kind::CapturedMemory){request.captured_operand=capture(token,width,stack);request.origin.memory_token=token;}
  if(opcode==Op::Fstp32){constexpr std::array<U,2> sites{0x415751DB,0x41575256};for(U n=0;n<sites.size();++n)if(site==sites[n])request.origin=origins.result_stores[n];request.origin.evidence_instruction=site;request.origin.memory_token=token;}
  auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();if(opcode==Op::Fstp32&&prepared.writeback()==CandidateNativeFpWriteback::Produced){const auto bytes=prepared.result_bytes();if(stack)cpu.write_stack_bytes(token,{bytes.bytes.data(),bytes.size});else cpu.storage().write_bytes(token,{bytes.bytes.data(),bytes.size});}fp.commit_instruction(prepared,flags);if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("direction FP exception delivered; native OS continuation unavailable");}
 U fp_low_word(U source){const auto b=fp.read_field(xmm(source),0,4);U out=0;for(U n=0;n<4;++n)out|=U(b.bytes[n])<<(n*8);return out;}
 void unpack_low(U destination,U source){const auto left=fp.read_field(xmm(destination),0,8),right=fp.read_field(xmm(source),0,8);std::array<std::uint8_t,16> out{};for(U lane=0;lane<2;++lane)for(U b=0;b<4;++b){out[lane*8+b]=left.bytes[lane*4+b];out[lane*8+4+b]=right.bytes[lane*4+b];}fp.write_field(xmm(destination),0,out);}
 void atan2(U site){const auto call=cpu.begin_call(site,5);CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);c.algorithms.atan2_4202f7d0(entry,joint.context().entry_fp);joint.complete();}
public:
 DirectionSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateDirectionAnglesNativeComponents& components):parent(call),cpu(cpu),fp(fp),flags(flags),c(components),origins(components.origins){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("direction entry ESP differs from issued CALL");}
 void run(){goto L41575170;
L41575170: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575170u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L41575171;
L41575171: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575171u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L41575172;
L41575172: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575172u,cpu,fp,flags); /* sub esp, 0x38 */ {const U left=g(R::Esp),right=0x38u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L41575175;
L41575175: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575175u,cpu,fp,flags); /* mov esi, dword ptr [esp + 0x48] */ set(R::Esi,load((g(R::Esp)+0x48u),4u,true));
 goto L41575179;
L41575179: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575179u,cpu,fp,flags); /* mov edi, dword ptr [esp + 0x44] */ set(R::Edi,load((g(R::Esp)+0x44u),4u,true));
 goto L4157517D;
L4157517D: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157517Du,cpu,fp,flags); /* movsd xmm4, qword ptr [edi] */ xmm_load((g(R::Edi)),4,8u,false,false);
 goto L41575181;
L41575181: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575181u,cpu,fp,flags); /* movaps xmm0, xmm4 */ fp.copy_field(xmm(0),0,xmm(4),0,16);
 goto L41575184;
L41575184: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575184u,cpu,fp,flags); /* shufps xmm0, xmm4, 0x55 */ shuffle(0,4,0x55u);
 goto L41575188;
L41575188: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575188u,cpu,fp,flags); /* xorps xmm3, xmm3 */ bit_register(3,3,Bits::Xor);
 goto L4157518B;
L4157518B: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157518Bu,cpu,fp,flags); /* movaps xmm1, xmm4 */ fp.copy_field(xmm(1),0,xmm(4),0,16);
 goto L4157518E;
L4157518E: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157518Eu,cpu,fp,flags); /* cmpeqps xmm1, xmm3 */ numeric(0x4157518Eu,Op::CmpEqPs,1u,3u,Kind::XmmRegister,0u,false,16u);
 goto L41575192;
L41575192: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575192u,cpu,fp,flags); /* movaps xmm2, xmm0 */ fp.copy_field(xmm(2),0,xmm(0),0,16);
 goto L41575195;
L41575195: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575195u,cpu,fp,flags); /* cmpeqps xmm2, xmm3 */ numeric(0x41575195u,Op::CmpEqPs,2u,3u,Kind::XmmRegister,0u,false,16u);
 goto L41575199;
L41575199: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575199u,cpu,fp,flags); /* andps xmm2, xmm1 */ bit_register(2,1,Bits::And);
 goto L4157519C;
L4157519C: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157519Cu,cpu,fp,flags); /* movd eax, xmm2 */ set(R::Eax,fp_low_word(2));
 goto L415751A0;
L415751A0: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751A0u,cpu,fp,flags); /* test al, 1 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=0x1u;logical(left&right,8);}
 goto L415751A2;
L415751A2: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751A2u,cpu,fp,flags); /* je 0x415751bb */ if(equal())goto L415751BB;goto L415751A4;
L415751A4: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751A4u,cpu,fp,flags); /* xor eax, eax */ {const U result=0u;set(R::Eax,result);logical(result,32);}
 goto L415751A6;
L415751A6: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751A6u,cpu,fp,flags); /* ucomiss xmm3, dword ptr [edi + 8] */ numeric(0x415751A6u,Op::Ucomiss,3u,0u,Kind::CapturedMemory,(g(R::Edi)+0x8u),false,4u);
 goto L415751AA;
L415751AA: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751AAu,cpu,fp,flags); /* setb al */ cpu.reg(R::Eax).write_masked(0xFFu,(below()?1u:0u));
 goto L415751AD;
L415751AD: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751ADu,cpu,fp,flags); /* movss xmm0, dword ptr [eax*4 + 0x4209fd28] */ xmm_load((g(R::Eax)*0x4u+0x4209FD28u),0,4u,false,false);
 goto L415751B6;
L415751B6: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751B6u,cpu,fp,flags); /* jmp 0x41575276 */ goto L41575276;
L415751BB: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751BBu,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L415751BE;
L415751BE: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751BEu,cpu,fp,flags); /* cvtss2sd xmm1, xmm4 */ numeric(0x415751BEu,Op::Cvtss2sd,1u,4u,Kind::XmmRegister,0u,false,4u);
 goto L415751C2;
L415751C2: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751C2u,cpu,fp,flags); /* cvtss2sd xmm0, xmm0 */ numeric(0x415751C2u,Op::Cvtss2sd,0u,0u,Kind::XmmRegister,0u,false,4u);
 goto L415751C6;
L415751C6: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751C6u,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm1 */ xmm_store((g(R::Esp)+0x8u),1,8u,true,false);
 goto L415751CC;
L415751CC: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751CCu,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L415751D1;
L415751D1: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751D1u,cpu,fp,flags); /* movups xmmword ptr [esp + 0x28], xmm4 */ xmm_store((g(R::Esp)+0x28u),4,16u,true,false);
 goto L415751D6;
L415751D6: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751D6u,cpu,fp,flags); /* call 0x4202f7d0 */ atan2(0x415751D6u);
 goto L415751DB;
L415751DB: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751DBu,cpu,fp,flags); /* fstp dword ptr [esp + 0x14] */ numeric(0x415751DBu,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x14u),true);
 goto L415751DF;
L415751DF: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751DFu,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x14] */ xmm_load((g(R::Esp)+0x14u),0,4u,true,false);
 goto L415751E5;
L415751E5: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751E5u,cpu,fp,flags); /* mulss xmm0, dword ptr [0x4206cee0] */ numeric(0x415751E5u,Op::Mulss,0u,0u,Kind::CapturedMemory,(0x4206CEE0u),false,4u);
 goto L415751ED;
L415751ED: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751EDu,cpu,fp,flags); /* movss xmm1, dword ptr [0x4206cdd8] */ xmm_load((0x4206CDD8u),1,4u,false,false);
 goto L415751F5;
L415751F5: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751F5u,cpu,fp,flags); /* addss xmm1, xmm0 */ numeric(0x415751F5u,Op::Addss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L415751F9;
L415751F9: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751F9u,cpu,fp,flags); /* movaps xmm2, xmm0 */ fp.copy_field(xmm(2),0,xmm(0),0,16);
 goto L415751FC;
L415751FC: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x415751FCu,cpu,fp,flags); /* cmpltss xmm2, dword ptr [0x4205a5c4] */ numeric(0x415751FCu,Op::CmpLtSs,2u,0u,Kind::CapturedMemory,(0x4205A5C4u),false,4u);
 goto L41575205;
L41575205: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575205u,cpu,fp,flags); /* andps xmm1, xmm2 */ bit_register(1,2,Bits::And);
 goto L41575208;
L41575208: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575208u,cpu,fp,flags); /* andnps xmm2, xmm0 */ bit_register(2,0,Bits::AndNot);
 goto L4157520B;
L4157520B: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157520Bu,cpu,fp,flags); /* orps xmm2, xmm1 */ bit_register(2,1,Bits::Or);
 goto L4157520E;
L4157520E: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157520Eu,cpu,fp,flags); /* movups xmmword ptr [esp + 0x18], xmm2 */ xmm_store((g(R::Esp)+0x18u),2,16u,true,false);
 goto L41575213;
L41575213: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575213u,cpu,fp,flags); /* movups xmm1, xmmword ptr [esp + 0x28] */ xmm_load((g(R::Esp)+0x28u),1,16u,true,false);
 goto L41575218;
L41575218: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575218u,cpu,fp,flags); /* mulps xmm1, xmm1 */ numeric(0x41575218u,Op::Mulps,1u,1u,Kind::XmmRegister,0u,false,16u);
 goto L4157521B;
L4157521B: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157521Bu,cpu,fp,flags); /* movaps xmm0, xmm1 */ fp.copy_field(xmm(0),0,xmm(1),0,16);
 goto L4157521E;
L4157521E: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157521Eu,cpu,fp,flags); /* shufps xmm0, xmm1, 0x55 */ shuffle(0,1,0x55u);
 goto L41575222;
L41575222: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575222u,cpu,fp,flags); /* addss xmm0, xmm1 */ numeric(0x41575222u,Op::Addss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41575226;
L41575226: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575226u,cpu,fp,flags); /* sqrtss xmm0, xmm0 */ numeric(0x41575226u,Op::Sqrtss,0u,0u,Kind::XmmRegister,0u,false,4u);
 goto L4157522A;
L4157522A: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157522Au,cpu,fp,flags); /* movss xmm1, dword ptr [edi + 8] */ xmm_load((g(R::Edi)+0x8u),1,4u,false,false);
 goto L4157522F;
L4157522F: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157522Fu,cpu,fp,flags); /* xorps xmm1, xmmword ptr [0x4205a560] */ bit_memory((0x4205A560u),1,Bits::Xor,false);
 goto L41575236;
L41575236: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575236u,cpu,fp,flags); /* cvtss2sd xmm0, xmm0 */ numeric(0x41575236u,Op::Cvtss2sd,0u,0u,Kind::XmmRegister,0u,false,4u);
 goto L4157523A;
L4157523A: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157523Au,cpu,fp,flags); /* cvtss2sd xmm1, xmm1 */ numeric(0x4157523Au,Op::Cvtss2sd,1u,1u,Kind::XmmRegister,0u,false,4u);
 goto L4157523E;
L4157523E: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157523Eu,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,8u,true,false);
 goto L41575244;
L41575244: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575244u,cpu,fp,flags); /* movsd qword ptr [esp], xmm1 */ xmm_store((g(R::Esp)),1,8u,true,false);
 goto L41575249;
L41575249: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575249u,cpu,fp,flags); /* call 0x4202f7d0 */ atan2(0x41575249u);
 goto L4157524E;
L4157524E: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157524Eu,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206cee0] */ xmm_load((0x4206CEE0u),0,4u,false,false);
 goto L41575256;
L41575256: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575256u,cpu,fp,flags); /* fstp dword ptr [esp + 0x10] */ numeric(0x41575256u,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x10u),true);
 goto L4157525A;
L4157525A: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157525Au,cpu,fp,flags); /* mulss xmm0, dword ptr [esp + 0x10] */ numeric(0x4157525Au,Op::Mulss,0u,0u,Kind::CapturedMemory,(g(R::Esp)+0x10u),true,4u);
 goto L41575260;
L41575260: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575260u,cpu,fp,flags); /* ucomiss xmm0, dword ptr [0x4205a5c4] */ numeric(0x41575260u,Op::Ucomiss,0u,0u,Kind::CapturedMemory,(0x4205A5C4u),false,4u);
 goto L41575267;
L41575267: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575267u,cpu,fp,flags); /* jae 0x41575271 */ if(!below())goto L41575271;goto L41575269;
L41575269: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575269u,cpu,fp,flags); /* addss xmm0, dword ptr [0x4206cdd8] */ numeric(0x41575269u,Op::Addss,0u,0u,Kind::CapturedMemory,(0x4206CDD8u),false,4u);
 goto L41575271;
L41575271: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575271u,cpu,fp,flags); /* movups xmm3, xmmword ptr [esp + 0x18] */ xmm_load((g(R::Esp)+0x18u),3,16u,true,false);
 goto L41575276;
L41575276: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575276u,cpu,fp,flags); /* movss dword ptr [esi], xmm0 */ xmm_store((g(R::Esi)),0,4u,false,false);
 goto L4157527A;
L4157527A: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157527Au,cpu,fp,flags); /* movss dword ptr [esi + 4], xmm3 */ xmm_store((g(R::Esi)+0x4u),3,4u,false,false);
 goto L4157527F;
L4157527F: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157527Fu,cpu,fp,flags); /* mov dword ptr [esi + 8], 0 */ store((g(R::Esi)+0x8u),0x0u,4u,false);
 goto L41575286;
L41575286: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575286u,cpu,fp,flags); /* add esp, 0x38 */ {const U left=g(R::Esp),right=0x38u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41575289;
L41575289: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x41575289u,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L4157528A;
L4157528A: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157528Au,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
 goto L4157528B;
L4157528B: FC_DIRECTION_ANGLES_NATIVE_TRACE(0x4157528Bu,cpu,fp,flags); /* ret  */ cpu.return_from_closed(parent.return_eip,0);return;
 }
};
}
void candidate_direction_angles_41575170_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateDirectionAnglesNativeComponents& components){DirectionSource(call,cpu,fp,flags,components).run();}
}
