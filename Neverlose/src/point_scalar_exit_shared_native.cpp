#include "fc/point_scalar_exit_shared_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_native_cookie.hpp"
#include "fc/candidate_filter_native.hpp"
#include "fc/scalar_primary_trace_native.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>

#ifndef FC_SCALAR_EXIT_SHARED_NATIVE_TRACE
#define FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
enum class Algorithm {Contents,Entity,Class,Client};
// Capture the four selected lanes before the single destination write. Unused
// source bytes remain lazy, including when both register operands alias.
void exit_shuffle_lanes(CandidateNativeFpState& fp,U destination,U source,U control){
 std::array<std::uint8_t,16> result{};
 for(U lane=0;lane<4;++lane){const U selected=(control>>(lane*2))&3u;const auto bytes=fp.read_field({Field::XmmRegister,std::uint8_t(lane<2?destination:source)},selected*4,4);for(U n=0;n<4;++n)result[lane*4+n]=bytes.bytes[n];}
 fp.write_field({Field::XmmRegister,std::uint8_t(destination)},0,result);
}
class ExitSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
 CandidateNativeConditionState& flags;PointScalarExitSharedNativeComponents& c;
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U a,U n,bool stack){const auto bytes=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(bytes.size()!=n)unsupported("scalar exit short integer operand");U value=0;for(U i=0;i<n;++i)value|=U(bytes[i])<<(i*8);return value;}
 void store(U a,U value,U n,bool stack){std::array<std::uint8_t,4> bytes{};for(U i=0;i<n;++i)bytes[i]=static_cast<std::uint8_t>(value>>(i*8));if(stack)cpu.write_stack_bytes(a,{bytes.data(),n});else cpu.storage().write_bytes(a,{bytes.data(),n});}
 void arithmetic(U a,U b,U result,bool addition,U width=32,U borrow=0,U written=All){const U mask=width==32?0xFFFFFFFFu:((U(1)<<width)-1),sign=U(1)<<(width-1);a&=mask;b&=mask;result&=mask;const bool carry=addition?W(a)+b>mask:W(a)<W(b)+borrow;const bool overflow=addition?((~(a^b)&(a^result)&sign)!=0):(((a^b)&(a^result)&sign)!=0);const U value=(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|((result&sign)?SF:0)|((a^b^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0);flags.apply({written,value&written,0});}
 void compare(U a,U b,U width){arithmetic(a,b,a-b,false,width);}
 void logical(U value,U width=32){value&=width==32?0xFFFFFFFFu:((U(1)<<width)-1);const U sign=U(1)<<(width-1);flags.apply({All&~AF,(value==0?ZF:0)|((value&sign)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});}
 void rotate(R r,U count,bool left){count&=31;if(!count)return;const U value=g(r),result=left?std::rotl(value,static_cast<int>(count)):std::rotr(value,static_cast<int>(count));set(r,result);flags.apply({count==1?CF|OF:CF,(left?(result&1u):((result>>31)&1u))|(count==1?((left?((result>>31)^(result&1u)):((result>>31)^((result>>30)&1u)))<<11):0),count==1?0:OF});}
 bool equal(){return flags.read(ZF)!=0;}bool above(){return flags.read(CF|ZF)==0;}bool below(){return flags.read(CF)!=0;}bool below_equal(){return flags.read(CF|ZF)!=0;}bool sign(){return flags.read(SF)!=0;}bool greater(){const U f=flags.read(ZF|SF|OF);return !(f&ZF)&&bool(f&SF)==bool(f&OF);}bool greater_equal(){const U f=flags.read(SF|OF);return bool(f&SF)==bool(f&OF);}bool less_equal(){const U f=flags.read(ZF|SF|OF);return bool(f&ZF)||bool(f&SF)!=bool(f&OF);}
 static Key xmm(U index){return {Field::XmmRegister,static_cast<std::uint8_t>(index)};}
 static void aligned(U address){if(address&15u)unsupported("scalar exit legacy packed memory requires16-byte alignment");}
 CandidateNativeFpBytes capture(U address,U count,bool stack){const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);if(bytes.size()!=count)unsupported("scalar exit short FP operand");CandidateNativeFpBytes out{};out.size=static_cast<std::uint8_t>(count);for(U n=0;n<count;++n)out.bytes[n]=bytes[n];return out;}
 void xmm_load(U address,U destination,U count,bool stack,bool packed){if(packed)aligned(address);const auto low=capture(address,count,stack);std::array<std::uint8_t,16> out{};for(U n=0;n<count;++n)out[n]=low.bytes[n];fp.write_field(xmm(destination),0,out);}
 void xmm_store(U address,U source,U count,bool stack,bool packed){if(packed)aligned(address);const auto value=fp.read_field(xmm(source),0,count);if(stack)cpu.write_stack_bytes(address,{value.bytes.data(),count});else cpu.storage().write_bytes(address,{value.bytes.data(),count});}
 void shuffle(U destination,U source,U control){exit_shuffle_lanes(fp,destination,source,control);}
 void numeric(U site,Op opcode,U destination,U source,Kind kind,U token=0,bool stack=false,U width=4){
  CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;request.xmm_destination=static_cast<std::uint8_t>(destination);request.xmm_source=static_cast<std::uint8_t>(source);request.operand_kind=kind;
  if(kind==Kind::CapturedMemory){if(width==16)aligned(token);request.captured_operand=capture(token,width,stack);request.origin.memory_token=token;}
  auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();fp.commit_instruction(prepared,flags);
  if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("scalar exit FP exception delivered; native OS continuation unavailable");
 }
 void invoke(Algorithm kind,U site,U size=5,U table=0,U target=0){const auto call=cpu.begin_call(site,size);CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);const auto& before=joint.context().entry_fp;
 switch(kind){case Algorithm::Contents:c.effects.contents_virtual00_from_target(entry,before,table,target);break;case Algorithm::Entity:c.effects.entity_list_virtual0c_from_target(entry,before,table,target);break;case Algorithm::Class:c.effects.class_virtual08_from_target(entry,before,table,target);break;case Algorithm::Client:c.effects.client_check_from_target(entry,before,target);break;}joint.complete();}
 void filter(U site){const auto call=cpu.begin_call(site,5);construct_candidate_filter_with_abi_ordinary(call,cpu);}
 void primary(U site){const auto call=cpu.begin_call(site,5);trace_scalar_primary_4136ffa0_with_abi_ordinary(call,cpu,fp,flags,c.primary);}
 void convert(U site){CandidateNativeFpInstruction request{};request.opcode=Op::Cvttss2si;request.origin.evidence_instruction=site;request.xmm_destination=0;request.xmm_source=0;request.operand_kind=Kind::XmmRegister;auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();if(prepared.writeback()==CandidateNativeFpWriteback::Produced){const auto result=prepared.result_bytes();if(result.size!=4)unsupported("exit invalid integer result");U value=0;for(U n=0;n<4;++n)value|=U(result.bytes[n])<<(n*8);set(R::Ebp,value);}fp.commit_instruction(prepared,flags);if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("exit FP exception delivered");}
 void cookie(U site){const auto call=cpu.begin_call(site,5);check_candidate_cookie_with_abi_ordinary(call,cpu,flags);}
public:
 ExitSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,PointScalarExitSharedNativeComponents& c):parent(call),cpu(cpu),fp(fp),flags(flags),c(c){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("exit entry ESP differs from issued CALL");}
 void run(){goto L413715B0;
L413715B0: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715B0u,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L413715B1;
L413715B1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715B1u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L413715B2;
L413715B2: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715B2u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L413715B3;
L413715B3: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715B3u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L413715B4;
L413715B4: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715B4u,cpu,fp,flags); /* sub esp, 0x64 */ {const U left=g(R::Esp),right=0x64u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413715B7;
L413715B7: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715B7u,cpu,fp,flags); /* mov esi, ecx */ cpu.reg(R::Esi)=cpu.reg(R::Ecx);
 goto L413715B9;
L413715B9: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715B9u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x7c] */ set(R::Ecx,load((g(R::Esp)+0x7Cu),4u,true));
 goto L413715BD;
L413715BD: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715BDu,cpu,fp,flags); /* mov edx, dword ptr [esp + 0x78] */ set(R::Edx,load((g(R::Esp)+0x78u),4u,true));
 goto L413715C1;
L413715C1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715C1u,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x84] */ xmm_load((g(R::Esp)+0x84u),0,4u,true,false);
 goto L413715CA;
L413715CA: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715CAu,cpu,fp,flags); /* mov eax, dword ptr [0x42262700] */ set(R::Eax,load((0x42262700u),4u,false));
 goto L413715CF;
L413715CF: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715CFu,cpu,fp,flags); /* xor eax, esp */ {const U left=g(R::Eax),right=g(R::Esp),result=left^right;set(R::Eax,result);logical(result,32);}
 goto L413715D1;
L413715D1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715D1u,cpu,fp,flags); /* mov dword ptr [esp + 0x60], eax */ store((g(R::Esp)+0x60u),g(R::Eax),4u,true);
 goto L413715D5;
L413715D5: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715D5u,cpu,fp,flags); /* movss xmm1, dword ptr [ecx + 8] */ xmm_load((g(R::Ecx)+0x8u),1,4u,false,false);
 goto L413715DA;
L413715DA: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715DAu,cpu,fp,flags); /* movss dword ptr [esp + 8], xmm1 */ xmm_store((g(R::Esp)+0x8u),1,4u,true,false);
 goto L413715E0;
L413715E0: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715E0u,cpu,fp,flags); /* movsd xmm1, qword ptr [ecx] */ xmm_load((g(R::Ecx)),1,8u,false,false);
 goto L413715E4;
L413715E4: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715E4u,cpu,fp,flags); /* movups xmmword ptr [esp + 0x24], xmm1 */ xmm_store((g(R::Esp)+0x24u),1,16u,true,false);
 goto L413715E9;
L413715E9: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715E9u,cpu,fp,flags); /* mulss xmm0, dword ptr [0x4206cdf4] */ numeric(0x413715E9u,Op::Mulss,0u,0u,Kind::CapturedMemory,(0x4206CDF4u),false,4u);
 goto L413715F1;
L413715F1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715F1u,cpu,fp,flags); /* cvttss2si ebp, xmm0 */ convert(0x413715F1u);
 goto L413715F5;
L413715F5: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715F5u,cpu,fp,flags); /* mov eax, dword ptr [edx + 8] */ set(R::Eax,load((g(R::Edx)+0x8u),4u,false));
 goto L413715F8;
L413715F8: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715F8u,cpu,fp,flags); /* mov dword ptr [esp + 0x5c], eax */ store((g(R::Esp)+0x5Cu),g(R::Eax),4u,true);
 goto L413715FC;
L413715FC: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413715FCu,cpu,fp,flags); /* movsd xmm0, qword ptr [edx] */ xmm_load((g(R::Edx)),0,8u,false,false);
 goto L41371600;
L41371600: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371600u,cpu,fp,flags); /* movsd qword ptr [esp + 0x54], xmm0 */ xmm_store((g(R::Esp)+0x54u),0,8u,true,false);
 goto L41371606;
L41371606: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371606u,cpu,fp,flags); /* mov eax, 0xeea34b2f */ set(R::Eax,0xEEA34B2Fu);
 goto L4137160B;
L4137160B: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137160Bu,cpu,fp,flags); /* ror eax, 0xd */ rotate(R::Eax,0xDu,false);
 goto L4137160E;
L4137160E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137160Eu,cpu,fp,flags); /* ror edx, 0x20 */ rotate(R::Edx,0x20u,false);
 goto L41371611;
L41371611: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371611u,cpu,fp,flags); /* ror edx, 0x20 */ rotate(R::Edx,0x20u,false);
 goto L41371614;
L41371614: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371614u,cpu,fp,flags); /* rol eax, 1 */ rotate(R::Eax,0x1u,true);
 goto L41371617;
L41371617: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371617u,cpu,fp,flags); /* add eax, 0x530155d7 */ {const U left=g(R::Eax),right=0x530155D7u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L4137161C;
L4137161C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137161Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137161D;
L4137161D: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137161Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137161E;
L4137161E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137161Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137161F;
L4137161F: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137161Fu,cpu,fp,flags); /* mov dword ptr [esp + 4], eax */ store((g(R::Esp)+0x4u),g(R::Eax),4u,true);
 goto L41371623;
L41371623: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371623u,cpu,fp,flags); /* cmp byte ptr [esi + 0x1b], 0 */ {const U left=load((g(R::Esi)+0x1Bu),1u,false),right=0x0u;compare(left,right,8);}
 goto L41371627;
L41371627: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371627u,cpu,fp,flags); /* jne 0x41371646 */ if(!equal())goto L41371646;goto L41371629;
L41371629: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371629u,cpu,fp,flags); /* mov eax, 0xa686bdcf */ set(R::Eax,0xA686BDCFu);
 goto L4137162E;
L4137162E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137162Eu,cpu,fp,flags); /* add eax, 0x72c32eff */ {const U left=g(R::Eax),right=0x72C32EFFu,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41371633;
L41371633: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371633u,cpu,fp,flags); /* ror eax, 0xa */ rotate(R::Eax,0xAu,false);
 goto L41371636;
L41371636: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371636u,cpu,fp,flags); /* rol eax, 0x1d */ rotate(R::Eax,0x1Du,true);
 goto L41371639;
L41371639: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371639u,cpu,fp,flags); /* xor eax, 0x2670ca4f */ {const U left=g(R::Eax),right=0x2670CA4Fu,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L4137163E;
L4137163E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137163Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137163F;
L4137163F: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137163Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371640;
L41371640: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371640u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371641;
L41371641: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371641u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371642;
L41371642: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371642u,cpu,fp,flags); /* or dword ptr [esp + 4], eax */ {const U left=load((g(R::Esp)+0x4u),4u,true),right=g(R::Eax),result=left|right;store((g(R::Esp)+0x4u),result,4u,true);logical(result,32);}
 goto L41371646;
L41371646: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371646u,cpu,fp,flags); /* xor edi, edi */ {set(R::Edi,0);logical(0,32);}
 goto L41371648;
L41371648: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371648u,cpu,fp,flags); /* test ebp, ebp */ {const U left=g(R::Ebp),right=g(R::Ebp),result=left&right;logical(result,32);}
 goto L4137164A;
L4137164A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137164Au,cpu,fp,flags); /* js 0x41371c06 */ if(sign())goto L41371C06;goto L41371650;
L41371650: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371650u,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 8] */ xmm_load((g(R::Esp)+0x8u),0,4u,true,false);
 goto L41371656;
L41371656: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371656u,cpu,fp,flags); /* mulss xmm0, dword ptr [0x4205a580] */ numeric(0x41371656u,Op::Mulss,0u,0u,Kind::CapturedMemory,(0x4205A580u),false,4u);
 goto L4137165E;
L4137165E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137165Eu,cpu,fp,flags); /* movss dword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,4u,true,false);
 goto L41371664;
L41371664: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371664u,cpu,fp,flags); /* movups xmm0, xmmword ptr [esp + 0x24] */ xmm_load((g(R::Esp)+0x24u),0,16u,true,false);
 goto L41371669;
L41371669: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371669u,cpu,fp,flags); /* mulps xmm0, xmmword ptr [0x4206db80] */ numeric(0x41371669u,Op::Mulps,0u,0u,Kind::CapturedMemory,(0x4206DB80u),false,16u);
 goto L41371670;
L41371670: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371670u,cpu,fp,flags); /* movups xmmword ptr [esp + 0x24], xmm0 */ xmm_store((g(R::Esp)+0x24u),0,16u,true,false);
 goto L41371675;
L41371675: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371675u,cpu,fp,flags); /* lea eax, [ebp + 1] */ set(R::Eax,(g(R::Ebp)+0x1u));
 goto L41371678;
L41371678: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371678u,cpu,fp,flags); /* mov dword ptr [esp + 0x18], eax */ store((g(R::Esp)+0x18u),g(R::Eax),4u,true);
 goto L4137167C;
L4137167C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137167Cu,cpu,fp,flags); /* mov bl, 1 */ cpu.reg(R::Ebx).write_masked(0xFFu,(0x1u));
 goto L4137167E;
L4137167E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137167Eu,cpu,fp,flags); /* xor ecx, ecx */ {set(R::Ecx,0);logical(0,32);}
 goto L41371680;
L41371680: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371680u,cpu,fp,flags); /* mov dword ptr [esp], esi */ store((g(R::Esp)),g(R::Esi),4u,true);
 goto L41371683;
L41371683: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371683u,cpu,fp,flags); /* mov dword ptr [esp + 0x1c], ebp */ store((g(R::Esp)+0x1Cu),g(R::Ebp),4u,true);
 goto L41371687;
L41371687: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371687u,cpu,fp,flags); /* jmp 0x413716b2 */ goto L413716B2;
L41371689: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371689u,cpu,fp,flags); /* cmp byte ptr [ebp + 0x37], 0 */ {const U left=load((g(R::Ebp)+0x37u),1u,false),right=0x0u;compare(left,right,8);}
 goto L4137168D;
L4137168D: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137168Du,cpu,fp,flags); /* je 0x41371c42 */ if(equal())goto L41371C42;goto L41371693;
L41371693: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371693u,cpu,fp,flags); /* mov esi, dword ptr [esp] */ set(R::Esi,load((g(R::Esp)),4u,true));
 goto L41371696;
L41371696: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371696u,cpu,fp,flags); /* mov ebp, dword ptr [esp + 0x1c] */ set(R::Ebp,load((g(R::Esp)+0x1Cu),4u,true));
 goto L4137169A;
L4137169A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137169Au,cpu,fp,flags); /* mov eax, dword ptr [esp + 0x20] */ set(R::Eax,load((g(R::Esp)+0x20u),4u,true));
 goto L4137169E;
L4137169E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137169Eu,cpu,fp,flags); /* cmp eax, ebp */ {const U left=g(R::Eax),right=g(R::Ebp);compare(left,right,32);}
 goto L413716A0;
L413716A0: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716A0u,cpu,fp,flags); /* lea eax, [eax + 1] */ set(R::Eax,(g(R::Eax)+0x1u));
 goto L413716A3;
L413716A3: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716A3u,cpu,fp,flags); /* setl bl */ cpu.reg(R::Ebx).write_masked(0xFFu,(!greater_equal()?1u:0u));
 goto L413716A6;
L413716A6: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716A6u,cpu,fp,flags); /* mov ecx, eax */ cpu.reg(R::Ecx)=cpu.reg(R::Eax);
 goto L413716A8;
L413716A8: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716A8u,cpu,fp,flags); /* cmp dword ptr [esp + 0x18], eax */ {const U left=load((g(R::Esp)+0x18u),4u,true),right=g(R::Eax);compare(left,right,32);}
 goto L413716AC;
L413716AC: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716ACu,cpu,fp,flags); /* je 0x41371c46 */ if(equal())goto L41371C46;goto L413716B2;
L413716B2: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716B2u,cpu,fp,flags); /* mov dword ptr [esp + 0x20], ecx */ store((g(R::Esp)+0x20u),g(R::Ecx),4u,true);
 goto L413716B6;
L413716B6: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716B6u,cpu,fp,flags); /* mov dword ptr [esp + 0x14], ebx */ store((g(R::Esp)+0x14u),g(R::Ebx),4u,true);
 goto L413716BA;
L413716BA: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716BAu,cpu,fp,flags); /* mov eax, dword ptr [esp + 0x5c] */ set(R::Eax,load((g(R::Esp)+0x5Cu),4u,true));
 goto L413716BE;
L413716BE: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716BEu,cpu,fp,flags); /* mov dword ptr [esp + 0x50], eax */ store((g(R::Esp)+0x50u),g(R::Eax),4u,true);
 goto L413716C2;
L413716C2: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716C2u,cpu,fp,flags); /* movsd xmm0, qword ptr [esp + 0x54] */ xmm_load((g(R::Esp)+0x54u),0,8u,true,false);
 goto L413716C8;
L413716C8: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716C8u,cpu,fp,flags); /* movsd qword ptr [esp + 0x48], xmm0 */ xmm_store((g(R::Esp)+0x48u),0,8u,true,false);
 goto L413716CE;
L413716CE: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716CEu,cpu,fp,flags); /* movups xmm1, xmmword ptr [esp + 0x24] */ xmm_load((g(R::Esp)+0x24u),1,16u,true,false);
 goto L413716D3;
L413716D3: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716D3u,cpu,fp,flags); /* addps xmm0, xmm1 */ numeric(0x413716D3u,Op::Addps,0u,1u,Kind::XmmRegister,0u,false,16u);
 goto L413716D6;
L413716D6: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716D6u,cpu,fp,flags); /* movlps qword ptr [esp + 0x54], xmm0 */ xmm_store((g(R::Esp)+0x54u),0,8u,true,false);
 goto L413716DB;
L413716DB: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716DBu,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x5c] */ xmm_load((g(R::Esp)+0x5Cu),0,4u,true,false);
 goto L413716E1;
L413716E1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716E1u,cpu,fp,flags); /* addss xmm0, dword ptr [esp + 8] */ numeric(0x413716E1u,Op::Addss,0u,0u,Kind::CapturedMemory,(g(R::Esp)+0x8u),true,4u);
 goto L413716E7;
L413716E7: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716E7u,cpu,fp,flags); /* movss dword ptr [esp + 0x5c], xmm0 */ xmm_store((g(R::Esp)+0x5Cu),0,4u,true,false);
 goto L413716ED;
L413716ED: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716EDu,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L413716F3;
L413716F3: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716F3u,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L413716F9;
L413716F9: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716F9u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413716FF;
L413716FF: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413716FFu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41371705;
L41371705: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371705u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L4137170B;
L4137170B: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137170Bu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L4137170E;
L4137170E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137170Eu,cpu,fp,flags); /* mov eax, 0x5c590233 */ set(R::Eax,0x5C590233u);
 goto L41371713;
L41371713: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371713u,cpu,fp,flags); /* rol eax, 2 */ rotate(R::Eax,0x2u,true);
 goto L41371716;
L41371716: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371716u,cpu,fp,flags); /* ror edx, 0x20 */ rotate(R::Edx,0x20u,false);
 goto L41371719;
L41371719: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371719u,cpu,fp,flags); /* add eax, 0x14f49d38 */ {const U left=g(R::Eax),right=0x14F49D38u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L4137171E;
L4137171E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137171Eu,cpu,fp,flags); /* sub eax, 0x36fb11ba */ {const U left=g(R::Eax),right=0x36FB11BAu,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L41371723;
L41371723: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371723u,cpu,fp,flags); /* rol eax, 0xb */ rotate(R::Eax,0xBu,true);
 goto L41371726;
L41371726: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371726u,cpu,fp,flags); /* add eax, 0x135da686 */ {const U left=g(R::Eax),right=0x135DA686u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L4137172B;
L4137172B: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137172Bu,cpu,fp,flags); /* ror eax, 3 */ rotate(R::Eax,0x3u,false);
 goto L4137172E;
L4137172E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137172Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137172F;
L4137172F: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137172Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371730;
L41371730: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371730u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371731;
L41371731: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371731u,cpu,fp,flags); /* mov dword ptr [esp + 0x34], eax */ store((g(R::Esp)+0x34u),g(R::Eax),4u,true);
 goto L41371735;
L41371735: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371735u,cpu,fp,flags); /* cmp dword ptr [esp + 0x34], ecx */ {const U left=load((g(R::Esp)+0x34u),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L41371739;
L41371739: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371739u,cpu,fp,flags); /* je 0x41371769 */ if(!(equal()))unsupported("exit opaque alternative at41371739");goto L41371769;
L41371769: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371769u,cpu,fp,flags); /* mov eax, 0x83844a57 */ set(R::Eax,c.operands.instruction_operand_word(0x4137176Au));
 goto L4137176E;
L4137176E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137176Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137176F;
L4137176F: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137176Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371770;
L41371770: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371770u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371771;
L41371771: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371771u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371772;
L41371772: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371772u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371773;
L41371773: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371773u,cpu,fp,flags); /* ror edx, 0x20 */ rotate(R::Edx,0x20u,false);
 goto L41371776;
L41371776: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371776u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371777;
L41371777: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371777u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371778;
L41371778: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371778u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371779;
L41371779: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371779u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137177A;
L4137177A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137177Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137177B;
L4137177B: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137177Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137177C;
L4137177C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137177Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137177D;
L4137177D: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137177Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137177E;
L4137177E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137177Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137177F;
L4137177F: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137177Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371780;
L41371780: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371780u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371781;
L41371781: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371781u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371782;
L41371782: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371782u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371783;
L41371783: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371783u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371784;
L41371784: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371784u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371785;
L41371785: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371785u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371786;
L41371786: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371786u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371787;
L41371787: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371787u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371788;
L41371788: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371788u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371789;
L41371789: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371789u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137178A;
L4137178A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137178Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137178B;
L4137178B: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137178Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137178C;
L4137178C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137178Cu,cpu,fp,flags); /* mov dword ptr [esp + 0x34], eax */ store((g(R::Esp)+0x34u),g(R::Eax),4u,true);
 goto L41371790;
L41371790: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371790u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x34] */ set(R::Ecx,load((g(R::Esp)+0x34u),4u,true));
 goto L41371794;
L41371794: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371794u,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L41371796;
L41371796: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371796u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L41371798;
L41371798: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371798u,cpu,fp,flags); /* push dword ptr [esp + 8] */ cpu.push_word(load((g(R::Esp)+0x8u),4u,true));
 goto L4137179C;
L4137179C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137179Cu,cpu,fp,flags); /* lea edx, [esp + 0x5c] */ set(R::Edx,(g(R::Esp)+0x5Cu));
 goto L413717A0;
L413717A0: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717A0u,cpu,fp,flags); /* push edx */ cpu.push_word(g(R::Edx));
 goto L413717A1;
L413717A1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717A1u,cpu,fp,flags); /* call dword ptr [eax] */ {const U table=g(R::Eax),target=load(table+0x0u,4,false);invoke(Algorithm::Contents,0x413717A1u,2u,table,target);}
 goto L413717A3;
L413717A3: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717A3u,cpu,fp,flags); /* mov ebp, eax */ cpu.reg(R::Ebp)=cpu.reg(R::Eax);
 goto L413717A5;
L413717A5: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717A5u,cpu,fp,flags); /* test edi, edi */ {const U left=g(R::Edi),right=g(R::Edi),result=left&right;logical(result,32);}
 goto L413717A7;
L413717A7: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717A7u,cpu,fp,flags); /* cmove edi, eax */ {const U source=g(R::Eax);if(equal())set(R::Edi,source);}
 goto L413717AA;
L413717AA: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717AAu,cpu,fp,flags); /* mov eax, 0xe50caa2c */ set(R::Eax,0xE50CAA2Cu);
 goto L413717AF;
L413717AF: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717AFu,cpu,fp,flags); /* sub eax, 0x54067bff */ {const U left=g(R::Eax),right=0x54067BFFu,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L413717B4;
L413717B4: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717B4u,cpu,fp,flags); /* add eax, 0x74fa11de */ {const U left=g(R::Eax),right=0x74FA11DEu,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413717B9;
L413717B9: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717B9u,cpu,fp,flags); /* ror edx, 0x20 */ rotate(R::Edx,0x20u,false);
 goto L413717BC;
L413717BC: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717BCu,cpu,fp,flags); /* ror edx, 0x20 */ rotate(R::Edx,0x20u,false);
 goto L413717BF;
L413717BF: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717BFu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413717C0;
L413717C0: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717C0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413717C1;
L413717C1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717C1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413717C2;
L413717C2: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717C2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413717C3;
L413717C3: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717C3u,cpu,fp,flags); /* test eax, ebp */ {const U left=g(R::Eax),right=g(R::Ebp),result=left&right;logical(result,32);}
 goto L413717C5;
L413717C5: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717C5u,cpu,fp,flags); /* je 0x413717f0 */ if(equal())goto L413717F0;goto L413717C7;
L413717C7: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717C7u,cpu,fp,flags); /* mov eax, 0x88f46994 */ set(R::Eax,0x88F46994u);
 goto L413717CC;
L413717CC: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717CCu,cpu,fp,flags); /* rol eax, 5 */ rotate(R::Eax,0x5u,true);
 goto L413717CF;
L413717CF: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717CFu,cpu,fp,flags); /* xor eax, 0x4afdf7e2 */ {const U left=g(R::Eax),right=0x4AFDF7E2u,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L413717D4;
L413717D4: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717D4u,cpu,fp,flags); /* xor eax, 0x1470c573 */ {const U left=g(R::Eax),right=0x1470C573u,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L413717D9;
L413717D9: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717D9u,cpu,fp,flags); /* ror ecx, 0x20 */ rotate(R::Ecx,0x20u,false);
 goto L413717DC;
L413717DC: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717DCu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413717DD;
L413717DD: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717DDu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413717DE;
L413717DE: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717DEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413717DF;
L413717DF: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717DFu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413717E0;
L413717E0: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717E0u,cpu,fp,flags); /* test eax, ebp */ {const U left=g(R::Eax),right=g(R::Ebp),result=left&right;logical(result,32);}
 goto L413717E2;
L413717E2: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717E2u,cpu,fp,flags); /* je 0x41371696 */ if(equal())goto L41371696;goto L413717E8;
L413717E8: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717E8u,cpu,fp,flags); /* cmp edi, ebp */ {const U left=g(R::Edi),right=g(R::Ebp);compare(left,right,32);}
 goto L413717EA;
L413717EA: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717EAu,cpu,fp,flags); /* je 0x41371696 */ if(equal())goto L41371696;goto L413717F0;
L413717F0: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717F0u,cpu,fp,flags); /* cmp byte ptr [esi + 0x1b], 0 */ {const U left=load((g(R::Esi)+0x1Bu),1u,false),right=0x0u;compare(left,right,8);}
 goto L413717F4;
L413717F4: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717F4u,cpu,fp,flags); /* je 0x41371810 */ if(equal())goto L41371810;goto L413717F6;
L413717F6: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717F6u,cpu,fp,flags); /* mov ebp, dword ptr [esp + 0x80] */ set(R::Ebp,load((g(R::Esp)+0x80u),4u,true));
 goto L413717FD;
L413717FD: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717FDu,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L413717FE;
L413717FE: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413717FEu,cpu,fp,flags); /* push dword ptr [esi + 0xd4] */ cpu.push_word(load((g(R::Esi)+0xD4u),4u,false));
 goto L41371804;
L41371804: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371804u,cpu,fp,flags); /* jmp 0x4137182e */ goto L4137182E;
L41371810: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371810u,cpu,fp,flags); /* lea esi, [esp + 0x34] */ set(R::Esi,(g(R::Esp)+0x34u));
 goto L41371814;
L41371814: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371814u,cpu,fp,flags); /* mov ecx, esi */ cpu.reg(R::Ecx)=cpu.reg(R::Esi);
 goto L41371816;
L41371816: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371816u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L41371818;
L41371818: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371818u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L4137181A;
L4137181A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137181Au,cpu,fp,flags); /* mov eax, dword ptr [esp + 8] */ set(R::Eax,load((g(R::Esp)+0x8u),4u,true));
 goto L4137181E;
L4137181E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137181Eu,cpu,fp,flags); /* push dword ptr [eax] */ cpu.push_word(load((g(R::Eax)),4u,false));
 goto L41371820;
L41371820: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371820u,cpu,fp,flags); /* call 0x41b7fca0 */ filter(0x41371820u);
 goto L41371825;
L41371825: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371825u,cpu,fp,flags); /* mov ebp, dword ptr [esp + 0x80] */ set(R::Ebp,load((g(R::Esp)+0x80u),4u,true));
 goto L4137182C;
L4137182C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137182Cu,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L4137182D;
L4137182D: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137182Du,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L4137182E;
L4137182E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137182Eu,cpu,fp,flags); /* push dword ptr [esp + 0xc] */ cpu.push_word(load((g(R::Esp)+0xCu),4u,true));
 goto L41371832;
L41371832: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371832u,cpu,fp,flags); /* lea eax, [esp + 0x54] */ set(R::Eax,(g(R::Esp)+0x54u));
 goto L41371836;
L41371836: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371836u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L41371837;
L41371837: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371837u,cpu,fp,flags); /* lea eax, [esp + 0x64] */ set(R::Eax,(g(R::Esp)+0x64u));
 goto L4137183B;
L4137183B: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137183Bu,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L4137183C;
L4137183C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137183Cu,cpu,fp,flags); /* call 0x4136ffa0 */ primary(0x4137183Cu);
 goto L41371841;
L41371841: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371841u,cpu,fp,flags); /* add esp, 0x14 */ {const U left=g(R::Esp),right=0x14u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41371844;
L41371844: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371844u,cpu,fp,flags); /* cmp byte ptr [ebp + 0x37], 0 */ {const U left=load((g(R::Ebp)+0x37u),1u,false),right=0x0u;compare(left,right,8);}
 goto L41371848;
L41371848: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371848u,cpu,fp,flags); /* je 0x41371900 */ if(equal())goto L41371900;goto L4137184E;
L4137184E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137184Eu,cpu,fp,flags); /* mov eax, dword ptr [esp + 0x80] */ set(R::Eax,load((g(R::Esp)+0x80u),4u,true));
 goto L41371855;
L41371855: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371855u,cpu,fp,flags); /* movzx ebp, word ptr [eax + 0x42] */ set(R::Ebp,load((g(R::Eax)+0x42u),2u,false));
 goto L41371859;
L41371859: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371859u,cpu,fp,flags); /* mov eax, 0x6e6c1e36 */ set(R::Eax,0x6E6C1E36u);
 goto L4137185E;
L4137185E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137185Eu,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L41371861;
L41371861: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371861u,cpu,fp,flags); /* add eax, 0x296e9fe4 */ {const U left=g(R::Eax),right=0x296E9FE4u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41371866;
L41371866: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371866u,cpu,fp,flags); /* sub eax, 0x57dabe1a */ {const U left=g(R::Eax),right=0x57DABE1Au,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L4137186B;
L4137186B: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137186Bu,cpu,fp,flags); /* rol eax, 0x11 */ rotate(R::Eax,0x11u,true);
 goto L4137186E;
L4137186E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137186Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4137186F;
L4137186F: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137186Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371870;
L41371870: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371870u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371871;
L41371871: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371871u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371872;
L41371872: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371872u,cpu,fp,flags); /* test eax, ebp */ {const U left=g(R::Eax),right=g(R::Ebp),result=left&right;logical(result,32);}
 goto L41371874;
L41371874: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371874u,cpu,fp,flags); /* mov ebp, dword ptr [esp + 0x80] */ set(R::Ebp,load((g(R::Esp)+0x80u),4u,true));
 goto L4137187B;
L4137187B: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137187Bu,cpu,fp,flags); /* je 0x41371900 */ if(equal())goto L41371900;goto L41371881;
L41371881: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371881u,cpu,fp,flags); /* mov ebx, dword ptr [ebp + 0x4c] */ set(R::Ebx,load((g(R::Ebp)+0x4Cu),4u,false));
 goto L41371884;
L41371884: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371884u,cpu,fp,flags); /* lea esi, [esp + 0x34] */ set(R::Esi,(g(R::Esp)+0x34u));
 goto L41371888;
L41371888: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371888u,cpu,fp,flags); /* mov ecx, esi */ cpu.reg(R::Ecx)=cpu.reg(R::Esi);
 goto L4137188A;
L4137188A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137188Au,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L4137188C;
L4137188C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137188Cu,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L4137188E;
L4137188E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137188Eu,cpu,fp,flags); /* mov eax, dword ptr [esp + 8] */ set(R::Eax,load((g(R::Esp)+0x8u),4u,true));
 goto L41371892;
L41371892: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371892u,cpu,fp,flags); /* push dword ptr [eax] */ cpu.push_word(load((g(R::Eax)),4u,false));
 goto L41371894;
L41371894: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371894u,cpu,fp,flags); /* call 0x41b7fca0 */ filter(0x41371894u);
 goto L41371899;
L41371899: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371899u,cpu,fp,flags); /* mov dword ptr [esp + 0x34], 0x4206dbb4 */ store((g(R::Esp)+0x34u),0x4206DBB4u,4u,true);
 goto L413718A1;
L413718A1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718A1u,cpu,fp,flags); /* mov dword ptr [esp + 0x44], ebx */ store((g(R::Esp)+0x44u),g(R::Ebx),4u,true);
 goto L413718A5;
L413718A5: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718A5u,cpu,fp,flags); /* mov eax, 0xbdfc25b0 */ set(R::Eax,0xBDFC25B0u);
 goto L413718AA;
L413718AA: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718AAu,cpu,fp,flags); /* xor eax, 0x1bb6250 */ {const U left=g(R::Eax),right=0x1BB6250u,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L413718AF;
L413718AF: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718AFu,cpu,fp,flags); /* rol eax, 0x10 */ rotate(R::Eax,0x10u,true);
 goto L413718B2;
L413718B2: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718B2u,cpu,fp,flags); /* add eax, 0x68179349 */ {const U left=g(R::Eax),right=0x68179349u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413718B7;
L413718B7: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718B7u,cpu,fp,flags); /* add eax, 0x5607f07b */ {const U left=g(R::Eax),right=0x5607F07Bu,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413718BC;
L413718BC: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718BCu,cpu,fp,flags); /* jmp 0x413718be */ goto L413718BE;
L413718BE: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718BEu,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L413718BF;
L413718BF: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718BFu,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L413718C0;
L413718C0: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718C0u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L413718C1;
L413718C1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718C1u,cpu,fp,flags); /* push dword ptr [esp + 0x84] */ cpu.push_word(load((g(R::Esp)+0x84u),4u,true));
 goto L413718C8;
L413718C8: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718C8u,cpu,fp,flags); /* lea eax, [esp + 0x64] */ set(R::Eax,(g(R::Esp)+0x64u));
 goto L413718CC;
L413718CC: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718CCu,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L413718CD;
L413718CD: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718CDu,cpu,fp,flags); /* call 0x4136ffa0 */ primary(0x413718CDu);
 goto L413718D2;
L413718D2: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718D2u,cpu,fp,flags); /* add esp, 0x14 */ {const U left=g(R::Esp),right=0x14u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L413718D5;
L413718D5: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718D5u,cpu,fp,flags); /* movss xmm0, dword ptr [0x4205a554] */ xmm_load((0x4205A554u),0,4u,false,false);
 goto L413718DD;
L413718DD: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718DDu,cpu,fp,flags); /* ucomiss xmm0, dword ptr [ebp + 0x2c] */ numeric(0x413718DDu,Op::Ucomiss,0u,0u,Kind::CapturedMemory,(g(R::Ebp)+0x2Cu),false,4u);
 goto L413718E1;
L413718E1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718E1u,cpu,fp,flags); /* ja 0x41371689 */ if(above())goto L41371689;goto L413718E7;
L413718E7: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718E7u,cpu,fp,flags); /* cmp byte ptr [ebp + 0x36], 0 */ {const U left=load((g(R::Ebp)+0x36u),1u,false),right=0x0u;compare(left,right,8);}
 goto L413718EB;
L413718EB: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718EBu,cpu,fp,flags); /* je 0x41371693 */ if(equal())goto L41371693;goto L413718F1;
L413718F1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413718F1u,cpu,fp,flags); /* jmp 0x41371689 */ goto L41371689;
L41371900: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371900u,cpu,fp,flags); /* movss xmm0, dword ptr [0x4205a554] */ xmm_load((0x4205A554u),0,4u,false,false);
 goto L41371908;
L41371908: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371908u,cpu,fp,flags); /* ucomiss xmm0, dword ptr [ebp + 0x2c] */ numeric(0x41371908u,Op::Ucomiss,0u,0u,Kind::CapturedMemory,(g(R::Ebp)+0x2Cu),false,4u);
 goto L4137190C;
L4137190C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137190Cu,cpu,fp,flags); /* ja 0x41371914 */ if(above())goto L41371914;goto L4137190E;
L4137190E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137190Eu,cpu,fp,flags); /* cmp byte ptr [ebp + 0x36], 0 */ {const U left=load((g(R::Ebp)+0x36u),1u,false),right=0x0u;compare(left,right,8);}
 goto L41371912;
L41371912: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371912u,cpu,fp,flags); /* je 0x4137191e */ if(equal())goto L4137191E;goto L41371914;
L41371914: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371914u,cpu,fp,flags); /* cmp byte ptr [ebp + 0x37], 0 */ {const U left=load((g(R::Ebp)+0x37u),1u,false),right=0x0u;compare(left,right,8);}
 goto L41371918;
L41371918: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371918u,cpu,fp,flags); /* je 0x41371a22 */ if(equal())goto L41371A22;goto L4137191E;
L4137191E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137191Eu,cpu,fp,flags); /* mov esi, dword ptr [esp] */ set(R::Esi,load((g(R::Esp)),4u,true));
 goto L41371921;
L41371921: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371921u,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x90] */ set(R::Ebx,load((g(R::Esi)+0x90u),4u,false));
 goto L41371927;
L41371927: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371927u,cpu,fp,flags); /* test ebx, ebx */ {const U left=g(R::Ebx),right=g(R::Ebx),result=left&right;logical(result,32);}
 goto L41371929;
L41371929: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371929u,cpu,fp,flags); /* je 0x41371696 */ if(equal())goto L41371696;goto L4137192F;
L4137192F: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137192Fu,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L41371935;
L41371935: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371935u,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L4137193B;
L4137193B: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137193Bu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41371941;
L41371941: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371941u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41371947;
L41371947: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371947u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L4137194D;
L4137194D: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137194Du,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41371950;
L41371950: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371950u,cpu,fp,flags); /* mov eax, 0xf1a0a4 */ set(R::Eax,0xF1A0A4u);
 goto L41371955;
L41371955: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371955u,cpu,fp,flags); /* ror eax, 0x1e */ rotate(R::Eax,0x1Eu,false);
 goto L41371958;
L41371958: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371958u,cpu,fp,flags); /* ror eax, 0xe */ rotate(R::Eax,0xEu,false);
 goto L4137195B;
L4137195B: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137195Bu,cpu,fp,flags); /* ror eax, 0x1e */ rotate(R::Eax,0x1Eu,false);
 goto L4137195E;
L4137195E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137195Eu,cpu,fp,flags); /* rol eax, 0x1c */ rotate(R::Eax,0x1Cu,true);
 goto L41371961;
L41371961: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371961u,cpu,fp,flags); /* ror edx, 0x20 */ rotate(R::Edx,0x20u,false);
 goto L41371964;
L41371964: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371964u,cpu,fp,flags); /* add eax, 0x1481fc6f */ {const U left=g(R::Eax),right=0x1481FC6Fu,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41371969;
L41371969: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371969u,cpu,fp,flags); /* ror eax, 0x14 */ rotate(R::Eax,0x14u,false);
 goto L4137196C;
L4137196C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137196Cu,cpu,fp,flags); /* sub eax, 0x20035951 */ {const U left=g(R::Eax),right=0x20035951u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L41371971;
L41371971: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371971u,cpu,fp,flags); /* jmp 0x41371973 */ goto L41371973;
L41371973: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371973u,cpu,fp,flags); /* mov dword ptr [esp + 0x34], eax */ store((g(R::Esp)+0x34u),g(R::Eax),4u,true);
 goto L41371977;
L41371977: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371977u,cpu,fp,flags); /* cmp dword ptr [esp + 0x34], ecx */ {const U left=load((g(R::Esp)+0x34u),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L4137197B;
L4137197B: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x4137197Bu,cpu,fp,flags); /* je 0x413719a2 */ if(!(equal()))unsupported("exit opaque alternative at4137197B");goto L413719A2;
L413719A2: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719A2u,cpu,fp,flags); /* mov eax, 0x8be1efe9 */ set(R::Eax,c.operands.instruction_operand_word(0x413719A3u));
 goto L413719A7;
L413719A7: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719A7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719A8;
L413719A8: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719A8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719A9;
L413719A9: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719A9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719AA;
L413719AA: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719AAu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719AB;
L413719AB: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719ABu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719AC;
L413719AC: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719ACu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719AD;
L413719AD: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719ADu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719AE;
L413719AE: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719AEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719AF;
L413719AF: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719AFu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719B0;
L413719B0: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719B0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719B1;
L413719B1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719B1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719B2;
L413719B2: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719B2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719B3;
L413719B3: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719B3u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719B4;
L413719B4: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719B4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719B5;
L413719B5: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719B5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719B6;
L413719B6: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719B6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719B7;
L413719B7: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719B7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719B8;
L413719B8: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719B8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719B9;
L413719B9: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719B9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719BA;
L413719BA: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719BAu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719BB;
L413719BB: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719BBu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719BC;
L413719BC: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719BCu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719BD;
L413719BD: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719BDu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719BE;
L413719BE: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719BEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719BF;
L413719BF: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719BFu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719C0;
L413719C0: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719C0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719C1;
L413719C1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719C1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719C2;
L413719C2: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719C2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719C3;
L413719C3: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719C3u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719C4;
L413719C4: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719C4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413719C5;
L413719C5: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719C5u,cpu,fp,flags); /* mov dword ptr [esp + 0x34], eax */ store((g(R::Esp)+0x34u),g(R::Eax),4u,true);
 goto L413719C9;
L413719C9: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719C9u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x34] */ set(R::Ecx,load((g(R::Esp)+0x34u),4u,true));
 goto L413719CD;
L413719CD: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719CDu,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L413719CF;
L413719CF: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719CFu,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L413719D1;
L413719D1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719D1u,cpu,fp,flags); /* call dword ptr [eax + 0xc] */ {const U table=g(R::Eax),target=load(table+0xCu,4,false);invoke(Algorithm::Entity,0x413719D1u,3u,table,target);}
 goto L413719D4;
L413719D4: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719D4u,cpu,fp,flags); /* cmp ebx, eax */ {const U left=g(R::Ebx),right=g(R::Eax);compare(left,right,32);}
 goto L413719D6;
L413719D6: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719D6u,cpu,fp,flags); /* je 0x41371696 */ if(equal())goto L41371696;goto L413719DC;
L413719DC: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719DCu,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x90] */ set(R::Ebx,load((g(R::Esi)+0x90u),4u,false));
 goto L413719E2;
L413719E2: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719E2u,cpu,fp,flags); /* test ebx, ebx */ {const U left=g(R::Ebx),right=g(R::Ebx),result=left&right;logical(result,32);}
 goto L413719E4;
L413719E4: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719E4u,cpu,fp,flags); /* je 0x41371696 */ if(equal())goto L41371696;goto L413719EA;
L413719EA: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719EAu,cpu,fp,flags); /* lea ecx, [ebx + 8] */ set(R::Ecx,(g(R::Ebx)+0x8u));
 goto L413719ED;
L413719ED: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719EDu,cpu,fp,flags); /* mov eax, dword ptr [ebx + 8] */ set(R::Eax,load((g(R::Ebx)+0x8u),4u,false));
 goto L413719F0;
L413719F0: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719F0u,cpu,fp,flags); /* call dword ptr [eax + 8] */ {const U table=g(R::Eax),target=load(table+0x8u,4,false);invoke(Algorithm::Class,0x413719F0u,3u,table,target);}
 goto L413719F3;
L413719F3: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719F3u,cpu,fp,flags); /* mov eax, dword ptr [eax + 8] */ set(R::Eax,load((g(R::Eax)+0x8u),4u,false));
 goto L413719F6;
L413719F6: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719F6u,cpu,fp,flags); /* mov ecx, dword ptr [eax] */ set(R::Ecx,load((g(R::Eax)),4u,false));
 goto L413719F8;
L413719F8: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719F8u,cpu,fp,flags); /* cmp ecx, 0x73614243 */ {const U left=g(R::Ecx),right=0x73614243u;compare(left,right,32);}
 goto L413719FE;
L413719FE: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x413719FEu,cpu,fp,flags); /* je 0x41371afa */ if(equal())goto L41371AFA;goto L41371A04;
L41371A04: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A04u,cpu,fp,flags); /* cmp ecx, 0x65724243 */ {const U left=g(R::Ecx),right=0x65724243u;compare(left,right,32);}
 goto L41371A0A;
L41371A0A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A0Au,cpu,fp,flags); /* jne 0x41371b07 */ if(!equal())goto L41371B07;goto L41371A10;
L41371A10: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A10u,cpu,fp,flags); /* cmp dword ptr [eax + 7], 0x53656c62 */ {const U left=load((g(R::Eax)+0x7u),4u,false),right=0x53656C62u;compare(left,right,32);}
 goto L41371A17;
L41371A17: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A17u,cpu,fp,flags); /* jne 0x41371b07 */ if(!equal())goto L41371B07;goto L41371A1D;
L41371A1D: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A1Du,cpu,fp,flags); /* jmp 0x41371c0a */ goto L41371C0A;
L41371A22: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A22u,cpu,fp,flags); /* mov esi, dword ptr [esp] */ set(R::Esi,load((g(R::Esp)),4u,true));
 goto L41371A25;
L41371A25: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A25u,cpu,fp,flags); /* movzx eax, word ptr [esi + 0x86] */ set(R::Eax,load((g(R::Esi)+0x86u),2u,false));
 goto L41371A2C;
L41371A2C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A2Cu,cpu,fp,flags); /* mov dword ptr [esp + 0x10], eax */ store((g(R::Esp)+0x10u),g(R::Eax),4u,true);
 goto L41371A30;
L41371A30: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A30u,cpu,fp,flags); /* mov eax, 0x16774cd0 */ set(R::Eax,0x16774CD0u);
 goto L41371A35;
L41371A35: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A35u,cpu,fp,flags); /* add eax, 0x37e8c597 */ {const U left=g(R::Eax),right=0x37E8C597u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41371A3A;
L41371A3A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A3Au,cpu,fp,flags); /* rol eax, 7 */ rotate(R::Eax,0x7u,true);
 goto L41371A3D;
L41371A3D: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A3Du,cpu,fp,flags); /* sub eax, 0x69574073 */ {const U left=g(R::Eax),right=0x69574073u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L41371A42;
L41371A42: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A42u,cpu,fp,flags); /* add eax, 0x394e0d4c */ {const U left=g(R::Eax),right=0x394E0D4Cu,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41371A47;
L41371A47: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A47u,cpu,fp,flags); /* jmp 0x41371a49 */ goto L41371A49;
L41371A49: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A49u,cpu,fp,flags); /* mov dword ptr [esp + 0xc], eax */ store((g(R::Esp)+0xCu),g(R::Eax),4u,true);
 goto L41371A4D;
L41371A4D: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A4Du,cpu,fp,flags); /* movzx ebp, word ptr [ebp + 0x42] */ set(R::Ebp,load((g(R::Ebp)+0x42u),2u,false));
 goto L41371A51;
L41371A51: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A51u,cpu,fp,flags); /* mov eax, 0x33c9ab73 */ set(R::Eax,0x33C9AB73u);
 goto L41371A56;
L41371A56: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A56u,cpu,fp,flags); /* ror esi, 0x20 */ rotate(R::Esi,0x20u,false);
 goto L41371A59;
L41371A59: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A59u,cpu,fp,flags); /* sub eax, 0x50904d78 */ {const U left=g(R::Eax),right=0x50904D78u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L41371A5E;
L41371A5E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A5Eu,cpu,fp,flags); /* ror eax, 0x10 */ rotate(R::Eax,0x10u,false);
 goto L41371A61;
L41371A61: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A61u,cpu,fp,flags); /* xor eax, 0x5dfbe3b9 */ {const U left=g(R::Eax),right=0x5DFBE3B9u,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L41371A66;
L41371A66: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A66u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371A67;
L41371A67: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A67u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371A68;
L41371A68: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A68u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371A69;
L41371A69: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A69u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371A6A;
L41371A6A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A6Au,cpu,fp,flags); /* and eax, ebp */ {const U left=g(R::Eax),right=g(R::Ebp),result=left&right;set(R::Eax,result);logical(result,32);}
 goto L41371A6C;
L41371A6C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A6Cu,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0xc] */ set(R::Ecx,load((g(R::Esp)+0xCu),4u,true));
 goto L41371A70;
L41371A70: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A70u,cpu,fp,flags); /* test dword ptr [esp + 0x10], ecx */ {const U left=load((g(R::Esp)+0x10u),4u,true),right=g(R::Ecx),result=left&right;logical(result,32);}
 goto L41371A74;
L41371A74: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A74u,cpu,fp,flags); /* jne 0x41371a7a */ if(!equal())goto L41371A7A;goto L41371A76;
L41371A76: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A76u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax),result=left&right;logical(result,32);}
 goto L41371A78;
L41371A78: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A78u,cpu,fp,flags); /* jne 0x41371abc */ if(!equal())goto L41371ABC;goto L41371A7A;
L41371A7A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A7Au,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x7c] */ set(R::Ecx,load((g(R::Esp)+0x7Cu),4u,true));
 goto L41371A7E;
L41371A7E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A7Eu,cpu,fp,flags); /* movss xmm0, dword ptr [ecx] */ xmm_load((g(R::Ecx)),0,4u,false,false);
 goto L41371A82;
L41371A82: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A82u,cpu,fp,flags); /* mov edx, dword ptr [esp + 0x80] */ set(R::Edx,load((g(R::Esp)+0x80u),4u,true));
 goto L41371A89;
L41371A89: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A89u,cpu,fp,flags); /* mulss xmm0, dword ptr [edx + 0x18] */ numeric(0x41371A89u,Op::Mulss,0u,0u,Kind::CapturedMemory,(g(R::Edx)+0x18u),false,4u);
 goto L41371A8E;
L41371A8E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A8Eu,cpu,fp,flags); /* movsd xmm1, qword ptr [edx + 0x1c] */ xmm_load((g(R::Edx)+0x1Cu),1,8u,false,false);
 goto L41371A93;
L41371A93: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A93u,cpu,fp,flags); /* movsd xmm2, qword ptr [ecx + 4] */ xmm_load((g(R::Ecx)+0x4u),2,8u,false,false);
 goto L41371A98;
L41371A98: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A98u,cpu,fp,flags); /* mulps xmm2, xmm1 */ numeric(0x41371A98u,Op::Mulps,2u,1u,Kind::XmmRegister,0u,false,16u);
 goto L41371A9B;
L41371A9B: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A9Bu,cpu,fp,flags); /* addss xmm0, xmm2 */ numeric(0x41371A9Bu,Op::Addss,0u,2u,Kind::XmmRegister,0u,false,4u);
 goto L41371A9F;
L41371A9F: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371A9Fu,cpu,fp,flags); /* shufps xmm2, xmm2, 0x55 */ shuffle(2,2,0x55u);
 goto L41371AA3;
L41371AA3: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AA3u,cpu,fp,flags); /* addss xmm2, xmm0 */ numeric(0x41371AA3u,Op::Addss,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41371AA7;
L41371AA7: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AA7u,cpu,fp,flags); /* ucomiss xmm2, dword ptr [0x4205a554] */ numeric(0x41371AA7u,Op::Ucomiss,2u,0u,Kind::CapturedMemory,(0x4205A554u),false,4u);
 goto L41371AAE;
L41371AAE: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AAEu,cpu,fp,flags); /* jbe 0x41371c42 */ if(below_equal())goto L41371C42;goto L41371AB4;
L41371AB4: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AB4u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax),result=left&right;logical(result,32);}
 goto L41371AB6;
L41371AB6: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AB6u,cpu,fp,flags); /* je 0x41371696 */ if(equal())goto L41371696;goto L41371ABC;
L41371ABC: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371ABCu,cpu,fp,flags); /* mov eax, dword ptr [esp + 0x80] */ set(R::Eax,load((g(R::Esp)+0x80u),4u,true));
 goto L41371AC3;
L41371AC3: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AC3u,cpu,fp,flags); /* mov ebx, dword ptr [eax + 0x4c] */ set(R::Ebx,load((g(R::Eax)+0x4Cu),4u,false));
 goto L41371AC6;
L41371AC6: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AC6u,cpu,fp,flags); /* test ebx, ebx */ {const U left=g(R::Ebx),right=g(R::Ebx),result=left&right;logical(result,32);}
 goto L41371AC8;
L41371AC8: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AC8u,cpu,fp,flags); /* je 0x41371696 */ if(equal())goto L41371696;goto L41371ACE;
L41371ACE: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371ACEu,cpu,fp,flags); /* lea ecx, [ebx + 8] */ set(R::Ecx,(g(R::Ebx)+0x8u));
 goto L41371AD1;
L41371AD1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AD1u,cpu,fp,flags); /* mov eax, dword ptr [ebx + 8] */ set(R::Eax,load((g(R::Ebx)+0x8u),4u,false));
 goto L41371AD4;
L41371AD4: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AD4u,cpu,fp,flags); /* call dword ptr [eax + 8] */ {const U table=g(R::Eax),target=load(table+0x8u,4,false);invoke(Algorithm::Class,0x41371AD4u,3u,table,target);}
 goto L41371AD7;
L41371AD7: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AD7u,cpu,fp,flags); /* mov eax, dword ptr [eax + 8] */ set(R::Eax,load((g(R::Eax)+0x8u),4u,false));
 goto L41371ADA;
L41371ADA: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371ADAu,cpu,fp,flags); /* mov ecx, dword ptr [eax] */ set(R::Ecx,load((g(R::Eax)),4u,false));
 goto L41371ADC;
L41371ADC: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371ADCu,cpu,fp,flags); /* cmp ecx, 0x73614243 */ {const U left=g(R::Ecx),right=0x73614243u;compare(left,right,32);}
 goto L41371AE2;
L41371AE2: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AE2u,cpu,fp,flags); /* je 0x41371b41 */ if(equal())goto L41371B41;goto L41371AE4;
L41371AE4: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AE4u,cpu,fp,flags); /* cmp ecx, 0x65724243 */ {const U left=g(R::Ecx),right=0x65724243u;compare(left,right,32);}
 goto L41371AEA;
L41371AEA: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AEAu,cpu,fp,flags); /* jne 0x41371b4a */ if(!equal())goto L41371B4A;goto L41371AEC;
L41371AEC: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AECu,cpu,fp,flags); /* cmp dword ptr [eax + 7], 0x53656c62 */ {const U left=load((g(R::Eax)+0x7u),4u,false),right=0x53656C62u;compare(left,right,32);}
 goto L41371AF3;
L41371AF3: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AF3u,cpu,fp,flags); /* jne 0x41371b4a */ if(!equal())goto L41371B4A;goto L41371AF5;
L41371AF5: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AF5u,cpu,fp,flags); /* jmp 0x41371b7f */ goto L41371B7F;
L41371AFA: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371AFAu,cpu,fp,flags); /* cmp dword ptr [eax + 7], 0x79746974 */ {const U left=load((g(R::Eax)+0x7u),4u,false),right=0x79746974u;compare(left,right,32);}
 goto L41371B01;
L41371B01: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B01u,cpu,fp,flags); /* je 0x41371c0a */ if(equal())goto L41371C0A;goto L41371B07;
L41371B07: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B07u,cpu,fp,flags); /* mov eax, 0x6f10f5ed */ set(R::Eax,c.operands.instruction_operand_word(0x41371B08u));
 goto L41371B0C;
L41371B0C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B0Cu,cpu,fp,flags); /* ror esi, 0x20 */ rotate(R::Esi,0x20u,false);
 goto L41371B0F;
L41371B0F: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B0Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B10;
L41371B10: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B10u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B11;
L41371B11: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B11u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B12;
L41371B12: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B12u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B13;
L41371B13: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B13u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B14;
L41371B14: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B14u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B15;
L41371B15: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B15u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B16;
L41371B16: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B16u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B17;
L41371B17: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B17u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B18;
L41371B18: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B18u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B19;
L41371B19: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B19u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B1A;
L41371B1A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B1Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B1B;
L41371B1B: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B1Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B1C;
L41371B1C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B1Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B1D;
L41371B1D: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B1Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B1E;
L41371B1E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B1Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B1F;
L41371B1F: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B1Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B20;
L41371B20: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B20u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B21;
L41371B21: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B21u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B22;
L41371B22: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B22u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B23;
L41371B23: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B23u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B24;
L41371B24: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B24u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B25;
L41371B25: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B25u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B26;
L41371B26: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B26u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B27;
L41371B27: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B27u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B28;
L41371B28: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B28u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B29;
L41371B29: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B29u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B2A;
L41371B2A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B2Au,cpu,fp,flags); /* mov dword ptr [esp + 0x34], eax */ store((g(R::Esp)+0x34u),g(R::Eax),4u,true);
 goto L41371B2E;
L41371B2E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B2Eu,cpu,fp,flags); /* mov ecx, ebx */ cpu.reg(R::Ecx)=cpu.reg(R::Ebx);
 goto L41371B30;
L41371B30: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B30u,cpu,fp,flags); /* call dword ptr [esp + 0x34] */ {const U target=load((g(R::Esp)+0x34u),4u,true);invoke(Algorithm::Client,0x41371B30u,4u,0,target);}
 goto L41371B34;
L41371B34: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B34u,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu)),result=left&right;logical(result,8);}
 goto L41371B36;
L41371B36: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B36u,cpu,fp,flags); /* je 0x41371696 */ if(equal())goto L41371696;goto L41371B3C;
L41371B3C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B3Cu,cpu,fp,flags); /* jmp 0x41371c0a */ goto L41371C0A;
L41371B41: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B41u,cpu,fp,flags); /* cmp dword ptr [eax + 7], 0x79746974 */ {const U left=load((g(R::Eax)+0x7u),4u,false),right=0x79746974u;compare(left,right,32);}
 goto L41371B48;
L41371B48: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B48u,cpu,fp,flags); /* je 0x41371b7f */ if(equal())goto L41371B7F;goto L41371B4A;
L41371B4A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B4Au,cpu,fp,flags); /* mov eax, 0x1d0a7673 */ set(R::Eax,c.operands.instruction_operand_word(0x41371B4Bu));
 goto L41371B4F;
L41371B4F: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B4Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B50;
L41371B50: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B50u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B51;
L41371B51: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B51u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B52;
L41371B52: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B52u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B53;
L41371B53: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B53u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B54;
L41371B54: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B54u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B55;
L41371B55: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B55u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B56;
L41371B56: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B56u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B57;
L41371B57: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B57u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B58;
L41371B58: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B58u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B59;
L41371B59: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B59u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B5A;
L41371B5A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B5Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B5B;
L41371B5B: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B5Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B5C;
L41371B5C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B5Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B5D;
L41371B5D: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B5Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B5E;
L41371B5E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B5Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B5F;
L41371B5F: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B5Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B60;
L41371B60: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B60u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B61;
L41371B61: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B61u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B62;
L41371B62: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B62u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B63;
L41371B63: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B63u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B64;
L41371B64: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B64u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B65;
L41371B65: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B65u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B66;
L41371B66: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B66u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B67;
L41371B67: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B67u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B68;
L41371B68: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B68u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B69;
L41371B69: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B69u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B6A;
L41371B6A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B6Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B6B;
L41371B6B: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B6Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B6C;
L41371B6C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B6Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371B6D;
L41371B6D: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B6Du,cpu,fp,flags); /* mov dword ptr [esp + 0x34], eax */ store((g(R::Esp)+0x34u),g(R::Eax),4u,true);
 goto L41371B71;
L41371B71: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B71u,cpu,fp,flags); /* mov ecx, ebx */ cpu.reg(R::Ecx)=cpu.reg(R::Ebx);
 goto L41371B73;
L41371B73: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B73u,cpu,fp,flags); /* call dword ptr [esp + 0x34] */ {const U target=load((g(R::Esp)+0x34u),4u,true);invoke(Algorithm::Client,0x41371B73u,4u,0,target);}
 goto L41371B77;
L41371B77: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B77u,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu)),result=left&right;logical(result,8);}
 goto L41371B79;
L41371B79: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B79u,cpu,fp,flags); /* je 0x41371696 */ if(equal())goto L41371696;goto L41371B7F;
L41371B7F: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B7Fu,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x90] */ set(R::Ebx,load((g(R::Esi)+0x90u),4u,false));
 goto L41371B85;
L41371B85: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B85u,cpu,fp,flags); /* mov eax, dword ptr [esp + 0x80] */ set(R::Eax,load((g(R::Esp)+0x80u),4u,true));
 goto L41371B8C;
L41371B8C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B8Cu,cpu,fp,flags); /* cmp dword ptr [eax + 0x4c], ebx */ {const U left=load((g(R::Eax)+0x4Cu),4u,false),right=g(R::Ebx);compare(left,right,32);}
 goto L41371B8F;
L41371B8F: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B8Fu,cpu,fp,flags); /* je 0x41371c42 */ if(equal())goto L41371C42;goto L41371B95;
L41371B95: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B95u,cpu,fp,flags); /* test ebx, ebx */ {const U left=g(R::Ebx),right=g(R::Ebx),result=left&right;logical(result,32);}
 goto L41371B97;
L41371B97: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B97u,cpu,fp,flags); /* je 0x41371696 */ if(equal())goto L41371696;goto L41371B9D;
L41371B9D: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371B9Du,cpu,fp,flags); /* lea ecx, [ebx + 8] */ set(R::Ecx,(g(R::Ebx)+0x8u));
 goto L41371BA0;
L41371BA0: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BA0u,cpu,fp,flags); /* mov eax, dword ptr [ebx + 8] */ set(R::Eax,load((g(R::Ebx)+0x8u),4u,false));
 goto L41371BA3;
L41371BA3: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BA3u,cpu,fp,flags); /* call dword ptr [eax + 8] */ {const U table=g(R::Eax),target=load(table+0x8u,4,false);invoke(Algorithm::Class,0x41371BA3u,3u,table,target);}
 goto L41371BA6;
L41371BA6: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BA6u,cpu,fp,flags); /* mov eax, dword ptr [eax + 8] */ set(R::Eax,load((g(R::Eax)+0x8u),4u,false));
 goto L41371BA9;
L41371BA9: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BA9u,cpu,fp,flags); /* mov ecx, dword ptr [eax] */ set(R::Ecx,load((g(R::Eax)),4u,false));
 goto L41371BAB;
L41371BAB: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BABu,cpu,fp,flags); /* cmp ecx, 0x73614243 */ {const U left=g(R::Ecx),right=0x73614243u;compare(left,right,32);}
 goto L41371BB1;
L41371BB1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BB1u,cpu,fp,flags); /* je 0x41371bc6 */ if(equal())goto L41371BC6;goto L41371BB3;
L41371BB3: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BB3u,cpu,fp,flags); /* cmp ecx, 0x65724243 */ {const U left=g(R::Ecx),right=0x65724243u;compare(left,right,32);}
 goto L41371BB9;
L41371BB9: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BB9u,cpu,fp,flags); /* jne 0x41371bcf */ if(!equal())goto L41371BCF;goto L41371BBB;
L41371BBB: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BBBu,cpu,fp,flags); /* cmp dword ptr [eax + 7], 0x53656c62 */ {const U left=load((g(R::Eax)+0x7u),4u,false),right=0x53656C62u;compare(left,right,32);}
 goto L41371BC2;
L41371BC2: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BC2u,cpu,fp,flags); /* jne 0x41371bcf */ if(!equal())goto L41371BCF;goto L41371BC4;
L41371BC4: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BC4u,cpu,fp,flags); /* jmp 0x41371c42 */ goto L41371C42;
L41371BC6: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BC6u,cpu,fp,flags); /* cmp dword ptr [eax + 7], 0x79746974 */ {const U left=load((g(R::Eax)+0x7u),4u,false),right=0x79746974u;compare(left,right,32);}
 goto L41371BCD;
L41371BCD: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BCDu,cpu,fp,flags); /* je 0x41371c42 */ if(equal())goto L41371C42;goto L41371BCF;
L41371BCF: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BCFu,cpu,fp,flags); /* mov eax, 0xfa185621 */ set(R::Eax,c.operands.instruction_operand_word(0x41371BD0u));
 goto L41371BD4;
L41371BD4: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BD4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BD5;
L41371BD5: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BD5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BD6;
L41371BD6: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BD6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BD7;
L41371BD7: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BD7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BD8;
L41371BD8: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BD8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BD9;
L41371BD9: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BD9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BDA;
L41371BDA: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BDAu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BDB;
L41371BDB: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BDBu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BDC;
L41371BDC: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BDCu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BDD;
L41371BDD: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BDDu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BDE;
L41371BDE: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BDEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BDF;
L41371BDF: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BDFu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BE0;
L41371BE0: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BE0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BE1;
L41371BE1: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BE1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BE2;
L41371BE2: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BE2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BE3;
L41371BE3: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BE3u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BE4;
L41371BE4: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BE4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BE5;
L41371BE5: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BE5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BE6;
L41371BE6: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BE6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BE7;
L41371BE7: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BE7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BE8;
L41371BE8: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BE8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BE9;
L41371BE9: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BE9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BEA;
L41371BEA: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BEAu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BEB;
L41371BEB: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BEBu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BEC;
L41371BEC: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BECu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BED;
L41371BED: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BEDu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BEE;
L41371BEE: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BEEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BEF;
L41371BEF: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BEFu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41371BF0;
L41371BF0: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BF0u,cpu,fp,flags); /* jmp 0x41371bf2 */ goto L41371BF2;
L41371BF2: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BF2u,cpu,fp,flags); /* mov dword ptr [esp + 0x34], eax */ store((g(R::Esp)+0x34u),g(R::Eax),4u,true);
 goto L41371BF6;
L41371BF6: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BF6u,cpu,fp,flags); /* mov ecx, ebx */ cpu.reg(R::Ecx)=cpu.reg(R::Ebx);
 goto L41371BF8;
L41371BF8: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BF8u,cpu,fp,flags); /* call dword ptr [esp + 0x34] */ {const U target=load((g(R::Esp)+0x34u),4u,true);invoke(Algorithm::Client,0x41371BF8u,4u,0,target);}
 goto L41371BFC;
L41371BFC: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BFCu,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu)),result=left&right;logical(result,8);}
 goto L41371BFE;
L41371BFE: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371BFEu,cpu,fp,flags); /* je 0x41371696 */ if(equal())goto L41371696;goto L41371C04;
L41371C04: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C04u,cpu,fp,flags); /* jmp 0x41371c42 */ goto L41371C42;
L41371C06: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C06u,cpu,fp,flags); /* xor ebx, ebx */ {set(R::Ebx,0);logical(0,32);}
 goto L41371C08;
L41371C08: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C08u,cpu,fp,flags); /* jmp 0x41371c46 */ goto L41371C46;
L41371C0A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C0Au,cpu,fp,flags); /* mov eax, dword ptr [esp + 0x7c] */ set(R::Eax,load((g(R::Esp)+0x7Cu),4u,true));
 goto L41371C0E;
L41371C0E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C0Eu,cpu,fp,flags); /* movss xmm0, dword ptr [eax + 8] */ xmm_load((g(R::Eax)+0x8u),0,4u,false,false);
 goto L41371C13;
L41371C13: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C13u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x78] */ set(R::Ecx,load((g(R::Esp)+0x78u),4u,true));
 goto L41371C17;
L41371C17: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C17u,cpu,fp,flags); /* addss xmm0, dword ptr [ecx + 8] */ numeric(0x41371C17u,Op::Addss,0u,0u,Kind::CapturedMemory,(g(R::Ecx)+0x8u),false,4u);
 goto L41371C1C;
L41371C1C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C1Cu,cpu,fp,flags); /* movsd xmm1, qword ptr [ecx] */ xmm_load((g(R::Ecx)),1,8u,false,false);
 goto L41371C20;
L41371C20: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C20u,cpu,fp,flags); /* movsd xmm2, qword ptr [eax] */ xmm_load((g(R::Eax)),2,8u,false,false);
 goto L41371C24;
L41371C24: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C24u,cpu,fp,flags); /* addps xmm2, xmm1 */ numeric(0x41371C24u,Op::Addps,2u,1u,Kind::XmmRegister,0u,false,16u);
 goto L41371C27;
L41371C27: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C27u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x80] */ set(R::Ecx,load((g(R::Esp)+0x80u),4u,true));
 goto L41371C2E;
L41371C2E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C2Eu,cpu,fp,flags); /* movlps qword ptr [ecx + 0xc], xmm2 */ xmm_store((g(R::Ecx)+0xCu),2,8u,false,false);
 goto L41371C32;
L41371C32: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C32u,cpu,fp,flags); /* movss dword ptr [ecx + 0x14], xmm0 */ xmm_store((g(R::Ecx)+0x14u),0,4u,false,false);
 goto L41371C37;
L41371C37: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C37u,cpu,fp,flags); /* movzx eax, word ptr [esi + 0x84] */ set(R::Eax,load((g(R::Esi)+0x84u),2u,false));
 goto L41371C3E;
L41371C3E: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C3Eu,cpu,fp,flags); /* mov word ptr [ecx + 0x40], ax */ store((g(R::Ecx)+0x40u),(cpu.reg(R::Eax).read_masked(0xFFFFu)),2u,false);
 goto L41371C42;
L41371C42: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C42u,cpu,fp,flags); /* mov ebx, dword ptr [esp + 0x14] */ set(R::Ebx,load((g(R::Esp)+0x14u),4u,true));
 goto L41371C46;
L41371C46: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C46u,cpu,fp,flags); /* and bl, 1 */ {const U left=(cpu.reg(R::Ebx).read_masked(0xFFu)),right=0x1u,result=left&right;cpu.reg(R::Ebx).write_masked(0xFFu,(result));logical(result,8);}
 goto L41371C49;
L41371C49: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C49u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x60] */ set(R::Ecx,load((g(R::Esp)+0x60u),4u,true));
 goto L41371C4D;
L41371C4D: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C4Du,cpu,fp,flags); /* xor ecx, esp */ {const U left=g(R::Ecx),right=g(R::Esp),result=left^right;set(R::Ecx,result);logical(result,32);}
 goto L41371C4F;
L41371C4F: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C4Fu,cpu,fp,flags); /* call 0x41da7c5c */ cookie(0x41371C4Fu);
 goto L41371C54;
L41371C54: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C54u,cpu,fp,flags); /* mov eax, ebx */ cpu.reg(R::Eax)=cpu.reg(R::Ebx);
 goto L41371C56;
L41371C56: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C56u,cpu,fp,flags); /* add esp, 0x64 */ {const U left=g(R::Esp),right=0x64u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41371C59;
L41371C59: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C59u,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L41371C5A;
L41371C5A: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C5Au,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
 goto L41371C5B;
L41371C5B: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C5Bu,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());
 goto L41371C5C;
L41371C5C: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C5Cu,cpu,fp,flags); /* pop ebp */ set(R::Ebp,cpu.pop_word());
 goto L41371C5D;
L41371C5D: FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(0x41371C5Du,cpu,fp,flags); /* ret 0x10 */ cpu.return_from_closed(parent.return_eip,16);return;
 }
};
}
void find_point_scalar_exit_413715b0_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,PointScalarExitSharedNativeComponents& c){ExitSource(call,cpu,fp,flags,c).run();}
}
