#include "fc/candidate_native_leaf.hpp"
#include "fc/candidate_native_fp.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <vector>
namespace classifier_fixture {
using U=std::uint32_t;using R=fc::CandidateNativeRegister;
std::size_t checks{};std::set<U> coverage;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
struct Failure:std::runtime_error{Failure():std::runtime_error("authored classifier missing bytes") {}};
template<class F>void rejected(F action,const char* why){bool caught=false;try{action();}catch(const Failure&){caught=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,why);}
struct Memory final:fc::CandidateStorageEffects {
    std::map<U,std::uint8_t> cells;std::vector<std::uint8_t> scratch;std::vector<U> reads;
    std::optional<U> failed,short_read;U prefix{};
    std::span<std::uint8_t> bind_bytes(U,U)override{throw Failure{};}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{reads.push_back(a);scratch.clear();for(U i=0;i<n;++i){if(!cells.contains(a+i))throw Failure{};scratch.push_back(cells.at(a+i));}return {scratch.data(),short_read==a?n-1:n};}
    void write_bytes(U a,std::span<const std::uint8_t> b)override{for(U n=0;n<b.size();++n){if(failed==a&&n==prefix)throw Failure{};cells[a+n]=b[n];}}
    U allocate_41da7b7c(U)override{throw Failure{};}void copy_4200c9a0(U,U,U)override{throw Failure{};}void dispose_41da7be5(U,U)override{throw Failure{};}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    void put(U a,U value){for(U n=0;n<4;++n)cells[a+n]=std::uint8_t(value>>(8*n));}
    U peek(U a){U out=0;for(U n=0;n<4;++n){if(!cells.contains(a+n))throw Failure{};out|=U(cells.at(a+n))<<(8*n);}return out;}
};
struct Inputs final:fc::CandidateNativeAbiInputs {
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase,U,U)override{throw Failure{};}
    U register_after_call(fc::CandidateNativeCallPhase,R)override{throw Failure{};}
    U exception_chain_head_at_entry()override{throw Failure{};}U exception_chain_head_after_call(fc::CandidateNativeCallPhase)override{throw Failure{};}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeConditionState&);
struct Case {
    Memory m;Inputs inputs;fc::CandidateNativeAbiState cpu;fc::CandidateNativeConditionState flags;
    fc::CandidateNativeCallBoundary parent;U q,pointer;bool trace;
    explicit Case(U value,bool t,U top=0x6000u,U address=0x20000u):cpu(m,{0x1000u,0x10000u,"authored classifier frame and alias envelope"},inputs,37),flags(37),q(top),pointer(address),trace(t){
        cpu.define_register(R::Esp,q);cpu.define_register(R::Ebp,0x11223344u);cpu.define_register(R::Esi,0x55667788u);
        flags.apply({0x8D5u,0x8D5u,0});parent=cpu.begin_call(0x414C3945u,5);m.put(q,pointer);m.put(pointer,value);
    }
    void run(){if(trace)traced(parent,cpu,flags);else fc::candidate_context_float_classification_with_abi_ordinary(parent,cpu,flags);}
    void normal(U expected){check(cpu.reg(R::Eax).read()==expected,"full raw classifier return");check(cpu.reg(R::Esp).read()==q,"plainRET leaves actual argument for caller");check(cpu.reg(R::Ebp).read()==0x11223344u&&cpu.reg(R::Esi).read()==0x55667788u,"actual saved EBP/ESI restored");check(cpu.reg(R::Ecx).read()==pointer,"actual source pointer retained in ECX");}
};
U expected(U value){const U magnitude=value&0x7FFFFFFFu,exponent=magnitude&0x7F800000u;if(exponent==0x7F800000u)return magnitude==0x7F800000u?1u:2u;if(magnitude==0)return 0;return exponent?0xFFFFFFFFu:0xFFFFFFFEu;}
}
#define FC_FLOAT_CLASSIFICATION_NATIVE_TRACE(va,cpu,flags) (::classifier_fixture::coverage.insert(va),(void)(cpu),(void)(flags))
#define candidate_context_float_classification_with_abi_ordinary classifier_test_trace
#include "../src/candidate_float_classification_native.cpp"
#undef candidate_context_float_classification_with_abi_ordinary
#undef FC_FLOAT_CLASSIFICATION_NATIVE_TRACE
namespace classifier_fixture {
void traced(const fc::CandidateNativeCallBoundary& p,fc::CandidateNativeAbiState& c,fc::CandidateNativeConditionState& flags){fc::classifier_test_trace(p,c,flags);}
void routes(bool trace){
    for(U value:{0u,0x80000000u,1u,0x80000001u,0x007FFFFFu,0x807FFFFFu,0x00800000u,0x80800000u,0x3F800000u,0x7F7FFFFFu,0x7F800000u,0xFF800000u,0x7F800001u,0xFF800001u,0x7FC00000u,0xFFC00000u}){Case c(value,trace);c.run();c.normal(expected(value));}
    for(U high=0;high<0x10000u;high+=17u)for(U low:{0u,1u,0xFFFFu}){const U value=(high<<16)|low;Case c(value,trace);c.run();c.normal(expected(value));}
    struct FlagCase{U value,result,mask,flags;};
    const FlagCase cases[]{
        {0,0,0x8C5,0x44},{1,0xFFFFFFFE,0x8D5,0x91},{0x3F800000,0xFFFFFFFF,0x8D5,0x95},
        {0x7F800000,1,0x8D5,0},{0x7FC00000,2,0x8C5,0},{0x7F800001,2,0x8D5,0}};
    for(const auto c:cases){Case f(c.value,trace);f.run();f.normal(c.result);check(f.flags.read(c.mask)==c.flags,"literal final integer flags preserve distinct return corridors");if(c.mask!=0x8D5)rejected([&]{(void)f.flags.read(0x10);},"logical AF remains undefined");}
    {Case c(0x3F800000u,trace);c.m.cells.erase(c.pointer);c.m.cells.erase(c.pointer+1);c.run();c.normal(0xFFFFFFFFu);check(std::find(c.m.reads.begin(),c.m.reads.end(),c.pointer)==c.m.reads.end(),"normal high word skips genuinely missing low word");}
    {Case c(0x7FC00000u,trace);c.m.cells.erase(c.pointer);c.m.cells.erase(c.pointer+1);c.run();c.normal(2);}
    for(U residue=0;residue<16;++residue){Case c(0x7F800001u,trace,0x6000u+residue);c.run();c.normal(2);check(c.m.peek(c.q-12)==2,"NaN PUSH2 physically overwrites popped ESI save cell");}
    for(U alias:{0x5FF8u,0x5FF4u}){Case c(0,trace,0x6000u,alias);c.run();c.normal(0xFFFFFFFFu);check(c.m.peek(alias)==(alias==0x5FF8u?0x11223344u:0x55667788u),"physical input alias sees actual register PUSH before classification");}
    {Case c(0x3F800000u,trace);c.m.short_read=c.pointer+2;rejected([&]{c.run();},"short high-word source read rejects");check(c.cpu.reg(R::Esp).read()==c.q-12,"failed high read retains both actual PUSHes");}
    {Case c(0x3F800000u,trace,0x6000u,0x5FFCu);rejected([&]{c.run();},"aliased current return word is checked rather than replaced by issued metadata");check(c.cpu.reg(R::Eax).read()==0xFFFFFFFFu,"return mismatch retains completed source classification");}
    for(U prefix=0;prefix<4;++prefix){Case c(0,trace);c.m.failed=c.q-8;c.m.prefix=prefix;rejected([&]{c.run();},"physical EBP PUSH failure retains byte prefix");const auto expected=0x11223344u;for(U n=0;n<prefix;++n)check(c.m.cells[c.q-8+n]==std::uint8_t(expected>>(8*n)),"exact completed saved EBP prefix");}
    {Case c(0,trace);c.run();rejected([&]{c.run();},"closed issued classifier parent cannot be reused");}
}
}
int main(){using namespace classifier_fixture;try{for(bool t:{false,true})routes(t);check(coverage.size()==37,"all37 selected source rows reached");std::ofstream out("classifier-native-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"native classifier: "<<checks<<" checks passed; "<<coverage.size()<<" selected rows\n";return 0;}catch(const std::exception& e){std::cerr<<"native classifier after "<<checks<<": "<<e.what()<<'\n';return 1;}}
