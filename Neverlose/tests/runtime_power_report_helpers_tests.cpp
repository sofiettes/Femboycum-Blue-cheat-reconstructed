#include "fc/runtime_power_report_helpers.hpp"
#include "native_fmod_x87_fixture.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>

// The reporter below is an authored named-boundary fixture. It supplies actual
// phase words/bytes, never a completed power or wrapper result. Numerical
// transfers use the existing masked one-instruction adapter only.
namespace power_report_test {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using F=fc::CandidateNativeFpField;using K=fc::CandidateNativeFpFieldKey;
using B=fc::CandidateNativeFpBytes;using I=fc::CandidateNativeFpInstruction;
using E=fc::CandidateNativeFpInstructionEffects;using O=fc::CandidateNativeFpOpcode;
using View=fc::CandidateNativeFpReadView;using Entry=fc::CandidateNativePrimitiveEntry;
constexpr K cw{F::X87ControlWord,0},sw{F::X87StatusWord,0},tw{F::X87TagWord,0};
constexpr U All=0x8D5;
std::size_t checks{};const char* stage="start";std::set<U> coverage;
std::function<void(U)> trace_action;
void trace(U site){coverage.insert(site);if(trace_action)trace_action(site);}
void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool caught=false;try{fn();}catch(const fc::UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,why);}
B bits(W value,U count=4){B b{};b.size=std::uint8_t(count);for(U n=0;n<count;++n)b.bytes[n]=std::uint8_t(value>>(8*n));return b;}
std::span<const std::uint8_t> span(const B& b){return {b.bytes.data(),b.size};}
W number(const B& b){W value=0;for(U n=0;n<b.size&&n<8;++n)value|=W(b.bytes[n])<<(8*n);return value;}
bool same(const B& a,const B& b){return a.size==b.size&&std::equal(a.bytes.begin(),a.bytes.begin()+a.size,b.bytes.begin());}
B raw80(W value){
    const U exponent=U((value>>52)&0x7FF);W fraction=value&0xFFFFFFFFFFFFFull;U biased=0;
    if(exponent==0x7FF){biased=0x7FFF;fraction=0x8000000000000000ull|(fraction<<11);}
    else if(exponent){biased=exponent+15360;fraction=0x8000000000000000ull|(fraction<<11);}
    else if(fraction){const U width=U(std::bit_width(fraction));biased=15308+width;fraction<<=64-width;}
    B b=bits(fraction,8);b.size=10;biased|=U((value>>48)&0x8000);b.bytes[8]=std::uint8_t(biased);b.bytes[9]=std::uint8_t(biased>>8);return b;
}
const std::array<K,25>& keys(){static const std::array<K,25> value=[] {
    std::array<K,25> result{};U n=0;result[n++]=cw;result[n++]=sw;result[n++]=tw;
    for(U k=0;k<8;++k)result[n++]={F::X87PhysicalRegister,std::uint8_t(k)};
    for(U k=0;k<8;++k)result[n++]={F::XmmRegister,std::uint8_t(k)};
    result[n++]={F::Mxcsr,0};for(F f:{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector,F::X87DataPointer,F::X87DataSelector})result[n++]={f,0};return result;
}();return value;}
U index(K key){const auto it=std::find(keys().begin(),keys().end(),key);if(it==keys().end())throw std::runtime_error("fixture field key");return U(it-keys().begin());}
U width(K key){return key.field==F::X87PhysicalRegister?10u:key.field==F::XmmRegister?16u:
    key.field==F::Mxcsr||key.field==F::X87InstructionPointer||key.field==F::X87DataPointer?4u:2u;}
struct Event{U site,address,count;bool write;std::vector<std::uint8_t> bytes;};
struct Memory final:fc::CandidateStorageEffects {
    std::map<U,std::uint8_t> cells;std::vector<std::uint8_t> buffer;std::vector<Event> events;
    U site{},prefix{};std::optional<U> fail_site,short_site;
    std::function<void(U,U)> before_read;
    void put(U at,W value,U count=4){const B b=bits(value,count);for(U n=0;n<count;++n)cells[at+n]=b.bytes[n];}
    W peek(U at,U count=4)const{W value=0;for(U n=0;n<count;++n)value|=W(cells.at(at+n))<<(n*8);return value;}
    B capture(U at,U count)const{B b{};b.size=std::uint8_t(count);for(U n=0;n<count;++n)b.bytes[n]=cells.at(at+n);return b;}
    std::span<std::uint8_t> bind_bytes(U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no mutable report fixture binding");}
    std::span<const std::uint8_t> read_bytes(U at,U count)override{
        if(before_read)before_read(at,count);buffer.clear();
        for(U n=0;n<count;++n){if(!cells.contains(at+n))throw fc::UnsupportedCandidateNativeAbiPath("missing report backing byte");buffer.push_back(cells.at(at+n));}
        events.push_back({site,at,count,false,buffer});return {buffer.data(),short_site==site&&count?count-1:count};
    }
    void write_bytes(U at,std::span<const std::uint8_t> value)override{
        events.push_back({site,at,U(value.size()),true,{value.begin(),value.end()}});
        for(U n=0;n<value.size();++n){if(fail_site==site&&n==prefix)throw fc::UnsupportedCandidateNativeAbiPath("authored partial report store");cells[at+n]=value[n];}
    }
    U allocate_41da7b7c(U)override{throw fc::UnsupportedCandidateNativeAbiPath("no report allocator");}
    void copy_4200c9a0(U,U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no report copy");}
    void dispose_41da7be5(U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no report free");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no aligned report free");}
};
struct Phase {std::array<std::optional<U>,8> gp{};std::map<U,std::uint8_t> cells;};
struct AbiInputs final:fc::CandidateNativeAbiInputs {
    std::map<W,Phase> phases;std::vector<std::pair<W,R>> gp_queries;
    std::vector<std::array<W,3>> stack_queries;std::vector<std::uint8_t> buffer;
    std::optional<U> missing_stack;U fs_queries{};
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{
        gp_queries.push_back({p.ordinal,r});if(!phases.contains(p.ordinal)||!phases.at(p.ordinal).gp[U(r)])throw fc::UnsupportedCandidateNativeAbiPath("missing exact returned report GP");return *phases.at(p.ordinal).gp[U(r)];
    }
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U at,U count)override{
        stack_queries.push_back({p.ordinal,at,count});if(missing_stack==at||!phases.contains(p.ordinal))throw fc::UnsupportedCandidateNativeAbiPath("missing exact returned report stack");buffer.clear();
        for(U n=0;n<count;++n){const auto& cells=phases.at(p.ordinal).cells;if(!cells.contains(at+n))throw fc::UnsupportedCandidateNativeAbiPath("missing returned report byte");buffer.push_back(cells.at(at+n));}return buffer;
    }
    U exception_chain_head_at_entry()override{++fs_queries;throw fc::UnsupportedCandidateNativeAbiPath("unused report FS input");}
    U exception_chain_head_after_call(fc::CandidateNativeCallPhase)override{++fs_queries;throw fc::UnsupportedCandidateNativeAbiPath("unused returned report FS input");}
};
struct FpInputs final:fc::CandidateNativeFpInputs {
    std::map<W,std::array<std::optional<B>,25>> phases;std::vector<std::array<W,4>> queries;U entry_queries{};
    std::span<const std::uint8_t> bytes_at_entry(K,U,U)override{++entry_queries;throw fc::UnsupportedCandidateNativeAbiPath("unavailable report entry field");}
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase p,K key,U offset,U count)override{
        queries.push_back({p.ordinal,index(key),offset,count});if(!phases.contains(p.ordinal)||!phases.at(p.ordinal)[index(key)])throw fc::UnsupportedCandidateNativeAbiPath("missing returned report FP field");
        const auto& b=*phases.at(p.ordinal)[index(key)];if(offset+count>b.size)throw fc::UnsupportedCandidateNativeAbiPath("short returned report FP field");return {b.bytes.data()+offset,count};
    }
};
struct Origins final:fc::RuntimePowerReportNativeOrigins {
    mutable std::vector<U> queries;std::optional<U> missing;bool mapped=true;
    fc::CandidateNativeFpInstructionOrigin value(U site)const{
        fc::CandidateNativeFpInstructionOrigin o{};if(!mapped)return o;
        o.evidence_instruction=0xBAD01000;o.memory_token=0xBAD02000;
        o.virtual_instruction=site==0x42050930?0x76003000u:0x77005300u;
        o.code_selector=std::uint16_t{0x33};o.data_selector=std::uint16_t(site==0x42050930?0x53:0x63);
        o.x87_opcode=std::uint16_t(site==0x42050930?0x55D:0x545);return o;
    }
    fc::CandidateNativeFpInstructionOrigin origin_for_x87_instruction(U site)const override{
        queries.push_back(site);if(missing==site)throw fc::UnsupportedCandidateNativeAbiPath("missing reached report origin");return value(site);
    }
};
struct Numeric final:fc::CandidateNativeFpInstructionBackend {
    NativeFmodX87Fixture actual;std::vector<I> requests;U pc01_transports{};std::function<void(const I&,const View&)> observe;
    E prepare_instruction(const I& i,const View& before)override{
        requests.push_back(i);if(observe)observe(i,before);
        // PC01 is tested only as source-owned control-word transport. This
        // constructed effect never loads that reserved precision into hardware.
        if(i.opcode==O::Fldcw&&(number(i.captured_operand)&0x300)==0x100){
            ++pc01_transports;E e{};e.completion=fc::CandidateNativeFpCompletion::Advanced;
            e.writes[e.write_count++]={cw,0,i.captured_operand};
            e.writes[e.write_count++]={sw,0,before.read_field(sw,0,2)};
            e.pending_x87_causes_after=std::uint16_t{0};return e;
        }
        return actual.prepare_instruction(i,before);
    }
};
struct Case;
struct Reporter final:fc::RuntimePowerReportNativeEffects {
    Case& c;explicit Reporter(Case& value):c(value){}
    void report_42051423(const Entry&,const View&)override;
};
struct Case {
    Memory memory;AbiInputs abi;FpInputs inputs;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;
    fc::CandidateNativeConditionState flags;Numeric numeric;Origins origins;Reporter reporter;
    U q,bp,record,top;bool binary,sparse;U reports{};fc::CandidateNativeCallBoundary call{},report_call{};
    std::function<void(U)> on_row;
    std::function<void(const Entry&,const View&,Phase&,std::array<std::optional<B>,25>&)> on_report;
    static constexpr W initial_result=0x4004000000000000ull,first_arg=0x4023000000000000ull,second_arg=0xC002000000000000ull;
    Case(bool two=true,U residue=0,U stack_top=0,bool partial=false):cpu(memory,{0xE0000,0x130000,"authored report frames including relocation"},abi,910),fp(inputs,910),flags(910),reporter(*this),q(0x100000+residue),bp(q-8),record(bp-0x20),top(stack_top),binary(two),sparse(partial){
        if(!sparse)for(U n=0;n<8;++n)cpu.define_register(R(n),0xABC00000+n);
        cpu.define_register(R::Esp,q);cpu.define_register(R::Ebp,0x11112222);cpu.define_register(R::Eax,8);
        cpu.define_register(R::Ecx,0x42166980);cpu.define_register(R::Edx,binary?0x1Du:0x12u);
        for(U at=q-100;at<q+40;++at)memory.cells[at]=0xA5;
        memory.put(q,0xA55A027F);memory.put(q+4,0x88776655);memory.put(q+8,first_arg,8);memory.put(q+16,second_arg,8);
        for(auto key:keys()){B b{};b.size=std::uint8_t(width(key));std::fill_n(b.bytes.begin(),b.size,std::uint8_t(0xA0+U(key.field)));fp.write_field(key,0,span(b));}
        set(cw,0x37F,2);set(sw,top<<11,2);set(tw,0xFFFFu&~(3u<<(top*2)),2);set({F::Mxcsr,0},0x1F80,4);
        const B value=raw80(initial_result);fp.write_field({F::X87PhysicalRegister,std::uint8_t(top)},0,span(value));flags.apply({All,0x895,0});
        call=cpu.begin_call(binary?0x420461FDu:0x42050A97u,5);memory.events.clear();
    }
    void set(K key,W value,U count){const B b=bits(value,count);fp.write_field(key,0,span(b));}
    std::array<B,25> snapshot(){std::array<B,25> values{};for(U n=0;n<values.size();++n)values[n]=fp.read_field(keys()[n],0,width(keys()[n]));return values;}
    void unchanged(const std::array<B,25>& old){const auto now=snapshot();for(U n=0;n<old.size();++n)check(same(old[n],now[n]),"failed source prefix retains every prior FP field");}
    B st0(){const U t=U(number(fp.read_field(sw,0,2)))>>11&7;return fp.read_field({F::X87PhysicalRegister,std::uint8_t(t)},0,10);}
    void run(bool traced=true);
    void normal(U expected_q=0){check(cpu.reg(R::Esp).read()==(expected_q?expected_q:q),"wrapper plainRET consumes only its current physical return word");
        check(cpu.reg(R::Ebp).read()==0x11112222,"wrapper LEAVE restores the actual saved EBP cell");
        check(!abi.fs_queries&&!inputs.entry_queries,"wrapper uses no FS or invented entry FP fallback");}
};
void Reporter::report_42051423(const Entry& e,const View& before){
    ++c.reports;c.report_call=e.native().call;
    const U t=e.native().call.entry_esp;
    auto read=[&](U at){const auto value=e.stack_bytes(at,4);U n=0;for(U k=0;k<4;++k)n|=U(value[k])<<(k*8);return n;};
    check(e.native().call.instruction==0x4205094B&&e.native().call.return_eip==0x42050950&&read(t)==0x42050950,"reporter receives its actual5-byte CALL identity and return cell");
    check(read(t+4)==(c.binary?0x1Du:0x12u)&&read(t+8)==c.record&&read(t+12)==c.q,"reporter receives three actual selector/record/savedCW-pointer formals");
    check(e.reg(R::Eax).read()==c.q&&e.reg(R::Ecx).read()==c.record,"entry GP snapshot retains the actual pointer registers after record construction");
    check(c.memory.peek(c.record)==8&&c.memory.peek(c.record+4)==0x42166980&&c.memory.peek(c.record+8,8)==Case::first_arg,
        "physical packed record captures incoming EAX/ECX and the first argument double");
    if(c.binary)check(c.memory.peek(c.record+16,8)==Case::second_arg,"binary wrapper captures second argument double");
    else check(c.memory.peek(c.record+16,8)==0xA5A5A5A5A5A5A5A5ull,"unary wrapper leaves the second-value record bytes untouched");
    check(c.memory.peek(c.record+24,8)==Case::initial_result,"record result is the actual committed FSTP64 store");
    check((number(before.read_field(sw,0,2))>>11&7)==((c.top+1)&7),"immutable reporter-entry FP state observes the completed FSTP pop");
    std::vector<std::array<U,3>> expected{{c.binary?0x42050910u:0x42050927u,c.bp,4},
        {c.binary?0x42050916u:0x4205092Du,c.record,4}};
    if(c.binary){expected.push_back({0x4205091C,c.record+16,4});expected.push_back({0x42050922,c.record+20,4});}
    for(const auto& item:std::array<std::array<U,3>,8>{{{0x42050930,c.record+24,8},{0x42050933,c.record+4,4},
        {0x4205093C,c.record+8,4},{0x4205093F,c.record+12,4},{0x42050948,c.record-4,4},
        {0x42050949,c.record-8,4},{0x4205094A,c.record-12,4},{0x4205094B,c.record-16,4}}})expected.push_back(item);
    std::vector<Event> writes;for(const auto& event:c.memory.events)if(event.write)writes.push_back(event);
    check(writes.size()==expected.size(),"reporter begins after exactly the native packed-record and outgoing-word stores");
    for(U n=0;n<writes.size();++n)check(writes[n].address==expected[n][1]&&writes[n].count==expected[n][2]&&
        (!writes[n].site||writes[n].site==expected[n][0]),"record and outgoing stores retain exact pinned physical order and extents");
    if(c.origins.mapped)check(number(before.read_field({F::X87InstructionPointer,0},0,4))==0x76003000&&
        number(before.read_field({F::X87Opcode,0},0,2))==0x55D&&
        number(before.read_field({F::X87DataPointer,0},0,4))==c.bp-8&&
        number(before.read_field({F::X87DataSelector,0},0,2))==0x53,
        "reporter entry observes the genuine FSTP64 origin and current SS result token");
    Phase p{};p.gp[U(R::Esp)]=e.native().call.pre_call_esp;p.gp[U(R::Ebp)]=c.bp;
    if(!c.sparse)for(R r:{R::Eax,R::Ecx,R::Edx,R::Ebx,R::Esi,R::Edi})p.gp[U(r)]=0xDADA1000u+U(r);
    std::array<std::optional<B>,25> fields{};for(K key:{cw,sw,tw})fields[index(key)]=before.read_field(key,0,2);
    if(c.on_report)c.on_report(e,before,p,fields);
    p.cells=c.memory.cells;c.abi.phases.emplace(e.native().call.phase.ordinal,std::move(p));
    c.inputs.phases.emplace(e.native().call.phase.ordinal,std::move(fields));
}
}

#define FC_RUNTIME_POWER_REPORT_TRACE(va,cpu,fp,flags) (::power_report_test::trace(va),(void)(cpu),(void)(fp),(void)(flags))
#define report_runtime_power_42050910_ordinary power_report_binary_traced
#define report_runtime_power_42050927_ordinary power_report_unary_traced
#include "../src/runtime_power_report_helpers.cpp"
#undef report_runtime_power_42050927_ordinary
#undef report_runtime_power_42050910_ordinary
#undef FC_RUNTIME_POWER_REPORT_TRACE

namespace power_report_test {
void Case::run(bool traced){
    trace_action=[this](U pc){memory.site=pc;if(on_row)on_row(pc);};fc::RuntimePowerReportNativeComponents components{reporter,numeric,origins};
    try{if(traced){if(binary)fc::power_report_binary_traced(call,cpu,fp,flags,components);else fc::power_report_unary_traced(call,cpu,fp,flags,components);}
        else if(binary)fc::report_runtime_power_42050910_ordinary(call,cpu,fp,flags,components);else fc::report_runtime_power_42050927_ordinary(call,cpu,fp,flags,components);}
    catch(...){trace_action={};throw;}trace_action={};
}
void ordinary_records(){
    for(bool traced:{false,true})for(bool binary:{false,true})for(U residue=0;residue<16;++residue)for(U top=0;top<8;++top){
        Case c(binary,residue,top);c.run(traced);c.normal();
        check(c.reports==1&&same(c.st0(),raw80(Case::initial_result)),"ordinary wrapper returns the actual local result through one reporter phase");
        check(c.flags.read(All)==0x44&&number(c.fp.read_field(cw,0,2))==0x37F,"savedCW027F skip retains returned actual CW while CMP defines all six integer conditions");
        check(c.numeric.requests.size()==2&&c.numeric.actual.instructions==2&&c.numeric.actual.last_host_restored,"skip path uses exactly FSTP64 then FLD64 and restores host FP state");
        check(c.origins.queries==std::vector<U>{0x42050930,0x42050953},"only two reached computation sites query genuine origins");
        check(c.numeric.requests[0].origin.memory_token==c.bp-8&&c.numeric.requests[1].origin.memory_token==c.bp-8&&
            c.numeric.requests[0].captured_operand.size==0&&c.numeric.requests[1].captured_operand.size==8,"both transfers use exact current SS local and source-owned operand widths");
        for(R r:{R::Eax,R::Ecx,R::Edx,R::Ebx,R::Esi,R::Edi})check(c.cpu.reg(r).read()==0xDADA1000u+U(r),"wrapper retains actual reporter-returned GP values instead of old inputs or numeric bits");
        check(number(c.fp.read_field({F::X87InstructionPointer,0},0,4))==0x77005300&&number(c.fp.read_field({F::X87Opcode,0},0,2))==0x545&&
            number(c.fp.read_field({F::X87DataPointer,0},0,4))==c.bp-8&&number(c.fp.read_field({F::X87DataSelector,0},0,2))==0x63,
            "final x87 environment belongs to genuine current local reload mapping");
        check(c.memory.peek(c.q)==0xA55A027F&&c.memory.peek(c.q+4)==0x88776655,"plain wrapper return leaves savedCW dword and outer parent return untouched");
        check(std::all_of(c.inputs.queries.begin(),c.inputs.queries.end(),[](auto q){return q[1]<=2;}),"post-reporter numeric reload needs no unused raw/XMM/environment field fallback");
    }
}

void returned_frame_and_controls(){
    for(bool binary:{false,true})for(U control:{0x7Fu,0x17Fu,0x37Fu,0xB7Fu}){
        Case c(binary);c.memory.put(c.q,0xA55A0000u|control);c.on_report=[&](const Entry&,const View&,Phase&,auto& fields){fields[index(cw)]=bits(0xF7F,2);};
        c.numeric.observe=[&](const I& i,const View& before){if(i.opcode==O::Fld64)check(number(before.read_field(cw,0,2))==0xF7F,"result reload occurs before saved control restoration");};
        c.run();c.normal();check(number(c.fp.read_field(cw,0,2))==control,"non027F branch restores the actual current savedCW word");
        check(c.numeric.requests.size()==3&&c.numeric.requests.back().opcode==O::Fldcw&&c.numeric.requests.back().origin.memory_token==c.q&&c.numeric.requests.back().captured_operand.size==2,
            "conditional control restoration is a separate actual2-byte request with no computation origin");
        check(c.origins.queries.size()==2,"FLDCW never queries the computation origin provider");
        check(c.numeric.pc01_transports==(control==0x17F?1u:0u)&&c.numeric.actual.instructions==(control==0x17F?2u:3u),
            "PC01 uses constructed control transport after the two supported masked numerical transfers");
    }
    for(bool binary:{false,true}){
        Case c(binary);constexpr U delta=0x2000,esp_delta=0x3000;const W changed=0x401B000000000000ull;
        c.on_report=[&](const Entry& e,const View&,Phase& p,auto&){
            for(U at=c.bp-0x20;at<c.q+24;++at){const std::array<std::uint8_t,1> b{c.memory.cells.at(at)};e.native().storage.write_bytes(at+delta,b);}
            const auto result=bits(changed,8);e.native().storage.write_bytes(c.bp-8+delta,span(result));
            const auto control=bits(0xB7F,2);e.native().storage.write_bytes(c.q+delta,span(control));
            p.gp[U(R::Esp)]=e.native().call.pre_call_esp+esp_delta;p.gp[U(R::Ebp)]=c.bp+delta;
        };
        c.numeric.observe=[&](const I& i,const View&){if(i.opcode==O::Fld64)check(c.cpu.reg(R::Esp).read()==c.record+esp_delta,
            "ADD ESP,12 consumes returned ESP independently of the EBP used for current local reloads");};
        c.run();c.normal(c.q+delta);check(same(c.st0(),raw80(changed))&&number(c.fp.read_field(cw,0,2))==0xB7F,"returned current EBP redirects result and saved-control reloads independently of the old frame");
        check(c.numeric.requests[1].origin.memory_token==c.bp-8+delta&&c.numeric.requests[2].origin.memory_token==c.q+delta,"actual relocated SS addresses reach numeric requests");
        check(std::any_of(c.abi.stack_queries.begin(),c.abi.stack_queries.end(),[&](auto q){return q[1]==c.call.entry_esp+delta;}),"relocated LEAVE/RET consumes the new physical return cell");
    }
    { Case c;c.memory.put(c.q,0x37F);U reads=0;c.memory.before_read=[&](U at,U count){if(c.memory.site==0x4205095E&&at==c.q&&count==2){++reads;c.memory.put(c.q,0xB7F,2);}};
      c.run();c.normal();check(reads==1&&number(c.fp.read_field(cw,0,2))==0xB7F,"FLDCW rereads current savedCW after the earlier CMP instead of caching that comparison word"); }
    { Case c(true,0,0,true);c.run();c.normal();check(same(c.st0(),raw80(Case::initial_result)),"absent unused reporter-returned GP words do not block normal FP result/frame continuation");
      for(R r:{R::Eax,R::Ecx,R::Edx,R::Ebx,R::Esi,R::Edi})rejected([&]{(void)c.cpu.reg(r).read();},"unconsumed returned GP remains unavailable rather than retaining entry data"); }
}

void store_prefixes(){
    struct Store{U site,offset,width;W value;};
    // Distinct physical writes, including all pushes/CALL cells. Each fixture
    // fails after the exact literal number of bytes rather than rolling back.
    constexpr Store stores[]{{0x42050916,0,4,8},{0x4205091C,16,4,0},
        {0x42050922,20,4,0xC0020000},{0x42050930,24,8,Case::initial_result},
        {0x42050933,4,4,0x42166980},{0x4205093C,8,4,0},
        {0x4205093F,12,4,0x40230000}};
    for(const auto& store:stores)for(U prefix=0;prefix<store.width;++prefix){
        Case c;c.memory.fail_site=store.site;c.memory.prefix=prefix;
        std::array<B,25> before_store{};bool captured=false;
        c.on_row=[&](U pc){if(pc==store.site){before_store=c.snapshot();captured=true;}};
        rejected([&]{c.run();},"each record store keeps its exact partial-byte prefix and rejects before later work");
        check(captured&&c.reports==0,"failed record store never enters an opaque reporter");
        const B expected=bits(store.value,store.width);for(U n=0;n<store.width;++n)check(c.memory.cells.at(c.record+store.offset+n)==(n<prefix?expected.bytes[n]:0xA5),"record failure preserves exact completed bytes and untouched old suffix");
        c.unchanged(before_store);
        check(c.cpu.reg(R::Esp).read()==c.record,"failed record write retains the current allocated32-byte frame");
        if(store.site==0x42050930)check(c.numeric.requests.size()==1&&number(c.fp.read_field(sw,0,2))==0,"failed FSTP64 byte store does not commit its prepared pop/status/environment");
        check(c.flags.read(All)==0x05,"ADD ESP,FFFFFFE0 uses actual addition carry/parity flags through an early record failure");
    }
    for(U prefix=0;prefix<4;++prefix){
        Case c(false);c.memory.fail_site=0x4205092D;c.memory.prefix=prefix;const auto old=c.snapshot();
        rejected([&]{c.run();},"unary type-field store retains its independent exact byte prefix");
        for(U n=0;n<4;++n)check(c.memory.cells.at(c.record+n)==(n<prefix?bits(8).bytes[n]:0xA5),"unary type store keeps old suffix bytes");
        check(c.flags.read(All)==0x05&&c.cpu.reg(R::Esp).read()==c.record&&c.numeric.requests.empty()&&c.reports==0,
            "unary negative immediate ADD defines addition flags before any numerical request");c.unchanged(old);
        check(c.memory.peek(c.record+16,8)==0xA5A5A5A5A5A5A5A5ull,"failed unary record still never writes argument2 bytes");
    }
    for(bool binary:{false,true})for(U prefix=0;prefix<4;++prefix){
        Case c(binary);c.memory.fail_site=binary?0x42050910u:0x42050927u;c.memory.prefix=prefix;const auto old=c.snapshot();
        rejected([&]{c.run();},"both prologue PUSH EBP stores retain exact partial-byte prefixes");
        for(U n=0;n<4;++n)check(c.memory.cells.at(c.bp+n)==(n<prefix?bits(0x11112222).bytes[n]:0xA5),"saved EBP failure retains exact completed bytes");
        check(c.cpu.reg(R::Esp).read()==c.call.entry_esp&&c.cpu.reg(R::Ebp).read()==0x11112222&&c.flags.read(All)==0x895,
            "failed prologue write does not publish ESP/EBP or arithmetic flags");c.unchanged(old);
    }
    for(bool binary:{false,true})for(U push_site:{0x42050948u,0x42050949u,0x4205094Au,0x4205094Bu})for(U prefix=0;prefix<4;++prefix){
        Case c(binary);c.memory.fail_site=push_site;c.memory.prefix=prefix;
        rejected([&]{c.run();},"partial outgoing formal or CALL store retains bytes before reporter dispatch");
        check(c.reports==0,"failed outgoing physical store never executes the reporter");
        const U slots=push_site==0x42050948?1u:push_site==0x42050949?2u:push_site==0x4205094A?3u:4u;
        const U token=c.record-slots*4;const U value=slots==1?c.q:slots==2?c.record:slots==3?(binary?0x1Du:0x12u):0x42050950u;
        for(U n=0;n<4;++n)check(c.memory.cells.at(token+n)==(n<prefix?bits(value).bytes[n]:0xA5),"failed formal/CALL preserves its exact word prefix");
        check(c.cpu.reg(R::Esp).read()==c.record-(slots-1)*4,"failed PUSH/CALL write does not publish the decremented ESP");
    }
}

void origins_pending_and_poison(){
    for(U site:{0x42050930u,0x42050953u}){
        Case c;c.origins.missing=site;rejected([&]{c.run();},"missing reached origin has no other-site or evidence-PC fallback");
        check(c.reports==(site==0x42050930?0u:1u)&&c.numeric.requests.size()==(site==0x42050930?0u:1u),"origin failure retains exact pre/post-reporter prefix");
        check(c.cpu.reg(R::Esp).read()==c.record,"origin failure does not synthesize remaining LEAVE/RET");
    }
    { Case c;c.origins.mapped=false;c.run();c.normal();for(F f:{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector,F::X87DataSelector})
        rejected([&]{(void)c.fp.read_field({f,0},0,f==F::X87InstructionPointer?4u:2u);},"unmapped execution metadata remains unbound after actual result reload");
      check(number(c.fp.read_field({F::X87DataPointer,0},0,4))==c.bp-8,"actual local data token remains known independently"); }
    { Case c;c.set(cw,0x37E,2);c.set(sw,0x8081,2);const auto old=c.snapshot();
      rejected([&]{c.run();},"prior pending exception delivers at initial FSTP before any result store or reporter");
      c.unchanged(old);check(c.reports==0&&c.numeric.actual.instructions==0&&c.cpu.reg(R::Esp).read()==c.record,"initial pending delivery retains allocated record prefix without numeric hardware or RET");
      check(c.memory.peek(c.record+16,8)==Case::second_arg&&c.memory.peek(c.record+24,8)==0xA5A5A5A5A5A5A5A5ull,"pending first FSTP keeps already copied arg2 and untouched result bytes"); }
    { Case c;c.on_report=[](const Entry&,const View&,Phase&,auto& fields){fields[index(cw)]=bits(0x37E,2);fields[index(sw)]=bits(0x8881,2);};
      rejected([&]{c.run();},"returned pending FP state delivers at actual local FLD before CMP/control restore/RET");
      check(c.reports==1&&c.numeric.requests.size()==2&&c.numeric.actual.instructions==1&&c.cpu.reg(R::Esp).read()==c.record,"late pending preserves reporter and ADDESP cleanup but no second native instruction or RET");
      check(c.memory.peek(c.record+24,8)==Case::initial_result,"late pending keeps committed reporter record bytes"); }
    { Case c;c.memory.put(c.q,0x37F);B old_result{};
      c.on_row=[&](U pc){if(pc==0x4205095E){old_result=c.st0();c.set(cw,0x37E,2);c.set(sw,0x8081,2);}};
      rejected([&]{c.run();},"pending at conditional FLDCW delivers after result reload and CMP but before LEAVE/RET");
      check(c.reports==1&&c.numeric.requests.size()==3&&c.numeric.requests.back().opcode==O::Fldcw&&c.numeric.actual.instructions==2,
          "pending control restoration never executes an unmasked hardware instruction");
      check(c.cpu.reg(R::Esp).read()==c.record&&same(c.st0(),old_result)&&number(c.fp.read_field(cw,0,2))==0x37E&&
          number(c.fp.read_field(sw,0,2))==0x8081&&c.flags.read(All)==4,
          "conditional pending preserves the committed result, current control/status, CMP flags and physical frame prefix"); }
    { Case c;c.on_report=[&](const Entry& e,const View&,Phase&,auto&){const B marker=bits(0x76543210);e.native().storage.write_bytes(c.q+0x100,span(marker));throw fc::UnsupportedCandidateNativeAbiPath("authored reporter throw");};
      rejected([&]{c.run();},"reporter failure propagates without a guessed native unwind");
      check(c.memory.peek(c.q+0x100)==0x76543210&&c.memory.peek(c.report_call.entry_esp)==0x42050950,"reporter throw retains completed memory and actual CALL prefix");
      rejected([&]{(void)c.cpu.reg(R::Esp).read();},"reporter throw poisons CPU");rejected([&]{(void)c.fp.read_field(sw,0,2);},"reporter throw poisons FP");rejected([&]{(void)c.flags.read(0);},"reporter throw poisons conditions"); }
    for(R missing:{R::Esp,R::Ebp}){Case c;c.on_report=[&](const Entry&,const View&,Phase& p,auto&){p.gp[U(missing)].reset();};
        rejected([&]{c.run();},"missing actual returned ESP/EBP cannot fall back to original frame");check(c.reports==1&&c.numeric.requests.size()==1,"missing current frame stops before local reload");}
}

void read_and_return_failures(){
    for(U site:{0x42050919u,0x4205091Fu,0x42050936u,0x42050939u,0x42050953u,0x42050956u,0x4205095Eu}){
        Case c;c.memory.put(c.q,0x37F);c.memory.short_site=site;
        rejected([&]{c.run();},"truncated reached argument/result/control input fails at its exact capture");
        check(c.reports==(site>=0x42050953?1u:0u),"short read preserves exact reporter boundary prefix");
        check(c.numeric.requests.size()==(site<0x42050930?0u:site<0x42050953?1u:site==0x42050953?1u:2u),"short capture cannot fabricate the current numeric instruction");
    }
    for(bool binary:{false,true})for(bool corrupt:{false,true}){
        Case c(binary);c.on_row=[&](U pc){if(pc==0x42050962){if(corrupt){const B value=bits(0xDEADBEEF);c.cpu.write_stack_bytes(c.call.entry_esp,span(value));}else c.memory.short_site=pc;}};
        rejected([&]{c.run();},"closed wrapper validates actual current return word after LEAVE");
        check(c.cpu.reg(R::Esp).read()==c.call.entry_esp&&c.cpu.reg(R::Ebp).read()==0x11112222,"bad RET retains completed LEAVE but no physical return");
        check(c.reports==1&&same(c.st0(),raw80(Case::initial_result)),"bad RET keeps prior committed result and reporter phase");
    }
    for(U missing:{0xFFFF0u,0x100000u,0xFFFF8u,0xFFFFCu}){Case c;c.abi.missing_stack=missing;
      rejected([&]{c.run();},"missing exact returned result bytes do not fall back to entry backing");
      check(c.reports==1&&c.numeric.requests.size()==(missing==c.bp-8?1u:2u),"unavailable phase local/CW/savedEBP/RET stops at its exact committed numeric prefix"); }
}

void coverage_check(){
    const std::set<U> expected{0x42050910,0x42050911,0x42050913,0x42050916,0x42050919,0x4205091C,0x4205091F,0x42050922,0x42050925,
        0x42050927,0x42050928,0x4205092A,0x4205092D,0x42050930,0x42050933,0x42050936,0x42050939,0x4205093C,0x4205093F,
        0x42050942,0x42050945,0x42050948,0x42050949,0x4205094A,0x4205094B,0x42050950,0x42050953,0x42050956,0x4205095C,0x4205095E,0x42050961,0x42050962};
    check(coverage==expected,"compiled wrapper trace equals32 distinct pinned rows and no synthetic SSE tail");
}
}
int main(){using namespace power_report_test;try{
    stage="ordinary records";ordinary_records();stage="returned frame/control";returned_frame_and_controls();stage="store prefixes";store_prefixes();
    stage="origins/pending/poison";origins_pending_and_poison();stage="read/return failures";read_and_return_failures();stage="coverage";coverage_check();
    std::cout<<"power report helpers: "<<checks<<" checks passed; all32 shared source rows; reporter effects authored\n";return 0;
}catch(const std::exception& e){std::cerr<<"power report helpers after "<<checks<<" ("<<stage<<"): "<<e.what()<<'\n';return 1;}}
