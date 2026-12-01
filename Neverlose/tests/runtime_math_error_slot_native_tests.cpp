#include "fc/runtime_math_error_slot_native.hpp"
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

// Software-only caller contracts. Return packets below are authored machine
// captures at one unresolved call, not a getter/TLS/host-error algorithm.
namespace slot_test {
using namespace fc;
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using F=CandidateNativeFpField;using K=CandidateNativeFpFieldKey;using B=CandidateNativeFpBytes;
using Phase=CandidateNativeCallPhase;using Call=CandidateNativeCallBoundary;
constexpr U All=0x8D5,Logical=0x8C5,OldBp=0x11223344;
constexpr K cw{F::X87ControlWord,0};
std::size_t checks{},cases{};const char* stage="initialization";
bool constructed=false;std::set<U> positive_rows,constructed_rows;
std::function<void(U,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&)> observer;
void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool threw=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){threw=true;}check(threw,why);}
B bits(W value,U count=4){B bytes{};bytes.size=std::uint8_t(count);for(U n=0;n<count;++n)bytes.bytes[n]=n<8?std::uint8_t(value>>(8*n)):std::uint8_t{0};return bytes;}
U number(std::span<const std::uint8_t> bytes){U value=0;for(U n=0;n<bytes.size()&&n<4;++n)value|=U(bytes[n])<<(8*n);return value;}
U number(const B& bytes){return number({bytes.bytes.data(),bytes.size});}
bool same(const B& a,const B& b){return a.size==b.size&&std::equal(a.bytes.begin(),a.bytes.begin()+a.size,b.bytes.begin());}
using Field=std::pair<U,U>;
Field field(K key){return{U(key.field),key.index};}
const std::array<K,25>& fields(){static const auto result=[] {std::array<K,25> out{};U n=0;for(F f:{F::X87ControlWord,F::X87StatusWord,F::X87TagWord})out[n++]={f,0};for(U p=0;p<8;++p)out[n++]={F::X87PhysicalRegister,std::uint8_t(p)};for(U p=0;p<8;++p)out[n++]={F::XmmRegister,std::uint8_t(p)};out[n++]={F::Mxcsr,0};for(F f:{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector,F::X87DataPointer,F::X87DataSelector})out[n++]={f,0};return out;}();return result;}
U width(K key){return key.field==F::X87PhysicalRegister?10u:key.field==F::XmmRegister?16u:key.field==F::Mxcsr||key.field==F::X87InstructionPointer||key.field==F::X87DataPointer?4u:2u;}
struct Event {U site,address,count;bool write;std::vector<std::uint8_t> bytes;};
struct Memory final:CandidateStorageEffects {
 std::map<U,std::uint8_t> cells;std::vector<Event> events;std::vector<std::uint8_t> scratch;U site{};std::optional<U> fail_site;U prefix{};
 std::span<std::uint8_t> bind_bytes(U,U)override{throw UnsupportedCandidateNativeAbiPath("no mutable storage binding");}
 std::span<const std::uint8_t> read_bytes(U at,U count)override{scratch.clear();for(U n=0;n<count;++n){const auto it=cells.find(at+n);if(it==cells.end())throw UnsupportedCandidateNativeAbiPath("missing authored source byte");scratch.push_back(it->second);}events.push_back({site,at,count,false,scratch});return{scratch.data(),scratch.size()};}
 void write_bytes(U at,std::span<const std::uint8_t> bytes)override{events.push_back({site,at,U(bytes.size()),true,{bytes.begin(),bytes.end()}});for(U n=0;n<bytes.size();++n){if(fail_site==site&&n==prefix)throw UnsupportedCandidateNativeAbiPath("authored checked DWORD prefix failure");cells[at+n]=bytes[n];}}
 void put(U at,U value,U count=4){const auto bytes=bits(value,count);for(U n=0;n<count;++n)cells[at+n]=bytes.bytes[n];}
 U peek(U at,U count=4)const{U value=0;for(U n=0;n<count;++n)value|=U(cells.at(at+n))<<(8*n);return value;}
 U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("no allocation helper");}
 void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no copy helper");}
 void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal helper");}
 void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no aligned disposal helper");}
};
struct Packet {
 W invocation{};std::array<std::optional<U>,8> gp{};std::map<U,std::uint8_t> stack;std::map<Field,B> fp;
 U fs0=0x71550001;
};
struct Inputs final:CandidateNativeAbiInputs,CandidateNativeFpInputs {
 std::map<W,Packet> packets;std::map<Field,B> entry_fp;std::vector<std::pair<Phase,R>> gp_reads;std::vector<std::array<W,3>> stack_reads;std::vector<std::array<W,5>> fp_reads;
 std::vector<std::uint8_t> scratch;std::function<void(Phase,R)> on_gp;
 Packet& packet(Phase phase){const auto it=packets.find(phase.ordinal);if(it==packets.end()||it->second.invocation!=phase.invocation)throw UnsupportedCandidateNativeAbiPath("missing exact captured return phase");return it->second;}
 U register_after_call(Phase phase,R reg)override{gp_reads.emplace_back(phase,reg);if(on_gp)on_gp(phase,reg);const auto& value=packet(phase).gp[U(reg)];if(!value)throw UnsupportedCandidateNativeAbiPath("unavailable actual returned GP");return *value;}
 std::span<const std::uint8_t> stack_bytes_after_call(Phase phase,U at,U count)override{stack_reads.push_back({phase.ordinal,at,count});scratch.clear();for(U n=0;n<count;++n){const auto it=packet(phase).stack.find(at+n);if(it==packet(phase).stack.end())throw UnsupportedCandidateNativeAbiPath("missing exact returned stack byte");scratch.push_back(it->second);}return{scratch.data(),scratch.size()};}
 U exception_chain_head_at_entry()override{throw UnsupportedCandidateNativeAbiPath("entry FS0 unconsumed");}
 U exception_chain_head_after_call(Phase phase)override{return packet(phase).fs0;}
 std::span<const std::uint8_t> read_fp(const std::map<Field,B>& values,K key,U offset,U count){const auto it=values.find(field(key));if(it==values.end()||offset+count>it->second.size)throw UnsupportedCandidateNativeAbiPath("unavailable authored FP capture");return{it->second.bytes.data()+offset,count};}
 std::span<const std::uint8_t> bytes_at_entry(K key,U offset,U count)override{fp_reads.push_back({0,U(key.field),key.index,offset,count});return read_fp(entry_fp,key,offset,count);}
 std::span<const std::uint8_t> bytes_after_call(Phase phase,K key,U offset,U count)override{fp_reads.push_back({phase.ordinal,U(key.field),key.index,offset,count});return read_fp(packet(phase).fp,key,offset,count);}
};
enum class Entry {Resolver,Setter};
struct Case;
struct Bindings final:RuntimeMathErrorSlotNativeUnresolvedCallBindings {
 Case& owner;std::vector<Call> calls;
 explicit Bindings(Case& owner):owner(owner){}
 void unresolved_call_4203dc15(const CandidateNativeMathReporterContext&)override;
};
struct Case {
 Memory memory;Inputs inputs;W identity;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState conditions;Bindings bindings;
 Entry entry;U q;Call call{};Packet authored;U supplied_flags=0x895;bool inspect_entry=false,throw_binding=false;std::function<void(Case&,const Call&)> before_capture;std::function<void(U)> on_row;U last_pc{};std::set<U> rows;std::optional<Phase> getter_phase;
 explicit Case(Entry entry,U returned_eax=0,U residue=0):identity(0x510000+ ++cases),cpu(memory,{0xE0000,0x120000,"authored error-slot stack"},inputs,identity),fp(inputs,identity),conditions(identity),bindings(*this),entry(entry),q(0x100000+residue){
  cpu.define_register(R::Esp,q);if(entry==Entry::Setter)cpu.define_register(R::Ebp,OldBp);
  for(U at=q-256;at<q+64;++at)memory.cells[at]=0xA5;
  memory.put(0x424ADF20,0xA5A5A5A5);memory.put(returned_eax+0x10u,0xA5A5A5A5);
  authored.invocation=identity;for(U n=0;n<8;++n)authored.gp[n]=0xB6000000+n;authored.gp[U(R::Eax)]=returned_eax;authored.gp[U(R::Esp)]=entry==Entry::Setter?q-12:q-4;
  for(K key:fields()){B bytes{};bytes.size=std::uint8_t(width(key));for(U n=0;n<bytes.size;++n)bytes.bytes[n]=std::uint8_t(0x20+U(key.field)+key.index+n);authored.fp[field(key)]=bytes;}
  authored.fp[field(cw)]=bits(0x77F,2);authored.fp[field({F::X87InstructionPointer,0})]=bits(0x78123456);authored.fp[field({F::X87Opcode,0})]=bits(0x5D9,2);
  conditions.apply({All,0x895,0});
 }
 void enter(U type=0){if(entry==Entry::Setter)memory.put(q,type);call=cpu.begin_call(0x66002500+U(entry)*0x10,5);memory.events.clear();}
 void run(bool traced=true);
 void normal(U expected_esp=0,U expected_bp=OldBp){check(cpu.reg(R::Esp).read()==(expected_esp?expected_esp:q),"actual plainRET closes only own word; caller formal remains");if(entry==Entry::Setter)check(cpu.reg(R::Ebp).read()==expected_bp,"actual current-stackPOP restores or aliases EBP");}
 void flags(U expected,bool af_unknown=false){check(conditions.read(af_unknown?Logical:All)==expected,"literal source return flags, not a typed status or callee flags");if(af_unknown)rejected([&]{(void)conditions.read(0x10);},"logicalTEST leavesAFunknown");}
 std::array<B,25> snapshot(){std::array<B,25> out{};for(U n=0;n<out.size();++n)out[n]=fp.read_field(fields()[n],0,width(fields()[n]));return out;}
 void unchanged(const std::array<B,25>& before){const auto after=snapshot();for(U n=0;n<after.size();++n)check(same(before[n],after[n]),"caller failed store keeps all25 actual returnedFP fields");}
};
void Bindings::unresolved_call_4203dc15(const CandidateNativeMathReporterContext& context){
 auto& c=owner;const Call actual=context.native.call;calls.push_back(actual);c.getter_phase=actual.phase;
 check(actual.instruction==0x42026FB4&&actual.return_eip==0x42026FB9&&actual.entry_esp==actual.pre_call_esp-4,"one exact unresolved call boundary, no invented ABI/result callback");
 check(number(context.native.storage.read_bytes(actual.entry_esp,4))==0x42026FB9,"actual5byteCALL return DWORD is physically published before joint");
 check(context.entry_gp.read_register(R::Esp)==actual.entry_esp,"joint immutable entryGP is actual native entryESP");
 if(c.inspect_entry){check(number(context.entry_fp.read_field(cw,0,2))==0x37F,"joint entryFP view uses actual provided capture");}
 if(c.throw_binding){c.memory.put(0x400000,0xCAFEBABE);throw UnsupportedCandidateNativeAbiPath("authored unresolved primitive failure");}
 if(c.before_capture)c.before_capture(c,actual);
 Packet capture=c.authored;capture.stack=c.memory.cells;c.inputs.packets[actual.phase.ordinal]=capture;
 // This is supplied callback state, not a fake preserved-flags policy. The
 // existing joint invalidates conditions; the caller's TEST defines them.
 c.conditions.apply({All,c.supplied_flags,0});
}
void observe(U pc,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& conditions){(constructed?constructed_rows:positive_rows).insert(pc);if(observer)observer(pc,cpu,fp,conditions);}
} // namespace slot_test

namespace fc {
void resolve_error_slot_observed(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,const RuntimeMathErrorContextAllocationSourceNativeComponents&);
void resolve_error_slot_observed(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimeMathErrorSlotNativeUnresolvedCallBindings&);
void set_error_code_observed(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimeMathErrorSlotNativeUnresolvedCallBindings&);
}
#define FC_RUNTIME_MATH_ERROR_SLOT_TRACE(pc,cpu,fp,flags) (::slot_test::observe(pc,cpu,fp,flags))
#define resolve_runtime_math_error_slot_42026fb4_ordinary resolve_error_slot_observed
#define set_runtime_math_error_code_42027255_ordinary set_error_code_observed
#ifndef FC_ERROR_SLOT_OBSERVER_SOURCE
#define FC_ERROR_SLOT_OBSERVER_SOURCE "../src/runtime_math_error_slot_native.cpp"
#endif
#include FC_ERROR_SLOT_OBSERVER_SOURCE
#undef set_runtime_math_error_code_42027255_ordinary
#undef resolve_runtime_math_error_slot_42026fb4_ordinary
#undef FC_RUNTIME_MATH_ERROR_SLOT_TRACE

namespace slot_test {
void Case::run(bool traced){observer=[&](U pc,auto&,auto&,auto&){last_pc=memory.site=pc;rows.insert(pc);if(pc==0x42026FB9)rejected([&]{(void)conditions.read(All);},"completed opaque joint leaves flags unguessed before actualTEST");if(pc==0x42026FB4&&entry==Entry::Setter){const U ret=memory.peek(cpu.reg(R::Esp).read());check(ret==0x42027271||ret==0x4202727E,"parent's two actualCALLs enter the ordinary7-row child");}if(on_row)on_row(pc);};try{if(entry==Entry::Resolver){if(traced)fc::resolve_error_slot_observed(call,cpu,fp,conditions,bindings);else resolve_runtime_math_error_slot_42026fb4_ordinary(call,cpu,fp,conditions,bindings);}else{if(traced)fc::set_error_code_observed(call,cpu,fp,conditions,bindings);else set_runtime_math_error_code_42027255_ordinary(call,cpu,fp,conditions,bindings);}}catch(...){observer={};throw;}observer={};}
void captured_phase(Case& c){check(c.bindings.calls.size()==1&&c.getter_phase.has_value(),"one unresolved getter joint only, no whole algorithm implementation");const auto phase=*c.getter_phase;check(std::all_of(c.inputs.gp_reads.begin(),c.inputs.gp_reads.end(),[&](auto read){return read.first==phase;}),"all returnedGP queries are tied to exact actual joint phase");check(!c.inputs.stack_reads.empty()&&std::all_of(c.inputs.stack_reads.begin(),c.inputs.stack_reads.end(),[&](auto read){return read[0]==phase.ordinal;}),"actualRET/POP stack bytes come from supplied returned phase");}
struct ResolveAnchor {U captured,returned,flags;bool af_unknown;};
constexpr std::array<ResolveAnchor,6> resolve_anchors{{{0,0x424ADF20,0x44,true},{0x30000000,0x30000010,0,false},{0xFFFFFFF0,0,0x45,false},{0x7FFFFFF0,0x80000000,0x884,false},{0xFFFFFFFF,0xF,5,false},{0x10,0x20,0,false}}};
void literals(){
 for(bool traced:{false,true})for(const auto& a:resolve_anchors){Case c(Entry::Resolver,a.captured);c.enter();c.run(traced);c.normal();check(c.cpu.reg(R::Eax).read()==a.returned,"independent literal zero-fallback/nonzeroADD10 including wrap-tozero");c.flags(a.flags,a.af_unknown);captured_phase(c);check(c.inputs.fp_reads.empty(),"resolver has no ownFP acquisition");}
 struct Other{U type,result,flags;};constexpr std::array<Other,5> other{{{0,0xFFFFFFFD,0x80},{4,1,0},{5,2,0},{0xFFFFFFFF,0xFFFFFFFC,0x84},{0x80000002,0x7FFFFFFF,0x814}}};
 for(bool traced:{false,true})for(const auto& a:other){Case c(Entry::Setter);c.enter(a.type);c.run(traced);c.normal();check(c.cpu.reg(R::Eax).read()==a.result,"nonselected type returns literal threeSUB result");c.flags(a.flags);check(c.bindings.calls.empty()&&c.inputs.gp_reads.empty()&&c.inputs.stack_reads.empty()&&c.inputs.fp_reads.empty(),"other-type path requires no unresolved/FP/opaque returned capture");rejected([&]{(void)c.cpu.reg(R::Edi).read();},"MOV EDI,EDI does not invent or consume unavailable input");}
 for(bool traced:{false,true})for(U type:{1u,2u,3u})for(U value:{0u,0x30000000u}){Case c(Entry::Setter,value);c.enter(type);c.run(traced);c.normal();const U endpoint=value?0x30000010:0x424ADF20;check(c.cpu.reg(R::Eax).read()==endpoint&&c.memory.peek(endpoint)==(type==1?0x21u:0x22u),"type1/2/3 literal checked destination store through actual returned EAX");check(c.memory.peek(c.q)==type,"single incoming type formal remains caller-owned");c.flags(value?0u:0x44u,!value);captured_phase(c);if(traced)check(c.rows.contains(type==1?0x42027279:0x4202726C)&&!c.rows.contains(type==1?0x4202726C:0x42027279),"two discriminating real parent CALL sites");}
 for(U residue:{0u,7u,15u}){Case c(Entry::Setter,0,residue);c.enter(1);c.run();c.normal();check(c.memory.peek(c.q)==1&&c.memory.peek(0x424ADF20)==0x21,"unaligned representative real frames/formal/store");}
 {Case c(Entry::Setter,0xFFFFFFF0);c.enter(1);c.run();c.normal();check(c.cpu.reg(R::Eax).read()==0&&c.memory.peek(0)==0x21&&c.memory.peek(0x424ADF20)==0xA5A5A5A5,"nonzeroADD wrappingzero stores atactualzero, never reselects fallback");c.flags(0x45);}
}
void fp_and_joint(){
 {Case c(Entry::Setter,0);c.inspect_entry=true;c.inputs.entry_fp[field(cw)]=bits(0x37F,2);c.enter(1);c.run();c.normal();const auto after=c.snapshot();for(U n=0;n<after.size();++n)check(same(after[n],c.authored.fp.at(field(fields()[n]))),"all25 callerFP fields are supplied actual returned capture, not old entry or invented metadata");check(c.cpu.exception_chain_head()==c.authored.fs0,"actual captured returnedFS0 remains lazy/current");check(c.cpu.reg(R::Edi).read()==*c.authored.gp[U(R::Edi)],"callee-returned GP survives source which doesnot save it");check(std::all_of(c.inputs.fp_reads.begin(),c.inputs.fp_reads.end(),[&](auto read){return read[0]==0||read[0]==c.getter_phase->ordinal;}),"entry vsreturnedFP captures have distinct exact phase");}
 constructed=true;
 {Case c(Entry::Resolver);c.throw_binding=true;c.enter();rejected([&]{c.run();},"unresolved primitive throw stops source and poisons uncertain joint");check(c.memory.peek(0x400000)==0xCAFEBABE&&c.bindings.calls.size()==1,"actual backing mutation before throw is retained");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"CPU cannot continue after unresolved throw");rejected([&]{(void)c.fp.read_field(cw,0,2);},"FP cannot continue after unresolved throw");rejected([&]{(void)c.conditions.read(All);},"conditions cannot continue after unresolved throw");}
 {Case c(Entry::Resolver);c.authored.gp[U(R::Eax)].reset();c.enter();rejected([&]{c.run();},"missing actual returnedEAX cannot use oldentry or pointerfallback");check(c.bindings.calls.size()==1&&!c.rows.contains(0x42026FBD),"missing returnedregister stops atTEST beforefallback");}
 constructed=false;
}
void store_prefixes(){constructed=true;
 for(U type:{1u,2u})for(U prefix=0;prefix<4;++prefix){Case c(Entry::Setter,0x30000000);c.enter(type);const U site=type==1?0x4202727E:0x42027271;std::optional<std::array<B,25>> before;c.on_row=[&](U pc){if(pc==site)before=c.snapshot();};c.memory.fail_site=site;c.memory.prefix=prefix;rejected([&]{c.run();},"literal checked DWORD store keeps source prefix without later POP/RET");check(before.has_value()&&c.cpu.reg(R::Esp).read()==c.q-8&&c.cpu.reg(R::Eax).read()==0x30000010,"failed store retains actual childRET phase and pointer");c.unchanged(*before);c.flags(0);const U literal=type==1?0x21u:0x22u;for(U n=0;n<4;++n)check(c.memory.cells.at(0x30000010+n)==(n<prefix?std::uint8_t(literal>>(8*n)):0xA5),"full exact completed prefix and untouched old suffix");check(c.bindings.calls.size()==1&&!c.rows.contains(type==1?0x42027284:0x42027277),"store failure doesnotinvent epilogue or repeat unresolved call");}
 constructed=false;
}
void aliases(){constructed=true;
 {Case c(Entry::Setter);c.authored.gp[U(R::Eax)]=c.q-8-0x10;c.enter(1);c.run();c.normal(c.q,0x21);check(c.memory.peek(c.q-8)==0x21,"savedEBP alias is source write thenactualPOP, not stale phase stack fallback");}
 {Case c(Entry::Setter);c.authored.gp[U(R::Eax)]=c.q-0x10;c.enter(2);c.run();c.normal();check(c.memory.peek(c.q)==0x22&&c.cpu.reg(R::Eax).read()==c.q&&c.bindings.calls.size()==1,"incomingformal alias changes callerword after literaltype2 dispatch, without a type reload or cleanup");c.flags(4);}
 {Case c(Entry::Setter);c.authored.gp[U(R::Eax)]=c.q-0x10;c.enter(1);c.run();c.normal();check(c.memory.peek(c.q)==0x21&&c.cpu.reg(R::Eax).read()==c.q,"type-formal alias writes only aftertype selection, no speculative reload");}
 {Case c(Entry::Setter);c.authored.gp[U(R::Eax)]=c.q-4-0x10;c.enter(2);rejected([&]{c.run();},"return-word alias changes later realRET and cannot silentlycomplete");check(c.memory.peek(c.q-4)==0x22&&c.cpu.reg(R::Esp).read()==c.q-4,"RET rejection leaves changed physicalword/currentstack prefix");}
 {Case c(Entry::Setter,0x30000000);const U returned_stack=c.q-128;c.authored.gp[U(R::Esp)]=returned_stack;c.before_capture=[&](Case& state,const Call&){state.memory.put(returned_stack,0x4202727E);state.memory.put(returned_stack+4,0x55667788);state.memory.put(returned_stack+8,state.call.return_eip);};c.enter(1);c.run();c.normal(returned_stack+12,0x55667788);check(c.cpu.reg(R::Eax).read()==0x30000010,"real childRET/parentPOP/RET consume actual redirectedreturnedstack");}
 {Case c(Entry::Setter,0x30000000);const U alternate=0x400100;c.memory.put(alternate,0xA5A5A5A5);c.on_row=[&](U pc){if(pc==0x4202727E)c.cpu.define_register(R::Eax,alternate);};c.enter(1);c.run();c.normal();check(c.memory.peek(alternate)==0x21&&c.memory.peek(0x30000010)==0xA5A5A5A5&&c.cpu.reg(R::Eax).read()==alternate,"store captures current returnedEAX atitsownrow, not cachedresolver result");}
 constructed=false;
}
void captured_push(){constructed=true;
 Case c(Entry::Setter);const Call prime=c.cpu.begin_call(0x65001000,5);Packet prior=c.authored;prior.gp[U(R::Esp)]=c.q;prior.gp[U(R::Ebp)]=OldBp;c.memory.put(c.q,0);prior.stack=c.memory.cells;c.inputs.packets[prime.phase.ordinal]=prior;
 {CandidateNativeOpaqueFpCall setup(prime,c.cpu,c.fp,c.conditions);setup.complete();}
 bool changed=false;const U alternate=c.q-128;c.inputs.on_gp=[&](Phase phase,R reg){if(phase==prime.phase&&reg==R::Ebp){c.cpu.define_register(R::Esp,alternate);c.cpu.define_register(R::Ebp,0xDEADBEEF);changed=true;}};
 c.enter(0);c.run();c.normal();check(changed&&c.memory.peek(c.q-8)==OldBp&&c.memory.peek(alternate-4)==0xA5A5A5A5,"PUSH27257 snapshots SP+EBP descriptors before EBPprovider replaces currentESP/EBP");check(c.cpu.reg(R::Eax).read()==0xFFFFFFFD,"primed ownedstackcapture contains actual type0 formal");c.flags(0x80);check(c.bindings.calls.empty()&&std::count_if(c.inputs.gp_reads.begin(),c.inputs.gp_reads.end(),[&](auto read){return read.first==prime.phase&&read.second==R::Ebp;})==1,"one local source PUSH regression only, no getter implementation or ABI-matrix duplication");
 constructed=false;
}
constexpr std::array<U,25> selected{0x42026FB4,0x42026FB9,0x42026FBB,0x42026FBD,0x42026FC2,0x42026FC3,0x42026FC6,0x42027255,0x42027257,0x42027258,0x4202725A,0x4202725D,0x42027260,0x42027262,0x42027265,0x42027267,0x4202726A,0x4202726C,0x42027271,0x42027277,0x42027278,0x42027279,0x4202727E,0x42027284,0x42027285};
void coverage(){const std::set<U> expected(selected.begin(),selected.end());check(positive_rows==expected,"aliased observer source copy reaches exact25 accepted rows");check(std::includes(expected.begin(),expected.end(),constructed_rows.begin(),constructed_rows.end()),"constructed aliases/errors addno source rows");std::ofstream ordinary("error-slot-positive-observer-coverage.txt"),adversarial("error-slot-constructed-coverage.txt");for(U pc:positive_rows)ordinary<<std::hex<<pc<<'\n';for(U pc:constructed_rows)adversarial<<std::hex<<pc<<'\n';}
} // namespace slot_test
int main(){using namespace slot_test;try{stage="literal ordinary/observer entries";literals();stage="actual supplied joint captures";fp_and_joint();stage="checked DWORD prefixes";store_prefixes();stage="current aliases";aliases();stage="captured local PUSH";captured_push();stage="coverage";coverage();std::cout<<"Error-slot callers: "<<checks<<" checks passed; observer25 / constructed"<<constructed_rows.size()<<" subset; native0\n";return 0;}catch(const std::exception& error){std::cerr<<"Error-slot "<<stage<<" after "<<checks<<": "<<error.what()<<'\n';return 1;}}
