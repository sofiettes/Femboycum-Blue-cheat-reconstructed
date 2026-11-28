#include "fc/candidate_entry_test_shared_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "ucomiss_fixture_fp.hpp"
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
namespace entry_test_shared_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
using F=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;
std::size_t checks{};std::set<U> coverage,context_rows;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
struct Failure final:std::runtime_error{explicit Failure(const std::string& why="authored shared History failure"):std::runtime_error(why){}};
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const Failure&){hit=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
std::array<std::uint8_t,4> bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
U word(std::span<const std::uint8_t> b){if(b.size()!=4)throw Failure{};U value=0;for(U n=0;n<4;++n)value|=U(b[n])<<(n*8);return value;}
U bits(float value){return std::bit_cast<U>(value);}
struct Memory final:fc::CandidateStorageEffects {
    std::map<U,std::vector<std::uint8_t>> regions;std::map<U,U> reads,writes;std::vector<std::array<U,2>> read_runs;
    std::optional<U> missing,short_at,failed;U prefix{};std::function<void(U,U)> before_read;
    void map(U a,U count,std::uint8_t value=0){if(!regions.emplace(a,std::vector<std::uint8_t>(count,value)).second)throw Failure{};}
    std::span<std::uint8_t> raw(U a,U n){auto p=regions.upper_bound(a);if(p==regions.begin())throw Failure("unmapped History address "+std::to_string(a));--p;if(W(a)+n>W(p->first)+p->second.size())throw Failure("short History region at "+std::to_string(a));return std::span(p->second).subspan(a-p->first,n);}
    std::span<std::uint8_t> bind_bytes(U,U)override{throw Failure("unexpected legacy mutable binding");}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{++reads[a];read_runs.push_back({a,n});if(before_read)before_read(a,n);if(missing&&W(a)<=*missing&&W(*missing)<W(a)+n)throw Failure{};const auto b=raw(a,n);return short_at==a?b.first(n-1):b;}
    void write_bytes(U a,std::span<const std::uint8_t> b)override{++writes[a];const auto dst=raw(a,U(b.size()));for(U n=0;n<b.size();++n){if(failed==a&&n==prefix)throw Failure{};dst[n]=b[n];}}
    U allocate_41da7b7c(U)override{throw Failure{};}void copy_4200c9a0(U,U,U)override{throw Failure{};}void dispose_41da7be5(U,U)override{throw Failure{};}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    void put(U a,U value){const auto b=bytes(value);std::memcpy(raw(a,4).data(),b.data(),4);}U peek(U a){return word(raw(a,4));}
};
struct Phase{std::array<std::optional<U>,8> gp;std::vector<std::uint8_t> stack;U fs{},site{};};
struct Inputs final:fc::CandidateNativeAbiInputs {
    std::map<W,Phase> phases;std::vector<std::array<U,2>> reads;std::optional<U> missing_stack;
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{reads.push_back({phases.at(p.ordinal).site,U(r)});if(!phases.at(p.ordinal).gp[U(r)])throw Failure("unavailable actual History GP");return *phases.at(p.ordinal).gp[U(r)];}
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{if(a<0x1000||W(a)+n>0x10000||(missing_stack&&W(a)<=*missing_stack&&*missing_stack<W(a)+n))throw Failure{};return std::span(phases.at(p.ordinal).stack).subspan(a-0x1000,n);}
    U exception_chain_head_at_entry()override{throw Failure{};}U exception_chain_head_after_call(fc::CandidateNativeCallPhase p)override{return phases.at(p.ordinal).fs;}
};
struct FpInputs final:fc::CandidateNativeFpInputs {
    std::array<std::uint8_t,16> scratch{};std::map<W,U> phases;U acquisitions{};bool incoming_xmm_forbidden=true;
    std::span<const std::uint8_t> value(U phase,Key k,U o,U n){++acquisitions;U v=0;if(k.field==F::Mxcsr)v=0x1F80;else if(k.field==F::XmmRegister)v=0xD0000000u+phase;else throw Failure("History acquired unused x87 field");for(U j=0;j<16;++j)scratch[j]=std::uint8_t(v>>((j%4)*8));if(o+n>16)throw Failure{};return {scratch.data()+o,n};}
    std::span<const std::uint8_t> bytes_at_entry(Key k,U o,U n)override{if(incoming_xmm_forbidden&&k.field==F::XmmRegister)throw Failure("source acquired unused incoming XMM");return value(0,k,o,n);}
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase p,Key k,U o,U n)override{return value(phases.at(p.ordinal),k,o,n);}
};
struct Common final:fc::CandidateEntryCollectionEffects {
    U count{};fc::CandidateCollectionCallFrame frame_for_call(U,U,U)override{throw Failure{};}U thread_epoch(U)override{throw Failure{};}U peb_object()override{++count;return 0x20000;}
    U actor_index_virtual28(U)override{throw Failure{};}U integer_virtual34(U)override{throw Failure{};}U float_virtual30_return_bits(U)override{throw Failure{};}U context_41343b20(U)override{throw Failure{};}U history_index_413341e0(U,U)override{throw Failure{};}U history_4135f0e0(U,U)override{throw Failure{};}U fallback_414f2d80_eax()override{throw Failure{};}void format_41bc0660(U,U,U,U)override{throw Failure{};}void fill_4200cf20(U,std::uint8_t,U)override{throw Failure{};}
};
struct Data final:fc::CandidateEntryStateNativeData{std::vector<U> sites;U tls_array_word_for_fs2c_load(U a)override{sites.push_back(a);return 0x44000;}};
struct Operands final:fc::WrapperInstructionOperands{bool missing{};std::vector<U> sites;U instruction_operand_word(U cell)override{sites.push_back(cell);if(cell!=0x41400188||missing)throw Failure{};return 0x50000;}};
struct Case;
enum class Primitive{Index,Lookup,Time,Entity,Player,ActorIndex,Integer,Formatter,Copy,Process,Header,Footer,Atexit};
struct Effects final:fc::CandidateEntryTestSharedNativeEffects,fc::CandidateResourceCrtNativeEffects {
 Case& c;explicit Effects(Case& v):c(v){};void method(Primitive,const Entry&,const View&,U table=0,U target=0);
 void adjust_history_index_413341e0(const Entry& e,const View& v)override{method(Primitive::Index,e,v);}void find_history_4135f0e0(const Entry& e,const View& v)override{method(Primitive::Lookup,e,v);}void time_414f2d80(const Entry& e,const View& v)override{method(Primitive::Time,e,v);}void process_matrices_41b6d170(const Entry& e,const View& v)override{method(Primitive::Process,e,v);}void formatter_41bc0660(const Entry& e,const View& v)override{method(Primitive::Formatter,e,v);}void copy_4200c9a0(const Entry& e,const View& v)override{method(Primitive::Copy,e,v);}void register_atexit_41da7e9b(const Entry& e,const View& v)override{method(Primitive::Atexit,e,v);}
 void entity_list_virtual0c_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Entity,e,v,t,p);}void actor_virtual278_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Player,e,v,t,p);}void actor_index_virtual28_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::ActorIndex,e,v,t,p);}void integer_virtual34_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Integer,e,v,t,p);}
 void thread_header_41da7c6a(const Entry& e,const View& v)override{method(Primitive::Header,e,v);}void thread_footer_41da7ce4(const Entry& e,const View& v)override{method(Primitive::Footer,e,v);}
};
struct Backend final:fc::CandidateNativeFpInstructionBackend {
 fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;fc::fixtures::UcomissFixtureFp compare;
 std::vector<fc::CandidateNativeFpInstruction> requests;
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const fc::CandidateNativeFpInstruction& r,const View& v)override{requests.push_back(r);if(r.opcode==fc::CandidateNativeFpOpcode::Ucomiss)return compare.prepare_instruction(r,v);if(r.opcode==fc::CandidateNativeFpOpcode::Addss)return scalar.prepare_instruction(r,v);return ordinary.prepare_instruction(r,v);}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::CandidateEntryTestSharedNativeComponents&);
struct Case {
 static constexpr U record=0x100000,actor=0x200000,context=0x300000,history=0x320000,ring=0x330000,fs=0x12349876;
 Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Common common;Data data;Operands operands;Effects effects;Backend numeric;fc::CandidateEntryTestSharedNativeComponents components;fc::CandidateNativeCallBoundary parent;
 U q,s,bp,frame,entity_result=actor,actor_index=1,player_al=1,index_result=0,lookup_result=history,time=7,integer_result=0,throw_site{},last_phase{},copy_count{},process_count{},origin_property=0x150,studio_property=0x178;
 bool trace,skip_header{},repopulate=true;std::set<U> skip_headers;std::vector<U> calls,state_words;std::vector<std::array<U,4>> copies;std::vector<std::string> strings;std::function<void(Primitive,const Entry&,Phase&)> on_return;
 Case(bool t,U top=0x6000,U caller=0x413F3B50):cpu(m,{0x1000,0x10000,"authored EntryTest physical and redirected frames"},inputs,738),fp(fpin,738),flags(738),effects(*this),components{common,data,effects,effects,operands,numeric},q(top),s(top-4),bp(top-8),frame(((top-20)&~15u)-0x100),trace(t){
  m.map(0x1000,0xF000,0xA5);m.map(0x20000,0x1000);m.map(0x44000,0x100);m.map(0x45000,0x100);m.map(0x48000,0x100);m.map(0x50000,0x100);m.map(0x51000,0x100);m.map(0x52000,0x100);m.map(0x60000,0x1000);m.map(0x90000,0x100);m.map(0x91000,0x100);m.map(0x92000,0x100);m.map(0x95000,0x100);m.map(0x95100,0x100);m.map(record,0xF100);m.map(actor,0x1000);m.map(context,0x12000);m.map(history,0x1000);m.map(ring,0x100);m.map(0x820000,0x300);m.map(0x830000,0x100);m.map(0x7FFE0000,0x1000);m.map(0x42230000,0x300000);
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Ecx,record);cpu.define_register(R::Esp,q);cpu.define_exception_chain_head(fs);m.put(q,bits(3));m.put(q+4,1);parent=cpu.begin_call(caller,5);
  m.put(0x200A8,0x20);m.put(0x424B004C,context);m.put(0x424F45B0,context);m.put(0x424B1C98,0x60000);m.raw(0x60008,1)[0]=1;m.raw(0x60009,1)[0]=1;m.put(0x424B1C74,10);m.put(0x424F4B7C,0);m.put(context+0x10930,0);m.put(context+0x4C,9);m.put(context+0xB0,0);m.put(context+0xA4,ring);m.put(context+0xA8,2);m.put(context+0xAC,3);m.put(ring+4,history);
  m.put(0x50000,0x51000);m.put(0x5100C,0xE17C000C);m.put(actor,0x820000);m.put(0x820278,0xA278);m.put(actor+8,0x830000);m.put(0x830028,0xA028);m.put(0x4223CA04,0x48000);m.put(0x48018,64);m.put(0x48020,bits(.25f));m.put(0x42501CA4,0);m.put(0x42241C4C,0);
  m.put(record+0x3C,0);m.put(record+0xB4,0x7FFFFFFF);m.put(record+0xB8,0xBADC0FFE);m.put(record+0xB0,0xE0);for(U n=0;n<3;++n)m.put(record+n*4,bits(float(n+1)));m.put(record+0x38,bits(4));
  for(U bank=0;bank<5;++bank)for(U n=0;n<0x1800/4;++n)m.put(record+0xC0+bank*0x1800+n*4,0xA0000000u+bank*0x10000+n);
  m.put(history,0xFE);for(U n=0;n<12;++n)m.put(history+8+n*4,bits(float(n+1)));m.put(history+0x20,bits(4));m.put(history+0x90,bits(4));
  m.put(0x42518540,3);m.put(0x4400C,0x45000);m.put(0x45008,0);m.put(0x42500674,0);m.put(0x42500650,0x150);m.put(actor+0x158,bits(11));m.put(0x424B03A8,0);m.put(0x424B1C50,0);m.put(0x424F4AE8,0x180);m.put(actor+0x180,0);seed();flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 void seed(){m.put(0x424F4B04,0x90000);m.put(0x424F4B08,0x90058);m.put(0x424F4B0C,0x90058);for(U n=0;n<88;++n)m.raw(0x90000+n,1)[0]=0;for(U n=0;n<2;++n){const U row=0x90000+n*44;m.put(row,n?0xBF9A8BCF:0x72822E7F);m.put(row+0x10,n?0x92000:0x91000);m.put(row+0x14,n?0x92008:0x91008);}m.put(0x91000,0xAF16F14C);m.put(0x91004,0x95000);m.put(0x9502C,origin_property);m.put(0x92000,0xB8BC46D7);m.put(0x92004,0x95100);m.put(0x9512C,studio_property);}
 void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::candidate_entry_test_with_abi_baseline_ordinary(parent,cpu,fp,flags,components);}
 void normal(){check(cpu.reg(R::Esp).read()==q+8&&cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Edi).read()==0x33333333,"EntryTest restores four physical saves and RET8");check(cpu.exception_chain_head()==fs,"EntryTest restores its actual saved FS0 word");}
};
U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
void store(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
void Effects::method(Primitive kind,const Entry& e,const View&,U table,U target){
 const auto call=e.native().call;c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"EntryTest exact physical CALL continuation");if(c.throw_site==call.instruction){store(e,Case::record+0xBC,0x76543210);throw Failure{};}U cleanup=0,eax=0xDEAD0000u|U(call.phase.ordinal);
 switch(kind){
 case Primitive::Index:check(arg(e,0)==1&&arg(e,1)==c.m.peek(Case::record+0x3C),"index helper receives two actual physical formals");eax=c.index_result;break;
 case Primitive::Lookup:check(e.reg(R::Ecx).read()==Case::context&&arg(e,0)==c.index_result,"lookup consumes current native index and context");eax=c.lookup_result;cleanup=4;break;
 case Primitive::Time:eax=c.time;break;
 case Primitive::Entity:check(e.reg(R::Ecx).read()==0x50000&&table==0x51000&&target==0xE17C000C,"actual entity target and receiver captured before CALL");eax=c.entity_result;cleanup=4;break;
 case Primitive::Player:check(e.reg(R::Ecx).read()==Case::actor&&table==0x820000&&target==0xA278,"actual player virtual278 target");eax=0xABCD0000u|c.player_al;break;
 case Primitive::ActorIndex:check(e.reg(R::Ecx).read()==Case::actor+8&&table==0x830000&&target==0xA028,"actor network receiver is the actual actor+8");eax=c.actor_index;break;
 case Primitive::Integer:check(e.reg(R::Ecx).read()==0x52000&&table==0x51000&&target==0xA034&&call.return_eip==0x414003E5,"integer register CALL keeps captured table/target and two-byte continuation");eax=c.integer_result;break;
 case Primitive::Copy:{const U to=arg(e,0),from=arg(e,1),count=arg(e,2);check(count<=0x1800,"bounded authored matrix copy extent");const auto b=e.native().storage.read_bytes(from,count);const std::vector<std::uint8_t> image(b.begin(),b.end());e.native().storage.write_bytes(to,image);c.copies.push_back({call.instruction,to,from,count});++c.copy_count;break;}
 case Primitive::Process:{check(e.reg(R::Ecx).read()==Case::actor&&arg(e,1)==0x7FF00&&arg(e,2)==c.frame+0x90,"matrix child receives real actor/mask/state pointer");const auto b=e.native().storage.read_bytes(arg(e,2),48);if(c.state_words.empty())for(U n=0;n<12;++n)c.state_words.push_back(word(b.subspan(n*4,4)));store(e,arg(e,0),0xB0000000u+(++c.process_count));cleanup=12;break;}
 case Primitive::Header:store(e,arg(e,0),c.skip_header||c.skip_headers.contains(arg(e,0))?0:0xFFFFFFFF);break;
 case Primitive::Footer:store(e,arg(e,0),0);if(arg(e,0)==0x424B1C50&&c.repopulate)c.seed();break;
 case Primitive::Atexit:check(arg(e,0)==0x412E8B30,"actual shared property cleanup registration");break;
 case Primitive::Formatter:for(U n=0;n<4;++n){const auto b=e.native().storage.read_bytes(arg(e,n),n?32u:16u);const auto end=std::find(b.begin(),b.end(),std::uint8_t{0});check(end!=b.end(),"formatter receives a complete bounded NUL string");c.strings.emplace_back(reinterpret_cast<const char*>(b.data()),std::size_t(end-b.begin()));}store(e,0x424F4AE8,0x180);break;
 }
 Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=call.entry_esp+4+cleanup;p.gp[U(R::Eax)]=eax;p.fs=0xF0000000u+U(call.phase.ordinal);p.site=call.instruction;if(c.on_return)c.on_return(kind,e,p);p.stack=c.m.regions.at(0x1000);c.inputs.phases.emplace(call.phase.ordinal,std::move(p));c.last_phase=U(call.phase.ordinal);c.fpin.phases.emplace(call.phase.ordinal,c.last_phase);
}
}
#define FC_ENTRY_TEST_SHARED_NATIVE_TRACE(va,cpu,fp,flags) (::entry_test_shared_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define candidate_entry_test_with_abi_baseline_ordinary fixture_entry_test_shared
#include "../src/candidate_entry_test_shared_native.cpp"
#undef candidate_entry_test_with_abi_baseline_ordinary
#undef FC_ENTRY_TEST_SHARED_NATIVE_TRACE
namespace entry_test_shared_fixture {
void traced(const fc::CandidateNativeCallBoundary& p,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::CandidateEntryTestSharedNativeComponents& c){fc::fixture_entry_test_shared(p,cpu,fp,flags,c);}
void selected_shuffle_lanes(){
 struct Lanes final:fc::CandidateNativeFpInputs {
  std::array<std::uint8_t,4> scratch{};std::vector<std::array<U,3>> reads;bool fail_selected{};
  std::span<const std::uint8_t> bytes_at_entry(Key key,U offset,U count)override{reads.push_back({key.index,offset,count});if(key.field!=F::XmmRegister||(key.index!=0&&key.index!=2)||(offset!=0&&offset!=8)||count!=4||(fail_selected&&key.index==2&&offset==8))throw Failure("unavailable shuffle lane");scratch=bytes((key.index?0xB0000000u:0xA0000000u)+offset/4);return scratch;}
  std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase,Key,U,U)override{throw Failure{};}
 } input;
 fc::CandidateNativeFpState fp(input,0x73822);fc::CandidateNativeConditionState flags(0x73822);flags.apply({0x8D5,0x895,0});
 fc::entry_test_shuffle_lanes(fp,0,2,0x22);const auto result=fp.read_field({F::XmmRegister,0},0,16);
 constexpr std::array<U,4> expected{0xA0000002,0xA0000000,0xB0000002,0xB0000000};for(U n=0;n<4;++n)check(word({result.bytes.data()+n*4,4})==expected[n],"SHUFPS selected lanes have independent literal ordering");
 check(input.reads==std::vector<std::array<U,3>>{{0,8,4},{0,0,4},{2,8,4},{2,0,4}},"SHUFPS leaves all unavailable unselected bytes unconsumed");check(flags.read(0x8D5)==0x895,"pure shuffle preserves integer conditions");
 Lanes failed;failed.fail_selected=true;fc::CandidateNativeFpState failed_fp(failed,0x73823);rejected([&]{fc::entry_test_shuffle_lanes(failed_fp,0,2,0x22);},"missing selected lane rejects before destination publication");const auto low=failed_fp.read_field({F::XmmRegister,0},0,4);check(word({low.bytes.data(),4})==0xA0000000,"failed shuffle retains original destination low lane");
}
void warm(bool trace){Case c(trace);c.run();c.normal();check(c.cpu.reg(R::Eax).read()==0xDEAD0001&&c.process_count==5&&c.copy_count==5,"full source preserves upper24 on true MOV AL,1 and processes all five banks");check(c.m.peek(Case::record+0xB4)==10&&c.m.peek(Case::record+0xB8)==9,"source publishes current actual generation values");}
void cold(bool trace){
 for(bool studio:{false,true})for(bool shared:{false,true})for(bool skip_shared:{false,true}){Case c(trace);const U guard=studio?0x424B03A8u:0x42500674u;c.m.put(guard,1);c.m.put(0x424B1C50,shared?1:0);if(skip_shared)c.skip_headers.insert(0x424B1C50);c.run();c.normal();check(c.process_count==5&&c.m.peek(studio?0x424F4AE8u:0x42500650u)==(studio?0x180u:0x150u),"cold property source rejoins all five real matrix routes");}
 for(U guard:{0x424B03A8u,0x42500674u}){Case c(trace);c.m.put(guard,1);c.skip_header=true;c.run();c.normal();check(c.copy_count==5,"outer CRT header zero follows actual skip edge");}
 {Case c(trace);c.m.put(0x424F4AE8,0);c.run();c.normal();check(c.strings==std::vector<std::string>{"%s %s %s is 0\n","m_pStudioHdr","DT_BaseAnimating","m_hLightingOrigin"},"formatter receives four full source-decoded strings");}
}
void corridors(bool trace){
 for(U flags:{0u,0x20u,0x40u,0x80u,0xE0u,0x100u,0x120u}){Case c(trace);c.m.put(Case::record+0xB0,flags);c.run();c.normal();const U count=1+((flags&0x20)?2u:0u)+((flags&0x40)?1u:0u)+((flags&0xA0)==0xA0?1u:0u);check(c.copy_count==count&&c.process_count==count,"literal low-byte bank flags choose independent copy/process counts");}
 for(U n=0;n<5;++n){Case c(trace);if(n==0)c.entity_result=0;if(n==1)c.player_al=0;if(n==2)c.m.put(0x424F45B0,0);if(n==3)c.index_result=0xFFFFFFFF;if(n==4)c.lookup_result=0;c.run();c.normal();check(c.cpu.reg(R::Eax).read()==0&&c.process_count==0,"false source corridors define complete EAX without matrix work");}
 {Case c(trace);c.m.put(Case::record+0xB4,10);c.m.put(Case::record+0xB8,9);c.run();c.normal();check(c.process_count==0&&c.cpu.reg(R::Eax).read()==0,"unchanged current generation returns false before index helper");}
 for(U context_count:{0u,1u})for(bool equal:{false,true}){Case c(trace);c.m.put(Case::context+0xB0,context_count);c.m.put(Case::history+0x90,bits(equal?4.f:5.f));c.run();c.normal();check(c.state_words[4]==bits(context_count&&!equal?6.f:11.f),"context ring equality selects literal current state field");}
 for(bool virtual_call:{false,true})for(bool equal:{false,true}){Case c(trace);if(virtual_call){c.m.put(0x42501CA4,0x52000);c.m.put(0x52000,0x51000);c.m.put(0x51034,0xA034);c.integer_result=1;}else c.m.put(0x42241C4C,1);c.m.put(Case::history+0x20,bits(equal?4.f:5.f));c.run();c.normal();check(c.state_words[4]==bits(equal?11.f:3.f)&&c.state_words[3]==bits(equal?12.f:7.f),"actual integer gate and UCOMISS select literal parent/history state");}
 {Case c(trace);c.m.put(c.q+4,0xAABBCC00);c.run();c.normal();check(c.state_words[1]==bits(1.75f),"actual option low byte selects real time conversion and interval product");}
 for(U count:{0u,3u,127u,128u,129u}){Case c(trace);c.m.put(Case::actor+0x180,0x52000);c.m.put(0x52000,0x51000);c.m.put(0x5109C,count);c.run();c.normal();check(c.copies[0][3]==std::min(count,128u)*48,"signed cap and integer shifts preserve actual matrix extent");}
}
void failures_and_current_phases(bool trace){
 {Case c(trace);c.m.put(Case::record+0x3C,65);rejected([&]{c.run();},"unsigned record index65 ordinary guard");check(c.calls.empty(),"record index guard precedes actual external CALL");}
 {Case c(trace);c.m.put(0x200A8,0x21);rejected([&]{c.run();},"actual PEB checksum guard");check(c.calls.empty()&&c.operands.sites.empty(),"PEB failure precedes required interface operand and virtual target");}
 {Case c(trace);c.operands.missing=true;rejected([&]{c.run();},"missing reached interface operand");check(c.operands.sites==std::vector<U>{0x41400188},"only the surviving wrapper literal is consumed");}
 {Case c(trace);c.m.put(Case::actor,0);rejected([&]{c.run();},"actual zero actor table ordinary guard");check(c.calls.size()==1,"table guard precedes player virtual CALL");}
 for(U index:{0u,0xFFFFFFFFu,65u}){Case c(trace);c.actor_index=index;rejected([&]{c.run();},"nonpositive or excessive actor index ordinary guard");check(c.calls.back()==0x4140020D&&c.process_count==0,"actor index guards retain only actual preceding calls");}
 for(bool studio:{false,true})for(U raw:{0u,0x12000u,0xFFFFFF00u,0xFFFFFFFFu,0x12001u,0xFFFFFEFFu}){Case c(trace);const U cache=studio?0x424F4AE8u:0x42500650u;const U guard=studio?0x424B03A8u:0x42500674u;c.m.put(guard,1);if(studio)c.studio_property=raw;else c.origin_property=raw;c.seed();c.throw_site=studio?0x41400ACEu:0x41400A16u;const U old=c.m.peek(cache);rejected([&]{c.run();},"property guard or exact footer failure is explicit");const bool allowed=raw<=0x12000||raw>=0xFFFFFF00;check(c.m.peek(cache)==(allowed?raw+(studio?8u:0u):old),"signed/wrapped offset guard precedes exact cache publication");check(c.m.peek(Case::record+0xBC)==(allowed?0x76543210u:0u),"only supported property offsets reach actual footer boundary");}
 {Case c(trace);c.inputs.missing_stack=c.q+5;c.run();c.normal();check(c.process_count==5,"actual option byte leaves upper24 of its formal lazy");}
 {Case c(trace);c.on_return=[&](Primitive,const Entry& e,Phase& p){if(e.native().call.instruction!=0x4140020D)return;const auto b=e.native().storage.read_bytes(c.frame,0x100);const std::vector<std::uint8_t> image(b.begin(),b.end());c.frame=0x7000;e.native().storage.write_bytes(c.frame,image);store(e,c.frame+0xF0,0xBEEFC0DE);p.gp[U(R::Esi)]=c.frame;p.gp[U(R::Esp)]=0x6F00;};c.run();check(c.cpu.reg(R::Esp).read()==c.q+8&&c.cpu.exception_chain_head()==0xBEEFC0DE&&c.copy_count==5,"independently returned ESI/ESP own locals, native calls and final saved FS0");}
 {Case c(trace);c.on_return=[&](Primitive,const Entry& e,Phase& p){if(e.native().call.instruction!=0x4140020D)return;constexpr U next=0x7400;store(e,next-12,0x11223344);store(e,next-8,0x22334455);store(e,next-4,0x33445566);store(e,next,0x44556677);store(e,next+4,c.parent.return_eip);store(e,next+8,bits(6));store(e,next+12,1);p.gp[U(R::Ebp)]=next;p.gp[U(R::Esp)]=0x7300;};c.run();check(c.cpu.reg(R::Esp).read()==0x7410&&c.cpu.reg(R::Esi).read()==0x11223344&&c.cpu.reg(R::Edi).read()==0x22334455&&c.cpu.reg(R::Ebx).read()==0x33445566&&c.cpu.reg(R::Ebp).read()==0x44556677,"current returned EBP owns physical input formals, four POPs and RET8");check(c.state_words[1]==bits(6),"state consumes actual redirected parent value formal");}
 {Case c(trace);c.on_return=[](Primitive,const Entry& e,Phase& p){if(e.native().call.instruction==0x41400980)p.gp[U(R::Eax)].reset();};c.run();c.normal();check(c.cpu.reg(R::Eax).read_masked(0xFF)==1,"true MOV AL1 defines only the actually written low byte");rejected([&]{(void)c.cpu.reg(R::Eax).read();},"unavailable upper24 remains lazy through native return");}
 for(U site:{0x414001B9u,0x414001F7u,0x4140020Du,0x414002A4u,0x414002B8u,0x41400390u,0x41400812u,0x4140086Bu,0x41400892u,0x41400991u,0x41400A16u,0x41400ACEu,0x41400B1Bu}){Case c(trace);if(site==0x41400390)c.m.put(c.q+4,0);if(site==0x41400812)c.m.put(0x424F4AE8,0);if(site==0x41400991||site==0x41400A16)c.m.put(0x42500674,1);if(site>=0x41400A7F){c.m.put(0x424B03A8,1);c.m.put(0x424B1C50,1);}if(site==0x41400B1B)c.m.put(0x42500674,1);c.throw_site=site;rejected([&]{c.run();},"exact named child failure retains its actual prefix");check(c.calls.back()==site&&c.m.peek(Case::record+0xBC)==0x76543210,"failed actual child side effect persists without later calls");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"failed joint call invalidates unresolved GP state");rejected([&]{(void)c.fp.read_field({F::XmmRegister,0},0,4);},"failed joint call invalidates unresolved FP state");}
 for(U prefix=0;prefix<4;++prefix){Case c(trace);c.m.failed=c.frame+0xF4;c.m.prefix=prefix;rejected([&]{c.run();},"partial native handler store");const auto expected=bytes(0x413F80E0);for(U n=0;n<4;++n)check(c.m.raw(c.frame+0xF4+n,1)[0]==(n<prefix?expected[n]:0xA5),"handler writes expose only committed prefix");check(c.cpu.exception_chain_head()==Case::fs&&c.calls.empty(),"handler failure precedes FS0 installation and all external calls");}
 {Case c(trace);auto forged=c.parent;++forged.phase.ordinal;rejected([&]{fc::candidate_entry_test_with_abi_baseline_ordinary(forged,c.cpu,c.fp,c.flags,c.components);},"forged actual boundary rejects before prologue");check(c.m.writes.empty(),"forged boundary writes no frame prefix");}
 {Case c(trace);c.run();rejected([&]{c.run();},"closed EntryTest boundary cannot be reused");}
}
}
int main(){using namespace entry_test_shared_fixture;try{selected_shuffle_lanes();for(bool trace:{false,true}){warm(trace);cold(trace);corridors(trace);failures_and_current_phases(trace);}check(coverage.size()==738,"all738 selected EntryTest rows reached through actual public entry");std::ofstream out("entry-test-shared-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"shared EntryTest: "<<checks<<" checks passed; "<<coverage.size()<<" of738 rows\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<" after "<<checks<<" checks\n";return 1;}}
