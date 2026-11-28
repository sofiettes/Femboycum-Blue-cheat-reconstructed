#include "fc/candidate_history_suppression_native.hpp"
#include "candidate_feedback_query_native_fixture.hpp"
namespace suppression_fixture {
using namespace query_fixture;
std::set<U> coverage;
struct SuppressionCase;
struct Effects final:fc::CandidateHistorySuppressionNativeEffects {
    SuppressionCase& c;explicit Effects(SuppressionCase& value):c(value){}
    void virtual34_from_target(const Entry&,const FpView&,U,U)override;
};
struct SuppressionCase {
    static constexpr U object=0x40000,table=0x50000,target=0xDEAD1234,q=0x6000;
    Backing m;CpuInputs inputs;FpInputs fp_inputs;fc::CandidateNativeAbiState cpu;
    fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Effects effects;
    fc::CandidateNativeCallBoundary call,child{};bool trace,missing_eax{},missing_esp{},fail{};U returned,calls{};
    SuppressionCase(bool traced,U value=0,bool receiver=true):inputs(m),fp_inputs(inputs),
        cpu(m,{0x1000,0x9000,"authored suppression return words"},inputs,10),fp(fp_inputs,10),flags(10),effects(*this),trace(traced),returned(value){
        m.regions.push_back({0x42508000,std::vector<std::uint8_t>(0x1000,0xA5)});
        cpu.define_register(R::Esp,q);call=cpu.begin_call(0x413493A9,5);
        m.put(0x42508430,receiver?object:0);m.put(object,table);m.put(table+0x34,target);
        flags.apply({All,0x895,0});m.clear();
    }
    void run();
    void normal(U expected,U conditions){
        check(cpu.reg(R::Esp).read()==q,"suppression owns physical plainRET");
        check(cpu.reg(R::Eax).read()==expected,"suppression retains returned high24 and defines AL");
        check(flags.read(0x8C5)==conditions,"actual reached TEST or XOR conditions survive SETNE and RET");
        rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{(void)flags.read(0x10);});
        check(m.read_count[q]==0,"suppression never acquires unused caller memory");
    }
};
void Effects::virtual34_from_target(const Entry& entry,const FpView& before,U table,U target){
    ++c.calls;c.child=entry.native().call;
    check(c.child.instruction==0x41B8AD9C&&c.child.return_eip==0x41B8AD9F,"only actual three-byte virtual CALL issued");
    check(table==SuppressionCase::table&&target==SuppressionCase::target,"current table and target captured before actual CALL store");
    check(entry.reg(R::Ecx).read()==SuppressionCase::object&&entry.reg(R::Eax).read()==table,"actual physical virtual receiver and table registers");
    check(c.m.get(c.child.entry_esp)==c.child.return_eip,"actual virtual return word precedes primitive effects");
    check(word({before.read_field({Field::XmmRegister,0},0,4).bytes.data(),4})==c.fp_inputs.initial,"actual primitive receives immutable incoming FP view");
    c.m.put(table+0x34,0xBAD0BAD0);
    if(c.fail)throw Failure{};
    Phase phase;if(!c.missing_esp)phase.gp[U(R::Esp)]=c.child.pre_call_esp;
    if(!c.missing_eax)phase.gp[U(R::Eax)]=c.returned;
    phase.gp[U(R::Ecx)]=0xCAFEBABE;phase.image=c.m.regions;phase.fs=0x12345678;phase.fp_word=0x87654321;
    c.inputs.phases.emplace(c.child.phase.ordinal,std::move(phase));
}
}
#define FC_SUPPRESSION_NATIVE_TRACE(va,cpu,fp,flags) (::suppression_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define candidate_history_suppressed_with_abi_ordinary candidate_history_suppressed_test_trace
#include "../src/candidate_history_suppression_native.cpp"
#undef candidate_history_suppressed_with_abi_ordinary
#undef FC_SUPPRESSION_NATIVE_TRACE
namespace suppression_fixture {
void SuppressionCase::run(){if(trace)fc::candidate_history_suppressed_test_trace(call,cpu,fp,flags,effects);else fc::candidate_history_suppressed_with_abi_ordinary(call,cpu,fp,flags,effects);}
}
int main(){using namespace suppression_fixture;try{
 for(bool trace:{false,true}){
    {SuppressionCase c(trace,0,false);c.run();c.normal(0,0x44);check(c.calls==0&&c.inputs.gp_reads.empty()&&c.fp_inputs.reads.empty(),"null source branch has no primitive or unrelated input acquisition");}
    const std::array<U,9> values{0,1,2,3,0x100,0x80000000,0xFFFFFFFF,0xABCDEF00,0xABCDEF80};
    const std::array<U,9> conditions{0x44,0,0,4,4,0x84,0x84,0x84,0x80};
    for(U n=0;n<values.size();++n){SuppressionCase c(trace,values[n]);c.run();c.normal((values[n]&0xFFFFFF00u)|U(values[n]!=0),conditions[n]);
        check(c.calls==1&&c.cpu.reg(R::Ecx).read()==0xCAFEBABE,"actual returned register phase remains available after source helper");
        check(c.cpu.exception_chain_head()==0x12345678,"actual virtual FS0 phase retained");
        const auto value=c.fp.read_field({Field::XmmRegister,0},0,4);check(word({value.bytes.data(),4})==0x87654321,"actual virtual FP phase retained");
        check(std::none_of(c.inputs.gp_reads.begin(),c.inputs.gp_reads.end(),[](const auto& read){return read.reg==R::Ebx||read.reg==R::Esi;}),"unconsumed returned registers stay lazy");
    }
    for(U address:{0x42508430u,SuppressionCase::object,SuppressionCase::table+0x34}){SuppressionCase c(trace);c.m.short_read=std::pair{address,1u};c.m.short_count=3;rejected([&]{c.run();});check(c.calls==0&&c.cpu.reg(R::Esp).read()==c.call.entry_esp,"short reached operand has no CALL or invented RET");}
    {SuppressionCase c(trace);c.missing_eax=true;rejected([&]{c.run();});check(c.calls==1,"missing actually-consumed returned EAX rejects after primitive");}
    {SuppressionCase c(trace);c.missing_esp=true;rejected([&]{c.run();});check(c.calls==1,"missing returned ESP rejects when source RET reaches it");}
    {SuppressionCase c(trace);c.fail=true;rejected([&]{c.run();});check(c.m.get(SuppressionCase::table+0x34)==0xBAD0BAD0,"failed primitive retains exact prior mutation");}
    {SuppressionCase c(trace);++c.call.phase.ordinal;rejected([&]{c.run();});check(c.m.reads.empty()&&c.calls==0,"forged source entry rejected before instruction prefix");}
 }
 check(coverage.size()==10,"all ten selected suppression source rows reached");std::ofstream out("history-suppression-native-coverage.txt");for(U va:coverage)out<<std::hex<<va<<'\n';
 std::cout<<"history suppression native: "<<checks<<" checks passed; "<<coverage.size()<<" rows\n";return 0;
}catch(const std::exception& error){std::cerr<<"suppression after "<<checks<<": "<<error.what()<<'\n';return 1;}}
