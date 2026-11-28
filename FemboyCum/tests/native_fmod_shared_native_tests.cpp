#include "fc/native_fmod_shared_native.hpp"
#include "native_fmod_x87_fixture.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
namespace fmod_source_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Field=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;using Bytes=fc::CandidateNativeFpBytes;
using Op=fc::CandidateNativeFpOpcode;using Request=fc::CandidateNativeFpInstruction;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
std::size_t checks{};std::set<U> coverage,numeric_sites,origin_sites;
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

Bytes raw80(W value){Bytes b{};b.size=10;const U sign=U(value>>63),exp=U((value>>52)&2047);const W fraction=value&0xFFFFFFFFFFFFFull;W significand=0;U biased=0;if(exp==2047){biased=0x7FFF;significand=0x8000000000000000ull|(fraction<<11);}else if(exp){biased=exp-1023+16383;significand=(0x10000000000000ull|fraction)<<11;}else if(fraction){const U n=U(std::bit_width(fraction));biased=U(int(n)-1075+16383);significand=fraction<<(64-n);}for(U n=0;n<8;++n)b.bytes[n]=std::uint8_t(significand>>(8*n));b.bytes[8]=std::uint8_t(biased);b.bytes[9]=std::uint8_t((biased>>8)|(sign<<7));return b;}
struct Origins final:fc::NativeFmodSharedNativeOrigins {
 mutable std::vector<U> queries;std::optional<U> missing;bool mapped=true;
 fc::CandidateNativeFpInstructionOrigin value(U site)const{fc::CandidateNativeFpInstructionOrigin o{};if(mapped){o.virtual_instruction=0x75000000u+(site&0xFFFFu)*16;o.code_selector=std::uint16_t(0x33+((site>>4)&3)*8);o.data_selector=std::uint16_t(0x2B+((site>>2)&3)*8);o.x87_opcode=std::uint16_t(site&0x7FF);}return o;}
 fc::CandidateNativeFpInstructionOrigin origin_for_x87_instruction(U site)const override{queries.push_back(site);if(missing==site)throw Failure("missing genuine fmod origin");return value(site);}
};
struct Case;
struct Numeric final:fc::CandidateNativeFpInstructionBackend {
 Case& c;NativeFmodX87Fixture actual;std::vector<Request> requests;std::optional<U> fail;
 explicit Numeric(Case& c):c(c){}fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request&,const View&)override;
};
struct Effects final:fc::NativeFmodSharedNativeEffects {
 Case& c;explicit Effects(Case& c):c(c){}void finish(const Entry&,const View&,bool);
 void guard_check_from_target(const Entry&,const View&,U,U)override;
 void report_42051423(const Entry&,const View&)override;
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::NativeFmodSharedNativeComponents&);
struct Case {
 Memory m;Inputs input;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Origins origins;Numeric numeric;Effects effects;fc::NativeFmodSharedNativeComponents components;fc::CandidateNativeCallBoundary parent;
 U q,bp,frame,expected_esp,checks_called{},reports{},last_phase{},last_checked{},last_slot{},checker_target=0x41DA96E0;bool trace,capture_env=true,throw_check{},throw_report{},check_record=true;std::function<void(const Entry&,Phase&,FpPhase&)> on_check,on_report;
 explicit Case(bool t=false,U top=0x6000,bool incoming_ecx=true):cpu(m,{0x1000,0x10000,"authored complete fmod physical stack"},input,251),fp(fpin,251),flags(251),numeric(*this),effects(*this),components{effects,numeric,origins},q(top),bp(top-8),frame(bp-0x2D4),expected_esp(top),trace(t){
  for(U n=0;n<8;++n)if(incoming_ecx||R(n)!=R::Ecx)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,q);cpu.define_exception_chain_head(0x12349876);for(U n=0;n<0x1200;++n)m.byte(q-0x1000+n,0xA5);set_args(9.5,4);parent=cpu.begin_call(0x415737A2,5);
  m.put(0x42528B58,0);m.put(0x42529000,checker_target);for(U n=0;n<0x50;++n)m.byte(0x4216A840+n,0);m.byte(0x4216A840,4);for(U n=0;n<5;++n)m.byte(0x4216A841+n,U("fmod"[n]));m.byte(0x4216A84D,2);m.byte(0x4216A84E,0x16);
  constexpr std::array<U,16> table{0x420498D0,0x420508C0,0x42050850,0x420507D0,0x420507F0,0x420508C0,0x42050850,0x420507D0,0x42050840,0x42050840,0x42050880,0x42050840,0x420508C0,0x420508C0,0x42050850,0x420508C0};for(U n=0;n<16;++n)m.put(0x4216A850+n*4,table[n]);constexpr std::array<U,16> lut{8,4,8,8,8,4,8,8,0,4,12,8,0,4,12,8};for(U n=0;n<16;++n)m.byte(0x4216BFAE+n,lut[n]);
  put_double(0x4216A5E0,std::numeric_limits<double>::max());put_double(0x4216A5E8,std::numeric_limits<double>::min());put_double(0x4216A5F0,-1536);put_double(0x4216A5F8,1536);put_double(0x4216A600,std::numeric_limits<double>::infinity());put_double(0x4216A608,0);const auto indefinite=raw80(0xFFF8000000000000ull);for(U n=0;n<10;++n)m.byte(0x4216BF80+n,indefinite.bytes[n]);for(U n=11;n<20;++n)fpin.initial.fields[n].size=0;flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 void put_double(U a,double v){m.put64(a,std::bit_cast<W>(v));}void set_args(double x,double y){put_double(q,x);put_double(q+8,y);}U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}void store(const Entry& e,U a,U v){const auto b=bytes(v);e.native().storage.write_bytes(a,b);}
 void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::evaluate_native_fmod_42031040_with_abi_ordinary(parent,cpu,fp,flags,components);}
 Bytes result(){const auto sw=fp.read_field({Field::X87StatusWord,0},0,2);const U top=((U(sw.bytes[0])|(U(sw.bytes[1])<<8))>>11)&7;return fp.read_field({Field::X87PhysicalRegister,std::uint8_t(top)},0,10);}
 void normal(){check(cpu.reg(R::Esp).read()==expected_esp,"fmod owns plain RET and leaves all four formal words for caller cleanup");check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Edi).read()==0x33333333,"internal frames restore four real physical caller saves");check(cpu.exception_chain_head()==(last_phase?0xABCD0000+last_phase:0x12349876),"fmod leaves actual current FS0 without invented restoration");check(numeric.actual.last_host_restored,"single-instruction backend restores host FPU state");}
 void equals(double x){const auto got=result(),want=raw80(std::bit_cast<W>(x));check(got.size==10&&std::equal(got.bytes.begin(),got.bytes.begin()+10,want.bytes.begin()),"recovered remainder matches independent literal extended result");}
};
fc::CandidateNativeFpInstructionEffects Numeric::prepare_instruction(const Request& r,const View& v){requests.push_back(r);numeric_sites.insert(r.origin.evidence_instruction);if(fail==r.origin.evidence_instruction)throw Failure("authored one-instruction failure");const bool comp=r.opcode!=Op::Wait&&r.opcode!=Op::Fnstcw&&r.opcode!=Op::FnstswAx&&r.opcode!=Op::FnstswMemory16&&r.opcode!=Op::Fldcw;if(comp){origin_sites.insert(r.origin.evidence_instruction);const auto o=c.origins.value(r.origin.evidence_instruction);check(r.origin.virtual_instruction==o.virtual_instruction&&r.origin.code_selector==o.code_selector&&r.origin.data_selector==o.data_selector&&r.origin.x87_opcode==o.x87_opcode,"each computational request retains its genuine per-site execution mapping");}if(r.origin.evidence_instruction==0x42048990)check(r.origin.memory_token==c.cpu.reg(R::Ebp).read()-0x76,"final reporter result request owns its actual current EBP token");if(r.opcode==Op::FxchSt)check(r.logical_st_index==1,"all seven decoded FXCH forms exchange actual ST1");return actual.prepare_instruction(r,v);}
void Effects::finish(const Entry& e,const View& before,bool reporting){const auto call=e.native().call;Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=call.entry_esp+4;p.fs=0xABCD0000+U(call.phase.ordinal);FpPhase f=c.fpin.initial;for(auto key:keys())if(index(key)<11||(c.capture_env&&index(key)>=20))f.fields[index(key)]=before.read_field(key,0,width(key));if(reporting&&c.on_report)c.on_report(e,p,f);if(!reporting&&c.on_check)c.on_check(e,p,f);p.stack=c.m.cells;c.input.phases.emplace(call.phase.ordinal,std::move(p));c.fpin.phases.emplace(call.phase.ordinal,std::move(f));c.last_phase=U(call.phase.ordinal);}
void Effects::guard_check_from_target(const Entry& e,const View& v,U checker,U checked){++c.checks_called;c.last_checked=checked;c.last_slot=e.reg(R::Ebx).read();check(checker==c.checker_target&&e.native().call.instruction==0x420507B4&&e.native().call.return_eip==0x420507BA,"actual checker target and six-byte CALL remain captured");check(word(e.stack_bytes(e.native().call.entry_esp,4))==0x420507BA&&e.reg(R::Ecx).read()==checked,"checker receives physical CALL word and separately loaded checked candidate");if(c.throw_check){c.store(e,c.q+0x100,0x76543210);throw Failure("checker native failure");}finish(e,v,false);}
void Effects::report_42051423(const Entry& e,const View& v){++c.reports;const U b=e.reg(R::Ebp).read(),record=c.arg(e,1);check(e.native().call.instruction==0x42048986&&word(e.stack_bytes(e.native().call.entry_esp,4))==0x4204898B&&record==b-0x8E&&c.arg(e,2)==b-0xA4,"reporter receives exact native packed-record and old-CW pointer formals");const U category=c.m.cells.at(0x4216A84E);const U signed_category=(category&0x80)?category|0xFFFFFF00u:category;check(c.arg(e,0)==signed_category,"reporter sign-extends exactly the current descriptor category byte");if(c.check_record){check(word(e.native().storage.read_bytes(record+4,4))==0x4216A841,"record names the actual descriptor string");for(U n=0;n<16;++n)check(e.native().storage.read_bytes(record+8+n,1)[0]==c.m.cells.at(c.q+n),"four native MOVSD stores copy both actual binary64 formal bytes");}if(c.throw_report){c.store(e,c.q+0x100,0x76543210);throw Failure("reporter native failure");}finish(e,v,true);}
}
#define FC_NATIVE_FMOD_SHARED_TRACE(va,cpu,fp,flags) (::fmod_source_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define evaluate_native_fmod_42031040_with_abi_ordinary fmod_source_traced
#include "../src/native_fmod_shared_native.cpp"
#undef evaluate_native_fmod_42031040_with_abi_ordinary
#undef FC_NATIVE_FMOD_SHARED_TRACE
namespace fmod_source_fixture {
void traced(const fc::CandidateNativeCallBoundary& b,fc::CandidateNativeAbiState& c,fc::CandidateNativeFpState& f,fc::CandidateNativeConditionState& s,fc::NativeFmodSharedNativeComponents& n){fc::fmod_source_traced(b,c,f,s,n);}
void paths(bool trace){
 for(const auto& pair:std::array<std::array<double,3>,7>{{{9.5,4,1.5},{-9.5,4,-1.5},{9.5,-4,1.5},{8,4,0},{-8,4,-0.0},{0,4,0},{-0.0,4,-0.0}}}){Case c(trace);c.set_args(pair[0],pair[1]);c.run();c.normal();c.equals(pair[2]);check(c.checks_called==1&&c.reports==0,"ordinary arithmetic enters actual checker and source FPREM without reporter result injection");}
 const std::array<W,4> kinds{std::bit_cast<W>(5.0),0,0x7FF8000000000123ull,0x7FF0000000000000ull};for(U x=0;x<4;++x)for(U y=0;y<4;++y){Case c(trace);c.m.put64(c.q,kinds[x]);c.m.put64(c.q+8,kinds[y]);c.run();c.normal();check(c.checks_called==1&&c.last_slot==0x4216A850+x*16+y*4,"all sixteen independently classified descriptor slot addresses are reached");}
 for(W payload:{0x7FF0000000000001ull,0xFFF0000000000032ull,0x7FF8000000000432ull}){Case c(trace);c.m.put64(c.q,payload);c.m.put64(c.q+8,payload^0x8000000000000000ull);c.run();c.normal();check((c.result().bytes[7]&0x40)!=0,"actual raw80 NaN paths produce a quiet arithmetic result");}
 {Case c(trace);c.set_args(std::ldexp(1.0,900),3);c.run();c.normal();c.equals(1);check(std::count_if(c.numeric.requests.begin(),c.numeric.requests.end(),[](const Request& r){return r.opcode==Op::Fprem;})>1,"source repeats individual partial FPREM instructions until C2 clears");}
 for(U residue=0;residue<16;++residue){Case c(trace,0x6000+residue);c.run();c.normal();c.equals(1.5);}
 {Case c(trace);c.m.byte(0x4216A84E,5);c.m.put(0x42528B58,1);c.run();c.normal();c.equals(1.5);check(c.reports==0,"shared descriptor special-CW alternative and disabled reporting remain source-owned");}
}

// Independent pinned address sets are evidence anchors, not numerical results.
const std::set<U> expected_rows{
 0x42031040u,0x42031045u,0x42048809u,0x4204880Au,0x4204880Cu,0x42048812u,0x42048813u,0x42048816u,
 0x42048819u,0x4204881Eu,0x42048821u,0x42048824u,0x42048827u,0x4204882Cu,0x4204882Fu,0x42048830u,
 0x42048836u,0x4204883Du,0x42048842u,0x42048847u,0x42048848u,0x42048849u,0x4204884Au,0x42048851u,
 0x42048858u,0x4204885Au,0x42048860u,0x42048866u,0x42048868u,0x4204886Au,0x4204886Cu,0x4204886Eu,
 0x42048870u,0x42048872u,0x42048874u,0x42048876u,0x42048879u,0x4204887Fu,0x42048884u,0x4204888Bu,
 0x4204888Fu,0x42048891u,0x42048892u,0x42048894u,0x42048898u,0x4204889Au,0x420488A4u,0x420488A9u,
 0x420488AFu,0x420488B0u,0x420488B1u,0x420488B8u,0x420488BCu,0x420488BFu,0x420488C1u,0x420488C5u,
 0x420488C7u,0x420488C9u,0x420488D0u,0x420488D4u,0x420488D8u,0x420488DAu,0x420488DCu,0x420488E6u,
 0x420488ECu,0x420488EEu,0x420488F0u,0x420488F2u,0x420488F4u,0x420488F6u,0x420488FCu,0x420488FDu,
 0x420488FFu,0x42048900u,0x42048902u,0x42048908u,0x4204890Au,0x42048914u,0x4204891Au,0x4204891Cu,
 0x4204891Eu,0x42048920u,0x42048922u,0x42048924u,0x4204892Au,0x4204892Bu,0x4204892Du,0x4204892Eu,
 0x42048930u,0x42048936u,0x42048937u,0x42048938u,0x4204893Eu,0x4204893Fu,0x42048945u,0x4204894Cu,
 0x4204894Eu,0x4204894Fu,0x42048952u,0x42048958u,0x42048959u,0x4204895Au,0x4204895Eu,0x42048960u,
 0x42048963u,0x42048966u,0x42048967u,0x42048968u,0x4204896Bu,0x42048971u,0x42048977u,0x42048978u,
 0x42048979u,0x4204897Fu,0x42048982u,0x42048985u,0x42048986u,0x4204898Bu,0x4204898Eu,0x4204898Fu,
 0x42048990u,0x42048993u,0x420489CBu,0x420489CCu,0x420489CEu,0x420489D1u,0x420489D2u,0x420489D6u,
 0x420489D9u,0x420489DDu,0x420489E1u,0x420489E3u,0x420489E8u,0x420489ECu,0x420489EFu,0x420489F2u,
 0x420489F6u,0x420489F9u,0x420489FCu,0x420489FFu,0x42048A01u,0x42048A04u,0x42048A05u,0x42048A06u,
 0x420498D0u,0x420498D2u,0x420498D4u,0x420498D5u,0x420498D7u,0x420498D8u,0x420498D9u,0x420498DBu,
 0x420498DDu,0x42050725u,0x42050729u,0x4205072Bu,0x42050732u,0x42050735u,0x42050738u,0x4205073Au,
 0x4205073Cu,0x42050740u,0x42050747u,0x4205074Du,0x42050752u,0x42050754u,0x4205075Au,0x4205075Bu,
 0x42050761u,0x42050768u,0x4205076Au,0x42050770u,0x42050772u,0x42050773u,0x42050779u,0x4205077Bu,
 0x42050781u,0x42050783u,0x42050785u,0x42050787u,0x42050789u,0x4205078Bu,0x4205078Cu,0x4205078Eu,
 0x42050790u,0x42050792u,0x42050794u,0x42050796u,0x42050798u,0x42050799u,0x4205079Bu,0x4205079Du,
 0x4205079Fu,0x420507A2u,0x420507A8u,0x420507AAu,0x420507ACu,0x420507AFu,0x420507B0u,0x420507B1u,
 0x420507B2u,0x420507B4u,0x420507BAu,0x420507BBu,0x420507BCu,0x420507BDu,0x420507D0u,0x420507D2u,
 0x420507D9u,0x420507E0u,0x420507F0u,0x420507F2u,0x420507F4u,0x420507F6u,0x420507F8u,0x420507FAu,
 0x420507FCu,0x42050840u,0x42050842u,0x42050849u,0x42050850u,0x42050856u,0x4205085Cu,0x42050863u,
 0x42050865u,0x4205086Cu,0x4205086Eu,0x42050875u,0x42050877u,0x42050880u,0x42050886u,0x4205088Cu,
 0x42050893u,0x42050895u,0x42050897u,0x4205089Du,0x420508A3u,0x420508AAu,0x420508ACu,0x420508B3u,
 0x420508B5u,0x420508BCu,0x420508BEu,0x420508C0u,0x420508C2u,0x420508C4u,0x420508CAu,0x420508D1u,
 0x420508D3u,0x420508DAu,0x420508DCu
};
const std::set<U> expected_numeric_sites{
 0x4204882Fu,0x42048830u,0x4204885Au,0x42048891u,0x42048892u,0x420488A9u,0x420488AFu,0x420488E6u,
 0x420488ECu,0x420488EEu,0x420488F0u,0x420488F2u,0x420488F4u,0x420488F6u,0x420488FCu,0x420488FDu,
 0x42048902u,0x42048914u,0x4204891Au,0x4204891Cu,0x4204891Eu,0x42048920u,0x42048922u,0x42048924u,
 0x4204892Au,0x4204892Bu,0x42048930u,0x42048968u,0x42048990u,0x420489FCu,0x42048A01u,0x420498D0u,
 0x420498D2u,0x420498D4u,0x420498D5u,0x420498D7u,0x420498DBu,0x42050747u,0x42050752u,0x4205075Au,
 0x4205075Bu,0x42050768u,0x42050770u,0x42050772u,0x42050773u,0x42050779u,0x420507D0u,0x420507F0u,
 0x420507F2u,0x420507F4u,0x420507FAu,0x42050840u,0x42050850u,0x42050856u,0x42050875u,0x42050880u,
 0x42050886u,0x42050895u,0x42050897u,0x4205089Du,0x420508BCu,0x420508C0u,0x420508C2u,0x420508C4u
};
const std::set<U> expected_origin_sites{
 0x4204885Au,0x420488E6u,0x420488ECu,0x420488EEu,0x420488F0u,0x420488F2u,0x420488F4u,0x420488F6u,
 0x42048902u,0x42048914u,0x4204891Au,0x4204891Cu,0x4204891Eu,0x42048920u,0x42048922u,0x42048924u,
 0x42048930u,0x42048968u,0x42048990u,0x420489FCu,0x42048A01u,0x420498D0u,0x420498D2u,0x420498DBu,
 0x42050752u,0x42050768u,0x42050770u,0x42050779u,0x420507D0u,0x420507F0u,0x420507F2u,0x420507F4u,
 0x420507FAu,0x42050840u,0x42050850u,0x42050856u,0x42050875u,0x42050880u,0x42050886u,0x42050895u,
 0x42050897u,0x4205089Du,0x420508BCu,0x420508C0u,0x420508C2u,0x420508C4u
};

void set_stack_value(FpPhase& fp,U logical,const Bytes& value,U tag){const U top=(get(fp,{Field::X87StatusWord,0})>>11)&7,physical=(top+logical)&7;fp.fields[index({Field::X87PhysicalRegister,std::uint8_t(physical)})]=value;const U old=get(fp,{Field::X87TagWord,0});put(fp,{Field::X87TagWord,0},(old&~(3u<<(physical*2)))|(tag<<(physical*2)));}
// The FE/FF, sticky-PE and wide-ST1 cases below use authored synthetic
// returned-CHECK phases. They cover shared generic postprocessor code;
// they are not observations of naturally reached original fmod executions.
void postprocessing(bool trace){
 for(bool nan_first:{false,true}){Case c(trace);c.m.put64(c.q+(nan_first?0:8),0x7FF0000000000123ull);c.run();c.normal();check((c.result().bytes[7]&0x40)!=0,"single signaling operand reaches actual quiet-bit false propagation branch");}
 {Case c(trace);c.on_check=[&](const Entry& e,Phase&,FpPhase&){const std::array<std::uint8_t,2> cw{0x5F,0x03};e.native().storage.write_bytes(c.bp-0xA4,cw);};c.run();c.normal();c.equals(1.5);check(c.reports==0,"unmasked old precision with exact result inspects status without reporting");}
 {Case c(trace);c.on_check=[&](const Entry& e,Phase&,FpPhase& fp){const std::array<std::uint8_t,2> cw{0x5F,0x03};e.native().storage.write_bytes(c.bp-0xA4,cw);put(fp,{Field::X87StatusWord,0},get(fp,{Field::X87StatusWord,0})|0x20);};c.on_report=[&](const Entry& e,Phase&,FpPhase& fp){check(word(e.native().storage.read_bytes(c.arg(e,1),4))==8,"synthetic CHECK sticky precision selects shared record code8");put(fp,{Field::X87StatusWord,0},get(fp,{Field::X87StatusWord,0})&~0x80A0u);};c.run();c.normal();c.equals(1.5);check(c.reports==1,"source precision path reaches real three-formal reporter before old-CW restoration");}
 for(U error:{0xFEu,0xFFu}){Case c(trace);c.on_check=[&](const Entry& e,Phase&,FpPhase&){const std::array<std::uint8_t,1> value{std::uint8_t(error)};e.native().storage.write_bytes(c.bp-0x90,value);};c.run();c.normal();c.equals(1.5);check(c.reports==0,"generic error-byte finite exponent alternatives return through literal precision check");}
 for(bool tiny:{false,true}){Case c(trace);c.set_args(tiny?std::numeric_limits<double>::denorm_min():0.0,4);c.on_check=[&](const Entry& e,Phase&,FpPhase&){const std::array<std::uint8_t,1> value{0xFE};e.native().storage.write_bytes(c.bp-0x90,value);};c.on_report=[&](const Entry& e,Phase&,FpPhase&){check(word(e.native().storage.read_bytes(c.arg(e,1),4))==4,"synthetic CHECK error state drives shared code4 exponent branch");};c.run();c.normal();check(c.reports==1,"synthetic CHECK state covers both shared underflow scale/threshold corridors");}
 for(bool infinite:{false,true})for(U error:{0xFEu,0xFFu}){Case c(trace);c.on_check=[&](const Entry& e,Phase& phase,FpPhase& fp){const std::array<std::uint8_t,1> value{std::uint8_t(error)};e.native().storage.write_bytes(c.bp-0x90,value);c.store(e,0x50000,0x420507D0);phase.gp[U(R::Ebx)]=0x50000;auto x=raw80(std::bit_cast<W>(std::numeric_limits<double>::infinity()));if(!infinite){x.bytes[8]=0xFF;x.bytes[9]=0x43;}set_stack_value(fp,1,x,infinite?2u:0u);};c.on_report=[&](const Entry& e,Phase&,FpPhase&){check(word(e.native().storage.read_bytes(c.arg(e,1),4))==3,"synthetic CHECK wide state selects shared code3 exponent branch");};c.run();c.normal();check(c.reports==1,"synthetic CHECK state covers both shared negative-scale/threshold corridors");}
 {Case c(trace);c.set_args(1,0);c.m.byte(0x4216A84E,0x80);c.on_report=[&](const Entry& e,Phase&,FpPhase&){check(c.arg(e,0)==0xFFFFFF80,"negative descriptor category is passed as full signed DWORD");};c.run();c.normal();check(c.reports==1,"negative raw category reaches the actual error reporter");}
 {Case c(trace);c.set_args(1,0);c.on_report=[&](const Entry& e,Phase& phase,FpPhase&){constexpr U delta=0x2000;for(U at=c.bp-0x320;at<c.bp+0x18;++at){const std::array<std::uint8_t,1> v{c.m.cells.at(at)};e.native().storage.write_bytes(at+delta,v);}const U moved=c.bp+delta;const auto result=std::bit_cast<W>(11.75);for(U n=0;n<8;++n){const std::array<std::uint8_t,1> v{std::uint8_t(result>>(n*8))};e.native().storage.write_bytes(moved-0x76+n,v);}const std::array<std::uint8_t,2> cw{0x7F,0x02};e.native().storage.write_bytes(moved-0xA4,cw);phase.gp[U(R::Ebp)]=moved;phase.gp[U(R::Esp)]=e.native().call.entry_esp+4+delta;c.expected_esp=c.q+delta;};c.run();c.normal();c.equals(11.75);const auto control=c.fp.read_field({Field::X87ControlWord,0},0,2);check((U(control.bytes[0])|(U(control.bytes[1])<<8))==0x27F,"reporter current EBP redirects independent result/control reloads and physical returns");}
}

void current_and_failures(bool trace){
 {Case c(trace,0x6000,false);rejected([&]{(void)c.cpu.reg(R::Ecx).read_masked(0xFFFF0000);},"incoming ECX high16 is genuinely unavailable");c.run();c.normal();c.equals(1.5);check(c.cpu.reg(R::Ecx).read()==0,"CH/CL and masked AND define the complete returned sign mask without acquiring old high16");}
 {Case c(trace);c.on_check=[&](const Entry& e,Phase& p,FpPhase&){c.store(e,0x50000,0x420507F0);p.gp[U(R::Ebx)]=0x50000;};c.run();c.normal();c.equals(0);check(c.last_checked==0x420498D0,"actual handler is reloaded from current returned EBX after CHECK");}
 {Case c(trace);c.on_check=[&](const Entry& e,Phase& p,FpPhase&){for(U n=0;n<4;++n)c.store(e,0x7000+n*4,word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4)));c.store(e,0x7010,c.m.peek(c.frame));p.gp[U(R::Esp)]=0x7000;};c.run();c.normal();c.equals(1.5);}
 {Case c(trace);c.m.put(0x42528B58,1);c.on_check=[&](const Entry& e,Phase&,FpPhase&){c.store(e,c.bp-0xA4,0x37F);};c.run();c.normal();c.equals(1.5);}
 {Case c(trace);c.set_args(1,0);c.on_report=[&](const Entry& e,Phase&,FpPhase&){const auto b=std::bit_cast<std::array<std::uint8_t,8>>(6.25);e.native().storage.write_bytes(c.arg(e,1)+24,b);};c.run();c.normal();c.equals(6.25);check(c.reports==1,"source loads actual reporter-mutated result before restoring CW and returning ST0");}
 for(bool reporting:{false,true}){Case c(trace);if(reporting)c.set_args(1,0);c.throw_check=!reporting;c.throw_report=reporting;rejected([&]{c.run();},"actual native checker/reporter failure propagates");check(c.m.peek(c.q+0x100)==0x76543210,"native failure keeps its completed memory prefix");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"failed native joint poisons CPU");rejected([&]{(void)c.fp.read_field({Field::X87StatusWord,0},0,2);},"failed native joint poisons FP");rejected([&]{(void)c.flags.read(1);},"failed native joint poisons conditions");}
 {Case c(trace);c.origins.missing=0x42048A01;rejected([&]{c.run();},"missing reached genuine origin has no evidence-PC fallback");check(c.checks_called==0&&c.reports==0,"origin failure precedes checker and numerical completion");}
 {Case c(trace);c.m.missing=0x42529000;rejected([&]{c.run();},"missing actual checker pointer fails before CALL");check(c.checks_called==0&&c.cpu.reg(R::Esp).read()==c.frame-16,"pointer failure preserves only the three pushed checker saves and dispatcher return");}
 {Case c(trace);c.on_check=[&](const Entry& e,Phase& p,FpPhase&){c.store(e,0x50000,0xDEADBEEF);p.gp[U(R::Ebx)]=0x50000;};rejected([&]{c.run();},"unknown current computed target stops after CHECK returned phase");check(c.checks_called==1&&c.reports==0,"unknown tail has no completed fmod fallback");}
 for(U prefix=0;prefix<2;++prefix){Case c(trace);c.m.failed_address=c.bp-0xA4;c.m.prefix=prefix;rejected([&]{c.run();},"partial old-CW store preserves actual byte prefix");const std::array<U,2> expected{0x7F,0x03};for(U n=0;n<2;++n)check(c.m.cells.at(c.bp-0xA4+n)==(n<prefix?expected[n]:0xA5),"FNSTCW retains exact written prefix and supplied suffix");check(c.checks_called==0,"failed prologue CW write issues no checker");}
 for(U prefix=0;prefix<8;++prefix){Case c(trace);c.m.failed_address=c.bp-0x2D0;c.m.prefix=prefix;rejected([&]{c.run();},"partial actual FST64 scratch store rejects before postprocessing");const W expected=std::bit_cast<W>(1.5);for(U n=0;n<8;++n)check(c.m.cells.at(c.bp-0x2D0+n)==(n<prefix?std::uint8_t(expected>>(8*n)):0xA5),"FST64 writes exactly its little-endian byte prefix");const auto ip=c.fp.read_field({Field::X87InstructionPointer,0},0,4);check(word({ip.bytes.data(),4})==*c.origins.value(0x420498DB).virtual_instruction,"partial FST64 rejects before prepared x87 environment commit");c.equals(1.5);check(c.checks_called==1&&c.reports==0,"failed result store cannot fabricate error or return");}

 {Case c(trace);c.on_check=[&](const Entry& e,Phase&,FpPhase&){c.store(e,c.last_slot,0x420507F0);};c.run();c.normal();c.equals(0);check(c.last_checked==0x420498D0,"checked target is captured before actual same-cell handler mutation and late reload");}
 {Case c(trace);c.on_check=[](const Entry&,Phase& phase,FpPhase&){for(R r:{R::Eax,R::Ecx,R::Edx})phase.gp[U(r)].reset();};c.run();c.normal();c.equals(1.5);check(c.cpu.reg(R::Ecx).read()==0,"three physical POPs define returned save words without acquiring unavailable native GP");}
 {Case c(trace);c.on_check=[&](const Entry& e,Phase& phase,FpPhase&){const U saved=e.native().call.entry_esp+4;for(U n=0;n<4;++n)c.store(e,0x7000+n*4,word(e.stack_bytes(saved+n*4,4)));c.store(e,0x7010,word(e.stack_bytes(c.frame,4)));phase.gp[U(R::Esp)]=0x7000;};c.run();c.normal();c.equals(1.5);check(c.m.peek(0x700C)==0x42048847&&c.m.peek(0x7010)==0x11111111,"current checker ESP directs POPs and nested returns before independent EBP epilogue");}
 {Case c(trace);c.origins.mapped=false;c.capture_env=false;for(U n=20;n<25;++n)c.fpin.initial.fields[n].size=0;c.run();c.normal();c.equals(1.5);rejected([&]{(void)c.fp.read_field({Field::X87InstructionPointer,0},0,4);},"missing genuine mapping leaves environment unavailable after a real result");}
 for(U prefix=0;prefix<10;++prefix){Case c(trace);c.m.put64(c.q+8,0x7FF8000000000000ull);c.m.failed_address=c.bp-0x9E;c.m.prefix=prefix;rejected([&]{c.run();},"partial raw80 NaN scratch store retains source prefix without pop");const auto expected=raw80(0x7FF8000000000000ull);for(U n=0;n<10;++n)check(c.m.cells.at(c.bp-0x9E+n)==(n<prefix?expected.bytes[n]:0xA5),"FSTP80 preserves exact ten-byte prefix and untouched suffix");const auto sw=c.fp.read_field({Field::X87StatusWord,0},0,2);check(((U(sw.bytes[0])|(U(sw.bytes[1])<<8))&0x3800)==0x3000,"failed FSTP80 does not commit its prepared pop");const auto ip=c.fp.read_field({Field::X87InstructionPointer,0},0,4);check(word({ip.bytes.data(),4})==*c.origins.value(0x42050779).virtual_instruction,"failed FSTP80 retains old FIP before prepared environment commit");const auto tags=c.fp.read_field({Field::X87TagWord,0},0,2);check((U(tags.bytes[0])|(U(tags.bytes[1])<<8))==0x2FFF,"failed raw80 store preserves actual occupied NaN/input tags");const auto raw=c.result();check(std::equal(raw.bytes.begin(),raw.bytes.begin()+10,expected.bytes.begin()),"failed raw80 store retains actual unpopped ST0 bytes");check(c.reports==0,"raw80 failure cannot manufacture later arithmetic or report");}

 {Case c(trace);put(c.fpin.initial,{Field::X87ControlWord,0},0x37E);put(c.fpin.initial,{Field::X87StatusWord,0},0x8081);rejected([&]{c.run();},"source stops at genuine pending-exception delivery before first input load");check(c.checks_called==0&&c.reports==0&&c.numeric.requests.back().origin.evidence_instruction==0x42048A01&&c.m.peek(c.bp-0xA4)==0xA5A5A5A5,"delivered input exception retains loader/prologue prefix without old-CW store or checker");}
 {Case c(trace);c.on_check=[&](const Entry& e,Phase&,FpPhase& fp){const std::array<std::uint8_t,2> cw{0x5F,0x03};e.native().storage.write_bytes(c.bp-0xA4,cw);put(fp,{Field::X87StatusWord,0},get(fp,{Field::X87StatusWord,0})|0x20);};rejected([&]{c.run();},"synthetic saved-control/sticky-PE state delivers at actual final WAIT");check(c.reports==1&&c.numeric.requests.back().origin.evidence_instruction==0x420488AF,"reporter and genuine result load precede final pending-delivery boundary");c.equals(1.5);}
 {Case c(trace);c.m.put(c.parent.entry_esp,0xDEADBEEF);rejected([&]{c.run();},"corrupt real outer RET word rejects after physical restores");check(c.cpu.reg(R::Ebp).read()==0x44444444,"RET failure retains actual saved-register prefix");}
}
void compare_traced_execution(){
 for(const auto& args:std::array<std::array<double,2>,3>{{{9.5,4},{-0.0,4},{1,0}}}){Case direct(false),observed(true);direct.set_args(args[0],args[1]);observed.set_args(args[0],args[1]);direct.run();observed.run();const auto a=direct.result(),b=observed.result();check(std::equal(a.bytes.begin(),a.bytes.begin()+10,b.bytes.begin()),"trace observation preserves exact final extended numerical result");for(Field field:{Field::X87ControlWord,Field::X87StatusWord,Field::X87TagWord}){const auto left=direct.fp.read_field({field,0},0,2),right=observed.fp.read_field({field,0},0,2);check(left.bytes[0]==right.bytes[0]&&left.bytes[1]==right.bytes[1],"ordinary and observed variants retain identical CW/SW/TW");}for(U n=0;n<8;++n)check(direct.cpu.reg(R(n)).read()==observed.cpu.reg(R(n)).read(),"trace observation preserves every current returned GP role");for(U bit:{1u,4u,0x10u,0x40u,0x80u,0x800u}){bool ak=true,bk=true;U av=0,bv=0;try{av=direct.flags.read(bit);}catch(const fc::UnsupportedCandidateNativeAbiPath&){ak=false;}try{bv=observed.flags.read(bit);}catch(const fc::UnsupportedCandidateNativeAbiPath&){bk=false;}check(ak==bk&&(!ak||av==bv),"known and undefined arithmetic condition roles match traced execution");}}
}

}
int main(){using namespace fmod_source_fixture;try{for(bool trace:{false,true}){paths(trace);postprocessing(trace);current_and_failures(trace);}compare_traced_execution();check(coverage==expected_rows,"exact251 union of ordinary and synthetic returned-phase source sites is reached");check(numeric_sites==expected_numeric_sites&&origin_sites==expected_origin_sites,"exact64 request and46 computational origin site sets are reached");std::ofstream out("native-fmod-shared-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"native fmod source: "<<checks<<" checks passed; "<<coverage.size()<<" of251 rows (ordinary + synthetic returned-phase union)\n";return 0;}catch(const std::exception& e){std::cerr<<"native fmod source after "<<checks<<": "<<e.what()<<'\n';return 1;}}
