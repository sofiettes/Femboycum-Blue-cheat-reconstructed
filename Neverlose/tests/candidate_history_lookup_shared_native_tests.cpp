#include "fc/candidate_history_lookup_shared_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <algorithm>
#include <bit>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
namespace lookup_shared_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
using F=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;
std::size_t checks{};std::set<U> coverage;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
struct Failure final:std::runtime_error{explicit Failure(const std::string& why="authored shared lookup failure"):std::runtime_error(why){}};
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const Failure&){hit=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
std::array<std::uint8_t,4> bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
U word(std::span<const std::uint8_t> b){if(b.size()!=4)throw Failure{};U value=0;for(U n=0;n<4;++n)value|=U(b[n])<<(n*8);return value;}
U bits(float value){return std::bit_cast<U>(value);}
struct Memory final:fc::CandidateStorageEffects {
    std::map<U,std::vector<std::uint8_t>> regions;std::map<U,U> reads,writes;std::vector<std::array<U,2>> read_runs;
    std::optional<U> missing,short_at,failed;U prefix{};std::function<void(U,U)> before_read;
    void map(U a,U count,std::uint8_t value=0){if(!regions.emplace(a,std::vector<std::uint8_t>(count,value)).second)throw Failure{};}
    std::span<std::uint8_t> raw(U a,U n){auto p=regions.upper_bound(a);if(p==regions.begin())throw Failure("unmapped lookup address "+std::to_string(a));--p;if(W(a)+n>W(p->first)+p->second.size())throw Failure("short lookup region at "+std::to_string(a));return std::span(p->second).subspan(a-p->first,n);}
    std::span<std::uint8_t> bind_bytes(U,U)override{throw Failure("unexpected legacy mutable binding");}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{++reads[a];read_runs.push_back({a,n});if(before_read)before_read(a,n);if(missing&&W(a)<=*missing&&W(*missing)<W(a)+n)throw Failure{};const auto b=raw(a,n);return short_at==a?b.first(n-1):b;}
    void write_bytes(U a,std::span<const std::uint8_t> b)override{++writes[a];const auto dst=raw(a,U(b.size()));for(U n=0;n<b.size();++n){if(failed==a&&n==prefix)throw Failure{};dst[n]=b[n];}}
    U allocate_41da7b7c(U)override{throw Failure{};}void copy_4200c9a0(U,U,U)override{throw Failure{};}void dispose_41da7be5(U,U)override{throw Failure{};}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    void put(U a,U value){const auto b=bytes(value);std::memcpy(raw(a,4).data(),b.data(),4);}U peek(U a){return word(raw(a,4));}
};
struct Phase{std::array<std::optional<U>,8> gp;std::vector<std::uint8_t> stack;U fs{},site{};};
struct Inputs final:fc::CandidateNativeAbiInputs {
    std::map<W,Phase> phases;std::vector<std::array<U,2>> reads;std::optional<U> missing_stack;
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{reads.push_back({phases.at(p.ordinal).site,U(r)});if(!phases.at(p.ordinal).gp[U(r)])throw Failure("unavailable actual lookup GP");return *phases.at(p.ordinal).gp[U(r)];}
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{if(a<0x1000||W(a)+n>0x10000||(missing_stack&&W(a)<=*missing_stack&&*missing_stack<W(a)+n))throw Failure{};return std::span(phases.at(p.ordinal).stack).subspan(a-0x1000,n);}
    U exception_chain_head_at_entry()override{throw Failure{};}U exception_chain_head_after_call(fc::CandidateNativeCallPhase p)override{return phases.at(p.ordinal).fs;}
};
struct FpInputs final:fc::CandidateNativeFpInputs {
    std::array<std::uint8_t,16> scratch{};std::map<W,U> phases;U acquisitions{};bool incoming_xmm_forbidden=true;
    std::span<const std::uint8_t> value(U phase,Key k,U o,U n){++acquisitions;U v=0;if(k.field==F::Mxcsr)v=0x1F80;else if(k.field==F::XmmRegister)v=0xD0000000u+phase;else throw Failure("lookup acquired unused x87 field");for(U j=0;j<16;++j)scratch[j]=std::uint8_t(v>>((j%4)*8));if(o+n>16)throw Failure{};return {scratch.data()+o,n};}
    std::span<const std::uint8_t> bytes_at_entry(Key k,U o,U n)override{if(incoming_xmm_forbidden&&k.field==F::XmmRegister)throw Failure("source acquired unused incoming XMM");return value(0,k,o,n);}
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase p,Key k,U o,U n)override{return value(phases.at(p.ordinal),k,o,n);}
};
struct Common final:fc::CandidateEntryCollectionEffects {
    U count{};fc::CandidateCollectionCallFrame frame_for_call(U,U,U)override{throw Failure{};}U thread_epoch(U)override{throw Failure{};}U peb_object()override{++count;return 0x20000;}
    U actor_index_virtual28(U)override{throw Failure{};}U integer_virtual34(U)override{throw Failure{};}U float_virtual30_return_bits(U)override{throw Failure{};}U context_41343b20(U)override{throw Failure{};}U history_index_413341e0(U,U)override{throw Failure{};}U history_4135f0e0(U,U)override{throw Failure{};}U fallback_414f2d80_eax()override{throw Failure{};}void format_41bc0660(U,U,U,U)override{throw Failure{};}void fill_4200cf20(U,std::uint8_t,U)override{throw Failure{};}
};

struct Operands final:fc::WrapperInstructionOperands {U token=0x50000;bool missing{};std::vector<U> sites;U instruction_operand_word(U site)override{sites.push_back(site);if(site!=0x4135F366||missing)throw Failure{};return token;}};
enum class Primitive {Entity,Player,Network,Generator};
struct Case;
struct Effects final:fc::CandidateHistoryLookupSharedNativeEffects {
 Case& c;explicit Effects(Case& value):c(value){};void method(Primitive,const Entry&,const View&,U=0,U=0);
 void entity_list_virtual0c_from_target(const Entry& e,const View& v,U table,U target)override{method(Primitive::Entity,e,v,table,target);}
 void actor_virtual278_from_target(const Entry& e,const View& v,U table,U target)override{method(Primitive::Player,e,v,table,target);}
 void actor_network_virtual28_from_target(const Entry& e,const View& v,U table,U target)override{method(Primitive::Network,e,v,table,target);}
 void generate_history_41343200(const Entry& e,const View& v)override{method(Primitive::Generator,e,v);}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::CandidateHistoryLookupSharedNativeComponents&);
struct Case {
 static constexpr U context=0x300000,other=0x304000,records=0x320000,actor=0x200000,cookie=0xC37A519D,fs=0x12349876;
 Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Common common;Operands operands;Effects effects;fc::CandidateHistoryLookupSharedNativeComponents components;fc::CandidateNativeCallBoundary parent;
 U q,frame,request,entity_result=actor,player_result=0xABCD0080,network_result=3,throw_site{},generator_steps{},generator_calls{},last_phase{},expected_entity_table=0x51000,expected_entity_target=0xE17C000C,expected_actor=actor;
 bool trace;std::vector<U> calls;std::function<void(Primitive,const Entry&,Phase&)> on_return;
 Case(bool t,U requested=5,U count=5,U top=0x6000):cpu(m,{0x1000,0x10000,"authored lookup frames and live aliases"},inputs,278),fp(fpin,278),flags(278),effects(*this),components{common,effects,operands},q(top),frame(top-36),request(requested),trace(t){
  m.map(0x1000,0xF000,0xA5);m.map(0x20000,0x1000);m.map(actor,0x2000);m.map(context,0x8000);m.map(records,0x4000);m.map(0x50000,0x100);m.map(0x51000,0x100);m.map(0x820000,0x300);m.map(0x830000,0x100);m.map(0x48000,0x100);m.map(0x42230000,0x300000);m.map(0x7FFE0000,0x1000,0x7D);
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Ecx,context);cpu.define_register(R::Esp,q);cpu.define_exception_chain_head(fs);m.put(q,requested);parent=cpu.begin_call(0x414002B8,5);
  m.put(0x200A8,0x20);m.put(0x42262700,cookie);m.put(0x4223CA04,0x48000);m.put(0x48018,64);m.put(0x50000,0x51000);m.put(0x5100C,0xE17C000C);m.put(actor,0x820000);m.put(0x820278,0xA278);m.put(actor+8,0x830000);m.put(0x830028,0xA028);seed(context,count);seed(other,count);m.raw(records+1,1)[0]=1;m.raw(records+2*56+1,1)[0]=0x80;m.raw(records+4*56+1,1)[0]=0xFF;flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 void seed(U a,U count){m.put(a+4,3);m.put(a+0xD0C,3);m.put(a+0xEE4,0xD3D3D3D3);m.put(a+0xCE0,3);m.put(a+0xCE4,2);m.put(a+0xCE8,1);m.put(a+0xF3C,records);m.put(a+0xF40,records+count*56);}
 void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::find_candidate_history_with_abi_baseline_ordinary(parent,cpu,fp,flags,components);}
 void normal(U expected){check(cpu.reg(R::Esp).read()==q+4&&cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Edi).read()==0x33333333,"lookup restores four physical saves and its RET4");check(cpu.reg(R::Eax).read()==expected,"native reverse scan returns the expected live record pointer");check(m.peek(frame+0xC)==(cookie^frame),"physical source cookie is bound to actual frame ESP");check(cpu.exception_chain_head()==0xF0000000u+last_phase,"lookup preserves its actual last returned FS0 phase");}
};
U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
void store(const Entry& e,U a,U v){const auto b=bytes(v);e.native().storage.write_bytes(a,b);}
void Effects::method(Primitive kind,const Entry& e,const View& before,U table,U target){const auto call=e.native().call;c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"exact primitive owns its physical CALL return word");if(c.throw_site==call.instruction){store(e,Case::context+0xEFC,0x76543210);throw Failure{};}U eax=0xDEAD0000u|U(call.phase.ordinal),cleanup=0;
 switch(kind){
 case Primitive::Entity:{check(e.reg(R::Ecx).read()==c.operands.token&&table==c.expected_entity_table&&target==c.expected_entity_target&&arg(e,0)==3&&call.return_eip==0x4135F396,"entity call captures current table and post-PUSH target with its actual index formal");U sum=0;for(U off:{0x270u,0x26Cu,0x30u,0x2E8u,0x2BCu,0x23Cu})sum+=c.m.peek(0x7FFE0000+off);for(U off=0x274;off<=0x2B0;off+=4){const U v=c.m.peek(0x7FFE0000+off);for(U n=0;n<4;++n)sum+=(v>>(n*8))&255;}check(word({before.read_field({F::XmmRegister,1},0,4).bytes.data(),4})==sum,"source SIMD integer reduction matches an independent byte-sum oracle");if(c.expected_entity_table+0xC==c.frame-4)check(c.m.peek(c.frame-4)==3,"argument PUSH is visible before its aliased implicit target read");if(c.expected_entity_table+0xC==c.frame-8)check(c.m.peek(c.frame-8)==0x4135F396,"captured target precedes its own aliased CALL return write");eax=c.entity_result;cleanup=4;break;}
 case Primitive::Player:check(e.reg(R::Ecx).read()==c.expected_actor&&table==0x820000&&target==0xA278&&call.return_eip==0x4135F3D4,"actor predicate uses the actual six-byte virtual CALL");eax=c.player_result;break;
 case Primitive::Network:check(e.reg(R::Ecx).read()==c.expected_actor+8&&table==0x830000&&target==0xA028&&call.return_eip==0x4135F3E8,"actor network query captures its actual actor+8 receiver and target");eax=c.network_result;break;
 case Primitive::Generator:check(e.reg(R::Ecx).read()==Case::context+0xCE0&&call.return_eip==0x4135F49A,"named generator receives the real context receiver and five-byte continuation");c.generator_steps=arg(e,0);++c.generator_calls;cleanup=4;break;
 }
 Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=call.entry_esp+4+cleanup;p.gp[U(R::Eax)]=eax;p.fs=0xF0000000u+U(call.phase.ordinal);p.site=call.instruction;if(c.on_return)c.on_return(kind,e,p);p.stack=c.m.regions.at(0x1000);c.inputs.phases.emplace(call.phase.ordinal,std::move(p));c.fpin.phases.emplace(call.phase.ordinal,U(call.phase.ordinal));c.last_phase=U(call.phase.ordinal);
}
}
#define FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE(va,cpu,fp,flags) (::lookup_shared_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define find_candidate_history_with_abi_baseline_ordinary history_lookup_shared_trace_entry
#include "../src/candidate_history_lookup_shared_native.cpp"
#undef find_candidate_history_with_abi_baseline_ordinary
#undef FC_HISTORY_LOOKUP_SHARED_NATIVE_TRACE
namespace lookup_shared_fixture {
void traced(const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::CandidateHistoryLookupSharedNativeComponents& c){fc::history_lookup_shared_trace_entry(call,cpu,fp,flags,c);}
void paths(bool trace){
 for(U residue=0;residue<16;++residue){Case c(trace,5,5,0x6000+residue);c.run();c.normal(Case::records+4*56);check(c.calls==std::vector<U>{0x4135F393,0x4135F3CE,0x4135F3E5}&&c.generator_calls==0,"cached scan uses only three exact virtual primitives");check(c.m.peek(Case::context+0xEE4)==Case::actor,"accepted actor cache is published by source before scanning");}
 {Case c(trace,8);c.run();c.normal(Case::records+4*56);check(c.generator_calls==1&&c.generator_steps==6,"source counts complete3,2,1 segments before the exact generator call");}
 for(U requested:{0u,0xFFFFFFFFu,0x80000000u}){Case c(trace,requested);c.run();c.normal(0);check(c.m.peek(Case::context+0xEE4)==Case::actor,"late nonpositive request still retains the accepted-actor cache");}
 for(U count:{0u,1u,2u,3u,4u,5u}){Case c(trace,5,count);c.run();c.normal(count>=5?Case::records+4*56:count>=3?Case::records+2*56:count?Case::records:0);}
 {Case c(trace);for(U n=0;n<5;++n)c.m.raw(Case::records+n*56+1,1)[0]=0;c.run();c.normal(0);}
 for(U n=0;n<2;++n){Case c(trace);if(n==0)c.entity_result=0;else c.player_result=0xFFFF0000;c.run();c.normal(Case::records+4*56);check(c.m.peek(Case::context+0xEE4)==0,"null entity or false AL publishes literal null actor cache");}
 {Case c(trace);c.m.put(Case::context+0xD0C,0);c.run();c.normal(0);check(c.generator_calls==0,"nonpositive segment divisor skips generator and reverse scanning");}
}
void segmentation(bool trace){
 for(U requested:{1u,2u,3u,4u,5u,6u,7u,8u,17u,32u}){Case c(trace,requested,0);c.run();c.normal(0);const std::array<U,3> lengths{3,2,1};U budget=requested,complete=0,which=0;while(budget>=lengths[which]){budget-=lengths[which];complete+=lengths[which];which=(which+1)%3;}check(c.generator_calls==1&&c.generator_steps==complete,"generator receives only completed segment lengths from an independent cyclic budget oracle");}
 {Case c(trace,8);c.on_return=[&](Primitive kind,const Entry& e,Phase&){if(kind!=Primitive::Generator)return;store(e,Case::context+0xF40,Case::records+8*56);e.native().storage.write_bytes(Case::records+7*56+1,std::array<std::uint8_t,1>{0x80});};c.run();c.normal(Case::records+7*56);check(c.generator_steps==6,"parent rescans actual generator storage updates without a typed generated-history result");}
 {Case c(trace);c.m.put(Case::context+0xF40,Case::records-56);c.run();c.normal(0);check(c.generator_calls==1,"negative wrapped vector extent retains signed bound and scan behavior");}
}
void current_phases(bool trace){
 {Case c(trace);c.run();c.normal(Case::records+4*56);check(c.fpin.acquisitions==0,"source integer SIMD reduction consumes no incoming FP controls, x87 or undefined XMM carriers");const auto v=c.fp.read_field({F::XmmRegister,7},0,4);check(word({v.bytes.data(),4})==0xD0000000u+c.last_phase,"unchanged outgoing XMM7 comes from the actual final primitive phase");}
 {Case c(trace);c.on_return=[](Primitive kind,const Entry&,Phase& p){if(kind==Primitive::Network){p.gp[U(R::Ebx)].reset();p.gp[U(R::Edx)].reset();}};c.run();c.normal(Case::records+4*56);check(std::none_of(c.inputs.reads.begin(),c.inputs.reads.end(),[](const auto& r){return r[0]==0x4135F3E5&&(r[1]==U(R::Ebx)||r[1]==U(R::Edx));}),"unused actual returned EBX/EDX remain lazy before source overwrites or restores them");}
 {Case c(trace);c.on_return=[&](Primitive kind,const Entry& e,Phase& p){if(kind!=Primitive::Network)return;constexpr U next=0x7000;const auto b=e.native().storage.read_bytes(c.frame,0x28);const std::vector<std::uint8_t> image(b.begin(),b.end());e.native().storage.write_bytes(next,image);store(e,next+0xC,Case::cookie^next);p.gp[U(R::Esp)]=next;p.gp[U(R::Esi)]=Case::other;p.gp[U(R::Ebp)]=2;};c.run();check(c.cpu.reg(R::Esp).read()==0x7028&&c.cpu.reg(R::Eax).read()==Case::records&&c.cpu.reg(R::Esi).read()==0x22222222&&c.cpu.reg(R::Ebp).read()==0x44444444,"current returned ESP/ESI/EBP govern cache owner, scan bound, cookie, saved cells and RET4");check(c.m.peek(Case::other+0xEE4)==Case::actor&&c.m.peek(Case::context+0xEE4)==0xD3D3D3D3,"accepted actor is published to the actual returned context before late limits");}
 {Case c(trace,8);c.on_return=[&](Primitive kind,const Entry& e,Phase& p){if(kind!=Primitive::Generator)return;constexpr U next=0x7400;const auto b=e.native().storage.read_bytes(c.frame,0x28);const std::vector<std::uint8_t> image(b.begin(),b.end());e.native().storage.write_bytes(next,image);store(e,next,Case::other);store(e,next+0xC,Case::cookie^next);store(e,Case::other+0xF40,Case::records+3*56);p.gp[U(R::Esp)]=next;p.gp[U(R::Ebp)]=3;p.gp[U(R::Eax)].reset();p.gp[U(R::Esi)].reset();p.gp[U(R::Ecx)].reset();p.gp[U(R::Edx)].reset();};c.run();check(c.cpu.reg(R::Esp).read()==0x7428&&c.cpu.reg(R::Eax).read()==Case::records+2*56,"post-generator source rereads context from current ESP and uses actual returned EBP instead of stale requested/formal values");}
 for(bool push_alias:{false,true}){Case c(trace);const U cell=c.frame-(push_alias?4u:8u);c.expected_entity_table=cell-0xC;c.expected_entity_target=push_alias?3u:0xBEEF1234u;c.m.put(c.operands.token,c.expected_entity_table);c.m.put(cell,0xBEEF1234);c.run();c.normal(Case::records+4*56);check(c.calls.front()==0x4135F393,"aliased target is dispatched by the same actual entity CALL");}
 for(U raw:{0u,1u,0x80u,0xFFFFFF00u,0xFFFFFFFFu}){Case c(trace);c.player_result=raw;c.run();c.normal(Case::records+4*56);check(c.m.peek(Case::context+0xEE4)==((raw&255)?Case::actor:0),"actor predicate branch consumes literal low AL independent of actual returned upper24 bits");}
}
void failures(bool trace){
 {Case c(trace);c.m.put(0x200A8,0x21);rejected([&]{c.run();},"actual PEB guard rejects the opaque alternative");check(c.calls.empty()&&c.operands.sites.empty()&&c.m.peek(c.frame+8)==0x20&&c.flags.read(0x8D5)==0x95,"PEB rejection retains literal comparison and completed local prefix");}
 {Case c(trace);c.operands.missing=true;rejected([&]{c.run();},"missing live interface operand fails at the surviving MOV");check(c.calls.empty()&&c.m.peek(c.frame+8)==0x20,"missing operand issues no virtual call or captured-token fallback");}
 {Case c(trace);c.m.put(Case::actor,0);rejected([&]{c.run();},"null actor table enters its explicit unsupported successor");check(c.calls==std::vector<U>{0x4135F393}&&c.m.peek(Case::context+0xEE4)==0xD3D3D3D3,"table guard precedes player call and accepted actor cache");}
 for(U index:{0u,0xFFFFFFFFu,65u}){Case c(trace);c.network_result=index;rejected([&]{c.run();},"nonpositive or excessive signed network index rejects");check(c.calls.back()==0x4135F3E5&&c.m.peek(Case::context+0xEE4)==0xD3D3D3D3,"network guards retain actual calls before late cache publication");}
 for(U site:{0x4135F393u,0x4135F3CEu,0x4135F3E5u,0x4135F495u}){Case c(trace,8);c.throw_site=site;rejected([&]{c.run();},"exact native primitive failure retains its authored side effect");check(c.calls.back()==site&&c.m.peek(Case::context+0xEFC)==0x76543210,"failing native boundary exposes prefix without later calls or cleanup");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"failed joint invalidates unresolved CPU state");rejected([&]{(void)c.fp.read_field({F::XmmRegister,0},0,4);},"failed joint invalidates unresolved FP state");rejected([&]{(void)c.flags.read(1);},"failed joint invalidates unresolved conditions");}
 for(U prefix=0;prefix<4;++prefix){Case c(trace);c.m.failed=c.frame+0xC;c.m.prefix=prefix;rejected([&]{c.run();},"partial saved-cookie write fails at its committed byte");const auto expected=bytes(Case::cookie^c.frame);for(U n=0;n<4;++n)check(c.m.raw(c.frame+0xC+n,1)[0]==(n<prefix?expected[n]:0xA5),"cookie initialization exposes exactly its written prefix");check(c.calls.empty()&&c.common.count==0,"cookie store failure precedes fixed-page and PEB work");}
 {Case c(trace);c.m.missing=0x5100C;rejected([&]{c.run();},"missing implicit entity target fails before CALL");check(c.calls.empty()&&c.cpu.reg(R::Esp).read()==c.frame-4&&c.m.peek(c.frame-4)==3,"target failure preserves real argument PUSH without own return store");}
 {Case c(trace,8);bool changed=false;c.m.before_read=[&](U a,U){if(!changed&&a==c.frame+4){changed=true;c.m.put(a,0);}};rejected([&]{c.run();},"actual zero IDIV divisor rejects before producing quotient or remainder");check(c.generator_calls==0&&c.cpu.reg(R::Eax).read()==1&&c.cpu.reg(R::Edx).read()==0&&c.cpu.reg(R::Esi).read()==3,"divide fault retains current pre-IDIV registers and completed segment prefix");}
 {Case c(trace);c.on_return=[&](Primitive kind,const Entry& e,Phase&){if(kind==Primitive::Network)store(e,c.frame+0xC,0);};rejected([&]{c.run();},"direct shared cookie source rejects an altered saved cookie");check(c.cpu.reg(R::Esp).read()==c.frame-4&&c.m.peek(c.frame-4)==0x4135F4ED&&c.m.peek(Case::context+0xEE4)==Case::actor,"cookie failure retains actual nested CALL and accepted actor cache before POPs");}
 {Case c(trace);c.m.put(c.q-4,0xBADD0000);rejected([&]{c.run();},"closed RET mismatch fails after the physical epilogue");check(c.cpu.reg(R::Eax).read()==Case::records+4*56&&c.cpu.reg(R::Esi).read()==0x22222222&&c.cpu.reg(R::Ebp).read()==0x44444444,"return-cell failure retains source result and completed saved-register POPs");}
 {Case c(trace);auto forged=c.parent;++forged.phase.ordinal;rejected([&]{fc::find_candidate_history_with_abi_baseline_ordinary(forged,c.cpu,c.fp,c.flags,c.components);},"forged boundary rejects before prologue");check(c.m.writes.empty(),"invalid call identity writes no frame or context prefix");}
 {Case c(trace);c.run();rejected([&]{c.run();},"closed lookup boundary cannot be reused");}
}

}
int main(){using namespace lookup_shared_fixture;try{for(bool trace:{false,true}){paths(trace);segmentation(trace);current_phases(trace);failures(trace);}check(coverage.size()==278,"all 278 selected lookup rows are reached through actual entry");check(coverage.size()==278,"all 278 selected lookup rows are reached from the actual entry");std::ofstream out("history-lookup-shared-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"shared lookup: "<<checks<<" checks passed; "<<coverage.size()<<" of278 rows\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<" after "<<checks<<" checks\n";return 1;}}
