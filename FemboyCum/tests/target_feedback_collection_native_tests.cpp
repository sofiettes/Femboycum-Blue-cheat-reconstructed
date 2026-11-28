#include "fc/target_feedback_collection_native.hpp"
#include "fc/target_feedback_compact_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "native_ucomiss_memory_fixture.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace collection_native_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Field=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;using Bytes=fc::CandidateNativeFpBytes;
using Op=fc::CandidateNativeFpOpcode;using Request=fc::CandidateNativeFpInstruction;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
std::size_t checks{};std::set<U> coverage,origin_sites;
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
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{if(!phases.contains(p.ordinal)||!phases.at(p.ordinal).gp[U(r)])throw Failure{};return *phases.at(p.ordinal).gp[U(r)];}
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{if(!phases.contains(p.ordinal))throw Failure{};const auto& m=phases.at(p.ordinal).stack;scratch.clear();for(U i=0;i<n;++i){if(!m.contains(a+i))throw Failure{};scratch.push_back(m.at(a+i));}return scratch;}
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
// This builds the exact extended representation of an authored binary32 return.
// It is no implementation or observation of the original CRT math algorithm.
void return_float(FpPhase& p,U value){
    const U sign=value>>31,exponent=(value>>23)&255,frac=value&0x7FFFFF;
    U tag=0,biased=0;W significand=0;
    if(exponent==255){biased=0x7FFF;significand=(W(1)<<63)|(W(frac)<<40);tag=2;}
    else if(exponent){biased=exponent-127+16383;significand=W(0x800000|frac)<<40;}
    else if(frac){const U count=std::bit_width(frac);biased=U(int(count)-150+16383);significand=W(frac)<<(64-count);}
    else tag=1;
    const U sw=get(p,{Field::X87StatusWord,0}),top=(((sw>>11)&7)+7)&7;
    put(p,{Field::X87StatusWord,0},(sw&~0x3800u)|(top<<11));const U tw=get(p,{Field::X87TagWord,0});put(p,{Field::X87TagWord,0},(tw&~(3u<<(top*2)))|(tag<<(top*2)));
    auto& b=p.fields[index({Field::X87PhysicalRegister,std::uint8_t(top)})];b.size=10;
    for(U n=0;n<8;++n)b.bytes[n]=std::uint8_t(significand>>(n*8u));b.bytes[8]=std::uint8_t(biased);b.bytes[9]=std::uint8_t((biased>>8)|(sign<<7));
}
struct Data final:fc::CandidateEntryStateNativeData{std::vector<U> sites;U tls_array_word_for_fs2c_load(U site)override{sites.push_back(site);return 0x44000;}};
struct Backend final:fc::CandidateNativeFpInstructionBackend {
    fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;fc::fixtures::UcomissMemoryFixtureFp compare;
    std::vector<Request> requests;std::function<void(const Request&)> observer;
    fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{requests.push_back(r);if(observer)observer(r);if(r.opcode==Op::Ucomiss)return compare.prepare_instruction(r,v);if(r.opcode==Op::Addss||r.opcode==Op::Subss||r.opcode==Op::CmpLtSs)return scalar.prepare_instruction(r,v);return ordinary.prepare_instruction(r,v);}
};
struct Case;
struct Effects final:fc::TargetFeedbackCollectionNativeEffects,fc::CandidateResourceCrtNativeEffects,fc::PointScalarArmorNativeEffects {
    Case& c;explicit Effects(Case& owner):c(owner){}
    void complete(const Entry&,const View&,U cleanup=0,std::optional<U> ax={},std::optional<U> result={});
    void atan2_4202f7d0(const Entry&,const View&)override;void classify_42026d1b(const Entry&,const View&)override;void fmod_42031040(const Entry&,const View&)override;void grow_412f0f50(const Entry&,const View&)override;
    void initialize(U,const Entry&,const View&);
    void thread_header_41da7c6a(const Entry& e,const View& v)override{initialize(0,e,v);}void thread_footer_41da7ce4(const Entry& e,const View& v)override{initialize(1,e,v);}void register_atexit_41da7e9b(const Entry& e,const View& v)override{initialize(2,e,v);}
    void actor_virtual24_from_target(const Entry&,const View&,U,U)override{throw Failure{};}void actor_virtual28_from_target(const Entry&,const View&,U,U)override{throw Failure{};}void diagnostic_formatter_41bc0660(const Entry&,const View&)override{throw Failure{};}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::TargetFeedbackCollectionNativeComponents&);
struct Case {
    static constexpr U slot=0x20000,out=0x21000,current=0x30000,actor=0x80000,cell=0x24000,descriptor=0x25000,array=0x26000,optional=0x27000,entry_fs=0x12349876;
    Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
    Data data;Backend backend;Effects effects;fc::TargetFeedbackCollectionNativeComponents components;fc::CandidateNativeCallBoundary parent;
    U q,bp,active_output=out,origin=0x2000,atan_result=0,throw_site{},grow_count{},fmod_count{},optional_token=0;bool trace,skip_header{},repopulate_table=true,forbid_legacy_growth{};
    std::vector<U> entries,calls;std::vector<std::array<double,2>> atan_args,fmod_args;std::vector<U> classifications;std::map<U,U> fmod_results;
    std::function<void(const Entry&,Phase&)> on_return;std::function<void(U,const Entry&)> on_algorithm;
    Case(bool t,U top=0x6000,U caller=0x413FE7D4):cpu(m,{0x1000,0x10000,"authored collector and returned native stack envelope"},inputs,724),fp(fpin,724),flags(724),effects(*this),components{data,effects,effects,effects,backend,{}},q(top),bp(top-8),trace(t){
        for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,q);cpu.define_register(R::Ecx,slot);cpu.define_exception_chain_head(entry_fs);parent=cpu.begin_call(caller,5);
        m.put(q,out);m.put(q+4,current);m.put(q+8,0);for(U a=q-0x200;a<q-4;++a)m.byte(a,0xA5);
        m.put(out,0x50000);m.put(out+4,0x5000C);m.put(out+8,0x50800);
        m.put(current,0);m.put(current+4,0);m.put(current+0x60,0);m.put(current+0x68,0);m.put(current+0x80,0);m.put(current+0xB0,1);
        m.put(0x424AFD68,0x43000);m.put(0x43000,actor);m.put(0x424FD7AC,0);m.put(0x424F4B24,origin);m.put(0x42518540,3);m.put(0x4400C,0x45000);m.put(0x45008,0);m.put(0x424B1C50,0);
        m.put(actor+origin,0);m.put(actor+origin+4,0);m.put(slot+0x20,cell);m.put(slot+0x2C,6);m.put(slot+0x30,0);m.put(cell,descriptor);m.put(descriptor+4,array);m.put(descriptor+8,8);m.put(optional,0);
        m.put(0x4206CEE0,0x42652EE0);m.put64(0x4206CDC8,0x4076800000000000ull);m.put(0x4206CDD0,0xC3B40000);m.put(0x4206CDD4,0x43340000);m.put(0x4206CDD8,0x43B40000);m.put(0x4206CDDC,0xC3340000);m.put(0x4206CDE0,0x420C0000);for(U n=0;n<4;++n)m.put(0x4205A540+n*4,0x7FFFFFFF);
        seed();
        constexpr std::array<U,9> sites{0x414C3925u,0x414C3992u,0x414C3A4Du,0x414C3B06u,0x414C3C23u,0x414C3E76u,0x414C4009u,0x414C40CDu,0x414C4246u};
        constexpr std::array<U,9> offsets{0x60u,0x5Cu,0x58u,0x54u,0x50u,0x40u,0x4Cu,0x48u,0x44u};
        for(U n=0;n<9;++n){auto& location=components.origins.result_stores[n];location.virtual_instruction=0x71000000u+n*4;location.code_selector=std::uint16_t{0x33};location.data_selector=std::uint16_t{0x2B};location.x87_opcode=std::uint16_t{0x15D};}
        backend.observer=[this,sites,offsets](const Request& r){if(r.opcode!=Op::Fstp32)return;const auto it=std::find(sites.begin(),sites.end(),r.origin.evidence_instruction);check(it!=sites.end(),"only actual selected FSTP32 result sites");const U n=U(it-sites.begin());origin_sites.insert(*it);check(r.origin.virtual_instruction==0x71000000u+n*4&&r.origin.memory_token==bp-offsets[n],"each actual result store keeps its separately supplied genuine PC and current physical destination");check(r.origin.code_selector==std::uint16_t{0x33}&&r.origin.data_selector==std::uint16_t{0x2B}&&r.origin.x87_opcode==std::uint16_t{0x15D},"result metadata is forwarded without evidence-derived selector/opcode fallback");};
        m.reads.clear();m.writes.clear();
    }
    void seed(fc::CandidateStorageEffects* checked=nullptr){
        const auto store=[&](U a,U value){if(checked){const auto b=bytes(value);checked->write_bytes(a,b);}else m.put(a,value);};
        store(0x424F4B04,0x90000);store(0x424F4B08,0x9002C);store(0x424F4B0C,0x9002C);store(0x90000,0x66A47C54);store(0x9000C,0);store(0x90010,0x91000);store(0x90014,0x91008);store(0x9001C,0x94000);store(0x90020,0x94000);store(0x91000,0xA07B2CB7);store(0x91004,0x95000);store(0x9502C,origin);
    }
    U entry(U a=1,U b=1,U special=1,U flag6=0,U flag5=0,U angle=0,U angle2=0){const U token=0x40000+U(entries.size())*0x100;const U logical=m.peek(slot+0x2C)+U(entries.size());entries.push_back(token);m.put(array+(logical&7)*4,token);m.put(slot+0x30,U(entries.size()));m.byte(token+0x18,a);m.byte(token+0x19,b);m.byte(token+0x34,special);m.byte(token+0x1C,flag6);m.byte(token+0x1B,flag5);m.put(token+0x20,angle);m.put(token+0x24,angle2);return token;}
    void run(){m.put(q+8,optional_token);if(trace)traced(parent,cpu,fp,flags,components);else fc::collect_target_feedback_414c3840_with_abi_ordinary(parent,cpu,fp,flags,components);}
    std::vector<U> result(){std::vector<U> out_values;for(U a=m.peek(out);a!=m.peek(out+4);a+=4){if(out_values.size()>32)throw Failure{};out_values.push_back(m.peek(a));}return out_values;}
    void normal(){check(cpu.reg(R::Esp).read()==q+12,"collector real RET12 owns three physical formals");check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Esi).read()==0x22222222,"collector restores four actual saved GP cells");check(cpu.exception_chain_head()==entry_fs,"collector restores actual FS0 saved on physical stack");}
};
double argument(const Entry& e,U offset){const auto b=e.stack_bytes(e.native().call.entry_esp+offset,8);W value=0;for(U n=0;n<8;++n)value|=W(b[n])<<(n*8u);return std::bit_cast<double>(value);}
void Effects::complete(const Entry& e,const View& before,U cleanup,std::optional<U> ax,std::optional<U> result){
    const auto call=e.native().call;check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"named collector dependency has actual physical return word");
    Phase returned;for(U n=0;n<8;++n)returned.gp[n]=e.reg(R(n)).read();returned.gp[U(R::Esp)]=call.entry_esp+4+cleanup;returned.fs=c.cpu.exception_chain_head();if(ax)returned.gp[U(R::Eax)]=*ax;
    FpPhase numeric=c.fpin.initial;for(auto k:keys())if(index(k)<20)numeric.fields[index(k)]=before.read_field(k,0,width(k));if(result)return_float(numeric,*result);
    if(c.on_return)c.on_return(e,returned);returned.stack=c.m.cells;c.inputs.phases.emplace(call.phase.ordinal,std::move(returned));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
}
void Effects::atan2_4202f7d0(const Entry& e,const View& v){c.calls.push_back(e.native().call.instruction);c.atan_args.push_back({argument(e,4),argument(e,12)});if(c.on_algorithm)c.on_algorithm(0,e);if(c.throw_site==e.native().call.instruction)throw Failure{};complete(e,v,0,{},c.atan_result);}
void Effects::classify_42026d1b(const Entry&,const View&){throw Failure("collector must invoke recovered native classifier source");}
void Effects::fmod_42031040(const Entry& e,const View& v){c.calls.push_back(e.native().call.instruction);const double value=argument(e,4),modulus=argument(e,12);c.fmod_args.push_back({value,modulus});check(modulus==360.0,"physical fmod second argument is exact live binary64 modulus");++c.fmod_count;const U result=c.fmod_results.contains(c.fmod_count)?c.fmod_results.at(c.fmod_count):bits(float(std::fmod(value,modulus)));if(c.on_algorithm)c.on_algorithm(2,e);if(c.throw_site==e.native().call.instruction)throw Failure{};complete(e,v,0,{},result);}
void Effects::grow_412f0f50(const Entry& e,const View& v){
    if(c.forbid_legacy_growth)throw Failure("baseline must enter recovered117 source rather than legacy whole-growth algorithm");
    c.calls.push_back(e.native().call.instruction);const U receiver=e.reg(R::Ecx).read(),position=word(e.stack_bytes(e.native().call.entry_esp+4,4)),source=word(e.stack_bytes(e.native().call.entry_esp+8,4));
    const auto read=[&](U a){return word(e.native().storage.read_bytes(a,4));};
    check(receiver==c.active_output&&position==read(receiver+4)&&position==read(receiver+8),"actual growth entry receives current descriptor/end/capacity");
    const U selected=word(e.native().storage.read_bytes(source,4)),begin=read(receiver),count=(position-begin)/4,next=0x60000+(++c.grow_count)*0x1000;
    const auto write=[&](U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);};for(U n=0;n<count;++n)write(next+n*4,read(begin+n*4));write(next+count*4,selected);write(receiver,next);write(receiver+4,next+(count+1)*4);write(receiver+8,next+0x80);
    if(c.on_algorithm)c.on_algorithm(3,e);if(c.throw_site==e.native().call.instruction)throw Failure{};complete(e,v,8);
}
void Effects::initialize(U kind,const Entry& e,const View& v){
    c.calls.push_back(e.native().call.instruction);const U address=word(e.stack_bytes(e.native().call.entry_esp+4,4));
    check(address==(kind==2?0x412E8B30u:(e.native().call.instruction==0x414C43ABu||e.native().call.instruction==0x414C43EEu)?0x424B1C50u:0x424FD7ACu),"cold collector exact physical CRT/destructor argument");
    const auto store=[&](U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);};
    if(kind==0)store(address,c.skip_header?0u:0xFFFFFFFFu);if(kind==1){store(address,0);if(address==0x424B1C50u&&c.repopulate_table)c.seed(&e.native().storage);}
    if(c.on_algorithm)c.on_algorithm(4+kind,e);if(c.throw_site==e.native().call.instruction)throw Failure{};complete(e,v);
}
} // namespace collection_native_fixture

#define FC_COLLECTION_NATIVE_TRACE(va,cpu,fp,flags) (::collection_native_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define collect_target_feedback_414c3840_with_abi_ordinary collection_native_test_trace
#include "../src/target_feedback_collection_native.cpp"
#undef collect_target_feedback_414c3840_with_abi_ordinary
#undef FC_COLLECTION_NATIVE_TRACE
namespace collection_native_fixture {
void traced(const fc::CandidateNativeCallBoundary& p,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::TargetFeedbackCollectionNativeComponents& components){fc::collection_native_test_trace(p,cpu,fp,flags,components);}

void normal_paths(bool trace){
    {Case c(trace);c.run();c.normal();check(c.result().empty()&&c.m.peek(Case::out+8)==0x50800,"empty ring retains original allocation/capacity and clears only end");check(c.fmod_count==3&&c.atan_args==std::vector<std::array<double,2>>{{0,0}},"empty ring still performs actual initial math calls");}
    {Case c(trace);c.m.put(Case::actor+c.origin,bits(10));c.m.put(Case::actor+c.origin+4,bits(20));c.m.put(Case::current,bits(5));c.m.put(Case::current+4,bits(3));c.m.put(Case::current+0x68,bits(370));c.m.put(Case::current+0x60,bits(-380));c.entry();c.entry();c.entry();c.run();c.normal();check(c.result()==c.entries,"ring preserves pointer identity, start6 wrap and order");check(c.atan_args==std::vector<std::array<double,2>>{{17,5}},"atan2 reads actual widened DY/DX physical arguments");check(c.fmod_args==std::vector<std::array<double,2>>{{0,360},{370,360},{-380,360}},"initial three physical fmod calls keep grouped differences");}
    for(U raw6:{0u,1u,2u,255u})for(U raw5:{0u,1u,2u,255u})for(U bit6:{0u,1u})for(U bit5:{0u,1u}){Case c(trace);c.m.put(Case::current+0xB0,1|(bit6<<6)|(bit5<<5));const U token=c.entry(0x80,0,0,raw6,raw5);c.run();c.normal();check(c.result()==(raw6==bit6&&raw5==bit5?std::vector<U>{token}:std::vector<U>{}),"native BT/SBB byte equality does not normalize raw flags");}
    for(float angle:{-350.f,-35.f,35.f,std::nextafter(35.f,100.f),180.f,350.f}){Case c(trace);c.m.put(Case::current+0xB0,0);const U token=c.entry(0,1,1,0,0,bits(angle));c.run();c.normal();const bool yes=angle==-350||angle==-35||angle==35||angle==350;check(c.result()==(yes?std::vector<U>{token}:std::vector<U>{}),"wrapped angular filter retains exact35 equality and ordered above rejection");}
    for(bool optional:{false,true})for(bool dual:{false,true})for(bool rejected_angle:{false,true}){Case c(trace);c.m.put(Case::current+0xB0,0);c.m.put(Case::current+0x80,dual?1u:0u);if(optional){c.optional_token=Case::optional;c.m.put(Case::optional,1);}const U token=c.entry(0,dual?0u:1u,1,0,0,0,rejected_angle?bits(100):0);if(optional&&!dual&&rejected_angle)c.m.put(token+0x20,bits(100));c.run();c.normal();check(c.result()==std::vector<U>{token},"optional/dual fallback preserves actual ring identity");}
    for(U raw:{0x7F800000u,0x7FC01234u,0x7F801234u}){Case c(trace);c.m.put(Case::current+0xB0,0);const U token=c.entry(0,1);c.m.put(token+0x20,raw);c.run();c.normal();check(c.result()==std::vector<U>{token}&&c.fmod_args.back()[0]==0,"actual classifier AX maps nonfinite difference to zero before fmod");}
    {Case c(trace);c.m.put(Case::current+0xB0,0);const U token=c.entry(0,1);c.fmod_results[4]=0x7FC01234;c.run();c.normal();check(c.result()==std::vector<U>{token},"unordered UCOMISS angle does not take JA rejection");}
    {Case c(trace);c.m.put(Case::current+0xB0,0);c.run();c.normal();check(c.result().empty(),"empty unflagged single-angle branch returns without a scan");}
    {Case c(trace);c.atan_result=0x7F800000;c.m.put(Case::current+0x68,0x7FC01234);c.m.put(Case::current+0x60,0x7F800000);c.run();c.normal();check(c.fmod_args==std::vector<std::array<double,2>>({{0,360},{0,360},{0,360}}),"all three initial nonfinite classification corridors zero their actual operand");}
    {Case c(trace);c.optional_token=Case::optional;c.m.put(Case::optional,1);const U token=c.entry(0,0,1,0,0,0x7FC01234);c.run();c.normal();check(c.result()==std::vector<U>{token},"optional first-angle NaN is classified before filtering");}
    {Case c(trace);c.m.put(Case::current+0xB0,0);c.m.put(Case::current+0x80,1);const U token=c.entry(0,0,1,0,0,0x7FC01234,bits(100));c.run();c.normal();check(c.result()==std::vector<U>{token}&&c.fmod_count==6,"dual first-angle and later fallback each classify their own nonfinite input");}
    {Case c(trace);c.m.put(Case::current+0xB0,0);c.m.put(Case::current+0x80,1);const U token=c.entry(0,0,1,0,0,0,0x7F800000);c.run();c.normal();check(c.result()==std::vector<U>{token},"dual second-angle infinity uses its actual second classifier path");}
}
void growth_routes(bool trace){
    for(U route=0;route<6;++route){Case c(trace);c.m.put(Case::out+8,0x50000);if(route==0){c.optional_token=Case::optional;c.m.put(Case::optional,1);c.entry(0,0);}if(route==1){c.optional_token=Case::optional;c.m.put(Case::optional,1);c.entry(0,0,1,0,0,bits(100));}if(route==2)c.entry();if(route==3){c.m.put(Case::current+0xB0,0);c.entry(0,1);}if(route>=4){c.m.put(Case::current+0xB0,0);c.m.put(Case::current+0x80,1);c.entry(0,0,1,0,0,0,route==5?bits(100):0);}c.run();c.normal();check(c.grow_count==1&&c.result()==c.entries,"each append branch enters actual growth with physical source cell");}
    {Case c(trace);c.m.put(Case::out+8,0x50000);const U first=c.entry();c.entry();const U replacement=c.entry();c.m.put(Case::slot+0x30,2);c.on_algorithm=[&](U kind,const Entry&){if(kind!=3)return;c.m.put(Case::cell,0x28000);c.m.put(0x28004,0x29000);c.m.put(0x28008,8);c.m.put(0x29000+7*4,replacement);c.m.put(Case::slot+0x20,0xDEAD);c.m.put(Case::slot+0x2C,77);c.m.put(Case::slot+0x30,0);};c.run();c.normal();check(c.result()==std::vector<U>({first,replacement}),"growth preserves pass snapshot but refreshes descriptor/array/capacity per iteration");}
}
struct SourceGrowthAlgorithms final:fc::CandidatePointerInsertNativeEffects {
    Case& c;U allocations{},copies{},releases{};std::vector<U> sizes,buffers;
    std::vector<std::array<U,3>> copy_args;std::vector<std::array<U,2>> release_args;
    explicit SourceGrowthAlgorithms(Case& value):c(value){}
    U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
    void allocate_41da7b7c(const Entry& e,const View& v)override{
        check(e.native().call.instruction==0x412F0FD2u,"baseline collector allocation belongs to real117 source");
        const U count=arg(e,0),token=0xA0000+(++allocations)*0x1000;sizes.push_back(count);buffers.push_back(token);
        const std::vector<std::uint8_t> fresh(count,0xCC);e.native().storage.write_bytes(token,fresh);c.effects.complete(e,v,0,token);
    }
    void copy_4200c9a0(const Entry& e,const View& v)override{
        check(e.native().call.instruction==0x412F102Cu,"baseline collector copies prefix through real insertion end corridor");
        const U to=arg(e,0),from=arg(e,1),count=arg(e,2);++copies;copy_args.push_back({to,from,count});
        if(count){const auto b=e.native().storage.read_bytes(from,count);const std::vector<std::uint8_t> captured(b.begin(),b.end());e.native().storage.write_bytes(to,captured);}c.effects.complete(e,v,0,to);
    }
    void release_41da7be5(const Entry& e,const View& v)override{
        check(e.native().call.instruction==0x412F105Eu,"baseline collector releases prior allocation through real insertion source");
        ++releases;release_args.push_back({arg(e,0),arg(e,1)});c.effects.complete(e,v);
    }
    void length_failure_412a24c0(const Entry&,const View&)override{throw Failure("unexpected real growth length terminal");}
    void invalid_header_42028cef(const Entry&,const View&)override{throw Failure("unexpected real growth allocation terminal");}
};
struct CompactAllocations final:fc::TargetFeedbackCompactNativeEffects {
    Case& c;U releases{};explicit CompactAllocations(Case& value):c(value){}
    void collect_414c3840(const Entry&,const View&)override{throw Failure("baseline compact must enter recovered collector source directly");}
    void release_41da7be5(const Entry& e,const View& v)override{
        ++releases;check(e.native().call.instruction==0x413FE83Bu,"real compact source invokes its actual release site");
        check(word(e.stack_bytes(e.native().call.entry_esp+4,4))==0xA3000u&&word(e.stack_bytes(e.native().call.entry_esp+8,4))==12u,"real compact releases actual third growth allocation and source-selected capacity bytes");
        c.effects.complete(e,v);
    }
    void terminal_42028cef(const Entry&,const View&)override{throw Failure{};}
};
void real_collection_growth_routes(){
    for(U route=0;route<6;++route){Case c(false);c.forbid_legacy_growth=true;c.m.put(Case::out+8,0x50000);
        if(route==0){c.optional_token=Case::optional;c.m.put(Case::optional,1);c.entry(0,0);}
        if(route==1){c.optional_token=Case::optional;c.m.put(Case::optional,1);c.entry(0,0,1,0,0,bits(100));}
        if(route==2)c.entry();if(route==3){c.m.put(Case::current+0xB0,0);c.entry(0,1);}
        if(route>=4){c.m.put(Case::current+0xB0,0);c.m.put(Case::current+0x80,1);c.entry(0,0,1,0,0,0,route==5?bits(100):0);}
        c.m.put(c.q+8,c.optional_token);SourceGrowthAlgorithms algorithms(c);fc::CandidatePointerInsertNativeComponents growth{algorithms};
        fc::TargetFeedbackCollectionBaselineNativeComponents bundle{c.components,growth};
        fc::collect_target_feedback_414c3840_with_abi_ordinary(c.parent,c.cpu,c.fp,c.flags,bundle);c.normal();
        check(c.grow_count==0&&algorithms.allocations==1&&algorithms.copies==1&&algorithms.releases==1,"all six collector call corridors directly execute real source growth");
        check(c.result()==c.entries&&c.m.peek(Case::out)==0xA1000&&c.m.peek(Case::out+8)==0xA1004,"real collector single insertion retains literal pointer and capacity");
        check(algorithms.sizes==std::vector<U>{4}&&algorithms.copy_args==std::vector<std::array<U,3>>{{0xA1000,0x50000,0}}&&algorithms.release_args==std::vector<std::array<U,2>>{{0x50000,0}},"all six source growth corridors retain actual zero-capacity allocation/copy/release arguments");
    }
}
void compact_source_chain(){
    Case c(false,0x6000,0x413F88D3);c.cpu.define_register(R::Ecx,Case::current);c.m.put(c.q,0xDEADBEEF);c.m.put(c.q+4,3);c.m.put(0x424B1C98,Case::slot-3*68);
    c.active_output=c.q-0x30;c.bp=c.q-0x44;c.forbid_legacy_growth=true;
    c.m.put(Case::current+0xB0,0x41);const U original=c.entry(1,0,1,1,0);c.m.put(original+0x14,2);c.m.put(original+0x10,0);c.m.byte(original+0x28,1);c.m.put(original+0x30,0xDEADBEEF);
    c.entry(1,0,1,1,0);c.entry(1,0,1,1,0);
    SourceGrowthAlgorithms actual_growth(c);fc::CandidatePointerInsertNativeComponents growth{actual_growth};
    CompactAllocations allocations(c);fc::TargetFeedbackCompactNativeComponents bundle{c.components,allocations,growth};
    fc::read_target_feedback_compact_413fe770_with_abi_baseline_ordinary(c.parent,c.cpu,c.fp,c.flags,bundle);
    check(c.cpu.reg(R::Eax).read()==0xDEADBEEFu&&c.cpu.reg(R::Esp).read()==c.q+8,"real compact/collector chain retains original raw override and RET8");
    check(c.grow_count==0&&actual_growth.allocations==3&&actual_growth.copies==3&&actual_growth.releases==2&&allocations.releases==1,"compact baseline invokes real117 growth source and never legacy whole-growth algorithm");
    check(actual_growth.sizes==std::vector<U>({4,8,12}),"three source growth capacities have independent literal allocator sizes");
    check(actual_growth.copy_args==std::vector<std::array<U,3>>{{0xA1000,0,0},{0xA2000,0xA1000,4},{0xA3000,0xA2000,8}},"source growth issues actual null/one/two element physical prefix copies");
    check(actual_growth.release_args==std::vector<std::array<U,2>>{{0xA1000,4},{0xA2000,8}},"source growth releases prior actual capacity before each new publication");
    for(U n=0;n<3;++n)check(c.m.peek(0xA3000+n*4)==c.entries[n],"real nested insertion retains all original ring entry pointers through compact cleanup");
    check(c.cpu.exception_chain_head()==Case::entry_fs&&c.cpu.reg(R::Ebp).read()==0x44444444u,"both nested physical FS0/frame owners return through current saved cells");
}
void cold_and_failures(bool trace){
    for(bool shared:{false,true})for(bool skip:{false,true}){Case c(trace);c.m.put(0x424FD7AC,1);c.m.put(0x424B1C50,shared?1u:0u);c.skip_header=skip;c.entry();c.run();c.normal();check(c.result()==c.entries,"cold cache initialization joins real property source before actual collection");}
    for(U offset:{0u,0x12000u,0xFFFFFF00u,0xFFFFFFFFu}){Case c(trace);c.origin=offset;c.seed();c.m.put(Case::actor+offset,0);c.m.put(Case::actor+offset+4,0);c.m.put(0x424FD7AC,1);c.run();c.normal();check(c.m.peek(0x424F4B24)==offset,"cold property guard retains exact unsigned offset endpoints");}
    for(U offset:{0x12001u,0xFFFFFEFFu}){Case c(trace);c.origin=offset;c.seed();c.m.put(0x424FD7AC,1);rejected([&]{c.run();},"cold property offset rejects opaque alternatives");check(c.m.peek(Case::out+4)==c.m.peek(Case::out)&&c.atan_args.empty(),"guard failure preserves earlier output-end reset without math");}
    for(U actor:{1u,0x3FFFFu}){Case c(trace);c.m.put(0x43000,actor);rejected([&]{c.run();},"low actor guard rejects before TLS/math");check(c.data.sites.empty()&&c.calls.empty()&&c.m.peek(Case::out+4)==c.m.peek(Case::out),"actor rejection retains real preceding vector reset");}
    {Case c(trace);c.m.put(0x43000,0);c.m.put(c.origin,0);c.m.put(c.origin+4,0);c.run();c.normal();check(c.atan_args==std::vector<std::array<double,2>>{{0,0}},"zero actor follows ordinary guard and reads actual zero-plus-offset coordinates");}
    for(U site:{0x414C3920u,0x414C398Du,0x414C42F6u,0x414C43ABu,0x414C43E2u,0x414C43EEu,0x414C4391u}){Case c(trace);c.throw_site=site;if(site>=0x414C42F6u){c.m.put(0x424FD7AC,1);c.m.put(0x424B1C50,1);}rejected([&]{c.run();},"actual named dependency throw stops at its issued boundary");check(c.calls.back()==site,"no later dependency runs after throw");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"opaque exception poisons later ABI queries");}
    {Case c(trace);c.m.short_address=c.bp-0x1E;rejected([&]{c.run();},"actual closed classifier rejects short high-word operand");check(c.fmod_count==0&&c.cpu.reg(R::Ecx).read()==c.bp-0x20,"classifier failure retains its actual pointer argument before first fmod");}
    for(U prefix=0;prefix<4;++prefix){Case c(trace);c.m.failed_address=Case::out+4;c.m.prefix=prefix;const auto old=bytes(0x5000C),expected=bytes(0x50000);rejected([&]{c.run();},"partial output reset retains actual completed prefix");for(U n=0;n<4;++n)check(c.m.cells[Case::out+4+n]==(n<prefix?expected[n]:old[n]),"exact output reset byte prefix");check(c.calls.empty(),"failed reset precedes math");}
    for(U prefix=0;prefix<4;++prefix){Case c(trace);c.m.failed_address=c.bp-0x60;c.m.prefix=prefix;rejected([&]{c.run();},"partial actual FSTP32 output fails before joint FP commit");for(U n=0;n<4;++n)check(c.m.cells[c.bp-0x60+n]==(n<prefix?0u:0xA5u),"FSTP32 exact completed output prefix");const auto sw=c.fp.read_field({Field::X87StatusWord,0},0,2);check((U(sw.bytes[0])|(U(sw.bytes[1])<<8))==0x3800,"failed numeric output leaves actual returned x87 TOP unpopped");}
    for(U residue=0;residue<16;++residue){Case c(trace,0x6000+residue);c.run();c.normal();}
    {Case c(trace);c.run();rejected([&]{c.run();},"closed collector boundary cannot be reused");}
}
} // namespace collection_native_fixture
int main(){using namespace collection_native_fixture;try{for(bool trace:{false,true}){normal_paths(trace);growth_routes(trace);cold_and_failures(trace);}real_collection_growth_routes();compact_source_chain();check(coverage.size()==724,"all724 selected collector instructions reached through actual public-entry cases");check(origin_sites.size()==9,"all nine actual FSTP32 origin mappings exercised");std::ofstream out("collection-native-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"native collection: "<<checks<<" checks passed; "<<coverage.size()<<" selected rows\n";return 0;}catch(const std::exception& e){std::cerr<<"native collection after "<<checks<<": "<<e.what()<<'\n';return 1;}}
