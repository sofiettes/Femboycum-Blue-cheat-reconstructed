#include "fc/candidate_angle_normalization_native.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "native_scalar_min_max_fixture.hpp"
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

namespace normalization_native_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Field=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;using Bytes=fc::CandidateNativeFpBytes;
using Op=fc::CandidateNativeFpOpcode;using Request=fc::CandidateNativeFpInstruction;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
std::size_t checks{};std::set<U> coverage,origin_sites;
void check(bool value,const char* reason){++checks;if(!value)throw std::runtime_error(reason);}
struct Failure final:std::runtime_error{explicit Failure(const std::string& why="authored native angle input failure"):std::runtime_error(why) {}};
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
        for(U i=0;i<n;++i){if(!cells.contains(a+i))throw Failure("unbound native angle byte at "+std::to_string(a+i));scratch.push_back(cells.at(a+i));}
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
    FpPhase initial;std::map<W,FpPhase> phases;bool unavailable_initial_xmm0{};
    FpInputs(){for(auto k:keys())initial.fields[index(k)].size=std::uint8_t(width(k));put(initial,{Field::X87ControlWord,0},0x37F);put(initial,{Field::X87TagWord,0},0xFFFF);put(initial,{Field::Mxcsr,0},0x1F80);}
    std::span<const std::uint8_t> read(const FpPhase& p,Key k,U o,U n){const auto& b=p.fields[index(k)];if(o+n>b.size)throw Failure{};return {b.bytes.data()+o,n};}
    std::span<const std::uint8_t> bytes_at_entry(Key k,U o,U n)override{if(unavailable_initial_xmm0&&k==Key{Field::XmmRegister,0})throw Failure("unused incoming angle XMM0 was acquired");return read(initial,k,o,n);}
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
struct Backend final:fc::CandidateNativeFpInstructionBackend {
    fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeScalarMinMaxFixture clamps;
    std::vector<Request> requests;std::function<void(const Request&)> observer;
    fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{
        requests.push_back(r);if(observer)observer(r);if(r.opcode==Op::Maxss||r.opcode==Op::Minss)return clamps.prepare_instruction(r,v);
        if(r.opcode==Op::Addss||r.opcode==Op::Subss||r.opcode==Op::CmpLtSs)return scalar.prepare_instruction(r,v);
        auto out=ordinary.prepare_instruction(r,v);
        if(r.opcode==Op::Fstp32&&out.completion==fc::CandidateNativeFpCompletion::Advanced){
            // The numerical fixture intentionally leaves virtual environment
            // fields unbound. This authored adapter additionally knows the two
            // separately supplied actual execution locations for this test.
            out.unbound_environment_count=0;
            const auto mapped=[&](Field field,U value,U count){Bytes b{};b.size=std::uint8_t(count);for(U n=0;n<count;++n)b.bytes[n]=std::uint8_t(value>>(n*8));out.writes[out.write_count++]={{field,0},0,b};};
            if(!r.origin.virtual_instruction||!r.origin.code_selector||!r.origin.memory_token||!r.origin.data_selector||!r.origin.x87_opcode)throw Failure("authored normalization fixture requires each actual FSTP origin");
            mapped(Field::X87InstructionPointer,*r.origin.virtual_instruction,4);mapped(Field::X87InstructionSelector,*r.origin.code_selector,2);
            mapped(Field::X87DataPointer,*r.origin.memory_token,4);mapped(Field::X87DataSelector,*r.origin.data_selector,2);mapped(Field::X87Opcode,*r.origin.x87_opcode,2);
        }
        return out;
    }
};
struct Case;
struct Algorithms final:fc::CandidateAngleNormalizationNativeEffects {
    Case& c;explicit Algorithms(Case& value):c(value){}
    void fmod_42031040(const Entry&,const View&)override;
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,
    fc::CandidateNativeConditionState&,fc::CandidateAngleNormalizationNativeComponents&);
struct Case {
    static constexpr U angles=0x20000,other=0x30000,cookie=0xA123B456;
    Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;
    fc::CandidateNativeConditionState flags;Backend backend;Algorithms algorithms;fc::CandidateAngleNormalizationNativeComponents components;
    fc::CandidateNativeCallBoundary parent;U q,frame,throw_site{},empty_site{},last_phase{};bool trace;
    std::vector<U> sites;std::vector<std::array<double,2>> arguments;
    std::function<void(const Entry&,Phase&,FpPhase&)> on_return;
    std::function<U(U)> result_bits;
    Case(bool t,U top=0x6000):cpu(m,{0x1000,0x10000,"authored normalization frame and redirected stack envelope"},inputs,98),fp(fpin,98),flags(98),algorithms(*this),components{algorithms,backend,{}},q(top),frame(top-0x30),trace(t){
        for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,q);cpu.define_register(R::Ecx,angles);
        cpu.define_exception_chain_head(0x12349876);parent=cpu.begin_call(0x41349102,5);
        for(U a=frame-0x20;a<q-4;++a)m.byte(a,0xA5);for(U a:{angles,other})for(U n=0;n<3;++n)m.put(a+n*4,0);
        m.put(0x42262700,cookie);m.put64(0x4206CDC8,0x4076800000000000ull);
        for(const auto pair:std::array<std::pair<U,U>,8>{{{0x4206CDD0,0xC3B40000},{0x4206CDD4,0x43340000},{0x4206CDD8,0x43B40000},{0x4206CDDC,0xC3340000},{0x4206CDEC,0x42B20000},{0x4206CDF0,0xC2B20000},{0x4206FC10,0xC2340000},{0x4206FC14,0x42340000}}})m.put(pair.first,pair.second);
        for(U n=0;n<2;++n){auto& origin=components.origins.result_stores[n];origin.virtual_instruction=0x71600000u+n*8;origin.code_selector=std::uint16_t(0x33+n*8);origin.data_selector=std::uint16_t(0x2B+n*8);origin.x87_opcode=std::uint16_t(0x15D+n);}
        backend.observer=[this](const Request& r){if(r.opcode!=Op::Fstp32)return;const U n=r.origin.evidence_instruction==0x415737A7?0u:1u;
            check(r.origin.evidence_instruction==(n?0x41573859u:0x415737A7u),"only two genuine normalization FSTP sites");origin_sites.insert(r.origin.evidence_instruction);
            check(r.origin.virtual_instruction==0x71600000u+n*8&&r.origin.memory_token==frame+(n?0x14u:0x18u),"FSTP carries independent actual PC and current ESP output cell");
            check(r.origin.code_selector==std::uint16_t(0x33+n*8)&&r.origin.data_selector==std::uint16_t(0x2B+n*8)&&r.origin.x87_opcode==std::uint16_t(0x15D+n),"individual FSTP selectors/opcode preserved");};
        flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
    }
    void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::normalize_candidate_angles_with_abi_ordinary(parent,cpu,fp,flags,components);}
    void normal(U object=angles,U final_top=0){
        check(cpu.reg(R::Esp).read()==(final_top?final_top:q),"normalization owns physical plain RET without formals");
        check(cpu.reg(R::Eax).read()==object,"normalization returns current ESI pointer in full EAX");
        check(cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Edi).read()==0x33333333,"physical ESI and EDI saves restored");
        check(sites==std::vector<U>{0x415737A2,0x41573854},"exact two fmod CALL occurrences reached in order");
        check(arguments.size()==2&&arguments[0][1]==360.0&&arguments[1][1]==360.0,"both actual double divisor cells consumed");
    }
};
void Algorithms::fmod_42031040(const Entry& e,const View& before){
    const auto call=e.native().call;check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"fmod receives actual physical CALL continuation");
    std::array<double,2> args{};for(U j=0;j<2;++j){const auto bytes=e.stack_bytes(call.entry_esp+4+j*8,8);W value=0;for(U n=0;n<8;++n)value|=W(bytes[n])<<(n*8);args[j]=std::bit_cast<double>(value);}
    c.sites.push_back(call.instruction);c.arguments.push_back(args);
    if(c.throw_site==call.instruction){const auto b=bytes(0x76543210);e.native().storage.write_bytes(Case::other,b);throw Failure{};}
    Phase p;for(R reg:{R::Ebp,R::Esi,R::Edi})p.gp[U(reg)]=e.reg(reg).read();p.gp[U(R::Esp)]=call.pre_call_esp;
    p.fs=0xF0000000u+U(call.phase.ordinal);
    FpPhase numerical;for(auto key:keys())numerical.fields[index(key)]=before.read_field(key,0,width(key));
    const U result=c.result_bits?c.result_bits(call.instruction):bits(float(std::fmod(args[0],args[1])));
    if(c.empty_site!=call.instruction)return_float(numerical,result);
    if(c.on_return)c.on_return(e,p,numerical);p.stack=c.m.cells;c.last_phase=U(call.phase.ordinal);
    c.inputs.phases.emplace(call.phase.ordinal,std::move(p));c.fpin.phases.emplace(call.phase.ordinal,std::move(numerical));
}
} // namespace normalization_native_fixture
#define FC_ANGLE_NORMALIZATION_NATIVE_TRACE(va,cpu,fp,flags) (::normalization_native_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define normalize_candidate_angles_with_abi_ordinary normalize_angles_native_test_trace
#include "../src/candidate_angle_normalization_native.cpp"
#undef normalize_candidate_angles_with_abi_ordinary
#undef FC_ANGLE_NORMALIZATION_NATIVE_TRACE
namespace normalization_native_fixture {
void traced(const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::CandidateAngleNormalizationNativeComponents& parts){fc::normalize_angles_native_test_trace(call,cpu,fp,flags,parts);}
void numerical(bool trace){
    struct Route{U pitch,yaw,roll,p,y,r;};
    const Route routes[]{
        {0,0,0,0,0,0},{0x7FC12345,0x7F800000,0x7F812345,0,0,0xC2340000},
        {0x7F800000,0x7F800001,0,0,0,0},
        {0xC3340000,0x43340000,0x80000000,0xC2B20000,0x43340000,0x80000000},
        {0x43BE0000,0xC3BE0000,0x42C80000,0x41A00000,0xC1A00000,0x42340000},
        {0xC3BE0000,0x43BE0000,0xC2C80000,0xC1A00000,0x41A00000,0xC2340000},
        {0x43340001,0xC3340001,0x7FC12345,0xC2B20000,0x4333FFFF,0xC2340000},
        {0x7F800000,0x7FC12345,0xFF800000,0,0,0xC2340000},
        {0x7F800001,0xFF800000,0x7F800000,0,0,0x42340000},
        {1,0x80000001,0,1,0x80000001,0}};
    for(const auto r:routes){Case c(trace);c.m.put(Case::angles,r.pitch);c.m.put(Case::angles+4,r.yaw);c.m.put(Case::angles+8,r.roll);c.run();c.normal();
        check(c.m.peek(Case::angles)==r.p&&c.m.peek(Case::angles+4)==r.y&&c.m.peek(Case::angles+8)==r.r,"independent literal normalized/clamped angle bits");
        check(c.cpu.exception_chain_head()==0xF0000000u+c.last_phase,"last actual fmod FS0 survives classifier and cookie leaves");
        const auto ip=c.fp.read_field({Field::X87InstructionPointer,0},0,4),dp=c.fp.read_field({Field::X87DataPointer,0},0,4);check(word({ip.bytes.data(),4})==0x71600008&&word({dp.bytes.data(),4})==c.frame+0x14,"last genuine FSTP origin retained");
    }
    // Recovered source must use each currently read constant, without baked bounds.
    {Case c(trace);c.m.put(Case::angles+8,bits(100));c.m.put(0x4206FC14,bits(12));c.run();c.normal();check(c.m.peek(Case::angles+8)==bits(12),"roll upper clamp reads live authored memory");}
    for(U residue=0;residue<8;++residue){Case c(trace,0x6000+residue);c.run();c.normal();const U a=c.frame,out=a+0x24;
        const U expected=((a^0x24u^out)&0x10u)|((std::popcount(out&0xFFu)%2==0)?4u:0u);check(c.flags.read(0x8D5)==expected,"final ADD ESP conditions retained after successful cookie comparator");}
}
void current_state(bool trace){
    {Case c(trace);c.m.put(Case::other,bits(15));c.m.put(Case::other+8,bits(20));c.on_return=[&](const Entry& e,Phase& p,FpPhase&){if(e.native().call.instruction==0x415737A2)p.gp[U(R::Esi)]=Case::other;};c.run();c.normal(Case::other);check(c.m.peek(Case::other)==bits(15)&&c.m.peek(Case::other+8)==bits(20),"current returned ESI directs later angle reads and output pointer");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p,FpPhase&){if(e.native().call.instruction!=0x415737A2)return;const auto old=e.native().storage.read_bytes(c.frame,0x30);const std::vector<std::uint8_t> image(old.begin(),old.end());c.frame=0x7800;e.native().storage.write_bytes(c.frame,image);c.m.put(c.frame+0x20,Case::cookie^c.frame);p.gp[U(R::Esp)]=c.frame;p.gp[U(R::Edi)]=c.frame+0x1C;};c.run();c.normal(Case::angles,0x7830);check(c.m.peek(c.frame-4)==0x415738DF,"cookie CALL follows actual redirected stack");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase&,FpPhase&){if(e.native().call.instruction==0x415737A2){const auto b=bytes(bits(50));e.native().storage.write_bytes(Case::angles,b);}};c.run();c.normal();check(c.arguments[1][0]==50.0,"pitch scalar read stays live after earlier fmod");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase&,FpPhase&){if(e.native().call.instruction==0x415737A2)c.m.put(c.frame+0x10,bits(90));};c.run();c.normal();check(c.arguments[1][0]==0.0,"second scalar local is freshly overwritten before classification");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p,FpPhase&){if(e.native().call.instruction!=0x41573854)return;for(R r:{R::Ebp,R::Edi,R::Eax,R::Ebx,R::Ecx,R::Edx})p.gp[U(r)].reset();};c.run();c.normal();rejected([&]{(void)c.cpu.reg(R::Ebp).read();},"unconsumed final returned EBP remains genuinely unavailable");rejected([&]{(void)c.cpu.reg(R::Ebx).read();},"unconsumed returned EBX remains lazy");}
    for(U rc=0;rc<4;++rc){Case c(trace);c.on_return=[&](const Entry& e,Phase&,FpPhase& p){
        if(e.native().call.instruction!=0x415737A2)return;
        put(p,{Field::X87ControlWord,0},0x37Fu|(rc<<10));
        const U top=(get(p,{Field::X87StatusWord,0})>>11)&7;
        auto& raw=p.fields[index({Field::X87PhysicalRegister,std::uint8_t(top)})];
        const W significand=0x8000008000000000ull;for(U n=0;n<8;++n)raw.bytes[n]=std::uint8_t(significand>>(n*8));raw.bytes[8]=0xFF;raw.bytes[9]=0x3F;
        put(p,{Field::X87TagWord,0},get(p,{Field::X87TagWord,0})&~(3u<<(top*2)));
    };c.run();c.normal();check(c.m.peek(Case::angles+4)==(rc==2?0x3F800001u:0x3F800000u),"genuine FSTP32 rounds authored extended ST0 under current returned x87 RC");
        const auto sw=c.fp.read_field({Field::X87StatusWord,0},0,2),tw=c.fp.read_field({Field::X87TagWord,0},0,2);check((U(sw.bytes[0])|(U(sw.bytes[1])<<8))==0x20&&(U(tw.bytes[0])|(U(tw.bytes[1])<<8))==0xFFFF,"rounded FSTP retains PE and performs both real pops");}
}
void failures(bool trace){
    for(U site:{0x415737A2u,0x41573854u}){Case c(trace);c.throw_site=site;rejected([&]{c.run();},"named fmod failure propagates");check(c.m.peek(Case::other)==0x76543210&&c.sites.back()==site,"prior primitive mutation retained with no later fmod");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"failed fmod poisons CPU");rejected([&]{(void)c.fp.read_field({Field::Mxcsr,0},0,4);},"failed fmod poisons FP");}
    for(U index=0;index<2;++index)for(U prefix=0;prefix<4;++prefix){Case c(trace);c.result_bits=[](U){return 0x3F800000u;};c.m.failed_address=c.frame+(index?0x14u:0x18u);c.m.prefix=prefix;rejected([&]{c.run();},"partial genuine FSTP destination fails before pop");const auto sw=c.fp.read_field({Field::X87StatusWord,0},0,2);check((U(sw.bytes[0])|(U(sw.bytes[1])<<8))==0x3800,"partial FSTP retains returned ST0");const auto b=bytes(0x3F800000);for(U n=0;n<prefix;++n)check(c.m.cells[*c.m.failed_address+n]==b[n],"FSTP publication prefix exact");}
    {Case c(trace);c.m.put(Case::angles+4,bits(20));c.m.missing=Case::angles;rejected([&]{c.run();},"missing later pitch fails after completed yaw publication");check(c.m.peek(Case::angles+4)==bits(20)&&c.sites.size()==1,"missing late operand preserves completed yaw and skips pitch fmod");}
    {Case c(trace);c.m.short_address=Case::angles+4;rejected([&]{c.run();},"short first scalar fails without numeric padding");check(c.sites.empty()&&c.cpu.reg(R::Esp).read()==c.frame,"short scalar preserves actual completed prologue");}
    {Case c(trace);c.m.short_address=c.frame+0x1E;rejected([&]{c.run();},"direct classifier rejects actually consumed short high word");check(c.sites.empty()&&c.cpu.reg(R::Esp).read()==c.frame-12&&c.m.peek(c.frame-4)==0x4157375F,"closed classifier failure retains its physical CALL and two PUSH prefix");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p,FpPhase&){if(e.native().call.instruction==0x415737A2)p.gp[U(R::Esp)].reset();};rejected([&]{c.run();},"actually consumed returned ESP has no ABI fallback");check(c.sites.size()==1,"missing returned ESP stops before second fmod");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase&,FpPhase&){if(e.native().call.instruction==0x41573854)c.m.put(0x42262700,Case::cookie^1);};rejected([&]{c.run();},"cookie reads fresh mutated global");check(c.m.peek(c.frame-4)==0x415738DF&&c.cpu.reg(R::Esp).read()==c.frame-4,"cookie failure retains actual nested CALL return word and omits epilogue");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase&,FpPhase&){if(e.native().call.instruction==0x41573854)c.m.put(c.frame+0x20,0);};rejected([&]{c.run();},"cookie consumes fresh saved local");}
    {Case c(trace);c.cpu.define_register(R::Ecx,c.q-4);c.m.put(c.q,0);c.m.put(c.q+4,0);c.result_bits=[](U){return 0u;};rejected([&]{c.run();},"angle output alias of actual caller return word rejects at physical RET");check(c.m.peek(c.q-4)==0&&c.cpu.reg(R::Esp).read()==c.q-4&&c.cpu.reg(R::Eax).read()==c.q-4,"aliased return word is neither restored nor silently closed");}
    {Case c(trace);auto forged=c.parent;++forged.phase.ordinal;rejected([&]{fc::normalize_candidate_angles_with_abi_ordinary(forged,c.cpu,c.fp,c.flags,c.components);},"forged entry is rejected before source prefix");check(c.m.writes.empty()&&c.sites.empty(),"invalid entry has no authored source effects");}
    {Case c(trace);c.run();rejected([&]{c.run();},"closed normalization boundary cannot be reused");}
}
} // namespace normalization_native_fixture
int main(){using namespace normalization_native_fixture;try{for(bool trace:{false,true}){numerical(trace);current_state(trace);failures(trace);}check(coverage.size()==98,"all98 selected normalization instructions reached");check(origin_sites.size()==2,"both genuine FSTP metadata routes reached");std::ofstream out("angle-normalization-native-coverage.txt");for(U address:coverage)out<<std::hex<<address<<'\n';std::cout<<"angle normalization native: "<<checks<<" checks passed; "<<coverage.size()<<" rows\n";return 0;}catch(const std::exception& e){std::cerr<<"normalization after "<<checks<<": "<<e.what()<<'\n';return 1;}}
