#pragma push_macro("main")
#undef main
#define main existing_runtime_math_fixture_main
#include "runtime_math_tests.cpp"
#undef main
#pragma pop_macro("main")
#include "fc/runtime_math_helpers.hpp"
#include "native_fmod_x87_fixture.hpp"

namespace math_helpers_fixture {
using E=CandidateNativeFpInstructionEffects;
using Request=CandidateNativeFpInstruction;
using View=CandidateNativeFpReadView;
constexpr std::array<U,4> round_sites{0x4205153A,0x4205153D,0x4205153F,0x42051542};
constexpr std::array<U,4> round_fops{0x545,0x1FC,0x55D,0x545};
struct Memory final:CandidateStorageEffects {
 Storage backing;std::optional<std::pair<U,U>> short_read;std::optional<U> fail_write;U prefix{};
 Memory(){backing.short_va=0xFFFFFFFFu;}
 std::span<std::uint8_t> bind_bytes(U a,U n)override{return backing.bind_bytes(a,n);}
 std::span<const std::uint8_t> read_bytes(U a,U n)override{const auto b=backing.read_bytes(a,n);return short_read==std::pair<U,U>{a,n}?b.first(n-1):b;}
 void write_bytes(U a,std::span<const std::uint8_t> b)override{
  if(fail_write==a&&b.size()==8){if(prefix)backing.write_bytes(a,b.first(prefix));throw UnsupportedCandidateNativeAbiPath("authored partial helper store");}
  backing.write_bytes(a,b);
 }
 U allocate_41da7b7c(U n)override{return backing.allocate_41da7b7c(n);}
 void copy_4200c9a0(U a,U b,U n)override{backing.copy_4200c9a0(a,b,n);}
 void dispose_41da7be5(U a,U n)override{backing.dispose_41da7be5(a,n);}
 void dispose_aligned_41da7bf3(U a,U b,U n)override{backing.dispose_aligned_41da7bf3(a,b,n);}
};
struct Report final:CandidateNativeMathReporterEffects {
 void report_420454d7(const CandidateNativeMathReporterContext&)override{throw UnsupportedCandidateNativeAbiPath("helper must not report");}
 void report_42027064(const CandidateNativeMathReporterContext&)override{throw UnsupportedCandidateNativeAbiPath("helper must not report");}
};
struct Numeric final:CandidateNativeFpInstructionBackend {
 NativeFmodX87Fixture transfer;RuntimeMathFixtureFp rounding;std::vector<Request> requests;
 std::function<void(const Request&,const View&)> observe;
 E prepare_instruction(const Request& i,const View& before)override{
  requests.push_back(i);if(observe)observe(i,before);
  if(i.opcode!=O::Frndint)return transfer.prepare_instruction(i,before);
  auto e=rounding.prepare_instruction(i,before);
  // The existing test-only FRNDINT arm supplies exactly one native instruction.
  // Project its code environment from the separately authored execution map;
  // register FRNDINT retains the preceding memory data pointer/selector.
  if(e.completion!=CandidateNativeFpCompletion::Advanced)return e;
  e.unbound_environment_count=0;
  auto origin=[&](F f,std::optional<U> value,U size){if(value)e.writes[e.write_count++]={{f,0},0,integer(*value,size)};else e.unbound_environment_fields[e.unbound_environment_count++]={f,0};};
  origin(F::X87InstructionPointer,i.origin.virtual_instruction,4);
  origin(F::X87InstructionSelector,i.origin.code_selector,2);
  origin(F::X87Opcode,i.origin.x87_opcode,2);return e;
 }
};
struct Case {
 Memory memory;AbiInputs abi;FpInputs inputs;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState flags;
 Numeric numeric;Report reporter;RuntimeMathRoundNativeOrigins origins;Trace trace;U q;CandidateNativeCallBoundary call{};
 explicit Case(U top=0x100000,bool ecx=true):cpu(memory,{0xE0000,0x120000,"authored ordinary math helper frame"},abi,53),fp(inputs,53),flags(53),trace(memory.backing),q(top){
  for(U n=0;n<8;++n)if(ecx||R(n)!=R::Ecx)cpu.define_register(R(n),0xA0B00000u+n);
  cpu.define_register(R::Esp,q);cpu.define_register(R::Ebp,0x101000);
  set(cw,0x37F,2);set(sw,0,2);set(tags,0xFFFF,2);set(mx,0x1F80,4);flags.apply({0x8D5,0x895,0});
  for(U n=0;n<4;++n){auto& o=origins.instructions[n];o.evidence_instruction=0xBAD00000u;o.memory_token=0xBAD00004u;o.virtual_instruction=0x75000000u+n*0x100;o.code_selector=std::uint16_t{0x33};o.data_selector=std::uint16_t{0x2B};o.x87_opcode=std::uint16_t(round_fops[n]);}
 }
 void set(K key,W value,U width){const auto b=integer(value,width);fp.write_field(key,0,span(b));}
 void enter(W value){memory.backing.put(q,value,8);cpu.define_register(R::Esp,q);call=cpu.begin_call(0x76001000,5);memory.backing.events.clear();}
 void classify(W value,bool traced=false){enter(value);if(traced)evaluate_runtime_math_source_traced(RuntimeMathSourceEntry::Classifier,call,cpu,fp,flags,numeric,reporter,trace);else classify_runtime_math_420447ef_ordinary(call,cpu,fp,flags,numeric,reporter);}
 void round(W value){enter(value);round_runtime_math_42051533_ordinary(call,cpu,fp,flags,numeric,reporter,origins);}
 void normal(){check(cpu.reg(R::Esp).read()==q&&cpu.reg(R::Ebp).read()==0x101000,"helper consumes its actual return word, restores EBP and leaves binary64 argument cleanup to caller");}
 U top(){return (U(number(fp.read_field(sw,0,2)))>>11)&7;}
 B st0(){return fp.read_field({F::X87PhysicalRegister,std::uint8_t(top())},0,10);}
};
bool equal(const B& a,const B& b){return a.size==b.size&&std::equal(a.bytes.begin(),a.bytes.begin()+a.size,b.bytes.begin());}
std::array<int,6> condition_state(CandidateNativeConditionState& flags){std::array<int,6> out{};constexpr std::array<U,6> bits{1,4,0x10,0x40,0x80,0x800};for(U n=0;n<bits.size();++n){try{out[n]=flags.read(bits[n])?1:0;}catch(const UnsupportedCandidateNativeAbiPath&){out[n]=-1;}}return out;}
void classifier_cases(){
 constexpr std::array<std::pair<W,U>,14> rows{{{0,0},{0x8000000000000000ull,0},{1,0},{0x000FFFFFFFFFFFFFull,0},{0x3FF0000000000000ull,0},{0xBFF0000000000000ull,0},{0x7FF0000000000000ull,1},{0xFFF0000000000000ull,2},{0x7FF8000000000000ull,3},{0xFFF8000000000001ull,3},{0x7FF0000000000001ull,4},{0xFFF0000000000001ull,4},{0x7FF0000100000000ull,4},{0x7FF8000100000000ull,3}}};
 std::set<U> reached;
 for(auto [bits,code]:rows){Case ordinary,diagnostic;ordinary.classify(bits);diagnostic.classify(bits,true);ordinary.normal();diagnostic.normal();
  check(ordinary.cpu.reg(R::Eax).read()==code,"ordinary classifier matches independent finite/infinity/quiet/signaling literals");
  for(R r:{R::Eax,R::Ecx,R::Edx,R::Ebx,R::Esi,R::Edi})check(ordinary.cpu.reg(r).read()==diagnostic.cpu.reg(r).read(),"ordinary classifier GP result equals the same diagnostic source entry");
  check(condition_state(ordinary.flags)==condition_state(diagnostic.flags),"ordinary classifier preserves exact defined and unavailable condition bits");
  check(ordinary.numeric.requests.empty()&&ordinary.inputs.entry_queries.empty()&&ordinary.abi.queries.empty(),"integer classifier never acquires numerical, FP or opaque-phase inputs");
  reached.insert(diagnostic.trace.rows.begin(),diagnostic.trace.rows.end());
 }
 check(reached.size()==41,"authored classifier cases exercise all41 selected source rows through the shared diagnostic entry");
 for(U residue=0;residue<16;++residue){Case c(0x100000+residue);c.classify(0x7FF0000000000000ull);c.normal();check(c.cpu.reg(R::Eax).read()==1,"classifier physical argument/frame work for every caller stack residue");}
 {Case c(0x100000,false);c.classify(0x7FF8000000000001ull);c.normal();check(c.cpu.reg(R::Eax).read()==3&&c.cpu.reg(R::Ecx).read_masked(0xFFFF)==0x7FF8,"classifier writes only its actual CX bits");rejected([&]{(void)c.cpu.reg(R::Ecx).read_masked(0xFFFF0000u);},"classifier does not invent preserved missing ECX high bits");}
 for(auto short_read:std::array<std::pair<U,U>,3>{{{0x100004,4},{0x100000,4},{0x100006,2}}}){Case c;c.memory.short_read=short_read;rejected([&]{c.classify(0x3FF0000000000000ull);},"checked storage rejects a truncated integer classifier operand");check(c.cpu.reg(R::Ebp).read()==c.q-8&&c.cpu.reg(R::Esp).read()==c.q-8&&c.numeric.requests.empty(),"short operand retains the actual classifier prologue without a return or FP query");}
}
void round_cases(){
 struct Row{W input;std::array<W,4> result;};
 constexpr W p1=0x3FF0000000000000ull,p2=0x4000000000000000ull,p3=0x4008000000000000ull,n1=0xBFF0000000000000ull,n2=0xC000000000000000ull,n3=0xC008000000000000ull,nz=0x8000000000000000ull;
 constexpr Row rows[]{{0x3FF4000000000000ull,{p1,p1,p2,p1}},{0xBFF4000000000000ull,{n1,n2,n1,n1}},{0x3FF8000000000000ull,{p2,p1,p2,p1}},{0xBFF8000000000000ull,{n2,n2,n1,n1}},{0x4004000000000000ull,{p2,p2,p3,p2}},{0xC004000000000000ull,{n2,n3,n2,n2}},{0x3FD0000000000000ull,{0,0,p1,0}},{0xBFD0000000000000ull,{nz,n1,nz,nz}},{0,{0,0,0,0}},{nz,{nz,nz,nz,nz}},{0x4330000000000000ull,{0x4330000000000000ull,0x4330000000000000ull,0x4330000000000000ull,0x4330000000000000ull}}};
 for(U pc:{0u,2u,3u})for(U rc=0;rc<4;++rc)for(auto row:rows){Case c;const U control=0x7Fu|(pc<<8)|(rc<<10);c.set(cw,control,2);c.round(row.input);c.normal();
  check(equal(c.st0(),raw80(row.result[rc]))&&c.memory.backing.get(c.q-16,8)==row.result[rc]&&c.memory.backing.get(c.q,8)==row.input,"ordinary round uses current RC and actual binary64 local store/reload without rewriting its argument");
  check(number(c.fp.read_field(cw,0,2))==control&&c.flags.read(0x8D5)==0x895,"round preserves x87 control and all incoming integer conditions");
  check(c.numeric.requests.size()==4&&c.numeric.rounding.instructions==std::vector<U>{0x4205153D},"round reaches four actual FP instructions and one native FRNDINT arm");
  for(U n=0;n<4;++n){const auto& i=c.numeric.requests[n];const auto& o=c.origins.instructions[n];check(i.origin.evidence_instruction==round_sites[n]&&i.origin.virtual_instruction==o.virtual_instruction&&i.origin.x87_opcode==round_fops[n]&&i.origin.code_selector==o.code_selector,"all four numerical requests retain independent genuine execution origins");check(i.origin.memory_token==(n==0?std::optional<U>{c.q}:n==1?std::nullopt:std::optional<U>{c.q-16}),"round replaces dummy origin tokens with only the actual current memory operand");}
  check(number(c.fp.read_field({F::X87InstructionPointer,0},0,4))==0x75000300u&&number(c.fp.read_field({F::X87Opcode,0},0,2))==0x545&&number(c.fp.read_field({F::X87DataPointer,0},0,4))==c.q-16,"returned x87 environment belongs to final local reload");
 }
 for(U residue=0;residue<16;++residue)for(U top=0;top<8;++top){Case c(0x100000+residue);c.set(sw,top<<11,2);c.round(0x3FF4000000000000ull);c.normal();check(c.top()==((top+7)&7)&&equal(c.st0(),raw80(p1)),"round retains one actual ST0 result for every TOP and unaligned caller residue");}
 {Case c;c.origins.instructions[3]={};c.round(0x3FF4000000000000ull);c.normal();check(equal(c.st0(),raw80(p1))&&number(c.fp.read_field({F::X87DataPointer,0},0,4))==c.q-16,"missing execution mapping retains numeric result and known current memory token");for(F f:{F::X87InstructionPointer,F::X87InstructionSelector,F::X87Opcode,F::X87DataSelector})rejected([&]{(void)c.fp.read_field({f,0},0,f==F::X87InstructionPointer?4:2);},"absent mapping becomes unbound without evidence-VA or stale-metadata fallback");}
 {Case c(0x100000,false);rejected([&]{c.round(0x3FF4000000000000ull);},"actual PUSH ECX requires its unavailable upper bits");check(c.numeric.requests.empty()&&c.cpu.reg(R::Esp).read()==c.q-8,"unavailable pushed ECX stops before either local push or numeric acquisition");}
 for(auto missing:std::array<std::pair<U,U>,2>{{{0x100000,8},{0x0FFFF0,8}}}){Case c;c.memory.short_read=missing;rejected([&]{c.round(0x3FF4000000000000ull);},"short formal or late stored-local reload rejects at actual read");check(c.numeric.requests.size()==(missing.first==c.q?0u:3u),"short read retains exactly the reached numeric prefix");}
 for(U prefix=0;prefix<8;++prefix){Case c;std::vector<std::pair<K,B>> snapshot;c.memory.fail_write=c.q-16;c.memory.prefix=prefix;
  c.numeric.observe=[&](const Request& i,const View& v){if(i.opcode!=O::Fstp64)return;for(K k:std::array<K,9>{{cw,sw,tags,{F::X87PhysicalRegister,7},{F::X87InstructionPointer,0},{F::X87InstructionSelector,0},{F::X87Opcode,0},{F::X87DataPointer,0},{F::X87DataSelector,0}}})snapshot.emplace_back(k,v.read_field(k,0,k.field==F::X87PhysicalRegister?10:k.field==F::X87InstructionPointer||k.field==F::X87DataPointer?4:2));};
  rejected([&]{c.round(0x3FF4000000000000ull);},"partial local FSTP64 failure precedes prepared FP commit");const auto expected=integer(p1,8),old=integer(0xA0B00006A0B00006ull,8);const auto actual=c.memory.backing.raw(c.q-16,8);
  for(U n=0;n<8;++n)check(actual[n]==(n<prefix?expected.bytes[n]:old.bytes[n]),"failed local publication retains exactly its committed byte prefix");
  for(const auto& [key,before]:snapshot)check(equal(c.fp.read_field(key,0,before.size),before),"failed store preserves pre-pop payload/tags/control/instruction/data environment");
  check(c.numeric.requests.size()==3&&c.cpu.reg(R::Esp).read()==c.q-16&&c.cpu.reg(R::Ebp).read()==c.q-8,"failed store cannot execute reload, leave or physical RET");
 }
}
}
int main(){try{math_helpers_fixture::classifier_cases();math_helpers_fixture::round_cases();std::cout<<"Ordinary math helpers: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Math helpers after "<<checks<<": "<<e.what()<<'\n';return 1;}}
