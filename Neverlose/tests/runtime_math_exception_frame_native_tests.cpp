#include "runtime_math_exception_frame_observer.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <vector>

// Own call-free source only. Literal guest effects and independently derived
// integer flags are checked without host FS/cookie access or an opaque joint.
namespace frame_test {
using namespace fc;
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using K=CandidateNativeFpFieldKey;using Bytes=std::vector<std::uint8_t>;
constexpr U CookieAddress=0x42262700u,Cookie=0xA5A55A5Au,Payload=0x422381E0u;
constexpr U SavedBP=0x11223344u,BX=0x55667788u,SI=0x99AABBCCu,DI=0xDDEEFF00u;
constexpr U OldFS=0x1234ABCDu,Return=0x4203DFC5u,All=0x8D5u,Logical=0x8C5u;
std::size_t checks{};U actual_anchors{},observer_anchors{};bool constructed{};
const char* stage="not executed";
std::set<U> positive_rows,constructed_rows;
std::function<void(U)> active_trace;
struct AssertionFailure:std::runtime_error {using std::runtime_error::runtime_error;};
struct Stop{};
void check(bool value,const char* why){++checks;if(!value)throw AssertionFailure(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
struct FlagBits{U known{},value{};bool operator==(const FlagBits&)const=default;};
FlagBits flags_of(CandidateNativeConditionState& state){(void)state.read(0);FlagBits out;for(U bit:{1u,4u,0x10u,0x40u,0x80u,0x800u})try{out.value|=state.read(bit);out.known|=bit;}catch(const UnsupportedCandidateNativeAbiPath&){}return out;}
U parity(U value){U ones=0;for(U bit=0;bit<8;++bit)ones+=(value>>bit)&1;return (ones%2==0)?4u:0u;}
FlagBits logical(U value){return {Logical,parity(value)|(value==0?0x40u:0u)|((value>>31)?0x80u:0u)};}
FlagBits subtraction(U left,U right){const U result=left-right;const W exact=W(left)+W(0xFFFFFFFFu-right)+1;
 const U sign_overflow=(((left>>31)!=(right>>31))&&((result>>31)!=(left>>31)))?0x800u:0u;
 const U borrow=(exact>>32)?0u:1u;const U nibble_borrow=((left&15)<(right&15))?0x10u:0u;
 return {All,borrow|sign_overflow|nibble_borrow|parity(result)|(result==0?0x40u:0u)|((result>>31)?0x80u:0u)};}
Bytes bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
struct Event{U pc,token;bool write;Bytes data;U completed{};};
struct Memory final:CandidateStorageEffects{
 std::map<U,std::uint8_t> cells;Bytes buffer;std::vector<Event> events;U site{};
 U short_token{},short_site{},fail_site{},prefix{};
 std::function<void(U)> before_read,after_read,after_write;
 void put(U at,U value){const auto b=bytes(value);for(U n=0;n<4;++n)cells[at+n]=b[n];}
 void erase(U at){for(U n=0;n<4;++n)cells.erase(at+n);}
 bool absent(U at)const{for(U n=0;n<4;++n)if(cells.contains(at+n))return false;return true;}
 U peek(U at)const{U out=0;for(U n=0;n<4;++n)out|=U(cells.at(at+n))<<(n*8);return out;}
 std::span<std::uint8_t> bind_bytes(U,U)override{throw UnsupportedCandidateNativeAbiPath("fixture requires directional checked storage");}
 std::span<const std::uint8_t> read_bytes(U at,U count)override{
  if(before_read)before_read(at);buffer.clear();
  for(U n=0;n<count;++n){if(!cells.contains(at+n))throw UnsupportedCandidateNativeAbiPath("genuinely unavailable frame-helper byte");buffer.push_back(cells.at(at+n));}
  if(at==short_token&&(!short_site||site==short_site))buffer.pop_back();
  events.push_back({site,at,false,buffer,U(buffer.size())});if(after_read)after_read(at);return buffer;
 }
 void write_bytes(U at,std::span<const std::uint8_t> source)override{
  const Bytes capture(source.begin(),source.end());events.push_back({site,at,true,capture,0});const auto index=events.size()-1;
  for(U n=0;n<capture.size();++n){if(fail_site&&site==fail_site&&n==prefix)throw UnsupportedCandidateNativeAbiPath("authored exact write-prefix failure");cells[at+n]=capture[n];++events[index].completed;}
  if(after_write)after_write(at);
 }
 U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("no allocator");}
 void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no copy helper");}
 void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal");}
 void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal");}
};
struct Inputs final:CandidateNativeAbiInputs,CandidateNativeFpInputs{
 U fs_queries{},gp_queries{},stack_queries{},entry_fp{},phase_fp{},phase_fs{};
 std::function<U()> old_fs;
 U register_after_call(CandidateNativeCallPhase,R)override{++gp_queries;throw UnsupportedCandidateNativeAbiPath("no returned GP phase exists");}
 std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase,U,U)override{++stack_queries;throw UnsupportedCandidateNativeAbiPath("no returned stack phase exists");}
 U exception_chain_head_at_entry()override{++fs_queries;if(old_fs)return old_fs();return OldFS;}
 U exception_chain_head_after_call(CandidateNativeCallPhase)override{++phase_fs;throw UnsupportedCandidateNativeAbiPath("no returned FS phase exists");}
 std::span<const std::uint8_t> bytes_at_entry(K,U,U)override{++entry_fp;throw UnsupportedCandidateNativeAbiPath("all FP inputs unavailable");}
 std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase,K,U,U)override{++phase_fp;throw UnsupportedCandidateNativeAbiPath("no FP phase exists");}
};
struct Write{U at,value;};
struct Case{
 Memory memory;Inputs inputs;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState flags;
 U H,N;CandidateNativeCallBoundary entered{};U last_pc{};std::function<void(U)> on_row;
 Case(U h=0x100000u,U n=8):cpu(memory,{0, W(1)<<32,"explicit full-domain helper stack geometry"},inputs,9231),fp(inputs,9231),flags(9231),H(h),N(n){
  cpu.define_register(R::Esp,H+4);cpu.define_register(R::Ebp,SavedBP);cpu.define_register(R::Ebx,BX);cpu.define_register(R::Esi,SI);cpu.define_register(R::Edi,DI);
  memory.put(H+4,Payload);memory.put(H+8,N);memory.put(CookieAddress,Cookie);
 }
 void enter(){entered=cpu.begin_call(0x4203DFC0,5);memory.events.clear();check(entered.entry_esp==H&&memory.peek(H)==Return,"actual enclosing CALL5 writes its physical return word");}
 U B()const{return H+8;}U copy_cell()const{return H-0x1C-N;}
 std::vector<Write> oracle(U copied=Return)const{return {{H-4,0x4200B030},{H-8,OldFS},{H+8,SavedBP},{H-0xC-N,BX},{H-0x10-N,SI},{H-0x14-N,DI},{H+4,Payload^Cookie},{H-0x18-N,Cookie^B()},{H-0x10,H-0x18-N},{copy_cell(),copied},{H+4,0xFFFFFFFE},{H,Payload^Cookie}};}
 void run(bool observed){active_trace=[&](U pc){last_pc=memory.site=pc;if(on_row)on_row(pc);};
  try{if(observed)fc::observed_exception_frame(entered,cpu,fp,flags);else apply_runtime_math_exception_frame_41e02a10_ordinary(entered,cpu,fp,flags);}catch(...){active_trace={};throw;}active_trace={};}
 void live(){check(flags.read(0)==0,"own-body state has live conditions");auto view=fp.snapshot_view();check(bool(view),"FP stays live without reading any unavailable field");check(inputs.entry_fp==0&&inputs.phase_fp==0&&inputs.gp_queries==0&&inputs.stack_queries==0&&inputs.phase_fs==0,"own call-free source acquires no GP/stack/FP/FS returned phase");}
 void open(){check(cpu.primitive_context(entered).call.phase==entered.phase,"own failure retains actual incoming CALL");live();}
 void writes_prefix(std::size_t complete,bool failed=false,U copied=Return){const auto expected=oracle(copied);std::vector<const Event*> writes;for(const auto& e:memory.events)if(e.write)writes.push_back(&e);
  check(writes.size()==complete+(failed?1u:0u),"exact write prefix has no invented later publication");
  for(std::size_t i=0;i<complete;++i)check(writes[i]->token==expected[i].at&&writes[i]->data==bytes(expected[i].value)&&writes[i]->completed==4,"every claimed preceding write has all four exact bytes");
  if(failed)check(writes.back()->token==expected[complete].at&&writes.back()->data==bytes(expected[complete].value)&&writes.back()->completed==2,"failed word records exactly its two completed prefix bytes");
  std::map<U,std::uint8_t> committed;for(std::size_t i=0;i<complete;++i){const auto b=bytes(expected[i].value);for(U n=0;n<4;++n)committed[expected[i].at+n]=b[n];}
  if(failed){const auto b=bytes(expected[complete].value);for(U n=0;n<2;++n)committed[expected[complete].at+n]=b[n];}
  for(const auto& [at,value]:committed)check(memory.cells.contains(at)&&memory.cells.at(at)==value,"all preceding committed bytes remain exact after source aliases and prefix writes");
 }
 void final(){writes_prefix(12);std::map<U,U> final_words;for(const auto& w:oracle())final_words[w.at]=w.value;for(const auto& [at,value]:final_words)check(memory.peek(at)==value,"literal ordered writes produce exact final aliased words");
  check(cpu.reg(R::Ebp).read()==B()&&cpu.reg(R::Esp).read()==H-0x18-N,"helper retains actual own frame and RET0 advances only copied current stack");
  check(cpu.reg(R::Eax).read()==B()-0x10&&cpu.exception_chain_head()==B()-0x10,"LEA EAX and final virtual FS0 use current source frame");
  check(cpu.reg(R::Ebx).read()==BX&&cpu.reg(R::Esi).read()==SI&&cpu.reg(R::Edi).read()==DI,"no own POP restores or changes nonvolatile registers");
  rejected([&]{(void)cpu.reg(R::Ecx).read();},"unused ECX stays genuinely unavailable");rejected([&]{(void)cpu.reg(R::Edx).read();},"unused EDX stays genuinely unavailable");
  check(flags_of(flags)==logical(Cookie^B()),"final logical flags are independently derived for actual residue");check(inputs.fs_queries==1,"source acquires old FS0 once and final assignment is known");live();
  U cookie_reads=0;for(const auto& e:memory.events)if(!e.write&&e.token==CookieAddress)++cookie_reads;check(cookie_reads==1,"global cookie is acquired once from real checked storage");
  rejected([&]{(void)cpu.primitive_context(entered);},"RET0 closes the actual incoming call");
 }
};
void observe(U pc,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&){(constructed?constructed_rows:positive_rows).insert(pc);if(active_trace)active_trace(pc);}
void normal_cases(){
 for(U residue=0;residue<16;++residue){Case c(0x100000u+residue);c.enter();check(flags_of(c.flags)==FlagBits{},"incoming conditions are live unknown");c.run(false);c.final();++actual_anchors;}
 for(bool wrap:{false,true}){Case c(wrap?8u:0x100000u,wrap?0x20u:8u);c.on_row=[&](U pc){
  if(pc==0x41E02A2A)check(flags_of(c.flags)==subtraction(c.H-8,c.N),"observer SUB flags use actual wrapping arithmetic");
  if(pc==0x41E02A35)check(flags_of(c.flags)==logical(Payload^Cookie),"memory XOR advances flags only after full checked write");
  if(pc==0x41E02A37)check(flags_of(c.flags)==logical(Cookie^c.B()),"register XOR uses independent per-frame logical flags");
  if(pc==0x41E02A38)check(c.memory.absent(c.H-0x10),"baseline saved-ESP destination has genuinely absent old bytes");};c.enter();c.run(true);c.final();++observer_anchors;}
 {Case c(0x100000,0);c.enter();c.run(false);c.final();check(c.memory.peek(0xFFFF0)==0xFFFE8,"N0 saved-ESP write overwrites earlier saved ESI in source order");++actual_anchors;}
 {Case c(8,0x20);c.enter();c.run(false);c.final();check(c.cpu.reg(R::Esp).read()==0xFFFFFFD0&&c.cpu.exception_chain_head()==0,"real wrap profile has valid disjoint accesses and known FS0 zero");++actual_anchors;}
}
void callbacks(){constructed=true;
 {Case c;c.memory.after_write=[&](U at){if(c.memory.site==0x41E02A20&&at==c.H+8){c.cpu.define_register(R::Esp,0x110000);c.cpu.define_register(R::Eax,0x30);}};
  c.on_row=[&](U pc){if(pc==0x41E02A2A)throw Stop{};};c.enter();bool hit=false;try{c.run(true);}catch(const Stop&){hit=true;}
  c.writes_prefix(3);check(hit&&c.memory.peek(c.H+8)==SavedBP,"saved-EBP write retains captured source and address before callback redirect");
  check(c.cpu.reg(R::Ebp).read()==0x110010&&c.cpu.reg(R::Esp).read()==0x10FFD0&&c.cpu.reg(R::Eax).read()==0x30,"LEA and SUB use new current ESP/EAX rather than cached H/B/N");check(flags_of(c.flags)==subtraction(0x110000,0x30),"redirected SUB has independent arithmetic flags");c.open();}
 {Case c;c.memory.put(0x120004,0xCAFEBABE);c.memory.after_read=[&](U at){if(c.memory.site==0x41E02A32&&at==c.H+4){c.cpu.define_register(R::Ebp,0x120008);c.cpu.define_register(R::Eax,0x12345678);c.cpu.define_register(R::Esp,0x130000);}};
  c.on_row=[&](U pc){if(pc==0x41E02A37)throw Stop{};};c.enter();bool hit=false;try{c.run(true);}catch(const Stop&){hit=true;}
  c.writes_prefix(7);check(hit&&c.memory.peek(c.H+4)==0xE786DBBA&&c.memory.peek(0x120004)==0xCAFEBABE,"memory XOR uses one original latched address and captured cookie");
  check(c.cpu.reg(R::Ebp).read()==0x120008&&c.cpu.reg(R::Esp).read()==0x130000&&c.cpu.reg(R::Eax).read()==0x12265670,"following register XOR samples current callback-modified EAX/EBP");check(flags_of(c.flags)==FlagBits{Logical,0},"fresh register XOR defines its own logical flags");c.open();}
 {Case c;c.memory.after_read=[&](U at){if(c.memory.site==0x41E02A3B&&at==c.H){c.cpu.define_register(R::Esp,0x140000);c.cpu.define_register(R::Ebp,0x120008);c.cpu.define_register(R::Eax,0xBAD01234);}};
  c.on_row=[&](U pc){if(pc==0x41E02A3E)throw Stop{};};c.enter();bool hit=false;try{c.run(true);}catch(const Stop&){hit=true;}
  c.writes_prefix(10);check(hit&&c.memory.peek(c.copy_cell())==Return&&c.memory.absent(0x13FFFC),"memory PUSH retains captured SP/address and real returned word");
  check(c.cpu.reg(R::Esp).read()==c.copy_cell()&&c.cpu.reg(R::Ebp).read()==0x120008&&c.cpu.reg(R::Eax).read()==0xBAD01234,"completed PUSH publishes captured SP and preserves independent callback GP effects");c.open();}
 {Case c;bool provider=false,write=false;c.inputs.old_fs=[&]{provider=true;c.cpu.define_register(R::Esp,0x150000);return OldFS;};
  c.memory.after_write=[&](U at){if(at==c.H-8){write=true;check(provider&&c.inputs.fs_queries==1,"FS scalar getter completes before PUSH backing callback");c.cpu.define_exception_chain_head(0xF5F5F5F5);}};
  c.enter();c.run(false);c.final();check(provider&&write&&c.memory.peek(c.H-8)==OldFS&&c.memory.absent(0x14FFFC),"FS provider live-SP mutation cannot redirect copied row-entry ESP");
  check(c.cpu.exception_chain_head()==c.H-8&&c.inputs.fs_queries==1,"later own FS assignment replaces safe post-getter marker without requery");}
 constructed=false;
}

void write_only(){constructed=true;Case c;bool erased=false;
 c.memory.after_read=[&](U at){if(c.memory.site==0x41E02A3E&&at==c.H+4){c.memory.erase(c.H+4);c.memory.erase(c.H);erased=true;}};
 c.on_row=[&](U pc){if(pc==0x41E02A38)check(c.memory.absent(c.H-0x10),"saved ESP uses a genuinely absent old destination");
  if(pc==0x41E02A41)check(erased&&c.memory.absent(c.H+4)&&c.memory.absent(c.H),"FE and payload destinations are genuinely absent after earlier required reads");};
 c.enter();c.run(true);c.final();U late_reads=0;for(const auto& e:c.memory.events)if(!e.write&&(e.pc==0x41E02A38||e.pc==0x41E02A41||e.pc==0x41E02A48))++late_reads;
 check(erased&&late_reads==0,"three write-only source rows acquire no old destination bytes");constructed=false;
}

void input_failures(){constructed=true;
 {Case c;c.enter();c.cpu.define_register(R::Esp,c.H+1);rejected([&]{c.run(false);},"mismatched incoming ESP fails before own instructions");c.writes_prefix(0);check(c.cpu.reg(R::Esp).read()==c.H+1&&flags_of(c.flags)==FlagBits{},"entry mismatch preserves its actual live state");c.open();}
 {Case c;c.memory.short_token=c.H+8;c.memory.short_site=0x41E02A1C;c.enter();rejected([&]{c.run(true);},"N requires exact checked DWORD");c.writes_prefix(2);check(c.last_pc==0x41E02A1C&&c.cpu.reg(R::Esp).read()==c.H-8&&flags_of(c.flags)==FlagBits{},"short N retains two preceding PUSHes and live unknown conditions");c.open();}
 {Case c;c.cpu.reg(R::Ebp)=c.cpu.reg(R::Ecx);c.enter();rejected([&]{c.run(true);},"saved EBP requires actual current EBP");c.writes_prefix(2);check(c.last_pc==0x41E02A20&&c.cpu.reg(R::Eax).read()==8&&c.memory.peek(c.H+8)==8&&flags_of(c.flags)==FlagBits{},"missing EBP precedes saved-cell store and frame LEA");c.open();}
 {Case c;c.cpu.reg(R::Ebx)=c.cpu.reg(R::Ecx);c.enter();rejected([&]{c.run(true);},"reached EBX PUSH requires actual current EBX");c.writes_prefix(3);check(c.last_pc==0x41E02A2A&&c.cpu.reg(R::Esp).read()==c.H-8-c.N&&flags_of(c.flags)==subtraction(c.H-8,c.N),"missing EBX retains SUB result and flags");c.open();}
 {Case c;c.memory.short_token=CookieAddress;c.enter();rejected([&]{c.run(true);},"cookie is a real checked global DWORD");c.writes_prefix(6);check(c.last_pc==0x41E02A2D&&c.cpu.reg(R::Esp).read()==c.H-0x14-c.N&&flags_of(c.flags)==subtraction(c.H-8,c.N),"short cookie retains three register PUSHes and SUB flags");c.open();}
 {Case c;c.inputs.old_fs=[]()->U{throw UnsupportedCandidateNativeAbiPath("actual unavailable old FS0");};c.enter();rejected([&]{c.run(true);},"old-FS provider throw propagates without invented cleanup");c.writes_prefix(1);check(c.last_pc==0x41E02A15&&c.cpu.reg(R::Esp).read()==c.H-4&&c.inputs.fs_queries==1&&flags_of(c.flags)==FlagBits{},"FS throw retains only literal PUSH and live unknown flags");c.open();}
 constructed=false;
}
void prefix_and_return_failures(){constructed=true;
 {Case c;c.memory.put(c.H-4,0xAABBCCDD);c.memory.fail_site=0x41E02A10;c.memory.prefix=2;c.enter();rejected([&]{c.run(true);},"first literal PUSH preserves exact checked byte prefix");c.writes_prefix(0,true);
  check(c.memory.peek(c.H-4)==0xAABBB030&&c.memory.peek(c.H)==Return&&c.memory.peek(c.H+8)==8,"literal prefix retains genuine old suffix and untouched incoming words");
  check(c.cpu.reg(R::Esp).read()==c.H&&flags_of(c.flags)==FlagBits{},"failed PUSH advances neither ESP nor incoming unknown flags");c.open();}
 {Case c;c.memory.fail_site=0x41E02A20;c.memory.prefix=2;c.enter();rejected([&]{c.run(true);},"saved-EBP checked store can retain prefix2");c.writes_prefix(2,true);
  check(c.memory.peek(c.H+8)==0x3344&&c.cpu.reg(R::Eax).read()==8&&c.cpu.reg(R::Ebp).read()==SavedBP&&c.cpu.reg(R::Esp).read()==c.H-8,"saved-EBP prefix preserves actual N suffix and pre-LEA frame");check(flags_of(c.flags)==FlagBits{},"saved-EBP failure leaves conditions live unknown");c.open();}
 {Case c;c.memory.short_token=c.H+4;c.memory.short_site=0x41E02A32;c.enter();rejected([&]{c.run(true);},"XOR memory requires full old DWORD before any write");c.writes_prefix(6);
  check(c.memory.peek(c.H+4)==Payload&&c.last_pc==0x41E02A32&&flags_of(c.flags)==subtraction(c.H-8,c.N),"short old XOR input retains payload and SUB flags");c.open();}
 {Case c;c.memory.fail_site=0x41E02A32;c.memory.prefix=2;c.enter();rejected([&]{c.run(true);},"memory XOR checked write can retain prefix2");c.writes_prefix(6,true);
  check(c.memory.peek(c.H+4)==0x4223DBBA&&c.cpu.reg(R::Eax).read()==Cookie&&c.cpu.reg(R::Esp).read()==c.H-0x14-c.N,"RMW prefix retains actual payload suffix and preceding PUSH stack");check(flags_of(c.flags)==subtraction(c.H-8,c.N),"failed XOR write does not advance flags");c.open();}
 {Case c;c.memory.fail_site=0x41E02A41;c.memory.prefix=2;c.enter();rejected([&]{c.run(true);},"write-only FE checked store can retain prefix2");c.writes_prefix(10,true);
  check(c.memory.peek(c.H+4)==0xE786FFFE&&c.cpu.reg(R::Eax).read()==0xE786DBBA&&c.cpu.reg(R::Esp).read()==c.copy_cell(),"FE prefix retains genuine encoded suffix and captured current EAX");
  check(c.cpu.exception_chain_head()==OldFS&&c.inputs.fs_queries==1&&flags_of(c.flags)==logical(Cookie^c.B()),"FE failure precedes final FS0 write and preserves logical flags");c.open();}
 {Case c;constexpr U wrong=0xBAD0BAD0;c.memory.before_read=[&](U at){if(c.memory.site==0x41E02A3B&&at==c.H)c.memory.put(at,wrong);};c.enter();rejected([&]{c.run(true);},"RET0 rejects genuinely copied wrong source return");c.writes_prefix(12,false,wrong);
  check(c.last_pc==0x41E02A54&&c.memory.peek(c.copy_cell())==wrong&&c.memory.peek(c.H)==0xE786DBBA&&c.memory.peek(c.H+4)==0xFFFFFFFE,"wrong copied RET keeps all later source memory effects");
  check(c.cpu.reg(R::Esp).read()==c.copy_cell()&&c.cpu.reg(R::Ebp).read()==c.B()&&c.cpu.reg(R::Eax).read()==c.H-8&&c.cpu.exception_chain_head()==c.H-8,"rejected RET applies no increment or unwind after known own FS0 write");check(flags_of(c.flags)==logical(Cookie^c.B()),"rejected RET retains logical conditions");c.open();}
 constructed=false;
}
void coverage(){const std::set<U> expected{0x41E02A10,0x41E02A15,0x41E02A1C,0x41E02A20,0x41E02A24,0x41E02A28,0x41E02A2A,0x41E02A2B,0x41E02A2C,0x41E02A2D,0x41E02A32,0x41E02A35,0x41E02A37,0x41E02A38,0x41E02A3B,0x41E02A3E,0x41E02A41,0x41E02A48,0x41E02A4B,0x41E02A4E,0x41E02A54};
 check(positive_rows==expected,"positive observer reaches exactly21 selected own instruction IDs");check(std::includes(expected.begin(),expected.end(),constructed_rows.begin(),constructed_rows.end()),"constructed prefixes and aliases add no rows or callee coverage");
 std::ofstream positive("exception-frame-positive-coverage.txt"),other("exception-frame-constructed-coverage.txt");check(bool(positive)&&bool(other),"both separate coverage streams open");for(U pc:positive_rows)positive<<std::hex<<pc<<'\n';for(U pc:constructed_rows)other<<std::hex<<pc<<'\n';positive.flush();other.flush();check(bool(positive)&&bool(other),"both unique own-row coverage streams flush");
}
} // namespace frame_test

int main(){using namespace frame_test;try{stage="literal geometry";normal_cases();stage="current operands and FS0 boundary";callbacks();stage="write-only absent cells";write_only();stage="actual missing inputs";input_failures();stage="checked prefixes and copied return";prefix_and_return_failures();stage="row exports";coverage();std::cout<<"Exception frame: "<<checks<<" checks passed; actual anchors "<<actual_anchors<<" / observer anchors "<<observer_anchors<<"; positive rows "<<positive_rows.size()<<"; native0\n";return 0;}catch(const std::exception& e){std::cerr<<"Frame "<<stage<<" after "<<checks<<": "<<e.what()<<'\n';return 1;}}
