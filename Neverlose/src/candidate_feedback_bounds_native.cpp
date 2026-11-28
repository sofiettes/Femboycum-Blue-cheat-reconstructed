#include "fc/candidate_feedback_bounds_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_native_leaf.hpp"
#include "fc/candidate_property_lookup_native.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#ifndef FC_BOUNDS_NATIVE_TRACE
#define FC_BOUNDS_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
enum class Algorithm {ObjectVirtual14,ModelVirtual20,ModelInfoVirtual80,Header,Footer,Atexit,Formatter,Rotation};
class BoundsSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
 CandidateNativeConditionState& flags;CandidateFeedbackBoundsNativeComponents& c;
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U a,U n,bool stack){const auto bytes=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(bytes.size()!=n)unsupported("bounds short integer operand");U value=0;for(U i=0;i<n;++i)value|=U(bytes[i])<<(i*8);return value;}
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
 static void aligned(U address){if(address&15u)unsupported("bounds legacy packed memory requires16-byte alignment");}
 CandidateNativeFpBytes capture(U address,U count,bool stack){const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);if(bytes.size()!=count)unsupported("bounds short FP operand");CandidateNativeFpBytes out{};out.size=static_cast<std::uint8_t>(count);for(U n=0;n<count;++n)out.bytes[n]=bytes[n];return out;}
 void xmm_load(U address,U destination,U count,bool stack,bool packed){if(packed)aligned(address);const auto low=capture(address,count,stack);std::array<std::uint8_t,16> out{};for(U n=0;n<count;++n)out[n]=low.bytes[n];fp.write_field(xmm(destination),0,out);}
 void xmm_store(U address,U source,U count,bool stack,bool packed){if(packed)aligned(address);const auto value=fp.read_field(xmm(source),0,count);if(stack)cpu.write_stack_bytes(address,{value.bytes.data(),count});else cpu.storage().write_bytes(address,{value.bytes.data(),count});}
 enum class Bits {And,AndNot,Or,Xor};
 void bit_register(U destination,U source,Bits op){if(op==Bits::Xor&&destination==source){std::array<std::uint8_t,16> zero{};fp.write_field(xmm(destination),0,zero);return;}const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);bit_write(destination,left,right,op);}
 void bit_write(U destination,const CandidateNativeFpBytes& left,const CandidateNativeFpBytes& right,Bits op){std::array<std::uint8_t,16> result{};for(U n=0;n<16;++n){const auto a=left.bytes[n],b=right.bytes[n];result[n]=op==Bits::And?std::uint8_t(a&b):op==Bits::AndNot?std::uint8_t(std::uint8_t(~a)&b):op==Bits::Or?std::uint8_t(a|b):std::uint8_t(a^b);}fp.write_field(xmm(destination),0,result);}
 void bit_memory(U address,U destination,Bits op,bool stack){aligned(address);const auto right=capture(address,16,stack),left=fp.read_field(xmm(destination),0,16);bit_write(destination,left,right,op);}
 void shuffle(U destination,U source,U control){const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);std::array<std::uint8_t,16> result{};for(U lane=0;lane<4;++lane){const auto& in=lane<2?left:right;const U selected=(control>>(lane*2))&3u;for(U b=0;b<4;++b)result[lane*4+b]=in.bytes[selected*4+b];}fp.write_field(xmm(destination),0,result);}
 void numeric(U site,Op opcode,U destination,U source,Kind kind,U token=0,bool stack=false,U width=4){CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;request.xmm_destination=static_cast<std::uint8_t>(destination);request.xmm_source=static_cast<std::uint8_t>(source);request.operand_kind=kind;if(kind==Kind::CapturedMemory){request.captured_operand=capture(token,width,stack);request.origin.memory_token=token;}

  auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();if(opcode==Op::Fstp32&&prepared.writeback()==CandidateNativeFpWriteback::Produced){const auto bytes=prepared.result_bytes();if(stack)cpu.write_stack_bytes(token,{bytes.bytes.data(),bytes.size});else cpu.storage().write_bytes(token,{bytes.bytes.data(),bytes.size});}fp.commit_instruction(prepared,flags);if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("bounds FP exception delivered; native OS continuation unavailable");}
 void unpack_low(U destination,U source){const auto left=fp.read_field(xmm(destination),0,8),right=fp.read_field(xmm(source),0,8);std::array<std::uint8_t,16> out{};for(U lane=0;lane<2;++lane)for(U b=0;b<4;++b){out[lane*8+b]=left.bytes[lane*4+b];out[lane*8+4+b]=right.bytes[lane*4+b];}fp.write_field(xmm(destination),0,out);}
 void invoke(Algorithm algorithm,U site,U table=0,U target=0){const bool indirect=algorithm==Algorithm::ObjectVirtual14||algorithm==Algorithm::ModelVirtual20||algorithm==Algorithm::ModelInfoVirtual80;const auto call=cpu.begin_call(site,algorithm==Algorithm::ModelInfoVirtual80?6u:indirect?3u:5u);if(algorithm==Algorithm::Rotation){rotate_candidate_vector_41574fb0_with_abi_ordinary(call,cpu,fp,flags,c.rotation);return;}CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);const auto& before=joint.context().entry_fp;switch(algorithm){
 case Algorithm::ObjectVirtual14:c.effects.object_virtual14_from_target(entry,before,table,target);break;
 case Algorithm::ModelVirtual20:c.effects.model_virtual20_from_target(entry,before,table,target);break;
 case Algorithm::ModelInfoVirtual80:c.effects.model_info_virtual80_from_target(entry,before,table,target);break;
 case Algorithm::Header:c.crt.thread_header_41da7c6a(entry,before);break;
 case Algorithm::Footer:c.crt.thread_footer_41da7ce4(entry,before);break;
 case Algorithm::Atexit:c.initialization_effects.register_atexit_41da7e9b(entry,before);break;
 case Algorithm::Formatter:c.initialization_effects.diagnostic_formatter_41bc0660(entry,before);break;
 case Algorithm::Rotation:unsupported("bounds rotation must enter its source");
 }joint.complete();}
 void property(U site){const auto call=cpu.begin_call(site,5);lookup_property_41b89800_with_abi_ordinary(call,cpu,flags);}
public:
 BoundsSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateFeedbackBoundsNativeComponents& components):parent(call),cpu(cpu),fp(fp),flags(flags),c(components){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("bounds entry ESP differs from issued CALL");}
 void run(){goto L412F6F30;
L412F6F30: FC_BOUNDS_NATIVE_TRACE(0x412F6F30u,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L412F6F31;
L412F6F31: FC_BOUNDS_NATIVE_TRACE(0x412F6F31u,cpu,fp,flags); /* mov ebp, esp */ cpu.reg(R::Ebp)=cpu.reg(R::Esp);
 goto L412F6F33;
L412F6F33: FC_BOUNDS_NATIVE_TRACE(0x412F6F33u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L412F6F34;
L412F6F34: FC_BOUNDS_NATIVE_TRACE(0x412F6F34u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L412F6F35;
L412F6F35: FC_BOUNDS_NATIVE_TRACE(0x412F6F35u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L412F6F36;
L412F6F36: FC_BOUNDS_NATIVE_TRACE(0x412F6F36u,cpu,fp,flags); /* and esp, 0xfffffff0 */ {const U result=(g(R::Esp))&(0xFFFFFFF0u);set(R::Esp,result);logical(result,32);}
 goto L412F6F39;
L412F6F39: FC_BOUNDS_NATIVE_TRACE(0x412F6F39u,cpu,fp,flags); /* sub esp, 0xd0 */ {const U left=g(R::Esp),right=0xD0u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L412F6F3F;
L412F6F3F: FC_BOUNDS_NATIVE_TRACE(0x412F6F3Fu,cpu,fp,flags); /* mov esi, esp */ cpu.reg(R::Esi)=cpu.reg(R::Esp);
 goto L412F6F41;
L412F6F41: FC_BOUNDS_NATIVE_TRACE(0x412F6F41u,cpu,fp,flags); /* mov dword ptr [esi + 0xb8], ebp */ store((g(R::Esi)+0xB8u),g(R::Ebp),4u,true);
 goto L412F6F47;
L412F6F47: FC_BOUNDS_NATIVE_TRACE(0x412F6F47u,cpu,fp,flags); /* mov ebx, ecx */ cpu.reg(R::Ebx)=cpu.reg(R::Ecx);
 goto L412F6F49;
L412F6F49: FC_BOUNDS_NATIVE_TRACE(0x412F6F49u,cpu,fp,flags); /* mov ecx, dword ptr [ebp + 8] */ set(R::Ecx,load((g(R::Ebp)+0x8u),4u,true));
 goto L412F6F4C;
L412F6F4C: FC_BOUNDS_NATIVE_TRACE(0x412F6F4Cu,cpu,fp,flags); /* mov dword ptr [esi + 0xbc], esp */ store((g(R::Esi)+0xBCu),g(R::Esp),4u,true);
 goto L412F6F52;
L412F6F52: FC_BOUNDS_NATIVE_TRACE(0x412F6F52u,cpu,fp,flags); /* mov dword ptr [esi + 0xc8], 0xffffffff */ store((g(R::Esi)+0xC8u),0xFFFFFFFFu,4u,true);
 goto L412F6F5C;
L412F6F5C: FC_BOUNDS_NATIVE_TRACE(0x412F6F5Cu,cpu,fp,flags); /* lea eax, [esi + 0xc0] */ set(R::Eax,(g(R::Esi)+0xC0u));
 goto L412F6F62;
L412F6F62: FC_BOUNDS_NATIVE_TRACE(0x412F6F62u,cpu,fp,flags); /* mov dword ptr [esi + 0xc4], 0x41305a70 */ store((g(R::Esi)+0xC4u),0x41305A70u,4u,true);
 goto L412F6F6C;
L412F6F6C: FC_BOUNDS_NATIVE_TRACE(0x412F6F6Cu,cpu,fp,flags); /* mov edx, dword ptr fs:[0] */ set(R::Edx,cpu.exception_chain_head());
 goto L412F6F73;
L412F6F73: FC_BOUNDS_NATIVE_TRACE(0x412F6F73u,cpu,fp,flags); /* mov dword ptr [esi + 0xc0], edx */ store((g(R::Esi)+0xC0u),g(R::Edx),4u,true);
 goto L412F6F79;
L412F6F79: FC_BOUNDS_NATIVE_TRACE(0x412F6F79u,cpu,fp,flags); /* mov dword ptr fs:[0], eax */ cpu.define_exception_chain_head(g(R::Eax));
 goto L412F6F7F;
L412F6F7F: FC_BOUNDS_NATIVE_TRACE(0x412F6F7Fu,cpu,fp,flags); /* mov byte ptr [ebx], 0 */ store((g(R::Ebx)),0x0u,1u,false);
 goto L412F6F82;
L412F6F82: FC_BOUNDS_NATIVE_TRACE(0x412F6F82u,cpu,fp,flags); /* mov dword ptr [ebx + 0x58], 0 */ store((g(R::Ebx)+0x58u),0x0u,4u,false);
 goto L412F6F89;
L412F6F89: FC_BOUNDS_NATIVE_TRACE(0x412F6F89u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L412F6F8C;
L412F6F8C: FC_BOUNDS_NATIVE_TRACE(0x412F6F8Cu,cpu,fp,flags); /* movups xmmword ptr [ebx + 4], xmm0 */ xmm_store((g(R::Ebx)+0x4u),0,16u,false,false);
 goto L412F6F90;
L412F6F90: FC_BOUNDS_NATIVE_TRACE(0x412F6F90u,cpu,fp,flags); /* movups xmmword ptr [ebx + 0x14], xmm0 */ xmm_store((g(R::Ebx)+0x14u),0,16u,false,false);
 goto L412F6F94;
L412F6F94: FC_BOUNDS_NATIVE_TRACE(0x412F6F94u,cpu,fp,flags); /* mov byte ptr [ebx + 0x24], 0 */ store((g(R::Ebx)+0x24u),0x0u,1u,false);
 goto L412F6F98;
L412F6F98: FC_BOUNDS_NATIVE_TRACE(0x412F6F98u,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L412F6F9A;
L412F6F9A: FC_BOUNDS_NATIVE_TRACE(0x412F6F9Au,cpu,fp,flags); /* call dword ptr [eax + 0x14] */ {const U table=g(R::Eax),target=load(table+0x14,4,false);invoke(Algorithm::ObjectVirtual14,0x412F6F9Au,table,target);}
 goto L412F6F9D;
L412F6F9D: FC_BOUNDS_NATIVE_TRACE(0x412F6F9Du,cpu,fp,flags); /* mov edx, dword ptr [eax] */ set(R::Edx,load((g(R::Eax)),4u,false));
 goto L412F6F9F;
L412F6F9F: FC_BOUNDS_NATIVE_TRACE(0x412F6F9Fu,cpu,fp,flags); /* mov ecx, eax */ cpu.reg(R::Ecx)=cpu.reg(R::Eax);
 goto L412F6FA1;
L412F6FA1: FC_BOUNDS_NATIVE_TRACE(0x412F6FA1u,cpu,fp,flags); /* call dword ptr [edx + 0x20] */ {const U table=g(R::Edx),target=load(table+0x20,4,false);invoke(Algorithm::ModelVirtual20,0x412F6FA1u,table,target);}
 goto L412F6FA4;
L412F6FA4: FC_BOUNDS_NATIVE_TRACE(0x412F6FA4u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L412F6FA6;
L412F6FA6: FC_BOUNDS_NATIVE_TRACE(0x412F6FA6u,cpu,fp,flags); /* je 0x412f75f8 */ if(equal())goto L412F75F8;goto L412F6FAC;
L412F6FAC: FC_BOUNDS_NATIVE_TRACE(0x412F6FACu,cpu,fp,flags); /* mov edx, eax */ cpu.reg(R::Edx)=cpu.reg(R::Eax);
 goto L412F6FAE;
L412F6FAE: FC_BOUNDS_NATIVE_TRACE(0x412F6FAEu,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L412F6FB4;
L412F6FB4: FC_BOUNDS_NATIVE_TRACE(0x412F6FB4u,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L412F6FBA;
L412F6FBA: FC_BOUNDS_NATIVE_TRACE(0x412F6FBAu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L412F6FC0;
L412F6FC0: FC_BOUNDS_NATIVE_TRACE(0x412F6FC0u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L412F6FC6;
L412F6FC6: FC_BOUNDS_NATIVE_TRACE(0x412F6FC6u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L412F6FCC;
L412F6FCC: FC_BOUNDS_NATIVE_TRACE(0x412F6FCCu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L412F6FCF;
L412F6FCF: FC_BOUNDS_NATIVE_TRACE(0x412F6FCFu,cpu,fp,flags); /* mov eax, 0x85453f9d */ set(R::Eax,0x85453F9Du);
 goto L412F6FD4;
L412F6FD4: FC_BOUNDS_NATIVE_TRACE(0x412F6FD4u,cpu,fp,flags); /* add eax, 0x70caa543 */ {const U left=g(R::Eax),right=0x70CAA543u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L412F6FD9;
L412F6FD9: FC_BOUNDS_NATIVE_TRACE(0x412F6FD9u,cpu,fp,flags); /* xor eax, 0x3f7fb808 */ {const U result=(g(R::Eax))^(0x3F7FB808u);set(R::Eax,result);logical(result,32);}
 goto L412F6FDE;
L412F6FDE: FC_BOUNDS_NATIVE_TRACE(0x412F6FDEu,cpu,fp,flags); /* ror eax, 0x1b */ rotate(R::Eax,0x1Bu,false);
 goto L412F6FE1;
L412F6FE1: FC_BOUNDS_NATIVE_TRACE(0x412F6FE1u,cpu,fp,flags); /* sub eax, 0x503e0668 */ {const U left=g(R::Eax),right=0x503E0668u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L412F6FE6;
L412F6FE6: FC_BOUNDS_NATIVE_TRACE(0x412F6FE6u,cpu,fp,flags); /* ror eax, 0x13 */ rotate(R::Eax,0x13u,false);
 goto L412F6FE9;
L412F6FE9: FC_BOUNDS_NATIVE_TRACE(0x412F6FE9u,cpu,fp,flags); /* add eax, 0x4d29c467 */ {const U left=g(R::Eax),right=0x4D29C467u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L412F6FEE;
L412F6FEE: FC_BOUNDS_NATIVE_TRACE(0x412F6FEEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F6FEF;
L412F6FEF: FC_BOUNDS_NATIVE_TRACE(0x412F6FEFu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F6FF0;
L412F6FF0: FC_BOUNDS_NATIVE_TRACE(0x412F6FF0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F6FF1;
L412F6FF1: FC_BOUNDS_NATIVE_TRACE(0x412F6FF1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F6FF2;
L412F6FF2: FC_BOUNDS_NATIVE_TRACE(0x412F6FF2u,cpu,fp,flags); /* mov dword ptr [esi], eax */ store((g(R::Esi)),g(R::Eax),4u,true);
 goto L412F6FF4;
L412F6FF4: FC_BOUNDS_NATIVE_TRACE(0x412F6FF4u,cpu,fp,flags); /* cmp dword ptr [esi], ecx */ {const U left=load((g(R::Esi)),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L412F6FF6;
L412F6FF6: FC_BOUNDS_NATIVE_TRACE(0x412F6FF6u,cpu,fp,flags); /* je 0x412f701d */ if(!(equal()))unsupported("bounds opaque alternative at412F6FF6");goto L412F701D;
L412F701D: FC_BOUNDS_NATIVE_TRACE(0x412F701Du,cpu,fp,flags); /* mov eax, 0x857944d5 */ set(R::Eax,c.operands.instruction_operand_word(0x412F701Eu));
 goto L412F7022;
L412F7022: FC_BOUNDS_NATIVE_TRACE(0x412F7022u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7023;
L412F7023: FC_BOUNDS_NATIVE_TRACE(0x412F7023u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7024;
L412F7024: FC_BOUNDS_NATIVE_TRACE(0x412F7024u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7025;
L412F7025: FC_BOUNDS_NATIVE_TRACE(0x412F7025u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7026;
L412F7026: FC_BOUNDS_NATIVE_TRACE(0x412F7026u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7027;
L412F7027: FC_BOUNDS_NATIVE_TRACE(0x412F7027u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7028;
L412F7028: FC_BOUNDS_NATIVE_TRACE(0x412F7028u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7029;
L412F7029: FC_BOUNDS_NATIVE_TRACE(0x412F7029u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F702A;
L412F702A: FC_BOUNDS_NATIVE_TRACE(0x412F702Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F702B;
L412F702B: FC_BOUNDS_NATIVE_TRACE(0x412F702Bu,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L412F702E;
L412F702E: FC_BOUNDS_NATIVE_TRACE(0x412F702Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F702F;
L412F702F: FC_BOUNDS_NATIVE_TRACE(0x412F702Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7030;
L412F7030: FC_BOUNDS_NATIVE_TRACE(0x412F7030u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7031;
L412F7031: FC_BOUNDS_NATIVE_TRACE(0x412F7031u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7032;
L412F7032: FC_BOUNDS_NATIVE_TRACE(0x412F7032u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7033;
L412F7033: FC_BOUNDS_NATIVE_TRACE(0x412F7033u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7034;
L412F7034: FC_BOUNDS_NATIVE_TRACE(0x412F7034u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7035;
L412F7035: FC_BOUNDS_NATIVE_TRACE(0x412F7035u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7036;
L412F7036: FC_BOUNDS_NATIVE_TRACE(0x412F7036u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7037;
L412F7037: FC_BOUNDS_NATIVE_TRACE(0x412F7037u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7038;
L412F7038: FC_BOUNDS_NATIVE_TRACE(0x412F7038u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7039;
L412F7039: FC_BOUNDS_NATIVE_TRACE(0x412F7039u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F703A;
L412F703A: FC_BOUNDS_NATIVE_TRACE(0x412F703Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F703B;
L412F703B: FC_BOUNDS_NATIVE_TRACE(0x412F703Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F703C;
L412F703C: FC_BOUNDS_NATIVE_TRACE(0x412F703Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F703D;
L412F703D: FC_BOUNDS_NATIVE_TRACE(0x412F703Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F703E;
L412F703E: FC_BOUNDS_NATIVE_TRACE(0x412F703Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F703F;
L412F703F: FC_BOUNDS_NATIVE_TRACE(0x412F703Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L412F7040;
L412F7040: FC_BOUNDS_NATIVE_TRACE(0x412F7040u,cpu,fp,flags); /* mov dword ptr [esi], eax */ store((g(R::Esi)),g(R::Eax),4u,true);
 goto L412F7042;
L412F7042: FC_BOUNDS_NATIVE_TRACE(0x412F7042u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L412F7044;
L412F7044: FC_BOUNDS_NATIVE_TRACE(0x412F7044u,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L412F7046;
L412F7046: FC_BOUNDS_NATIVE_TRACE(0x412F7046u,cpu,fp,flags); /* push edx */ cpu.push_word(g(R::Edx));
 goto L412F7047;
L412F7047: FC_BOUNDS_NATIVE_TRACE(0x412F7047u,cpu,fp,flags); /* call dword ptr [eax + 0x80] */ {const U table=g(R::Eax),target=load(table+0x80,4,false);invoke(Algorithm::ModelInfoVirtual80,0x412F7047u,table,target);}
 goto L412F704D;
L412F704D: FC_BOUNDS_NATIVE_TRACE(0x412F704Du,cpu,fp,flags); /* mov byte ptr [ebx], 0 */ store((g(R::Ebx)),0x0u,1u,false);
 goto L412F7050;
L412F7050: FC_BOUNDS_NATIVE_TRACE(0x412F7050u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L412F7052;
L412F7052: FC_BOUNDS_NATIVE_TRACE(0x412F7052u,cpu,fp,flags); /* je 0x412f75f8 */ if(equal())goto L412F75F8;goto L412F7058;
L412F7058: FC_BOUNDS_NATIVE_TRACE(0x412F7058u,cpu,fp,flags); /* mov edx, eax */ cpu.reg(R::Edx)=cpu.reg(R::Eax);
 goto L412F705A;
L412F705A: FC_BOUNDS_NATIVE_TRACE(0x412F705Au,cpu,fp,flags); /* mov edi, dword ptr [ebp + 0x10] */ set(R::Edi,load((g(R::Ebp)+0x10u),4u,true));
 goto L412F705D;
L412F705D: FC_BOUNDS_NATIVE_TRACE(0x412F705Du,cpu,fp,flags); /* mov eax, dword ptr [0x42518540] */ set(R::Eax,load((0x42518540u),4u,false));
 goto L412F7062;
L412F7062: FC_BOUNDS_NATIVE_TRACE(0x412F7062u,cpu,fp,flags); /* mov ecx, dword ptr fs:[0x2c] */ set(R::Ecx,c.data.tls_array_word_for_fs2c_load(0x412F7062u));
 goto L412F7069;
L412F7069: FC_BOUNDS_NATIVE_TRACE(0x412F7069u,cpu,fp,flags); /* mov eax, dword ptr [ecx + eax*4] */ set(R::Eax,load((g(R::Ecx)+g(R::Eax)*0x4u),4u,false));
 goto L412F706C;
L412F706C: FC_BOUNDS_NATIVE_TRACE(0x412F706Cu,cpu,fp,flags); /* mov eax, dword ptr [eax + 8] */ set(R::Eax,load((g(R::Eax)+0x8u),4u,false));
 goto L412F7072;
L412F7072: FC_BOUNDS_NATIVE_TRACE(0x412F7072u,cpu,fp,flags); /* mov dword ptr [esi + 0x2c], edi */ store((g(R::Esi)+0x2Cu),g(R::Edi),4u,true);
 goto L412F7075;
L412F7075: FC_BOUNDS_NATIVE_TRACE(0x412F7075u,cpu,fp,flags); /* test edi, edi */ {const U left=g(R::Edi),right=g(R::Edi);logical(left&right,32);}
 goto L412F7077;
L412F7077: FC_BOUNDS_NATIVE_TRACE(0x412F7077u,cpu,fp,flags); /* je 0x412f708d */ if(equal())goto L412F708D;goto L412F7079;
L412F7079: FC_BOUNDS_NATIVE_TRACE(0x412F7079u,cpu,fp,flags); /* mov edi, dword ptr [ebp + 8] */ set(R::Edi,load((g(R::Ebp)+0x8u),4u,true));
 goto L412F707C;
L412F707C: FC_BOUNDS_NATIVE_TRACE(0x412F707Cu,cpu,fp,flags); /* cmp dword ptr [0x424f46dc], eax */ {const U left=load((0x424F46DCu),4u,false),right=g(R::Eax);compare(left,right,32);}
 goto L412F7082;
L412F7082: FC_BOUNDS_NATIVE_TRACE(0x412F7082u,cpu,fp,flags); /* jle 0x412f7374 */ if(less_equal())goto L412F7374;goto L412F7088;
L412F7088: FC_BOUNDS_NATIVE_TRACE(0x412F7088u,cpu,fp,flags); /* jmp 0x412f7610 */ goto L412F7610;
L412F708D: FC_BOUNDS_NATIVE_TRACE(0x412F708Du,cpu,fp,flags); /* cmp dword ptr [0x424b1c8c], eax */ {const U left=load((0x424B1C8Cu),4u,false),right=g(R::Eax);compare(left,right,32);}
 goto L412F7093;
L412F7093: FC_BOUNDS_NATIVE_TRACE(0x412F7093u,cpu,fp,flags); /* jg 0x412f76d2 */ if(greater())goto L412F76D2;goto L412F7099;
L412F7099: FC_BOUNDS_NATIVE_TRACE(0x412F7099u,cpu,fp,flags); /* mov eax, dword ptr [0x424f4aa8] */ set(R::Eax,load((0x424F4AA8u),4u,false));
 goto L412F709E;
L412F709E: FC_BOUNDS_NATIVE_TRACE(0x412F709Eu,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L412F70A0;
L412F70A0: FC_BOUNDS_NATIVE_TRACE(0x412F70A0u,cpu,fp,flags); /* mov edi, dword ptr [ebp + 8] */ set(R::Edi,load((g(R::Ebp)+0x8u),4u,true));
 goto L412F70A3;
L412F70A3: FC_BOUNDS_NATIVE_TRACE(0x412F70A3u,cpu,fp,flags); /* jne 0x412f734d */ if(!equal())goto L412F734D;goto L412F70A9;
L412F70A9: FC_BOUNDS_NATIVE_TRACE(0x412F70A9u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0x281d007d */ store((g(R::Esi)+0x4u),0x281D007Du,4u,true);
 goto L412F70B0;
L412F70B0: FC_BOUNDS_NATIVE_TRACE(0x412F70B0u,cpu,fp,flags); /* mov dword ptr [esi], 0x716879f2 */ store((g(R::Esi)),0x716879F2u,4u,true);
 goto L412F70B6;
L412F70B6: FC_BOUNDS_NATIVE_TRACE(0x412F70B6u,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L412F70B8;
L412F70B8: FC_BOUNDS_NATIVE_TRACE(0x412F70B8u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 4] */ set(R::Ecx,load((g(R::Esi)+0x4u),4u,true));
 goto L412F70BB;
L412F70BB: FC_BOUNDS_NATIVE_TRACE(0x412F70BBu,cpu,fp,flags); /* mov dword ptr [esi + 0xa4], ecx */ store((g(R::Esi)+0xA4u),g(R::Ecx),4u,true);
 goto L412F70C1;
L412F70C1: FC_BOUNDS_NATIVE_TRACE(0x412F70C1u,cpu,fp,flags); /* mov dword ptr [esi + 0xa0], eax */ store((g(R::Esi)+0xA0u),g(R::Eax),4u,true);
 goto L412F70C7;
L412F70C7: FC_BOUNDS_NATIVE_TRACE(0x412F70C7u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xe45072db */ store((g(R::Esi)+0x4u),0xE45072DBu,4u,true);
 goto L412F70CE;
L412F70CE: FC_BOUNDS_NATIVE_TRACE(0x412F70CEu,cpu,fp,flags); /* mov dword ptr [esi], 0x43e1ea8a */ store((g(R::Esi)),0x43E1EA8Au,4u,true);
 goto L412F70D4;
L412F70D4: FC_BOUNDS_NATIVE_TRACE(0x412F70D4u,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L412F70D6;
L412F70D6: FC_BOUNDS_NATIVE_TRACE(0x412F70D6u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 4] */ set(R::Ecx,load((g(R::Esi)+0x4u),4u,true));
 goto L412F70D9;
L412F70D9: FC_BOUNDS_NATIVE_TRACE(0x412F70D9u,cpu,fp,flags); /* mov dword ptr [esi + 0xac], ecx */ store((g(R::Esi)+0xACu),g(R::Ecx),4u,true);
 goto L412F70DF;
L412F70DF: FC_BOUNDS_NATIVE_TRACE(0x412F70DFu,cpu,fp,flags); /* mov dword ptr [esi + 0xa8], eax */ store((g(R::Esi)+0xA8u),g(R::Eax),4u,true);
 goto L412F70E5;
L412F70E5: FC_BOUNDS_NATIVE_TRACE(0x412F70E5u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0x4d7e7212 */ store((g(R::Esi)+0x4u),0x4D7E7212u,4u,true);
 goto L412F70EC;
L412F70EC: FC_BOUNDS_NATIVE_TRACE(0x412F70ECu,cpu,fp,flags); /* mov dword ptr [esi], 0x3706269f */ store((g(R::Esi)),0x3706269Fu,4u,true);
 goto L412F70F2;
L412F70F2: FC_BOUNDS_NATIVE_TRACE(0x412F70F2u,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L412F70F4;
L412F70F4: FC_BOUNDS_NATIVE_TRACE(0x412F70F4u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 4] */ set(R::Ecx,load((g(R::Esi)+0x4u),4u,true));
 goto L412F70F7;
L412F70F7: FC_BOUNDS_NATIVE_TRACE(0x412F70F7u,cpu,fp,flags); /* mov dword ptr [esi + 4], ecx */ store((g(R::Esi)+0x4u),g(R::Ecx),4u,true);
 goto L412F70FA;
L412F70FA: FC_BOUNDS_NATIVE_TRACE(0x412F70FAu,cpu,fp,flags); /* mov dword ptr [esi], eax */ store((g(R::Esi)),g(R::Eax),4u,true);
 goto L412F70FC;
L412F70FC: FC_BOUNDS_NATIVE_TRACE(0x412F70FCu,cpu,fp,flags); /* mov dword ptr [esi + 0x64], 0xe45072db */ store((g(R::Esi)+0x64u),0xE45072DBu,4u,true);
 goto L412F7103;
L412F7103: FC_BOUNDS_NATIVE_TRACE(0x412F7103u,cpu,fp,flags); /* mov dword ptr [esi + 0x60], 0x268f85c8 */ store((g(R::Esi)+0x60u),0x268F85C8u,4u,true);
 goto L412F710A;
L412F710A: FC_BOUNDS_NATIVE_TRACE(0x412F710Au,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x60] */ set(R::Eax,load((g(R::Esi)+0x60u),4u,true));
 goto L412F710D;
L412F710D: FC_BOUNDS_NATIVE_TRACE(0x412F710Du,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x64] */ set(R::Ecx,load((g(R::Esi)+0x64u),4u,true));
 goto L412F7110;
L412F7110: FC_BOUNDS_NATIVE_TRACE(0x412F7110u,cpu,fp,flags); /* mov dword ptr [esi + 0xc], ecx */ store((g(R::Esi)+0xCu),g(R::Ecx),4u,true);
 goto L412F7113;
L412F7113: FC_BOUNDS_NATIVE_TRACE(0x412F7113u,cpu,fp,flags); /* mov dword ptr [esi + 8], eax */ store((g(R::Esi)+0x8u),g(R::Eax),4u,true);
 goto L412F7116;
L412F7116: FC_BOUNDS_NATIVE_TRACE(0x412F7116u,cpu,fp,flags); /* mov eax, esi */ cpu.reg(R::Eax)=cpu.reg(R::Esi);
 goto L412F7118;
L412F7118: FC_BOUNDS_NATIVE_TRACE(0x412F7118u,cpu,fp,flags); /* mov dword ptr [esi + 0x60], eax */ store((g(R::Esi)+0x60u),g(R::Eax),4u,true);
 goto L412F711B;
L412F711B: FC_BOUNDS_NATIVE_TRACE(0x412F711Bu,cpu,fp,flags); /* mov dword ptr [esi + 0x64], 0 */ store((g(R::Esi)+0x64u),0x0u,4u,true);
 goto L412F7122;
L412F7122: FC_BOUNDS_NATIVE_TRACE(0x412F7122u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x60] */ set(R::Ecx,load((g(R::Esi)+0x60u),4u,true));
 goto L412F7125;
L412F7125: FC_BOUNDS_NATIVE_TRACE(0x412F7125u,cpu,fp,flags); /* mov dword ptr [esi + 0x24], edx */ store((g(R::Esi)+0x24u),g(R::Edx),4u,true);
 goto L412F7128;
L412F7128: FC_BOUNDS_NATIVE_TRACE(0x412F7128u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x64] */ set(R::Edx,load((g(R::Esi)+0x64u),4u,true));
 goto L412F712B;
L412F712B: FC_BOUNDS_NATIVE_TRACE(0x412F712Bu,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0xa0] */ xmm_load((g(R::Esi)+0xA0u),0,16u,true,true);
 goto L412F7132;
L412F7132: FC_BOUNDS_NATIVE_TRACE(0x412F7132u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx] */ bit_memory((g(R::Ecx)),0,Bits::Xor,false);
 goto L412F7135;
L412F7135: FC_BOUNDS_NATIVE_TRACE(0x412F7135u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0xa0], xmm0 */ xmm_store((g(R::Esi)+0xA0u),0,16u,true,true);
 goto L412F713C;
L412F713C: FC_BOUNDS_NATIVE_TRACE(0x412F713Cu,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xc1b0173 */ store((g(R::Esi)+0x4u),0xC1B0173u,4u,true);
 goto L412F7143;
L412F7143: FC_BOUNDS_NATIVE_TRACE(0x412F7143u,cpu,fp,flags); /* mov dword ptr [esi], 0x755972db */ store((g(R::Esi)),0x755972DBu,4u,true);
 goto L412F7149;
L412F7149: FC_BOUNDS_NATIVE_TRACE(0x412F7149u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L412F714B;
L412F714B: FC_BOUNDS_NATIVE_TRACE(0x412F714Bu,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L412F714E;
L412F714E: FC_BOUNDS_NATIVE_TRACE(0x412F714Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x64], edx */ store((g(R::Esi)+0x64u),g(R::Edx),4u,true);
 goto L412F7151;
L412F7151: FC_BOUNDS_NATIVE_TRACE(0x412F7151u,cpu,fp,flags); /* mov dword ptr [esi + 0x60], ecx */ store((g(R::Esi)+0x60u),g(R::Ecx),4u,true);
 goto L412F7154;
L412F7154: FC_BOUNDS_NATIVE_TRACE(0x412F7154u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0x833e1baf */ store((g(R::Esi)+0x4u),0x833E1BAFu,4u,true);
 goto L412F715B;
L412F715B: FC_BOUNDS_NATIVE_TRACE(0x412F715Bu,cpu,fp,flags); /* mov dword ptr [esi], 0x47e2eca6 */ store((g(R::Esi)),0x47E2ECA6u,4u,true);
 goto L412F7161;
L412F7161: FC_BOUNDS_NATIVE_TRACE(0x412F7161u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L412F7163;
L412F7163: FC_BOUNDS_NATIVE_TRACE(0x412F7163u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L412F7166;
L412F7166: FC_BOUNDS_NATIVE_TRACE(0x412F7166u,cpu,fp,flags); /* mov dword ptr [esi + 0x6c], edx */ store((g(R::Esi)+0x6Cu),g(R::Edx),4u,true);
 goto L412F7169;
L412F7169: FC_BOUNDS_NATIVE_TRACE(0x412F7169u,cpu,fp,flags); /* mov dword ptr [esi + 0x68], ecx */ store((g(R::Esi)+0x68u),g(R::Ecx),4u,true);
 goto L412F716C;
L412F716C: FC_BOUNDS_NATIVE_TRACE(0x412F716Cu,cpu,fp,flags); /* mov dword ptr [esi + 4], 0x2ed51e2c */ store((g(R::Esi)+0x4u),0x2ED51E2Cu,4u,true);
 goto L412F7173;
L412F7173: FC_BOUNDS_NATIVE_TRACE(0x412F7173u,cpu,fp,flags); /* mov dword ptr [esi], 0x73bb8c09 */ store((g(R::Esi)),0x73BB8C09u,4u,true);
 goto L412F7179;
L412F7179: FC_BOUNDS_NATIVE_TRACE(0x412F7179u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L412F717B;
L412F717B: FC_BOUNDS_NATIVE_TRACE(0x412F717Bu,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L412F717E;
L412F717E: FC_BOUNDS_NATIVE_TRACE(0x412F717Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x74], edx */ store((g(R::Esi)+0x74u),g(R::Edx),4u,true);
 goto L412F7181;
L412F7181: FC_BOUNDS_NATIVE_TRACE(0x412F7181u,cpu,fp,flags); /* mov dword ptr [esi + 0x70], ecx */ store((g(R::Esi)+0x70u),g(R::Ecx),4u,true);
 goto L412F7184;
L412F7184: FC_BOUNDS_NATIVE_TRACE(0x412F7184u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0x179d570d */ store((g(R::Esi)+0x4u),0x179D570Du,4u,true);
 goto L412F718B;
L412F718B: FC_BOUNDS_NATIVE_TRACE(0x412F718Bu,cpu,fp,flags); /* mov dword ptr [esi], 0x32d057ba */ store((g(R::Esi)),0x32D057BAu,4u,true);
 goto L412F7191;
L412F7191: FC_BOUNDS_NATIVE_TRACE(0x412F7191u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L412F7193;
L412F7193: FC_BOUNDS_NATIVE_TRACE(0x412F7193u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L412F7196;
L412F7196: FC_BOUNDS_NATIVE_TRACE(0x412F7196u,cpu,fp,flags); /* mov dword ptr [esi + 0x7c], edx */ store((g(R::Esi)+0x7Cu),g(R::Edx),4u,true);
 goto L412F7199;
L412F7199: FC_BOUNDS_NATIVE_TRACE(0x412F7199u,cpu,fp,flags); /* mov dword ptr [esi + 0x78], ecx */ store((g(R::Esi)+0x78u),g(R::Ecx),4u,true);
 goto L412F719C;
L412F719C: FC_BOUNDS_NATIVE_TRACE(0x412F719Cu,cpu,fp,flags); /* mov dword ptr [esi + 4], 0x4d7e7212 */ store((g(R::Esi)+0x4u),0x4D7E7212u,4u,true);
 goto L412F71A3;
L412F71A3: FC_BOUNDS_NATIVE_TRACE(0x412F71A3u,cpu,fp,flags); /* mov dword ptr [esi], 0x3706269f */ store((g(R::Esi)),0x3706269Fu,4u,true);
 goto L412F71A9;
L412F71A9: FC_BOUNDS_NATIVE_TRACE(0x412F71A9u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L412F71AB;
L412F71AB: FC_BOUNDS_NATIVE_TRACE(0x412F71ABu,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L412F71AE;
L412F71AE: FC_BOUNDS_NATIVE_TRACE(0x412F71AEu,cpu,fp,flags); /* mov dword ptr [esi + 4], edx */ store((g(R::Esi)+0x4u),g(R::Edx),4u,true);
 goto L412F71B1;
L412F71B1: FC_BOUNDS_NATIVE_TRACE(0x412F71B1u,cpu,fp,flags); /* mov dword ptr [esi], ecx */ store((g(R::Esi)),g(R::Ecx),4u,true);
 goto L412F71B3;
L412F71B3: FC_BOUNDS_NATIVE_TRACE(0x412F71B3u,cpu,fp,flags); /* mov dword ptr [esi + 0x34], 0xe45072db */ store((g(R::Esi)+0x34u),0xE45072DBu,4u,true);
 goto L412F71BA;
L412F71BA: FC_BOUNDS_NATIVE_TRACE(0x412F71BAu,cpu,fp,flags); /* mov dword ptr [esi + 0x30], 0x268f85c8 */ store((g(R::Esi)+0x30u),0x268F85C8u,4u,true);
 goto L412F71C1;
L412F71C1: FC_BOUNDS_NATIVE_TRACE(0x412F71C1u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x30] */ set(R::Ecx,load((g(R::Esi)+0x30u),4u,true));
 goto L412F71C4;
L412F71C4: FC_BOUNDS_NATIVE_TRACE(0x412F71C4u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x34] */ set(R::Edx,load((g(R::Esi)+0x34u),4u,true));
 goto L412F71C7;
L412F71C7: FC_BOUNDS_NATIVE_TRACE(0x412F71C7u,cpu,fp,flags); /* mov dword ptr [esi + 0xc], edx */ store((g(R::Esi)+0xCu),g(R::Edx),4u,true);
 goto L412F71CA;
L412F71CA: FC_BOUNDS_NATIVE_TRACE(0x412F71CAu,cpu,fp,flags); /* mov dword ptr [esi + 8], ecx */ store((g(R::Esi)+0x8u),g(R::Ecx),4u,true);
 goto L412F71CD;
L412F71CD: FC_BOUNDS_NATIVE_TRACE(0x412F71CDu,cpu,fp,flags); /* mov dword ptr [esi + 0x34], 0x2ed51e2c */ store((g(R::Esi)+0x34u),0x2ED51E2Cu,4u,true);
 goto L412F71D4;
L412F71D4: FC_BOUNDS_NATIVE_TRACE(0x412F71D4u,cpu,fp,flags); /* mov dword ptr [esi + 0x30], 0x73bb8c09 */ store((g(R::Esi)+0x30u),0x73BB8C09u,4u,true);
 goto L412F71DB;
L412F71DB: FC_BOUNDS_NATIVE_TRACE(0x412F71DBu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x30] */ set(R::Ecx,load((g(R::Esi)+0x30u),4u,true));
 goto L412F71DE;
L412F71DE: FC_BOUNDS_NATIVE_TRACE(0x412F71DEu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x34] */ set(R::Edx,load((g(R::Esi)+0x34u),4u,true));
 goto L412F71E1;
L412F71E1: FC_BOUNDS_NATIVE_TRACE(0x412F71E1u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], edx */ store((g(R::Esi)+0x14u),g(R::Edx),4u,true);
 goto L412F71E4;
L412F71E4: FC_BOUNDS_NATIVE_TRACE(0x412F71E4u,cpu,fp,flags); /* mov dword ptr [esi + 0x10], ecx */ store((g(R::Esi)+0x10u),g(R::Ecx),4u,true);
 goto L412F71E7;
L412F71E7: FC_BOUNDS_NATIVE_TRACE(0x412F71E7u,cpu,fp,flags); /* mov dword ptr [esi + 0x34], 0x179d570d */ store((g(R::Esi)+0x34u),0x179D570Du,4u,true);
 goto L412F71EE;
L412F71EE: FC_BOUNDS_NATIVE_TRACE(0x412F71EEu,cpu,fp,flags); /* mov dword ptr [esi + 0x30], 0x32d057ba */ store((g(R::Esi)+0x30u),0x32D057BAu,4u,true);
 goto L412F71F5;
L412F71F5: FC_BOUNDS_NATIVE_TRACE(0x412F71F5u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x30] */ set(R::Ecx,load((g(R::Esi)+0x30u),4u,true));
 goto L412F71F8;
L412F71F8: FC_BOUNDS_NATIVE_TRACE(0x412F71F8u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x34] */ set(R::Edx,load((g(R::Esi)+0x34u),4u,true));
 goto L412F71FB;
L412F71FB: FC_BOUNDS_NATIVE_TRACE(0x412F71FBu,cpu,fp,flags); /* mov dword ptr [esi + 0x1c], edx */ store((g(R::Esi)+0x1Cu),g(R::Edx),4u,true);
 goto L412F71FE;
L412F71FE: FC_BOUNDS_NATIVE_TRACE(0x412F71FEu,cpu,fp,flags); /* mov dword ptr [esi + 0x18], ecx */ store((g(R::Esi)+0x18u),g(R::Ecx),4u,true);
 goto L412F7201;
L412F7201: FC_BOUNDS_NATIVE_TRACE(0x412F7201u,cpu,fp,flags); /* mov dword ptr [esi + 0x30], eax */ store((g(R::Esi)+0x30u),g(R::Eax),4u,true);
 goto L412F7204;
L412F7204: FC_BOUNDS_NATIVE_TRACE(0x412F7204u,cpu,fp,flags); /* mov dword ptr [esi + 0x34], 0 */ store((g(R::Esi)+0x34u),0x0u,4u,true);
 goto L412F720B;
L412F720B: FC_BOUNDS_NATIVE_TRACE(0x412F720Bu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x30] */ set(R::Ecx,load((g(R::Esi)+0x30u),4u,true));
 goto L412F720E;
L412F720E: FC_BOUNDS_NATIVE_TRACE(0x412F720Eu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x34] */ set(R::Edx,load((g(R::Esi)+0x34u),4u,true));
 goto L412F7211;
L412F7211: FC_BOUNDS_NATIVE_TRACE(0x412F7211u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x60] */ xmm_load((g(R::Esi)+0x60u),0,16u,true,true);
 goto L412F7215;
L412F7215: FC_BOUNDS_NATIVE_TRACE(0x412F7215u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx] */ bit_memory((g(R::Ecx)),0,Bits::Xor,false);
 goto L412F7218;
L412F7218: FC_BOUNDS_NATIVE_TRACE(0x412F7218u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x60], xmm0 */ xmm_store((g(R::Esi)+0x60u),0,16u,true,true);
 goto L412F721C;
L412F721C: FC_BOUNDS_NATIVE_TRACE(0x412F721Cu,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x70] */ xmm_load((g(R::Esi)+0x70u),0,16u,true,true);
 goto L412F7220;
L412F7220: FC_BOUNDS_NATIVE_TRACE(0x412F7220u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx + 0x10] */ bit_memory((g(R::Ecx)+0x10u),0,Bits::Xor,false);
 goto L412F7224;
L412F7224: FC_BOUNDS_NATIVE_TRACE(0x412F7224u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x70], xmm0 */ xmm_store((g(R::Esi)+0x70u),0,16u,true,true);
 goto L412F7228;
L412F7228: FC_BOUNDS_NATIVE_TRACE(0x412F7228u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0x2e3f177c */ store((g(R::Esi)+0x4u),0x2E3F177Cu,4u,true);
 goto L412F722F;
L412F722F: FC_BOUNDS_NATIVE_TRACE(0x412F722Fu,cpu,fp,flags); /* mov dword ptr [esi], 0x584479f2 */ store((g(R::Esi)),0x584479F2u,4u,true);
 goto L412F7235;
L412F7235: FC_BOUNDS_NATIVE_TRACE(0x412F7235u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L412F7237;
L412F7237: FC_BOUNDS_NATIVE_TRACE(0x412F7237u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L412F723A;
L412F723A: FC_BOUNDS_NATIVE_TRACE(0x412F723Au,cpu,fp,flags); /* mov dword ptr [esi + 0x34], edx */ store((g(R::Esi)+0x34u),g(R::Edx),4u,true);
 goto L412F723D;
L412F723D: FC_BOUNDS_NATIVE_TRACE(0x412F723Du,cpu,fp,flags); /* mov dword ptr [esi + 0x30], ecx */ store((g(R::Esi)+0x30u),g(R::Ecx),4u,true);
 goto L412F7240;
L412F7240: FC_BOUNDS_NATIVE_TRACE(0x412F7240u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xe45000b4 */ store((g(R::Esi)+0x4u),0xE45000B4u,4u,true);
 goto L412F7247;
L412F7247: FC_BOUNDS_NATIVE_TRACE(0x412F7247u,cpu,fp,flags); /* mov dword ptr [esi], 0x55fce0ab */ store((g(R::Esi)),0x55FCE0ABu,4u,true);
 goto L412F724D;
L412F724D: FC_BOUNDS_NATIVE_TRACE(0x412F724Du,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L412F724F;
L412F724F: FC_BOUNDS_NATIVE_TRACE(0x412F724Fu,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L412F7252;
L412F7252: FC_BOUNDS_NATIVE_TRACE(0x412F7252u,cpu,fp,flags); /* mov dword ptr [esi + 0x3c], edx */ store((g(R::Esi)+0x3Cu),g(R::Edx),4u,true);
 goto L412F7255;
L412F7255: FC_BOUNDS_NATIVE_TRACE(0x412F7255u,cpu,fp,flags); /* mov dword ptr [esi + 0x38], ecx */ store((g(R::Esi)+0x38u),g(R::Ecx),4u,true);
 goto L412F7258;
L412F7258: FC_BOUNDS_NATIVE_TRACE(0x412F7258u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0x4d7e7212 */ store((g(R::Esi)+0x4u),0x4D7E7212u,4u,true);
 goto L412F725F;
L412F725F: FC_BOUNDS_NATIVE_TRACE(0x412F725Fu,cpu,fp,flags); /* mov dword ptr [esi], 0x3706269f */ store((g(R::Esi)),0x3706269Fu,4u,true);
 goto L412F7265;
L412F7265: FC_BOUNDS_NATIVE_TRACE(0x412F7265u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L412F7267;
L412F7267: FC_BOUNDS_NATIVE_TRACE(0x412F7267u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L412F726A;
L412F726A: FC_BOUNDS_NATIVE_TRACE(0x412F726Au,cpu,fp,flags); /* mov dword ptr [esi + 4], edx */ store((g(R::Esi)+0x4u),g(R::Edx),4u,true);
 goto L412F726D;
L412F726D: FC_BOUNDS_NATIVE_TRACE(0x412F726Du,cpu,fp,flags); /* mov dword ptr [esi], ecx */ store((g(R::Esi)),g(R::Ecx),4u,true);
 goto L412F726F;
L412F726F: FC_BOUNDS_NATIVE_TRACE(0x412F726Fu,cpu,fp,flags); /* mov dword ptr [esi + 0x54], 0xe45072db */ store((g(R::Esi)+0x54u),0xE45072DBu,4u,true);
 goto L412F7276;
L412F7276: FC_BOUNDS_NATIVE_TRACE(0x412F7276u,cpu,fp,flags); /* mov dword ptr [esi + 0x50], 0x268f85c8 */ store((g(R::Esi)+0x50u),0x268F85C8u,4u,true);
 goto L412F727D;
L412F727D: FC_BOUNDS_NATIVE_TRACE(0x412F727Du,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x50] */ set(R::Ecx,load((g(R::Esi)+0x50u),4u,true));
 goto L412F7280;
L412F7280: FC_BOUNDS_NATIVE_TRACE(0x412F7280u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x54] */ set(R::Edx,load((g(R::Esi)+0x54u),4u,true));
 goto L412F7283;
L412F7283: FC_BOUNDS_NATIVE_TRACE(0x412F7283u,cpu,fp,flags); /* mov dword ptr [esi + 0xc], edx */ store((g(R::Esi)+0xCu),g(R::Edx),4u,true);
 goto L412F7286;
L412F7286: FC_BOUNDS_NATIVE_TRACE(0x412F7286u,cpu,fp,flags); /* mov dword ptr [esi + 8], ecx */ store((g(R::Esi)+0x8u),g(R::Ecx),4u,true);
 goto L412F7289;
L412F7289: FC_BOUNDS_NATIVE_TRACE(0x412F7289u,cpu,fp,flags); /* mov dword ptr [esi + 0x50], eax */ store((g(R::Esi)+0x50u),g(R::Eax),4u,true);
 goto L412F728C;
L412F728C: FC_BOUNDS_NATIVE_TRACE(0x412F728Cu,cpu,fp,flags); /* mov dword ptr [esi + 0x54], 0 */ store((g(R::Esi)+0x54u),0x0u,4u,true);
 goto L412F7293;
L412F7293: FC_BOUNDS_NATIVE_TRACE(0x412F7293u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x50] */ set(R::Ecx,load((g(R::Esi)+0x50u),4u,true));
 goto L412F7296;
L412F7296: FC_BOUNDS_NATIVE_TRACE(0x412F7296u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x54] */ set(R::Edx,load((g(R::Esi)+0x54u),4u,true));
 goto L412F7299;
L412F7299: FC_BOUNDS_NATIVE_TRACE(0x412F7299u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x30] */ xmm_load((g(R::Esi)+0x30u),0,16u,true,true);
 goto L412F729D;
L412F729D: FC_BOUNDS_NATIVE_TRACE(0x412F729Du,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx] */ bit_memory((g(R::Ecx)),0,Bits::Xor,false);
 goto L412F72A0;
L412F72A0: FC_BOUNDS_NATIVE_TRACE(0x412F72A0u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x30], xmm0 */ xmm_store((g(R::Esi)+0x30u),0,16u,true,true);
 goto L412F72A4;
L412F72A4: FC_BOUNDS_NATIVE_TRACE(0x412F72A4u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0x3e5b5261 */ store((g(R::Esi)+0x4u),0x3E5B5261u,4u,true);
 goto L412F72AB;
L412F72AB: FC_BOUNDS_NATIVE_TRACE(0x412F72ABu,cpu,fp,flags); /* mov dword ptr [esi], 0x122655ba */ store((g(R::Esi)),0x122655BAu,4u,true);
 goto L412F72B1;
L412F72B1: FC_BOUNDS_NATIVE_TRACE(0x412F72B1u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L412F72B3;
L412F72B3: FC_BOUNDS_NATIVE_TRACE(0x412F72B3u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L412F72B6;
L412F72B6: FC_BOUNDS_NATIVE_TRACE(0x412F72B6u,cpu,fp,flags); /* mov dword ptr [esi + 0x54], edx */ store((g(R::Esi)+0x54u),g(R::Edx),4u,true);
 goto L412F72B9;
L412F72B9: FC_BOUNDS_NATIVE_TRACE(0x412F72B9u,cpu,fp,flags); /* mov dword ptr [esi + 0x50], ecx */ store((g(R::Esi)+0x50u),g(R::Ecx),4u,true);
 goto L412F72BC;
L412F72BC: FC_BOUNDS_NATIVE_TRACE(0x412F72BCu,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xe45078eb */ store((g(R::Esi)+0x4u),0xE45078EBu,4u,true);
 goto L412F72C3;
L412F72C3: FC_BOUNDS_NATIVE_TRACE(0x412F72C3u,cpu,fp,flags); /* mov dword ptr [esi], 0x6fcece8 */ store((g(R::Esi)),0x6FCECE8u,4u,true);
 goto L412F72C9;
L412F72C9: FC_BOUNDS_NATIVE_TRACE(0x412F72C9u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L412F72CB;
L412F72CB: FC_BOUNDS_NATIVE_TRACE(0x412F72CBu,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L412F72CE;
L412F72CE: FC_BOUNDS_NATIVE_TRACE(0x412F72CEu,cpu,fp,flags); /* mov dword ptr [esi + 0x5c], edx */ store((g(R::Esi)+0x5Cu),g(R::Edx),4u,true);
 goto L412F72D1;
L412F72D1: FC_BOUNDS_NATIVE_TRACE(0x412F72D1u,cpu,fp,flags); /* mov dword ptr [esi + 0x58], ecx */ store((g(R::Esi)+0x58u),g(R::Ecx),4u,true);
 goto L412F72D4;
L412F72D4: FC_BOUNDS_NATIVE_TRACE(0x412F72D4u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0x4d7e7212 */ store((g(R::Esi)+0x4u),0x4D7E7212u,4u,true);
 goto L412F72DB;
L412F72DB: FC_BOUNDS_NATIVE_TRACE(0x412F72DBu,cpu,fp,flags); /* mov dword ptr [esi], 0x3706269f */ store((g(R::Esi)),0x3706269Fu,4u,true);
 goto L412F72E1;
L412F72E1: FC_BOUNDS_NATIVE_TRACE(0x412F72E1u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L412F72E3;
L412F72E3: FC_BOUNDS_NATIVE_TRACE(0x412F72E3u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L412F72E6;
L412F72E6: FC_BOUNDS_NATIVE_TRACE(0x412F72E6u,cpu,fp,flags); /* mov dword ptr [esi + 4], edx */ store((g(R::Esi)+0x4u),g(R::Edx),4u,true);
 goto L412F72E9;
L412F72E9: FC_BOUNDS_NATIVE_TRACE(0x412F72E9u,cpu,fp,flags); /* mov dword ptr [esi], ecx */ store((g(R::Esi)),g(R::Ecx),4u,true);
 goto L412F72EB;
L412F72EB: FC_BOUNDS_NATIVE_TRACE(0x412F72EBu,cpu,fp,flags); /* mov dword ptr [esi + 0x4c], 0xe45072db */ store((g(R::Esi)+0x4Cu),0xE45072DBu,4u,true);
 goto L412F72F2;
L412F72F2: FC_BOUNDS_NATIVE_TRACE(0x412F72F2u,cpu,fp,flags); /* mov dword ptr [esi + 0x48], 0x268f85c8 */ store((g(R::Esi)+0x48u),0x268F85C8u,4u,true);
 goto L412F72F9;
L412F72F9: FC_BOUNDS_NATIVE_TRACE(0x412F72F9u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x48] */ set(R::Ecx,load((g(R::Esi)+0x48u),4u,true));
 goto L412F72FC;
L412F72FC: FC_BOUNDS_NATIVE_TRACE(0x412F72FCu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x4c] */ set(R::Edx,load((g(R::Esi)+0x4Cu),4u,true));
 goto L412F72FF;
L412F72FF: FC_BOUNDS_NATIVE_TRACE(0x412F72FFu,cpu,fp,flags); /* mov dword ptr [esi + 0xc], edx */ store((g(R::Esi)+0xCu),g(R::Edx),4u,true);
 goto L412F7302;
L412F7302: FC_BOUNDS_NATIVE_TRACE(0x412F7302u,cpu,fp,flags); /* mov dword ptr [esi + 8], ecx */ store((g(R::Esi)+0x8u),g(R::Ecx),4u,true);
 goto L412F7305;
L412F7305: FC_BOUNDS_NATIVE_TRACE(0x412F7305u,cpu,fp,flags); /* mov dword ptr [esi + 0x48], eax */ store((g(R::Esi)+0x48u),g(R::Eax),4u,true);
 goto L412F7308;
L412F7308: FC_BOUNDS_NATIVE_TRACE(0x412F7308u,cpu,fp,flags); /* mov dword ptr [esi + 0x4c], 0 */ store((g(R::Esi)+0x4Cu),0x0u,4u,true);
 goto L412F730F;
L412F730F: FC_BOUNDS_NATIVE_TRACE(0x412F730Fu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x48] */ set(R::Eax,load((g(R::Esi)+0x48u),4u,true));
 goto L412F7312;
L412F7312: FC_BOUNDS_NATIVE_TRACE(0x412F7312u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x4c] */ set(R::Ecx,load((g(R::Esi)+0x4Cu),4u,true));
 goto L412F7315;
L412F7315: FC_BOUNDS_NATIVE_TRACE(0x412F7315u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x50] */ xmm_load((g(R::Esi)+0x50u),0,16u,true,true);
 goto L412F7319;
L412F7319: FC_BOUNDS_NATIVE_TRACE(0x412F7319u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [eax] */ bit_memory((g(R::Eax)),0,Bits::Xor,false);
 goto L412F731C;
L412F731C: FC_BOUNDS_NATIVE_TRACE(0x412F731Cu,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x50], xmm0 */ xmm_store((g(R::Esi)+0x50u),0,16u,true,true);
 goto L412F7320;
L412F7320: FC_BOUNDS_NATIVE_TRACE(0x412F7320u,cpu,fp,flags); /* mov dword ptr [esi + 0xc8], 0xffffffff */ store((g(R::Esi)+0xC8u),0xFFFFFFFFu,4u,true);
 goto L412F732A;
L412F732A: FC_BOUNDS_NATIVE_TRACE(0x412F732Au,cpu,fp,flags); /* lea eax, [esi + 0xa0] */ set(R::Eax,(g(R::Esi)+0xA0u));
 goto L412F7330;
L412F7330: FC_BOUNDS_NATIVE_TRACE(0x412F7330u,cpu,fp,flags); /* lea ecx, [esi + 0x60] */ set(R::Ecx,(g(R::Esi)+0x60u));
 goto L412F7333;
L412F7333: FC_BOUNDS_NATIVE_TRACE(0x412F7333u,cpu,fp,flags); /* lea edx, [esi + 0x30] */ set(R::Edx,(g(R::Esi)+0x30u));
 goto L412F7336;
L412F7336: FC_BOUNDS_NATIVE_TRACE(0x412F7336u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L412F7337;
L412F7337: FC_BOUNDS_NATIVE_TRACE(0x412F7337u,cpu,fp,flags); /* push ecx */ cpu.push_word(g(R::Ecx));
 goto L412F7338;
L412F7338: FC_BOUNDS_NATIVE_TRACE(0x412F7338u,cpu,fp,flags); /* push edx */ cpu.push_word(g(R::Edx));
 goto L412F7339;
L412F7339: FC_BOUNDS_NATIVE_TRACE(0x412F7339u,cpu,fp,flags); /* lea eax, [esi + 0x50] */ set(R::Eax,(g(R::Esi)+0x50u));
 goto L412F733C;
L412F733C: FC_BOUNDS_NATIVE_TRACE(0x412F733Cu,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L412F733D;
L412F733D: FC_BOUNDS_NATIVE_TRACE(0x412F733Du,cpu,fp,flags); /* call 0x41bc0660 */ invoke(Algorithm::Formatter,0x412F733Du);
 goto L412F7342;
L412F7342: FC_BOUNDS_NATIVE_TRACE(0x412F7342u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x24] */ set(R::Edx,load((g(R::Esi)+0x24u),4u,true));
 goto L412F7345;
L412F7345: FC_BOUNDS_NATIVE_TRACE(0x412F7345u,cpu,fp,flags); /* add esp, 0x10 */ {const U left=g(R::Esp),right=0x10u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L412F7348;
L412F7348: FC_BOUNDS_NATIVE_TRACE(0x412F7348u,cpu,fp,flags); /* mov eax, dword ptr [0x424f4aa8] */ set(R::Eax,load((0x424F4AA8u),4u,false));
 goto L412F734D;
L412F734D: FC_BOUNDS_NATIVE_TRACE(0x412F734Du,cpu,fp,flags); /* mov eax, dword ptr [eax + edi] */ set(R::Eax,load((g(R::Eax)+g(R::Edi)),4u,false));
 goto L412F7350;
L412F7350: FC_BOUNDS_NATIVE_TRACE(0x412F7350u,cpu,fp,flags); /* mov dword ptr [esi + 0x2c], eax */ store((g(R::Esi)+0x2Cu),g(R::Eax),4u,true);
 goto L412F7353;
L412F7353: FC_BOUNDS_NATIVE_TRACE(0x412F7353u,cpu,fp,flags); /* mov eax, dword ptr [0x42518540] */ set(R::Eax,load((0x42518540u),4u,false));
 goto L412F7358;
L412F7358: FC_BOUNDS_NATIVE_TRACE(0x412F7358u,cpu,fp,flags); /* mov ecx, dword ptr fs:[0x2c] */ set(R::Ecx,c.data.tls_array_word_for_fs2c_load(0x412F7358u));
 goto L412F735F;
L412F735F: FC_BOUNDS_NATIVE_TRACE(0x412F735Fu,cpu,fp,flags); /* mov eax, dword ptr [ecx + eax*4] */ set(R::Eax,load((g(R::Ecx)+g(R::Eax)*0x4u),4u,false));
 goto L412F7362;
L412F7362: FC_BOUNDS_NATIVE_TRACE(0x412F7362u,cpu,fp,flags); /* mov eax, dword ptr [eax + 8] */ set(R::Eax,load((g(R::Eax)+0x8u),4u,false));
 goto L412F7368;
L412F7368: FC_BOUNDS_NATIVE_TRACE(0x412F7368u,cpu,fp,flags); /* cmp dword ptr [0x424f46dc], eax */ {const U left=load((0x424F46DCu),4u,false),right=g(R::Eax);compare(left,right,32);}
 goto L412F736E;
L412F736E: FC_BOUNDS_NATIVE_TRACE(0x412F736Eu,cpu,fp,flags); /* jg 0x412f7610 */ if(greater())goto L412F7610;goto L412F7374;
L412F7374: FC_BOUNDS_NATIVE_TRACE(0x412F7374u,cpu,fp,flags); /* mov eax, dword ptr [0x424f4abc] */ set(R::Eax,load((0x424F4ABCu),4u,false));
 goto L412F7379;
L412F7379: FC_BOUNDS_NATIVE_TRACE(0x412F7379u,cpu,fp,flags); /* mov ecx, dword ptr [eax + edi] */ set(R::Ecx,load((g(R::Eax)+g(R::Edi)),4u,false));
 goto L412F737C;
L412F737C: FC_BOUNDS_NATIVE_TRACE(0x412F737Cu,cpu,fp,flags); /* cmp dword ptr [edx + 0xac], ecx */ {const U left=load((g(R::Edx)+0xACu),4u,false),right=g(R::Ecx);compare(left,right,32);}
 goto L412F7382;
L412F7382: FC_BOUNDS_NATIVE_TRACE(0x412F7382u,cpu,fp,flags); /* jl 0x412f75f8 */ if(!greater_equal())goto L412F75F8;goto L412F7388;
L412F7388: FC_BOUNDS_NATIVE_TRACE(0x412F7388u,cpu,fp,flags); /* add edx, dword ptr [edx + 0xb0] */ {const U left=g(R::Edx),right=load((g(R::Edx)+0xB0u),4u,false),result=left+right;set(R::Edx,result);arithmetic(left,right,result,true,32);}
 goto L412F738E;
L412F738E: FC_BOUNDS_NATIVE_TRACE(0x412F738Eu,cpu,fp,flags); /* mov eax, dword ptr [ebp + 0xc] */ set(R::Eax,load((g(R::Ebp)+0xCu),4u,true));
 goto L412F7391;
L412F7391: FC_BOUNDS_NATIVE_TRACE(0x412F7391u,cpu,fp,flags); /* lea ecx, [ecx + ecx*2] */ set(R::Ecx,(g(R::Ecx)+g(R::Ecx)*0x2u));
 goto L412F7394;
L412F7394: FC_BOUNDS_NATIVE_TRACE(0x412F7394u,cpu,fp,flags); /* cmp dword ptr [edx + ecx*4 + 4], eax */ {const U left=load((g(R::Edx)+g(R::Ecx)*0x4u+0x4u),4u,false),right=g(R::Eax);compare(left,right,32);}
 goto L412F7398;
L412F7398: FC_BOUNDS_NATIVE_TRACE(0x412F7398u,cpu,fp,flags); /* jl 0x412f75f8 */ if(!greater_equal())goto L412F75F8;goto L412F739E;
L412F739E: FC_BOUNDS_NATIVE_TRACE(0x412F739Eu,cpu,fp,flags); /* lea edi, [edx + ecx*4] */ set(R::Edi,(g(R::Edx)+g(R::Ecx)*0x4u));
 goto L412F73A1;
L412F73A1: FC_BOUNDS_NATIVE_TRACE(0x412F73A1u,cpu,fp,flags); /* add edi, dword ptr [edx + ecx*4 + 8] */ {const U left=g(R::Edi),right=load((g(R::Edx)+g(R::Ecx)*0x4u+0x8u),4u,false),result=left+right;set(R::Edi,result);arithmetic(left,right,result,true,32);}
 goto L412F73A5;
L412F73A5: FC_BOUNDS_NATIVE_TRACE(0x412F73A5u,cpu,fp,flags); /* mov ecx, eax */ cpu.reg(R::Ecx)=cpu.reg(R::Eax);
 goto L412F73A7;
L412F73A7: FC_BOUNDS_NATIVE_TRACE(0x412F73A7u,cpu,fp,flags); /* shl ecx, 6 */ shift(R::Ecx,0x6u,false);
 goto L412F73AA;
L412F73AA: FC_BOUNDS_NATIVE_TRACE(0x412F73AAu,cpu,fp,flags); /* mov edx, ebx */ cpu.reg(R::Edx)=cpu.reg(R::Ebx);
 goto L412F73AC;
L412F73AC: FC_BOUNDS_NATIVE_TRACE(0x412F73ACu,cpu,fp,flags); /* lea ebx, [ecx + eax*4] */ set(R::Ebx,(g(R::Ecx)+g(R::Eax)*0x4u));
 goto L412F73AF;
L412F73AF: FC_BOUNDS_NATIVE_TRACE(0x412F73AFu,cpu,fp,flags); /* movss xmm0, dword ptr [edi + ebx + 0x30] */ xmm_load((g(R::Edi)+g(R::Ebx)+0x30u),0,4u,false,false);
 goto L412F73B5;
L412F73B5: FC_BOUNDS_NATIVE_TRACE(0x412F73B5u,cpu,fp,flags); /* mov dword ptr [esi + 0x28], edx */ store((g(R::Esi)+0x28u),g(R::Edx),4u,true);
 goto L412F73B8;
L412F73B8: FC_BOUNDS_NATIVE_TRACE(0x412F73B8u,cpu,fp,flags); /* movss dword ptr [edx + 0x20], xmm0 */ xmm_store((g(R::Edx)+0x20u),0,4u,false,false);
 goto L412F73BD;
L412F73BD: FC_BOUNDS_NATIVE_TRACE(0x412F73BDu,cpu,fp,flags); /* mov dword ptr [edx + 4], eax */ store((g(R::Edx)+0x4u),g(R::Eax),4u,false);
 goto L412F73C0;
L412F73C0: FC_BOUNDS_NATIVE_TRACE(0x412F73C0u,cpu,fp,flags); /* mov eax, dword ptr [edi + ebx] */ set(R::Eax,load((g(R::Edi)+g(R::Ebx)),4u,false));
 goto L412F73C3;
L412F73C3: FC_BOUNDS_NATIVE_TRACE(0x412F73C3u,cpu,fp,flags); /* lea eax, [eax + eax*2] */ set(R::Eax,(g(R::Eax)+g(R::Eax)*0x2u));
 goto L412F73C6;
L412F73C6: FC_BOUNDS_NATIVE_TRACE(0x412F73C6u,cpu,fp,flags); /* shl eax, 4 */ shift(R::Eax,0x4u,false);
 goto L412F73C9;
L412F73C9: FC_BOUNDS_NATIVE_TRACE(0x412F73C9u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x2c] */ set(R::Edx,load((g(R::Esi)+0x2Cu),4u,true));
 goto L412F73CC;
L412F73CC: FC_BOUNDS_NATIVE_TRACE(0x412F73CCu,cpu,fp,flags); /* movups xmm1, xmmword ptr [edx + eax + 0x20] */ xmm_load((g(R::Edx)+g(R::Eax)+0x20u),1,16u,false,false);
 goto L412F73D1;
L412F73D1: FC_BOUNDS_NATIVE_TRACE(0x412F73D1u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x28] */ set(R::Ecx,load((g(R::Esi)+0x28u),4u,true));
 goto L412F73D4;
L412F73D4: FC_BOUNDS_NATIVE_TRACE(0x412F73D4u,cpu,fp,flags); /* add ecx, 0x28 */ {const U left=g(R::Ecx),right=0x28u,result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L412F73D7;
L412F73D7: FC_BOUNDS_NATIVE_TRACE(0x412F73D7u,cpu,fp,flags); /* movups xmmword ptr [ecx + 0x20], xmm1 */ xmm_store((g(R::Ecx)+0x20u),1,16u,false,false);
 goto L412F73DB;
L412F73DB: FC_BOUNDS_NATIVE_TRACE(0x412F73DBu,cpu,fp,flags); /* movups xmm1, xmmword ptr [edx + eax] */ xmm_load((g(R::Edx)+g(R::Eax)),1,16u,false,false);
 goto L412F73DF;
L412F73DF: FC_BOUNDS_NATIVE_TRACE(0x412F73DFu,cpu,fp,flags); /* movups xmm2, xmmword ptr [edx + eax + 0x10] */ xmm_load((g(R::Edx)+g(R::Eax)+0x10u),2,16u,false,false);
 goto L412F73E4;
L412F73E4: FC_BOUNDS_NATIVE_TRACE(0x412F73E4u,cpu,fp,flags); /* movups xmmword ptr [ecx + 0x10], xmm2 */ xmm_store((g(R::Ecx)+0x10u),2,16u,false,false);
 goto L412F73E8;
L412F73E8: FC_BOUNDS_NATIVE_TRACE(0x412F73E8u,cpu,fp,flags); /* movups xmmword ptr [ecx], xmm1 */ xmm_store((g(R::Ecx)),1,16u,false,false);
 goto L412F73EB;
L412F73EB: FC_BOUNDS_NATIVE_TRACE(0x412F73EBu,cpu,fp,flags); /* mov ecx, ebx */ cpu.reg(R::Ecx)=cpu.reg(R::Ebx);
 goto L412F73ED;
L412F73ED: FC_BOUNDS_NATIVE_TRACE(0x412F73EDu,cpu,fp,flags); /* lea eax, [edi + ebx] */ set(R::Eax,(g(R::Edi)+g(R::Ebx)));
 goto L412F73F0;
L412F73F0: FC_BOUNDS_NATIVE_TRACE(0x412F73F0u,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x28] */ set(R::Ebx,load((g(R::Esi)+0x28u),4u,true));
 goto L412F73F3;
L412F73F3: FC_BOUNDS_NATIVE_TRACE(0x412F73F3u,cpu,fp,flags); /* movss xmm1, dword ptr [0x4205abc0] */ xmm_load((0x4205ABC0u),1,4u,false,false);
 goto L412F73FB;
L412F73FB: FC_BOUNDS_NATIVE_TRACE(0x412F73FBu,cpu,fp,flags); /* ucomiss xmm1, xmm0 */ numeric(0x412F73FBu,Op::Ucomiss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L412F73FE;
L412F73FE: FC_BOUNDS_NATIVE_TRACE(0x412F73FEu,cpu,fp,flags); /* mov dword ptr [ebx + 0x58], eax */ store((g(R::Ebx)+0x58u),g(R::Eax),4u,false);
 goto L412F7401;
L412F7401: FC_BOUNDS_NATIVE_TRACE(0x412F7401u,cpu,fp,flags); /* sete byte ptr [ebx + 0x24] */ store((g(R::Ebx)+0x24u),(equal()?1u:0u),1u,false);
 goto L412F7405;
L412F7405: FC_BOUNDS_NATIVE_TRACE(0x412F7405u,cpu,fp,flags); /* jne 0x412f746f */ if(!equal())goto L412F746F;goto L412F7407;
L412F7407: FC_BOUNDS_NATIVE_TRACE(0x412F7407u,cpu,fp,flags); /* mov dword ptr [esi + 0x24], ecx */ store((g(R::Esi)+0x24u),g(R::Ecx),4u,true);
 goto L412F740A;
L412F740A: FC_BOUNDS_NATIVE_TRACE(0x412F740Au,cpu,fp,flags); /* lea edx, [edi + ecx] */ set(R::Edx,(g(R::Edi)+g(R::Ecx)));
 goto L412F740D;
L412F740D: FC_BOUNDS_NATIVE_TRACE(0x412F740Du,cpu,fp,flags); /* add edx, 0x24 */ {const U left=g(R::Edx),right=0x24u,result=left+right;set(R::Edx,result);arithmetic(left,right,result,true,32);}
 goto L412F7410;
L412F7410: FC_BOUNDS_NATIVE_TRACE(0x412F7410u,cpu,fp,flags); /* mov dword ptr [esi + 0x2c], edx */ store((g(R::Esi)+0x2Cu),g(R::Edx),4u,true);
 goto L412F7413;
L412F7413: FC_BOUNDS_NATIVE_TRACE(0x412F7413u,cpu,fp,flags); /* lea eax, [edi + ecx + 8] */ set(R::Eax,(g(R::Edi)+g(R::Ecx)+0x8u));
 goto L412F7417;
L412F7417: FC_BOUNDS_NATIVE_TRACE(0x412F7417u,cpu,fp,flags); /* mov dword ptr [esi + 0xc8], 0xffffffff */ store((g(R::Esi)+0xC8u),0xFFFFFFFFu,4u,true);
 goto L412F7421;
L412F7421: FC_BOUNDS_NATIVE_TRACE(0x412F7421u,cpu,fp,flags); /* push edx */ cpu.push_word(g(R::Edx));
 goto L412F7422;
L412F7422: FC_BOUNDS_NATIVE_TRACE(0x412F7422u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L412F7423;
L412F7423: FC_BOUNDS_NATIVE_TRACE(0x412F7423u,cpu,fp,flags); /* mov eax, esi */ cpu.reg(R::Eax)=cpu.reg(R::Esi);
 goto L412F7425;
L412F7425: FC_BOUNDS_NATIVE_TRACE(0x412F7425u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L412F7426;
L412F7426: FC_BOUNDS_NATIVE_TRACE(0x412F7426u,cpu,fp,flags); /* call 0x41574fb0 */ invoke(Algorithm::Rotation,0x412F7426u);
 goto L412F742B;
L412F742B: FC_BOUNDS_NATIVE_TRACE(0x412F742Bu,cpu,fp,flags); /* add esp, 0xc */ {const U left=g(R::Esp),right=0xCu,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L412F742E;
L412F742E: FC_BOUNDS_NATIVE_TRACE(0x412F742Eu,cpu,fp,flags); /* movsd xmm0, qword ptr [esi] */ xmm_load((g(R::Esi)),0,8u,true,false);
 goto L412F7432;
L412F7432: FC_BOUNDS_NATIVE_TRACE(0x412F7432u,cpu,fp,flags); /* movsd qword ptr [ebx + 8], xmm0 */ xmm_store((g(R::Ebx)+0x8u),0,8u,false,false);
 goto L412F7437;
L412F7437: FC_BOUNDS_NATIVE_TRACE(0x412F7437u,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 8] */ xmm_load((g(R::Esi)+0x8u),0,4u,true,false);
 goto L412F743C;
L412F743C: FC_BOUNDS_NATIVE_TRACE(0x412F743Cu,cpu,fp,flags); /* movss dword ptr [ebx + 0x10], xmm0 */ xmm_store((g(R::Ebx)+0x10u),0,4u,false,false);
 goto L412F7441;
L412F7441: FC_BOUNDS_NATIVE_TRACE(0x412F7441u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x24] */ set(R::Eax,load((g(R::Esi)+0x24u),4u,true));
 goto L412F7444;
L412F7444: FC_BOUNDS_NATIVE_TRACE(0x412F7444u,cpu,fp,flags); /* lea eax, [edi + eax + 0x14] */ set(R::Eax,(g(R::Edi)+g(R::Eax)+0x14u));
 goto L412F7448;
L412F7448: FC_BOUNDS_NATIVE_TRACE(0x412F7448u,cpu,fp,flags); /* push dword ptr [esi + 0x2c] */ cpu.push_word(load((g(R::Esi)+0x2Cu),4u,true));
 goto L412F744B;
L412F744B: FC_BOUNDS_NATIVE_TRACE(0x412F744Bu,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L412F744C;
L412F744C: FC_BOUNDS_NATIVE_TRACE(0x412F744Cu,cpu,fp,flags); /* mov eax, esi */ cpu.reg(R::Eax)=cpu.reg(R::Esi);
 goto L412F744E;
L412F744E: FC_BOUNDS_NATIVE_TRACE(0x412F744Eu,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L412F744F;
L412F744F: FC_BOUNDS_NATIVE_TRACE(0x412F744Fu,cpu,fp,flags); /* call 0x41574fb0 */ invoke(Algorithm::Rotation,0x412F744Fu);
 goto L412F7454;
L412F7454: FC_BOUNDS_NATIVE_TRACE(0x412F7454u,cpu,fp,flags); /* add esp, 0xc */ {const U left=g(R::Esp),right=0xCu,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L412F7457;
L412F7457: FC_BOUNDS_NATIVE_TRACE(0x412F7457u,cpu,fp,flags); /* movsd xmm0, qword ptr [esi] */ xmm_load((g(R::Esi)),0,8u,true,false);
 goto L412F745B;
L412F745B: FC_BOUNDS_NATIVE_TRACE(0x412F745Bu,cpu,fp,flags); /* movsd qword ptr [ebx + 0x14], xmm0 */ xmm_store((g(R::Ebx)+0x14u),0,8u,false,false);
 goto L412F7460;
L412F7460: FC_BOUNDS_NATIVE_TRACE(0x412F7460u,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 8] */ xmm_load((g(R::Esi)+0x8u),0,4u,true,false);
 goto L412F7465;
L412F7465: FC_BOUNDS_NATIVE_TRACE(0x412F7465u,cpu,fp,flags); /* movss dword ptr [ebx + 0x1c], xmm0 */ xmm_store((g(R::Ebx)+0x1Cu),0,4u,false,false);
 goto L412F746A;
L412F746A: FC_BOUNDS_NATIVE_TRACE(0x412F746Au,cpu,fp,flags); /* jmp 0x412f75f5 */ goto L412F75F5;
L412F746F: FC_BOUNDS_NATIVE_TRACE(0x412F746Fu,cpu,fp,flags); /* movss xmm6, dword ptr [ebx + 0x28] */ xmm_load((g(R::Ebx)+0x28u),6,4u,false,false);
 goto L412F7474;
L412F7474: FC_BOUNDS_NATIVE_TRACE(0x412F7474u,cpu,fp,flags); /* movss xmm2, dword ptr [ebx + 0x2c] */ xmm_load((g(R::Ebx)+0x2Cu),2,4u,false,false);
 goto L412F7479;
L412F7479: FC_BOUNDS_NATIVE_TRACE(0x412F7479u,cpu,fp,flags); /* movss dword ptr [esi + 0x2c], xmm2 */ xmm_store((g(R::Esi)+0x2Cu),2,4u,true,false);
 goto L412F747E;
L412F747E: FC_BOUNDS_NATIVE_TRACE(0x412F747Eu,cpu,fp,flags); /* movss xmm1, dword ptr [ebx + 0x30] */ xmm_load((g(R::Ebx)+0x30u),1,4u,false,false);
 goto L412F7483;
L412F7483: FC_BOUNDS_NATIVE_TRACE(0x412F7483u,cpu,fp,flags); /* movss dword ptr [esi + 0x98], xmm1 */ xmm_store((g(R::Esi)+0x98u),1,4u,true,false);
 goto L412F748B;
L412F748B: FC_BOUNDS_NATIVE_TRACE(0x412F748Bu,cpu,fp,flags); /* mov eax, ecx */ cpu.reg(R::Eax)=cpu.reg(R::Ecx);
 goto L412F748D;
L412F748D: FC_BOUNDS_NATIVE_TRACE(0x412F748Du,cpu,fp,flags); /* movss xmm0, dword ptr [edi + ecx + 8] */ xmm_load((g(R::Edi)+g(R::Ecx)+0x8u),0,4u,false,false);
 goto L412F7493;
L412F7493: FC_BOUNDS_NATIVE_TRACE(0x412F7493u,cpu,fp,flags); /* mulss xmm0, xmm6 */ numeric(0x412F7493u,Op::Mulss,0u,6u,Kind::XmmRegister,0u,false,4u);
 goto L412F7497;
L412F7497: FC_BOUNDS_NATIVE_TRACE(0x412F7497u,cpu,fp,flags); /* movss xmm3, dword ptr [edi + ecx + 0xc] */ xmm_load((g(R::Edi)+g(R::Ecx)+0xCu),3,4u,false,false);
 goto L412F749D;
L412F749D: FC_BOUNDS_NATIVE_TRACE(0x412F749Du,cpu,fp,flags); /* mulss xmm3, xmm2 */ numeric(0x412F749Du,Op::Mulss,3u,2u,Kind::XmmRegister,0u,false,4u);
 goto L412F74A1;
L412F74A1: FC_BOUNDS_NATIVE_TRACE(0x412F74A1u,cpu,fp,flags); /* addss xmm3, xmm0 */ numeric(0x412F74A1u,Op::Addss,3u,0u,Kind::XmmRegister,0u,false,4u);
 goto L412F74A5;
L412F74A5: FC_BOUNDS_NATIVE_TRACE(0x412F74A5u,cpu,fp,flags); /* movss xmm0, dword ptr [edi + ecx + 0x10] */ xmm_load((g(R::Edi)+g(R::Ecx)+0x10u),0,4u,false,false);
 goto L412F74AB;
L412F74AB: FC_BOUNDS_NATIVE_TRACE(0x412F74ABu,cpu,fp,flags); /* mulss xmm0, xmm1 */ numeric(0x412F74ABu,Op::Mulss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L412F74AF;
L412F74AF: FC_BOUNDS_NATIVE_TRACE(0x412F74AFu,cpu,fp,flags); /* movss xmm1, dword ptr [ebx + 0x34] */ xmm_load((g(R::Ebx)+0x34u),1,4u,false,false);
 goto L412F74B4;
L412F74B4: FC_BOUNDS_NATIVE_TRACE(0x412F74B4u,cpu,fp,flags); /* movss dword ptr [esi + 0x9c], xmm1 */ xmm_store((g(R::Esi)+0x9Cu),1,4u,true,false);
 goto L412F74BC;
L412F74BC: FC_BOUNDS_NATIVE_TRACE(0x412F74BCu,cpu,fp,flags); /* addss xmm0, xmm1 */ numeric(0x412F74BCu,Op::Addss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L412F74C0;
L412F74C0: FC_BOUNDS_NATIVE_TRACE(0x412F74C0u,cpu,fp,flags); /* addss xmm0, xmm3 */ numeric(0x412F74C0u,Op::Addss,0u,3u,Kind::XmmRegister,0u,false,4u);
 goto L412F74C4;
L412F74C4: FC_BOUNDS_NATIVE_TRACE(0x412F74C4u,cpu,fp,flags); /* movss dword ptr [ebx + 8], xmm0 */ xmm_store((g(R::Ebx)+0x8u),0,4u,false,false);
 goto L412F74C9;
L412F74C9: FC_BOUNDS_NATIVE_TRACE(0x412F74C9u,cpu,fp,flags); /* movss xmm3, dword ptr [ebx + 0x38] */ xmm_load((g(R::Ebx)+0x38u),3,4u,false,false);
 goto L412F74CE;
L412F74CE: FC_BOUNDS_NATIVE_TRACE(0x412F74CEu,cpu,fp,flags); /* movss xmm1, dword ptr [ebx + 0x3c] */ xmm_load((g(R::Ebx)+0x3Cu),1,4u,false,false);
 goto L412F74D3;
L412F74D3: FC_BOUNDS_NATIVE_TRACE(0x412F74D3u,cpu,fp,flags); /* movss dword ptr [esi + 0x94], xmm1 */ xmm_store((g(R::Esi)+0x94u),1,4u,true,false);
 goto L412F74DB;
L412F74DB: FC_BOUNDS_NATIVE_TRACE(0x412F74DBu,cpu,fp,flags); /* movss xmm0, dword ptr [edi + ecx + 8] */ xmm_load((g(R::Edi)+g(R::Ecx)+0x8u),0,4u,false,false);
 goto L412F74E1;
L412F74E1: FC_BOUNDS_NATIVE_TRACE(0x412F74E1u,cpu,fp,flags); /* mulss xmm0, xmm3 */ numeric(0x412F74E1u,Op::Mulss,0u,3u,Kind::XmmRegister,0u,false,4u);
 goto L412F74E5;
L412F74E5: FC_BOUNDS_NATIVE_TRACE(0x412F74E5u,cpu,fp,flags); /* movss xmm4, dword ptr [edi + ecx + 0xc] */ xmm_load((g(R::Edi)+g(R::Ecx)+0xCu),4,4u,false,false);
 goto L412F74EB;
L412F74EB: FC_BOUNDS_NATIVE_TRACE(0x412F74EBu,cpu,fp,flags); /* mulss xmm4, xmm1 */ numeric(0x412F74EBu,Op::Mulss,4u,1u,Kind::XmmRegister,0u,false,4u);
 goto L412F74EF;
L412F74EF: FC_BOUNDS_NATIVE_TRACE(0x412F74EFu,cpu,fp,flags); /* addss xmm4, xmm0 */ numeric(0x412F74EFu,Op::Addss,4u,0u,Kind::XmmRegister,0u,false,4u);
 goto L412F74F3;
L412F74F3: FC_BOUNDS_NATIVE_TRACE(0x412F74F3u,cpu,fp,flags); /* movss xmm7, dword ptr [ebx + 0x40] */ xmm_load((g(R::Ebx)+0x40u),7,4u,false,false);
 goto L412F74F8;
L412F74F8: FC_BOUNDS_NATIVE_TRACE(0x412F74F8u,cpu,fp,flags); /* movss xmm0, dword ptr [edi + ecx + 0x10] */ xmm_load((g(R::Edi)+g(R::Ecx)+0x10u),0,4u,false,false);
 goto L412F74FE;
L412F74FE: FC_BOUNDS_NATIVE_TRACE(0x412F74FEu,cpu,fp,flags); /* mulss xmm0, xmm7 */ numeric(0x412F74FEu,Op::Mulss,0u,7u,Kind::XmmRegister,0u,false,4u);
 goto L412F7502;
L412F7502: FC_BOUNDS_NATIVE_TRACE(0x412F7502u,cpu,fp,flags); /* movss xmm1, dword ptr [ebx + 0x44] */ xmm_load((g(R::Ebx)+0x44u),1,4u,false,false);
 goto L412F7507;
L412F7507: FC_BOUNDS_NATIVE_TRACE(0x412F7507u,cpu,fp,flags); /* movss dword ptr [esi + 0x90], xmm1 */ xmm_store((g(R::Esi)+0x90u),1,4u,true,false);
 goto L412F750F;
L412F750F: FC_BOUNDS_NATIVE_TRACE(0x412F750Fu,cpu,fp,flags); /* addss xmm0, xmm1 */ numeric(0x412F750Fu,Op::Addss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L412F7513;
L412F7513: FC_BOUNDS_NATIVE_TRACE(0x412F7513u,cpu,fp,flags); /* addss xmm0, xmm4 */ numeric(0x412F7513u,Op::Addss,0u,4u,Kind::XmmRegister,0u,false,4u);
 goto L412F7517;
L412F7517: FC_BOUNDS_NATIVE_TRACE(0x412F7517u,cpu,fp,flags); /* movss dword ptr [ebx + 0xc], xmm0 */ xmm_store((g(R::Ebx)+0xCu),0,4u,false,false);
 goto L412F751C;
L412F751C: FC_BOUNDS_NATIVE_TRACE(0x412F751Cu,cpu,fp,flags); /* movss xmm5, dword ptr [ebx + 0x48] */ xmm_load((g(R::Ebx)+0x48u),5,4u,false,false);
 goto L412F7521;
L412F7521: FC_BOUNDS_NATIVE_TRACE(0x412F7521u,cpu,fp,flags); /* movss xmm0, dword ptr [edi + ecx + 8] */ xmm_load((g(R::Edi)+g(R::Ecx)+0x8u),0,4u,false,false);
 goto L412F7527;
L412F7527: FC_BOUNDS_NATIVE_TRACE(0x412F7527u,cpu,fp,flags); /* mulss xmm0, xmm5 */ numeric(0x412F7527u,Op::Mulss,0u,5u,Kind::XmmRegister,0u,false,4u);
 goto L412F752B;
L412F752B: FC_BOUNDS_NATIVE_TRACE(0x412F752Bu,cpu,fp,flags); /* movss xmm2, dword ptr [ebx + 0x4c] */ xmm_load((g(R::Ebx)+0x4Cu),2,4u,false,false);
 goto L412F7530;
L412F7530: FC_BOUNDS_NATIVE_TRACE(0x412F7530u,cpu,fp,flags); /* movss dword ptr [esi + 0x8c], xmm2 */ xmm_store((g(R::Esi)+0x8Cu),2,4u,true,false);
 goto L412F7538;
L412F7538: FC_BOUNDS_NATIVE_TRACE(0x412F7538u,cpu,fp,flags); /* movss xmm1, dword ptr [edi + ecx + 0xc] */ xmm_load((g(R::Edi)+g(R::Ecx)+0xCu),1,4u,false,false);
 goto L412F753E;
L412F753E: FC_BOUNDS_NATIVE_TRACE(0x412F753Eu,cpu,fp,flags); /* mulss xmm1, xmm2 */ numeric(0x412F753Eu,Op::Mulss,1u,2u,Kind::XmmRegister,0u,false,4u);
 goto L412F7542;
L412F7542: FC_BOUNDS_NATIVE_TRACE(0x412F7542u,cpu,fp,flags); /* addss xmm1, xmm0 */ numeric(0x412F7542u,Op::Addss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L412F7546;
L412F7546: FC_BOUNDS_NATIVE_TRACE(0x412F7546u,cpu,fp,flags); /* movss xmm4, dword ptr [ebx + 0x50] */ xmm_load((g(R::Ebx)+0x50u),4,4u,false,false);
 goto L412F754B;
L412F754B: FC_BOUNDS_NATIVE_TRACE(0x412F754Bu,cpu,fp,flags); /* movss xmm0, dword ptr [edi + ecx + 0x10] */ xmm_load((g(R::Edi)+g(R::Ecx)+0x10u),0,4u,false,false);
 goto L412F7551;
L412F7551: FC_BOUNDS_NATIVE_TRACE(0x412F7551u,cpu,fp,flags); /* mulss xmm0, xmm4 */ numeric(0x412F7551u,Op::Mulss,0u,4u,Kind::XmmRegister,0u,false,4u);
 goto L412F7555;
L412F7555: FC_BOUNDS_NATIVE_TRACE(0x412F7555u,cpu,fp,flags); /* movss xmm2, dword ptr [ebx + 0x54] */ xmm_load((g(R::Ebx)+0x54u),2,4u,false,false);
 goto L412F755A;
L412F755A: FC_BOUNDS_NATIVE_TRACE(0x412F755Au,cpu,fp,flags); /* addss xmm0, xmm2 */ numeric(0x412F755Au,Op::Addss,0u,2u,Kind::XmmRegister,0u,false,4u);
 goto L412F755E;
L412F755E: FC_BOUNDS_NATIVE_TRACE(0x412F755Eu,cpu,fp,flags); /* addss xmm0, xmm1 */ numeric(0x412F755Eu,Op::Addss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L412F7562;
L412F7562: FC_BOUNDS_NATIVE_TRACE(0x412F7562u,cpu,fp,flags); /* movss dword ptr [ebx + 0x10], xmm0 */ xmm_store((g(R::Ebx)+0x10u),0,4u,false,false);
 goto L412F7567;
L412F7567: FC_BOUNDS_NATIVE_TRACE(0x412F7567u,cpu,fp,flags); /* mulss xmm6, dword ptr [edi + ecx + 0x14] */ numeric(0x412F7567u,Op::Mulss,6u,0u,Kind::CapturedMemory,(g(R::Edi)+g(R::Ecx)+0x14u),false,4u);
 goto L412F756D;
L412F756D: FC_BOUNDS_NATIVE_TRACE(0x412F756Du,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0x2c] */ xmm_load((g(R::Esi)+0x2Cu),1,4u,true,false);
 goto L412F7572;
L412F7572: FC_BOUNDS_NATIVE_TRACE(0x412F7572u,cpu,fp,flags); /* mulss xmm1, dword ptr [edi + ecx + 0x18] */ numeric(0x412F7572u,Op::Mulss,1u,0u,Kind::CapturedMemory,(g(R::Edi)+g(R::Ecx)+0x18u),false,4u);
 goto L412F7578;
L412F7578: FC_BOUNDS_NATIVE_TRACE(0x412F7578u,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x98] */ xmm_load((g(R::Esi)+0x98u),0,4u,true,false);
 goto L412F7580;
L412F7580: FC_BOUNDS_NATIVE_TRACE(0x412F7580u,cpu,fp,flags); /* mulss xmm0, dword ptr [edi + ecx + 0x1c] */ numeric(0x412F7580u,Op::Mulss,0u,0u,Kind::CapturedMemory,(g(R::Edi)+g(R::Ecx)+0x1Cu),false,4u);
 goto L412F7586;
L412F7586: FC_BOUNDS_NATIVE_TRACE(0x412F7586u,cpu,fp,flags); /* addss xmm0, xmm1 */ numeric(0x412F7586u,Op::Addss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L412F758A;
L412F758A: FC_BOUNDS_NATIVE_TRACE(0x412F758Au,cpu,fp,flags); /* addss xmm6, dword ptr [esi + 0x9c] */ numeric(0x412F758Au,Op::Addss,6u,0u,Kind::CapturedMemory,(g(R::Esi)+0x9Cu),true,4u);
 goto L412F7592;
L412F7592: FC_BOUNDS_NATIVE_TRACE(0x412F7592u,cpu,fp,flags); /* addss xmm6, xmm0 */ numeric(0x412F7592u,Op::Addss,6u,0u,Kind::XmmRegister,0u,false,4u);
 goto L412F7596;
L412F7596: FC_BOUNDS_NATIVE_TRACE(0x412F7596u,cpu,fp,flags); /* movss dword ptr [ebx + 0x14], xmm6 */ xmm_store((g(R::Ebx)+0x14u),6,4u,false,false);
 goto L412F759B;
L412F759B: FC_BOUNDS_NATIVE_TRACE(0x412F759Bu,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x94] */ xmm_load((g(R::Esi)+0x94u),0,4u,true,false);
 goto L412F75A3;
L412F75A3: FC_BOUNDS_NATIVE_TRACE(0x412F75A3u,cpu,fp,flags); /* mulss xmm0, dword ptr [edi + ecx + 0x18] */ numeric(0x412F75A3u,Op::Mulss,0u,0u,Kind::CapturedMemory,(g(R::Edi)+g(R::Ecx)+0x18u),false,4u);
 goto L412F75A9;
L412F75A9: FC_BOUNDS_NATIVE_TRACE(0x412F75A9u,cpu,fp,flags); /* mulss xmm7, dword ptr [edi + ecx + 0x1c] */ numeric(0x412F75A9u,Op::Mulss,7u,0u,Kind::CapturedMemory,(g(R::Edi)+g(R::Ecx)+0x1Cu),false,4u);
 goto L412F75AF;
L412F75AF: FC_BOUNDS_NATIVE_TRACE(0x412F75AFu,cpu,fp,flags); /* addss xmm7, xmm0 */ numeric(0x412F75AFu,Op::Addss,7u,0u,Kind::XmmRegister,0u,false,4u);
 goto L412F75B3;
L412F75B3: FC_BOUNDS_NATIVE_TRACE(0x412F75B3u,cpu,fp,flags); /* mulss xmm3, dword ptr [edi + ecx + 0x14] */ numeric(0x412F75B3u,Op::Mulss,3u,0u,Kind::CapturedMemory,(g(R::Edi)+g(R::Ecx)+0x14u),false,4u);
 goto L412F75B9;
L412F75B9: FC_BOUNDS_NATIVE_TRACE(0x412F75B9u,cpu,fp,flags); /* addss xmm3, dword ptr [esi + 0x90] */ numeric(0x412F75B9u,Op::Addss,3u,0u,Kind::CapturedMemory,(g(R::Esi)+0x90u),true,4u);
 goto L412F75C1;
L412F75C1: FC_BOUNDS_NATIVE_TRACE(0x412F75C1u,cpu,fp,flags); /* addss xmm3, xmm7 */ numeric(0x412F75C1u,Op::Addss,3u,7u,Kind::XmmRegister,0u,false,4u);
 goto L412F75C5;
L412F75C5: FC_BOUNDS_NATIVE_TRACE(0x412F75C5u,cpu,fp,flags); /* movss dword ptr [ebx + 0x18], xmm3 */ xmm_store((g(R::Ebx)+0x18u),3,4u,false,false);
 goto L412F75CA;
L412F75CA: FC_BOUNDS_NATIVE_TRACE(0x412F75CAu,cpu,fp,flags); /* mulss xmm5, dword ptr [edi + ecx + 0x14] */ numeric(0x412F75CAu,Op::Mulss,5u,0u,Kind::CapturedMemory,(g(R::Edi)+g(R::Ecx)+0x14u),false,4u);
 goto L412F75D0;
L412F75D0: FC_BOUNDS_NATIVE_TRACE(0x412F75D0u,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x8c] */ xmm_load((g(R::Esi)+0x8Cu),0,4u,true,false);
 goto L412F75D8;
L412F75D8: FC_BOUNDS_NATIVE_TRACE(0x412F75D8u,cpu,fp,flags); /* mulss xmm0, dword ptr [edi + ecx + 0x18] */ numeric(0x412F75D8u,Op::Mulss,0u,0u,Kind::CapturedMemory,(g(R::Edi)+g(R::Ecx)+0x18u),false,4u);
 goto L412F75DE;
L412F75DE: FC_BOUNDS_NATIVE_TRACE(0x412F75DEu,cpu,fp,flags); /* mulss xmm4, dword ptr [edi + ecx + 0x1c] */ numeric(0x412F75DEu,Op::Mulss,4u,0u,Kind::CapturedMemory,(g(R::Edi)+g(R::Ecx)+0x1Cu),false,4u);
 goto L412F75E4;
L412F75E4: FC_BOUNDS_NATIVE_TRACE(0x412F75E4u,cpu,fp,flags); /* addss xmm4, xmm0 */ numeric(0x412F75E4u,Op::Addss,4u,0u,Kind::XmmRegister,0u,false,4u);
 goto L412F75E8;
L412F75E8: FC_BOUNDS_NATIVE_TRACE(0x412F75E8u,cpu,fp,flags); /* addss xmm5, xmm2 */ numeric(0x412F75E8u,Op::Addss,5u,2u,Kind::XmmRegister,0u,false,4u);
 goto L412F75EC;
L412F75EC: FC_BOUNDS_NATIVE_TRACE(0x412F75ECu,cpu,fp,flags); /* addss xmm5, xmm4 */ numeric(0x412F75ECu,Op::Addss,5u,4u,Kind::XmmRegister,0u,false,4u);
 goto L412F75F0;
L412F75F0: FC_BOUNDS_NATIVE_TRACE(0x412F75F0u,cpu,fp,flags); /* movss dword ptr [ebx + 0x1c], xmm5 */ xmm_store((g(R::Ebx)+0x1Cu),5,4u,false,false);
 goto L412F75F5;
L412F75F5: FC_BOUNDS_NATIVE_TRACE(0x412F75F5u,cpu,fp,flags); /* mov byte ptr [ebx], 1 */ store((g(R::Ebx)),0x1u,1u,false);
 goto L412F75F8;
L412F75F8: FC_BOUNDS_NATIVE_TRACE(0x412F75F8u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0xc0] */ set(R::Eax,load((g(R::Esi)+0xC0u),4u,true));
 goto L412F75FE;
L412F75FE: FC_BOUNDS_NATIVE_TRACE(0x412F75FEu,cpu,fp,flags); /* mov dword ptr fs:[0], eax */ cpu.define_exception_chain_head(g(R::Eax));
 goto L412F7604;
L412F7604: FC_BOUNDS_NATIVE_TRACE(0x412F7604u,cpu,fp,flags); /* mov eax, ebx */ cpu.reg(R::Eax)=cpu.reg(R::Ebx);
 goto L412F7606;
L412F7606: FC_BOUNDS_NATIVE_TRACE(0x412F7606u,cpu,fp,flags); /* lea esp, [ebp - 0xc] */ set(R::Esp,(g(R::Ebp)+0xFFFFFFF4u));
 goto L412F7609;
L412F7609: FC_BOUNDS_NATIVE_TRACE(0x412F7609u,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L412F760A;
L412F760A: FC_BOUNDS_NATIVE_TRACE(0x412F760Au,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
 goto L412F760B;
L412F760B: FC_BOUNDS_NATIVE_TRACE(0x412F760Bu,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());
 goto L412F760C;
L412F760C: FC_BOUNDS_NATIVE_TRACE(0x412F760Cu,cpu,fp,flags); /* pop ebp */ set(R::Ebp,cpu.pop_word());
 goto L412F760D;
L412F760D: FC_BOUNDS_NATIVE_TRACE(0x412F760Du,cpu,fp,flags); /* ret 0xc */ cpu.return_from_closed(parent.return_eip,12);return;
L412F7610: FC_BOUNDS_NATIVE_TRACE(0x412F7610u,cpu,fp,flags); /* push 0x424f46dc */ cpu.push_word(0x424F46DCu);
 goto L412F7615;
L412F7615: FC_BOUNDS_NATIVE_TRACE(0x412F7615u,cpu,fp,flags); /* mov dword ptr [esi + 0x24], edx */ store((g(R::Esi)+0x24u),g(R::Edx),4u,true);
 goto L412F7618;
L412F7618: FC_BOUNDS_NATIVE_TRACE(0x412F7618u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x412F7618u);
 goto L412F761D;
L412F761D: FC_BOUNDS_NATIVE_TRACE(0x412F761Du,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x24] */ set(R::Edx,load((g(R::Esi)+0x24u),4u,true));
 goto L412F7620;
L412F7620: FC_BOUNDS_NATIVE_TRACE(0x412F7620u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L412F7623;
L412F7623: FC_BOUNDS_NATIVE_TRACE(0x412F7623u,cpu,fp,flags); /* cmp dword ptr [0x424f46dc], -1 */ {const U left=load((0x424F46DCu),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L412F762A;
L412F762A: FC_BOUNDS_NATIVE_TRACE(0x412F762Au,cpu,fp,flags); /* jne 0x412f7374 */ if(!equal())goto L412F7374;goto L412F7630;
L412F7630: FC_BOUNDS_NATIVE_TRACE(0x412F7630u,cpu,fp,flags); /* mov dword ptr [esi + 0x28], ebx */ store((g(R::Esi)+0x28u),g(R::Ebx),4u,true);
 goto L412F7633;
L412F7633: FC_BOUNDS_NATIVE_TRACE(0x412F7633u,cpu,fp,flags); /* mov eax, dword ptr [0x424b1c50] */ set(R::Eax,load((0x424B1C50u),4u,false));
 goto L412F7638;
L412F7638: FC_BOUNDS_NATIVE_TRACE(0x412F7638u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L412F763E;
L412F763E: FC_BOUNDS_NATIVE_TRACE(0x412F763Eu,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x412F763Eu));
 goto L412F7645;
L412F7645: FC_BOUNDS_NATIVE_TRACE(0x412F7645u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*0x4u),4u,false));
 goto L412F7648;
L412F7648: FC_BOUNDS_NATIVE_TRACE(0x412F7648u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L412F764E;
L412F764E: FC_BOUNDS_NATIVE_TRACE(0x412F764Eu,cpu,fp,flags); /* jg 0x412f7793 */ if(greater())goto L412F7793;goto L412F7654;
L412F7654: FC_BOUNDS_NATIVE_TRACE(0x412F7654u,cpu,fp,flags); /* mov dword ptr [esi + 0xc8], 1 */ store((g(R::Esi)+0xC8u),0x1u,4u,true);
 goto L412F765E;
L412F765E: FC_BOUNDS_NATIVE_TRACE(0x412F765Eu,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
 goto L412F7663;
L412F7663: FC_BOUNDS_NATIVE_TRACE(0x412F7663u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L412F7665;
L412F7665: FC_BOUNDS_NATIVE_TRACE(0x412F7665u,cpu,fp,flags); /* push 0xe24c2fb9 */ cpu.push_word(0xE24C2FB9u);
 goto L412F766A;
L412F766A: FC_BOUNDS_NATIVE_TRACE(0x412F766Au,cpu,fp,flags); /* push 0xbf9a8bcf */ cpu.push_word(0xBF9A8BCFu);
 goto L412F766F;
L412F766F: FC_BOUNDS_NATIVE_TRACE(0x412F766Fu,cpu,fp,flags); /* call 0x41b89800 */ property(0x412F766Fu);
 goto L412F7674;
L412F7674: FC_BOUNDS_NATIVE_TRACE(0x412F7674u,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
 goto L412F767A;
L412F767A: FC_BOUNDS_NATIVE_TRACE(0x412F767Au,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ {const U left=g(R::Ecx),right=0xFFFEDEFEu;compare(left,right,32);}
 goto L412F7680;
L412F7680: FC_BOUNDS_NATIVE_TRACE(0x412F7680u,cpu,fp,flags); /* ja 0x412f76b2 */ if(!(above()))unsupported("bounds opaque alternative at412F7680");goto L412F76B2;
L412F76B2: FC_BOUNDS_NATIVE_TRACE(0x412F76B2u,cpu,fp,flags); /* mov dword ptr [0x424f4abc], eax */ store((0x424F4ABCu),g(R::Eax),4u,false);
 goto L412F76B7;
L412F76B7: FC_BOUNDS_NATIVE_TRACE(0x412F76B7u,cpu,fp,flags); /* push 0x424f46dc */ cpu.push_word(0x424F46DCu);
 goto L412F76BC;
L412F76BC: FC_BOUNDS_NATIVE_TRACE(0x412F76BCu,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x412F76BCu);
 goto L412F76C1;
L412F76C1: FC_BOUNDS_NATIVE_TRACE(0x412F76C1u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L412F76C4;
L412F76C4: FC_BOUNDS_NATIVE_TRACE(0x412F76C4u,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x28] */ set(R::Ebx,load((g(R::Esi)+0x28u),4u,true));
 goto L412F76C7;
L412F76C7: FC_BOUNDS_NATIVE_TRACE(0x412F76C7u,cpu,fp,flags); /* mov edi, dword ptr [ebp + 8] */ set(R::Edi,load((g(R::Ebp)+0x8u),4u,true));
 goto L412F76CA;
L412F76CA: FC_BOUNDS_NATIVE_TRACE(0x412F76CAu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x24] */ set(R::Edx,load((g(R::Esi)+0x24u),4u,true));
 goto L412F76CD;
L412F76CD: FC_BOUNDS_NATIVE_TRACE(0x412F76CDu,cpu,fp,flags); /* jmp 0x412f7374 */ goto L412F7374;
L412F76D2: FC_BOUNDS_NATIVE_TRACE(0x412F76D2u,cpu,fp,flags); /* push 0x424b1c8c */ cpu.push_word(0x424B1C8Cu);
 goto L412F76D7;
L412F76D7: FC_BOUNDS_NATIVE_TRACE(0x412F76D7u,cpu,fp,flags); /* mov dword ptr [esi + 0x24], edx */ store((g(R::Esi)+0x24u),g(R::Edx),4u,true);
 goto L412F76DA;
L412F76DA: FC_BOUNDS_NATIVE_TRACE(0x412F76DAu,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x412F76DAu);
 goto L412F76DF;
L412F76DF: FC_BOUNDS_NATIVE_TRACE(0x412F76DFu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x24] */ set(R::Edx,load((g(R::Esi)+0x24u),4u,true));
 goto L412F76E2;
L412F76E2: FC_BOUNDS_NATIVE_TRACE(0x412F76E2u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L412F76E5;
L412F76E5: FC_BOUNDS_NATIVE_TRACE(0x412F76E5u,cpu,fp,flags); /* cmp dword ptr [0x424b1c8c], -1 */ {const U left=load((0x424B1C8Cu),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L412F76EC;
L412F76EC: FC_BOUNDS_NATIVE_TRACE(0x412F76ECu,cpu,fp,flags); /* jne 0x412f7099 */ if(!equal())goto L412F7099;goto L412F76F2;
L412F76F2: FC_BOUNDS_NATIVE_TRACE(0x412F76F2u,cpu,fp,flags); /* mov dword ptr [esi + 0x28], ebx */ store((g(R::Esi)+0x28u),g(R::Ebx),4u,true);
 goto L412F76F5;
L412F76F5: FC_BOUNDS_NATIVE_TRACE(0x412F76F5u,cpu,fp,flags); /* mov eax, dword ptr [0x424b1c50] */ set(R::Eax,load((0x424B1C50u),4u,false));
 goto L412F76FA;
L412F76FA: FC_BOUNDS_NATIVE_TRACE(0x412F76FAu,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L412F7700;
L412F7700: FC_BOUNDS_NATIVE_TRACE(0x412F7700u,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x412F7700u));
 goto L412F7707;
L412F7707: FC_BOUNDS_NATIVE_TRACE(0x412F7707u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*0x4u),4u,false));
 goto L412F770A;
L412F770A: FC_BOUNDS_NATIVE_TRACE(0x412F770Au,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L412F7710;
L412F7710: FC_BOUNDS_NATIVE_TRACE(0x412F7710u,cpu,fp,flags); /* jg 0x412f77f4 */ if(greater())goto L412F77F4;goto L412F7716;
L412F7716: FC_BOUNDS_NATIVE_TRACE(0x412F7716u,cpu,fp,flags); /* mov dword ptr [esi + 0xc8], 0 */ store((g(R::Esi)+0xC8u),0x0u,4u,true);
 goto L412F7720;
L412F7720: FC_BOUNDS_NATIVE_TRACE(0x412F7720u,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
 goto L412F7725;
L412F7725: FC_BOUNDS_NATIVE_TRACE(0x412F7725u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L412F7727;
L412F7727: FC_BOUNDS_NATIVE_TRACE(0x412F7727u,cpu,fp,flags); /* push 0xea6ce0d2 */ cpu.push_word(0xEA6CE0D2u);
 goto L412F772C;
L412F772C: FC_BOUNDS_NATIVE_TRACE(0x412F772Cu,cpu,fp,flags); /* push 0xbf9a8bcf */ cpu.push_word(0xBF9A8BCFu);
 goto L412F7731;
L412F7731: FC_BOUNDS_NATIVE_TRACE(0x412F7731u,cpu,fp,flags); /* call 0x41b89800 */ property(0x412F7731u);
 goto L412F7736;
L412F7736: FC_BOUNDS_NATIVE_TRACE(0x412F7736u,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
 goto L412F773C;
L412F773C: FC_BOUNDS_NATIVE_TRACE(0x412F773Cu,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ {const U left=g(R::Ecx),right=0xFFFEDEFEu;compare(left,right,32);}
 goto L412F7742;
L412F7742: FC_BOUNDS_NATIVE_TRACE(0x412F7742u,cpu,fp,flags); /* ja 0x412f7773 */ if(!(above()))unsupported("bounds opaque alternative at412F7742");goto L412F7773;
L412F7773: FC_BOUNDS_NATIVE_TRACE(0x412F7773u,cpu,fp,flags); /* add eax, 0x1c */ {const U left=g(R::Eax),right=0x1Cu,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L412F7776;
L412F7776: FC_BOUNDS_NATIVE_TRACE(0x412F7776u,cpu,fp,flags); /* mov dword ptr [0x424f4aa8], eax */ store((0x424F4AA8u),g(R::Eax),4u,false);
 goto L412F777B;
L412F777B: FC_BOUNDS_NATIVE_TRACE(0x412F777Bu,cpu,fp,flags); /* push 0x424b1c8c */ cpu.push_word(0x424B1C8Cu);
 goto L412F7780;
L412F7780: FC_BOUNDS_NATIVE_TRACE(0x412F7780u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x412F7780u);
 goto L412F7785;
L412F7785: FC_BOUNDS_NATIVE_TRACE(0x412F7785u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L412F7788;
L412F7788: FC_BOUNDS_NATIVE_TRACE(0x412F7788u,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x28] */ set(R::Ebx,load((g(R::Esi)+0x28u),4u,true));
 goto L412F778B;
L412F778B: FC_BOUNDS_NATIVE_TRACE(0x412F778Bu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x24] */ set(R::Edx,load((g(R::Esi)+0x24u),4u,true));
 goto L412F778E;
L412F778E: FC_BOUNDS_NATIVE_TRACE(0x412F778Eu,cpu,fp,flags); /* jmp 0x412f7099 */ goto L412F7099;
L412F7793: FC_BOUNDS_NATIVE_TRACE(0x412F7793u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L412F7798;
L412F7798: FC_BOUNDS_NATIVE_TRACE(0x412F7798u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x412F7798u);
 goto L412F779D;
L412F779D: FC_BOUNDS_NATIVE_TRACE(0x412F779Du,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L412F77A0;
L412F77A0: FC_BOUNDS_NATIVE_TRACE(0x412F77A0u,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ {const U left=load((0x424B1C50u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L412F77A7;
L412F77A7: FC_BOUNDS_NATIVE_TRACE(0x412F77A7u,cpu,fp,flags); /* jne 0x412f7654 */ if(!equal())goto L412F7654;goto L412F77AD;
L412F77AD: FC_BOUNDS_NATIVE_TRACE(0x412F77ADu,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
 goto L412F77B7;
L412F77B7: FC_BOUNDS_NATIVE_TRACE(0x412F77B7u,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
 goto L412F77C1;
L412F77C1: FC_BOUNDS_NATIVE_TRACE(0x412F77C1u,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
 goto L412F77CB;
L412F77CB: FC_BOUNDS_NATIVE_TRACE(0x412F77CBu,cpu,fp,flags); /* push 0x412e8b30 */ cpu.push_word(0x412E8B30u);
 goto L412F77D0;
L412F77D0: FC_BOUNDS_NATIVE_TRACE(0x412F77D0u,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x412F77D0u);
 goto L412F77D5;
L412F77D5: FC_BOUNDS_NATIVE_TRACE(0x412F77D5u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L412F77D8;
L412F77D8: FC_BOUNDS_NATIVE_TRACE(0x412F77D8u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L412F77DD;
L412F77DD: FC_BOUNDS_NATIVE_TRACE(0x412F77DDu,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x412F77DDu);
 goto L412F77E2;
L412F77E2: FC_BOUNDS_NATIVE_TRACE(0x412F77E2u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L412F77E5;
L412F77E5: FC_BOUNDS_NATIVE_TRACE(0x412F77E5u,cpu,fp,flags); /* mov dword ptr [esi + 0xc8], 1 */ store((g(R::Esi)+0xC8u),0x1u,4u,true);
 goto L412F77EF;
L412F77EF: FC_BOUNDS_NATIVE_TRACE(0x412F77EFu,cpu,fp,flags); /* jmp 0x412f7654 */ goto L412F7654;
L412F77F4: FC_BOUNDS_NATIVE_TRACE(0x412F77F4u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L412F77F9;
L412F77F9: FC_BOUNDS_NATIVE_TRACE(0x412F77F9u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x412F77F9u);
 goto L412F77FE;
L412F77FE: FC_BOUNDS_NATIVE_TRACE(0x412F77FEu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L412F7801;
L412F7801: FC_BOUNDS_NATIVE_TRACE(0x412F7801u,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ {const U left=load((0x424B1C50u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L412F7808;
L412F7808: FC_BOUNDS_NATIVE_TRACE(0x412F7808u,cpu,fp,flags); /* jne 0x412f7716 */ if(!equal())goto L412F7716;goto L412F780E;
L412F780E: FC_BOUNDS_NATIVE_TRACE(0x412F780Eu,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
 goto L412F7818;
L412F7818: FC_BOUNDS_NATIVE_TRACE(0x412F7818u,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
 goto L412F7822;
L412F7822: FC_BOUNDS_NATIVE_TRACE(0x412F7822u,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
 goto L412F782C;
L412F782C: FC_BOUNDS_NATIVE_TRACE(0x412F782Cu,cpu,fp,flags); /* push 0x412e8b30 */ cpu.push_word(0x412E8B30u);
 goto L412F7831;
L412F7831: FC_BOUNDS_NATIVE_TRACE(0x412F7831u,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x412F7831u);
 goto L412F7836;
L412F7836: FC_BOUNDS_NATIVE_TRACE(0x412F7836u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L412F7839;
L412F7839: FC_BOUNDS_NATIVE_TRACE(0x412F7839u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L412F783E;
L412F783E: FC_BOUNDS_NATIVE_TRACE(0x412F783Eu,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x412F783Eu);
 goto L412F7843;
L412F7843: FC_BOUNDS_NATIVE_TRACE(0x412F7843u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L412F7846;
L412F7846: FC_BOUNDS_NATIVE_TRACE(0x412F7846u,cpu,fp,flags); /* jmp 0x412f7716 */ goto L412F7716;
 }
};
}
void query_candidate_feedback_bounds_412f6f30_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateFeedbackBoundsNativeComponents& components){BoundsSource(call,cpu,fp,flags,components).run();}
}
