#include "fc/candidate_filter_native.hpp"
#include "candidate_feedback_query_native_fixture.hpp"
namespace filter_fixture {
using namespace query_fixture;
std::set<U> coverage;
struct FilterCase {
    static constexpr U object=0x40000,saved=0x12345678;
    Backing m;CpuInputs input;fc::CandidateNativeAbiState cpu;fc::CandidateNativeCallBoundary call;U q;bool trace;
    const std::array<U,3> args{0x81ABCDEF,0x01234567,0xFEDCBA98};
    FilterCase(bool traced,U stack=0x6000,bool save=true,bool receiver=true):input(m),
        cpu(m,{0,W(1)<<32,"authored filter sparse stack including wrapped formals"},input,11),q(stack),trace(traced){
        cpu.define_register(R::Esp,q);if(save)cpu.define_register(R::Esi,saved);if(receiver)cpu.define_register(R::Ecx,object);
        call=cpu.begin_call(0x413FE4BD,5);for(U n=0;n<3;++n)m.put(q+n*4,args[n]);m.clear();
    }
    void run();
    void normal(U destination=object,U restored=saved){
        check(cpu.reg(R::Esp).read()==q+12,"filter physical RET12 balances three formals");
        check(cpu.reg(R::Eax).read()==destination&&cpu.reg(R::Esi).read()==restored,"filter returns original receiver and pops current saved ESI");
        check(cpu.reg(R::Edx).read()==args[1]&&cpu.reg(R::Ecx).read()==args[2],"filter leaves actual reverse-loaded formal registers");
        check(m.get(destination)==0x4206D2C4&&m.get(destination+4)==args[0]&&m.get(destination+8)==args[1]&&m.get(destination+12)==args[2],"filter literal vtable and all three raw fields");
        check(input.gp_reads.empty()&&input.fs_reads.empty()&&input.stack_reads.empty(),"no unrelated actual phase acquisitions in leaf constructor");
    }
};
}
#define FC_FILTER_NATIVE_TRACE(va,cpu) (::filter_fixture::coverage.insert(va),(void)(cpu))
#define construct_candidate_filter_with_abi_ordinary construct_candidate_filter_test_trace
#include "../src/candidate_filter_native.cpp"
#undef construct_candidate_filter_with_abi_ordinary
#undef FC_FILTER_NATIVE_TRACE
namespace filter_fixture {
void FilterCase::run(){if(trace)fc::construct_candidate_filter_test_trace(call,cpu);else fc::construct_candidate_filter_with_abi_ordinary(call,cpu);}
}
int main(){using namespace filter_fixture;try{
 for(bool trace:{false,true}){
    for(U stack:{0x6000u,0x6001u,0x6003u,0u,4u,0xFFFFFFFCu}){FilterCase c(trace,stack);c.run();c.normal();
        std::vector<U> reads;for(const auto& event:c.m.reads)reads.push_back(event.address);
        check(reads==std::vector<U>{stack+8,stack+4,stack,stack-8,stack-4},"all actual formals load before any output with literal physical save/RET reads");}
    {FilterCase c(trace);c.cpu.define_register(R::Ecx,c.q);c.run();c.normal(c.q);check(c.m.get(c.q)==0x4206D2C4,"output can overwrite all three formals after their ordered loads");}
    {FilterCase c(trace);c.cpu.define_register(R::Ecx,c.q-8);c.m.put(c.q,c.call.return_eip);c.run();
        check(c.cpu.reg(R::Esi).read()==0x4206D2C4&&c.cpu.reg(R::Esp).read()==c.q+12,"object alias overwrites saved ESI and restores original return word before RET12");
        check(c.cpu.reg(R::Ecx).read()==c.args[2]&&c.cpu.reg(R::Edx).read()==c.args[1],"alias retains arguments consumed before stores");}
    for(U address:{FilterCase::object,FilterCase::object+4,FilterCase::object+8,FilterCase::object+12})for(U prefix=0;prefix<4;++prefix){
        FilterCase c(trace);c.m.failed_write=std::pair{address,1u};c.m.write_prefix=prefix;
        rejected([&]{c.run();});const U offset=address-FilterCase::object,expected=offset?c.args[offset/4-1]:0x4206D2C4;
        const auto wanted=bytes(expected);for(U n=0;n<4;++n)check(c.m.bind_bytes(address+n,1)[0]==(n<prefix?wanted[n]:0xA5),"failed filter field store retains exact byte prefix");
        check(c.cpu.reg(R::Esp).read()==c.call.entry_esp-4,"failed output retains physical pushed ESI without invented RET");
    }
    for(U address:{FilterCase::object,FilterCase::object+4,FilterCase::object+8,FilterCase::object+12}){
        FilterCase c(trace);c.cpu.define_register(R::Ecx,address);c.m.missing_read=std::pair{address,1u};c.run();c.normal(address);
        check(c.m.read_count[address]==0,"constructor stores never pre-read their destination fields");
    }
    for(U offset:{0u,4u,8u}){FilterCase c(trace);c.m.short_read=std::pair{c.q+offset,1u};c.m.short_count=3;rejected([&]{c.run();});
        check(c.m.write_count[FilterCase::object]==0&&c.cpu.reg(R::Esp).read()==c.call.entry_esp-4,"short formal rejects before object publication");}
    {FilterCase c(trace,0x6000,false);rejected([&]{c.run();});check(c.m.writes.empty(),"missing saved ESI rejects before first PUSH store");}
    {FilterCase c(trace,0x6000,true,false);rejected([&]{c.run();});check(c.m.reads.size()==3&&c.cpu.reg(R::Esi).read()==c.args[0],"missing receiver fails only after all actual formal loads");}
    {FilterCase c(trace);++c.call.phase.ordinal;rejected([&]{c.run();});check(c.m.reads.empty()&&c.m.writes.empty(),"forged constructor boundary has no prefix");}
    {FilterCase c(trace);c.run();rejected([&]{c.run();});}
 }
 check(coverage.size()==11,"all11 filter source instructions reached");std::ofstream out("filter-native-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';
 std::cout<<"filter native: "<<checks<<" checks passed; "<<coverage.size()<<" rows\n";return 0;
}catch(const std::exception& e){std::cerr<<"filter after "<<checks<<": "<<e.what()<<'\n';return 1;}}
