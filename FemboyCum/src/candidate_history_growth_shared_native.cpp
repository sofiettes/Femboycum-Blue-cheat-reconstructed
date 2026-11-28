#include "fc/candidate_history_growth_shared_native.hpp"
#include <array>
#include <bit>
#ifndef FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE
#define FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void growth_unsupported(const char* reason){throw UnsupportedCandidateNativeAbiPath(reason);}
enum class Algorithm {Allocate,Fill,Copy,Dispose,Length,Request,Header};
class GrowthSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
 CandidateNativeConditionState& flags;CandidateHistoryGrowthSharedNativeComponents& c;
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U address,bool stack=false){const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);if(bytes.size()!=4)growth_unsupported("history growth short DWORD operand");U value=0;for(U n=0;n<4;++n)value|=U(bytes[n])<<(n*8);return value;}
 void store(U address,U value,bool stack=false){std::array<std::uint8_t,4> bytes{};for(U n=0;n<4;++n)bytes[n]=std::uint8_t(value>>(n*8));if(stack)cpu.write_stack_bytes(address,bytes);else cpu.storage().write_bytes(address,bytes);}
 void arithmetic(U a,U b,U result,bool addition){const bool carry=addition?W(a)+b>0xFFFFFFFFu:a<b;const bool overflow=addition?((~(a^b)&(a^result)&0x80000000u)!=0):(((a^b)&(a^result)&0x80000000u)!=0);flags.apply({All,(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|((result&0x80000000u)?SF:0)|((a^b^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0),0});}
 void adjust(R r,U operand,bool addition){const U a=g(r),result=addition?a+operand:a-operand;set(r,result);arithmetic(a,operand,result,addition);}
 void compare(U a,U b){arithmetic(a,b,a-b,false);}
 void logical(U result){flags.apply({All&~AF,(result==0?ZF:0)|((result&0x80000000u)?SF:0)|((std::popcount(result&0xFFu)%2==0)?PF:0),AF});}
 void shift(R r,U count,bool arithmetic_right){const U before=g(r),result=arithmetic_right?std::bit_cast<U>(std::bit_cast<std::int32_t>(before)>>count):before>>count;set(r,result);const U defined=CF|PF|ZF|SF|(count==1?OF:0),value=(((before>>(count-1))&1u)?CF:0)|(result==0?ZF:0)|((result&0x80000000u)?SF:0)|((std::popcount(result&0xFFu)%2==0)?PF:0)|(count==1&&!arithmetic_right&&(before&0x80000000u)?OF:0);flags.apply({defined,value,AF|(count==1?0:OF)});}
 void multiply(R r,U a,U b){const auto product=std::int64_t(std::bit_cast<std::int32_t>(a))*std::bit_cast<std::int32_t>(b);const U result=U(product);set(r,result);const bool overflow=product!=std::int64_t(std::bit_cast<std::int32_t>(result));flags.apply({CF|OF,overflow?CF|OF:0,PF|AF|ZF|SF});}
 bool equal(){return flags.read(ZF)!=0;}bool below(){return flags.read(CF)!=0;}bool above(){return flags.read(CF|ZF)==0;}bool below_equal(){return flags.read(CF|ZF)!=0;}
 void invoke(Algorithm kind,U site){const auto call=cpu.begin_call(site,5);CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);const auto& before=joint.context().entry_fp;
 switch(kind){case Algorithm::Allocate:c.effects.allocate_41da7b7c(entry,before);break;case Algorithm::Fill:c.effects.fill_4200cf20(entry,before);break;case Algorithm::Copy:c.effects.copy_4200c9a0(entry,before);break;case Algorithm::Dispose:c.effects.dispose_41da7be5(entry,before);break;case Algorithm::Length:c.effects.terminal_runtime_412a24c0(entry,before);break;case Algorithm::Request:c.effects.terminal_runtime_412a3500(entry,before);break;case Algorithm::Header:c.effects.terminal_runtime_42028cef(entry,before);break;}joint.complete();
 if(kind==Algorithm::Length||kind==Algorithm::Request||kind==Algorithm::Header)growth_unsupported("history growth terminal runtime returned normally; native continuation unavailable");}
public:
 GrowthSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistoryGrowthSharedNativeComponents& c):parent(call),cpu(cpu),fp(fp),flags(flags),c(c){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)growth_unsupported("history growth entry ESP differs from issued CALL");}
 void run(){goto L4134E3E0;
L4134E3E0: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E3E0u,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L4134E3E1;
L4134E3E1: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E3E1u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L4134E3E2;
L4134E3E2: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E3E2u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L4134E3E3;
L4134E3E3: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E3E3u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L4134E3E4;
L4134E3E4: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E3E4u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L4134E3E5;
L4134E3E5: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E3E5u,cpu,fp,flags); /* mov ebp, dword ptr [esp + 0x18] */ set(R::Ebp,load((g(R::Esp)+0x18u),true));
 goto L4134E3E9;
L4134E3E9: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E3E9u,cpu,fp,flags); /* cmp ebp, 0x4924925 */ compare(g(R::Ebp),0x4924925u);
 goto L4134E3EF;
L4134E3EF: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E3EFu,cpu,fp,flags); /* jae 0x4134e4fb */ if(!below())goto L4134E4FB;
 goto L4134E3F5;
L4134E3F5: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E3F5u,cpu,fp,flags); /* mov esi, ecx */ cpu.reg(R::Esi)=cpu.reg(R::Ecx);
 goto L4134E3F7;
L4134E3F7: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E3F7u,cpu,fp,flags); /* mov ebx, dword ptr [ecx] */ set(R::Ebx,load((g(R::Ecx)),false));
 goto L4134E3F9;
L4134E3F9: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E3F9u,cpu,fp,flags); /* mov eax, dword ptr [ecx + 8] */ set(R::Eax,load((g(R::Ecx)+0x8u),false));
 goto L4134E3FC;
L4134E3FC: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E3FCu,cpu,fp,flags); /* sub eax, ebx */ adjust(R::Eax,g(R::Ebx),false);
 goto L4134E3FE;
L4134E3FE: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E3FEu,cpu,fp,flags); /* sar eax, 3 */ shift(R::Eax,0x3u,true);
 goto L4134E401;
L4134E401: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E401u,cpu,fp,flags); /* imul ecx, eax, 0xb6db6db7 */ multiply(R::Ecx,g(R::Eax),0xB6DB6DB7u);
 goto L4134E407;
L4134E407: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E407u,cpu,fp,flags); /* mov eax, ecx */ cpu.reg(R::Eax)=cpu.reg(R::Ecx);
 goto L4134E409;
L4134E409: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E409u,cpu,fp,flags); /* shr eax, 1 */ shift(R::Eax,0x1u,false);
 goto L4134E40B;
L4134E40B: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E40Bu,cpu,fp,flags); /* mov edx, 0x4924924 */ set(R::Edx,0x4924924u);
 goto L4134E410;
L4134E410: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E410u,cpu,fp,flags); /* mov edi, 0x4924924 */ set(R::Edi,0x4924924u);
 goto L4134E415;
L4134E415: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E415u,cpu,fp,flags); /* sub edi, eax */ adjust(R::Edi,g(R::Eax),false);
 goto L4134E417;
L4134E417: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E417u,cpu,fp,flags); /* add eax, ecx */ adjust(R::Eax,g(R::Ecx),true);
 goto L4134E419;
L4134E419: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E419u,cpu,fp,flags); /* cmp eax, ebp */ compare(g(R::Eax),g(R::Ebp));
 goto L4134E41B;
L4134E41B: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E41Bu,cpu,fp,flags); /* cmovbe eax, ebp */ if(below_equal())cpu.reg(R::Eax)=cpu.reg(R::Ebp);
 goto L4134E41E;
L4134E41E: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E41Eu,cpu,fp,flags); /* cmp ecx, edi */ compare(g(R::Ecx),g(R::Edi));
 goto L4134E420;
L4134E420: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E420u,cpu,fp,flags); /* cmova eax, edx */ if(above())cpu.reg(R::Eax)=cpu.reg(R::Edx);
 goto L4134E423;
L4134E423: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E423u,cpu,fp,flags); /* cmp eax, 0x4924925 */ compare(g(R::Eax),0x4924925u);
 goto L4134E428;
L4134E428: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E428u,cpu,fp,flags); /* jae 0x4134e4f6 */ if(!below())goto L4134E4F6;
 goto L4134E42E;
L4134E42E: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E42Eu,cpu,fp,flags); /* mov ebp, dword ptr [esi + 4] */ set(R::Ebp,load((g(R::Esi)+0x4u),false));
 goto L4134E431;
L4134E431: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E431u,cpu,fp,flags); /* imul ecx, eax, 0x38 */ multiply(R::Ecx,g(R::Eax),0x38u);
 goto L4134E434;
L4134E434: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E434u,cpu,fp,flags); /* cmp eax, 0x4a */ compare(g(R::Eax),0x4Au);
 goto L4134E437;
L4134E437: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E437u,cpu,fp,flags); /* mov dword ptr [esp], ecx */ store((g(R::Esp)),g(R::Ecx),true);
 goto L4134E43A;
L4134E43A: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E43Au,cpu,fp,flags); /* jb 0x4134e45e */ if(below())goto L4134E45E;
 goto L4134E43C;
L4134E43C: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E43Cu,cpu,fp,flags); /* cmp eax, 0x4924924 */ compare(g(R::Eax),0x4924924u);
 goto L4134E441;
L4134E441: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E441u,cpu,fp,flags); /* jae 0x4134e4f6 */ if(!below())goto L4134E4F6;
 goto L4134E447;
L4134E447: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E447u,cpu,fp,flags); /* lea eax, [ecx + 0x23] */ set(R::Eax,(g(R::Ecx)+0x23u));
 goto L4134E44A;
L4134E44A: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E44Au,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L4134E44B;
L4134E44B: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E44Bu,cpu,fp,flags); /* call 0x41da7b7c */ invoke(Algorithm::Allocate,0x4134E44Bu);
 goto L4134E450;
L4134E450: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E450u,cpu,fp,flags); /* add esp, 4 */ adjust(R::Esp,0x4u,true);
 goto L4134E453;
L4134E453: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E453u,cpu,fp,flags); /* lea edi, [eax + 0x23] */ set(R::Edi,(g(R::Eax)+0x23u));
 goto L4134E456;
L4134E456: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E456u,cpu,fp,flags); /* and edi, 0xffffffe0 */ {const U result=cpu.reg(R::Edi).read_masked(0xFFFFFFE0u)&0xFFFFFFE0u;set(R::Edi,result);logical(result);}
 goto L4134E459;
L4134E459: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E459u,cpu,fp,flags); /* mov dword ptr [edi - 4], eax */ store((g(R::Edi)+0xFFFFFFFCu),g(R::Eax),false);
 goto L4134E45C;
L4134E45C: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E45Cu,cpu,fp,flags); /* jmp 0x4134e471 */ goto L4134E471;
L4134E45E: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E45Eu,cpu,fp,flags); /* test eax, eax */ logical(g(R::Eax)&g(R::Eax));
 goto L4134E460;
L4134E460: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E460u,cpu,fp,flags); /* je 0x4134e46f */ if(equal())goto L4134E46F;
 goto L4134E462;
L4134E462: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E462u,cpu,fp,flags); /* push ecx */ cpu.push_word(g(R::Ecx));
 goto L4134E463;
L4134E463: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E463u,cpu,fp,flags); /* call 0x41da7b7c */ invoke(Algorithm::Allocate,0x4134E463u);
 goto L4134E468;
L4134E468: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E468u,cpu,fp,flags); /* add esp, 4 */ adjust(R::Esp,0x4u,true);
 goto L4134E46B;
L4134E46B: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E46Bu,cpu,fp,flags); /* mov edi, eax */ cpu.reg(R::Edi)=cpu.reg(R::Eax);
 goto L4134E46D;
L4134E46D: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E46Du,cpu,fp,flags); /* jmp 0x4134e471 */ goto L4134E471;
L4134E46F: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E46Fu,cpu,fp,flags); /* xor edi, edi */ set(R::Edi,0);logical(0);
 goto L4134E471;
L4134E471: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E471u,cpu,fp,flags); /* sub ebp, ebx */ adjust(R::Ebp,g(R::Ebx),false);
 goto L4134E473;
L4134E473: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E473u,cpu,fp,flags); /* sar ebp, 3 */ shift(R::Ebp,0x3u,true);
 goto L4134E476;
L4134E476: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E476u,cpu,fp,flags); /* imul ecx, ebp, 0xb6db6db7 */ multiply(R::Ecx,g(R::Ebp),0xB6DB6DB7u);
 goto L4134E47C;
L4134E47C: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E47Cu,cpu,fp,flags); /* mov ebx, dword ptr [esp + 0x18] */ set(R::Ebx,load((g(R::Esp)+0x18u),true));
 goto L4134E480;
L4134E480: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E480u,cpu,fp,flags); /* mov eax, ebx */ cpu.reg(R::Eax)=cpu.reg(R::Ebx);
 goto L4134E482;
L4134E482: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E482u,cpu,fp,flags); /* sub eax, ecx */ adjust(R::Eax,g(R::Ecx),false);
 goto L4134E484;
L4134E484: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E484u,cpu,fp,flags); /* je 0x4134e49a */ if(equal())goto L4134E49A;
 goto L4134E486;
L4134E486: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E486u,cpu,fp,flags); /* imul ecx, ecx, 0x38 */ multiply(R::Ecx,g(R::Ecx),0x38u);
 goto L4134E489;
L4134E489: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E489u,cpu,fp,flags); /* add ecx, edi */ adjust(R::Ecx,g(R::Edi),true);
 goto L4134E48B;
L4134E48B: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E48Bu,cpu,fp,flags); /* imul eax, eax, 0x38 */ multiply(R::Eax,g(R::Eax),0x38u);
 goto L4134E48E;
L4134E48E: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E48Eu,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L4134E48F;
L4134E48F: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E48Fu,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L4134E491;
L4134E491: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E491u,cpu,fp,flags); /* push ecx */ cpu.push_word(g(R::Ecx));
 goto L4134E492;
L4134E492: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E492u,cpu,fp,flags); /* call 0x4200cf20 */ invoke(Algorithm::Fill,0x4134E492u);
 goto L4134E497;
L4134E497: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E497u,cpu,fp,flags); /* add esp, 0xc */ adjust(R::Esp,0xCu,true);
 goto L4134E49A;
L4134E49A: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E49Au,cpu,fp,flags); /* mov eax, dword ptr [esi] */ set(R::Eax,load((g(R::Esi)),false));
 goto L4134E49C;
L4134E49C: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E49Cu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 4] */ set(R::Ecx,load((g(R::Esi)+0x4u),false));
 goto L4134E49F;
L4134E49F: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E49Fu,cpu,fp,flags); /* sub ecx, eax */ adjust(R::Ecx,g(R::Eax),false);
 goto L4134E4A1;
L4134E4A1: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4A1u,cpu,fp,flags); /* push ecx */ cpu.push_word(g(R::Ecx));
 goto L4134E4A2;
L4134E4A2: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4A2u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L4134E4A3;
L4134E4A3: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4A3u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L4134E4A4;
L4134E4A4: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4A4u,cpu,fp,flags); /* call 0x4200c9a0 */ invoke(Algorithm::Copy,0x4134E4A4u);
 goto L4134E4A9;
L4134E4A9: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4A9u,cpu,fp,flags); /* add esp, 0xc */ adjust(R::Esp,0xCu,true);
 goto L4134E4AC;
L4134E4AC: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4ACu,cpu,fp,flags); /* mov ecx, dword ptr [esi] */ set(R::Ecx,load((g(R::Esi)),false));
 goto L4134E4AE;
L4134E4AE: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4AEu,cpu,fp,flags); /* test ecx, ecx */ logical(g(R::Ecx)&g(R::Ecx));
 goto L4134E4B0;
L4134E4B0: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4B0u,cpu,fp,flags); /* je 0x4134e4da */ if(equal())goto L4134E4DA;
 goto L4134E4B2;
L4134E4B2: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4B2u,cpu,fp,flags); /* mov eax, dword ptr [esi + 8] */ set(R::Eax,load((g(R::Esi)+0x8u),false));
 goto L4134E4B5;
L4134E4B5: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4B5u,cpu,fp,flags); /* sub eax, ecx */ adjust(R::Eax,g(R::Ecx),false);
 goto L4134E4B7;
L4134E4B7: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4B7u,cpu,fp,flags); /* cmp eax, 0x1000 */ compare(g(R::Eax),0x1000u);
 goto L4134E4BC;
L4134E4BC: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4BCu,cpu,fp,flags); /* jb 0x4134e4d0 */ if(below())goto L4134E4D0;
 goto L4134E4BE;
L4134E4BE: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4BEu,cpu,fp,flags); /* mov edx, dword ptr [ecx - 4] */ set(R::Edx,load((g(R::Ecx)+0xFFFFFFFCu),false));
 goto L4134E4C1;
L4134E4C1: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4C1u,cpu,fp,flags); /* add ecx, -4 */ adjust(R::Ecx,0xFFFFFFFCu,true);
 goto L4134E4C4;
L4134E4C4: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4C4u,cpu,fp,flags); /* sub ecx, edx */ adjust(R::Ecx,g(R::Edx),false);
 goto L4134E4C6;
L4134E4C6: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4C6u,cpu,fp,flags); /* cmp ecx, 0x20 */ compare(g(R::Ecx),0x20u);
 goto L4134E4C9;
L4134E4C9: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4C9u,cpu,fp,flags); /* jae 0x4134e500 */ if(!below())goto L4134E500;
 goto L4134E4CB;
L4134E4CB: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4CBu,cpu,fp,flags); /* add eax, 0x23 */ adjust(R::Eax,0x23u,true);
 goto L4134E4CE;
L4134E4CE: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4CEu,cpu,fp,flags); /* mov ecx, edx */ cpu.reg(R::Ecx)=cpu.reg(R::Edx);
 goto L4134E4D0;
L4134E4D0: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4D0u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L4134E4D1;
L4134E4D1: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4D1u,cpu,fp,flags); /* push ecx */ cpu.push_word(g(R::Ecx));
 goto L4134E4D2;
L4134E4D2: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4D2u,cpu,fp,flags); /* call 0x41da7be5 */ invoke(Algorithm::Dispose,0x4134E4D2u);
 goto L4134E4D7;
L4134E4D7: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4D7u,cpu,fp,flags); /* add esp, 8 */ adjust(R::Esp,0x8u,true);
 goto L4134E4DA;
L4134E4DA: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4DAu,cpu,fp,flags); /* mov dword ptr [esi], edi */ store((g(R::Esi)),g(R::Edi),false);
 goto L4134E4DC;
L4134E4DC: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4DCu,cpu,fp,flags); /* imul eax, ebx, 0x38 */ multiply(R::Eax,g(R::Ebx),0x38u);
 goto L4134E4DF;
L4134E4DF: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4DFu,cpu,fp,flags); /* add eax, edi */ adjust(R::Eax,g(R::Edi),true);
 goto L4134E4E1;
L4134E4E1: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4E1u,cpu,fp,flags); /* mov dword ptr [esi + 4], eax */ store((g(R::Esi)+0x4u),g(R::Eax),false);
 goto L4134E4E4;
L4134E4E4: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4E4u,cpu,fp,flags); /* mov eax, dword ptr [esp] */ set(R::Eax,load((g(R::Esp)),true));
 goto L4134E4E7;
L4134E4E7: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4E7u,cpu,fp,flags); /* add eax, edi */ adjust(R::Eax,g(R::Edi),true);
 goto L4134E4E9;
L4134E4E9: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4E9u,cpu,fp,flags); /* mov dword ptr [esi + 8], eax */ store((g(R::Esi)+0x8u),g(R::Eax),false);
 goto L4134E4EC;
L4134E4EC: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4ECu,cpu,fp,flags); /* add esp, 4 */ adjust(R::Esp,0x4u,true);
 goto L4134E4EF;
L4134E4EF: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4EFu,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L4134E4F0;
L4134E4F0: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4F0u,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
 goto L4134E4F1;
L4134E4F1: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4F1u,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());
 goto L4134E4F2;
L4134E4F2: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4F2u,cpu,fp,flags); /* pop ebp */ set(R::Ebp,cpu.pop_word());
 goto L4134E4F3;
L4134E4F3: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4F3u,cpu,fp,flags); /* ret 8 */ cpu.return_from_closed(parent.return_eip,8);return;
L4134E4F6: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4F6u,cpu,fp,flags); /* call 0x412a24c0 */ invoke(Algorithm::Length,0x4134E4F6u);
 return;
L4134E4FB: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E4FBu,cpu,fp,flags); /* call 0x412a3500 */ invoke(Algorithm::Request,0x4134E4FBu);
 return;
L4134E500: FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(0x4134E500u,cpu,fp,flags); /* call 0x42028cef */ invoke(Algorithm::Header,0x4134E500u);
 return;
 }
};
}
void grow_candidate_history_4134e3e0_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistoryGrowthSharedNativeComponents& c){GrowthSource(call,cpu,fp,flags,c).run();}
}
