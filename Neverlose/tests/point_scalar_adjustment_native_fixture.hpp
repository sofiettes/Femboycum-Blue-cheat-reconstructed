#pragma once
#include "point_scalar_adjustment_native_test_access.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "native_fld32_fixture.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <vector>
namespace adjustment_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;using Field=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;using Bytes=fc::CandidateNativeFpBytes;using Op=fc::CandidateNativeFpOpcode;using Request=fc::CandidateNativeFpInstruction;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
inline std::size_t checks{},public_entries{},trace_entries{},applied_source_bytes{},idempotent_prefixes{},discriminative_prefixes{};inline std::set<U> reached;
inline void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
struct Failure:std::runtime_error{Failure():std::runtime_error("authored reached adjustment input/effect failure") {}};
template<class F>void rejected(F&& fn,const char* why){bool caught=false;try{fn();}catch(const std::exception&){caught=true;}check(caught,why);}
inline std::array<std::uint8_t,4> bytes(U n){return {static_cast<std::uint8_t>(n),static_cast<std::uint8_t>(n>>8),static_cast<std::uint8_t>(n>>16),static_cast<std::uint8_t>(n>>24)};}
inline U word(std::span<const std::uint8_t> b){if(b.size()!=4)throw Failure{};U n=0;for(U i=0;i<4;++i)n|=U(b[i])<<(i*8u);return n;}
struct Region{U address;std::vector<std::uint8_t> data;};
struct Read{U address,width,occurrence;bool binding;};
struct Write{U address,occurrence;std::vector<std::uint8_t> value;U applied;bool effect;U prior_reads;};
struct Backing final:fc::CandidateStorageEffects {
 std::vector<Region> regions{{0,std::vector<std::uint8_t>(0x10000,0xA5)},{0x40000,std::vector<std::uint8_t>(0x60000,0xA5)},{0x42060000,std::vector<std::uint8_t>(0x20000,0xA5)},{0x424B0000,std::vector<std::uint8_t>(0x40000,0xA5)},{0x424F0000,std::vector<std::uint8_t>(0x70000,0xA5)}};
 std::vector<Read> reads;std::vector<Write> writes;std::map<U,U> read_count,write_count;std::optional<std::pair<U,U>> short_read,failed_write;U short_count{},write_prefix{};bool binding{},effect{};std::optional<std::pair<U,U>> phase_import;
 std::function<void(U,U)> before_read;std::function<void(U)> after_write;
 std::span<std::uint8_t> bind_bytes(U a,U n)override{for(auto& r:regions)if(W(a)>=r.address&&W(a)+n<=W(r.address)+r.data.size())return {r.data.data()+(a-r.address),n};throw Failure{};}
 std::span<const std::uint8_t> read_bytes(U a,U n)override{const U occurrence=++read_count[a];reads.push_back({a,n,occurrence,binding});if(before_read)before_read(a,n);const auto b=bind_bytes(a,n);return short_read==std::pair{a,occurrence}?b.first(std::min(n,short_count)):b;}
 void write_bytes(U a,std::span<const std::uint8_t> v)override{
  if(phase_import){check(*phase_import==std::pair{a,static_cast<U>(v.size())},"actual phase imports exactly captured bytes");phase_import.reset();std::copy(v.begin(),v.end(),bind_bytes(a,static_cast<U>(v.size())).begin());return;}
  const U occurrence=++write_count[a];writes.push_back({a,occurrence,{v.begin(),v.end()},0,effect,read_count[a]});const auto index=writes.size()-1;auto target=bind_bytes(a,static_cast<U>(v.size()));
  for(U i=0;i<v.size();++i){if(failed_write==std::pair{a,occurrence}&&i==write_prefix)throw Failure{};target[i]=v[i];++writes[index].applied;if(!effect)++applied_source_bytes;}
  if(after_write)after_write(a);
 }
 U allocate_41da7b7c(U)override{throw Failure{};}void copy_4200c9a0(U,U,U)override{throw Failure{};}void dispose_41da7be5(U,U)override{throw Failure{};}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
 void put(U a,U n){const auto b=bytes(n);std::copy(b.begin(),b.end(),bind_bytes(a,4).begin());}void byte(U a,U n){bind_bytes(a,1)[0]=static_cast<std::uint8_t>(n);}U peek(U a){return word(bind_bytes(a,4));}
 void clear(){reads.clear();writes.clear();read_count.clear();write_count.clear();}
};
struct Phase{std::array<std::optional<U>,8> gp{};std::vector<std::uint8_t> stack;U fs{};};
struct Inputs final:fc::CandidateNativeAbiInputs {
 Backing& m;explicit Inputs(Backing& b):m(b){}std::map<W,Phase> phases;struct GP{W phase;R reg;};std::vector<GP> gp_reads;struct Stack{W phase;U address,width;};std::vector<Stack> stack_reads;std::optional<std::pair<W,U>> short_stack;U short_count{};
 std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{stack_reads.push_back({p.ordinal,a,n});if(!phases.contains(p.ordinal)||W(a)+n>0x10000)throw Failure{};const U extent=short_stack==std::pair{p.ordinal,a}?std::min(n,short_count):n;if(extent==n)m.phase_import=std::pair{a,n};return {phases.at(p.ordinal).stack.data()+a,extent};}
 U register_after_call(fc::CandidateNativeCallPhase p,R r)override{gp_reads.push_back({p.ordinal,r});if(!phases.contains(p.ordinal)||!phases.at(p.ordinal).gp[static_cast<U>(r)])throw Failure{};return *phases.at(p.ordinal).gp[static_cast<U>(r)];}
 U exception_chain_head_at_entry()override{throw Failure{};}U exception_chain_head_after_call(fc::CandidateNativeCallPhase p)override{if(!phases.contains(p.ordinal))throw Failure{};return phases.at(p.ordinal).fs;}
};
struct FpInputs final:fc::CandidateNativeFpInputs {
 struct Read{W phase;Key key;U offset,width;};std::vector<Read> reads;std::array<std::uint8_t,16> scratch{};std::optional<Field> missing;U cw=0x37F,sw=0,tw=0xFFFF,mxcsr=0x1F80;bool deny_mxcsr{};
 std::span<const std::uint8_t> get(W p,Key k,U o,U n){reads.push_back({p,k,o,n});if(missing==k.field||k.index||o)throw Failure{};U value=0;
  if(k.field==Field::X87ControlWord)value=cw;else if(k.field==Field::X87StatusWord)value=sw;else if(k.field==Field::X87TagWord)value=tw;else if(k.field==Field::Mxcsr&&!deny_mxcsr)value=mxcsr;else throw Failure{};
  if(n!=(k.field==Field::Mxcsr?4u:2u))throw Failure{};for(U i=0;i<n;++i)scratch[i]=static_cast<std::uint8_t>(value>>(i*8u));return {scratch.data(),n};}
 std::span<const std::uint8_t> bytes_at_entry(Key k,U o,U n)override{return get(0,k,o,n);}std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase p,Key k,U o,U n)override{return get(p.ordinal,k,o,n);}
};
struct Data final:fc::CandidateEntryStateNativeData {std::vector<U> calls;std::map<U,U> overrides;U tls_array_word_for_fs2c_load(U va)override{calls.push_back(va);if(overrides.contains(va))return overrides.at(va);return va>=0x4136CC20&&va<0x4136DC00?0x44000u:0x40000u;}};
struct Operands final:fc::WrapperInstructionOperands {std::vector<U> calls;bool missing{};U instruction_operand_word(U va)override{calls.push_back(va);if(missing)throw Failure{};check(va==0x41B6C6B6,"only actual resource runtime operand");return 0x43000;}};
struct Backend final:fc::CandidateNativeFpInstructionBackend {
 fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeFld32Fixture fld;std::vector<Request> requests;bool missing_fld{},map_origins{};U protocol_mode{};std::function<void(const Request&)> observe;
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& before)override{requests.push_back(r);if(observe)observe(r);if(r.opcode==Op::Fld32){if(missing_fld)throw Failure{};
  if(protocol_mode){fc::CandidateNativeFpInstructionEffects e{};if(protocol_mode==1){e.completion=fc::CandidateNativeFpCompletion::Advanced;Bytes b{};b.size=2;b.bytes[0]=0x81;b.bytes[1]=0x80;e.writes[e.write_count++]={{Field::X87StatusWord,0},0,b};e.detected_x87_causes=std::uint16_t{1};e.pending_x87_causes_after=std::uint16_t{1};for(Field field:{Field::X87Opcode,Field::X87InstructionPointer,Field::X87InstructionSelector,Field::X87DataPointer,Field::X87DataSelector})e.unbound_environment_fields[e.unbound_environment_count++]={field,0};}
   else{e.completion=fc::CandidateNativeFpCompletion::ExceptionDelivered;e.detected_x87_causes=std::uint16_t{0};e.pending_x87_causes_after=std::uint16_t{1};e.delivery=fc::CandidateNativeFpDelivery{16,0x8081,0,1,r.origin,{}};}return e;}
  auto e=fld.prepare_instruction(r,before);if(map_origins){e.unbound_environment_count=0;const auto add=[&](Field key,std::optional<U> value,U width){if(value){Bytes b{};b.size=static_cast<std::uint8_t>(width);for(U n=0;n<width;++n)b.bytes[n]=static_cast<std::uint8_t>(*value>>(n*8u));e.writes[e.write_count++]={{key,0},0,b};}else e.unbound_environment_fields[e.unbound_environment_count++]={key,0};};add(Field::X87InstructionPointer,r.origin.virtual_instruction,4);add(Field::X87DataPointer,r.origin.memory_token,4);add(Field::X87InstructionSelector,r.origin.code_selector?std::optional<U>{*r.origin.code_selector}:std::nullopt,2);add(Field::X87DataSelector,r.origin.data_selector?std::optional<U>{*r.origin.data_selector}:std::nullopt,2);add(Field::X87Opcode,r.origin.x87_opcode?std::optional<U>{*r.origin.x87_opcode}:std::nullopt,2);}return e;
 }if(r.opcode==Op::Subss||r.opcode==Op::Divss||r.opcode==Op::CmpLtSs)return scalar.prepare_instruction(r,before);return ordinary.prepare_instruction(r,before);}
};
struct Config{U q=0x6000,kind=0,input=0x42C80000,ratio=0x3F000000,actor_armor=100,resource_armor=25,heavy=1,entry_fs0=0x12349876;bool armor_network{},network=true,resource=true,resource_cold{},formatter{},shared_cold{},skip_headers{},missing_fs0{};U cold=0;std::optional<U> lookup_offset,returned_resource;std::optional<R> missing_saved;U metadata_mode{},index=0,throw_site{};};
struct Case;
struct Effects final:fc::CandidateResourceCrtNativeEffects,fc::PointScalarArmorNativeEffects {
 Case& c;explicit Effects(Case& x):c(x){}
 void thread_header_41da7c6a(const Entry&,const View&)override;void thread_footer_41da7ce4(const Entry&,const View&)override;void register_atexit_41da7e9b(const Entry&,const View&)override;
 void actor_virtual24_from_target(const Entry&,const View&,U,U)override;void actor_virtual28_from_target(const Entry&,const View&,U,U)override;void diagnostic_formatter_41bc0660(const Entry&,const View&)override;
};
struct Call{U site,entry,argument,table,target;W phase;};
struct Case {
 static constexpr U actor=0x50000,resource=0x60000,object=0x424F4B04,shared_guard=0x424B1C50;
 static constexpr std::array<U,3> guards{0x42500884,0x42500A24,0x42500A08},caches{0x42500850,0x42500A20,0x42500A18},offsets{0x300,0x200,0x200};
 Backing m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Data data;Operands operands;Backend backend;Effects effects;Config config;bool trace;U s,bp,frame,armor_bp,armor_frame,current_bp,current_frame;fc::CandidateNativeCallBoundary parent;fc::CandidateNativeFpInstructionOrigin origin{};
 std::vector<U> rows;std::vector<Call> calls;std::map<U,U> target_expectations;fc::adjustment_tests::Observer observer;std::function<void(Case&,const Entry&,Phase&)> on_return;std::optional<fc::CandidateNativeDeferredWord> held;
 Case(bool t,Config c={}):inputs(m),cpu(m,{0x1000,0x10000,"authored complete adjustment/closed-child frame envelope"},inputs,402),fp(fpin,402),flags(402),effects(*this),config(c),trace(t),s(c.q-4),bp(s-4),frame(((s-16)&~15u)-0xF0),armor_bp(frame-16),armor_frame((((frame-12)-16)&~15u)-0xC0),current_bp(bp),current_frame(frame){
  cpu.define_register(R::Esp,c.q);if(c.missing_saved!=R::Ebp)cpu.define_register(R::Ebp,0xB0B01010);if(c.missing_saved!=R::Ebx)cpu.define_register(R::Ebx,0xB0B02020);if(c.missing_saved!=R::Edi)cpu.define_register(R::Edi,0xB0B03030);if(c.missing_saved!=R::Esi)cpu.define_register(R::Esi,0xB0B04040);if(!c.missing_fs0)cpu.define_exception_chain_head(c.entry_fs0);parent=cpu.begin_call(0x41400000,5);
  m.put(s+4,actor);m.put(s+8,c.input);m.put(s+12,c.ratio);m.put(s+16,c.kind);m.put(actor+8,0x70000);m.put(0x70024,0x71000);m.put(0x70028,0x72000);
  m.put(actor+0x200,c.actor_armor);m.byte(actor+0x100,0);m.byte(actor+0x300,c.heavy);m.put(resource+0x200+c.index*4,c.resource_armor);m.byte(resource+0x100,0);
  m.put(0x42518540,3);m.put(0x4000C,0x41000);m.put(0x41008,0);m.put(0x4400C,0x45000);m.put(0x45008,0x7FFFFFFF);
  m.put(0x42515CE0,c.resource_cold?1u:0u);m.put(0x42515C80,0x42000);m.put(0x42000,c.resource?resource:0);m.put(0x43000,0x42000);
  m.put(0x42500A2C,0);m.put(0x42500A28,0x100);m.put(0x42500A0C,0);m.put(0x42500A14,0x100);
  for(U i=0;i<3;++i){m.put(guards[i],(c.cold&(1u<<i))?1u:0u);m.put(caches[i],offsets[i]);}
  if(c.formatter)m.put(caches[2],0);m.put(shared_guard,c.shared_cold?1u:0u);
  for(U i=0;i<2;++i){m.put(0x4206DB60+i*4,i?0x3F800000u:0x40000000u);m.put(0x4206DB68+i*4,0x3F800000);m.put(0x4206DB78+i*4,0x3F800000);}m.put(0x4206DB70,0x3F000000);
  seed_metadata();
  for(U base:{actor,resource})for(U o:std::array<U,5>{0,0x120,0x12000,0xFFFFFF00u,0xFFFFFFFFu})m.put(base+o,base==actor?c.actor_armor:c.resource_armor);
  m.byte(actor,0);m.clear();
 }
 void record(U r,U base=0){m.put(r+0xC,base);m.put(r+0x10,0x94000);m.put(r+0x14,0x94000);m.put(r+0x1C,0x93000);m.put(r+0x20,0x93000);}
 void seed_metadata(){m.put(object,0x90000);m.put(object+4,0x90058);m.put(object+8,0x90058);const std::array<U,2> classes{0x1AB86067,0x72822E7F};const std::array<U,4> keys{0xC563430E,0x9E5DBDDB,0x9C814FEF,0x358EC3AD};const std::array<U,4> values{0x100,0x200,0x200,0x300};
  for(U c=0;c<2;++c){const U r=0x90000+c*44,list=0x91000+c*0x100;record(r,config.metadata_mode?0x100u:0u);m.put(r,classes[c]);m.put(r+(config.metadata_mode?0x1Cu:0x10u),list);m.put(r+(config.metadata_mode?0x20u:0x14u),list+4*(config.metadata_mode?44u:8u));
   for(U i=0;i<4;++i){const U value=config.lookup_offset?*config.lookup_offset:values[i],p=0x95000+c*0x400+i*0x80;if(config.metadata_mode){const U n=list+i*44;record(n,value-0x100);m.put(n+8,keys[i]);}else{m.put(list+i*8,keys[i]);m.put(list+i*8+4,p);m.put(p+0x2C,value);}}
  }
 }
 template<std::size_t N>void text(const Entry& e,U address,const char(&expected)[N]){const auto b=e.stack_bytes(address,static_cast<U>(N));check(b.size()==N,"complete actual formatter string extent");for(U i=0;i<N;++i)check(b[i]==static_cast<std::uint8_t>(expected[i]),"complete independent literal formatter byte/NUL");}
 void method(U kind,const Entry& e,const View& f,U table=0,U target=0){
  const bool was_binding=m.binding,was_effect=m.effect;m.binding=true;m.effect=false;
  const auto call=e.native().call;const U site=call.instruction;check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"actual issued3/5-byte CALL word");
  const bool inner=(site>=0x4136CC20&&site<0x4136DC00)||(site>=0x41B6C600&&site<0x41B6C700&&call.entry_esp<frame-0x80);const U fbase=inner?armor_frame:current_frame,bbase=inner?armor_bp:current_bp;
  U argument=0;if(kind<=2){argument=word(e.stack_bytes(call.entry_esp+4,4));if(kind==2)check(argument==0x412E8B30,"real atexit registered pointer only");}
  if(kind==3||kind==4){check(e.reg(R::Ecx).read()==actor+8,"actual virtual receiver ECX");check(e.reg(R::Eax).read()==table,"actual captured table metadata");const U expected=target_expectations.contains(site)?target_expectations.at(site):kind==3?0x71000u:0x72000u;if(target!=expected)std::cerr<<"target site="<<std::hex<<site<<" table="<<table<<" actual="<<target<<" expected="<<expected<<'\n';check(target==expected,"captured exact target word");}
  if(kind==5){const bool adjustment=site==0x413710F9;const std::array<U,4> displacements=adjustment?std::array<U,4>{0x50,0x30,0x70,0xB0}:std::array<U,4>{0x50,0x30,0x60,0x90};for(U i=0;i<4;++i)check(word(e.stack_bytes(call.entry_esp+4+i*4,4))==fbase+displacements[i],"exact ordered four formatter pointers");
   text(e,fbase+displacements[0],"%s %s %s is 0\n");text(e,fbase+displacements[2],"DT_CSPlayerResource");if(adjustment||site==0x4136D242){text(e,fbase+displacements[1],"m_iArmor");text(e,fbase+displacements[3],"m_iArmor");}else{text(e,fbase+displacements[1],"m_bHasHelmet");text(e,fbase+displacements[3],"m_bHasHelmet");}const auto bits=f.read_field({Field::XmmRegister,0},0,16);check(bits.size==16,"immutable formatter entry FP full bits");}
  calls.push_back({site,call.entry_esp,argument,table,target,call.phase.ordinal});m.binding=false;m.effect=true;
  if(kind<=1){const auto b=bytes(kind==0&&!config.skip_headers?0xFFFFFFFFu:0);e.native().storage.write_bytes(argument,b);}
  if(site==config.throw_site){const auto b=bytes(0x13579BDF);e.native().storage.write_bytes(0x42500800,b);throw Failure{};}
  Phase p;p.gp[static_cast<U>(R::Esp)]=call.entry_esp+4;p.gp[static_cast<U>(R::Ebp)]=bbase;p.gp[static_cast<U>(R::Esi)]=fbase;p.gp[static_cast<U>(R::Ebx)]=inner?actor:(config.returned_resource?*config.returned_resource:config.resource?resource:0);p.gp[static_cast<U>(R::Edi)]=inner?actor+8:actor;
  if(kind==3)p.gp[static_cast<U>(R::Eax)]=(inner?config.armor_network:config.network)?0xA1B2C301u:0xA1B2C300u;
  if(kind==4){p.gp[static_cast<U>(R::Eax)]=config.index;p.gp[static_cast<U>(R::Edi)]=resource+m.peek(0x42500A18);}
  if(kind==5)p.gp[static_cast<U>(R::Eax)]=0;p.fs=0xF0000000u+static_cast<U>(call.phase.ordinal);if(on_return)on_return(*this,e,p);p.stack=m.regions.front().data;inputs.phases.emplace(call.phase.ordinal,std::move(p));m.binding=was_binding;m.effect=was_effect;
 }
 void run(){try{if(trace){++trace_entries;fc::adjustment_tests::traced(parent,cpu,fp,flags,data,effects,effects,operands,backend,origin,rows,observer?&observer:nullptr);}else{++public_entries;fc::adjust_point_scalar_41370d00_with_abi_ordinary(parent,cpu,fp,flags,data,effects,effects,operands,backend,origin);}}catch(...){reached.insert(rows.begin(),rows.end());throw;}reached.insert(rows.begin(),rows.end());}
 void normal(){check(cpu.reg(R::Esp).read()==config.q,"actual plainRET leaves four real formals");check(cpu.reg(R::Eax).read()==config.entry_fs0&&cpu.exception_chain_head()==config.entry_fs0,"normalEAX and FS0 are actual savedFS0, not floatbits");check(cpu.reg(R::Ebp).read()==0xB0B01010&&cpu.reg(R::Ebx).read()==0xB0B02020&&cpu.reg(R::Edi).read()==0xB0B03030&&cpu.reg(R::Esi).read()==0xB0B04040,"four real saved GP POPs");}
};
inline void Effects::thread_header_41da7c6a(const Entry& e,const View& f){c.method(0,e,f);}inline void Effects::thread_footer_41da7ce4(const Entry& e,const View& f){c.method(1,e,f);}inline void Effects::register_atexit_41da7e9b(const Entry& e,const View& f){c.method(2,e,f);}inline void Effects::actor_virtual24_from_target(const Entry& e,const View& f,U t,U a){c.method(3,e,f,t,a);}inline void Effects::actor_virtual28_from_target(const Entry& e,const View& f,U t,U a){c.method(4,e,f,t,a);}inline void Effects::diagnostic_formatter_41bc0660(const Entry& e,const View& f){c.method(5,e,f);}
}
