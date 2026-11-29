#include "fc/runtime_math_error_helpers.hpp"
#include "native_fmod_x87_fixture.hpp"
#include "native_pow_x87_fixture.hpp"
#include "native_report_x87_fixture.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>

namespace math_error_test {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using F=fc::CandidateNativeFpField;using K=fc::CandidateNativeFpFieldKey;
using B=fc::CandidateNativeFpBytes;using I=fc::CandidateNativeFpInstruction;
using E=fc::CandidateNativeFpInstructionEffects;using Op=fc::CandidateNativeFpOpcode;
constexpr K cw{F::X87ControlWord,0},sw{F::X87StatusWord,0},tw{F::X87TagWord,0};
constexpr U All=0x8D5,Logical=0x8C5;
std::size_t checks{};const char* stage="initialization";
std::array<std::size_t,73> opcode_counts{};std::size_t constructed_effect_count{};
std::set<U> ordinary_rows,constructed_rows;bool constructed=false;
std::function<void(U,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&)> active_trace;
void check(bool yes,const char* why){++checks;if(!yes)throw fc::UnsupportedCandidateNativeAbiPath(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
B integer(W value,U width=4){B b{};b.size=std::uint8_t(width);for(U n=0;n<width;++n)b.bytes[n]=n<8?std::uint8_t(value>>(8*n)):std::uint8_t{0};return b;}
B extended(W significand,U exponent){auto b=integer(significand,10);b.bytes[8]=std::uint8_t(exponent);b.bytes[9]=std::uint8_t(exponent>>8);return b;}
std::span<const std::uint8_t> span(const B& b){return{b.bytes.data(),b.size};}
W number(const B& b){W value=0;for(U n=0;n<b.size&&n<8;++n)value|=W(b.bytes[n])<<(8*n);return value;}
bool same(const B& a,const B& b){return a.size==b.size&&std::equal(a.bytes.begin(),a.bytes.begin()+a.size,b.bytes.begin());}
B raw_double(W value){const U exponent=U((value>>52)&0x7FF);W fraction=value&0xFFFFFFFFFFFFFULL;U biased=0;
 if(exponent==0x7FF){biased=0x7FFF;fraction=0x8000000000000000ULL|(fraction<<11);}else if(exponent){biased=exponent+15360;fraction=0x8000000000000000ULL|(fraction<<11);}else if(fraction){const U width=U(std::bit_width(fraction));biased=15308+width;fraction<<=64-width;}biased|=U((value>>48)&0x8000);return extended(fraction,biased);}
struct Event{U site,address,count;bool write;std::vector<std::uint8_t> value;};
struct Memory final:fc::CandidateStorageEffects {
 std::map<U,std::uint8_t> cells;std::vector<std::uint8_t> buffer;std::vector<Event> events;U site{};
 std::optional<U> failed_site,short_site;U prefix{};std::function<void(U,U)> before_read;
 std::span<std::uint8_t> bind_bytes(U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no mutable binding");}
 std::span<const std::uint8_t> read_bytes(U at,U count)override{if(before_read)before_read(at,count);buffer.clear();for(U n=0;n<count;++n){if(!cells.contains(at+n))throw fc::UnsupportedCandidateNativeAbiPath("missing source byte");buffer.push_back(cells.at(at+n));}events.push_back({site,at,count,false,buffer});return{buffer.data(),short_site==site&&count?count-1:count};}
 void write_bytes(U at,std::span<const std::uint8_t> bytes)override{events.push_back({site,at,U(bytes.size()),true,{bytes.begin(),bytes.end()}});for(U n=0;n<bytes.size();++n){if(failed_site==site&&n==prefix)throw fc::UnsupportedCandidateNativeAbiPath("checked partial store");cells[at+n]=bytes[n];}}
 void put(U at,W value,U count=4){const auto b=integer(value,count);put(at,b);}
 void put(U at,const B& value){for(U n=0;n<value.size;++n)cells[at+n]=value.bytes[n];}
 W peek(U at,U count=4)const{W value=0;for(U n=0;n<count;++n)value|=W(cells.at(at+n))<<(8*n);return value;}
 U allocate_41da7b7c(U)override{throw fc::UnsupportedCandidateNativeAbiPath("no allocator");}
 void copy_4200c9a0(U,U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no copy primitive");}
 void dispose_41da7be5(U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no disposal");}
 void dispose_aligned_41da7bf3(U,U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no aligned disposal");}
};
struct AbiInputs final:fc::CandidateNativeAbiInputs {
 U queries{};
 std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase,U,U)override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("no opaque ABI fallback");}
 U register_after_call(fc::CandidateNativeCallPhase,R)override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("no opaque GP");}
 U exception_chain_head_at_entry()override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("FS0 unused");}
 U exception_chain_head_after_call(fc::CandidateNativeCallPhase)override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("FS0 unused");}
};
struct FpInputs final:fc::CandidateNativeFpInputs {
 U queries{};
 std::span<const std::uint8_t> bytes_at_entry(K,U,U)override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("unavailable unconsumed FP field");}
 std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase,K,U,U)override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("no opaque FP phase");}
};
struct Origins final:fc::RuntimeMathErrorNativeOrigins {
 mutable std::vector<U> queries;std::optional<U> missing;bool mapped=true;
 static constexpr std::array<std::pair<U,U>,24> sites{{
 {0x42044857,0x545},{0x4204485A,0x1EE},{0x4204485C,0x5E1},{0x42044866,0x5D9},{0x42044890,0x6D9},
 {0x420448E4,0x545},{0x420448EB,0x51C},{0x420448FB,0x5D8},{0x420448FE,0x51C},
 {0x420447D0,0x545},{0x420447D8,0x55D},{0x420447EA,0x545},
 {0x4204497F,0x32D},{0x42044985,0x35D},{0x42044991,0x32D},{0x42044997,0x55D},{0x420449A3,0x32D},{0x420449A9,0x55D},
 {0x420449B2,0x1EE},{0x420449B4,0x1E8},{0x420449B6,0x6F1},{0x420449B8,0x5D8},{0x420449C0,0x1EB},{0x420449C2,0x55D}}};
 fc::CandidateNativeFpInstructionOrigin value(U pc)const{fc::CandidateNativeFpInstructionOrigin o{};if(!mapped)return o;const auto it=std::find_if(sites.begin(),sites.end(),[&](auto p){return p.first==pc;});if(it==sites.end())throw fc::UnsupportedCandidateNativeAbiPath("not a computational origin site");o.evidence_instruction=0xBAD00000;o.memory_token=0xBAD00004;o.virtual_instruction=0x76000000+(pc&0xFFFF)*4;o.code_selector=std::uint16_t{0x33};o.x87_opcode=std::uint16_t(it->second);o.data_selector=std::uint16_t(pc==0x4204497F||pc==0x42044991||pc==0x420449A3?0x2B:0x53);return o;}
 fc::CandidateNativeFpInstructionOrigin origin_for_x87_instruction(U pc)const override{queries.push_back(pc);if(missing==pc)throw fc::UnsupportedCandidateNativeAbiPath("missing reached genuine origin");return value(pc);}
};
struct Pool {NativeFmodX87Fixture fmod;NativePowX87Fixture pow;NativeReportX87Fixture report;};
struct Numeric final:fc::CandidateNativeFpInstructionBackend {
 Pool& pool;std::vector<I> requests;std::vector<E> effects;
 std::function<void(const I&,const fc::CandidateNativeFpReadView&)> observe;
 std::function<std::optional<E>(const I&,const fc::CandidateNativeFpReadView&)> constructed_effect;
 explicit Numeric(Pool& p):pool(p){}
 U instructions()const{return pool.fmod.instructions+pool.pow.instructions+pool.report.instructions;}
 E prepare_instruction(const I& i,const fc::CandidateNativeFpReadView& before)override{requests.push_back(i);++opcode_counts[U(i.opcode)];if(observe)observe(i,before);E e{};
  if(constructed_effect)if(auto supplied=constructed_effect(i,before)){++constructed_effect_count;effects.push_back(*supplied);return *supplied;}
  if(i.opcode!=Op::Wait&&i.opcode!=Op::FnstswAx){const U status=U(number(before.read_field(sw,0,2))),control=U(number(before.read_field(cw,0,2)));if(!(status&~control&0x3F)&&((control&0x7F)!=0x7F||(control&~0x1F7F)||(control&0x300)==0x100))throw fc::UnsupportedCandidateNativeAbiPath("outside approved native control domain");}
  if(i.opcode==Op::FucomSt||i.opcode==Op::Fcompp||i.opcode==Op::Fld1)e=pool.pow.prepare_instruction(i,before);
  else if(i.opcode==Op::Fistp32||i.opcode==Op::FdivrpSt||i.opcode==Op::Fldpi)e=pool.report.prepare_instruction(i,before);
  else{const U count=pool.fmod.instructions;e=pool.fmod.prepare_instruction(i,before);if(pool.fmod.instructions!=count)check(pool.fmod.last_host_restored,"every reached fmod-fixture kernel restores meaningful host state");}effects.push_back(e);return e;
 }
};
const std::array<K,25>& fields(){static const auto all=[] {std::array<K,25> keys{};U n=0;keys[n++]=cw;keys[n++]=sw;keys[n++]=tw;for(U p=0;p<8;++p)keys[n++]={F::X87PhysicalRegister,std::uint8_t(p)};for(U p=0;p<8;++p)keys[n++]={F::XmmRegister,std::uint8_t(p)};keys[n++]={F::Mxcsr,0};for(F f:{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector,F::X87DataPointer,F::X87DataSelector})keys[n++]={f,0};return keys;}();return all;}
U width(K k){return k.field==F::X87PhysicalRegister?10u:k.field==F::XmmRegister?16u:k.field==F::Mxcsr||k.field==F::X87InstructionPointer||k.field==F::X87DataPointer?4u:2u;}
enum class Entry{Raise,Decompose,Rewrite};
struct Case {
 Memory memory;AbiInputs abi;FpInputs inputs;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Numeric numeric;Origins origins;
 U q,pointer=0x300000;fc::CandidateNativeCallBoundary call{};std::function<void(U)> on_row;
 std::optional<fc::RuntimeMathErrorWaitNativeOrigins> waits;
 explicit Case(Pool& p,U residue=0,bool sparse_fp=false,bool sparse_gp=false):cpu(memory,{0xE0000,0x120000,"authored complete helper stack"},abi,496),fp(inputs,496),flags(496),numeric(p),q(0x100000+residue){
  if(!sparse_gp)for(U n=0;n<8;++n)cpu.define_register(R(n),0xABC00000+n);cpu.define_register(R::Esp,q);cpu.define_register(R::Ebp,0xABC00003);
  for(U at=q-256;at<q+32;++at)memory.cells[at]=0xA5;memory.put(pointer,0xA5A5A5A5);
  memory.put(0x42166068,extended(0x8000000000000000ULL,0x4410));memory.put(0x42166074,extended(0x8000000000000001ULL,0x3000));
  if(!sparse_fp){for(K k:fields()){B b{};b.size=std::uint8_t(width(k));std::fill_n(b.bytes.begin(),b.size,std::uint8_t(0x30+U(k.field)));fp.write_field(k,0,span(b));}set(cw,0x37F,2);set(sw,0,2);set(tw,0xFFFF,2);set({F::Mxcsr,0},0x1F80,4);}flags.apply({All,0x895,0});
 }
 void set(K k,W value,U count=2){const auto b=integer(value,count);fp.write_field(k,0,span(b));}
 void enter(Entry entry,W value,U exponent=0){if(entry==Entry::Raise)memory.put(q,value);else{memory.put(q,value,8);memory.put(q+8,entry==Entry::Decompose?pointer:exponent);}call=cpu.begin_call(0x65004000+U(entry)*0x20,5);memory.events.clear();}
 void run(Entry entry,bool traced=true);
 void normal(){check(cpu.reg(R::Esp).read()==q,"actual plain RET consumes four bytes and leaves caller formals");check(memory.peek(call.entry_esp)==call.return_eip,"physical return word remains exact");check(!abi.queries&&!inputs.queries,"no opaque ABI/FP/FS0 fallback");}
 U top(){return(U(number(fp.read_field(sw,0,2)))>>11)&7;}
 B st0(){return fp.read_field({F::X87PhysicalRegister,std::uint8_t(top())},0,10);}
 std::array<B,25> snapshot(){std::array<B,25> result{};for(U n=0;n<result.size();++n)result[n]=fp.read_field(fields()[n],0,width(fields()[n]));return result;}
 void unchanged(const std::array<B,25>& expected){const auto now=snapshot();for(U n=0;n<now.size();++n)check(same(now[n],expected[n]),"failed publication preserves all25 pre-store FP fields");}
};
void trace(U pc,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags){(constructed?constructed_rows:ordinary_rows).insert(pc);if(active_trace)active_trace(pc,cpu,fp,flags);}
}

namespace fc {void math_error_rewrite_traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimeMathErrorNativeComponents&);}
#define FC_RUNTIME_MATH_ERROR_TRACE(pc,cpu,fp,flags) (::math_error_test::trace(pc,cpu,fp,flags))
#define raise_runtime_math_status_4204496f_ordinary math_error_raise_traced
#define decompose_runtime_math_value_42044852_ordinary math_error_decompose_traced
#define rewrite_runtime_math_exponent_420447c2_ordinary math_error_rewrite_traced
#include "../src/runtime_math_error_helpers.cpp"
#undef rewrite_runtime_math_exponent_420447c2_ordinary
#undef decompose_runtime_math_value_42044852_ordinary
#undef raise_runtime_math_status_4204496f_ordinary
#undef FC_RUNTIME_MATH_ERROR_TRACE

namespace math_error_test {
void Case::run(Entry entry,bool traced){active_trace=[this](U pc,auto&,auto&,auto&){memory.site=pc;if(on_row)on_row(pc);};fc::RuntimeMathErrorNativeComponents c{numeric,origins,waits};try{
 if(entry==Entry::Raise){if(traced)fc::math_error_raise_traced(call,cpu,fp,flags,c);else fc::raise_runtime_math_status_4204496f_ordinary(call,cpu,fp,flags,c);}
 else if(entry==Entry::Decompose){if(traced)fc::math_error_decompose_traced(call,cpu,fp,flags,c);else fc::decompose_runtime_math_value_42044852_ordinary(call,cpu,fp,flags,c);}
 else{if(traced)fc::math_error_rewrite_traced(call,cpu,fp,flags,c);else fc::rewrite_runtime_math_exponent_420447c2_ordinary(call,cpu,fp,flags,c);}
 }catch(...){active_trace={};throw;}active_trace={};}
void logical(Case& c,U expected){check(c.flags.read(Logical)==expected,"returned logical flags follow actual final integer operand");rejected([&]{(void)c.flags.read(0x10);},"logical AF is undefined");}
U active(U bits){constexpr std::array<U,5> masks{1,8,0x10,4,0x20};U value=0;for(U n=0;n<5;++n)if(bits&(1u<<n))value|=masks[n];return value;}
U raised(U value){return(value&1?1u:0u)|(value&8?0x28u:0u)|(value&0x10?0x30u:0u)|(value&4?4u:0u)|(value&0x20?0x20u:0u);}
void status_cases(Pool& pool){
 for(bool traced:{false,true})for(U residue=0;residue<16;++residue)for(U mask=0;mask<32;++mask){Case c(pool,residue);const U flags=active(mask)|0xA5800042;U saved_ax=0;bool saw_ax=false;c.on_row=[&](U pc){if(pc==0x4204499C){saved_ax=U(number(c.fp.read_field(sw,0,2)));saw_ax=true;}};c.enter(Entry::Raise,flags);c.run(Entry::Raise,traced);c.normal();check(c.cpu.reg(R::Ecx).read()==flags,"full flag DWORD returned in ECX, unused/high bits preserved");check((number(c.fp.read_field(sw,0,2))&0x3F)==raised(flags),"actual independent arithmetic raises requested exception union");check(c.top()==0&&number(c.fp.read_field(tw,0,2))==0xFFFF,"status arithmetic balances every push/pop");logical(c,flags&0x20?0u:0x44u);
  if(traced&&flags&8)check(saw_ax&&(c.cpu.reg(R::Eax).read()&0xFFFF)==saved_ax,"FNSTSW updates AX from then-current status, before later causes");
  check((c.cpu.reg(R::Eax).read()&0xFFFF0000u)==0xABC00000,"AX writes preserve high EAX without typed replacement");
  if(!(flags&8))check(c.cpu.reg(R::Eax).read()==0xABC00000+U(R::Eax),"nonoverflow path never writes EAX");
  for(R r:{R::Ebx,R::Esi,R::Edi,R::Ebp})check(c.cpu.reg(r).read()==0xABC00000+U(r),"status entry preserves saved/unwritten GP values");
  const std::array<U,5> per{2,2,2,4,2};U computes=0;for(U n=0;n<5;++n)if(mask&(1u<<n))computes+=per[n];check(c.origins.queries.size()==computes,"only computational instructions request metadata, WAIT/status do not");
 }
 for(U control:{0x7Fu,0x27Fu,0x37Fu})for(U rc=0;rc<4;++rc){Case c(pool);c.set(cw,control|(rc<<10));c.enter(Entry::Raise,0x3D);c.run(Entry::Raise);c.normal();check(number(c.fp.read_field(cw,0,2))==(control|(rc<<10)),"current PC/RC remains authoritative and unchanged");check((number(c.fp.read_field(sw,0,2))&0x3F)==0x3D,"all requested causes arise from real per-instruction effects");check(c.memory.peek(c.q-20,8)==(rc==2?0x400921FB54442D19ULL:0x400921FB54442D18ULL),"last local store is current-RC binary64 PI, not fixed precomputed status");check(c.memory.peek(c.q-12)==0x80000000,"first FISTP stores integer indefinite in its distinct actual local");}
 {Case c(pool,0,true,true);c.enter(Entry::Raise,0x80000042);c.run(Entry::Raise);c.normal();check(c.numeric.requests.empty()&&c.origins.queries.empty()&&!c.inputs.queries,"zero active mask consumes no FP field, numeric backend or metadata");check(c.cpu.reg(R::Ecx).read()==0x80000042,"zero active mask still loads actual full formal");for(R r:{R::Eax,R::Ebx,R::Esi,R::Edi,R::Edx})rejected([&]{(void)c.cpu.reg(r).read();},"unused GP remains unbound");logical(c,0x44);}
 {Case c(pool,0,false,true);U observed=0;c.on_row=[&](U pc){if(pc==0x4204499C)observed=U(number(c.fp.read_field(sw,0,2)));};c.enter(Entry::Raise,8);c.run(Entry::Raise);c.normal();check(c.cpu.reg(R::Eax).read_masked(0xFFFF)==observed,"status AX can be known while incoming high EAX is unavailable");rejected([&]{(void)c.cpu.reg(R::Eax).read();},"FNSTSW never fabricates EAX high half");}
}
void rewrite_cases(Pool& pool){
 constexpr std::array<W,10> values{0,0x8000000000000000ULL,0x3FF0000000000000ULL,0xBFFABCDE01234567ULL,1,0x000FFFFFFFFFFFFFULL,0x7FF0000000000000ULL,0xFFF0000000000000ULL,0x7FF8123456789ABCULL,0x7FF0000000000001ULL};
 for(bool traced:{false,true})for(U residue=0;residue<16;++residue)for(W value:values)for(U exponent:{0u,1u,0xFFFFFFFEu}){Case c(pool,residue);c.enter(Entry::Rewrite,value,exponent);c.run(Entry::Rewrite,traced);c.normal();const U old_word=U(value>>48),eax=old_word&0x800F,ecx=((exponent+0x3FEu)<<4)|eax;const W wanted=(value&0x0000FFFFFFFFFFFFULL)|(W(ecx&0xFFFF)<<48);check(same(c.st0(),raw_double(wanted)),"leaf rewrites exact original sign/mantissa nibble and truncated exponent WORD");check(c.memory.peek(c.q-16,8)==wanted,"actual local double contains literal WORD rewrite");check(c.cpu.reg(R::Eax).read()==eax&&c.cpu.reg(R::Ecx).read()==ecx,"EAX and full ECX are actual integer outputs including unsigned exponent wrap");check(c.origins.queries==std::vector<U>{0x420447D0,0x420447D8,0x420447EA},"leaf has exactly three reached computing origins");check(c.top()==7,"leaf leaves exactly one ST0 result");check(c.memory.peek(c.q,8)==value,"leaf preserves caller input bytes");logical(c,(ecx==0?0x40u:0u)|((ecx&0x80000000u)?0x80u:0u)|((std::popcount(ecx&255u)%2==0)?4u:0u));}
 struct Wrap{U exponent,ecx,flags;W output;};constexpr std::array<Wrap,4> wraps{{{0x402,0x8000,4,0x8000000000000000ULL},{0xFFFFFC02,0,0x44,0},{0x07FFFC02,0x80000000,0x84,0},{0xFFFFFE00,0x1FE0,0,0x1FE0000000000000ULL}}};
 for(const auto& row:wraps){Case c(pool);c.enter(Entry::Rewrite,0,row.exponent);c.run(Entry::Rewrite);c.normal();check(c.cpu.reg(R::Ecx).read()==row.ecx&&c.cpu.reg(R::Eax).read()==0,"independent literal anchors prove DWORD addition/shift wrap beyond localWORD");check(c.memory.peek(c.q-16,8)==row.output&&same(c.st0(),raw_double(row.output)),"literal sign injection or WORD truncation controls current binary64 output");logical(c,row.flags);}
}
void decompose_cases(Pool& pool){
 struct Row{W input,output;U exponent;};constexpr std::array<Row,13> rows{{
 {0,0,0},{0x8000000000000000ULL,0,0},{0x3FF0000000000000ULL,0x3FE0000000000000ULL,1},{0xBFF8000000000000ULL,0xBFE8000000000000ULL,1},
 {0x22F0000000000000ULL,0x3FE0000000000000ULL,0xFFFFFE31u},{1,0x3FE0000000000000ULL,0xFFFFFBCFu},{0x8000000000000001ULL,0xBFE0000000000000ULL,0xFFFFFBCFu},
 {0x000FFFFFFFFFFFFFULL,0x3FEFFFFFFFFFFFFEULL,0xFFFFFC02u},{0x0010000000000000ULL,0x3FE0000000000000ULL,0xFFFFFC03u},
 {0x7FF0000000000000ULL,0x3FE0000000000000ULL,1025},{0xFFF0000000000000ULL,0xBFE0000000000000ULL,1025},
 {0x7FF8123456789ABCULL,0x3FE8123456789ABCULL,1025},{0x7FF0000000000001ULL,0x3FE8000000000001ULL,1025}}};
 for(bool traced:{false,true})for(U residue=0;residue<16;++residue)for(const auto& row:rows){Case c(pool,residue);std::vector<U> child_returns;std::optional<U> child_esp;c.on_row=[&](U pc){if(pc==0x420447C2){const U at=c.cpu.reg(R::Esp).read(),ret=U(c.memory.peek(at));check(ret==0x420448F3||ret==0x42044906,"actual child CALL writes one of two native return words");check(c.memory.peek(at+12)==0,"third child formal is physically pushed zero");child_returns.push_back(ret);child_esp=at;}if(pc==0x420448F3||pc==0x42044906)check(child_esp&&c.cpu.reg(R::Esp).read()==*child_esp+4,"plain child RET consumes only return word");if(pc==0x420448F6||pc==0x4204490C)check(child_esp&&c.cpu.reg(R::Esp).read()==*child_esp+16,"parent ADDESP0C owns exactly twelve formal bytes");};c.enter(Entry::Decompose,row.input);c.run(Entry::Decompose,traced);c.normal();check(same(c.st0(),raw_double(row.output)),"literal decompose return differs from generic frexp on signedzero/nonfinite");check(c.memory.peek(c.pointer)==row.exponent,"actual output pointer receives exact signed exponent DWORD");check(c.cpu.reg(R::Eax).read()==c.pointer,"EAX returns actual current exponent pointer, not numeric result");check(c.top()==7,"decompose leaves one actual ST0 value");if(traced)check(child_returns.size()==((row.input<<1)==0?0u:1u),"only nonzero/unordered path issues one real leaf CALL");for(R r:{R::Ebx,R::Esi,R::Edi,R::Ebp})check(c.cpu.reg(r).read()==0xABC00000+U(r),"decompose restores saved GP on all return paths");if(!residue){if(!row.input)logical(c,0x44);else if(row.input==0x3FF0000000000000ULL)check(c.flags.read(All)==0,"normal return flags come from literal3FF minus3FE");else if(row.input==1)check(c.flags.read(All)==0x14,"subnormal return flags come from physical FFFE4 plus0C cleanup");}}
}
Entry configure(Case& c,U site){
 if(site>=0x4204496F){c.enter(Entry::Raise,site==0x42044985?1u:site==0x42044997?8u:site==0x420449A9?0x10u:site==0x420449C2?0x20u:0x3Du);return Entry::Raise;}
 if(site<0x42044852){c.enter(Entry::Rewrite,0x3FF123456789ABCDULL,0);return Entry::Rewrite;}
 const W input=site==0x42044866?0:site==0x420448FB||site==0x420448FE?0x3FF0000000000000ULL:1;c.enter(Entry::Decompose,input);return Entry::Decompose;
}
void metadata_and_current(Pool& pool){
 {Case c(pool);c.numeric.observe=[&](const I& i,const auto&){if(i.opcode==Op::Wait||i.opcode==Op::FnstswAx){check(!i.origin.virtual_instruction&&!i.origin.code_selector&&!i.origin.x87_opcode,"default WAIT/status use no invented code metadata");return;}const auto wanted=c.origins.value(i.origin.evidence_instruction);check(i.origin.virtual_instruction==wanted.virtual_instruction&&i.origin.code_selector==wanted.code_selector&&i.origin.x87_opcode==wanted.x87_opcode,"every reached computing request has distinct genuine code/FOP mapping");if(i.captured_operand.size||i.opcode==Op::Fistp32||i.opcode==Op::Fstp64){U token=0;const U pc=i.origin.evidence_instruction;switch(pc){case 0x4204497F:case 0x42044991:token=0x42166068;break;case 0x420449A3:token=0x42166074;break;case 0x42044985:token=c.cpu.reg(R::Ebp).read()-4;break;case 0x42044997:case 0x420449A9:case 0x420449C2:token=c.cpu.reg(R::Ebp).read()-12;break;default:throw fc::UnsupportedCandidateNativeAbiPath("unexpected metadata route");}check(i.origin.memory_token==token&&i.origin.data_selector==wanted.data_selector,"absoluteDS/currentframeSS token and selector remain independent");}else check(!i.origin.memory_token,"register compute carries no invented memory token");};c.enter(Entry::Raise,0x3D);c.run(Entry::Raise);c.normal();check(c.origins.queries.size()==12,"status helper has twelve computes, seven WAITs and two status requests");check(std::count_if(c.numeric.requests.begin(),c.numeric.requests.end(),[](const I& i){return i.opcode==Op::Wait;})==7,"all seven real WAIT requests remain present");check(std::count_if(c.numeric.requests.begin(),c.numeric.requests.end(),[](const I& i){return i.opcode==Op::FnstswAx;})==2,"both no-wait AX status instructions remain present");}
 constructed=true;
 for(const auto [site,fop]:Origins::sites){(void)fop;Case c(pool);c.origins.missing=site;std::optional<std::array<B,25>> before;c.on_row=[&](U pc){if(pc==site)before=c.snapshot();};const Entry entry=configure(c,site);rejected([&]{c.run(entry);},"missing reached origin fails before request/store/RET");check(before.has_value()&&!c.origins.queries.empty()&&c.origins.queries.back()==site,"missing metadata is acquired only at the reached instruction");c.unchanged(*before);check(std::none_of(c.numeric.requests.begin(),c.numeric.requests.end(),[&](const I& i){return i.origin.evidence_instruction==site;}),"missing metadata never reaches numerical backend");}
 {Case c(pool);c.origins.mapped=false;c.enter(Entry::Raise,4);c.run(Entry::Raise);c.normal();for(F f:{F::X87InstructionPointer,F::X87InstructionSelector,F::X87Opcode})rejected([&]{(void)c.fp.read_field({f,0},0,f==F::X87InstructionPointer?4u:2u);},"unmapped register code origin invalidates known old fields");check(number(c.fp.read_field({F::X87DataPointer,0},0,4))==(0x30u+U(F::X87DataPointer))*0x01010101u,"register-only raises preserve prior data pointer");}
 {Case c(pool);const U alternate=0x310000;c.memory.put(alternate,0xA5A5A5A5);c.on_row=[&](U pc){if(pc==0x4204491C)c.memory.put(c.q+8,alternate);};c.enter(Entry::Decompose,1);c.run(Entry::Decompose);c.normal();check(c.cpu.reg(R::Eax).read()==alternate&&c.memory.peek(alternate)==0xFFFFFBCF&&c.memory.peek(c.pointer)==0xA5A5A5A5,"final exponent pointer is freshly reloaded after real child return");}
 {Case c(pool);c.on_row=[&](U pc){if(pc==0x4204491C)c.memory.put(c.q+8,c.q);};c.enter(Entry::Decompose,1);c.run(Entry::Decompose);c.normal();check(c.memory.peek(c.q)==0xFFFFFBCF&&same(c.st0(),raw_double(0x3FE0000000000000ULL)),"late exponent publication may alias input while prior result stays source-owned");}
 {Case c(pool);c.on_row=[&](U pc){if(pc==0x420447D0)c.memory.put(c.q,0x3FF0000000001234ULL,8);};c.enter(Entry::Rewrite,0x3FF0000000000000ULL,0);c.run(Entry::Rewrite);c.normal();check(same(c.st0(),raw_double(0x3FE0000000001234ULL)),"FLD captures current formal after original highWORD read");}
 {Case c(pool);c.on_row=[&](U pc){if(pc==0x4204487E)c.memory.put(c.q,0,8);};c.enter(Entry::Decompose,1);c.run(Entry::Decompose);c.normal();check(same(c.st0(),raw_double(0x3FE0000000000001ULL))&&c.memory.peek(c.pointer)==0xFFFFFC02,"constructed current-formal zero corridor keeps earlier FLD value and later integer reads distinct");}
 {Case c(pool);const U alternate=c.q-96;bool moved=false;c.on_row=[&](U pc){if(pc==0x42044985){c.memory.put(alternate,0xABC00003);c.memory.put(alternate+4,c.call.return_eip);c.cpu.define_register(R::Ebp,alternate);moved=true;}};c.enter(Entry::Raise,1);c.run(Entry::Raise);check(moved&&c.memory.peek(alternate-4)==0x80000000&&c.cpu.reg(R::Esp).read()==alternate+8,"current EBP controls FISTP store and actual LEAVE/RET phase");check(c.numeric.requests.back().opcode==Op::Wait&&number(c.fp.read_field({F::X87DataPointer,0},0,4))==alternate-4,"genuine store metadata records current redirected local");}
 {Case c(pool);c.on_row=[&](U pc){if(pc==0x420449C0)c.set(cw,0xB7F);};c.enter(Entry::Raise,0x20);c.run(Entry::Raise);c.normal();check(c.memory.peek(c.q-20,8)==0x400921FB54442D19ULL&&number(c.fp.read_field(cw,0,2))==0xB7F,"late actualCW change determines PI/store rounding, no oldCW substitution");}
 constructed=false;
}
void failure_prefixes(Pool& pool){constructed=true;
 constexpr std::array<std::pair<U,U>,7> stores{{{0x42044985,4},{0x42044997,8},{0x420449A9,8},{0x420449C2,8},{0x420448EB,8},{0x420448FE,8},{0x420447D8,8}}};
 for(auto [site,width]:stores)for(U prefix=0;prefix<width;++prefix){Case c(pool);std::optional<std::array<B,25>> before;std::map<U,std::uint8_t> memory_before;c.on_row=[&](U pc){if(pc==site){before=c.snapshot();memory_before=c.memory.cells;}};const Entry entry=configure(c,site);c.memory.failed_site=site;c.memory.prefix=prefix;rejected([&]{c.run(entry);},"checked numerical output prefix stops before pop/environment commit");check(before.has_value(),"store failure site is genuinely reached");c.unchanged(*before);const auto event=std::find_if(c.memory.events.rbegin(),c.memory.events.rend(),[&](const Event& e){return e.write&&e.site==site;});check(event!=c.memory.events.rend()&&event->count==width,"source uses exact four/eight-byte external output extent");for(U n=0;n<width;++n)check(c.memory.cells.at(event->address+n)==(n<prefix?event->value[n]:memory_before.at(event->address+n)),"numerical publication keeps exact completed bytes and old suffix");}
 for(auto [site,width]:std::array<std::pair<U,U>,4>{{{0x420447E6,2},{0x4204491F,4},{0x420448AA,4},{0x420448E0,2}}})for(U prefix=0;prefix<width;++prefix){Case c(pool);std::map<U,std::uint8_t> old;bool reached=false;c.on_row=[&](U pc){if(pc==site){old=c.memory.cells;reached=true;}};Entry entry=site==0x420447E6?Entry::Rewrite:Entry::Decompose;c.enter(entry,site==0x420448E0?0x8000000000000001ULL:1,0);c.memory.failed_site=site;c.memory.prefix=prefix;rejected([&]{c.run(entry);},"partial integer WORD/DWORD publication retains actual source prefix");check(reached,"integer publication site reached");const auto e=std::find_if(c.memory.events.rbegin(),c.memory.events.rend(),[&](const Event& x){return x.write&&x.site==site;});check(e!=c.memory.events.rend()&&e->count==width,"integer publication exact width");for(U n=0;n<width;++n)check(c.memory.cells.at(e->address+n)==(n<prefix?e->value[n]:old.at(e->address+n)),"integer store prefix survives failure");}
 for(U site:{0x420448EEu,0x42044901u})for(U prefix=0;prefix<4;++prefix){Case c(pool);std::optional<std::array<B,25>> before;std::map<U,std::uint8_t> old;c.on_row=[&](U pc){if(pc==site){before=c.snapshot();old=c.memory.cells;}};c.enter(Entry::Decompose,site==0x420448EE?1:0x3FF0000000000000ULL);c.memory.failed_site=site;c.memory.prefix=prefix;rejected([&]{c.run(Entry::Decompose);},"partial actual CALL return-word publication never enters child");check(before.has_value(),"actual CALL site reached");c.unchanged(*before);const auto e=std::find_if(c.memory.events.rbegin(),c.memory.events.rend(),[&](const Event& x){return x.write&&x.site==site;});check(e!=c.memory.events.rend()&&e->count==4,"CALL writes exact return DWORD");for(U n=0;n<4;++n)check(c.memory.cells.at(e->address+n)==(n<prefix?e->value[n]:old.at(e->address+n)),"CALL return-word prefix and untouched suffix");}
 for(auto [site,entry]:std::array<std::pair<U,Entry>,5>{{{0x42044974,Entry::Raise},{0x42044857,Entry::Decompose},{0x420447C9,Entry::Rewrite},{0x420447CC,Entry::Rewrite},{0x420447EA,Entry::Rewrite}}}){Case c(pool);c.enter(entry,entry==Entry::Raise?1:0x3FF0000000000000ULL,0);std::optional<std::array<B,25>> before;c.on_row=[&](U pc){if(pc==site)before=c.snapshot();};c.memory.short_site=site;rejected([&]{c.run(entry);},"short current formal or late local capture stops at exact read");check(before.has_value(),"short capture site reached");c.unchanged(*before);}
 for(auto [site,entry]:std::array<std::pair<U,Entry>,3>{{{0x420449C7,Entry::Raise},{0x42044923,Entry::Decompose},{0x420447EE,Entry::Rewrite}}}){Case c(pool);c.enter(entry,entry==Entry::Raise?0:0x3FF0000000000000ULL,0);c.memory.short_site=site;rejected([&]{c.run(entry);},"short physical RET DWORD cannot invent normal completion");check(c.cpu.reg(R::Esp).read()==c.call.entry_esp,"failed RET leaves the actual current return word unconsumed");}
 {Case c(pool);c.enter(Entry::Raise,1);bool mutated=false;c.numeric.observe=[&](const I& i,const auto&){if(i.opcode==Op::Fistp32){c.flags.apply({1,0,0});mutated=true;}};rejected([&]{c.run(Entry::Raise);},"stale instruction snapshot rejects before prepared integer publication");check(mutated&&c.memory.peek(c.q-12)==0xA5A5A5A5,"reentrant condition generation cannot publish FISTP result");check(c.top()==7,"stale FISTP preserves prior successful load rather than retroactive rollback");}
 constructed=false;
}
void env(E& e,const I& i){for(auto [field,value,width]:{std::tuple{F::X87Opcode,U(*i.origin.x87_opcode),2u},std::tuple{F::X87InstructionPointer,*i.origin.virtual_instruction,4u},std::tuple{F::X87InstructionSelector,U(*i.origin.code_selector),2u},std::tuple{F::X87DataPointer,*i.origin.memory_token,4u},std::tuple{F::X87DataSelector,U(*i.origin.data_selector),2u}})e.writes[e.write_count++]={{field,0},0,integer(value,width)};}
void pending_and_constructed(Pool& pool){constructed=true;
 for(U flags:{1u,8u}){Case c(pool);c.set(cw,0x37E);c.set(sw,0x8081);const U before=c.numeric.instructions();c.enter(Entry::Raise,flags);rejected([&]{c.run(Entry::Raise);},"prior pending delivers at actual load/WAIT and has no RET continuation");check(c.numeric.instructions()==before,"prior pending source path executes no numeric hardware");check(c.numeric.effects.back().completion==fc::CandidateNativeFpCompletion::ExceptionDelivered,"pending envelope retained explicitly");check(c.top()==0&&number(c.fp.read_field(tw,0,2))==0xFFFF,"pending prefix creates no new stack effect");}
 {Case c(pool);c.set(cw,0x37E);fc::RuntimeMathErrorWaitNativeOrigins supplied{};for(U n=0;n<7;++n){supplied.instructions[n].virtual_instruction=0x79000000+n*0x100;supplied.instructions[n].code_selector=std::uint16_t{0x3B};}c.waits=supplied;
  c.numeric.constructed_effect=[&](const I& i,const fc::CandidateNativeFpReadView& before)->std::optional<E>{if(i.opcode!=Op::Fld80&&i.opcode!=Op::Fistp32)return{};E e{};e.completion=fc::CandidateNativeFpCompletion::Advanced;const U oldstatus=U(number(before.read_field(sw,0,2))),top=(oldstatus>>11)&7;e.detected_x87_causes=std::uint16_t(i.opcode==Op::Fistp32?1:0);e.pending_x87_causes_after=std::uint16_t(i.opcode==Op::Fistp32?1:0);env(e,i);
   if(i.opcode==Op::Fld80){const U pushed=(top+7)&7,tags=U(number(before.read_field(tw,0,2)));e.writes[e.write_count++]={sw,0,integer(pushed<<11,2)};e.writes[e.write_count++]={tw,0,integer(tags&~(3u<<(pushed*2)),2)};e.writes[e.write_count++]={{F::X87PhysicalRegister,std::uint8_t(pushed)},0,i.captured_operand};}
   else{e.writes[e.write_count++]={sw,0,integer((top<<11)|0x8081,2)};e.writeback=fc::CandidateNativeFpWriteback::Suppressed;e.result_destination=fc::CandidateNativeFpResultDestination::MemoryOperand;}return e;};
  const U before=c.numeric.instructions();c.enter(Entry::Raise,1);rejected([&]{c.run(Entry::Raise);},"constructed newly unmasked invalid reaches distinct later actual WAIT");check(c.numeric.instructions()==before,"all unmasked effects are constructed, no native instruction");check(c.numeric.requests.size()==3&&c.numeric.requests.back().origin.evidence_instruction==0x42044988,"actual load, conversion and WAIT are separate source instructions");const auto& delivery=c.numeric.effects.back().delivery;check(delivery&&delivery->delivery_origin.virtual_instruction==0x79000000u,"WAIT uses genuine optional supplied address rather than evidence VA");check(c.memory.peek(c.q-12)==0xA5A5A5A5&&c.top()==7,"suppressed integer store leaves local unchanged and does not pop detecting operand");}
 {Case c(pool);c.set(cw,0x37E);const U before=c.numeric.instructions();c.enter(Entry::Raise,1);rejected([&]{c.run(Entry::Raise);},"direct source request with unmasked nonpending controls rejects native admission");check(c.numeric.instructions()==before&&c.numeric.requests.size()==1&&c.numeric.requests.front().opcode==Op::Fld80,"unmasked nonpending source prefix executes no native kernel");}
 {Case c(pool,0,true);c.set(cw,0x17F);c.enter(Entry::Raise,0);c.run(Entry::Raise);c.normal();check(c.numeric.requests.empty(),"unused reserved precision transport does not execute or acquire FP");check(number(c.fp.read_field(cw,0,2))==0x17F,"reservedPC01 only survives as unconsumed source-state transport");}
 constructed=false;
}
constexpr std::array<U,135> selected_rows{
 0x420447C2u,0x420447C4u,0x420447C5u,0x420447C7u,0x420447C8u,0x420447C9u,0x420447CCu,0x420447D0u,
 0x420447D3u,0x420447D8u,0x420447DBu,0x420447E1u,0x420447E4u,0x420447E6u,0x420447EAu,0x420447EDu,
 0x420447EEu,0x42044852u,0x42044854u,0x42044855u,0x42044857u,0x4204485Au,0x4204485Cu,0x4204485Eu,
 0x42044860u,0x42044861u,0x42044864u,0x42044866u,0x42044868u,0x4204486Au,0x4204486Fu,0x42044870u,
 0x42044874u,0x42044877u,0x4204487Cu,0x4204487Eu,0x42044881u,0x42044884u,0x4204488Au,0x4204488Cu,
 0x4204488Eu,0x42044890u,0x42044892u,0x42044897u,0x42044899u,0x4204489Au,0x4204489Cu,0x4204489Fu,
 0x420448A1u,0x420448A2u,0x420448A6u,0x420448A8u,0x420448AAu,0x420448ADu,0x420448AFu,0x420448B1u,
 0x420448B4u,0x420448B7u,0x420448B9u,0x420448BAu,0x420448BEu,0x420448C0u,0x420448C4u,0x420448C7u,
 0x420448CCu,0x420448CFu,0x420448D1u,0x420448D4u,0x420448D8u,0x420448D9u,0x420448DBu,0x420448E0u,
 0x420448E4u,0x420448E7u,0x420448E9u,0x420448EAu,0x420448EBu,0x420448EEu,0x420448F3u,0x420448F6u,
 0x420448F8u,0x420448FAu,0x420448FBu,0x420448FDu,0x420448FEu,0x42044901u,0x42044906u,0x42044909u,
 0x4204490Cu,0x4204490Fu,0x42044915u,0x4204491Bu,0x4204491Cu,0x4204491Fu,0x42044921u,0x42044922u,
 0x42044923u,0x4204496Fu,0x42044971u,0x42044972u,0x42044974u,0x42044977u,0x4204497Au,0x4204497Du,
 0x4204497Fu,0x42044985u,0x42044988u,0x42044989u,0x4204498Cu,0x4204498Eu,0x4204498Fu,0x42044991u,
 0x42044997u,0x4204499Au,0x4204499Bu,0x4204499Cu,0x4204499Eu,0x420449A1u,0x420449A3u,0x420449A9u,
 0x420449ACu,0x420449ADu,0x420449B0u,0x420449B2u,0x420449B4u,0x420449B6u,0x420449B8u,0x420449BAu,
 0x420449BBu,0x420449BEu,0x420449C0u,0x420449C2u,0x420449C5u,0x420449C6u,0x420449C7u,
};
void coverage_and_counts(const Pool& pool){const std::set<U> expected(selected_rows.begin(),selected_rows.end());check(ordinary_rows==expected,"ordinary successful entries cover exactly all135 independently selected addresses");check(std::includes(expected.begin(),expected.end(),constructed_rows.begin(),constructed_rows.end()),"constructed prefixes introduce no unselected source row");std::ofstream ordinary("runtime-math-error-helpers-ordinary-coverage.txt"),special("runtime-math-error-helpers-constructed-coverage.txt");for(U pc:ordinary_rows)ordinary<<std::hex<<pc<<'\n';for(U pc:constructed_rows)special<<std::hex<<pc<<'\n';std::ofstream out("runtime-math-error-helpers-numeric-profile.json");out<<"{\n  \"assertions\":"<<checks<<",\n  \"ordinary_source_rows\":"<<ordinary_rows.size()<<",\n  \"constructed_row_union_subset_of_ordinary\":"<<constructed_rows.size()<<",\n  \"constructed_only_rows\":0,\n  \"constructed_instruction_effects\":"<<constructed_effect_count<<",\n  \"fmod_native_requests\":"<<pool.fmod.instructions<<",\n  \"pow_native_requests\":"<<pool.pow.instructions<<",\n  \"report_native_requests\":"<<pool.report.instructions<<",\n  \"pow_constructor_admissions\":"<<pool.pow.profile.admission_instructions<<",\n  \"report_constructor_admissions\":"<<pool.report.profile.admission_instructions<<",\n  \"vendor\":\""<<pool.report.profile.vendor.data()<<"\",\n  \"signature\":"<<pool.report.profile.signature<<",\n  \"hypervisor_vendor\":\""<<pool.report.profile.hypervisor_vendor.data()<<"\",\n  \"hardware_mxcsr_mask\":"<<pool.report.profile.hardware_mxcsr_mask<<",\n  \"scope\":\"Three recovered individual CRT helper entries with composed approved single-instruction backends; no whole-helper numeric oracle, original module or unmasked/reservedPC01 numeric execution.\"\n}\n";}
} // namespace math_error_test

int main(){using namespace math_error_test;try{Pool pool;check(pool.pow.profile.admission_host_restored&&pool.pow.profile.admission_instructions==40,"pre-existing pow fixture admissions remain separately counted");check(pool.report.profile.admission_instructions==0,"report fixture has zero numeric admissions");stage="status";status_cases(pool);stage="exponent rewrite";rewrite_cases(pool);stage="decompose";decompose_cases(pool);stage="metadata/current";metadata_and_current(pool);stage="failure prefixes";failure_prefixes(pool);stage="pending/constructed";pending_and_constructed(pool);stage="exact coverage";coverage_and_counts(pool);std::cout<<"runtime math error helpers: "<<checks<<" checks passed; "<<ordinary_rows.size()<<" ordinary source rows; constructed subset "<<constructed_rows.size()<<" adds0; "<<(pool.fmod.instructions+pool.pow.instructions+pool.report.instructions)<<" native requests plus "<<pool.pow.profile.admission_instructions<<" pow admissions\n";return 0;}catch(const std::exception& e){std::cerr<<"math error helpers "<<stage<<" after "<<checks<<": "<<e.what()<<'\n';return 1;}}
