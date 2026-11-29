#include "fc/candidate_native_fp.hpp"
#include <algorithm>
#include <array>
#include <deque>
#include <functional>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <vector>

// Pure constructed one-instruction effects. No native instruction fixture,
// hardware instruction, original image, reporter or complete math algorithm.
// FUCOMP C1=0 is the selected Intel093 same-operations/FCOM inference, rather
// than an explicit normal-C1 sentence in FUCOM's table. The separate masked
// Microsoft-Hv probe corroborates that interpretation only on its own profile.
namespace {
using namespace fc;
using U=std::uint32_t;using W=std::uint64_t;using Op=CandidateNativeFpOpcode;
using F=CandidateNativeFpField;using K=CandidateNativeFpFieldKey;
using B=CandidateNativeFpBytes;using I=CandidateNativeFpInstruction;
using E=CandidateNativeFpInstructionEffects;using C=CandidateNativeFpCompletion;
using WB=CandidateNativeFpWriteback;using D=CandidateNativeFpResultDestination;
constexpr K sw{F::X87StatusWord,0},cw{F::X87ControlWord,0},tw{F::X87TagWord,0};
constexpr U All=0x8D5;
constexpr std::array<Op,5> ops{Op::FucompSt,Op::FmulpSt,Op::Fistp32,Op::FdivrpSt,Op::Fldpi};
static_assert(U(Op::Fucompp)==63&&U(Op::Fyl2x)==67&&U(Op::FucompSt)==68&&
 U(Op::FmulpSt)==69&&U(Op::Fistp32)==70&&U(Op::FdivrpSt)==71&&U(Op::Fldpi)==72);
std::size_t checks{};const char* stage="start";
void check(bool value,const char* reason){++checks;if(!value)throw std::runtime_error(reason);}
template<class Fn>void rejected(Fn fn,const char* reason){bool hit=false;try{fn();}
 catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,reason);}
B integer(U value,U size=2){B b{};b.size=std::uint8_t(size);for(U k=0;k<size;++k)b.bytes[k]=std::uint8_t(value>>(8*k));return b;}
U word(const B& b){U v=0;for(U k=0;k<b.size&&k<4;++k)v|=U(b.bytes[k])<<(8*k);return v;}
B extended(W significand,U exponent){B b{};b.size=10;for(U k=0;k<8;++k)b.bytes[k]=std::uint8_t(significand>>(8*k));b.bytes[8]=std::uint8_t(exponent);b.bytes[9]=std::uint8_t(exponent>>8);return b;}
B power(U exponent){return extended(0x8000000000000000ULL,exponent);}
B indefinite(){return extended(0xC000000000000000ULL,0xFFFF);}
B pi(U rc){return extended(rc==0||rc==0x800?0xC90FDAA22168C235ULL:0xC90FDAA22168C234ULL,0x4000);}
bool same(const B& a,const B& b){return a.size==b.size&&std::equal(a.bytes.begin(),a.bytes.begin()+a.size,b.bytes.begin());}
K raw(U p){return{F::X87PhysicalRegister,std::uint8_t(p)};}
U tag(U old,U p,U value){return(old&~(3u<<(p*2)))|(value<<(p*2));}
U classify(const B& b){const U e=(U(b.bytes[8])|(U(b.bytes[9])<<8))&0x7FFF;W s=0;for(U k=0;k<8;++k)s|=W(b.bytes[k])<<(8*k);
 return e==0&&s==0?1u:e==0||e==0x7FFF||!(s>>63)?2u:0u;}
bool arithmetic(Op op){return op==Op::FmulpSt||op==Op::FdivrpSt;}
bool indexed(Op op){return op==Op::FucompSt||arithmetic(op);}
U fop(Op op){constexpr std::array<U,5> f{0x5E9,0x6C9,0x35D,0x6F1,0x1EB};return f[U(op)-68];}
U destination(Op op,U top){return op==Op::Fldpi?(top+7)&7u:(top+1)&7u;}
U tags_for(U top){return tag(tag(0xFFFF,top,0),(top+1)&7u,0);}

struct Inputs final:CandidateNativeFpInputs{
 struct Cell{K key;U offset;std::uint8_t value;};std::vector<Cell> cells;
 std::vector<std::array<U,4>> reads;std::deque<B> retained;std::function<void(K,U,U)> action;
 void set(K key,U offset,const B& b){for(U k=0;k<b.size;++k)cells.push_back({key,offset+k,b.bytes[k]});}
 std::span<const std::uint8_t> bytes_at_entry(K key,U offset,U count)override{
  reads.push_back({U(key.field),key.index,offset,count});B b{};b.size=std::uint8_t(count);
  for(U k=0;k<count;++k){auto q=std::find_if(cells.rbegin(),cells.rend(),[&](auto& c){return c.key==key&&c.offset==offset+k;});
   if(q==cells.rend())throw UnsupportedCandidateNativeAbiPath("constructed report input unavailable");b.bytes[k]=q->value;}
  retained.push_back(b);const B* saved=&retained.back();const auto callback=action;if(callback)callback(key,offset,count);
  return{saved->bytes.data(),count};
 }
 std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase,K,U,U)override{throw UnsupportedCandidateNativeAbiPath("no algorithm or opaque phase in constructed protocol");}
};
struct Backend final:CandidateNativeFpInstructionBackend{
 E effect{};U calls{};std::function<void(const CandidateNativeFpReadView&)> action;
 E prepare_instruction(const I&,const CandidateNativeFpReadView& before)override{++calls;if(action)action(before);return effect;}
};
struct Case{
 Inputs input;CandidateNativeFpState fp{input,6872};CandidateNativeConditionState flags{6872};Backend backend;
 explicit Case(bool bound_flags=true){if(bound_flags)flags.apply({All,0x895,0});}
 void initial(U status,U tags,std::optional<U> control={}){input.set(sw,0,integer(status));input.set(tw,0,integer(tags));if(control)input.set(cw,0,integer(*control));}
 auto prepare(const I& i){return fp.prepare_instruction(i,backend,flags);}
 void run(const I& i){auto p=prepare(i);fp.commit_instruction(p,flags);}
};
I request(Op op,bool mapped=true){I i{};i.opcode=op;i.logical_st_index=std::uint8_t(indexed(op)?1:0);i.origin.evidence_instruction=0x68001000+U(op)*4;
 if(mapped){i.origin.virtual_instruction=0x75000000+U(op)*8;i.origin.code_selector=std::uint16_t{0x3B};i.origin.x87_opcode=std::uint16_t(fop(op));
  i.origin.memory_token=0x6E001234;i.origin.data_selector=std::uint16_t{0x53};}return i;}
void write(E& e,K key,const B& b,U offset=0){e.writes[e.write_count++]={key,offset,b};}
void environment(E& e,const I& i){
 for(F field:{F::X87InstructionPointer,F::X87InstructionSelector,F::X87Opcode,F::X87DataPointer,F::X87DataSelector}){
  if(i.opcode!=Op::Fistp32&&(field==F::X87DataPointer||field==F::X87DataSelector))continue;
  std::optional<U> v;
  if(field==F::X87InstructionPointer)v=i.origin.virtual_instruction;
  else if(field==F::X87InstructionSelector)v=i.origin.code_selector;
  else if(field==F::X87Opcode)v=i.origin.x87_opcode;
  else if(field==F::X87DataPointer)v=i.origin.memory_token;
  else v=i.origin.data_selector;
  if(v)write(e,{field,0},integer(*v,field==F::X87InstructionPointer||field==F::X87DataPointer?4u:2u));
  else e.unbound_environment_fields[e.unbound_environment_count++]={field,0};
 }
}
E effect(const I& i,U status,U causes=0,U pending=0){E e{};e.completion=C::Advanced;
 e.detected_x87_causes=std::uint16_t(causes);e.pending_x87_causes_after=std::uint16_t(pending);write(e,sw,integer(status));environment(e,i);return e;}
E completed(const I& i,U top,U old_tags,const B& result=power(0x3FFF),U conditions=0,U causes=0,U pending=0){
 const Op op=i.opcode;const U next=op==Op::Fldpi?(top+7)&7u:(top+1)&7u;
 E e=effect(i,(next<<11)|conditions|causes|(pending?0x8080u:0u),causes,pending);U tags=old_tags;
 if(arithmetic(op)||op==Op::Fldpi){const U d=destination(op,top);write(e,raw(d),result);tags=tag(tags,d,classify(result));}
 if(op!=Op::Fldpi)tags=tag(tags,top,3);
 write(e,tw,integer(tags));
 if(op==Op::Fistp32){e.writeback=WB::Produced;e.result_destination=D::MemoryOperand;e.result=integer(2,4);}
 return e;
}
void unchanged_flags(Case& c){check(c.flags.read(All)==0x895,"x87 keeps all six actual integer conditions");}
void sparse_reads(Case& c,bool control){check(std::all_of(c.input.reads.begin(),c.input.reads.end(),[&](auto r){return r[0]==U(F::X87StatusWord)||r[0]==U(F::X87TagWord)||(control&&r[0]==U(F::X87ControlWord));}),
 "structural validation does not materialize source numeric/raw/XMM/environment fields");}
void erase_write(E& e,U n){for(U k=n+1;k<e.write_count;++k)e.writes[k-1]=e.writes[k];--e.write_count;}

void shapes(){
 for(Op op:ops)for(U fault=0;fault<10;++fault){Case c;auto i=request(op);switch(fault){
 case 0:i.xmm_destination=1;break;case 1:i.xmm_source=1;break;
 case 2:i.logical_st_index=std::uint8_t(indexed(op)?0:1);break;case 3:i.logical_st_index=7;break;
 case 4:i.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;break;case 5:i.operand_kind=CandidateNativeFpOperandKind::XmmRegister;break;
 case 6:i.operand_kind=CandidateNativeFpOperandKind::CapturedSigned32;break;case 7:i.captured_operand.size=1;break;
 case 8:i.x87_compare_status_profile=CandidateNativeFpX87CompareStatusProfile::ObservedAmdFamily26Model68Stepping0MicrosoftHv;break;
 default:i.captured_operand.size=17;break;}
 rejected([&]{(void)c.prepare(i);},"noncanonical new form rejects before backend");check(c.backend.calls==0&&c.input.reads.empty(),"bad shape consumes no old state");}
}
void normal_all_tops(){
 for(Op op:ops)for(U top=0;top<8;++top)for(U old_c1:{0u,0x200u}){
  Case c;auto i=request(op);const U tags=tags_for(top);c.initial((top<<11)|0x4500|old_c1,tags,0x37F);
  const B left=extended(0xC000000000000000ULL,0x4001),right=power(0x4000);
  c.input.set(raw(top),0,left);c.input.set(raw((top+1)&7u),0,right);
  const U untouched=(top+3)&7u;c.input.set(raw(untouched),0,power(0x3FFB));
  const B result=op==Op::Fldpi?pi(0):op==Op::FmulpSt?extended(0xC000000000000000ULL,0x4002):extended(0xC000000000000000ULL,0x4000);
  c.backend.effect=completed(i,top,tags,result);
  if(op==Op::Fistp32)c.backend.effect.result=integer(6,4);
  auto prepared=c.prepare(i);check(word(c.fp.read_field(sw,0,2))==((top<<11)|0x4500|old_c1),"prepare leaves old status visible");
  check(prepared.writeback()==(op==Op::Fistp32?WB::Produced:WB::None),"only FISTP has an external output");
  if(op==Op::Fistp32)check(prepared.result_destination()==D::MemoryOperand&&same(prepared.result_bytes(),integer(6,4)),"constructed integer literal remains exactly four memory bytes");
  else check(prepared.result_destination()==D::None&&prepared.result_bytes().size==0,"register/constant/compare has no external result");
  c.fp.commit_instruction(prepared,c.flags);sparse_reads(c,op==Op::Fldpi);unchanged_flags(c);
  const U next=op==Op::Fldpi?(top+7)&7u:(top+1)&7u;
  check((word(c.fp.read_field(sw,0,2))&0x3800)==next<<11,"each TOP wraps through the actual push or one pop");
  U expected=tags;if(arithmetic(op)||op==Op::Fldpi)expected=tag(expected,destination(op,top),0);if(op!=Op::Fldpi)expected=tag(expected,top,3);
  check(word(c.fp.read_field(tw,0,2))==expected,"only touched physical result and pop tags change");
  if(arithmetic(op)||op==Op::Fldpi)check(same(c.fp.read_field(raw(destination(op,top)),0,10),result),"literal result owns exactly physical oldST1 or new push slot");
  check(same(c.fp.read_field(raw(top),0,10),left),"pop never erases old physical ST0 payload");
  check(same(c.fp.read_field(raw(untouched),0,10),power(0x3FFB)),"unrelated physical payload remains exact");
 }
}
void pi_controls(){
 for(U pc:{0u,0x100u,0x200u,0x300u})for(U rc:{0u,0x400u,0x800u,0xC00u})for(U top=0;top<8;++top){
  Case c;auto i=request(Op::Fldpi);const U tags=tags_for(top);c.initial(top<<11,tags,0x7F|pc|rc);c.backend.effect=completed(i,top,tags,pi(rc));c.run(i);
  check(same(c.fp.read_field(raw((top+7)&7u),0,10),pi(rc)),"constructed PI RC endpoint is exact and independent of PC including transport-only reserved01");
  check((word(c.fp.read_field(sw,0,2))&0x3F)==0,"PI rounding itself creates no precision cause");unchanged_flags(c);
 }
 for(U fault=0;fault<5;++fault){Case c;auto i=request(Op::Fldpi);c.initial(0,0xFFFF,0x37F);c.backend.effect=completed(i,0,0xFFFF,pi(0));
  if(fault<3){auto& b=c.backend.effect.writes[4].captured;if(fault==0)b.bytes[0]^=1;else if(fault==1)b.bytes[9]^=0x80;else b.bytes[8]^=1;}
  else{c.backend.effect.writes[0].captured=integer(fault==3?0x3820u:0x3A00u);if(fault==3)c.backend.effect.detected_x87_causes=std::uint16_t{0x20};}
  rejected([&]{(void)c.prepare(i);},"PI rejects wrong endpoint/sign/exponent, invented PE or ordinary C1");
 }
}
void compare_relations(){
 for(U relation:{0u,0x100u,0x4000u,0x4500u})for(U top=0;top<8;++top){Case c;auto i=request(Op::FucompSt);c.initial((top<<11)|0x4700,tags_for(top));c.backend.effect=completed(i,top,tags_for(top),power(0x3FFF),relation);c.run(i);
  check((word(c.fp.read_field(sw,0,2))&0x4700)==relation,"completed FUCOMP defines only literal C023 and inferred zero C1");unchanged_flags(c);
  Case bad;bad.initial((top<<11)|0x4700,tags_for(top));bad.backend.effect=completed(i,top,tags_for(top),power(0x3FFF),relation|0x200);rejected([&]{(void)bad.prepare(i);},"FUCOMP cannot retain old normal C1 under selected contract");}
}
void stack_faults(){
 for(Op op:ops)for(U top=0;top<8;++top)for(bool masked:{false,true}){
  Case c;auto i=request(op);U tags=tags_for(top);const U d=destination(op,top);
  tags=op==Op::Fldpi?tag(tags,d,0):tag(tags,top,3);c.initial(top<<11,tags,masked?0x37F:0x37E);
  const U status=(masked?(op==Op::Fldpi?d:(top+1)&7u):top)<<11;
  c.backend.effect=effect(i,status|0x41|(op==Op::Fldpi?0x200u:0u)|(!masked?0x8080u:0u)|(op==Op::FucompSt&&masked?0x4500u:0u),1,masked?0:1);
  if(masked){U next=tags;if(arithmetic(op)||op==Op::Fldpi){write(c.backend.effect,raw(d),indefinite());next=tag(next,d,2);}if(op!=Op::Fldpi)next=tag(next,top,3);write(c.backend.effect,tw,integer(next));
   if(op==Op::Fistp32){c.backend.effect.writeback=WB::Produced;c.backend.effect.result_destination=D::MemoryOperand;c.backend.effect.result=integer(0x80000000,4);}}
  else if(op==Op::Fistp32)c.backend.effect.writeback=WB::Suppressed;
  auto p=c.prepare(i);if(op==Op::Fistp32)check(masked?same(p.result_bytes(),integer(0x80000000,4)):p.result_bytes().size==0,"empty conversion has exact masked indefinite or no bytes");
  c.fp.commit_instruction(p,c.flags);sparse_reads(c,true);unchanged_flags(c);
  check(word(c.fp.read_field(sw,0,2))==status+0x41+(op==Op::Fldpi?0x200u:0u)+(!masked?0x8080u:0u)+(op==Op::FucompSt&&masked?0x4500u:0u),"stack fault status has exact TOP/SF/C1/pending roles");
  if(!masked)check(word(c.fp.read_field(tw,0,2))==tags,"unmasked stack fault preserves every tag and TOP");
 }
}
void cause_profiles(){
 // All64 control mask combinations. Numeric results here are literal backend
 // claims for structurally permitted effects, not a numerical-oracle test.
 for(Op op:ops)if(op!=Op::Fldpi)for(U cause:{1u,2u,4u,0x20u}){
  const bool allowed=op==Op::FucompSt?cause==1||cause==2:op==Op::FmulpSt?cause!=4:op==Op::Fistp32?cause==1||cause==0x20:true;
  if(!allowed)continue;
  for(U masks=0;masks<64;++masks){Case c;auto i=request(op,false);const U top=7,tags=tags_for(top);c.initial(top<<11,tags,0x340|masks);const U pending=cause&~masks;const bool suppress=(pending&7)!=0;
   if(suppress){c.backend.effect=effect(i,(top<<11)|0x8080|cause,cause,pending);if(op==Op::Fistp32)c.backend.effect.writeback=WB::Suppressed;}
   else{B value=cause==1?indefinite():cause==2?power(1):power(0x3FFF);const U compare=op==Op::FucompSt&&cause==1?0x4500u:0u;
    c.backend.effect=completed(i,top,tags,value,compare,cause,pending);
    if(op==Op::Fistp32)c.backend.effect.result=integer(cause==1?0x80000000u:2u,4);
   }
   auto p=c.prepare(i);check(p.completion()==C::Advanced,"new unmasked cause records pending rather than delivering old exception");
   if(op==Op::Fistp32)check(p.writeback()==(suppress?WB::Suppressed:WB::Produced),"only invalid suppresses conversion; PE still stores even unmasked");
   c.fp.commit_instruction(p,c.flags);unchanged_flags(c);
   check((word(c.fp.read_field(sw,0,2))&0x8080)==(pending?0x8080u:0u),"all mask profiles retain exact ES/B pending relation");
   check(((word(c.fp.read_field(sw,0,2))>>11)&7u)==(suppress?top:0u),"preoperation I/D/Z suppress pop; completed PE keeps pop");
  }
 }
 for(Op op:{Op::FmulpSt,Op::FdivrpSt})for(U cause:{8u,0x10u})for(bool unmasked:{false,true}){
  Case c;auto i=request(op);const U top=7,tags=tags_for(top);const U detected=unmasked?cause:cause|0x20,pending=unmasked?cause:0;
  c.initial(top<<11,tags,0x37F&~pending);const B value=unmasked?power(cause==8?0x1FFFu:op==Op::FmulpSt?0x2003u:0x2002u):cause==8?power(0x7FFF):extended(0,0);
  c.backend.effect=completed(i,top,tags,value,0,detected,pending);c.run(i);
  check(same(c.fp.read_field(raw(0),0,10),value)&&((word(c.fp.read_field(sw,0,2))>>11)&7u)==0,"register O/U including unmasked adjusted result writes oldST1 and pops");
  check((word(c.fp.read_field(tw,0,2))&0xC003)==(0xC000|classify(value)),"O/U destination class and popped tag agree");unchanged_flags(c);
 }
}
void conversion_literals(){
 struct Row{U rc,positive,negative,positive_c1,negative_c1;};constexpr Row rows[]{{0,2,0xFFFFFFFE,0x200,0x200},{0x400,1,0xFFFFFFFE,0,0x200},{0x800,2,0xFFFFFFFF,0x200,0},{0xC00,1,0xFFFFFFFF,0,0}};
 for(auto r:rows)for(bool negative:{false,true}){Case c;auto i=request(Op::Fistp32);c.initial(0,0xFFFC,0x37F|r.rc);c.input.set(raw(0),0,extended(0xC000000000000000ULL,negative?0xBFFF:0x3FFF));c.backend.effect=completed(i,0,0xFFFC,power(0x3FFF),negative?r.negative_c1:r.positive_c1,0x20);
  c.backend.effect.result=integer(negative?r.negative:r.positive,4);auto p=c.prepare(i);check(same(p.result_bytes(),integer(negative?r.negative:r.positive,4)),"constructed signed1.5 RC vector transports literal signed integer, not GP or float bits");c.fp.commit_instruction(p,c.flags);unchanged_flags(c);}
 for(bool invalid:{false,true}){Case c;auto i=request(Op::Fistp32);c.initial(0,0xFFFC,0x37F);c.input.set(raw(0),0,invalid?power(0x401E):power(0xC01E));c.backend.effect=completed(i,0,0xFFFC,power(0x3FFF),0,invalid?1u:0u);c.backend.effect.result=integer(0x80000000,4);c.run(i);
  check((word(c.fp.read_field(sw,0,2))&1u)==U(invalid),"same80000000 distinguishes exactINT_MIN from masked integer-invalid");}
}
void pending_lazy(){
 for(Op op:ops){Case c(false);auto i=request(op);c.input.set(sw,0,integer(0x8081));c.input.set(cw,0,integer(0x37E));
  c.backend.effect.completion=C::ExceptionDelivered;c.backend.effect.detected_x87_causes=std::uint16_t{0};c.backend.effect.pending_x87_causes_after=std::uint16_t{1};c.backend.effect.delivery=CandidateNativeFpDelivery{16,0x8081,0,1,i.origin,{}};
  auto p=c.prepare(i);check(p.completion()==C::ExceptionDelivered&&p.writeback()==WB::None&&p.result_bytes().size==0,"prior pending delivers no result or new instruction effect");c.fp.commit_instruction(p,c.flags);
  check(std::all_of(c.input.reads.begin(),c.input.reads.end(),[](auto r){return r[0]==U(F::X87StatusWord)||r[0]==U(F::X87ControlWord);}),"prior pending acquires no tag/raw/PI or origin environment");
  rejected([&]{(void)c.flags.read(All);},"preserved unavailable integer conditions are never fabricated");
 }
 // A newly unmasked conversion PE commits memory/pop; a separate WAIT delivers.
 {Case c;auto i=request(Op::Fistp32,false);c.initial(0,0xFFFC,0x35F);c.backend.effect=completed(i,0,0xFFFC,power(0x3FFF),0x200,0x20,0x20);auto p=c.prepare(i);check(same(p.result_bytes(),integer(2,4)),"unmasked PE still supplies rounded integer bytes");c.fp.commit_instruction(p,c.flags);
  auto waiter=request(Op::Fistp32,false);waiter.opcode=Op::Wait;waiter.origin.evidence_instruction=0x68002000;
  c.backend.effect={};c.backend.effect.completion=C::ExceptionDelivered;c.backend.effect.detected_x87_causes=std::uint16_t{0};c.backend.effect.pending_x87_causes_after=std::uint16_t{0x20};c.backend.effect.delivery=CandidateNativeFpDelivery{16,0x8AA0,0,0x20,waiter.origin,{}};
  auto q=c.prepare(waiter);check(q.completion()==C::ExceptionDelivered&&q.result_bytes().size==0,"later WAIT delivers the already committed PE without another pop/store");c.fp.commit_instruction(q,c.flags);check(word(c.fp.read_field(tw,0,2))==0xFFFF,"WAIT retains completed conversion pop");}
}
void origins_and_sparse_state(){
 for(Op op:ops)for(bool mapped:{false,true}){Case c;auto i=request(op,mapped);c.initial(0,tags_for(0),0x37F);c.input.set({F::X87DataPointer,0},0,integer(0x12345678,4));c.input.set({F::X87DataSelector,0},0,integer(0x4B));
  c.input.set({F::X87InstructionPointer,0},0,integer(0x66001234,4));c.input.set({F::X87InstructionSelector,0},0,integer(0x2B));c.input.set({F::X87Opcode,0},0,integer(0x333));
  c.backend.effect=completed(i,0,tags_for(0),op==Op::Fldpi?pi(0):power(0x3FFF));c.run(i);
  if(mapped){check(word(c.fp.read_field({F::X87InstructionPointer,0},0,4))==*i.origin.virtual_instruction,"genuine relocated FIP is used rather than evidence VA");check(word(c.fp.read_field({F::X87Opcode,0},0,2))==fop(op),"genuine encoded FOP remains exact");}
  else for(F f:{F::X87InstructionPointer,F::X87InstructionSelector,F::X87Opcode})rejected([&]{(void)c.fp.read_field({f,0},0,f==F::X87InstructionPointer?4u:2u);},"missing computing metadata becomes unbound");
  if(op==Op::Fistp32){if(mapped)check(word(c.fp.read_field({F::X87DataPointer,0},0,4))==*i.origin.memory_token&&word(c.fp.read_field({F::X87DataSelector,0},0,2))==0x53,"integer memory store owns current DP/SS mapping");else rejected([&]{(void)c.fp.read_field({F::X87DataPointer,0},0,4);},"missing output token does not retain old DP");}
  else check(word(c.fp.read_field({F::X87DataPointer,0},0,4))==0x12345678&&word(c.fp.read_field({F::X87DataSelector,0},0,2))==0x4B,"register and constant forms preserve unrelated DP/DS");
 }
 for(Op op:{Op::FucompSt,Op::FmulpSt,Op::Fistp32,Op::FdivrpSt}){Case c;auto i=request(op);c.input.set(sw,0,integer(0));c.input.set(tw,0,integer(0xF0,1));c.backend.effect=completed(i,0,0xFFF0,power(0x3FFF));
  // Only the touched tag byte exists; numerical inputs/CW are backend duties
  // on this no-cause structural path, not unnecessary validator acquisitions.
  auto& e=c.backend.effect;for(U k=0;k<e.write_count;++k)if(e.writes[k].field==tw)e.writes[k].captured=integer(0xF3,1);
  c.run(i);check(word(c.fp.read_field(tw,0,1))==0xF3,"minimal low tag-byte delta crosses no unrelated availability boundary");rejected([&]{(void)c.fp.read_field(tw,1,1);},"untouched upper tag byte remains unavailable");sparse_reads(c,false);
 }
 {Case c;auto i=request(Op::Fldpi);c.input.set(sw,0,integer(0));c.input.set(cw,0,integer(0x37F));c.input.set(tw,1,integer(0xFF,1));c.backend.effect=effect(i,0x3800);write(c.backend.effect,raw(7),pi(0));write(c.backend.effect,tw,integer(0x3F,1),1);c.run(i);
  rejected([&]{(void)c.fp.read_field(tw,0,1);},"PI needs only the new push slot's tag byte");sparse_reads(c,true);}
}

void malformed_effects(){
 for(Op op:ops)for(U fault=0;fault<18;++fault){Case c;auto i=request(op);const U oldtags=tags_for(0);c.initial(0,oldtags,0x37F);c.backend.effect=completed(i,0,oldtags,op==Op::Fldpi?pi(0):power(0x3FFF));auto& e=c.backend.effect;
  switch(fault){
  case 0:write(e,cw,integer(0x27F));break;
  case 1:write(e,{F::Mxcsr,0},integer(0x1F80,4));break;
  case 2:{B b{};b.size=16;write(e,{F::XmmRegister,0},b);break;}
  case 3:e.conditions={All,0,0};break;
  case 4:if(arithmetic(op)||op==Op::Fldpi){for(U k=0;k<e.write_count;++k)if(e.writes[k].field.field==F::X87PhysicalRegister)e.writes[k].captured.size=9;}else e.writes[0].captured=integer(0,1);break;
  case 5:erase_write(e,0);break;
  case 6:e.writes[0].captured=integer(0);break;
  case 7:for(U k=0;k<e.write_count;++k)if(e.writes[k].field==tw)e.writes[k].captured=integer(0);break;
  case 8:if(arithmetic(op)||op==Op::Fldpi){for(U k=0;k<e.write_count;++k)if(e.writes[k].field.field==F::X87PhysicalRegister)e.writes[k].field=raw(3);}else write(e,raw(3),power(0x3FFF));break;
  case 9:e.writeback=WB::Produced;e.result_destination=D::FullGp32;e.result=integer(2,4);break;
  case 10:e.result_destination=D::MemoryOperand;e.result=integer(2,3);break;
  case 11:e.delivery=CandidateNativeFpDelivery{16,0,0,0,i.origin,{}};break;
  case 12:e.detected_x87_causes=std::uint16_t{0x40};break;
  case 13:e.pending_x87_causes_after=std::uint16_t{1};break;
  case 14:e.completion=C::Unspecified;break;
  case 15:write(e,{F::X87InstructionPointer,0},integer(0x76543210,4));break;
  case 16:e.unbound_environment_fields[e.unbound_environment_count++]={F::X87ControlWord,0};break;
  default:e.write_count=13;break;
  }
  rejected([&]{(void)c.prepare(i);},"malformed result/status/tag/ownership/audit/extent rejects as a whole");
  check(word(c.fp.read_field(sw,0,2))==0&&word(c.fp.read_field(tw,0,2))==oldtags,"rejected effects publish neither pop nor tags/status");unchanged_flags(c);
 }
 for(Op op:ops)for(U cause:{1u,2u,4u,8u,0x10u,0x20u}){
  const U allowed=op==Op::FucompSt?3u:op==Op::FmulpSt?0x3Bu:op==Op::Fistp32?0x21u:op==Op::FdivrpSt?0x3Fu:0u;
  if(cause&allowed)continue;Case c;auto i=request(op);c.initial(0,tags_for(0),0x37F);c.backend.effect=completed(i,0,tags_for(0),op==Op::Fldpi?pi(0):power(0x3FFF),0,cause);
  rejected([&]{(void)c.prepare(i);},"each opcode rejects causes outside its selected instruction set");
 }
}
const std::array<K,25>& keys(){static const auto k=[] {std::array<K,25> a{};U n=0;for(F f:{F::X87ControlWord,F::X87StatusWord,F::X87TagWord})a[n++]={f,0};for(U j=0;j<8;++j)a[n++]=raw(j);for(U j=0;j<8;++j)a[n++]={F::XmmRegister,std::uint8_t(j)};a[n++]={F::Mxcsr,0};for(F f:{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector,F::X87DataPointer,F::X87DataSelector})a[n++]={f,0};return a;}();return k;}
U width(K k){return k.field==F::X87PhysicalRegister?10u:k.field==F::XmmRegister?16u:k.field==F::Mxcsr||k.field==F::X87InstructionPointer||k.field==F::X87DataPointer?4u:2u;}
void bind_all(Case& c){for(K k:keys()){B b{};b.size=std::uint8_t(width(k));for(U j=0;j<b.size;++j)b.bytes[j]=std::uint8_t(0x21+U(k.field)*3+j);c.input.set(k,0,b);}c.initial(0,0xFFFC,0x35F);c.input.set(raw(0),0,extended(0xC000000000000000ULL,0x3FFF));}
std::array<B,25> snapshot(Case& c){std::array<B,25> a{};for(U k=0;k<a.size();++k)a[k]=c.fp.read_field(keys()[k],0,width(keys()[k]));return a;}
void unchanged(Case& c,const std::array<B,25>& old){const auto now=snapshot(c);for(U k=0;k<old.size();++k)check(same(old[k],now[k]),"failed integer publication retains all25 original FP fields");}
void storage_and_tickets(){
 for(bool pending:{false,true})for(U prefix=0;prefix<4;++prefix){Case c;bind_all(c);if(!pending)c.input.set(cw,0,integer(0x37F));auto i=request(Op::Fistp32);c.backend.effect=completed(i,0,0xFFFC,power(0x3FFF),0x200,0x20,pending?0x20u:0u);const auto old=snapshot(c);auto p=c.prepare(i);const B out=p.result_bytes();std::array<std::uint8_t,4> memory{};memory.fill(0xA5);
  rejected([&]{for(U k=0;k<4;++k){if(k==prefix)throw UnsupportedCandidateNativeAbiPath("authored checked publication prefix");memory[k]=out.bytes[k];}c.fp.commit_instruction(p,c.flags);},"partial FISTP4 store aborts before common FP commit");
  for(U k=0;k<4;++k)check(memory[k]==(k<prefix?out.bytes[k]:0xA5),"all four checked byte prefixes retain old suffix");unchanged(c,old);unchanged_flags(c);
 }
 for(Op op:ops)for(U stale=0;stale<3;++stale){Case c;auto i=request(op);c.initial(0,tags_for(0),0x37F);c.backend.effect=completed(i,0,tags_for(0),op==Op::Fldpi?pi(0):power(0x3FFF));
  if(stale==2){c.backend.action=[&](const auto& before){check(word(before.read_field(sw,0,2))==0,"backend receives retained immutable status snapshot");c.fp.write_field(sw,0,std::array<std::uint8_t,2>{0,2});check(word(before.read_field(sw,0,2))==0,"snapshot lifetime remains valid during reentrant mutation");};rejected([&]{(void)c.prepare(i);},"reentrant backend mutation cannot publish a stale effect");}
  else{auto p=c.prepare(i);if(stale==0)c.flags.apply({1,0,0});else c.fp.write_field({F::Mxcsr,0},0,std::array<std::uint8_t,4>{0x80,0x1F,0,0});rejected([&]{(void)p.result_bytes();},"prepared output cannot escape after either generation changes");rejected([&]{c.fp.commit_instruction(p,c.flags);},"stale ticket commits no status/pop/origin writes");}
  check(word(c.fp.read_field(sw,0,2))==(stale==2?0x200u:0u)&&word(c.fp.read_field(tw,0,2))==tags_for(0),"explicit reentrant status mutation persists while prepared stack ownership stays uncommitted");
 }
 {Case c;auto i=request(Op::Fistp32);c.initial(0,0xFFFC,0x37F);c.backend.effect=completed(i,0,0xFFFC);auto p=c.prepare(i);std::array<std::uint8_t,4> memory{};const auto b=p.result_bytes();std::copy_n(b.bytes.begin(),4,memory.begin());c.flags.apply({1,0,0});rejected([&]{c.fp.commit_instruction(p,c.flags);},"completed memory publication does not bypass stale instruction guard");check(memory==std::array<std::uint8_t,4>{2,0,0,0}&&word(c.fp.read_field(tw,0,2))==0xFFFC,"full memory prefix persists while stale FP pop is rejected");}
}
}
int main(){try{
 stage="shapes";shapes();stage="normal physical destinations";normal_all_tops();stage="PI controls";pi_controls();
 stage="comparison relations";compare_relations();stage="stack faults";stack_faults();stage="mask/cause profiles";cause_profiles();
 stage="conversion literals";conversion_literals();stage="pending laziness";pending_lazy();stage="origins/sparse state";origins_and_sparse_state();
 stage="malformed effects";malformed_effects();stage="publication/tickets";storage_and_tickets();
 std::cout<<"report x87 constructed protocol: "<<checks<<" checks passed; five opcodes, no numerical hardware or whole-helper execution\n";return 0;
 }catch(const std::exception& e){std::cerr<<"report x87 protocol after "<<checks<<" ("<<stage<<"): "<<e.what()<<'\n';return 1;}}
