#include "fc/candidate_relation_shared_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_resource_native.hpp"
#include "fc/candidate_property_lookup_native.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#include <optional>
#ifndef FC_RELATION_SHARED_NATIVE_TRACE
#define FC_RELATION_SHARED_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
enum class Algorithm {Integer,Network,Index,FindVariable,Formatter,Header,Footer,Atexit,Property};
class RelationSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
 CandidateNativeConditionState& flags;CandidateRelationSharedNativeComponents& c;
 std::optional<U> final_integer_table;
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U a,U n,bool stack){const auto bytes=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(bytes.size()!=n)unsupported("candidate relation short integer operand");U value=0;for(U i=0;i<n;++i)value|=U(bytes[i])<<(i*8);return value;}
 void store(U a,U value,U n,bool stack){std::array<std::uint8_t,4> bytes{};for(U i=0;i<n;++i)bytes[i]=static_cast<std::uint8_t>(value>>(i*8));if(stack)cpu.write_stack_bytes(a,{bytes.data(),n});else cpu.storage().write_bytes(a,{bytes.data(),n});}
 void arithmetic(U a,U b,U result,bool addition,U width=32,U borrow=0,U written=All){const U mask=width==32?0xFFFFFFFFu:((U(1)<<width)-1),sign=U(1)<<(width-1);a&=mask;b&=mask;result&=mask;const bool carry=addition?W(a)+b>mask:W(a)<W(b)+borrow;const bool overflow=addition?((~(a^b)&(a^result)&sign)!=0):(((a^b)&(a^result)&sign)!=0);const U value=(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|((result&sign)?SF:0)|((a^b^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0);flags.apply({written,value&written,0});}
 void compare(U a,U b,U width){arithmetic(a,b,a-b,false,width);}
 void logical(U value,U width=32){value&=width==32?0xFFFFFFFFu:((U(1)<<width)-1);const U sign=U(1)<<(width-1);flags.apply({All&~AF,(value==0?ZF:0)|((value&sign)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});}
 void rotate(R r,U count,bool left){count&=31;if(!count)return;const U value=g(r),result=left?std::rotl(value,static_cast<int>(count)):std::rotr(value,static_cast<int>(count));set(r,result);flags.apply({count==1?CF|OF:CF,(left?(result&1u):((result>>31)&1u))|(count==1?((left?((result>>31)^(result&1u)):((result>>31)^((result>>30)&1u)))<<11):0),count==1?0:OF});}
 bool equal(){return flags.read(ZF)!=0;}bool above(){return flags.read(CF|ZF)==0;}bool below(){return flags.read(CF)!=0;}bool below_equal(){return flags.read(CF|ZF)!=0;}bool sign(){return flags.read(SF)!=0;}bool greater(){const U f=flags.read(ZF|SF|OF);return !(f&ZF)&&bool(f&SF)==bool(f&OF);}bool greater_equal(){const U f=flags.read(SF|OF);return bool(f&SF)==bool(f&OF);}bool less_equal(){const U f=flags.read(ZF|SF|OF);return bool(f&ZF)||bool(f&SF)!=bool(f&OF);}
 static Key xmm(U index){return {Field::XmmRegister,static_cast<std::uint8_t>(index)};}
 static void aligned(U a){if(a&15u)unsupported("relation MOVAPS memory requires16-byte alignment");}
 void load_xmm(U a,U destination,bool stack){aligned(a);const auto bytes=stack?cpu.read_stack_bytes(a,16):cpu.storage().read_bytes(a,16);if(bytes.size()!=16)unsupported("relation short SIMD operand");fp.write_field(xmm(destination),0,bytes);}
 void store_xmm(U a,U source,bool stack){aligned(a);const auto bytes=fp.read_field(xmm(source),0,16);if(stack)cpu.write_stack_bytes(a,{bytes.bytes.data(),16});else cpu.storage().write_bytes(a,{bytes.bytes.data(),16});}
 void zero_xmm(U destination){std::array<std::uint8_t,16> zero{};fp.write_field(xmm(destination),0,zero);}
 void xor_xmm_memory(U destination,U address,bool stack){if(address&15u)unsupported("relation legacy XORPS memory requires16-byte alignment");const auto right=stack?cpu.read_stack_bytes(address,16):cpu.storage().read_bytes(address,16);if(right.size()!=16)unsupported("relation short XORPS operand");const auto left=fp.read_field(xmm(destination),0,16);std::array<std::uint8_t,16> result{};for(U n=0;n<16;++n)result[n]=std::uint8_t(left.bytes[n]^right[n]);fp.write_field(xmm(destination),0,result);}
 void invoke(Algorithm algorithm,U site,U size=5,U table=0,U target=0){const auto child=cpu.begin_call(site,size);
  if(algorithm==Algorithm::Property){lookup_property_41b89800_with_abi_ordinary(child,cpu,flags);return;}
  CandidateNativeOpaqueFpCall joint(child,cpu,fp,flags);CandidateNativePrimitiveEntry entry(child,cpu);const auto& before=joint.context().entry_fp;
  switch(algorithm){
   case Algorithm::Integer:c.effects.integer_virtual34_from_target(entry,before,table,target);break;
   case Algorithm::Network:c.effects.network_virtual24_from_target(entry,before,table,target);break;
   case Algorithm::Index:c.effects.index_virtual28_from_target(entry,before,table,target);break;
   case Algorithm::FindVariable:c.effects.find_variable_virtual40_from_target(entry,before,table,target);break;
   case Algorithm::Formatter:c.effects.diagnostic_formatter_41bc0660(entry,before);break;
   case Algorithm::Header:c.crt.thread_header_41da7c6a(entry,before);break;
   case Algorithm::Footer:c.crt.thread_footer_41da7ce4(entry,before);break;
   case Algorithm::Atexit:c.effects.register_atexit_41da7e9b(entry,before);break;
   case Algorithm::Property:unsupported("relation property child must enter source");
  }joint.complete();}
public:
 RelationSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateRelationSharedNativeComponents& c):parent(call),cpu(cpu),fp(fp),flags(flags),c(c){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("relation entry ESP differs from issued CALL");}
 void run(){goto L41B70A30;
L41B70A30: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A30u,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L41B70A31;
L41B70A31: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A31u,cpu,fp,flags); /* mov ebp, esp */ cpu.reg(R::Ebp)=cpu.reg(R::Esp);
 goto L41B70A33;
L41B70A33: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A33u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L41B70A34;
L41B70A34: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A34u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L41B70A35;
L41B70A35: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A35u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L41B70A36;
L41B70A36: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A36u,cpu,fp,flags); /* and esp, 0xfffffff0 */ {const U left=g(R::Esp),right=0xFFFFFFF0u,result=left&right;set(R::Esp,result);logical(result,32);}
 goto L41B70A39;
L41B70A39: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A39u,cpu,fp,flags); /* sub esp, 0xb0 */ {const U left=g(R::Esp),right=0xB0u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L41B70A3F;
L41B70A3F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A3Fu,cpu,fp,flags); /* mov esi, esp */ cpu.reg(R::Esi)=cpu.reg(R::Esp);
 goto L41B70A41;
L41B70A41: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A41u,cpu,fp,flags); /* mov dword ptr [esi + 0x98], ebp */ store((g(R::Esi)+0x98u),g(R::Ebp),4u,true);
 goto L41B70A47;
L41B70A47: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A47u,cpu,fp,flags); /* mov edi, dword ptr [ebp + 8] */ set(R::Edi,load((g(R::Ebp)+0x8u),4u,true));
 goto L41B70A4A;
L41B70A4A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A4Au,cpu,fp,flags); /* mov dword ptr [esi + 0x9c], esp */ store((g(R::Esi)+0x9Cu),g(R::Esp),4u,true);
 goto L41B70A50;
L41B70A50: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A50u,cpu,fp,flags); /* mov dword ptr [esi + 0xa8], 0xffffffff */ store((g(R::Esi)+0xA8u),0xFFFFFFFFu,4u,true);
 goto L41B70A5A;
L41B70A5A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A5Au,cpu,fp,flags); /* lea eax, [esi + 0xa0] */ set(R::Eax,(g(R::Esi)+0xA0u));
 goto L41B70A60;
L41B70A60: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A60u,cpu,fp,flags); /* mov dword ptr [esi + 0xa4], 0x41b70a20 */ store((g(R::Esi)+0xA4u),0x41B70A20u,4u,true);
 goto L41B70A6A;
L41B70A6A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A6Au,cpu,fp,flags); /* mov edx, dword ptr fs:[0] */ set(R::Edx,cpu.exception_chain_head());
 goto L41B70A71;
L41B70A71: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A71u,cpu,fp,flags); /* mov dword ptr [esi + 0xa0], edx */ store((g(R::Esi)+0xA0u),g(R::Edx),4u,true);
 goto L41B70A77;
L41B70A77: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A77u,cpu,fp,flags); /* mov dword ptr fs:[0], eax */ cpu.define_exception_chain_head(g(R::Eax));
 goto L41B70A7D;
L41B70A7D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A7Du,cpu,fp,flags); /* test edi, edi */ {const U left=g(R::Edi),right=g(R::Edi),result=left&right;logical(result,32);}
 goto L41B70A7F;
L41B70A7F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A7Fu,cpu,fp,flags); /* je 0x41b711c6 */ if(equal())goto L41B711C6;goto L41B70A85;
L41B70A85: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A85u,cpu,fp,flags); /* mov bl, 1 */ cpu.reg(R::Ebx).write_masked(0xFFu,(0x1u));
 goto L41B70A87;
L41B70A87: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A87u,cpu,fp,flags); /* cmp ecx, edi */ {const U left=g(R::Ecx),right=g(R::Edi);compare(left,right,32);}
 goto L41B70A89;
L41B70A89: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A89u,cpu,fp,flags); /* je 0x41b71239 */ if(equal())goto L41B71239;goto L41B70A8F;
L41B70A8F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A8Fu,cpu,fp,flags); /* mov dword ptr [esi + 0x6c], ecx */ store((g(R::Esi)+0x6Cu),g(R::Ecx),4u,true);
 goto L41B70A92;
L41B70A92: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A92u,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L41B70A98;
L41B70A98: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A98u,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L41B70A9E;
L41B70A9E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70A9Eu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41B70AA4;
L41B70AA4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70AA4u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41B70AAA;
L41B70AAA: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70AAAu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41B70AB0;
L41B70AB0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70AB0u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41B70AB3;
L41B70AB3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70AB3u,cpu,fp,flags); /* mov eax, 0xd5d48e3f */ set(R::Eax,0xD5D48E3Fu);
 goto L41B70AB8;
L41B70AB8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70AB8u,cpu,fp,flags); /* add eax, 0x1849166a */ {const U left=g(R::Eax),right=0x1849166Au,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41B70ABD;
L41B70ABD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70ABDu,cpu,fp,flags); /* rol eax, 0xc */ rotate(R::Eax,0xCu,true);
 goto L41B70AC0;
L41B70AC0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70AC0u,cpu,fp,flags); /* xor eax, 0x620807fd */ {const U left=g(R::Eax),right=0x620807FDu,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L41B70AC5;
L41B70AC5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70AC5u,cpu,fp,flags); /* ror eax, 0x14 */ rotate(R::Eax,0x14u,false);
 goto L41B70AC8;
L41B70AC8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70AC8u,cpu,fp,flags); /* ror eax, 0x1b */ rotate(R::Eax,0x1Bu,false);
 goto L41B70ACB;
L41B70ACB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70ACBu,cpu,fp,flags); /* ror eax, 0x18 */ rotate(R::Eax,0x18u,false);
 goto L41B70ACE;
L41B70ACE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70ACEu,cpu,fp,flags); /* xor eax, 0x39708512 */ {const U left=g(R::Eax),right=0x39708512u,result=left^right;set(R::Eax,result);logical(result,32);}
 goto L41B70AD3;
L41B70AD3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70AD3u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70AD4;
L41B70AD4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70AD4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70AD5;
L41B70AD5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70AD5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70AD6;
L41B70AD6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70AD6u,cpu,fp,flags); /* mov dword ptr [esi], eax */ store((g(R::Esi)),g(R::Eax),4u,true);
 goto L41B70AD8;
L41B70AD8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70AD8u,cpu,fp,flags); /* cmp dword ptr [esi], ecx */ {const U left=load((g(R::Esi)),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L41B70ADA;
L41B70ADA: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70ADAu,cpu,fp,flags); /* je 0x41b70b13 */ if(!(equal()))unsupported("relation opaque alternative at41B70ADA");goto L41B70B13;
L41B70B13: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B13u,cpu,fp,flags); /* mov eax, 0x3fb92736 */ set(R::Eax,c.operands.instruction_operand_word(0x41B70B14u));
 goto L41B70B18;
L41B70B18: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B18u,cpu,fp,flags); /* ror edx, 0x20 */ rotate(R::Edx,0x20u,false);
 goto L41B70B1B;
L41B70B1B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B1Bu,cpu,fp,flags); /* ror edx, 0x20 */ rotate(R::Edx,0x20u,false);
 goto L41B70B1E;
L41B70B1E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B1Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B1F;
L41B70B1F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B1Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B20;
L41B70B20: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B20u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B21;
L41B70B21: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B21u,cpu,fp,flags); /* ror edx, 0x20 */ rotate(R::Edx,0x20u,false);
 goto L41B70B24;
L41B70B24: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B24u,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L41B70B27;
L41B70B27: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B27u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B28;
L41B70B28: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B28u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B29;
L41B70B29: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B29u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B2A;
L41B70B2A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B2Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B2B;
L41B70B2B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B2Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B2C;
L41B70B2C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B2Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B2D;
L41B70B2D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B2Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B2E;
L41B70B2E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B2Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B2F;
L41B70B2F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B2Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B30;
L41B70B30: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B30u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B31;
L41B70B31: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B31u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B32;
L41B70B32: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B32u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B33;
L41B70B33: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B33u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B34;
L41B70B34: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B34u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B35;
L41B70B35: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B35u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B70B36;
L41B70B36: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B36u,cpu,fp,flags); /* mov dword ptr [esi], eax */ store((g(R::Esi)),g(R::Eax),4u,true);
 goto L41B70B38;
L41B70B38: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B38u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B70B3A;
L41B70B3A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B3Au,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L41B70B3C;
L41B70B3C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B3Cu,cpu,fp,flags); /* call dword ptr [eax + 0x34] */ {const U table=g(R::Eax),target=load(table+0x34u,4,false);invoke(Algorithm::Integer,0x41B70B3Cu,3u,table,target);}
 goto L41B70B3F;
L41B70B3F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B3Fu,cpu,fp,flags); /* cmp eax, 6 */ {const U left=g(R::Eax),right=0x6u;compare(left,right,32);}
 goto L41B70B42;
L41B70B42: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B42u,cpu,fp,flags); /* jne 0x41b70ba7 */ if(!equal())goto L41B70BA7;goto L41B70B44;
L41B70B44: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B44u,cpu,fp,flags); /* mov eax, dword ptr [0x42515d90] */ set(R::Eax,load((0x42515D90u),4u,false));
 goto L41B70B49;
L41B70B49: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B49u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41B70B4F;
L41B70B4F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B4Fu,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B70B4Fu));
 goto L41B70B56;
L41B70B56: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B56u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41B70B59;
L41B70B59: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B59u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L41B70B5F;
L41B70B5F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B5Fu,cpu,fp,flags); /* jg 0x41b71251 */ if(greater())goto L41B71251;goto L41B70B65;
L41B70B65: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B65u,cpu,fp,flags); /* mov eax, dword ptr [0x42515db0] */ set(R::Eax,load((0x42515DB0u),4u,false));
 goto L41B70B6A;
L41B70B6A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B6Au,cpu,fp,flags); /* mov edi, dword ptr [eax + edi] */ set(R::Edi,load((g(R::Eax)+g(R::Edi)),4u,false));
 goto L41B70B6D;
L41B70B6D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B6Du,cpu,fp,flags); /* cmp edi, -1 */ {const U left=g(R::Edi),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B70B70;
L41B70B70: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B70u,cpu,fp,flags); /* je 0x41b711c6 */ if(equal())goto L41B711C6;goto L41B70B76;
L41B70B76: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B76u,cpu,fp,flags); /* mov eax, dword ptr [0x42515d90] */ set(R::Eax,load((0x42515D90u),4u,false));
 goto L41B70B7B;
L41B70B7B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B7Bu,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41B70B81;
L41B70B81: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B81u,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B70B81u));
 goto L41B70B88;
L41B70B88: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B88u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41B70B8B;
L41B70B8B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B8Bu,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L41B70B91;
L41B70B91: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B91u,cpu,fp,flags); /* jg 0x41b712ef */ if(greater())goto L41B712EF;goto L41B70B97;
L41B70B97: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B97u,cpu,fp,flags); /* mov eax, dword ptr [0x42515db0] */ set(R::Eax,load((0x42515DB0u),4u,false));
 goto L41B70B9C;
L41B70B9C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B9Cu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x6c] */ set(R::Ecx,load((g(R::Esi)+0x6Cu),4u,true));
 goto L41B70B9F;
L41B70B9F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70B9Fu,cpu,fp,flags); /* cmp edi, dword ptr [eax + ecx] */ {const U left=g(R::Edi),right=load((g(R::Eax)+g(R::Ecx)),4u,false);compare(left,right,32);}
 goto L41B70BA2;
L41B70BA2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BA2u,cpu,fp,flags); /* jmp 0x41b71236 */ goto L41B71236;
L41B70BA7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BA7u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x6c] */ set(R::Eax,load((g(R::Esi)+0x6Cu),4u,true));
 goto L41B70BAA;
L41B70BAA: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BAAu,cpu,fp,flags); /* lea edi, [eax + 8] */ set(R::Edi,(g(R::Eax)+0x8u));
 goto L41B70BAD;
L41B70BAD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BADu,cpu,fp,flags); /* mov eax, dword ptr [eax + 8] */ set(R::Eax,load((g(R::Eax)+0x8u),4u,false));
 goto L41B70BB0;
L41B70BB0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BB0u,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L41B70BB2;
L41B70BB2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BB2u,cpu,fp,flags); /* call dword ptr [eax + 0x24] */ {const U table=g(R::Eax),target=load(table+0x24u,4,false);invoke(Algorithm::Network,0x41B70BB2u,3u,table,target);}
 goto L41B70BB5;
L41B70BB5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BB5u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41B70BBB;
L41B70BBB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BBBu,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B70BBBu));
 goto L41B70BC2;
L41B70BC2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BC2u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41B70BC5;
L41B70BC5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BC5u,cpu,fp,flags); /* mov ecx, dword ptr [ecx + 8] */ set(R::Ecx,load((g(R::Ecx)+0x8u),4u,false));
 goto L41B70BCB;
L41B70BCB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BCBu,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu)),result=left&right;logical(result,8);}
 goto L41B70BCD;
L41B70BCD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BCDu,cpu,fp,flags); /* je 0x41b711ca */ if(equal())goto L41B711CA;goto L41B70BD3;
L41B70BD3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BD3u,cpu,fp,flags); /* cmp dword ptr [0x42515ce0], ecx */ {const U left=load((0x42515CE0u),4u,false),right=g(R::Ecx);compare(left,right,32);}
 goto L41B70BD9;
L41B70BD9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BD9u,cpu,fp,flags); /* jg 0x41b713a8 */ if(greater())goto L41B713A8;goto L41B70BDF;
L41B70BDF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BDFu,cpu,fp,flags); /* mov eax, dword ptr [0x42515c80] */ set(R::Eax,load((0x42515C80u),4u,false));
 goto L41B70BE4;
L41B70BE4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BE4u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax),result=left&right;logical(result,32);}
 goto L41B70BE6;
L41B70BE6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BE6u,cpu,fp,flags); /* je 0x41b711c6 */ if(equal())goto L41B711C6;goto L41B70BEC;
L41B70BEC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BECu,cpu,fp,flags); /* mov eax, dword ptr [eax] */ set(R::Eax,load((g(R::Eax)),4u,false));
 goto L41B70BEE;
L41B70BEE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BEEu,cpu,fp,flags); /* mov dword ptr [esi + 0x6c], eax */ store((g(R::Esi)+0x6Cu),g(R::Eax),4u,true);
 goto L41B70BF1;
L41B70BF1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BF1u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax),result=left&right;logical(result,32);}
 goto L41B70BF3;
L41B70BF3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BF3u,cpu,fp,flags); /* je 0x41b711c6 */ if(equal())goto L41B711C6;goto L41B70BF9;
L41B70BF9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BF9u,cpu,fp,flags); /* mov dword ptr [esi + 0x90], edi */ store((g(R::Esi)+0x90u),g(R::Edi),4u,true);
 goto L41B70BFF;
L41B70BFF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70BFFu,cpu,fp,flags); /* mov eax, dword ptr [0x42515da8] */ set(R::Eax,load((0x42515DA8u),4u,false));
 goto L41B70C04;
L41B70C04: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C04u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41B70C0A;
L41B70C0A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C0Au,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B70C0Au));
 goto L41B70C11;
L41B70C11: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C11u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41B70C14;
L41B70C14: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C14u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L41B70C1A;
L41B70C1A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C1Au,cpu,fp,flags); /* jg 0x41b7174c */ if(greater())goto L41B7174C;goto L41B70C20;
L41B70C20: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C20u,cpu,fp,flags); /* mov edi, dword ptr [0x42515da0] */ set(R::Edi,load((0x42515DA0u),4u,false));
 goto L41B70C26;
L41B70C26: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C26u,cpu,fp,flags); /* mov dword ptr [esi + 0xa8], 0xffffffff */ store((g(R::Esi)+0xA8u),0xFFFFFFFFu,4u,true);
 goto L41B70C30;
L41B70C30: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C30u,cpu,fp,flags); /* test edi, edi */ {const U left=g(R::Edi),right=g(R::Edi),result=left&right;logical(result,32);}
 goto L41B70C32;
L41B70C32: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C32u,cpu,fp,flags); /* jne 0x41b70eca */ if(!equal())goto L41B70ECA;goto L41B70C38;
L41B70C38: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C38u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf4be5ed */ store((g(R::Esi)+0x4u),0xCF4BE5EDu,4u,true);
 goto L41B70C3F;
L41B70C3F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C3Fu,cpu,fp,flags); /* mov dword ptr [esi], 0x48fbac0a */ store((g(R::Esi)),0x48FBAC0Au,4u,true);
 goto L41B70C45;
L41B70C45: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C45u,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B70C47;
L41B70C47: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C47u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 4] */ set(R::Ecx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70C4A;
L41B70C4A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C4Au,cpu,fp,flags); /* mov dword ptr [esi + 0x54], ecx */ store((g(R::Esi)+0x54u),g(R::Ecx),4u,true);
 goto L41B70C4D;
L41B70C4D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C4Du,cpu,fp,flags); /* mov dword ptr [esi + 0x50], eax */ store((g(R::Esi)+0x50u),g(R::Eax),4u,true);
 goto L41B70C50;
L41B70C50: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C50u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xca35df9d */ store((g(R::Esi)+0x4u),0xCA35DF9Du,4u,true);
 goto L41B70C57;
L41B70C57: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C57u,cpu,fp,flags); /* mov dword ptr [esi], 0x8c365cd0 */ store((g(R::Esi)),0x8C365CD0u,4u,true);
 goto L41B70C5D;
L41B70C5D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C5Du,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B70C5F;
L41B70C5F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C5Fu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 4] */ set(R::Ecx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70C62;
L41B70C62: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C62u,cpu,fp,flags); /* mov dword ptr [esi + 0x5c], ecx */ store((g(R::Esi)+0x5Cu),g(R::Ecx),4u,true);
 goto L41B70C65;
L41B70C65: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C65u,cpu,fp,flags); /* mov dword ptr [esi + 0x58], eax */ store((g(R::Esi)+0x58u),g(R::Eax),4u,true);
 goto L41B70C68;
L41B70C68: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C68u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf268488 */ store((g(R::Esi)+0x4u),0xCF268488u,4u,true);
 goto L41B70C6F;
L41B70C6F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C6Fu,cpu,fp,flags); /* mov dword ptr [esi], 0x1c92f367 */ store((g(R::Esi)),0x1C92F367u,4u,true);
 goto L41B70C75;
L41B70C75: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C75u,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B70C77;
L41B70C77: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C77u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 4] */ set(R::Ecx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70C7A;
L41B70C7A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C7Au,cpu,fp,flags); /* mov dword ptr [esi + 4], ecx */ store((g(R::Esi)+0x4u),g(R::Ecx),4u,true);
 goto L41B70C7D;
L41B70C7D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C7Du,cpu,fp,flags); /* mov dword ptr [esi], eax */ store((g(R::Esi)),g(R::Eax),4u,true);
 goto L41B70C7F;
L41B70C7F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C7Fu,cpu,fp,flags); /* mov dword ptr [esi + 0x74], 0xca35df9d */ store((g(R::Esi)+0x74u),0xCA35DF9Du,4u,true);
 goto L41B70C86;
L41B70C86: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C86u,cpu,fp,flags); /* mov dword ptr [esi + 0x70], 0x8c365cd0 */ store((g(R::Esi)+0x70u),0x8C365CD0u,4u,true);
 goto L41B70C8D;
L41B70C8D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C8Du,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x70] */ set(R::Eax,load((g(R::Esi)+0x70u),4u,true));
 goto L41B70C90;
L41B70C90: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C90u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x74] */ set(R::Ecx,load((g(R::Esi)+0x74u),4u,true));
 goto L41B70C93;
L41B70C93: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C93u,cpu,fp,flags); /* mov dword ptr [esi + 0xc], ecx */ store((g(R::Esi)+0xCu),g(R::Ecx),4u,true);
 goto L41B70C96;
L41B70C96: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C96u,cpu,fp,flags); /* mov dword ptr [esi + 8], eax */ store((g(R::Esi)+0x8u),g(R::Eax),4u,true);
 goto L41B70C99;
L41B70C99: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C99u,cpu,fp,flags); /* mov eax, esi */ cpu.reg(R::Eax)=cpu.reg(R::Esi);
 goto L41B70C9B;
L41B70C9B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C9Bu,cpu,fp,flags); /* mov dword ptr [esi + 0x70], eax */ store((g(R::Esi)+0x70u),g(R::Eax),4u,true);
 goto L41B70C9E;
L41B70C9E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70C9Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x74], 0 */ store((g(R::Esi)+0x74u),0x0u,4u,true);
 goto L41B70CA5;
L41B70CA5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CA5u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x70] */ set(R::Ecx,load((g(R::Esi)+0x70u),4u,true));
 goto L41B70CA8;
L41B70CA8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CA8u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x74] */ set(R::Edx,load((g(R::Esi)+0x74u),4u,true));
 goto L41B70CAB;
L41B70CAB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CABu,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x50] */ load_xmm((g(R::Esi)+0x50u),0u,true);
 goto L41B70CAF;
L41B70CAF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CAFu,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx] */ xor_xmm_memory(0u,(g(R::Ecx)),false);
 goto L41B70CB2;
L41B70CB2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CB2u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x50], xmm0 */ store_xmm((g(R::Esi)+0x50u),0u,true);
 goto L41B70CB6;
L41B70CB6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CB6u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xaa5fe5e4 */ store((g(R::Esi)+0x4u),0xAA5FE5E4u,4u,true);
 goto L41B70CBD;
L41B70CBD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CBDu,cpu,fp,flags); /* mov dword ptr [esi], 0x4ccda723 */ store((g(R::Esi)),0x4CCDA723u,4u,true);
 goto L41B70CC3;
L41B70CC3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CC3u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B70CC5;
L41B70CC5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CC5u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70CC8;
L41B70CC8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CC8u,cpu,fp,flags); /* mov dword ptr [esi + 0x74], edx */ store((g(R::Esi)+0x74u),g(R::Edx),4u,true);
 goto L41B70CCB;
L41B70CCB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CCBu,cpu,fp,flags); /* mov dword ptr [esi + 0x70], ecx */ store((g(R::Esi)+0x70u),g(R::Ecx),4u,true);
 goto L41B70CCE;
L41B70CCE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CCEu,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xa947aaf2 */ store((g(R::Esi)+0x4u),0xA947AAF2u,4u,true);
 goto L41B70CD5;
L41B70CD5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CD5u,cpu,fp,flags); /* mov dword ptr [esi], 0xff530ea2 */ store((g(R::Esi)),0xFF530EA2u,4u,true);
 goto L41B70CDB;
L41B70CDB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CDBu,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B70CDD;
L41B70CDD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CDDu,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70CE0;
L41B70CE0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CE0u,cpu,fp,flags); /* mov dword ptr [esi + 0x7c], edx */ store((g(R::Esi)+0x7Cu),g(R::Edx),4u,true);
 goto L41B70CE3;
L41B70CE3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CE3u,cpu,fp,flags); /* mov dword ptr [esi + 0x78], ecx */ store((g(R::Esi)+0x78u),g(R::Ecx),4u,true);
 goto L41B70CE6;
L41B70CE6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CE6u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0x796e6ae2 */ store((g(R::Esi)+0x4u),0x796E6AE2u,4u,true);
 goto L41B70CED;
L41B70CED: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CEDu,cpu,fp,flags); /* mov dword ptr [esi], 0xce73eadc */ store((g(R::Esi)),0xCE73EADCu,4u,true);
 goto L41B70CF3;
L41B70CF3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CF3u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B70CF5;
L41B70CF5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CF5u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70CF8;
L41B70CF8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CF8u,cpu,fp,flags); /* mov dword ptr [esi + 0x84], edx */ store((g(R::Esi)+0x84u),g(R::Edx),4u,true);
 goto L41B70CFE;
L41B70CFE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70CFEu,cpu,fp,flags); /* mov dword ptr [esi + 0x80], ecx */ store((g(R::Esi)+0x80u),g(R::Ecx),4u,true);
 goto L41B70D04;
L41B70D04: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D04u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xf61ceb27 */ store((g(R::Esi)+0x4u),0xF61CEB27u,4u,true);
 goto L41B70D0B;
L41B70D0B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D0Bu,cpu,fp,flags); /* mov dword ptr [esi], 0xc07ad082 */ store((g(R::Esi)),0xC07AD082u,4u,true);
 goto L41B70D11;
L41B70D11: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D11u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B70D13;
L41B70D13: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D13u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70D16;
L41B70D16: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D16u,cpu,fp,flags); /* mov dword ptr [esi + 0x8c], edx */ store((g(R::Esi)+0x8Cu),g(R::Edx),4u,true);
 goto L41B70D1C;
L41B70D1C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D1Cu,cpu,fp,flags); /* mov dword ptr [esi + 0x88], ecx */ store((g(R::Esi)+0x88u),g(R::Ecx),4u,true);
 goto L41B70D22;
L41B70D22: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D22u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf268488 */ store((g(R::Esi)+0x4u),0xCF268488u,4u,true);
 goto L41B70D29;
L41B70D29: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D29u,cpu,fp,flags); /* mov dword ptr [esi], 0x1c92f367 */ store((g(R::Esi)),0x1C92F367u,4u,true);
 goto L41B70D2F;
L41B70D2F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D2Fu,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B70D31;
L41B70D31: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D31u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70D34;
L41B70D34: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D34u,cpu,fp,flags); /* mov dword ptr [esi + 4], edx */ store((g(R::Esi)+0x4u),g(R::Edx),4u,true);
 goto L41B70D37;
L41B70D37: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D37u,cpu,fp,flags); /* mov dword ptr [esi], ecx */ store((g(R::Esi)),g(R::Ecx),4u,true);
 goto L41B70D39;
L41B70D39: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D39u,cpu,fp,flags); /* mov dword ptr [esi + 0x24], 0xca35df9d */ store((g(R::Esi)+0x24u),0xCA35DF9Du,4u,true);
 goto L41B70D40;
L41B70D40: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D40u,cpu,fp,flags); /* mov dword ptr [esi + 0x20], 0x8c365cd0 */ store((g(R::Esi)+0x20u),0x8C365CD0u,4u,true);
 goto L41B70D47;
L41B70D47: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D47u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x20] */ set(R::Ecx,load((g(R::Esi)+0x20u),4u,true));
 goto L41B70D4A;
L41B70D4A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D4Au,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x24] */ set(R::Edx,load((g(R::Esi)+0x24u),4u,true));
 goto L41B70D4D;
L41B70D4D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D4Du,cpu,fp,flags); /* mov dword ptr [esi + 0xc], edx */ store((g(R::Esi)+0xCu),g(R::Edx),4u,true);
 goto L41B70D50;
L41B70D50: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D50u,cpu,fp,flags); /* mov dword ptr [esi + 8], ecx */ store((g(R::Esi)+0x8u),g(R::Ecx),4u,true);
 goto L41B70D53;
L41B70D53: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D53u,cpu,fp,flags); /* mov dword ptr [esi + 0x24], 0x796e6ae2 */ store((g(R::Esi)+0x24u),0x796E6AE2u,4u,true);
 goto L41B70D5A;
L41B70D5A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D5Au,cpu,fp,flags); /* mov dword ptr [esi + 0x20], 0xce73eab9 */ store((g(R::Esi)+0x20u),0xCE73EAB9u,4u,true);
 goto L41B70D61;
L41B70D61: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D61u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x20] */ set(R::Ecx,load((g(R::Esi)+0x20u),4u,true));
 goto L41B70D64;
L41B70D64: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D64u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x24] */ set(R::Edx,load((g(R::Esi)+0x24u),4u,true));
 goto L41B70D67;
L41B70D67: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D67u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], edx */ store((g(R::Esi)+0x14u),g(R::Edx),4u,true);
 goto L41B70D6A;
L41B70D6A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D6Au,cpu,fp,flags); /* mov dword ptr [esi + 0x10], ecx */ store((g(R::Esi)+0x10u),g(R::Ecx),4u,true);
 goto L41B70D6D;
L41B70D6D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D6Du,cpu,fp,flags); /* mov dword ptr [esi + 0x24], 0xf61ceb27 */ store((g(R::Esi)+0x24u),0xF61CEB27u,4u,true);
 goto L41B70D74;
L41B70D74: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D74u,cpu,fp,flags); /* mov dword ptr [esi + 0x20], 0xc07ad082 */ store((g(R::Esi)+0x20u),0xC07AD082u,4u,true);
 goto L41B70D7B;
L41B70D7B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D7Bu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x20] */ set(R::Ecx,load((g(R::Esi)+0x20u),4u,true));
 goto L41B70D7E;
L41B70D7E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D7Eu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x24] */ set(R::Edx,load((g(R::Esi)+0x24u),4u,true));
 goto L41B70D81;
L41B70D81: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D81u,cpu,fp,flags); /* mov dword ptr [esi + 0x1c], edx */ store((g(R::Esi)+0x1Cu),g(R::Edx),4u,true);
 goto L41B70D84;
L41B70D84: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D84u,cpu,fp,flags); /* mov dword ptr [esi + 0x18], ecx */ store((g(R::Esi)+0x18u),g(R::Ecx),4u,true);
 goto L41B70D87;
L41B70D87: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D87u,cpu,fp,flags); /* mov dword ptr [esi + 0x20], eax */ store((g(R::Esi)+0x20u),g(R::Eax),4u,true);
 goto L41B70D8A;
L41B70D8A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D8Au,cpu,fp,flags); /* mov dword ptr [esi + 0x24], 0 */ store((g(R::Esi)+0x24u),0x0u,4u,true);
 goto L41B70D91;
L41B70D91: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D91u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x20] */ set(R::Ecx,load((g(R::Esi)+0x20u),4u,true));
 goto L41B70D94;
L41B70D94: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D94u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x24] */ set(R::Edx,load((g(R::Esi)+0x24u),4u,true));
 goto L41B70D97;
L41B70D97: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D97u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x70] */ load_xmm((g(R::Esi)+0x70u),0u,true);
 goto L41B70D9B;
L41B70D9B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D9Bu,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx] */ xor_xmm_memory(0u,(g(R::Ecx)),false);
 goto L41B70D9E;
L41B70D9E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70D9Eu,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x70], xmm0 */ store_xmm((g(R::Esi)+0x70u),0u,true);
 goto L41B70DA2;
L41B70DA2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DA2u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x80] */ load_xmm((g(R::Esi)+0x80u),0u,true);
 goto L41B70DA9;
L41B70DA9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DA9u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx + 0x10] */ xor_xmm_memory(0u,(g(R::Ecx)+0x10u),false);
 goto L41B70DAD;
L41B70DAD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DADu,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x80], xmm0 */ store_xmm((g(R::Esi)+0x80u),0u,true);
 goto L41B70DB4;
L41B70DB4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DB4u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf4be5ed */ store((g(R::Esi)+0x4u),0xCF4BE5EDu,4u,true);
 goto L41B70DBB;
L41B70DBB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DBBu,cpu,fp,flags); /* mov dword ptr [esi], 0x48fbac0a */ store((g(R::Esi)),0x48FBAC0Au,4u,true);
 goto L41B70DC1;
L41B70DC1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DC1u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B70DC3;
L41B70DC3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DC3u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70DC6;
L41B70DC6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DC6u,cpu,fp,flags); /* mov dword ptr [esi + 0x24], edx */ store((g(R::Esi)+0x24u),g(R::Edx),4u,true);
 goto L41B70DC9;
L41B70DC9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DC9u,cpu,fp,flags); /* mov dword ptr [esi + 0x20], ecx */ store((g(R::Esi)+0x20u),g(R::Ecx),4u,true);
 goto L41B70DCC;
L41B70DCC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DCCu,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xca35df9d */ store((g(R::Esi)+0x4u),0xCA35DF9Du,4u,true);
 goto L41B70DD3;
L41B70DD3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DD3u,cpu,fp,flags); /* mov dword ptr [esi], 0x8c365cd0 */ store((g(R::Esi)),0x8C365CD0u,4u,true);
 goto L41B70DD9;
L41B70DD9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DD9u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B70DDB;
L41B70DDB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DDBu,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70DDE;
L41B70DDE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DDEu,cpu,fp,flags); /* mov dword ptr [esi + 0x2c], edx */ store((g(R::Esi)+0x2Cu),g(R::Edx),4u,true);
 goto L41B70DE1;
L41B70DE1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DE1u,cpu,fp,flags); /* mov dword ptr [esi + 0x28], ecx */ store((g(R::Esi)+0x28u),g(R::Ecx),4u,true);
 goto L41B70DE4;
L41B70DE4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DE4u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf268488 */ store((g(R::Esi)+0x4u),0xCF268488u,4u,true);
 goto L41B70DEB;
L41B70DEB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DEBu,cpu,fp,flags); /* mov dword ptr [esi], 0x1c92f367 */ store((g(R::Esi)),0x1C92F367u,4u,true);
 goto L41B70DF1;
L41B70DF1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DF1u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B70DF3;
L41B70DF3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DF3u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70DF6;
L41B70DF6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DF6u,cpu,fp,flags); /* mov dword ptr [esi + 4], edx */ store((g(R::Esi)+0x4u),g(R::Edx),4u,true);
 goto L41B70DF9;
L41B70DF9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DF9u,cpu,fp,flags); /* mov dword ptr [esi], ecx */ store((g(R::Esi)),g(R::Ecx),4u,true);
 goto L41B70DFB;
L41B70DFB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70DFBu,cpu,fp,flags); /* mov dword ptr [esi + 0x44], 0xca35df9d */ store((g(R::Esi)+0x44u),0xCA35DF9Du,4u,true);
 goto L41B70E02;
L41B70E02: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E02u,cpu,fp,flags); /* mov dword ptr [esi + 0x40], 0x8c365cd0 */ store((g(R::Esi)+0x40u),0x8C365CD0u,4u,true);
 goto L41B70E09;
L41B70E09: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E09u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x40] */ set(R::Ecx,load((g(R::Esi)+0x40u),4u,true));
 goto L41B70E0C;
L41B70E0C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E0Cu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x44] */ set(R::Edx,load((g(R::Esi)+0x44u),4u,true));
 goto L41B70E0F;
L41B70E0F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E0Fu,cpu,fp,flags); /* mov dword ptr [esi + 0xc], edx */ store((g(R::Esi)+0xCu),g(R::Edx),4u,true);
 goto L41B70E12;
L41B70E12: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E12u,cpu,fp,flags); /* mov dword ptr [esi + 8], ecx */ store((g(R::Esi)+0x8u),g(R::Ecx),4u,true);
 goto L41B70E15;
L41B70E15: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E15u,cpu,fp,flags); /* mov dword ptr [esi + 0x40], eax */ store((g(R::Esi)+0x40u),g(R::Eax),4u,true);
 goto L41B70E18;
L41B70E18: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E18u,cpu,fp,flags); /* mov dword ptr [esi + 0x44], 0 */ store((g(R::Esi)+0x44u),0x0u,4u,true);
 goto L41B70E1F;
L41B70E1F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E1Fu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x40] */ set(R::Ecx,load((g(R::Esi)+0x40u),4u,true));
 goto L41B70E22;
L41B70E22: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E22u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x44] */ set(R::Edx,load((g(R::Esi)+0x44u),4u,true));
 goto L41B70E25;
L41B70E25: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E25u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x20] */ load_xmm((g(R::Esi)+0x20u),0u,true);
 goto L41B70E29;
L41B70E29: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E29u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx] */ xor_xmm_memory(0u,(g(R::Ecx)),false);
 goto L41B70E2C;
L41B70E2C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E2Cu,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x20], xmm0 */ store_xmm((g(R::Esi)+0x20u),0u,true);
 goto L41B70E30;
L41B70E30: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E30u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xbc03a4fb */ store((g(R::Esi)+0x4u),0xBC03A4FBu,4u,true);
 goto L41B70E37;
L41B70E37: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E37u,cpu,fp,flags); /* mov dword ptr [esi], 0x39b28042 */ store((g(R::Esi)),0x39B28042u,4u,true);
 goto L41B70E3D;
L41B70E3D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E3Du,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B70E3F;
L41B70E3F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E3Fu,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70E42;
L41B70E42: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E42u,cpu,fp,flags); /* mov dword ptr [esi + 0x44], edx */ store((g(R::Esi)+0x44u),g(R::Edx),4u,true);
 goto L41B70E45;
L41B70E45: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E45u,cpu,fp,flags); /* mov dword ptr [esi + 0x40], ecx */ store((g(R::Esi)+0x40u),g(R::Ecx),4u,true);
 goto L41B70E48;
L41B70E48: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E48u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xca35d5ad */ store((g(R::Esi)+0x4u),0xCA35D5ADu,4u,true);
 goto L41B70E4F;
L41B70E4F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E4Fu,cpu,fp,flags); /* mov dword ptr [esi], 0xac4535f0 */ store((g(R::Esi)),0xAC4535F0u,4u,true);
 goto L41B70E55;
L41B70E55: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E55u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B70E57;
L41B70E57: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E57u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70E5A;
L41B70E5A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E5Au,cpu,fp,flags); /* mov dword ptr [esi + 0x4c], edx */ store((g(R::Esi)+0x4Cu),g(R::Edx),4u,true);
 goto L41B70E5D;
L41B70E5D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E5Du,cpu,fp,flags); /* mov dword ptr [esi + 0x48], ecx */ store((g(R::Esi)+0x48u),g(R::Ecx),4u,true);
 goto L41B70E60;
L41B70E60: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E60u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf268488 */ store((g(R::Esi)+0x4u),0xCF268488u,4u,true);
 goto L41B70E67;
L41B70E67: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E67u,cpu,fp,flags); /* mov dword ptr [esi], 0x1c92f367 */ store((g(R::Esi)),0x1C92F367u,4u,true);
 goto L41B70E6D;
L41B70E6D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E6Du,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B70E6F;
L41B70E6F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E6Fu,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70E72;
L41B70E72: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E72u,cpu,fp,flags); /* mov dword ptr [esi + 4], edx */ store((g(R::Esi)+0x4u),g(R::Edx),4u,true);
 goto L41B70E75;
L41B70E75: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E75u,cpu,fp,flags); /* mov dword ptr [esi], ecx */ store((g(R::Esi)),g(R::Ecx),4u,true);
 goto L41B70E77;
L41B70E77: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E77u,cpu,fp,flags); /* mov dword ptr [esi + 0x3c], 0xca35df9d */ store((g(R::Esi)+0x3Cu),0xCA35DF9Du,4u,true);
 goto L41B70E7E;
L41B70E7E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E7Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x38], 0x8c365cd0 */ store((g(R::Esi)+0x38u),0x8C365CD0u,4u,true);
 goto L41B70E85;
L41B70E85: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E85u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x38] */ set(R::Ecx,load((g(R::Esi)+0x38u),4u,true));
 goto L41B70E88;
L41B70E88: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E88u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x3c] */ set(R::Edx,load((g(R::Esi)+0x3Cu),4u,true));
 goto L41B70E8B;
L41B70E8B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E8Bu,cpu,fp,flags); /* mov dword ptr [esi + 0xc], edx */ store((g(R::Esi)+0xCu),g(R::Edx),4u,true);
 goto L41B70E8E;
L41B70E8E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E8Eu,cpu,fp,flags); /* mov dword ptr [esi + 8], ecx */ store((g(R::Esi)+0x8u),g(R::Ecx),4u,true);
 goto L41B70E91;
L41B70E91: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E91u,cpu,fp,flags); /* mov dword ptr [esi + 0x38], eax */ store((g(R::Esi)+0x38u),g(R::Eax),4u,true);
 goto L41B70E94;
L41B70E94: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E94u,cpu,fp,flags); /* mov dword ptr [esi + 0x3c], 0 */ store((g(R::Esi)+0x3Cu),0x0u,4u,true);
 goto L41B70E9B;
L41B70E9B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E9Bu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x38] */ set(R::Eax,load((g(R::Esi)+0x38u),4u,true));
 goto L41B70E9E;
L41B70E9E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70E9Eu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x3c] */ set(R::Ecx,load((g(R::Esi)+0x3Cu),4u,true));
 goto L41B70EA1;
L41B70EA1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EA1u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x40] */ load_xmm((g(R::Esi)+0x40u),0u,true);
 goto L41B70EA5;
L41B70EA5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EA5u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [eax] */ xor_xmm_memory(0u,(g(R::Eax)),false);
 goto L41B70EA8;
L41B70EA8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EA8u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x40], xmm0 */ store_xmm((g(R::Esi)+0x40u),0u,true);
 goto L41B70EAC;
L41B70EAC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EACu,cpu,fp,flags); /* lea eax, [esi + 0x50] */ set(R::Eax,(g(R::Esi)+0x50u));
 goto L41B70EAF;
L41B70EAF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EAFu,cpu,fp,flags); /* lea ecx, [esi + 0x70] */ set(R::Ecx,(g(R::Esi)+0x70u));
 goto L41B70EB2;
L41B70EB2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EB2u,cpu,fp,flags); /* lea edx, [esi + 0x20] */ set(R::Edx,(g(R::Esi)+0x20u));
 goto L41B70EB5;
L41B70EB5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EB5u,cpu,fp,flags); /* lea edi, [esi + 0x40] */ set(R::Edi,(g(R::Esi)+0x40u));
 goto L41B70EB8;
L41B70EB8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EB8u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L41B70EB9;
L41B70EB9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EB9u,cpu,fp,flags); /* push ecx */ cpu.push_word(g(R::Ecx));
 goto L41B70EBA;
L41B70EBA: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EBAu,cpu,fp,flags); /* push edx */ cpu.push_word(g(R::Edx));
 goto L41B70EBB;
L41B70EBB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EBBu,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L41B70EBC;
L41B70EBC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EBCu,cpu,fp,flags); /* call 0x41bc0660 */ invoke(Algorithm::Formatter,0x41B70EBCu);
 goto L41B70EC1;
L41B70EC1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EC1u,cpu,fp,flags); /* add esp, 0x10 */ {const U left=g(R::Esp),right=0x10u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B70EC4;
L41B70EC4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EC4u,cpu,fp,flags); /* mov edi, dword ptr [0x42515da0] */ set(R::Edi,load((0x42515DA0u),4u,false));
 goto L41B70ECA;
L41B70ECA: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70ECAu,cpu,fp,flags); /* add edi, dword ptr [esi + 0x6c] */ {const U left=g(R::Edi),right=load((g(R::Esi)+0x6Cu),4u,true),result=left+right;set(R::Edi,result);arithmetic(left,right,result,true,32);}
 goto L41B70ECD;
L41B70ECD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70ECDu,cpu,fp,flags); /* mov ecx, dword ptr [ebp + 8] */ set(R::Ecx,load((g(R::Ebp)+0x8u),4u,true));
 goto L41B70ED0;
L41B70ED0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70ED0u,cpu,fp,flags); /* mov eax, dword ptr [ecx + 8] */ set(R::Eax,load((g(R::Ecx)+0x8u),4u,false));
 goto L41B70ED3;
L41B70ED3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70ED3u,cpu,fp,flags); /* add ecx, 8 */ {const U left=g(R::Ecx),right=0x8u,result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41B70ED6;
L41B70ED6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70ED6u,cpu,fp,flags); /* call dword ptr [eax + 0x28] */ {const U table=g(R::Eax),target=load(table+0x28u,4,false);invoke(Algorithm::Index,0x41B70ED6u,3u,table,target);}
 goto L41B70ED9;
L41B70ED9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70ED9u,cpu,fp,flags); /* mov eax, dword ptr [edi + eax*4] */ set(R::Eax,load((g(R::Edi)+g(R::Eax)*4u),4u,false));
 goto L41B70EDC;
L41B70EDC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EDCu,cpu,fp,flags); /* mov dword ptr [esi + 0x94], eax */ store((g(R::Esi)+0x94u),g(R::Eax),4u,true);
 goto L41B70EE2;
L41B70EE2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EE2u,cpu,fp,flags); /* mov eax, dword ptr [0x42515da8] */ set(R::Eax,load((0x42515DA8u),4u,false));
 goto L41B70EE7;
L41B70EE7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EE7u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41B70EED;
L41B70EED: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EEDu,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B70EEDu));
 goto L41B70EF4;
L41B70EF4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EF4u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41B70EF7;
L41B70EF7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EF7u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L41B70EFD;
L41B70EFD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70EFDu,cpu,fp,flags); /* jg 0x41b717e6 */ if(greater())goto L41B717E6;goto L41B70F03;
L41B70F03: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F03u,cpu,fp,flags); /* mov edi, dword ptr [0x42515da0] */ set(R::Edi,load((0x42515DA0u),4u,false));
 goto L41B70F09;
L41B70F09: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F09u,cpu,fp,flags); /* mov dword ptr [esi + 0xa8], 0xffffffff */ store((g(R::Esi)+0xA8u),0xFFFFFFFFu,4u,true);
 goto L41B70F13;
L41B70F13: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F13u,cpu,fp,flags); /* test edi, edi */ {const U left=g(R::Edi),right=g(R::Edi),result=left&right;logical(result,32);}
 goto L41B70F15;
L41B70F15: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F15u,cpu,fp,flags); /* jne 0x41b711ad */ if(!equal())goto L41B711AD;goto L41B70F1B;
L41B70F1B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F1Bu,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf4be5ed */ store((g(R::Esi)+0x4u),0xCF4BE5EDu,4u,true);
 goto L41B70F22;
L41B70F22: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F22u,cpu,fp,flags); /* mov dword ptr [esi], 0x48fbac0a */ store((g(R::Esi)),0x48FBAC0Au,4u,true);
 goto L41B70F28;
L41B70F28: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F28u,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B70F2A;
L41B70F2A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F2Au,cpu,fp,flags); /* mov ecx, dword ptr [esi + 4] */ set(R::Ecx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70F2D;
L41B70F2D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F2Du,cpu,fp,flags); /* mov dword ptr [esi + 0x54], ecx */ store((g(R::Esi)+0x54u),g(R::Ecx),4u,true);
 goto L41B70F30;
L41B70F30: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F30u,cpu,fp,flags); /* mov dword ptr [esi + 0x50], eax */ store((g(R::Esi)+0x50u),g(R::Eax),4u,true);
 goto L41B70F33;
L41B70F33: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F33u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xca35df9d */ store((g(R::Esi)+0x4u),0xCA35DF9Du,4u,true);
 goto L41B70F3A;
L41B70F3A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F3Au,cpu,fp,flags); /* mov dword ptr [esi], 0x8c365cd0 */ store((g(R::Esi)),0x8C365CD0u,4u,true);
 goto L41B70F40;
L41B70F40: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F40u,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B70F42;
L41B70F42: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F42u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 4] */ set(R::Ecx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70F45;
L41B70F45: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F45u,cpu,fp,flags); /* mov dword ptr [esi + 0x5c], ecx */ store((g(R::Esi)+0x5Cu),g(R::Ecx),4u,true);
 goto L41B70F48;
L41B70F48: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F48u,cpu,fp,flags); /* mov dword ptr [esi + 0x58], eax */ store((g(R::Esi)+0x58u),g(R::Eax),4u,true);
 goto L41B70F4B;
L41B70F4B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F4Bu,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf268488 */ store((g(R::Esi)+0x4u),0xCF268488u,4u,true);
 goto L41B70F52;
L41B70F52: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F52u,cpu,fp,flags); /* mov dword ptr [esi], 0x1c92f367 */ store((g(R::Esi)),0x1C92F367u,4u,true);
 goto L41B70F58;
L41B70F58: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F58u,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B70F5A;
L41B70F5A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F5Au,cpu,fp,flags); /* mov ecx, dword ptr [esi + 4] */ set(R::Ecx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70F5D;
L41B70F5D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F5Du,cpu,fp,flags); /* mov dword ptr [esi + 4], ecx */ store((g(R::Esi)+0x4u),g(R::Ecx),4u,true);
 goto L41B70F60;
L41B70F60: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F60u,cpu,fp,flags); /* mov dword ptr [esi], eax */ store((g(R::Esi)),g(R::Eax),4u,true);
 goto L41B70F62;
L41B70F62: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F62u,cpu,fp,flags); /* mov dword ptr [esi + 0x74], 0xca35df9d */ store((g(R::Esi)+0x74u),0xCA35DF9Du,4u,true);
 goto L41B70F69;
L41B70F69: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F69u,cpu,fp,flags); /* mov dword ptr [esi + 0x70], 0x8c365cd0 */ store((g(R::Esi)+0x70u),0x8C365CD0u,4u,true);
 goto L41B70F70;
L41B70F70: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F70u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x70] */ set(R::Eax,load((g(R::Esi)+0x70u),4u,true));
 goto L41B70F73;
L41B70F73: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F73u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x74] */ set(R::Ecx,load((g(R::Esi)+0x74u),4u,true));
 goto L41B70F76;
L41B70F76: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F76u,cpu,fp,flags); /* mov dword ptr [esi + 0xc], ecx */ store((g(R::Esi)+0xCu),g(R::Ecx),4u,true);
 goto L41B70F79;
L41B70F79: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F79u,cpu,fp,flags); /* mov dword ptr [esi + 8], eax */ store((g(R::Esi)+0x8u),g(R::Eax),4u,true);
 goto L41B70F7C;
L41B70F7C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F7Cu,cpu,fp,flags); /* mov eax, esi */ cpu.reg(R::Eax)=cpu.reg(R::Esi);
 goto L41B70F7E;
L41B70F7E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F7Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x70], eax */ store((g(R::Esi)+0x70u),g(R::Eax),4u,true);
 goto L41B70F81;
L41B70F81: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F81u,cpu,fp,flags); /* mov dword ptr [esi + 0x74], 0 */ store((g(R::Esi)+0x74u),0x0u,4u,true);
 goto L41B70F88;
L41B70F88: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F88u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x70] */ set(R::Ecx,load((g(R::Esi)+0x70u),4u,true));
 goto L41B70F8B;
L41B70F8B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F8Bu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x74] */ set(R::Edx,load((g(R::Esi)+0x74u),4u,true));
 goto L41B70F8E;
L41B70F8E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F8Eu,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x50] */ load_xmm((g(R::Esi)+0x50u),0u,true);
 goto L41B70F92;
L41B70F92: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F92u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx] */ xor_xmm_memory(0u,(g(R::Ecx)),false);
 goto L41B70F95;
L41B70F95: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F95u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x50], xmm0 */ store_xmm((g(R::Esi)+0x50u),0u,true);
 goto L41B70F99;
L41B70F99: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70F99u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xaa5fe5e4 */ store((g(R::Esi)+0x4u),0xAA5FE5E4u,4u,true);
 goto L41B70FA0;
L41B70FA0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FA0u,cpu,fp,flags); /* mov dword ptr [esi], 0x4ccda723 */ store((g(R::Esi)),0x4CCDA723u,4u,true);
 goto L41B70FA6;
L41B70FA6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FA6u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B70FA8;
L41B70FA8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FA8u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70FAB;
L41B70FAB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FABu,cpu,fp,flags); /* mov dword ptr [esi + 0x74], edx */ store((g(R::Esi)+0x74u),g(R::Edx),4u,true);
 goto L41B70FAE;
L41B70FAE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FAEu,cpu,fp,flags); /* mov dword ptr [esi + 0x70], ecx */ store((g(R::Esi)+0x70u),g(R::Ecx),4u,true);
 goto L41B70FB1;
L41B70FB1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FB1u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xa947aaf2 */ store((g(R::Esi)+0x4u),0xA947AAF2u,4u,true);
 goto L41B70FB8;
L41B70FB8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FB8u,cpu,fp,flags); /* mov dword ptr [esi], 0xff530ea2 */ store((g(R::Esi)),0xFF530EA2u,4u,true);
 goto L41B70FBE;
L41B70FBE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FBEu,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B70FC0;
L41B70FC0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FC0u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70FC3;
L41B70FC3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FC3u,cpu,fp,flags); /* mov dword ptr [esi + 0x7c], edx */ store((g(R::Esi)+0x7Cu),g(R::Edx),4u,true);
 goto L41B70FC6;
L41B70FC6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FC6u,cpu,fp,flags); /* mov dword ptr [esi + 0x78], ecx */ store((g(R::Esi)+0x78u),g(R::Ecx),4u,true);
 goto L41B70FC9;
L41B70FC9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FC9u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0x796e6ae2 */ store((g(R::Esi)+0x4u),0x796E6AE2u,4u,true);
 goto L41B70FD0;
L41B70FD0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FD0u,cpu,fp,flags); /* mov dword ptr [esi], 0xce73eadc */ store((g(R::Esi)),0xCE73EADCu,4u,true);
 goto L41B70FD6;
L41B70FD6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FD6u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B70FD8;
L41B70FD8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FD8u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70FDB;
L41B70FDB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FDBu,cpu,fp,flags); /* mov dword ptr [esi + 0x84], edx */ store((g(R::Esi)+0x84u),g(R::Edx),4u,true);
 goto L41B70FE1;
L41B70FE1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FE1u,cpu,fp,flags); /* mov dword ptr [esi + 0x80], ecx */ store((g(R::Esi)+0x80u),g(R::Ecx),4u,true);
 goto L41B70FE7;
L41B70FE7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FE7u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xf61ceb27 */ store((g(R::Esi)+0x4u),0xF61CEB27u,4u,true);
 goto L41B70FEE;
L41B70FEE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FEEu,cpu,fp,flags); /* mov dword ptr [esi], 0xc07ad082 */ store((g(R::Esi)),0xC07AD082u,4u,true);
 goto L41B70FF4;
L41B70FF4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FF4u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B70FF6;
L41B70FF6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FF6u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B70FF9;
L41B70FF9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FF9u,cpu,fp,flags); /* mov dword ptr [esi + 0x8c], edx */ store((g(R::Esi)+0x8Cu),g(R::Edx),4u,true);
 goto L41B70FFF;
L41B70FFF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B70FFFu,cpu,fp,flags); /* mov dword ptr [esi + 0x88], ecx */ store((g(R::Esi)+0x88u),g(R::Ecx),4u,true);
 goto L41B71005;
L41B71005: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71005u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf268488 */ store((g(R::Esi)+0x4u),0xCF268488u,4u,true);
 goto L41B7100C;
L41B7100C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7100Cu,cpu,fp,flags); /* mov dword ptr [esi], 0x1c92f367 */ store((g(R::Esi)),0x1C92F367u,4u,true);
 goto L41B71012;
L41B71012: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71012u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B71014;
L41B71014: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71014u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B71017;
L41B71017: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71017u,cpu,fp,flags); /* mov dword ptr [esi + 4], edx */ store((g(R::Esi)+0x4u),g(R::Edx),4u,true);
 goto L41B7101A;
L41B7101A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7101Au,cpu,fp,flags); /* mov dword ptr [esi], ecx */ store((g(R::Esi)),g(R::Ecx),4u,true);
 goto L41B7101C;
L41B7101C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7101Cu,cpu,fp,flags); /* mov dword ptr [esi + 0x24], 0xca35df9d */ store((g(R::Esi)+0x24u),0xCA35DF9Du,4u,true);
 goto L41B71023;
L41B71023: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71023u,cpu,fp,flags); /* mov dword ptr [esi + 0x20], 0x8c365cd0 */ store((g(R::Esi)+0x20u),0x8C365CD0u,4u,true);
 goto L41B7102A;
L41B7102A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7102Au,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x20] */ set(R::Ecx,load((g(R::Esi)+0x20u),4u,true));
 goto L41B7102D;
L41B7102D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7102Du,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x24] */ set(R::Edx,load((g(R::Esi)+0x24u),4u,true));
 goto L41B71030;
L41B71030: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71030u,cpu,fp,flags); /* mov dword ptr [esi + 0xc], edx */ store((g(R::Esi)+0xCu),g(R::Edx),4u,true);
 goto L41B71033;
L41B71033: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71033u,cpu,fp,flags); /* mov dword ptr [esi + 8], ecx */ store((g(R::Esi)+0x8u),g(R::Ecx),4u,true);
 goto L41B71036;
L41B71036: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71036u,cpu,fp,flags); /* mov dword ptr [esi + 0x24], 0x796e6ae2 */ store((g(R::Esi)+0x24u),0x796E6AE2u,4u,true);
 goto L41B7103D;
L41B7103D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7103Du,cpu,fp,flags); /* mov dword ptr [esi + 0x20], 0xce73eab9 */ store((g(R::Esi)+0x20u),0xCE73EAB9u,4u,true);
 goto L41B71044;
L41B71044: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71044u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x20] */ set(R::Ecx,load((g(R::Esi)+0x20u),4u,true));
 goto L41B71047;
L41B71047: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71047u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x24] */ set(R::Edx,load((g(R::Esi)+0x24u),4u,true));
 goto L41B7104A;
L41B7104A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7104Au,cpu,fp,flags); /* mov dword ptr [esi + 0x14], edx */ store((g(R::Esi)+0x14u),g(R::Edx),4u,true);
 goto L41B7104D;
L41B7104D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7104Du,cpu,fp,flags); /* mov dword ptr [esi + 0x10], ecx */ store((g(R::Esi)+0x10u),g(R::Ecx),4u,true);
 goto L41B71050;
L41B71050: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71050u,cpu,fp,flags); /* mov dword ptr [esi + 0x24], 0xf61ceb27 */ store((g(R::Esi)+0x24u),0xF61CEB27u,4u,true);
 goto L41B71057;
L41B71057: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71057u,cpu,fp,flags); /* mov dword ptr [esi + 0x20], 0xc07ad082 */ store((g(R::Esi)+0x20u),0xC07AD082u,4u,true);
 goto L41B7105E;
L41B7105E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7105Eu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x20] */ set(R::Ecx,load((g(R::Esi)+0x20u),4u,true));
 goto L41B71061;
L41B71061: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71061u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x24] */ set(R::Edx,load((g(R::Esi)+0x24u),4u,true));
 goto L41B71064;
L41B71064: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71064u,cpu,fp,flags); /* mov dword ptr [esi + 0x1c], edx */ store((g(R::Esi)+0x1Cu),g(R::Edx),4u,true);
 goto L41B71067;
L41B71067: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71067u,cpu,fp,flags); /* mov dword ptr [esi + 0x18], ecx */ store((g(R::Esi)+0x18u),g(R::Ecx),4u,true);
 goto L41B7106A;
L41B7106A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7106Au,cpu,fp,flags); /* mov dword ptr [esi + 0x20], eax */ store((g(R::Esi)+0x20u),g(R::Eax),4u,true);
 goto L41B7106D;
L41B7106D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7106Du,cpu,fp,flags); /* mov dword ptr [esi + 0x24], 0 */ store((g(R::Esi)+0x24u),0x0u,4u,true);
 goto L41B71074;
L41B71074: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71074u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x20] */ set(R::Ecx,load((g(R::Esi)+0x20u),4u,true));
 goto L41B71077;
L41B71077: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71077u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x24] */ set(R::Edx,load((g(R::Esi)+0x24u),4u,true));
 goto L41B7107A;
L41B7107A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7107Au,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x70] */ load_xmm((g(R::Esi)+0x70u),0u,true);
 goto L41B7107E;
L41B7107E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7107Eu,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx] */ xor_xmm_memory(0u,(g(R::Ecx)),false);
 goto L41B71081;
L41B71081: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71081u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x70], xmm0 */ store_xmm((g(R::Esi)+0x70u),0u,true);
 goto L41B71085;
L41B71085: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71085u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x80] */ load_xmm((g(R::Esi)+0x80u),0u,true);
 goto L41B7108C;
L41B7108C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7108Cu,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx + 0x10] */ xor_xmm_memory(0u,(g(R::Ecx)+0x10u),false);
 goto L41B71090;
L41B71090: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71090u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x80], xmm0 */ store_xmm((g(R::Esi)+0x80u),0u,true);
 goto L41B71097;
L41B71097: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71097u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf4be5ed */ store((g(R::Esi)+0x4u),0xCF4BE5EDu,4u,true);
 goto L41B7109E;
L41B7109E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7109Eu,cpu,fp,flags); /* mov dword ptr [esi], 0x48fbac0a */ store((g(R::Esi)),0x48FBAC0Au,4u,true);
 goto L41B710A4;
L41B710A4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710A4u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B710A6;
L41B710A6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710A6u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B710A9;
L41B710A9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710A9u,cpu,fp,flags); /* mov dword ptr [esi + 0x24], edx */ store((g(R::Esi)+0x24u),g(R::Edx),4u,true);
 goto L41B710AC;
L41B710AC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710ACu,cpu,fp,flags); /* mov dword ptr [esi + 0x20], ecx */ store((g(R::Esi)+0x20u),g(R::Ecx),4u,true);
 goto L41B710AF;
L41B710AF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710AFu,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xca35df9d */ store((g(R::Esi)+0x4u),0xCA35DF9Du,4u,true);
 goto L41B710B6;
L41B710B6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710B6u,cpu,fp,flags); /* mov dword ptr [esi], 0x8c365cd0 */ store((g(R::Esi)),0x8C365CD0u,4u,true);
 goto L41B710BC;
L41B710BC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710BCu,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B710BE;
L41B710BE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710BEu,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B710C1;
L41B710C1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710C1u,cpu,fp,flags); /* mov dword ptr [esi + 0x2c], edx */ store((g(R::Esi)+0x2Cu),g(R::Edx),4u,true);
 goto L41B710C4;
L41B710C4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710C4u,cpu,fp,flags); /* mov dword ptr [esi + 0x28], ecx */ store((g(R::Esi)+0x28u),g(R::Ecx),4u,true);
 goto L41B710C7;
L41B710C7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710C7u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf268488 */ store((g(R::Esi)+0x4u),0xCF268488u,4u,true);
 goto L41B710CE;
L41B710CE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710CEu,cpu,fp,flags); /* mov dword ptr [esi], 0x1c92f367 */ store((g(R::Esi)),0x1C92F367u,4u,true);
 goto L41B710D4;
L41B710D4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710D4u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B710D6;
L41B710D6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710D6u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B710D9;
L41B710D9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710D9u,cpu,fp,flags); /* mov dword ptr [esi + 4], edx */ store((g(R::Esi)+0x4u),g(R::Edx),4u,true);
 goto L41B710DC;
L41B710DC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710DCu,cpu,fp,flags); /* mov dword ptr [esi], ecx */ store((g(R::Esi)),g(R::Ecx),4u,true);
 goto L41B710DE;
L41B710DE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710DEu,cpu,fp,flags); /* mov dword ptr [esi + 0x44], 0xca35df9d */ store((g(R::Esi)+0x44u),0xCA35DF9Du,4u,true);
 goto L41B710E5;
L41B710E5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710E5u,cpu,fp,flags); /* mov dword ptr [esi + 0x40], 0x8c365cd0 */ store((g(R::Esi)+0x40u),0x8C365CD0u,4u,true);
 goto L41B710EC;
L41B710EC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710ECu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x40] */ set(R::Ecx,load((g(R::Esi)+0x40u),4u,true));
 goto L41B710EF;
L41B710EF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710EFu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x44] */ set(R::Edx,load((g(R::Esi)+0x44u),4u,true));
 goto L41B710F2;
L41B710F2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710F2u,cpu,fp,flags); /* mov dword ptr [esi + 0xc], edx */ store((g(R::Esi)+0xCu),g(R::Edx),4u,true);
 goto L41B710F5;
L41B710F5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710F5u,cpu,fp,flags); /* mov dword ptr [esi + 8], ecx */ store((g(R::Esi)+0x8u),g(R::Ecx),4u,true);
 goto L41B710F8;
L41B710F8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710F8u,cpu,fp,flags); /* mov dword ptr [esi + 0x40], eax */ store((g(R::Esi)+0x40u),g(R::Eax),4u,true);
 goto L41B710FB;
L41B710FB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B710FBu,cpu,fp,flags); /* mov dword ptr [esi + 0x44], 0 */ store((g(R::Esi)+0x44u),0x0u,4u,true);
 goto L41B71102;
L41B71102: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71102u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x40] */ set(R::Ecx,load((g(R::Esi)+0x40u),4u,true));
 goto L41B71105;
L41B71105: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71105u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x44] */ set(R::Edx,load((g(R::Esi)+0x44u),4u,true));
 goto L41B71108;
L41B71108: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71108u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x20] */ load_xmm((g(R::Esi)+0x20u),0u,true);
 goto L41B7110C;
L41B7110C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7110Cu,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx] */ xor_xmm_memory(0u,(g(R::Ecx)),false);
 goto L41B7110F;
L41B7110F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7110Fu,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x20], xmm0 */ store_xmm((g(R::Esi)+0x20u),0u,true);
 goto L41B71113;
L41B71113: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71113u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xbc03a4fb */ store((g(R::Esi)+0x4u),0xBC03A4FBu,4u,true);
 goto L41B7111A;
L41B7111A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7111Au,cpu,fp,flags); /* mov dword ptr [esi], 0x39b28042 */ store((g(R::Esi)),0x39B28042u,4u,true);
 goto L41B71120;
L41B71120: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71120u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B71122;
L41B71122: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71122u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B71125;
L41B71125: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71125u,cpu,fp,flags); /* mov dword ptr [esi + 0x44], edx */ store((g(R::Esi)+0x44u),g(R::Edx),4u,true);
 goto L41B71128;
L41B71128: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71128u,cpu,fp,flags); /* mov dword ptr [esi + 0x40], ecx */ store((g(R::Esi)+0x40u),g(R::Ecx),4u,true);
 goto L41B7112B;
L41B7112B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7112Bu,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xca35d5ad */ store((g(R::Esi)+0x4u),0xCA35D5ADu,4u,true);
 goto L41B71132;
L41B71132: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71132u,cpu,fp,flags); /* mov dword ptr [esi], 0xac4535f0 */ store((g(R::Esi)),0xAC4535F0u,4u,true);
 goto L41B71138;
L41B71138: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71138u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B7113A;
L41B7113A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7113Au,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B7113D;
L41B7113D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7113Du,cpu,fp,flags); /* mov dword ptr [esi + 0x4c], edx */ store((g(R::Esi)+0x4Cu),g(R::Edx),4u,true);
 goto L41B71140;
L41B71140: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71140u,cpu,fp,flags); /* mov dword ptr [esi + 0x48], ecx */ store((g(R::Esi)+0x48u),g(R::Ecx),4u,true);
 goto L41B71143;
L41B71143: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71143u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf268488 */ store((g(R::Esi)+0x4u),0xCF268488u,4u,true);
 goto L41B7114A;
L41B7114A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7114Au,cpu,fp,flags); /* mov dword ptr [esi], 0x1c92f367 */ store((g(R::Esi)),0x1C92F367u,4u,true);
 goto L41B71150;
L41B71150: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71150u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B71152;
L41B71152: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71152u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B71155;
L41B71155: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71155u,cpu,fp,flags); /* mov dword ptr [esi + 4], edx */ store((g(R::Esi)+0x4u),g(R::Edx),4u,true);
 goto L41B71158;
L41B71158: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71158u,cpu,fp,flags); /* mov dword ptr [esi], ecx */ store((g(R::Esi)),g(R::Ecx),4u,true);
 goto L41B7115A;
L41B7115A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7115Au,cpu,fp,flags); /* mov dword ptr [esi + 0x3c], 0xca35df9d */ store((g(R::Esi)+0x3Cu),0xCA35DF9Du,4u,true);
 goto L41B71161;
L41B71161: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71161u,cpu,fp,flags); /* mov dword ptr [esi + 0x38], 0x8c365cd0 */ store((g(R::Esi)+0x38u),0x8C365CD0u,4u,true);
 goto L41B71168;
L41B71168: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71168u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x38] */ set(R::Ecx,load((g(R::Esi)+0x38u),4u,true));
 goto L41B7116B;
L41B7116B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7116Bu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x3c] */ set(R::Edx,load((g(R::Esi)+0x3Cu),4u,true));
 goto L41B7116E;
L41B7116E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7116Eu,cpu,fp,flags); /* mov dword ptr [esi + 0xc], edx */ store((g(R::Esi)+0xCu),g(R::Edx),4u,true);
 goto L41B71171;
L41B71171: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71171u,cpu,fp,flags); /* mov dword ptr [esi + 8], ecx */ store((g(R::Esi)+0x8u),g(R::Ecx),4u,true);
 goto L41B71174;
L41B71174: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71174u,cpu,fp,flags); /* mov dword ptr [esi + 0x38], eax */ store((g(R::Esi)+0x38u),g(R::Eax),4u,true);
 goto L41B71177;
L41B71177: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71177u,cpu,fp,flags); /* mov dword ptr [esi + 0x3c], 0 */ store((g(R::Esi)+0x3Cu),0x0u,4u,true);
 goto L41B7117E;
L41B7117E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7117Eu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x38] */ set(R::Eax,load((g(R::Esi)+0x38u),4u,true));
 goto L41B71181;
L41B71181: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71181u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x3c] */ set(R::Ecx,load((g(R::Esi)+0x3Cu),4u,true));
 goto L41B71184;
L41B71184: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71184u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x40] */ load_xmm((g(R::Esi)+0x40u),0u,true);
 goto L41B71188;
L41B71188: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71188u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [eax] */ xor_xmm_memory(0u,(g(R::Eax)),false);
 goto L41B7118B;
L41B7118B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7118Bu,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x40], xmm0 */ store_xmm((g(R::Esi)+0x40u),0u,true);
 goto L41B7118F;
L41B7118F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7118Fu,cpu,fp,flags); /* lea eax, [esi + 0x50] */ set(R::Eax,(g(R::Esi)+0x50u));
 goto L41B71192;
L41B71192: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71192u,cpu,fp,flags); /* lea ecx, [esi + 0x70] */ set(R::Ecx,(g(R::Esi)+0x70u));
 goto L41B71195;
L41B71195: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71195u,cpu,fp,flags); /* lea edx, [esi + 0x20] */ set(R::Edx,(g(R::Esi)+0x20u));
 goto L41B71198;
L41B71198: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71198u,cpu,fp,flags); /* lea edi, [esi + 0x40] */ set(R::Edi,(g(R::Esi)+0x40u));
 goto L41B7119B;
L41B7119B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7119Bu,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L41B7119C;
L41B7119C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7119Cu,cpu,fp,flags); /* push ecx */ cpu.push_word(g(R::Ecx));
 goto L41B7119D;
L41B7119D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7119Du,cpu,fp,flags); /* push edx */ cpu.push_word(g(R::Edx));
 goto L41B7119E;
L41B7119E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7119Eu,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L41B7119F;
L41B7119F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7119Fu,cpu,fp,flags); /* call 0x41bc0660 */ invoke(Algorithm::Formatter,0x41B7119Fu);
 goto L41B711A4;
L41B711A4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711A4u,cpu,fp,flags); /* add esp, 0x10 */ {const U left=g(R::Esp),right=0x10u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B711A7;
L41B711A7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711A7u,cpu,fp,flags); /* mov edi, dword ptr [0x42515da0] */ set(R::Edi,load((0x42515DA0u),4u,false));
 goto L41B711AD;
L41B711AD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711ADu,cpu,fp,flags); /* add edi, dword ptr [esi + 0x6c] */ {const U left=g(R::Edi),right=load((g(R::Esi)+0x6Cu),4u,true),result=left+right;set(R::Edi,result);arithmetic(left,right,result,true,32);}
 goto L41B711B0;
L41B711B0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711B0u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x90] */ set(R::Ecx,load((g(R::Esi)+0x90u),4u,true));
 goto L41B711B6;
L41B711B6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711B6u,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L41B711B8;
L41B711B8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711B8u,cpu,fp,flags); /* call dword ptr [eax + 0x28] */ {const U table=g(R::Eax),target=load(table+0x28u,4,false);invoke(Algorithm::Index,0x41B711B8u,3u,table,target);}
 goto L41B711BB;
L41B711BB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711BBu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x94] */ set(R::Ecx,load((g(R::Esi)+0x94u),4u,true));
 goto L41B711C1;
L41B711C1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711C1u,cpu,fp,flags); /* cmp ecx, dword ptr [edi + eax*4] */ {const U left=g(R::Ecx),right=load((g(R::Edi)+g(R::Eax)*4u),4u,false);compare(left,right,32);}
 goto L41B711C4;
L41B711C4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711C4u,cpu,fp,flags); /* je 0x41b711f8 */ if(equal())goto L41B711F8;goto L41B711C6;
L41B711C6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711C6u,cpu,fp,flags); /* xor ebx, ebx */ {set(R::Ebx,0);logical(0,32);}
 goto L41B711C8;
L41B711C8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711C8u,cpu,fp,flags); /* jmp 0x41b71239 */ goto L41B71239;
L41B711CA: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711CAu,cpu,fp,flags); /* mov eax, dword ptr [0x424fdd98] */ set(R::Eax,load((0x424FDD98u),4u,false));
 goto L41B711CF;
L41B711CF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711CFu,cpu,fp,flags); /* cmp eax, ecx */ {const U left=g(R::Eax),right=g(R::Ecx);compare(left,right,32);}
 goto L41B711D1;
L41B711D1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711D1u,cpu,fp,flags); /* jg 0x41b71402 */ if(greater())goto L41B71402;goto L41B711D7;
L41B711D7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711D7u,cpu,fp,flags); /* mov edx, dword ptr [0x424fddbc] */ set(R::Edx,load((0x424FDDBCu),4u,false));
 goto L41B711DD;
L41B711DD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711DDu,cpu,fp,flags); /* mov edi, dword ptr [ebp + 8] */ set(R::Edi,load((g(R::Ebp)+0x8u),4u,true));
 goto L41B711E0;
L41B711E0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711E0u,cpu,fp,flags); /* mov edi, dword ptr [edx + edi] */ set(R::Edi,load((g(R::Edx)+g(R::Edi)),4u,false));
 goto L41B711E3;
L41B711E3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711E3u,cpu,fp,flags); /* cmp eax, ecx */ {const U left=g(R::Eax),right=g(R::Ecx);compare(left,right,32);}
 goto L41B711E5;
L41B711E5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711E5u,cpu,fp,flags); /* jg 0x41b714bc */ if(greater())goto L41B714BC;goto L41B711EB;
L41B711EB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711EBu,cpu,fp,flags); /* mov eax, dword ptr [0x424fddbc] */ set(R::Eax,load((0x424FDDBCu),4u,false));
 goto L41B711F0;
L41B711F0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711F0u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x6c] */ set(R::Ecx,load((g(R::Esi)+0x6Cu),4u,true));
 goto L41B711F3;
L41B711F3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711F3u,cpu,fp,flags); /* cmp edi, dword ptr [eax + ecx] */ {const U left=g(R::Edi),right=load((g(R::Eax)+g(R::Ecx)),4u,false);compare(left,right,32);}
 goto L41B711F6;
L41B711F6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711F6u,cpu,fp,flags); /* jne 0x41b711c6 */ if(!equal())goto L41B711C6;goto L41B711F8;
L41B711F8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711F8u,cpu,fp,flags); /* mov eax, dword ptr [0x42515d68] */ set(R::Eax,load((0x42515D68u),4u,false));
 goto L41B711FD;
L41B711FD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B711FDu,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41B71203;
L41B71203: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71203u,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B71203u));
 goto L41B7120A;
L41B7120A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7120Au,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41B7120D;
L41B7120D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7120Du,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L41B71213;
L41B71213: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71213u,cpu,fp,flags); /* jg 0x41b71569 */ if(greater())goto L41B71569;goto L41B71219;
L41B71219: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71219u,cpu,fp,flags); /* mov ecx, dword ptr [0x42515d80] */ set(R::Ecx,load((0x42515D80u),4u,false));
 goto L41B7121F;
L41B7121F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7121Fu,cpu,fp,flags); /* test ecx, ecx */ {const U left=g(R::Ecx),right=g(R::Ecx),result=left&right;logical(result,32);}
 goto L41B71221;
L41B71221: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71221u,cpu,fp,flags); /* je 0x41b71239 */ if(equal())goto L41B71239;goto L41B71223;
L41B71223: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71223u,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L41B71225;
L41B71225: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71225u,cpu,fp,flags); /* mov eax, dword ptr [eax + 0x34] */ {const U table=g(R::Eax),target=load(table+0x34u,4,false);final_integer_table=table;set(R::Eax,target);}
 goto L41B71228;
L41B71228: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71228u,cpu,fp,flags); /* mov dword ptr [esi + 0xa8], 0xffffffff */ store((g(R::Esi)+0xA8u),0xFFFFFFFFu,4u,true);
 goto L41B71232;
L41B71232: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71232u,cpu,fp,flags); /* call eax */ if(!final_integer_table)unsupported("relation final target lacks its actual source table");invoke(Algorithm::Integer,0x41B71232u,2u,*final_integer_table,g(R::Eax));
 goto L41B71234;
L41B71234: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71234u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax),result=left&right;logical(result,32);}
 goto L41B71236;
L41B71236: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71236u,cpu,fp,flags); /* sete bl */ cpu.reg(R::Ebx).write_masked(0xFFu,(equal()?1u:0u));
 goto L41B71239;
L41B71239: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71239u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0xa0] */ set(R::Eax,load((g(R::Esi)+0xA0u),4u,true));
 goto L41B7123F;
L41B7123F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7123Fu,cpu,fp,flags); /* mov dword ptr fs:[0], eax */ cpu.define_exception_chain_head(g(R::Eax));
 goto L41B71245;
L41B71245: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71245u,cpu,fp,flags); /* mov eax, ebx */ cpu.reg(R::Eax)=cpu.reg(R::Ebx);
 goto L41B71247;
L41B71247: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71247u,cpu,fp,flags); /* lea esp, [ebp - 0xc] */ set(R::Esp,(g(R::Ebp)+0xFFFFFFF4u));
 goto L41B7124A;
L41B7124A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7124Au,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L41B7124B;
L41B7124B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7124Bu,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
 goto L41B7124C;
L41B7124C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7124Cu,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());
 goto L41B7124D;
L41B7124D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7124Du,cpu,fp,flags); /* pop ebp */ set(R::Ebp,cpu.pop_word());
 goto L41B7124E;
L41B7124E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7124Eu,cpu,fp,flags); /* ret 4 */ cpu.return_from_closed(parent.return_eip,4);return;
L41B71251: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71251u,cpu,fp,flags); /* push 0x42515d90 */ cpu.push_word(0x42515D90u);
 goto L41B71256;
L41B71256: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71256u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41B71256u);
 goto L41B7125B;
L41B7125B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7125Bu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B7125E;
L41B7125E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7125Eu,cpu,fp,flags); /* cmp dword ptr [0x42515d90], -1 */ {const U left=load((0x42515D90u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B71265;
L41B71265: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71265u,cpu,fp,flags); /* jne 0x41b70b65 */ if(!equal())goto L41B70B65;goto L41B7126B;
L41B7126B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7126Bu,cpu,fp,flags); /* mov eax, dword ptr [0x424b1c50] */ set(R::Eax,load((0x424B1C50u),4u,false));
 goto L41B71270;
L41B71270: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71270u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41B71276;
L41B71276: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71276u,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B71276u));
 goto L41B7127D;
L41B7127D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7127Du,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41B71280;
L41B71280: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71280u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L41B71286;
L41B71286: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71286u,cpu,fp,flags); /* jg 0x41b71894 */ if(greater())goto L41B71894;goto L41B7128C;
L41B7128C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7128Cu,cpu,fp,flags); /* mov dword ptr [esi + 0xa8], 0 */ store((g(R::Esi)+0xA8u),0x0u,4u,true);
 goto L41B71296;
L41B71296: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71296u,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
 goto L41B7129B;
L41B7129B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7129Bu,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L41B7129D;
L41B7129D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7129Du,cpu,fp,flags); /* push 0xd3001122 */ cpu.push_word(0xD3001122u);
 goto L41B712A2;
L41B712A2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B712A2u,cpu,fp,flags); /* push 0x72822e7f */ cpu.push_word(0x72822E7Fu);
 goto L41B712A7;
L41B712A7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B712A7u,cpu,fp,flags); /* call 0x41b89800 */ invoke(Algorithm::Property,0x41B712A7u);
 goto L41B712AC;
L41B712AC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B712ACu,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
 goto L41B712B2;
L41B712B2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B712B2u,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ {const U left=g(R::Ecx),right=0xFFFEDEFEu;compare(left,right,32);}
 goto L41B712B8;
L41B712B8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B712B8u,cpu,fp,flags); /* ja 0x41b712d5 */ if(!(above()))unsupported("relation opaque alternative at41B712B8");goto L41B712D5;
L41B712D5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B712D5u,cpu,fp,flags); /* mov dword ptr [0x42515db0], eax */ store((0x42515DB0u),g(R::Eax),4u,false);
 goto L41B712DA;
L41B712DA: FC_RELATION_SHARED_NATIVE_TRACE(0x41B712DAu,cpu,fp,flags); /* push 0x42515d90 */ cpu.push_word(0x42515D90u);
 goto L41B712DF;
L41B712DF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B712DFu,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41B712DFu);
 goto L41B712E4;
L41B712E4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B712E4u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B712E7;
L41B712E7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B712E7u,cpu,fp,flags); /* mov edi, dword ptr [ebp + 8] */ set(R::Edi,load((g(R::Ebp)+0x8u),4u,true));
 goto L41B712EA;
L41B712EA: FC_RELATION_SHARED_NATIVE_TRACE(0x41B712EAu,cpu,fp,flags); /* jmp 0x41b70b65 */ goto L41B70B65;
L41B712EF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B712EFu,cpu,fp,flags); /* push 0x42515d90 */ cpu.push_word(0x42515D90u);
 goto L41B712F4;
L41B712F4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B712F4u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41B712F4u);
 goto L41B712F9;
L41B712F9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B712F9u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B712FC;
L41B712FC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B712FCu,cpu,fp,flags); /* cmp dword ptr [0x42515d90], -1 */ {const U left=load((0x42515D90u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B71303;
L41B71303: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71303u,cpu,fp,flags); /* jne 0x41b70b97 */ if(!equal())goto L41B70B97;goto L41B71309;
L41B71309: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71309u,cpu,fp,flags); /* mov dword ptr [esi + 0x90], edi */ store((g(R::Esi)+0x90u),g(R::Edi),4u,true);
 goto L41B7130F;
L41B7130F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7130Fu,cpu,fp,flags); /* mov eax, dword ptr [0x424b1c50] */ set(R::Eax,load((0x424B1C50u),4u,false));
 goto L41B71314;
L41B71314: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71314u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41B7131A;
L41B7131A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7131Au,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B7131Au));
 goto L41B71321;
L41B71321: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71321u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41B71324;
L41B71324: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71324u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L41B7132A;
L41B7132A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7132Au,cpu,fp,flags); /* jg 0x41b718eb */ if(greater())goto L41B718EB;goto L41B71330;
L41B71330: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71330u,cpu,fp,flags); /* mov dword ptr [esi + 0xa8], 1 */ store((g(R::Esi)+0xA8u),0x1u,4u,true);
 goto L41B7133A;
L41B7133A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7133Au,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
 goto L41B7133F;
L41B7133F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7133Fu,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L41B71341;
L41B71341: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71341u,cpu,fp,flags); /* push 0xd3001122 */ cpu.push_word(0xD3001122u);
 goto L41B71346;
L41B71346: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71346u,cpu,fp,flags); /* push 0x72822e7f */ cpu.push_word(0x72822E7Fu);
 goto L41B7134B;
L41B7134B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7134Bu,cpu,fp,flags); /* call 0x41b89800 */ invoke(Algorithm::Property,0x41B7134Bu);
 goto L41B71350;
L41B71350: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71350u,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
 goto L41B71356;
L41B71356: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71356u,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ {const U left=g(R::Ecx),right=0xFFFEDEFEu;compare(left,right,32);}
 goto L41B7135C;
L41B7135C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7135Cu,cpu,fp,flags); /* ja 0x41b7138b */ if(!(above()))unsupported("relation opaque alternative at41B7135C");goto L41B7138B;
L41B7138B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7138Bu,cpu,fp,flags); /* mov dword ptr [0x42515db0], eax */ store((0x42515DB0u),g(R::Eax),4u,false);
 goto L41B71390;
L41B71390: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71390u,cpu,fp,flags); /* push 0x42515d90 */ cpu.push_word(0x42515D90u);
 goto L41B71395;
L41B71395: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71395u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41B71395u);
 goto L41B7139A;
L41B7139A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7139Au,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B7139D;
L41B7139D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7139Du,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x90] */ set(R::Edi,load((g(R::Esi)+0x90u),4u,true));
 goto L41B713A3;
L41B713A3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713A3u,cpu,fp,flags); /* jmp 0x41b70b97 */ goto L41B70B97;
L41B713A8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713A8u,cpu,fp,flags); /* push 0x42515ce0 */ cpu.push_word(0x42515CE0u);
 goto L41B713AD;
L41B713AD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713ADu,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41B713ADu);
 goto L41B713B2;
L41B713B2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713B2u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B713B5;
L41B713B5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713B5u,cpu,fp,flags); /* cmp dword ptr [0x42515ce0], -1 */ {const U left=load((0x42515CE0u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B713BC;
L41B713BC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713BCu,cpu,fp,flags); /* jne 0x41b70bdf */ if(!equal())goto L41B70BDF;goto L41B713C2;
L41B713C2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713C2u,cpu,fp,flags); /* mov eax, 0xb653cc27 */ set(R::Eax,c.operands.instruction_operand_word(0x41B713C3u));
 goto L41B713C7;
L41B713C7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713C7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713C8;
L41B713C8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713C8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713C9;
L41B713C9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713C9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713CA;
L41B713CA: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713CAu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713CB;
L41B713CB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713CBu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713CC;
L41B713CC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713CCu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713CD;
L41B713CD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713CDu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713CE;
L41B713CE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713CEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713CF;
L41B713CF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713CFu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713D0;
L41B713D0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713D0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713D1;
L41B713D1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713D1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713D2;
L41B713D2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713D2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713D3;
L41B713D3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713D3u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713D4;
L41B713D4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713D4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713D5;
L41B713D5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713D5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713D6;
L41B713D6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713D6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713D7;
L41B713D7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713D7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713D8;
L41B713D8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713D8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713D9;
L41B713D9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713D9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713DA;
L41B713DA: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713DAu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713DB;
L41B713DB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713DBu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713DC;
L41B713DC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713DCu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713DD;
L41B713DD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713DDu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713DE;
L41B713DE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713DEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713DF;
L41B713DF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713DFu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713E0;
L41B713E0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713E0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713E1;
L41B713E1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713E1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713E2;
L41B713E2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713E2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B713E3;
L41B713E3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713E3u,cpu,fp,flags); /* jmp 0x41b713e5 */ goto L41B713E5;
L41B713E5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713E5u,cpu,fp,flags); /* mov dword ptr [esi], eax */ store((g(R::Esi)),g(R::Eax),4u,true);
 goto L41B713E7;
L41B713E7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713E7u,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B713E9;
L41B713E9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713E9u,cpu,fp,flags); /* mov eax, dword ptr [eax] */ set(R::Eax,load((g(R::Eax)),4u,false));
 goto L41B713EB;
L41B713EB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713EBu,cpu,fp,flags); /* mov dword ptr [0x42515c80], eax */ store((0x42515C80u),g(R::Eax),4u,false);
 goto L41B713F0;
L41B713F0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713F0u,cpu,fp,flags); /* push 0x42515ce0 */ cpu.push_word(0x42515CE0u);
 goto L41B713F5;
L41B713F5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713F5u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41B713F5u);
 goto L41B713FA;
L41B713FA: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713FAu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B713FD;
L41B713FD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B713FDu,cpu,fp,flags); /* jmp 0x41b70bdf */ goto L41B70BDF;
L41B71402: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71402u,cpu,fp,flags); /* push 0x424fdd98 */ cpu.push_word(0x424FDD98u);
 goto L41B71407;
L41B71407: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71407u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41B71407u);
 goto L41B7140C;
L41B7140C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7140Cu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B7140F;
L41B7140F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7140Fu,cpu,fp,flags); /* mov eax, dword ptr [0x424fdd98] */ set(R::Eax,load((0x424FDD98u),4u,false));
 goto L41B71414;
L41B71414: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71414u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41B7141A;
L41B7141A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7141Au,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B7141Au));
 goto L41B71421;
L41B71421: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71421u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41B71424;
L41B71424: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71424u,cpu,fp,flags); /* mov ecx, dword ptr [ecx + 8] */ set(R::Ecx,load((g(R::Ecx)+0x8u),4u,false));
 goto L41B7142A;
L41B7142A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7142Au,cpu,fp,flags); /* cmp eax, -1 */ {const U left=g(R::Eax),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B7142D;
L41B7142D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7142Du,cpu,fp,flags); /* jne 0x41b714b5 */ if(!equal())goto L41B714B5;goto L41B71433;
L41B71433: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71433u,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], ecx */ {const U left=load((0x424B1C50u),4u,false),right=g(R::Ecx);compare(left,right,32);}
 goto L41B71439;
L41B71439: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71439u,cpu,fp,flags); /* jg 0x41b7194c */ if(greater())goto L41B7194C;goto L41B7143F;
L41B7143F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7143Fu,cpu,fp,flags); /* mov dword ptr [esi + 0xa8], 4 */ store((g(R::Esi)+0xA8u),0x4u,4u,true);
 goto L41B71449;
L41B71449: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71449u,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
 goto L41B7144E;
L41B7144E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7144Eu,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L41B71450;
L41B71450: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71450u,cpu,fp,flags); /* push 0x44294a51 */ cpu.push_word(0x44294A51u);
 goto L41B71455;
L41B71455: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71455u,cpu,fp,flags); /* push 0x66a47c54 */ cpu.push_word(0x66A47C54u);
 goto L41B7145A;
L41B7145A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7145Au,cpu,fp,flags); /* call 0x41b89800 */ invoke(Algorithm::Property,0x41B7145Au);
 goto L41B7145F;
L41B7145F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7145Fu,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
 goto L41B71465;
L41B71465: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71465u,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ {const U left=g(R::Ecx),right=0xFFFEDEFEu;compare(left,right,32);}
 goto L41B7146B;
L41B7146B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7146Bu,cpu,fp,flags); /* ja 0x41b71488 */ if(!(above()))unsupported("relation opaque alternative at41B7146B");goto L41B71488;
L41B71488: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71488u,cpu,fp,flags); /* mov dword ptr [0x424fddbc], eax */ store((0x424FDDBCu),g(R::Eax),4u,false);
 goto L41B7148D;
L41B7148D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7148Du,cpu,fp,flags); /* push 0x424fdd98 */ cpu.push_word(0x424FDD98u);
 goto L41B71492;
L41B71492: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71492u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41B71492u);
 goto L41B71497;
L41B71497: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71497u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B7149A;
L41B7149A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7149Au,cpu,fp,flags); /* mov eax, dword ptr [0x424fdd98] */ set(R::Eax,load((0x424FDD98u),4u,false));
 goto L41B7149F;
L41B7149F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7149Fu,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41B714A5;
L41B714A5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714A5u,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B714A5u));
 goto L41B714AC;
L41B714AC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714ACu,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41B714AF;
L41B714AF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714AFu,cpu,fp,flags); /* mov ecx, dword ptr [ecx + 8] */ set(R::Ecx,load((g(R::Ecx)+0x8u),4u,false));
 goto L41B714B5;
L41B714B5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714B5u,cpu,fp,flags); /* mov bl, 1 */ cpu.reg(R::Ebx).write_masked(0xFFu,(0x1u));
 goto L41B714B7;
L41B714B7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714B7u,cpu,fp,flags); /* jmp 0x41b711d7 */ goto L41B711D7;
L41B714BC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714BCu,cpu,fp,flags); /* push 0x424fdd98 */ cpu.push_word(0x424FDD98u);
 goto L41B714C1;
L41B714C1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714C1u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41B714C1u);
 goto L41B714C6;
L41B714C6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714C6u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B714C9;
L41B714C9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714C9u,cpu,fp,flags); /* cmp dword ptr [0x424fdd98], -1 */ {const U left=load((0x424FDD98u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B714D0;
L41B714D0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714D0u,cpu,fp,flags); /* jne 0x41b711eb */ if(!equal())goto L41B711EB;goto L41B714D6;
L41B714D6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714D6u,cpu,fp,flags); /* mov dword ptr [esi + 0x90], edi */ store((g(R::Esi)+0x90u),g(R::Edi),4u,true);
 goto L41B714DC;
L41B714DC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714DCu,cpu,fp,flags); /* mov eax, dword ptr [0x424b1c50] */ set(R::Eax,load((0x424B1C50u),4u,false));
 goto L41B714E1;
L41B714E1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714E1u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41B714E7;
L41B714E7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714E7u,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B714E7u));
 goto L41B714EE;
L41B714EE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714EEu,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41B714F1;
L41B714F1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714F1u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L41B714F7;
L41B714F7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714F7u,cpu,fp,flags); /* jg 0x41b719a3 */ if(greater())goto L41B719A3;goto L41B714FD;
L41B714FD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B714FDu,cpu,fp,flags); /* mov dword ptr [esi + 0xa8], 5 */ store((g(R::Esi)+0xA8u),0x5u,4u,true);
 goto L41B71507;
L41B71507: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71507u,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
 goto L41B7150C;
L41B7150C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7150Cu,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L41B7150E;
L41B7150E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7150Eu,cpu,fp,flags); /* push 0x44294a51 */ cpu.push_word(0x44294A51u);
 goto L41B71513;
L41B71513: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71513u,cpu,fp,flags); /* push 0x66a47c54 */ cpu.push_word(0x66A47C54u);
 goto L41B71518;
L41B71518: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71518u,cpu,fp,flags); /* call 0x41b89800 */ invoke(Algorithm::Property,0x41B71518u);
 goto L41B7151D;
L41B7151D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7151Du,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
 goto L41B71523;
L41B71523: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71523u,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ {const U left=g(R::Ecx),right=0xFFFEDEFEu;compare(left,right,32);}
 goto L41B71529;
L41B71529: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71529u,cpu,fp,flags); /* ja 0x41b7154a */ if(!(above()))unsupported("relation opaque alternative at41B71529");goto L41B7154A;
L41B7154A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7154Au,cpu,fp,flags); /* mov dword ptr [0x424fddbc], eax */ store((0x424FDDBCu),g(R::Eax),4u,false);
 goto L41B7154F;
L41B7154F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7154Fu,cpu,fp,flags); /* push 0x424fdd98 */ cpu.push_word(0x424FDD98u);
 goto L41B71554;
L41B71554: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71554u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41B71554u);
 goto L41B71559;
L41B71559: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71559u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B7155C;
L41B7155C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7155Cu,cpu,fp,flags); /* mov bl, 1 */ cpu.reg(R::Ebx).write_masked(0xFFu,(0x1u));
 goto L41B7155E;
L41B7155E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7155Eu,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x90] */ set(R::Edi,load((g(R::Esi)+0x90u),4u,true));
 goto L41B71564;
L41B71564: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71564u,cpu,fp,flags); /* jmp 0x41b711eb */ goto L41B711EB;
L41B71569: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71569u,cpu,fp,flags); /* push 0x42515d68 */ cpu.push_word(0x42515D68u);
 goto L41B7156E;
L41B7156E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7156Eu,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41B7156Eu);
 goto L41B71573;
L41B71573: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71573u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B71576;
L41B71576: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71576u,cpu,fp,flags); /* cmp dword ptr [0x42515d68], -1 */ {const U left=load((0x42515D68u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B7157D;
L41B7157D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7157Du,cpu,fp,flags); /* jne 0x41b71219 */ if(!equal())goto L41B71219;goto L41B71583;
L41B71583: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71583u,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L41B71589;
L41B71589: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71589u,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L41B7158F;
L41B7158F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7158Fu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41B71595;
L41B71595: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71595u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41B7159B;
L41B7159B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7159Bu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41B715A1;
L41B715A1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715A1u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41B715A4;
L41B715A4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715A4u,cpu,fp,flags); /* mov eax, 0x80 */ set(R::Eax,0x80u);
 goto L41B715A9;
L41B715A9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715A9u,cpu,fp,flags); /* ror eax, 5 */ rotate(R::Eax,0x5u,false);
 goto L41B715AC;
L41B715AC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715ACu,cpu,fp,flags); /* ror esi, 0x20 */ rotate(R::Esi,0x20u,false);
 goto L41B715AF;
L41B715AF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715AFu,cpu,fp,flags); /* rol eax, 4 */ rotate(R::Eax,0x4u,true);
 goto L41B715B2;
L41B715B2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715B2u,cpu,fp,flags); /* rol eax, 9 */ rotate(R::Eax,0x9u,true);
 goto L41B715B5;
L41B715B5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715B5u,cpu,fp,flags); /* ror eax, 7 */ rotate(R::Eax,0x7u,false);
 goto L41B715B8;
L41B715B8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715B8u,cpu,fp,flags); /* ror eax, 0x10 */ rotate(R::Eax,0x10u,false);
 goto L41B715BB;
L41B715BB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715BBu,cpu,fp,flags); /* rol eax, 0xc */ rotate(R::Eax,0xCu,true);
 goto L41B715BE;
L41B715BE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715BEu,cpu,fp,flags); /* ror eax, 0xb */ rotate(R::Eax,0xBu,false);
 goto L41B715C1;
L41B715C1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715C1u,cpu,fp,flags); /* rol eax, 0xc */ rotate(R::Eax,0xCu,true);
 goto L41B715C4;
L41B715C4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715C4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B715C5;
L41B715C5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715C5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B715C6;
L41B715C6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715C6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B715C7;
L41B715C7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715C7u,cpu,fp,flags); /* mov dword ptr [esi], eax */ store((g(R::Esi)),g(R::Eax),4u,true);
 goto L41B715C9;
L41B715C9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715C9u,cpu,fp,flags); /* mov dword ptr [esi + 0xa8], 6 */ store((g(R::Esi)+0xA8u),0x6u,4u,true);
 goto L41B715D3;
L41B715D3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715D3u,cpu,fp,flags); /* cmp dword ptr [esi], ecx */ {const U left=load((g(R::Esi)),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L41B715D5;
L41B715D5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B715D5u,cpu,fp,flags); /* je 0x41b71603 */ if(!(equal()))unsupported("relation opaque alternative at41B715D5");goto L41B71603;
L41B71603: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71603u,cpu,fp,flags); /* mov eax, 0xbb6a0db8 */ set(R::Eax,c.operands.instruction_operand_word(0x41B71604u));
 goto L41B71608;
L41B71608: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71608u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71609;
L41B71609: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71609u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B7160A;
L41B7160A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7160Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B7160B;
L41B7160B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7160Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B7160C;
L41B7160C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7160Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B7160D;
L41B7160D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7160Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B7160E;
L41B7160E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7160Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B7160F;
L41B7160F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7160Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71610;
L41B71610: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71610u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71611;
L41B71611: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71611u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71612;
L41B71612: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71612u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71613;
L41B71613: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71613u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71614;
L41B71614: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71614u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71615;
L41B71615: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71615u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71616;
L41B71616: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71616u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71617;
L41B71617: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71617u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71618;
L41B71618: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71618u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71619;
L41B71619: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71619u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B7161A;
L41B7161A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7161Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B7161B;
L41B7161B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7161Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B7161C;
L41B7161C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7161Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B7161D;
L41B7161D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7161Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B7161E;
L41B7161E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7161Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B7161F;
L41B7161F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7161Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71620;
L41B71620: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71620u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71621;
L41B71621: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71621u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71622;
L41B71622: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71622u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71623;
L41B71623: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71623u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71624;
L41B71624: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71624u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71625;
L41B71625: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71625u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41B71626;
L41B71626: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71626u,cpu,fp,flags); /* mov dword ptr [esi], eax */ store((g(R::Esi)),g(R::Eax),4u,true);
 goto L41B71628;
L41B71628: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71628u,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),4u,true));
 goto L41B7162A;
L41B7162A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7162Au,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xa24be5ed */ store((g(R::Esi)+0x4u),0xA24BE5EDu,4u,true);
 goto L41B71631;
L41B71631: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71631u,cpu,fp,flags); /* mov dword ptr [esi], 0x68cd830a */ store((g(R::Esi)),0x68CD830Au,4u,true);
 goto L41B71637;
L41B71637: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71637u,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B71639;
L41B71639: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71639u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B7163C;
L41B7163C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7163Cu,cpu,fp,flags); /* mov dword ptr [esi + 0x74], edx */ store((g(R::Esi)+0x74u),g(R::Edx),4u,true);
 goto L41B7163F;
L41B7163F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7163Fu,cpu,fp,flags); /* mov dword ptr [esi + 0x70], eax */ store((g(R::Esi)+0x70u),g(R::Eax),4u,true);
 goto L41B71642;
L41B71642: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71642u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xaf47bec2 */ store((g(R::Esi)+0x4u),0xAF47BEC2u,4u,true);
 goto L41B71649;
L41B71649: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71649u,cpu,fp,flags); /* mov dword ptr [esi], 0xff5328b1 */ store((g(R::Esi)),0xFF5328B1u,4u,true);
 goto L41B7164F;
L41B7164F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7164Fu,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B71651;
L41B71651: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71651u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B71654;
L41B71654: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71654u,cpu,fp,flags); /* mov dword ptr [esi + 0x7c], edx */ store((g(R::Esi)+0x7Cu),g(R::Edx),4u,true);
 goto L41B71657;
L41B71657: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71657u,cpu,fp,flags); /* mov dword ptr [esi + 0x78], eax */ store((g(R::Esi)+0x78u),g(R::Eax),4u,true);
 goto L41B7165A;
L41B7165A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7165Au,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xa0b038f */ store((g(R::Esi)+0x4u),0xA0B038Fu,4u,true);
 goto L41B71661;
L41B71661: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71661u,cpu,fp,flags); /* mov dword ptr [esi], 0xab1d8fe6 */ store((g(R::Esi)),0xAB1D8FE6u,4u,true);
 goto L41B71667;
L41B71667: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71667u,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B71669;
L41B71669: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71669u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B7166C;
L41B7166C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7166Cu,cpu,fp,flags); /* mov dword ptr [esi + 0x84], edx */ store((g(R::Esi)+0x84u),g(R::Edx),4u,true);
 goto L41B71672;
L41B71672: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71672u,cpu,fp,flags); /* mov dword ptr [esi + 0x80], eax */ store((g(R::Esi)+0x80u),g(R::Eax),4u,true);
 goto L41B71678;
L41B71678: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71678u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xf61ceb27 */ store((g(R::Esi)+0x4u),0xF61CEB27u,4u,true);
 goto L41B7167F;
L41B7167F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7167Fu,cpu,fp,flags); /* mov dword ptr [esi], 0xc07ad082 */ store((g(R::Esi)),0xC07AD082u,4u,true);
 goto L41B71685;
L41B71685: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71685u,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B71687;
L41B71687: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71687u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B7168A;
L41B7168A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7168Au,cpu,fp,flags); /* mov dword ptr [esi + 0x8c], edx */ store((g(R::Esi)+0x8Cu),g(R::Edx),4u,true);
 goto L41B71690;
L41B71690: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71690u,cpu,fp,flags); /* mov dword ptr [esi + 0x88], eax */ store((g(R::Esi)+0x88u),g(R::Eax),4u,true);
 goto L41B71696;
L41B71696: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71696u,cpu,fp,flags); /* mov dword ptr [esi + 4], 0xcf268488 */ store((g(R::Esi)+0x4u),0xCF268488u,4u,true);
 goto L41B7169D;
L41B7169D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7169Du,cpu,fp,flags); /* mov dword ptr [esi], 0x1c92f367 */ store((g(R::Esi)),0x1C92F367u,4u,true);
 goto L41B716A3;
L41B716A3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716A3u,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),4u,true));
 goto L41B716A5;
L41B716A5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716A5u,cpu,fp,flags); /* mov edx, dword ptr [esi + 4] */ set(R::Edx,load((g(R::Esi)+0x4u),4u,true));
 goto L41B716A8;
L41B716A8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716A8u,cpu,fp,flags); /* mov dword ptr [esi + 4], edx */ store((g(R::Esi)+0x4u),g(R::Edx),4u,true);
 goto L41B716AB;
L41B716AB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716ABu,cpu,fp,flags); /* mov dword ptr [esi], eax */ store((g(R::Esi)),g(R::Eax),4u,true);
 goto L41B716AD;
L41B716AD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716ADu,cpu,fp,flags); /* mov dword ptr [esi + 0x54], 0xca35df9d */ store((g(R::Esi)+0x54u),0xCA35DF9Du,4u,true);
 goto L41B716B4;
L41B716B4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716B4u,cpu,fp,flags); /* mov dword ptr [esi + 0x50], 0x8c365cd0 */ store((g(R::Esi)+0x50u),0x8C365CD0u,4u,true);
 goto L41B716BB;
L41B716BB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716BBu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x50] */ set(R::Eax,load((g(R::Esi)+0x50u),4u,true));
 goto L41B716BE;
L41B716BE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716BEu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x54] */ set(R::Edx,load((g(R::Esi)+0x54u),4u,true));
 goto L41B716C1;
L41B716C1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716C1u,cpu,fp,flags); /* mov dword ptr [esi + 0xc], edx */ store((g(R::Esi)+0xCu),g(R::Edx),4u,true);
 goto L41B716C4;
L41B716C4: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716C4u,cpu,fp,flags); /* mov dword ptr [esi + 8], eax */ store((g(R::Esi)+0x8u),g(R::Eax),4u,true);
 goto L41B716C7;
L41B716C7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716C7u,cpu,fp,flags); /* mov dword ptr [esi + 0x54], 0x796e6ae2 */ store((g(R::Esi)+0x54u),0x796E6AE2u,4u,true);
 goto L41B716CE;
L41B716CE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716CEu,cpu,fp,flags); /* mov dword ptr [esi + 0x50], 0xce73eab9 */ store((g(R::Esi)+0x50u),0xCE73EAB9u,4u,true);
 goto L41B716D5;
L41B716D5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716D5u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x50] */ set(R::Eax,load((g(R::Esi)+0x50u),4u,true));
 goto L41B716D8;
L41B716D8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716D8u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x54] */ set(R::Edx,load((g(R::Esi)+0x54u),4u,true));
 goto L41B716DB;
L41B716DB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716DBu,cpu,fp,flags); /* mov dword ptr [esi + 0x14], edx */ store((g(R::Esi)+0x14u),g(R::Edx),4u,true);
 goto L41B716DE;
L41B716DE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716DEu,cpu,fp,flags); /* mov dword ptr [esi + 0x10], eax */ store((g(R::Esi)+0x10u),g(R::Eax),4u,true);
 goto L41B716E1;
L41B716E1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716E1u,cpu,fp,flags); /* mov dword ptr [esi + 0x54], 0xf61ceb27 */ store((g(R::Esi)+0x54u),0xF61CEB27u,4u,true);
 goto L41B716E8;
L41B716E8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716E8u,cpu,fp,flags); /* mov dword ptr [esi + 0x50], 0xc07ad082 */ store((g(R::Esi)+0x50u),0xC07AD082u,4u,true);
 goto L41B716EF;
L41B716EF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716EFu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x50] */ set(R::Eax,load((g(R::Esi)+0x50u),4u,true));
 goto L41B716F2;
L41B716F2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716F2u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x54] */ set(R::Edx,load((g(R::Esi)+0x54u),4u,true));
 goto L41B716F5;
L41B716F5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716F5u,cpu,fp,flags); /* mov dword ptr [esi + 0x1c], edx */ store((g(R::Esi)+0x1Cu),g(R::Edx),4u,true);
 goto L41B716F8;
L41B716F8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716F8u,cpu,fp,flags); /* mov dword ptr [esi + 0x18], eax */ store((g(R::Esi)+0x18u),g(R::Eax),4u,true);
 goto L41B716FB;
L41B716FB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716FBu,cpu,fp,flags); /* mov eax, esi */ cpu.reg(R::Eax)=cpu.reg(R::Esi);
 goto L41B716FD;
L41B716FD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B716FDu,cpu,fp,flags); /* mov dword ptr [esi + 0x50], eax */ store((g(R::Esi)+0x50u),g(R::Eax),4u,true);
 goto L41B71700;
L41B71700: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71700u,cpu,fp,flags); /* mov dword ptr [esi + 0x54], 0 */ store((g(R::Esi)+0x54u),0x0u,4u,true);
 goto L41B71707;
L41B71707: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71707u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x50] */ set(R::Eax,load((g(R::Esi)+0x50u),4u,true));
 goto L41B7170A;
L41B7170A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7170Au,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x54] */ set(R::Edx,load((g(R::Esi)+0x54u),4u,true));
 goto L41B7170D;
L41B7170D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7170Du,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x70] */ load_xmm((g(R::Esi)+0x70u),0u,true);
 goto L41B71711;
L41B71711: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71711u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [eax] */ xor_xmm_memory(0u,(g(R::Eax)),false);
 goto L41B71714;
L41B71714: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71714u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x70], xmm0 */ store_xmm((g(R::Esi)+0x70u),0u,true);
 goto L41B71718;
L41B71718: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71718u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x80] */ load_xmm((g(R::Esi)+0x80u),0u,true);
 goto L41B7171F;
L41B7171F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7171Fu,cpu,fp,flags); /* xorps xmm0, xmmword ptr [eax + 0x10] */ xor_xmm_memory(0u,(g(R::Eax)+0x10u),false);
 goto L41B71723;
L41B71723: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71723u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x80], xmm0 */ store_xmm((g(R::Esi)+0x80u),0u,true);
 goto L41B7172A;
L41B7172A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7172Au,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L41B7172C;
L41B7172C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7172Cu,cpu,fp,flags); /* lea edx, [esi + 0x70] */ set(R::Edx,(g(R::Esi)+0x70u));
 goto L41B7172F;
L41B7172F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7172Fu,cpu,fp,flags); /* push edx */ cpu.push_word(g(R::Edx));
 goto L41B71730;
L41B71730: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71730u,cpu,fp,flags); /* call dword ptr [eax + 0x40] */ {const U table=g(R::Eax),target=load(table+0x40u,4,false);invoke(Algorithm::FindVariable,0x41B71730u,3u,table,target);}
 goto L41B71733;
L41B71733: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71733u,cpu,fp,flags); /* mov dword ptr [0x42515d80], eax */ store((0x42515D80u),g(R::Eax),4u,false);
 goto L41B71738;
L41B71738: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71738u,cpu,fp,flags); /* push 0x42515d68 */ cpu.push_word(0x42515D68u);
 goto L41B7173D;
L41B7173D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7173Du,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41B7173Du);
 goto L41B71742;
L41B71742: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71742u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B71745;
L41B71745: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71745u,cpu,fp,flags); /* mov bl, 1 */ cpu.reg(R::Ebx).write_masked(0xFFu,(0x1u));
 goto L41B71747;
L41B71747: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71747u,cpu,fp,flags); /* jmp 0x41b71219 */ goto L41B71219;
L41B7174C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7174Cu,cpu,fp,flags); /* push 0x42515da8 */ cpu.push_word(0x42515DA8u);
 goto L41B71751;
L41B71751: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71751u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41B71751u);
 goto L41B71756;
L41B71756: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71756u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B71759;
L41B71759: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71759u,cpu,fp,flags); /* cmp dword ptr [0x42515da8], -1 */ {const U left=load((0x42515DA8u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B71760;
L41B71760: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71760u,cpu,fp,flags); /* jne 0x41b70c20 */ if(!equal())goto L41B70C20;goto L41B71766;
L41B71766: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71766u,cpu,fp,flags); /* mov eax, dword ptr [0x424b1c50] */ set(R::Eax,load((0x424B1C50u),4u,false));
 goto L41B7176B;
L41B7176B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7176Bu,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41B71771;
L41B71771: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71771u,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B71771u));
 goto L41B71778;
L41B71778: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71778u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41B7177B;
L41B7177B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7177Bu,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L41B71781;
L41B71781: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71781u,cpu,fp,flags); /* jg 0x41b71a04 */ if(greater())goto L41B71A04;goto L41B71787;
L41B71787: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71787u,cpu,fp,flags); /* mov dword ptr [esi + 0xa8], 2 */ store((g(R::Esi)+0xA8u),0x2u,4u,true);
 goto L41B71791;
L41B71791: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71791u,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
 goto L41B71796;
L41B71796: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71796u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L41B71798;
L41B71798: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71798u,cpu,fp,flags); /* push 0xaf8166a1 */ cpu.push_word(0xAF8166A1u);
 goto L41B7179D;
L41B7179D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7179Du,cpu,fp,flags); /* push 0x3f0159f1 */ cpu.push_word(0x3F0159F1u);
 goto L41B717A2;
L41B717A2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B717A2u,cpu,fp,flags); /* call 0x41b89800 */ invoke(Algorithm::Property,0x41B717A2u);
 goto L41B717A7;
L41B717A7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B717A7u,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
 goto L41B717AD;
L41B717AD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B717ADu,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ {const U left=g(R::Ecx),right=0xFFFEDEFEu;compare(left,right,32);}
 goto L41B717B3;
L41B717B3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B717B3u,cpu,fp,flags); /* ja 0x41b717cd */ if(!(above()))unsupported("relation opaque alternative at41B717B3");goto L41B717CD;
L41B717CD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B717CDu,cpu,fp,flags); /* mov dword ptr [0x42515da0], eax */ store((0x42515DA0u),g(R::Eax),4u,false);
 goto L41B717D2;
L41B717D2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B717D2u,cpu,fp,flags); /* push 0x42515da8 */ cpu.push_word(0x42515DA8u);
 goto L41B717D7;
L41B717D7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B717D7u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41B717D7u);
 goto L41B717DC;
L41B717DC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B717DCu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B717DF;
L41B717DF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B717DFu,cpu,fp,flags); /* mov bl, 1 */ cpu.reg(R::Ebx).write_masked(0xFFu,(0x1u));
 goto L41B717E1;
L41B717E1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B717E1u,cpu,fp,flags); /* jmp 0x41b70c20 */ goto L41B70C20;
L41B717E6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B717E6u,cpu,fp,flags); /* push 0x42515da8 */ cpu.push_word(0x42515DA8u);
 goto L41B717EB;
L41B717EB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B717EBu,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41B717EBu);
 goto L41B717F0;
L41B717F0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B717F0u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B717F3;
L41B717F3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B717F3u,cpu,fp,flags); /* cmp dword ptr [0x42515da8], -1 */ {const U left=load((0x42515DA8u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B717FA;
L41B717FA: FC_RELATION_SHARED_NATIVE_TRACE(0x41B717FAu,cpu,fp,flags); /* jne 0x41b70f03 */ if(!equal())goto L41B70F03;goto L41B71800;
L41B71800: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71800u,cpu,fp,flags); /* mov eax, dword ptr [0x424b1c50] */ set(R::Eax,load((0x424B1C50u),4u,false));
 goto L41B71805;
L41B71805: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71805u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41B7180B;
L41B7180B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7180Bu,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B7180Bu));
 goto L41B71812;
L41B71812: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71812u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*4u),4u,false));
 goto L41B71815;
L41B71815: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71815u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L41B7181B;
L41B7181B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7181Bu,cpu,fp,flags); /* jg 0x41b71a5b */ if(greater())goto L41B71A5B;goto L41B71821;
L41B71821: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71821u,cpu,fp,flags); /* mov dword ptr [esi + 0xa8], 3 */ store((g(R::Esi)+0xA8u),0x3u,4u,true);
 goto L41B7182B;
L41B7182B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7182Bu,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
 goto L41B71830;
L41B71830: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71830u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L41B71832;
L41B71832: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71832u,cpu,fp,flags); /* push 0xaf8166a1 */ cpu.push_word(0xAF8166A1u);
 goto L41B71837;
L41B71837: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71837u,cpu,fp,flags); /* push 0x3f0159f1 */ cpu.push_word(0x3F0159F1u);
 goto L41B7183C;
L41B7183C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7183Cu,cpu,fp,flags); /* call 0x41b89800 */ invoke(Algorithm::Property,0x41B7183Cu);
 goto L41B71841;
L41B71841: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71841u,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
 goto L41B71847;
L41B71847: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71847u,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ {const U left=g(R::Ecx),right=0xFFFEDEFEu;compare(left,right,32);}
 goto L41B7184D;
L41B7184D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7184Du,cpu,fp,flags); /* ja 0x41b7187b */ if(!(above()))unsupported("relation opaque alternative at41B7184D");goto L41B7187B;
L41B7187B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7187Bu,cpu,fp,flags); /* mov dword ptr [0x42515da0], eax */ store((0x42515DA0u),g(R::Eax),4u,false);
 goto L41B71880;
L41B71880: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71880u,cpu,fp,flags); /* push 0x42515da8 */ cpu.push_word(0x42515DA8u);
 goto L41B71885;
L41B71885: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71885u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41B71885u);
 goto L41B7188A;
L41B7188A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7188Au,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B7188D;
L41B7188D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7188Du,cpu,fp,flags); /* mov bl, 1 */ cpu.reg(R::Ebx).write_masked(0xFFu,(0x1u));
 goto L41B7188F;
L41B7188F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7188Fu,cpu,fp,flags); /* jmp 0x41b70f03 */ goto L41B70F03;
L41B71894: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71894u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41B71899;
L41B71899: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71899u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41B71899u);
 goto L41B7189E;
L41B7189E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7189Eu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B718A1;
L41B718A1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718A1u,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ {const U left=load((0x424B1C50u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B718A8;
L41B718A8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718A8u,cpu,fp,flags); /* jne 0x41b7128c */ if(!equal())goto L41B7128C;goto L41B718AE;
L41B718AE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718AEu,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
 goto L41B718B8;
L41B718B8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718B8u,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
 goto L41B718C2;
L41B718C2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718C2u,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
 goto L41B718CC;
L41B718CC: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718CCu,cpu,fp,flags); /* push 0x412e8b30 */ cpu.push_word(0x412E8B30u);
 goto L41B718D1;
L41B718D1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718D1u,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x41B718D1u);
 goto L41B718D6;
L41B718D6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718D6u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B718D9;
L41B718D9: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718D9u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41B718DE;
L41B718DE: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718DEu,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41B718DEu);
 goto L41B718E3;
L41B718E3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718E3u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B718E6;
L41B718E6: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718E6u,cpu,fp,flags); /* jmp 0x41b7128c */ goto L41B7128C;
L41B718EB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718EBu,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41B718F0;
L41B718F0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718F0u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41B718F0u);
 goto L41B718F5;
L41B718F5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718F5u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B718F8;
L41B718F8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718F8u,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ {const U left=load((0x424B1C50u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B718FF;
L41B718FF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B718FFu,cpu,fp,flags); /* jne 0x41b71330 */ if(!equal())goto L41B71330;goto L41B71905;
L41B71905: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71905u,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
 goto L41B7190F;
L41B7190F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7190Fu,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
 goto L41B71919;
L41B71919: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71919u,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
 goto L41B71923;
L41B71923: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71923u,cpu,fp,flags); /* push 0x412e8b30 */ cpu.push_word(0x412E8B30u);
 goto L41B71928;
L41B71928: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71928u,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x41B71928u);
 goto L41B7192D;
L41B7192D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7192Du,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B71930;
L41B71930: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71930u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41B71935;
L41B71935: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71935u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41B71935u);
 goto L41B7193A;
L41B7193A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7193Au,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B7193D;
L41B7193D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7193Du,cpu,fp,flags); /* mov dword ptr [esi + 0xa8], 1 */ store((g(R::Esi)+0xA8u),0x1u,4u,true);
 goto L41B71947;
L41B71947: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71947u,cpu,fp,flags); /* jmp 0x41b71330 */ goto L41B71330;
L41B7194C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7194Cu,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41B71951;
L41B71951: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71951u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41B71951u);
 goto L41B71956;
L41B71956: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71956u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B71959;
L41B71959: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71959u,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ {const U left=load((0x424B1C50u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B71960;
L41B71960: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71960u,cpu,fp,flags); /* jne 0x41b7143f */ if(!equal())goto L41B7143F;goto L41B71966;
L41B71966: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71966u,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
 goto L41B71970;
L41B71970: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71970u,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
 goto L41B7197A;
L41B7197A: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7197Au,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
 goto L41B71984;
L41B71984: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71984u,cpu,fp,flags); /* push 0x412e8b30 */ cpu.push_word(0x412E8B30u);
 goto L41B71989;
L41B71989: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71989u,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x41B71989u);
 goto L41B7198E;
L41B7198E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7198Eu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B71991;
L41B71991: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71991u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41B71996;
L41B71996: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71996u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41B71996u);
 goto L41B7199B;
L41B7199B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7199Bu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B7199E;
L41B7199E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B7199Eu,cpu,fp,flags); /* jmp 0x41b7143f */ goto L41B7143F;
L41B719A3: FC_RELATION_SHARED_NATIVE_TRACE(0x41B719A3u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41B719A8;
L41B719A8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B719A8u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41B719A8u);
 goto L41B719AD;
L41B719AD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B719ADu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B719B0;
L41B719B0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B719B0u,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ {const U left=load((0x424B1C50u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B719B7;
L41B719B7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B719B7u,cpu,fp,flags); /* jne 0x41b714fd */ if(!equal())goto L41B714FD;goto L41B719BD;
L41B719BD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B719BDu,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
 goto L41B719C7;
L41B719C7: FC_RELATION_SHARED_NATIVE_TRACE(0x41B719C7u,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
 goto L41B719D1;
L41B719D1: FC_RELATION_SHARED_NATIVE_TRACE(0x41B719D1u,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
 goto L41B719DB;
L41B719DB: FC_RELATION_SHARED_NATIVE_TRACE(0x41B719DBu,cpu,fp,flags); /* push 0x412e8b30 */ cpu.push_word(0x412E8B30u);
 goto L41B719E0;
L41B719E0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B719E0u,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x41B719E0u);
 goto L41B719E5;
L41B719E5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B719E5u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B719E8;
L41B719E8: FC_RELATION_SHARED_NATIVE_TRACE(0x41B719E8u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41B719ED;
L41B719ED: FC_RELATION_SHARED_NATIVE_TRACE(0x41B719EDu,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41B719EDu);
 goto L41B719F2;
L41B719F2: FC_RELATION_SHARED_NATIVE_TRACE(0x41B719F2u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B719F5;
L41B719F5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B719F5u,cpu,fp,flags); /* mov dword ptr [esi + 0xa8], 5 */ store((g(R::Esi)+0xA8u),0x5u,4u,true);
 goto L41B719FF;
L41B719FF: FC_RELATION_SHARED_NATIVE_TRACE(0x41B719FFu,cpu,fp,flags); /* jmp 0x41b714fd */ goto L41B714FD;
L41B71A04: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A04u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41B71A09;
L41B71A09: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A09u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41B71A09u);
 goto L41B71A0E;
L41B71A0E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A0Eu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B71A11;
L41B71A11: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A11u,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ {const U left=load((0x424B1C50u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B71A18;
L41B71A18: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A18u,cpu,fp,flags); /* jne 0x41b71787 */ if(!equal())goto L41B71787;goto L41B71A1E;
L41B71A1E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A1Eu,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
 goto L41B71A28;
L41B71A28: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A28u,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
 goto L41B71A32;
L41B71A32: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A32u,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
 goto L41B71A3C;
L41B71A3C: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A3Cu,cpu,fp,flags); /* push 0x412e8b30 */ cpu.push_word(0x412E8B30u);
 goto L41B71A41;
L41B71A41: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A41u,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x41B71A41u);
 goto L41B71A46;
L41B71A46: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A46u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B71A49;
L41B71A49: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A49u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41B71A4E;
L41B71A4E: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A4Eu,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41B71A4Eu);
 goto L41B71A53;
L41B71A53: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A53u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B71A56;
L41B71A56: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A56u,cpu,fp,flags); /* jmp 0x41b71787 */ goto L41B71787;
L41B71A5B: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A5Bu,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41B71A60;
L41B71A60: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A60u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41B71A60u);
 goto L41B71A65;
L41B71A65: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A65u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B71A68;
L41B71A68: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A68u,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ {const U left=load((0x424B1C50u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41B71A6F;
L41B71A6F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A6Fu,cpu,fp,flags); /* jne 0x41b71821 */ if(!equal())goto L41B71821;goto L41B71A75;
L41B71A75: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A75u,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
 goto L41B71A7F;
L41B71A7F: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A7Fu,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
 goto L41B71A89;
L41B71A89: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A89u,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
 goto L41B71A93;
L41B71A93: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A93u,cpu,fp,flags); /* push 0x412e8b30 */ cpu.push_word(0x412E8B30u);
 goto L41B71A98;
L41B71A98: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A98u,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x41B71A98u);
 goto L41B71A9D;
L41B71A9D: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71A9Du,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B71AA0;
L41B71AA0: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71AA0u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41B71AA5;
L41B71AA5: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71AA5u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41B71AA5u);
 goto L41B71AAA;
L41B71AAA: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71AAAu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41B71AAD;
L41B71AAD: FC_RELATION_SHARED_NATIVE_TRACE(0x41B71AADu,cpu,fp,flags); /* jmp 0x41b71821 */ goto L41B71821;
 }
};
}
void candidate_relation_41b70a30_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateRelationSharedNativeComponents& c){RelationSource(call,cpu,fp,flags,c).run();}
}
