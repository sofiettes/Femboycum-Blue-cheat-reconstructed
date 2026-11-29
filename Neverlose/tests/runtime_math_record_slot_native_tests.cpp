#include "runtime_math_record_slot_observer.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>

// Fixed independently derived arithmetic data. No lower algorithm, native
// instruction probe or target-as-host-pointer invocation belongs here.
namespace slot_test {
using namespace fc;using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using K=CandidateNativeFpFieldKey;using F=CandidateNativeFpField;using Bytes=std::vector<std::uint8_t>;
using Context=CandidateNativeMathReporterContext;using Evidence=RuntimeMathRecordSlotNativeEvidenceCallee;
constexpr U IAT=0x421B8D4Cu,Target=0x72002000u,BP=0x11223344u,DI=0xF00DCAFEu;
constexpr U IncomingReturn=0x69000905u,ChildReturn=0x4202A19Au,All=0x8D5u;
struct Vector{const char* name;U index,product,multiply_flags,result,add_flags;};
constexpr std::array<Vector,11> vectors{{
 {"zero",0x00000000,0x00000000,0x000,0x42528450,0x004},
 {"unit",0x00000001,0x00000018,0x000,0x42528468,0x000},
 {"DFB9_payload",0x00000004,0x00000060,0x000,0x425284B0,0x000},
 {"minus_one",0xFFFFFFFF,0xFFFFFFE8,0x000,0x42528438,0x001},
 {"positive_last_fit",0x05555555,0x7FFFFFF8,0x000,0xC2528448,0x884},
 {"positive_first_overflow",0x05555556,0x80000010,0x801,0xC2528460,0x084},
 {"negative_last_fit",0xFAAAAAAB,0x80000008,0x000,0xC2528458,0x080},
 {"negative_first_overflow",0xFAAAAAAA,0x7FFFFFF0,0x801,0xC2528440,0x880},
 {"INT32_MAX",0x7FFFFFFF,0xFFFFFFE8,0x801,0x42528438,0x001},
 {"INT32_MIN",0x80000000,0x00000000,0x801,0x42528450,0x004},
 {"ADD_zero",0xFD3C8FD2,0xBDAD7BB0,0x000,0x00000000,0x045}
}};
std::size_t checks{};U ordinary_anchors{},observer_anchors{};bool constructed{};
const char* stage="not executed";std::set<U> positive_rows,constructed_rows;std::function<void(U)> active_trace;
struct AssertionFailure:std::runtime_error{using std::runtime_error::runtime_error;};struct LowerFailure{};struct Stop{};
void check(bool value,const char* why){++checks;if(!value)throw AssertionFailure(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
struct FlagBits{U known{},value{};bool operator==(const FlagBits&)const=default;};
FlagBits flags_of(CandidateNativeConditionState& state){(void)state.read(0);FlagBits out;for(U bit:{1u,4u,0x10u,0x40u,0x80u,0x800u})try{out.value|=state.read(bit);out.known|=bit;}catch(const UnsupportedCandidateNativeAbiPath&){}return out;}
Bytes bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
struct Event{U pc,token;bool write,inspection,materialization;Bytes data;U completed;};
struct Memory final:CandidateStorageEffects{
 std::map<U,std::uint8_t> cells;Bytes buffer;std::vector<Event> events;U site{},iat_acquisitions{};
 bool inspecting{},materializing{},short_iat{};U fail_site{},prefix{};
 std::function<void()> after_source_iat;std::function<void(U)> after_write;
 void put(U at,U value){const auto b=bytes(value);for(U n=0;n<4;++n)cells[at+n]=b[n];}
 void erase(U at){for(U n=0;n<4;++n)cells.erase(at+n);}
 bool absent(U at)const{for(U n=0;n<4;++n)if(cells.contains(at+n))return false;return true;}
 U peek(U at)const{U value=0;for(U n=0;n<4;++n)value|=U(cells.at(at+n))<<(8*n);return value;}
 std::span<std::uint8_t> bind_bytes(U,U)override{throw UnsupportedCandidateNativeAbiPath("directional slot fixture only");}
 std::span<const std::uint8_t> read_bytes(U at,U count)override{
  const bool acquisition=at==IAT&&!inspecting;if(acquisition)++iat_acquisitions;
  buffer.clear();for(U n=0;n<count;++n){if(!cells.contains(at+n))throw UnsupportedCandidateNativeAbiPath("genuinely unavailable slot-helper byte");buffer.push_back(cells.at(at+n));}
  if(acquisition&&short_iat)buffer.pop_back();events.push_back({site,at,false,inspecting,false,buffer,U(buffer.size())});
  if(acquisition&&after_source_iat)after_source_iat();return buffer;
 }
 void write_bytes(U at,std::span<const std::uint8_t> input)override{
  const Bytes capture(input.begin(),input.end());const bool mat=materializing;materializing=false;
  events.push_back({site,at,true,inspecting,mat,capture,0});const auto index=events.size()-1;
  for(U n=0;n<capture.size();++n){if(!mat&&fail_site&&site==fail_site&&n==prefix)throw UnsupportedCandidateNativeAbiPath("authored slot write-prefix failure");cells[at+n]=capture[n];++events[index].completed;}
  if(!mat&&after_write)after_write(at);
 }
 U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("no allocation");}
 void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no copy");}
 void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal");}
 void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal");}
};
struct Phase{CandidateNativeCallPhase identity{};std::map<R,U> gp;std::map<U,std::uint8_t> cells;};
void phase_word(Phase& out,U at,U value){const auto b=bytes(value);for(U n=0;n<4;++n)out.cells[at+n]=b[n];}
struct Inputs final:CandidateNativeAbiInputs,CandidateNativeFpInputs{
 Memory& memory;explicit Inputs(Memory& m):memory(m){};std::optional<Phase> returned;Bytes buffer;
 std::vector<std::pair<CandidateNativeCallPhase,R>> gp_queries;std::vector<std::array<W,3>> stack_queries;U entry_fp{},phase_fp{},entry_fs{},phase_fs{};
 const Phase& phase(CandidateNativeCallPhase p){if(!returned||returned->identity!=p)throw UnsupportedCandidateNativeAbiPath("no such actual slot child phase");return *returned;}
 U register_after_call(CandidateNativeCallPhase p,R r)override{gp_queries.push_back({p,r});const auto& gp=phase(p).gp;if(!gp.contains(r))throw UnsupportedCandidateNativeAbiPath("unavailable returned register");return gp.at(r);}
 std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase p,U at,U count)override{
  stack_queries.push_back({p.ordinal,at,count});const auto& cells=phase(p).cells;buffer.clear();for(U n=0;n<count;++n){if(!cells.contains(at+n))throw UnsupportedCandidateNativeAbiPath("missing actual returned slot byte");buffer.push_back(cells.at(at+n));}memory.materializing=true;return buffer;
 }
 U exception_chain_head_at_entry()override{++entry_fs;throw UnsupportedCandidateNativeAbiPath("old FS unused");}
 U exception_chain_head_after_call(CandidateNativeCallPhase)override{++phase_fs;throw UnsupportedCandidateNativeAbiPath("returned FS unused");}
 std::span<const std::uint8_t> bytes_at_entry(K,U,U)override{++entry_fp;throw UnsupportedCandidateNativeAbiPath("FP entry unavailable");}
 std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase,K,U,U)override{++phase_fp;throw UnsupportedCandidateNativeAbiPath("FP return unavailable");}
};
struct Case;
struct Lower final:RuntimeMathRecordSlotNativeUnresolvedCallBindings{Case& c;explicit Lower(Case& value):c(value){};void unresolved_indirect_call(Evidence,U,const Context&)override;};
struct Case{
 Memory memory;Inputs inputs;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState flags;Lower lower;
 const Vector& vector;U S,T,returned_bp,calls{},last_pc{};CandidateNativeCallBoundary entered{},child{};std::function<void(U)> on_row;std::function<void(Phase&)> on_lower;
 Case(const Vector& v=vectors[2],U residue=0,bool redirect=false,bool iat_alias=false)
 :inputs(memory),cpu(memory,iat_alias?CandidateNativeStackBounds{0x421B8C00,0x421B8E00,"actual aliased IAT stack envelope"}:CandidateNativeStackBounds{0xE0000,0x140000,"explicit current slot return frames"},inputs,9247),fp(inputs,9247),flags(9247),lower(*this),vector(v),S(iat_alias?0x421B8D58u:0x100000u+residue),T(redirect?0x120080u:S-4),returned_bp(redirect?0xCAFEBABEu:BP){
  cpu.define_register(R::Esp,S+4);cpu.define_register(R::Edi,DI);cpu.define_register(R::Ebp,BP);memory.put(S+4,vector.index);memory.put(IAT,Target);
 }
 void enter(){entered=cpu.begin_call(0x69000900,5);memory.events.clear();check(entered.entry_esp==S&&memory.peek(S)==IncomingReturn,"real enclosing CALL5 supplies actual incoming return");}
 void run(bool observed){active_trace=[&](U pc){last_pc=memory.site=pc;if(on_row)on_row(pc);};try{if(observed)fc::observed_record_slot(entered,cpu,fp,flags,lower);else apply_runtime_math_record_slot_4202a185_ordinary(entered,cpu,fp,flags,lower);}catch(...){active_trace={};throw;}active_trace={};}
 void no_unused(){check(inputs.entry_fp==0&&inputs.phase_fp==0&&inputs.entry_fs==0&&inputs.phase_fs==0,"all entry/returned FP/FS inputs remain unused");}
 void live(){check(flags.read(0)==0,"conditions are live after own source rejection");auto view=fp.snapshot_view();check(bool(view),"FP remains live without acquiring a field");no_unused();}
 void open(){check(cpu.primitive_context(entered).call.phase==entered.phase,"current incoming call survives source failure");live();}
 void source_writes(std::size_t complete,bool failed=false){const std::array<U,3> at{S-4,S-8,S-12},value{BP,vector.result,ChildReturn};std::vector<const Event*> events;for(const auto& e:memory.events)if(e.write&&!e.materialization&&!e.inspection)events.push_back(&e);
  check(events.size()==complete+(failed?1u:0u),"no invented later source write");std::map<U,std::uint8_t> committed;
  for(std::size_t i=0;i<complete;++i){const auto b=bytes(value[i]);check(events[i]->token==at[i]&&events[i]->data==b&&events[i]->completed==4,"all four bytes of each preceding publication match literal source packet");for(U n=0;n<4;++n)committed[at[i]+n]=b[n];}
  if(failed){const auto b=bytes(value[complete]);check(events.back()->token==at[complete]&&events.back()->data==b&&events.back()->completed==2,"failed source word records exactly its two completed bytes");for(U n=0;n<2;++n)committed[at[complete]+n]=b[n];}
  for(const auto& [a,b]:committed)check(memory.cells.contains(a)&&memory.cells.at(a)==b,"all claimed preceding committed source bytes are retained");
 }
 void final(){source_writes(3);check(calls==1&&memory.iat_acquisitions==1,"one actual lower callback and one genuine source target acquisition");
  check(cpu.reg(R::Ebp).read()==returned_bp&&cpu.reg(R::Esp).read()==T+8,"POP/RET0 use actual returned current stack without saved-frame normalization");
  check(flags_of(flags)==FlagBits{},"normal opaque completion and own epilogue retain live unknown conditions");live();
  check(inputs.gp_queries==std::vector<std::pair<CandidateNativeCallPhase,R>>{{child.phase,R::Esp}},"source queries only one actual returned ESP, final EAX remains absent");
  check(inputs.stack_queries==std::vector<std::array<W,3>>{{child.phase.ordinal,T,4},{child.phase.ordinal,T+4,4}},"only two sparse current returned DWORD spans are acquired");
  check(inputs.returned&&inputs.returned->gp.size()==1&&inputs.returned->cells.size()==8,"normal return packet contains no unused register or full-backing fallback");rejected([&]{(void)cpu.primitive_context(entered);},"actual RET0 closes incoming call");
 }
};
U context_word(const Context& context,U at){const auto data=context.native.storage.read_bytes(at,4);check(data.size()==4,"packet read has real DWORD extent");U out=0;for(U n=0;n<4;++n)out|=U(data[n])<<(8*n);return out;}
void Lower::unresolved_indirect_call(Evidence evidence,U target,const Context& context){
 ++c.calls;check(c.calls==1,"only one unresolved slot callee is requested");c.child=context.native.call;const auto& call=c.child;
 struct Inspection{Memory& m;explicit Inspection(Memory& value):m(value){m.inspecting=true;}~Inspection(){m.inspecting=false;}} inspection(c.memory);
 check(evidence==Evidence::Indirect421b8d4c&&U(evidence)==IAT&&target==Target,"IAT evidence cell and actual captured guest target stay distinct");
 check(call.instruction==0x4202A194&&call.return_eip==ChildReturn&&call.pre_call_esp==c.S-8&&call.entry_esp==c.S-12,"actual indirect CALL6 preserves captured stack geometry");
 check(call.phase.invocation==c.entered.phase.invocation&&call.phase.ordinal==c.entered.phase.ordinal+1,"child uses actual next issued phase identity");
 check(context_word(context,call.entry_esp)==ChildReturn&&context_word(context,call.entry_esp+4)==c.vector.result,"callback sees genuine current return cell and sole adjacent argument word");
 check(context.entry_gp.read_register(R::Edi)==DI&&context.entry_gp.read_register(R::Ebp)==c.S-4&&context.entry_gp.read_register(R::Eax)==c.vector.result,"callback reads only reached source-known entry GP packet");
 check(flags_of(c.flags)==FlagBits{All,c.vector.add_flags},"ordinary callback independently observes all-six literal ADD flags before opaque completion");
 Phase out;out.identity=call.phase;out.gp={{R::Esp,c.T}};phase_word(out,c.T,c.returned_bp);phase_word(out,c.T+4,IncomingReturn);if(c.on_lower)c.on_lower(out);c.inputs.returned=std::move(out);
}
void observe(U pc,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&){(constructed?constructed_rows:positive_rows).insert(pc);if(active_trace)active_trace(pc);}
void normal_cases(){std::set<U> residues;
 for(U r=0;r<16;++r){Case c(vectors[2],r);c.enter();residues.insert(c.S&15);check(flags_of(c.flags)==FlagBits{},"ordinary initial flags are live unknown");c.run(false);c.final();++ordinary_anchors;}
 check(residues==std::set<U>{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},"only baseline vector spans every entry residue");
 for(const auto& v:vectors){if(v.index!=4){Case c(v);c.enter();c.run(false);c.final();++ordinary_anchors;}
  Case c(v);c.flags.apply({All,All,0});c.on_row=[&](U pc){if(pc==0x4202A18E)check(c.cpu.reg(R::Eax).read()==v.product&&flags_of(c.flags)==FlagBits{0x801,v.multiply_flags},"observer IMUL invalidates preseeded PF/AF/ZF/SF and matches literal low product/overflow");if(pc==0x4202A193)check(c.cpu.reg(R::Eax).read()==v.result&&flags_of(c.flags)==FlagBits{All,v.add_flags},"observer ADD matches independent literal packet and all flags");if(pc==0x4202A19A)check(flags_of(c.flags)==FlagBits{},"actual normal return invalidates all condition bits before POP");};c.enter();c.run(true);c.final();++observer_anchors;}
 for(bool observed:{false,true}){Case c(vectors[2],0,true);c.enter();c.run(observed);c.final();check(c.cpu.reg(R::Ebp).read()==0xCAFEBABE&&c.cpu.reg(R::Esp).read()==0x120088,"redirected explicit returned packet drives POP/RET");if(observed)++observer_anchors;else ++ordinary_anchors;}
}
void captures_and_alias(){constructed=true;
 {Case c;c.memory.after_write=[&](U at){if(c.memory.site==0x4202A187&&at==c.S-4){c.cpu.define_register(R::Esp,0x110080);c.cpu.define_register(R::Ebp,0x55667788);}};c.on_row=[&](U pc){if(pc==0x4202A188)throw Stop{};};c.enter();bool hit=false;try{c.run(true);}catch(const Stop&){hit=true;}
  c.source_writes(1);check(hit&&c.calls==0&&c.memory.iat_acquisitions==0&&c.memory.peek(c.S-4)==BP&&c.memory.peek(c.S)==IncomingReturn,"first PUSH retains original captured word and incoming return before MOV");
  check(c.cpu.reg(R::Esp).read()==c.S-4&&c.cpu.reg(R::Ebp).read()==0x55667788&&flags_of(c.flags)==FlagBits{},"captured PUSH publishes original SP and preserves callback BP until next MOV");c.open();}
 {Case c;bool hook=false;c.memory.after_source_iat=[&]{hook=true;c.cpu.define_register(R::Esp,0x130080);c.memory.put(IAT,0x73003000);};c.enter();c.run(false);c.final();
  check(hook&&c.memory.peek(IAT)==0x73003000&&c.memory.absent(0x13007C),"ordinary IAT read captures stable target buffer before live SP/IAT mutation");
  check(c.child.pre_call_esp==c.S-8&&c.child.entry_esp==c.S-12,"CALL6 uses captured row-entry SP rather than redirected live SP");}
 {Case c(vectors[2],0,false,true);c.enter();c.run(false);c.final();
  check(c.child.entry_esp==IAT&&c.memory.peek(IAT)==ChildReturn&&c.memory.peek(0x421B8D50)==0x425284B0&&c.memory.peek(0x421B8D54)==BP,"IAT/return-slot alias contains actual CALL word after target capture");
  U inspection_reads=0;for(const auto& e:c.memory.events)if(!e.write&&e.inspection&&e.token==IAT){++inspection_reads;check(e.data==bytes(ChildReturn),"aliased callback packet read sees genuine backing return bytes");}
  check(inspection_reads==1&&c.memory.iat_acquisitions==1,"target acquisition counter excludes genuine packet-inspection reads");}
 constructed=false;
}

void input_and_return_failures(){constructed=true;
 {Case c;c.cpu.reg(R::Edi)=c.cpu.reg(R::Ecx);c.enter();rejected([&]{c.run(true);},"MOV EDI,EDI genuinely needs actual incoming EDI");c.source_writes(0);
  check(c.last_pc==0x4202A185&&c.calls==0&&c.memory.iat_acquisitions==0&&c.cpu.reg(R::Esp).read()==c.S&&c.memory.peek(c.S)==IncomingReturn&&flags_of(c.flags)==FlagBits{},"missing EDI has no hotpatch/default fallback or source publication");c.open();}
 {Case c;c.memory.erase(c.S+4);c.enter();rejected([&]{c.run(true);},"IMUL requires genuine current index bytes");c.source_writes(1);
  check(c.last_pc==0x4202A18A&&c.calls==0&&c.memory.iat_acquisitions==0&&c.cpu.reg(R::Ebp).read()==c.S-4&&c.cpu.reg(R::Esp).read()==c.S-4&&c.memory.peek(c.S)==IncomingReturn&&flags_of(c.flags)==FlagBits{},"missing index retains only saved BP/MOV and unknown flags");c.open();}
 for(bool short_read:{false,true}){Case c;if(short_read)c.memory.short_iat=true;else c.memory.erase(IAT);c.enter();rejected([&]{c.run(true);},"IAT requires four actual current target bytes");c.source_writes(2);
  check(c.last_pc==0x4202A194&&c.calls==0&&c.memory.iat_acquisitions==1&&c.cpu.reg(R::Esp).read()==c.S-8&&c.cpu.reg(R::Eax).read()==0x425284B0&&c.memory.peek(c.S)==IncomingReturn,"bad target precedes child return store/registration and lower callback");check(flags_of(c.flags)==FlagBits{All,0},"IAT rejection preserves reached all-six ADD flags");c.open();}
 {Case c;c.on_lower=[](Phase& out){out.gp.clear();};c.enter();rejected([&]{c.run(true);},"POP needs actual returned ESP after normal lower completion");c.source_writes(3);
  check(c.last_pc==0x4202A19A&&c.calls==1&&c.inputs.gp_queries==std::vector<std::pair<CandidateNativeCallPhase,R>>{{c.child.phase,R::Esp}}&&c.inputs.stack_queries.empty(),"missing returned ESP fails before any POP/returned-stack acquisition");check(flags_of(c.flags)==FlagBits{},"normal completion retains live unknown flags despite missing ESP");c.open();}
 {Case c(vectors[2],0,true);c.on_lower=[&](Phase& out){phase_word(out,c.T+4,0xBAD0BAD0);};c.enter();rejected([&]{c.run(true);},"RET0 rejects wrong actual current return word");c.source_writes(3);
  check(c.last_pc==0x4202A19B&&c.calls==1&&c.cpu.reg(R::Ebp).read()==0xCAFEBABE&&c.cpu.reg(R::Esp).read()==0x120084&&c.memory.peek(c.T+4)==0xBAD0BAD0,"bad RET retains actual redirected POP without return increment or cleanup");
  check(c.inputs.gp_queries==std::vector<std::pair<CandidateNativeCallPhase,R>>{{c.child.phase,R::Esp}}&&c.inputs.stack_queries==std::vector<std::array<W,3>>{{c.child.phase.ordinal,c.T,4},{c.child.phase.ordinal,c.T+4,4}},"bad RET does not query returned EAX or unrelated stack");check(flags_of(c.flags)==FlagBits{},"bad RET keeps live unknown flags");c.open();}
 constructed=false;
}

void prefix_failures(){constructed=true;
 {Case c;c.memory.put(c.S-4,0xAABBCCDD);c.memory.fail_site=0x4202A187;c.memory.prefix=2;c.enter();rejected([&]{c.run(true);},"saved-BP PUSH checked prefix2 propagates");c.source_writes(0,true);
  check(c.memory.peek(c.S-4)==0xAABB3344&&c.memory.peek(c.S)==IncomingReturn&&c.cpu.reg(R::Esp).read()==c.S&&c.cpu.reg(R::Ebp).read()==BP,"first PUSH keeps complete genuine old suffix and no SP/MOV publication");check(c.calls==0&&c.memory.iat_acquisitions==0&&flags_of(c.flags)==FlagBits{},"saved-BP prefix precedes arithmetic/IAT/lower work");c.open();}
 {Case c;c.memory.put(c.S-8,0xAABBCCDD);c.memory.fail_site=0x4202A193;c.memory.prefix=2;c.enter();rejected([&]{c.run(true);},"argument PUSH checked prefix2 propagates");c.source_writes(1,true);
  check(c.memory.peek(c.S-8)==0xAABB84B0&&c.memory.peek(c.S)==IncomingReturn&&c.cpu.reg(R::Esp).read()==c.S-4&&c.cpu.reg(R::Ebp).read()==c.S-4&&c.cpu.reg(R::Eax).read()==0x425284B0,"argument prefix retains complete saved BP and actual pre-PUSH frame/flags");check(c.calls==0&&c.memory.iat_acquisitions==0&&flags_of(c.flags)==FlagBits{All,0},"argument prefix precedes IAT/lower and retains ADD flags");c.open();}
 {Case c;c.memory.put(c.S-12,0xAABBCCDD);c.memory.fail_site=0x4202A194;c.memory.prefix=2;c.enter();rejected([&]{c.run(true);},"CALL6 return publication checked prefix2 propagates");c.source_writes(2,true);
  check(c.memory.peek(c.S-12)==0xAABBA19A&&c.memory.peek(c.S)==IncomingReturn&&c.cpu.reg(R::Esp).read()==c.S-8&&c.cpu.reg(R::Eax).read()==0x425284B0,"return prefix preserves actual old suffix and both completed source PUSHes");check(c.calls==0&&c.memory.iat_acquisitions==1&&flags_of(c.flags)==FlagBits{All,0},"failed return store creates no child/joint or lower callback after target acquisition");c.open();}
 constructed=false;
}

void lower_throw(){constructed=true;Case c;
 c.on_lower=[&](Phase&){const auto marker=bytes(0xBADC0FFE);c.cpu.primitive_context(c.child).storage.write_bytes(0x30000040,marker);throw LowerFailure{};};c.enter();bool hit=false;try{c.run(true);}catch(const LowerFailure&){hit=true;}
 c.source_writes(3);check(hit&&c.calls==1&&c.memory.peek(0x30000040)==0xBADC0FFE&&c.memory.peek(c.S)==IncomingReturn,"dedicated actual lower throw retains complete source/marker prefixes without POP/RET");
 const auto gp=c.inputs.gp_queries.size();rejected([&]{(void)c.cpu.reg(R::Esp).read();},"actual lower throw poisons CPU");check(c.inputs.gp_queries.size()==gp,"CPU poison rejects before returned GP provider query");
 const auto entry_fp=c.inputs.entry_fp,phase_fp=c.inputs.phase_fp;rejected([&]{(void)c.fp.read_field({F::X87ControlWord,0},0,2);},"actual lower throw poisons FP");check(c.inputs.entry_fp==entry_fp&&c.inputs.phase_fp==phase_fp,"FP poison rejects before any unavailable provider query");
 rejected([&]{(void)c.flags.read(0);},"actual lower throw poisons zero-mask condition liveness");check(c.inputs.stack_queries.empty()&&c.last_pc==0x4202A194,"no source epilogue or returned-stack fallback after lower throw");constructed=false;
}
void coverage(){const std::set<U> expected{0x4202A185,0x4202A187,0x4202A188,0x4202A18A,0x4202A18E,0x4202A193,0x4202A194,0x4202A19A,0x4202A19B};
 check(positive_rows==expected,"positive observer set contains all and only nine own rows");check(std::includes(expected.begin(),expected.end(),constructed_rows.begin(),constructed_rows.end()),"constructed unique set adds no own or lower-callee rows");
 std::ofstream positive("record-slot-positive-coverage.txt"),other("record-slot-constructed-coverage.txt");check(bool(positive)&&bool(other),"both independent rawcoverage streams open");for(U pc:positive_rows)positive<<std::hex<<pc<<'\n';for(U pc:constructed_rows)other<<std::hex<<pc<<'\n';positive.flush();other.flush();check(bool(positive)&&bool(other),"both unique coverage streams flush");check(ordinary_anchors==27&&observer_anchors==12,"approved finite11-vector/16-residue/redirect positive anchors are exact");
}
} // namespace slot_test
int main(){using namespace slot_test;try{stage="literal vector packets";normal_cases();stage="captured operands and IAT alias";captures_and_alias();stage="actual input/return failures";input_and_return_failures();stage="checked write prefixes";prefix_failures();stage="actual lower throw";lower_throw();stage="row exports";coverage();std::cout<<"Record slot: "<<checks<<" checks passed; ordinary anchors "<<ordinary_anchors<<" / observer anchors "<<observer_anchors<<"; positive rows "<<positive_rows.size()<<"; native0\n";return 0;}catch(const std::exception& e){std::cerr<<"Slot "<<stage<<" after "<<checks<<": "<<e.what()<<'\n';return 1;}}
