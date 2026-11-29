#include "fc/runtime_math_handler_enabled_native.hpp"
#include "fc/candidate_native_fp.hpp"
#include <array>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

// Authored pure integer source contracts. No original image, asm, numerical
// backend, native fixture or whole-helper result oracle is linked or opened.
namespace predicate_test {
using namespace fc;using U=std::uint32_t;using R=CandidateNativeRegister;
constexpr U Cookie=0x42262700u,Encoded=0x42528B00u,All=0x8D5u,Logical=0x8C5u;
std::size_t checks{};const char* stage="not executed";
std::set<U> ordinary_rows,constructed_rows;bool constructed=false;
std::function<void(U,CandidateNativeAbiState&,CandidateNativeConditionState&)> active_trace;
void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
struct Stop final:std::exception {const char* what()const noexcept override{return "authored row boundary";}};
struct FlagBits {U known{},value{};bool operator==(const FlagBits&)const=default;};
FlagBits flags_of(CandidateNativeConditionState& flags){FlagBits out{};for(U bit:{1u,4u,0x10u,0x40u,0x80u,0x800u})try{out.value|=flags.read(bit);out.known|=bit;}catch(const UnsupportedCandidateNativeAbiPath&){}return out;}
struct Read {U token,count;bool operator==(const Read&)const=default;};
enum class Bad {None,Short,Long,Throw};
struct Memory final:CandidateStorageEffects {
    std::map<U,std::uint8_t> cells;std::vector<std::uint8_t> buffer;
    std::vector<Read> reads;U data_attempts{},cookie_reads{},writes{};
    U cookie1{},cookie2{},encoded{},bad_attempt{};Bad bad=Bad::None;
    std::function<void(U,U)> before_data;
    void put(U at,U value){for(U n=0;n<4;++n)cells[at+n]=std::uint8_t(value>>(n*8));}
    U peek(U at)const{U value=0;for(U n=0;n<4;++n)value|=U(cells.at(at+n))<<(n*8);return value;}
    std::span<std::uint8_t> bind_bytes(U,U)override{throw UnsupportedCandidateNativeAbiPath("no unchecked mutable binding");}
    std::span<const std::uint8_t> read_bytes(U at,U count)override{
        reads.push_back({at,count});const bool data=at==Cookie||at==Encoded;
        if(data){++data_attempts;if(at==Cookie){++cookie_reads;put(at,cookie_reads==1?cookie1:cookie2);}else put(at,encoded);
            if(before_data)before_data(at,data_attempts);
            if(bad_attempt==data_attempts&&bad==Bad::Throw)throw UnsupportedCandidateNativeAbiPath("authored failed current global read");}
        buffer.clear();for(U n=0;n<count;++n){if(!cells.contains(at+n))throw UnsupportedCandidateNativeAbiPath("missing current byte");buffer.push_back(cells.at(at+n));}
        if(data&&bad_attempt==data_attempts){if(bad==Bad::Short)buffer.pop_back();if(bad==Bad::Long)buffer.push_back(0xEE);}
        return buffer;
    }
    void write_bytes(U at,std::span<const std::uint8_t> b)override{++writes;for(U n=0;n<b.size();++n)cells[at+n]=b[n];}
    U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("no allocation");}
    void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no copy primitive");}
    void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal");}
};
struct Inputs final:CandidateNativeAbiInputs {
    U stack_queries{},fs_queries{};std::vector<R> gp_queries;
    CandidateNativeCallPhase phase{};std::map<R,U> values;
    std::function<void(R)> action;
    std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase,U,U)override{++stack_queries;throw UnsupportedCandidateNativeAbiPath("no post-call stack input");}
    U register_after_call(CandidateNativeCallPhase p,R reg)override{gp_queries.push_back(reg);if(p!=phase)throw UnsupportedCandidateNativeAbiPath("wrong authored input phase");if(action)action(reg);if(!values.contains(reg))throw UnsupportedCandidateNativeAbiPath("unused unavailable GP input");return values.at(reg);}
    U exception_chain_head_at_entry()override{++fs_queries;throw UnsupportedCandidateNativeAbiPath("no FS input");}
    U exception_chain_head_after_call(CandidateNativeCallPhase)override{++fs_queries;throw UnsupportedCandidateNativeAbiPath("no FS input");}
};
struct Anchor {U first,encoded,second,count,result,ror_known,ror_value,final_flags,al;};
// Independent literal bit examples, not a second rotate/decoder algorithm.
constexpr std::array<Anchor,6> anchors{{
    {0x00000000,0x12345678,0x12345678,0,0x00000000,0x8C5,0x044,0x044,0},
    {0x00000001,0x00000000,0x00000001,1,0x80000000,0x8C5,0x801,0x084,1},
    {0x0000001F,0x8000001E,0x0000001F,31,0x00000003,0x0C5,0x080,0x004,1},
    {0x00000002,0x80000003,0x00000002,2,0x60000000,0x0C5,0x080,0x004,1},
    {0x00000000,0x80000001,0x00000000,0,0x80000001,0x8C5,0x080,0x080,1},
    {0x00000001,0x80000000,0x00000003,1,0xC0000001,0x8C5,0x085,0x080,1}
}};
struct Case {
    Memory memory;Inputs inputs;CandidateNativeAbiState cpu;CandidateNativeConditionState flags;
    U pre;CandidateNativeCallBoundary call{};std::function<void(U)> on_row;
    std::unique_ptr<CandidateNativeDeferredWord> pending_count,pending_destination,unbound_destination;
    U last_pc{};
    explicit Case(const Anchor& a=anchors[5],U residue=0):cpu(memory,{0xF0000,0x110000,"authored complete predicate stack"},inputs,9125),flags(9125),pre(0x100004+residue){
        memory.cookie1=a.first;memory.cookie2=a.second;memory.encoded=a.encoded;
        unbound_destination=std::make_unique<CandidateNativeDeferredWord>(cpu.reg(R::Edx));
        cpu.define_register(R::Esp,pre);cpu.define_register(R::Eax,0xA5B6C7DDu);
    }
    void seed_pending(){
        // Authored earlier input phase for isolated operand-metadata tests;
        // it is not a CALL in the eight-row helper or ordinary path coverage.
        const auto old=cpu.begin_call(0x69001000,5);inputs.phase=old.phase;cpu.complete_opaque_call(old);
        pending_count=std::make_unique<CandidateNativeDeferredWord>(cpu.reg(R::Ecx));
        pending_destination=std::make_unique<CandidateNativeDeferredWord>(cpu.reg(R::Edx));
        cpu.define_register(R::Esp,pre);cpu.define_register(R::Eax,0xA5B6C7DDu);
    }
    void enter(){call=cpu.begin_call(0x42051504,5);memory.reads.clear();memory.writes=0;}
    void run(bool traced);
    void no_extra_inputs(){check(inputs.stack_queries==0&&inputs.fs_queries==0,"no stack phase, FS or formal acquisition");}
    void final(const Anchor& a){
        check(cpu.reg(R::Esp).read()==pre,"actual RET0 consumes precisely one current return word");
        check(memory.peek(call.entry_esp)==0x42051509,"source parent return word preserved");
        check(cpu.reg(R::Ecx).read()==a.count&&cpu.reg(R::Edx).read()==a.result,"literal current ECX/EDX results");
        check(cpu.reg(R::Eax).read()==(0xA5B6C700u|a.al),"SETNE AL preserves known high24 and writes no typed full-EAX Boolean");
        check(flags_of(flags)==FlagBits{Logical,a.final_flags},"final TEST flags supersede rotate flags and leave AF unknown");
        check(memory.reads==std::vector<Read>{{Cookie,4},{Encoded,4},{Cookie,4},{call.entry_esp,4}},"three ordered actual DWORD globals and only actual RET, no formal reads");
        check(memory.writes==0&&memory.cookie_reads==2&&memory.data_attempts==3,"body writes no memory and retains distinct second cookie acquisition");
        check(inputs.gp_queries.empty(),"ordinary source queries no opaque GP input");no_extra_inputs();
        for(R reg:{R::Ebx,R::Esi,R::Edi,R::Ebp})rejected([&]{(void)cpu.reg(reg).read();},"unused nonvolatile metadata remains unavailable without invented save/read");
    }
};
void trace(U pc,CandidateNativeAbiState& cpu,CandidateNativeConditionState& flags){(constructed?constructed_rows:ordinary_rows).insert(pc);if(active_trace)active_trace(pc,cpu,flags);}
}
namespace fc {void predicate_traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeConditionState&);}
#define FC_RUNTIME_MATH_HANDLER_ENABLED_TRACE(pc,cpu,flags) (::predicate_test::trace(pc,cpu,flags))
#define query_runtime_math_handler_enabled_42041d25_ordinary predicate_traced
#include "runtime_math_handler_enabled_native.cpp"
#undef query_runtime_math_handler_enabled_42041d25_ordinary
#undef FC_RUNTIME_MATH_HANDLER_ENABLED_TRACE
namespace predicate_test {
void Case::run(bool traced){
    active_trace=[&](U pc,auto&,auto&){last_pc=pc;if(on_row)on_row(pc);};
    try{if(traced)fc::predicate_traced(call,cpu,flags);else fc::query_runtime_math_handler_enabled_42041d25_ordinary(call,cpu,flags);}
    catch(...){active_trace={};throw;}active_trace={};
}
void literals_and_residues(){
    // Six literal anchors; only the first is repeated over all16 physical
    // residues. Both actual and aliased source entries use the same literals.
    for(U n=0;n<anchors.size();++n)for(U residue=0;residue<(n==0?16u:1u);++residue)for(bool traced:{false,true}){
        const auto a=anchors[n];Case c(a,residue);c.enter();
        if(traced)c.on_row=[&](U pc){if(pc==0x42041D3C){check(c.cpu.reg(R::Edx).read()==a.result,"literal rotate result at next TEST boundary");check(flags_of(c.flags)==FlagBits{a.ror_known,a.ror_value},"literal transient rotate flags preserve SF/ZF/PF and count-specific OF");}};
        c.run(traced);c.final(a);
    }
    {Case c(anchors[5]); // Replace entry EAX with retained unbound metadata.
        const CandidateNativeDeferredWord absent(*c.unbound_destination);c.cpu.reg(R::Eax)=absent;c.cpu.reg(R::Eax).write_masked(0xFF,0xDD);c.enter();c.run(false);
        check(c.cpu.reg(R::Eax).read_masked(0xFF)==1,"AL-only return is available with absent high24");rejected([&]{(void)c.cpu.reg(R::Eax).read_masked(0xFFFFFF00u);},"SETNE does not bind or acquire unavailable high24");check(c.inputs.gp_queries.empty(),"high24 preservation requires no opaque query");c.no_extra_inputs();}
}
void memory_capture_and_failures(){constructed=true;
    {Case c(anchors[5]);c.memory.before_data=[&](U,U attempt){if(attempt==3)c.cpu.define_register(R::Edx,0xDEADBEEF);};c.enter();c.run(true);c.final(anchors[5]);check(c.last_pc==0x42041D41,"XOR callback regression still returns through all8 rows");}
    {Case c(anchors[5]);c.memory.cookie2=1;c.on_row=[&](U pc){if(pc==0x42041D34)c.memory.cookie2=3;};c.enter();c.run(true);c.final(anchors[5]);check(c.memory.cookie_reads==2,"second cookie uses actual current data after first acquisition");}
    for(U attempt=1;attempt<=3;++attempt)for(Bad kind:{Bad::Short,Bad::Long,Bad::Throw}){
        Case c(anchors[5]);c.memory.bad_attempt=attempt;c.memory.bad=kind;c.enter();rejected([&]{c.run(true);},"exact checked DWORD read rejects short, oversized or failed input");
        check(c.memory.data_attempts==attempt&&c.memory.reads.size()==attempt,"failed read has exact preceding acquisition prefix and no RET query");
        check(c.cpu.reg(R::Esp).read()==c.call.entry_esp&&c.memory.peek(c.call.entry_esp)==0x42051509,"failed source leaves actual parent return cell outstanding");
        if(attempt==1){rejected([&]{(void)c.cpu.reg(R::Ecx).read();},"first failed MOV has not defined ECX");rejected([&]{(void)c.cpu.reg(R::Edx).read();},"first failure has not defined EDX");}
        if(attempt==2){check(c.cpu.reg(R::Ecx).read()==1,"encoded-read failure preserves preceding cookie MOV");rejected([&]{(void)c.cpu.reg(R::Edx).read();},"failed encoded MOV leaves EDX unavailable");}
        if(attempt==3)check(c.cpu.reg(R::Ecx).read()==1&&c.cpu.reg(R::Edx).read()==0x80000000u,"second-cookie failure keeps AND count and encoded EDX before XOR");
        check(flags_of(c.flags)==(attempt==3?FlagBits{Logical,0}:FlagBits{}),"failed memory operand retains exact earlier integer condition prefix");
        check(c.cpu.reg(R::Eax).read()==0xA5B6C7DDu&&c.memory.writes==0&&c.inputs.gp_queries.empty(),"failed input performs no Boolean write, memory write or GP fallback");c.no_extra_inputs();
    }
    constructed=false;
}
void deferred_operands_and_zero_count(){constructed=true;
    for(bool count_callback:{true,false}){
        Case c;c.seed_pending();c.inputs.values={{R::Ecx,2},{R::Edx,0x80000001u}};
        c.inputs.action=[&](R reg){if(count_callback&&reg==R::Ecx)c.cpu.define_register(R::Edx,0xDEADBEEF);if(!count_callback&&reg==R::Edx)c.cpu.define_register(R::Ecx,31);};
        c.on_row=[&](U pc){if(pc==0x42041D3A){c.cpu.reg(R::Ecx)=*c.pending_count;c.cpu.reg(R::Edx)=*c.pending_destination;}if(pc==0x42041D3C){check(c.cpu.reg(R::Edx).read()==0x60000000u,"both ROR operand descriptors precede deferred input callbacks");check(c.cpu.reg(R::Ecx).read()==(count_callback?2u:31u),"source does not roll back unrelated current-count mutation");}};
        c.enter();c.run(true);check(c.inputs.gp_queries==std::vector<R>{R::Ecx,R::Edx},"constructed operand boundary queries only two retained GP descriptors");check(flags_of(c.flags)==FlagBits{Logical,4},"constructed rotated60000000 final TEST literal");c.no_extra_inputs();
    }
    // Synthetic isolated row prefix: no original-path claim. A count0 rotate
    // must neither consume unavailable destination data nor restore/write it.
    {Case c;c.seed_pending();c.inputs.values={{R::Ecx,32}};c.inputs.action=[&](R reg){if(reg==R::Ecx){c.cpu.define_register(R::Edx,0x12345678);c.flags.apply({All,0x895,0});}};
        c.on_row=[&](U pc){if(pc==0x42041D3A){c.cpu.reg(R::Ecx)=*c.pending_count;c.cpu.reg(R::Edx)=*c.pending_destination;}if(pc==0x42041D3C){check(c.cpu.reg(R::Edx).read()==0x12345678,"count0 writes no destination after count callback");check(flags_of(c.flags)==FlagBits{All,0x895},"count0 writes no flags after count callback");throw Stop{};}};
        c.enter();bool stopped=false;try{c.run(true);}catch(const Stop&){stopped=true;}check(stopped&&c.inputs.gp_queries==std::vector<R>{R::Ecx},"count32 masks0 and never forces unavailable oldEDX");check(c.cpu.reg(R::Esp).read()==c.call.entry_esp,"isolated row prefix has not executed TEST or RET");c.no_extra_inputs();}
    {Case c;c.on_row=[&](U pc){if(pc==0x42041D3A){c.cpu.define_register(R::Ecx,0);c.cpu.reg(R::Edx)=*c.unbound_destination;c.flags.apply({All,0x801,0});}if(pc==0x42041D3C){rejected([&]{(void)c.cpu.reg(R::Edx).read();},"literal count0 leaves destination metadata unbound");check(flags_of(c.flags)==FlagBits{All,0x801},"literal count0 preserves defined CF/OF and other flags");throw Stop{};}};
        c.enter();bool stopped=false;try{c.run(true);}catch(const Stop&){stopped=true;}check(stopped&&c.inputs.gp_queries.empty(),"count0 prefix makes no GP-phase query");c.no_extra_inputs();}
    constructed=false;
}
void returns_and_call_identity(){constructed=true;
    {Case c;c.enter();c.on_row=[&](U pc){if(pc==0x42041D41)c.memory.put(c.call.entry_esp,0xBAD0BAD0);};rejected([&]{c.run(true);},"actual current return word cannot be replaced by an expected-EIP shortcut");check(c.cpu.reg(R::Esp).read()==c.call.entry_esp&&c.memory.data_attempts==3,"failed RET keeps completed globals/flags and outstanding stack word");}
    {Case c;c.enter();const U alternate=c.call.entry_esp+64;c.memory.put(alternate,c.call.return_eip);c.on_row=[&](U pc){if(pc==0x42041D41)c.cpu.define_register(R::Esp,alternate);};c.run(true);check(c.cpu.reg(R::Esp).read()==alternate+4,"RET uses current redirected ESP, without cached-entry fallback");check(c.memory.reads.back()==Read{alternate,4},"redirected RET checks the actual current four bytes");c.no_extra_inputs();}
    {Case c,other; c.enter();other.enter();auto foreign=other.call;foreign.phase.invocation^=0x100;rejected([&]{fc::query_runtime_math_handler_enabled_42041d25_ordinary(foreign,c.cpu,c.flags);},"foreign issued call is rejected before global acquisition");check(c.memory.reads.empty(),"foreign call has no source input or return access");}
    {Case c;c.enter();c.cpu.define_register(R::Esp,c.call.entry_esp+4);rejected([&]{c.run(false);},"ordinary entry requires actual issued entryESP");check(c.memory.reads.empty(),"wrong entryESP is rejected before data");}
    constructed=false;
}
void coverage(){const std::set<U> expected{0x42041D25,0x42041D2B,0x42041D31,0x42041D34,0x42041D3A,0x42041D3C,0x42041D3E,0x42041D41};check(ordinary_rows==expected,"ordinary successful source traces cover exact8 pinned rows");for(U pc:constructed_rows)check(expected.contains(pc),"constructed boundary cases add no unselected source row");}
}
int main(){using namespace predicate_test;try{stage="literal ordinary anchors";literals_and_residues();stage="checked inputs";memory_capture_and_failures();stage="constructed operand metadata";deferred_operands_and_zero_count();stage="physical returns/calls";returns_and_call_identity();stage="coverage";coverage();std::cout<<"Handler-enabled predicate: "<<checks<<" authored checks passed; ordinary rows "<<ordinary_rows.size()<<"; constructed row subset "<<constructed_rows.size()<<"; native kernels0\n";return 0;}catch(const std::exception& e){std::cerr<<"Predicate "<<stage<<" after "<<checks<<": "<<e.what()<<'\n';return 1;}}
