#include "fc/candidate_native_cookie.hpp"
#include "candidate_feedback_query_native_fixture.hpp"
namespace cookie_fixture {
using namespace query_fixture;
std::set<U> coverage;
template<class F>void reject(F&& f,const char* reason){bool hit=false;try{f();}catch(const Failure&){hit=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,reason);}
struct CookieCase {
    Backing m;CpuInputs inputs;fc::CandidateNativeAbiState cpu;fc::CandidateNativeConditionState flags;
    fc::CandidateNativeCallBoundary call;bool trace;U q;
    CookieCase(bool traced,U left=0xC39A6271,U right=0xC39A6271,U stack=0x3000,bool whole=false,bool ecx=true)
        :inputs(m),cpu(m,whole?fc::CandidateNativeStackBounds{0,W(1)<<32,"authored sparse cookie aliases"}:fc::CandidateNativeStackBounds{0x1000,0x9000,"authored cookie return word"},inputs,4),flags(4),trace(traced),q(stack){
        cpu.define_register(R::Esp,q);if(ecx)cpu.define_register(R::Ecx,left);
        m.put(0x42262700,right);call=cpu.begin_call(0x413131A2,5);flags.apply({All,0x895,0});m.clear();
    }
    void run();
};
}
#define FC_COOKIE_SHARED_TRACE(va,cpu,flags) (::cookie_fixture::coverage.insert(va),(void)(cpu),(void)(flags))
#define check_candidate_cookie_with_abi_ordinary check_candidate_cookie_shared_test_trace
#include "../src/candidate_native_cookie_shared.cpp"
#undef check_candidate_cookie_with_abi_ordinary
#undef FC_COOKIE_SHARED_TRACE
namespace cookie_fixture {
void CookieCase::run(){if(trace)fc::check_candidate_cookie_shared_test_trace(call,cpu,flags);else fc::check_candidate_cookie_with_abi_ordinary(call,cpu,flags);}
}
int main(){using namespace cookie_fixture;try{
 for(bool trace:{false,true}){
    for(U value:{0u,1u,0x7FFFFFFFu,0x80000000u,0xFFFFFFFFu,0xC39A6271u}){
        CookieCase c(trace,value,value);c.run();check(c.flags.read(All)==0x44,"equal CMP returns literal PF/ZF with all other modeled flags cleared");
        check(c.cpu.reg(R::Esp).read()==c.q&&c.cpu.reg(R::Ecx).read()==value,"cookie plainRET and unchanged ECX");
        check(c.inputs.gp_reads.empty()&&c.inputs.fs_reads.empty()&&c.inputs.stack_reads.empty(),"pure cookie consumes no unrelated actual-phase inputs");
        check(c.m.reads.size()==2&&c.m.reads[0].address==0x42262700&&c.m.reads[1].address==c.call.entry_esp,"CMP global precedes physical RET read");
    }
    struct Pair{U left,right,flags;};
    for(const auto& t:std::array<Pair,7>{{{0,1,0x95},{1,0,0},{0x80000000,1,0x814},{0x7FFFFFFF,0xFFFFFFFF,0x885},{0x10,1,0x14},{1,0x10,0x81},{0,0x80000000,0x885}}}){
        CookieCase c(trace,t.left,t.right);reject([&]{c.run();},"unequal CMP reaches declared nonreturning failure JMP");
        check(c.flags.read(All)==t.flags,"literal unequal CMP flag oracle remains on unsupported prefix");
        check(c.cpu.reg(R::Esp).read()==c.call.entry_esp&&c.m.read_count[c.call.entry_esp]==0,"failure JMP does not invent RET or unwind");
    }
    {CookieCase c(trace,0,0,0x42262704,true);c.cpu.define_register(R::Ecx,c.call.return_eip);c.run();check(c.flags.read(All)==0x44&&c.m.get(0x42262700)==c.call.return_eip,"current source CALL word aliases the global compared by cookie");}
    {CookieCase c(trace,0,0,4,true);c.run();check(c.cpu.reg(R::Esp).read()==4,"wrapped-top sparse stack uses actual plainRET");}
    for(U extent=0;extent<4;++extent){CookieCase c(trace);c.m.short_read=std::pair{0x42262700u,1u};c.m.short_count=extent;reject([&]{c.run();},"short compared DWORD fails before condition publication");check(c.flags.read(All)==0x895,"short operand leaves original flags intact");}
    {CookieCase c(trace,0,0,0x3000,false,false);reject([&]{c.run();},"missing current ECX rejects before global load");check(c.m.reads.empty()&&c.flags.read(All)==0x895,"ECX acquisition failure has no later operand or flag effects");}
    {CookieCase c(trace);c.m.put(c.call.entry_esp,0xDEADBEEF);reject([&]{c.run();},"wrong physical return word rejects at actual RET");check(c.flags.read(All)==0x44,"failed RET preserves successful prior CMP flags");}
    {CookieCase c(trace);auto bad=c.call;++bad.phase.ordinal;reject([&]{fc::check_candidate_cookie_with_abi_ordinary(bad,c.cpu,c.flags);},"forged issued identity rejects before operands");check(c.m.reads.empty()&&c.flags.read(All)==0x895,"forged entry has no instruction prefix");}
 }
 check(coverage.size()==4,"all4 selected cookie instructions reached including failureJMP");std::ofstream out("cookie-shared-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';
 std::cout<<"cookie shared: "<<checks<<" checks passed; "<<coverage.size()<<" rows\n";return 0;
}catch(const std::exception& e){std::cerr<<"cookie shared after "<<checks<<": "<<e.what()<<'\n';return 1;}}
