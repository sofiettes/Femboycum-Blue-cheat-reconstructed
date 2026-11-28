#include "fc/candidate_history_generator_shared_native.hpp"
#include "fc/candidate_history_growth_shared_native.hpp"
#include "fc/native_fmod_shared_native.hpp"
#include "fc/candidate_native_leaf.hpp"
#include <array>
#include <bit>
#include <limits>
#ifndef FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE
#define FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
enum class Algorithm {Grow,Fill,Movement,Fmod};
// Capture the four selected lanes before the single destination write. Unused
// source bytes remain lazy, including when both register operands alias.
void generator_shuffle_lanes(CandidateNativeFpState& fp,U destination,U source,U control){
 std::array<std::uint8_t,16> result{};
 for(U lane=0;lane<4;++lane){const U selected=(control>>(lane*2))&3u;const auto bytes=fp.read_field({Field::XmmRegister,std::uint8_t(lane<2?destination:source)},selected*4,4);for(U n=0;n<4;++n)result[lane*4+n]=bytes.bytes[n];}
 fp.write_field({Field::XmmRegister,std::uint8_t(destination)},0,result);
}
class HistoryGeneratorSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
 CandidateNativeConditionState& flags;CandidateHistoryGeneratorSharedNativeComponents& c;
 CandidateHistoryGrowthSharedNativeComponents* growth;
 NativeFmodSharedNativeComponents* fmod;
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U a,U n,bool stack){const auto bytes=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(bytes.size()!=n)unsupported("history generator short integer operand");U value=0;for(U i=0;i<n;++i)value|=U(bytes[i])<<(i*8);return value;}
 void store(U a,U value,U n,bool stack){std::array<std::uint8_t,4> bytes{};for(U i=0;i<n;++i)bytes[i]=static_cast<std::uint8_t>(value>>(i*8));if(stack)cpu.write_stack_bytes(a,{bytes.data(),n});else cpu.storage().write_bytes(a,{bytes.data(),n});}
 void arithmetic(U a,U b,U result,bool addition,U width=32,U borrow=0,U written=All){const U mask=width==32?0xFFFFFFFFu:((U(1)<<width)-1),sign=U(1)<<(width-1);a&=mask;b&=mask;result&=mask;const bool carry=addition?W(a)+b>mask:W(a)<W(b)+borrow;const bool overflow=addition?((~(a^b)&(a^result)&sign)!=0):(((a^b)&(a^result)&sign)!=0);const U value=(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|((result&sign)?SF:0)|((a^b^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0);flags.apply({written,value&written,0});}
 void compare(U a,U b,U width){arithmetic(a,b,a-b,false,width);}
 void logical(U value,U width=32){value&=width==32?0xFFFFFFFFu:((U(1)<<width)-1);const U sign=U(1)<<(width-1);flags.apply({All&~AF,(value==0?ZF:0)|((value&sign)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});}
 void change_one(R r,bool addition){const U left=g(r),result=addition?left+1:left-1;set(r,result);arithmetic(left,1,result,addition,32,0,All&~CF);}
 void shift_flags(U before,U result,U count,bool left,bool arithmetic){const U carry=(before>>(left?32-count:count-1))&1u,overflow=left?(bool(result&0x80000000u)!=bool(carry)?OF:0):arithmetic?0:(before>>31?OF:0);flags.apply({CF|PF|ZF|SF|(count==1?OF:0),carry|(result==0?ZF:0)|((result&0x80000000u)?SF:0)|((std::popcount(result&0xFFu)%2==0)?PF:0)|(count==1?overflow:0),AF|(count==1?0:OF)});}
 void rotate(R r,U count,bool left){count&=31;if(!count)return;const U value=g(r),result=left?std::rotl(value,static_cast<int>(count)):std::rotr(value,static_cast<int>(count));set(r,result);flags.apply({count==1?CF|OF:CF,(left?(result&1u):((result>>31)&1u))|(count==1?((left?((result>>31)^(result&1u)):((result>>31)^((result>>30)&1u)))<<11):0),count==1?0:OF});}
 void shift_right(R r,U count){count&=31;if(!count)return;const U a=g(r),v=std::bit_cast<U>(std::bit_cast<std::int32_t>(a)>>count);set(r,v);flags.apply({CF|PF|ZF|SF|(count==1?OF:0),((a>>(count-1))&1)|(v==0?ZF:0)|((v&0x80000000)?SF:0)|((std::popcount(v&0xFFu)%2==0)?PF:0),AF|(count==1?0:OF)});}
 void multiply(R r,U a,U b){const auto product=std::int64_t(std::bit_cast<std::int32_t>(a))*std::int64_t(std::bit_cast<std::int32_t>(b));set(r,U(product));const bool overflow=product<-0x80000000ll||product>0x7FFFFFFFll;flags.apply({CF|OF,overflow?CF|OF:0,PF|AF|ZF|SF});}
 void divide(U raw_divisor){const auto divisor=std::bit_cast<std::int32_t>(raw_divisor);const auto dividend=std::bit_cast<std::int64_t>((W(g(R::Edx))<<32)|g(R::Eax));if(divisor==0||(dividend==std::numeric_limits<std::int64_t>::min()&&divisor==-1))unsupported("history generator IDIV fault");const auto quotient=dividend/divisor;if(quotient<-0x80000000ll||quotient>0x7FFFFFFFll)unsupported("history generator IDIV quotient overflow");const auto remainder=dividend%divisor;set(R::Eax,U(quotient));set(R::Edx,U(remainder));flags.apply({0,0,All});}
 bool equal(){return flags.read(ZF)!=0;}bool above(){return flags.read(CF|ZF)==0;}bool below(){return flags.read(CF)!=0;}bool below_equal(){return flags.read(CF|ZF)!=0;}bool sign(){return flags.read(SF)!=0;}bool greater(){const U f=flags.read(ZF|SF|OF);return !(f&ZF)&&bool(f&SF)==bool(f&OF);}bool greater_equal(){const U f=flags.read(SF|OF);return bool(f&SF)==bool(f&OF);}bool less_equal(){const U f=flags.read(ZF|SF|OF);return bool(f&ZF)||bool(f&SF)!=bool(f&OF);}
 static Key xmm(U index){return {Field::XmmRegister,static_cast<std::uint8_t>(index)};}
 static void aligned(U address){if(address&15u)unsupported("history generator legacy packed memory requires16-byte alignment");}
 CandidateNativeFpBytes capture(U address,U count,bool stack){const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);if(bytes.size()!=count)unsupported("history generator short FP operand");CandidateNativeFpBytes out{};out.size=static_cast<std::uint8_t>(count);for(U n=0;n<count;++n)out.bytes[n]=bytes[n];return out;}
 void xmm_load(U address,U destination,U count,bool stack,bool packed){if(packed)aligned(address);const auto low=capture(address,count,stack);std::array<std::uint8_t,16> out{};for(U n=0;n<count;++n)out[n]=low.bytes[n];fp.write_field(xmm(destination),0,out);}
 void xmm_store(U address,U source,U count,bool stack,bool packed){if(packed)aligned(address);const auto value=fp.read_field(xmm(source),0,count);if(stack)cpu.write_stack_bytes(address,{value.bytes.data(),count});else cpu.storage().write_bytes(address,{value.bytes.data(),count});}
 enum class Bits {And,AndNot,Or,Xor};
 void bit_register(U destination,U source,Bits op){if(op==Bits::Xor&&destination==source){std::array<std::uint8_t,16> zero{};fp.write_field(xmm(destination),0,zero);return;}const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);bit_write(destination,left,right,op);}
 void bit_write(U destination,const CandidateNativeFpBytes& left,const CandidateNativeFpBytes& right,Bits op){std::array<std::uint8_t,16> result{};for(U n=0;n<16;++n){const auto a=left.bytes[n],b=right.bytes[n];result[n]=op==Bits::And?std::uint8_t(a&b):op==Bits::AndNot?std::uint8_t(std::uint8_t(~a)&b):op==Bits::Or?std::uint8_t(a|b):std::uint8_t(a^b);}fp.write_field(xmm(destination),0,result);}
 void bit_memory(U address,U destination,Bits op,bool stack){aligned(address);const auto right=capture(address,16,stack),left=fp.read_field(xmm(destination),0,16);bit_write(destination,left,right,op);}
 void shuffle(U destination,U source,U control){generator_shuffle_lanes(fp,destination,source,control);}
 void numeric(U site,Op opcode,U destination,U source,Kind kind,U token=0,bool stack=false,U width=4){
  CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;request.xmm_destination=static_cast<std::uint8_t>(destination);request.xmm_source=static_cast<std::uint8_t>(source);request.operand_kind=kind;
  if(kind==Kind::CapturedMemory){if(width==16)aligned(token);request.captured_operand=capture(token,width,stack);request.origin.memory_token=token;}
  if(opcode==Op::Fstp32){request.origin=c.origins.result_stores[site==0x41343488?0:1];request.origin.evidence_instruction=site;request.origin.memory_token=token;}
  auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();if(opcode==Op::Fstp32&&prepared.writeback()==CandidateNativeFpWriteback::Produced){const auto result=prepared.result_bytes();cpu.write_stack_bytes(token,{result.bytes.data(),result.size});}fp.commit_instruction(prepared,flags);
  if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("history generator FP exception delivered; native OS continuation unavailable");
 }
 void unpack_low(U destination,U source){const auto left=fp.read_field(xmm(destination),0,8),right=fp.read_field(xmm(source),0,8);std::array<std::uint8_t,16> out{};for(U lane=0;lane<2;++lane)for(U b=0;b<4;++b){out[lane*8+b]=left.bytes[lane*4+b];out[lane*8+4+b]=right.bytes[lane*4+b];}fp.write_field(xmm(destination),0,out);}
 void invoke(Algorithm a,U site){const auto call=cpu.begin_call(site,5);if(a==Algorithm::Grow&&growth){grow_candidate_history_4134e3e0_with_abi_ordinary(call,cpu,fp,flags,*growth);return;}if(a==Algorithm::Fmod&&fmod){evaluate_native_fmod_42031040_with_abi_ordinary(call,cpu,fp,flags,*fmod);return;}CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);const auto& before=joint.context().entry_fp;switch(a){case Algorithm::Grow:c.effects.grow_history_4134e3e0(entry,before);break;case Algorithm::Fill:c.effects.fill_4200cf20(entry,before);break;case Algorithm::Movement:c.effects.movement_4146b2e0(entry,before);break;case Algorithm::Fmod:c.effects.fmod_42031040(entry,before);break;}joint.complete();}
 void classify(U site){const auto child=cpu.begin_call(site,5);candidate_context_float_classification_with_abi_ordinary(child,cpu,flags);}
public:
 HistoryGeneratorSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistoryGeneratorSharedNativeComponents& c,CandidateHistoryGrowthSharedNativeComponents* growth=nullptr,NativeFmodSharedNativeComponents* fmod=nullptr):parent(call),cpu(cpu),fp(fp),flags(flags),c(c),growth(growth),fmod(fmod){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("history generator entry ESP differs from issued CALL");}
 void run(){goto L41343200;
L41343200: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343200u,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L41343201;
L41343201: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343201u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L41343202;
L41343202: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343202u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L41343203;
L41343203: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343203u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L41343204;
L41343204: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343204u,cpu,fp,flags); /* sub esp, 0x6c */ {const U left=g(R::Esp),right=0x6Cu,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L41343207;
L41343207: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343207u,cpu,fp,flags); /* mov esi, ecx */ cpu.reg(R::Esi)=cpu.reg(R::Ecx);
 goto L41343209;
L41343209: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343209u,cpu,fp,flags); /* mov edi, dword ptr [esp + 0x80] */ set(R::Edi,load((g(R::Esp)+0x80u),4u,true));
 goto L41343210;
L41343210: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343210u,cpu,fp,flags); /* mov eax, dword ptr [ecx + 0x25c] */ set(R::Eax,load((g(R::Ecx)+0x25Cu),4u,false));
 goto L41343216;
L41343216: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343216u,cpu,fp,flags); /* mov ebx, dword ptr [ecx + 0x260] */ set(R::Ebx,load((g(R::Ecx)+0x260u),4u,false));
 goto L4134321C;
L4134321C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134321Cu,cpu,fp,flags); /* mov ebp, ebx */ cpu.reg(R::Ebp)=cpu.reg(R::Ebx);
 goto L4134321E;
L4134321E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134321Eu,cpu,fp,flags); /* sub ebp, eax */ {const U left=g(R::Ebp),right=g(R::Eax),result=left-right;set(R::Ebp,result);arithmetic(left,right,result,false,32);}
 goto L41343220;
L41343220: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343220u,cpu,fp,flags); /* mov ecx, ebp */ cpu.reg(R::Ecx)=cpu.reg(R::Ebp);
 goto L41343222;
L41343222: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343222u,cpu,fp,flags); /* sar ecx, 3 */ {constexpr U count=0x3u&31u;if constexpr(count!=0){const U before=g(R::Ecx),result=std::bit_cast<U>(std::bit_cast<std::int32_t>(before)>>count);set(R::Ecx,result);shift_flags(before,result,count,false,true);}}
 goto L41343225;
L41343225: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343225u,cpu,fp,flags); /* imul edx, ecx, 0xb6db6db7 */ multiply(R::Edx,g(R::Ecx),0xB6DB6DB7u);
 goto L4134322B;
L4134322B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134322Bu,cpu,fp,flags); /* mov ecx, dword ptr [0x4223dc24] */ set(R::Ecx,load((0x4223DC24u),4u,false));
 goto L41343231;
L41343231: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343231u,cpu,fp,flags); /* lea ecx, [ecx + ecx*4] */ set(R::Ecx,(g(R::Ecx)+g(R::Ecx)*0x4u));
 goto L41343234;
L41343234: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343234u,cpu,fp,flags); /* cmp ecx, edi */ {const U left=g(R::Ecx),right=g(R::Edi);compare(left,right,32);}
 goto L41343236;
L41343236: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343236u,cpu,fp,flags); /* cmovl edi, ecx */ {const U source=g(R::Ecx);if(!greater_equal()){set(R::Edi,source);}}
 goto L41343239;
L41343239: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343239u,cpu,fp,flags); /* cmp edi, edx */ {const U left=g(R::Edi),right=g(R::Edx);compare(left,right,32);}
 goto L4134323B;
L4134323B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134323Bu,cpu,fp,flags); /* jle 0x4134394b */ if(less_equal())goto L4134394B;goto L41343241;
L41343241: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343241u,cpu,fp,flags); /* lea ecx, [ebx - 0x38] */ set(R::Ecx,(g(R::Ebx)+0xFFFFFFC8u));
 goto L41343244;
L41343244: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343244u,cpu,fp,flags); /* mov dword ptr [esp + 0x18], edx */ store((g(R::Esp)+0x18u),g(R::Edx),4u,true);
 goto L41343248;
L41343248: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343248u,cpu,fp,flags); /* lea edx, [esi + 0x224] */ set(R::Edx,(g(R::Esi)+0x224u));
 goto L4134324E;
L4134324E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134324Eu,cpu,fp,flags); /* cmp ebx, eax */ {const U left=g(R::Ebx),right=g(R::Eax);compare(left,right,32);}
 goto L41343250;
L41343250: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343250u,cpu,fp,flags); /* cmovne edx, ecx */ {const U source=g(R::Ecx);if(!equal()){set(R::Edx,source);}}
 goto L41343253;
L41343253: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343253u,cpu,fp,flags); /* lea ecx, [esi + 0x25c] */ set(R::Ecx,(g(R::Esi)+0x25Cu));
 goto L41343259;
L41343259: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343259u,cpu,fp,flags); /* mov dword ptr [esp + 0x1c], ecx */ store((g(R::Esp)+0x1Cu),g(R::Ecx),4u,true);
 goto L4134325D;
L4134325D: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134325Du,cpu,fp,flags); /* movss xmm7, dword ptr [edx + 0x1c] */ xmm_load((g(R::Edx)+0x1Cu),7,4u,false,false);
 goto L41343262;
L41343262: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343262u,cpu,fp,flags); /* mov edx, dword ptr [esp + 0x18] */ set(R::Edx,load((g(R::Esp)+0x18u),4u,true));
 goto L41343266;
L41343266: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343266u,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L41343268;
L41343268: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343268u,cpu,fp,flags); /* sub edi, edx */ {const U left=g(R::Edi),right=g(R::Edx),result=left-right;set(R::Edi,result);arithmetic(left,right,result,false,32);}
 goto L4134326A;
L4134326A: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134326Au,cpu,fp,flags); /* mov dword ptr [esp + 0x10], ecx */ store((g(R::Esp)+0x10u),g(R::Ecx),4u,true);
 goto L4134326E;
L4134326E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134326Eu,cpu,fp,flags); /* jae 0x4134327d */ if(!below())goto L4134327D;goto L41343270;
L41343270: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343270u,cpu,fp,flags); /* imul ecx, ecx, 0x38 */ multiply(R::Ecx,g(R::Ecx),0x38u);
 goto L41343273;
L41343273: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343273u,cpu,fp,flags); /* add eax, ecx */ {const U left=g(R::Eax),right=g(R::Ecx),result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41343275;
L41343275: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343275u,cpu,fp,flags); /* mov dword ptr [esi + 0x260], eax */ store((g(R::Esi)+0x260u),g(R::Eax),4u,false);
 goto L4134327B;
L4134327B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134327Bu,cpu,fp,flags); /* jmp 0x413432e4 */ goto L413432E4;
L4134327D: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134327Du,cpu,fp,flags); /* jbe 0x413432e4 */ if(below_equal())goto L413432E4;goto L4134327F;
L4134327F: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134327Fu,cpu,fp,flags); /* movups xmmword ptr [esp + 0x30], xmm7 */ xmm_store((g(R::Esp)+0x30u),7,16u,true,false);
 goto L41343284;
L41343284: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343284u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x264] */ set(R::Ecx,load((g(R::Esi)+0x264u),4u,false));
 goto L4134328A;
L4134328A: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134328Au,cpu,fp,flags); /* sub ecx, eax */ {const U left=g(R::Ecx),right=g(R::Eax),result=left-right;set(R::Ecx,result);arithmetic(left,right,result,false,32);}
 goto L4134328C;
L4134328C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134328Cu,cpu,fp,flags); /* sar ecx, 3 */ {constexpr U count=0x3u&31u;if constexpr(count!=0){const U before=g(R::Ecx),result=std::bit_cast<U>(std::bit_cast<std::int32_t>(before)>>count);set(R::Ecx,result);shift_flags(before,result,count,false,true);}}
 goto L4134328F;
L4134328F: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134328Fu,cpu,fp,flags); /* imul eax, ecx, 0xb6db6db7 */ multiply(R::Eax,g(R::Ecx),0xB6DB6DB7u);
 goto L41343295;
L41343295: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343295u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x10] */ set(R::Ecx,load((g(R::Esp)+0x10u),4u,true));
 goto L41343299;
L41343299: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343299u,cpu,fp,flags); /* cmp eax, ecx */ {const U left=g(R::Eax),right=g(R::Ecx);compare(left,right,32);}
 goto L4134329B;
L4134329B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134329Bu,cpu,fp,flags); /* jae 0x413432b6 */ if(!below())goto L413432B6;goto L4134329D;
L4134329D: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134329Du,cpu,fp,flags); /* lea eax, [esp + 0x24] */ set(R::Eax,(g(R::Esp)+0x24u));
 goto L413432A1;
L413432A1: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432A1u,cpu,fp,flags); /* mov dword ptr [esp + 4], eax */ store((g(R::Esp)+0x4u),g(R::Eax),4u,true);
 goto L413432A5;
L413432A5: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432A5u,cpu,fp,flags); /* mov dword ptr [esp], ecx */ store((g(R::Esp)),g(R::Ecx),4u,true);
 goto L413432A8;
L413432A8: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432A8u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x1c] */ set(R::Ecx,load((g(R::Esp)+0x1Cu),4u,true));
 goto L413432AC;
L413432AC: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432ACu,cpu,fp,flags); /* call 0x4134e3e0 */ invoke(Algorithm::Grow,0x413432ACu);
 goto L413432B1;
L413432B1: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432B1u,cpu,fp,flags); /* sub esp, 8 */ {const U left=g(R::Esp),right=0x8u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413432B4;
L413432B4: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432B4u,cpu,fp,flags); /* jmp 0x413432db */ goto L413432DB;
L413432B6: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432B6u,cpu,fp,flags); /* imul eax, edi, 0x38 */ multiply(R::Eax,g(R::Edi),0x38u);
 goto L413432B9;
L413432B9: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432B9u,cpu,fp,flags); /* mov dword ptr [esp + 0x14], eax */ store((g(R::Esp)+0x14u),g(R::Eax),4u,true);
 goto L413432BD;
L413432BD: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432BDu,cpu,fp,flags); /* mov dword ptr [esp], ebx */ store((g(R::Esp)),g(R::Ebx),4u,true);
 goto L413432C0;
L413432C0: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432C0u,cpu,fp,flags); /* mov dword ptr [esp + 8], eax */ store((g(R::Esp)+0x8u),g(R::Eax),4u,true);
 goto L413432C4;
L413432C4: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432C4u,cpu,fp,flags); /* mov dword ptr [esp + 4], 0 */ store((g(R::Esp)+0x4u),0x0u,4u,true);
 goto L413432CC;
L413432CC: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432CCu,cpu,fp,flags); /* call 0x4200cf20 */ invoke(Algorithm::Fill,0x413432CCu);
 goto L413432D1;
L413432D1: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432D1u,cpu,fp,flags); /* add ebx, dword ptr [esp + 0x14] */ {const U left=g(R::Ebx),right=load((g(R::Esp)+0x14u),4u,true),result=left+right;set(R::Ebx,result);arithmetic(left,right,result,true,32);}
 goto L413432D5;
L413432D5: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432D5u,cpu,fp,flags); /* mov dword ptr [esi + 0x260], ebx */ store((g(R::Esi)+0x260u),g(R::Ebx),4u,false);
 goto L413432DB;
L413432DB: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432DBu,cpu,fp,flags); /* movups xmm7, xmmword ptr [esp + 0x30] */ xmm_load((g(R::Esp)+0x30u),7,16u,true,false);
 goto L413432E0;
L413432E0: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432E0u,cpu,fp,flags); /* mov edx, dword ptr [esp + 0x18] */ set(R::Edx,load((g(R::Esp)+0x18u),4u,true));
 goto L413432E4;
L413432E4: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432E4u,cpu,fp,flags); /* cmp byte ptr [esi + 0x94], 0 */ {const U left=load((g(R::Esi)+0x94u),1u,false),right=0x0u;compare(left,right,8);}
 goto L413432EB;
L413432EB: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432EBu,cpu,fp,flags); /* je 0x413434ed */ if(equal())goto L413434ED;goto L413432F1;
L413432F1: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432F1u,cpu,fp,flags); /* movzx eax, word ptr [esi + 0x224] */ set(R::Eax,load((g(R::Esi)+0x224u),2u,false));
 goto L413432F8;
L413432F8: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432F8u,cpu,fp,flags); /* movups xmm1, xmmword ptr [esi + 0x228] */ xmm_load((g(R::Esi)+0x228u),1,16u,false,false);
 goto L413432FF;
L413432FF: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413432FFu,cpu,fp,flags); /* movsd xmm2, qword ptr [esi + 0x238] */ xmm_load((g(R::Esi)+0x238u),2,8u,false,false);
 goto L41343307;
L41343307: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343307u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x248] */ set(R::Ecx,load((g(R::Esi)+0x248u),4u,false));
 goto L4134330D;
L4134330D: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134330Du,cpu,fp,flags); /* mov dword ptr [esp + 0x10], ecx */ store((g(R::Esp)+0x10u),g(R::Ecx),4u,true);
 goto L41343311;
L41343311: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343311u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x244] */ set(R::Ecx,load((g(R::Esi)+0x244u),4u,false));
 goto L41343317;
L41343317: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343317u,cpu,fp,flags); /* mov dword ptr [esp + 0x18], ecx */ store((g(R::Esp)+0x18u),g(R::Ecx),4u,true);
 goto L4134331B;
L4134331B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134331Bu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x258] */ set(R::Ecx,load((g(R::Esi)+0x258u),4u,false));
 goto L41343321;
L41343321: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343321u,cpu,fp,flags); /* mov dword ptr [esp + 0x2c], ecx */ store((g(R::Esp)+0x2Cu),g(R::Ecx),4u,true);
 goto L41343325;
L41343325: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343325u,cpu,fp,flags); /* movsd xmm0, qword ptr [esi + 0x250] */ xmm_load((g(R::Esi)+0x250u),0,8u,false,false);
 goto L4134332D;
L4134332D: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134332Du,cpu,fp,flags); /* movsd qword ptr [esp + 0x24], xmm0 */ xmm_store((g(R::Esp)+0x24u),0,8u,true,false);
 goto L41343333;
L41343333: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343333u,cpu,fp,flags); /* movzx ecx, al */ set(R::Ecx,(cpu.reg(R::Eax).read_masked(0xFFu)));
 goto L41343336;
L41343336: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343336u,cpu,fp,flags); /* add ebp, 0x2c */ {const U left=g(R::Ebp),right=0x2Cu,result=left+right;set(R::Ebp,result);arithmetic(left,right,result,true,32);}
 goto L41343339;
L41343339: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343339u,cpu,fp,flags); /* movzx ebx, cx */ set(R::Ebx,(cpu.reg(R::Ecx).read_masked(0xFFFFu)));
 goto L4134333C;
L4134333C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134333Cu,cpu,fp,flags); /* movups xmmword ptr [esp + 0x5c], xmm1 */ xmm_store((g(R::Esp)+0x5Cu),1,16u,true,false);
 goto L41343341;
L41343341: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343341u,cpu,fp,flags); /* movups xmmword ptr [esp + 0x4c], xmm2 */ xmm_store((g(R::Esp)+0x4Cu),2,16u,true,false);
 goto L41343346;
L41343346: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343346u,cpu,fp,flags); /* jmp 0x413433b4 */ goto L413433B4;
L41343348: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343348u,cpu,fp,flags); /* mov eax, ecx */ cpu.reg(R::Eax)=cpu.reg(R::Ecx);
 goto L4134334A;
L4134334A: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134334Au,cpu,fp,flags); /* cdq  */ set(R::Edx,(g(R::Eax)&0x80000000u)?0xFFFFFFFFu:0u);
 goto L4134334B;
L4134334B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134334Bu,cpu,fp,flags); /* idiv dword ptr [esi + 0x7c] */ divide(load((g(R::Esi)+0x7Cu),4u,false));
 goto L4134334E;
L4134334E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134334Eu,cpu,fp,flags); /* movss xmm0, dword ptr [esi + edx*4 + 0x3c] */ xmm_load((g(R::Esi)+g(R::Edx)*0x4u+0x3Cu),0,4u,false,false);
 goto L41343354;
L41343354: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343354u,cpu,fp,flags); /* movss dword ptr [esi + 0x88], xmm0 */ xmm_store((g(R::Esi)+0x88u),0,4u,false,false);
 goto L4134335C;
L4134335C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134335Cu,cpu,fp,flags); /* mov ah, 1 */ cpu.reg(R::Eax).write_masked(0xFF00u,(0x1u)<<8);
 goto L4134335E;
L4134335E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134335Eu,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x1c] */ set(R::Ecx,load((g(R::Esp)+0x1Cu),4u,true));
 goto L41343362;
L41343362: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343362u,cpu,fp,flags); /* mov ecx, dword ptr [ecx] */ set(R::Ecx,load((g(R::Ecx)),4u,false));
 goto L41343364;
L41343364: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343364u,cpu,fp,flags); /* movzx edx, ah */ set(R::Edx,(cpu.reg(R::Eax).read_masked(0xFF00u)>>8));
 goto L41343367;
L41343367: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343367u,cpu,fp,flags); /* shl edx, 8 */ {constexpr U count=0x8u&31u;if constexpr(count!=0){const U before=g(R::Edx),result=before<<count;set(R::Edx,result);shift_flags(before,result,count,true,false);}}
 goto L4134336A;
L4134336A: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134336Au,cpu,fp,flags); /* or edx, ebx */ {const U result=(g(R::Edx))|(g(R::Ebx));set(R::Edx,result);logical(result,32);}
 goto L4134336C;
L4134336C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134336Cu,cpu,fp,flags); /* mov word ptr [ecx + ebp - 0x2c], dx */ store((g(R::Ecx)+g(R::Ebp)+0xFFFFFFD4u),(cpu.reg(R::Edx).read_masked(0xFFFFu)),2u,false);
 goto L41343371;
L41343371: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343371u,cpu,fp,flags); /* movups xmmword ptr [ecx + ebp - 0x28], xmm1 */ xmm_store((g(R::Ecx)+g(R::Ebp)+0xFFFFFFD8u),1,16u,false,false);
 goto L41343376;
L41343376: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343376u,cpu,fp,flags); /* movlps qword ptr [ecx + ebp - 0x18], xmm2 */ xmm_store((g(R::Ecx)+g(R::Ebp)+0xFFFFFFE8u),2,8u,false,false);
 goto L4134337B;
L4134337B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134337Bu,cpu,fp,flags); /* movss dword ptr [ecx + ebp - 0x10], xmm7 */ xmm_store((g(R::Ecx)+g(R::Ebp)+0xFFFFFFF0u),7,4u,false,false);
 goto L41343381;
L41343381: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343381u,cpu,fp,flags); /* mov edx, dword ptr [esp + 0x10] */ set(R::Edx,load((g(R::Esp)+0x10u),4u,true));
 goto L41343385;
L41343385: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343385u,cpu,fp,flags); /* mov dword ptr [ecx + ebp - 8], edx */ store((g(R::Ecx)+g(R::Ebp)+0xFFFFFFF8u),g(R::Edx),4u,false);
 goto L41343389;
L41343389: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343389u,cpu,fp,flags); /* mov edx, dword ptr [esp + 0x18] */ set(R::Edx,load((g(R::Esp)+0x18u),4u,true));
 goto L4134338D;
L4134338D: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134338Du,cpu,fp,flags); /* mov dword ptr [ecx + ebp - 0xc], edx */ store((g(R::Ecx)+g(R::Ebp)+0xFFFFFFF4u),g(R::Edx),4u,false);
 goto L41343391;
L41343391: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343391u,cpu,fp,flags); /* movss dword ptr [ecx + ebp - 4], xmm3 */ xmm_store((g(R::Ecx)+g(R::Ebp)+0xFFFFFFFCu),3,4u,false,false);
 goto L41343397;
L41343397: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343397u,cpu,fp,flags); /* movsd xmm0, qword ptr [esp + 0x24] */ xmm_load((g(R::Esp)+0x24u),0,8u,true,false);
 goto L4134339D;
L4134339D: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134339Du,cpu,fp,flags); /* movsd qword ptr [ecx + ebp], xmm0 */ xmm_store((g(R::Ecx)+g(R::Ebp)),0,8u,false,false);
 goto L413433A2;
L413433A2: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433A2u,cpu,fp,flags); /* mov edx, dword ptr [esp + 0x2c] */ set(R::Edx,load((g(R::Esp)+0x2Cu),4u,true));
 goto L413433A6;
L413433A6: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433A6u,cpu,fp,flags); /* mov dword ptr [ecx + ebp + 8], edx */ store((g(R::Ecx)+g(R::Ebp)+0x8u),g(R::Edx),4u,false);
 goto L413433AA;
L413433AA: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433AAu,cpu,fp,flags); /* add ebp, 0x38 */ {const U left=g(R::Ebp),right=0x38u,result=left+right;set(R::Ebp,result);arithmetic(left,right,result,true,32);}
 goto L413433AD;
L413433AD: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433ADu,cpu,fp,flags); /* dec edi */ change_one(R::Edi,false);
 goto L413433AE;
L413433AE: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433AEu,cpu,fp,flags); /* je 0x4134394b */ if(equal())goto L4134394B;goto L413433B4;
L413433B4: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433B4u,cpu,fp,flags); /* mov ecx, dword ptr [0x4223ca04] */ set(R::Ecx,load((0x4223CA04u),4u,false));
 goto L413433BA;
L413433BA: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433BAu,cpu,fp,flags); /* addss xmm7, dword ptr [ecx + 0x20] */ numeric(0x413433BAu,Op::Addss,7u,0u,Kind::CapturedMemory,(g(R::Ecx)+0x20u),false,4u);
 goto L413433BF;
L413433BF: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433BFu,cpu,fp,flags); /* movss xmm3, dword ptr [esi + 0x88] */ xmm_load((g(R::Esi)+0x88u),3,4u,false,false);
 goto L413433C7;
L413433C7: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433C7u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x34] */ set(R::Ecx,load((g(R::Esi)+0x34u),4u,false));
 goto L413433CA;
L413433CA: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433CAu,cpu,fp,flags); /* inc ecx */ change_one(R::Ecx,true);
 goto L413433CB;
L413433CB: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433CBu,cpu,fp,flags); /* mov dword ptr [esi + 0x34], ecx */ store((g(R::Esi)+0x34u),g(R::Ecx),4u,false);
 goto L413433CE;
L413433CE: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433CEu,cpu,fp,flags); /* cmp ecx, dword ptr [esi + 0x38] */ {const U left=g(R::Ecx),right=load((g(R::Esi)+0x38u),4u,false);compare(left,right,32);}
 goto L413433D1;
L413433D1: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433D1u,cpu,fp,flags); /* jl 0x4134335e */ if(!greater_equal())goto L4134335E;goto L413433D3;
L413433D3: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433D3u,cpu,fp,flags); /* mov dword ptr [esi + 0x34], 0 */ store((g(R::Esi)+0x34u),0x0u,4u,false);
 goto L413433DA;
L413433DA: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433DAu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x30] */ set(R::Eax,load((g(R::Esi)+0x30u),4u,false));
 goto L413433DD;
L413433DD: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433DDu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x80] */ set(R::Ecx,load((g(R::Esi)+0x80u),4u,false));
 goto L413433E3;
L413433E3: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433E3u,cpu,fp,flags); /* inc eax */ change_one(R::Eax,true);
 goto L413433E4;
L413433E4: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433E4u,cpu,fp,flags); /* mov dword ptr [esi + 0x30], eax */ store((g(R::Esi)+0x30u),g(R::Eax),4u,false);
 goto L413433E7;
L413433E7: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433E7u,cpu,fp,flags); /* cdq  */ set(R::Edx,(g(R::Eax)&0x80000000u)?0xFFFFFFFFu:0u);
 goto L413433E8;
L413433E8: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433E8u,cpu,fp,flags); /* idiv dword ptr [esi + 0x2c] */ divide(load((g(R::Esi)+0x2Cu),4u,false));
 goto L413433EB;
L413433EB: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433EBu,cpu,fp,flags); /* mov eax, dword ptr [esi + edx*4] */ set(R::Eax,load((g(R::Esi)+g(R::Edx)*0x4u),4u,false));
 goto L413433EE;
L413433EE: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433EEu,cpu,fp,flags); /* mov dword ptr [esi + 0x38], eax */ store((g(R::Esi)+0x38u),g(R::Eax),4u,false);
 goto L413433F1;
L413433F1: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433F1u,cpu,fp,flags); /* inc ecx */ change_one(R::Ecx,true);
 goto L413433F2;
L413433F2: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433F2u,cpu,fp,flags); /* mov dword ptr [esi + 0x80], ecx */ store((g(R::Esi)+0x80u),g(R::Ecx),4u,false);
 goto L413433F8;
L413433F8: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433F8u,cpu,fp,flags); /* cmp byte ptr [esi + 0x84], 0 */ {const U left=load((g(R::Esi)+0x84u),1u,false),right=0x0u;compare(left,right,8);}
 goto L413433FF;
L413433FF: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413433FFu,cpu,fp,flags); /* je 0x41343348 */ if(equal())goto L41343348;goto L41343405;
L41343405: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343405u,cpu,fp,flags); /* movss dword ptr [esp + 0x40], xmm3 */ xmm_store((g(R::Esp)+0x40u),3,4u,true,false);
 goto L4134340B;
L4134340B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134340Bu,cpu,fp,flags); /* movups xmmword ptr [esp + 0x30], xmm7 */ xmm_store((g(R::Esp)+0x30u),7,16u,true,false);
 goto L41343410;
L41343410: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343410u,cpu,fp,flags); /* mov eax, ecx */ cpu.reg(R::Eax)=cpu.reg(R::Ecx);
 goto L41343412;
L41343412: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343412u,cpu,fp,flags); /* cdq  */ set(R::Edx,(g(R::Eax)&0x80000000u)?0xFFFFFFFFu:0u);
 goto L41343413;
L41343413: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343413u,cpu,fp,flags); /* idiv dword ptr [esi + 0x7c] */ divide(load((g(R::Esi)+0x7Cu),4u,false));
 goto L41343416;
L41343416: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343416u,cpu,fp,flags); /* movss xmm0, dword ptr [esi + edx*4 + 0x3c] */ xmm_load((g(R::Esi)+g(R::Edx)*0x4u+0x3Cu),0,4u,false,false);
 goto L4134341C;
L4134341C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134341Cu,cpu,fp,flags); /* addss xmm0, dword ptr [esi + 0x24c] */ numeric(0x4134341Cu,Op::Addss,0u,0u,Kind::CapturedMemory,(g(R::Esi)+0x24Cu),false,4u);
 goto L41343424;
L41343424: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343424u,cpu,fp,flags); /* movss dword ptr [esp + 0x14], xmm0 */ xmm_store((g(R::Esp)+0x14u),0,4u,true,false);
 goto L4134342A;
L4134342A: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134342Au,cpu,fp,flags); /* movss dword ptr [esp + 0x20], xmm0 */ xmm_store((g(R::Esp)+0x20u),0,4u,true,false);
 goto L41343430;
L41343430: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343430u,cpu,fp,flags); /* lea eax, [esp + 0x20] */ set(R::Eax,(g(R::Esp)+0x20u));
 goto L41343434;
L41343434: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343434u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L41343437;
L41343437: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343437u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x41343437u);
 goto L4134343C;
L4134343C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134343Cu,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x14] */ xmm_load((g(R::Esp)+0x14u),0,4u,true,false);
 goto L41343442;
L41343442: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343442u,cpu,fp,flags); /* cmp ax, 2 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x2u;compare(left,right,16);}
 goto L41343446;
L41343446: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343446u,cpu,fp,flags); /* je 0x41343466 */ if(equal())goto L41343466;goto L41343448;
L41343448: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343448u,cpu,fp,flags); /* movss dword ptr [esp + 0x20], xmm0 */ xmm_store((g(R::Esp)+0x20u),0,4u,true,false);
 goto L4134344E;
L4134344E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134344Eu,cpu,fp,flags); /* lea eax, [esp + 0x20] */ set(R::Eax,(g(R::Esp)+0x20u));
 goto L41343452;
L41343452: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343452u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L41343455;
L41343455: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343455u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x41343455u);
 goto L4134345A;
L4134345A: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134345Au,cpu,fp,flags); /* movss xmm1, dword ptr [esp + 0x14] */ xmm_load((g(R::Esp)+0x14u),1,4u,true,false);
 goto L41343460;
L41343460: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343460u,cpu,fp,flags); /* cmp ax, 1 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x1u;compare(left,right,16);}
 goto L41343464;
L41343464: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343464u,cpu,fp,flags); /* jne 0x41343469 */ if(!equal())goto L41343469;goto L41343466;
L41343466: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343466u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L41343469;
L41343469: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343469u,cpu,fp,flags); /* movsd xmm0, qword ptr [0x4206cdc8] */ xmm_load((0x4206CDC8u),0,8u,false,false);
 goto L41343471;
L41343471: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343471u,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,8u,true,false);
 goto L41343477;
L41343477: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343477u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L4134347A;
L4134347A: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134347Au,cpu,fp,flags); /* cvtss2sd xmm0, xmm1 */ numeric(0x4134347Au,Op::Cvtss2sd,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L4134347E;
L4134347E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134347Eu,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L41343483;
L41343483: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343483u,cpu,fp,flags); /* call 0x42031040 */ invoke(Algorithm::Fmod,0x41343483u);
 goto L41343488;
L41343488: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343488u,cpu,fp,flags); /* fstp dword ptr [esp + 0x48] */ numeric(0x41343488u,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x48u),true);
 goto L4134348C;
L4134348C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134348Cu,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x48] */ xmm_load((g(R::Esp)+0x48u),0,4u,true,false);
 goto L41343492;
L41343492: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343492u,cpu,fp,flags); /* movaps xmm1, xmm0 */ fp.copy_field(xmm(1),0,xmm(0),0,16);
 goto L41343495;
L41343495: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343495u,cpu,fp,flags); /* addss xmm1, dword ptr [0x4206cdd0] */ numeric(0x41343495u,Op::Addss,1u,0u,Kind::CapturedMemory,(0x4206CDD0u),false,4u);
 goto L4134349D;
L4134349D: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134349Du,cpu,fp,flags); /* movss xmm2, dword ptr [0x4206cdd4] */ xmm_load((0x4206CDD4u),2,4u,false,false);
 goto L413434A5;
L413434A5: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434A5u,cpu,fp,flags); /* cmpltss xmm2, xmm0 */ numeric(0x413434A5u,Op::CmpLtSs,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413434AA;
L413434AA: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434AAu,cpu,fp,flags); /* andps xmm1, xmm2 */ bit_register(1,2,Bits::And);
 goto L413434AD;
L413434AD: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434ADu,cpu,fp,flags); /* andnps xmm2, xmm0 */ bit_register(2,0,Bits::AndNot);
 goto L413434B0;
L413434B0: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434B0u,cpu,fp,flags); /* orps xmm2, xmm1 */ bit_register(2,1,Bits::Or);
 goto L413434B3;
L413434B3: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434B3u,cpu,fp,flags); /* movaps xmm1, xmm2 */ fp.copy_field(xmm(1),0,xmm(2),0,16);
 goto L413434B6;
L413434B6: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434B6u,cpu,fp,flags); /* addss xmm1, dword ptr [0x4206cdd8] */ numeric(0x413434B6u,Op::Addss,1u,0u,Kind::CapturedMemory,(0x4206CDD8u),false,4u);
 goto L413434BE;
L413434BE: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434BEu,cpu,fp,flags); /* movaps xmm0, xmm2 */ fp.copy_field(xmm(0),0,xmm(2),0,16);
 goto L413434C1;
L413434C1: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434C1u,cpu,fp,flags); /* cmpltss xmm0, dword ptr [0x4206cddc] */ numeric(0x413434C1u,Op::CmpLtSs,0u,0u,Kind::CapturedMemory,(0x4206CDDCu),false,4u);
 goto L413434CA;
L413434CA: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434CAu,cpu,fp,flags); /* andps xmm1, xmm0 */ bit_register(1,0,Bits::And);
 goto L413434CD;
L413434CD: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434CDu,cpu,fp,flags); /* andnps xmm0, xmm2 */ bit_register(0,2,Bits::AndNot);
 goto L413434D0;
L413434D0: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434D0u,cpu,fp,flags); /* orps xmm0, xmm1 */ bit_register(0,1,Bits::Or);
 goto L413434D3;
L413434D3: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434D3u,cpu,fp,flags); /* movups xmm7, xmmword ptr [esp + 0x30] */ xmm_load((g(R::Esp)+0x30u),7,16u,true,false);
 goto L413434D8;
L413434D8: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434D8u,cpu,fp,flags); /* movups xmm1, xmmword ptr [esp + 0x5c] */ xmm_load((g(R::Esp)+0x5Cu),1,16u,true,false);
 goto L413434DD;
L413434DD: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434DDu,cpu,fp,flags); /* movups xmm2, xmmword ptr [esp + 0x4c] */ xmm_load((g(R::Esp)+0x4Cu),2,16u,true,false);
 goto L413434E2;
L413434E2: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434E2u,cpu,fp,flags); /* movss xmm3, dword ptr [esp + 0x40] */ xmm_load((g(R::Esp)+0x40u),3,4u,true,false);
 goto L413434E8;
L413434E8: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434E8u,cpu,fp,flags); /* jmp 0x41343354 */ goto L41343354;
L413434ED: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434EDu,cpu,fp,flags); /* lea ebx, [esi + 0xfc] */ set(R::Ebx,(g(R::Esi)+0xFCu));
 goto L413434F3;
L413434F3: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434F3u,cpu,fp,flags); /* lea eax, [esi + 0x98] */ set(R::Eax,(g(R::Esi)+0x98u));
 goto L413434F9;
L413434F9: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434F9u,cpu,fp,flags); /* mov dword ptr [esp + 0x1c], eax */ store((g(R::Esp)+0x1Cu),g(R::Eax),4u,true);
 goto L413434FD;
L413434FD: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413434FDu,cpu,fp,flags); /* mov edi, dword ptr [esp + 0x10] */ set(R::Edi,load((g(R::Esp)+0x10u),4u,true));
 goto L41343501;
L41343501: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343501u,cpu,fp,flags); /* sub edi, edx */ {const U left=g(R::Edi),right=g(R::Edx),result=left-right;set(R::Edi,result);arithmetic(left,right,result,false,32);}
 goto L41343503;
L41343503: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343503u,cpu,fp,flags); /* mov dword ptr [esp + 0x14], ebx */ store((g(R::Esp)+0x14u),g(R::Ebx),4u,true);
 goto L41343507;
L41343507: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343507u,cpu,fp,flags); /* jmp 0x41343532 */ goto L41343532;
L41343509: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343509u,cpu,fp,flags); /* mov eax, ecx */ cpu.reg(R::Eax)=cpu.reg(R::Ecx);
 goto L4134350B;
L4134350B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134350Bu,cpu,fp,flags); /* cdq  */ set(R::Edx,(g(R::Eax)&0x80000000u)?0xFFFFFFFFu:0u);
 goto L4134350C;
L4134350C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134350Cu,cpu,fp,flags); /* idiv dword ptr [esi + 0x7c] */ divide(load((g(R::Esi)+0x7Cu),4u,false));
 goto L4134350F;
L4134350F: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134350Fu,cpu,fp,flags); /* movss xmm0, dword ptr [esi + edx*4 + 0x3c] */ xmm_load((g(R::Esi)+g(R::Edx)*0x4u+0x3Cu),0,4u,false,false);
 goto L41343515;
L41343515: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343515u,cpu,fp,flags); /* movss dword ptr [esi + 0x88], xmm0 */ xmm_store((g(R::Esi)+0x88u),0,4u,false,false);
 goto L4134351D;
L4134351D: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134351Du,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x25c] */ set(R::Eax,load((g(R::Esi)+0x25Cu),4u,false));
 goto L41343523;
L41343523: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343523u,cpu,fp,flags); /* mov byte ptr [eax + ebp + 1], 1 */ store((g(R::Eax)+g(R::Ebp)+0x1u),0x1u,1u,false);
 goto L41343528;
L41343528: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343528u,cpu,fp,flags); /* add ebp, 0x38 */ {const U left=g(R::Ebp),right=0x38u,result=left+right;set(R::Ebp,result);arithmetic(left,right,result,true,32);}
 goto L4134352B;
L4134352B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134352Bu,cpu,fp,flags); /* dec edi */ change_one(R::Edi,false);
 goto L4134352C;
L4134352C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134352Cu,cpu,fp,flags); /* je 0x4134394b */ if(equal())goto L4134394B;goto L41343532;
L41343532: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343532u,cpu,fp,flags); /* cmp byte ptr [esi + 0x91], 0 */ {const U left=load((g(R::Esi)+0x91u),1u,false),right=0x0u;compare(left,right,8);}
 goto L41343539;
L41343539: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343539u,cpu,fp,flags); /* je 0x4134359e */ if(equal())goto L4134359E;goto L4134353B;
L4134353B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134353Bu,cpu,fp,flags); /* test byte ptr [esi + 0x174], 1 */ {const U left=load((g(R::Esi)+0x174u),1u,false),right=0x1u;logical(left&right,8);}
 goto L41343542;
L41343542: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343542u,cpu,fp,flags); /* jne 0x41343550 */ if(!equal())goto L41343550;goto L41343544;
L41343544: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343544u,cpu,fp,flags); /* mov byte ptr [esi + 0x91], 0 */ store((g(R::Esi)+0x91u),0x0u,1u,false);
 goto L4134354B;
L4134354B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134354Bu,cpu,fp,flags); /* jmp 0x4134359e */ goto L4134359E;
L41343550: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343550u,cpu,fp,flags); /* mov dword ptr [esp + 0x10], edi */ store((g(R::Esp)+0x10u),g(R::Edi),4u,true);
 goto L41343554;
L41343554: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343554u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x34] */ set(R::Eax,load((g(R::Esi)+0x34u),4u,false));
 goto L41343557;
L41343557: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343557u,cpu,fp,flags); /* mov dword ptr [esp + 0x18], eax */ store((g(R::Esp)+0x18u),g(R::Eax),4u,true);
 goto L4134355B;
L4134355B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134355Bu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x38] */ set(R::Eax,load((g(R::Esi)+0x38u),4u,false));
 goto L4134355E;
L4134355E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134355Eu,cpu,fp,flags); /* mov edi, eax */ cpu.reg(R::Edi)=cpu.reg(R::Eax);
 goto L41343560;
L41343560: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343560u,cpu,fp,flags); /* shr edi, 0x1f */ {constexpr U count=0x1Fu&31u;if constexpr(count!=0){const U before=g(R::Edi),result=before>>count;set(R::Edi,result);shift_flags(before,result,count,false,false);}}
 goto L41343563;
L41343563: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343563u,cpu,fp,flags); /* add edi, eax */ {const U left=g(R::Edi),right=g(R::Eax),result=left+right;set(R::Edi,result);arithmetic(left,right,result,true,32);}
 goto L41343565;
L41343565: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343565u,cpu,fp,flags); /* sar edi, 1 */ {constexpr U count=0x1u&31u;if constexpr(count!=0){const U before=g(R::Edi),result=std::bit_cast<U>(std::bit_cast<std::int32_t>(before)>>count);set(R::Edi,result);shift_flags(before,result,count,false,true);}}
 goto L41343567;
L41343567: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343567u,cpu,fp,flags); /* mov eax, 0x84ab05ff */ set(R::Eax,0x84AB05FFu);
 goto L4134356C;
L4134356C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134356Cu,cpu,fp,flags); /* ror ebx, 0x20 */ rotate(R::Ebx,0x20u,false);
 goto L4134356F;
L4134356F: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134356Fu,cpu,fp,flags); /* add eax, 0xfbd6df0 */ {const U left=g(R::Eax),right=0xFBD6DF0u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41343574;
L41343574: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343574u,cpu,fp,flags); /* rol eax, 0xd */ rotate(R::Eax,0xDu,true);
 goto L41343577;
L41343577: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343577u,cpu,fp,flags); /* sub eax, 0xe7df289 */ {const U left=g(R::Eax),right=0xE7DF289u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L4134357C;
L4134357C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134357Cu,cpu,fp,flags); /* nop  */ /* native alignment NOP */
 goto L4134357D;
L4134357D: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134357Du,cpu,fp,flags); /* nop  */ /* native alignment NOP */
 goto L4134357E;
L4134357E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134357Eu,cpu,fp,flags); /* nop  */ /* native alignment NOP */
 goto L4134357F;
L4134357F: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134357Fu,cpu,fp,flags); /* nop  */ /* native alignment NOP */
 goto L41343580;
L41343580: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343580u,cpu,fp,flags); /* cmp dword ptr [esp + 0x18], edi */ {const U left=load((g(R::Esp)+0x18u),4u,true),right=g(R::Edi);compare(left,right,32);}
 goto L41343584;
L41343584: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343584u,cpu,fp,flags); /* jge 0x41343590 */ if(greater_equal())goto L41343590;goto L41343586;
L41343586: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343586u,cpu,fp,flags); /* not eax */ set(R::Eax,~g(R::Eax));
 goto L41343588;
L41343588: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343588u,cpu,fp,flags); /* and dword ptr [esi + 0xc8], eax */ {const U result=(load((g(R::Esi)+0xC8u),4u,false))&(g(R::Eax));store((g(R::Esi)+0xC8u),result,4u,false);logical(result,32);}
 goto L4134358E;
L4134358E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134358Eu,cpu,fp,flags); /* jmp 0x41343596 */ goto L41343596;
L41343590: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343590u,cpu,fp,flags); /* or dword ptr [esi + 0xc8], eax */ {const U result=(load((g(R::Esi)+0xC8u),4u,false))|(g(R::Eax));store((g(R::Esi)+0xC8u),result,4u,false);logical(result,32);}
 goto L41343596;
L41343596: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343596u,cpu,fp,flags); /* mov edi, dword ptr [esp + 0x10] */ set(R::Edi,load((g(R::Esp)+0x10u),4u,true));
 goto L4134359A;
L4134359A: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134359Au,cpu,fp,flags); /* mov ebx, dword ptr [esp + 0x14] */ set(R::Ebx,load((g(R::Esp)+0x14u),4u,true));
 goto L4134359E;
L4134359E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134359Eu,cpu,fp,flags); /* test byte ptr [esi + 0x174], 1 */ {const U left=load((g(R::Esi)+0x174u),1u,false),right=0x1u;logical(left&right,8);}
 goto L413435A5;
L413435A5: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435A5u,cpu,fp,flags); /* movups xmmword ptr [esp + 0x30], xmm7 */ xmm_store((g(R::Esp)+0x30u),7,16u,true,false);
 goto L413435AA;
L413435AA: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435AAu,cpu,fp,flags); /* jne 0x413436a0 */ if(!equal())goto L413436A0;goto L413435B0;
L413435B0: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435B0u,cpu,fp,flags); /* cmp byte ptr [esi + 0x93], 0 */ {const U left=load((g(R::Esi)+0x93u),1u,false),right=0x0u;compare(left,right,8);}
 goto L413435B7;
L413435B7: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435B7u,cpu,fp,flags); /* jne 0x413435c9 */ if(!equal())goto L413435C9;goto L413435B9;
L413435B9: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435B9u,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0xbc] */ xmm_load((g(R::Esi)+0xBCu),0,4u,false,false);
 goto L413435C1;
L413435C1: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435C1u,cpu,fp,flags); /* movss dword ptr [esi + 0x20c], xmm0 */ xmm_store((g(R::Esi)+0x20Cu),0,4u,false,false);
 goto L413435C9;
L413435C9: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435C9u,cpu,fp,flags); /* mov dword ptr [esi + 0xbc], 0 */ store((g(R::Esi)+0xBCu),0x0u,4u,false);
 goto L413435D3;
L413435D3: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435D3u,cpu,fp,flags); /* movsd xmm0, qword ptr [esi + 0x120] */ xmm_load((g(R::Esi)+0x120u),0,8u,false,false);
 goto L413435DB;
L413435DB: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435DBu,cpu,fp,flags); /* mulps xmm0, xmm0 */ numeric(0x413435DBu,Op::Mulps,0u,0u,Kind::XmmRegister,0u,false,16u);
 goto L413435DE;
L413435DE: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435DEu,cpu,fp,flags); /* movaps xmm2, xmm0 */ fp.copy_field(xmm(2),0,xmm(0),0,16);
 goto L413435E1;
L413435E1: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435E1u,cpu,fp,flags); /* shufps xmm2, xmm0, 0x55 */ shuffle(2,0,0x55u);
 goto L413435E5;
L413435E5: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435E5u,cpu,fp,flags); /* addss xmm2, xmm0 */ numeric(0x413435E5u,Op::Addss,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413435E9;
L413435E9: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435E9u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413435EC;
L413435EC: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435ECu,cpu,fp,flags); /* rsqrtss xmm1, xmm2 */ numeric(0x413435ECu,Op::Rsqrtss,1u,2u,Kind::XmmRegister,0u,false,4u);
 goto L413435F0;
L413435F0: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435F0u,cpu,fp,flags); /* movaps xmm0, xmm2 */ fp.copy_field(xmm(0),0,xmm(2),0,16);
 goto L413435F3;
L413435F3: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435F3u,cpu,fp,flags); /* mulss xmm0, xmm1 */ numeric(0x413435F3u,Op::Mulss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413435F7;
L413435F7: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435F7u,cpu,fp,flags); /* movaps xmm3, xmm0 */ fp.copy_field(xmm(3),0,xmm(0),0,16);
 goto L413435FA;
L413435FA: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413435FAu,cpu,fp,flags); /* movss xmm4, dword ptr [0x4205a530] */ xmm_load((0x4205A530u),4,4u,false,false);
 goto L41343602;
L41343602: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343602u,cpu,fp,flags); /* mulss xmm3, xmm4 */ numeric(0x41343602u,Op::Mulss,3u,4u,Kind::XmmRegister,0u,false,4u);
 goto L41343606;
L41343606: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343606u,cpu,fp,flags); /* mulss xmm0, xmm1 */ numeric(0x41343606u,Op::Mulss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L4134360A;
L4134360A: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134360Au,cpu,fp,flags); /* addss xmm0, dword ptr [0x4205a534] */ numeric(0x4134360Au,Op::Addss,0u,0u,Kind::CapturedMemory,(0x4205A534u),false,4u);
 goto L41343612;
L41343612: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343612u,cpu,fp,flags); /* mulss xmm3, xmm0 */ numeric(0x41343612u,Op::Mulss,3u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41343616;
L41343616: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343616u,cpu,fp,flags); /* movaps xmm5, xmmword ptr [0x4205a540] */ xmm_load((0x4205A540u),5,16u,false,true);
 goto L4134361D;
L4134361D: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134361Du,cpu,fp,flags); /* andps xmm2, xmm5 */ bit_register(2,5,Bits::And);
 goto L41343620;
L41343620: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343620u,cpu,fp,flags); /* cmpltss xmm2, dword ptr [0x4205a550] */ numeric(0x41343620u,Op::CmpLtSs,2u,0u,Kind::CapturedMemory,(0x4205A550u),false,4u);
 goto L41343629;
L41343629: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343629u,cpu,fp,flags); /* andnps xmm2, xmm3 */ bit_register(2,3,Bits::AndNot);
 goto L4134362C;
L4134362C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134362Cu,cpu,fp,flags); /* mulss xmm1, xmm4 */ numeric(0x4134362Cu,Op::Mulss,1u,4u,Kind::XmmRegister,0u,false,4u);
 goto L41343630;
L41343630: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343630u,cpu,fp,flags); /* mulss xmm1, xmm0 */ numeric(0x41343630u,Op::Mulss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41343634;
L41343634: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343634u,cpu,fp,flags); /* mulss xmm1, dword ptr [0x4206cf00] */ numeric(0x41343634u,Op::Mulss,1u,0u,Kind::CapturedMemory,(0x4206CF00u),false,4u);
 goto L4134363C;
L4134363C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134363Cu,cpu,fp,flags); /* movss xmm3, dword ptr [0x4206cf04] */ xmm_load((0x4206CF04u),3,4u,false,false);
 goto L41343644;
L41343644: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343644u,cpu,fp,flags); /* minss xmm1, xmm3 */ numeric(0x41343644u,Op::Minss,1u,3u,Kind::XmmRegister,0u,false,4u);
 goto L41343648;
L41343648: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343648u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L4134364B;
L4134364B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134364Bu,cpu,fp,flags); /* cmpltss xmm0, xmm2 */ numeric(0x4134364Bu,Op::CmpLtSs,0u,2u,Kind::XmmRegister,0u,false,4u);
 goto L41343650;
L41343650: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343650u,cpu,fp,flags); /* andps xmm1, xmm0 */ bit_register(1,0,Bits::And);
 goto L41343653;
L41343653: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343653u,cpu,fp,flags); /* andnps xmm0, xmm3 */ bit_register(0,3,Bits::AndNot);
 goto L41343656;
L41343656: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343656u,cpu,fp,flags); /* orps xmm0, xmm1 */ bit_register(0,1,Bits::Or);
 goto L41343659;
L41343659: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343659u,cpu,fp,flags); /* minss xmm0, xmm3 */ numeric(0x41343659u,Op::Minss,0u,3u,Kind::XmmRegister,0u,false,4u);
 goto L4134365D;
L4134365D: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134365Du,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0x21c] */ xmm_load((g(R::Esi)+0x21Cu),1,4u,false,false);
 goto L41343665;
L41343665: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343665u,cpu,fp,flags); /* movaps xmm2, xmm1 */ fp.copy_field(xmm(2),0,xmm(1),0,16);
 goto L41343668;
L41343668: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343668u,cpu,fp,flags); /* andps xmm2, xmm5 */ bit_register(2,5,Bits::And);
 goto L4134366B;
L4134366B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134366Bu,cpu,fp,flags); /* ucomiss xmm2, xmm0 */ numeric(0x4134366Bu,Op::Ucomiss,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L4134366E;
L4134366E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134366Eu,cpu,fp,flags); /* jbe 0x413436d0 */ if(below_equal())goto L413436D0;goto L41343670;
L41343670: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343670u,cpu,fp,flags); /* ucomiss xmm2, dword ptr [0x4205a620] */ numeric(0x41343670u,Op::Ucomiss,2u,0u,Kind::CapturedMemory,(0x4205A620u),false,4u);
 goto L41343677;
L41343677: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343677u,cpu,fp,flags); /* jae 0x413436d0 */ if(!below())goto L413436D0;goto L41343679;
L41343679: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343679u,cpu,fp,flags); /* ucomiss xmm1, dword ptr [0x4205a5c4] */ numeric(0x41343679u,Op::Ucomiss,1u,0u,Kind::CapturedMemory,(0x4205A5C4u),false,4u);
 goto L41343680;
L41343680: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343680u,cpu,fp,flags); /* jbe 0x41343739 */ if(below_equal())goto L41343739;goto L41343686;
L41343686: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343686u,cpu,fp,flags); /* mov dword ptr [esi + 0xc0], 0xc3e10000 */ store((g(R::Esi)+0xC0u),0xC3E10000u,4u,false);
 goto L41343690;
L41343690: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343690u,cpu,fp,flags); /* jmp 0x41343743 */ goto L41343743;
L413436A0: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436A0u,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x220] */ xmm_load((g(R::Esi)+0x220u),0,4u,false,false);
 goto L413436A8;
L413436A8: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436A8u,cpu,fp,flags); /* movss dword ptr [esi + 0xa8], xmm0 */ xmm_store((g(R::Esi)+0xA8u),0,4u,false,false);
 goto L413436B0;
L413436B0: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436B0u,cpu,fp,flags); /* cmp byte ptr [esi + 0x97], 0 */ {const U left=load((g(R::Esi)+0x97u),1u,false),right=0x0u;compare(left,right,8);}
 goto L413436B7;
L413436B7: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436B7u,cpu,fp,flags); /* je 0x41343714 */ if(equal())goto L41343714;goto L413436B9;
L413436B9: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436B9u,cpu,fp,flags); /* mov dword ptr [esi + 0xbc], 0x43e10000 */ store((g(R::Esi)+0xBCu),0x43E10000u,4u,false);
 goto L413436C3;
L413436C3: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436C3u,cpu,fp,flags); /* cmp byte ptr [esi + 0x93], 0 */ {const U left=load((g(R::Esi)+0x93u),1u,false),right=0x0u;compare(left,right,8);}
 goto L413436CA;
L413436CA: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436CAu,cpu,fp,flags); /* jne 0x4134372d */ if(!equal())goto L4134372D;goto L413436CC;
L413436CC: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436CCu,cpu,fp,flags); /* jmp 0x4134374a */ goto L4134374A;
L413436D0: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436D0u,cpu,fp,flags); /* movzx eax, byte ptr [esi + 0x96] */ set(R::Eax,load((g(R::Esi)+0x96u),1u,false));
 goto L413436D7;
L413436D7: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436D7u,cpu,fp,flags); /* xor ecx, ecx */ {const U result=0u;set(R::Ecx,result);logical(result,32);}
 goto L413436D9;
L413436D9: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436D9u,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu));logical(left&right,8);}
 goto L413436DB;
L413436DB: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436DBu,cpu,fp,flags); /* sete dl */ cpu.reg(R::Edx).write_masked(0xFFu,U(equal()));
 goto L413436DE;
L413436DE: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436DEu,cpu,fp,flags); /* jne 0x413436e7 */ if(!equal())goto L413436E7;goto L413436E0;
L413436E0: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436E0u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [0x4205a560] */ bit_memory((0x4205A560u),0,Bits::Xor,false);
 goto L413436E7;
L413436E7: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436E7u,cpu,fp,flags); /* addss xmm0, dword ptr [esi + 0xa8] */ numeric(0x413436E7u,Op::Addss,0u,0u,Kind::CapturedMemory,(g(R::Esi)+0xA8u),false,4u);
 goto L413436EF;
L413436EF: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436EFu,cpu,fp,flags); /* mov cl, dl */ cpu.reg(R::Ecx).write_masked(0xFFu,(cpu.reg(R::Edx).read_masked(0xFFu)));
 goto L413436F1;
L413436F1: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436F1u,cpu,fp,flags); /* movss xmm1, dword ptr [ecx*4 + 0x4206cf08] */ xmm_load((g(R::Ecx)*0x4u+0x4206CF08u),1,4u,false,false);
 goto L413436FA;
L413436FA: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413436FAu,cpu,fp,flags); /* movss dword ptr [esi + 0xa8], xmm0 */ xmm_store((g(R::Esi)+0xA8u),0,4u,false,false);
 goto L41343702;
L41343702: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343702u,cpu,fp,flags); /* movss dword ptr [esi + 0xc0], xmm1 */ xmm_store((g(R::Esi)+0xC0u),1,4u,false,false);
 goto L4134370A;
L4134370A: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134370Au,cpu,fp,flags); /* xor al, 1 */ {const U result=((cpu.reg(R::Eax).read_masked(0xFFu)))^(0x1u);cpu.reg(R::Eax).write_masked(0xFFu,result);logical(result,8);}
 goto L4134370C;
L4134370C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134370Cu,cpu,fp,flags); /* mov byte ptr [esi + 0x96], al */ store((g(R::Esi)+0x96u),(cpu.reg(R::Eax).read_masked(0xFFu)),1u,false);
 goto L41343712;
L41343712: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343712u,cpu,fp,flags); /* jmp 0x41343743 */ goto L41343743;
L41343714: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343714u,cpu,fp,flags); /* cmp byte ptr [esi + 0x93], 0 */ {const U left=load((g(R::Esi)+0x93u),1u,false),right=0x0u;compare(left,right,8);}
 goto L4134371B;
L4134371B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134371Bu,cpu,fp,flags); /* je 0x4134374a */ if(equal())goto L4134374A;goto L4134371D;
L4134371D: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134371Du,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x20c] */ xmm_load((g(R::Esi)+0x20Cu),0,4u,false,false);
 goto L41343725;
L41343725: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343725u,cpu,fp,flags); /* movss dword ptr [esi + 0xbc], xmm0 */ xmm_store((g(R::Esi)+0xBCu),0,4u,false,false);
 goto L4134372D;
L4134372D: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134372Du,cpu,fp,flags); /* mov dword ptr [esi + 0xc0], 0 */ store((g(R::Esi)+0xC0u),0x0u,4u,false);
 goto L41343737;
L41343737: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343737u,cpu,fp,flags); /* jmp 0x4134374a */ goto L4134374A;
L41343739: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343739u,cpu,fp,flags); /* mov dword ptr [esi + 0xc0], 0x43e10000 */ store((g(R::Esi)+0xC0u),0x43E10000u,4u,false);
 goto L41343743;
L41343743: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343743u,cpu,fp,flags); /* mov byte ptr [esi + 0x93], 1 */ store((g(R::Esi)+0x93u),0x1u,1u,false);
 goto L4134374A;
L4134374A: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134374Au,cpu,fp,flags); /* mov eax, dword ptr [esp + 0x1c] */ set(R::Eax,load((g(R::Esp)+0x1Cu),4u,true));
 goto L4134374E;
L4134374E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134374Eu,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L41343751;
L41343751: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343751u,cpu,fp,flags); /* mov ecx, ebx */ cpu.reg(R::Ecx)=cpu.reg(R::Ebx);
 goto L41343753;
L41343753: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343753u,cpu,fp,flags); /* call 0x4146b2e0 */ invoke(Algorithm::Movement,0x41343753u);
 goto L41343758;
L41343758: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343758u,cpu,fp,flags); /* sub esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L4134375B;
L4134375B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134375Bu,cpu,fp,flags); /* mov eax, dword ptr [0x4223ca04] */ set(R::Eax,load((0x4223CA04u),4u,false));
 goto L41343760;
L41343760: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343760u,cpu,fp,flags); /* movups xmm7, xmmword ptr [esp + 0x30] */ xmm_load((g(R::Esp)+0x30u),7,16u,true,false);
 goto L41343765;
L41343765: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343765u,cpu,fp,flags); /* addss xmm7, dword ptr [eax + 0x20] */ numeric(0x41343765u,Op::Addss,7u,0u,Kind::CapturedMemory,(g(R::Eax)+0x20u),false,4u);
 goto L4134376A;
L4134376A: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134376Au,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x174] */ set(R::Eax,load((g(R::Esi)+0x174u),4u,false));
 goto L41343770;
L41343770: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343770u,cpu,fp,flags); /* xor ecx, ecx */ {const U result=0u;set(R::Ecx,result);logical(result,32);}
 goto L41343772;
L41343772: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343772u,cpu,fp,flags); /* test al, 2 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=0x2u;logical(left&right,8);}
 goto L41343774;
L41343774: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343774u,cpu,fp,flags); /* sete cl */ cpu.reg(R::Ecx).write_masked(0xFFu,U(equal()));
 goto L41343777;
L41343777: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343777u,cpu,fp,flags); /* movss xmm3, dword ptr [ecx*4 + 0x4206cf10] */ xmm_load((g(R::Ecx)*0x4u+0x4206CF10u),3,4u,false,false);
 goto L41343780;
L41343780: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343780u,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x218] */ xmm_load((g(R::Esi)+0x218u),0,4u,false,false);
 goto L41343788;
L41343788: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343788u,cpu,fp,flags); /* ucomiss xmm0, xmm3 */ numeric(0x41343788u,Op::Ucomiss,0u,3u,Kind::XmmRegister,0u,false,4u);
 goto L4134378B;
L4134378B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134378Bu,cpu,fp,flags); /* je 0x413437c0 */ if(equal())goto L413437C0;goto L4134378D;
L4134378D: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134378Du,cpu,fp,flags); /* movss dword ptr [esi + 0x210], xmm7 */ xmm_store((g(R::Esi)+0x210u),7,4u,false,false);
 goto L41343795;
L41343795: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343795u,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0x104] */ xmm_load((g(R::Esi)+0x104u),1,4u,false,false);
 goto L4134379D;
L4134379D: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134379Du,cpu,fp,flags); /* addss xmm0, xmm1 */ numeric(0x4134379Du,Op::Addss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413437A1;
L413437A1: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413437A1u,cpu,fp,flags); /* movss dword ptr [esi + 0x214], xmm0 */ xmm_store((g(R::Esi)+0x214u),0,4u,false,false);
 goto L413437A9;
L413437A9: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413437A9u,cpu,fp,flags); /* movss dword ptr [esi + 0x218], xmm3 */ xmm_store((g(R::Esi)+0x218u),3,4u,false,false);
 goto L413437B1;
L413437B1: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413437B1u,cpu,fp,flags); /* movaps xmm2, xmm7 */ fp.copy_field(xmm(2),0,xmm(7),0,16);
 goto L413437B4;
L413437B4: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413437B4u,cpu,fp,flags); /* unpcklps xmm2, xmm0 */ unpack_low(2,0);
 goto L413437B7;
L413437B7: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413437B7u,cpu,fp,flags); /* movaps xmm0, xmm3 */ fp.copy_field(xmm(0),0,xmm(3),0,16);
 goto L413437BA;
L413437BA: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413437BAu,cpu,fp,flags); /* jmp 0x413437d0 */ goto L413437D0;
L413437C0: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413437C0u,cpu,fp,flags); /* movsd xmm2, qword ptr [esi + 0x210] */ xmm_load((g(R::Esi)+0x210u),2,8u,false,false);
 goto L413437C8;
L413437C8: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413437C8u,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0x104] */ xmm_load((g(R::Esi)+0x104u),1,4u,false,false);
 goto L413437D0;
L413437D0: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413437D0u,cpu,fp,flags); /* movss xmm4, dword ptr [esi + 0x128] */ xmm_load((g(R::Esi)+0x128u),4,4u,false,false);
 goto L413437D8;
L413437D8: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413437D8u,cpu,fp,flags); /* movss xmm3, dword ptr [esi + 0x194] */ xmm_load((g(R::Esi)+0x194u),3,4u,false,false);
 goto L413437E0;
L413437E0: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413437E0u,cpu,fp,flags); /* and eax, 1 */ {const U result=(g(R::Eax))&(0x1u);set(R::Eax,result);logical(result,32);}
 goto L413437E3;
L413437E3: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413437E3u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x25c] */ set(R::Ecx,load((g(R::Esi)+0x25Cu),4u,false));
 goto L413437E9;
L413437E9: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413437E9u,cpu,fp,flags); /* movsd xmm5, qword ptr [esi + 0xfc] */ xmm_load((g(R::Esi)+0xFCu),5,8u,false,false);
 goto L413437F1;
L413437F1: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413437F1u,cpu,fp,flags); /* movsd xmm6, qword ptr [esi + 0x88] */ xmm_load((g(R::Esi)+0x88u),6,8u,false,false);
 goto L413437F9;
L413437F9: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413437F9u,cpu,fp,flags); /* movlhps xmm6, xmm2 */ fp.copy_field(xmm(6),8,xmm(2),0,8);
 goto L413437FC;
L413437FC: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413437FCu,cpu,fp,flags); /* movsd xmm2, qword ptr [esi + 0x120] */ xmm_load((g(R::Esi)+0x120u),2,8u,false,false);
 goto L41343804;
L41343804: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343804u,cpu,fp,flags); /* mov word ptr [ecx + ebp], ax */ store((g(R::Ecx)+g(R::Ebp)),(cpu.reg(R::Eax).read_masked(0xFFFFu)),2u,false);
 goto L41343808;
L41343808: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343808u,cpu,fp,flags); /* movsd qword ptr [ecx + ebp + 4], xmm5 */ xmm_store((g(R::Ecx)+g(R::Ebp)+0x4u),5,8u,false,false);
 goto L4134380E;
L4134380E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134380Eu,cpu,fp,flags); /* movss dword ptr [ecx + ebp + 0xc], xmm1 */ xmm_store((g(R::Ecx)+g(R::Ebp)+0xCu),1,4u,false,false);
 goto L41343814;
L41343814: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343814u,cpu,fp,flags); /* movsd qword ptr [ecx + ebp + 0x10], xmm2 */ xmm_store((g(R::Ecx)+g(R::Ebp)+0x10u),2,8u,false,false);
 goto L4134381A;
L4134381A: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134381Au,cpu,fp,flags); /* movss dword ptr [ecx + ebp + 0x18], xmm4 */ xmm_store((g(R::Ecx)+g(R::Ebp)+0x18u),4,4u,false,false);
 goto L41343820;
L41343820: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343820u,cpu,fp,flags); /* movss dword ptr [ecx + ebp + 0x1c], xmm7 */ xmm_store((g(R::Ecx)+g(R::Ebp)+0x1Cu),7,4u,false,false);
 goto L41343826;
L41343826: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343826u,cpu,fp,flags); /* movss dword ptr [ecx + ebp + 0x20], xmm0 */ xmm_store((g(R::Ecx)+g(R::Ebp)+0x20u),0,4u,false,false);
 goto L4134382C;
L4134382C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134382Cu,cpu,fp,flags); /* movss dword ptr [ecx + ebp + 0x24], xmm3 */ xmm_store((g(R::Ecx)+g(R::Ebp)+0x24u),3,4u,false,false);
 goto L41343832;
L41343832: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343832u,cpu,fp,flags); /* movups xmmword ptr [ecx + ebp + 0x28], xmm6 */ xmm_store((g(R::Ecx)+g(R::Ebp)+0x28u),6,16u,false,false);
 goto L41343837;
L41343837: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343837u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x34] */ set(R::Eax,load((g(R::Esi)+0x34u),4u,false));
 goto L4134383A;
L4134383A: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134383Au,cpu,fp,flags); /* inc eax */ change_one(R::Eax,true);
 goto L4134383B;
L4134383B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134383Bu,cpu,fp,flags); /* mov dword ptr [esi + 0x34], eax */ store((g(R::Esi)+0x34u),g(R::Eax),4u,false);
 goto L4134383E;
L4134383E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134383Eu,cpu,fp,flags); /* cmp eax, dword ptr [esi + 0x38] */ {const U left=g(R::Eax),right=load((g(R::Esi)+0x38u),4u,false);compare(left,right,32);}
 goto L41343841;
L41343841: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343841u,cpu,fp,flags); /* jl 0x41343528 */ if(!greater_equal())goto L41343528;goto L41343847;
L41343847: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343847u,cpu,fp,flags); /* mov dword ptr [esi + 0x34], 0 */ store((g(R::Esi)+0x34u),0x0u,4u,false);
 goto L4134384E;
L4134384E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134384Eu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x30] */ set(R::Eax,load((g(R::Esi)+0x30u),4u,false));
 goto L41343851;
L41343851: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343851u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x80] */ set(R::Ecx,load((g(R::Esi)+0x80u),4u,false));
 goto L41343857;
L41343857: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343857u,cpu,fp,flags); /* inc eax */ change_one(R::Eax,true);
 goto L41343858;
L41343858: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343858u,cpu,fp,flags); /* mov dword ptr [esi + 0x30], eax */ store((g(R::Esi)+0x30u),g(R::Eax),4u,false);
 goto L4134385B;
L4134385B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134385Bu,cpu,fp,flags); /* cdq  */ set(R::Edx,(g(R::Eax)&0x80000000u)?0xFFFFFFFFu:0u);
 goto L4134385C;
L4134385C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134385Cu,cpu,fp,flags); /* idiv dword ptr [esi + 0x2c] */ divide(load((g(R::Esi)+0x2Cu),4u,false));
 goto L4134385F;
L4134385F: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134385Fu,cpu,fp,flags); /* mov eax, dword ptr [esi + edx*4] */ set(R::Eax,load((g(R::Esi)+g(R::Edx)*0x4u),4u,false));
 goto L41343862;
L41343862: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343862u,cpu,fp,flags); /* mov dword ptr [esi + 0x38], eax */ store((g(R::Esi)+0x38u),g(R::Eax),4u,false);
 goto L41343865;
L41343865: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343865u,cpu,fp,flags); /* inc ecx */ change_one(R::Ecx,true);
 goto L41343866;
L41343866: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343866u,cpu,fp,flags); /* mov dword ptr [esi + 0x80], ecx */ store((g(R::Esi)+0x80u),g(R::Ecx),4u,false);
 goto L4134386C;
L4134386C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134386Cu,cpu,fp,flags); /* cmp byte ptr [esi + 0x84], 0 */ {const U left=load((g(R::Esi)+0x84u),1u,false),right=0x0u;compare(left,right,8);}
 goto L41343873;
L41343873: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343873u,cpu,fp,flags); /* je 0x41343509 */ if(equal())goto L41343509;goto L41343879;
L41343879: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343879u,cpu,fp,flags); /* movups xmmword ptr [esp + 0x30], xmm7 */ xmm_store((g(R::Esp)+0x30u),7,16u,true,false);
 goto L4134387E;
L4134387E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134387Eu,cpu,fp,flags); /* mov eax, ecx */ cpu.reg(R::Eax)=cpu.reg(R::Ecx);
 goto L41343880;
L41343880: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343880u,cpu,fp,flags); /* cdq  */ set(R::Edx,(g(R::Eax)&0x80000000u)?0xFFFFFFFFu:0u);
 goto L41343881;
L41343881: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343881u,cpu,fp,flags); /* idiv dword ptr [esi + 0x7c] */ divide(load((g(R::Esi)+0x7Cu),4u,false));
 goto L41343884;
L41343884: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343884u,cpu,fp,flags); /* movss xmm0, dword ptr [esi + edx*4 + 0x3c] */ xmm_load((g(R::Esi)+g(R::Edx)*0x4u+0x3Cu),0,4u,false,false);
 goto L4134388A;
L4134388A: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134388Au,cpu,fp,flags); /* addss xmm0, dword ptr [esi + 0x24c] */ numeric(0x4134388Au,Op::Addss,0u,0u,Kind::CapturedMemory,(g(R::Esi)+0x24Cu),false,4u);
 goto L41343892;
L41343892: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343892u,cpu,fp,flags); /* movss dword ptr [esp + 0x10], xmm0 */ xmm_store((g(R::Esp)+0x10u),0,4u,true,false);
 goto L41343898;
L41343898: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343898u,cpu,fp,flags); /* movss dword ptr [esp + 0x24], xmm0 */ xmm_store((g(R::Esp)+0x24u),0,4u,true,false);
 goto L4134389E;
L4134389E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134389Eu,cpu,fp,flags); /* lea eax, [esp + 0x24] */ set(R::Eax,(g(R::Esp)+0x24u));
 goto L413438A2;
L413438A2: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438A2u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413438A5;
L413438A5: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438A5u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413438A5u);
 goto L413438AA;
L413438AA: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438AAu,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x10] */ xmm_load((g(R::Esp)+0x10u),0,4u,true,false);
 goto L413438B0;
L413438B0: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438B0u,cpu,fp,flags); /* cmp ax, 2 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x2u;compare(left,right,16);}
 goto L413438B4;
L413438B4: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438B4u,cpu,fp,flags); /* je 0x413438d4 */ if(equal())goto L413438D4;goto L413438B6;
L413438B6: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438B6u,cpu,fp,flags); /* movss dword ptr [esp + 0x24], xmm0 */ xmm_store((g(R::Esp)+0x24u),0,4u,true,false);
 goto L413438BC;
L413438BC: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438BCu,cpu,fp,flags); /* lea eax, [esp + 0x24] */ set(R::Eax,(g(R::Esp)+0x24u));
 goto L413438C0;
L413438C0: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438C0u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413438C3;
L413438C3: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438C3u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413438C3u);
 goto L413438C8;
L413438C8: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438C8u,cpu,fp,flags); /* movss xmm1, dword ptr [esp + 0x10] */ xmm_load((g(R::Esp)+0x10u),1,4u,true,false);
 goto L413438CE;
L413438CE: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438CEu,cpu,fp,flags); /* cmp ax, 1 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x1u;compare(left,right,16);}
 goto L413438D2;
L413438D2: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438D2u,cpu,fp,flags); /* jne 0x413438d7 */ if(!equal())goto L413438D7;goto L413438D4;
L413438D4: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438D4u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413438D7;
L413438D7: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438D7u,cpu,fp,flags); /* movsd xmm0, qword ptr [0x4206cdc8] */ xmm_load((0x4206CDC8u),0,8u,false,false);
 goto L413438DF;
L413438DF: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438DFu,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,8u,true,false);
 goto L413438E5;
L413438E5: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438E5u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413438E8;
L413438E8: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438E8u,cpu,fp,flags); /* cvtss2sd xmm0, xmm1 */ numeric(0x413438E8u,Op::Cvtss2sd,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413438EC;
L413438EC: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438ECu,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413438F1;
L413438F1: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438F1u,cpu,fp,flags); /* call 0x42031040 */ invoke(Algorithm::Fmod,0x413438F1u);
 goto L413438F6;
L413438F6: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438F6u,cpu,fp,flags); /* fstp dword ptr [esp + 0x44] */ numeric(0x413438F6u,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x44u),true);
 goto L413438FA;
L413438FA: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x413438FAu,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x44] */ xmm_load((g(R::Esp)+0x44u),0,4u,true,false);
 goto L41343900;
L41343900: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343900u,cpu,fp,flags); /* movaps xmm1, xmm0 */ fp.copy_field(xmm(1),0,xmm(0),0,16);
 goto L41343903;
L41343903: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343903u,cpu,fp,flags); /* addss xmm1, dword ptr [0x4206cdd0] */ numeric(0x41343903u,Op::Addss,1u,0u,Kind::CapturedMemory,(0x4206CDD0u),false,4u);
 goto L4134390B;
L4134390B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134390Bu,cpu,fp,flags); /* movss xmm2, dword ptr [0x4206cdd4] */ xmm_load((0x4206CDD4u),2,4u,false,false);
 goto L41343913;
L41343913: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343913u,cpu,fp,flags); /* cmpltss xmm2, xmm0 */ numeric(0x41343913u,Op::CmpLtSs,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41343918;
L41343918: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343918u,cpu,fp,flags); /* andps xmm1, xmm2 */ bit_register(1,2,Bits::And);
 goto L4134391B;
L4134391B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134391Bu,cpu,fp,flags); /* andnps xmm2, xmm0 */ bit_register(2,0,Bits::AndNot);
 goto L4134391E;
L4134391E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134391Eu,cpu,fp,flags); /* orps xmm2, xmm1 */ bit_register(2,1,Bits::Or);
 goto L41343921;
L41343921: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343921u,cpu,fp,flags); /* movaps xmm1, xmm2 */ fp.copy_field(xmm(1),0,xmm(2),0,16);
 goto L41343924;
L41343924: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343924u,cpu,fp,flags); /* addss xmm1, dword ptr [0x4206cdd8] */ numeric(0x41343924u,Op::Addss,1u,0u,Kind::CapturedMemory,(0x4206CDD8u),false,4u);
 goto L4134392C;
L4134392C: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134392Cu,cpu,fp,flags); /* movaps xmm0, xmm2 */ fp.copy_field(xmm(0),0,xmm(2),0,16);
 goto L4134392F;
L4134392F: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134392Fu,cpu,fp,flags); /* cmpltss xmm0, dword ptr [0x4206cddc] */ numeric(0x4134392Fu,Op::CmpLtSs,0u,0u,Kind::CapturedMemory,(0x4206CDDCu),false,4u);
 goto L41343938;
L41343938: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343938u,cpu,fp,flags); /* andps xmm1, xmm0 */ bit_register(1,0,Bits::And);
 goto L4134393B;
L4134393B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134393Bu,cpu,fp,flags); /* andnps xmm0, xmm2 */ bit_register(0,2,Bits::AndNot);
 goto L4134393E;
L4134393E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134393Eu,cpu,fp,flags); /* orps xmm0, xmm1 */ bit_register(0,1,Bits::Or);
 goto L41343941;
L41343941: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343941u,cpu,fp,flags); /* movups xmm7, xmmword ptr [esp + 0x30] */ xmm_load((g(R::Esp)+0x30u),7,16u,true,false);
 goto L41343946;
L41343946: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343946u,cpu,fp,flags); /* jmp 0x41343515 */ goto L41343515;
L4134394B: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134394Bu,cpu,fp,flags); /* add esp, 0x6c */ {const U left=g(R::Esp),right=0x6Cu,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L4134394E;
L4134394E: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134394Eu,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L4134394F;
L4134394F: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x4134394Fu,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
 goto L41343950;
L41343950: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343950u,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());
 goto L41343951;
L41343951: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343951u,cpu,fp,flags); /* pop ebp */ set(R::Ebp,cpu.pop_word());
 goto L41343952;
L41343952: FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(0x41343952u,cpu,fp,flags); /* ret 4 */ cpu.return_from_closed(parent.return_eip,4);return;
 }
};
}
void generate_candidate_context_history_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistoryGeneratorSharedNativeComponents& c){HistoryGeneratorSource(call,cpu,fp,flags,c).run();}
void generate_candidate_context_history_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistoryGeneratorSourceNativeComponents& c){HistoryGeneratorSource(call,cpu,fp,flags,c.common,&c.growth).run();}
void generate_candidate_context_history_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistoryGeneratorSourceNativeComponents& c,NativeFmodSharedNativeComponents& fmod){HistoryGeneratorSource(call,cpu,fp,flags,c.common,&c.growth,&fmod).run();}
}
