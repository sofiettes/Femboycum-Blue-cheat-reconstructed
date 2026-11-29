#include "fc/runtime_power_fp_helpers.hpp"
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

namespace power_helpers_test {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using F=fc::CandidateNativeFpField;using K=fc::CandidateNativeFpFieldKey;
using B=fc::CandidateNativeFpBytes;using I=fc::CandidateNativeFpInstruction;
using E=fc::CandidateNativeFpInstructionEffects;using O=fc::CandidateNativeFpOpcode;
using View=fc::CandidateNativeFpReadView;
constexpr K cw{F::X87ControlWord,0},sw{F::X87StatusWord,0},tw{F::X87TagWord,0};
constexpr U all_flags=0x8D5,logical_flags=0x8C5;
std::size_t checks{};const char* stage="start";std::set<U> rows;
std::function<void(U,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&)> active_trace;
void trace(U pc,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags){
    rows.insert(pc);if(active_trace)active_trace(pc,cpu,fp,flags);
}
void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool caught=false;try{fn();}catch(const fc::UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,why);}
B integer(W value,U count){B b{};b.size=std::uint8_t(count);for(U n=0;n<count;++n)b.bytes[n]=std::uint8_t(value>>(n*8));return b;}
std::span<const std::uint8_t> span(const B& b){return {b.bytes.data(),b.size};}
W number(const B& b){W value=0;for(U n=0;n<b.size&&n<8;++n)value|=W(b.bytes[n])<<(n*8);return value;}
bool equal(const B& a,const B& b){return a.size==b.size&&std::equal(a.bytes.begin(),a.bytes.begin()+a.size,b.bytes.begin());}
B raw80(W value){
    const U exponent=U((value>>52)&0x7FF);W fraction=value&0xFFFFFFFFFFFFFull;U biased=0;
    if(exponent==0x7FF){biased=0x7FFF;fraction=0x8000000000000000ull|(fraction<<11);}
    else if(exponent){biased=exponent+15360;fraction=0x8000000000000000ull|(fraction<<11);}
    else if(fraction){const U width=U(std::bit_width(fraction));biased=15308+width;fraction<<=64-width;}
    B b=integer(fraction,8);b.size=10;biased|=U((value>>48)&0x8000);b.bytes[8]=std::uint8_t(biased);b.bytes[9]=std::uint8_t(biased>>8);return b;
}
struct Event{U site,address,count;bool write;std::vector<std::uint8_t> value;};
struct Memory final:fc::CandidateStorageEffects {
    std::map<U,std::uint8_t> cells;std::vector<std::uint8_t> buffer;std::vector<Event> events;U site{};
    std::optional<U> failed_site,short_site;U prefix{};
    std::function<void(U,U)> before_read;
    std::span<std::uint8_t> bind_bytes(U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no mutable fixture binding");}
    std::span<const std::uint8_t> read_bytes(U at,U count)override{
        if(before_read)before_read(at,count);buffer.clear();
        for(U n=0;n<count;++n){if(!cells.contains(at+n))throw fc::UnsupportedCandidateNativeAbiPath("unavailable helper input");buffer.push_back(cells.at(at+n));}
        events.push_back({site,at,count,false,buffer});return {buffer.data(),short_site==site&&count?count-1:count};
    }
    void write_bytes(U at,std::span<const std::uint8_t> value)override{
        events.push_back({site,at,U(value.size()),true,{value.begin(),value.end()}});
        for(U n=0;n<value.size();++n){if(failed_site==site&&n==prefix)throw fc::UnsupportedCandidateNativeAbiPath("authored partial helper store");cells[at+n]=value[n];}
    }
    void put(U at,W value,U count=4){const B b=integer(value,count);for(U n=0;n<count;++n)cells[at+n]=b.bytes[n];}
    W peek(U at,U count=4)const{W value=0;for(U n=0;n<count;++n)value|=W(cells.at(at+n))<<(n*8);return value;}
    B capture(U at,U count)const{B b{};b.size=std::uint8_t(count);for(U n=0;n<count;++n)b.bytes[n]=cells.at(at+n);return b;}
    U allocate_41da7b7c(U)override{throw fc::UnsupportedCandidateNativeAbiPath("no helper allocator");}
    void copy_4200c9a0(U,U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no helper copy");}
    void dispose_41da7be5(U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no helper free");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no helper aligned free");}
};
struct AbiInputs final:fc::CandidateNativeAbiInputs {
    U queries{};
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase,U,U)override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("no opaque helper phase");}
    U register_after_call(fc::CandidateNativeCallPhase,R)override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("no opaque helper GP");}
    U exception_chain_head_at_entry()override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("no helper FS query");}
    U exception_chain_head_after_call(fc::CandidateNativeCallPhase)override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("no helper returned FS query");}
};
struct FpInputs final:fc::CandidateNativeFpInputs {
    U queries{};
    std::span<const std::uint8_t> bytes_at_entry(K,U,U)override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("unavailable unused helper FP input");}
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase,K,U,U)override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("no opaque helper FP phase");}
};
struct Origins final:fc::RuntimePowerInputNativeOrigins {
    mutable std::vector<U> queries;bool mapped=true;std::optional<U> missing;
    fc::CandidateNativeFpInstructionOrigin value(U site)const{
        fc::CandidateNativeFpInstructionOrigin o{};if(!mapped)return o;
        o.evidence_instruction=0xBAD00000;o.memory_token=0xBAD00004;
        o.virtual_instruction=site==0x420509C4?0x76001000u:0x77002000u;
        o.code_selector=std::uint16_t{0x33};o.data_selector=std::uint16_t(site==0x420509C4?0x2B:0x53);
        o.x87_opcode=std::uint16_t(site==0x420509C4?0x502:0x32C);return o;
    }
    fc::CandidateNativeFpInstructionOrigin origin_for_x87_instruction(U site)const override{
        queries.push_back(site);if(missing==site)throw fc::UnsupportedCandidateNativeAbiPath("missing reached power helper origin");return value(site);
    }
};
struct Numeric final:fc::CandidateNativeFpInstructionBackend {
    NativeFmodX87Fixture actual;std::vector<I> requests;U pc01_transports{};
    std::function<void(const I&,const View&)> observe;
    E prepare_instruction(const I& i,const View& before)override{
        requests.push_back(i);if(observe)observe(i,before);
        // Reserved PC01 is transported by source, not admitted as numerical
        // arithmetic or loaded into host state. Its effect is constructed.
        if(i.opcode==O::Fldcw&&(number(i.captured_operand)&0x300)==0x100){
            ++pc01_transports;E e{};e.completion=fc::CandidateNativeFpCompletion::Advanced;
            e.writes[e.write_count++]={cw,0,i.captured_operand};e.writes[e.write_count++]={sw,0,before.read_field(sw,0,2)};
            e.pending_x87_causes_after=std::uint16_t{0};return e;
        }
        return actual.prepare_instruction(i,before);
    }
};
const std::array<K,25>& keys(){static const std::array<K,25> value=[] {
    std::array<K,25> all{};U n=0;all[n++]=cw;all[n++]=sw;all[n++]=tw;
    for(U k=0;k<8;++k)all[n++]={F::X87PhysicalRegister,std::uint8_t(k)};
    for(U k=0;k<8;++k)all[n++]={F::XmmRegister,std::uint8_t(k)};
    all[n++]={F::Mxcsr,0};for(F f:{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector,F::X87DataPointer,F::X87DataSelector})all[n++]={f,0};return all;
}();return value;}
U width(K key){return key.field==F::X87PhysicalRegister?10u:key.field==F::XmmRegister?16u:
    key.field==F::Mxcsr||key.field==F::X87InstructionPointer||key.field==F::X87DataPointer?4u:2u;}
struct Case {
    Memory memory;AbiInputs abi;FpInputs inputs;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;
    fc::CandidateNativeConditionState flags;Numeric numeric;Origins origins;U q,pointer=0x300000;
    fc::CandidateNativeCallBoundary call{};std::function<void(U)> on_row;
    explicit Case(U residue=0,bool sparse=false):cpu(memory,{0xE0000,0x120000,"authored complete helper stack"},abi,985),fp(inputs,985),flags(985),q(0x100000+residue){
        if(!sparse)for(U n=0;n<8;++n)cpu.define_register(R(n),0xABC00000+n);
        cpu.define_register(R::Esp,q);cpu.define_register(R::Edx,pointer);
        for(U at=q-40;at<q+24;++at)memory.cells[at]=0xA5;
        for(auto key:keys()){B b{};b.size=std::uint8_t(width(key));std::fill_n(b.bytes.begin(),b.size,std::uint8_t(0xA0+U(key.field)));fp.write_field(key,0,span(b));}
        set(cw,0x37F,2);set(sw,0,2);set(tw,0xFFFF,2);set({F::Mxcsr,0},0x1F80,4);flags.apply({all_flags,0x895,0});
        memory.put(pointer,0x3FF0000000000000ull,8);
    }
    void set(K key,W value,U count){const B b=integer(value,count);fp.write_field(key,0,span(b));}
    void enter(U instruction){call=cpu.begin_call(instruction,5);memory.events.clear();}
    void control(U value,bool traced=true){memory.put(q,value);enter(0x4204617C);run_control(traced);}
    void loader(W value,bool traced=true){memory.put(pointer,value,8);enter(0x42046168);run_loader(traced);}
    void run_control(bool traced);void run_loader(bool traced);
    void trace_begin(){active_trace=[this](U pc,auto&,auto&,auto&){memory.site=pc;if(on_row)on_row(pc);};}
    U top(){return (U(number(fp.read_field(sw,0,2)))>>11)&7;}
    B st0(){return fp.read_field({F::X87PhysicalRegister,std::uint8_t(top())},0,10);}
    std::array<B,25> snapshot(){std::array<B,25> all{};for(U n=0;n<all.size();++n)all[n]=fp.read_field(keys()[n],0,width(keys()[n]));return all;}
    void unchanged_fp(const std::array<B,25>& old){const auto now=snapshot();for(U n=0;n<old.size();++n)check(equal(old[n],now[n]),"failed integer/capture prefix retains every prior FP field");}
    void normal(){check(cpu.reg(R::Esp).read()==q,"plain helper RET consumes exactly its actual four-byte return word");
        check(memory.peek(call.entry_esp)==call.return_eip,"actual helper return cell remains parent-owned memory");
        check(!abi.queries&&!inputs.queries,"helpers acquire no opaque ABI/FS/FP fallback inputs");}
};
}

// A test-only compiled copy observes the same source rows. Ordinary entries
// remain linked from the production archive; no diagnostic public API is added.
#define FC_RUNTIME_POWER_FP_HELPER_TRACE(va,cpu,fp,conditions) (::power_helpers_test::trace(va,cpu,fp,conditions))
#define set_runtime_power_control_42050985_ordinary power_control_traced
#define load_runtime_power_input_420509b5_ordinary power_input_traced
#include "../src/runtime_power_fp_helpers.cpp"
#undef load_runtime_power_input_420509b5_ordinary
#undef set_runtime_power_control_42050985_ordinary
#undef FC_RUNTIME_POWER_FP_HELPER_TRACE

namespace power_helpers_test {
void Case::run_control(bool traced){trace_begin();try{if(traced)fc::power_control_traced(call,cpu,fp,flags,numeric);
    else fc::set_runtime_power_control_42050985_ordinary(call,cpu,fp,flags,numeric);}catch(...){active_trace={};throw;}active_trace={};}
void Case::run_loader(bool traced){trace_begin();fc::RuntimePowerInputNativeComponents components{numeric,origins};
    try{if(traced)fc::power_input_traced(call,cpu,fp,flags,components);else fc::load_runtime_power_input_420509b5_ordinary(call,cpu,fp,flags,components);}catch(...){active_trace={};throw;}active_trace={};}
void logical_result(Case& c,U wanted){check(c.flags.read(logical_flags)==wanted,"returned logical flags match the pinned integer instruction");
    rejected([&]{(void)c.flags.read(0x10);},"logical AF remains undefined rather than retaining old AF");}
void preserved(Case& c,const std::vector<R>& registers){for(R r:registers)check(c.cpu.reg(r).read()==0xABC00000+U(r),"unwritten GP register remains its actual incoming value");}

void control_cases(){
    for(bool traced:{false,true})for(U residue=0;residue<16;++residue)for(U pc=0;pc<4;++pc){
        Case c(residue);const U saved=0xDA7CFC7Fu|(pc<<8);const U wanted=0x7F|(saved&0x300);c.control(saved,traced);c.normal();
        check(c.memory.peek(c.q)==((saved&0xFFFFu)|(W(wanted)<<16)),"saved CW low WORD survives while its high WORD becomes the temporary precision/mask image");
        check(c.cpu.reg(R::Edx).read()==wanted&&number(c.fp.read_field(cw,0,2))==wanted,"control helper returns EDX and exact PC00/01/10/11 transport");
        preserved(c,{R::Eax,R::Ecx,R::Ebx,R::Esi,R::Edi,R::Ebp});logical_result(c,0);
        check(c.numeric.requests.size()==1&&c.numeric.requests[0].opcode==O::Fldcw&&c.numeric.requests[0].captured_operand.size==2&&
            c.numeric.requests[0].origin.evidence_instruction==0x42050997&&c.numeric.requests[0].origin.memory_token==c.q+2,
            "control source captures only its actual SS temporary WORD for FLDCW");
        check(c.origins.queries.empty(),"control-only instruction never queries computation origins");
        check(c.numeric.pc01_transports==(pc==1?1u:0u),"reserved PC01 uses explicitly constructed control transport only");
        if(pc!=1)check(c.numeric.actual.last_host_restored,"masked control transfer restores host state");
    }
    { Case c(0,true);c.control(0xFFFF027F);c.normal();check(c.cpu.reg(R::Edx).read()==0x27F,"control helper never requires incoming EDX or other preserved GP");
      for(R r:{R::Eax,R::Ecx,R::Ebx,R::Esi,R::Edi,R::Ebp})rejected([&]{(void)c.cpu.reg(r).read();},"unconsumed preserved GP remains unavailable"); }
    for(U prefix=0;prefix<2;++prefix){Case c;c.memory.put(c.q,0xBEEF037F);c.enter(0x4204617C);const auto old=c.snapshot();
        c.memory.failed_site=0x42050992;c.memory.prefix=prefix;rejected([&]{c.run_control(true);},"partial control WORD store stops before FLDCW and RET");
        check(c.memory.peek(c.q,2)==0x37F,"partial high-WORD store preserves saved original CW");
        for(U n=0;n<2;++n)check(c.memory.cells.at(c.q+2+n)==(n<prefix?integer(0x37F,2).bytes[n]:integer(0xBEEF,2).bytes[n]),"control store keeps exact completed byte prefix and previous suffix");
        check(c.numeric.requests.empty()&&c.cpu.reg(R::Esp).read()==c.call.entry_esp,"failed control store never acquires numeric result or returns");c.unchanged_fp(old);logical_result(c,0);
    }
}

void loader_values(){
    constexpr std::array<W,13> values{0,0x8000000000000000ull,1,0x000FFFFFFFFFFFFFull,0x3FF0000000000000ull,
        0xBFF4000000000000ull,0x7FEFFFFFFFFFFFFFull,0x7FF0000000000000ull,0xFFF0000000000000ull,
        0x7FF8123489ABCDEFull,0xFFF8123489ABCDEFull,0x7FF0000000000001ull,0xFFF0000100000000ull};
    for(bool traced:{false,true})for(U residue=0;residue<16;++residue)for(W value:values){
        Case c(residue);const bool special=((value>>52)&0x7FF)==0x7FF;
        c.origins.missing=special?0x420509C4u:0x420509E9u;c.loader(value,traced);c.normal();
        const U high=U(value>>32),low=U(value);check(equal(c.st0(),raw80(value)),"finite and special binary64 inputs produce independent exact extended payload/sign literals");
        check(c.top()==7&&number(c.fp.read_field(tw,0,2))==(special?0xBFFFu:value<<1==0?0x7FFFu:0x3FFFu),"one actual load owns the new physical7 tag and TOP");
        check(c.cpu.reg(R::Eax).read()==(special?high:high&0x7FF00000u),"loader EAX follows finite exponent mask or final current high-word reload");
        check(c.cpu.reg(R::Edx).read()==c.pointer,"stable input EDX remains preserved");
        if(special){check(c.cpu.reg(R::Ecx).read()==(low<<11),"special loader returns captured low payload shifted left11");logical_result(c,0x44);}
        else{check(c.cpu.reg(R::Ecx).read()==0xABC00000+U(R::Ecx),"finite loader leaves ECX unchanged");check(c.flags.read(all_flags)==0x85,"finite CMP returns exact85 including defined AF=0");}
        preserved(c,{R::Ebx,R::Esi,R::Edi,R::Ebp});
        const U site=special?0x420509E9u:0x420509C4u,token=special?c.q-14:c.pointer;
        check(c.origins.queries==std::vector<U>{site},"only the actually reached load site queries genuine origin metadata");
        check(c.numeric.requests.size()==1&&c.numeric.requests[0].opcode==(special?O::Fld80:O::Fld64)&&c.numeric.requests[0].origin.memory_token==token,
            "source sends one actual-width load request with current memory token");
        const auto origin=c.origins.value(site);check(number(c.fp.read_field({F::X87InstructionPointer,0},0,4))==*origin.virtual_instruction&&
            number(c.fp.read_field({F::X87Opcode,0},0,2))==*origin.x87_opcode&&
            number(c.fp.read_field({F::X87DataSelector,0},0,2))==*origin.data_selector&&number(c.fp.read_field({F::X87DataPointer,0},0,4))==token,
            "DS finite operand and SS special scratch keep independent supplied origin selectors");
        check(c.numeric.actual.instructions==1&&c.numeric.actual.last_host_restored,"one-instruction load restores host FP state");
    }
    for(bool special:{false,true}){Case c(0,true);c.loader(special?0x7FF8123489ABCDEFull:0x3FF0000000000000ull);c.normal();
        for(R r:{R::Ebx,R::Esi,R::Edi,R::Ebp})rejected([&]{(void)c.cpu.reg(r).read();},"loader does not acquire unavailable nonvolatile GPs");
        if(!special)rejected([&]{(void)c.cpu.reg(R::Ecx).read();},"finite path preserves unavailable ECX without querying it");}
}

void scratch_prefixes(){
    constexpr std::array<U,3> sites{0x420509D2,0x420509E2,0x420509E6};
    constexpr std::array<U,3> offsets{6,4,0};constexpr std::array<U,3> values{0x7FFF1234,0xC091A44D,0x5E6F7800};
    for(U which=0;which<3;++which)for(U prefix=0;prefix<4;++prefix){
        Case c;c.memory.put(c.pointer,0x7FF8123489ABCDEFull,8);c.enter(0x42046168);const auto old=c.snapshot();
        const U scratch=c.call.entry_esp-10;c.memory.failed_site=sites[which];c.memory.prefix=prefix;
        rejected([&]{c.run_loader(true);},"each overlapping scratch store preserves a failed partial-byte prefix");
        std::array<std::uint8_t,10> expected{};expected.fill(0xA5);
        for(U n=0;n<which;++n){const B b=integer(values[n],4);for(U k=0;k<4;++k)expected[offsets[n]+k]=b.bytes[k];}
        const B partial=integer(values[which],4);for(U k=0;k<prefix;++k)expected[offsets[which]+k]=partial.bytes[k];
        for(U k=0;k<10;++k)check(c.memory.cells.at(scratch+k)==expected[k],"failed scratch write retains every overlapping completed byte and original suffix");
        check(c.cpu.reg(R::Esp).read()==scratch&&c.numeric.requests.empty()&&c.origins.queries.empty(),"scratch failure leaves SUB10 frame without FP instruction or fabricated return");
        check(c.cpu.reg(R::Eax).read()==(which?0xC091A44Du:0x7FFF1234u),"failed scratch store keeps exact EAX prefix");
        if(which){check(c.cpu.reg(R::Ecx).read()==0x5E6F7800,"later scratch failure retains shifted ECX");check(c.flags.read(all_flags&~0x810u)==5,"SHL prefix preserves CF/PF while AF/OF are undefined");
            rejected([&]{(void)c.flags.read(0x810);},"SHL count11 does not fabricate AF/OF");}
        else logical_result(c,0);c.unchanged_fp(old);
    }
}

void aliases_and_current_inputs(){
    { Case c;const U scratch=c.q-14;c.pointer=scratch+2;c.cpu.define_register(R::Edx,c.pointer);c.memory.put(c.pointer,0x7FF8123489ABCDEFull,8);
      c.enter(0x42046168);c.run_loader(true);c.normal();
      const B expected=[] {B b{};b.size=10;constexpr std::array<std::uint8_t,10> value{0x00,0x78,0x6F,0x5E,0x4D,0xA4,0x91,0xF8,0xFF,0x7F};std::copy(value.begin(),value.end(),b.bytes.begin());return b;}();
      check(equal(c.numeric.requests[0].captured_operand,expected),"aliased high-template write changes the later captured payload before overlapping stores");
      check(c.cpu.reg(R::Eax).read()==0x7FFFF891,"final high-word reload observes overlapping stores rather than cached entry bytes");
      check(std::count_if(c.memory.events.begin(),c.memory.events.end(),[&](const Event& e){return !e.write&&e.address==c.pointer+4&&e.count==4;})==4,
          "special source performs all four separately reached high-word reads"); }
    { Case c;c.on_row=[&](U pc){if(pc==0x420509F4){c.memory.put(0x300104,0xDEADBEEF);c.cpu.define_register(R::Edx,0x300100);}};
      c.loader(0x7FF8123489ABCDEFull);c.normal();check(c.cpu.reg(R::Edx).read()==0x300100&&c.cpu.reg(R::Eax).read()==0xDEADBEEF,
          "authored late trace mutation proves final EAX reads current EDX after the FP load");logical_result(c,0x44); }
    { Case c(0,true);const auto unavailable=c.cpu.reg(R::Eax);
      c.on_row=[&](U pc){if(pc==0x420509EF)c.cpu.reg(R::Eax)=unavailable;};
      c.loader(0x7FF8123489ABCDEFull);c.normal();
      check(c.cpu.reg(R::Eax).read()==0x7FF81234,"authored unavailable EAX at TEST EAX,0 is not consumed before the final source reload");
      logical_result(c,0x44);check(c.abi.queries==0,"constant-zero TEST never materializes an unavailable GP through an opaque query"); }
    for(bool special:{false,true}){Case c;c.origins.mapped=false;c.loader(special?0x7FF0000000000000ull:0x3FF0000000000000ull);c.normal();
        for(F f:{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector,F::X87DataSelector})
            rejected([&]{(void)c.fp.read_field({f,0},0,f==F::X87InstructionPointer?4u:2u);},"missing genuine mapping unbinds old metadata without evidence-address fallback");
        check(number(c.fp.read_field({F::X87DataPointer,0},0,4))==(special?c.q-14:c.pointer),"actual memory token stays known independently of missing code/selector mapping");}
}

void pending_and_failures(){
    for(bool special:{false,true}){Case c;c.set(cw,0x37E,2);c.set(sw,0x8081,2);const auto old=c.snapshot();
        rejected([&]{c.loader(special?0x7FF8123489ABCDEFull:0x3FF0000000000000ull);},"prior pending delivery stops loader before its native continuation");
        check(c.cpu.reg(R::Esp).read()==(special?c.q-14:c.q-4)&&c.numeric.actual.instructions==0,"pending loader has its integer/scratch prefix but no hardware load or RET");c.unchanged_fp(old);
        if(special){check(c.cpu.reg(R::Eax).read()==0xC091A44D&&c.cpu.reg(R::Ecx).read()==0x5E6F7800,"pending FLD80 keeps exact shifted payload registers");check(c.flags.read(all_flags&~0x810u)==5,"pending FLD80 precedes ADD/TEST final flags");}
        else check(c.flags.read(all_flags)==0x85,"pending FLD64 retains finite CMP classification flags");}
    { Case c;c.set(cw,0x37E,2);c.set(sw,0x8081,2);c.memory.put(c.q,0xA55A027F);c.enter(0x4204617C);const auto old=c.snapshot();
      rejected([&]{c.run_control(true);},"pending FLDCW delivery follows high-WORD store and suppresses RET");
      check(c.memory.peek(c.q)==0x027F027Fu&&c.cpu.reg(R::Edx).read()==0x27F&&c.cpu.reg(R::Esp).read()==c.q-4,"control pending prefix retains saved lowWORD and computed temp/EDX");
      check(c.numeric.actual.instructions==0,"pending control instruction never reaches hardware");c.unchanged_fp(old);logical_result(c,0);}
    constexpr std::array<U,7> short_sites{0x420509B5,0x420509C4,0x420509C7,0x420509D6,0x420509D9,0x420509E9,0x420509F4};
    for(U site:short_sites){Case c;c.memory.short_site=site;const bool finite=site==0x420509C4;c.memory.put(c.pointer,finite?0x3FF0000000000000ull:0x7FF8123489ABCDEFull,8);c.enter(0x42046168);
        rejected([&]{c.run_loader(true);},"truncated reached operand rejects at its exact integer or FP capture");
        check(c.numeric.requests.size()==(site==0x420509F4?1u:0u),"short read retains exactly the previously committed numeric prefix");
        check(c.cpu.reg(R::Esp).read()==(site==0x420509D6||site==0x420509D9||site==0x420509E9?c.q-14:c.q-4),"short read does not add guessed stack cleanup or return");}
    for(bool control:{false,true})for(bool corrupt:{false,true}){Case c;if(!control)c.memory.put(c.pointer,0x7FF8123489ABCDEFull,8);else c.memory.put(c.q,0x037F);
        c.enter(control?0x4204617C:0x42046168);c.on_row=[&](U pc){if(pc==(control?0x4205099Bu:0x420509F7u)){if(corrupt)c.memory.put(c.call.entry_esp,0xDEADBEEF);else c.memory.short_site=pc;}};
        rejected([&]{if(control)c.run_control(true);else c.run_loader(true);},"actual RET word corruption or truncation rejects after the completed helper body");
        check(c.cpu.reg(R::Esp).read()==c.call.entry_esp&&c.numeric.requests.size()==1,"bad RET retains final integer/FP work and leaves physical ESP before return");}
}

void control_reads_and_origins(){
    for(U site:{0x42050985u,0x42050997u}) {
        Case c;c.memory.put(c.q,0xBEEF027F);c.enter(0x4204617C);c.memory.short_site=site;const auto old=c.snapshot();
        rejected([&]{c.run_control(true);},"short control DWORD or actual temporary WORD rejects before FP issue");
        check(c.cpu.reg(R::Esp).read()==c.call.entry_esp&&c.numeric.requests.empty(),"short control input cannot fabricate FLDCW or RET");
        check(c.memory.peek(c.q)==(site==0x42050985?0xBEEF027Fu:0x027F027Fu),"short control read retains exactly the earlier high-WORD store prefix");
        c.unchanged_fp(old);
        if(site==0x42050997){check(c.cpu.reg(R::Edx).read()==0x27F,"short temporary load preserves the completed EDX mask computation");logical_result(c,0);}
        else check(c.flags.read(all_flags)==0x895,"short initial control DWORD leaves prior integer flags unchanged");
    }
    for(bool special:{false,true}) {
        Case c;c.memory.put(c.pointer,special?0x7FF8123489ABCDEFull:0x3FF0000000000000ull,8);c.enter(0x42046168);const auto old=c.snapshot();
        const U site=special?0x420509E9u:0x420509C4u;c.origins.missing=site;
        rejected([&]{c.run_loader(true);},"missing reached origin stops after the exact integer/store prefix without a numeric fallback");
        check(c.origins.queries==std::vector<U>{site}&&c.numeric.requests.empty(),"missing origin never falls back to the other site's mapping");
        check(c.cpu.reg(R::Esp).read()==(special?c.q-14:c.q-4),"origin failure leaves only actual reached scratch allocation");c.unchanged_fp(old);
    }
    for(bool corrupt:{false,true}) {
        Case c;c.memory.put(c.pointer,0x3FF0000000000000ull,8);c.enter(0x42046168);
        c.on_row=[&](U pc){if(pc==0x420509C6){if(corrupt)c.memory.put(c.call.entry_esp,0xDEADBEEF);else c.memory.short_site=pc;}};
        rejected([&]{c.run_loader(true);},"finite path also consumes its actual physical RET word after FLD64");
        check(c.cpu.reg(R::Esp).read()==c.call.entry_esp&&c.numeric.requests.size()==1,"finite bad RET retains the committed load without physical return");
    }
}

void row_coverage(){
    const std::set<U> expected{0x42050985,0x42050989,0x4205098F,0x42050992,0x42050997,0x4205099B,
        0x420509B5,0x420509B8,0x420509BD,0x420509C2,0x420509C4,0x420509C6,0x420509C7,0x420509CA,
        0x420509CD,0x420509D2,0x420509D6,0x420509D9,0x420509DB,0x420509DF,0x420509E2,0x420509E6,
        0x420509E9,0x420509EC,0x420509EF,0x420509F4,0x420509F7};
    check(rows==expected,"actual compiled-source trace equals all27 pinned helper rows and no neighboring body");
}
}
int main(){using namespace power_helpers_test;try{
    stage="control";control_cases();stage="loader";loader_values();stage="scratch prefixes";scratch_prefixes();
    stage="aliases/current inputs";aliases_and_current_inputs();stage="pending/failures";pending_and_failures();
    stage="control reads/origins";control_reads_and_origins();stage="coverage";row_coverage();
    std::cout<<"power FP helpers: "<<checks<<" checks passed; all27 source rows; PC01 transport constructed only\n";return 0;
}catch(const std::exception& e){std::cerr<<"power FP helpers after "<<checks<<" ("<<stage<<"): "<<e.what()<<'\n';return 1;}}
