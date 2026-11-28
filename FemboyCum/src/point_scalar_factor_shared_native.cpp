#include "fc/point_scalar_factor_shared_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_resource_native.hpp"
#include "fc/candidate_property_lookup_native.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#ifndef FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE
#define FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
enum class Algorithm {Integer,Float,Header,Footer,Atexit,Property};
class FactorSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
 CandidateNativeConditionState& flags;PointScalarFactorSharedNativeComponents& c;
 const PointScalarFactorSharedNativeOrigins& origins;
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U a,U n,bool stack){const auto bytes=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(bytes.size()!=n)unsupported("factor short integer operand");U value=0;for(U i=0;i<n;++i)value|=U(bytes[i])<<(i*8);return value;}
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
 static void aligned(U address){if(address&15u)unsupported("factor legacy packed memory requires16-byte alignment");}
 CandidateNativeFpBytes capture(U address,U count,bool stack){const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);if(bytes.size()!=count)unsupported("factor short FP operand");CandidateNativeFpBytes out{};out.size=static_cast<std::uint8_t>(count);for(U n=0;n<count;++n)out.bytes[n]=bytes[n];return out;}
 void xmm_load(U address,U destination,U count,bool stack,bool packed){if(packed)aligned(address);const auto low=capture(address,count,stack);std::array<std::uint8_t,16> out{};for(U n=0;n<count;++n)out[n]=low.bytes[n];fp.write_field(xmm(destination),0,out);}
 void xmm_store(U address,U source,U count,bool stack,bool packed){if(packed)aligned(address);const auto value=fp.read_field(xmm(source),0,count);if(stack)cpu.write_stack_bytes(address,{value.bytes.data(),count});else cpu.storage().write_bytes(address,{value.bytes.data(),count});}
 enum class Bits {And,AndNot,Or,Xor};
 void bit_register(U destination,U source,Bits op){if(op==Bits::Xor&&destination==source){std::array<std::uint8_t,16> zero{};fp.write_field(xmm(destination),0,zero);return;}const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);bit_write(destination,left,right,op);}
 void bit_write(U destination,const CandidateNativeFpBytes& left,const CandidateNativeFpBytes& right,Bits op){std::array<std::uint8_t,16> result{};for(U n=0;n<16;++n){const auto a=left.bytes[n],b=right.bytes[n];result[n]=op==Bits::And?std::uint8_t(a&b):op==Bits::AndNot?std::uint8_t(std::uint8_t(~a)&b):op==Bits::Or?std::uint8_t(a|b):std::uint8_t(a^b);}fp.write_field(xmm(destination),0,result);}
 void bit_memory(U address,U destination,Bits op,bool stack){aligned(address);const auto right=capture(address,16,stack),left=fp.read_field(xmm(destination),0,16);bit_write(destination,left,right,op);}
 void shuffle(U destination,U source,U control){const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);std::array<std::uint8_t,16> result{};for(U lane=0;lane<4;++lane){const auto& in=lane<2?left:right;const U selected=(control>>(lane*2))&3u;for(U b=0;b<4;++b)result[lane*4+b]=in.bytes[selected*4+b];}fp.write_field(xmm(destination),0,result);}
 void numeric(U site,Op opcode,U destination,U source,Kind kind,U token=0,bool stack=false,U width=4){CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;request.xmm_destination=static_cast<std::uint8_t>(destination);request.xmm_source=static_cast<std::uint8_t>(source);request.operand_kind=kind;if(kind==Kind::CapturedMemory||kind==Kind::CapturedSigned32){if(width==16)aligned(token);request.captured_operand=capture(token,width,stack);request.origin.memory_token=token;}
  if(opcode==Op::Fstp32||opcode==Op::Fld32){request.origin=site==0x413708DD?origins.body_result_store:site==0x41370A53?origins.head_result_store:origins.result_load;request.origin.evidence_instruction=site;request.origin.memory_token=token;}
  auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();if(opcode==Op::Fstp32&&prepared.writeback()==CandidateNativeFpWriteback::Produced){const auto bytes=prepared.result_bytes();if(stack)cpu.write_stack_bytes(token,{bytes.bytes.data(),bytes.size});else cpu.storage().write_bytes(token,{bytes.bytes.data(),bytes.size});}fp.commit_instruction(prepared,flags);if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("factor FP exception delivered; native OS continuation unavailable");}


 void invoke(Algorithm algorithm,U site,U size=5,U table=0,U target=0){const auto child=cpu.begin_call(site,size);
  if(algorithm==Algorithm::Property){lookup_property_41b89800_with_abi_ordinary(child,cpu,flags);return;}
  CandidateNativeOpaqueFpCall joint(child,cpu,fp,flags);CandidateNativePrimitiveEntry entry(child,cpu);const auto& before=joint.context().entry_fp;
  switch(algorithm){
   case Algorithm::Integer:c.effects.integer_virtual34_from_target(entry,before,table,target);break;
   case Algorithm::Float:c.effects.float_virtual30_from_target(entry,before,table,target);break;
   case Algorithm::Header:c.crt.thread_header_41da7c6a(entry,before);break;
   case Algorithm::Footer:c.crt.thread_footer_41da7ce4(entry,before);break;
   case Algorithm::Atexit:c.effects.register_atexit_41da7e9b(entry,before);break;
   case Algorithm::Property:unsupported("factor property child must enter source");
  }joint.complete();}
public:
 FactorSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,PointScalarFactorSharedNativeComponents& c,const PointScalarFactorSharedNativeOrigins& origins):parent(call),cpu(cpu),fp(fp),flags(flags),c(c),origins(origins){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("factor entry ESP differs from issued CALL");}
 void run(){goto L41370710;
L41370710: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370710u,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L41370711;
L41370711: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370711u,cpu,fp,flags); /* mov ebp, esp */ cpu.reg(R::Ebp)=cpu.reg(R::Esp);
 goto L41370713;
L41370713: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370713u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L41370714;
L41370714: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370714u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L41370715;
L41370715: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370715u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L41370716;
L41370716: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370716u,cpu,fp,flags); /* sub esp, 0x24 */ {const U left=g(R::Esp),right=0x24u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L41370719;
L41370719: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370719u,cpu,fp,flags); /* mov ebx, dword ptr [ebp + 0xc] */ set(R::Ebx,load((g(R::Ebp)+0xCu),4u,true));
 goto L4137071C;
L4137071C: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137071Cu,cpu,fp,flags); /* mov dword ptr [ebp - 0x1c], esp */ store((g(R::Ebp)+0xFFFFFFE4u),g(R::Esp),4u,true);
 goto L4137071F;
L4137071F: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137071Fu,cpu,fp,flags); /* mov dword ptr [ebp - 0x10], 0xffffffff */ store((g(R::Ebp)+0xFFFFFFF0u),0xFFFFFFFFu,4u,true);
 goto L41370726;
L41370726: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370726u,cpu,fp,flags); /* lea eax, [ebp - 0x18] */ set(R::Eax,(g(R::Ebp)+0xFFFFFFE8u));
 goto L41370729;
L41370729: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370729u,cpu,fp,flags); /* mov dword ptr [ebp - 0x14], 0x4136f1c0 */ store((g(R::Ebp)+0xFFFFFFECu),0x4136F1C0u,4u,true);
 goto L41370730;
L41370730: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370730u,cpu,fp,flags); /* mov ecx, dword ptr fs:[0] */ set(R::Ecx,cpu.exception_chain_head());
 goto L41370737;
L41370737: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370737u,cpu,fp,flags); /* mov dword ptr [ebp - 0x18], ecx */ store((g(R::Ebp)+0xFFFFFFE8u),g(R::Ecx),4u,true);
 goto L4137073A;
L4137073A: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137073Au,cpu,fp,flags); /* mov dword ptr fs:[0], eax */ cpu.define_exception_chain_head(g(R::Eax));
 goto L41370740;
L41370740: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370740u,cpu,fp,flags); /* cmp ebx, 1 */ {const U left=g(R::Ebx),right=0x1u;compare(left,right,32);}
 goto L41370743;
L41370743: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370743u,cpu,fp,flags); /* je 0x4137075f */ if(equal())goto L4137075F;goto L41370745;
L41370745: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370745u,cpu,fp,flags); /* mov ecx, dword ptr [0x42500a10] */ set(R::Ecx,load((0x42500A10u),4u,false));
 goto L4137074B;
L4137074B: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137074Bu,cpu,fp,flags); /* test ecx, ecx */ {const U left=g(R::Ecx),right=g(R::Ecx),result=left&right;logical(result,32);}
 goto L4137074D;
L4137074D: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137074Du,cpu,fp,flags); /* je 0x4137075f */ if(equal())goto L4137075F;goto L4137074F;
L4137074F: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137074Fu,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L41370751;
L41370751: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370751u,cpu,fp,flags); /* call dword ptr [eax + 0x34] */ {const U table=g(R::Eax),target=load(table+0x34u,4,false);invoke(Algorithm::Integer,0x41370751u,3u,table,target);}
 goto L41370754;
L41370754: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370754u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L41370757;
L41370757: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370757u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax),result=left&right;logical(result,32);}
 goto L41370759;
L41370759: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370759u,cpu,fp,flags); /* jne 0x41370a98 */ if(!equal())goto L41370A98;goto L4137075F;
L4137075F: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137075Fu,cpu,fp,flags); /* mov eax, dword ptr [0x424fdd98] */ set(R::Eax,load((0x424FDD98u),4u,false));
 goto L41370764;
L41370764: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370764u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L4137076A;
L4137076A: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137076Au,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x4137076Au));
 goto L41370771;
L41370771: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370771u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41370774;
L41370774: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370774u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L4137077A;
L4137077A: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137077Au,cpu,fp,flags); /* jg 0x41370ab1 */ if(greater())goto L41370AB1;goto L41370780;
L41370780: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370780u,cpu,fp,flags); /* mov edi, dword ptr [ebp + 8] */ set(R::Edi,load((g(R::Ebp)+0x8u),4u,true));
 goto L41370783;
L41370783: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370783u,cpu,fp,flags); /* mov eax, dword ptr [0x424fddbc] */ set(R::Eax,load((0x424FDDBCu),4u,false));
 goto L41370788;
L41370788: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370788u,cpu,fp,flags); /* mov esi, dword ptr [eax + edi] */ set(R::Esi,load((g(R::Eax)+g(R::Edi)),4u,false));
 goto L4137078B;
L4137078B: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137078Bu,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L41370791;
L41370791: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370791u,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L41370797;
L41370797: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370797u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L4137079D;
L4137079D: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137079Du,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413707A3;
L413707A3: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413707A3u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413707A9;
L413707A9: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413707A9u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413707AC;
L413707AC: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413707ACu,cpu,fp,flags); /* cmp esi, 3 */ {const U left=g(R::Esi),right=0x3u;compare(left,right,32);}
 goto L413707AF;
L413707AF: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413707AFu,cpu,fp,flags); /* jne 0x41370839 */ if(!equal())goto L41370839;goto L413707B5;
L413707B5: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413707B5u,cpu,fp,flags); /* mov eax, 0xfe142412 */ set(R::Eax,0xFE142412u);
 goto L413707BA;
L413707BA: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413707BAu,cpu,fp,flags); /* sub eax, 0x4f5c8827 */ {const U left=g(R::Eax),right=0x4F5C8827u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L413707BF;
L413707BF: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413707BFu,cpu,fp,flags); /* xor eax, 0x30251977 */ {const U left=g(R::Eax),right=0x30251977u,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L413707C4;
L413707C4: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413707C4u,cpu,fp,flags); /* sub eax, 0x2bec8a03 */ {const U left=g(R::Eax),right=0x2BEC8A03u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L413707C9;
L413707C9: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413707C9u,cpu,fp,flags); /* rol eax, 0x12 */ rotate(R::Eax,0x12u,true);
 goto L413707CC;
L413707CC: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413707CCu,cpu,fp,flags); /* xor eax, 0x30eb72a5 */ {const U left=g(R::Eax),right=0x30EB72A5u,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L413707D1;
L413707D1: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413707D1u,cpu,fp,flags); /* add eax, 0x2d7147ee */ {const U left=g(R::Eax),right=0x2D7147EEu,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413707D6;
L413707D6: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413707D6u,cpu,fp,flags); /* jmp 0x413707d8 */ goto L413707D8;
L413707D8: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413707D8u,cpu,fp,flags); /* mov dword ptr [ebp - 0x20], eax */ store((g(R::Ebp)+0xFFFFFFE0u),g(R::Eax),4u,true);
 goto L413707DB;
L413707DB: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413707DBu,cpu,fp,flags); /* cmp dword ptr [ebp - 0x20], ecx */ {const U left=load((g(R::Ebp)+0xFFFFFFE0u),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L413707DE;
L413707DE: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413707DEu,cpu,fp,flags); /* je 0x4137080e */ if(!(equal()))unsupported("factor opaque alternative at413707DE");goto L4137080E;
L4137080E: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137080Eu,cpu,fp,flags); /* mov eax, 0xc7f9829 */ set(R::Eax,c.operands.instruction_operand_word(0x4137080Fu));
 goto L41370813;
L41370813: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370813u,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L41370816;
L41370816: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370816u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370817;
L41370817: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370817u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370818;
L41370818: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370818u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370819;
L41370819: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370819u,cpu,fp,flags); /* ror ebx, 0x20 */ rotate(R::Ebx,0x20u,false);
 goto L4137081C;
L4137081C: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137081Cu,cpu,fp,flags); /* ror ecx, 0x20 */ rotate(R::Ecx,0x20u,false);
 goto L4137081F;
L4137081F: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137081Fu,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L41370822;
L41370822: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370822u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370823;
L41370823: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370823u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370824;
L41370824: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370824u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370825;
L41370825: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370825u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370826;
L41370826: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370826u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370827;
L41370827: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370827u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370828;
L41370828: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370828u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370829;
L41370829: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370829u,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137082A;
L4137082A: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137082Au,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137082B;
L4137082B: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137082Bu,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137082C;
L4137082C: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137082Cu,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137082D;
L4137082D: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137082Du,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137082E;
L4137082E: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137082Eu,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137082F;
L4137082F: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137082Fu,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370830;
L41370830: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370830u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370831;
L41370831: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370831u,cpu,fp,flags); /* mov dword ptr [ebp - 0x20], eax */ store((g(R::Ebp)+0xFFFFFFE0u),g(R::Eax),4u,true);
 goto L41370834;
L41370834: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370834u,cpu,fp,flags); /* jmp 0x413708ce */ goto L413708CE;
L41370839: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370839u,cpu,fp,flags); /* mov eax, 0x894651ab */ set(R::Eax,0x894651ABu);
 goto L4137083E;
L4137083E: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137083Eu,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L41370841;
L41370841: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370841u,cpu,fp,flags); /* ror eax, 4 */ rotate(R::Eax,0x4u,false);
 goto L41370844;
L41370844: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370844u,cpu,fp,flags); /* sub eax, 0x12a8d010 */ {const U left=g(R::Eax),right=0x12A8D010u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L41370849;
L41370849: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370849u,cpu,fp,flags); /* sub eax, 0x628194e4 */ {const U left=g(R::Eax),right=0x628194E4u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L4137084E;
L4137084E: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137084Eu,cpu,fp,flags); /* add eax, 0x1821a29e */ {const U left=g(R::Eax),right=0x1821A29Eu,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41370853;
L41370853: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370853u,cpu,fp,flags); /* xor eax, 0x5b8ba2e4 */ {const U left=g(R::Eax),right=0x5B8BA2E4u,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L41370858;
L41370858: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370858u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370859;
L41370859: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370859u,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137085A;
L4137085A: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137085Au,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137085B;
L4137085B: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137085Bu,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137085C;
L4137085C: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137085Cu,cpu,fp,flags); /* mov dword ptr [ebp - 0x20], eax */ store((g(R::Ebp)+0xFFFFFFE0u),g(R::Eax),4u,true);
 goto L4137085F;
L4137085F: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137085Fu,cpu,fp,flags); /* cmp dword ptr [ebp - 0x20], ecx */ {const U left=load((g(R::Ebp)+0xFFFFFFE0u),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L41370862;
L41370862: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370862u,cpu,fp,flags); /* je 0x413708a8 */ if(!(equal()))unsupported("factor opaque alternative at41370862");goto L413708A8;
L413708A8: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708A8u,cpu,fp,flags); /* mov eax, 0xb664d7c */ set(R::Eax,c.operands.instruction_operand_word(0x413708A9u));
 goto L413708AD;
L413708AD: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708ADu,cpu,fp,flags); /* ror edx, 0x20 */ rotate(R::Edx,0x20u,false);
 goto L413708B0;
L413708B0: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708B0u,cpu,fp,flags); /* ror ecx, 0x20 */ rotate(R::Ecx,0x20u,false);
 goto L413708B3;
L413708B3: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708B3u,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L413708B6;
L413708B6: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708B6u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708B7;
L413708B7: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708B7u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708B8;
L413708B8: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708B8u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708B9;
L413708B9: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708B9u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708BA;
L413708BA: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708BAu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708BB;
L413708BB: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708BBu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708BC;
L413708BC: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708BCu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708BD;
L413708BD: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708BDu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708BE;
L413708BE: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708BEu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708BF;
L413708BF: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708BFu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708C0;
L413708C0: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708C0u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708C1;
L413708C1: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708C1u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708C2;
L413708C2: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708C2u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708C3;
L413708C3: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708C3u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708C4;
L413708C4: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708C4u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708C5;
L413708C5: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708C5u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708C6;
L413708C6: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708C6u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708C7;
L413708C7: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708C7u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708C8;
L413708C8: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708C8u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708C9;
L413708C9: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708C9u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708CA;
L413708CA: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708CAu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413708CB;
L413708CB: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708CBu,cpu,fp,flags); /* mov dword ptr [ebp - 0x20], eax */ store((g(R::Ebp)+0xFFFFFFE0u),g(R::Eax),4u,true);
 goto L413708CE;
L413708CE: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708CEu,cpu,fp,flags); /* mov ecx, dword ptr [ebp - 0x20] */ set(R::Ecx,load((g(R::Ebp)+0xFFFFFFE0u),4u,true));
 goto L413708D1;
L413708D1: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708D1u,cpu,fp,flags); /* mov dword ptr [ebp - 0x10], 0xffffffff */ store((g(R::Ebp)+0xFFFFFFF0u),0xFFFFFFFFu,4u,true);
 goto L413708D8;
L413708D8: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708D8u,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L413708DA;
L413708DA: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708DAu,cpu,fp,flags); /* call dword ptr [eax + 0x30] */ {const U table=g(R::Eax),target=load(table+0x30u,4,false);invoke(Algorithm::Float,0x413708DAu,3u,table,target);}
 goto L413708DD;
L413708DD: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708DDu,cpu,fp,flags); /* fstp dword ptr [ebp - 0x30] */ numeric(0x413708DDu,Op::Fstp32,0,0,Kind::None,(g(R::Ebp)+0xFFFFFFD0u),true,4);
 goto L413708E0;
L413708E0: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708E0u,cpu,fp,flags); /* dec ebx */ change_one(R::Ebx,false);
 goto L413708E1;
L413708E1: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708E1u,cpu,fp,flags); /* cmp ebx, 7 */ {const U left=g(R::Ebx),right=0x7u;compare(left,right,32);}
 goto L413708E4;
L413708E4: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708E4u,cpu,fp,flags); /* ja 0x413709c8 */ if(above())goto L413709C8;goto L413708EA;
L413708EA: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708EAu,cpu,fp,flags); /* movss xmm1, dword ptr [ebp - 0x30] */ xmm_load((g(R::Ebp)+0xFFFFFFD0u),1,4u,true,false);
 goto L413708EF;
L413708EF: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708EFu,cpu,fp,flags); /* jmp dword ptr [ebx*4 + 0x4206dc2c] */ switch(g(R::Ebx)){case 0:goto L41370903;case 1:case 3:case 4:case 7:goto L41370A98;case 2:goto L413709BB;case 5:case 6:goto L413708F6;default:unsupported("factor table index outside prior source bound");}
L413708F6: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708F6u,cpu,fp,flags); /* mulss xmm1, dword ptr [0x4206db58] */ numeric(0x413708F6u,Op::Mulss,1u,0u,Kind::CapturedMemory,(0x4206DB58u),false,4u);
 goto L413708FE;
L413708FE: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413708FEu,cpu,fp,flags); /* jmp 0x41370a98 */ goto L41370A98;
L41370903: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370903u,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L41370909;
L41370909: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370909u,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L4137090F;
L4137090F: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137090Fu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41370915;
L41370915: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370915u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L4137091B;
L4137091B: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137091Bu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41370921;
L41370921: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370921u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41370924;
L41370924: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370924u,cpu,fp,flags); /* cmp esi, 3 */ {const U left=g(R::Esi),right=0x3u;compare(left,right,32);}
 goto L41370927;
L41370927: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370927u,cpu,fp,flags); /* jne 0x413709d5 */ if(!equal())goto L413709D5;goto L4137092D;
L4137092D: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137092Du,cpu,fp,flags); /* mov eax, 0xf298c73f */ set(R::Eax,0xF298C73Fu);
 goto L41370932;
L41370932: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370932u,cpu,fp,flags); /* ror ecx, 0x20 */ rotate(R::Ecx,0x20u,false);
 goto L41370935;
L41370935: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370935u,cpu,fp,flags); /* ror esi, 0x20 */ rotate(R::Esi,0x20u,false);
 goto L41370938;
L41370938: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370938u,cpu,fp,flags); /* add eax, 0x5f4a1c */ {const U left=g(R::Eax),right=0x5F4A1Cu,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L4137093D;
L4137093D: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137093Du,cpu,fp,flags); /* add eax, 0x20aabc98 */ {const U left=g(R::Eax),right=0x20AABC98u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41370942;
L41370942: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370942u,cpu,fp,flags); /* xor eax, 0x52fb022 */ {const U left=g(R::Eax),right=0x52FB022u,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L41370947;
L41370947: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370947u,cpu,fp,flags); /* sub eax, 0x168d7db1 */ {const U left=g(R::Eax),right=0x168D7DB1u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L4137094C;
L4137094C: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137094Cu,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137094D;
L4137094D: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137094Du,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137094E;
L4137094E: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137094Eu,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137094F;
L4137094F: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137094Fu,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370950;
L41370950: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370950u,cpu,fp,flags); /* mov dword ptr [ebp - 0x20], eax */ store((g(R::Ebp)+0xFFFFFFE0u),g(R::Eax),4u,true);
 goto L41370953;
L41370953: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370953u,cpu,fp,flags); /* cmp dword ptr [ebp - 0x20], ecx */ {const U left=load((g(R::Ebp)+0xFFFFFFE0u),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L41370956;
L41370956: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370956u,cpu,fp,flags); /* je 0x41370990 */ if(!(equal()))unsupported("factor opaque alternative at41370956");goto L41370990;
L41370990: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370990u,cpu,fp,flags); /* mov eax, 0x8aed9011 */ set(R::Eax,c.operands.instruction_operand_word(0x41370991u));
 goto L41370995;
L41370995: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370995u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370996;
L41370996: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370996u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370997;
L41370997: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370997u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370998;
L41370998: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370998u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370999;
L41370999: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370999u,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137099A;
L4137099A: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137099Au,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137099B;
L4137099B: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137099Bu,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137099C;
L4137099C: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137099Cu,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137099D;
L4137099D: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137099Du,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137099E;
L4137099E: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137099Eu,cpu,fp,flags); /* nop  */ (void)0;
 goto L4137099F;
L4137099F: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x4137099Fu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709A0;
L413709A0: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709A0u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709A1;
L413709A1: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709A1u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709A2;
L413709A2: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709A2u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709A3;
L413709A3: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709A3u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709A4;
L413709A4: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709A4u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709A5;
L413709A5: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709A5u,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L413709A8;
L413709A8: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709A8u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709A9;
L413709A9: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709A9u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709AA;
L413709AA: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709AAu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709AB;
L413709AB: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709ABu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709AC;
L413709AC: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709ACu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709AD;
L413709AD: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709ADu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709AE;
L413709AE: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709AEu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709AF;
L413709AF: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709AFu,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709B0;
L413709B0: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709B0u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709B1;
L413709B1: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709B1u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709B2;
L413709B2: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709B2u,cpu,fp,flags); /* nop  */ (void)0;
 goto L413709B3;
L413709B3: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709B3u,cpu,fp,flags); /* mov dword ptr [ebp - 0x20], eax */ store((g(R::Ebp)+0xFFFFFFE0u),g(R::Eax),4u,true);
 goto L413709B6;
L413709B6: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709B6u,cpu,fp,flags); /* jmp 0x41370a4b */ goto L41370A4B;
L413709BB: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709BBu,cpu,fp,flags); /* mulss xmm1, dword ptr [0x4206db5c] */ numeric(0x413709BBu,Op::Mulss,1u,0u,Kind::CapturedMemory,(0x4206DB5Cu),false,4u);
 goto L413709C3;
L413709C3: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709C3u,cpu,fp,flags); /* jmp 0x41370a98 */ goto L41370A98;
L413709C8: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709C8u,cpu,fp,flags); /* movss xmm1, dword ptr [0x4205a554] */ xmm_load((0x4205A554u),1,4u,false,false);
 goto L413709D0;
L413709D0: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709D0u,cpu,fp,flags); /* jmp 0x41370a98 */ goto L41370A98;
L413709D5: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709D5u,cpu,fp,flags); /* mov eax, 0xd7ef8b2d */ set(R::Eax,0xD7EF8B2Du);
 goto L413709DA;
L413709DA: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709DAu,cpu,fp,flags); /* ror edx, 0x20 */ rotate(R::Edx,0x20u,false);
 goto L413709DD;
L413709DD: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709DDu,cpu,fp,flags); /* ror eax, 0xf */ rotate(R::Eax,0xFu,false);
 goto L413709E0;
L413709E0: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709E0u,cpu,fp,flags); /* rol eax, 0x17 */ rotate(R::Eax,0x17u,true);
 goto L413709E3;
L413709E3: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709E3u,cpu,fp,flags); /* ror eax, 0x10 */ rotate(R::Eax,0x10u,false);
 goto L413709E6;
L413709E6: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709E6u,cpu,fp,flags); /* rol eax, 0x1c */ rotate(R::Eax,0x1Cu,true);
 goto L413709E9;
L413709E9: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709E9u,cpu,fp,flags); /* rol eax, 7 */ rotate(R::Eax,0x7u,true);
 goto L413709EC;
L413709EC: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709ECu,cpu,fp,flags); /* sub eax, 0x69197050 */ {const U left=g(R::Eax),right=0x69197050u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L413709F1;
L413709F1: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709F1u,cpu,fp,flags); /* xor eax, 0x5a60c29 */ {const U left=g(R::Eax),right=0x5A60C29u,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L413709F6;
L413709F6: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709F6u,cpu,fp,flags); /* jmp 0x413709f8 */ goto L413709F8;
L413709F8: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709F8u,cpu,fp,flags); /* mov dword ptr [ebp - 0x20], eax */ store((g(R::Ebp)+0xFFFFFFE0u),g(R::Eax),4u,true);
 goto L413709FB;
L413709FB: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709FBu,cpu,fp,flags); /* cmp dword ptr [ebp - 0x20], ecx */ {const U left=load((g(R::Ebp)+0xFFFFFFE0u),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L413709FE;
L413709FE: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x413709FEu,cpu,fp,flags); /* je 0x41370a25 */ if(!(equal()))unsupported("factor opaque alternative at413709FE");goto L41370A25;
L41370A25: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A25u,cpu,fp,flags); /* mov eax, 0xdfd2adef */ set(R::Eax,c.operands.instruction_operand_word(0x41370A26u));
 goto L41370A2A;
L41370A2A: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A2Au,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A2B;
L41370A2B: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A2Bu,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A2C;
L41370A2C: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A2Cu,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A2D;
L41370A2D: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A2Du,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A2E;
L41370A2E: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A2Eu,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A2F;
L41370A2F: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A2Fu,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L41370A32;
L41370A32: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A32u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A33;
L41370A33: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A33u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A34;
L41370A34: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A34u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A35;
L41370A35: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A35u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A36;
L41370A36: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A36u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A37;
L41370A37: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A37u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A38;
L41370A38: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A38u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A39;
L41370A39: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A39u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A3A;
L41370A3A: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A3Au,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A3B;
L41370A3B: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A3Bu,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A3C;
L41370A3C: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A3Cu,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A3D;
L41370A3D: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A3Du,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A3E;
L41370A3E: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A3Eu,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A3F;
L41370A3F: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A3Fu,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A40;
L41370A40: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A40u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A41;
L41370A41: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A41u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A42;
L41370A42: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A42u,cpu,fp,flags); /* nop  */ (void)0;
 goto L41370A43;
L41370A43: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A43u,cpu,fp,flags); /* ror ebx, 0x20 */ rotate(R::Ebx,0x20u,false);
 goto L41370A46;
L41370A46: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A46u,cpu,fp,flags); /* jmp 0x41370a48 */ goto L41370A48;
L41370A48: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A48u,cpu,fp,flags); /* mov dword ptr [ebp - 0x20], eax */ store((g(R::Ebp)+0xFFFFFFE0u),g(R::Eax),4u,true);
 goto L41370A4B;
L41370A4B: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A4Bu,cpu,fp,flags); /* mov ecx, dword ptr [ebp - 0x20] */ set(R::Ecx,load((g(R::Ebp)+0xFFFFFFE0u),4u,true));
 goto L41370A4E;
L41370A4E: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A4Eu,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L41370A50;
L41370A50: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A50u,cpu,fp,flags); /* call dword ptr [eax + 0x30] */ {const U table=g(R::Eax),target=load(table+0x30u,4,false);invoke(Algorithm::Float,0x41370A50u,3u,table,target);}
 goto L41370A53;
L41370A53: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A53u,cpu,fp,flags); /* fstp dword ptr [ebp - 0x2c] */ numeric(0x41370A53u,Op::Fstp32,0,0,Kind::None,(g(R::Ebp)+0xFFFFFFD4u),true,4);
 goto L41370A56;
L41370A56: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A56u,cpu,fp,flags); /* movss xmm1, dword ptr [ebp - 0x2c] */ xmm_load((g(R::Ebp)+0xFFFFFFD4u),1,4u,true,false);
 goto L41370A5B;
L41370A5B: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A5Bu,cpu,fp,flags); /* mov eax, dword ptr [0x42500884] */ set(R::Eax,load((0x42500884u),4u,false));
 goto L41370A60;
L41370A60: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A60u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41370A66;
L41370A66: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A66u,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41370A66u));
 goto L41370A6D;
L41370A6D: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A6Du,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41370A70;
L41370A70: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A70u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L41370A76;
L41370A76: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A76u,cpu,fp,flags); /* jg 0x41370b4b */ if(greater())goto L41370B4B;goto L41370A7C;
L41370A7C: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A7Cu,cpu,fp,flags); /* movss xmm0, dword ptr [ebp + 0x10] */ xmm_load((g(R::Ebp)+0x10u),0,4u,true,false);
 goto L41370A81;
L41370A81: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A81u,cpu,fp,flags); /* mov eax, dword ptr [0x42500850] */ set(R::Eax,load((0x42500850u),4u,false));
 goto L41370A86;
L41370A86: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A86u,cpu,fp,flags); /* cmp byte ptr [eax + edi], 0 */ {const U left=load((g(R::Eax)+g(R::Edi)),1u,false),right=0x0u;compare(left,right,8);}
 goto L41370A8A;
L41370A8A: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A8Au,cpu,fp,flags); /* je 0x41370a94 */ if(equal())goto L41370A94;goto L41370A8C;
L41370A8C: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A8Cu,cpu,fp,flags); /* mulss xmm1, dword ptr [0x4205a518] */ numeric(0x41370A8Cu,Op::Mulss,1u,0u,Kind::CapturedMemory,(0x4205A518u),false,4u);
 goto L41370A94;
L41370A94: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A94u,cpu,fp,flags); /* mulss xmm1, xmm0 */ numeric(0x41370A94u,Op::Mulss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41370A98;
L41370A98: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A98u,cpu,fp,flags); /* mov eax, dword ptr [ebp - 0x18] */ set(R::Eax,load((g(R::Ebp)+0xFFFFFFE8u),4u,true));
 goto L41370A9B;
L41370A9B: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370A9Bu,cpu,fp,flags); /* mov dword ptr fs:[0], eax */ cpu.define_exception_chain_head(g(R::Eax));
 goto L41370AA1;
L41370AA1: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AA1u,cpu,fp,flags); /* movss dword ptr [ebp - 0x28], xmm1 */ xmm_store((g(R::Ebp)+0xFFFFFFD8u),1,4u,true,false);
 goto L41370AA6;
L41370AA6: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AA6u,cpu,fp,flags); /* fld dword ptr [ebp - 0x28] */ numeric(0x41370AA6u,Op::Fld32,0,0,Kind::CapturedMemory,(g(R::Ebp)+0xFFFFFFD8u),true,4);
 goto L41370AA9;
L41370AA9: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AA9u,cpu,fp,flags); /* add esp, 0x24 */ {const U left=g(R::Esp),right=0x24u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41370AAC;
L41370AAC: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AACu,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L41370AAD;
L41370AAD: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AADu,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
 goto L41370AAE;
L41370AAE: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AAEu,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());
 goto L41370AAF;
L41370AAF: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AAFu,cpu,fp,flags); /* pop ebp */ set(R::Ebp,cpu.pop_word());
 goto L41370AB0;
L41370AB0: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AB0u,cpu,fp,flags); /* ret  */ cpu.return_from_closed(parent.return_eip,0);return;
L41370AB1: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AB1u,cpu,fp,flags); /* push 0x424fdd98 */ cpu.push_word(0x424FDD98u);
 goto L41370AB6;
L41370AB6: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AB6u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41370AB6u);
 goto L41370ABB;
L41370ABB: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370ABBu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41370ABE;
L41370ABE: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370ABEu,cpu,fp,flags); /* cmp dword ptr [0x424fdd98], -1 */ {const U left=load((0x424FDD98u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41370AC5;
L41370AC5: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AC5u,cpu,fp,flags); /* jne 0x41370780 */ if(!equal())goto L41370780;goto L41370ACB;
L41370ACB: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370ACBu,cpu,fp,flags); /* mov eax, dword ptr [0x424b1c50] */ set(R::Eax,load((0x424B1C50u),4u,false));
 goto L41370AD0;
L41370AD0: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AD0u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41370AD6;
L41370AD6: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AD6u,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41370AD6u));
 goto L41370ADD;
L41370ADD: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370ADDu,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41370AE0;
L41370AE0: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AE0u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L41370AE6;
L41370AE6: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AE6u,cpu,fp,flags); /* jg 0x41370c00 */ if(greater())goto L41370C00;goto L41370AEC;
L41370AEC: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AECu,cpu,fp,flags); /* mov dword ptr [ebp - 0x10], 0 */ store((g(R::Ebp)+0xFFFFFFF0u),0x0u,4u,true);
 goto L41370AF3;
L41370AF3: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AF3u,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
 goto L41370AF8;
L41370AF8: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AF8u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L41370AFA;
L41370AFA: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AFAu,cpu,fp,flags); /* push 0x44294a51 */ cpu.push_word(0x44294A51u);
 goto L41370AFF;
L41370AFF: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370AFFu,cpu,fp,flags); /* push 0x66a47c54 */ cpu.push_word(0x66A47C54u);
 goto L41370B04;
L41370B04: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B04u,cpu,fp,flags); /* call 0x41b89800 */ invoke(Algorithm::Property,0x41370B04u);
 goto L41370B09;
L41370B09: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B09u,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
 goto L41370B0F;
L41370B0F: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B0Fu,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ {const U left=g(R::Ecx),right=0xFFFEDEFEu;compare(left,right,32);}
 goto L41370B15;
L41370B15: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B15u,cpu,fp,flags); /* ja 0x41370b31 */ if(!(above()))unsupported("factor opaque alternative at41370B15");goto L41370B31;
L41370B31: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B31u,cpu,fp,flags); /* mov dword ptr [0x424fddbc], eax */ store((0x424FDDBCu),g(R::Eax),4u,false);
 goto L41370B36;
L41370B36: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B36u,cpu,fp,flags); /* push 0x424fdd98 */ cpu.push_word(0x424FDD98u);
 goto L41370B3B;
L41370B3B: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B3Bu,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41370B3Bu);
 goto L41370B40;
L41370B40: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B40u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41370B43;
L41370B43: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B43u,cpu,fp,flags); /* mov ebx, dword ptr [ebp + 0xc] */ set(R::Ebx,load((g(R::Ebp)+0xCu),4u,true));
 goto L41370B46;
L41370B46: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B46u,cpu,fp,flags); /* jmp 0x41370780 */ goto L41370780;
L41370B4B: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B4Bu,cpu,fp,flags); /* push 0x42500884 */ cpu.push_word(0x42500884u);
 goto L41370B50;
L41370B50: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B50u,cpu,fp,flags); /* movss dword ptr [ebp - 0x24], xmm1 */ xmm_store((g(R::Ebp)+0xFFFFFFDCu),1,4u,true,false);
 goto L41370B55;
L41370B55: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B55u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41370B55u);
 goto L41370B5A;
L41370B5A: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B5Au,cpu,fp,flags); /* movss xmm1, dword ptr [ebp - 0x24] */ xmm_load((g(R::Ebp)+0xFFFFFFDCu),1,4u,true,false);
 goto L41370B5F;
L41370B5F: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B5Fu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41370B62;
L41370B62: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B62u,cpu,fp,flags); /* cmp dword ptr [0x42500884], -1 */ {const U left=load((0x42500884u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41370B69;
L41370B69: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B69u,cpu,fp,flags); /* jne 0x41370a7c */ if(!equal())goto L41370A7C;goto L41370B6F;
L41370B6F: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B6Fu,cpu,fp,flags); /* mov eax, dword ptr [0x424b1c50] */ set(R::Eax,load((0x424B1C50u),4u,false));
 goto L41370B74;
L41370B74: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B74u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41370B7A;
L41370B7A: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B7Au,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41370B7Au));
 goto L41370B81;
L41370B81: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B81u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41370B84;
L41370B84: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B84u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L41370B8A;
L41370B8A: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B8Au,cpu,fp,flags); /* jg 0x41370c57 */ if(greater())goto L41370C57;goto L41370B90;
L41370B90: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B90u,cpu,fp,flags); /* mov dword ptr [ebp - 0x10], 1 */ store((g(R::Ebp)+0xFFFFFFF0u),0x1u,4u,true);
 goto L41370B97;
L41370B97: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B97u,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
 goto L41370B9C;
L41370B9C: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B9Cu,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L41370B9E;
L41370B9E: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370B9Eu,cpu,fp,flags); /* push 0x358ec3ad */ cpu.push_word(0x358EC3ADu);
 goto L41370BA3;
L41370BA3: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370BA3u,cpu,fp,flags); /* push 0x72822e7f */ cpu.push_word(0x72822E7Fu);
 goto L41370BA8;
L41370BA8: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370BA8u,cpu,fp,flags); /* call 0x41b89800 */ invoke(Algorithm::Property,0x41370BA8u);
 goto L41370BAD;
L41370BAD: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370BADu,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
 goto L41370BB3;
L41370BB3: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370BB3u,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ {const U left=g(R::Ecx),right=0xFFFEDEFEu;compare(left,right,32);}
 goto L41370BB9;
L41370BB9: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370BB9u,cpu,fp,flags); /* ja 0x41370be1 */ if(!(above()))unsupported("factor opaque alternative at41370BB9");goto L41370BE1;
L41370BE1: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370BE1u,cpu,fp,flags); /* mov dword ptr [0x42500850], eax */ store((0x42500850u),g(R::Eax),4u,false);
 goto L41370BE6;
L41370BE6: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370BE6u,cpu,fp,flags); /* push 0x42500884 */ cpu.push_word(0x42500884u);
 goto L41370BEB;
L41370BEB: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370BEBu,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41370BEBu);
 goto L41370BF0;
L41370BF0: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370BF0u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41370BF3;
L41370BF3: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370BF3u,cpu,fp,flags); /* mov edi, dword ptr [ebp + 8] */ set(R::Edi,load((g(R::Ebp)+0x8u),4u,true));
 goto L41370BF6;
L41370BF6: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370BF6u,cpu,fp,flags); /* movss xmm1, dword ptr [ebp - 0x24] */ xmm_load((g(R::Ebp)+0xFFFFFFDCu),1,4u,true,false);
 goto L41370BFB;
L41370BFB: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370BFBu,cpu,fp,flags); /* jmp 0x41370a7c */ goto L41370A7C;
L41370C00: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C00u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41370C05;
L41370C05: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C05u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41370C05u);
 goto L41370C0A;
L41370C0A: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C0Au,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41370C0D;
L41370C0D: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C0Du,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ {const U left=load((0x424B1C50u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41370C14;
L41370C14: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C14u,cpu,fp,flags); /* jne 0x41370aec */ if(!equal())goto L41370AEC;goto L41370C1A;
L41370C1A: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C1Au,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
 goto L41370C24;
L41370C24: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C24u,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
 goto L41370C2E;
L41370C2E: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C2Eu,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
 goto L41370C38;
L41370C38: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C38u,cpu,fp,flags); /* push 0x412e8b30 */ cpu.push_word(0x412E8B30u);
 goto L41370C3D;
L41370C3D: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C3Du,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x41370C3Du);
 goto L41370C42;
L41370C42: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C42u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41370C45;
L41370C45: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C45u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41370C4A;
L41370C4A: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C4Au,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41370C4Au);
 goto L41370C4F;
L41370C4F: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C4Fu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41370C52;
L41370C52: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C52u,cpu,fp,flags); /* jmp 0x41370aec */ goto L41370AEC;
L41370C57: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C57u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41370C5C;
L41370C5C: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C5Cu,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41370C5Cu);
 goto L41370C61;
L41370C61: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C61u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41370C64;
L41370C64: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C64u,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ {const U left=load((0x424B1C50u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41370C6B;
L41370C6B: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C6Bu,cpu,fp,flags); /* jne 0x41370b90 */ if(!equal())goto L41370B90;goto L41370C71;
L41370C71: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C71u,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
 goto L41370C7B;
L41370C7B: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C7Bu,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
 goto L41370C85;
L41370C85: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C85u,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
 goto L41370C8F;
L41370C8F: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C8Fu,cpu,fp,flags); /* push 0x412e8b30 */ cpu.push_word(0x412E8B30u);
 goto L41370C94;
L41370C94: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C94u,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x41370C94u);
 goto L41370C99;
L41370C99: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C99u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41370C9C;
L41370C9C: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370C9Cu,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41370CA1;
L41370CA1: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370CA1u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41370CA1u);
 goto L41370CA6;
L41370CA6: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370CA6u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41370CA9;
L41370CA9: FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(0x41370CA9u,cpu,fp,flags); /* jmp 0x41370b90 */ goto L41370B90;
 }
};
}
void calculate_point_scalar_factor_41370710_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,PointScalarFactorSharedNativeComponents& c,const PointScalarFactorSharedNativeOrigins& origins){FactorSource(call,cpu,fp,flags,c,origins).run();}
}
