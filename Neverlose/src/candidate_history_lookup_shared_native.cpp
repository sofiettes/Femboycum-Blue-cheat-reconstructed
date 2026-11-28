#include "fc/candidate_history_lookup_shared_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_native_cookie.hpp"
#include "fc/candidate_history_generator_shared_native.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#include <limits>
#ifndef FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE
#define FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* reason){throw UnsupportedCandidateNativeAbiPath(reason);}
enum class Algorithm{Entity,Player,Network,Generator};
class HistoryLookupSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;CandidateNativeConditionState& flags;CandidateHistoryLookupSharedNativeComponents& c;
 CandidateHistoryLookupSourceNativeComponents* source_children;
 NativeFmodSharedNativeComponents* fmod_source;
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U a,U n,bool stack){const auto b=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(b.size()!=n)unsupported("history lookup short operand");U v=0;for(U i=0;i<n;++i)v|=U(b[i])<<(i*8);return v;}
 void store(U a,U v,U n,bool stack){std::array<std::uint8_t,4>b{};for(U i=0;i<n;++i)b[i]=std::uint8_t(v>>(i*8));if(stack)cpu.write_stack_bytes(a,{b.data(),n});else cpu.storage().write_bytes(a,{b.data(),n});}
 void arithmetic(U a,U b,U result,bool add,U width=32,U written=All){const U mask=width==32?0xFFFFFFFFu:(U(1)<<width)-1,sign=U(1)<<(width-1);a&=mask;b&=mask;result&=mask;const bool cf=add?W(a)+b>mask:a<b,of=add?((~(a^b)&(a^result)&sign)!=0):(((a^b)&(a^result)&sign)!=0);flags.apply({written,((cf?CF:0)|(of?OF:0)|(result==0?ZF:0)|((result&sign)?SF:0)|((a^b^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0))&written,0});}
 void logical(U result,U width=32){result&=width==32?0xFFFFFFFFu:(U(1)<<width)-1;const U sign=U(1)<<(width-1);flags.apply({All&~AF,(result==0?ZF:0)|((result&sign)?SF:0)|((std::popcount(result&0xFFu)%2==0)?PF:0),AF});}
 void compare(U a,U b,U width=32){arithmetic(a,b,a-b,false,width);}
 bool equal(){return flags.read(ZF)!=0;}bool greater_equal(){const U f=flags.read(SF|OF);return bool(f&SF)==bool(f&OF);}bool less_equal(){const U f=flags.read(ZF|SF|OF);return bool(f&ZF)||bool(f&SF)!=bool(f&OF);}
 void change_one(R r,bool add){const U a=g(r),v=add?a+1:a-1;set(r,v);arithmetic(a,1,v,add,32,All&~CF);}
 void rotate(R r,U count){count&=31;if(!count)return;const U a=g(r),v=std::rotr(a,int(count));set(r,v);flags.apply({count==1?CF|OF:CF,(v>>31)|(count==1?(((v>>31)^((v>>30)&1u))<<11):0),count==1?0:OF});}
 void shift_right(R r,U count){count&=31;if(!count)return;const U a=g(r),v=std::bit_cast<U>(std::bit_cast<std::int32_t>(a)>>count);set(r,v);flags.apply({CF|PF|ZF|SF|(count==1?OF:0),((a>>(count-1))&1)|(v==0?ZF:0)|((v&0x80000000)?SF:0)|((std::popcount(v&0xFFu)%2==0)?PF:0),AF|(count==1?0:OF)});}
 void multiply(R r,U a,U b){const auto product=std::int64_t(std::bit_cast<std::int32_t>(a))*std::int64_t(std::bit_cast<std::int32_t>(b));set(r,U(product));const bool overflow=product<-0x80000000ll||product>0x7FFFFFFFll;flags.apply({CF|OF,overflow?CF|OF:0,PF|AF|ZF|SF});}
 void divide(U raw_divisor){const auto divisor=std::bit_cast<std::int32_t>(raw_divisor);const auto dividend=std::bit_cast<std::int64_t>((W(g(R::Edx))<<32)|g(R::Eax));if(divisor==0||(dividend==std::numeric_limits<std::int64_t>::min()&&divisor==-1))unsupported("history lookup IDIV fault");const auto quotient=dividend/divisor;if(quotient<-0x80000000ll||quotient>0x7FFFFFFFll)unsupported("history lookup IDIV quotient overflow");const auto remainder=dividend%divisor;set(R::Eax,U(quotient));set(R::Edx,U(remainder));flags.apply({0,0,All});}
 static Key xmm(U n){return {Field::XmmRegister,std::uint8_t(n)};}
 void vector_integer(U to,U value){std::array<std::uint8_t,16>b{};for(U n=0;n<4;++n)b[n]=std::uint8_t(value>>(n*8));fp.write_field(xmm(to),0,b);}
 U vector_low(U from){const auto b=fp.read_field(xmm(from),0,4);U out=0;for(U n=0;n<4;++n)out|=U(b.bytes[n])<<(n*8);return out;}
 void unpack(U to,U from,U width){const auto a=fp.read_field(xmm(to),0,8),b=fp.read_field(xmm(from),0,8);std::array<std::uint8_t,16> out{};for(U n=0;n<8/width;++n)for(U k=0;k<width;++k){out[n*width*2+k]=a.bytes[n*width+k];out[n*width*2+width+k]=b.bytes[n*width+k];}fp.write_field(xmm(to),0,out);}
 void packed_add(U to,U from){const auto a=fp.read_field(xmm(to),0,16),b=fp.read_field(xmm(from),0,16);std::array<std::uint8_t,16> out{};for(U n=0;n<4;++n){U left=0,right=0;for(U k=0;k<4;++k){left|=U(a.bytes[n*4+k])<<(k*8);right|=U(b.bytes[n*4+k])<<(k*8);}const U v=left+right;for(U k=0;k<4;++k)out[n*4+k]=std::uint8_t(v>>(k*8));}fp.write_field(xmm(to),0,out);}
 void shuffle_dwords(U to,U from,U control){std::array<std::uint8_t,16> out{};for(U n=0;n<4;++n){const auto b=fp.read_field(xmm(from),((control>>(n*2))&3)*4,4);for(U k=0;k<4;++k)out[n*4+k]=b.bytes[k];}fp.write_field(xmm(to),0,out);}
 void invoke(Algorithm a,U site,U table=0,U target=0){const auto call=cpu.begin_call(site,a==Algorithm::Player?6:a==Algorithm::Generator?5:3);if(a==Algorithm::Generator&&source_children){if(fmod_source)generate_candidate_context_history_with_abi_ordinary(call,cpu,fp,flags,source_children->generator,*fmod_source);else generate_candidate_context_history_with_abi_ordinary(call,cpu,fp,flags,source_children->generator);return;}CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);const auto& before=joint.context().entry_fp;switch(a){case Algorithm::Entity:c.effects.entity_list_virtual0c_from_target(entry,before,table,target);break;case Algorithm::Player:c.effects.actor_virtual278_from_target(entry,before,table,target);break;case Algorithm::Network:c.effects.actor_network_virtual28_from_target(entry,before,table,target);break;case Algorithm::Generator:c.effects.generate_history_41343200(entry,before);break;}joint.complete();}
 void cookie(){const auto child=cpu.begin_call(0x4135F4E8,5);check_candidate_cookie_with_abi_ordinary(child,cpu,flags);}
public:
 HistoryLookupSource(const CandidateNativeCallBoundary& parent,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistoryLookupSharedNativeComponents& c,CandidateHistoryLookupSourceNativeComponents* source=nullptr,NativeFmodSharedNativeComponents* fmod=nullptr):parent(parent),cpu(cpu),fp(fp),flags(flags),c(c),source_children(source),fmod_source(fmod){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("history lookup entry ESP differs from issued CALL");}
 void run(){goto L4135F0E0;
L4135F0E0: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F0E0u,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L4135F0E1;
L4135F0E1: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F0E1u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L4135F0E2;
L4135F0E2: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F0E2u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L4135F0E3;
L4135F0E3: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F0E3u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L4135F0E4;
L4135F0E4: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F0E4u,cpu,fp,flags); /* sub esp, 0x10 */ {const U left=g(R::Esp),right=0x10u,v=left-right;set(R::Esp,v);arithmetic(left,right,v,false);}
 goto L4135F0E7;
L4135F0E7: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F0E7u,cpu,fp,flags); /* mov esi, ecx */ cpu.reg(R::Esi)=cpu.reg(R::Ecx);
 goto L4135F0E9;
L4135F0E9: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F0E9u,cpu,fp,flags); /* mov eax, dword ptr [0x42262700] */ set(R::Eax,load((0x42262700u),4u,false));
 goto L4135F0EE;
L4135F0EE: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F0EEu,cpu,fp,flags); /* xor eax, esp */ {const U v=g(R::Eax)^g(R::Esp);set(R::Eax,v);logical(v);}
 goto L4135F0F0;
L4135F0F0: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F0F0u,cpu,fp,flags); /* mov dword ptr [esp + 0xc], eax */ store((g(R::Esp)+0xCu),g(R::Eax),4u,true);
 goto L4135F0F4;
L4135F0F4: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F0F4u,cpu,fp,flags); /* mov edi, dword ptr [ecx + 4] */ set(R::Edi,load((g(R::Ecx)+0x4u),4u,false));
 goto L4135F0F7;
L4135F0F7: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F0F7u,cpu,fp,flags); /* mov eax, 0x78b4059 */ set(R::Eax,0x78B4059u);
 goto L4135F0FC;
L4135F0FC: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F0FCu,cpu,fp,flags); /* xor eax, 0x5b60bcf1 */ {const U v=g(R::Eax)^0x5B60BCF1u;set(R::Eax,v);logical(v);}
 goto L4135F101;
L4135F101: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F101u,cpu,fp,flags); /* add eax, 0x217a0410 */ {const U left=g(R::Eax),right=0x217A0410u,v=left+right;set(R::Eax,v);arithmetic(left,right,v,true);}
 goto L4135F106;
L4135F106: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F106u,cpu,fp,flags); /* ror eax, 0x10 */ rotate(R::Eax,0x10u);
 goto L4135F109;
L4135F109: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F109u,cpu,fp,flags); /* xor eax, 0x7f467e66 */ {const U v=g(R::Eax)^0x7F467E66u;set(R::Eax,v);logical(v);}
 goto L4135F10E;
L4135F10E: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F10Eu,cpu,fp,flags); /* jmp 0x4135f110 */ goto L4135F110;
L4135F110: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F110u,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0x270] */ set(R::Ecx,load((g(R::Eax)+0x270u),4u,false));
 goto L4135F116;
L4135F116: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F116u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x26c] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x26Cu),4u,false),v=left+right;set(R::Ecx,v);arithmetic(left,right,v,true);}
 goto L4135F11C;
L4135F11C: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F11Cu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x30] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x30u),4u,false),v=left+right;set(R::Ecx,v);arithmetic(left,right,v,true);}
 goto L4135F11F;
L4135F11F: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F11Fu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x2e8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x2E8u),4u,false),v=left+right;set(R::Ecx,v);arithmetic(left,right,v,true);}
 goto L4135F125;
L4135F125: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F125u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x2bc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x2BCu),4u,false),v=left+right;set(R::Ecx,v);arithmetic(left,right,v,true);}
 goto L4135F12B;
L4135F12B: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F12Bu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x23c] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x23Cu),4u,false),v=left+right;set(R::Ecx,v);arithmetic(left,right,v,true);}
 goto L4135F131;
L4135F131: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F131u,cpu,fp,flags); /* movd xmm1, ecx */ vector_integer(1,g(R::Ecx));
 goto L4135F135;
L4135F135: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F135u,cpu,fp,flags); /* pxor xmm0, xmm0 */ fp.write_field(xmm(0),0,std::array<std::uint8_t,16>{});
 goto L4135F139;
L4135F139: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F139u,cpu,fp,flags); /* movd xmm2, dword ptr [eax + 0x274] */ vector_integer(2,load((g(R::Eax)+0x274u),4u,false));
 goto L4135F141;
L4135F141: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F141u,cpu,fp,flags); /* punpcklbw xmm2, xmm0 */ unpack(2,0,1);
 goto L4135F145;
L4135F145: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F145u,cpu,fp,flags); /* punpcklwd xmm2, xmm0 */ unpack(2,0,2);
 goto L4135F149;
L4135F149: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F149u,cpu,fp,flags); /* movd xmm3, dword ptr [eax + 0x278] */ vector_integer(3,load((g(R::Eax)+0x278u),4u,false));
 goto L4135F151;
L4135F151: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F151u,cpu,fp,flags); /* punpcklbw xmm3, xmm0 */ unpack(3,0,1);
 goto L4135F155;
L4135F155: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F155u,cpu,fp,flags); /* punpcklwd xmm3, xmm0 */ unpack(3,0,2);
 goto L4135F159;
L4135F159: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F159u,cpu,fp,flags); /* paddd xmm3, xmm2 */ packed_add(3,2);
 goto L4135F15D;
L4135F15D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F15Du,cpu,fp,flags); /* movd xmm4, dword ptr [eax + 0x27c] */ vector_integer(4,load((g(R::Eax)+0x27Cu),4u,false));
 goto L4135F165;
L4135F165: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F165u,cpu,fp,flags); /* punpcklbw xmm4, xmm0 */ unpack(4,0,1);
 goto L4135F169;
L4135F169: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F169u,cpu,fp,flags); /* punpcklwd xmm4, xmm0 */ unpack(4,0,2);
 goto L4135F16D;
L4135F16D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F16Du,cpu,fp,flags); /* paddd xmm4, xmm3 */ packed_add(4,3);
 goto L4135F171;
L4135F171: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F171u,cpu,fp,flags); /* movd xmm2, dword ptr [eax + 0x280] */ vector_integer(2,load((g(R::Eax)+0x280u),4u,false));
 goto L4135F179;
L4135F179: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F179u,cpu,fp,flags); /* punpcklbw xmm2, xmm0 */ unpack(2,0,1);
 goto L4135F17D;
L4135F17D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F17Du,cpu,fp,flags); /* punpcklwd xmm2, xmm0 */ unpack(2,0,2);
 goto L4135F181;
L4135F181: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F181u,cpu,fp,flags); /* paddd xmm2, xmm4 */ packed_add(2,4);
 goto L4135F185;
L4135F185: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F185u,cpu,fp,flags); /* paddd xmm2, xmm1 */ packed_add(2,1);
 goto L4135F189;
L4135F189: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F189u,cpu,fp,flags); /* movd xmm1, dword ptr [eax + 0x284] */ vector_integer(1,load((g(R::Eax)+0x284u),4u,false));
 goto L4135F191;
L4135F191: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F191u,cpu,fp,flags); /* punpcklbw xmm1, xmm0 */ unpack(1,0,1);
 goto L4135F195;
L4135F195: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F195u,cpu,fp,flags); /* punpcklwd xmm1, xmm0 */ unpack(1,0,2);
 goto L4135F199;
L4135F199: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F199u,cpu,fp,flags); /* movd xmm3, dword ptr [eax + 0x288] */ vector_integer(3,load((g(R::Eax)+0x288u),4u,false));
 goto L4135F1A1;
L4135F1A1: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1A1u,cpu,fp,flags); /* punpcklbw xmm3, xmm0 */ unpack(3,0,1);
 goto L4135F1A5;
L4135F1A5: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1A5u,cpu,fp,flags); /* punpcklwd xmm3, xmm0 */ unpack(3,0,2);
 goto L4135F1A9;
L4135F1A9: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1A9u,cpu,fp,flags); /* paddd xmm3, xmm1 */ packed_add(3,1);
 goto L4135F1AD;
L4135F1AD: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1ADu,cpu,fp,flags); /* movd xmm1, dword ptr [eax + 0x28c] */ vector_integer(1,load((g(R::Eax)+0x28Cu),4u,false));
 goto L4135F1B5;
L4135F1B5: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1B5u,cpu,fp,flags); /* punpcklbw xmm1, xmm0 */ unpack(1,0,1);
 goto L4135F1B9;
L4135F1B9: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1B9u,cpu,fp,flags); /* punpcklwd xmm1, xmm0 */ unpack(1,0,2);
 goto L4135F1BD;
L4135F1BD: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1BDu,cpu,fp,flags); /* paddd xmm1, xmm3 */ packed_add(1,3);
 goto L4135F1C1;
L4135F1C1: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1C1u,cpu,fp,flags); /* movd xmm3, dword ptr [eax + 0x290] */ vector_integer(3,load((g(R::Eax)+0x290u),4u,false));
 goto L4135F1C9;
L4135F1C9: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1C9u,cpu,fp,flags); /* punpcklbw xmm3, xmm0 */ unpack(3,0,1);
 goto L4135F1CD;
L4135F1CD: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1CDu,cpu,fp,flags); /* punpcklwd xmm3, xmm0 */ unpack(3,0,2);
 goto L4135F1D1;
L4135F1D1: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1D1u,cpu,fp,flags); /* paddd xmm3, xmm1 */ packed_add(3,1);
 goto L4135F1D5;
L4135F1D5: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1D5u,cpu,fp,flags); /* movd xmm1, dword ptr [eax + 0x294] */ vector_integer(1,load((g(R::Eax)+0x294u),4u,false));
 goto L4135F1DD;
L4135F1DD: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1DDu,cpu,fp,flags); /* punpcklbw xmm1, xmm0 */ unpack(1,0,1);
 goto L4135F1E1;
L4135F1E1: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1E1u,cpu,fp,flags); /* punpcklwd xmm1, xmm0 */ unpack(1,0,2);
 goto L4135F1E5;
L4135F1E5: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1E5u,cpu,fp,flags); /* paddd xmm1, xmm3 */ packed_add(1,3);
 goto L4135F1E9;
L4135F1E9: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1E9u,cpu,fp,flags); /* paddd xmm1, xmm2 */ packed_add(1,2);
 goto L4135F1ED;
L4135F1ED: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1EDu,cpu,fp,flags); /* movd xmm2, dword ptr [eax + 0x298] */ vector_integer(2,load((g(R::Eax)+0x298u),4u,false));
 goto L4135F1F5;
L4135F1F5: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1F5u,cpu,fp,flags); /* punpcklbw xmm2, xmm0 */ unpack(2,0,1);
 goto L4135F1F9;
L4135F1F9: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1F9u,cpu,fp,flags); /* punpcklwd xmm2, xmm0 */ unpack(2,0,2);
 goto L4135F1FD;
L4135F1FD: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F1FDu,cpu,fp,flags); /* movd xmm3, dword ptr [eax + 0x29c] */ vector_integer(3,load((g(R::Eax)+0x29Cu),4u,false));
 goto L4135F205;
L4135F205: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F205u,cpu,fp,flags); /* punpcklbw xmm3, xmm0 */ unpack(3,0,1);
 goto L4135F209;
L4135F209: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F209u,cpu,fp,flags); /* punpcklwd xmm3, xmm0 */ unpack(3,0,2);
 goto L4135F20D;
L4135F20D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F20Du,cpu,fp,flags); /* paddd xmm3, xmm2 */ packed_add(3,2);
 goto L4135F211;
L4135F211: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F211u,cpu,fp,flags); /* movd xmm2, dword ptr [eax + 0x2a0] */ vector_integer(2,load((g(R::Eax)+0x2A0u),4u,false));
 goto L4135F219;
L4135F219: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F219u,cpu,fp,flags); /* punpcklbw xmm2, xmm0 */ unpack(2,0,1);
 goto L4135F21D;
L4135F21D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F21Du,cpu,fp,flags); /* punpcklwd xmm2, xmm0 */ unpack(2,0,2);
 goto L4135F221;
L4135F221: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F221u,cpu,fp,flags); /* paddd xmm2, xmm3 */ packed_add(2,3);
 goto L4135F225;
L4135F225: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F225u,cpu,fp,flags); /* movd xmm3, dword ptr [eax + 0x2a4] */ vector_integer(3,load((g(R::Eax)+0x2A4u),4u,false));
 goto L4135F22D;
L4135F22D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F22Du,cpu,fp,flags); /* punpcklbw xmm3, xmm0 */ unpack(3,0,1);
 goto L4135F231;
L4135F231: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F231u,cpu,fp,flags); /* punpcklwd xmm3, xmm0 */ unpack(3,0,2);
 goto L4135F235;
L4135F235: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F235u,cpu,fp,flags); /* paddd xmm3, xmm2 */ packed_add(3,2);
 goto L4135F239;
L4135F239: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F239u,cpu,fp,flags); /* movd xmm2, dword ptr [eax + 0x2a8] */ vector_integer(2,load((g(R::Eax)+0x2A8u),4u,false));
 goto L4135F241;
L4135F241: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F241u,cpu,fp,flags); /* punpcklbw xmm2, xmm0 */ unpack(2,0,1);
 goto L4135F245;
L4135F245: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F245u,cpu,fp,flags); /* punpcklwd xmm2, xmm0 */ unpack(2,0,2);
 goto L4135F249;
L4135F249: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F249u,cpu,fp,flags); /* paddd xmm2, xmm3 */ packed_add(2,3);
 goto L4135F24D;
L4135F24D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F24Du,cpu,fp,flags); /* movd xmm3, dword ptr [eax + 0x2ac] */ vector_integer(3,load((g(R::Eax)+0x2ACu),4u,false));
 goto L4135F255;
L4135F255: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F255u,cpu,fp,flags); /* punpcklbw xmm3, xmm0 */ unpack(3,0,1);
 goto L4135F259;
L4135F259: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F259u,cpu,fp,flags); /* punpcklwd xmm3, xmm0 */ unpack(3,0,2);
 goto L4135F25D;
L4135F25D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F25Du,cpu,fp,flags); /* paddd xmm3, xmm2 */ packed_add(3,2);
 goto L4135F261;
L4135F261: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F261u,cpu,fp,flags); /* paddd xmm3, xmm1 */ packed_add(3,1);
 goto L4135F265;
L4135F265: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F265u,cpu,fp,flags); /* movd xmm1, dword ptr [eax + 0x2b0] */ vector_integer(1,load((g(R::Eax)+0x2B0u),4u,false));
 goto L4135F26D;
L4135F26D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F26Du,cpu,fp,flags); /* punpcklbw xmm1, xmm0 */ unpack(1,0,1);
 goto L4135F271;
L4135F271: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F271u,cpu,fp,flags); /* punpcklwd xmm1, xmm0 */ unpack(1,0,2);
 goto L4135F275;
L4135F275: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F275u,cpu,fp,flags); /* paddd xmm1, xmm3 */ packed_add(1,3);
 goto L4135F279;
L4135F279: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F279u,cpu,fp,flags); /* pshufd xmm0, xmm1, 0xee */ shuffle_dwords(0,1,0xEEu);
 goto L4135F27E;
L4135F27E: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F27Eu,cpu,fp,flags); /* paddd xmm0, xmm1 */ packed_add(0,1);
 goto L4135F282;
L4135F282: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F282u,cpu,fp,flags); /* pshufd xmm1, xmm0, 0x55 */ shuffle_dwords(1,0,0x55u);
 goto L4135F287;
L4135F287: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F287u,cpu,fp,flags); /* paddd xmm1, xmm0 */ packed_add(1,0);
 goto L4135F28B;
L4135F28B: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F28Bu,cpu,fp,flags); /* movd ecx, xmm1 */ set(R::Ecx,vector_low(1));
 goto L4135F28F;
L4135F28F: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F28Fu,cpu,fp,flags); /* mov eax, 0x79a719 */ set(R::Eax,0x79A719u);
 goto L4135F294;
L4135F294: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F294u,cpu,fp,flags); /* ror ecx, 0x20 */ rotate(R::Ecx,0x20u);
 goto L4135F297;
L4135F297: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F297u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F298;
L4135F298: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F298u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F299;
L4135F299: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F299u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F29A;
L4135F29A: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F29Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F29B;
L4135F29B: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F29Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F29C;
L4135F29C: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F29Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F29D;
L4135F29D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F29Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F29E;
L4135F29E: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F29Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F29F;
L4135F29F: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F29Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2A0;
L4135F2A0: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2A0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2A1;
L4135F2A1: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2A1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2A2;
L4135F2A2: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2A2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2A3;
L4135F2A3: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2A3u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2A4;
L4135F2A4: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2A4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2A5;
L4135F2A5: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2A5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2A6;
L4135F2A6: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2A6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2A7;
L4135F2A7: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2A7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2A8;
L4135F2A8: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2A8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2A9;
L4135F2A9: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2A9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2AA;
L4135F2AA: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2AAu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2AB;
L4135F2AB: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2ABu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2AC;
L4135F2AC: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2ACu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2AD;
L4135F2AD: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2ADu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2AE;
L4135F2AE: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2AEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2AF;
L4135F2AF: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2AFu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2B0;
L4135F2B0: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2B0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2B1;
L4135F2B1: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2B1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F2B2;
L4135F2B2: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2B2u,cpu,fp,flags); /* mov dword ptr [esp + 8], eax */ store((g(R::Esp)+0x8u),g(R::Eax),4u,true);
 goto L4135F2B6;
L4135F2B6: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2B6u,cpu,fp,flags); /* cmp dword ptr [esp + 8], ecx */ compare(load((g(R::Esp)+0x8u),4u,true),g(R::Ecx),32);
 goto L4135F2BA;
L4135F2BA: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2BAu,cpu,fp,flags); /* jmp 0x4135f2e9 */ goto L4135F2E9;
L4135F2E9: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2E9u,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L4135F2EF;
L4135F2EF: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2EFu,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L4135F2F5;
L4135F2F5: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2F5u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),v=left+right;set(R::Ecx,v);arithmetic(left,right,v,true);}
 goto L4135F2FB;
L4135F2FB: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F2FBu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),v=left+right;set(R::Ecx,v);arithmetic(left,right,v,true);}
 goto L4135F301;
L4135F301: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F301u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),v=left+right;set(R::Ecx,v);arithmetic(left,right,v,true);}
 goto L4135F307;
L4135F307: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F307u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),v=left+right;set(R::Ecx,v);arithmetic(left,right,v,true);}
 goto L4135F30A;
L4135F30A: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F30Au,cpu,fp,flags); /* mov eax, 0xb09bf8f9 */ set(R::Eax,0xB09BF8F9u);
 goto L4135F30F;
L4135F30F: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F30Fu,cpu,fp,flags); /* xor eax, 0x6b03aab1 */ {const U v=g(R::Eax)^0x6B03AAB1u;set(R::Eax,v);logical(v);}
 goto L4135F314;
L4135F314: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F314u,cpu,fp,flags); /* xor eax, 0x5cc9e6a7 */ {const U v=g(R::Eax)^0x5CC9E6A7u;set(R::Eax,v);logical(v);}
 goto L4135F319;
L4135F319: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F319u,cpu,fp,flags); /* xor eax, 0x5e1a8094 */ {const U v=g(R::Eax)^0x5E1A8094u;set(R::Eax,v);logical(v);}
 goto L4135F31E;
L4135F31E: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F31Eu,cpu,fp,flags); /* ror esi, 0x20 */ rotate(R::Esi,0x20u);
 goto L4135F321;
L4135F321: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F321u,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u);
 goto L4135F324;
L4135F324: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F324u,cpu,fp,flags); /* ror eax, 0xb */ rotate(R::Eax,0xBu);
 goto L4135F327;
L4135F327: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F327u,cpu,fp,flags); /* add eax, 0x7084d6ba */ {const U left=g(R::Eax),right=0x7084D6BAu,v=left+right;set(R::Eax,v);arithmetic(left,right,v,true);}
 goto L4135F32C;
L4135F32C: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F32Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F32D;
L4135F32D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F32Du,cpu,fp,flags); /* mov dword ptr [esp + 8], eax */ store((g(R::Esp)+0x8u),g(R::Eax),4u,true);
 goto L4135F331;
L4135F331: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F331u,cpu,fp,flags); /* cmp dword ptr [esp + 8], ecx */ compare(load((g(R::Esp)+0x8u),4u,true),g(R::Ecx),32);
 goto L4135F335;
L4135F335: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F335u,cpu,fp,flags); /* je 0x4135f361 */ if(!(equal()))unsupported("history lookup opaque alternative at 4135F335");goto L4135F361;
L4135F361: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F361u,cpu,fp,flags); /* mov ebp, dword ptr [esp + 0x24] */ set(R::Ebp,load((g(R::Esp)+0x24u),4u,true));
 goto L4135F365;
L4135F365: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F365u,cpu,fp,flags); /* mov eax, 0x6953ee3 */ set(R::Eax,c.operands.instruction_operand_word(0x4135F366));
 goto L4135F36A;
L4135F36A: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F36Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F36B;
L4135F36B: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F36Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F36C;
L4135F36C: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F36Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F36D;
L4135F36D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F36Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F36E;
L4135F36E: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F36Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F36F;
L4135F36F: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F36Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F370;
L4135F370: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F370u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F371;
L4135F371: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F371u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F372;
L4135F372: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F372u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F373;
L4135F373: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F373u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F374;
L4135F374: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F374u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F375;
L4135F375: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F375u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F376;
L4135F376: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F376u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F377;
L4135F377: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F377u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F378;
L4135F378: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F378u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F379;
L4135F379: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F379u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F37A;
L4135F37A: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F37Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F37B;
L4135F37B: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F37Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F37C;
L4135F37C: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F37Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F37D;
L4135F37D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F37Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F37E;
L4135F37E: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F37Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F37F;
L4135F37F: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F37Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F380;
L4135F380: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F380u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F381;
L4135F381: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F381u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F382;
L4135F382: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F382u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F383;
L4135F383: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F383u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F384;
L4135F384: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F384u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F385;
L4135F385: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F385u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F386;
L4135F386: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F386u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F387;
L4135F387: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F387u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4135F388;
L4135F388: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F388u,cpu,fp,flags); /* mov dword ptr [esp + 8], eax */ store((g(R::Esp)+0x8u),g(R::Eax),4u,true);
 goto L4135F38C;
L4135F38C: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F38Cu,cpu,fp,flags); /* mov ecx, dword ptr [esp + 8] */ set(R::Ecx,load((g(R::Esp)+0x8u),4u,true));
 goto L4135F390;
L4135F390: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F390u,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L4135F392;
L4135F392: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F392u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L4135F393;
L4135F393: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F393u,cpu,fp,flags); /* call dword ptr [eax + 0xc] */ {const U table=g(R::Eax),target=load(table+0xCu,4,false);invoke(Algorithm::Entity,0x4135F393u,table,target);}
 goto L4135F396;
L4135F396: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F396u,cpu,fp,flags); /* mov ecx, 0 */ set(R::Ecx,0x0u);
 goto L4135F39B;
L4135F39B: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F39Bu,cpu,fp,flags); /* test eax, eax */ logical(g(R::Eax)&g(R::Eax),32);
 goto L4135F39D;
L4135F39D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F39Du,cpu,fp,flags); /* je 0x4135f40e */ if(equal())goto L4135F40E;goto L4135F39F;
L4135F39F: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F39Fu,cpu,fp,flags); /* mov edi, eax */ cpu.reg(R::Edi)=cpu.reg(R::Eax);
 goto L4135F3A1;
L4135F3A1: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3A1u,cpu,fp,flags); /* mov eax, dword ptr [eax] */ set(R::Eax,load((g(R::Eax)),4u,false));
 goto L4135F3A3;
L4135F3A3: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3A3u,cpu,fp,flags); /* test eax, eax */ logical(g(R::Eax)&g(R::Eax),32);
 goto L4135F3A5;
L4135F3A5: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3A5u,cpu,fp,flags); /* jne 0x4135f3cc */ if(!(!equal()))unsupported("history lookup opaque alternative at 4135F3A5");goto L4135F3CC;
L4135F3CC: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3CCu,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L4135F3CE;
L4135F3CE: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3CEu,cpu,fp,flags); /* call dword ptr [eax + 0x278] */ {const U table=g(R::Eax),target=load(table+0x278u,4,false);invoke(Algorithm::Player,0x4135F3CEu,table,target);}
 goto L4135F3D4;
L4135F3D4: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3D4u,cpu,fp,flags); /* mov ecx, 0 */ set(R::Ecx,0x0u);
 goto L4135F3D9;
L4135F3D9: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3D9u,cpu,fp,flags); /* test al, al */ logical((cpu.reg(R::Eax).read_masked(0xFFu))&(cpu.reg(R::Eax).read_masked(0xFFu)),8);
 goto L4135F3DB;
L4135F3DB: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3DBu,cpu,fp,flags); /* je 0x4135f40e */ if(equal())goto L4135F40E;goto L4135F3DD;
L4135F3DD: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3DDu,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L4135F3DF;
L4135F3DF: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3DFu,cpu,fp,flags); /* add ecx, 8 */ {const U left=g(R::Ecx),right=0x8u,v=left+right;set(R::Ecx,v);arithmetic(left,right,v,true);}
 goto L4135F3E2;
L4135F3E2: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3E2u,cpu,fp,flags); /* mov eax, dword ptr [edi + 8] */ set(R::Eax,load((g(R::Edi)+0x8u),4u,false));
 goto L4135F3E5;
L4135F3E5: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3E5u,cpu,fp,flags); /* call dword ptr [eax + 0x28] */ {const U table=g(R::Eax),target=load(table+0x28u,4,false);invoke(Algorithm::Network,0x4135F3E5u,table,target);}
 goto L4135F3E8;
L4135F3E8: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3E8u,cpu,fp,flags); /* test eax, eax */ logical(g(R::Eax)&g(R::Eax),32);
 goto L4135F3EA;
L4135F3EA: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3EAu,cpu,fp,flags); /* jle 0x4135f3f7 */ if(!(!less_equal()))unsupported("history lookup opaque alternative at 4135F3EA");goto L4135F3EC;
L4135F3EC: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3ECu,cpu,fp,flags); /* mov ecx, dword ptr [0x4223ca04] */ set(R::Ecx,load((0x4223CA04u),4u,false));
 goto L4135F3F2;
L4135F3F2: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3F2u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 0x18] */ compare(g(R::Eax),load((g(R::Ecx)+0x18u),4u,false),32);
 goto L4135F3F5;
L4135F3F5: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F3F5u,cpu,fp,flags); /* jle 0x4135f40c */ if(!(less_equal()))unsupported("history lookup opaque alternative at 4135F3F5");goto L4135F40C;
L4135F40C: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F40Cu,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L4135F40E;
L4135F40E: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F40Eu,cpu,fp,flags); /* mov dword ptr [esi + 0xee4], ecx */ store((g(R::Esi)+0xEE4u),g(R::Ecx),4u,false);
 goto L4135F414;
L4135F414: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F414u,cpu,fp,flags); /* test ebp, ebp */ logical(g(R::Ebp)&g(R::Ebp),32);
 goto L4135F416;
L4135F416: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F416u,cpu,fp,flags); /* jle 0x4135f4e0 */ if(less_equal())goto L4135F4E0;goto L4135F41C;
L4135F41C: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F41Cu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0xd0c] */ set(R::Eax,load((g(R::Esi)+0xD0Cu),4u,false));
 goto L4135F422;
L4135F422: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F422u,cpu,fp,flags); /* mov dword ptr [esp + 4], eax */ store((g(R::Esp)+0x4u),g(R::Eax),4u,true);
 goto L4135F426;
L4135F426: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F426u,cpu,fp,flags); /* test eax, eax */ logical(g(R::Eax)&g(R::Eax),32);
 goto L4135F428;
L4135F428: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F428u,cpu,fp,flags); /* jle 0x4135f4e0 */ if(less_equal())goto L4135F4E0;goto L4135F42E;
L4135F42E: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F42Eu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0xf3c] */ set(R::Eax,load((g(R::Esi)+0xF3Cu),4u,false));
 goto L4135F434;
L4135F434: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F434u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0xf40] */ set(R::Ecx,load((g(R::Esi)+0xF40u),4u,false));
 goto L4135F43A;
L4135F43A: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F43Au,cpu,fp,flags); /* mov edx, ecx */ cpu.reg(R::Edx)=cpu.reg(R::Ecx);
 goto L4135F43C;
L4135F43C: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F43Cu,cpu,fp,flags); /* sub edx, eax */ {const U left=g(R::Edx),right=g(R::Eax),v=left-right;set(R::Edx,v);arithmetic(left,right,v,false);}
 goto L4135F43E;
L4135F43E: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F43Eu,cpu,fp,flags); /* sar edx, 3 */ shift_right(R::Edx,0x3u);
 goto L4135F441;
L4135F441: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F441u,cpu,fp,flags); /* imul edx, edx, 0xb6db6db7 */ multiply(R::Edx,g(R::Edx),0xB6DB6DB7u);
 goto L4135F447;
L4135F447: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F447u,cpu,fp,flags); /* cmp edx, ebp */ compare(g(R::Edx),g(R::Ebp),32);
 goto L4135F449;
L4135F449: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F449u,cpu,fp,flags); /* jge 0x4135f4a9 */ if(greater_equal())goto L4135F4A9;goto L4135F44B;
L4135F44B: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F44Bu,cpu,fp,flags); /* mov dword ptr [esp], esi */ store((g(R::Esp)),g(R::Esi),4u,true);
 goto L4135F44E;
L4135F44E: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F44Eu,cpu,fp,flags); /* lea ecx, [esi + 0xce0] */ set(R::Ecx,(g(R::Esi)+0xCE0u));
 goto L4135F454;
L4135F454: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F454u,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L4135F456;
L4135F456: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F456u,cpu,fp,flags); /* cmp eax, 2 */ compare(g(R::Eax),0x2u,32);
 goto L4135F459;
L4135F459: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F459u,cpu,fp,flags); /* mov edx, 1 */ set(R::Edx,0x1u);
 goto L4135F45E;
L4135F45E: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F45Eu,cpu,fp,flags); /* cmovl eax, edx */ {const U source=g(R::Edx);if(!greater_equal()){set(R::Eax,source);}}
 goto L4135F461;
L4135F461: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F461u,cpu,fp,flags); /* xor edx, edx */ {const U v=0u;set(R::Edx,v);logical(v);}
 goto L4135F463;
L4135F463: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F463u,cpu,fp,flags); /* mov ebx, ebp */ cpu.reg(R::Ebx)=cpu.reg(R::Ebp);
 goto L4135F465;
L4135F465: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F465u,cpu,fp,flags); /* xor esi, esi */ {const U v=0u;set(R::Esi,v);logical(v);}
 goto L4135F467;
L4135F467: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F467u,cpu,fp,flags); /* xor edi, edi */ {const U v=0u;set(R::Edi,v);logical(v);}
 goto L4135F469;
L4135F469: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F469u,cpu,fp,flags); /* jmp 0x4135f473 */ goto L4135F473;
L4135F470: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F470u,cpu,fp,flags); /* dec ebx */ change_one(R::Ebx,false);
 goto L4135F471;
L4135F471: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F471u,cpu,fp,flags); /* je 0x4135f494 */ if(equal())goto L4135F494;goto L4135F473;
L4135F473: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F473u,cpu,fp,flags); /* inc edx */ change_one(R::Edx,true);
 goto L4135F474;
L4135F474: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F474u,cpu,fp,flags); /* cmp edx, eax */ compare(g(R::Edx),g(R::Eax),32);
 goto L4135F476;
L4135F476: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F476u,cpu,fp,flags); /* jl 0x4135f470 */ if(!greater_equal())goto L4135F470;goto L4135F478;
L4135F478: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F478u,cpu,fp,flags); /* add esi, edx */ {const U left=g(R::Esi),right=g(R::Edx),v=left+right;set(R::Esi,v);arithmetic(left,right,v,true);}
 goto L4135F47A;
L4135F47A: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F47Au,cpu,fp,flags); /* inc edi */ change_one(R::Edi,true);
 goto L4135F47B;
L4135F47B: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F47Bu,cpu,fp,flags); /* mov eax, edi */ cpu.reg(R::Eax)=cpu.reg(R::Edi);
 goto L4135F47D;
L4135F47D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F47Du,cpu,fp,flags); /* cdq  */ set(R::Edx,(g(R::Eax)&0x80000000u)?0xFFFFFFFFu:0u);
 goto L4135F47E;
L4135F47E: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F47Eu,cpu,fp,flags); /* idiv dword ptr [esp + 4] */ divide(load((g(R::Esp)+0x4u),4u,true));
 goto L4135F482;
L4135F482: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F482u,cpu,fp,flags); /* mov eax, dword ptr [ecx + edx*4] */ set(R::Eax,load((g(R::Ecx)+g(R::Edx)*0x4u),4u,false));
 goto L4135F485;
L4135F485: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F485u,cpu,fp,flags); /* cmp eax, 2 */ compare(g(R::Eax),0x2u,32);
 goto L4135F488;
L4135F488: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F488u,cpu,fp,flags); /* mov edx, 1 */ set(R::Edx,0x1u);
 goto L4135F48D;
L4135F48D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F48Du,cpu,fp,flags); /* cmovl eax, edx */ {const U source=g(R::Edx);if(!greater_equal()){set(R::Eax,source);}}
 goto L4135F490;
L4135F490: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F490u,cpu,fp,flags); /* xor edx, edx */ {const U v=0u;set(R::Edx,v);logical(v);}
 goto L4135F492;
L4135F492: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F492u,cpu,fp,flags); /* jmp 0x4135f470 */ goto L4135F470;
L4135F494: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F494u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L4135F495;
L4135F495: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F495u,cpu,fp,flags); /* call 0x41343200 */ invoke(Algorithm::Generator,0x4135F495u);
 goto L4135F49A;
L4135F49A: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F49Au,cpu,fp,flags); /* mov ecx, dword ptr [esp] */ set(R::Ecx,load((g(R::Esp)),4u,true));
 goto L4135F49D;
L4135F49D: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F49Du,cpu,fp,flags); /* mov eax, dword ptr [ecx + 0xf3c] */ set(R::Eax,load((g(R::Ecx)+0xF3Cu),4u,false));
 goto L4135F4A3;
L4135F4A3: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4A3u,cpu,fp,flags); /* mov ecx, dword ptr [ecx + 0xf40] */ set(R::Ecx,load((g(R::Ecx)+0xF40u),4u,false));
 goto L4135F4A9;
L4135F4A9: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4A9u,cpu,fp,flags); /* cmp eax, ecx */ compare(g(R::Eax),g(R::Ecx),32);
 goto L4135F4AB;
L4135F4AB: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4ABu,cpu,fp,flags); /* je 0x4135f4e0 */ if(equal())goto L4135F4E0;goto L4135F4AD;
L4135F4AD: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4ADu,cpu,fp,flags); /* sub ecx, eax */ {const U left=g(R::Ecx),right=g(R::Eax),v=left-right;set(R::Ecx,v);arithmetic(left,right,v,false);}
 goto L4135F4AF;
L4135F4AF: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4AFu,cpu,fp,flags); /* sar ecx, 3 */ shift_right(R::Ecx,0x3u);
 goto L4135F4B2;
L4135F4B2: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4B2u,cpu,fp,flags); /* imul ecx, ecx, 0xb6db6db7 */ multiply(R::Ecx,g(R::Ecx),0xB6DB6DB7u);
 goto L4135F4B8;
L4135F4B8: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4B8u,cpu,fp,flags); /* cmp ecx, ebp */ compare(g(R::Ecx),g(R::Ebp),32);
 goto L4135F4BA;
L4135F4BA: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4BAu,cpu,fp,flags); /* cmovl ebp, ecx */ {const U source=g(R::Ecx);if(!greater_equal()){set(R::Ebp,source);}}
 goto L4135F4BD;
L4135F4BD: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4BDu,cpu,fp,flags); /* imul ecx, ebp, 0x38 */ multiply(R::Ecx,g(R::Ebp),0x38u);
 goto L4135F4C0;
L4135F4C0: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4C0u,cpu,fp,flags); /* add ecx, eax */ {const U left=g(R::Ecx),right=g(R::Eax),v=left+right;set(R::Ecx,v);arithmetic(left,right,v,true);}
 goto L4135F4C2;
L4135F4C2: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4C2u,cpu,fp,flags); /* inc ebp */ change_one(R::Ebp,true);
 goto L4135F4C3;
L4135F4C3: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4C3u,cpu,fp,flags); /* nop word ptr cs:[eax + eax] */ /* native or exact successful-wrapper NOP */
 goto L4135F4D0;
L4135F4D0: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4D0u,cpu,fp,flags); /* dec ebp */ change_one(R::Ebp,false);
 goto L4135F4D1;
L4135F4D1: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4D1u,cpu,fp,flags); /* jle 0x4135f4e0 */ if(less_equal())goto L4135F4E0;goto L4135F4D3;
L4135F4D3: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4D3u,cpu,fp,flags); /* lea esi, [ecx - 0x38] */ set(R::Esi,(g(R::Ecx)+0xFFFFFFC8u));
 goto L4135F4D6;
L4135F4D6: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4D6u,cpu,fp,flags); /* cmp byte ptr [ecx - 0x37], 0 */ compare(load((g(R::Ecx)+0xFFFFFFC9u),1u,false),0x0u,8);
 goto L4135F4DA;
L4135F4DA: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4DAu,cpu,fp,flags); /* mov ecx, esi */ cpu.reg(R::Ecx)=cpu.reg(R::Esi);
 goto L4135F4DC;
L4135F4DC: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4DCu,cpu,fp,flags); /* je 0x4135f4d0 */ if(equal())goto L4135F4D0;goto L4135F4DE;
L4135F4DE: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4DEu,cpu,fp,flags); /* jmp 0x4135f4e2 */ goto L4135F4E2;
L4135F4E0: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4E0u,cpu,fp,flags); /* xor esi, esi */ {const U v=0u;set(R::Esi,v);logical(v);}
 goto L4135F4E2;
L4135F4E2: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4E2u,cpu,fp,flags); /* mov ecx, dword ptr [esp + 0xc] */ set(R::Ecx,load((g(R::Esp)+0xCu),4u,true));
 goto L4135F4E6;
L4135F4E6: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4E6u,cpu,fp,flags); /* xor ecx, esp */ {const U v=g(R::Ecx)^g(R::Esp);set(R::Ecx,v);logical(v);}
 goto L4135F4E8;
L4135F4E8: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4E8u,cpu,fp,flags); /* call 0x41da7c5c */ cookie();
 goto L4135F4ED;
L4135F4ED: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4EDu,cpu,fp,flags); /* mov eax, esi */ cpu.reg(R::Eax)=cpu.reg(R::Esi);
 goto L4135F4EF;
L4135F4EF: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4EFu,cpu,fp,flags); /* add esp, 0x10 */ {const U left=g(R::Esp),right=0x10u,v=left+right;set(R::Esp,v);arithmetic(left,right,v,true);}
 goto L4135F4F2;
L4135F4F2: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4F2u,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L4135F4F3;
L4135F4F3: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4F3u,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
 goto L4135F4F4;
L4135F4F4: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4F4u,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());
 goto L4135F4F5;
L4135F4F5: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4F5u,cpu,fp,flags); /* pop ebp */ set(R::Ebp,cpu.pop_word());
 goto L4135F4F6;
L4135F4F6: FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(0x4135F4F6u,cpu,fp,flags); /* ret 4 */ cpu.return_from_closed(parent.return_eip,4);return;
 }
};
}
void find_candidate_history_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistoryLookupSharedNativeComponents& c){HistoryLookupSource(call,cpu,fp,flags,c).run();}
void find_candidate_history_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistoryLookupSourceNativeComponents& c){HistoryLookupSource(call,cpu,fp,flags,c.common,&c).run();}
void find_candidate_history_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistoryLookupSourceNativeComponents& c,NativeFmodSharedNativeComponents& fmod){HistoryLookupSource(call,cpu,fp,flags,c.common,&c,&fmod).run();}

}
