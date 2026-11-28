#include "fc/candidate_feedback_predicate_native.hpp"
#include "candidate_feedback_query_native_fixture.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "native_ucomiss_memory_fixture.hpp"
namespace predicate_fixture {
using namespace query_fixture;
std::set<U> coverage;
template<class Fn>void reject(Fn&& fn,const char* reason){bool hit=false;try{fn();}catch(const Failure&){hit=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,reason);}
struct FpInputs final:fc::CandidateNativeFpInputs {
    U control=0x1F80;std::array<std::uint8_t,4> value{};std::size_t reads{};
    std::span<const std::uint8_t> bytes_at_entry(Key key,U offset,U count)override{
        ++reads;if(key!=Key{Field::Mxcsr,0}||offset||count!=4)throw Failure{};value=bytes(control);return value;
    }
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase,Key,U,U)override{throw Failure{};}
};
struct Backend final:fc::CandidateNativeFpInstructionBackend {
    fc::fixtures::ScalarFiveFixtureFp scalar;fc::fixtures::UcomissMemoryFixtureFp compare;
    std::vector<fc::CandidateNativeFpInstruction> requests;std::function<void(const fc::CandidateNativeFpInstruction&)> observe;
    fc::CandidateNativeFpInstructionEffects prepare_instruction(const fc::CandidateNativeFpInstruction& r,const FpView& view)override{
        requests.push_back(r);if(observe)observe(r);return r.opcode==fc::CandidateNativeFpOpcode::Subss?scalar.prepare_instruction(r,view):compare.prepare_instruction(r,view);
    }
};
struct PredicateCase {
    static constexpr U object=0x40000,clock_pointer=0x6817F,mask=0x4205A540,limit=0x4205AC84;
    Backing m;CpuInputs inputs;FpInputs fp_inputs;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;
    fc::CandidateNativeConditionState flags;Backend backend;fc::CandidateNativeCallBoundary call;bool trace;U q=0x6000;
    PredicateCase(bool traced,U sample=0x40A00000,U clock=0x3F800000,U threshold=0x40000000)
        :inputs(m),cpu(m,{0x1000,0x9000,"authored frameless predicate return and unused formal"},inputs,7),fp(fp_inputs,7),flags(7),trace(traced){
        m.regions.push_back({0x42050000,std::vector<std::uint8_t>(0x10000,0xA5)});
        m.regions.push_back({0x4223C000,std::vector<std::uint8_t>(0x1000,0xA5)});
        cpu.define_register(R::Esp,q);cpu.define_register(R::Ecx,object);call=cpu.begin_call(0x413FEB4D,5);
        m.put(object+0xF64,sample);m.put(0x4223CA04,clock_pointer);m.put(clock_pointer,clock);m.put(limit,threshold);
        m.put(mask,0x7FFFFFFF);for(U n=1;n<4;++n)m.put(mask+n*4,0x13579BDFu+n);
        flags.apply({All,0x895,0});m.clear();
    }
    void run();
    void normal(bool above,U compare_flags){
        check(cpu.reg(R::Esp).read()==q+4,"predicate owns RET4 with no prologue or caller-formal read");
        check(cpu.reg(R::Eax).read()==((clock_pointer&0xFFFFFF00u)|U(above)),"SETA modifies only AL of actual loaded pointer EAX");
        check(flags.read(All)==compare_flags,"SETA and RET preserve literal memory UCOMISS flags");
        check(m.read_count[q]==0&&inputs.gp_reads.empty()&&inputs.fs_reads.empty(),"unused formal, incoming EAX and FS0 remain unacquired");
        check(backend.requests.size()==2&&backend.requests[0].origin.evidence_instruction==0x413353EDu&&backend.requests[1].origin.evidence_instruction==0x413353F8u,"only actual SUBSS and memory UCOMISS numeric sites");
        check(backend.requests[0].origin.memory_token==clock_pointer&&backend.requests[1].origin.memory_token==limit,"numeric requests retain actual source addresses");
        const auto result=fp.read_field({Field::XmmRegister,0},0,16);
        check(std::all_of(result.bytes.begin()+4,result.bytes.end(),[](auto b){return b==0;}),"memory MOVSS clears upper lanes before live full-width ANDPS");
    }
};
}
#define FC_FEEDBACK_PREDICATE_NATIVE_TRACE(va,cpu,fp,flags) (::predicate_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define candidate_feedback_predicate_413353e0_with_abi_ordinary candidate_feedback_predicate_test_trace
#include "../src/candidate_feedback_predicate_native.cpp"
#undef candidate_feedback_predicate_413353e0_with_abi_ordinary
#undef FC_FEEDBACK_PREDICATE_NATIVE_TRACE
namespace predicate_fixture {
void PredicateCase::run(){if(trace)fc::candidate_feedback_predicate_test_trace(call,cpu,fp,flags,backend);else fc::candidate_feedback_predicate_413353e0_with_abi_ordinary(call,cpu,fp,flags,backend);}
}
int main(){using namespace predicate_fixture;try{
 struct Test{U sample,clock,limit,conditions;bool above,invalid;};
 const Test tests[]{
  {0x40A00000,0x3F800000,0x40000000,0,true,false},
  {0xBF800000,0x40400000,0x40000000,0,true,false},
  {0x40400000,0x3F800000,0x40000000,0x40,false,false},
  {0x40000000,0x3F800000,0x40000000,1,false,false},
  {0x80000000,0,0,0x40,false,false},
  {0x7FC12345,0,0x3F800000,0x45,false,false},
  {0x7F812345,0,0x3F800000,0x45,false,true},
  {0x7F800000,0,0x3F800000,0,true,false},
  {0x7F800000,0x7F800000,0x3F800000,0x45,false,true},
  {0x3F800000,0,0x7FC12345,0x45,false,false},
  {0x3F800000,0,0x7F812345,0x45,false,true}};
 for(bool trace:{false,true}){
    for(const auto& t:tests){PredicateCase c(trace,t.sample,t.clock,t.limit);c.run();c.normal(t.above,t.conditions);const auto status=c.fp.read_field({Field::Mxcsr,0},0,4);check(((word({status.bytes.data(),4})&1u)!=0)==t.invalid,"literal sticky invalid result for reached scalar/compare operations");}
    for(U control:{0x1F80u,0x1FC0u,0x9F80u,0x9FC0u}){PredicateCase c(trace);c.fp_inputs.control=control;c.run();c.normal(true,0);}
    {PredicateCase c(trace);c.backend.observe=[&](const auto& r){if(r.opcode==fc::CandidateNativeFpOpcode::Subss)c.m.put(PredicateCase::mask,0);};c.run();c.normal(false,1);check(c.m.read_count[PredicateCase::mask]==1,"ANDPS reads current mask after completed SUBSS callback");}
    {PredicateCase c(trace);c.m.short_read=std::pair{c.q,1u};c.m.short_count=0;c.run();c.normal(true,0);}
    for(U address:{PredicateCase::object+0xF64,0x4223CA04u,PredicateCase::clock_pointer,PredicateCase::mask,PredicateCase::limit}){
        PredicateCase c(trace);c.m.short_read=std::pair{address,1u};c.m.short_count=0;reject([&]{c.run();},"short reached operand rejects without invented zero");
        check(c.cpu.reg(R::Esp).read()==c.call.entry_esp,"failed operand does not invent predicate RET");
    }
    {PredicateCase c(trace);c.backend.observe=[&](const auto& r){if(r.opcode==fc::CandidateNativeFpOpcode::Subss){c.m.put(PredicateCase::clock_pointer,0);check(word({r.captured_operand.bytes.data(),4})==0x3F800000u,"SUBSS receives owned exact operand bytes");}};c.run();c.normal(true,0);}
    {PredicateCase c(trace);const auto before=c.call;++c.call.phase.ordinal;reject([&]{c.run();},"forged predicate entry rejected");check(c.backend.requests.empty()&&c.m.reads.empty(),"forged identity has no instruction prefix");c.call=before;}
 }
 check(coverage.size()==7,"all seven selected predicate instructions reached");std::ofstream out("feedback-predicate-coverage.txt");for(U va:coverage)out<<std::hex<<va<<'\n';
 std::cout<<"feedback predicate native: "<<checks<<" checks passed; "<<coverage.size()<<" rows\n";return 0;
}catch(const std::exception& e){std::cerr<<"predicate after "<<checks<<": "<<e.what()<<'\n';return 1;}}
