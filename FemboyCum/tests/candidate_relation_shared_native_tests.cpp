#include "fc/candidate_relation_shared_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_resource_native.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include "candidate_feedback_query_native_fixture.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
namespace relation_shared_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Field=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;using Bytes=fc::CandidateNativeFpBytes;
using Op=fc::CandidateNativeFpOpcode;using Request=fc::CandidateNativeFpInstruction;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
std::size_t checks{};std::set<U> coverage;
void check(bool value,const char* reason){++checks;if(!value)throw std::runtime_error(reason);}
struct Failure final:std::runtime_error{explicit Failure(const std::string& why="authored native collector input failure"):std::runtime_error(why) {}};
template<class Fn>void rejected(Fn fn,const char* reason){bool caught=false;try{fn();}catch(const Failure&){caught=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,reason);}
std::array<std::uint8_t,4> bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
U word(std::span<const std::uint8_t> b){if(b.size()!=4)throw Failure{};U value=0;for(U n=0;n<4;++n)value|=U(b[n])<<(n*8u);return value;}
U bits(float f){return std::bit_cast<U>(f);}
struct Memory final:fc::CandidateStorageEffects {
    std::map<U,std::uint8_t> cells;std::vector<std::uint8_t> scratch;
    std::map<U,U> reads,writes;std::optional<U> missing,short_address,failed_address;U prefix{};
    std::function<void(U,U)> before_read;
    std::span<std::uint8_t> bind_bytes(U,U)override{throw Failure("unexpected mutable binding");}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{
        ++reads[a];if(before_read)before_read(a,n);if(missing==a)throw Failure{};scratch.clear();
        for(U i=0;i<n;++i){if(!cells.contains(a+i))throw Failure("unbound native collector byte at "+std::to_string(a+i));scratch.push_back(cells.at(a+i));}
        return {scratch.data(),short_address==a?n-1:n};
    }
    void write_bytes(U a,std::span<const std::uint8_t> b)override{++writes[a];for(U n=0;n<b.size();++n){if(failed_address==a&&n==prefix)throw Failure{};cells[a+n]=b[n];}}
    U allocate_41da7b7c(U)override{throw Failure{};}void copy_4200c9a0(U,U,U)override{throw Failure{};}
    void dispose_41da7be5(U,U)override{throw Failure{};}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    void put(U a,U value){const auto b=bytes(value);for(U n=0;n<4;++n)cells[a+n]=b[n];}
    void put64(U a,W value){for(U n=0;n<8;++n)cells[a+n]=std::uint8_t(value>>(n*8u));}
    void byte(U a,U value){cells[a]=std::uint8_t(value);}
    U peek(U a){std::array<std::uint8_t,4>b{};for(U n=0;n<4;++n){if(!cells.contains(a+n))throw Failure{};b[n]=cells.at(a+n);}return word(b);}
};
struct Phase{std::array<std::optional<U>,8> gp;std::map<U,std::uint8_t> stack;U fs{};};
struct Inputs final:fc::CandidateNativeAbiInputs {
    std::map<W,Phase> phases;std::vector<std::uint8_t> scratch;
    std::optional<U> missing_stack;
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{if(!phases.contains(p.ordinal)||!phases.at(p.ordinal).gp[U(r)])throw Failure("missing scalar returned GP "+std::to_string(U(r))+" at phase "+std::to_string(p.ordinal));return *phases.at(p.ordinal).gp[U(r)];}
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{if(missing_stack==a||!phases.contains(p.ordinal))throw Failure{};const auto& m=phases.at(p.ordinal).stack;scratch.clear();for(U i=0;i<n;++i){if(!m.contains(a+i))throw Failure{};scratch.push_back(m.at(a+i));}return scratch;}
    U exception_chain_head_at_entry()override{throw Failure{};}U exception_chain_head_after_call(fc::CandidateNativeCallPhase p)override{if(!phases.contains(p.ordinal))throw Failure{};return phases.at(p.ordinal).fs;}
};
const std::vector<Key>& keys(){static const std::vector<Key> all=[] {std::vector<Key> v{{Field::X87ControlWord,0},{Field::X87StatusWord,0},{Field::X87TagWord,0}};for(U i=0;i<8;++i)v.push_back({Field::X87PhysicalRegister,std::uint8_t(i)});for(U i=0;i<8;++i)v.push_back({Field::XmmRegister,std::uint8_t(i)});v.push_back({Field::Mxcsr,0});for(auto f:{Field::X87Opcode,Field::X87InstructionPointer,Field::X87InstructionSelector,Field::X87DataPointer,Field::X87DataSelector})v.push_back({f,0});return v;}();return all;}
U index(Key key){const auto it=std::find(keys().begin(),keys().end(),key);if(it==keys().end())throw Failure{};return U(it-keys().begin());}
U width(Key key){if(key.field==Field::X87PhysicalRegister)return 10;if(key.field==Field::XmmRegister)return 16;if(key.field==Field::Mxcsr||key.field==Field::X87InstructionPointer||key.field==Field::X87DataPointer)return 4;return 2;}
struct FpPhase{std::array<Bytes,25> fields{};};
void put(FpPhase& p,Key key,U value){auto& b=p.fields[index(key)];b.size=std::uint8_t(width(key));if(b.size>4)throw Failure{};for(U n=0;n<b.size;++n)b.bytes[n]=std::uint8_t(value>>(n*8u));}
U get(const FpPhase& p,Key key){const auto& b=p.fields[index(key)];if(b.size>4)throw Failure{};U value=0;for(U n=0;n<b.size;++n)value|=U(b.bytes[n])<<(n*8u);return value;}
struct FpInputs final:fc::CandidateNativeFpInputs {
    FpPhase initial;std::map<W,FpPhase> phases;
    FpInputs(){for(auto k:keys())initial.fields[index(k)].size=std::uint8_t(width(k));put(initial,{Field::X87ControlWord,0},0x37F);put(initial,{Field::X87TagWord,0},0xFFFF);put(initial,{Field::Mxcsr,0},0x1F80);}
    std::span<const std::uint8_t> read(const FpPhase& p,Key k,U o,U n){const auto& b=p.fields[index(k)];if(o+n>b.size)throw Failure{};return {b.bytes.data()+o,n};}
    std::span<const std::uint8_t> bytes_at_entry(Key k,U o,U n)override{return read(initial,k,o,n);}
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase p,Key k,U o,U n)override{if(!phases.contains(p.ordinal))throw Failure{};return read(phases.at(p.ordinal),k,o,n);}
};
using Common=query_fixture::Common;
struct Bindings final:fc::WrapperInstructionOperands {
 std::vector<U> sites;std::optional<U> missing;
 U instruction_operand_word(U site)override{sites.push_back(site);if(missing==site)throw Failure("missing actual relation binding");switch(site){case 0x41B70B14:return 0x120000;case 0x41B713C3:return 0x310000;case 0x41B71604:return 0x140000;default:throw Failure("unexpected relation wrapper operand");}}
};
struct Data final:fc::CandidateEntryStateNativeData {std::vector<U> sites;U tls_array_word_for_fs2c_load(U site)override{sites.push_back(site);return 0x44000;}};
enum class Primitive{Integer,Network,Index,Find,Formatter,Header,Footer,Atexit};
struct Case;
struct Effects final:fc::CandidateRelationSharedNativeEffects,fc::CandidateResourceCrtNativeEffects {
 Case& c;explicit Effects(Case& c):c(c){}void method(Primitive,const Entry&,const View&,U=0,U=0);
 void integer_virtual34_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Integer,e,v,t,p);}
 void network_virtual24_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Network,e,v,t,p);}
 void index_virtual28_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Index,e,v,t,p);}
 void find_variable_virtual40_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Find,e,v,t,p);}
 void diagnostic_formatter_41bc0660(const Entry& e,const View& v)override{method(Primitive::Formatter,e,v);}
 void register_atexit_41da7e9b(const Entry& e,const View& v)override{method(Primitive::Atexit,e,v);}
 void thread_header_41da7c6a(const Entry& e,const View& v)override{method(Primitive::Header,e,v);}
 void thread_footer_41da7ce4(const Entry& e,const View& v)override{method(Primitive::Footer,e,v);}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::CandidateRelationSharedNativeComponents&);
struct Case {
 static constexpr U entity=0x80000,other=0x90000,resource=0xA0000,entry_fs=0x12349876,mode_guard=0x42515D90,team_guard=0x424FDD98,array_guard=0x42515DA8,shared_guard=0x424B1C50,resource_guard=0x42515CE0,convar_guard=0x42515D68;
 Memory m;Inputs input;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Common common;Data data;Bindings bindings;Effects effects;fc::CandidateRelationSharedNativeComponents components;fc::CandidateNativeCallBoundary parent;
 U q,bp,frame,mode{},network{},final_integer{},found_convar=0x160000,other_index=2,entity_index=1,raw_mode=0x200,raw_team=0x300,raw_array=0x400,formatter_offset=0x400,throw_site{},fs_after=entry_fs,esp_after,mode_count{},network_count{},index_count{},find_count{},formatter_count{},atexit_count{};
 U final_table=0x161000,final_target=0x161134;bool trace,cold_both{},rearm_shared{},capture_fp=true;std::set<U> skip_headers;std::vector<U> calls;std::function<void(Primitive,const Entry&,Phase&,FpPhase&)> on_return;
 explicit Case(bool t=false,U top=0x6000):cpu(m,{0x1000,0x10000,"authored relation physical frame"},input,941),fp(fpin,941),flags(941),effects(*this),components{common,data,effects,effects,bindings},q(top),bp(top-8),frame(((top-20)&~15u)-0xB0),esp_after(top+4),trace(t){
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,q);cpu.define_register(R::Ecx,entity);cpu.define_exception_chain_head(entry_fs);m.put(q,other);parent=cpu.begin_call(0x41371DFD,5);
  for(U a=q-0x1000;a<q-4;++a)m.byte(a,0xA5);for(U who:{entity,other,resource})for(U n=0;n<0x600;++n)m.byte(who+n,0);
  m.put(0x120000,0x121000);m.put(0x121034,0x121134);m.put(entity+8,0x280000);m.put(0x280024,0x280124);m.put(0x280028,0x280128);m.put(other+8,0x290000);m.put(0x290028,0x290128);m.put(0x140000,0x141000);m.put(0x141040,0x141140);m.put(0x160000,final_table);m.put(final_table+0x34,final_target);
  common.page=0x200000;m.put(common.page+0xA8,0x20);for(U d:{0xA4u,0xB8u,0xBCu,0x64u})m.put(common.page+d,0);m.put(0x42518540,3);m.put(0x4400C,0x45000);m.put(0x45008,0);
  for(U guard:{mode_guard,team_guard,array_guard,shared_guard,resource_guard,convar_guard})m.put(guard,0);m.put(0x42515DB0,raw_mode);m.put(0x424FDDBC,raw_team);m.put(0x42515DA0,raw_array);m.put(0x42515C80,0x300000);m.put(0x310000,0x300000);m.put(0x300000,resource);m.put(0x42515D80,0);seed_values();seed();flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
 void store(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
 void seed_values(){for(U who:{entity,other}){m.put(who+raw_mode,11);m.put(who+raw_team,7);}for(U i:{1u,2u})m.put(resource+formatter_offset+i*4,7);}
 void seed(const Entry* e=nullptr){auto put=[&](U a,U v){if(e)store(*e,a,v);else m.put(a,v);};if(!e)for(U n=0;n<132;++n)m.byte(0xD0000+n,0);put(0x424F4B04,0xD0000);put(0x424F4B08,0xD0084);put(0x424F4B0C,0xD0084);
  const std::array<U,3> tables{0x72822E7F,0x66A47C54,0x3F0159F1},fields{0xD3001122,0x44294A51,0xAF8166A1},offsets{raw_mode,raw_team,raw_array};for(U n=0;n<3;++n){const U root=0xD0000+n*44,child=0xD1000+n*0x100,meta=0xD2000+n*0x100;put(root,tables[n]);put(root+0x10,child);put(root+0x14,child+8);put(root+0x1C,0xD9000);put(root+0x20,0xD9000);put(child,fields[n]);put(child+4,meta);put(meta+0x2C,offsets[n]);}}
 std::vector<std::uint8_t> raw(const Entry& e,U a,U n){const auto b=e.native().storage.read_bytes(a,n);return {b.begin(),b.end()};}
 void cold(U branch){cold_both=true;rearm_shared=true;m.put(shared_guard,1);if(branch==0){mode=6;m.put(mode_guard,1);}else if(branch==1)m.put(team_guard,1);else{network=1;raw_array=0;m.put(0x42515DA0,0);seed();m.put(array_guard,1);m.put(resource_guard,1);m.put(convar_guard,1);}}
 void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::candidate_relation_41b70a30_with_abi_ordinary(parent,cpu,fp,flags,components);}
 void normal(U result){check(cpu.reg(R::Esp).read()==esp_after,"relation owns actual physical RET4");check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Edi).read()==0x33333333,"relation restores all four actual saved GP words");check(cpu.reg(R::Eax).read()==result&&cpu.exception_chain_head()==fs_after,"relation returns current raw EBX bits independently from restored GP and FS0");}
};
void Effects::method(Primitive kind,const Entry& e,const View& before,U table,U target){
 const auto call=e.native().call;c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"relation primitive receives exact physical CALL continuation");U cleanup=0;std::optional<U> eax;
 switch(kind){
 case Primitive::Integer:if(call.instruction==0x41B70B3C){++c.mode_count;check(e.reg(R::Ecx).read()==0x120000&&table==0x121000&&target==0x121134,"game_type uses actual captured virtual34 target");eax=c.mode;}else{check(call.instruction==0x41B71232&&call.return_eip==0x41B71234&&e.reg(R::Ecx).read()==0x160000&&table==c.final_table&&target==c.final_target,"final integer34 preserves captured table and actual EAX register target");eax=c.final_integer;}break;
 case Primitive::Network:++c.network_count;check(e.reg(R::Ecx).read()==Case::entity+8&&table==0x280000&&target==0x280124,"network24 has its actual entity+8 receiver and captured target");eax=0xCAFE0000|c.network;break;
 case Primitive::Index:{++c.index_count;const bool first=call.instruction==0x41B70ED6;check((first||call.instruction==0x41B711B8)&&e.reg(R::Ecx).read()==(first?Case::other+8:Case::entity+8)&&table==(first?0x290000u:0x280000u)&&target==(first?0x290128u:0x280128u),"both array index calls use independently captured current receivers/targets");eax=first?c.other_index:c.entity_index;break;}
 case Primitive::Find:{++c.find_count;check(call.instruction==0x41B71730&&e.reg(R::Ecx).read()==0x140000&&table==0x141000&&target==0x141140,"cold convar lookup uses actual bound interface and captured virtual40");const auto bytes=c.raw(e,c.arg(e,0),32);const std::string name="mp_teammates_are_enemies";check(std::equal(name.begin(),name.end(),bytes.begin())&&std::all_of(bytes.begin()+24,bytes.end(),[](auto b){return b==0;}),"source decodes exact24-byte convar literal with8zero bytes");eax=c.found_convar;cleanup=4;break;}
 case Primitive::Formatter:{++c.formatter_count;const std::array<std::string,4> words{"%s %s %s is 0\n","m_iTeam","DT_PlayerResource","m_iTeam"};const std::array<U,4> sizes{16,16,32,16},offsets{0x40,0x20,0x70,0x50};for(U n=0;n<4;++n){check(c.arg(e,n)==e.reg(R::Esi).read()+offsets[n],"formatter receives four actual source buffer pointers in cdecl order");const auto bytes=c.raw(e,c.arg(e,n),sizes[n]);check(std::equal(words[n].begin(),words[n].end(),bytes.begin())&&std::all_of(bytes.begin()+words[n].size(),bytes.end(),[](auto b){return b==0;}),"source formatter buffers retain every decoded byte and zero padding");}c.store(e,0x42515DA0,c.formatter_offset);break;}
 case Primitive::Header:c.store(e,c.arg(e,0),c.skip_headers.contains(c.arg(e,0))?0:0xFFFFFFFF);break;
 case Primitive::Footer:{const U guard=c.arg(e,0);c.store(e,guard,0);if(guard==Case::shared_guard)c.seed(&e);if(c.cold_both&&(call.instruction==0x41B712DF||call.instruction==0x41B71492||call.instruction==0x41B717D7)){c.store(e,guard,1);if(c.rearm_shared)c.store(e,Case::shared_guard,1);}break;}
 case Primitive::Atexit:++c.atexit_count;check(c.arg(e,0)==0x412E8B30&&word(e.native().storage.read_bytes(0x424F4B04,4))==0&&word(e.native().storage.read_bytes(0x424F4B08,4))==0&&word(e.native().storage.read_bytes(0x424F4B0C,4))==0,"actual atexit follows all three source-owned shared table zero stores");break;
 }
 if(call.instruction==c.throw_site){c.store(e,Case::entity+0x500,0x76543210);throw Failure("authored relation native primitive failure");}
 Phase phase;for(U n=0;n<8;++n)phase.gp[n]=e.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4+cleanup;phase.fs=0xABCD0000+U(call.phase.ordinal);if(eax)phase.gp[U(R::Eax)]=*eax;
 FpPhase numeric=c.fpin.initial;if(c.capture_fp)for(auto k:keys())if(index(k)<20)numeric.fields[index(k)]=before.read_field(k,0,width(k));if(c.on_return)c.on_return(kind,e,phase,numeric);phase.stack=c.m.cells;c.input.phases.emplace(call.phase.ordinal,std::move(phase));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
}
} // namespace relation_shared_fixture
#define FC_RELATION_SHARED_NATIVE_TRACE(va,cpu,fp,flags) (::relation_shared_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define candidate_relation_41b70a30_with_abi_ordinary fixture_relation_shared_native
#include "../src/candidate_relation_shared_native.cpp"
#undef candidate_relation_41b70a30_with_abi_ordinary
#undef FC_RELATION_SHARED_NATIVE_TRACE
namespace relation_shared_fixture {
void traced(const fc::CandidateNativeCallBoundary& a,fc::CandidateNativeAbiState& b,fc::CandidateNativeFpState& f,fc::CandidateNativeConditionState& d,fc::CandidateRelationSharedNativeComponents& c){fc::fixture_relation_shared_native(a,b,f,d,c);}
void paths(bool trace){
 for(U other:{0u,Case::entity}){Case c(trace);c.m.put(c.q,other);c.bindings.missing=0x41B70B14;c.run();c.normal(other?0x11111101u:0u);check(c.calls.empty()&&c.common.calls==0&&c.data.sites.empty(),"null/identity preserve native raw return without unused native bindings or TLS");}
 for(U mode:{0u,6u})for(bool equal:{false,true}){Case c(trace);c.mode=mode;if(!equal)c.m.put(Case::entity+(mode==6?c.raw_mode:c.raw_team),99);c.run();c.normal(equal?0x11111101u:mode==6?0x11111100u:0u);}
 {Case c(trace);c.mode=6;c.m.put(Case::other+c.raw_mode,0xFFFFFFFF);c.run();c.normal(0);check(c.network_count==0,"mode6 sentinel rejects before second property path or network call");}
 for(bool equal:{false,true}){Case c(trace);c.network=1;if(!equal)c.m.put(Case::resource+c.formatter_offset+4,9);c.run();c.normal(equal?0x11111101u:0u);check(c.index_count==2,"resource array comparison uses both actual index calls");}
 for(U resource_cell:{0u,0x300000u}){Case c(trace);c.network=1;c.m.put(0x42515C80,resource_cell);if(resource_cell)c.m.put(resource_cell,0);c.run();c.normal(0);check(c.index_count==0,"both resource-cell null checks stay source-owned and lazy");}
 for(U result:{0u,1u,0x80000000u}){Case c(trace);c.m.put(0x42515D80,0x160000);c.final_integer=result;c.run();c.normal(result?0x11111100u:0x11111101u);}
 for(U branch:{0u,1u,2u}){Case c(trace);c.cold(branch);c.run();c.normal(0x11111101);check(c.atexit_count==2,"both property occurrences execute their distinct shared initialization/atexit paths");if(branch==2)check(c.formatter_count==2&&c.find_count==1&&c.m.reads[0x310000]==1,"cold resource signature extra read, both raw formatters and real convar lookup are reached");}
}
void guards(bool trace){
 for(U branch=0;branch<3;++branch)for(bool second:{false,true})for(U raw:{0u,0x12000u,0xFFFFFF00u,0xFFFFFFFFu,0x12001u,0xFFFFFEFFu}){
  Case c(trace);const bool accepted=raw<=0x12000||raw>=0xFFFFFF00;const U guard=branch==0?Case::mode_guard:branch==1?Case::team_guard:Case::array_guard,cache=branch==0?0x42515DB0u:branch==1?0x424FDDBCu:0x42515DA0u,prior=branch==0?0x200u:branch==1?0x300u:0x400u,first_footer=branch==0?0x41B712DFu:branch==1?0x41B71492u:0x41B717D7u;
  c.mode=branch==0?6:0;c.network=branch==2?1:0;c.m.put(guard,1);c.cold_both=second;
  auto prepare=[&](const Entry* e){if(branch==0)c.raw_mode=raw;else if(branch==1)c.raw_team=raw;else c.raw_array=raw;c.seed(e);};
  if(second)c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Footer&&e.native().call.instruction==first_footer)prepare(&e);};else prepare(nullptr);
  if(accepted){if(branch<2){c.m.put(Case::entity+raw,branch==0?11:7);c.m.put(Case::other+raw,branch==0?11:7);}else if(raw){for(U index:{1u,2u})c.m.put(Case::resource+raw+index*4,7);}c.run();c.normal(0x11111101);check(c.m.peek(cache)==(branch==2&&raw==0?c.formatter_offset:raw),"each supported offset guard accepts exact zero/positive/negative endpoints with live formatter reloads");}
  else{rejected([&]{c.run();},"each offset guard rejects raw12001 andnegative257 after real property return");check(c.m.peek(cache)==prior&&c.m.peek(guard)==0xFFFFFFFF,"rejected offset leaves earlier cache value and actual header prefix");}
 }
 for(bool second:{false,true}){Case c(trace);if(second){c.m.put(Case::convar_guard,1);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Network)c.store(e,c.common.page+0xA8,0x21);};}else c.m.put(c.common.page+0xA8,0x21);rejected([&]{c.run();},"both reached PEB alternatives reject only after actual checksum prefix");check(c.mode_count==U(second)&&c.find_count==0,"PEB failure never invents later virtual40 outcome");}
}
void current_and_failures(bool trace){
 {Case c(trace);c.mode=0x01000006;c.m.put(Case::other+c.raw_mode,0xFFFFFFFF);c.run();c.normal(0x11111101);check(c.network_count==1,"game_type consumes full raw EAX rather than low-byte mode6");}
 {Case c(trace);c.network=0x100;c.m.put(0x42515C80,0);c.run();c.normal(0x11111101);check(c.index_count==0,"network query consumes only AL despite nonzero returned high bits");}
 {Case c(trace);c.network=1;c.other_index=0xFFFFFFFF;c.m.put(Case::resource+c.formatter_offset-4,7);c.run();c.normal(0x11111101);check(c.index_count==2,"raw indexDWORD arithmetic wraps without an invented signed clamp");}
 {Case c(trace);c.m.put(0x42515D80,0x160000);c.on_return=[](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p==Primitive::Integer&&e.native().call.instruction==0x41B71232)phase.gp[U(R::Ebx)]=0xAABBCCFE;};c.run();c.normal(0xAABBCC01);}
 {Case c(trace);c.m.put(0x42515D80,0x160000);c.on_return=[](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p==Primitive::Integer&&e.native().call.instruction==0x41B71232)phase.gp[U(R::Ebx)].reset();};c.run();check(c.cpu.reg(R::Eax).read_masked(0xFF)==1&&c.cpu.reg(R::Ebx).read()==0x11111111&&c.cpu.reg(R::Esp).read()==c.esp_after,"SETE BL and metadata MOV preserve available AL across unknown returned high24 and restored caller EBX");rejected([&]{(void)c.cpu.reg(R::Eax).read();},"unconsumed raw EAX high24 remains unavailable rather than zero-filled");}
 {Case c(trace);c.on_return=[](Primitive p,const Entry&,Phase& phase,FpPhase&){if(p==Primitive::Network)phase.gp[U(R::Ebx)]=0xAABBCCFE;};c.run();c.normal(0xAABBCCFE);}
 for(bool call_alias:{false,true}){Case c(trace);c.final_table=call_alias?c.frame-0x38:c.frame+0x74;c.final_target=0xABCDEF12;c.m.put(0x160000,c.final_table);c.m.put(0x42515D80,0x160000);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Network)c.store(e,c.final_table+0x34,c.final_target);if(p==Primitive::Integer&&e.native().call.instruction==0x41B71232)check(word(e.stack_bytes(c.final_table+0x34,4))==(call_alias?0x41B71234u:0xFFFFFFFFu),"final target remains captured across actual frame+A8 store and CALL-word alias");};c.run();c.normal(0x11111101);}
 {Case c(trace);c.fs_after=0x55667788;c.on_return=[&](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p!=Primitive::Network)return;const auto old=e.stack_bytes(c.frame,0xB0);const std::vector<std::uint8_t> copy(old.begin(),old.end());e.native().storage.write_bytes(0x7000,copy);c.store(e,0x70A0,c.fs_after);phase.gp[U(R::Esi)]=0x7000;};c.run();c.normal(0x11111101);check(c.m.reads[0x70A0]==1,"current returned ESI redirects real saved FS0 and subsequent frame reads");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p!=Primitive::Network)return;const auto old=e.stack_bytes(c.frame,c.bp-c.frame+12);const std::vector<std::uint8_t> copy(old.begin(),old.end());e.native().storage.write_bytes(0x7000,copy);const U moved_bp=0x7000+c.bp-c.frame;phase.gp[U(R::Esi)]=0x7000;phase.gp[U(R::Ebp)]=moved_bp;phase.gp[U(R::Esp)]=0x7000;c.esp_after=moved_bp+12;};c.run();c.normal(0x11111101);}
 {Case c(trace);c.cold(2);c.on_return=[](Primitive p,const Entry&,Phase&,FpPhase& phase){if(p==Primitive::Header||p==Primitive::Formatter)for(U n=0;n<8;++n){auto& b=phase.fields[index({Field::XmmRegister,std::uint8_t(n)})];b.size=16;b.bytes.fill(0xCC);}};c.run();c.normal(0x11111101);check(c.formatter_count==2&&c.find_count==1,"source regenerates each fixed buffer after actual header/formatter volatile FP clobbers");}
 for(bool formats:{false,true}){Case c(trace);if(formats)c.cold(2);c.capture_fp=false;for(auto& field:c.fpin.initial.fields)field.size=0;c.run();c.normal(0x11111101);check(c.mode_count==1&&(!formats||c.formatter_count==2),"relation acquires neither unavailable FP controls/x87 nor old XMM destination bytes beyond source definitions");}
 {Case c(trace);c.mode=6;c.run();check(c.flags.read(0x8D5)==0x44,"mode6 SETE and final flag-neutral restores preserve exact equality CMP flags");}
 for(U residue=0;residue<16;++residue){Case c(trace,0x6000+residue);c.cold(2);c.run();c.normal(0x11111101);check((c.frame&15)==0&&c.formatter_count==2,"aligned native frame and all fixed-buffer paths preserve physical returns at every caller residue");}
 for(U guard:{Case::mode_guard,Case::team_guard,Case::array_guard,Case::resource_guard,Case::convar_guard,Case::shared_guard}){Case c(trace);c.mode=guard==Case::mode_guard?6:0;c.network=guard==Case::array_guard||guard==Case::resource_guard?1:0;if(guard==Case::shared_guard)c.m.put(Case::mode_guard,1),c.mode=6;c.m.put(guard,1);c.skip_headers.insert(guard);c.run();c.normal(0x11111101);check(c.atexit_count==0,"live header-skip paths do not manufacture property table cleanup");}
 for(U site:{0x41B70B14u,0x41B713C3u,0x41B71604u}){Case c(trace);if(site==0x41B713C3){c.network=1;c.m.put(Case::resource_guard,1);}if(site==0x41B71604)c.m.put(Case::convar_guard,1);c.bindings.missing=site;rejected([&]{c.run();},"three actual runtime bindings have no pinned-literal fallback");check(c.find_count==0&&c.formatter_count==0,"missing reached runtime operand retains only its exact earlier native prefix");}
 {Case c(trace);c.network=1;c.m.put(Case::resource_guard,1);c.m.short_address=0x310000;rejected([&]{c.run();},"signature bound-token dereference is an actual separate source read");check(c.m.peek(0x42515C80)==0x300000&&c.index_count==0,"short signature cell stops before resource publication or index calls");}
 for(U branch:{0u,1u,2u}){Case c(trace);const U cache=branch==0?0x42515DB0u:branch==1?0x424FDDBCu:0x42515DA0u;c.mode=branch==0?6:0;c.network=branch==2?1:0;c.m.put(branch==0?Case::mode_guard:branch==1?Case::team_guard:Case::array_guard,1);if(branch==0)c.raw_mode=0x12000;else if(branch==1)c.raw_team=0x12000;else c.raw_array=0x12000;c.seed();c.m.failed_address=cache;c.m.prefix=2;rejected([&]{c.run();},"partial real property cache publication propagates before footer");check(c.m.peek(cache)==0x2000,"cache publication retains exact written little-endian prefix without rollback");}
 std::map<U,U> native_sites;for(U branch:{0u,1u,2u}){Case probe(false);probe.cold(branch);probe.run();for(U site:probe.calls)native_sites.try_emplace(site,branch);}check(native_sites.size()==42,"fixture inventory covers all42 named native CALLsites apart from six direct properties");
 for(const auto& [site,branch]:native_sites){Case c(trace);c.cold(branch);c.throw_site=site;rejected([&]{c.run();},"every actual named native dependency failure propagates");check(c.calls.back()==site&&c.m.peek(Case::entity+0x500)==0x76543210,"named native failure retains its actual completed prefix");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"failed joint poisons shared CPU");rejected([&]{(void)c.fp.read_field({Field::XmmRegister,0},0,4);},"failed joint poisons shared FP");rejected([&]{(void)c.flags.read(1);},"failed joint poisons matching condition phase");}
 {Case c(trace);auto invalid=c.parent;++invalid.phase.ordinal;rejected([&]{fc::candidate_relation_41b70a30_with_abi_ordinary(invalid,c.cpu,c.fp,c.flags,c.components);},"forged relation entry rejected before prologue");check(c.m.writes.empty(),"forged entry makes no physical stores");}
}
}
int main(){using namespace relation_shared_fixture;try{for(bool trace:{false,true}){paths(trace);guards(trace);current_and_failures(trace);}check(coverage.size()==941,"all941 selected relation rows reached");std::ofstream out("relation-shared-native-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"relation shared native: "<<checks<<" checks passed; "<<coverage.size()<<" of941 rows reached\n";return 0;}catch(const std::exception& e){std::cerr<<"relation shared after "<<checks<<": "<<e.what()<<'\n';return 1;}}
