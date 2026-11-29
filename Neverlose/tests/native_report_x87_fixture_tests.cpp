// PRIVATE AUTHORING DRAFT. Do not construct or execute until Root accepts the
// independent five-arm compiled-interval audit and explicitly opens the gate.
#include "native_report_x87_fixture.hpp"
#include <algorithm>
#include <array>
#include <deque>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

namespace {
using namespace fc;
using U=std::uint32_t;using W=std::uint64_t;using Op=CandidateNativeFpOpcode;
using F=CandidateNativeFpField;using K=CandidateNativeFpFieldKey;using B=CandidateNativeFpBytes;
using I=CandidateNativeFpInstruction;using E=CandidateNativeFpInstructionEffects;
constexpr K sw{F::X87StatusWord,0},cw{F::X87ControlWord,0},tw{F::X87TagWord,0};
constexpr U All=0x8D5;
constexpr std::array<Op,5> ops{Op::FucompSt,Op::FmulpSt,Op::Fistp32,Op::FdivrpSt,Op::Fldpi};
constexpr std::array<U,5> sites{0x42027391,0x420273CA,0x42044985,0x420449B6,0x420449C0};
constexpr std::array<U,5> fops{0x5E9,0x6C9,0x35D,0x6F1,0x1EB};
std::size_t checks{};const char* stage="initialization";
std::string last_request_diagnostic,last_effect_diagnostic;
[[noreturn]]void fail(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
void check(bool yes,const char* why){++checks;if(!yes)fail(why);}
void equal(U actual,U expected,const char* why){++checks;if(actual!=expected){std::ostringstream text;text<<why<<": actual0x"<<std::hex<<actual<<" expected0x"<<expected;fail(text.str().c_str());}}
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
B bits(W value,U width=2){B b{};b.size=std::uint8_t(width);for(U n=0;n<width;++n)b.bytes[n]=n<8?std::uint8_t(value>>(8*n)):std::uint8_t{0};return b;}
B raw(W significand,U exponent){auto b=bits(significand,10);b.bytes[8]=std::uint8_t(exponent);b.bytes[9]=std::uint8_t(exponent>>8);return b;}
U word(const B& b){U result=0;for(U n=0;n<b.size&&n<4;++n)result|=U(b.bytes[n])<<(8*n);return result;}
W significand(const B& b){W result=0;for(U n=0;n<8;++n)result|=W(b.bytes[n])<<(8*n);return result;}
U exponent(const B& b){return (U(b.bytes[8])|(U(b.bytes[9])<<8))&0x7FFF;}
bool same(const B& a,const B& b){return a.size==b.size&&std::equal(a.bytes.begin(),a.bytes.begin()+a.size,b.bytes.begin());}
B hex80(const char* text){B b{};b.size=10;for(U n=0;n<10;++n){U x=0;for(U k=0;k<2;++k){const char c=text[n*2+k];x=(x<<4)|U(c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c-'A'+10);}b.bytes[n]=std::uint8_t(x);}return b;}
U classification(const B& b){const U e=exponent(b);const W s=significand(b);return !e&&!s?1u:e&&e!=0x7FFF&&(s>>63)?0u:2u;}
bool arithmetic(Op op){return op==Op::FmulpSt||op==Op::FdivrpSt;}
K physical(U p){return{F::X87PhysicalRegister,std::uint8_t(p)};}
U index(Op op){return U(op)-68;}
const B zero=raw(0,0),negative_zero=raw(0,0x8000),one=raw(0x8000000000000000ULL,0x3FFF),
 two=raw(0x8000000000000000ULL,0x4000),three=raw(0xC000000000000000ULL,0x4000),
 six=raw(0xC000000000000000ULL,0x4001),twelve=raw(0xC000000000000000ULL,0x4002),
 half=raw(0x8000000000000000ULL,0x3FFE),one_half=raw(0xC000000000000000ULL,0x3FFF),
 qnan=raw(0xC000000000000001ULL,0x7FFF),snan=raw(0x8000000000000001ULL,0x7FFF),
 unsupported=raw(0x4000000000000000ULL,0x3FFF),denormal=raw(1,0),
 pseudo_denormal=raw(0x8000000000000000ULL,0),infinity=raw(0x8000000000000000ULL,0x7FFF),
 indefinite=raw(0xC000000000000000ULL,0xFFFF);
B pi(U rc){return raw(rc==0||rc==2?0xC90FDAA22168C235ULL:0xC90FDAA22168C234ULL,0x4000);}

struct Inputs final:CandidateNativeFpInputs {
 struct Cell{K key;U offset;std::uint8_t value;};std::vector<Cell> cells;
 std::vector<std::tuple<K,U,U>> reads;std::deque<B> retained;
 void set(K key,U offset,const B& b){for(U n=0;n<b.size;++n)cells.push_back({key,offset+n,b.bytes[n]});}
 void remove(K key,U offset){cells.erase(std::remove_if(cells.begin(),cells.end(),[&](const auto& c){return c.key==key&&c.offset==offset;}),cells.end());}
 std::span<const std::uint8_t> bytes_at_entry(K key,U offset,U count)override{
  reads.emplace_back(key,offset,count);B b{};b.size=std::uint8_t(count);
  for(U n=0;n<count;++n){const auto it=std::find_if(cells.rbegin(),cells.rend(),[&](const auto& c){return c.key==key&&c.offset==offset+n;});if(it==cells.rend())fail("unconsumed input or raw byte unavailable");b.bytes[n]=it->value;}
  retained.push_back(b);return{retained.back().bytes.data(),count};
 }
 std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase,K,U,U)override{fail("no opaque or whole-helper phase in an instruction fixture");}
};
struct Observation{B output;E effects;};
struct Recording final:CandidateNativeFpInstructionBackend {
 NativeReportX87Fixture& native;E effect{};explicit Recording(NativeReportX87Fixture& n):native(n){}
 E prepare_instruction(const I& i,const CandidateNativeFpReadView& before)override{effect=native.prepare_instruction(i,before);std::ostringstream text;text<<std::hex<<"completion="<<U(effect.completion)<<" causes="<<effect.detected_x87_causes.value_or(0xFFFF)<<" pending="<<effect.pending_x87_causes_after.value_or(0xFFFF);
  const auto dump=[&](const B& b){for(U n=0;n<b.size;++n)text<<std::setw(2)<<std::setfill('0')<<U(b.bytes[n]);};
  for(U n=0;n<effect.write_count;++n){const auto& w=effect.writes[n];text<<" field("<<U(w.field.field)<<','<<U(w.field.index)<<','<<w.offset<<")=";dump(w.captured);}text<<" output=";dump(effect.result);last_effect_diagnostic=text.str();return effect;}
};
struct Case {
 Inputs input;CandidateNativeFpState fp{input,6872};CandidateNativeConditionState flags{6872};U top,tags=0xFFFF,control;
 explicit Case(U t=0,U c=0x37F,U status=0x4500):top(t),control(c){input.set(sw,0,bits((top<<11)|status));input.set(cw,0,bits(c));input.set(tw,0,bits(tags));flags.apply({All,0x895,0});
  for(auto [field,value,width]:{std::tuple{F::X87InstructionPointer,0x51001111u,4u},std::tuple{F::X87InstructionSelector,0x23u,2u},std::tuple{F::X87Opcode,0x155u,2u},std::tuple{F::X87DataPointer,0x73005678u,4u},std::tuple{F::X87DataSelector,0x47u,2u}})input.set({field,0},0,bits(value,width));}
 void tag(U p,U value){tags=(tags&~(3u<<(p*2)))|(value<<(p*2));input.set(tw,0,bits(tags));}
 void slot(U logical,const B& value){const U p=(top+logical)&7;tag(p,classification(value));input.set(physical(p),0,value);}
 I request(Op op,bool mapped=true){I i{};i.opcode=op;const U n=index(op);i.logical_st_index=std::uint8_t(op==Op::FucompSt||arithmetic(op)?1:0);i.origin.evidence_instruction=sites[n];if(mapped){i.origin.virtual_instruction=0x75001000+n*0x20;i.origin.code_selector=std::uint16_t{0x33};i.origin.x87_opcode=std::uint16_t(fops[n]);i.origin.memory_token=0x6E001234+n*0x100;i.origin.data_selector=std::uint16_t{0x53};}return i;}
 void diagnose(const I& i){std::ostringstream text;text<<std::hex<<"op="<<U(i.opcode)<<" top="<<top<<" CW="<<control<<" suppliedTW="<<tags;for(U logical=0;logical<2;++logical){const K k=physical((top+logical)&7);text<<" suppliedST"<<logical<<'=';for(U n=0;n<10;++n){const auto it=std::find_if(input.cells.rbegin(),input.cells.rend(),[&](const auto& c){return c.key==k&&c.offset==n;});if(it==input.cells.rend())text<<"??";else text<<std::setw(2)<<std::setfill('0')<<U(it->value);}}last_request_diagnostic=text.str();last_effect_diagnostic.clear();}
 Observation execute(I i,NativeReportX87Fixture& backend){diagnose(i);const U before=backend.instructions;Recording observed(backend);auto prepared=fp.prepare_instruction(i,observed,flags);check(prepared.completion()==CandidateNativeFpCompletion::Advanced,"fully masked requested instruction advances");B result{};
  if(i.opcode==Op::Fistp32){check(prepared.writeback()==CandidateNativeFpWriteback::Produced&&prepared.result_destination()==CandidateNativeFpResultDestination::MemoryOperand,"FISTP output belongs to memory rather than a GP result");result=prepared.result_bytes();equal(result.size,4,"FISTP produces exactly four bytes");}
  else check(prepared.writeback()==CandidateNativeFpWriteback::None&&prepared.result_destination()==CandidateNativeFpResultDestination::None&&prepared.result_bytes().size==0,"register forms have no external result");
  fp.commit_instruction(prepared,flags);equal(backend.instructions,before+1,"exactly one native instruction per successful preparation");check(backend.last_host_restored,"producer verified meaningful saved-host fields before returning");equal(flags.read(All),0x895,"all six integer conditions preserved");equal(word(fp.read_field(cw,0,2)),control,"current virtual control remains exact");return{result,observed.effect};}
 U status(){return word(fp.read_field(sw,0,2));}
 U tag_value(U p){return(word(fp.read_field(tw,p/4,1))>>((p%4)*2))&3;}
 B value(U p){return fp.read_field(physical(p),0,10);}
};
void cause(const Observation& observed,U wanted){check(observed.effects.detected_x87_causes==std::optional<std::uint16_t>{std::uint16_t(wanted)},"new causes are independently captured, not old sticky status");}
void basic_and_origins(NativeReportX87Fixture& backend){
 for(U top=0;top<8;++top)for(U old_c1:{0u,0x200u})for(Op op:ops){Case s(top,0x37F,0x4500|old_c1);s.slot(0,six);s.slot(1,two);s.slot(3,one);s.tag((top+3)&7,2);const auto i=s.request(op);const auto observed=s.execute(i,backend);cause(observed,0);const auto reads=s.input.reads;
  equal((s.status()>>11)&7,op==Op::Fldpi?(top+7)&7:(top+1)&7,"physical push or one-pop TOP including wrap");
  if(op==Op::FucompSt){equal(s.status()&0x4700,0,"six greater than two; selected FUCOMP C1zero inference");check(same(s.value((top+1)&7),two),"comparison retains oldST1 bits");}
  if(arithmetic(op)){check(same(s.value((top+1)&7),op==Op::FmulpSt?twelve:three),"independent twelve or three literal proves multiplication/division orientation");equal(s.tag_value((top+1)&7),0,"oldST1 receives normal result tag");}
  if(op==Op::Fistp32)check(same(observed.output,bits(6,4)),"exact6 is signed-int output with no PE or IE");
  if(op==Op::Fldpi){check(same(s.value((top+7)&7),pi(0)),"literal extended PI nearest constant");equal(s.tag_value((top+7)&7),0,"PI normal push tag");}
  else equal(s.tag_value(top),3,"oldST0 is popped exactly once");
  check(same(s.value(top),six),"pop preserves old physical raw payload");check(same(s.value((top+3)&7),one),"unrelated raw payload preserved");equal(s.tag_value((top+3)&7),2,"untouched supplied full-tag metadata not normalized by scratch FRSTOR");
  for(auto [field,wanted,width]:{std::tuple{F::X87InstructionPointer,*i.origin.virtual_instruction,4u},std::tuple{F::X87InstructionSelector,U(*i.origin.code_selector),2u},std::tuple{F::X87Opcode,U(*i.origin.x87_opcode),2u},std::tuple{F::X87DataPointer,op==Op::Fistp32?*i.origin.memory_token:0x73005678u,4u},std::tuple{F::X87DataSelector,op==Op::Fistp32?0x53u:0x47u,2u}})equal(word(s.fp.read_field({field,0},0,width)),wanted,"supplied code/current output mapping or preserved prior data origin");
  check(std::none_of(reads.begin(),reads.end(),[](auto r){const K k=std::get<0>(r);return k.field==F::Mxcsr||k.field==F::XmmRegister||k.field==F::X87InstructionPointer||k.field==F::X87InstructionSelector||k.field==F::X87Opcode||k.field==F::X87DataPointer||k.field==F::X87DataSelector;}),"preparation acquires no unrelated SSE or old environment");
 }
}
struct Conversion{const char* name;const char* input;U rc,result,causes,c1;};
// Mechanical literals from Root's reviewed integer/Fraction reference only.
constexpr Conversion conversions[]{
 {"zero","00000000000000000000",0,0x00000000u,0,0},
 {"zero","00000000000000000000",1,0x00000000u,0,0},
 {"zero","00000000000000000000",2,0x00000000u,0,0},
 {"zero","00000000000000000000",3,0x00000000u,0,0},
 {"one","0000000000000080ff3f",0,0x00000001u,0,0},
 {"one","0000000000000080ff3f",1,0x00000001u,0,0},
 {"one","0000000000000080ff3f",2,0x00000001u,0,0},
 {"one","0000000000000080ff3f",3,0x00000001u,0,0},
 {"minus_one","0000000000000080ffbf",0,0xFFFFFFFFu,0,0},
 {"minus_one","0000000000000080ffbf",1,0xFFFFFFFFu,0,0},
 {"minus_one","0000000000000080ffbf",2,0xFFFFFFFFu,0,0},
 {"minus_one","0000000000000080ffbf",3,0xFFFFFFFFu,0,0},
 {"half","0000000000000080fe3f",0,0x00000000u,32,0},
 {"half","0000000000000080fe3f",1,0x00000000u,32,0},
 {"half","0000000000000080fe3f",2,0x00000001u,32,1},
 {"half","0000000000000080fe3f",3,0x00000000u,32,0},
 {"minus_half","0000000000000080febf",0,0x00000000u,32,0},
 {"minus_half","0000000000000080febf",1,0xFFFFFFFFu,32,1},
 {"minus_half","0000000000000080febf",2,0x00000000u,32,0},
 {"minus_half","0000000000000080febf",3,0x00000000u,32,0},
 {"one_half","00000000000000c0ff3f",0,0x00000002u,32,1},
 {"one_half","00000000000000c0ff3f",1,0x00000001u,32,0},
 {"one_half","00000000000000c0ff3f",2,0x00000002u,32,1},
 {"one_half","00000000000000c0ff3f",3,0x00000001u,32,0},
 {"minus_one_half","00000000000000c0ffbf",0,0xFFFFFFFEu,32,1},
 {"minus_one_half","00000000000000c0ffbf",1,0xFFFFFFFEu,32,1},
 {"minus_one_half","00000000000000c0ffbf",2,0xFFFFFFFFu,32,0},
 {"minus_one_half","00000000000000c0ffbf",3,0xFFFFFFFFu,32,0},
 {"max_int","00000000feffffff1d40",0,0x7FFFFFFFu,0,0},
 {"max_int","00000000feffffff1d40",1,0x7FFFFFFFu,0,0},
 {"max_int","00000000feffffff1d40",2,0x7FFFFFFFu,0,0},
 {"max_int","00000000feffffff1d40",3,0x7FFFFFFFu,0,0},
 {"min_int","00000000000000801ec0",0,0x80000000u,0,0},
 {"min_int","00000000000000801ec0",1,0x80000000u,0,0},
 {"min_int","00000000000000801ec0",2,0x80000000u,0,0},
 {"min_int","00000000000000801ec0",3,0x80000000u,0,0},
 {"positive_outside","00000000000000801e40",0,0x80000000u,1,0},
 {"positive_outside","00000000000000801e40",1,0x80000000u,1,0},
 {"positive_outside","00000000000000801e40",2,0x80000000u,1,0},
 {"positive_outside","00000000000000801e40",3,0x80000000u,1,0},
 {"negative_outside","00000000010000801ec0",0,0x80000000u,1,0},
 {"negative_outside","00000000010000801ec0",1,0x80000000u,1,0},
 {"negative_outside","00000000010000801ec0",2,0x80000000u,1,0},
 {"negative_outside","00000000010000801ec0",3,0x80000000u,1,0},
 {"positive_boundary_half","00000000ffffffff1d40",0,0x80000000u,1,0},
 {"positive_boundary_half","00000000ffffffff1d40",1,0x7FFFFFFFu,32,0},
 {"positive_boundary_half","00000000ffffffff1d40",2,0x80000000u,1,0},
 {"positive_boundary_half","00000000ffffffff1d40",3,0x7FFFFFFFu,32,0},
 {"negative_boundary_half","00000080000000801ec0",0,0x80000000u,32,0},
 {"negative_boundary_half","00000080000000801ec0",1,0x80000000u,1,0},
 {"negative_boundary_half","00000080000000801ec0",2,0x80000000u,32,0},
 {"negative_boundary_half","00000080000000801ec0",3,0x80000000u,32,0},
 {"negative_zero","00000000000000000080",0,0x00000000u,0,0},
 {"negative_zero","00000000000000000080",1,0x00000000u,0,0},
 {"negative_zero","00000000000000000080",2,0x00000000u,0,0},
 {"negative_zero","00000000000000000080",3,0x00000000u,0,0},
 {"minimum_denormal","01000000000000000000",0,0x00000000u,32,0},
 {"minimum_denormal","01000000000000000000",1,0x00000000u,32,0},
 {"minimum_denormal","01000000000000000000",2,0x00000001u,32,1},
 {"minimum_denormal","01000000000000000000",3,0x00000000u,32,0},
 {"negative_minimum_denormal","01000000000000000080",0,0x00000000u,32,0},
 {"negative_minimum_denormal","01000000000000000080",1,0xFFFFFFFFu,32,1},
 {"negative_minimum_denormal","01000000000000000080",2,0x00000000u,32,0},
 {"negative_minimum_denormal","01000000000000000080",3,0x00000000u,32,0},
 {"positive_infinity","0000000000000080ff7f",0,0x80000000u,1,0},
 {"positive_infinity","0000000000000080ff7f",1,0x80000000u,1,0},
 {"positive_infinity","0000000000000080ff7f",2,0x80000000u,1,0},
 {"positive_infinity","0000000000000080ff7f",3,0x80000000u,1,0},
 {"qnan","01000000000000c0ff7f",0,0x80000000u,1,0},
 {"qnan","01000000000000c0ff7f",1,0x80000000u,1,0},
 {"qnan","01000000000000c0ff7f",2,0x80000000u,1,0},
 {"qnan","01000000000000c0ff7f",3,0x80000000u,1,0},
 {"snan","0100000000000080ff7f",0,0x80000000u,1,0},
 {"snan","0100000000000080ff7f",1,0x80000000u,1,0},
 {"snan","0100000000000080ff7f",2,0x80000000u,1,0},
 {"snan","0100000000000080ff7f",3,0x80000000u,1,0},
 {"unsupported","0100000000000000ff3f",0,0x80000000u,1,0},
 {"unsupported","0100000000000000ff3f",1,0x80000000u,1,0},
 {"unsupported","0100000000000000ff3f",2,0x80000000u,1,0},
 {"unsupported","0100000000000000ff3f",3,0x80000000u,1,0},
};
void integer_conversions(NativeReportX87Fixture& backend){
 for(const auto& row:conversions)for(U pc:{0u,2u,3u})for(U top=0;top<8;++top){Case s(top,0x7F|(pc<<8)|(row.rc<<10),0x4700);const B old=hex80(row.input);s.slot(0,old);const auto observed=s.execute(s.request(Op::Fistp32),backend);check(same(observed.output,bits(row.result,4)),row.name);cause(observed,row.causes);equal(s.status()&0x23,row.causes,"conversion allows I/P and no denormal cause");equal(s.status()&0x200,row.c1<<9,"direct integer-rounding magnitude increment C1");equal(s.tag_value(top),3,"FISTP empties oldTOP tag");check(same(s.value(top),old),"integer pop leaves original extended payload intact");}
 // These extended neighbors collapse to1.5 if an illicit binary64 intermediate
 // is used. Literal expected integer/C1 rows follow exact integer rounding.
 for(bool negative:{false,true})for(bool above:{false,true})for(U rc=0;rc<4;++rc){Case s(7,0x37F|(rc<<10));s.slot(0,raw(above?0xC000000000000001ULL:0xBFFFFFFFFFFFFFFFULL,negative?0xBFFF:0x3FFF));const auto observed=s.execute(s.request(Op::Fistp32),backend);const bool increment=rc==0?above:rc==1?negative:rc==2?!negative:false;const U magnitude=increment?2u:1u;equal(word(observed.output),negative?0u-magnitude:magnitude,"extended half-neighbor has no double intermediate");cause(observed,0x20);equal(s.status()&0x200,increment?0x200u:0u,"half-neighbor C1 uses magnitude increment");}
}
void precision_and_pi(NativeReportX87Fixture& backend){
 for(U pc:{0u,2u,3u})for(U rc=0;rc<4;++rc)for(U top=0;top<8;++top){const U control=0x7F|(pc<<8)|(rc<<10);
  {Case s(top,control,0x4700);const auto observed=s.execute(s.request(Op::Fldpi),backend);check(same(s.value((top+7)&7),pi(rc)),"documented PI RC endpoint independent of admitted PC");cause(observed,0);equal(s.status()&0x220,0,"PI itself raises no precision and clears ordinary C1");}
  for(Op op:{Op::FmulpSt,Op::FdivrpSt}){Case s(top,control,0x4700);s.slot(0,raw(0x8000000000000001ULL,0x3FFF));s.slot(1,one);const auto observed=s.execute(s.request(op),backend);const W expected=pc==3?0x8000000000000001ULL:rc==2?(pc==0?0x8000010000000000ULL:0x8000000000000800ULL):0x8000000000000000ULL;check(same(s.value((top+1)&7),raw(expected,0x3FFF)),"individual arithmetic respects current precision/rounding");cause(observed,pc==3?0u:0x20u);equal(s.status()&0x200,pc!=3&&rc==2?0x200u:0u,"arithmetic C1 rounded magnitude rather than incoming C1");}
 }
}
void comparisons_and_specials(NativeReportX87Fixture& backend){
 struct Compare{B left,right;U relation,causes;};
 const std::array<Compare,10> rows{{{six,two,0,0},{one,two,0x100,0},{two,two,0x4000,0},{zero,negative_zero,0x4000,0},{infinity,two,0,0},{qnan,two,0x4500,0},{snan,two,0x4500,1},{unsupported,two,0x4500,1},{denormal,one,0x100,2},{pseudo_denormal,one,0x100,2}}};
 for(U top=0;top<8;++top)for(U c1:{0u,0x200u})for(const auto& row:rows){Case s(top,0x37F,0x4500|c1);s.slot(0,row.left);s.slot(1,row.right);const auto observed=s.execute(s.request(Op::FucompSt),backend);cause(observed,row.causes);equal(s.status()&0x4700,row.relation,"FUCOMP ordered/unordered code and selected C1clear");check(same(s.value(top),row.left)&&same(s.value((top+1)&7),row.right),"compare pop never rewrites numeric payloads");}
 for(Op op:{Op::FmulpSt,Op::FdivrpSt})for(bool position:{false,true})for(const B& bad:{qnan,snan,unsupported,denormal,pseudo_denormal}){Case s;const bool den=same(bad,denormal)||same(bad,pseudo_denormal);const B other=op==Op::FdivrpSt&&position&&den?raw(0x8000000000000000ULL,1):one;s.slot(0,position?other:bad);s.slot(1,position?bad:other);const auto observed=s.execute(s.request(op),backend);const U expected=same(bad,snan)||same(bad,unsupported)?1u:den?2u:0u;cause(observed,expected);const auto value=s.value(1);if(expected==1||same(bad,qnan))check(exponent(value)==0x7FFF&&(significand(value)&0xC000000000000000ULL)==0xC000000000000000ULL,"single invalid/quiet NaN result is quiet; payload preference remains host-qualified");equal(s.tag_value(0),3,"special arithmetic keeps one pop");}
 struct Binary{Op op;B left,right,result;U causes;};
 const std::array<Binary,7> binary{{{Op::FmulpSt,zero,two,zero,0},{Op::FmulpSt,negative_zero,two,negative_zero,0},{Op::FmulpSt,zero,infinity,indefinite,1},{Op::FdivrpSt,one,zero,infinity,4},{Op::FdivrpSt,one,negative_zero,raw(0x8000000000000000ULL,0xFFFF),4},{Op::FdivrpSt,zero,zero,indefinite,1},{Op::FdivrpSt,infinity,infinity,indefinite,1}}};
 for(const auto& row:binary){Case s(7);s.slot(0,row.left);s.slot(1,row.right);const auto observed=s.execute(s.request(row.op),backend);cause(observed,row.causes);check(same(s.value(0),row.result),"literal special result proves reverse divide orientation/sign or invalid");}
}
void masked_stack_faults(NativeReportX87Fixture& backend){
 for(Op op:ops)for(U top=0;top<8;++top)for(U c1:{0u,0x200u}){Case s(top,0x37F,0x4500|c1);if(op==Op::Fldpi)s.tag((top+7)&7,0);else if(op==Op::FucompSt||arithmetic(op))s.tag((top+1)&7,0);const auto observed=s.execute(s.request(op),backend);cause(observed,1);equal(s.status()&0x241,op==Op::Fldpi?0x241u:0x41u,"masked push collision versus source underflow C1/SF/IE");equal((s.status()>>11)&7,op==Op::Fldpi?(top+7)&7:(top+1)&7,"masked stack fault executes push/pop completion");
  if(op==Op::Fistp32)check(same(observed.output,bits(0x80000000,4)),"empty integer conversion stores masked indefinite");
  if(arithmetic(op)||op==Op::Fldpi){const U p=op==Op::Fldpi?(top+7)&7:(top+1)&7;check(same(s.value(p),indefinite),"masked empty/collision raw indefinite");equal(s.tag_value(p),2,"indefinite special tag");}
  if(op==Op::FucompSt)equal(s.status()&0x4500,0x4500,"masked compare underflow is unordered");
 }
}
void range_and_sticky(NativeReportX87Fixture& backend){
 for(Op op:{Op::FmulpSt,Op::FdivrpSt})for(U pc:{0u,2u,3u})for(U rc=0;rc<4;++rc){Case s(7,0x7F|(pc<<8)|(rc<<10));s.slot(0,raw(0xFFFFFFFFFFFFFFFFULL,0x7FFE));s.slot(1,op==Op::FmulpSt?two:half);const auto observed=s.execute(s.request(op),backend);cause(observed,0x28);const W maximum=pc==0?0xFFFFFF0000000000ULL:pc==2?0xFFFFFFFFFFFFF800ULL:0xFFFFFFFFFFFFFFFFULL;check(same(s.value(0),rc==0||rc==2?infinity:raw(maximum,0x7FFE)),"masked overflow follows precision width and directed rounding");}
 for(Op op:{Op::FmulpSt,Op::FdivrpSt}){Case s;s.slot(0,raw(0x8000000000000000ULL,1));s.slot(1,op==Op::FmulpSt?raw(0x8000000000000000ULL,1):raw(0x8000000000000000ULL,0x7FFE));const auto observed=s.execute(s.request(op),backend);cause(observed,0x30);check(same(s.value(1),zero),"nearest enormous underflow rounds positive result to zero");}
 {Case s(0,0x37F,0x457F);s.slot(0,one_half);const auto observed=s.execute(s.request(Op::Fistp32),backend);cause(observed,0x20);equal(s.status()&0x7F,0x7F,"old sticky causes/SF survive while new PE is captured separately");check(same(observed.output,bits(2,4)),"old sticky causes do not alter integer rounding");}
}
void availability_and_rejections(NativeReportX87Fixture& backend){
 for(U top=0;top<8;++top){Case s(top);s.input.cells.clear();s.input.set(sw,0,bits(top<<11));s.input.set(cw,0,bits(0x37F));s.input.set(tw,((top+7)&7)/4,bits(0xFF,1));const auto observed=s.execute(s.request(Op::Fldpi),backend);cause(observed,0);check(same(s.value((top+7)&7),pi(0)),"PI with only reached occupancy and controls has no old destination dependency");check(std::none_of(s.input.reads.begin(),s.input.reads.end(),[](auto r){return std::get<0>(r).field==F::X87PhysicalRegister;}),"PI raw output is independent of unavailable old physical payload");}
 for(Op op:{Op::FucompSt,Op::FmulpSt,Op::Fistp32,Op::FdivrpSt}){Case s;s.input.cells.clear();s.input.set(sw,0,bits(0));s.input.set(cw,0,bits(0x37F));s.input.set(tw,0,bits(0xF0,1));s.input.set(physical(0),0,six);if(op!=Op::Fistp32)s.input.set(physical(1),0,two);s.execute(s.request(op),backend);rejected([&]{(void)s.fp.read_field(tw,1,1);},"unrelated untouched tag byte remains unavailable");}
 for(Op op:ops)for(U masks=0;masks<63;++masks){Case s(0,0x340|masks);const U before=backend.instructions;rejected([&]{(void)s.fp.prepare_instruction(s.request(op),backend,s.flags);},"all unmasked numeric controls stay outside native fixture");equal(backend.instructions,before,"unsafe masks execute no numeric instruction");check(std::none_of(s.input.reads.begin(),s.input.reads.end(),[](auto r){const auto f=std::get<0>(r).field;return f==F::X87TagWord||f==F::X87PhysicalRegister;}),"unsafe controls reject before stack acquisition");}
 for(Op op:ops)for(U control:{0x17Fu,0x337Fu,0x033Fu}){Case s(0,control);const U before=backend.instructions;rejected([&]{(void)s.fp.prepare_instruction(s.request(op),backend,s.flags);},"reserved/unsupported controls never enter hardware");equal(backend.instructions,before,"unsupported CW counter unchanged");}
 for(Op op:ops)for(U bad=0;bad<6;++bad){Case s;auto i=s.request(op);if(bad==0)i.xmm_source=1;else if(bad==1)i.logical_st_index=7;else if(bad==2)i.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;else if(bad==3)i.captured_operand=bits(1,1);else if(bad==4)i.x87_compare_status_profile=CandidateNativeFpX87CompareStatusProfile::ObservedAmdFamily26Model68Stepping0MicrosoftHv;else i.origin.x87_opcode=std::uint16_t{0x800};const U before=backend.instructions;rejected([&]{(void)backend.prepare_instruction(i,s.fp);},"malformed direct adapter request rejects before any input");equal(backend.instructions,before,"malformed request has zero arm executions");check(s.input.reads.empty(),"bad shape consumes no old fields");}
 for(Op op:{Op::FucompSt,Op::FmulpSt,Op::Fistp32,Op::FdivrpSt}){Case s;s.slot(0,six);s.slot(1,two);const U p=op==Op::Fistp32?0u:1u;s.input.remove(physical(p),9);const U before=backend.instructions;rejected([&]{(void)s.fp.prepare_instruction(s.request(op),backend,s.flags);},"short reached raw80 input rejects before native interval");equal(backend.instructions,before,"short input has no numeric execution");equal(s.status(),0x4500,"short input publishes no computing status/origin");}
 for(Op op:{Op::FucompSt,Op::FmulpSt,Op::Fistp32,Op::FdivrpSt})for(U operand=0;operand<(op==Op::Fistp32?1u:2u);++operand){Case s(7);s.slot(0,six);s.slot(1,two);s.tag((s.top+operand)&7,1);const U before=backend.instructions;rejected([&]{(void)s.fp.prepare_instruction(s.request(op),backend,s.flags);},"consumed nonempty tag must agree with raw80 class before the native interval");equal(backend.instructions,before,"incoherent consumed operand has no native execution");}
 for(Op op:{Op::FucompSt,Op::FmulpSt,Op::FdivrpSt}){Case s(3);s.tag(3,0);const auto observed=s.execute(s.request(op),backend);cause(observed,1);check(std::none_of(s.input.reads.begin(),s.input.reads.end(),[](auto r){return std::get<0>(r).field==F::X87PhysicalRegister;}),"fatal emptyST1 consumes no irrelevant nonemptyST0 raw payload");}
 for(Op op:{Op::FmulpSt,Op::FdivrpSt})for(U top:{3u,7u}){Case s(top);s.input.remove(tw,((top+1)&7)/4);const U before=backend.instructions;rejected([&]{(void)s.fp.prepare_instruction(s.request(op),backend,s.flags);},"empty-source completion preflights the other preserved destination-tag byte");equal(backend.instructions,before,"missing cross-byte output-tag preservation executes no instruction");equal(s.status(),(top<<11)|0x4500,"missing destination tag publishes no stack-fault prefix");}
 for(Op op:ops){Case s;s.input.cells.clear();s.input.set(sw,0,bits(0x8081));s.input.set(cw,0,bits(0x37E));const U before=backend.instructions;auto p=s.fp.prepare_instruction(s.request(op),backend,s.flags);check(p.completion()==CandidateNativeFpCompletion::ExceptionDelivered&&p.delivery()->native_vector==16&&p.delivery()->unmasked_causes==1,"prior pending delivery is protocol-only, not a native unmasked request");s.fp.commit_instruction(p,s.flags);equal(backend.instructions,before,"pending delivery never executes an arm");check(std::all_of(s.input.reads.begin(),s.input.reads.end(),[](auto r){return std::get<0>(r)==sw||std::get<0>(r)==cw;}),"pending needs no raw/tag/constant");}
 for(Op op:ops){Case s;s.slot(0,six);s.slot(1,two);const auto observed=s.execute(s.request(op,false),backend);cause(observed,0);for(F f:{F::X87InstructionPointer,F::X87InstructionSelector,F::X87Opcode})rejected([&]{(void)s.fp.read_field({f,0},0,f==F::X87InstructionPointer?4u:2u);},"missing genuine code origin invalidates known old metadata");if(op==Op::Fistp32)rejected([&]{(void)s.fp.read_field({F::X87DataPointer,0},0,4);},"unmapped output token invalidates known old DP");else equal(word(s.fp.read_field({F::X87DataPointer,0},0,4)),0x73005678,"unmapped register origin still preserves data metadata");}
}
const std::array<K,25>& fields(){static const auto all_fields=[] {std::array<K,25> items{};U n=0;for(F f:{F::X87ControlWord,F::X87StatusWord,F::X87TagWord})items[n++]={f,0};for(U p=0;p<8;++p)items[n++]=physical(p);for(U p=0;p<8;++p)items[n++]={F::XmmRegister,std::uint8_t(p)};items[n++]={F::Mxcsr,0};for(F f:{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector,F::X87DataPointer,F::X87DataSelector})items[n++]={f,0};return items;}();return all_fields;}
U width(K k){return k.field==F::X87PhysicalRegister?10u:k.field==F::XmmRegister?16u:k.field==F::Mxcsr||k.field==F::X87InstructionPointer||k.field==F::X87DataPointer?4u:2u;}
void bind_full(Case& s){for(K k:fields()){B b{};b.size=std::uint8_t(width(k));for(U n=0;n<b.size;++n)b.bytes[n]=std::uint8_t(0x21+U(k.field)*3+n);s.input.set(k,0,b);}s.input.set(sw,0,bits(0));s.input.set(cw,0,bits(0x37F));s.input.set(tw,0,bits(0xFFFF));s.tags=0xFFFF;s.slot(0,one_half);}
std::array<B,25> snapshot(Case& s){std::array<B,25> result{};for(U n=0;n<result.size();++n)result[n]=s.fp.read_field(fields()[n],0,width(fields()[n]));return result;}
void publication_and_tickets(NativeReportX87Fixture& backend){
 for(U prefix=0;prefix<4;++prefix){Case s;bind_full(s);const auto old=snapshot(s);const U count=backend.instructions;auto prepared=s.fp.prepare_instruction(s.request(Op::Fistp32),backend,s.flags);equal(backend.instructions,count+1,"publication test prepares exactly one masked FISTP");const B out=prepared.result_bytes();check(same(out,bits(2,4)),"publication carries exact rounded integer");std::array<std::uint8_t,4> memory{};memory.fill(0xA5);
  rejected([&]{for(U n=0;n<4;++n){if(n==prefix)fail("authored checked output prefix failure");memory[n]=out.bytes[n];}s.fp.commit_instruction(prepared,s.flags);},"checked partial publication leaves prepared FP uncommitted");for(U n=0;n<4;++n)equal(memory[n],n<prefix?out.bytes[n]:0xA5,"exact four-byte output prefix");const auto now=snapshot(s);for(U n=0;n<now.size();++n)check(same(now[n],old[n]),"partial FISTP output retains all25 FP fields");equal(s.flags.read(All),0x895,"partial output preserves integer conditions");}
 {Case s;s.slot(0,one_half);auto p=s.fp.prepare_instruction(s.request(Op::Fistp32),backend,s.flags);s.flags.apply({1,0,0});rejected([&]{(void)p.result_bytes();},"stale output ticket cannot escape after condition generation changes");rejected([&]{s.fp.commit_instruction(p,s.flags);},"stale ticket publishes no pop/code origin");equal(s.tag_value(0),0,"stale FISTP retains original live stack tag");check(same(s.value(0),one_half),"stale FISTP retains original raw input");}
}
void profile(const NativeReportX87Fixture& backend){const auto& p=backend.profile;std::ofstream out("native-report-x87-observed-profile.json");out<<"{\n  \"vendor\":\""<<p.vendor.data()<<"\",\n  \"signature\":"<<p.signature<<",\n  \"family\":"<<p.family<<",\n  \"model\":"<<p.model<<",\n  \"stepping\":"<<p.stepping<<",\n  \"hypervisor\":"<<(p.hypervisor?"true":"false")<<",\n  \"hypervisor_vendor\":\""<<p.hypervisor_vendor.data()<<"\",\n  \"hypervisor_max_leaf\":"<<p.hypervisor_max_leaf<<",\n  \"hardware_mxcsr_mask\":"<<p.hardware_mxcsr_mask<<",\n  \"admission_instructions\":"<<p.admission_instructions<<",\n  \"requested_instructions\":"<<backend.instructions<<",\n  \"per_arm_executions\":[";for(U n=0;n<5;++n){if(n)out<<',';out<<backend.executions[n];}out<<"],\n  \"checks\":"<<checks<<",\n  \"scope\":\"Fully masked single-instruction host observations only; no original image, reporter or whole math helper. Pending/unmasked effects remain separately constructed protocol evidence. NaN/processor details are qualified to this CPUID/VMM.\"\n}\n";}
}
int main(){try{NativeReportX87Fixture backend;check(backend.profile.fpu&&backend.profile.fxsr&&backend.profile.sse2,"required host instruction/state facilities");equal(backend.profile.admission_instructions,0,"constructor executes no numerical admissions");equal(backend.instructions,0,"constructor numeric count begins at zero");check(std::all_of(backend.executions.begin(),backend.executions.end(),[](auto n){return n==0;}),"five requested-arm counters initially zero");
 stage="basic physical/origin";basic_and_origins(backend);stage="integer conversion";integer_conversions(backend);stage="precision/PI";precision_and_pi(backend);stage="special compare/arithmetic";comparisons_and_specials(backend);stage="masked stack faults";masked_stack_faults(backend);stage="range/sticky";range_and_sticky(backend);stage="availability/admission";availability_and_rejections(backend);stage="publication/tickets";publication_and_tickets(backend);
 check(std::all_of(backend.executions.begin(),backend.executions.end(),[](auto n){return n>0;}),"all five independently audited arms exercised");equal(U(std::accumulate(backend.executions.begin(),backend.executions.end(),std::size_t{})),backend.instructions,"five arm counts equal requested numeric instructions; admissions separate");profile(backend);std::cout<<"Private report x87 numerical fixtures: "<<checks<<" checks passed; "<<backend.instructions<<" requested masked instructions, "<<backend.profile.admission_instructions<<" numeric admissions\n";return 0;
 }catch(const std::exception& e){std::cerr<<"private report x87 "<<stage<<" after "<<checks<<": "<<e.what()<<'\n'<<last_request_diagnostic<<'\n'<<last_effect_diagnostic<<'\n';return 1;}}
