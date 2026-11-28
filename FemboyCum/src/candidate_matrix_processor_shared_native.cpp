#include "fc/candidate_matrix_processor_shared_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_property_lookup_native.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#ifndef FC_MATRIX_SHARED_NATIVE_TRACE
#define FC_MATRIX_SHARED_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
enum class Algorithm {Formatter,Actor,Client,Header,Footer,Atexit,IndexError};
// Capture the four selected lanes before the single destination write. Unused
// source bytes remain lazy, including when both register operands alias.
void matrix_shuffle_lanes(CandidateNativeFpState& fp,U destination,U source,U control){
 std::array<std::uint8_t,16> result{};
 for(U lane=0;lane<4;++lane){const U selected=(control>>(lane*2))&3u;const auto bytes=fp.read_field({Field::XmmRegister,std::uint8_t(lane<2?destination:source)},selected*4,4);for(U n=0;n<4;++n)result[lane*4+n]=bytes.bytes[n];}
 fp.write_field({Field::XmmRegister,std::uint8_t(destination)},0,result);
}
class MatrixSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
 CandidateNativeConditionState& flags;CandidateMatrixProcessorSharedNativeComponents& c;U captured_actor_table{};
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U a,U n,bool stack){const auto bytes=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(bytes.size()!=n)unsupported("matrix short integer operand");U value=0;for(U i=0;i<n;++i)value|=U(bytes[i])<<(i*8);return value;}
 void store(U a,U value,U n,bool stack){std::array<std::uint8_t,4> bytes{};for(U i=0;i<n;++i)bytes[i]=static_cast<std::uint8_t>(value>>(i*8));if(stack)cpu.write_stack_bytes(a,{bytes.data(),n});else cpu.storage().write_bytes(a,{bytes.data(),n});}
 void arithmetic(U a,U b,U result,bool addition,U width=32,U borrow=0,U written=All){const U mask=width==32?0xFFFFFFFFu:((U(1)<<width)-1),sign=U(1)<<(width-1);a&=mask;b&=mask;result&=mask;const bool carry=addition?W(a)+b>mask:W(a)<W(b)+borrow;const bool overflow=addition?((~(a^b)&(a^result)&sign)!=0):(((a^b)&(a^result)&sign)!=0);const U value=(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|((result&sign)?SF:0)|((a^b^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0);flags.apply({written,value&written,0});}
 void compare(U a,U b,U width){arithmetic(a,b,a-b,false,width);}
 void logical(U value,U width=32){value&=width==32?0xFFFFFFFFu:((U(1)<<width)-1);const U sign=U(1)<<(width-1);flags.apply({All&~AF,(value==0?ZF:0)|((value&sign)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});}
 void change_one(R r,bool addition){const U left=g(r),result=addition?left+1:left-1;set(r,result);arithmetic(left,1,result,addition,32,0,All&~CF);}
 void shift_flags(U before,U result,U count,U width,bool left){const U sign=U(1)<<(width-1),carry=(before>>(left?width-count:count-1))&1u;const U overflow=left?(bool(result&sign)!=bool(carry)?OF:0):(before&sign?OF:0);flags.apply({CF|PF|ZF|SF|(count==1?OF:0),carry|(result==0?ZF:0)|((result&sign)?SF:0)|((std::popcount(result&0xFFu)%2==0)?PF:0)|(count==1?overflow:0),AF|(count==1?0:OF)});}
 void shld(U count){count&=31;if(!count)return;const U before=g(R::Edi),right=g(R::Eax),result=(before<<count)|(right>>(32-count));set(R::Edi,result);shift_flags(before,result,count,32,true);}
 void rotate(R r,U count,bool left){count&=31;if(!count)return;const U value=g(r),result=left?std::rotl(value,static_cast<int>(count)):std::rotr(value,static_cast<int>(count));set(r,result);flags.apply({CF,left?(result&1u):((result>>31)&1u),OF});}
 bool equal(){return flags.read(ZF)!=0;}bool above(){return flags.read(CF|ZF)==0;}bool below(){return flags.read(CF)!=0;}bool below_equal(){return flags.read(CF|ZF)!=0;}bool sign(){return flags.read(SF)!=0;}bool greater(){const U f=flags.read(ZF|SF|OF);return !(f&ZF)&&bool(f&SF)==bool(f&OF);}bool greater_equal(){const U f=flags.read(SF|OF);return bool(f&SF)==bool(f&OF);}bool less_equal(){const U f=flags.read(ZF|SF|OF);return bool(f&ZF)||bool(f&SF)!=bool(f&OF);}
 static Key xmm(U index){return {Field::XmmRegister,static_cast<std::uint8_t>(index)};}
 static void aligned(U address){if(address&15u)unsupported("matrix legacy packed memory requires16-byte alignment");}
 CandidateNativeFpBytes capture(U address,U count,bool stack){const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);if(bytes.size()!=count)unsupported("matrix short FP operand");CandidateNativeFpBytes out{};out.size=static_cast<std::uint8_t>(count);for(U n=0;n<count;++n)out.bytes[n]=bytes[n];return out;}
 void xmm_load(U address,U destination,U count,bool stack,bool packed){if(packed)aligned(address);const auto low=capture(address,count,stack);std::array<std::uint8_t,16> out{};for(U n=0;n<count;++n)out[n]=low.bytes[n];fp.write_field(xmm(destination),0,out);}
 void xmm_store(U address,U source,U count,bool stack,bool packed){if(packed)aligned(address);const auto value=fp.read_field(xmm(source),0,count);if(stack)cpu.write_stack_bytes(address,{value.bytes.data(),count});else cpu.storage().write_bytes(address,{value.bytes.data(),count});}
 enum class Bits {And,AndNot,Or,Xor};
 void bit_register(U destination,U source,Bits op){if(op==Bits::Xor&&destination==source){std::array<std::uint8_t,16> zero{};fp.write_field(xmm(destination),0,zero);return;}const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);bit_write(destination,left,right,op);}
 void bit_write(U destination,const CandidateNativeFpBytes& left,const CandidateNativeFpBytes& right,Bits op){std::array<std::uint8_t,16> result{};for(U n=0;n<16;++n){const auto a=left.bytes[n],b=right.bytes[n];result[n]=op==Bits::And?std::uint8_t(a&b):op==Bits::AndNot?std::uint8_t(std::uint8_t(~a)&b):op==Bits::Or?std::uint8_t(a|b):std::uint8_t(a^b);}fp.write_field(xmm(destination),0,result);}
 void bit_memory(U address,U destination,Bits op,bool stack){aligned(address);const auto right=capture(address,16,stack),left=fp.read_field(xmm(destination),0,16);bit_write(destination,left,right,op);}
 void shuffle(U destination,U source,U control){matrix_shuffle_lanes(fp,destination,source,control);}
 void numeric(U site,Op opcode,U destination,U source,Kind kind,U token=0,bool stack=false,U width=4){
  CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;request.xmm_destination=static_cast<std::uint8_t>(destination);request.xmm_source=static_cast<std::uint8_t>(source);request.operand_kind=kind;
  if(kind==Kind::CapturedMemory){if(width==16)aligned(token);request.captured_operand=capture(token,width,stack);request.origin.memory_token=token;}
  auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();fp.commit_instruction(prepared,flags);
  if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("matrix FP exception delivered; native OS continuation unavailable");
 }
 void unpack_low_memory(U to,U a,bool stack){aligned(a);const auto left=fp.read_field(xmm(to),0,8),right=capture(a,16,stack);std::array<std::uint8_t,16> out{};for(U lane=0;lane<2;++lane)for(U n=0;n<4;++n){out[lane*8+n]=left.bytes[lane*4+n];out[lane*8+4+n]=right.bytes[lane*4+n];}fp.write_field(xmm(to),0,out);}
 void unpack_low(U destination,U source){const auto left=fp.read_field(xmm(destination),0,8),right=fp.read_field(xmm(source),0,8);std::array<std::uint8_t,16> out{};for(U lane=0;lane<2;++lane)for(U b=0;b<4;++b){out[lane*8+b]=left.bytes[lane*4+b];out[lane*8+4+b]=right.bytes[lane*4+b];}fp.write_field(xmm(destination),0,out);}
 U packed_signs(U source){const auto low=fp.read_field(xmm(source),7,1),high=fp.read_field(xmm(source),15,1);return U(low.bytes[0]>>7)|(U(high.bytes[0]>>7)<<1);}
 void invoke(Algorithm operation,U site,U table=0,U target=0){const auto child=cpu.begin_call(site,operation==Algorithm::Actor||operation==Algorithm::Client?2:5);CandidateNativeOpaqueFpCall joint(child,cpu,fp,flags);CandidateNativePrimitiveEntry entry(child,cpu);const auto& before=joint.context().entry_fp;
 switch(operation){
 case Algorithm::Formatter:c.effects.formatter_41bc0660(entry,before);break;
 case Algorithm::Actor:c.effects.actor_index_virtual28_from_target(entry,before,table,target);break;
 case Algorithm::Client:c.effects.client_adjustment_from_target(entry,before,target);break;
 case Algorithm::Header:c.crt.thread_header_41da7c6a(entry,before);break;
 case Algorithm::Footer:c.crt.thread_footer_41da7ce4(entry,before);break;
 case Algorithm::Atexit:c.effects.register_atexit_41da7e9b(entry,before);break;
 case Algorithm::IndexError:c.effects.index_error_41da8d0d(entry,before);break;
 }joint.complete();}
 void suppression(U site){const auto child=cpu.begin_call(site,5);candidate_history_suppressed_with_abi_ordinary(child,cpu,fp,flags,c.suppression);}
 void angles(U site){const auto child=cpu.begin_call(site,5);candidate_entry_angle_vectors_with_native_entry_ordinary(child,cpu,fp,flags,c.angles);}
 void property(U site){const auto child=cpu.begin_call(site,5);lookup_property_41b89800_with_abi_ordinary(child,cpu,flags);}
 void index_failure(){const auto child=cpu.begin_call(0x41B6DD31,5);(void)cpu.primitive_context(child);
 FC_MATRIX_SHARED_NATIVE_TRACE(0x41346890u,cpu,fp,flags); /* push 0x42178811 */ cpu.push_word(0x42178811);
 FC_MATRIX_SHARED_NATIVE_TRACE(0x41346895u,cpu,fp,flags); /* call 0x41da8d0d */ invoke(Algorithm::IndexError,0x41346895);
 FC_MATRIX_SHARED_NATIVE_TRACE(0x4134689Au,cpu,fp,flags); /* int3 */ unsupported("matrix index failure INT3 terminal");}
public:
 MatrixSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateMatrixProcessorSharedNativeComponents& components):parent(call),cpu(cpu),fp(fp),flags(flags),c(components){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("matrix entry ESP differs from issued CALL");}
 void run(){goto L41B6D170;
L41B6D170: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D170u,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L41B6D171;
L41B6D171: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D171u,cpu,fp,flags); /* mov ebp, esp */ cpu.reg(R::Ebp)=cpu.reg(R::Esp);
 goto L41B6D173;
L41B6D173: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D173u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L41B6D174;
L41B6D174: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D174u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L41B6D175;
L41B6D175: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D175u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L41B6D176;
L41B6D176: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D176u,cpu,fp,flags); /* and esp, 0xfffffff0 */ {const U result=(g(R::Esp))&(0xFFFFFFF0u);set(R::Esp,result);logical(result,32);}
 goto L41B6D179;
L41B6D179: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D179u,cpu,fp,flags); /* sub esp, 0x140 */ {const U left=g(R::Esp),right=0x140u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L41B6D17F;
L41B6D17F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D17Fu,cpu,fp,flags); /* mov esi, esp */ cpu.reg(R::Esi)=cpu.reg(R::Esp);
 goto L41B6D181;
L41B6D181: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D181u,cpu,fp,flags); /* mov dword ptr [esi + 0x128], ebp */ store((g(R::Esi)+0x128u),g(R::Ebp),4u,true);
 goto L41B6D187;
L41B6D187: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D187u,cpu,fp,flags); /* mov ebx, ecx */ cpu.reg(R::Ebx)=cpu.reg(R::Ecx);
 goto L41B6D189;
L41B6D189: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D189u,cpu,fp,flags); /* mov dword ptr [esi + 0x12c], esp */ store((g(R::Esi)+0x12Cu),g(R::Esp),4u,true);
 goto L41B6D18F;
L41B6D18F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D18Fu,cpu,fp,flags); /* mov dword ptr [esi + 0x138], 0xffffffff */ store((g(R::Esi)+0x138u),0xFFFFFFFFu,4u,true);
 goto L41B6D199;
L41B6D199: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D199u,cpu,fp,flags); /* lea eax, [esi + 0x130] */ set(R::Eax,(g(R::Esi)+0x130u));
 goto L41B6D19F;
L41B6D19F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D19Fu,cpu,fp,flags); /* mov dword ptr [esi + 0x134], 0x41b74930 */ store((g(R::Esi)+0x134u),0x41B74930u,4u,true);
 goto L41B6D1A9;
L41B6D1A9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1A9u,cpu,fp,flags); /* mov ecx, dword ptr fs:[0] */ set(R::Ecx,cpu.exception_chain_head());
 goto L41B6D1B0;
L41B6D1B0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1B0u,cpu,fp,flags); /* mov dword ptr [esi + 0x130], ecx */ store((g(R::Esi)+0x130u),g(R::Ecx),4u,true);
 goto L41B6D1B6;
L41B6D1B6: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1B6u,cpu,fp,flags); /* mov dword ptr fs:[0], eax */ cpu.define_exception_chain_head(g(R::Eax));
 goto L41B6D1BC;
L41B6D1BC: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1BCu,cpu,fp,flags); /* call 0x41b8ad90 */ suppression(0x41B6D1BCu);
 goto L41B6D1C1;
L41B6D1C1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1C1u,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu));logical(left&right,8);}
 goto L41B6D1C3;
L41B6D1C3: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1C3u,cpu,fp,flags); /* jne 0x41b6d84e */ if(!equal())goto L41B6D84E;goto L41B6D1C9;
L41B6D1C9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1C9u,cpu,fp,flags); /* mov eax, dword ptr [0x424b03a8] */ set(R::Eax,load((0x424B03A8u),4u,false));
 goto L41B6D1CE;
L41B6D1CE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1CEu,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41B6D1D4;
L41B6D1D4: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1D4u,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B6D1D4u));
 goto L41B6D1DB;
L41B6D1DB: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1DBu,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*0x4u),4u,false));
 goto L41B6D1DE;
L41B6D1DE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1DEu,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L41B6D1E4;
L41B6D1E4: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1E4u,cpu,fp,flags); /* jg 0x41b6dc88 */ if(greater())goto L41B6DC88;goto L41B6D1EA;
L41B6D1EA: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1EAu,cpu,fp,flags); /* mov eax, dword ptr [0x424f4ae8] */ set(R::Eax,load((0x424F4AE8u),4u,false));
 goto L41B6D1EF;
L41B6D1EF: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1EFu,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L41B6D1F1;
L41B6D1F1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1F1u,cpu,fp,flags); /* jne 0x41b6d517 */ if(!equal())goto L41B6D517;goto L41B6D1F7;
L41B6D1F7: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1F7u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xbb4ee3e1 */ store((g(R::Esi)+0x4u),0xBB4EE3E1u,4u,true);
 goto L41B6D1FE;
L41B6D1FE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D1FEu,cpu,fp,flags); /* mov dword ptr [esi], 0x50faac0a */ store((g(R::Esi)),0x50FAAC0Au,4u,true);
 goto L41B6D204;
L41B6D204: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D204u,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B6D206;
L41B6D206: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D206u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 4] */ set(R::Ecx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B6D209;
L41B6D209: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D209u,cpu,fp,flags); /* mov dword ptr [esi + 0xa4], ecx */ store((g(R::Esi)+0xA4u),g(R::Ecx),4u,true);
 goto L41B6D20F;
L41B6D20F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D20Fu,cpu,fp,flags); /* mov dword ptr [esi + 0xa0], eax */ store((g(R::Esi)+0xA0u),g(R::Eax),4u,true);
 goto L41B6D215;
L41B6D215: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D215u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xa352b6ef */ store((g(R::Esi)+0x4u),0xA352B6EFu,4u,true);
 goto L41B6D21C;
L41B6D21C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D21Cu,cpu,fp,flags); /* mov dword ptr [esi], 0xc35132b9 */ store((g(R::Esi)),0xC35132B9u,4u,true);
 goto L41B6D222;
L41B6D222: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D222u,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B6D224;
L41B6D224: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D224u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 4] */ set(R::Ecx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B6D227;
L41B6D227: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D227u,cpu,fp,flags); /* mov dword ptr [esi + 0xac], ecx */ store((g(R::Esi)+0xACu),g(R::Ecx),4u,true);
 goto L41B6D22D;
L41B6D22D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D22Du,cpu,fp,flags); /* mov dword ptr [esi + 0xa8], eax */ store((g(R::Esi)+0xA8u),g(R::Eax),4u,true);
 goto L41B6D233;
L41B6D233: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D233u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0x796e6ae2 */ store((g(R::Esi)+0x4u),0x796E6AE2u,4u,true);
 goto L41B6D23A;
L41B6D23A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D23Au,cpu,fp,flags); /* mov dword ptr [esi], 0xce73ead7 */ store((g(R::Esi)),0xCE73EAD7u,4u,true);
 goto L41B6D240;
L41B6D240: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D240u,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B6D242;
L41B6D242: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D242u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 4] */ set(R::Ecx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B6D245;
L41B6D245: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D245u,cpu,fp,flags); /* mov dword ptr [esi + 0xb4], ecx */ store((g(R::Esi)+0xB4u),g(R::Ecx),4u,true);
 goto L41B6D24B;
L41B6D24B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D24Bu,cpu,fp,flags); /* mov dword ptr [esi + 0xb0], eax */ store((g(R::Esi)+0xB0u),g(R::Eax),4u,true);
 goto L41B6D251;
L41B6D251: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D251u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xf61ceb27 */ store((g(R::Esi)+0x4u),0xF61CEB27u,4u,true);
 goto L41B6D258;
L41B6D258: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D258u,cpu,fp,flags); /* mov dword ptr [esi], 0xc07ad082 */ store((g(R::Esi)),0xC07AD082u,4u,true);
 goto L41B6D25E;
L41B6D25E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D25Eu,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B6D260;
L41B6D260: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D260u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 4] */ set(R::Ecx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B6D263;
L41B6D263: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D263u,cpu,fp,flags); /* mov dword ptr [esi + 0xbc], ecx */ store((g(R::Esi)+0xBCu),g(R::Ecx),4u,true);
 goto L41B6D269;
L41B6D269: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D269u,cpu,fp,flags); /* mov dword ptr [esi + 0xb8], eax */ store((g(R::Esi)+0xB8u),g(R::Eax),4u,true);
 goto L41B6D26F;
L41B6D26F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D26Fu,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf268488 */ store((g(R::Esi)+0x4u),0xCF268488u,4u,true);
 goto L41B6D276;
L41B6D276: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D276u,cpu,fp,flags); /* mov dword ptr [esi], 0x1c92f367 */ store((g(R::Esi)),0x1C92F367u,4u,true);
 goto L41B6D27C;
L41B6D27C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D27Cu,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B6D27E;
L41B6D27E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D27Eu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 4] */ set(R::Ecx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B6D281;
L41B6D281: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D281u,cpu,fp,flags); /* mov dword ptr [esi + 4], ecx */ store((g(R::Esi)+0x4u),g(R::Ecx),4u,true);
 goto L41B6D284;
L41B6D284: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D284u,cpu,fp,flags); /* mov dword ptr [esi], eax */ store((g(R::Esi)),g(R::Eax),4u,true);
 goto L41B6D286;
L41B6D286: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D286u,cpu,fp,flags); /* mov dword ptr [esi + 0x64], 0xca35df9d */ store((g(R::Esi)+0x64u),0xCA35DF9Du,4u,true);
 goto L41B6D28D;
L41B6D28D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D28Du,cpu,fp,flags); /* mov dword ptr [esi + 0x60], 0x8c365cd0 */ store((g(R::Esi)+0x60u),0x8C365CD0u,4u,true);
 goto L41B6D294;
L41B6D294: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D294u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x60] */ set(R::Eax,load((g(R::Esi)+0x60u),4u,true));
 goto L41B6D297;
L41B6D297: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D297u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x64] */ set(R::Ecx,load((g(R::Esi)+0x64u),4u,true));
 goto L41B6D29A;
L41B6D29A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D29Au,cpu,fp,flags); /* mov dword ptr [esi + 0xc], ecx */ store((g(R::Esi)+0xCu),g(R::Ecx),4u,true);
 goto L41B6D29D;
L41B6D29D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D29Du,cpu,fp,flags); /* mov dword ptr [esi + 8], eax */ store((g(R::Esi)+0x8u),g(R::Eax),4u,true);
 goto L41B6D2A0;
L41B6D2A0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2A0u,cpu,fp,flags); /* mov dword ptr [esi + 0x64], 0x796e6ae2 */ store((g(R::Esi)+0x64u),0x796E6AE2u,4u,true);
 goto L41B6D2A7;
L41B6D2A7: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2A7u,cpu,fp,flags); /* mov dword ptr [esi + 0x60], 0xce73eab9 */ store((g(R::Esi)+0x60u),0xCE73EAB9u,4u,true);
 goto L41B6D2AE;
L41B6D2AE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2AEu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x60] */ set(R::Eax,load((g(R::Esi)+0x60u),4u,true));
 goto L41B6D2B1;
L41B6D2B1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2B1u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x64] */ set(R::Ecx,load((g(R::Esi)+0x64u),4u,true));
 goto L41B6D2B4;
L41B6D2B4: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2B4u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], ecx */ store((g(R::Esi)+0x14u),g(R::Ecx),4u,true);
 goto L41B6D2B7;
L41B6D2B7: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2B7u,cpu,fp,flags); /* mov dword ptr [esi + 0x10], eax */ store((g(R::Esi)+0x10u),g(R::Eax),4u,true);
 goto L41B6D2BA;
L41B6D2BA: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2BAu,cpu,fp,flags); /* mov dword ptr [esi + 0x64], 0xf61ceb27 */ store((g(R::Esi)+0x64u),0xF61CEB27u,4u,true);
 goto L41B6D2C1;
L41B6D2C1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2C1u,cpu,fp,flags); /* mov dword ptr [esi + 0x60], 0xc07ad082 */ store((g(R::Esi)+0x60u),0xC07AD082u,4u,true);
 goto L41B6D2C8;
L41B6D2C8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2C8u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x60] */ set(R::Eax,load((g(R::Esi)+0x60u),4u,true));
 goto L41B6D2CB;
L41B6D2CB: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2CBu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x64] */ set(R::Ecx,load((g(R::Esi)+0x64u),4u,true));
 goto L41B6D2CE;
L41B6D2CE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2CEu,cpu,fp,flags); /* mov dword ptr [esi + 0x1c], ecx */ store((g(R::Esi)+0x1Cu),g(R::Ecx),4u,true);
 goto L41B6D2D1;
L41B6D2D1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2D1u,cpu,fp,flags); /* mov dword ptr [esi + 0x18], eax */ store((g(R::Esi)+0x18u),g(R::Eax),4u,true);
 goto L41B6D2D4;
L41B6D2D4: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2D4u,cpu,fp,flags); /* mov eax, esi */ cpu.reg(R::Eax)=cpu.reg(R::Esi);
 goto L41B6D2D6;
L41B6D2D6: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2D6u,cpu,fp,flags); /* mov dword ptr [esi + 0x60], eax */ store((g(R::Esi)+0x60u),g(R::Eax),4u,true);
 goto L41B6D2D9;
L41B6D2D9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2D9u,cpu,fp,flags); /* mov dword ptr [esi + 0x64], 0 */ store((g(R::Esi)+0x64u),0x0u,4u,true);
 goto L41B6D2E0;
L41B6D2E0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2E0u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x60] */ set(R::Ecx,load((g(R::Esi)+0x60u),4u,true));
 goto L41B6D2E3;
L41B6D2E3: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2E3u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x64] */ set(R::Edx,load((g(R::Esi)+0x64u),4u,true));
 goto L41B6D2E6;
L41B6D2E6: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2E6u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0xa0] */ xmm_load((g(R::Esi)+0xA0u),0,16u,true,true);
 goto L41B6D2ED;
L41B6D2ED: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2EDu,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx] */ bit_memory((g(R::Ecx)),0,Bits::Xor,false);
 goto L41B6D2F0;
L41B6D2F0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2F0u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0xa0], xmm0 */ xmm_store((g(R::Esi)+0xA0u),0,16u,true,true);
 goto L41B6D2F7;
L41B6D2F7: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2F7u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0xb0] */ xmm_load((g(R::Esi)+0xB0u),0,16u,true,true);
 goto L41B6D2FE;
L41B6D2FE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D2FEu,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx + 0x10] */ bit_memory((g(R::Ecx)+0x10u),0,Bits::Xor,false);
 goto L41B6D302;
L41B6D302: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D302u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0xb0], xmm0 */ xmm_store((g(R::Esi)+0xB0u),0,16u,true,true);
 goto L41B6D309;
L41B6D309: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D309u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0x8e43f7e9 */ store((g(R::Esi)+0x4u),0x8E43F7E9u,4u,true);
 goto L41B6D310;
L41B6D310: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D310u,cpu,fp,flags); /* mov dword ptr [esi], 0x5ecda723 */ store((g(R::Esi)),0x5ECDA723u,4u,true);
 goto L41B6D316;
L41B6D316: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D316u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B6D318;
L41B6D318: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D318u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B6D31B;
L41B6D31B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D31Bu,cpu,fp,flags); /* mov dword ptr [esi + 0x64], edx */ store((g(R::Esi)+0x64u),g(R::Edx),4u,true);
 goto L41B6D31E;
L41B6D31E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D31Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x60], ecx */ store((g(R::Esi)+0x60u),g(R::Ecx),4u,true);
 goto L41B6D321;
L41B6D321: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D321u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xad5bb6e9 */ store((g(R::Esi)+0x4u),0xAD5BB6E9u,4u,true);
 goto L41B6D328;
L41B6D328: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D328u,cpu,fp,flags); /* mov dword ptr [esi], 0xed5b35be */ store((g(R::Esi)),0xED5B35BEu,4u,true);
 goto L41B6D32E;
L41B6D32E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D32Eu,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B6D330;
L41B6D330: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D330u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B6D333;
L41B6D333: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D333u,cpu,fp,flags); /* mov dword ptr [esi + 0x6c], edx */ store((g(R::Esi)+0x6Cu),g(R::Edx),4u,true);
 goto L41B6D336;
L41B6D336: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D336u,cpu,fp,flags); /* mov dword ptr [esi + 0x68], ecx */ store((g(R::Esi)+0x68u),g(R::Ecx),4u,true);
 goto L41B6D339;
L41B6D339: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D339u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0x796e6ae2 */ store((g(R::Esi)+0x4u),0x796E6AE2u,4u,true);
 goto L41B6D340;
L41B6D340: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D340u,cpu,fp,flags); /* mov dword ptr [esi], 0xce73eab9 */ store((g(R::Esi)),0xCE73EAB9u,4u,true);
 goto L41B6D346;
L41B6D346: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D346u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B6D348;
L41B6D348: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D348u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B6D34B;
L41B6D34B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D34Bu,cpu,fp,flags); /* mov dword ptr [esi + 0x74], edx */ store((g(R::Esi)+0x74u),g(R::Edx),4u,true);
 goto L41B6D34E;
L41B6D34E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D34Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x70], ecx */ store((g(R::Esi)+0x70u),g(R::Ecx),4u,true);
 goto L41B6D351;
L41B6D351: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D351u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xf61ceb27 */ store((g(R::Esi)+0x4u),0xF61CEB27u,4u,true);
 goto L41B6D358;
L41B6D358: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D358u,cpu,fp,flags); /* mov dword ptr [esi], 0xc07ad082 */ store((g(R::Esi)),0xC07AD082u,4u,true);
 goto L41B6D35E;
L41B6D35E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D35Eu,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B6D360;
L41B6D360: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D360u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B6D363;
L41B6D363: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D363u,cpu,fp,flags); /* mov dword ptr [esi + 0x7c], edx */ store((g(R::Esi)+0x7Cu),g(R::Edx),4u,true);
 goto L41B6D366;
L41B6D366: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D366u,cpu,fp,flags); /* mov dword ptr [esi + 0x78], ecx */ store((g(R::Esi)+0x78u),g(R::Ecx),4u,true);
 goto L41B6D369;
L41B6D369: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D369u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf268488 */ store((g(R::Esi)+0x4u),0xCF268488u,4u,true);
 goto L41B6D370;
L41B6D370: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D370u,cpu,fp,flags); /* mov dword ptr [esi], 0x1c92f367 */ store((g(R::Esi)),0x1C92F367u,4u,true);
 goto L41B6D376;
L41B6D376: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D376u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B6D378;
L41B6D378: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D378u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B6D37B;
L41B6D37B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D37Bu,cpu,fp,flags); /* mov dword ptr [esi + 4], edx */ store((g(R::Esi)+0x4u),g(R::Edx),4u,true);
 goto L41B6D37E;
L41B6D37E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D37Eu,cpu,fp,flags); /* mov dword ptr [esi], ecx */ store((g(R::Esi)),g(R::Ecx),4u,true);
 goto L41B6D380;
L41B6D380: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D380u,cpu,fp,flags); /* mov dword ptr [esi + 0x34], 0xca35df9d */ store((g(R::Esi)+0x34u),0xCA35DF9Du,4u,true);
 goto L41B6D387;
L41B6D387: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D387u,cpu,fp,flags); /* mov dword ptr [esi + 0x30], 0x8c365cd0 */ store((g(R::Esi)+0x30u),0x8C365CD0u,4u,true);
 goto L41B6D38E;
L41B6D38E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D38Eu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x30] */ set(R::Ecx,load((g(R::Esi)+0x30u),4u,true));
 goto L41B6D391;
L41B6D391: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D391u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x34] */ set(R::Edx,load((g(R::Esi)+0x34u),4u,true));
 goto L41B6D394;
L41B6D394: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D394u,cpu,fp,flags); /* mov dword ptr [esi + 0xc], edx */ store((g(R::Esi)+0xCu),g(R::Edx),4u,true);
 goto L41B6D397;
L41B6D397: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D397u,cpu,fp,flags); /* mov dword ptr [esi + 8], ecx */ store((g(R::Esi)+0x8u),g(R::Ecx),4u,true);
 goto L41B6D39A;
L41B6D39A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D39Au,cpu,fp,flags); /* mov dword ptr [esi + 0x34], 0x796e6ae2 */ store((g(R::Esi)+0x34u),0x796E6AE2u,4u,true);
 goto L41B6D3A1;
L41B6D3A1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3A1u,cpu,fp,flags); /* mov dword ptr [esi + 0x30], 0xce73eab9 */ store((g(R::Esi)+0x30u),0xCE73EAB9u,4u,true);
 goto L41B6D3A8;
L41B6D3A8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3A8u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x30] */ set(R::Ecx,load((g(R::Esi)+0x30u),4u,true));
 goto L41B6D3AB;
L41B6D3AB: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3ABu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x34] */ set(R::Edx,load((g(R::Esi)+0x34u),4u,true));
 goto L41B6D3AE;
L41B6D3AE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3AEu,cpu,fp,flags); /* mov dword ptr [esi + 0x14], edx */ store((g(R::Esi)+0x14u),g(R::Edx),4u,true);
 goto L41B6D3B1;
L41B6D3B1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3B1u,cpu,fp,flags); /* mov dword ptr [esi + 0x10], ecx */ store((g(R::Esi)+0x10u),g(R::Ecx),4u,true);
 goto L41B6D3B4;
L41B6D3B4: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3B4u,cpu,fp,flags); /* mov dword ptr [esi + 0x34], 0xf61ceb27 */ store((g(R::Esi)+0x34u),0xF61CEB27u,4u,true);
 goto L41B6D3BB;
L41B6D3BB: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3BBu,cpu,fp,flags); /* mov dword ptr [esi + 0x30], 0xc07ad082 */ store((g(R::Esi)+0x30u),0xC07AD082u,4u,true);
 goto L41B6D3C2;
L41B6D3C2: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3C2u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x30] */ set(R::Ecx,load((g(R::Esi)+0x30u),4u,true));
 goto L41B6D3C5;
L41B6D3C5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3C5u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x34] */ set(R::Edx,load((g(R::Esi)+0x34u),4u,true));
 goto L41B6D3C8;
L41B6D3C8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3C8u,cpu,fp,flags); /* mov dword ptr [esi + 0x1c], edx */ store((g(R::Esi)+0x1Cu),g(R::Edx),4u,true);
 goto L41B6D3CB;
L41B6D3CB: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3CBu,cpu,fp,flags); /* mov dword ptr [esi + 0x18], ecx */ store((g(R::Esi)+0x18u),g(R::Ecx),4u,true);
 goto L41B6D3CE;
L41B6D3CE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3CEu,cpu,fp,flags); /* mov dword ptr [esi + 0x30], eax */ store((g(R::Esi)+0x30u),g(R::Eax),4u,true);
 goto L41B6D3D1;
L41B6D3D1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3D1u,cpu,fp,flags); /* mov dword ptr [esi + 0x34], 0 */ store((g(R::Esi)+0x34u),0x0u,4u,true);
 goto L41B6D3D8;
L41B6D3D8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3D8u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x30] */ set(R::Ecx,load((g(R::Esi)+0x30u),4u,true));
 goto L41B6D3DB;
L41B6D3DB: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3DBu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x34] */ set(R::Edx,load((g(R::Esi)+0x34u),4u,true));
 goto L41B6D3DE;
L41B6D3DE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3DEu,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x60] */ xmm_load((g(R::Esi)+0x60u),0,16u,true,true);
 goto L41B6D3E2;
L41B6D3E2: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3E2u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx] */ bit_memory((g(R::Ecx)),0,Bits::Xor,false);
 goto L41B6D3E5;
L41B6D3E5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3E5u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x60], xmm0 */ xmm_store((g(R::Esi)+0x60u),0,16u,true,true);
 goto L41B6D3E9;
L41B6D3E9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3E9u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x70] */ xmm_load((g(R::Esi)+0x70u),0,16u,true,true);
 goto L41B6D3ED;
L41B6D3ED: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3EDu,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx + 0x10] */ bit_memory((g(R::Ecx)+0x10u),0,Bits::Xor,false);
 goto L41B6D3F1;
L41B6D3F1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3F1u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x70], xmm0 */ xmm_store((g(R::Esi)+0x70u),0,16u,true,true);
 goto L41B6D3F5;
L41B6D3F5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3F5u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xa642f1fc */ store((g(R::Esi)+0x4u),0xA642F1FCu,4u,true);
 goto L41B6D3FC;
L41B6D3FC: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D3FCu,cpu,fp,flags); /* mov dword ptr [esi], 0x4fe2ac0a */ store((g(R::Esi)),0x4FE2AC0Au,4u,true);
 goto L41B6D402;
L41B6D402: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D402u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B6D404;
L41B6D404: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D404u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B6D407;
L41B6D407: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D407u,cpu,fp,flags); /* mov dword ptr [esi + 0x34], edx */ store((g(R::Esi)+0x34u),g(R::Edx),4u,true);
 goto L41B6D40A;
L41B6D40A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D40Au,cpu,fp,flags); /* mov dword ptr [esi + 0x30], ecx */ store((g(R::Esi)+0x30u),g(R::Ecx),4u,true);
 goto L41B6D40D;
L41B6D40D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D40Du,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xca35df9d */ store((g(R::Esi)+0x4u),0xCA35DF9Du,4u,true);
 goto L41B6D414;
L41B6D414: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D414u,cpu,fp,flags); /* mov dword ptr [esi], 0xfe5214bf */ store((g(R::Esi)),0xFE5214BFu,4u,true);
 goto L41B6D41A;
L41B6D41A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D41Au,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B6D41C;
L41B6D41C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D41Cu,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B6D41F;
L41B6D41F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D41Fu,cpu,fp,flags); /* mov dword ptr [esi + 0x3c], edx */ store((g(R::Esi)+0x3Cu),g(R::Edx),4u,true);
 goto L41B6D422;
L41B6D422: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D422u,cpu,fp,flags); /* mov dword ptr [esi + 0x38], ecx */ store((g(R::Esi)+0x38u),g(R::Ecx),4u,true);
 goto L41B6D425;
L41B6D425: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D425u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf268488 */ store((g(R::Esi)+0x4u),0xCF268488u,4u,true);
 goto L41B6D42C;
L41B6D42C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D42Cu,cpu,fp,flags); /* mov dword ptr [esi], 0x1c92f367 */ store((g(R::Esi)),0x1C92F367u,4u,true);
 goto L41B6D432;
L41B6D432: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D432u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B6D434;
L41B6D434: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D434u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B6D437;
L41B6D437: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D437u,cpu,fp,flags); /* mov dword ptr [esi + 4], edx */ store((g(R::Esi)+0x4u),g(R::Edx),4u,true);
 goto L41B6D43A;
L41B6D43A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D43Au,cpu,fp,flags); /* mov dword ptr [esi], ecx */ store((g(R::Esi)),g(R::Ecx),4u,true);
 goto L41B6D43C;
L41B6D43C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D43Cu,cpu,fp,flags); /* mov dword ptr [esi + 0x54], 0xca35df9d */ store((g(R::Esi)+0x54u),0xCA35DF9Du,4u,true);
 goto L41B6D443;
L41B6D443: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D443u,cpu,fp,flags); /* mov dword ptr [esi + 0x50], 0x8c365cd0 */ store((g(R::Esi)+0x50u),0x8C365CD0u,4u,true);
 goto L41B6D44A;
L41B6D44A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D44Au,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x50] */ set(R::Ecx,load((g(R::Esi)+0x50u),4u,true));
 goto L41B6D44D;
L41B6D44D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D44Du,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x54] */ set(R::Edx,load((g(R::Esi)+0x54u),4u,true));
 goto L41B6D450;
L41B6D450: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D450u,cpu,fp,flags); /* mov dword ptr [esi + 0xc], edx */ store((g(R::Esi)+0xCu),g(R::Edx),4u,true);
 goto L41B6D453;
L41B6D453: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D453u,cpu,fp,flags); /* mov dword ptr [esi + 8], ecx */ store((g(R::Esi)+0x8u),g(R::Ecx),4u,true);
 goto L41B6D456;
L41B6D456: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D456u,cpu,fp,flags); /* mov dword ptr [esi + 0x50], eax */ store((g(R::Esi)+0x50u),g(R::Eax),4u,true);
 goto L41B6D459;
L41B6D459: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D459u,cpu,fp,flags); /* mov dword ptr [esi + 0x54], 0 */ store((g(R::Esi)+0x54u),0x0u,4u,true);
 goto L41B6D460;
L41B6D460: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D460u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x50] */ set(R::Ecx,load((g(R::Esi)+0x50u),4u,true));
 goto L41B6D463;
L41B6D463: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D463u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x54] */ set(R::Edx,load((g(R::Esi)+0x54u),4u,true));
 goto L41B6D466;
L41B6D466: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D466u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x30] */ xmm_load((g(R::Esi)+0x30u),0,16u,true,true);
 goto L41B6D46A;
L41B6D46A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D46Au,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx] */ bit_memory((g(R::Ecx)),0,Bits::Xor,false);
 goto L41B6D46D;
L41B6D46D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D46Du,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x30], xmm0 */ xmm_store((g(R::Esi)+0x30u),0,16u,true,true);
 goto L41B6D471;
L41B6D471: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D471u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xbc03a4fb */ store((g(R::Esi)+0x4u),0xBC03A4FBu,4u,true);
 goto L41B6D478;
L41B6D478: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D478u,cpu,fp,flags); /* mov dword ptr [esi], 0x39b28042 */ store((g(R::Esi)),0x39B28042u,4u,true);
 goto L41B6D47E;
L41B6D47E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D47Eu,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B6D480;
L41B6D480: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D480u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B6D483;
L41B6D483: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D483u,cpu,fp,flags); /* mov dword ptr [esi + 0x54], edx */ store((g(R::Esi)+0x54u),g(R::Edx),4u,true);
 goto L41B6D486;
L41B6D486: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D486u,cpu,fp,flags); /* mov dword ptr [esi + 0x50], ecx */ store((g(R::Esi)+0x50u),g(R::Ecx),4u,true);
 goto L41B6D489;
L41B6D489: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D489u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xca35d5ad */ store((g(R::Esi)+0x4u),0xCA35D5ADu,4u,true);
 goto L41B6D490;
L41B6D490: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D490u,cpu,fp,flags); /* mov dword ptr [esi], 0xac4535f0 */ store((g(R::Esi)),0xAC4535F0u,4u,true);
 goto L41B6D496;
L41B6D496: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D496u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B6D498;
L41B6D498: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D498u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B6D49B;
L41B6D49B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D49Bu,cpu,fp,flags); /* mov dword ptr [esi + 0x5c], edx */ store((g(R::Esi)+0x5Cu),g(R::Edx),4u,true);
 goto L41B6D49E;
L41B6D49E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D49Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x58], ecx */ store((g(R::Esi)+0x58u),g(R::Ecx),4u,true);
 goto L41B6D4A1;
L41B6D4A1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4A1u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf268488 */ store((g(R::Esi)+0x4u),0xCF268488u,4u,true);
 goto L41B6D4A8;
L41B6D4A8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4A8u,cpu,fp,flags); /* mov dword ptr [esi], 0x1c92f367 */ store((g(R::Esi)),0x1C92F367u,4u,true);
 goto L41B6D4AE;
L41B6D4AE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4AEu,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B6D4B0;
L41B6D4B0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4B0u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B6D4B3;
L41B6D4B3: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4B3u,cpu,fp,flags); /* mov dword ptr [esi + 4], edx */ store((g(R::Esi)+0x4u),g(R::Edx),4u,true);
 goto L41B6D4B6;
L41B6D4B6: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4B6u,cpu,fp,flags); /* mov dword ptr [esi], ecx */ store((g(R::Esi)),g(R::Ecx),4u,true);
 goto L41B6D4B8;
L41B6D4B8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4B8u,cpu,fp,flags); /* mov dword ptr [esi + 0x44], 0xca35df9d */ store((g(R::Esi)+0x44u),0xCA35DF9Du,4u,true);
 goto L41B6D4BF;
L41B6D4BF: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4BFu,cpu,fp,flags); /* mov dword ptr [esi + 0x40], 0x8c365cd0 */ store((g(R::Esi)+0x40u),0x8C365CD0u,4u,true);
 goto L41B6D4C6;
L41B6D4C6: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4C6u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x40] */ set(R::Ecx,load((g(R::Esi)+0x40u),4u,true));
 goto L41B6D4C9;
L41B6D4C9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4C9u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x44] */ set(R::Edx,load((g(R::Esi)+0x44u),4u,true));
 goto L41B6D4CC;
L41B6D4CC: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4CCu,cpu,fp,flags); /* mov dword ptr [esi + 0xc], edx */ store((g(R::Esi)+0xCu),g(R::Edx),4u,true);
 goto L41B6D4CF;
L41B6D4CF: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4CFu,cpu,fp,flags); /* mov dword ptr [esi + 8], ecx */ store((g(R::Esi)+0x8u),g(R::Ecx),4u,true);
 goto L41B6D4D2;
L41B6D4D2: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4D2u,cpu,fp,flags); /* mov dword ptr [esi + 0x40], eax */ store((g(R::Esi)+0x40u),g(R::Eax),4u,true);
 goto L41B6D4D5;
L41B6D4D5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4D5u,cpu,fp,flags); /* mov dword ptr [esi + 0x44], 0 */ store((g(R::Esi)+0x44u),0x0u,4u,true);
 goto L41B6D4DC;
L41B6D4DC: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4DCu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x40] */ set(R::Eax,load((g(R::Esi)+0x40u),4u,true));
 goto L41B6D4DF;
L41B6D4DF: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4DFu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x44] */ set(R::Ecx,load((g(R::Esi)+0x44u),4u,true));
 goto L41B6D4E2;
L41B6D4E2: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4E2u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x50] */ xmm_load((g(R::Esi)+0x50u),0,16u,true,true);
 goto L41B6D4E6;
L41B6D4E6: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4E6u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [eax] */ bit_memory((g(R::Eax)),0,Bits::Xor,false);
 goto L41B6D4E9;
L41B6D4E9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4E9u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x50], xmm0 */ xmm_store((g(R::Esi)+0x50u),0,16u,true,true);
 goto L41B6D4ED;
L41B6D4ED: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4EDu,cpu,fp,flags); /* mov dword ptr [esi + 0x138], 0xffffffff */ store((g(R::Esi)+0x138u),0xFFFFFFFFu,4u,true);
 goto L41B6D4F7;
L41B6D4F7: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4F7u,cpu,fp,flags); /* lea eax, [esi + 0xa0] */ set(R::Eax,(g(R::Esi)+0xA0u));
 goto L41B6D4FD;
L41B6D4FD: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D4FDu,cpu,fp,flags); /* lea ecx, [esi + 0x60] */ set(R::Ecx,(g(R::Esi)+0x60u));
 goto L41B6D500;
L41B6D500: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D500u,cpu,fp,flags); /* lea edx, [esi + 0x30] */ set(R::Edx,(g(R::Esi)+0x30u));
 goto L41B6D503;
L41B6D503: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D503u,cpu,fp,flags); /* lea edi, [esi + 0x50] */ set(R::Edi,(g(R::Esi)+0x50u));
 goto L41B6D506;
L41B6D506: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D506u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L41B6D507;
L41B6D507: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D507u,cpu,fp,flags); /* push ecx */ cpu.push_word(g(R::Ecx));
 goto L41B6D508;
L41B6D508: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D508u,cpu,fp,flags); /* push edx */ cpu.push_word(g(R::Edx));
 goto L41B6D509;
L41B6D509: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D509u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L41B6D50A;
L41B6D50A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D50Au,cpu,fp,flags); /* call 0x41bc0660 */ invoke(Algorithm::Formatter,0x41B6D50Au);
 goto L41B6D50F;
L41B6D50F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D50Fu,cpu,fp,flags); /* add esp, 0x10 */ {const U left=g(R::Esp),right=0x10u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B6D512;
L41B6D512: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D512u,cpu,fp,flags); /* mov eax, dword ptr [0x424f4ae8] */ set(R::Eax,load((0x424F4AE8u),4u,false));
 goto L41B6D517;
L41B6D517: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D517u,cpu,fp,flags); /* mov edi, dword ptr [eax + ebx] */ set(R::Edi,load((g(R::Eax)+g(R::Ebx)),4u,false));
 goto L41B6D51A;
L41B6D51A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D51Au,cpu,fp,flags); /* test edi, edi */ {const U left=g(R::Edi),right=g(R::Edi);logical(left&right,32);}
 goto L41B6D51C;
L41B6D51C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D51Cu,cpu,fp,flags); /* je 0x41b6d84e */ if(equal())goto L41B6D84E;goto L41B6D522;
L41B6D522: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D522u,cpu,fp,flags); /* mov ecx, ebx */ cpu.reg(R::Ecx)=cpu.reg(R::Ebx);
 goto L41B6D524;
L41B6D524: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D524u,cpu,fp,flags); /* mov ebx, dword ptr [edi] */ set(R::Ebx,load((g(R::Edi)),4u,false));
 goto L41B6D526;
L41B6D526: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D526u,cpu,fp,flags); /* test ebx, ebx */ {const U left=g(R::Ebx),right=g(R::Ebx);logical(left&right,32);}
 goto L41B6D528;
L41B6D528: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D528u,cpu,fp,flags); /* je 0x41b6d84e */ if(equal())goto L41B6D84E;goto L41B6D52E;
L41B6D52E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D52Eu,cpu,fp,flags); /* mov eax, dword ptr [ecx + 8] */ set(R::Eax,load(g(R::Ecx)+8,4,false));captured_actor_table=g(R::Eax);
 goto L41B6D531;
L41B6D531: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D531u,cpu,fp,flags); /* add ecx, 8 */ {const U left=g(R::Ecx),right=0x8u,result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41B6D534;
L41B6D534: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D534u,cpu,fp,flags); /* mov eax, dword ptr [eax + 0x28] */ set(R::Eax,load((g(R::Eax)+0x28u),4u,false));
 goto L41B6D537;
L41B6D537: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D537u,cpu,fp,flags); /* mov dword ptr [esi + 0x138], 0xffffffff */ store((g(R::Esi)+0x138u),0xFFFFFFFFu,4u,true);
 goto L41B6D541;
L41B6D541: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D541u,cpu,fp,flags); /* call eax */ invoke(Algorithm::Actor,0x41B6D541u,captured_actor_table,g(R::Eax));
 goto L41B6D543;
L41B6D543: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D543u,cpu,fp,flags); /* cmp eax, 0x41 */ {const U left=g(R::Eax),right=0x41u;compare(left,right,32);}
 goto L41B6D546;
L41B6D546: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D546u,cpu,fp,flags); /* jb 0x41b6d55f */ if(!(below()))unsupported("matrix opaque alternative at 41B6D546");goto L41B6D55F;
L41B6D55F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D55Fu,cpu,fp,flags); /* lea ecx, [eax + eax*8] */ set(R::Ecx,(g(R::Eax)+g(R::Eax)*0x8u));
 goto L41B6D562;
L41B6D562: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D562u,cpu,fp,flags); /* cmp byte ptr [ecx*8 + 0x424b34c8], 0 */ {const U left=load((g(R::Ecx)*0x8u+0x424B34C8u),1u,false),right=0x0u;compare(left,right,8);}
 goto L41B6D56A;
L41B6D56A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D56Au,cpu,fp,flags); /* je 0x41b6d84e */ if(equal())goto L41B6D84E;goto L41B6D570;
L41B6D570: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D570u,cpu,fp,flags); /* mov dword ptr [esi + 0x2c], ebx */ store((g(R::Esi)+0x2Cu),g(R::Ebx),4u,true);
 goto L41B6D573;
L41B6D573: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D573u,cpu,fp,flags); /* mov ebx, dword ptr [ecx*8 + 0x424b34cc] */ set(R::Ebx,load((g(R::Ecx)*0x8u+0x424B34CCu),4u,false));
 goto L41B6D57A;
L41B6D57A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D57Au,cpu,fp,flags); /* test ebx, ebx */ {const U left=g(R::Ebx),right=g(R::Ebx);logical(left&right,32);}
 goto L41B6D57C;
L41B6D57C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D57Cu,cpu,fp,flags); /* js 0x41b6d84e */ if(sign())goto L41B6D84E;goto L41B6D582;
L41B6D582: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D582u,cpu,fp,flags); /* mov dword ptr [esi + 0x28], eax */ store((g(R::Esi)+0x28u),g(R::Eax),4u,true);
 goto L41B6D585;
L41B6D585: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D585u,cpu,fp,flags); /* mov dword ptr [esi + 0x4c], ecx */ store((g(R::Esi)+0x4Cu),g(R::Ecx),4u,true);
 goto L41B6D588;
L41B6D588: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D588u,cpu,fp,flags); /* mov edx, dword ptr [ebp + 0x10] */ set(R::Edx,load((g(R::Ebp)+0x10u),4u,true));
 goto L41B6D58B;
L41B6D58B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D58Bu,cpu,fp,flags); /* mov ecx, dword ptr [ebp + 8] */ set(R::Ecx,load((g(R::Ebp)+0x8u),4u,true));
 goto L41B6D58E;
L41B6D58E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D58Eu,cpu,fp,flags); /* movsd xmm0, qword ptr [edx + 0x14] */ xmm_load((g(R::Edx)+0x14u),0,8u,false,false);
 goto L41B6D593;
L41B6D593: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D593u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x90], xmm0 */ xmm_store((g(R::Esi)+0x90u),0,16u,true,true);
 goto L41B6D59A;
L41B6D59A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D59Au,cpu,fp,flags); /* movss xmm3, dword ptr [edx + 0x1c] */ xmm_load((g(R::Edx)+0x1Cu),3,4u,false,false);
 goto L41B6D59F;
L41B6D59F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D59Fu,cpu,fp,flags); /* movss xmm2, dword ptr [edx + 0x20] */ xmm_load((g(R::Edx)+0x20u),2,4u,false,false);
 goto L41B6D5A4;
L41B6D5A4: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5A4u,cpu,fp,flags); /* movss xmm0, dword ptr [edx + 4] */ xmm_load((g(R::Edx)+0x4u),0,4u,false,false);
 goto L41B6D5A9;
L41B6D5A9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5A9u,cpu,fp,flags); /* subss xmm0, dword ptr [edx + 0x10] */ numeric(0x41B6D5A9u,Op::Subss,0u,0u,Kind::CapturedMemory,(g(R::Edx)+0x10u),false,4u);
 goto L41B6D5AE;
L41B6D5AE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5AEu,cpu,fp,flags); /* addss xmm2, xmm3 */ numeric(0x41B6D5AEu,Op::Addss,2u,3u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D5B2;
L41B6D5B2: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5B2u,cpu,fp,flags); /* ucomiss xmm0, dword ptr [0x4205a9fc] */ numeric(0x41B6D5B2u,Op::Ucomiss,0u,0u,Kind::CapturedMemory,(0x4205A9FCu),false,4u);
 goto L41B6D5B9;
L41B6D5B9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5B9u,cpu,fp,flags); /* mov dword ptr [esi + 0xdc], edi */ store((g(R::Esi)+0xDCu),g(R::Edi),4u,true);
 goto L41B6D5BF;
L41B6D5BF: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5BFu,cpu,fp,flags); /* jae 0x41b6d5e9 */ if(!below())goto L41B6D5E9;goto L41B6D5C1;
L41B6D5C1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5C1u,cpu,fp,flags); /* mulss xmm0, dword ptr [0x4205ac84] */ numeric(0x41B6D5C1u,Op::Mulss,0u,0u,Kind::CapturedMemory,(0x4205AC84u),false,4u);
 goto L41B6D5C9;
L41B6D5C9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5C9u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L41B6D5CC;
L41B6D5CC: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5CCu,cpu,fp,flags); /* maxss xmm1, xmm0 */ numeric(0x41B6D5CCu,Op::Maxss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D5D0;
L41B6D5D0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5D0u,cpu,fp,flags); /* minss xmm1, dword ptr [0x4205a554] */ numeric(0x41B6D5D0u,Op::Minss,1u,0u,Kind::CapturedMemory,(0x4205A554u),false,4u);
 goto L41B6D5D8;
L41B6D5D8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5D8u,cpu,fp,flags); /* movss xmm0, dword ptr [edx + 0xc] */ xmm_load((g(R::Edx)+0xCu),0,4u,false,false);
 goto L41B6D5DD;
L41B6D5DD: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5DDu,cpu,fp,flags); /* subss xmm2, xmm0 */ numeric(0x41B6D5DDu,Op::Subss,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D5E1;
L41B6D5E1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5E1u,cpu,fp,flags); /* mulss xmm2, xmm1 */ numeric(0x41B6D5E1u,Op::Mulss,2u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D5E5;
L41B6D5E5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5E5u,cpu,fp,flags); /* addss xmm2, xmm0 */ numeric(0x41B6D5E5u,Op::Addss,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D5E9;
L41B6D5E9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5E9u,cpu,fp,flags); /* movss dword ptr [esi + 0x24], xmm2 */ xmm_store((g(R::Esi)+0x24u),2,4u,true,false);
 goto L41B6D5EE;
L41B6D5EE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5EEu,cpu,fp,flags); /* lea eax, [ebx + ebx*2] */ set(R::Eax,(g(R::Ebx)+g(R::Ebx)*0x2u));
 goto L41B6D5F1;
L41B6D5F1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5F1u,cpu,fp,flags); /* shl eax, 4 */ {constexpr U count=0x4u&31u;if constexpr(count!=0){const U before=g(R::Eax),result=before<<count;set(R::Eax,result);shift_flags(before,result,count,32,true);}}
 goto L41B6D5F4;
L41B6D5F4: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5F4u,cpu,fp,flags); /* movss xmm0, dword ptr [ecx + eax + 0x1c] */ xmm_load((g(R::Ecx)+g(R::Eax)+0x1Cu),0,4u,false,false);
 goto L41B6D5FA;
L41B6D5FA: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D5FAu,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x110], xmm0 */ xmm_store((g(R::Esi)+0x110u),0,16u,true,true);
 goto L41B6D601;
L41B6D601: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D601u,cpu,fp,flags); /* movss xmm0, dword ptr [ecx + eax + 0x2c] */ xmm_load((g(R::Ecx)+g(R::Eax)+0x2Cu),0,4u,false,false);
 goto L41B6D607;
L41B6D607: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D607u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0xf0], xmm0 */ xmm_store((g(R::Esi)+0xF0u),0,16u,true,true);
 goto L41B6D60E;
L41B6D60E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D60Eu,cpu,fp,flags); /* movss xmm0, dword ptr [ecx + eax + 0xc] */ xmm_load((g(R::Ecx)+g(R::Eax)+0xCu),0,4u,false,false);
 goto L41B6D614;
L41B6D614: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D614u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0xe0], xmm0 */ xmm_store((g(R::Esi)+0xE0u),0,16u,true,true);
 goto L41B6D61B;
L41B6D61B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D61Bu,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L41B6D61E;
L41B6D61E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D61Eu,cpu,fp,flags); /* movlps qword ptr [esi], xmm0 */ xmm_store((g(R::Esi)),0,8u,true,false);
 goto L41B6D621;
L41B6D621: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D621u,cpu,fp,flags); /* mov dword ptr [esi + 8], 0 */ store((g(R::Esi)+0x8u),0x0u,4u,true);
 goto L41B6D628;
L41B6D628: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D628u,cpu,fp,flags); /* movlps qword ptr [esi + 0xa0], xmm0 */ xmm_store((g(R::Esi)+0xA0u),0,8u,true,false);
 goto L41B6D62F;
L41B6D62F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D62Fu,cpu,fp,flags); /* mov dword ptr [esi + 0xa8], 0 */ store((g(R::Esi)+0xA8u),0x0u,4u,true);
 goto L41B6D639;
L41B6D639: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D639u,cpu,fp,flags); /* movlps qword ptr [esi + 0x60], xmm0 */ xmm_store((g(R::Esi)+0x60u),0,8u,true,false);
 goto L41B6D63D;
L41B6D63D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D63Du,cpu,fp,flags); /* mov dword ptr [esi + 0x68], 0 */ store((g(R::Esi)+0x68u),0x0u,4u,true);
 goto L41B6D644;
L41B6D644: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D644u,cpu,fp,flags); /* addss xmm3, dword ptr [edx + 8] */ numeric(0x41B6D644u,Op::Addss,3u,0u,Kind::CapturedMemory,(g(R::Edx)+0x8u),false,4u);
 goto L41B6D649;
L41B6D649: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D649u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x100], xmm3 */ xmm_store((g(R::Esi)+0x100u),3,16u,true,true);
 goto L41B6D650;
L41B6D650: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D650u,cpu,fp,flags); /* lea eax, [edx + 0x24] */ set(R::Eax,(g(R::Edx)+0x24u));
 goto L41B6D653;
L41B6D653: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D653u,cpu,fp,flags); /* lea ecx, [esi + 0x60] */ set(R::Ecx,(g(R::Esi)+0x60u));
 goto L41B6D656;
L41B6D656: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D656u,cpu,fp,flags); /* lea edx, [esi + 0xa0] */ set(R::Edx,(g(R::Esi)+0xA0u));
 goto L41B6D65C;
L41B6D65C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D65Cu,cpu,fp,flags); /* mov edi, esi */ cpu.reg(R::Edi)=cpu.reg(R::Esi);
 goto L41B6D65E;
L41B6D65E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D65Eu,cpu,fp,flags); /* push ecx */ cpu.push_word(g(R::Ecx));
 goto L41B6D65F;
L41B6D65F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D65Fu,cpu,fp,flags); /* push edx */ cpu.push_word(g(R::Edx));
 goto L41B6D660;
L41B6D660: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D660u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L41B6D661;
L41B6D661: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D661u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L41B6D662;
L41B6D662: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D662u,cpu,fp,flags); /* call 0x41574070 */ angles(0x41B6D662u);
 goto L41B6D667;
L41B6D667: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D667u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0xe0] */ xmm_load((g(R::Esi)+0xE0u),0,16u,true,true);
 goto L41B6D66E;
L41B6D66E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D66Eu,cpu,fp,flags); /* movaps xmm6, xmmword ptr [esi + 0xf0] */ xmm_load((g(R::Esi)+0xF0u),6,16u,true,true);
 goto L41B6D675;
L41B6D675: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D675u,cpu,fp,flags); /* add esp, 0x10 */ {const U left=g(R::Esp),right=0x10u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B6D678;
L41B6D678: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D678u,cpu,fp,flags); /* movsd xmm1, qword ptr [esi + 0xa0] */ xmm_load((g(R::Esi)+0xA0u),1,8u,true,false);
 goto L41B6D680;
L41B6D680: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D680u,cpu,fp,flags); /* movss xmm4, dword ptr [esi + 0xa8] */ xmm_load((g(R::Esi)+0xA8u),4,4u,true,false);
 goto L41B6D688;
L41B6D688: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D688u,cpu,fp,flags); /* movaps xmm7, xmmword ptr [esi + 0x110] */ xmm_load((g(R::Esi)+0x110u),7,16u,true,true);
 goto L41B6D68F;
L41B6D68F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D68Fu,cpu,fp,flags); /* movaps xmm2, xmm7 */ fp.copy_field(xmm(2),0,xmm(7),0,16);
 goto L41B6D692;
L41B6D692: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D692u,cpu,fp,flags); /* movaps xmm5, xmmword ptr [esi + 0x90] */ xmm_load((g(R::Esi)+0x90u),5,16u,true,true);
 goto L41B6D699;
L41B6D699: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D699u,cpu,fp,flags); /* movlhps xmm2, xmm5 */ fp.copy_field(xmm(2),8,xmm(5),0,8);
 goto L41B6D69C;
L41B6D69C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D69Cu,cpu,fp,flags); /* shufps xmm2, xmm5, 0xe8 */ shuffle(2,5,0xE8u);
 goto L41B6D6A0;
L41B6D6A0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6A0u,cpu,fp,flags); /* movaps xmm3, xmm1 */ fp.copy_field(xmm(3),0,xmm(1),0,16);
 goto L41B6D6A3;
L41B6D6A3: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6A3u,cpu,fp,flags); /* shufps xmm3, xmm1, 0xe1 */ shuffle(3,1,0xE1u);
 goto L41B6D6A7;
L41B6D6A7: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6A7u,cpu,fp,flags); /* mulps xmm3, xmm2 */ numeric(0x41B6D6A7u,Op::Mulps,3u,2u,Kind::XmmRegister,0u,false,16u);
 goto L41B6D6AA;
L41B6D6AA: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6AAu,cpu,fp,flags); /* movaps xmm2, xmm6 */ fp.copy_field(xmm(2),0,xmm(6),0,16);
 goto L41B6D6AD;
L41B6D6AD: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6ADu,cpu,fp,flags); /* unpcklps xmm2, xmmword ptr [esi + 0x100] */ unpack_low_memory(2,(g(R::Esi)+0x100u),true);
 goto L41B6D6B4;
L41B6D6B4: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6B4u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x100], xmm4 */ xmm_store((g(R::Esi)+0x100u),4,16u,true,true);
 goto L41B6D6BB;
L41B6D6BB: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6BBu,cpu,fp,flags); /* shufps xmm4, xmm4, 0 */ shuffle(4,4,0x0u);
 goto L41B6D6BF;
L41B6D6BF: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6BFu,cpu,fp,flags); /* mulps xmm2, xmm4 */ numeric(0x41B6D6BFu,Op::Mulps,2u,4u,Kind::XmmRegister,0u,false,16u);
 goto L41B6D6C2;
L41B6D6C2: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6C2u,cpu,fp,flags); /* movaps xmm4, xmm5 */ fp.copy_field(xmm(4),0,xmm(5),0,16);
 goto L41B6D6C5;
L41B6D6C5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6C5u,cpu,fp,flags); /* movss xmm4, xmm0 */ fp.copy_field(xmm(4),0,xmm(0),0,4);
 goto L41B6D6C9;
L41B6D6C9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6C9u,cpu,fp,flags); /* mulps xmm4, xmm1 */ numeric(0x41B6D6C9u,Op::Mulps,4u,1u,Kind::XmmRegister,0u,false,16u);
 goto L41B6D6CC;
L41B6D6CC: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6CCu,cpu,fp,flags); /* addps xmm2, xmm4 */ numeric(0x41B6D6CCu,Op::Addps,2u,4u,Kind::XmmRegister,0u,false,16u);
 goto L41B6D6CF;
L41B6D6CF: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6CFu,cpu,fp,flags); /* addps xmm2, xmm3 */ numeric(0x41B6D6CFu,Op::Addps,2u,3u,Kind::XmmRegister,0u,false,16u);
 goto L41B6D6D2;
L41B6D6D2: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6D2u,cpu,fp,flags); /* movaps xmm3, xmm2 */ fp.copy_field(xmm(3),0,xmm(2),0,16);
 goto L41B6D6D5;
L41B6D6D5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6D5u,cpu,fp,flags); /* shufps xmm3, xmm2, 0x55 */ shuffle(3,2,0x55u);
 goto L41B6D6D9;
L41B6D6D9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6D9u,cpu,fp,flags); /* subps xmm2, xmm3 */ numeric(0x41B6D6D9u,Op::Subps,2u,3u,Kind::XmmRegister,0u,false,16u);
 goto L41B6D6DC;
L41B6D6DC: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6DCu,cpu,fp,flags); /* movaps xmm3, xmmword ptr [0x4205a540] */ xmm_load((0x4205A540u),3,16u,false,true);
 goto L41B6D6E3;
L41B6D6E3: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6E3u,cpu,fp,flags); /* andps xmm3, xmm2 */ bit_register(3,2,Bits::And);
 goto L41B6D6E6;
L41B6D6E6: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6E6u,cpu,fp,flags); /* ucomiss xmm3, dword ptr [0x4205aeb0] */ numeric(0x41B6D6E6u,Op::Ucomiss,3u,0u,Kind::CapturedMemory,(0x4205AEB0u),false,4u);
 goto L41B6D6ED;
L41B6D6ED: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6EDu,cpu,fp,flags); /* movaps xmm3, xmm7 */ fp.copy_field(xmm(3),0,xmm(7),0,16);
 goto L41B6D6F0;
L41B6D6F0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6F0u,cpu,fp,flags); /* movaps xmm7, xmm0 */ fp.copy_field(xmm(7),0,xmm(0),0,16);
 goto L41B6D6F3;
L41B6D6F3: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6F3u,cpu,fp,flags); /* unpcklps xmm7, xmm3 */ unpack_low(7,3);
 goto L41B6D6F6;
L41B6D6F6: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6F6u,cpu,fp,flags); /* movaps xmm4, xmm6 */ fp.copy_field(xmm(4),0,xmm(6),0,16);
 goto L41B6D6F9;
L41B6D6F9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6F9u,cpu,fp,flags); /* movaps xmm3, xmm7 */ fp.copy_field(xmm(3),0,xmm(7),0,16);
 goto L41B6D6FC;
L41B6D6FC: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D6FCu,cpu,fp,flags); /* jbe 0x41b6d7a8 */ if(below_equal())goto L41B6D7A8;goto L41B6D702;
L41B6D702: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D702u,cpu,fp,flags); /* movaps xmm5, xmm1 */ fp.copy_field(xmm(5),0,xmm(1),0,16);
 goto L41B6D705;
L41B6D705: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D705u,cpu,fp,flags); /* movaps xmm0, xmm1 */ fp.copy_field(xmm(0),0,xmm(1),0,16);
 goto L41B6D708;
L41B6D708: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D708u,cpu,fp,flags); /* movaps xmm3, xmm5 */ fp.copy_field(xmm(3),0,xmm(5),0,16);
 goto L41B6D70B;
L41B6D70B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D70Bu,cpu,fp,flags); /* mulps xmm3, xmm5 */ numeric(0x41B6D70Bu,Op::Mulps,3u,5u,Kind::XmmRegister,0u,false,16u);
 goto L41B6D70E;
L41B6D70E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D70Eu,cpu,fp,flags); /* movaps xmm4, xmm3 */ fp.copy_field(xmm(4),0,xmm(3),0,16);
 goto L41B6D711;
L41B6D711: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D711u,cpu,fp,flags); /* shufps xmm4, xmm3, 0x55 */ shuffle(4,3,0x55u);
 goto L41B6D715;
L41B6D715: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D715u,cpu,fp,flags); /* addss xmm4, xmm3 */ numeric(0x41B6D715u,Op::Addss,4u,3u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D719;
L41B6D719: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D719u,cpu,fp,flags); /* movaps xmm1, xmmword ptr [esi + 0x100] */ xmm_load((g(R::Esi)+0x100u),1,16u,true,true);
 goto L41B6D720;
L41B6D720: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D720u,cpu,fp,flags); /* movaps xmm3, xmm1 */ fp.copy_field(xmm(3),0,xmm(1),0,16);
 goto L41B6D723;
L41B6D723: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D723u,cpu,fp,flags); /* mulss xmm3, xmm1 */ numeric(0x41B6D723u,Op::Mulss,3u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D727;
L41B6D727: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D727u,cpu,fp,flags); /* addss xmm3, xmm4 */ numeric(0x41B6D727u,Op::Addss,3u,4u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D72B;
L41B6D72B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D72Bu,cpu,fp,flags); /* sqrtss xmm3, xmm3 */ numeric(0x41B6D72Bu,Op::Sqrtss,3u,3u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D72F;
L41B6D72F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D72Fu,cpu,fp,flags); /* addss xmm3, dword ptr [0x4205a5cc] */ numeric(0x41B6D72Fu,Op::Addss,3u,0u,Kind::CapturedMemory,(0x4205A5CCu),false,4u);
 goto L41B6D737;
L41B6D737: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D737u,cpu,fp,flags); /* movss xmm4, dword ptr [0x4205aeb0] */ xmm_load((0x4205AEB0u),4,4u,false,false);
 goto L41B6D73F;
L41B6D73F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D73Fu,cpu,fp,flags); /* divss xmm4, xmm3 */ numeric(0x41B6D73Fu,Op::Divss,4u,3u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D743;
L41B6D743: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D743u,cpu,fp,flags); /* movaps xmm5, xmmword ptr [0x4205a560] */ xmm_load((0x4205A560u),5,16u,false,true);
 goto L41B6D74A;
L41B6D74A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D74Au,cpu,fp,flags); /* xorps xmm5, xmm4 */ bit_register(5,4,Bits::Xor);
 goto L41B6D74D;
L41B6D74D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D74Du,cpu,fp,flags); /* xorps xmm3, xmm3 */ bit_register(3,3,Bits::Xor);
 goto L41B6D750;
L41B6D750: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D750u,cpu,fp,flags); /* movaps xmm6, xmm2 */ fp.copy_field(xmm(6),0,xmm(2),0,16);
 goto L41B6D753;
L41B6D753: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D753u,cpu,fp,flags); /* cmpltss xmm6, xmm3 */ numeric(0x41B6D753u,Op::CmpLtSs,6u,3u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D758;
L41B6D758: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D758u,cpu,fp,flags); /* movaps xmm3, xmm6 */ fp.copy_field(xmm(3),0,xmm(6),0,16);
 goto L41B6D75B;
L41B6D75B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D75Bu,cpu,fp,flags); /* andnps xmm3, xmm4 */ bit_register(3,4,Bits::AndNot);
 goto L41B6D75E;
L41B6D75E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D75Eu,cpu,fp,flags); /* andps xmm6, xmm5 */ bit_register(6,5,Bits::And);
 goto L41B6D761;
L41B6D761: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D761u,cpu,fp,flags); /* orps xmm6, xmm3 */ bit_register(6,3,Bits::Or);
 goto L41B6D764;
L41B6D764: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D764u,cpu,fp,flags); /* movaps xmm4, xmm0 */ fp.copy_field(xmm(4),0,xmm(0),0,16);
 goto L41B6D767;
L41B6D767: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D767u,cpu,fp,flags); /* shufps xmm4, xmm0, 0x55 */ shuffle(4,0,0x55u);
 goto L41B6D76B;
L41B6D76B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D76Bu,cpu,fp,flags); /* mulss xmm4, xmm2 */ numeric(0x41B6D76Bu,Op::Mulss,4u,2u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D76F;
L41B6D76F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D76Fu,cpu,fp,flags); /* movaps xmm3, xmmword ptr [esi + 0x110] */ xmm_load((g(R::Esi)+0x110u),3,16u,true,true);
 goto L41B6D776;
L41B6D776: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D776u,cpu,fp,flags); /* subss xmm3, xmm4 */ numeric(0x41B6D776u,Op::Subss,3u,4u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D77A;
L41B6D77A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D77Au,cpu,fp,flags); /* movaps xmm5, xmm6 */ fp.copy_field(xmm(5),0,xmm(6),0,16);
 goto L41B6D77D;
L41B6D77D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D77Du,cpu,fp,flags); /* subss xmm5, xmm2 */ numeric(0x41B6D77Du,Op::Subss,5u,2u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D781;
L41B6D781: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D781u,cpu,fp,flags); /* unpcklps xmm5, xmm6 */ unpack_low(5,6);
 goto L41B6D784;
L41B6D784: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D784u,cpu,fp,flags); /* mulss xmm6, xmm1 */ numeric(0x41B6D784u,Op::Mulss,6u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D788;
L41B6D788: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D788u,cpu,fp,flags); /* mulss xmm1, xmm2 */ numeric(0x41B6D788u,Op::Mulss,1u,2u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D78C;
L41B6D78C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D78Cu,cpu,fp,flags); /* movaps xmm4, xmmword ptr [esi + 0xf0] */ xmm_load((g(R::Esi)+0xF0u),4,16u,true,true);
 goto L41B6D793;
L41B6D793: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D793u,cpu,fp,flags); /* subss xmm4, xmm1 */ numeric(0x41B6D793u,Op::Subss,4u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D797;
L41B6D797: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D797u,cpu,fp,flags); /* addss xmm4, xmm6 */ numeric(0x41B6D797u,Op::Addss,4u,6u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D79B;
L41B6D79B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D79Bu,cpu,fp,flags); /* mulps xmm5, xmm0 */ numeric(0x41B6D79Bu,Op::Mulps,5u,0u,Kind::XmmRegister,0u,false,16u);
 goto L41B6D79E;
L41B6D79E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D79Eu,cpu,fp,flags); /* movlhps xmm3, xmm7 */ fp.copy_field(xmm(3),8,xmm(7),0,8);
 goto L41B6D7A1;
L41B6D7A1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7A1u,cpu,fp,flags); /* shufps xmm3, xmm7, 0xe2 */ shuffle(3,7,0xE2u);
 goto L41B6D7A5;
L41B6D7A5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7A5u,cpu,fp,flags); /* addps xmm3, xmm5 */ numeric(0x41B6D7A5u,Op::Addps,3u,5u,Kind::XmmRegister,0u,false,16u);
 goto L41B6D7A8;
L41B6D7A8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7A8u,cpu,fp,flags); /* movss xmm5, dword ptr [esi + 0x24] */ xmm_load((g(R::Esi)+0x24u),5,4u,true,false);
 goto L41B6D7AD;
L41B6D7AD: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7ADu,cpu,fp,flags); /* addss xmm5, dword ptr [0x4206da70] */ numeric(0x41B6D7ADu,Op::Addss,5u,0u,Kind::CapturedMemory,(0x4206DA70u),false,4u);
 goto L41B6D7B5;
L41B6D7B5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7B5u,cpu,fp,flags); /* minss xmm5, xmm4 */ numeric(0x41B6D7B5u,Op::Minss,5u,4u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D7B9;
L41B6D7B9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7B9u,cpu,fp,flags); /* movaps xmm0, xmm3 */ fp.copy_field(xmm(0),0,xmm(3),0,16);
 goto L41B6D7BC;
L41B6D7BC: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7BCu,cpu,fp,flags); /* movaps xmm4, xmmword ptr [esi + 0x90] */ xmm_load((g(R::Esi)+0x90u),4,16u,true,true);
 goto L41B6D7C3;
L41B6D7C3: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7C3u,cpu,fp,flags); /* subps xmm0, xmm4 */ numeric(0x41B6D7C3u,Op::Subps,0u,4u,Kind::XmmRegister,0u,false,16u);
 goto L41B6D7C6;
L41B6D7C6: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7C6u,cpu,fp,flags); /* movaps xmm1, xmm0 */ fp.copy_field(xmm(1),0,xmm(0),0,16);
 goto L41B6D7C9;
L41B6D7C9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7C9u,cpu,fp,flags); /* mulps xmm1, xmm0 */ numeric(0x41B6D7C9u,Op::Mulps,1u,0u,Kind::XmmRegister,0u,false,16u);
 goto L41B6D7CC;
L41B6D7CC: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7CCu,cpu,fp,flags); /* movaps xmm2, xmm1 */ fp.copy_field(xmm(2),0,xmm(1),0,16);
 goto L41B6D7CF;
L41B6D7CF: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7CFu,cpu,fp,flags); /* shufps xmm2, xmm1, 0x55 */ shuffle(2,1,0x55u);
 goto L41B6D7D3;
L41B6D7D3: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7D3u,cpu,fp,flags); /* addss xmm2, xmm1 */ numeric(0x41B6D7D3u,Op::Addss,2u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D7D7;
L41B6D7D7: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7D7u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L41B6D7DA;
L41B6D7DA: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7DAu,cpu,fp,flags); /* sqrtss xmm1, xmm2 */ numeric(0x41B6D7DAu,Op::Sqrtss,1u,2u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D7DE;
L41B6D7DE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7DEu,cpu,fp,flags); /* ucomiss xmm1, dword ptr [0x4206f178] */ numeric(0x41B6D7DEu,Op::Ucomiss,1u,0u,Kind::CapturedMemory,(0x4206F178u),false,4u);
 goto L41B6D7E5;
L41B6D7E5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7E5u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x28] */ set(R::Edx,load((g(R::Esi)+0x28u),4u,true));
 goto L41B6D7E8;
L41B6D7E8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7E8u,cpu,fp,flags); /* jbe 0x41b6d810 */ if(below_equal())goto L41B6D810;goto L41B6D7EA;
L41B6D7EA: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7EAu,cpu,fp,flags); /* addss xmm1, dword ptr [0x4205a5cc] */ numeric(0x41B6D7EAu,Op::Addss,1u,0u,Kind::CapturedMemory,(0x4205A5CCu),false,4u);
 goto L41B6D7F2;
L41B6D7F2: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7F2u,cpu,fp,flags); /* movss xmm3, dword ptr [0x4205a554] */ xmm_load((0x4205A554u),3,4u,false,false);
 goto L41B6D7FA;
L41B6D7FA: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7FAu,cpu,fp,flags); /* divss xmm3, xmm1 */ numeric(0x41B6D7FAu,Op::Divss,3u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D7FE;
L41B6D7FE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D7FEu,cpu,fp,flags); /* mulss xmm3, dword ptr [0x4206f178] */ numeric(0x41B6D7FEu,Op::Mulss,3u,0u,Kind::CapturedMemory,(0x4206F178u),false,4u);
 goto L41B6D806;
L41B6D806: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D806u,cpu,fp,flags); /* shufps xmm3, xmm3, 0 */ shuffle(3,3,0x0u);
 goto L41B6D80A;
L41B6D80A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D80Au,cpu,fp,flags); /* mulps xmm3, xmm0 */ numeric(0x41B6D80Au,Op::Mulps,3u,0u,Kind::XmmRegister,0u,false,16u);
 goto L41B6D80D;
L41B6D80D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D80Du,cpu,fp,flags); /* addps xmm3, xmm4 */ numeric(0x41B6D80Du,Op::Addps,3u,4u,Kind::XmmRegister,0u,false,16u);
 goto L41B6D810;
L41B6D810: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D810u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0xf0] */ xmm_load((g(R::Esi)+0xF0u),0,16u,true,true);
 goto L41B6D817;
L41B6D817: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D817u,cpu,fp,flags); /* subps xmm7, xmm3 */ numeric(0x41B6D817u,Op::Subps,7u,3u,Kind::XmmRegister,0u,false,16u);
 goto L41B6D81A;
L41B6D81A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D81Au,cpu,fp,flags); /* movaps xmm1, xmmword ptr [0x4205a540] */ xmm_load((0x4205A540u),1,16u,false,true);
 goto L41B6D821;
L41B6D821: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D821u,cpu,fp,flags); /* movaps xmm2, xmm7 */ fp.copy_field(xmm(2),0,xmm(7),0,16);
 goto L41B6D824;
L41B6D824: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D824u,cpu,fp,flags); /* andps xmm2, xmm1 */ bit_register(2,1,Bits::And);
 goto L41B6D827;
L41B6D827: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D827u,cpu,fp,flags); /* cmpleps xmm2, xmmword ptr [0x420ef240] */ numeric(0x41B6D827u,Op::CmpLePs,2u,0u,Kind::CapturedMemory,(0x420EF240u),false,16u);
 goto L41B6D82F;
L41B6D82F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D82Fu,cpu,fp,flags); /* subss xmm0, xmm5 */ numeric(0x41B6D82Fu,Op::Subss,0u,5u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D833;
L41B6D833: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D833u,cpu,fp,flags); /* unpcklps xmm2, xmm2 */ unpack_low(2,2);
 goto L41B6D836;
L41B6D836: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D836u,cpu,fp,flags); /* movmskpd eax, xmm2 */ set(R::Eax,packed_signs(2));
 goto L41B6D83A;
L41B6D83A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D83Au,cpu,fp,flags); /* test al, 1 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=0x1u;logical(left&right,8);}
 goto L41B6D83C;
L41B6D83C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D83Cu,cpu,fp,flags); /* je 0x41b6d868 */ if(equal())goto L41B6D868;goto L41B6D83E;
L41B6D83E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D83Eu,cpu,fp,flags); /* shr al, 1 */ {constexpr U count=0x1u&31u;if constexpr(count!=0){const U before=(cpu.reg(R::Eax).read_masked(0xFFu)),result=before>>count;cpu.reg(R::Eax).write_masked(0xFFu,result);shift_flags(before,result,count,8,false);}}
 goto L41B6D840;
L41B6D840: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D840u,cpu,fp,flags); /* je 0x41b6d868 */ if(equal())goto L41B6D868;goto L41B6D842;
L41B6D842: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D842u,cpu,fp,flags); /* andps xmm1, xmm0 */ bit_register(1,0,Bits::And);
 goto L41B6D845;
L41B6D845: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D845u,cpu,fp,flags); /* ucomiss xmm1, dword ptr [0x4205aa00] */ numeric(0x41B6D845u,Op::Ucomiss,1u,0u,Kind::CapturedMemory,(0x4205AA00u),false,4u);
 goto L41B6D84C;
L41B6D84C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D84Cu,cpu,fp,flags); /* ja 0x41b6d868 */ if(above())goto L41B6D868;goto L41B6D84E;
L41B6D84E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D84Eu,cpu,fp,flags); /* xor ebx, ebx */ {const U result=0u;set(R::Ebx,result);logical(result,32);}
 goto L41B6D850;
L41B6D850: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D850u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x130] */ set(R::Eax,load((g(R::Esi)+0x130u),4u,true));
 goto L41B6D856;
L41B6D856: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D856u,cpu,fp,flags); /* mov dword ptr fs:[0], eax */ cpu.define_exception_chain_head(g(R::Eax));
 goto L41B6D85C;
L41B6D85C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D85Cu,cpu,fp,flags); /* mov eax, ebx */ cpu.reg(R::Eax)=cpu.reg(R::Ebx);
 goto L41B6D85E;
L41B6D85E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D85Eu,cpu,fp,flags); /* lea esp, [ebp - 0xc] */ set(R::Esp,(g(R::Ebp)+0xFFFFFFF4u));
 goto L41B6D861;
L41B6D861: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D861u,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L41B6D862;
L41B6D862: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D862u,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
 goto L41B6D863;
L41B6D863: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D863u,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());
 goto L41B6D864;
L41B6D864: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D864u,cpu,fp,flags); /* pop ebp */ set(R::Ebp,cpu.pop_word());
 goto L41B6D865;
L41B6D865: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D865u,cpu,fp,flags); /* ret 0xc */ cpu.return_from_closed(parent.return_eip,12);return;
L41B6D868: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D868u,cpu,fp,flags); /* movaps xmm1, xmm7 */ fp.copy_field(xmm(1),0,xmm(7),0,16);
 goto L41B6D86B;
L41B6D86B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D86Bu,cpu,fp,flags); /* mulps xmm1, xmm7 */ numeric(0x41B6D86Bu,Op::Mulps,1u,7u,Kind::XmmRegister,0u,false,16u);
 goto L41B6D86E;
L41B6D86E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D86Eu,cpu,fp,flags); /* movaps xmm2, xmm0 */ fp.copy_field(xmm(2),0,xmm(0),0,16);
 goto L41B6D871;
L41B6D871: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D871u,cpu,fp,flags); /* mulss xmm2, xmm0 */ numeric(0x41B6D871u,Op::Mulss,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D875;
L41B6D875: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D875u,cpu,fp,flags); /* movaps xmm3, xmm1 */ fp.copy_field(xmm(3),0,xmm(1),0,16);
 goto L41B6D878;
L41B6D878: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D878u,cpu,fp,flags); /* shufps xmm3, xmm1, 0x55 */ shuffle(3,1,0x55u);
 goto L41B6D87C;
L41B6D87C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D87Cu,cpu,fp,flags); /* addss xmm3, xmm1 */ numeric(0x41B6D87Cu,Op::Addss,3u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D880;
L41B6D880: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D880u,cpu,fp,flags); /* addss xmm3, xmm2 */ numeric(0x41B6D880u,Op::Addss,3u,2u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D884;
L41B6D884: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D884u,cpu,fp,flags); /* xor ebx, ebx */ {const U result=0u;set(R::Ebx,result);logical(result,32);}
 goto L41B6D886;
L41B6D886: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D886u,cpu,fp,flags); /* ucomiss xmm3, dword ptr [0x420ef250] */ numeric(0x41B6D886u,Op::Ucomiss,3u,0u,Kind::CapturedMemory,(0x420EF250u),false,4u);
 goto L41B6D88D;
L41B6D88D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D88Du,cpu,fp,flags); /* jae 0x41b6d850 */ if(!below())goto L41B6D850;goto L41B6D88F;
L41B6D88F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D88Fu,cpu,fp,flags); /* shl edx, 3 */ {constexpr U count=0x3u&31u;if constexpr(count!=0){const U before=g(R::Edx),result=before<<count;set(R::Edx,result);shift_flags(before,result,count,32,true);}}
 goto L41B6D892;
L41B6D892: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D892u,cpu,fp,flags); /* mov eax, dword ptr [edx + edx*8 + 0x424b34d4] */ set(R::Eax,load((g(R::Edx)+g(R::Edx)*0x8u+0x424B34D4u),4u,false));
 goto L41B6D899;
L41B6D899: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D899u,cpu,fp,flags); /* mov dword ptr [esi + 0x28], eax */ store((g(R::Esi)+0x28u),g(R::Eax),4u,true);
 goto L41B6D89C;
L41B6D89C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D89Cu,cpu,fp,flags); /* lea eax, [eax + eax*2] */ set(R::Eax,(g(R::Eax)+g(R::Eax)*0x2u));
 goto L41B6D89F;
L41B6D89F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D89Fu,cpu,fp,flags); /* shl eax, 4 */ {constexpr U count=0x4u&31u;if constexpr(count!=0){const U before=g(R::Eax),result=before<<count;set(R::Eax,result);shift_flags(before,result,count,32,true);}}
 goto L41B6D8A2;
L41B6D8A2: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8A2u,cpu,fp,flags); /* mov ecx, dword ptr [ebp + 8] */ set(R::Ecx,load((g(R::Ebp)+0x8u),4u,true));
 goto L41B6D8A5;
L41B6D8A5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8A5u,cpu,fp,flags); /* movss xmm1, dword ptr [ecx + eax + 0xc] */ xmm_load((g(R::Ecx)+g(R::Eax)+0xCu),1,4u,false,false);
 goto L41B6D8AB;
L41B6D8AB: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8ABu,cpu,fp,flags); /* movss xmm3, dword ptr [ecx + eax + 0x1c] */ xmm_load((g(R::Ecx)+g(R::Eax)+0x1Cu),3,4u,false,false);
 goto L41B6D8B1;
L41B6D8B1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8B1u,cpu,fp,flags); /* movss xmm2, dword ptr [ecx + eax + 0x2c] */ xmm_load((g(R::Ecx)+g(R::Eax)+0x2Cu),2,4u,false,false);
 goto L41B6D8B7;
L41B6D8B7: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8B7u,cpu,fp,flags); /* movss dword ptr [esi + 0x30], xmm1 */ xmm_store((g(R::Esi)+0x30u),1,4u,true,false);
 goto L41B6D8BC;
L41B6D8BC: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8BCu,cpu,fp,flags); /* movss dword ptr [esi + 0x34], xmm3 */ xmm_store((g(R::Esi)+0x34u),3,4u,true,false);
 goto L41B6D8C1;
L41B6D8C1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8C1u,cpu,fp,flags); /* movss dword ptr [esi + 0x38], xmm2 */ xmm_store((g(R::Esi)+0x38u),2,4u,true,false);
 goto L41B6D8C6;
L41B6D8C6: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8C6u,cpu,fp,flags); /* mov eax, dword ptr [edx + edx*8 + 0x424b34d8] */ set(R::Eax,load((g(R::Edx)+g(R::Edx)*0x8u+0x424B34D8u),4u,false));
 goto L41B6D8CD;
L41B6D8CD: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8CDu,cpu,fp,flags); /* mov dword ptr [esi + 0x24], eax */ store((g(R::Esi)+0x24u),g(R::Eax),4u,true);
 goto L41B6D8D0;
L41B6D8D0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8D0u,cpu,fp,flags); /* lea eax, [eax + eax*2] */ set(R::Eax,(g(R::Eax)+g(R::Eax)*0x2u));
 goto L41B6D8D3;
L41B6D8D3: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8D3u,cpu,fp,flags); /* shl eax, 4 */ {constexpr U count=0x4u&31u;if constexpr(count!=0){const U before=g(R::Eax),result=before<<count;set(R::Eax,result);shift_flags(before,result,count,32,true);}}
 goto L41B6D8D6;
L41B6D8D6: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8D6u,cpu,fp,flags); /* movss xmm3, dword ptr [ecx + eax + 0xc] */ xmm_load((g(R::Ecx)+g(R::Eax)+0xCu),3,4u,false,false);
 goto L41B6D8DC;
L41B6D8DC: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8DCu,cpu,fp,flags); /* movss xmm4, dword ptr [ecx + eax + 0x1c] */ xmm_load((g(R::Ecx)+g(R::Eax)+0x1Cu),4,4u,false,false);
 goto L41B6D8E2;
L41B6D8E2: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8E2u,cpu,fp,flags); /* movss xmm1, dword ptr [ecx + eax + 0x2c] */ xmm_load((g(R::Ecx)+g(R::Eax)+0x2Cu),1,4u,false,false);
 goto L41B6D8E8;
L41B6D8E8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8E8u,cpu,fp,flags); /* movss dword ptr [esi + 0x50], xmm3 */ xmm_store((g(R::Esi)+0x50u),3,4u,true,false);
 goto L41B6D8ED;
L41B6D8ED: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8EDu,cpu,fp,flags); /* movss dword ptr [esi + 0x54], xmm4 */ xmm_store((g(R::Esi)+0x54u),4,4u,true,false);
 goto L41B6D8F2;
L41B6D8F2: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8F2u,cpu,fp,flags); /* movss dword ptr [esi + 0x58], xmm1 */ xmm_store((g(R::Esi)+0x58u),1,4u,true,false);
 goto L41B6D8F7;
L41B6D8F7: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8F7u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x2c] */ set(R::Eax,load((g(R::Esi)+0x2Cu),4u,true));
 goto L41B6D8FA;
L41B6D8FA: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D8FAu,cpu,fp,flags); /* mov edi, dword ptr [eax + 0x11c] */ set(R::Edi,load((g(R::Eax)+0x11Cu),4u,false));
 goto L41B6D900;
L41B6D900: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D900u,cpu,fp,flags); /* mov dword ptr [esi + 0x90], 0 */ store((g(R::Esi)+0x90u),0x0u,4u,true);
 goto L41B6D90A;
L41B6D90A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D90Au,cpu,fp,flags); /* test edi, edi */ {const U left=g(R::Edi),right=g(R::Edi);logical(left&right,32);}
 goto L41B6D90C;
L41B6D90C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D90Cu,cpu,fp,flags); /* jle 0x41b6d96f */ if(less_equal())goto L41B6D96F;goto L41B6D90E;
L41B6D90E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D90Eu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x2c] */ set(R::Eax,load((g(R::Esi)+0x2Cu),4u,true));
 goto L41B6D911;
L41B6D911: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D911u,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0x120] */ set(R::Ecx,load((g(R::Eax)+0x120u),4u,false));
 goto L41B6D917;
L41B6D917: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D917u,cpu,fp,flags); /* add ecx, eax */ {const U left=g(R::Ecx),right=g(R::Eax),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41B6D919;
L41B6D919: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D919u,cpu,fp,flags); /* dec edi */ change_one(R::Edi,false);
 goto L41B6D91A;
L41B6D91A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D91Au,cpu,fp,flags); /* mov dword ptr [esi + 0x90], 0 */ store((g(R::Esi)+0x90u),0x0u,4u,true);
 goto L41B6D924;
L41B6D924: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D924u,cpu,fp,flags); /* xor ebx, ebx */ {const U result=0u;set(R::Ebx,result);logical(result,32);}
 goto L41B6D926;
L41B6D926: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D926u,cpu,fp,flags); /* nop word ptr cs:[eax + eax] */ /* native or exact successful-wrapper NOP */
 goto L41B6D930;
L41B6D930: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D930u,cpu,fp,flags); /* mov eax, ebx */ cpu.reg(R::Eax)=cpu.reg(R::Ebx);
 goto L41B6D932;
L41B6D932: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D932u,cpu,fp,flags); /* mov edx, dword ptr [ecx + 0xc] */ set(R::Edx,load((g(R::Ecx)+0xCu),4u,false));
 goto L41B6D935;
L41B6D935: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D935u,cpu,fp,flags); /* mov edx, dword ptr [edx + ecx + 0x38] */ set(R::Edx,load((g(R::Edx)+g(R::Ecx)+0x38u),4u,false));
 goto L41B6D939;
L41B6D939: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D939u,cpu,fp,flags); /* cmp dword ptr [esi + 0x24], edx */ {const U left=load((g(R::Esi)+0x24u),4u,true),right=g(R::Edx);compare(left,right,32);}
 goto L41B6D93C;
L41B6D93C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D93Cu,cpu,fp,flags); /* cmove ebx, ecx */ {const U right=g(R::Ecx);if(equal()){set(R::Ebx,right);}}
 goto L41B6D93F;
L41B6D93F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D93Fu,cpu,fp,flags); /* cmp dword ptr [esi + 0x28], edx */ {const U left=load((g(R::Esi)+0x28u),4u,true),right=g(R::Edx);compare(left,right,32);}
 goto L41B6D942;
L41B6D942: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D942u,cpu,fp,flags); /* cmove ebx, eax */ {const U right=g(R::Eax);if(equal()){set(R::Ebx,right);}}
 goto L41B6D945;
L41B6D945: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D945u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x90] */ set(R::Eax,load((g(R::Esi)+0x90u),4u,true));
 goto L41B6D94B;
L41B6D94B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D94Bu,cpu,fp,flags); /* cmove eax, ecx */ {const U right=g(R::Ecx);if(equal()){set(R::Eax,right);}}
 goto L41B6D94E;
L41B6D94E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D94Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x90], eax */ store((g(R::Esi)+0x90u),g(R::Eax),4u,true);
 goto L41B6D954;
L41B6D954: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D954u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L41B6D956;
L41B6D956: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D956u,cpu,fp,flags); /* setne dl */ cpu.reg(R::Edx).write_masked(0xFFu,U(!equal()));
 goto L41B6D959;
L41B6D959: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D959u,cpu,fp,flags); /* test ebx, ebx */ {const U left=g(R::Ebx),right=g(R::Ebx);logical(left&right,32);}
 goto L41B6D95B;
L41B6D95B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D95Bu,cpu,fp,flags); /* setne ah */ cpu.reg(R::Eax).write_masked(0xFF00u,(U(!equal()))<<8);
 goto L41B6D95E;
L41B6D95E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D95Eu,cpu,fp,flags); /* sub edi, 1 */ {const U left=g(R::Edi),right=0x1u,result=left-right;set(R::Edi,result);arithmetic(left,right,result,false,32);}
 goto L41B6D961;
L41B6D961: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D961u,cpu,fp,flags); /* setb al */ cpu.reg(R::Eax).write_masked(0xFFu,U(below()));
 goto L41B6D964;
L41B6D964: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D964u,cpu,fp,flags); /* test dl, ah */ {const U left=(cpu.reg(R::Edx).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFF00u)>>8);logical(left&right,8);}
 goto L41B6D966;
L41B6D966: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D966u,cpu,fp,flags); /* jne 0x41b6d96f */ if(!equal())goto L41B6D96F;goto L41B6D968;
L41B6D968: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D968u,cpu,fp,flags); /* add ecx, 0x10 */ {const U left=g(R::Ecx),right=0x10u,result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41B6D96B;
L41B6D96B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D96Bu,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu));logical(left&right,8);}
 goto L41B6D96D;
L41B6D96D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D96Du,cpu,fp,flags); /* je 0x41b6d930 */ if(equal())goto L41B6D930;goto L41B6D96F;
L41B6D96F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D96Fu,cpu,fp,flags); /* xor ecx, ecx */ {const U result=0u;set(R::Ecx,result);logical(result,32);}
 goto L41B6D971;
L41B6D971: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D971u,cpu,fp,flags); /* cmp dword ptr [esi + 0x90], 1 */ {const U left=load((g(R::Esi)+0x90u),4u,true),right=0x1u;compare(left,right,32);}
 goto L41B6D978;
L41B6D978: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D978u,cpu,fp,flags); /* mov eax, dword ptr [ebp + 0x10] */ set(R::Eax,load((g(R::Ebp)+0x10u),4u,true));
 goto L41B6D97B;
L41B6D97B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D97Bu,cpu,fp,flags); /* movzx eax, byte ptr [eax] */ set(R::Eax,load((g(R::Eax)),1u,false));
 goto L41B6D97E;
L41B6D97E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D97Eu,cpu,fp,flags); /* mov byte ptr [esi + 0x100], al */ store((g(R::Esi)+0x100u),(cpu.reg(R::Eax).read_masked(0xFFu)),1u,true);
 goto L41B6D984;
L41B6D984: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D984u,cpu,fp,flags); /* mov eax, 0 */ set(R::Eax,0x0u);
 goto L41B6D989;
L41B6D989: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D989u,cpu,fp,flags); /* sbb eax, eax */ {const U left=g(R::Eax),right=g(R::Eax),borrow=flags.read(CF),result=left-right-borrow;set(R::Eax,result);arithmetic(left,right,result,false,32,borrow);}
 goto L41B6D98B;
L41B6D98B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D98Bu,cpu,fp,flags); /* mov dword ptr [esi + 0xe0], eax */ store((g(R::Esi)+0xE0u),g(R::Eax),4u,true);
 goto L41B6D991;
L41B6D991: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D991u,cpu,fp,flags); /* cmp ebx, 1 */ {const U left=g(R::Ebx),right=0x1u;compare(left,right,32);}
 goto L41B6D994;
L41B6D994: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D994u,cpu,fp,flags); /* sbb ecx, ecx */ {const U left=g(R::Ecx),right=g(R::Ecx),borrow=flags.read(CF),result=left-right-borrow;set(R::Ecx,result);arithmetic(left,right,result,false,32,borrow);}
 goto L41B6D996;
L41B6D996: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D996u,cpu,fp,flags); /* mov dword ptr [esi + 0x88], ecx */ store((g(R::Esi)+0x88u),g(R::Ecx),4u,true);
 goto L41B6D99C;
L41B6D99C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D99Cu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x2c] */ set(R::Eax,load((g(R::Esi)+0x2Cu),4u,true));
 goto L41B6D99F;
L41B6D99F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D99Fu,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0x9c] */ set(R::Ecx,load((g(R::Eax)+0x9Cu),4u,false));
 goto L41B6D9A5;
L41B6D9A5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D9A5u,cpu,fp,flags); /* cmp ecx, 0x101 */ {const U left=g(R::Ecx),right=0x101u;compare(left,right,32);}
 goto L41B6D9AB;
L41B6D9AB: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D9ABu,cpu,fp,flags); /* jl 0x41b6d9df */ if(!(!greater_equal()))unsupported("matrix opaque alternative at 41B6D9AB");goto L41B6D9DF;
L41B6D9DF: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D9DFu,cpu,fp,flags); /* test ecx, ecx */ {const U left=g(R::Ecx),right=g(R::Ecx);logical(left&right,32);}
 goto L41B6D9E1;
L41B6D9E1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D9E1u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x4c] */ set(R::Eax,load((g(R::Esi)+0x4Cu),4u,true));
 goto L41B6D9E4;
L41B6D9E4: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D9E4u,cpu,fp,flags); /* jle 0x41b6dc81 */ if(less_equal())goto L41B6DC81;goto L41B6D9EA;
L41B6D9EA: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D9EAu,cpu,fp,flags); /* mov dword ptr [esi + 0x110], ecx */ store((g(R::Esi)+0x110u),g(R::Ecx),4u,true);
 goto L41B6D9F0;
L41B6D9F0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D9F0u,cpu,fp,flags); /* minss xmm1, xmm2 */ numeric(0x41B6D9F0u,Op::Minss,1u,2u,Kind::XmmRegister,0u,false,4u);
 goto L41B6D9F4;
L41B6D9F4: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D9F4u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x28] */ set(R::Ecx,load((g(R::Esi)+0x28u),4u,true));
 goto L41B6D9F7;
L41B6D9F7: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D9F7u,cpu,fp,flags); /* or dword ptr [esi + 0xe0], ecx */ {const U result=(load((g(R::Esi)+0xE0u),4u,true))|(g(R::Ecx));store((g(R::Esi)+0xE0u),result,4u,true);logical(result,32);}
 goto L41B6D9FD;
L41B6D9FD: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6D9FDu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x24] */ set(R::Ecx,load((g(R::Esi)+0x24u),4u,true));
 goto L41B6DA00;
L41B6DA00: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA00u,cpu,fp,flags); /* or dword ptr [esi + 0x88], ecx */ {const U result=(load((g(R::Esi)+0x88u),4u,true))|(g(R::Ecx));store((g(R::Esi)+0x88u),result,4u,true);logical(result,32);}
 goto L41B6DA06;
L41B6DA06: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA06u,cpu,fp,flags); /* lea eax, [eax*8 + 0x424b34e0] */ set(R::Eax,(g(R::Eax)*0x8u+0x424B34E0u));
 goto L41B6DA0D;
L41B6DA0D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA0Du,cpu,fp,flags); /* mov dword ptr [esi + 0x4c], eax */ store((g(R::Esi)+0x4Cu),g(R::Eax),4u,true);
 goto L41B6DA10;
L41B6DA10: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA10u,cpu,fp,flags); /* movaps xmm5, xmmword ptr [esi + 0xf0] */ xmm_load((g(R::Esi)+0xF0u),5,16u,true,true);
 goto L41B6DA17;
L41B6DA17: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA17u,cpu,fp,flags); /* movss dword ptr [esi + 0xd0], xmm1 */ xmm_store((g(R::Esi)+0xD0u),1,4u,true,false);
 goto L41B6DA1F;
L41B6DA1F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA1Fu,cpu,fp,flags); /* subss xmm5, xmm1 */ numeric(0x41B6DA1Fu,Op::Subss,5u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41B6DA23;
L41B6DA23: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA23u,cpu,fp,flags); /* movaps xmm2, xmm7 */ fp.copy_field(xmm(2),0,xmm(7),0,16);
 goto L41B6DA26;
L41B6DA26: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA26u,cpu,fp,flags); /* shufps xmm2, xmm7, 0x55 */ shuffle(2,7,0x55u);
 goto L41B6DA2A;
L41B6DA2A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA2Au,cpu,fp,flags); /* movss xmm1, dword ptr [0x4205a554] */ xmm_load((0x4205A554u),1,4u,false,false);
 goto L41B6DA32;
L41B6DA32: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA32u,cpu,fp,flags); /* divss xmm1, xmm5 */ numeric(0x41B6DA32u,Op::Divss,1u,5u,Kind::XmmRegister,0u,false,4u);
 goto L41B6DA36;
L41B6DA36: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA36u,cpu,fp,flags); /* movss dword ptr [esi + 0xcc], xmm1 */ xmm_store((g(R::Esi)+0xCCu),1,4u,true,false);
 goto L41B6DA3E;
L41B6DA3E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA3Eu,cpu,fp,flags); /* mov eax, dword ptr [ebp + 8] */ set(R::Eax,load((g(R::Ebp)+0x8u),4u,true));
 goto L41B6DA41;
L41B6DA41: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA41u,cpu,fp,flags); /* lea edx, [eax + 0x2c] */ set(R::Edx,(g(R::Eax)+0x2Cu));
 goto L41B6DA44;
L41B6DA44: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA44u,cpu,fp,flags); /* xor ecx, ecx */ {const U result=0u;set(R::Ecx,result);logical(result,32);}
 goto L41B6DA46;
L41B6DA46: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA46u,cpu,fp,flags); /* mov dword ptr [esi + 0x8c], 0 */ store((g(R::Esi)+0x8Cu),0x0u,4u,true);
 goto L41B6DA50;
L41B6DA50: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA50u,cpu,fp,flags); /* mov dword ptr [esi + 0x2c], 0 */ store((g(R::Esi)+0x2Cu),0x0u,4u,true);
 goto L41B6DA57;
L41B6DA57: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA57u,cpu,fp,flags); /* mov dword ptr [esi + 0xd4], ebx */ store((g(R::Esi)+0xD4u),g(R::Ebx),4u,true);
 goto L41B6DA5D;
L41B6DA5D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA5Du,cpu,fp,flags); /* jmp 0x41b6da97 */ goto L41B6DA97;
L41B6DA5F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA5Fu,cpu,fp,flags); /* movss xmm3, dword ptr [edx - 0x20] */ xmm_load((g(R::Edx)+0xFFFFFFE0u),3,4u,false,false);
 goto L41B6DA64;
L41B6DA64: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA64u,cpu,fp,flags); /* movss xmm4, dword ptr [edx - 0x10] */ xmm_load((g(R::Edx)+0xFFFFFFF0u),4,4u,false,false);
 goto L41B6DA69;
L41B6DA69: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA69u,cpu,fp,flags); /* movss xmm5, dword ptr [edx] */ xmm_load((g(R::Edx)),5,4u,false,false);
 goto L41B6DA6D;
L41B6DA6D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA6Du,cpu,fp,flags); /* subss xmm5, xmm0 */ numeric(0x41B6DA6Du,Op::Subss,5u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41B6DA71;
L41B6DA71: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA71u,cpu,fp,flags); /* subss xmm4, xmm2 */ numeric(0x41B6DA71u,Op::Subss,4u,2u,Kind::XmmRegister,0u,false,4u);
 goto L41B6DA75;
L41B6DA75: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA75u,cpu,fp,flags); /* subss xmm3, xmm7 */ numeric(0x41B6DA75u,Op::Subss,3u,7u,Kind::XmmRegister,0u,false,4u);
 goto L41B6DA79;
L41B6DA79: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA79u,cpu,fp,flags); /* movss dword ptr [edx - 0x20], xmm3 */ xmm_store((g(R::Edx)+0xFFFFFFE0u),3,4u,false,false);
 goto L41B6DA7E;
L41B6DA7E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA7Eu,cpu,fp,flags); /* movss dword ptr [edx - 0x10], xmm4 */ xmm_store((g(R::Edx)+0xFFFFFFF0u),4,4u,false,false);
 goto L41B6DA83;
L41B6DA83: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA83u,cpu,fp,flags); /* movss dword ptr [edx], xmm5 */ xmm_store((g(R::Edx)),5,4u,false,false);
 goto L41B6DA87;
L41B6DA87: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA87u,cpu,fp,flags); /* inc ecx */ change_one(R::Ecx,true);
 goto L41B6DA88;
L41B6DA88: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA88u,cpu,fp,flags); /* add edx, 0x30 */ {const U left=g(R::Edx),right=0x30u,result=left+right;set(R::Edx,result);arithmetic(left,right,result,true,32);}
 goto L41B6DA8B;
L41B6DA8B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA8Bu,cpu,fp,flags); /* cmp dword ptr [esi + 0x110], ecx */ {const U left=load((g(R::Esi)+0x110u),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L41B6DA91;
L41B6DA91: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA91u,cpu,fp,flags); /* je 0x41b6dbce */ if(equal())goto L41B6DBCE;goto L41B6DA97;
L41B6DA97: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA97u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0xdc] */ set(R::Eax,load((g(R::Esi)+0xDCu),4u,true));
 goto L41B6DA9D;
L41B6DA9D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DA9Du,cpu,fp,flags); /* mov eax, dword ptr [eax + 0x30] */ set(R::Eax,load((g(R::Eax)+0x30u),4u,false));
 goto L41B6DAA0;
L41B6DAA0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAA0u,cpu,fp,flags); /* mov edi, dword ptr [ebp + 0xc] */ set(R::Edi,load((g(R::Ebp)+0xCu),4u,true));
 goto L41B6DAA3;
L41B6DAA3: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAA3u,cpu,fp,flags); /* test dword ptr [eax + ecx*4], edi */ {const U left=load((g(R::Eax)+g(R::Ecx)*0x4u),4u,false),right=g(R::Edi);logical(left&right,32);}
 goto L41B6DAA6;
L41B6DAA6: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAA6u,cpu,fp,flags); /* je 0x41b6da87 */ if(equal())goto L41B6DA87;goto L41B6DAA8;
L41B6DAA8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAA8u,cpu,fp,flags); /* cmp byte ptr [esi + 0x100], 0 */ {const U left=load((g(R::Esi)+0x100u),1u,true),right=0x0u;compare(left,right,8);}
 goto L41B6DAAF;
L41B6DAAF: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAAFu,cpu,fp,flags); /* je 0x41b6da5f */ if(equal())goto L41B6DA5F;goto L41B6DAB1;
L41B6DAB1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAB1u,cpu,fp,flags); /* cmp dword ptr [esi + 0xe0], ecx */ {const U left=load((g(R::Esi)+0xE0u),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L41B6DAB7;
L41B6DAB7: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAB7u,cpu,fp,flags); /* jne 0x41b6dac0 */ if(!equal())goto L41B6DAC0;goto L41B6DAB9;
L41B6DAB9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAB9u,cpu,fp,flags); /* mov al, 1 */ cpu.reg(R::Eax).write_masked(0xFFu,0x1u);
 goto L41B6DABB;
L41B6DABB: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DABBu,cpu,fp,flags); /* mov dword ptr [esi + 0x2c], eax */ store((g(R::Esi)+0x2Cu),g(R::Eax),4u,true);
 goto L41B6DABE;
L41B6DABE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DABEu,cpu,fp,flags); /* jmp 0x41b6da87 */ goto L41B6DA87;
L41B6DAC0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAC0u,cpu,fp,flags); /* cmp dword ptr [esi + 0x88], ecx */ {const U left=load((g(R::Esi)+0x88u),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L41B6DAC6;
L41B6DAC6: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAC6u,cpu,fp,flags); /* jne 0x41b6dad2 */ if(!equal())goto L41B6DAD2;goto L41B6DAC8;
L41B6DAC8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAC8u,cpu,fp,flags); /* mov al, 1 */ cpu.reg(R::Eax).write_masked(0xFFu,0x1u);
 goto L41B6DACA;
L41B6DACA: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DACAu,cpu,fp,flags); /* mov dword ptr [esi + 0x8c], eax */ store((g(R::Esi)+0x8Cu),g(R::Eax),4u,true);
 goto L41B6DAD0;
L41B6DAD0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAD0u,cpu,fp,flags); /* jmp 0x41b6da87 */ goto L41B6DA87;
L41B6DAD2: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAD2u,cpu,fp,flags); /* cmp ecx, 0x80 */ {const U left=g(R::Ecx),right=0x80u;compare(left,right,32);}
 goto L41B6DAD8;
L41B6DAD8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAD8u,cpu,fp,flags); /* jae 0x41b6dd27 */ if(!below())goto L41B6DD27;goto L41B6DADE;
L41B6DADE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DADEu,cpu,fp,flags); /* xor edi, edi */ {const U result=0u;set(R::Edi,result);logical(result,32);}
 goto L41B6DAE0;
L41B6DAE0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAE0u,cpu,fp,flags); /* mov eax, 1 */ set(R::Eax,0x1u);
 goto L41B6DAE5;
L41B6DAE5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAE5u,cpu,fp,flags); /* shld edi, eax, cl */ shld((cpu.reg(R::Ecx).read_masked(0xFFu)));
 goto L41B6DAE8;
L41B6DAE8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAE8u,cpu,fp,flags); /* mov dword ptr [esi + 0x28], ecx */ store((g(R::Esi)+0x28u),g(R::Ecx),4u,true);
 goto L41B6DAEB;
L41B6DAEB: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAEBu,cpu,fp,flags); /* shl eax, cl */ {const U count=(cpu.reg(R::Ecx).read_masked(0xFFu))&31u;if(count){const U before=g(R::Eax),result=before<<count;set(R::Eax,result);shift_flags(before,result,count,32,true);}}
 goto L41B6DAED;
L41B6DAED: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAEDu,cpu,fp,flags); /* shr dword ptr [esi + 0x28], 6 */ {constexpr U count=0x6u&31u;if constexpr(count!=0){const U before=load((g(R::Esi)+0x28u),4u,true),result=before>>count;store((g(R::Esi)+0x28u),result,4u,true);shift_flags(before,result,count,32,false);}}
 goto L41B6DAF1;
L41B6DAF1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAF1u,cpu,fp,flags); /* test cl, 0x20 */ {const U left=(cpu.reg(R::Ecx).read_masked(0xFFu)),right=0x20u;logical(left&right,8);}
 goto L41B6DAF4;
L41B6DAF4: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAF4u,cpu,fp,flags); /* cmovne edi, eax */ {const U right=g(R::Eax);if(!equal()){set(R::Edi,right);}}
 goto L41B6DAF7;
L41B6DAF7: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAF7u,cpu,fp,flags); /* mov dword ptr [esi + 0x24], edi */ store((g(R::Esi)+0x24u),g(R::Edi),4u,true);
 goto L41B6DAFA;
L41B6DAFA: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAFAu,cpu,fp,flags); /* mov edi, 0 */ set(R::Edi,0x0u);
 goto L41B6DAFF;
L41B6DAFF: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DAFFu,cpu,fp,flags); /* cmovne eax, edi */ {const U right=g(R::Edi);if(!equal()){set(R::Eax,right);}}
 goto L41B6DB02;
L41B6DB02: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB02u,cpu,fp,flags); /* mov dword ptr [esi + 0xd8], eax */ store((g(R::Esi)+0xD8u),g(R::Eax),4u,true);
 goto L41B6DB08;
L41B6DB08: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB08u,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x24] */ set(R::Edi,load((g(R::Esi)+0x24u),4u,true));
 goto L41B6DB0B;
L41B6DB0B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB0Bu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x4c] */ set(R::Eax,load((g(R::Esi)+0x4Cu),4u,true));
 goto L41B6DB0E;
L41B6DB0E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB0Eu,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x28] */ set(R::Ebx,load((g(R::Esi)+0x28u),4u,true));
 goto L41B6DB11;
L41B6DB11: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB11u,cpu,fp,flags); /* and edi, dword ptr [eax + ebx*8 + 4] */ {const U result=(g(R::Edi))&(load((g(R::Eax)+g(R::Ebx)*0x8u+0x4u),4u,false));set(R::Edi,result);logical(result,32);}
 goto L41B6DB15;
L41B6DB15: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB15u,cpu,fp,flags); /* mov dword ptr [esi + 0x24], edi */ store((g(R::Esi)+0x24u),g(R::Edi),4u,true);
 goto L41B6DB18;
L41B6DB18: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB18u,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x4c] */ set(R::Edi,load((g(R::Esi)+0x4Cu),4u,true));
 goto L41B6DB1B;
L41B6DB1B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB1Bu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0xd8] */ set(R::Eax,load((g(R::Esi)+0xD8u),4u,true));
 goto L41B6DB21;
L41B6DB21: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB21u,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x28] */ set(R::Ebx,load((g(R::Esi)+0x28u),4u,true));
 goto L41B6DB24;
L41B6DB24: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB24u,cpu,fp,flags); /* and eax, dword ptr [edi + ebx*8] */ {const U result=(g(R::Eax))&(load((g(R::Edi)+g(R::Ebx)*0x8u),4u,false));set(R::Eax,result);logical(result,32);}
 goto L41B6DB27;
L41B6DB27: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB27u,cpu,fp,flags); /* or eax, dword ptr [esi + 0x24] */ {const U result=(g(R::Eax))|(load((g(R::Esi)+0x24u),4u,true));set(R::Eax,result);logical(result,32);}
 goto L41B6DB2A;
L41B6DB2A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB2Au,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0xd4] */ set(R::Ebx,load((g(R::Esi)+0xD4u),4u,true));
 goto L41B6DB30;
L41B6DB30: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB30u,cpu,fp,flags); /* je 0x41b6da5f */ if(equal())goto L41B6DA5F;goto L41B6DB36;
L41B6DB36: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB36u,cpu,fp,flags); /* movaps xmm1, xmm7 */ fp.copy_field(xmm(1),0,xmm(7),0,16);
 goto L41B6DB39;
L41B6DB39: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB39u,cpu,fp,flags); /* movss xmm4, dword ptr [esi + 0xd0] */ xmm_load((g(R::Esi)+0xD0u),4,4u,true,false);
 goto L41B6DB41;
L41B6DB41: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB41u,cpu,fp,flags); /* movaps xmm3, xmmword ptr [esi + 0xf0] */ xmm_load((g(R::Esi)+0xF0u),3,16u,true,true);
 goto L41B6DB48;
L41B6DB48: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB48u,cpu,fp,flags); /* ucomiss xmm4, xmm3 */ numeric(0x41B6DB48u,Op::Ucomiss,4u,3u,Kind::XmmRegister,0u,false,4u);
 goto L41B6DB4B;
L41B6DB4B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB4Bu,cpu,fp,flags); /* movss xmm6, dword ptr [edx] */ xmm_load((g(R::Edx)),6,4u,false,false);
 goto L41B6DB4F;
L41B6DB4F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB4Fu,cpu,fp,flags); /* movaps xmm7, xmm6 */ fp.copy_field(xmm(7),0,xmm(6),0,16);
 goto L41B6DB52;
L41B6DB52: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB52u,cpu,fp,flags); /* subss xmm7, xmm0 */ numeric(0x41B6DB52u,Op::Subss,7u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41B6DB56;
L41B6DB56: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB56u,cpu,fp,flags); /* jne 0x41b6db71 */ if(!equal())goto L41B6DB71;goto L41B6DB58;
L41B6DB58: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB58u,cpu,fp,flags); /* subss xmm7, xmm3 */ numeric(0x41B6DB58u,Op::Subss,7u,3u,Kind::XmmRegister,0u,false,4u);
 goto L41B6DB5C;
L41B6DB5C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB5Cu,cpu,fp,flags); /* xorps xmm4, xmm4 */ bit_register(4,4,Bits::Xor);
 goto L41B6DB5F;
L41B6DB5F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB5Fu,cpu,fp,flags); /* cmpless xmm4, xmm7 */ numeric(0x41B6DB5Fu,Op::CmpLeSs,4u,7u,Kind::XmmRegister,0u,false,4u);
 goto L41B6DB64;
L41B6DB64: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB64u,cpu,fp,flags); /* movss xmm3, dword ptr [0x4205a554] */ xmm_load((0x4205A554u),3,4u,false,false);
 goto L41B6DB6C;
L41B6DB6C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB6Cu,cpu,fp,flags); /* andps xmm4, xmm3 */ bit_register(4,3,Bits::And);
 goto L41B6DB6F;
L41B6DB6F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB6Fu,cpu,fp,flags); /* jmp 0x41b6db90 */ goto L41B6DB90;
L41B6DB71: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB71u,cpu,fp,flags); /* subss xmm7, xmm4 */ numeric(0x41B6DB71u,Op::Subss,7u,4u,Kind::XmmRegister,0u,false,4u);
 goto L41B6DB75;
L41B6DB75: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB75u,cpu,fp,flags); /* mulss xmm7, dword ptr [esi + 0xcc] */ numeric(0x41B6DB75u,Op::Mulss,7u,0u,Kind::CapturedMemory,(g(R::Esi)+0xCCu),true,4u);
 goto L41B6DB7D;
L41B6DB7D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB7Du,cpu,fp,flags); /* maxss xmm7, dword ptr [0x4205a5c4] */ numeric(0x41B6DB7Du,Op::Maxss,7u,0u,Kind::CapturedMemory,(0x4205A5C4u),false,4u);
 goto L41B6DB85;
L41B6DB85: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB85u,cpu,fp,flags); /* minss xmm7, dword ptr [0x4205a554] */ numeric(0x41B6DB85u,Op::Minss,7u,0u,Kind::CapturedMemory,(0x4205A554u),false,4u);
 goto L41B6DB8D;
L41B6DB8D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB8Du,cpu,fp,flags); /* movaps xmm4, xmm7 */ fp.copy_field(xmm(4),0,xmm(7),0,16);
 goto L41B6DB90;
L41B6DB90: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB90u,cpu,fp,flags); /* movss xmm7, dword ptr [edx - 0x20] */ xmm_load((g(R::Edx)+0xFFFFFFE0u),7,4u,false,false);
 goto L41B6DB95;
L41B6DB95: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB95u,cpu,fp,flags); /* movss xmm3, dword ptr [edx - 0x10] */ xmm_load((g(R::Edx)+0xFFFFFFF0u),3,4u,false,false);
 goto L41B6DB9A;
L41B6DB9A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB9Au,cpu,fp,flags); /* movaps xmm5, xmm4 */ fp.copy_field(xmm(5),0,xmm(4),0,16);
 goto L41B6DB9D;
L41B6DB9D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DB9Du,cpu,fp,flags); /* mulss xmm5, xmm2 */ numeric(0x41B6DB9Du,Op::Mulss,5u,2u,Kind::XmmRegister,0u,false,4u);
 goto L41B6DBA1;
L41B6DBA1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBA1u,cpu,fp,flags); /* subss xmm3, xmm5 */ numeric(0x41B6DBA1u,Op::Subss,3u,5u,Kind::XmmRegister,0u,false,4u);
 goto L41B6DBA5;
L41B6DBA5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBA5u,cpu,fp,flags); /* movaps xmm5, xmm4 */ fp.copy_field(xmm(5),0,xmm(4),0,16);
 goto L41B6DBA8;
L41B6DBA8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBA8u,cpu,fp,flags); /* mulss xmm4, xmm1 */ numeric(0x41B6DBA8u,Op::Mulss,4u,1u,Kind::XmmRegister,0u,false,4u);
 goto L41B6DBAC;
L41B6DBAC: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBACu,cpu,fp,flags); /* subss xmm7, xmm4 */ numeric(0x41B6DBACu,Op::Subss,7u,4u,Kind::XmmRegister,0u,false,4u);
 goto L41B6DBB0;
L41B6DBB0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBB0u,cpu,fp,flags); /* mulss xmm5, xmm0 */ numeric(0x41B6DBB0u,Op::Mulss,5u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41B6DBB4;
L41B6DBB4: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBB4u,cpu,fp,flags); /* subss xmm6, xmm5 */ numeric(0x41B6DBB4u,Op::Subss,6u,5u,Kind::XmmRegister,0u,false,4u);
 goto L41B6DBB8;
L41B6DBB8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBB8u,cpu,fp,flags); /* movss dword ptr [edx - 0x20], xmm7 */ xmm_store((g(R::Edx)+0xFFFFFFE0u),7,4u,false,false);
 goto L41B6DBBD;
L41B6DBBD: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBBDu,cpu,fp,flags); /* movss dword ptr [edx - 0x10], xmm3 */ xmm_store((g(R::Edx)+0xFFFFFFF0u),3,4u,false,false);
 goto L41B6DBC2;
L41B6DBC2: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBC2u,cpu,fp,flags); /* movss dword ptr [edx], xmm6 */ xmm_store((g(R::Edx)),6,4u,false,false);
 goto L41B6DBC6;
L41B6DBC6: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBC6u,cpu,fp,flags); /* movaps xmm7, xmm1 */ fp.copy_field(xmm(7),0,xmm(1),0,16);
 goto L41B6DBC9;
L41B6DBC9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBC9u,cpu,fp,flags); /* jmp 0x41b6da87 */ goto L41B6DA87;
L41B6DBCE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBCEu,cpu,fp,flags); /* test byte ptr [esi + 0x2c], 1 */ {const U left=load((g(R::Esi)+0x2Cu),1u,true),right=0x1u;logical(left&right,8);}
 goto L41B6DBD2;
L41B6DBD2: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBD2u,cpu,fp,flags); /* je 0x41b6dc29 */ if(equal())goto L41B6DC29;goto L41B6DBD4;
L41B6DBD4: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBD4u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x90] */ set(R::Edx,load((g(R::Esi)+0x90u),4u,true));
 goto L41B6DBDA;
L41B6DBDA: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBDAu,cpu,fp,flags); /* mov eax, dword ptr [edx + 0xc] */ set(R::Eax,load((g(R::Edx)+0xCu),4u,false));
 goto L41B6DBDD;
L41B6DBDD: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBDDu,cpu,fp,flags); /* mov ecx, dword ptr [edx + eax] */ set(R::Ecx,load((g(R::Edx)+g(R::Eax)),4u,false));
 goto L41B6DBE0;
L41B6DBE0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBE0u,cpu,fp,flags); /* mov edx, dword ptr [edx + eax + 0x1c] */ set(R::Edx,load((g(R::Edx)+g(R::Eax)+0x1Cu),4u,false));
 goto L41B6DBE4;
L41B6DBE4: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBE4u,cpu,fp,flags); /* mov eax, 0x5476c222 */ set(R::Eax,c.operands.instruction_operand_word(0x41B6DBE5u));
 goto L41B6DBE9;
L41B6DBE9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBE9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBEA;
L41B6DBEA: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBEAu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBEB;
L41B6DBEB: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBEBu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBEC;
L41B6DBEC: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBECu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBED;
L41B6DBED: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBEDu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBEE;
L41B6DBEE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBEEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBEF;
L41B6DBEF: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBEFu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBF0;
L41B6DBF0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBF0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBF1;
L41B6DBF1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBF1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBF2;
L41B6DBF2: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBF2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBF3;
L41B6DBF3: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBF3u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBF4;
L41B6DBF4: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBF4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBF5;
L41B6DBF5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBF5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBF6;
L41B6DBF6: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBF6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBF7;
L41B6DBF7: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBF7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBF8;
L41B6DBF8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBF8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBF9;
L41B6DBF9: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBF9u,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L41B6DBFC;
L41B6DBFC: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBFCu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBFD;
L41B6DBFD: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBFDu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBFE;
L41B6DBFE: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBFEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DBFF;
L41B6DBFF: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DBFFu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC00;
L41B6DC00: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC00u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC01;
L41B6DC01: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC01u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC02;
L41B6DC02: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC02u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC03;
L41B6DC03: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC03u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC04;
L41B6DC04: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC04u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC05;
L41B6DC05: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC05u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC06;
L41B6DC06: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC06u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC07;
L41B6DC07: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC07u,cpu,fp,flags); /* mov dword ptr [esi + 0x40], eax */ store((g(R::Esi)+0x40u),g(R::Eax),4u,true);
 goto L41B6DC0A;
L41B6DC0A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC0Au,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x40] */ set(R::Eax,load((g(R::Esi)+0x40u),4u,true));
 goto L41B6DC0D;
L41B6DC0D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC0Du,cpu,fp,flags); /* mov dword ptr [esi + 0x138], 0xffffffff */ store((g(R::Esi)+0x138u),0xFFFFFFFFu,4u,true);
 goto L41B6DC17;
L41B6DC17: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC17u,cpu,fp,flags); /* lea edi, [esi + 0x30] */ set(R::Edi,(g(R::Esi)+0x30u));
 goto L41B6DC1A;
L41B6DC1A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC1Au,cpu,fp,flags); /* push dword ptr [ebp + 8] */ cpu.push_word(load((g(R::Ebp)+0x8u),4u,true));
 goto L41B6DC1D;
L41B6DC1D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC1Du,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L41B6DC1E;
L41B6DC1E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC1Eu,cpu,fp,flags); /* push dword ptr [esi + 0xe0] */ cpu.push_word(load((g(R::Esi)+0xE0u),4u,true));
 goto L41B6DC24;
L41B6DC24: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC24u,cpu,fp,flags); /* call eax */ invoke(Algorithm::Client,0x41B6DC24u,0,g(R::Eax));
 goto L41B6DC26;
L41B6DC26: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC26u,cpu,fp,flags); /* add esp, 0xc */ {const U left=g(R::Esp),right=0xCu,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B6DC29;
L41B6DC29: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC29u,cpu,fp,flags); /* test byte ptr [esi + 0x8c], 1 */ {const U left=load((g(R::Esi)+0x8Cu),1u,true),right=0x1u;logical(left&right,8);}
 goto L41B6DC30;
L41B6DC30: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC30u,cpu,fp,flags); /* je 0x41b6dc81 */ if(equal())goto L41B6DC81;goto L41B6DC32;
L41B6DC32: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC32u,cpu,fp,flags); /* mov eax, dword ptr [ebx + 0xc] */ set(R::Eax,load((g(R::Ebx)+0xCu),4u,false));
 goto L41B6DC35;
L41B6DC35: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC35u,cpu,fp,flags); /* mov ecx, dword ptr [ebx + eax] */ set(R::Ecx,load((g(R::Ebx)+g(R::Eax)),4u,false));
 goto L41B6DC38;
L41B6DC38: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC38u,cpu,fp,flags); /* mov edx, dword ptr [ebx + eax + 0x1c] */ set(R::Edx,load((g(R::Ebx)+g(R::Eax)+0x1Cu),4u,false));
 goto L41B6DC3C;
L41B6DC3C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC3Cu,cpu,fp,flags); /* mov eax, 0x33fd2f41 */ set(R::Eax,c.operands.instruction_operand_word(0x41B6DC3Du));
 goto L41B6DC41;
L41B6DC41: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC41u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC42;
L41B6DC42: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC42u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC43;
L41B6DC43: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC43u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC44;
L41B6DC44: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC44u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC45;
L41B6DC45: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC45u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC46;
L41B6DC46: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC46u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC47;
L41B6DC47: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC47u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC48;
L41B6DC48: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC48u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC49;
L41B6DC49: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC49u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC4A;
L41B6DC4A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC4Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC4B;
L41B6DC4B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC4Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC4C;
L41B6DC4C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC4Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC4D;
L41B6DC4D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC4Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC4E;
L41B6DC4E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC4Eu,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L41B6DC51;
L41B6DC51: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC51u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC52;
L41B6DC52: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC52u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC53;
L41B6DC53: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC53u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC54;
L41B6DC54: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC54u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC55;
L41B6DC55: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC55u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC56;
L41B6DC56: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC56u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC57;
L41B6DC57: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC57u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC58;
L41B6DC58: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC58u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC59;
L41B6DC59: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC59u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC5A;
L41B6DC5A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC5Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC5B;
L41B6DC5B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC5Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC5C;
L41B6DC5C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC5Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC5D;
L41B6DC5D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC5Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC5E;
L41B6DC5E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC5Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B6DC5F;
L41B6DC5F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC5Fu,cpu,fp,flags); /* mov dword ptr [esi + 0x40], eax */ store((g(R::Esi)+0x40u),g(R::Eax),4u,true);
 goto L41B6DC62;
L41B6DC62: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC62u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x40] */ set(R::Eax,load((g(R::Esi)+0x40u),4u,true));
 goto L41B6DC65;
L41B6DC65: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC65u,cpu,fp,flags); /* mov dword ptr [esi + 0x138], 0xffffffff */ store((g(R::Esi)+0x138u),0xFFFFFFFFu,4u,true);
 goto L41B6DC6F;
L41B6DC6F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC6Fu,cpu,fp,flags); /* lea edi, [esi + 0x50] */ set(R::Edi,(g(R::Esi)+0x50u));
 goto L41B6DC72;
L41B6DC72: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC72u,cpu,fp,flags); /* push dword ptr [ebp + 8] */ cpu.push_word(load((g(R::Ebp)+0x8u),4u,true));
 goto L41B6DC75;
L41B6DC75: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC75u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L41B6DC76;
L41B6DC76: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC76u,cpu,fp,flags); /* push dword ptr [esi + 0x88] */ cpu.push_word(load((g(R::Esi)+0x88u),4u,true));
 goto L41B6DC7C;
L41B6DC7C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC7Cu,cpu,fp,flags); /* call eax */ invoke(Algorithm::Client,0x41B6DC7Cu,0,g(R::Eax));
 goto L41B6DC7E;
L41B6DC7E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC7Eu,cpu,fp,flags); /* add esp, 0xc */ {const U left=g(R::Esp),right=0xCu,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B6DC81;
L41B6DC81: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC81u,cpu,fp,flags); /* mov bl, 1 */ cpu.reg(R::Ebx).write_masked(0xFFu,0x1u);
 goto L41B6DC83;
L41B6DC83: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC83u,cpu,fp,flags); /* jmp 0x41b6d850 */ goto L41B6D850;
L41B6DC88: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC88u,cpu,fp,flags); /* push 0x424b03a8 */ cpu.push_word(0x424B03A8u);
 goto L41B6DC8D;
L41B6DC8D: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC8Du,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41B6DC8Du);
 goto L41B6DC92;
L41B6DC92: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC92u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B6DC95;
L41B6DC95: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC95u,cpu,fp,flags); /* cmp dword ptr [0x424b03a8], -1 */ {const U left=load((0x424B03A8u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B6DC9C;
L41B6DC9C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DC9Cu,cpu,fp,flags); /* jne 0x41b6d1ea */ if(!equal())goto L41B6D1EA;goto L41B6DCA2;
L41B6DCA2: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DCA2u,cpu,fp,flags); /* mov dword ptr [esi + 0x90], ebx */ store((g(R::Esi)+0x90u),g(R::Ebx),4u,true);
 goto L41B6DCA8;
L41B6DCA8: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DCA8u,cpu,fp,flags); /* mov eax, dword ptr [0x424b1c50] */ set(R::Eax,load((0x424B1C50u),4u,false));
 goto L41B6DCAD;
L41B6DCAD: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DCADu,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41B6DCB3;
L41B6DCB3: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DCB3u,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B6DCB3u));
 goto L41B6DCBA;
L41B6DCBA: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DCBAu,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*0x4u),4u,false));
 goto L41B6DCBD;
L41B6DCBD: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DCBDu,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L41B6DCC3;
L41B6DCC3: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DCC3u,cpu,fp,flags); /* jg 0x41b6dd36 */ if(greater())goto L41B6DD36;goto L41B6DCC5;
L41B6DCC5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DCC5u,cpu,fp,flags); /* mov dword ptr [esi + 0x138], 0 */ store((g(R::Esi)+0x138u),0x0u,4u,true);
 goto L41B6DCCF;
L41B6DCCF: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DCCFu,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
 goto L41B6DCD4;
L41B6DCD4: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DCD4u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L41B6DCD6;
L41B6DCD6: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DCD6u,cpu,fp,flags); /* push 0xb8bc46d7 */ cpu.push_word(0xB8BC46D7u);
 goto L41B6DCDB;
L41B6DCDB: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DCDBu,cpu,fp,flags); /* push 0xbf9a8bcf */ cpu.push_word(0xBF9A8BCFu);
 goto L41B6DCE0;
L41B6DCE0: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DCE0u,cpu,fp,flags); /* call 0x41b89800 */ property(0x41B6DCE0u);
 goto L41B6DCE5;
L41B6DCE5: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DCE5u,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
 goto L41B6DCEB;
L41B6DCEB: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DCEBu,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ {const U left=g(R::Ecx),right=0xFFFEDEFEu;compare(left,right,32);}
 goto L41B6DCF1;
L41B6DCF1: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DCF1u,cpu,fp,flags); /* ja 0x41b6dd07 */ if(!(above()))unsupported("matrix opaque alternative at 41B6DCF1");goto L41B6DD07;
L41B6DD07: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD07u,cpu,fp,flags); /* add eax, 8 */ {const U left=g(R::Eax),right=0x8u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41B6DD0A;
L41B6DD0A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD0Au,cpu,fp,flags); /* mov dword ptr [0x424f4ae8], eax */ store((0x424F4AE8u),g(R::Eax),4u,false);
 goto L41B6DD0F;
L41B6DD0F: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD0Fu,cpu,fp,flags); /* push 0x424b03a8 */ cpu.push_word(0x424B03A8u);
 goto L41B6DD14;
L41B6DD14: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD14u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41B6DD14u);
 goto L41B6DD19;
L41B6DD19: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD19u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B6DD1C;
L41B6DD1C: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD1Cu,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x90] */ set(R::Ebx,load((g(R::Esi)+0x90u),4u,true));
 goto L41B6DD22;
L41B6DD22: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD22u,cpu,fp,flags); /* jmp 0x41b6d1ea */ goto L41B6D1EA;
L41B6DD27: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD27u,cpu,fp,flags); /* mov dword ptr [esi + 0x138], 0xffffffff */ store((g(R::Esi)+0x138u),0xFFFFFFFFu,4u,true);
 goto L41B6DD31;
L41B6DD31: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD31u,cpu,fp,flags); /* call 0x41346890 */ index_failure();return;
L41B6DD36: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD36u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41B6DD3B;
L41B6DD3B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD3Bu,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41B6DD3Bu);
 goto L41B6DD40;
L41B6DD40: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD40u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B6DD43;
L41B6DD43: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD43u,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ {const U left=load((0x424B1C50u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B6DD4A;
L41B6DD4A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD4Au,cpu,fp,flags); /* jne 0x41b6dcc5 */ if(!equal())goto L41B6DCC5;goto L41B6DD50;
L41B6DD50: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD50u,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
 goto L41B6DD5A;
L41B6DD5A: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD5Au,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
 goto L41B6DD64;
L41B6DD64: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD64u,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
 goto L41B6DD6E;
L41B6DD6E: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD6Eu,cpu,fp,flags); /* push 0x412e8b30 */ cpu.push_word(0x412E8B30u);
 goto L41B6DD73;
L41B6DD73: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD73u,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x41B6DD73u);
 goto L41B6DD78;
L41B6DD78: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD78u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B6DD7B;
L41B6DD7B: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD7Bu,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41B6DD80;
L41B6DD80: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD80u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41B6DD80u);
 goto L41B6DD85;
L41B6DD85: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD85u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B6DD88;
L41B6DD88: FC_MATRIX_SHARED_NATIVE_TRACE(0x41B6DD88u,cpu,fp,flags); /* jmp 0x41b6dcc5 */ goto L41B6DCC5;
 }
};
}
void process_candidate_entry_matrices_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateMatrixProcessorSharedNativeComponents& components){MatrixSource(call,cpu,fp,flags,components).run();}
}
