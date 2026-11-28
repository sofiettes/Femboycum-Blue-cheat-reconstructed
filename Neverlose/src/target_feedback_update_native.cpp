#include "fc/target_feedback_update_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_native_leaf.hpp"
#include "fc/candidate_native_cookie.hpp"
#include "fc/candidate_direction_angles_native.hpp"
#include "fc/candidate_filter_native.hpp"
#include "fc/candidate_actor_resource_native.hpp"
#include "fc/candidate_feedback_bounds_native.hpp"
#include "fc/candidate_history_shared_native.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include "fc/native_fmod_shared_native.hpp"
#include <array>
#include <bit>
#ifndef FC_UPDATE_NATIVE_TRACE
#define FC_UPDATE_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
enum class Algorithm {History,Bounds,Resource,Scalar,Trace,Transform,Suppression,Fmod};
class UpdateSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
 CandidateNativeConditionState& flags;TargetFeedbackUpdateNativeComponents& c;TargetFeedbackUpdateNativeOrigins origins;
 TargetFeedbackUpdateSourceNativeComponents* source_components;
 TargetFeedbackUpdateConnectedNativeComponents* connected_components;
 NativeFmodSharedNativeComponents* fmod_source;
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U a,U n,bool stack){const auto bytes=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(bytes.size()!=n)unsupported("update short integer operand");U value=0;for(U i=0;i<n;++i)value|=U(bytes[i])<<(i*8);return value;}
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
 static void aligned(U address){if(address&15u)unsupported("update legacy packed memory requires16-byte alignment");}
 CandidateNativeFpBytes capture(U address,U count,bool stack){const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);if(bytes.size()!=count)unsupported("update short FP operand");CandidateNativeFpBytes out{};out.size=static_cast<std::uint8_t>(count);for(U n=0;n<count;++n)out.bytes[n]=bytes[n];return out;}
 void xmm_load(U address,U destination,U count,bool stack,bool packed){if(packed)aligned(address);const auto low=capture(address,count,stack);std::array<std::uint8_t,16> out{};for(U n=0;n<count;++n)out[n]=low.bytes[n];fp.write_field(xmm(destination),0,out);}
 void xmm_store(U address,U source,U count,bool stack,bool packed){if(packed)aligned(address);const auto value=fp.read_field(xmm(source),0,count);if(stack)cpu.write_stack_bytes(address,{value.bytes.data(),count});else cpu.storage().write_bytes(address,{value.bytes.data(),count});}
 enum class Bits {And,AndNot,Or,Xor};
 void bit_register(U destination,U source,Bits op){if(op==Bits::Xor&&destination==source){std::array<std::uint8_t,16> zero{};fp.write_field(xmm(destination),0,zero);return;}const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);bit_write(destination,left,right,op);}
 void bit_write(U destination,const CandidateNativeFpBytes& left,const CandidateNativeFpBytes& right,Bits op){std::array<std::uint8_t,16> result{};for(U n=0;n<16;++n){const auto a=left.bytes[n],b=right.bytes[n];result[n]=op==Bits::And?std::uint8_t(a&b):op==Bits::AndNot?std::uint8_t(std::uint8_t(~a)&b):op==Bits::Or?std::uint8_t(a|b):std::uint8_t(a^b);}fp.write_field(xmm(destination),0,result);}
 void bit_memory(U address,U destination,Bits op,bool stack){aligned(address);const auto right=capture(address,16,stack),left=fp.read_field(xmm(destination),0,16);bit_write(destination,left,right,op);}
 void shuffle(U destination,U source,U control){const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);std::array<std::uint8_t,16> result{};for(U lane=0;lane<4;++lane){const auto& in=lane<2?left:right;const U selected=(control>>(lane*2))&3u;for(U b=0;b<4;++b)result[lane*4+b]=in.bytes[selected*4+b];}fp.write_field(xmm(destination),0,result);}
 void numeric(U site,Op opcode,U destination,U source,Kind kind,U token=0,bool stack=false,U width=4){CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;request.xmm_destination=static_cast<std::uint8_t>(destination);request.xmm_source=static_cast<std::uint8_t>(source);request.operand_kind=kind;if(kind==Kind::CapturedMemory){if(width==16)aligned(token);request.captured_operand=capture(token,width,stack);request.origin.memory_token=token;}
  if(opcode==Op::Fstp32){constexpr std::array<U,4> sites{0x413FDCDD,0x413FDE2D,0x413FE5AD,0x413FE675};for(U n=0;n<sites.size();++n)if(site==sites[n])request.origin=origins.result_stores[n];request.origin.evidence_instruction=site;request.origin.memory_token=token;}
  auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();if(opcode==Op::Fstp32&&prepared.writeback()==CandidateNativeFpWriteback::Produced){const auto bytes=prepared.result_bytes();if(stack)cpu.write_stack_bytes(token,{bytes.bytes.data(),bytes.size});else cpu.storage().write_bytes(token,{bytes.bytes.data(),bytes.size});}fp.commit_instruction(prepared,flags);if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("update FP exception delivered; native OS continuation unavailable");}
 void unpack_low(U destination,U source){const auto left=fp.read_field(xmm(destination),0,8),right=fp.read_field(xmm(source),0,8);std::array<std::uint8_t,16> out{};for(U lane=0;lane<2;++lane)for(U b=0;b<4;++b){out[lane*8+b]=left.bytes[lane*4+b];out[lane*8+4+b]=right.bytes[lane*4+b];}fp.write_field(xmm(destination),0,out);}
 void invoke(Algorithm algorithm,U site,U table=0,U target=0){const auto child=cpu.begin_call(site,algorithm==Algorithm::Trace?3u:5u);
  if(connected_components){
   if(algorithm==Algorithm::Bounds){query_candidate_feedback_bounds_412f6f30_with_abi_ordinary(child,cpu,fp,flags,connected_components->bounds);return;}
   if(algorithm==Algorithm::History){if(fmod_source)prepare_candidate_history_entry_with_abi_baseline_ordinary(child,cpu,fp,flags,connected_components->history,*fmod_source);else prepare_candidate_history_entry_with_abi_baseline_ordinary(child,cpu,fp,flags,connected_components->history);return;}
   if(algorithm==Algorithm::Scalar){calculate_point_scalar_4136df20_with_abi_baseline_ordinary(child,cpu,fp,flags,connected_components->scalar,connected_components->scalar_origins[site==0x413FDCD8?0u:1u]);return;}
  }
  if(source_components){
   if(algorithm==Algorithm::Bounds){query_candidate_feedback_bounds_412f6f30_with_abi_ordinary(child,cpu,fp,flags,source_components->bounds);return;}
   if(algorithm==Algorithm::History){prepare_candidate_history_entry_with_abi_baseline_ordinary(child,cpu,fp,flags,source_components->history);return;}
   if(algorithm==Algorithm::Scalar){calculate_point_scalar_4136df20_with_abi_baseline_ordinary(child,cpu,fp,flags,source_components->scalar,source_components->scalar_origins[site==0x413FDCD8?0u:1u]);return;}
  }
  if(algorithm==Algorithm::Suppression){candidate_history_suppressed_with_abi_ordinary(child,cpu,fp,flags,c.suppression);return;}
  if(algorithm==Algorithm::Transform){candidate_direction_angles_41575170_with_abi_ordinary(child,cpu,fp,flags,c.transform);return;}
  if(algorithm==Algorithm::Resource){query_candidate_actor_resource_with_abi_baseline_ordinary(child,cpu,fp,flags,c.resource);return;}
  if(algorithm==Algorithm::Fmod&&fmod_source){evaluate_native_fmod_42031040_with_abi_ordinary(child,cpu,fp,flags,*fmod_source);return;}
  CandidateNativeOpaqueFpCall joint(child,cpu,fp,flags);CandidateNativePrimitiveEntry entry(child,cpu);const auto& before=joint.context().entry_fp;
  switch(algorithm){
   case Algorithm::History:c.effects.history_413f3ac0(entry,before);break;
   case Algorithm::Bounds:c.effects.bounds_412f6f30(entry,before);break;
   case Algorithm::Resource:unsupported("update actor-resource child must enter recovered source");
   case Algorithm::Scalar:c.effects.scalar_4136df20(entry,before);break;
   case Algorithm::Trace:c.effects.trace_virtual14_from_target(entry,before,table,target);break;
   case Algorithm::Fmod:c.effects.fmod_42031040(entry,before);break;
   case Algorithm::Transform:case Algorithm::Suppression:unsupported("update recovered child must enter its source body");
  }joint.complete();}
 void classify(U site){const auto child=cpu.begin_call(site,5);candidate_context_float_classification_with_abi_ordinary(child,cpu,flags);}
 void cookie(U site){const auto child=cpu.begin_call(site,5);check_candidate_cookie_with_abi_ordinary(child,cpu,flags);}
 U xmm_word(U n){const auto b=fp.read_field(xmm(n),0,4);U v=0;for(U i=0;i<4;++i)v|=U(b.bytes[i])<<(i*8);return v;}
 void filter(U site){const auto child=cpu.begin_call(site,5);construct_candidate_filter_with_abi_ordinary(child,cpu);}
public:
 UpdateSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,TargetFeedbackUpdateNativeComponents& components,TargetFeedbackUpdateNativeOrigins origins,TargetFeedbackUpdateSourceNativeComponents* source=nullptr,TargetFeedbackUpdateConnectedNativeComponents* connected=nullptr,NativeFmodSharedNativeComponents* fmod=nullptr):parent(call),cpu(cpu),fp(fp),flags(flags),c(components),origins(origins),source_components(source),connected_components(connected),fmod_source(fmod){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("update entry ESP differs from issued CALL");}
 void run(){goto L413FD8F0;
L413FD8F0: FC_UPDATE_NATIVE_TRACE(0x413FD8F0u,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L413FD8F1;
L413FD8F1: FC_UPDATE_NATIVE_TRACE(0x413FD8F1u,cpu,fp,flags); /* mov ebp, esp */ cpu.reg(R::Ebp)=cpu.reg(R::Esp);
 goto L413FD8F3;
L413FD8F3: FC_UPDATE_NATIVE_TRACE(0x413FD8F3u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L413FD8F4;
L413FD8F4: FC_UPDATE_NATIVE_TRACE(0x413FD8F4u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L413FD8F5;
L413FD8F5: FC_UPDATE_NATIVE_TRACE(0x413FD8F5u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L413FD8F6;
L413FD8F6: FC_UPDATE_NATIVE_TRACE(0x413FD8F6u,cpu,fp,flags); /* and esp, 0xfffffff0 */ {const U result=(g(R::Esp))&(0xFFFFFFF0u);set(R::Esp,result);logical(result,32);}
 goto L413FD8F9;
L413FD8F9: FC_UPDATE_NATIVE_TRACE(0x413FD8F9u,cpu,fp,flags); /* sub esp, 0x280 */ {const U left=g(R::Esp),right=0x280u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FD8FF;
L413FD8FF: FC_UPDATE_NATIVE_TRACE(0x413FD8FFu,cpu,fp,flags); /* mov esi, ecx */ cpu.reg(R::Esi)=cpu.reg(R::Ecx);
 goto L413FD901;
L413FD901: FC_UPDATE_NATIVE_TRACE(0x413FD901u,cpu,fp,flags); /* mov edi, dword ptr [ebp + 8] */ set(R::Edi,load((g(R::Ebp)+0x8u),4u,true));
 goto L413FD904;
L413FD904: FC_UPDATE_NATIVE_TRACE(0x413FD904u,cpu,fp,flags); /* mov eax, dword ptr [0x42262700] */ set(R::Eax,load((0x42262700u),4u,false));
 goto L413FD909;
L413FD909: FC_UPDATE_NATIVE_TRACE(0x413FD909u,cpu,fp,flags); /* xor eax, ebp */ {const U result=(g(R::Eax))^(g(R::Ebp));set(R::Eax,result);logical(result,32);}
 goto L413FD90B;
L413FD90B: FC_UPDATE_NATIVE_TRACE(0x413FD90Bu,cpu,fp,flags); /* mov dword ptr [esp + 0x278], eax */ store((g(R::Esp)+0x278u),g(R::Eax),4u,true);
 goto L413FD912;
L413FD912: FC_UPDATE_NATIVE_TRACE(0x413FD912u,cpu,fp,flags); /* mov dword ptr [ecx + 0x48], 0 */ store((g(R::Ecx)+0x48u),0x0u,4u,false);
 goto L413FD919;
L413FD919: FC_UPDATE_NATIVE_TRACE(0x413FD919u,cpu,fp,flags); /* mov byte ptr [ecx + 0x44], 0 */ store((g(R::Ecx)+0x44u),0x0u,1u,false);
 goto L413FD91D;
L413FD91D: FC_UPDATE_NATIVE_TRACE(0x413FD91Du,cpu,fp,flags); /* cmp dword ptr [ebp + 0xc], 0 */ {const U left=load((g(R::Ebp)+0xCu),4u,true),right=0x0u;compare(left,right,32);}
 goto L413FD921;
L413FD921: FC_UPDATE_NATIVE_TRACE(0x413FD921u,cpu,fp,flags); /* je 0x413fde8b */ if(equal())goto L413FDE8B;goto L413FD927;
L413FD927: FC_UPDATE_NATIVE_TRACE(0x413FD927u,cpu,fp,flags); /* mov byte ptr [esp + 0xd4], 0 */ store((g(R::Esp)+0xD4u),0x0u,1u,true);
 goto L413FD92F;
L413FD92F: FC_UPDATE_NATIVE_TRACE(0x413FD92Fu,cpu,fp,flags); /* sub esp, 8 */ {const U left=g(R::Esp),right=0x8u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FD932;
L413FD932: FC_UPDATE_NATIVE_TRACE(0x413FD932u,cpu,fp,flags); /* movsd xmm0, qword ptr [esp + 0xd8] */ xmm_load((g(R::Esp)+0xD8u),0,8u,true,false);
 goto L413FD93B;
L413FD93B: FC_UPDATE_NATIVE_TRACE(0x413FD93Bu,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413FD940;
L413FD940: FC_UPDATE_NATIVE_TRACE(0x413FD940u,cpu,fp,flags); /* mov ecx, esi */ cpu.reg(R::Ecx)=cpu.reg(R::Esi);
 goto L413FD942;
L413FD942: FC_UPDATE_NATIVE_TRACE(0x413FD942u,cpu,fp,flags); /* call 0x413f3ac0 */ invoke(Algorithm::History,0x413FD942u);
 goto L413FD947;
L413FD947: FC_UPDATE_NATIVE_TRACE(0x413FD947u,cpu,fp,flags); /* call 0x41b8ad90 */ invoke(Algorithm::Suppression,0x413FD947u);
 goto L413FD94C;
L413FD94C: FC_UPDATE_NATIVE_TRACE(0x413FD94Cu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0xb0] */ set(R::Ecx,load((g(R::Esi)+0xB0u),4u,false));
 goto L413FD952;
L413FD952: FC_UPDATE_NATIVE_TRACE(0x413FD952u,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu));logical(left&right,8);}
 goto L413FD954;
L413FD954: FC_UPDATE_NATIVE_TRACE(0x413FD954u,cpu,fp,flags); /* je 0x413fd963 */ if(equal())goto L413FD963;goto L413FD956;
L413FD956: FC_UPDATE_NATIVE_TRACE(0x413FD956u,cpu,fp,flags); /* test cl, 0x20 */ {const U left=(cpu.reg(R::Ecx).read_masked(0xFFu)),right=0x20u;logical(left&right,8);}
 goto L413FD959;
L413FD959: FC_UPDATE_NATIVE_TRACE(0x413FD959u,cpu,fp,flags); /* jne 0x413fd970 */ if(!equal())goto L413FD970;goto L413FD95B;
L413FD95B: FC_UPDATE_NATIVE_TRACE(0x413FD95Bu,cpu,fp,flags); /* lea ebx, [esi + 0xc0] */ set(R::Ebx,(g(R::Esi)+0xC0u));
 goto L413FD961;
L413FD961: FC_UPDATE_NATIVE_TRACE(0x413FD961u,cpu,fp,flags); /* jmp 0x413fd97e */ goto L413FD97E;
L413FD963: FC_UPDATE_NATIVE_TRACE(0x413FD963u,cpu,fp,flags); /* test cl, 0x20 */ {const U left=(cpu.reg(R::Ecx).read_masked(0xFFu)),right=0x20u;logical(left&right,8);}
 goto L413FD966;
L413FD966: FC_UPDATE_NATIVE_TRACE(0x413FD966u,cpu,fp,flags); /* jne 0x413fd978 */ if(!equal())goto L413FD978;goto L413FD968;
L413FD968: FC_UPDATE_NATIVE_TRACE(0x413FD968u,cpu,fp,flags); /* lea ebx, [esi + 0x78c0] */ set(R::Ebx,(g(R::Esi)+0x78C0u));
 goto L413FD96E;
L413FD96E: FC_UPDATE_NATIVE_TRACE(0x413FD96Eu,cpu,fp,flags); /* jmp 0x413fd97e */ goto L413FD97E;
L413FD970: FC_UPDATE_NATIVE_TRACE(0x413FD970u,cpu,fp,flags); /* lea ebx, [esi + 0x30c0] */ set(R::Ebx,(g(R::Esi)+0x30C0u));
 goto L413FD976;
L413FD976: FC_UPDATE_NATIVE_TRACE(0x413FD976u,cpu,fp,flags); /* jmp 0x413fd97e */ goto L413FD97E;
L413FD978: FC_UPDATE_NATIVE_TRACE(0x413FD978u,cpu,fp,flags); /* lea ebx, [esi + 0xa8c0] */ set(R::Ebx,(g(R::Esi)+0xA8C0u));
 goto L413FD97E;
L413FD97E: FC_UPDATE_NATIVE_TRACE(0x413FD97Eu,cpu,fp,flags); /* mov byte ptr [esp + 0xd4], 0 */ store((g(R::Esp)+0xD4u),0x0u,1u,true);
 goto L413FD986;
L413FD986: FC_UPDATE_NATIVE_TRACE(0x413FD986u,cpu,fp,flags); /* sub esp, 8 */ {const U left=g(R::Esp),right=0x8u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FD989;
L413FD989: FC_UPDATE_NATIVE_TRACE(0x413FD989u,cpu,fp,flags); /* movsd xmm0, qword ptr [esp + 0xd8] */ xmm_load((g(R::Esp)+0xD8u),0,8u,true,false);
 goto L413FD992;
L413FD992: FC_UPDATE_NATIVE_TRACE(0x413FD992u,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413FD997;
L413FD997: FC_UPDATE_NATIVE_TRACE(0x413FD997u,cpu,fp,flags); /* mov ecx, esi */ cpu.reg(R::Ecx)=cpu.reg(R::Esi);
 goto L413FD999;
L413FD999: FC_UPDATE_NATIVE_TRACE(0x413FD999u,cpu,fp,flags); /* call 0x413f3ac0 */ invoke(Algorithm::History,0x413FD999u);
 goto L413FD99E;
L413FD99E: FC_UPDATE_NATIVE_TRACE(0x413FD99Eu,cpu,fp,flags); /* call 0x41b8ad90 */ invoke(Algorithm::Suppression,0x413FD99Eu);
 goto L413FD9A3;
L413FD9A3: FC_UPDATE_NATIVE_TRACE(0x413FD9A3u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0xb0] */ set(R::Ecx,load((g(R::Esi)+0xB0u),4u,false));
 goto L413FD9A9;
L413FD9A9: FC_UPDATE_NATIVE_TRACE(0x413FD9A9u,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu));logical(left&right,8);}
 goto L413FD9AB;
L413FD9AB: FC_UPDATE_NATIVE_TRACE(0x413FD9ABu,cpu,fp,flags); /* je 0x413fd9bc */ if(equal())goto L413FD9BC;goto L413FD9AD;
L413FD9AD: FC_UPDATE_NATIVE_TRACE(0x413FD9ADu,cpu,fp,flags); /* mov eax, edi */ cpu.reg(R::Eax)=cpu.reg(R::Edi);
 goto L413FD9AF;
L413FD9AF: FC_UPDATE_NATIVE_TRACE(0x413FD9AFu,cpu,fp,flags); /* test cl, 0x20 */ {const U left=(cpu.reg(R::Ecx).read_masked(0xFFu)),right=0x20u;logical(left&right,8);}
 goto L413FD9B2;
L413FD9B2: FC_UPDATE_NATIVE_TRACE(0x413FD9B2u,cpu,fp,flags); /* jne 0x413fd9cb */ if(!equal())goto L413FD9CB;goto L413FD9B4;
L413FD9B4: FC_UPDATE_NATIVE_TRACE(0x413FD9B4u,cpu,fp,flags); /* lea edi, [esi + 0xc0] */ set(R::Edi,(g(R::Esi)+0xC0u));
 goto L413FD9BA;
L413FD9BA: FC_UPDATE_NATIVE_TRACE(0x413FD9BAu,cpu,fp,flags); /* jmp 0x413fd9d9 */ goto L413FD9D9;
L413FD9BC: FC_UPDATE_NATIVE_TRACE(0x413FD9BCu,cpu,fp,flags); /* mov eax, edi */ cpu.reg(R::Eax)=cpu.reg(R::Edi);
 goto L413FD9BE;
L413FD9BE: FC_UPDATE_NATIVE_TRACE(0x413FD9BEu,cpu,fp,flags); /* test cl, 0x20 */ {const U left=(cpu.reg(R::Ecx).read_masked(0xFFu)),right=0x20u;logical(left&right,8);}
 goto L413FD9C1;
L413FD9C1: FC_UPDATE_NATIVE_TRACE(0x413FD9C1u,cpu,fp,flags); /* jne 0x413fd9d3 */ if(!equal())goto L413FD9D3;goto L413FD9C3;
L413FD9C3: FC_UPDATE_NATIVE_TRACE(0x413FD9C3u,cpu,fp,flags); /* lea edi, [esi + 0x78c0] */ set(R::Edi,(g(R::Esi)+0x78C0u));
 goto L413FD9C9;
L413FD9C9: FC_UPDATE_NATIVE_TRACE(0x413FD9C9u,cpu,fp,flags); /* jmp 0x413fd9d9 */ goto L413FD9D9;
L413FD9CB: FC_UPDATE_NATIVE_TRACE(0x413FD9CBu,cpu,fp,flags); /* lea edi, [esi + 0x18c0] */ set(R::Edi,(g(R::Esi)+0x18C0u));
 goto L413FD9D1;
L413FD9D1: FC_UPDATE_NATIVE_TRACE(0x413FD9D1u,cpu,fp,flags); /* jmp 0x413fd9d9 */ goto L413FD9D9;
L413FD9D3: FC_UPDATE_NATIVE_TRACE(0x413FD9D3u,cpu,fp,flags); /* lea edi, [esi + 0x90c0] */ set(R::Edi,(g(R::Esi)+0x90C0u));
 goto L413FD9D9;
L413FD9D9: FC_UPDATE_NATIVE_TRACE(0x413FD9D9u,cpu,fp,flags); /* lea ecx, [esp + 0x210] */ set(R::Ecx,(g(R::Esp)+0x210u));
 goto L413FD9E0;
L413FD9E0: FC_UPDATE_NATIVE_TRACE(0x413FD9E0u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L413FD9E1;
L413FD9E1: FC_UPDATE_NATIVE_TRACE(0x413FD9E1u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L413FD9E3;
L413FD9E3: FC_UPDATE_NATIVE_TRACE(0x413FD9E3u,cpu,fp,flags); /* mov ebx, eax */ cpu.reg(R::Ebx)=cpu.reg(R::Eax);
 goto L413FD9E5;
L413FD9E5: FC_UPDATE_NATIVE_TRACE(0x413FD9E5u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L413FD9E6;
L413FD9E6: FC_UPDATE_NATIVE_TRACE(0x413FD9E6u,cpu,fp,flags); /* call 0x412f6f30 */ invoke(Algorithm::Bounds,0x413FD9E6u);
 goto L413FD9EB;
L413FD9EB: FC_UPDATE_NATIVE_TRACE(0x413FD9EBu,cpu,fp,flags); /* lea ecx, [esp + 0x1b0] */ set(R::Ecx,(g(R::Esp)+0x1B0u));
 goto L413FD9F2;
L413FD9F2: FC_UPDATE_NATIVE_TRACE(0x413FD9F2u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L413FD9F3;
L413FD9F3: FC_UPDATE_NATIVE_TRACE(0x413FD9F3u,cpu,fp,flags); /* mov edi, ebx */ cpu.reg(R::Edi)=cpu.reg(R::Ebx);
 goto L413FD9F5;
L413FD9F5: FC_UPDATE_NATIVE_TRACE(0x413FD9F5u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L413FD9F7;
L413FD9F7: FC_UPDATE_NATIVE_TRACE(0x413FD9F7u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L413FD9F8;
L413FD9F8: FC_UPDATE_NATIVE_TRACE(0x413FD9F8u,cpu,fp,flags); /* call 0x412f6f30 */ invoke(Algorithm::Bounds,0x413FD9F8u);
 goto L413FD9FD;
L413FD9FD: FC_UPDATE_NATIVE_TRACE(0x413FD9FDu,cpu,fp,flags); /* mov ecx, dword ptr [ebp + 0xc] */ set(R::Ecx,load((g(R::Ebp)+0xCu),4u,true));
 goto L413FDA00;
L413FDA00: FC_UPDATE_NATIVE_TRACE(0x413FDA00u,cpu,fp,flags); /* call 0x41b68fe0 */ invoke(Algorithm::Resource,0x413FDA00u);
 goto L413FDA05;
L413FDA05: FC_UPDATE_NATIVE_TRACE(0x413FDA05u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L413FDA07;
L413FDA07: FC_UPDATE_NATIVE_TRACE(0x413FDA07u,cpu,fp,flags); /* je 0x413fdd04 */ if(equal())goto L413FDD04;goto L413FDA0D;
L413FDA0D: FC_UPDATE_NATIVE_TRACE(0x413FDA0Du,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FDA10;
L413FDA10: FC_UPDATE_NATIVE_TRACE(0x413FDA10u,cpu,fp,flags); /* movaps xmmword ptr [esp + 0xe0], xmm0 */ xmm_store((g(R::Esp)+0xE0u),0,16u,true,true);
 goto L413FDA18;
L413FDA18: FC_UPDATE_NATIVE_TRACE(0x413FDA18u,cpu,fp,flags); /* movaps xmmword ptr [esp + 0xf0], xmm0 */ xmm_store((g(R::Esp)+0xF0u),0,16u,true,true);
 goto L413FDA20;
L413FDA20: FC_UPDATE_NATIVE_TRACE(0x413FDA20u,cpu,fp,flags); /* movaps xmmword ptr [esp + 0x100], xmm0 */ xmm_store((g(R::Esp)+0x100u),0,16u,true,true);
 goto L413FDA28;
L413FDA28: FC_UPDATE_NATIVE_TRACE(0x413FDA28u,cpu,fp,flags); /* movaps xmmword ptr [esp + 0x110], xmm0 */ xmm_store((g(R::Esp)+0x110u),0,16u,true,true);
 goto L413FDA30;
L413FDA30: FC_UPDATE_NATIVE_TRACE(0x413FDA30u,cpu,fp,flags); /* movaps xmmword ptr [esp + 0x120], xmm0 */ xmm_store((g(R::Esp)+0x120u),0,16u,true,true);
 goto L413FDA38;
L413FDA38: FC_UPDATE_NATIVE_TRACE(0x413FDA38u,cpu,fp,flags); /* movaps xmmword ptr [esp + 0x130], xmm0 */ xmm_store((g(R::Esp)+0x130u),0,16u,true,true);
 goto L413FDA40;
L413FDA40: FC_UPDATE_NATIVE_TRACE(0x413FDA40u,cpu,fp,flags); /* movaps xmmword ptr [esp + 0x140], xmm0 */ xmm_store((g(R::Esp)+0x140u),0,16u,true,true);
 goto L413FDA48;
L413FDA48: FC_UPDATE_NATIVE_TRACE(0x413FDA48u,cpu,fp,flags); /* movaps xmmword ptr [esp + 0xd0], xmm0 */ xmm_store((g(R::Esp)+0xD0u),0,16u,true,true);
 goto L413FDA50;
L413FDA50: FC_UPDATE_NATIVE_TRACE(0x413FDA50u,cpu,fp,flags); /* mov dword ptr [esp + 0x154], 0 */ store((g(R::Esp)+0x154u),0x0u,4u,true);
 goto L413FDA5B;
L413FDA5B: FC_UPDATE_NATIVE_TRACE(0x413FDA5Bu,cpu,fp,flags); /* mov dword ptr [esp + 0x150], 0 */ store((g(R::Esp)+0x150u),0x0u,4u,true);
 goto L413FDA66;
L413FDA66: FC_UPDATE_NATIVE_TRACE(0x413FDA66u,cpu,fp,flags); /* mov dword ptr [esp + 0xe0], 4 */ store((g(R::Esp)+0xE0u),0x4u,4u,true);
 goto L413FDA71;
L413FDA71: FC_UPDATE_NATIVE_TRACE(0x413FDA71u,cpu,fp,flags); /* mov byte ptr [esp + 0xe8], 1 */ store((g(R::Esp)+0xE8u),0x1u,1u,true);
 goto L413FDA79;
L413FDA79: FC_UPDATE_NATIVE_TRACE(0x413FDA79u,cpu,fp,flags); /* mov byte ptr [esp + 0xea], 1 */ store((g(R::Esp)+0xEAu),0x1u,1u,true);
 goto L413FDA81;
L413FDA81: FC_UPDATE_NATIVE_TRACE(0x413FDA81u,cpu,fp,flags); /* mov byte ptr [esp + 0xec], 0 */ store((g(R::Esp)+0xECu),0x0u,1u,true);
 goto L413FDA89;
L413FDA89: FC_UPDATE_NATIVE_TRACE(0x413FDA89u,cpu,fp,flags); /* mov dword ptr [esp + 0xf4], 0x3f7d70a4 */ store((g(R::Esp)+0xF4u),0x3F7D70A4u,4u,true);
 goto L413FDA94;
L413FDA94: FC_UPDATE_NATIVE_TRACE(0x413FDA94u,cpu,fp,flags); /* movups xmmword ptr [esp + 0xf8], xmm0 */ xmm_store((g(R::Esp)+0xF8u),0,16u,true,false);
 goto L413FDA9C;
L413FDA9C: FC_UPDATE_NATIVE_TRACE(0x413FDA9Cu,cpu,fp,flags); /* movups xmmword ptr [esp + 0x108], xmm0 */ xmm_store((g(R::Esp)+0x108u),0,16u,true,false);
 goto L413FDAA4;
L413FDAA4: FC_UPDATE_NATIVE_TRACE(0x413FDAA4u,cpu,fp,flags); /* movups xmmword ptr [esp + 0x118], xmm0 */ xmm_store((g(R::Esp)+0x118u),0,16u,true,false);
 goto L413FDAAC;
L413FDAAC: FC_UPDATE_NATIVE_TRACE(0x413FDAACu,cpu,fp,flags); /* movups xmmword ptr [esp + 0x128], xmm0 */ xmm_store((g(R::Esp)+0x128u),0,16u,true,false);
 goto L413FDAB4;
L413FDAB4: FC_UPDATE_NATIVE_TRACE(0x413FDAB4u,cpu,fp,flags); /* mov dword ptr [esp + 0x140], 0x3f800000 */ store((g(R::Esp)+0x140u),0x3F800000u,4u,true);
 goto L413FDABF;
L413FDABF: FC_UPDATE_NATIVE_TRACE(0x413FDABFu,cpu,fp,flags); /* mov dword ptr [esp + 0x14c], 0 */ store((g(R::Esp)+0x14Cu),0x0u,4u,true);
 goto L413FDACA;
L413FDACA: FC_UPDATE_NATIVE_TRACE(0x413FDACAu,cpu,fp,flags); /* movups xmmword ptr [esp + 0x198], xmm0 */ xmm_store((g(R::Esp)+0x198u),0,16u,true,false);
 goto L413FDAD2;
L413FDAD2: FC_UPDATE_NATIVE_TRACE(0x413FDAD2u,cpu,fp,flags); /* movups xmmword ptr [esp + 0x188], xmm0 */ xmm_store((g(R::Esp)+0x188u),0,16u,true,false);
 goto L413FDADA;
L413FDADA: FC_UPDATE_NATIVE_TRACE(0x413FDADAu,cpu,fp,flags); /* movups xmmword ptr [esp + 0x178], xmm0 */ xmm_store((g(R::Esp)+0x178u),0,16u,true,false);
 goto L413FDAE2;
L413FDAE2: FC_UPDATE_NATIVE_TRACE(0x413FDAE2u,cpu,fp,flags); /* movups xmmword ptr [esp + 0x168], xmm0 */ xmm_store((g(R::Esp)+0x168u),0,16u,true,false);
 goto L413FDAEA;
L413FDAEA: FC_UPDATE_NATIVE_TRACE(0x413FDAEAu,cpu,fp,flags); /* movups xmmword ptr [esp + 0x158], xmm0 */ xmm_store((g(R::Esp)+0x158u),0,16u,true,false);
 goto L413FDAF2;
L413FDAF2: FC_UPDATE_NATIVE_TRACE(0x413FDAF2u,cpu,fp,flags); /* mov ebx, dword ptr [ebp + 0x10] */ set(R::Ebx,load((g(R::Ebp)+0x10u),4u,true));
 goto L413FDAF5;
L413FDAF5: FC_UPDATE_NATIVE_TRACE(0x413FDAF5u,cpu,fp,flags); /* movsd xmm0, qword ptr [ebx] */ xmm_load((g(R::Ebx)),0,8u,false,false);
 goto L413FDAF9;
L413FDAF9: FC_UPDATE_NATIVE_TRACE(0x413FDAF9u,cpu,fp,flags); /* movsd qword ptr [esp + 0xfc], xmm0 */ xmm_store((g(R::Esp)+0xFCu),0,8u,true,false);
 goto L413FDB02;
L413FDB02: FC_UPDATE_NATIVE_TRACE(0x413FDB02u,cpu,fp,flags); /* movss xmm0, dword ptr [ebx + 8] */ xmm_load((g(R::Ebx)+0x8u),0,4u,false,false);
 goto L413FDB07;
L413FDB07: FC_UPDATE_NATIVE_TRACE(0x413FDB07u,cpu,fp,flags); /* movss dword ptr [esp + 0x104], xmm0 */ xmm_store((g(R::Esp)+0x104u),0,4u,true,false);
 goto L413FDB10;
L413FDB10: FC_UPDATE_NATIVE_TRACE(0x413FDB10u,cpu,fp,flags); /* mov ecx, dword ptr [0x424afd68] */ set(R::Ecx,load((0x424AFD68u),4u,false));
 goto L413FDB16;
L413FDB16: FC_UPDATE_NATIVE_TRACE(0x413FDB16u,cpu,fp,flags); /* mov edx, dword ptr [ecx] */ set(R::Edx,load((g(R::Ecx)),4u,false));
 goto L413FDB18;
L413FDB18: FC_UPDATE_NATIVE_TRACE(0x413FDB18u,cpu,fp,flags); /* test edx, edx */ {const U left=g(R::Edx),right=g(R::Edx);logical(left&right,32);}
 goto L413FDB1A;
L413FDB1A: FC_UPDATE_NATIVE_TRACE(0x413FDB1Au,cpu,fp,flags); /* je 0x413fdb4f */ if(equal())goto L413FDB4F;goto L413FDB1C;
L413FDB1C: FC_UPDATE_NATIVE_TRACE(0x413FDB1Cu,cpu,fp,flags); /* cmp edx, 0xfff */ {const U left=g(R::Edx),right=0xFFFu;compare(left,right,32);}
 goto L413FDB22;
L413FDB22: FC_UPDATE_NATIVE_TRACE(0x413FDB22u,cpu,fp,flags); /* ja 0x413fdb4f */ if(!(above()))unsupported("reader opaque alternative at413FDB22");goto L413FDB4F;
L413FDB4F: FC_UPDATE_NATIVE_TRACE(0x413FDB4Fu,cpu,fp,flags); /* mov dword ptr [esp + 0xd0], edx */ store((g(R::Esp)+0xD0u),g(R::Edx),4u,true);
 goto L413FDB56;
L413FDB56: FC_UPDATE_NATIVE_TRACE(0x413FDB56u,cpu,fp,flags); /* mov dword ptr [esp + 0xd4], edi */ store((g(R::Esp)+0xD4u),g(R::Edi),4u,true);
 goto L413FDB5D;
L413FDB5D: FC_UPDATE_NATIVE_TRACE(0x413FDB5Du,cpu,fp,flags); /* mov dword ptr [esp + 0xdc], 0 */ store((g(R::Esp)+0xDCu),0x0u,4u,true);
 goto L413FDB68;
L413FDB68: FC_UPDATE_NATIVE_TRACE(0x413FDB68u,cpu,fp,flags); /* mov dword ptr [esp + 0xd8], eax */ store((g(R::Esp)+0xD8u),g(R::Eax),4u,true);
 goto L413FDB6F;
L413FDB6F: FC_UPDATE_NATIVE_TRACE(0x413FDB6Fu,cpu,fp,flags); /* mov byte ptr [esp + 0xe8], 1 */ store((g(R::Esp)+0xE8u),0x1u,1u,true);
 goto L413FDB77;
L413FDB77: FC_UPDATE_NATIVE_TRACE(0x413FDB77u,cpu,fp,flags); /* mov byte ptr [esp + 0xea], 0 */ store((g(R::Esp)+0xEAu),0x0u,1u,true);
 goto L413FDB7F;
L413FDB7F: FC_UPDATE_NATIVE_TRACE(0x413FDB7Fu,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L413FDB81;
L413FDB81: FC_UPDATE_NATIVE_TRACE(0x413FDB81u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L413FDB83;
L413FDB83: FC_UPDATE_NATIVE_TRACE(0x413FDB83u,cpu,fp,flags); /* je 0x413fdbbd */ if(equal())goto L413FDBBD;goto L413FDB85;
L413FDB85: FC_UPDATE_NATIVE_TRACE(0x413FDB85u,cpu,fp,flags); /* cmp eax, 0xfff */ {const U left=g(R::Eax),right=0xFFFu;compare(left,right,32);}
 goto L413FDB8A;
L413FDB8A: FC_UPDATE_NATIVE_TRACE(0x413FDB8Au,cpu,fp,flags); /* ja 0x413fdbbd */ if(!(above()))unsupported("reader opaque alternative at413FDB8A");goto L413FDBBD;
L413FDBBD: FC_UPDATE_NATIVE_TRACE(0x413FDBBDu,cpu,fp,flags); /* lea edi, [esp + 0x6c] */ set(R::Edi,(g(R::Esp)+0x6Cu));
 goto L413FDBC1;
L413FDBC1: FC_UPDATE_NATIVE_TRACE(0x413FDBC1u,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L413FDBC3;
L413FDBC3: FC_UPDATE_NATIVE_TRACE(0x413FDBC3u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L413FDBC5;
L413FDBC5: FC_UPDATE_NATIVE_TRACE(0x413FDBC5u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L413FDBC7;
L413FDBC7: FC_UPDATE_NATIVE_TRACE(0x413FDBC7u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L413FDBC8;
L413FDBC8: FC_UPDATE_NATIVE_TRACE(0x413FDBC8u,cpu,fp,flags); /* call 0x41b7fca0 */ filter(0x413FDBC8u);
 goto L413FDBCD;
L413FDBCD: FC_UPDATE_NATIVE_TRACE(0x413FDBCDu,cpu,fp,flags); /* mov dword ptr [esp + 0x6c], 0x42067c34 */ store((g(R::Esp)+0x6Cu),0x42067C34u,4u,true);
 goto L413FDBD5;
L413FDBD5: FC_UPDATE_NATIVE_TRACE(0x413FDBD5u,cpu,fp,flags); /* cmp byte ptr [esp + 0x210], 0 */ {const U left=load((g(R::Esp)+0x210u),1u,true),right=0x0u;compare(left,right,8);}
 goto L413FDBDD;
L413FDBDD: FC_UPDATE_NATIVE_TRACE(0x413FDBDDu,cpu,fp,flags); /* je 0x413fdd0f */ if(equal())goto L413FDD0F;goto L413FDBE3;
L413FDBE3: FC_UPDATE_NATIVE_TRACE(0x413FDBE3u,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x22c] */ xmm_load((g(R::Esp)+0x22Cu),0,4u,true,false);
 goto L413FDBEC;
L413FDBEC: FC_UPDATE_NATIVE_TRACE(0x413FDBECu,cpu,fp,flags); /* addss xmm0, dword ptr [esp + 0x220] */ numeric(0x413FDBECu,Op::Addss,0u,0u,Kind::CapturedMemory,(g(R::Esp)+0x220u),true,4u);
 goto L413FDBF5;
L413FDBF5: FC_UPDATE_NATIVE_TRACE(0x413FDBF5u,cpu,fp,flags); /* mulss xmm0, dword ptr [0x4205a518] */ numeric(0x413FDBF5u,Op::Mulss,0u,0u,Kind::CapturedMemory,(0x4205A518u),false,4u);
 goto L413FDBFD;
L413FDBFD: FC_UPDATE_NATIVE_TRACE(0x413FDBFDu,cpu,fp,flags); /* mov byte ptr [esp + 0xeb], 1 */ store((g(R::Esp)+0xEBu),0x1u,1u,true);
 goto L413FDC05;
L413FDC05: FC_UPDATE_NATIVE_TRACE(0x413FDC05u,cpu,fp,flags); /* movss xmm1, dword ptr [ebx + 8] */ xmm_load((g(R::Ebx)+0x8u),1,4u,false,false);
 goto L413FDC0A;
L413FDC0A: FC_UPDATE_NATIVE_TRACE(0x413FDC0Au,cpu,fp,flags); /* movss dword ptr [esp + 0x104], xmm1 */ xmm_store((g(R::Esp)+0x104u),1,4u,true,false);
 goto L413FDC13;
L413FDC13: FC_UPDATE_NATIVE_TRACE(0x413FDC13u,cpu,fp,flags); /* movsd xmm3, qword ptr [esp + 0x218] */ xmm_load((g(R::Esp)+0x218u),3,8u,true,false);
 goto L413FDC1C;
L413FDC1C: FC_UPDATE_NATIVE_TRACE(0x413FDC1Cu,cpu,fp,flags); /* movsd xmm2, qword ptr [esp + 0x224] */ xmm_load((g(R::Esp)+0x224u),2,8u,true,false);
 goto L413FDC25;
L413FDC25: FC_UPDATE_NATIVE_TRACE(0x413FDC25u,cpu,fp,flags); /* addps xmm2, xmm3 */ numeric(0x413FDC25u,Op::Addps,2u,3u,Kind::XmmRegister,0u,false,16u);
 goto L413FDC28;
L413FDC28: FC_UPDATE_NATIVE_TRACE(0x413FDC28u,cpu,fp,flags); /* mulps xmm2, xmmword ptr [0x4205a520] */ numeric(0x413FDC28u,Op::Mulps,2u,0u,Kind::CapturedMemory,(0x4205A520u),false,16u);
 goto L413FDC2F;
L413FDC2F: FC_UPDATE_NATIVE_TRACE(0x413FDC2Fu,cpu,fp,flags); /* movsd xmm3, qword ptr [ebx] */ xmm_load((g(R::Ebx)),3,8u,false,false);
 goto L413FDC33;
L413FDC33: FC_UPDATE_NATIVE_TRACE(0x413FDC33u,cpu,fp,flags); /* movlps qword ptr [esp + 0x80], xmm2 */ xmm_store((g(R::Esp)+0x80u),2,8u,true,false);
 goto L413FDC3B;
L413FDC3B: FC_UPDATE_NATIVE_TRACE(0x413FDC3Bu,cpu,fp,flags); /* movss dword ptr [esp + 0x88], xmm0 */ xmm_store((g(R::Esp)+0x88u),0,4u,true,false);
 goto L413FDC44;
L413FDC44: FC_UPDATE_NATIVE_TRACE(0x413FDC44u,cpu,fp,flags); /* subss xmm0, xmm1 */ numeric(0x413FDC44u,Op::Subss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FDC48;
L413FDC48: FC_UPDATE_NATIVE_TRACE(0x413FDC48u,cpu,fp,flags); /* movaps xmm1, xmm0 */ fp.copy_field(xmm(1),0,xmm(0),0,16);
 goto L413FDC4B;
L413FDC4B: FC_UPDATE_NATIVE_TRACE(0x413FDC4Bu,cpu,fp,flags); /* mulss xmm1, xmm0 */ numeric(0x413FDC4Bu,Op::Mulss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FDC4F;
L413FDC4F: FC_UPDATE_NATIVE_TRACE(0x413FDC4Fu,cpu,fp,flags); /* movsd qword ptr [esp + 0xfc], xmm3 */ xmm_store((g(R::Esp)+0xFCu),3,8u,true,false);
 goto L413FDC58;
L413FDC58: FC_UPDATE_NATIVE_TRACE(0x413FDC58u,cpu,fp,flags); /* subps xmm2, xmm3 */ numeric(0x413FDC58u,Op::Subps,2u,3u,Kind::XmmRegister,0u,false,16u);
 goto L413FDC5B;
L413FDC5B: FC_UPDATE_NATIVE_TRACE(0x413FDC5Bu,cpu,fp,flags); /* movaps xmm3, xmm2 */ fp.copy_field(xmm(3),0,xmm(2),0,16);
 goto L413FDC5E;
L413FDC5E: FC_UPDATE_NATIVE_TRACE(0x413FDC5Eu,cpu,fp,flags); /* mulps xmm3, xmm2 */ numeric(0x413FDC5Eu,Op::Mulps,3u,2u,Kind::XmmRegister,0u,false,16u);
 goto L413FDC61;
L413FDC61: FC_UPDATE_NATIVE_TRACE(0x413FDC61u,cpu,fp,flags); /* movaps xmm4, xmm3 */ fp.copy_field(xmm(4),0,xmm(3),0,16);
 goto L413FDC64;
L413FDC64: FC_UPDATE_NATIVE_TRACE(0x413FDC64u,cpu,fp,flags); /* shufps xmm4, xmm3, 0x55 */ shuffle(4,3,0x55u);
 goto L413FDC68;
L413FDC68: FC_UPDATE_NATIVE_TRACE(0x413FDC68u,cpu,fp,flags); /* addss xmm4, xmm3 */ numeric(0x413FDC68u,Op::Addss,4u,3u,Kind::XmmRegister,0u,false,4u);
 goto L413FDC6C;
L413FDC6C: FC_UPDATE_NATIVE_TRACE(0x413FDC6Cu,cpu,fp,flags); /* addss xmm4, xmm1 */ numeric(0x413FDC6Cu,Op::Addss,4u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FDC70;
L413FDC70: FC_UPDATE_NATIVE_TRACE(0x413FDC70u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413FDC73;
L413FDC73: FC_UPDATE_NATIVE_TRACE(0x413FDC73u,cpu,fp,flags); /* sqrtss xmm1, xmm4 */ numeric(0x413FDC73u,Op::Sqrtss,1u,4u,Kind::XmmRegister,0u,false,4u);
 goto L413FDC77;
L413FDC77: FC_UPDATE_NATIVE_TRACE(0x413FDC77u,cpu,fp,flags); /* movss xmm3, dword ptr [0x4205a5cc] */ xmm_load((0x4205A5CCu),3,4u,false,false);
 goto L413FDC7F;
L413FDC7F: FC_UPDATE_NATIVE_TRACE(0x413FDC7Fu,cpu,fp,flags); /* addss xmm3, xmm1 */ numeric(0x413FDC7Fu,Op::Addss,3u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FDC83;
L413FDC83: FC_UPDATE_NATIVE_TRACE(0x413FDC83u,cpu,fp,flags); /* movss xmm4, dword ptr [0x4205a554] */ xmm_load((0x4205A554u),4,4u,false,false);
 goto L413FDC8B;
L413FDC8B: FC_UPDATE_NATIVE_TRACE(0x413FDC8Bu,cpu,fp,flags); /* divss xmm4, xmm3 */ numeric(0x413FDC8Bu,Op::Divss,4u,3u,Kind::XmmRegister,0u,false,4u);
 goto L413FDC8F;
L413FDC8F: FC_UPDATE_NATIVE_TRACE(0x413FDC8Fu,cpu,fp,flags); /* movaps xmm3, xmm4 */ fp.copy_field(xmm(3),0,xmm(4),0,16);
 goto L413FDC92;
L413FDC92: FC_UPDATE_NATIVE_TRACE(0x413FDC92u,cpu,fp,flags); /* unpcklps xmm3, xmm4 */ unpack_low(3,4);
 goto L413FDC95;
L413FDC95: FC_UPDATE_NATIVE_TRACE(0x413FDC95u,cpu,fp,flags); /* mulps xmm3, xmm2 */ numeric(0x413FDC95u,Op::Mulps,3u,2u,Kind::XmmRegister,0u,false,16u);
 goto L413FDC98;
L413FDC98: FC_UPDATE_NATIVE_TRACE(0x413FDC98u,cpu,fp,flags); /* movlps qword ptr [esp + 0x108], xmm3 */ xmm_store((g(R::Esp)+0x108u),3,8u,true,false);
 goto L413FDCA0;
L413FDCA0: FC_UPDATE_NATIVE_TRACE(0x413FDCA0u,cpu,fp,flags); /* mulss xmm4, xmm0 */ numeric(0x413FDCA0u,Op::Mulss,4u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FDCA4;
L413FDCA4: FC_UPDATE_NATIVE_TRACE(0x413FDCA4u,cpu,fp,flags); /* movss dword ptr [esp + 0x110], xmm4 */ xmm_store((g(R::Esp)+0x110u),4,4u,true,false);
 goto L413FDCAD;
L413FDCAD: FC_UPDATE_NATIVE_TRACE(0x413FDCADu,cpu,fp,flags); /* movss dword ptr [esp + 0xf8], xmm1 */ xmm_store((g(R::Esp)+0xF8u),1,4u,true,false);
 goto L413FDCB6;
L413FDCB6: FC_UPDATE_NATIVE_TRACE(0x413FDCB6u,cpu,fp,flags); /* mov byte ptr [esp + 0x8c], 1 */ store((g(R::Esp)+0x8Cu),0x1u,1u,true);
 goto L413FDCBE;
L413FDCBE: FC_UPDATE_NATIVE_TRACE(0x413FDCBEu,cpu,fp,flags); /* sub esp, 0x14 */ {const U left=g(R::Esp),right=0x14u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FDCC1;
L413FDCC1: FC_UPDATE_NATIVE_TRACE(0x413FDCC1u,cpu,fp,flags); /* movups xmm0, xmmword ptr [esp + 0x94] */ xmm_load((g(R::Esp)+0x94u),0,16u,true,false);
 goto L413FDCC9;
L413FDCC9: FC_UPDATE_NATIVE_TRACE(0x413FDCC9u,cpu,fp,flags); /* movups xmmword ptr [esp + 4], xmm0 */ xmm_store((g(R::Esp)+0x4u),0,16u,true,false);
 goto L413FDCCE;
L413FDCCE: FC_UPDATE_NATIVE_TRACE(0x413FDCCEu,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi),4u,true);
 goto L413FDCD1;
L413FDCD1: FC_UPDATE_NATIVE_TRACE(0x413FDCD1u,cpu,fp,flags); /* lea ecx, [esp + 0xe4] */ set(R::Ecx,(g(R::Esp)+0xE4u));
 goto L413FDCD8;
L413FDCD8: FC_UPDATE_NATIVE_TRACE(0x413FDCD8u,cpu,fp,flags); /* call 0x4136df20 */ invoke(Algorithm::Scalar,0x413FDCD8u);
 goto L413FDCDD;
L413FDCDD: FC_UPDATE_NATIVE_TRACE(0x413FDCDDu,cpu,fp,flags); /* fstp dword ptr [esp + 0x2c] */ numeric(0x413FDCDDu,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x2Cu),true);
 goto L413FDCE1;
L413FDCE1: FC_UPDATE_NATIVE_TRACE(0x413FDCE1u,cpu,fp,flags); /* movss xmm2, dword ptr [esp + 0x2c] */ xmm_load((g(R::Esp)+0x2Cu),2,4u,true,false);
 goto L413FDCE7;
L413FDCE7: FC_UPDATE_NATIVE_TRACE(0x413FDCE7u,cpu,fp,flags); /* cmp byte ptr [esp + 0x1b0], 0 */ {const U left=load((g(R::Esp)+0x1B0u),1u,true),right=0x0u;compare(left,right,8);}
 goto L413FDCEF;
L413FDCEF: FC_UPDATE_NATIVE_TRACE(0x413FDCEFu,cpu,fp,flags); /* jne 0x413fdd20 */ if(!equal())goto L413FDD20;goto L413FDCF1;
L413FDCF1: FC_UPDATE_NATIVE_TRACE(0x413FDCF1u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FDCF4;
L413FDCF4: FC_UPDATE_NATIVE_TRACE(0x413FDCF4u,cpu,fp,flags); /* mov al, 1 */ cpu.reg(R::Eax).write_masked(0xFFu,0x1u);
 goto L413FDCF6;
L413FDCF6: FC_UPDATE_NATIVE_TRACE(0x413FDCF6u,cpu,fp,flags); /* ucomiss xmm2, xmm0 */ numeric(0x413FDCF6u,Op::Ucomiss,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FDCF9;
L413FDCF9: FC_UPDATE_NATIVE_TRACE(0x413FDCF9u,cpu,fp,flags); /* jbe 0x413fde4f */ if(below_equal())goto L413FDE4F;goto L413FDCFF;
L413FDCFF: FC_UPDATE_NATIVE_TRACE(0x413FDCFFu,cpu,fp,flags); /* jmp 0x413fde6c */ goto L413FDE6C;
L413FDD04: FC_UPDATE_NATIVE_TRACE(0x413FDD04u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FDD07;
L413FDD07: FC_UPDATE_NATIVE_TRACE(0x413FDD07u,cpu,fp,flags); /* xorps xmm2, xmm2 */ bit_register(2,2,Bits::Xor);
 goto L413FDD0A;
L413FDD0A: FC_UPDATE_NATIVE_TRACE(0x413FDD0Au,cpu,fp,flags); /* jmp 0x413fde4f */ goto L413FDE4F;
L413FDD0F: FC_UPDATE_NATIVE_TRACE(0x413FDD0Fu,cpu,fp,flags); /* xorps xmm2, xmm2 */ bit_register(2,2,Bits::Xor);
 goto L413FDD12;
L413FDD12: FC_UPDATE_NATIVE_TRACE(0x413FDD12u,cpu,fp,flags); /* cmp byte ptr [esp + 0x1b0], 0 */ {const U left=load((g(R::Esp)+0x1B0u),1u,true),right=0x0u;compare(left,right,8);}
 goto L413FDD1A;
L413FDD1A: FC_UPDATE_NATIVE_TRACE(0x413FDD1Au,cpu,fp,flags); /* je 0x413fde4c */ if(equal())goto L413FDE4C;goto L413FDD20;
L413FDD20: FC_UPDATE_NATIVE_TRACE(0x413FDD20u,cpu,fp,flags); /* movss dword ptr [esp + 8], xmm2 */ xmm_store((g(R::Esp)+0x8u),2,4u,true,false);
 goto L413FDD26;
L413FDD26: FC_UPDATE_NATIVE_TRACE(0x413FDD26u,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x1cc] */ xmm_load((g(R::Esp)+0x1CCu),0,4u,true,false);
 goto L413FDD2F;
L413FDD2F: FC_UPDATE_NATIVE_TRACE(0x413FDD2Fu,cpu,fp,flags); /* addss xmm0, dword ptr [esp + 0x1c0] */ numeric(0x413FDD2Fu,Op::Addss,0u,0u,Kind::CapturedMemory,(g(R::Esp)+0x1C0u),true,4u);
 goto L413FDD38;
L413FDD38: FC_UPDATE_NATIVE_TRACE(0x413FDD38u,cpu,fp,flags); /* mulss xmm0, dword ptr [0x4205a518] */ numeric(0x413FDD38u,Op::Mulss,0u,0u,Kind::CapturedMemory,(0x4205A518u),false,4u);
 goto L413FDD40;
L413FDD40: FC_UPDATE_NATIVE_TRACE(0x413FDD40u,cpu,fp,flags); /* mov byte ptr [esp + 0xeb], 1 */ store((g(R::Esp)+0xEBu),0x1u,1u,true);
 goto L413FDD48;
L413FDD48: FC_UPDATE_NATIVE_TRACE(0x413FDD48u,cpu,fp,flags); /* movss xmm1, dword ptr [ebx + 8] */ xmm_load((g(R::Ebx)+0x8u),1,4u,false,false);
 goto L413FDD4D;
L413FDD4D: FC_UPDATE_NATIVE_TRACE(0x413FDD4Du,cpu,fp,flags); /* movss dword ptr [esp + 0x104], xmm1 */ xmm_store((g(R::Esp)+0x104u),1,4u,true,false);
 goto L413FDD56;
L413FDD56: FC_UPDATE_NATIVE_TRACE(0x413FDD56u,cpu,fp,flags); /* movsd xmm3, qword ptr [esp + 0x1b8] */ xmm_load((g(R::Esp)+0x1B8u),3,8u,true,false);
 goto L413FDD5F;
L413FDD5F: FC_UPDATE_NATIVE_TRACE(0x413FDD5Fu,cpu,fp,flags); /* movsd xmm2, qword ptr [esp + 0x1c4] */ xmm_load((g(R::Esp)+0x1C4u),2,8u,true,false);
 goto L413FDD68;
L413FDD68: FC_UPDATE_NATIVE_TRACE(0x413FDD68u,cpu,fp,flags); /* addps xmm2, xmm3 */ numeric(0x413FDD68u,Op::Addps,2u,3u,Kind::XmmRegister,0u,false,16u);
 goto L413FDD6B;
L413FDD6B: FC_UPDATE_NATIVE_TRACE(0x413FDD6Bu,cpu,fp,flags); /* mulps xmm2, xmmword ptr [0x4205a520] */ numeric(0x413FDD6Bu,Op::Mulps,2u,0u,Kind::CapturedMemory,(0x4205A520u),false,16u);
 goto L413FDD72;
L413FDD72: FC_UPDATE_NATIVE_TRACE(0x413FDD72u,cpu,fp,flags); /* movsd xmm3, qword ptr [ebx] */ xmm_load((g(R::Ebx)),3,8u,false,false);
 goto L413FDD76;
L413FDD76: FC_UPDATE_NATIVE_TRACE(0x413FDD76u,cpu,fp,flags); /* movlps qword ptr [esp + 0x80], xmm2 */ xmm_store((g(R::Esp)+0x80u),2,8u,true,false);
 goto L413FDD7E;
L413FDD7E: FC_UPDATE_NATIVE_TRACE(0x413FDD7Eu,cpu,fp,flags); /* movss dword ptr [esp + 0x88], xmm0 */ xmm_store((g(R::Esp)+0x88u),0,4u,true,false);
 goto L413FDD87;
L413FDD87: FC_UPDATE_NATIVE_TRACE(0x413FDD87u,cpu,fp,flags); /* subss xmm0, xmm1 */ numeric(0x413FDD87u,Op::Subss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FDD8B;
L413FDD8B: FC_UPDATE_NATIVE_TRACE(0x413FDD8Bu,cpu,fp,flags); /* movaps xmm1, xmm0 */ fp.copy_field(xmm(1),0,xmm(0),0,16);
 goto L413FDD8E;
L413FDD8E: FC_UPDATE_NATIVE_TRACE(0x413FDD8Eu,cpu,fp,flags); /* mulss xmm1, xmm0 */ numeric(0x413FDD8Eu,Op::Mulss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FDD92;
L413FDD92: FC_UPDATE_NATIVE_TRACE(0x413FDD92u,cpu,fp,flags); /* movsd qword ptr [esp + 0xfc], xmm3 */ xmm_store((g(R::Esp)+0xFCu),3,8u,true,false);
 goto L413FDD9B;
L413FDD9B: FC_UPDATE_NATIVE_TRACE(0x413FDD9Bu,cpu,fp,flags); /* subps xmm2, xmm3 */ numeric(0x413FDD9Bu,Op::Subps,2u,3u,Kind::XmmRegister,0u,false,16u);
 goto L413FDD9E;
L413FDD9E: FC_UPDATE_NATIVE_TRACE(0x413FDD9Eu,cpu,fp,flags); /* movaps xmm3, xmm2 */ fp.copy_field(xmm(3),0,xmm(2),0,16);
 goto L413FDDA1;
L413FDDA1: FC_UPDATE_NATIVE_TRACE(0x413FDDA1u,cpu,fp,flags); /* mulps xmm3, xmm2 */ numeric(0x413FDDA1u,Op::Mulps,3u,2u,Kind::XmmRegister,0u,false,16u);
 goto L413FDDA4;
L413FDDA4: FC_UPDATE_NATIVE_TRACE(0x413FDDA4u,cpu,fp,flags); /* movaps xmm4, xmm3 */ fp.copy_field(xmm(4),0,xmm(3),0,16);
 goto L413FDDA7;
L413FDDA7: FC_UPDATE_NATIVE_TRACE(0x413FDDA7u,cpu,fp,flags); /* shufps xmm4, xmm3, 0x55 */ shuffle(4,3,0x55u);
 goto L413FDDAB;
L413FDDAB: FC_UPDATE_NATIVE_TRACE(0x413FDDABu,cpu,fp,flags); /* addss xmm4, xmm3 */ numeric(0x413FDDABu,Op::Addss,4u,3u,Kind::XmmRegister,0u,false,4u);
 goto L413FDDAF;
L413FDDAF: FC_UPDATE_NATIVE_TRACE(0x413FDDAFu,cpu,fp,flags); /* addss xmm4, xmm1 */ numeric(0x413FDDAFu,Op::Addss,4u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FDDB3;
L413FDDB3: FC_UPDATE_NATIVE_TRACE(0x413FDDB3u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413FDDB6;
L413FDDB6: FC_UPDATE_NATIVE_TRACE(0x413FDDB6u,cpu,fp,flags); /* sqrtss xmm1, xmm4 */ numeric(0x413FDDB6u,Op::Sqrtss,1u,4u,Kind::XmmRegister,0u,false,4u);
 goto L413FDDBA;
L413FDDBA: FC_UPDATE_NATIVE_TRACE(0x413FDDBAu,cpu,fp,flags); /* movss xmm3, dword ptr [0x4205a5cc] */ xmm_load((0x4205A5CCu),3,4u,false,false);
 goto L413FDDC2;
L413FDDC2: FC_UPDATE_NATIVE_TRACE(0x413FDDC2u,cpu,fp,flags); /* addss xmm3, xmm1 */ numeric(0x413FDDC2u,Op::Addss,3u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FDDC6;
L413FDDC6: FC_UPDATE_NATIVE_TRACE(0x413FDDC6u,cpu,fp,flags); /* movss xmm4, dword ptr [0x4205a554] */ xmm_load((0x4205A554u),4,4u,false,false);
 goto L413FDDCE;
L413FDDCE: FC_UPDATE_NATIVE_TRACE(0x413FDDCEu,cpu,fp,flags); /* divss xmm4, xmm3 */ numeric(0x413FDDCEu,Op::Divss,4u,3u,Kind::XmmRegister,0u,false,4u);
 goto L413FDDD2;
L413FDDD2: FC_UPDATE_NATIVE_TRACE(0x413FDDD2u,cpu,fp,flags); /* movaps xmm3, xmm4 */ fp.copy_field(xmm(3),0,xmm(4),0,16);
 goto L413FDDD5;
L413FDDD5: FC_UPDATE_NATIVE_TRACE(0x413FDDD5u,cpu,fp,flags); /* unpcklps xmm3, xmm4 */ unpack_low(3,4);
 goto L413FDDD8;
L413FDDD8: FC_UPDATE_NATIVE_TRACE(0x413FDDD8u,cpu,fp,flags); /* mulps xmm3, xmm2 */ numeric(0x413FDDD8u,Op::Mulps,3u,2u,Kind::XmmRegister,0u,false,16u);
 goto L413FDDDB;
L413FDDDB: FC_UPDATE_NATIVE_TRACE(0x413FDDDBu,cpu,fp,flags); /* movlps qword ptr [esp + 0x108], xmm3 */ xmm_store((g(R::Esp)+0x108u),3,8u,true,false);
 goto L413FDDE3;
L413FDDE3: FC_UPDATE_NATIVE_TRACE(0x413FDDE3u,cpu,fp,flags); /* mulss xmm4, xmm0 */ numeric(0x413FDDE3u,Op::Mulss,4u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FDDE7;
L413FDDE7: FC_UPDATE_NATIVE_TRACE(0x413FDDE7u,cpu,fp,flags); /* movss dword ptr [esp + 0x110], xmm4 */ xmm_store((g(R::Esp)+0x110u),4,4u,true,false);
 goto L413FDDF0;
L413FDDF0: FC_UPDATE_NATIVE_TRACE(0x413FDDF0u,cpu,fp,flags); /* movss dword ptr [esp + 0xf8], xmm1 */ xmm_store((g(R::Esp)+0xF8u),1,4u,true,false);
 goto L413FDDF9;
L413FDDF9: FC_UPDATE_NATIVE_TRACE(0x413FDDF9u,cpu,fp,flags); /* mov byte ptr [esp + 0x8c], 1 */ store((g(R::Esp)+0x8Cu),0x1u,1u,true);
 goto L413FDE01;
L413FDE01: FC_UPDATE_NATIVE_TRACE(0x413FDE01u,cpu,fp,flags); /* sub esp, 0x14 */ {const U left=g(R::Esp),right=0x14u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FDE04;
L413FDE04: FC_UPDATE_NATIVE_TRACE(0x413FDE04u,cpu,fp,flags); /* movups xmm0, xmmword ptr [esp + 0x94] */ xmm_load((g(R::Esp)+0x94u),0,16u,true,false);
 goto L413FDE0C;
L413FDE0C: FC_UPDATE_NATIVE_TRACE(0x413FDE0Cu,cpu,fp,flags); /* movups xmmword ptr [esp + 4], xmm0 */ xmm_store((g(R::Esp)+0x4u),0,16u,true,false);
 goto L413FDE11;
L413FDE11: FC_UPDATE_NATIVE_TRACE(0x413FDE11u,cpu,fp,flags); /* lea eax, [esp + 0x80] */ set(R::Eax,(g(R::Esp)+0x80u));
 goto L413FDE18;
L413FDE18: FC_UPDATE_NATIVE_TRACE(0x413FDE18u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FDE1B;
L413FDE1B: FC_UPDATE_NATIVE_TRACE(0x413FDE1Bu,cpu,fp,flags); /* lea ecx, [esp + 0xe4] */ set(R::Ecx,(g(R::Esp)+0xE4u));
 goto L413FDE22;
L413FDE22: FC_UPDATE_NATIVE_TRACE(0x413FDE22u,cpu,fp,flags); /* call 0x4136df20 */ invoke(Algorithm::Scalar,0x413FDE22u);
 goto L413FDE27;
L413FDE27: FC_UPDATE_NATIVE_TRACE(0x413FDE27u,cpu,fp,flags); /* movss xmm2, dword ptr [esp + 8] */ xmm_load((g(R::Esp)+0x8u),2,4u,true,false);
 goto L413FDE2D;
L413FDE2D: FC_UPDATE_NATIVE_TRACE(0x413FDE2Du,cpu,fp,flags); /* fstp dword ptr [esp + 0x28] */ numeric(0x413FDE2Du,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x28u),true);
 goto L413FDE31;
L413FDE31: FC_UPDATE_NATIVE_TRACE(0x413FDE31u,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x28] */ xmm_load((g(R::Esp)+0x28u),0,4u,true,false);
 goto L413FDE37;
L413FDE37: FC_UPDATE_NATIVE_TRACE(0x413FDE37u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413FDE3A;
L413FDE3A: FC_UPDATE_NATIVE_TRACE(0x413FDE3Au,cpu,fp,flags); /* ucomiss xmm0, xmm1 */ numeric(0x413FDE3Au,Op::Ucomiss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FDE3D;
L413FDE3D: FC_UPDATE_NATIVE_TRACE(0x413FDE3Du,cpu,fp,flags); /* setbe cl */ cpu.reg(R::Ecx).write_masked(0xFFu,(below_equal()?1u:0u));
 goto L413FDE40;
L413FDE40: FC_UPDATE_NATIVE_TRACE(0x413FDE40u,cpu,fp,flags); /* ucomiss xmm2, xmm1 */ numeric(0x413FDE40u,Op::Ucomiss,2u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FDE43;
L413FDE43: FC_UPDATE_NATIVE_TRACE(0x413FDE43u,cpu,fp,flags); /* seta al */ cpu.reg(R::Eax).write_masked(0xFFu,(above()?1u:0u));
 goto L413FDE46;
L413FDE46: FC_UPDATE_NATIVE_TRACE(0x413FDE46u,cpu,fp,flags); /* xor cl, al */ {const U result=((cpu.reg(R::Ecx).read_masked(0xFFu)))^((cpu.reg(R::Eax).read_masked(0xFFu)));cpu.reg(R::Ecx).write_masked(0xFFu,result);logical(result,8);}
 goto L413FDE48;
L413FDE48: FC_UPDATE_NATIVE_TRACE(0x413FDE48u,cpu,fp,flags); /* jne 0x413fde4f */ if(!equal())goto L413FDE4F;goto L413FDE4A;
L413FDE4A: FC_UPDATE_NATIVE_TRACE(0x413FDE4Au,cpu,fp,flags); /* jmp 0x413fde6c */ goto L413FDE6C;
L413FDE4C: FC_UPDATE_NATIVE_TRACE(0x413FDE4Cu,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FDE4F;
L413FDE4F: FC_UPDATE_NATIVE_TRACE(0x413FDE4Fu,cpu,fp,flags); /* movaps xmm1, xmm0 */ fp.copy_field(xmm(1),0,xmm(0),0,16);
 goto L413FDE52;
L413FDE52: FC_UPDATE_NATIVE_TRACE(0x413FDE52u,cpu,fp,flags); /* subss xmm1, xmm2 */ numeric(0x413FDE52u,Op::Subss,1u,2u,Kind::XmmRegister,0u,false,4u);
 goto L413FDE56;
L413FDE56: FC_UPDATE_NATIVE_TRACE(0x413FDE56u,cpu,fp,flags); /* andps xmm1, xmmword ptr [0x4205a540] */ bit_memory((0x4205A540u),1,Bits::And,false);
 goto L413FDE5D;
L413FDE5D: FC_UPDATE_NATIVE_TRACE(0x413FDE5Du,cpu,fp,flags); /* ucomiss xmm1, dword ptr [0x4205ac84] */ numeric(0x413FDE5Du,Op::Ucomiss,1u,0u,Kind::CapturedMemory,(0x4205AC84u),false,4u);
 goto L413FDE64;
L413FDE64: FC_UPDATE_NATIVE_TRACE(0x413FDE64u,cpu,fp,flags); /* jbe 0x413fde7c */ if(below_equal())goto L413FDE7C;goto L413FDE66;
L413FDE66: FC_UPDATE_NATIVE_TRACE(0x413FDE66u,cpu,fp,flags); /* ucomiss xmm2, xmm0 */ numeric(0x413FDE66u,Op::Ucomiss,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FDE69;
L413FDE69: FC_UPDATE_NATIVE_TRACE(0x413FDE69u,cpu,fp,flags); /* seta al */ cpu.reg(R::Eax).write_masked(0xFFu,(above()?1u:0u));
 goto L413FDE6C;
L413FDE6C: FC_UPDATE_NATIVE_TRACE(0x413FDE6Cu,cpu,fp,flags); /* movzx eax, al */ set(R::Eax,(cpu.reg(R::Eax).read_masked(0xFFu)));
 goto L413FDE6F;
L413FDE6F: FC_UPDATE_NATIVE_TRACE(0x413FDE6Fu,cpu,fp,flags); /* inc eax */ change_one(R::Eax,true);
 goto L413FDE70;
L413FDE70: FC_UPDATE_NATIVE_TRACE(0x413FDE70u,cpu,fp,flags); /* mov dword ptr [esi + 0x48], eax */ store((g(R::Esi)+0x48u),g(R::Eax),4u,false);
 goto L413FDE73;
L413FDE73: FC_UPDATE_NATIVE_TRACE(0x413FDE73u,cpu,fp,flags); /* mov byte ptr [esi + 0x44], 1 */ store((g(R::Esi)+0x44u),0x1u,1u,false);
 goto L413FDE77;
L413FDE77: FC_UPDATE_NATIVE_TRACE(0x413FDE77u,cpu,fp,flags); /* jmp 0x413fe6f0 */ goto L413FE6F0;
L413FDE7C: FC_UPDATE_NATIVE_TRACE(0x413FDE7Cu,cpu,fp,flags); /* cmp dword ptr [esi + 0x48], 0 */ {const U left=load((g(R::Esi)+0x48u),4u,false),right=0x0u;compare(left,right,32);}
 goto L413FDE80;
L413FDE80: FC_UPDATE_NATIVE_TRACE(0x413FDE80u,cpu,fp,flags); /* je 0x413fde8b */ if(equal())goto L413FDE8B;goto L413FDE82;
L413FDE82: FC_UPDATE_NATIVE_TRACE(0x413FDE82u,cpu,fp,flags); /* mov byte ptr [esi + 0x44], 1 */ store((g(R::Esi)+0x44u),0x1u,1u,false);
 goto L413FDE86;
L413FDE86: FC_UPDATE_NATIVE_TRACE(0x413FDE86u,cpu,fp,flags); /* jmp 0x413fe6f0 */ goto L413FE6F0;
L413FDE8B: FC_UPDATE_NATIVE_TRACE(0x413FDE8Bu,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x98] */ xmm_load((g(R::Esi)+0x98u),0,4u,false,false);
 goto L413FDE93;
L413FDE93: FC_UPDATE_NATIVE_TRACE(0x413FDE93u,cpu,fp,flags); /* mulss xmm0, dword ptr [0x4205af40] */ numeric(0x413FDE93u,Op::Mulss,0u,0u,Kind::CapturedMemory,(0x4205AF40u),false,4u);
 goto L413FDE9B;
L413FDE9B: FC_UPDATE_NATIVE_TRACE(0x413FDE9Bu,cpu,fp,flags); /* addss xmm0, dword ptr [0x4205ac74] */ numeric(0x413FDE9Bu,Op::Addss,0u,0u,Kind::CapturedMemory,(0x4205AC74u),false,4u);
 goto L413FDEA3;
L413FDEA3: FC_UPDATE_NATIVE_TRACE(0x413FDEA3u,cpu,fp,flags); /* addss xmm0, dword ptr [esi + 8] */ numeric(0x413FDEA3u,Op::Addss,0u,0u,Kind::CapturedMemory,(g(R::Esi)+0x8u),false,4u);
 goto L413FDEA8;
L413FDEA8: FC_UPDATE_NATIVE_TRACE(0x413FDEA8u,cpu,fp,flags); /* movss dword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,4u,true,false);
 goto L413FDEAE;
L413FDEAE: FC_UPDATE_NATIVE_TRACE(0x413FDEAEu,cpu,fp,flags); /* movsd xmm0, qword ptr [esi] */ xmm_load((g(R::Esi)),0,8u,false,false);
 goto L413FDEB2;
L413FDEB2: FC_UPDATE_NATIVE_TRACE(0x413FDEB2u,cpu,fp,flags); /* movaps xmmword ptr [esp + 0x10], xmm0 */ xmm_store((g(R::Esp)+0x10u),0,16u,true,true);
 goto L413FDEB7;
L413FDEB7: FC_UPDATE_NATIVE_TRACE(0x413FDEB7u,cpu,fp,flags); /* lea edi, [esi + 0x78c0] */ set(R::Edi,(g(R::Esi)+0x78C0u));
 goto L413FDEBD;
L413FDEBD: FC_UPDATE_NATIVE_TRACE(0x413FDEBDu,cpu,fp,flags); /* lea ebx, [esi + 0xc0] */ set(R::Ebx,(g(R::Esi)+0xC0u));
 goto L413FDEC3;
L413FDEC3: FC_UPDATE_NATIVE_TRACE(0x413FDEC3u,cpu,fp,flags); /* mov byte ptr [esp + 0x214], 0 */ store((g(R::Esp)+0x214u),0x0u,1u,true);
 goto L413FDECB;
L413FDECB: FC_UPDATE_NATIVE_TRACE(0x413FDECBu,cpu,fp,flags); /* sub esp, 8 */ {const U left=g(R::Esp),right=0x8u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FDECE;
L413FDECE: FC_UPDATE_NATIVE_TRACE(0x413FDECEu,cpu,fp,flags); /* movsd xmm0, qword ptr [esp + 0x218] */ xmm_load((g(R::Esp)+0x218u),0,8u,true,false);
 goto L413FDED7;
L413FDED7: FC_UPDATE_NATIVE_TRACE(0x413FDED7u,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413FDEDC;
L413FDEDC: FC_UPDATE_NATIVE_TRACE(0x413FDEDCu,cpu,fp,flags); /* mov ecx, esi */ cpu.reg(R::Ecx)=cpu.reg(R::Esi);
 goto L413FDEDE;
L413FDEDE: FC_UPDATE_NATIVE_TRACE(0x413FDEDEu,cpu,fp,flags); /* call 0x413f3ac0 */ invoke(Algorithm::History,0x413FDEDEu);
 goto L413FDEE3;
L413FDEE3: FC_UPDATE_NATIVE_TRACE(0x413FDEE3u,cpu,fp,flags); /* call 0x41b8ad90 */ invoke(Algorithm::Suppression,0x413FDEE3u);
 goto L413FDEE8;
L413FDEE8: FC_UPDATE_NATIVE_TRACE(0x413FDEE8u,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu));logical(left&right,8);}
 goto L413FDEEA;
L413FDEEA: FC_UPDATE_NATIVE_TRACE(0x413FDEEAu,cpu,fp,flags); /* mov dword ptr [esp + 0xc], edi */ store((g(R::Esp)+0xCu),g(R::Edi),4u,true);
 goto L413FDEEE;
L413FDEEE: FC_UPDATE_NATIVE_TRACE(0x413FDEEEu,cpu,fp,flags); /* mov dword ptr [esp + 0x30], ebx */ store((g(R::Esp)+0x30u),g(R::Ebx),4u,true);
 goto L413FDEF2;
L413FDEF2: FC_UPDATE_NATIVE_TRACE(0x413FDEF2u,cpu,fp,flags); /* cmovne edi, ebx */ if(!equal())cpu.reg(R::Edi)=cpu.reg(R::Ebx);
 goto L413FDEF5;
L413FDEF5: FC_UPDATE_NATIVE_TRACE(0x413FDEF5u,cpu,fp,flags); /* lea ecx, [esp + 0xd0] */ set(R::Ecx,(g(R::Esp)+0xD0u));
 goto L413FDEFC;
L413FDEFC: FC_UPDATE_NATIVE_TRACE(0x413FDEFCu,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L413FDEFD;
L413FDEFD: FC_UPDATE_NATIVE_TRACE(0x413FDEFDu,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L413FDEFF;
L413FDEFF: FC_UPDATE_NATIVE_TRACE(0x413FDEFFu,cpu,fp,flags); /* push dword ptr [ebp + 8] */ cpu.push_word(load((g(R::Ebp)+0x8u),4u,true));
 goto L413FDF02;
L413FDF02: FC_UPDATE_NATIVE_TRACE(0x413FDF02u,cpu,fp,flags); /* call 0x412f6f30 */ invoke(Algorithm::Bounds,0x413FDF02u);
 goto L413FDF07;
L413FDF07: FC_UPDATE_NATIVE_TRACE(0x413FDF07u,cpu,fp,flags); /* movaps xmm7, xmmword ptr [esp + 0x10] */ xmm_load((g(R::Esp)+0x10u),7,16u,true,true);
 goto L413FDF0C;
L413FDF0C: FC_UPDATE_NATIVE_TRACE(0x413FDF0Cu,cpu,fp,flags); /* movsd xmm0, qword ptr [esp + 0xd8] */ xmm_load((g(R::Esp)+0xD8u),0,8u,true,false);
 goto L413FDF15;
L413FDF15: FC_UPDATE_NATIVE_TRACE(0x413FDF15u,cpu,fp,flags); /* movsd xmm1, qword ptr [esp + 0xe4] */ xmm_load((g(R::Esp)+0xE4u),1,8u,true,false);
 goto L413FDF1E;
L413FDF1E: FC_UPDATE_NATIVE_TRACE(0x413FDF1Eu,cpu,fp,flags); /* addps xmm1, xmm0 */ numeric(0x413FDF1Eu,Op::Addps,1u,0u,Kind::XmmRegister,0u,false,16u);
 goto L413FDF21;
L413FDF21: FC_UPDATE_NATIVE_TRACE(0x413FDF21u,cpu,fp,flags); /* mulps xmm1, xmmword ptr [0x4206d060] */ numeric(0x413FDF21u,Op::Mulps,1u,0u,Kind::CapturedMemory,(0x4206D060u),false,16u);
 goto L413FDF28;
L413FDF28: FC_UPDATE_NATIVE_TRACE(0x413FDF28u,cpu,fp,flags); /* addps xmm1, xmm7 */ numeric(0x413FDF28u,Op::Addps,1u,7u,Kind::XmmRegister,0u,false,16u);
 goto L413FDF2B;
L413FDF2B: FC_UPDATE_NATIVE_TRACE(0x413FDF2Bu,cpu,fp,flags); /* mulps xmm1, xmm1 */ numeric(0x413FDF2Bu,Op::Mulps,1u,1u,Kind::XmmRegister,0u,false,16u);
 goto L413FDF2E;
L413FDF2E: FC_UPDATE_NATIVE_TRACE(0x413FDF2Eu,cpu,fp,flags); /* movaps xmm0, xmm1 */ fp.copy_field(xmm(0),0,xmm(1),0,16);
 goto L413FDF31;
L413FDF31: FC_UPDATE_NATIVE_TRACE(0x413FDF31u,cpu,fp,flags); /* shufps xmm0, xmm1, 0x55 */ shuffle(0,1,0x55u);
 goto L413FDF35;
L413FDF35: FC_UPDATE_NATIVE_TRACE(0x413FDF35u,cpu,fp,flags); /* addss xmm0, xmm1 */ numeric(0x413FDF35u,Op::Addss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FDF39;
L413FDF39: FC_UPDATE_NATIVE_TRACE(0x413FDF39u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413FDF3C;
L413FDF3C: FC_UPDATE_NATIVE_TRACE(0x413FDF3Cu,cpu,fp,flags); /* sqrtss xmm1, xmm0 */ numeric(0x413FDF3Cu,Op::Sqrtss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FDF40;
L413FDF40: FC_UPDATE_NATIVE_TRACE(0x413FDF40u,cpu,fp,flags); /* maxss xmm1, dword ptr [0x4205a580] */ numeric(0x413FDF40u,Op::Maxss,1u,0u,Kind::CapturedMemory,(0x4205A580u),false,4u);
 goto L413FDF48;
L413FDF48: FC_UPDATE_NATIVE_TRACE(0x413FDF48u,cpu,fp,flags); /* movss xmm0, dword ptr [0x420747f0] */ xmm_load((0x420747F0u),0,4u,false,false);
 goto L413FDF50;
L413FDF50: FC_UPDATE_NATIVE_TRACE(0x413FDF50u,cpu,fp,flags); /* minss xmm1, xmm0 */ numeric(0x413FDF50u,Op::Minss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FDF54;
L413FDF54: FC_UPDATE_NATIVE_TRACE(0x413FDF54u,cpu,fp,flags); /* ucomiss xmm1, xmm0 */ numeric(0x413FDF54u,Op::Ucomiss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FDF57;
L413FDF57: FC_UPDATE_NATIVE_TRACE(0x413FDF57u,cpu,fp,flags); /* je 0x413fe0e7 */ if(equal())goto L413FE0E7;goto L413FDF5D;
L413FDF5D: FC_UPDATE_NATIVE_TRACE(0x413FDF5Du,cpu,fp,flags); /* lea ebx, [esi + 0xa8c0] */ set(R::Ebx,(g(R::Esi)+0xA8C0u));
 goto L413FDF63;
L413FDF63: FC_UPDATE_NATIVE_TRACE(0x413FDF63u,cpu,fp,flags); /* lea edi, [esi + 0x30c0] */ set(R::Edi,(g(R::Esi)+0x30C0u));
 goto L413FDF69;
L413FDF69: FC_UPDATE_NATIVE_TRACE(0x413FDF69u,cpu,fp,flags); /* mov byte ptr [esp + 0x214], 0 */ store((g(R::Esp)+0x214u),0x0u,1u,true);
 goto L413FDF71;
L413FDF71: FC_UPDATE_NATIVE_TRACE(0x413FDF71u,cpu,fp,flags); /* sub esp, 8 */ {const U left=g(R::Esp),right=0x8u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FDF74;
L413FDF74: FC_UPDATE_NATIVE_TRACE(0x413FDF74u,cpu,fp,flags); /* movsd xmm0, qword ptr [esp + 0x218] */ xmm_load((g(R::Esp)+0x218u),0,8u,true,false);
 goto L413FDF7D;
L413FDF7D: FC_UPDATE_NATIVE_TRACE(0x413FDF7Du,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413FDF82;
L413FDF82: FC_UPDATE_NATIVE_TRACE(0x413FDF82u,cpu,fp,flags); /* mov ecx, esi */ cpu.reg(R::Ecx)=cpu.reg(R::Esi);
 goto L413FDF84;
L413FDF84: FC_UPDATE_NATIVE_TRACE(0x413FDF84u,cpu,fp,flags); /* movaps xmmword ptr [esp + 0x48], xmm1 */ xmm_store((g(R::Esp)+0x48u),1,16u,true,true);
 goto L413FDF89;
L413FDF89: FC_UPDATE_NATIVE_TRACE(0x413FDF89u,cpu,fp,flags); /* call 0x413f3ac0 */ invoke(Algorithm::History,0x413FDF89u);
 goto L413FDF8E;
L413FDF8E: FC_UPDATE_NATIVE_TRACE(0x413FDF8Eu,cpu,fp,flags); /* call 0x41b8ad90 */ invoke(Algorithm::Suppression,0x413FDF8Eu);
 goto L413FDF93;
L413FDF93: FC_UPDATE_NATIVE_TRACE(0x413FDF93u,cpu,fp,flags); /* test byte ptr [esi + 0xb0], 0x20 */ {const U left=load((g(R::Esi)+0xB0u),1u,false),right=0x20u;logical(left&right,8);}
 goto L413FDF9A;
L413FDF9A: FC_UPDATE_NATIVE_TRACE(0x413FDF9Au,cpu,fp,flags); /* cmove ebx, dword ptr [esp + 0xc] */ {const bool take=equal();const U source=load((g(R::Esp)+0xCu),4u,true);if(take)set(R::Ebx,source);}
 goto L413FDF9F;
L413FDF9F: FC_UPDATE_NATIVE_TRACE(0x413FDF9Fu,cpu,fp,flags); /* cmove edi, dword ptr [esp + 0x30] */ {const bool take=equal();const U source=load((g(R::Esp)+0x30u),4u,true);if(take)set(R::Edi,source);}
 goto L413FDFA4;
L413FDFA4: FC_UPDATE_NATIVE_TRACE(0x413FDFA4u,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu));logical(left&right,8);}
 goto L413FDFA6;
L413FDFA6: FC_UPDATE_NATIVE_TRACE(0x413FDFA6u,cpu,fp,flags); /* cmove edi, ebx */ if(equal())cpu.reg(R::Edi)=cpu.reg(R::Ebx);
 goto L413FDFA9;
L413FDFA9: FC_UPDATE_NATIVE_TRACE(0x413FDFA9u,cpu,fp,flags); /* lea ecx, [esp + 0xd0] */ set(R::Ecx,(g(R::Esp)+0xD0u));
 goto L413FDFB0;
L413FDFB0: FC_UPDATE_NATIVE_TRACE(0x413FDFB0u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L413FDFB1;
L413FDFB1: FC_UPDATE_NATIVE_TRACE(0x413FDFB1u,cpu,fp,flags); /* mov eax, dword ptr [ebp + 8] */ set(R::Eax,load((g(R::Ebp)+0x8u),4u,true));
 goto L413FDFB4;
L413FDFB4: FC_UPDATE_NATIVE_TRACE(0x413FDFB4u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L413FDFB6;
L413FDFB6: FC_UPDATE_NATIVE_TRACE(0x413FDFB6u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L413FDFB7;
L413FDFB7: FC_UPDATE_NATIVE_TRACE(0x413FDFB7u,cpu,fp,flags); /* call 0x412f6f30 */ invoke(Algorithm::Bounds,0x413FDFB7u);
 goto L413FDFBC;
L413FDFBC: FC_UPDATE_NATIVE_TRACE(0x413FDFBCu,cpu,fp,flags); /* movaps xmm7, xmmword ptr [esp + 0x10] */ xmm_load((g(R::Esp)+0x10u),7,16u,true,true);
 goto L413FDFC1;
L413FDFC1: FC_UPDATE_NATIVE_TRACE(0x413FDFC1u,cpu,fp,flags); /* movsd xmm0, qword ptr [esp + 0xd8] */ xmm_load((g(R::Esp)+0xD8u),0,8u,true,false);
 goto L413FDFCA;
L413FDFCA: FC_UPDATE_NATIVE_TRACE(0x413FDFCAu,cpu,fp,flags); /* movsd xmm1, qword ptr [esp + 0xe4] */ xmm_load((g(R::Esp)+0xE4u),1,8u,true,false);
 goto L413FDFD3;
L413FDFD3: FC_UPDATE_NATIVE_TRACE(0x413FDFD3u,cpu,fp,flags); /* addps xmm1, xmm0 */ numeric(0x413FDFD3u,Op::Addps,1u,0u,Kind::XmmRegister,0u,false,16u);
 goto L413FDFD6;
L413FDFD6: FC_UPDATE_NATIVE_TRACE(0x413FDFD6u,cpu,fp,flags); /* mulps xmm1, xmmword ptr [0x4206d060] */ numeric(0x413FDFD6u,Op::Mulps,1u,0u,Kind::CapturedMemory,(0x4206D060u),false,16u);
 goto L413FDFDD;
L413FDFDD: FC_UPDATE_NATIVE_TRACE(0x413FDFDDu,cpu,fp,flags); /* addps xmm1, xmm7 */ numeric(0x413FDFDDu,Op::Addps,1u,7u,Kind::XmmRegister,0u,false,16u);
 goto L413FDFE0;
L413FDFE0: FC_UPDATE_NATIVE_TRACE(0x413FDFE0u,cpu,fp,flags); /* mulps xmm1, xmm1 */ numeric(0x413FDFE0u,Op::Mulps,1u,1u,Kind::XmmRegister,0u,false,16u);
 goto L413FDFE3;
L413FDFE3: FC_UPDATE_NATIVE_TRACE(0x413FDFE3u,cpu,fp,flags); /* movaps xmm0, xmm1 */ fp.copy_field(xmm(0),0,xmm(1),0,16);
 goto L413FDFE6;
L413FDFE6: FC_UPDATE_NATIVE_TRACE(0x413FDFE6u,cpu,fp,flags); /* shufps xmm0, xmm1, 0x55 */ shuffle(0,1,0x55u);
 goto L413FDFEA;
L413FDFEA: FC_UPDATE_NATIVE_TRACE(0x413FDFEAu,cpu,fp,flags); /* addss xmm0, xmm1 */ numeric(0x413FDFEAu,Op::Addss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FDFEE;
L413FDFEE: FC_UPDATE_NATIVE_TRACE(0x413FDFEEu,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413FDFF1;
L413FDFF1: FC_UPDATE_NATIVE_TRACE(0x413FDFF1u,cpu,fp,flags); /* sqrtss xmm1, xmm0 */ numeric(0x413FDFF1u,Op::Sqrtss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FDFF5;
L413FDFF5: FC_UPDATE_NATIVE_TRACE(0x413FDFF5u,cpu,fp,flags); /* movaps xmm3, xmmword ptr [esp + 0x40] */ xmm_load((g(R::Esp)+0x40u),3,16u,true,true);
 goto L413FDFFA;
L413FDFFA: FC_UPDATE_NATIVE_TRACE(0x413FDFFAu,cpu,fp,flags); /* maxss xmm3, xmm1 */ numeric(0x413FDFFAu,Op::Maxss,3u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FDFFE;
L413FDFFE: FC_UPDATE_NATIVE_TRACE(0x413FDFFEu,cpu,fp,flags); /* movss xmm0, dword ptr [0x420747f0] */ xmm_load((0x420747F0u),0,4u,false,false);
 goto L413FE006;
L413FE006: FC_UPDATE_NATIVE_TRACE(0x413FE006u,cpu,fp,flags); /* movaps xmm2, xmm0 */ fp.copy_field(xmm(2),0,xmm(0),0,16);
 goto L413FE009;
L413FE009: FC_UPDATE_NATIVE_TRACE(0x413FE009u,cpu,fp,flags); /* cmpltss xmm2, xmm1 */ numeric(0x413FE009u,Op::CmpLtSs,2u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FE00E;
L413FE00E: FC_UPDATE_NATIVE_TRACE(0x413FE00Eu,cpu,fp,flags); /* movaps xmm1, xmm2 */ fp.copy_field(xmm(1),0,xmm(2),0,16);
 goto L413FE011;
L413FE011: FC_UPDATE_NATIVE_TRACE(0x413FE011u,cpu,fp,flags); /* andnps xmm1, xmm3 */ bit_register(1,3,Bits::AndNot);
 goto L413FE014;
L413FE014: FC_UPDATE_NATIVE_TRACE(0x413FE014u,cpu,fp,flags); /* andps xmm2, xmm0 */ bit_register(2,0,Bits::And);
 goto L413FE017;
L413FE017: FC_UPDATE_NATIVE_TRACE(0x413FE017u,cpu,fp,flags); /* orps xmm2, xmm1 */ bit_register(2,1,Bits::Or);
 goto L413FE01A;
L413FE01A: FC_UPDATE_NATIVE_TRACE(0x413FE01Au,cpu,fp,flags); /* ucomiss xmm2, xmm0 */ numeric(0x413FE01Au,Op::Ucomiss,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FE01D;
L413FE01D: FC_UPDATE_NATIVE_TRACE(0x413FE01Du,cpu,fp,flags); /* je 0x413fe0e7 */ if(equal())goto L413FE0E7;goto L413FE023;
L413FE023: FC_UPDATE_NATIVE_TRACE(0x413FE023u,cpu,fp,flags); /* lea ebx, [esi + 0x90c0] */ set(R::Ebx,(g(R::Esi)+0x90C0u));
 goto L413FE029;
L413FE029: FC_UPDATE_NATIVE_TRACE(0x413FE029u,cpu,fp,flags); /* lea edi, [esi + 0x18c0] */ set(R::Edi,(g(R::Esi)+0x18C0u));
 goto L413FE02F;
L413FE02F: FC_UPDATE_NATIVE_TRACE(0x413FE02Fu,cpu,fp,flags); /* mov byte ptr [esp + 0x214], 0 */ store((g(R::Esp)+0x214u),0x0u,1u,true);
 goto L413FE037;
L413FE037: FC_UPDATE_NATIVE_TRACE(0x413FE037u,cpu,fp,flags); /* sub esp, 8 */ {const U left=g(R::Esp),right=0x8u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FE03A;
L413FE03A: FC_UPDATE_NATIVE_TRACE(0x413FE03Au,cpu,fp,flags); /* movsd xmm0, qword ptr [esp + 0x218] */ xmm_load((g(R::Esp)+0x218u),0,8u,true,false);
 goto L413FE043;
L413FE043: FC_UPDATE_NATIVE_TRACE(0x413FE043u,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413FE048;
L413FE048: FC_UPDATE_NATIVE_TRACE(0x413FE048u,cpu,fp,flags); /* mov ecx, esi */ cpu.reg(R::Ecx)=cpu.reg(R::Esi);
 goto L413FE04A;
L413FE04A: FC_UPDATE_NATIVE_TRACE(0x413FE04Au,cpu,fp,flags); /* movaps xmmword ptr [esp + 0x48], xmm2 */ xmm_store((g(R::Esp)+0x48u),2,16u,true,true);
 goto L413FE04F;
L413FE04F: FC_UPDATE_NATIVE_TRACE(0x413FE04Fu,cpu,fp,flags); /* call 0x413f3ac0 */ invoke(Algorithm::History,0x413FE04Fu);
 goto L413FE054;
L413FE054: FC_UPDATE_NATIVE_TRACE(0x413FE054u,cpu,fp,flags); /* call 0x41b8ad90 */ invoke(Algorithm::Suppression,0x413FE054u);
 goto L413FE059;
L413FE059: FC_UPDATE_NATIVE_TRACE(0x413FE059u,cpu,fp,flags); /* test byte ptr [esi + 0xb0], 0x20 */ {const U left=load((g(R::Esi)+0xB0u),1u,false),right=0x20u;logical(left&right,8);}
 goto L413FE060;
L413FE060: FC_UPDATE_NATIVE_TRACE(0x413FE060u,cpu,fp,flags); /* cmove ebx, dword ptr [esp + 0xc] */ {const bool take=equal();const U source=load((g(R::Esp)+0xCu),4u,true);if(take)set(R::Ebx,source);}
 goto L413FE065;
L413FE065: FC_UPDATE_NATIVE_TRACE(0x413FE065u,cpu,fp,flags); /* cmove edi, dword ptr [esp + 0x30] */ {const bool take=equal();const U source=load((g(R::Esp)+0x30u),4u,true);if(take)set(R::Edi,source);}
 goto L413FE06A;
L413FE06A: FC_UPDATE_NATIVE_TRACE(0x413FE06Au,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu));logical(left&right,8);}
 goto L413FE06C;
L413FE06C: FC_UPDATE_NATIVE_TRACE(0x413FE06Cu,cpu,fp,flags); /* cmove edi, ebx */ if(equal())cpu.reg(R::Edi)=cpu.reg(R::Ebx);
 goto L413FE06F;
L413FE06F: FC_UPDATE_NATIVE_TRACE(0x413FE06Fu,cpu,fp,flags); /* lea ecx, [esp + 0xd0] */ set(R::Ecx,(g(R::Esp)+0xD0u));
 goto L413FE076;
L413FE076: FC_UPDATE_NATIVE_TRACE(0x413FE076u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L413FE077;
L413FE077: FC_UPDATE_NATIVE_TRACE(0x413FE077u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L413FE079;
L413FE079: FC_UPDATE_NATIVE_TRACE(0x413FE079u,cpu,fp,flags); /* push dword ptr [ebp + 8] */ cpu.push_word(load((g(R::Ebp)+0x8u),4u,true));
 goto L413FE07C;
L413FE07C: FC_UPDATE_NATIVE_TRACE(0x413FE07Cu,cpu,fp,flags); /* call 0x412f6f30 */ invoke(Algorithm::Bounds,0x413FE07Cu);
 goto L413FE081;
L413FE081: FC_UPDATE_NATIVE_TRACE(0x413FE081u,cpu,fp,flags); /* movaps xmm7, xmmword ptr [esp + 0x10] */ xmm_load((g(R::Esp)+0x10u),7,16u,true,true);
 goto L413FE086;
L413FE086: FC_UPDATE_NATIVE_TRACE(0x413FE086u,cpu,fp,flags); /* movsd xmm0, qword ptr [esp + 0xd8] */ xmm_load((g(R::Esp)+0xD8u),0,8u,true,false);
 goto L413FE08F;
L413FE08F: FC_UPDATE_NATIVE_TRACE(0x413FE08Fu,cpu,fp,flags); /* movsd xmm1, qword ptr [esp + 0xe4] */ xmm_load((g(R::Esp)+0xE4u),1,8u,true,false);
 goto L413FE098;
L413FE098: FC_UPDATE_NATIVE_TRACE(0x413FE098u,cpu,fp,flags); /* addps xmm1, xmm0 */ numeric(0x413FE098u,Op::Addps,1u,0u,Kind::XmmRegister,0u,false,16u);
 goto L413FE09B;
L413FE09B: FC_UPDATE_NATIVE_TRACE(0x413FE09Bu,cpu,fp,flags); /* mulps xmm1, xmmword ptr [0x4206d060] */ numeric(0x413FE09Bu,Op::Mulps,1u,0u,Kind::CapturedMemory,(0x4206D060u),false,16u);
 goto L413FE0A2;
L413FE0A2: FC_UPDATE_NATIVE_TRACE(0x413FE0A2u,cpu,fp,flags); /* addps xmm1, xmm7 */ numeric(0x413FE0A2u,Op::Addps,1u,7u,Kind::XmmRegister,0u,false,16u);
 goto L413FE0A5;
L413FE0A5: FC_UPDATE_NATIVE_TRACE(0x413FE0A5u,cpu,fp,flags); /* mulps xmm1, xmm1 */ numeric(0x413FE0A5u,Op::Mulps,1u,1u,Kind::XmmRegister,0u,false,16u);
 goto L413FE0A8;
L413FE0A8: FC_UPDATE_NATIVE_TRACE(0x413FE0A8u,cpu,fp,flags); /* movaps xmm0, xmm1 */ fp.copy_field(xmm(0),0,xmm(1),0,16);
 goto L413FE0AB;
L413FE0AB: FC_UPDATE_NATIVE_TRACE(0x413FE0ABu,cpu,fp,flags); /* shufps xmm0, xmm1, 0x55 */ shuffle(0,1,0x55u);
 goto L413FE0AF;
L413FE0AF: FC_UPDATE_NATIVE_TRACE(0x413FE0AFu,cpu,fp,flags); /* addss xmm0, xmm1 */ numeric(0x413FE0AFu,Op::Addss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FE0B3;
L413FE0B3: FC_UPDATE_NATIVE_TRACE(0x413FE0B3u,cpu,fp,flags); /* xorps xmm2, xmm2 */ bit_register(2,2,Bits::Xor);
 goto L413FE0B6;
L413FE0B6: FC_UPDATE_NATIVE_TRACE(0x413FE0B6u,cpu,fp,flags); /* sqrtss xmm2, xmm0 */ numeric(0x413FE0B6u,Op::Sqrtss,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FE0BA;
L413FE0BA: FC_UPDATE_NATIVE_TRACE(0x413FE0BAu,cpu,fp,flags); /* movaps xmm3, xmmword ptr [esp + 0x40] */ xmm_load((g(R::Esp)+0x40u),3,16u,true,true);
 goto L413FE0BF;
L413FE0BF: FC_UPDATE_NATIVE_TRACE(0x413FE0BFu,cpu,fp,flags); /* maxss xmm3, xmm2 */ numeric(0x413FE0BFu,Op::Maxss,3u,2u,Kind::XmmRegister,0u,false,4u);
 goto L413FE0C3;
L413FE0C3: FC_UPDATE_NATIVE_TRACE(0x413FE0C3u,cpu,fp,flags); /* movss xmm0, dword ptr [0x420747f0] */ xmm_load((0x420747F0u),0,4u,false,false);
 goto L413FE0CB;
L413FE0CB: FC_UPDATE_NATIVE_TRACE(0x413FE0CBu,cpu,fp,flags); /* movaps xmm1, xmm0 */ fp.copy_field(xmm(1),0,xmm(0),0,16);
 goto L413FE0CE;
L413FE0CE: FC_UPDATE_NATIVE_TRACE(0x413FE0CEu,cpu,fp,flags); /* cmpltss xmm1, xmm2 */ numeric(0x413FE0CEu,Op::CmpLtSs,1u,2u,Kind::XmmRegister,0u,false,4u);
 goto L413FE0D3;
L413FE0D3: FC_UPDATE_NATIVE_TRACE(0x413FE0D3u,cpu,fp,flags); /* movaps xmm2, xmm1 */ fp.copy_field(xmm(2),0,xmm(1),0,16);
 goto L413FE0D6;
L413FE0D6: FC_UPDATE_NATIVE_TRACE(0x413FE0D6u,cpu,fp,flags); /* andnps xmm2, xmm3 */ bit_register(2,3,Bits::AndNot);
 goto L413FE0D9;
L413FE0D9: FC_UPDATE_NATIVE_TRACE(0x413FE0D9u,cpu,fp,flags); /* andps xmm1, xmm0 */ bit_register(1,0,Bits::And);
 goto L413FE0DC;
L413FE0DC: FC_UPDATE_NATIVE_TRACE(0x413FE0DCu,cpu,fp,flags); /* orps xmm1, xmm2 */ bit_register(1,2,Bits::Or);
 goto L413FE0DF;
L413FE0DF: FC_UPDATE_NATIVE_TRACE(0x413FE0DFu,cpu,fp,flags); /* ucomiss xmm1, xmm0 */ numeric(0x413FE0DFu,Op::Ucomiss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FE0E2;
L413FE0E2: FC_UPDATE_NATIVE_TRACE(0x413FE0E2u,cpu,fp,flags); /* je 0x413fe0e7 */ if(equal())goto L413FE0E7;goto L413FE0E4;
L413FE0E4: FC_UPDATE_NATIVE_TRACE(0x413FE0E4u,cpu,fp,flags); /* movaps xmm0, xmm1 */ fp.copy_field(xmm(0),0,xmm(1),0,16);
 goto L413FE0E7;
L413FE0E7: FC_UPDATE_NATIVE_TRACE(0x413FE0E7u,cpu,fp,flags); /* mov eax, dword ptr [ebp + 0x10] */ set(R::Eax,load((g(R::Ebp)+0x10u),4u,true));
 goto L413FE0EA;
L413FE0EA: FC_UPDATE_NATIVE_TRACE(0x413FE0EAu,cpu,fp,flags); /* movss xmm3, dword ptr [eax + 8] */ xmm_load((g(R::Eax)+0x8u),3,4u,false,false);
 goto L413FE0EF;
L413FE0EF: FC_UPDATE_NATIVE_TRACE(0x413FE0EFu,cpu,fp,flags); /* movss xmm2, dword ptr [esp + 8] */ xmm_load((g(R::Esp)+0x8u),2,4u,true,false);
 goto L413FE0F5;
L413FE0F5: FC_UPDATE_NATIVE_TRACE(0x413FE0F5u,cpu,fp,flags); /* subss xmm2, xmm3 */ numeric(0x413FE0F5u,Op::Subss,2u,3u,Kind::XmmRegister,0u,false,4u);
 goto L413FE0F9;
L413FE0F9: FC_UPDATE_NATIVE_TRACE(0x413FE0F9u,cpu,fp,flags); /* movsd xmm1, qword ptr [eax] */ xmm_load((g(R::Eax)),1,8u,false,false);
 goto L413FE0FD;
L413FE0FD: FC_UPDATE_NATIVE_TRACE(0x413FE0FDu,cpu,fp,flags); /* movaps xmm4, xmm7 */ fp.copy_field(xmm(4),0,xmm(7),0,16);
 goto L413FE100;
L413FE100: FC_UPDATE_NATIVE_TRACE(0x413FE100u,cpu,fp,flags); /* subps xmm4, xmm1 */ numeric(0x413FE100u,Op::Subps,4u,1u,Kind::XmmRegister,0u,false,16u);
 goto L413FE103;
L413FE103: FC_UPDATE_NATIVE_TRACE(0x413FE103u,cpu,fp,flags); /* movlps qword ptr [esp + 0x6c], xmm4 */ xmm_store((g(R::Esp)+0x6Cu),4,8u,true,false);
 goto L413FE108;
L413FE108: FC_UPDATE_NATIVE_TRACE(0x413FE108u,cpu,fp,flags); /* movss dword ptr [esp + 0x74], xmm2 */ xmm_store((g(R::Esp)+0x74u),2,4u,true,false);
 goto L413FE10E;
L413FE10E: FC_UPDATE_NATIVE_TRACE(0x413FE10Eu,cpu,fp,flags); /* xorps xmm2, xmm2 */ bit_register(2,2,Bits::Xor);
 goto L413FE111;
L413FE111: FC_UPDATE_NATIVE_TRACE(0x413FE111u,cpu,fp,flags); /* movaps xmm5, xmm4 */ fp.copy_field(xmm(5),0,xmm(4),0,16);
 goto L413FE114;
L413FE114: FC_UPDATE_NATIVE_TRACE(0x413FE114u,cpu,fp,flags); /* cmpeqps xmm5, xmm2 */ numeric(0x413FE114u,Op::CmpEqPs,5u,2u,Kind::XmmRegister,0u,false,16u);
 goto L413FE118;
L413FE118: FC_UPDATE_NATIVE_TRACE(0x413FE118u,cpu,fp,flags); /* movaps xmm6, xmm4 */ fp.copy_field(xmm(6),0,xmm(4),0,16);
 goto L413FE11B;
L413FE11B: FC_UPDATE_NATIVE_TRACE(0x413FE11Bu,cpu,fp,flags); /* shufps xmm6, xmm4, 0x55 */ shuffle(6,4,0x55u);
 goto L413FE11F;
L413FE11F: FC_UPDATE_NATIVE_TRACE(0x413FE11Fu,cpu,fp,flags); /* cmpeqps xmm6, xmm2 */ numeric(0x413FE11Fu,Op::CmpEqPs,6u,2u,Kind::XmmRegister,0u,false,16u);
 goto L413FE123;
L413FE123: FC_UPDATE_NATIVE_TRACE(0x413FE123u,cpu,fp,flags); /* andps xmm6, xmm5 */ bit_register(6,5,Bits::And);
 goto L413FE126;
L413FE126: FC_UPDATE_NATIVE_TRACE(0x413FE126u,cpu,fp,flags); /* movd eax, xmm6 */ set(R::Eax,xmm_word(6));
 goto L413FE12A;
L413FE12A: FC_UPDATE_NATIVE_TRACE(0x413FE12Au,cpu,fp,flags); /* test al, 1 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=0x1u;logical(left&right,8);}
 goto L413FE12C;
L413FE12C: FC_UPDATE_NATIVE_TRACE(0x413FE12Cu,cpu,fp,flags); /* je 0x413fe137 */ if(equal())goto L413FE137;goto L413FE12E;
L413FE12E: FC_UPDATE_NATIVE_TRACE(0x413FE12Eu,cpu,fp,flags); /* movaps xmm5, xmmword ptr [0x4205af30] */ xmm_load((0x4205AF30u),5,16u,false,true);
 goto L413FE135;
L413FE135: FC_UPDATE_NATIVE_TRACE(0x413FE135u,cpu,fp,flags); /* jmp 0x413fe182 */ goto L413FE182;
L413FE137: FC_UPDATE_NATIVE_TRACE(0x413FE137u,cpu,fp,flags); /* movaps xmm6, xmm4 */ fp.copy_field(xmm(6),0,xmm(4),0,16);
 goto L413FE13A;
L413FE13A: FC_UPDATE_NATIVE_TRACE(0x413FE13Au,cpu,fp,flags); /* mulps xmm6, xmm4 */ numeric(0x413FE13Au,Op::Mulps,6u,4u,Kind::XmmRegister,0u,false,16u);
 goto L413FE13D;
L413FE13D: FC_UPDATE_NATIVE_TRACE(0x413FE13Du,cpu,fp,flags); /* movaps xmm5, xmmword ptr [0x4205a560] */ xmm_load((0x4205A560u),5,16u,false,true);
 goto L413FE144;
L413FE144: FC_UPDATE_NATIVE_TRACE(0x413FE144u,cpu,fp,flags); /* xorps xmm5, xmm4 */ bit_register(5,4,Bits::Xor);
 goto L413FE147;
L413FE147: FC_UPDATE_NATIVE_TRACE(0x413FE147u,cpu,fp,flags); /* movaps xmm2, xmm7 */ fp.copy_field(xmm(2),0,xmm(7),0,16);
 goto L413FE14A;
L413FE14A: FC_UPDATE_NATIVE_TRACE(0x413FE14Au,cpu,fp,flags); /* movaps xmm7, xmm6 */ fp.copy_field(xmm(7),0,xmm(6),0,16);
 goto L413FE14D;
L413FE14D: FC_UPDATE_NATIVE_TRACE(0x413FE14Du,cpu,fp,flags); /* shufps xmm7, xmm6, 0x55 */ shuffle(7,6,0x55u);
 goto L413FE151;
L413FE151: FC_UPDATE_NATIVE_TRACE(0x413FE151u,cpu,fp,flags); /* addss xmm7, xmm6 */ numeric(0x413FE151u,Op::Addss,7u,6u,Kind::XmmRegister,0u,false,4u);
 goto L413FE155;
L413FE155: FC_UPDATE_NATIVE_TRACE(0x413FE155u,cpu,fp,flags); /* xorps xmm6, xmm6 */ bit_register(6,6,Bits::Xor);
 goto L413FE158;
L413FE158: FC_UPDATE_NATIVE_TRACE(0x413FE158u,cpu,fp,flags); /* sqrtss xmm6, xmm7 */ numeric(0x413FE158u,Op::Sqrtss,6u,7u,Kind::XmmRegister,0u,false,4u);
 goto L413FE15C;
L413FE15C: FC_UPDATE_NATIVE_TRACE(0x413FE15Cu,cpu,fp,flags); /* addss xmm6, dword ptr [0x4205a5cc] */ numeric(0x413FE15Cu,Op::Addss,6u,0u,Kind::CapturedMemory,(0x4205A5CCu),false,4u);
 goto L413FE164;
L413FE164: FC_UPDATE_NATIVE_TRACE(0x413FE164u,cpu,fp,flags); /* movss xmm7, dword ptr [0x4205a554] */ xmm_load((0x4205A554u),7,4u,false,false);
 goto L413FE16C;
L413FE16C: FC_UPDATE_NATIVE_TRACE(0x413FE16Cu,cpu,fp,flags); /* divss xmm7, xmm6 */ numeric(0x413FE16Cu,Op::Divss,7u,6u,Kind::XmmRegister,0u,false,4u);
 goto L413FE170;
L413FE170: FC_UPDATE_NATIVE_TRACE(0x413FE170u,cpu,fp,flags); /* shufps xmm7, xmm7, 0 */ shuffle(7,7,0x0u);
 goto L413FE174;
L413FE174: FC_UPDATE_NATIVE_TRACE(0x413FE174u,cpu,fp,flags); /* shufps xmm5, xmm4, 0xd4 */ shuffle(5,4,0xD4u);
 goto L413FE178;
L413FE178: FC_UPDATE_NATIVE_TRACE(0x413FE178u,cpu,fp,flags); /* shufps xmm5, xmm4, 0x52 */ shuffle(5,4,0x52u);
 goto L413FE17C;
L413FE17C: FC_UPDATE_NATIVE_TRACE(0x413FE17Cu,cpu,fp,flags); /* mulps xmm5, xmm7 */ numeric(0x413FE17Cu,Op::Mulps,5u,7u,Kind::XmmRegister,0u,false,16u);
 goto L413FE17F;
L413FE17F: FC_UPDATE_NATIVE_TRACE(0x413FE17Fu,cpu,fp,flags); /* movaps xmm7, xmm2 */ fp.copy_field(xmm(7),0,xmm(2),0,16);
 goto L413FE182;
L413FE182: FC_UPDATE_NATIVE_TRACE(0x413FE182u,cpu,fp,flags); /* shufps xmm0, xmm0, 0 */ shuffle(0,0,0x0u);
 goto L413FE186;
L413FE186: FC_UPDATE_NATIVE_TRACE(0x413FE186u,cpu,fp,flags); /* mulps xmm0, xmm5 */ numeric(0x413FE186u,Op::Mulps,0u,5u,Kind::XmmRegister,0u,false,16u);
 goto L413FE189;
L413FE189: FC_UPDATE_NATIVE_TRACE(0x413FE189u,cpu,fp,flags); /* subss xmm3, dword ptr [esp + 8] */ numeric(0x413FE189u,Op::Subss,3u,0u,Kind::CapturedMemory,(g(R::Esp)+0x8u),true,4u);
 goto L413FE18F;
L413FE18F: FC_UPDATE_NATIVE_TRACE(0x413FE18Fu,cpu,fp,flags); /* movss dword ptr [esp + 0x1c8], xmm3 */ xmm_store((g(R::Esp)+0x1C8u),3,4u,true,false);
 goto L413FE198;
L413FE198: FC_UPDATE_NATIVE_TRACE(0x413FE198u,cpu,fp,flags); /* xorps xmm4, xmm4 */ bit_register(4,4,Bits::Xor);
 goto L413FE19B;
L413FE19B: FC_UPDATE_NATIVE_TRACE(0x413FE19Bu,cpu,fp,flags); /* movlps qword ptr [esp + 0x1e0], xmm4 */ xmm_store((g(R::Esp)+0x1E0u),4,8u,true,false);
 goto L413FE1A3;
L413FE1A3: FC_UPDATE_NATIVE_TRACE(0x413FE1A3u,cpu,fp,flags); /* mov dword ptr [esp + 0x1e8], 0 */ store((g(R::Esp)+0x1E8u),0x0u,4u,true);
 goto L413FE1AE;
L413FE1AE: FC_UPDATE_NATIVE_TRACE(0x413FE1AEu,cpu,fp,flags); /* mov dword ptr [esp + 0x1f0], 0 */ store((g(R::Esp)+0x1F0u),0x0u,4u,true);
 goto L413FE1B9;
L413FE1B9: FC_UPDATE_NATIVE_TRACE(0x413FE1B9u,cpu,fp,flags); /* mov byte ptr [esp + 0x1f4], 1 */ store((g(R::Esp)+0x1F4u),0x1u,1u,true);
 goto L413FE1C1;
L413FE1C1: FC_UPDATE_NATIVE_TRACE(0x413FE1C1u,cpu,fp,flags); /* movlps qword ptr [esp + 0x1d0], xmm4 */ xmm_store((g(R::Esp)+0x1D0u),4,8u,true,false);
 goto L413FE1C9;
L413FE1C9: FC_UPDATE_NATIVE_TRACE(0x413FE1C9u,cpu,fp,flags); /* mov dword ptr [esp + 0x1d8], 0 */ store((g(R::Esp)+0x1D8u),0x0u,4u,true);
 goto L413FE1D4;
L413FE1D4: FC_UPDATE_NATIVE_TRACE(0x413FE1D4u,cpu,fp,flags); /* movaps xmm5, xmm7 */ fp.copy_field(xmm(5),0,xmm(7),0,16);
 goto L413FE1D7;
L413FE1D7: FC_UPDATE_NATIVE_TRACE(0x413FE1D7u,cpu,fp,flags); /* subps xmm5, xmm0 */ numeric(0x413FE1D7u,Op::Subps,5u,0u,Kind::XmmRegister,0u,false,16u);
 goto L413FE1DA;
L413FE1DA: FC_UPDATE_NATIVE_TRACE(0x413FE1DAu,cpu,fp,flags); /* movaps xmm6, xmm1 */ fp.copy_field(xmm(6),0,xmm(1),0,16);
 goto L413FE1DD;
L413FE1DD: FC_UPDATE_NATIVE_TRACE(0x413FE1DDu,cpu,fp,flags); /* subps xmm6, xmm5 */ numeric(0x413FE1DDu,Op::Subps,6u,5u,Kind::XmmRegister,0u,false,16u);
 goto L413FE1E0;
L413FE1E0: FC_UPDATE_NATIVE_TRACE(0x413FE1E0u,cpu,fp,flags); /* movlps qword ptr [esp + 0x1c0], xmm6 */ xmm_store((g(R::Esp)+0x1C0u),6,8u,true,false);
 goto L413FE1E8;
L413FE1E8: FC_UPDATE_NATIVE_TRACE(0x413FE1E8u,cpu,fp,flags); /* mulps xmm6, xmm6 */ numeric(0x413FE1E8u,Op::Mulps,6u,6u,Kind::XmmRegister,0u,false,16u);
 goto L413FE1EB;
L413FE1EB: FC_UPDATE_NATIVE_TRACE(0x413FE1EBu,cpu,fp,flags); /* movaps xmm7, xmm6 */ fp.copy_field(xmm(7),0,xmm(6),0,16);
 goto L413FE1EE;
L413FE1EE: FC_UPDATE_NATIVE_TRACE(0x413FE1EEu,cpu,fp,flags); /* shufps xmm7, xmm6, 0x55 */ shuffle(7,6,0x55u);
 goto L413FE1F2;
L413FE1F2: FC_UPDATE_NATIVE_TRACE(0x413FE1F2u,cpu,fp,flags); /* addss xmm7, xmm6 */ numeric(0x413FE1F2u,Op::Addss,7u,6u,Kind::XmmRegister,0u,false,4u);
 goto L413FE1F6;
L413FE1F6: FC_UPDATE_NATIVE_TRACE(0x413FE1F6u,cpu,fp,flags); /* movaps xmm6, xmm3 */ fp.copy_field(xmm(6),0,xmm(3),0,16);
 goto L413FE1F9;
L413FE1F9: FC_UPDATE_NATIVE_TRACE(0x413FE1F9u,cpu,fp,flags); /* mulss xmm6, xmm3 */ numeric(0x413FE1F9u,Op::Mulss,6u,3u,Kind::XmmRegister,0u,false,4u);
 goto L413FE1FD;
L413FE1FD: FC_UPDATE_NATIVE_TRACE(0x413FE1FDu,cpu,fp,flags); /* addss xmm7, xmm6 */ numeric(0x413FE1FDu,Op::Addss,7u,6u,Kind::XmmRegister,0u,false,4u);
 goto L413FE201;
L413FE201: FC_UPDATE_NATIVE_TRACE(0x413FE201u,cpu,fp,flags); /* xorps xmm2, xmm2 */ bit_register(2,2,Bits::Xor);
 goto L413FE204;
L413FE204: FC_UPDATE_NATIVE_TRACE(0x413FE204u,cpu,fp,flags); /* ucomiss xmm7, xmm2 */ numeric(0x413FE204u,Op::Ucomiss,7u,2u,Kind::XmmRegister,0u,false,4u);
 goto L413FE207;
L413FE207: FC_UPDATE_NATIVE_TRACE(0x413FE207u,cpu,fp,flags); /* xorps xmm7, xmm7 */ bit_register(7,7,Bits::Xor);
 goto L413FE20A;
L413FE20A: FC_UPDATE_NATIVE_TRACE(0x413FE20Au,cpu,fp,flags); /* movss dword ptr [esp + 0x98], xmm3 */ xmm_store((g(R::Esp)+0x98u),3,4u,true,false);
 goto L413FE213;
L413FE213: FC_UPDATE_NATIVE_TRACE(0x413FE213u,cpu,fp,flags); /* movlps qword ptr [esp + 0xb0], xmm4 */ xmm_store((g(R::Esp)+0xB0u),4,8u,true,false);
 goto L413FE21B;
L413FE21B: FC_UPDATE_NATIVE_TRACE(0x413FE21Bu,cpu,fp,flags); /* mov dword ptr [esp + 0xb8], 0 */ store((g(R::Esp)+0xB8u),0x0u,4u,true);
 goto L413FE226;
L413FE226: FC_UPDATE_NATIVE_TRACE(0x413FE226u,cpu,fp,flags); /* mov dword ptr [esp + 0xc0], 0 */ store((g(R::Esp)+0xC0u),0x0u,4u,true);
 goto L413FE231;
L413FE231: FC_UPDATE_NATIVE_TRACE(0x413FE231u,cpu,fp,flags); /* mov byte ptr [esp + 0xc4], 1 */ store((g(R::Esp)+0xC4u),0x1u,1u,true);
 goto L413FE239;
L413FE239: FC_UPDATE_NATIVE_TRACE(0x413FE239u,cpu,fp,flags); /* movlps qword ptr [esp + 0xa0], xmm4 */ xmm_store((g(R::Esp)+0xA0u),4,8u,true,false);
 goto L413FE241;
L413FE241: FC_UPDATE_NATIVE_TRACE(0x413FE241u,cpu,fp,flags); /* mov dword ptr [esp + 0xa8], 0 */ store((g(R::Esp)+0xA8u),0x0u,4u,true);
 goto L413FE24C;
L413FE24C: FC_UPDATE_NATIVE_TRACE(0x413FE24Cu,cpu,fp,flags); /* addps xmm0, xmmword ptr [esp + 0x10] */ numeric(0x413FE24Cu,Op::Addps,0u,0u,Kind::CapturedMemory,(g(R::Esp)+0x10u),true,16u);
 goto L413FE251;
L413FE251: FC_UPDATE_NATIVE_TRACE(0x413FE251u,cpu,fp,flags); /* subps xmm1, xmm0 */ numeric(0x413FE251u,Op::Subps,1u,0u,Kind::XmmRegister,0u,false,16u);
 goto L413FE254;
L413FE254: FC_UPDATE_NATIVE_TRACE(0x413FE254u,cpu,fp,flags); /* movlps qword ptr [esp + 0x90], xmm1 */ xmm_store((g(R::Esp)+0x90u),1,8u,true,false);
 goto L413FE25C;
L413FE25C: FC_UPDATE_NATIVE_TRACE(0x413FE25Cu,cpu,fp,flags); /* mulps xmm1, xmm1 */ numeric(0x413FE25Cu,Op::Mulps,1u,1u,Kind::XmmRegister,0u,false,16u);
 goto L413FE25F;
L413FE25F: FC_UPDATE_NATIVE_TRACE(0x413FE25Fu,cpu,fp,flags); /* movaps xmm3, xmm1 */ fp.copy_field(xmm(3),0,xmm(1),0,16);
 goto L413FE262;
L413FE262: FC_UPDATE_NATIVE_TRACE(0x413FE262u,cpu,fp,flags); /* shufps xmm3, xmm1, 0x55 */ shuffle(3,1,0x55u);
 goto L413FE266;
L413FE266: FC_UPDATE_NATIVE_TRACE(0x413FE266u,cpu,fp,flags); /* addss xmm3, xmm1 */ numeric(0x413FE266u,Op::Addss,3u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FE26A;
L413FE26A: FC_UPDATE_NATIVE_TRACE(0x413FE26Au,cpu,fp,flags); /* setne byte ptr [esp + 0x1f5] */ store((g(R::Esp)+0x1F5u),(!equal()?1u:0u),1u,true);
 goto L413FE272;
L413FE272: FC_UPDATE_NATIVE_TRACE(0x413FE272u,cpu,fp,flags); /* addss xmm3, xmm6 */ numeric(0x413FE272u,Op::Addss,3u,6u,Kind::XmmRegister,0u,false,4u);
 goto L413FE276;
L413FE276: FC_UPDATE_NATIVE_TRACE(0x413FE276u,cpu,fp,flags); /* ucomiss xmm3, xmm7 */ numeric(0x413FE276u,Op::Ucomiss,3u,7u,Kind::XmmRegister,0u,false,4u);
 goto L413FE279;
L413FE279: FC_UPDATE_NATIVE_TRACE(0x413FE279u,cpu,fp,flags); /* movlps qword ptr [esp + 0x1b0], xmm5 */ xmm_store((g(R::Esp)+0x1B0u),5,8u,true,false);
 goto L413FE281;
L413FE281: FC_UPDATE_NATIVE_TRACE(0x413FE281u,cpu,fp,flags); /* setne byte ptr [esp + 0xc5] */ store((g(R::Esp)+0xC5u),(!equal()?1u:0u),1u,true);
 goto L413FE289;
L413FE289: FC_UPDATE_NATIVE_TRACE(0x413FE289u,cpu,fp,flags); /* movlps qword ptr [esp + 0x80], xmm0 */ xmm_store((g(R::Esp)+0x80u),0,8u,true,false);
 goto L413FE291;
L413FE291: FC_UPDATE_NATIVE_TRACE(0x413FE291u,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 8] */ xmm_load((g(R::Esp)+0x8u),0,4u,true,false);
 goto L413FE297;
L413FE297: FC_UPDATE_NATIVE_TRACE(0x413FE297u,cpu,fp,flags); /* movss dword ptr [esp + 0x1b8], xmm0 */ xmm_store((g(R::Esp)+0x1B8u),0,4u,true,false);
 goto L413FE2A0;
L413FE2A0: FC_UPDATE_NATIVE_TRACE(0x413FE2A0u,cpu,fp,flags); /* movss dword ptr [esp + 0x88], xmm0 */ xmm_store((g(R::Esp)+0x88u),0,4u,true,false);
 goto L413FE2A9;
L413FE2A9: FC_UPDATE_NATIVE_TRACE(0x413FE2A9u,cpu,fp,flags); /* movaps xmmword ptr [esp + 0xe0], xmm4 */ xmm_store((g(R::Esp)+0xE0u),4,16u,true,true);
 goto L413FE2B1;
L413FE2B1: FC_UPDATE_NATIVE_TRACE(0x413FE2B1u,cpu,fp,flags); /* movaps xmmword ptr [esp + 0xd0], xmm4 */ xmm_store((g(R::Esp)+0xD0u),4,16u,true,true);
 goto L413FE2B9;
L413FE2B9: FC_UPDATE_NATIVE_TRACE(0x413FE2B9u,cpu,fp,flags); /* mov dword ptr [esp + 0xf0], 0 */ store((g(R::Esp)+0xF0u),0x0u,4u,true);
 goto L413FE2C4;
L413FE2C4: FC_UPDATE_NATIVE_TRACE(0x413FE2C4u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [0x4205a5d0] */ xmm_load((0x4205A5D0u),0,16u,false,true);
 goto L413FE2CB;
L413FE2CB: FC_UPDATE_NATIVE_TRACE(0x413FE2CBu,cpu,fp,flags); /* movups xmmword ptr [esp + 0xfc], xmm0 */ xmm_store((g(R::Esp)+0xFCu),0,16u,true,false);
 goto L413FE2D3;
L413FE2D3: FC_UPDATE_NATIVE_TRACE(0x413FE2D3u,cpu,fp,flags); /* movaps xmmword ptr [esp + 0x220], xmm4 */ xmm_store((g(R::Esp)+0x220u),4,16u,true,true);
 goto L413FE2DB;
L413FE2DB: FC_UPDATE_NATIVE_TRACE(0x413FE2DBu,cpu,fp,flags); /* movaps xmmword ptr [esp + 0x210], xmm4 */ xmm_store((g(R::Esp)+0x210u),4,16u,true,true);
 goto L413FE2E3;
L413FE2E3: FC_UPDATE_NATIVE_TRACE(0x413FE2E3u,cpu,fp,flags); /* mov dword ptr [esp + 0x230], 0 */ store((g(R::Esp)+0x230u),0x0u,4u,true);
 goto L413FE2EE;
L413FE2EE: FC_UPDATE_NATIVE_TRACE(0x413FE2EEu,cpu,fp,flags); /* movups xmmword ptr [esp + 0x23c], xmm0 */ xmm_store((g(R::Esp)+0x23Cu),0,16u,true,false);
 goto L413FE2F6;
L413FE2F6: FC_UPDATE_NATIVE_TRACE(0x413FE2F6u,cpu,fp,flags); /* movups xmmword ptr [esp + 0x114], xmm4 */ xmm_store((g(R::Esp)+0x114u),4,16u,true,false);
 goto L413FE2FE;
L413FE2FE: FC_UPDATE_NATIVE_TRACE(0x413FE2FEu,cpu,fp,flags); /* movups xmmword ptr [esp + 0x254], xmm4 */ xmm_store((g(R::Esp)+0x254u),4,16u,true,false);
 goto L413FE306;
L413FE306: FC_UPDATE_NATIVE_TRACE(0x413FE306u,cpu,fp,flags); /* mov dword ptr [esp + 0x68], 0x42074804 */ store((g(R::Esp)+0x68u),0x42074804u,4u,true);
 goto L413FE30E;
L413FE30E: FC_UPDATE_NATIVE_TRACE(0x413FE30Eu,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L413FE314;
L413FE314: FC_UPDATE_NATIVE_TRACE(0x413FE314u,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L413FE31A;
L413FE31A: FC_UPDATE_NATIVE_TRACE(0x413FE31Au,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FE320;
L413FE320: FC_UPDATE_NATIVE_TRACE(0x413FE320u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FE326;
L413FE326: FC_UPDATE_NATIVE_TRACE(0x413FE326u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FE32C;
L413FE32C: FC_UPDATE_NATIVE_TRACE(0x413FE32Cu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FE32F;
L413FE32F: FC_UPDATE_NATIVE_TRACE(0x413FE32Fu,cpu,fp,flags); /* mov eax, 0xb3138e9b */ set(R::Eax,0xB3138E9Bu);
 goto L413FE334;
L413FE334: FC_UPDATE_NATIVE_TRACE(0x413FE334u,cpu,fp,flags); /* ror edx, 0x20 */ rotate(R::Edx,0x20u,false);
 goto L413FE337;
L413FE337: FC_UPDATE_NATIVE_TRACE(0x413FE337u,cpu,fp,flags); /* add eax, 0x2110b1b7 */ {const U left=g(R::Eax),right=0x2110B1B7u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413FE33C;
L413FE33C: FC_UPDATE_NATIVE_TRACE(0x413FE33Cu,cpu,fp,flags); /* add eax, 0x67ed0c1a */ {const U left=g(R::Eax),right=0x67ED0C1Au,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413FE341;
L413FE341: FC_UPDATE_NATIVE_TRACE(0x413FE341u,cpu,fp,flags); /* ror ebx, 0x20 */ rotate(R::Ebx,0x20u,false);
 goto L413FE344;
L413FE344: FC_UPDATE_NATIVE_TRACE(0x413FE344u,cpu,fp,flags); /* ror ecx, 0x20 */ rotate(R::Ecx,0x20u,false);
 goto L413FE347;
L413FE347: FC_UPDATE_NATIVE_TRACE(0x413FE347u,cpu,fp,flags); /* add eax, 0x75239d16 */ {const U left=g(R::Eax),right=0x75239D16u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413FE34C;
L413FE34C: FC_UPDATE_NATIVE_TRACE(0x413FE34Cu,cpu,fp,flags); /* add eax, 0x4ecb169e */ {const U left=g(R::Eax),right=0x4ECB169Eu,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413FE351;
L413FE351: FC_UPDATE_NATIVE_TRACE(0x413FE351u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE352;
L413FE352: FC_UPDATE_NATIVE_TRACE(0x413FE352u,cpu,fp,flags); /* mov dword ptr [esp + 0x5c], eax */ store((g(R::Esp)+0x5Cu),g(R::Eax),4u,true);
 goto L413FE356;
L413FE356: FC_UPDATE_NATIVE_TRACE(0x413FE356u,cpu,fp,flags); /* cmp dword ptr [esp + 0x5c], ecx */ {const U left=load((g(R::Esp)+0x5Cu),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L413FE35A;
L413FE35A: FC_UPDATE_NATIVE_TRACE(0x413FE35Au,cpu,fp,flags); /* je 0x413fe382 */ if(!(equal()))unsupported("reader opaque alternative at413FE35A");goto L413FE382;
L413FE382: FC_UPDATE_NATIVE_TRACE(0x413FE382u,cpu,fp,flags); /* mov dword ptr [esp + 8], esi */ store((g(R::Esp)+0x8u),g(R::Esi),4u,true);
 goto L413FE386;
L413FE386: FC_UPDATE_NATIVE_TRACE(0x413FE386u,cpu,fp,flags); /* mov eax, 0x2dc93974 */ set(R::Eax,c.operands.instruction_operand_word(0x413FE387u));
 goto L413FE38B;
L413FE38B: FC_UPDATE_NATIVE_TRACE(0x413FE38Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE38C;
L413FE38C: FC_UPDATE_NATIVE_TRACE(0x413FE38Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE38D;
L413FE38D: FC_UPDATE_NATIVE_TRACE(0x413FE38Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE38E;
L413FE38E: FC_UPDATE_NATIVE_TRACE(0x413FE38Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE38F;
L413FE38F: FC_UPDATE_NATIVE_TRACE(0x413FE38Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE390;
L413FE390: FC_UPDATE_NATIVE_TRACE(0x413FE390u,cpu,fp,flags); /* ror ecx, 0x20 */ rotate(R::Ecx,0x20u,false);
 goto L413FE393;
L413FE393: FC_UPDATE_NATIVE_TRACE(0x413FE393u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE394;
L413FE394: FC_UPDATE_NATIVE_TRACE(0x413FE394u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE395;
L413FE395: FC_UPDATE_NATIVE_TRACE(0x413FE395u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE396;
L413FE396: FC_UPDATE_NATIVE_TRACE(0x413FE396u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE397;
L413FE397: FC_UPDATE_NATIVE_TRACE(0x413FE397u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE398;
L413FE398: FC_UPDATE_NATIVE_TRACE(0x413FE398u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE399;
L413FE399: FC_UPDATE_NATIVE_TRACE(0x413FE399u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE39A;
L413FE39A: FC_UPDATE_NATIVE_TRACE(0x413FE39Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE39B;
L413FE39B: FC_UPDATE_NATIVE_TRACE(0x413FE39Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE39C;
L413FE39C: FC_UPDATE_NATIVE_TRACE(0x413FE39Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE39D;
L413FE39D: FC_UPDATE_NATIVE_TRACE(0x413FE39Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE39E;
L413FE39E: FC_UPDATE_NATIVE_TRACE(0x413FE39Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE39F;
L413FE39F: FC_UPDATE_NATIVE_TRACE(0x413FE39Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE3A0;
L413FE3A0: FC_UPDATE_NATIVE_TRACE(0x413FE3A0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE3A1;
L413FE3A1: FC_UPDATE_NATIVE_TRACE(0x413FE3A1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE3A2;
L413FE3A2: FC_UPDATE_NATIVE_TRACE(0x413FE3A2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE3A3;
L413FE3A3: FC_UPDATE_NATIVE_TRACE(0x413FE3A3u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE3A4;
L413FE3A4: FC_UPDATE_NATIVE_TRACE(0x413FE3A4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE3A5;
L413FE3A5: FC_UPDATE_NATIVE_TRACE(0x413FE3A5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE3A6;
L413FE3A6: FC_UPDATE_NATIVE_TRACE(0x413FE3A6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE3A7;
L413FE3A7: FC_UPDATE_NATIVE_TRACE(0x413FE3A7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE3A8;
L413FE3A8: FC_UPDATE_NATIVE_TRACE(0x413FE3A8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE3A9;
L413FE3A9: FC_UPDATE_NATIVE_TRACE(0x413FE3A9u,cpu,fp,flags); /* mov dword ptr [esp + 0x5c], eax */ store((g(R::Esp)+0x5Cu),g(R::Eax),4u,true);
 goto L413FE3AD;
L413FE3AD: FC_UPDATE_NATIVE_TRACE(0x413FE3ADu,cpu,fp,flags); /* mov edi, dword ptr [esp + 0x5c] */ set(R::Edi,load((g(R::Esp)+0x5Cu),4u,true));
 goto L413FE3B1;
L413FE3B1: FC_UPDATE_NATIVE_TRACE(0x413FE3B1u,cpu,fp,flags); /* mov eax, 0x8a343d0b */ set(R::Eax,0x8A343D0Bu);
 goto L413FE3B6;
L413FE3B6: FC_UPDATE_NATIVE_TRACE(0x413FE3B6u,cpu,fp,flags); /* ror ebx, 0x20 */ rotate(R::Ebx,0x20u,false);
 goto L413FE3B9;
L413FE3B9: FC_UPDATE_NATIVE_TRACE(0x413FE3B9u,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L413FE3BC;
L413FE3BC: FC_UPDATE_NATIVE_TRACE(0x413FE3BCu,cpu,fp,flags); /* rol eax, 5 */ rotate(R::Eax,0x5u,true);
 goto L413FE3BF;
L413FE3BF: FC_UPDATE_NATIVE_TRACE(0x413FE3BFu,cpu,fp,flags); /* sub eax, 0x61dbd5ea */ {const U left=g(R::Eax),right=0x61DBD5EAu,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L413FE3C4;
L413FE3C4: FC_UPDATE_NATIVE_TRACE(0x413FE3C4u,cpu,fp,flags); /* add eax, 0x21547484 */ {const U left=g(R::Eax),right=0x21547484u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413FE3C9;
L413FE3C9: FC_UPDATE_NATIVE_TRACE(0x413FE3C9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE3CA;
L413FE3CA: FC_UPDATE_NATIVE_TRACE(0x413FE3CAu,cpu,fp,flags); /* mov edx, dword ptr [edi] */ set(R::Edx,load((g(R::Edi)),4u,false));
 goto L413FE3CC;
L413FE3CC: FC_UPDATE_NATIVE_TRACE(0x413FE3CCu,cpu,fp,flags); /* lea ebx, [esp + 0x68] */ set(R::Ebx,(g(R::Esp)+0x68u));
 goto L413FE3D0;
L413FE3D0: FC_UPDATE_NATIVE_TRACE(0x413FE3D0u,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L413FE3D2;
L413FE3D2: FC_UPDATE_NATIVE_TRACE(0x413FE3D2u,cpu,fp,flags); /* lea esi, [esp + 0xd0] */ set(R::Esi,(g(R::Esp)+0xD0u));
 goto L413FE3D9;
L413FE3D9: FC_UPDATE_NATIVE_TRACE(0x413FE3D9u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L413FE3DA;
L413FE3DA: FC_UPDATE_NATIVE_TRACE(0x413FE3DAu,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L413FE3DB;
L413FE3DB: FC_UPDATE_NATIVE_TRACE(0x413FE3DBu,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L413FE3DC;
L413FE3DC: FC_UPDATE_NATIVE_TRACE(0x413FE3DCu,cpu,fp,flags); /* lea eax, [esp + 0x1bc] */ set(R::Eax,(g(R::Esp)+0x1BCu));
 goto L413FE3E3;
L413FE3E3: FC_UPDATE_NATIVE_TRACE(0x413FE3E3u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L413FE3E4;
L413FE3E4: FC_UPDATE_NATIVE_TRACE(0x413FE3E4u,cpu,fp,flags); /* call dword ptr [edx + 0x14] */ {const U table=g(R::Edx),target=load(table+0x14,4,false);invoke(Algorithm::Trace,0x413FE3E4u,table,target);}
 goto L413FE3E7;
L413FE3E7: FC_UPDATE_NATIVE_TRACE(0x413FE3E7u,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L413FE3ED;
L413FE3ED: FC_UPDATE_NATIVE_TRACE(0x413FE3EDu,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L413FE3F3;
L413FE3F3: FC_UPDATE_NATIVE_TRACE(0x413FE3F3u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FE3F9;
L413FE3F9: FC_UPDATE_NATIVE_TRACE(0x413FE3F9u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FE3FF;
L413FE3FF: FC_UPDATE_NATIVE_TRACE(0x413FE3FFu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FE405;
L413FE405: FC_UPDATE_NATIVE_TRACE(0x413FE405u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FE408;
L413FE408: FC_UPDATE_NATIVE_TRACE(0x413FE408u,cpu,fp,flags); /* mov eax, 0x6040d37c */ set(R::Eax,0x6040D37Cu);
 goto L413FE40D;
L413FE40D: FC_UPDATE_NATIVE_TRACE(0x413FE40Du,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L413FE410;
L413FE410: FC_UPDATE_NATIVE_TRACE(0x413FE410u,cpu,fp,flags); /* add eax, 0x44b865a5 */ {const U left=g(R::Eax),right=0x44B865A5u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413FE415;
L413FE415: FC_UPDATE_NATIVE_TRACE(0x413FE415u,cpu,fp,flags); /* sub eax, 0xbc0e859 */ {const U left=g(R::Eax),right=0xBC0E859u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L413FE41A;
L413FE41A: FC_UPDATE_NATIVE_TRACE(0x413FE41Au,cpu,fp,flags); /* sub eax, 0x386f0098 */ {const U left=g(R::Eax),right=0x386F0098u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L413FE41F;
L413FE41F: FC_UPDATE_NATIVE_TRACE(0x413FE41Fu,cpu,fp,flags); /* rol eax, 0x10 */ rotate(R::Eax,0x10u,true);
 goto L413FE422;
L413FE422: FC_UPDATE_NATIVE_TRACE(0x413FE422u,cpu,fp,flags); /* ror esi, 0x20 */ rotate(R::Esi,0x20u,false);
 goto L413FE425;
L413FE425: FC_UPDATE_NATIVE_TRACE(0x413FE425u,cpu,fp,flags); /* sub eax, 0x503060a9 */ {const U left=g(R::Eax),right=0x503060A9u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L413FE42A;
L413FE42A: FC_UPDATE_NATIVE_TRACE(0x413FE42Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE42B;
L413FE42B: FC_UPDATE_NATIVE_TRACE(0x413FE42Bu,cpu,fp,flags); /* mov dword ptr [esp + 0x5c], eax */ store((g(R::Esp)+0x5Cu),g(R::Eax),4u,true);
 goto L413FE42F;
L413FE42F: FC_UPDATE_NATIVE_TRACE(0x413FE42Fu,cpu,fp,flags); /* cmp dword ptr [esp + 0x5c], ecx */ {const U left=load((g(R::Esp)+0x5Cu),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L413FE433;
L413FE433: FC_UPDATE_NATIVE_TRACE(0x413FE433u,cpu,fp,flags); /* je 0x413fe464 */ if(!(equal()))unsupported("reader opaque alternative at413FE433");goto L413FE464;
L413FE464: FC_UPDATE_NATIVE_TRACE(0x413FE464u,cpu,fp,flags); /* mov eax, 0x793bfcb9 */ set(R::Eax,c.operands.instruction_operand_word(0x413FE465u));
 goto L413FE469;
L413FE469: FC_UPDATE_NATIVE_TRACE(0x413FE469u,cpu,fp,flags); /* ror ecx, 0x20 */ rotate(R::Ecx,0x20u,false);
 goto L413FE46C;
L413FE46C: FC_UPDATE_NATIVE_TRACE(0x413FE46Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE46D;
L413FE46D: FC_UPDATE_NATIVE_TRACE(0x413FE46Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE46E;
L413FE46E: FC_UPDATE_NATIVE_TRACE(0x413FE46Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE46F;
L413FE46F: FC_UPDATE_NATIVE_TRACE(0x413FE46Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE470;
L413FE470: FC_UPDATE_NATIVE_TRACE(0x413FE470u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE471;
L413FE471: FC_UPDATE_NATIVE_TRACE(0x413FE471u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE472;
L413FE472: FC_UPDATE_NATIVE_TRACE(0x413FE472u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE473;
L413FE473: FC_UPDATE_NATIVE_TRACE(0x413FE473u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE474;
L413FE474: FC_UPDATE_NATIVE_TRACE(0x413FE474u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE475;
L413FE475: FC_UPDATE_NATIVE_TRACE(0x413FE475u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE476;
L413FE476: FC_UPDATE_NATIVE_TRACE(0x413FE476u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE477;
L413FE477: FC_UPDATE_NATIVE_TRACE(0x413FE477u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE478;
L413FE478: FC_UPDATE_NATIVE_TRACE(0x413FE478u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE479;
L413FE479: FC_UPDATE_NATIVE_TRACE(0x413FE479u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE47A;
L413FE47A: FC_UPDATE_NATIVE_TRACE(0x413FE47Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE47B;
L413FE47B: FC_UPDATE_NATIVE_TRACE(0x413FE47Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE47C;
L413FE47C: FC_UPDATE_NATIVE_TRACE(0x413FE47Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE47D;
L413FE47D: FC_UPDATE_NATIVE_TRACE(0x413FE47Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE47E;
L413FE47E: FC_UPDATE_NATIVE_TRACE(0x413FE47Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE47F;
L413FE47F: FC_UPDATE_NATIVE_TRACE(0x413FE47Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE480;
L413FE480: FC_UPDATE_NATIVE_TRACE(0x413FE480u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE481;
L413FE481: FC_UPDATE_NATIVE_TRACE(0x413FE481u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE482;
L413FE482: FC_UPDATE_NATIVE_TRACE(0x413FE482u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE483;
L413FE483: FC_UPDATE_NATIVE_TRACE(0x413FE483u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE484;
L413FE484: FC_UPDATE_NATIVE_TRACE(0x413FE484u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE485;
L413FE485: FC_UPDATE_NATIVE_TRACE(0x413FE485u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE486;
L413FE486: FC_UPDATE_NATIVE_TRACE(0x413FE486u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE487;
L413FE487: FC_UPDATE_NATIVE_TRACE(0x413FE487u,cpu,fp,flags); /* mov dword ptr [esp + 0x5c], eax */ store((g(R::Esp)+0x5Cu),g(R::Eax),4u,true);
 goto L413FE48B;
L413FE48B: FC_UPDATE_NATIVE_TRACE(0x413FE48Bu,cpu,fp,flags); /* mov edi, dword ptr [esp + 0x5c] */ set(R::Edi,load((g(R::Esp)+0x5Cu),4u,true));
 goto L413FE48F;
L413FE48F: FC_UPDATE_NATIVE_TRACE(0x413FE48Fu,cpu,fp,flags); /* mov eax, 0x30028eca */ set(R::Eax,0x30028ECAu);
 goto L413FE494;
L413FE494: FC_UPDATE_NATIVE_TRACE(0x413FE494u,cpu,fp,flags); /* ror eax, 0x1c */ rotate(R::Eax,0x1Cu,false);
 goto L413FE497;
L413FE497: FC_UPDATE_NATIVE_TRACE(0x413FE497u,cpu,fp,flags); /* rol eax, 3 */ rotate(R::Eax,0x3u,true);
 goto L413FE49A;
L413FE49A: FC_UPDATE_NATIVE_TRACE(0x413FE49Au,cpu,fp,flags); /* ror ecx, 0x20 */ rotate(R::Ecx,0x20u,false);
 goto L413FE49D;
L413FE49D: FC_UPDATE_NATIVE_TRACE(0x413FE49Du,cpu,fp,flags); /* add eax, 0x5fc68736 */ {const U left=g(R::Eax),right=0x5FC68736u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413FE4A2;
L413FE4A2: FC_UPDATE_NATIVE_TRACE(0x413FE4A2u,cpu,fp,flags); /* sub eax, 0x5b0dac43 */ {const U left=g(R::Eax),right=0x5B0DAC43u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L413FE4A7;
L413FE4A7: FC_UPDATE_NATIVE_TRACE(0x413FE4A7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FE4A8;
L413FE4A8: FC_UPDATE_NATIVE_TRACE(0x413FE4A8u,cpu,fp,flags); /* mov edx, dword ptr [edi] */ set(R::Edx,load((g(R::Edi)),4u,false));
 goto L413FE4AA;
L413FE4AA: FC_UPDATE_NATIVE_TRACE(0x413FE4AAu,cpu,fp,flags); /* lea ebx, [esp + 0x210] */ set(R::Ebx,(g(R::Esp)+0x210u));
 goto L413FE4B1;
L413FE4B1: FC_UPDATE_NATIVE_TRACE(0x413FE4B1u,cpu,fp,flags); /* lea esi, [esp + 0x80] */ set(R::Esi,(g(R::Esp)+0x80u));
 goto L413FE4B8;
L413FE4B8: FC_UPDATE_NATIVE_TRACE(0x413FE4B8u,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L413FE4BA;
L413FE4BA: FC_UPDATE_NATIVE_TRACE(0x413FE4BAu,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L413FE4BB;
L413FE4BB: FC_UPDATE_NATIVE_TRACE(0x413FE4BBu,cpu,fp,flags); /* lea edi, [esp + 0x6c] */ set(R::Edi,(g(R::Esp)+0x6Cu));
 goto L413FE4BF;
L413FE4BF: FC_UPDATE_NATIVE_TRACE(0x413FE4BFu,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L413FE4C0;
L413FE4C0: FC_UPDATE_NATIVE_TRACE(0x413FE4C0u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L413FE4C1;
L413FE4C1: FC_UPDATE_NATIVE_TRACE(0x413FE4C1u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L413FE4C2;
L413FE4C2: FC_UPDATE_NATIVE_TRACE(0x413FE4C2u,cpu,fp,flags); /* call dword ptr [edx + 0x14] */ {const U table=g(R::Edx),target=load(table+0x14,4,false);invoke(Algorithm::Trace,0x413FE4C2u,table,target);}
 goto L413FE4C5;
L413FE4C5: FC_UPDATE_NATIVE_TRACE(0x413FE4C5u,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0xfc] */ xmm_load((g(R::Esp)+0xFCu),0,4u,true,false);
 goto L413FE4CE;
L413FE4CE: FC_UPDATE_NATIVE_TRACE(0x413FE4CEu,cpu,fp,flags); /* subss xmm0, dword ptr [esp + 0x23c] */ numeric(0x413FE4CEu,Op::Subss,0u,0u,Kind::CapturedMemory,(g(R::Esp)+0x23Cu),true,4u);
 goto L413FE4D7;
L413FE4D7: FC_UPDATE_NATIVE_TRACE(0x413FE4D7u,cpu,fp,flags); /* andps xmm0, xmmword ptr [0x4205a540] */ bit_memory((0x4205A540u),0,Bits::And,false);
 goto L413FE4DE;
L413FE4DE: FC_UPDATE_NATIVE_TRACE(0x413FE4DEu,cpu,fp,flags); /* ucomiss xmm0, dword ptr [0x4206cdbc] */ numeric(0x413FE4DEu,Op::Ucomiss,0u,0u,Kind::CapturedMemory,(0x4206CDBCu),false,4u);
 goto L413FE4E5;
L413FE4E5: FC_UPDATE_NATIVE_TRACE(0x413FE4E5u,cpu,fp,flags); /* jb 0x413fe6f0 */ if(below())goto L413FE6F0;goto L413FE4EB;
L413FE4EB: FC_UPDATE_NATIVE_TRACE(0x413FE4EBu,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FE4EE;
L413FE4EE: FC_UPDATE_NATIVE_TRACE(0x413FE4EEu,cpu,fp,flags); /* movlps qword ptr [esp + 0x5c], xmm0 */ xmm_store((g(R::Esp)+0x5Cu),0,8u,true,false);
 goto L413FE4F3;
L413FE4F3: FC_UPDATE_NATIVE_TRACE(0x413FE4F3u,cpu,fp,flags); /* mov dword ptr [esp + 0x64], 0 */ store((g(R::Esp)+0x64u),0x0u,4u,true);
 goto L413FE4FB;
L413FE4FB: FC_UPDATE_NATIVE_TRACE(0x413FE4FBu,cpu,fp,flags); /* lea eax, [esp + 0x5c] */ set(R::Eax,(g(R::Esp)+0x5Cu));
 goto L413FE4FF;
L413FE4FF: FC_UPDATE_NATIVE_TRACE(0x413FE4FFu,cpu,fp,flags); /* lea ecx, [esp + 0x6c] */ set(R::Ecx,(g(R::Esp)+0x6Cu));
 goto L413FE503;
L413FE503: FC_UPDATE_NATIVE_TRACE(0x413FE503u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L413FE504;
L413FE504: FC_UPDATE_NATIVE_TRACE(0x413FE504u,cpu,fp,flags); /* push ecx */ cpu.push_word(g(R::Ecx));
 goto L413FE505;
L413FE505: FC_UPDATE_NATIVE_TRACE(0x413FE505u,cpu,fp,flags); /* call 0x41575170 */ invoke(Algorithm::Transform,0x413FE505u);
 goto L413FE50A;
L413FE50A: FC_UPDATE_NATIVE_TRACE(0x413FE50Au,cpu,fp,flags); /* add esp, 8 */ {const U left=g(R::Esp),right=0x8u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L413FE50D;
L413FE50D: FC_UPDATE_NATIVE_TRACE(0x413FE50Du,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x23c] */ xmm_load((g(R::Esp)+0x23Cu),0,4u,true,false);
 goto L413FE516;
L413FE516: FC_UPDATE_NATIVE_TRACE(0x413FE516u,cpu,fp,flags); /* xor eax, eax */ {const U result=0u;set(R::Eax,result);logical(result,32);}
 goto L413FE518;
L413FE518: FC_UPDATE_NATIVE_TRACE(0x413FE518u,cpu,fp,flags); /* ucomiss xmm0, dword ptr [esp + 0xfc] */ numeric(0x413FE518u,Op::Ucomiss,0u,0u,Kind::CapturedMemory,(g(R::Esp)+0xFCu),true,4u);
 goto L413FE520;
L413FE520: FC_UPDATE_NATIVE_TRACE(0x413FE520u,cpu,fp,flags); /* seta al */ cpu.reg(R::Eax).write_masked(0xFFu,(above()?1u:0u));
 goto L413FE523;
L413FE523: FC_UPDATE_NATIVE_TRACE(0x413FE523u,cpu,fp,flags); /* movss xmm0, dword ptr [eax*4 + 0x420747f8] */ xmm_load((g(R::Eax)*0x4u+0x420747F8u),0,4u,false,false);
 goto L413FE52C;
L413FE52C: FC_UPDATE_NATIVE_TRACE(0x413FE52Cu,cpu,fp,flags); /* addss xmm0, dword ptr [esp + 0x60] */ numeric(0x413FE52Cu,Op::Addss,0u,0u,Kind::CapturedMemory,(g(R::Esp)+0x60u),true,4u);
 goto L413FE532;
L413FE532: FC_UPDATE_NATIVE_TRACE(0x413FE532u,cpu,fp,flags); /* mov esi, dword ptr [esp + 8] */ set(R::Esi,load((g(R::Esp)+0x8u),4u,true));
 goto L413FE536;
L413FE536: FC_UPDATE_NATIVE_TRACE(0x413FE536u,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0x74] */ xmm_load((g(R::Esi)+0x74u),1,4u,false,false);
 goto L413FE53B;
L413FE53B: FC_UPDATE_NATIVE_TRACE(0x413FE53Bu,cpu,fp,flags); /* movss dword ptr [esp + 0xc], xmm0 */ xmm_store((g(R::Esp)+0xCu),0,4u,true,false);
 goto L413FE541;
L413FE541: FC_UPDATE_NATIVE_TRACE(0x413FE541u,cpu,fp,flags); /* subss xmm1, xmm0 */ numeric(0x413FE541u,Op::Subss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FE545;
L413FE545: FC_UPDATE_NATIVE_TRACE(0x413FE545u,cpu,fp,flags); /* movss dword ptr [esp + 0x10], xmm1 */ xmm_store((g(R::Esp)+0x10u),1,4u,true,false);
 goto L413FE54B;
L413FE54B: FC_UPDATE_NATIVE_TRACE(0x413FE54Bu,cpu,fp,flags); /* movss dword ptr [esp + 0x7c], xmm1 */ xmm_store((g(R::Esp)+0x7Cu),1,4u,true,false);
 goto L413FE551;
L413FE551: FC_UPDATE_NATIVE_TRACE(0x413FE551u,cpu,fp,flags); /* lea edi, [esp + 0x7c] */ set(R::Edi,(g(R::Esp)+0x7Cu));
 goto L413FE555;
L413FE555: FC_UPDATE_NATIVE_TRACE(0x413FE555u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L413FE556;
L413FE556: FC_UPDATE_NATIVE_TRACE(0x413FE556u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FE556u);
 goto L413FE55B;
L413FE55B: FC_UPDATE_NATIVE_TRACE(0x413FE55Bu,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x14] */ xmm_load((g(R::Esp)+0x14u),0,4u,true,false);
 goto L413FE561;
L413FE561: FC_UPDATE_NATIVE_TRACE(0x413FE561u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L413FE564;
L413FE564: FC_UPDATE_NATIVE_TRACE(0x413FE564u,cpu,fp,flags); /* cmp ax, 2 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x2u;compare(left,right,16);}
 goto L413FE568;
L413FE568: FC_UPDATE_NATIVE_TRACE(0x413FE568u,cpu,fp,flags); /* je 0x413fe585 */ if(equal())goto L413FE585;goto L413FE56A;
L413FE56A: FC_UPDATE_NATIVE_TRACE(0x413FE56Au,cpu,fp,flags); /* movss dword ptr [esp + 0x7c], xmm0 */ xmm_store((g(R::Esp)+0x7Cu),0,4u,true,false);
 goto L413FE570;
L413FE570: FC_UPDATE_NATIVE_TRACE(0x413FE570u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L413FE571;
L413FE571: FC_UPDATE_NATIVE_TRACE(0x413FE571u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FE571u);
 goto L413FE576;
L413FE576: FC_UPDATE_NATIVE_TRACE(0x413FE576u,cpu,fp,flags); /* movss xmm1, dword ptr [esp + 0x14] */ xmm_load((g(R::Esp)+0x14u),1,4u,true,false);
 goto L413FE57C;
L413FE57C: FC_UPDATE_NATIVE_TRACE(0x413FE57Cu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L413FE57F;
L413FE57F: FC_UPDATE_NATIVE_TRACE(0x413FE57Fu,cpu,fp,flags); /* cmp ax, 1 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x1u;compare(left,right,16);}
 goto L413FE583;
L413FE583: FC_UPDATE_NATIVE_TRACE(0x413FE583u,cpu,fp,flags); /* jne 0x413fe588 */ if(!equal())goto L413FE588;goto L413FE585;
L413FE585: FC_UPDATE_NATIVE_TRACE(0x413FE585u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413FE588;
L413FE588: FC_UPDATE_NATIVE_TRACE(0x413FE588u,cpu,fp,flags); /* sub esp, 0x10 */ {const U left=g(R::Esp),right=0x10u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FE58B;
L413FE58B: FC_UPDATE_NATIVE_TRACE(0x413FE58Bu,cpu,fp,flags); /* movsd xmm0, qword ptr [0x4206cdc8] */ xmm_load((0x4206CDC8u),0,8u,false,false);
 goto L413FE593;
L413FE593: FC_UPDATE_NATIVE_TRACE(0x413FE593u,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,8u,true,false);
 goto L413FE599;
L413FE599: FC_UPDATE_NATIVE_TRACE(0x413FE599u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FE59C;
L413FE59C: FC_UPDATE_NATIVE_TRACE(0x413FE59Cu,cpu,fp,flags); /* cvtss2sd xmm0, xmm1 */ numeric(0x413FE59Cu,Op::Cvtss2sd,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FE5A0;
L413FE5A0: FC_UPDATE_NATIVE_TRACE(0x413FE5A0u,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413FE5A5;
L413FE5A5: FC_UPDATE_NATIVE_TRACE(0x413FE5A5u,cpu,fp,flags); /* call 0x42031040 */ invoke(Algorithm::Fmod,0x413FE5A5u);
 goto L413FE5AA;
L413FE5AA: FC_UPDATE_NATIVE_TRACE(0x413FE5AAu,cpu,fp,flags); /* add esp, 0x10 */ {const U left=g(R::Esp),right=0x10u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L413FE5AD;
L413FE5AD: FC_UPDATE_NATIVE_TRACE(0x413FE5ADu,cpu,fp,flags); /* fstp dword ptr [esp + 0x24] */ numeric(0x413FE5ADu,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x24u),true);
 goto L413FE5B1;
L413FE5B1: FC_UPDATE_NATIVE_TRACE(0x413FE5B1u,cpu,fp,flags); /* movss xmm1, dword ptr [esp + 0x24] */ xmm_load((g(R::Esp)+0x24u),1,4u,true,false);
 goto L413FE5B7;
L413FE5B7: FC_UPDATE_NATIVE_TRACE(0x413FE5B7u,cpu,fp,flags); /* movss xmm2, dword ptr [0x4206cdd0] */ xmm_load((0x4206CDD0u),2,4u,false,false);
 goto L413FE5BF;
L413FE5BF: FC_UPDATE_NATIVE_TRACE(0x413FE5BFu,cpu,fp,flags); /* addss xmm2, xmm1 */ numeric(0x413FE5BFu,Op::Addss,2u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FE5C3;
L413FE5C3: FC_UPDATE_NATIVE_TRACE(0x413FE5C3u,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206cdd4] */ xmm_load((0x4206CDD4u),0,4u,false,false);
 goto L413FE5CB;
L413FE5CB: FC_UPDATE_NATIVE_TRACE(0x413FE5CBu,cpu,fp,flags); /* cmpltss xmm0, xmm1 */ numeric(0x413FE5CBu,Op::CmpLtSs,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FE5D0;
L413FE5D0: FC_UPDATE_NATIVE_TRACE(0x413FE5D0u,cpu,fp,flags); /* andps xmm2, xmm0 */ bit_register(2,0,Bits::And);
 goto L413FE5D3;
L413FE5D3: FC_UPDATE_NATIVE_TRACE(0x413FE5D3u,cpu,fp,flags); /* andnps xmm0, xmm1 */ bit_register(0,1,Bits::AndNot);
 goto L413FE5D6;
L413FE5D6: FC_UPDATE_NATIVE_TRACE(0x413FE5D6u,cpu,fp,flags); /* orps xmm0, xmm2 */ bit_register(0,2,Bits::Or);
 goto L413FE5D9;
L413FE5D9: FC_UPDATE_NATIVE_TRACE(0x413FE5D9u,cpu,fp,flags); /* movss xmm1, dword ptr [0x4206cdd8] */ xmm_load((0x4206CDD8u),1,4u,false,false);
 goto L413FE5E1;
L413FE5E1: FC_UPDATE_NATIVE_TRACE(0x413FE5E1u,cpu,fp,flags); /* addss xmm1, xmm0 */ numeric(0x413FE5E1u,Op::Addss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FE5E5;
L413FE5E5: FC_UPDATE_NATIVE_TRACE(0x413FE5E5u,cpu,fp,flags); /* movaps xmm2, xmm0 */ fp.copy_field(xmm(2),0,xmm(0),0,16);
 goto L413FE5E8;
L413FE5E8: FC_UPDATE_NATIVE_TRACE(0x413FE5E8u,cpu,fp,flags); /* cmpltss xmm2, dword ptr [0x4206cddc] */ numeric(0x413FE5E8u,Op::CmpLtSs,2u,0u,Kind::CapturedMemory,(0x4206CDDCu),false,4u);
 goto L413FE5F1;
L413FE5F1: FC_UPDATE_NATIVE_TRACE(0x413FE5F1u,cpu,fp,flags); /* andps xmm1, xmm2 */ bit_register(1,2,Bits::And);
 goto L413FE5F4;
L413FE5F4: FC_UPDATE_NATIVE_TRACE(0x413FE5F4u,cpu,fp,flags); /* andnps xmm2, xmm0 */ bit_register(2,0,Bits::AndNot);
 goto L413FE5F7;
L413FE5F7: FC_UPDATE_NATIVE_TRACE(0x413FE5F7u,cpu,fp,flags); /* orps xmm2, xmm1 */ bit_register(2,1,Bits::Or);
 goto L413FE5FA;
L413FE5FA: FC_UPDATE_NATIVE_TRACE(0x413FE5FAu,cpu,fp,flags); /* andps xmm2, xmmword ptr [0x4205a540] */ bit_memory((0x4205A540u),2,Bits::And,false);
 goto L413FE601;
L413FE601: FC_UPDATE_NATIVE_TRACE(0x413FE601u,cpu,fp,flags); /* movaps xmmword ptr [esp + 0x30], xmm2 */ xmm_store((g(R::Esp)+0x30u),2,16u,true,true);
 goto L413FE606;
L413FE606: FC_UPDATE_NATIVE_TRACE(0x413FE606u,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x78] */ xmm_load((g(R::Esi)+0x78u),0,4u,false,false);
 goto L413FE60B;
L413FE60B: FC_UPDATE_NATIVE_TRACE(0x413FE60Bu,cpu,fp,flags); /* subss xmm0, dword ptr [esp + 0xc] */ numeric(0x413FE60Bu,Op::Subss,0u,0u,Kind::CapturedMemory,(g(R::Esp)+0xCu),true,4u);
 goto L413FE611;
L413FE611: FC_UPDATE_NATIVE_TRACE(0x413FE611u,cpu,fp,flags); /* movss dword ptr [esp + 0x10], xmm0 */ xmm_store((g(R::Esp)+0x10u),0,4u,true,false);
 goto L413FE617;
L413FE617: FC_UPDATE_NATIVE_TRACE(0x413FE617u,cpu,fp,flags); /* movss dword ptr [esp + 0x7c], xmm0 */ xmm_store((g(R::Esp)+0x7Cu),0,4u,true,false);
 goto L413FE61D;
L413FE61D: FC_UPDATE_NATIVE_TRACE(0x413FE61Du,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L413FE61E;
L413FE61E: FC_UPDATE_NATIVE_TRACE(0x413FE61Eu,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FE61Eu);
 goto L413FE623;
L413FE623: FC_UPDATE_NATIVE_TRACE(0x413FE623u,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x14] */ xmm_load((g(R::Esp)+0x14u),0,4u,true,false);
 goto L413FE629;
L413FE629: FC_UPDATE_NATIVE_TRACE(0x413FE629u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L413FE62C;
L413FE62C: FC_UPDATE_NATIVE_TRACE(0x413FE62Cu,cpu,fp,flags); /* cmp ax, 2 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x2u;compare(left,right,16);}
 goto L413FE630;
L413FE630: FC_UPDATE_NATIVE_TRACE(0x413FE630u,cpu,fp,flags); /* je 0x413fe64d */ if(equal())goto L413FE64D;goto L413FE632;
L413FE632: FC_UPDATE_NATIVE_TRACE(0x413FE632u,cpu,fp,flags); /* movss dword ptr [esp + 0x7c], xmm0 */ xmm_store((g(R::Esp)+0x7Cu),0,4u,true,false);
 goto L413FE638;
L413FE638: FC_UPDATE_NATIVE_TRACE(0x413FE638u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L413FE639;
L413FE639: FC_UPDATE_NATIVE_TRACE(0x413FE639u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FE639u);
 goto L413FE63E;
L413FE63E: FC_UPDATE_NATIVE_TRACE(0x413FE63Eu,cpu,fp,flags); /* movss xmm1, dword ptr [esp + 0x14] */ xmm_load((g(R::Esp)+0x14u),1,4u,true,false);
 goto L413FE644;
L413FE644: FC_UPDATE_NATIVE_TRACE(0x413FE644u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L413FE647;
L413FE647: FC_UPDATE_NATIVE_TRACE(0x413FE647u,cpu,fp,flags); /* cmp ax, 1 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x1u;compare(left,right,16);}
 goto L413FE64B;
L413FE64B: FC_UPDATE_NATIVE_TRACE(0x413FE64Bu,cpu,fp,flags); /* jne 0x413fe650 */ if(!equal())goto L413FE650;goto L413FE64D;
L413FE64D: FC_UPDATE_NATIVE_TRACE(0x413FE64Du,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413FE650;
L413FE650: FC_UPDATE_NATIVE_TRACE(0x413FE650u,cpu,fp,flags); /* sub esp, 0x10 */ {const U left=g(R::Esp),right=0x10u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FE653;
L413FE653: FC_UPDATE_NATIVE_TRACE(0x413FE653u,cpu,fp,flags); /* movsd xmm0, qword ptr [0x4206cdc8] */ xmm_load((0x4206CDC8u),0,8u,false,false);
 goto L413FE65B;
L413FE65B: FC_UPDATE_NATIVE_TRACE(0x413FE65Bu,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,8u,true,false);
 goto L413FE661;
L413FE661: FC_UPDATE_NATIVE_TRACE(0x413FE661u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FE664;
L413FE664: FC_UPDATE_NATIVE_TRACE(0x413FE664u,cpu,fp,flags); /* cvtss2sd xmm0, xmm1 */ numeric(0x413FE664u,Op::Cvtss2sd,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FE668;
L413FE668: FC_UPDATE_NATIVE_TRACE(0x413FE668u,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413FE66D;
L413FE66D: FC_UPDATE_NATIVE_TRACE(0x413FE66Du,cpu,fp,flags); /* call 0x42031040 */ invoke(Algorithm::Fmod,0x413FE66Du);
 goto L413FE672;
L413FE672: FC_UPDATE_NATIVE_TRACE(0x413FE672u,cpu,fp,flags); /* add esp, 0x10 */ {const U left=g(R::Esp),right=0x10u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L413FE675;
L413FE675: FC_UPDATE_NATIVE_TRACE(0x413FE675u,cpu,fp,flags); /* fstp dword ptr [esp + 0x20] */ numeric(0x413FE675u,Op::Fstp32,0,0,Kind::None,(g(R::Esp)+0x20u),true);
 goto L413FE679;
L413FE679: FC_UPDATE_NATIVE_TRACE(0x413FE679u,cpu,fp,flags); /* movss xmm0, dword ptr [esp + 0x20] */ xmm_load((g(R::Esp)+0x20u),0,4u,true,false);
 goto L413FE67F;
L413FE67F: FC_UPDATE_NATIVE_TRACE(0x413FE67Fu,cpu,fp,flags); /* movss xmm1, dword ptr [0x4206cdd0] */ xmm_load((0x4206CDD0u),1,4u,false,false);
 goto L413FE687;
L413FE687: FC_UPDATE_NATIVE_TRACE(0x413FE687u,cpu,fp,flags); /* addss xmm1, xmm0 */ numeric(0x413FE687u,Op::Addss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FE68B;
L413FE68B: FC_UPDATE_NATIVE_TRACE(0x413FE68Bu,cpu,fp,flags); /* movss xmm2, dword ptr [0x4206cdd4] */ xmm_load((0x4206CDD4u),2,4u,false,false);
 goto L413FE693;
L413FE693: FC_UPDATE_NATIVE_TRACE(0x413FE693u,cpu,fp,flags); /* cmpltss xmm2, xmm0 */ numeric(0x413FE693u,Op::CmpLtSs,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FE698;
L413FE698: FC_UPDATE_NATIVE_TRACE(0x413FE698u,cpu,fp,flags); /* andps xmm1, xmm2 */ bit_register(1,2,Bits::And);
 goto L413FE69B;
L413FE69B: FC_UPDATE_NATIVE_TRACE(0x413FE69Bu,cpu,fp,flags); /* andnps xmm2, xmm0 */ bit_register(2,0,Bits::AndNot);
 goto L413FE69E;
L413FE69E: FC_UPDATE_NATIVE_TRACE(0x413FE69Eu,cpu,fp,flags); /* orps xmm2, xmm1 */ bit_register(2,1,Bits::Or);
 goto L413FE6A1;
L413FE6A1: FC_UPDATE_NATIVE_TRACE(0x413FE6A1u,cpu,fp,flags); /* movss xmm1, dword ptr [0x4206cdd8] */ xmm_load((0x4206CDD8u),1,4u,false,false);
 goto L413FE6A9;
L413FE6A9: FC_UPDATE_NATIVE_TRACE(0x413FE6A9u,cpu,fp,flags); /* movaps xmm0, xmm2 */ fp.copy_field(xmm(0),0,xmm(2),0,16);
 goto L413FE6AC;
L413FE6AC: FC_UPDATE_NATIVE_TRACE(0x413FE6ACu,cpu,fp,flags); /* cmpltss xmm0, dword ptr [0x4206cddc] */ numeric(0x413FE6ACu,Op::CmpLtSs,0u,0u,Kind::CapturedMemory,(0x4206CDDCu),false,4u);
 goto L413FE6B5;
L413FE6B5: FC_UPDATE_NATIVE_TRACE(0x413FE6B5u,cpu,fp,flags); /* addss xmm1, xmm2 */ numeric(0x413FE6B5u,Op::Addss,1u,2u,Kind::XmmRegister,0u,false,4u);
 goto L413FE6B9;
L413FE6B9: FC_UPDATE_NATIVE_TRACE(0x413FE6B9u,cpu,fp,flags); /* andps xmm1, xmm0 */ bit_register(1,0,Bits::And);
 goto L413FE6BC;
L413FE6BC: FC_UPDATE_NATIVE_TRACE(0x413FE6BCu,cpu,fp,flags); /* andnps xmm0, xmm2 */ bit_register(0,2,Bits::AndNot);
 goto L413FE6BF;
L413FE6BF: FC_UPDATE_NATIVE_TRACE(0x413FE6BFu,cpu,fp,flags); /* orps xmm0, xmm1 */ bit_register(0,1,Bits::Or);
 goto L413FE6C2;
L413FE6C2: FC_UPDATE_NATIVE_TRACE(0x413FE6C2u,cpu,fp,flags); /* movaps xmm1, xmmword ptr [0x4205a540] */ xmm_load((0x4205A540u),1,16u,false,true);
 goto L413FE6C9;
L413FE6C9: FC_UPDATE_NATIVE_TRACE(0x413FE6C9u,cpu,fp,flags); /* andps xmm0, xmm1 */ bit_register(0,1,Bits::And);
 goto L413FE6CC;
L413FE6CC: FC_UPDATE_NATIVE_TRACE(0x413FE6CCu,cpu,fp,flags); /* movaps xmm2, xmm0 */ fp.copy_field(xmm(2),0,xmm(0),0,16);
 goto L413FE6CF;
L413FE6CF: FC_UPDATE_NATIVE_TRACE(0x413FE6CFu,cpu,fp,flags); /* movaps xmm3, xmmword ptr [esp + 0x30] */ xmm_load((g(R::Esp)+0x30u),3,16u,true,true);
 goto L413FE6D4;
L413FE6D4: FC_UPDATE_NATIVE_TRACE(0x413FE6D4u,cpu,fp,flags); /* subss xmm2, xmm3 */ numeric(0x413FE6D4u,Op::Subss,2u,3u,Kind::XmmRegister,0u,false,4u);
 goto L413FE6D8;
L413FE6D8: FC_UPDATE_NATIVE_TRACE(0x413FE6D8u,cpu,fp,flags); /* andps xmm2, xmm1 */ bit_register(2,1,Bits::And);
 goto L413FE6DB;
L413FE6DB: FC_UPDATE_NATIVE_TRACE(0x413FE6DBu,cpu,fp,flags); /* ucomiss xmm2, dword ptr [0x4205ac84] */ numeric(0x413FE6DBu,Op::Ucomiss,2u,0u,Kind::CapturedMemory,(0x4205AC84u),false,4u);
 goto L413FE6E2;
L413FE6E2: FC_UPDATE_NATIVE_TRACE(0x413FE6E2u,cpu,fp,flags); /* jb 0x413fe6f0 */ if(below())goto L413FE6F0;goto L413FE6E4;
L413FE6E4: FC_UPDATE_NATIVE_TRACE(0x413FE6E4u,cpu,fp,flags); /* xor eax, eax */ {const U result=0u;set(R::Eax,result);logical(result,32);}
 goto L413FE6E6;
L413FE6E6: FC_UPDATE_NATIVE_TRACE(0x413FE6E6u,cpu,fp,flags); /* ucomiss xmm3, xmm0 */ numeric(0x413FE6E6u,Op::Ucomiss,3u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FE6E9;
L413FE6E9: FC_UPDATE_NATIVE_TRACE(0x413FE6E9u,cpu,fp,flags); /* seta al */ cpu.reg(R::Eax).write_masked(0xFFu,(above()?1u:0u));
 goto L413FE6EC;
L413FE6EC: FC_UPDATE_NATIVE_TRACE(0x413FE6ECu,cpu,fp,flags); /* inc eax */ change_one(R::Eax,true);
 goto L413FE6ED;
L413FE6ED: FC_UPDATE_NATIVE_TRACE(0x413FE6EDu,cpu,fp,flags); /* mov dword ptr [esi + 0x48], eax */ store((g(R::Esi)+0x48u),g(R::Eax),4u,false);
 goto L413FE6F0;
L413FE6F0: FC_UPDATE_NATIVE_TRACE(0x413FE6F0u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0x278] */ set(R::Ecx,load((g(R::Esp)+0x278u),4u,true));
 goto L413FE6F7;
L413FE6F7: FC_UPDATE_NATIVE_TRACE(0x413FE6F7u,cpu,fp,flags); /* xor ecx, ebp */ {const U result=(g(R::Ecx))^(g(R::Ebp));set(R::Ecx,result);logical(result,32);}
 goto L413FE6F9;
L413FE6F9: FC_UPDATE_NATIVE_TRACE(0x413FE6F9u,cpu,fp,flags); /* call 0x41da7c5c */ cookie(0x413FE6F9u);
 goto L413FE6FE;
L413FE6FE: FC_UPDATE_NATIVE_TRACE(0x413FE6FEu,cpu,fp,flags); /* lea esp, [ebp - 0xc] */ set(R::Esp,(g(R::Ebp)+0xFFFFFFF4u));
 goto L413FE701;
L413FE701: FC_UPDATE_NATIVE_TRACE(0x413FE701u,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L413FE702;
L413FE702: FC_UPDATE_NATIVE_TRACE(0x413FE702u,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
 goto L413FE703;
L413FE703: FC_UPDATE_NATIVE_TRACE(0x413FE703u,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());
 goto L413FE704;
L413FE704: FC_UPDATE_NATIVE_TRACE(0x413FE704u,cpu,fp,flags); /* pop ebp */ set(R::Ebp,cpu.pop_word());
 goto L413FE705;
L413FE705: FC_UPDATE_NATIVE_TRACE(0x413FE705u,cpu,fp,flags); /* ret 0xc */ cpu.return_from_closed(parent.return_eip,12);return;
 }
};
}
void update_target_feedback_413fd8f0_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,TargetFeedbackUpdateNativeComponents& components,TargetFeedbackUpdateNativeOrigins origins){UpdateSource(call,cpu,fp,flags,components,origins).run();}
void update_target_feedback_413fd8f0_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,TargetFeedbackUpdateSourceNativeComponents& components,TargetFeedbackUpdateNativeOrigins origins){UpdateSource(call,cpu,fp,flags,components.common,origins,&components).run();}
void update_target_feedback_413fd8f0_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,TargetFeedbackUpdateConnectedNativeComponents& components,TargetFeedbackUpdateNativeOrigins origins){UpdateSource(call,cpu,fp,flags,components.common,origins,nullptr,&components).run();}
void update_target_feedback_413fd8f0_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,TargetFeedbackUpdateConnectedNativeComponents& components,NativeFmodSharedNativeComponents& fmod,TargetFeedbackUpdateNativeOrigins origins){UpdateSource(call,cpu,fp,flags,components.common,origins,nullptr,&components,&fmod).run();}
}
