#pragma once
#include "point_scalar_armor_native_test_access.hpp"
#include "point_scalar_armor_native_literals.hpp"
#include "candidate_resource_native_fixture.hpp"
#include <bit>
#include <cstring>
#include <functional>
#include <set>
namespace armor_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
using Key=fc::CandidateNativeFpFieldKey;using Field=fc::CandidateNativeFpField;
using Backing=resource_fixture::Backing;using Inputs=resource_fixture::CpuInputs;using Phase=resource_fixture::Phase;
constexpr U All=0x8D5,AF=0x10;inline std::size_t checks{},public_entries{},trace_entries{};inline std::set<U> reached,algorithm_sites;
inline void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
template<class F>void rejected(F&& fn,const char* why){bool yes=false;try{fn();}catch(const std::exception&){yes=true;}check(yes,why);}
inline std::array<std::uint8_t,4> bytes(U v){return {static_cast<std::uint8_t>(v),static_cast<std::uint8_t>(v>>8),static_cast<std::uint8_t>(v>>16),static_cast<std::uint8_t>(v>>24)};}
inline std::size_t literal_verification_reads{},literal_verification_bytes{},source_read_prefixes{},binding_read_prefixes{},source_store_prefixes{},algorithm_store_prefixes{},idempotent_store_prefixes{},discriminative_store_prefixes{};
inline std::array<std::size_t,4> complete_formatter_bindings{};
template<std::size_t N>void literal_string(const Entry& entry,U address,const char(&expected)[N]){
 ++literal_verification_reads;const auto actual=entry.stack_bytes(address,static_cast<U>(N));check(actual.size()==N,"opaque formatter binding reads complete literal including NUL");
 for(std::size_t i=0;i<N;++i){check(actual[i]==static_cast<std::uint8_t>(expected[i]),"opaque formatter binding matches every independent literal byte including NUL");++literal_verification_bytes;}
}
inline U decode(std::span<const std::uint8_t> b){if(b.size()!=4)throw resource_fixture::Failure{};U v=0;for(U i=0;i<4;++i)v|=U(b[i])<<(i*8u);return v;}
inline U peek(Backing& m,U a){return decode(m.bind_bytes(a,4));}
inline U peek8(Backing& m,U a){return m.bind_bytes(a,1)[0];}
struct Write{U address,width,occurrence;std::vector<std::uint8_t> value;bool algorithm_effect;U prior_reads;};
struct Storage final:fc::CandidateStorageEffects {
 Backing& m;std::vector<Write> writes;std::vector<resource_fixture::Event> verification_reads;bool binding_verification{},algorithm_effect{};explicit Storage(Backing& x):m(x){}
 std::span<std::uint8_t> bind_bytes(U a,U n)override{return m.bind_bytes(a,n);}
 std::span<const std::uint8_t> read_bytes(U a,U n)override{if(binding_verification)verification_reads.push_back({a,n,m.read_count[a]+1});return m.read_bytes(a,n);}
 void write_bytes(U a,std::span<const std::uint8_t> b)override{if(!m.pending_phase_import)writes.push_back({a,static_cast<U>(b.size()),m.write_count[a]+1,{b.begin(),b.end()},algorithm_effect,m.read_count[a]});m.write_bytes(a,b);}
 U allocate_41da7b7c(U)override{throw resource_fixture::Failure{};}void copy_4200c9a0(U,U,U)override{throw resource_fixture::Failure{};}void dispose_41da7be5(U,U)override{throw resource_fixture::Failure{};}void dispose_aligned_41da7bf3(U,U,U)override{throw resource_fixture::Failure{};}
};
struct BindingScope {
 Storage& storage;bool prior_verification,prior_effect;
 explicit BindingScope(Storage& s):storage(s),prior_verification(s.binding_verification),prior_effect(s.algorithm_effect){storage.binding_verification=true;storage.algorithm_effect=false;}
 void effects(){storage.binding_verification=false;storage.algorithm_effect=true;}
 ~BindingScope(){storage.binding_verification=prior_verification;storage.algorithm_effect=prior_effect;}
};
struct FpInputs final:fc::CandidateNativeFpInputs {
 struct Read{W phase;Key key;U offset,count;};std::vector<Read> reads;std::array<std::uint8_t,16> scratch{};
 std::span<const std::uint8_t> get(W phase,Key key,U offset,U count){reads.push_back({phase,key,offset,count});if(key!=Key{Field::XmmRegister,0}||offset+count>16)throw resource_fixture::Failure{};for(U i=0;i<count;++i)scratch[i]=static_cast<std::uint8_t>(phase*17+offset+i);return {scratch.data(),count};}
 std::span<const std::uint8_t> bytes_at_entry(Key k,U o,U n)override{return get(0,k,o,n);}
 std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase p,Key k,U o,U n)override{return get(p.ordinal,k,o,n);}
};
struct Data final:fc::CandidateEntryStateNativeData {std::vector<U> calls;std::map<U,U> overrides;bool missing{};U tls_array_word_for_fs2c_load(U site)override{calls.push_back(site);if(missing)throw resource_fixture::Failure{};return overrides.contains(site)?overrides.at(site):0x40000u;}};
struct Operands final:fc::WrapperInstructionOperands {std::vector<U> calls;bool missing{};U instruction_operand_word(U cell)override{calls.push_back(cell);if(missing)throw resource_fixture::Failure{};check(cell==0x41B6C6B6,"only actual resource runtime operand cell");return 0x43000;}};
struct Config {
 bool network=false,resource=true,resource_cold=false,shared_cold=false,cache_zero=false,skip_headers=false,observe_fp=false,read_entry_gp=false,missing_fs0=false;
 U cold_mask=0,kind=1,network_word=0xA1B2C301,helmet=0,heavy=1,armor=100,index1=0,index2=0,q=0x3000,entry_fs0=0x12349876;
 std::optional<U> lookup_offset;U metadata_mode=0;U throw_site=0;U target_alias=0;
};
struct Case;
struct Effects final:fc::CandidateResourceCrtNativeEffects,fc::PointScalarArmorNativeEffects {
 Case& c;explicit Effects(Case& x):c(x){}
 void thread_header_41da7c6a(const Entry&,const View&)override;
 void thread_footer_41da7ce4(const Entry&,const View&)override;
 void register_atexit_41da7e9b(const Entry&,const View&)override;
 void diagnostic_formatter_41bc0660(const Entry&,const View&)override;
 void actor_virtual24_from_target(const Entry&,const View&,U,U)override;
 void actor_virtual28_from_target(const Entry&,const View&,U,U)override;
};
struct CallRecord{U site,entry,return_eip,arg,table,target;W phase;};
struct Case {
 static constexpr U actor=0x50000,resource=0x60000,object=0x424F4B04,shared_guard=0x424B1C50;
 static constexpr std::array<U,5> guards{0x42500A2C,0x42500A08,0x42500A0C,0x42500A24,0x42500884};
 static constexpr std::array<U,5> caches{0x42500A28,0x42500A18,0x42500A14,0x42500A20,0x42500850};
 static constexpr std::array<U,5> offsets{0x100,0x200,0x100,0x200,0x300};
 Backing m;Storage storage;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
 Config config;bool trace;U s,bp,frame,current_frame,current_bp,current_actor;U returned_esp=0;Data data;Operands operands;Effects effects;fc::CandidateNativeCallBoundary parent;
 std::vector<U> rows;std::vector<CallRecord> calls;std::vector<U> formatter_sites;std::vector<std::array<std::uint8_t,16>> formatter_xmm;
 fc::armor_tests::Observer observer;std::function<void(Case&,const Entry&,Phase&)> on_return;std::optional<fc::CandidateNativeDeferredWord> held;
 Case(bool t,Config cfg={}):storage(m),inputs(m),cpu(storage,{0x1000,0x10000,"authored full armor reached frame/stack envelope"},inputs,779),fp(fpin,779),flags(779),config(cfg),trace(t),s(cfg.q-4),bp(s-4),frame(((s-16)&~15u)-0xC0),current_frame(frame),current_bp(bp),current_actor(actor),effects(*this){ 
  m.regions.push_back({0x424B0000,std::vector<std::uint8_t>(0x40000,0xA5)});m.regions.push_back({0x424F0000,std::vector<std::uint8_t>(0x20000,0xA5)});
  cpu.define_register(R::Esp,cfg.q);cpu.define_register(R::Ebp,0xB0B01010);cpu.define_register(R::Ebx,0xB0B02020);cpu.define_register(R::Edi,0xB0B03030);cpu.define_register(R::Esi,0xB0B04040);
  parent=cpu.begin_call(0x41400000,5);m.put(s+4,actor);m.put(s+8,cfg.kind);if(!cfg.missing_fs0)cpu.define_exception_chain_head(cfg.entry_fs0);
  m.put(0x42518540,3);m.put(0x4000C,0x41000);m.put(0x41008,0);
  m.put(0x42515CE0,cfg.resource_cold?1u:0u);m.put(0x42515C80,0x42000);m.put(0x42000,cfg.resource?resource:0);m.put(0x43000,0x42000);
  m.put(actor+8,0x70000);m.put(0x70024,0x71000);m.put(0x70028,0x72000);m.put(shared_guard,cfg.shared_cold?1u:0u);
  for(U i=0;i<5;++i){m.put(guards[i],(cfg.cold_mask&(1u<<i))?1u:0u);m.put(caches[i],cfg.cache_zero?0u:offsets[i]);}
  const std::array<U,8> values{0,0x100,0x120,0x200,0x300,0x12000,0xFFFFFF00u,0xFFFFFFFFu};
  for(U o:values){m.put(actor+o,cfg.armor);m.put(resource+o+cfg.index2*4,cfg.armor);}
  for(U o:values){m.byte(actor+o,cfg.helmet);m.byte(resource+o+cfg.index1,cfg.helmet);}
  // Armor DWORDs are deliberately restored after overlapping helmet-byte seeds.
  m.put(actor+(cfg.cache_zero?0u:0x200u),cfg.armor);m.put(resource+(cfg.cache_zero?0u:0x200u)+cfg.index2*4,cfg.armor);
  m.byte(actor+(cfg.cache_zero?0u:0x300u),cfg.heavy);
  seed_metadata();
  if(cfg.lookup_offset){const U o=*cfg.lookup_offset;m.put(actor+o,cfg.armor);m.put(resource+o+cfg.index2*4,cfg.armor);m.byte(resource+o+cfg.index1,cfg.helmet);m.byte(actor+o,cfg.helmet);}
  if(cfg.target_alias){const U table=frame-(cfg.target_alias==24?0x28u:0x2Cu);m.put(actor+8,table);m.put(table+0x24,0x71000);m.put(table+0x28,0x72000);}
  m.clear();storage.writes.clear();
 }
 void record(U r,U base=0){m.put(r+0xC,base);m.put(r+0x10,0x94000);m.put(r+0x14,0x94000);m.put(r+0x1C,0x93000);m.put(r+0x20,0x93000);}
 void seed_metadata(){
  m.put(object,0x90000);m.put(object+4,0x90058);m.put(object+8,0x90058);
  const std::array<U,2> classes{0x1AB86067,0x72822E7F};
  const std::array<U,4> keys{0xC563430E,0x9E5DBDDB,0x9C814FEF,0x358EC3AD};
  const std::array<U,4> values{0x100,0x200,0x200,0x300};
  for(U c=0;c<2;++c){const U r=0x90000+c*0x2C;record(r,config.metadata_mode?0x100u:0u);m.put(r,classes[c]);const U list=0x91000+c*0x100;
   if(config.metadata_mode){m.put(r+0x1C,list);m.put(r+0x20,list+4*0x2C);}
   else{m.put(r+0x10,list);m.put(r+0x14,list+4*8);}
   for(U i=0;i<4;++i){const U v=config.lookup_offset?*config.lookup_offset:values[i];const U p=0x95000+c*0x400+i*0x80;
    if(config.metadata_mode==1){const U n=list+i*0x2C;record(n,v-0x100u);m.put(n+8,keys[i]);}
    else if(config.metadata_mode==2){const U n=list+i*0x2C;record(n);m.put(n+8,0x12340000u+i);const U leaf=0x96000+c*0x200+i*8;m.put(n+0x10,leaf);m.put(n+0x14,leaf+8);m.put(leaf,keys[i]);m.put(leaf+4,p);m.put(p+0x2C,v-0x100u);}
    else{m.put(list+i*8,keys[i]);m.put(list+i*8+4,p);m.put(p+0x2C,v);}
   }
  }
 }
 void capture(const Entry& e,Phase value){value.image={m.regions.front()};inputs.phases.emplace(e.native().call.phase.ordinal,std::move(value));}
 void method(U kind,const Entry& e,const View& view,U table=0,U target=0){
  BindingScope verification(storage);
  const auto call=e.native().call;const U site=call.instruction;algorithm_sites.insert(site);check(decode(e.stack_bytes(call.entry_esp,4))==call.return_eip,"actual CALL word visible at immutable entry");check(call.return_eip==site+((kind==3||kind==4)?3u:5u),"literal3/5 byte call length");
  U argument=0;if(kind<=2){argument=decode(e.stack_bytes(call.entry_esp+4,4));if(kind==2)check(argument==0x412E8B30,"atexit receives real registered pointer only");}
  if(kind==3||kind==4){check(e.reg(R::Ecx).read()==actor+8||e.reg(R::Ecx).read()==current_actor+8,"actor virtual uses actual receiverECX");check(e.reg(R::Eax).read()==table,"captured table is actual entry EAX");check(table==peek(m,current_actor+8),"receiver points to captured current table");}
  if(config.read_entry_gp){held.emplace(e.reg(R::Eax));}
  if(kind==5){formatter_sites.push_back(site);check(site==0x4136CF5A||site==0x4136D242,"only two actual named formatter boundaries");const std::array<U,4> formatter_offsets{0x50,0x30,0x60,0x90};
   for(U i=0;i<4;++i){const U a=decode(e.stack_bytes(call.entry_esp+4+i*4,4));check(a==current_frame+formatter_offsets[i],"formatter actual entry+4/+8/+C/+10 has exact ordered physical pointers");}
   literal_string(e,current_frame+0x50,armor_literals::formatter_format);literal_string(e,current_frame+0x60,armor_literals::formatter_class);
   if(site==0x4136CF5A){literal_string(e,current_frame+0x30,armor_literals::formatter_helmet);literal_string(e,current_frame+0x90,armor_literals::formatter_helmet);}
   else{literal_string(e,current_frame+0x30,armor_literals::formatter_armor);literal_string(e,current_frame+0x90,armor_literals::formatter_armor);}
   ++complete_formatter_bindings[(trace?2u:0u)+(site==0x4136D242?1u:0u)];
   const auto x=view.read_field({Field::XmmRegister,0},0,16);check(x.size==16,"formatter actual fullXMM0 entry");std::array<std::uint8_t,16>b{};std::copy_n(x.bytes.begin(),16,b.begin());formatter_xmm.push_back(b);check(std::equal(b.begin(),b.end(),m.bind_bytes(current_frame+0x50,16).begin()),"immutable formatter XMM0 matches actual final source store");}
  else if(config.observe_fp){const auto x=view.read_field({Field::XmmRegister,0},0,4);check(x.size==4,"optional named binding consumes exact4 FP bytes");}
  calls.push_back({site,call.entry_esp,call.return_eip,argument,table,target,call.phase.ordinal});
  verification.effects();
  if(kind==0){const auto b=bytes(config.skip_headers?0u:0xFFFFFFFFu);e.native().storage.write_bytes(argument,b);}
  if(kind==1){const auto b=bytes(0);e.native().storage.write_bytes(argument,b);}
  if(config.throw_site==site){const auto b=bytes(0x13579BDF);e.native().storage.write_bytes(0x42500800,b);throw resource_fixture::Failure{};}
  Phase p;p.gp[static_cast<U>(R::Esp)]=call.entry_esp+4;p.gp[static_cast<U>(R::Ebp)]=current_bp;p.gp[static_cast<U>(R::Esi)]=current_frame;p.gp[static_cast<U>(R::Ebx)]=current_actor;p.gp[static_cast<U>(R::Edi)]=current_actor+8;
  if(kind==3)p.gp[static_cast<U>(R::Eax)]=config.network?config.network_word:config.network_word&~0xFFu;
  if(kind==4){p.gp[static_cast<U>(R::Eax)]=site==0x4136CF78?config.index1:config.index2;p.gp[static_cast<U>(R::Edi)]=resource+peek(m,site==0x4136CF78?caches[0]:caches[1]);}
  if(kind==5)p.gp[static_cast<U>(R::Eax)]=0; // Actual normal formatter may return zero.
  p.fs=0xF0000000u+static_cast<U>(call.phase.ordinal);p.fp_word=static_cast<U>(call.phase.ordinal*17);
  if(on_return)on_return(*this,e,p);capture(e,std::move(p));
 }
 void run(fc::CandidateNativeFpState* other_fp=nullptr,fc::CandidateNativeConditionState* other_flags=nullptr){auto& f=other_fp?*other_fp:fp;auto& fl=other_flags?*other_flags:flags;
  try{if(trace){++trace_entries;fc::armor_tests::traced(parent,cpu,f,fl,data,effects,effects,operands,rows,observer?&observer:nullptr);}else{++public_entries;fc::armor_predicate_4136cc20_with_abi_ordinary(parent,cpu,f,fl,data,effects,effects,operands);}}
  catch(...){reached.insert(rows.begin(),rows.end());throw;}reached.insert(rows.begin(),rows.end());
 }
 void normal(){check(cpu.reg(R::Esp).read()==config.q,"plain armorRET keeps actual formal arguments");check(cpu.reg(R::Ebp).read()==0xB0B01010&&cpu.reg(R::Ebx).read()==0xB0B02020&&cpu.reg(R::Edi).read()==0xB0B03030&&cpu.reg(R::Esi).read()==0xB0B04040,"physical four saved words restored");check(cpu.exception_chain_head()==config.entry_fs0,"source restores saved actual virtualFS0");}
 void poisoned(){rejected([&]{cpu.define_register(R::Eax,0);},"CPU poisoned by real algorithm failure");const auto b=bytes(0);rejected([&]{fp.write_field({Field::XmmRegister,0},0,b);},"FP poisoned jointly");rejected([&]{flags.apply({All,0,0});},"conditions poisoned jointly");}
};
inline void Effects::thread_header_41da7c6a(const Entry& e,const View& f){c.method(0,e,f);}
inline void Effects::thread_footer_41da7ce4(const Entry& e,const View& f){c.method(1,e,f);}
inline void Effects::register_atexit_41da7e9b(const Entry& e,const View& f){c.method(2,e,f);}
inline void Effects::actor_virtual24_from_target(const Entry& e,const View& f,U t,U a){c.method(3,e,f,t,a);}
inline void Effects::actor_virtual28_from_target(const Entry& e,const View& f,U t,U a){c.method(4,e,f,t,a);}
inline void Effects::diagnostic_formatter_41bc0660(const Entry& e,const View& f){c.method(5,e,f);}
inline Config state_config(U state,bool shared=true){Config c;c.shared_cold=shared;c.network=state==0||state==1||state==2||state==3;c.resource=state==0||state==1;c.kind=(state==6?1u:state==7?6u:0u);c.helmet=0;
 const std::array<U,8> bits{0,1,2,3,2,3,4,4};c.cold_mask=1u<<bits[state];return c;}
}
