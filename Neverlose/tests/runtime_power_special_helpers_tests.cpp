#include "fc/runtime_power_special_helpers.hpp"
#include "native_fmod_x87_fixture.hpp"
#include "native_pow_x87_fixture.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>

namespace power_special_test {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using F=fc::CandidateNativeFpField;using K=fc::CandidateNativeFpFieldKey;
using B=fc::CandidateNativeFpBytes;using I=fc::CandidateNativeFpInstruction;
using E=fc::CandidateNativeFpInstructionEffects;using Op=fc::CandidateNativeFpOpcode;
using View=fc::CandidateNativeFpReadView;
constexpr K cw{F::X87ControlWord,0},sw{F::X87StatusWord,0},tw{F::X87TagWord,0};
constexpr U all=0x8D5,logical=0x8C5;
std::size_t checks{};const char* stage="start";std::set<U> ordinary_rows,adversarial_rows;
struct Route{U entry;W x,y;};std::map<U,Route> routes,read_routes;
std::function<void(U,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&)> active;
void trace(U pc,auto& cpu,auto& fp,auto& flags){if(active)active(pc,cpu,fp,flags);}
void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool caught=false;try{fn();}catch(const fc::UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,why);}
B bits(W value,U count){B b{};b.size=std::uint8_t(count);for(U n=0;n<count;++n)b.bytes[n]=std::uint8_t(value>>(8*n));return b;}
W number(const B& b){W v=0;for(U n=0;n<b.size&&n<8;++n)v|=W(b.bytes[n])<<(8*n);return v;}
bool same(const B& x,const B& y){return x.size==y.size&&std::equal(x.bytes.begin(),x.bytes.begin()+x.size,y.bytes.begin());}
struct OriginRecord{U pc,fop;};
constexpr std::array<OriginRecord,64> origin_records{{
    {0x42049F69u,0x545u},
    {0x42049F6Eu,0x51Cu},
    {0x42049FC8u,0x545u},
    {0x42049FCBu,0x1EEu},
    {0x42049FCDu,0x2E9u},
    {0x42050E4Du,0x545u},
    {0x42050E52u,0x51Cu},
    {0x42050E60u,0x545u},
    {0x42050E65u,0x51Cu},
    {0x42050E6Du,0x545u},
    {0x42050E70u,0x5E1u},
    {0x42050E76u,0x5D9u},
    {0x42050E7Du,0x40Du},
    {0x42050E85u,0x555u},
    {0x42050E88u,0x51Cu},
    {0x42050E90u,0x545u},
    {0x42050E93u,0x2E9u},
    {0x42050EA8u,0x5D8u},
    {0x42050EB3u,0x545u},
    {0x42050EBBu,0x1E1u},
    {0x42050ECDu,0x1E8u},
    {0x42050ECFu,0x0D1u},
    {0x42050ED8u,0x5D9u},
    {0x42050EDAu,0x5D8u},
    {0x42050EDCu,0x505u},
    {0x42050EE7u,0x0D1u},
    {0x42050EEBu,0x5D9u},
    {0x42050EF9u,0x5D8u},
    {0x42050EFBu,0x1EEu},
    {0x42050F0Du,0x1E8u},
    {0x42050F0Fu,0x0D1u},
    {0x42050F18u,0x5D9u},
    {0x42050F1Au,0x5D8u},
    {0x42050F1Cu,0x1EEu},
    {0x42050F23u,0x0D1u},
    {0x42050F27u,0x5D9u},
    {0x42050F35u,0x5D8u},
    {0x42050F37u,0x505u},
    {0x42050F42u,0x5D8u},
    {0x42050F53u,0x1EEu},
    {0x42050F55u,0x545u},
    {0x42050F58u,0x0D1u},
    {0x42050F65u,0x0D9u},
    {0x42050F71u,0x5D8u},
    {0x42050F73u,0x1E8u},
    {0x42050F82u,0x545u},
    {0x42050F87u,0x51Cu},
    {0x42050F8Fu,0x1EEu},
    {0x42050F91u,0x545u},
    {0x42050F96u,0x0D1u},
    {0x42050FA1u,0x5D9u},
    {0x42050FA3u,0x5D8u},
    {0x42050FA5u,0x505u},
    {0x42050FB0u,0x1E0u},
    {0x42050FB4u,0x0D9u},
    {0x42050FC2u,0x5D8u},
    {0x42050FC4u,0x505u},
    {0x42050FCCu,0x5D8u},
    {0x42050FCEu,0x1E8u},
    {0x42050FD3u,0x518u},
    {0x4205153Au,0x545u},
    {0x4205153Du,0x1FCu},
    {0x4205153Fu,0x55Du},
    {0x42051542u,0x545u},
}};
const std::set<U> memory_input_sites{0x42049F55u,0x42049F69u,0x42049FAAu,0x42049FB3u,0x42049FC8u,0x42050E4Du,0x42050E60u,0x42050E6Du,0x42050E7Du,0x42050E90u,0x42050EB3u,0x42050EC2u,0x42050EC7u,0x42050EDCu,0x42050EF0u,0x42050F02u,0x42050F07u,0x42050F2Cu,0x42050F37u,0x42050F44u,0x42050F49u,0x42050F55u,0x42050F6Cu,0x42050F77u,0x42050F7Cu,0x42050F82u,0x42050F91u,0x42050FA5u,0x42050FC4u,0x42050FD0u};
std::optional<U> actual_token(U site,fc::CandidateNativeAbiState& cpu){switch(site){case 0x42049F69u:return cpu.reg(R::Ebp).read()+0x00000008u;case 0x42049F6Eu:return cpu.reg(R::Esp).read()+0x00000000u;case 0x42049FC8u:return cpu.reg(R::Ebp).read()+0x00000008u;case 0x42050E4Du:return cpu.reg(R::Ebp).read()+0x00000008u;case 0x42050E52u:return cpu.reg(R::Esp).read()+0x00000000u;case 0x42050E60u:return cpu.reg(R::Ebp).read()+0x00000008u;case 0x42050E65u:return cpu.reg(R::Esp).read()+0x00000000u;case 0x42050E6Du:return cpu.reg(R::Ebp).read()+0x00000008u;case 0x42050E7Du:return 0x420FD0B0u;case 0x42050E85u:return cpu.reg(R::Ebp).read()+0xFFFFFFF8u;case 0x42050E88u:return cpu.reg(R::Esp).read()+0x00000000u;case 0x42050E90u:return cpu.reg(R::Ebp).read()+0xFFFFFFF8u;case 0x42050EB3u:return cpu.reg(R::Ebp).read()+0x00000008u;case 0x42050EDCu:return 0x42166050u;case 0x42050F37u:return 0x42166050u;case 0x42050F55u:return cpu.reg(R::Ebp).read()+0x00000010u;case 0x42050F82u:return cpu.reg(R::Ebp).read()+0x00000010u;case 0x42050F87u:return cpu.reg(R::Esp).read()+0x00000000u;case 0x42050F91u:return cpu.reg(R::Ebp).read()+0x00000010u;case 0x42050FA5u:return 0x42166050u;case 0x42050FC4u:return 0x42166060u;case 0x42050FD3u:return cpu.reg(R::Eax).read()+0x00000000u;case 0x4205153Au:return cpu.reg(R::Ebp).read()+0x00000008u;case 0x4205153Fu:return cpu.reg(R::Ebp).read()+0xFFFFFFF8u;case 0x42051542u:return cpu.reg(R::Ebp).read()+0xFFFFFFF8u;default:return std::nullopt;}}
struct Memory final:fc::CandidateStorageEffects{
    struct Access{U site,address,count;bool write;std::vector<std::uint8_t> captured;};
    std::map<U,std::uint8_t> cells;std::vector<std::uint8_t> buffer;std::vector<Access> accesses;U site{};
    std::optional<U> failed_site,short_site;U prefix{};
    std::span<std::uint8_t> bind_bytes(U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no mutable special helper binding");}
    std::span<const std::uint8_t> read_bytes(U at,U count)override{buffer.clear();for(U n=0;n<count;++n){if(!cells.contains(at+n))throw fc::UnsupportedCandidateNativeAbiPath("unavailable special helper storage");buffer.push_back(cells.at(at+n));}accesses.push_back({site,at,count,false,buffer});return {buffer.data(),count-(short_site==site&&count?1u:0u)};}
    void write_bytes(U at,std::span<const std::uint8_t> b)override{accesses.push_back({site,at,U(b.size()),true,{b.begin(),b.end()}});for(U n=0;n<b.size();++n){if(failed_site==site&&prefix==n)throw fc::UnsupportedCandidateNativeAbiPath("authored special helper partial store");cells[at+n]=b[n];}}
    void put(U at,W value,U count=4){const auto b=bits(value,count);for(U n=0;n<count;++n)cells[at+n]=b.bytes[n];}
    W get(U at,U count=4)const{W v=0;for(U n=0;n<count;++n)v|=W(cells.at(at+n))<<(8*n);return v;}
    U allocate_41da7b7c(U)override{throw fc::UnsupportedCandidateNativeAbiPath("no special allocation");}
    void copy_4200c9a0(U,U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no special copy callback");}
    void dispose_41da7be5(U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no special free");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no special aligned free");}
};
struct AbiInputs final:fc::CandidateNativeAbiInputs{
    U queries{};
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase,U,U)override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("no special returned stack");}
    U register_after_call(fc::CandidateNativeCallPhase,R)override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("missing special returned GP");}
    U exception_chain_head_at_entry()override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("no special FS input");}
    U exception_chain_head_after_call(fc::CandidateNativeCallPhase)override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("no special returned FS");}
};
struct FpInputs final:fc::CandidateNativeFpInputs{
    U queries{};
    std::span<const std::uint8_t> bytes_at_entry(K,U,U)override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("unavailable unused special FP field");}
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase,K,U,U)override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("no special returned FP phase");}
};
struct Origins final:fc::RuntimePowerSpecialNativeOrigins{
    mutable std::vector<U> queries;std::optional<U> missing;bool mapped=true;
    fc::CandidateNativeFpInstructionOrigin value(U site)const{fc::CandidateNativeFpInstructionOrigin o{};if(!mapped)return o;const auto p=std::find_if(origin_records.begin(),origin_records.end(),[&](auto r){return r.pc==site;});if(p==origin_records.end())throw std::runtime_error("unexpected computational origin site");o.evidence_instruction=0xBAD00000;o.memory_token=0xBAD00004;o.virtual_instruction=0x75000000+(site&0xFFFF)*4;o.code_selector=std::uint16_t{0x33};o.data_selector=std::uint16_t{0x53};if(site==0x42050E7D||site==0x42050EDC||site==0x42050F37||site==0x42050FA5||site==0x42050FC4||site==0x42050FD3)o.data_selector=std::uint16_t{0x2B};o.x87_opcode=std::uint16_t(p->fop);return o;}
    fc::CandidateNativeFpInstructionOrigin origin_for_x87_instruction(U site)const override{queries.push_back(site);if(missing==site)throw fc::UnsupportedCandidateNativeAbiPath("missing reached special origin");return value(site);}
};
struct Numeric final:fc::CandidateNativeFpInstructionBackend{
    NativeFmodX87Fixture transfer;NativePowX87Fixture compare;std::vector<I> requests;
    std::function<void(const I&,const View&)> observe;
    E prepare_instruction(const I& i,const View& before)override{requests.push_back(i);if(observe)observe(i,before);switch(i.opcode){
        case Op::Fld1:case Op::FcomSt:case Op::FcompSt:case Op::Fucompp:case Op::FucomSt:case Op::Frndint:return compare.prepare_instruction(i,before);
        case Op::Fld64:case Op::Fst64:case Op::Fstp64:case Op::Fldz:case Op::Fabs:case Op::Fchs:case Op::Fmul64:case Op::FstpSt:case Op::FnstswAx:return transfer.prepare_instruction(i,before);
        default:throw fc::UnsupportedCandidateNativeAbiPath("opcode outside explicit special helper fixture router");}}
    U hardware()const{return transfer.instructions+compare.instructions;}
};
const std::array<K,25>& keys(){static const auto out=[] {std::array<K,25> v{};U n=0;for(F f:{F::X87ControlWord,F::X87StatusWord,F::X87TagWord})v[n++]={f,0};for(U k=0;k<8;++k)v[n++]={F::X87PhysicalRegister,std::uint8_t(k)};for(U k=0;k<8;++k)v[n++]={F::XmmRegister,std::uint8_t(k)};v[n++]={F::Mxcsr,0};for(F f:{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector,F::X87DataPointer,F::X87DataSelector})v[n++]={f,0};return v;}();return out;}
U width(K key){return key.field==F::X87PhysicalRegister?10u:key.field==F::XmmRegister?16u:key.field==F::Mxcsr||key.field==F::X87InstructionPointer||key.field==F::X87DataPointer?4u:2u;}
struct Case{
    Memory memory;AbiInputs abi;FpInputs inputs;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
    Numeric& numeric;Origins origins;fc::RuntimeMathRoundNativeOrigins round_origins;fc::RuntimePowerSpecialNativeComponents parts;
    U q,output=0x300000,entry{},initial_top{};W input_x{},input_y{};fc::CandidateNativeCallBoundary call{};bool adversarial=false;
    std::function<void(U)> on_row;std::function<void(const I&,const View&)> on_request;std::map<U,std::pair<U,U>> calls;
    explicit Case(Numeric& n,U residue=0,bool full_gp=true,U top=0):cpu(memory,{0xE0000,0x120000,"authored complete closed special stack"},abi,282),fp(inputs,282),flags(282),numeric(n),parts{numeric,origins,round_origins},q(0x100000+residue){
        if(full_gp)for(U k=0;k<8;++k)cpu.define_register(R(k),0xA0B00000+k);cpu.define_register(R::Esp,q);cpu.define_register(R::Ebp,0x119000);
        for(K key:keys()){B b{};b.size=std::uint8_t(width(key));for(U k=0;k<b.size;++k)b.bytes[k]=std::uint8_t(0x61+U(key.field)*7+k*13);fp.write_field(key,0,{b.bytes.data(),b.size});}
        initial_top=top;set(cw,0x37F,2);set(sw,top<<11,2);set(tw,0xFFFF,2);set({F::Mxcsr,0},0x1F80,4);flags.apply({all,0x895,0});
        for(U p=q-160;p<q+64;++p)memory.cells[p]=0xA5;memory.put(output,0xA5A5A5A5A5A5A5A5ULL,8);
        memory.put(0x42166050,0x7FF0000000000000ULL,8);memory.put(0x42166060,0x8000000000000000ULL,8);memory.put(0x420FD0B0,0x3FE0000000000000ULL,8);
        constexpr std::array<U,4> sites{0x4205153A,0x4205153D,0x4205153F,0x42051542};for(U k=0;k<4;++k)round_origins.instructions[k]=origins.value(sites[k]);
    }
    void set(K key,W v,U count){const auto b=bits(v,count);fp.write_field(key,0,{b.bytes.data(),count});}
    void prepare(W x,W y=0){input_x=x;input_y=y;memory.put(q,x,8);memory.put(q+8,y,8);memory.put(q+16,output);call=cpu.begin_call(0x76001000,5);memory.accesses.clear();numeric.requests.clear();origins.queries.clear();}
    void run(U entry,bool traced=true);void normal(){check(cpu.reg(R::Esp).read()==q&&cpu.reg(R::Ebp).read()==0x119000,"physical plainRET and savedEBP restore with caller-owned formals");check(memory.get(call.entry_esp)==call.return_eip,"helper consumes its actual caller return cell");check(abi.queries==0&&inputs.queries==0,"closed source uses no opaque GP/stack/FS/FP phase fallback");check((number(fp.read_field(sw,0,2))&0x3800)==W(initial_top<<11)&&number(fp.read_field(tw,0,2))==0xFFFF,"normal helper preserves caller x87 depth and owns every real pop");}
    std::array<B,25> snapshot(){std::array<B,25> out{};for(U k=0;k<25;++k)out[k]=fp.read_field(keys()[k],0,width(keys()[k]));return out;}
    void unchanged(const std::array<B,25>& old){const auto now=snapshot();for(U k=0;k<25;++k)check(same(old[k],now[k]),"failure/pending retains every prior FP field");}
};
}
namespace fc {
void classify_power_input_traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimePowerSpecialNativeComponents&);
void classify_power_exponent_traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimePowerSpecialNativeComponents&);
void evaluate_power_special_traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimePowerSpecialNativeComponents&);
}
#define FC_RUNTIME_POWER_SPECIAL_TRACE(pc,cpu,fp,flags) (::power_special_test::trace(pc,cpu,fp,flags))
#define classify_runtime_power_input_42049f50_ordinary classify_power_input_traced
#define classify_runtime_power_exponent_42050e46_ordinary classify_power_exponent_traced
#define evaluate_runtime_power_special_42050eae_ordinary evaluate_power_special_traced
#include "../src/runtime_power_special_helpers.cpp"
#undef evaluate_runtime_power_special_42050eae_ordinary
#undef classify_runtime_power_exponent_42050e46_ordinary
#undef classify_runtime_power_input_42049f50_ordinary
#undef FC_RUNTIME_POWER_SPECIAL_TRACE

namespace power_special_test {
void Case::run(U entry_pc,bool traced){
    entry=entry_pc;
    numeric.observe=[this](const I& i,const View& before){memory.site=i.origin.evidence_instruction;check(i.origin.memory_token==actual_token(i.origin.evidence_instruction,cpu),"each reached FP operation owns its exact current SS/DS token or no register token");if(i.opcode!=Op::FnstswAx){const auto want=origins.value(i.origin.evidence_instruction);check(i.origin.virtual_instruction==want.virtual_instruction&&i.origin.code_selector==want.code_selector&&i.origin.x87_opcode==want.x87_opcode&&i.origin.data_selector==want.data_selector,"each reached computation retains its own genuine virtual code origin");}if(on_request)on_request(i,before);};
    active=[this](U pc,auto&,auto&,auto&){(adversarial?adversarial_rows:ordinary_rows).insert(pc);memory.site=pc;for(U call_site:{0x42049F71u,0x42050E55u,0x42050E68u,0x42050E8Bu,0x42050F8Au}){if(pc==call_site)calls[call_site]={cpu.reg(R::Esp).read(),cpu.reg(R::Ebp).read()};if(pc==call_site+5&&calls.contains(call_site)){const auto [outgoing,bp]=calls.at(call_site);check(cpu.reg(R::Esp).read()==outgoing&&cpu.reg(R::Ebp).read()==bp,"actual nested source child owns plainRET and savedEBP before caller POP cleanup");check(memory.get(outgoing-4)==call_site+5,"real nested CALL word survives child source frame and locals");}}if(on_row)on_row(pc);};
    try{if(entry_pc==0x42049F50){if(traced)fc::classify_power_input_traced(call,cpu,fp,flags,parts);else fc::classify_runtime_power_input_42049f50_ordinary(call,cpu,fp,flags,parts);}else if(entry_pc==0x42050E46){if(traced)fc::classify_power_exponent_traced(call,cpu,fp,flags,parts);else fc::classify_runtime_power_exponent_42050e46_ordinary(call,cpu,fp,flags,parts);}else{if(traced)fc::evaluate_power_special_traced(call,cpu,fp,flags,parts);else fc::evaluate_runtime_power_special_42050eae_ordinary(call,cpu,fp,flags,parts);}}catch(...){active={};numeric.observe={};throw;}active={};numeric.observe={};
    std::vector<U> expected_queries;for(const I& i:numeric.requests)if(i.opcode!=Op::FnstswAx&&!(i.origin.evidence_instruction>=0x42051533&&i.origin.evidence_instruction<=0x42051546)){expected_queries.push_back(i.origin.evidence_instruction);routes.try_emplace(i.origin.evidence_instruction,Route{entry,input_x,input_y});}check(origins.queries==expected_queries,"only actual reached direct computational sites query origins; status and oldRound never prefill providers");for(const auto& access:memory.accesses)if(!access.write&&memory_input_sites.contains(access.site))read_routes.try_emplace(access.site,Route{entry,input_x,input_y});
}
void flags(Case& c,U value,bool af_defined){check(c.flags.read(af_defined?all:logical)==value,"literal returned six-flag state including source parity/sign");if(!af_defined)rejected([&]{(void)c.flags.read(0x10);},"logical AF remains unavailable");}
void classifications(Numeric& n){
    struct Row{W input;U code,condition;bool af;};constexpr Row rows[]{
        {0,0x40,0x44,false},{0x8000000000000000ULL,0x20,0x80,false},{1,0x80,0x44,false},{0x8000000000000001ULL,0x10,0x84,false},
        {0x3FF0000000000000ULL,0x100,0x44,false},{0xBFF0000000000000ULL,8,0x80,false},{0x7FEFFFFFFFFFFFFFULL,0x100,0x44,false},
        {0x7FF0000000000000ULL,0x200,0x44,true},{0xFFF0000000000000ULL,4,0x44,true},{0x7FF8000000000001ULL,2,0x44,true},{0xFFF8000000000001ULL,2,0x44,true},{0x7FF0000000000001ULL,2,0x44,true}};
    for(bool traced:{false,true})for(U residue=0;residue<16;++residue)for(const auto& r:rows){Case c(n,residue,true,residue&7);c.prepare(r.input);c.run(0x42049F50,traced);c.normal();check(c.cpu.reg(R::Eax).read()==r.code,"ordinary masked classification sign/type literal (SNaN quiets before child)");flags(c,r.condition,r.af);check(c.memory.get(c.q,8)==r.input,"classification preserves its original binary64 formal");for(R reg:{R::Ebx,R::Esi,R::Edi})check(c.cpu.reg(reg).read()==0xA0B00000+U(reg),"classifier preserves nonvolatile GP source bits");}
}
void parities(Numeric& n){
    constexpr std::array<std::pair<W,U>,18> rows{{{0,2},{0x8000000000000000ULL,2},{1,0},{0x8000000000000001ULL,0},{0x3FF0000000000000ULL,1},{0xBFF0000000000000ULL,1},{0x4000000000000000ULL,2},{0xC000000000000000ULL,2},{0x4008000000000000ULL,1},{0xC008000000000000ULL,1},{0x3FE0000000000000ULL,0},{0xBFE0000000000000ULL,0},{0x3FF8000000000000ULL,0},{0x4330000000000001ULL,1},{0x4340000000000000ULL,2},{0x7FF0000000000000ULL,2},{0xFFF0000000000000ULL,2},{0x7FF8000000000001ULL,0}}};
    for(bool traced:{false,true})for(U residue=0;residue<16;++residue)for(auto [value,result]:rows){Case c(n,residue);c.prepare(value);c.run(0x42050E46,traced);c.normal();check(c.cpu.reg(R::Eax).read()==result,"real nested classifier/round parity literal");flags(c,result==0?0x44:0,result==1);check(c.memory.get(c.q,8)==value,"parity keeps caller formal while owning nested scratch and cleanup");}
}
void special_values(Numeric& n){
    struct Row{W x,y,result;bool written;};constexpr W inf=0x7FF0000000000000ULL,ninf=0xFFF0000000000000ULL,one=0x3FF0000000000000ULL,zero=0,nz=0x8000000000000000ULL;
    constexpr Row rows[]{
        {0x3FE0000000000000ULL,inf,zero,true},{0x4000000000000000ULL,inf,inf,true},{0xC000000000000000ULL,inf,inf,true},{one,inf,one,true},{0xBFF0000000000000ULL,inf,one,true},{zero,inf,zero,true},{inf,inf,inf,true},
        {0x3FE0000000000000ULL,ninf,inf,true},{0x4000000000000000ULL,ninf,zero,true},{one,ninf,one,true},{zero,ninf,inf,true},{inf,ninf,zero,true},
        {inf,0x4008000000000000ULL,inf,true},{inf,0xC008000000000000ULL,zero,true},{inf,zero,one,true},{inf,nz,one,true},
        {ninf,0x4008000000000000ULL,ninf,true},{ninf,0x4000000000000000ULL,inf,true},{ninf,0xC008000000000000ULL,nz,true},{ninf,0xC000000000000000ULL,zero,true},{ninf,zero,one,true},{ninf,0x3FE0000000000000ULL,inf,true},{ninf,0xBFE0000000000000ULL,zero,true},
        {0x7FF8000000000001ULL,inf,one,true},{inf,0x7FF8000000000001ULL,one,true},{ninf,0x7FF8000000000001ULL,one,true},
        {0x4000000000000000ULL,0x4008000000000000ULL,0,false},{0x7FF8000000000001ULL,one,0,false},{one,0x7FF8000000000001ULL,0,false}};
    for(bool traced:{false,true})for(U residue=0;residue<16;++residue)for(const auto& r:rows){Case c(n,residue);c.prepare(r.x,r.y);c.run(0x42050EAE,traced);c.normal();check(c.cpu.reg(R::Eax).read()==0,"special source keeps actual zero return rather than synthesizing its output pointer");check(c.memory.get(c.output,8)==(r.written?r.result:0xA5A5A5A5A5A5A5A5ULL),"literal special result or exact nonpublication");check(c.memory.get(c.q,8)==r.x&&c.memory.get(c.q+8,8)==r.y,"special helper retains both actual caller binary64 formals");flags(c,0x44,false);if(r.written){const auto p=std::find_if(n.requests.rbegin(),n.requests.rend(),[](const I& i){return i.opcode==Op::Fstp64;});check(p!=n.requests.rend()&&p->origin.evidence_instruction==0x42050FD3&&p->origin.memory_token==c.output&&p->origin.data_selector==std::uint16_t{0x2B},"final store uses current DS output pointer outside stack envelope");}}
}
void preliminary_boundaries(Numeric& n){
    {Case c(n,0,false);c.prepare(0x3FF0000000000000ULL);c.run(0x42049F50);c.normal();check(c.cpu.reg(R::Eax).read()==0x100,"MOV EDI,EDI never consumes unavailable EDI");for(R r:{R::Ebx,R::Esi,R::Edi})rejected([&]{(void)c.cpu.reg(r).read();},"unconsumed preserved nonvolatile remains unavailable");}
    {Case c(n);c.set(cw,0x17F,2);c.prepare(1);const U before=n.hardware();c.run(0x42049F50);c.normal();check(c.cpu.reg(R::Eax).read()==0x80&&n.hardware()==before&&c.origins.queries.empty(),"reservedPC01 remains unconsumed on integer-only denormal classification, never host arithmetic");check(number(c.fp.read_field(cw,0,2))==0x17F,"integer path transports actual reservedPC image unchanged");}
    {Case c(n);c.adversarial=true;c.on_row=[&](U pc){if(pc==0x42049F78)c.cpu.define_register(R::Eax,4);};c.prepare(0x7FF8000000000001ULL);c.run(0x42049F50);c.normal();check(c.cpu.reg(R::Eax).read()==1,"explicit adversarial post-real-child classifier4 corridor, not ordinary SNaN semantics");}
    for(U entry:{0x42049F50u,0x42050E46u,0x42050EAEu}){Case c(n);c.set(cw,0x37E,2);c.set(sw,0x8081,2);c.prepare(0x3FF0000000000000ULL,0x7FF0000000000000ULL);const auto old=c.snapshot();const U before=n.hardware();rejected([&]{c.run(entry);},"prior pending delivery keeps integer/frame prefix and prevents native continuation");check(n.hardware()==before&&c.cpu.reg(R::Ebp).read()==c.q-8&&c.cpu.reg(R::Esp).read()<c.q,"pending path has actual source frame and no fabricated RET");c.unchanged(old);check(c.memory.get(c.output,8)==0xA5A5A5A5A5A5A5A5ULL,"pending path cannot publish special output");}
}

std::array<int,6> condition_bits(fc::CandidateNativeConditionState& f){std::array<int,6> out{};constexpr std::array<U,6> mask{1,4,0x10,0x40,0x80,0x800};for(U k=0;k<6;++k){try{out[k]=f.read(mask[k])?1:0;}catch(const fc::UnsupportedCandidateNativeAbiPath&){out[k]=-1;}}return out;}
void widths_and_current_frames(Numeric& n){
    {Case c(n,0,false);bool saw=false;c.on_row=[&](U pc){if(pc==0x42049FD1){saw=true;rejected([&]{(void)c.cpu.reg(R::Eax).read_masked(0xFFFF0000);},"FNSTSW replaces onlyAX and preserves unavailable oldEAXhigh16");}};c.prepare(0x3FF0000000000000ULL);c.run(0x42049F50);c.normal();check(saw,"partialAX liveness case reaches actual status producer and maskedAH consumer");}
    for(bool negative:{false,true}){Case c(n,0,false);const auto unavailable=c.cpu.reg(R::Ecx);c.adversarial=true;c.on_row=[&](U pc){if(pc==0x42049FBB)c.cpu.reg(R::Ecx)=unavailable;if(pc==0x42049FBD){check(c.cpu.reg(R::Ecx).read()==(negative?0xFFFFFFFFu:0u),"SBB self consumesCF and need not resolve old same-register data");check(c.flags.read(all)==(negative?0x95u:0x44u),"NEG/SBB self exact six flags includingAF/CF/SF");}};c.prepare(negative?0x8000000000000001ULL:1);c.run(0x42049F50);c.normal();}
    {Case c(n);c.adversarial=true;c.on_row=[&](U pc){if(pc==0x42049F78)c.cpu.define_register(R::Eax,4);if(pc==0x42049F89)c.flags.apply({1,1,0});};c.prepare(0x7FF8000000000001ULL);c.run(0x42049F50);c.normal();check(c.cpu.reg(R::Eax).read()==1&&c.flags.read(all)==1,"adversarial preINC carry1 is preserved while all other arithmetic flags become literal0");}
    {Case c(n,0,false);c.prepare(0x7FF0000000000000ULL);const U before=n.hardware();rejected([&]{c.run(0x42049F50);},"special classification PUSH ECX requires its preserved unknown high16");check(c.cpu.reg(R::Esp).read()==c.q-8&&n.hardware()==before+1&&n.requests.size()==1,"failed PUSH retains committed initialFLD and actual prologue only");}
    {Case c(n,0,false);c.prepare(0x3FF0000000000000ULL);const U before=n.hardware();rejected([&]{c.run(0x42050E46);},"parity initial PUSHECX fails without a guessed incoming register");check(c.cpu.reg(R::Esp).read()==c.q-8&&n.hardware()==before&&c.origins.queries.empty(),"early push failure cannot query origins/round or execute hardware");}
    {Case c(n,0,false);c.cpu.define_register(R::Ecx,0x12345678);const auto unavailable=c.cpu.reg(R::Edx);c.adversarial=true;c.on_row=[&](U pc){if(pc==0x42050E68)c.cpu.reg(R::Ecx)=unavailable;};c.prepare(0x4008000000000000ULL);rejected([&]{c.run(0x42050E46);},"actual reached Round PUSHECX failure precedes every oldRound FP request");check(c.cpu.reg(R::Esp).read()==c.q-32&&std::none_of(n.requests.begin(),n.requests.end(),[](const I& i){return i.origin.evidence_instruction>=0x42051533&&i.origin.evidence_instruction<=0x42051546;}),"nested source owns exactCALL/PUSHEBP prefix without Round-origin/numeric fallback");}
    {Case c(n);c.adversarial=true;c.on_row=[&](U pc){if(pc==0x42049F55){c.cpu.define_register(R::Ebp,0x110000);c.memory.put(0x110008,0xBFF0000000000000ULL,8);}};c.prepare(0x3FF0000000000000ULL);c.run(0x42049F50);c.normal();check(c.cpu.reg(R::Eax).read()==8&&std::any_of(n.requests.begin(),n.requests.end(),[](const I& i){return i.origin.evidence_instruction==0x42049FC8&&i.origin.memory_token==0x110008u;}),"authored currentEBP redirect changes live formal capture without changing physical POP epilogue");}
    {Case c(n);c.adversarial=true;c.on_row=[&](U pc){if(pc==0x42050EAA){c.cpu.define_register(R::Ebp,0x110000);c.memory.put(0x110000,0x11223344);c.memory.put(0x110004,c.call.return_eip);}};c.prepare(1);c.run(0x42050E46);check(c.cpu.reg(R::Esp).read()==0x110008&&c.cpu.reg(R::Ebp).read()==0x11223344&&c.cpu.reg(R::Eax).read()==0,"LEAVE/RET uses current physical frame, savedEBP and real return cell rather than entry fallbacks");}
    {Case c(n);c.memory.put(0x310000,0xB6B6B6B6B6B6B6B6ULL,8);c.adversarial=true;c.on_row=[&](U pc){if(pc==0x42050FD3)c.cpu.define_register(R::Eax,0x310000);};c.prepare(0xFFF0000000000000ULL,0x4008000000000000ULL);c.run(0x42050EAE);c.normal();check(c.memory.get(c.output,8)==0xA5A5A5A5A5A5A5A5ULL&&c.memory.get(0x310000,8)==0xFFF0000000000000ULL,"final output uses current returned EAX DS pointer, never cached formal/B");check(n.requests.back().origin.memory_token==0x310000u&&n.requests.back().origin.data_selector==std::uint16_t{0x2B},"redirected output retains genuine DS metadata and actual current token");}
    for(U alias:{0u,8u}){Case c(n);c.output=c.q+alias;c.prepare(0x4000000000000000ULL,0x7FF0000000000000ULL);c.run(0x42050EAE);c.normal();check(c.memory.get(c.q+alias,8)==0x7FF0000000000000ULL,"caller output/formal alias commits actualsource result after inputs are consumed");}
    {Case c(n);c.output=c.q-4;c.prepare(0x4000000000000000ULL,0x7FF0000000000000ULL);rejected([&]{c.run(0x42050EAE);},"output alias that overwrites actual return word cannot fabricate a normal RET");check(c.memory.get(c.output,8)==0x7FF0000000000000ULL&&c.cpu.reg(R::Esp).read()==c.q-4&&c.cpu.reg(R::Ebp).read()==0x119000,"badRET retains committed output/pop/restoredEBP prefixes");check(number(c.fp.read_field(tw,0,2))==0xFFFF,"output FSTP commits real pop before later RET-word failure");}
}
void origins_and_failures(Numeric& n){
    for(bool special:{false,true}){Case c(n);c.origins.mapped=false;c.prepare(special?0x3FE0000000000000ULL:0x3FF0000000000000ULL,0x7FF0000000000000ULL);c.run(special?0x42050EAE:0x42049F50);c.normal();for(F field:{F::X87InstructionPointer,F::X87InstructionSelector,F::X87Opcode,F::X87DataSelector})rejected([&]{(void)c.fp.read_field({field,0},0,field==F::X87InstructionPointer?4u:2u);},"missing genuine computational metadata stays unbound with no evidence/host fallback");}
    const auto successful_routes=routes;check(successful_routes.size()==60,"ordinary routes reach every direct60 computational site before injection");
    for(const auto& [site,route]:successful_routes){Case c(n);c.origins.missing=site;c.prepare(route.x,route.y);std::optional<std::array<B,25>> old;std::map<U,std::uint8_t> old_memory;std::array<int,6> old_flags{};c.on_row=[&](U pc){if(pc==site){old=c.snapshot();old_memory=c.memory.cells;old_flags=condition_bits(c.flags);}};rejected([&]{c.run(route.entry);},"each reached missing origin fails at its actual source instruction");check(old.has_value()&&!c.origins.queries.empty()&&c.origins.queries.back()==site,"origin failure occurs lazily at selected site, no other-origin fallback");c.unchanged(*old);check(c.memory.cells==old_memory&&condition_bits(c.flags)==old_flags,"metadata failure retains exact prior memory/condition prefix without issuing operation");}
    struct Store{U site,entry;W x,y,result;};constexpr Store stores[]{
        {0x42049F6E,0x42049F50,0x7FF0000000000000ULL,0,0x7FF0000000000000ULL},
        {0x42050E52,0x42050E46,0x4008000000000000ULL,0,0x4008000000000000ULL},
        {0x42050E65,0x42050E46,0x4008000000000000ULL,0,0x4008000000000000ULL},
        {0x42050E85,0x42050E46,0x4008000000000000ULL,0,0x3FF8000000000000ULL},
        {0x42050E88,0x42050E46,0x4008000000000000ULL,0,0x3FF8000000000000ULL},
        {0x42050F87,0x42050EAE,0xFFF0000000000000ULL,0x4008000000000000ULL,0x4008000000000000ULL},
        {0x42050FD3,0x42050EAE,0xFFF0000000000000ULL,0x4008000000000000ULL,0xFFF0000000000000ULL},
        {0x4205153F,0x42050E46,0x4008000000000000ULL,0,0x4008000000000000ULL}};
    for(const auto& store:stores)for(U prefix=0;prefix<8;++prefix){Case c(n);c.prepare(store.x,store.y);c.memory.failed_site=store.site;c.memory.prefix=prefix;std::optional<std::array<B,25>> old;std::array<std::uint8_t,8> previous{};U target=0;std::array<int,6> old_flags{};c.on_request=[&](const I& i,const View&){if(i.origin.evidence_instruction==store.site){old=c.snapshot();target=*i.origin.memory_token;for(U k=0;k<8;++k)previous[k]=c.memory.cells.at(target+k);old_flags=condition_bits(c.flags);}};rejected([&]{c.run(store.entry);},"all eightbyte store prefixes stop before FP commit/pop or cleanup");check(old.has_value(),"each prefix case reaches its exact FST/FSTP producer");c.unchanged(*old);const auto wanted=bits(store.result,8);for(U k=0;k<8;++k)check(c.memory.cells.at(target+k)==(k<prefix?wanted.bytes[k]:previous[k]),"partial numeric store retains exact completedbytes and old suffix");check(condition_bits(c.flags)==old_flags,"failed FP-store memory publication cannot alter integer condition prefix");}
    for(U entry:{0x42049F50u,0x42050E46u,0x42050EAEu})for(U prefix=0;prefix<4;++prefix){Case c(n);c.prepare(0x4008000000000000ULL,0x7FF0000000000000ULL);const U site=entry==0x42049F50?0x42049F52u:entry==0x42050E46?0x42050E48u:0x42050EB0u;c.memory.failed_site=site;c.memory.prefix=prefix;const U before=n.hardware();rejected([&]{c.run(entry);},"actual prologue PUSH retains a failed DWORD-prefix without creating a frame");const auto wanted=bits(0x119000,4);for(U k=0;k<4;++k)check(c.memory.cells.at(c.q-8+k)==(k<prefix?wanted.bytes[k]:0xA5),"PUSH savedEBP exact completed byte prefix");check(n.hardware()==before&&c.origins.queries.empty(),"failed prologue cannot reach computational origin or numeric callback");check(c.cpu.reg(R::Esp).read()==c.call.entry_esp&&c.cpu.reg(R::Ebp).read()==0x119000,"failed savedEBP PUSH retains actual pre-store ESP/EBP state");}
}

void captures_and_returns(Numeric& n){
    const auto successful_reads=read_routes;check(successful_reads.size()==memory_input_sites.size(),"ordinary source inputs reach every selected explicit memory-read site");
    for(const auto& [site,route]:successful_reads){Case c(n);c.prepare(route.x,route.y);c.memory.short_site=site;std::optional<std::array<B,25>> old;std::map<U,std::uint8_t> old_memory;std::array<int,6> old_flags{};c.on_row=[&](U pc){if(pc==site){old=c.snapshot();old_memory=c.memory.cells;old_flags=condition_bits(c.flags);}};rejected([&]{c.run(route.entry);},"every direct integer/FP memory capture rejects its own short extent");check(old.has_value(),"short input is rejected only at the reached selected source site");c.unchanged(*old);check(c.memory.cells==old_memory&&condition_bits(c.flags)==old_flags,"short capture cannot publish operation data/flags or erase earlier prefix");}
    struct Return{U entry,pc;W x,y;U eax;};constexpr Return returns[]{
        {0x42049F50,0x42049FF3,0x3FF0000000000000ULL,0,0x100},
        {0x42050E46,0x42050EA7,0x4008000000000000ULL,0,1},
        {0x42050EAE,0x42050FD8,0xFFF0000000000000ULL,0x4008000000000000ULL,0}};
    for(const auto& r:returns)for(bool corrupt:{false,true}){Case c(n);c.prepare(r.x,r.y);std::optional<std::array<B,25>> old;U hardware=0;c.on_row=[&](U pc){if(pc==r.pc){old=c.snapshot();hardware=n.hardware();if(corrupt)c.memory.put(c.call.entry_esp,0xDEADBEEF);else c.memory.short_site=pc;}};rejected([&]{c.run(r.entry);},"each ordinary entry checks its real current return cell after completed body");check(old.has_value()&&c.cpu.reg(R::Esp).read()==c.call.entry_esp&&c.cpu.reg(R::Ebp).read()==0x119000&&c.cpu.reg(R::Eax).read()==r.eax,"failed RET preserves current GP/ESP and completed body results");check(n.hardware()==hardware,"RET failure invokes no later numeric instruction or guessed continuation");c.unchanged(*old);}
    for(const auto& r:returns){Case c(n);c.prepare(r.x,r.y);const U pop=r.pc-1;c.memory.short_site=pop;rejected([&]{c.run(r.entry);},"short savedEBP POP/LEAVE cell preserves physical epilogue prefix");check(c.cpu.reg(R::Esp).read()==c.q-8&&c.cpu.reg(R::Ebp).read()==c.q-8,"short epilogue cannot fabricate savedEBP or consume the RET cell");}
}

void control_matrix(Numeric& n){
    constexpr std::array<std::pair<W,U>,4> data{{{0x4008000000000000ULL,1},{0xC008000000000000ULL,1},{0x4000000000000000ULL,2},{0x3FF8000000000000ULL,0}}};
    for(U pc:{0u,2u,3u})for(U rc=0;rc<4;++rc)for(const auto& [value,result]:data){Case c(n);const U control=0x7F|(pc<<8)|(rc<<10);c.set(cw,control,2);c.prepare(value);c.run(0x42050E46);c.normal();check(c.cpu.reg(R::Eax).read()==result&&number(c.fp.read_field(cw,0,2))==control,"parity uses current supportedPC/RC with real Round and no control reset");}
}

void coverage(){
    const std::set<U> expected{
        0x42049F50u,0x42049F52u,0x42049F53u,0x42049F55u,0x42049F59u,0x42049F5Eu,0x42049F61u,0x42049F64u,0x42049F67u,0x42049F69u,0x42049F6Cu,0x42049F6Du,0x42049F6Eu,0x42049F71u,0x42049F76u,0x42049F77u,0x42049F78u,0x42049F7Bu,0x42049F7Du,0x42049F80u,0x42049F82u,0x42049F85u,0x42049F87u,0x42049F89u,0x42049F8Au,0x42049F8Bu,0x42049F8Cu,0x42049F8Eu,0x42049F90u,0x42049F92u,0x42049F93u,0x42049F94u,0x42049F95u,0x42049F9Au,0x42049F9Bu,0x42049F9Cu,0x42049F9Fu,0x42049FA5u,0x42049FA8u,0x42049FAAu,0x42049FB1u,0x42049FB3u,0x42049FB7u,0x42049FB9u,0x42049FBBu,0x42049FBDu,0x42049FC0u,0x42049FC6u,0x42049FC7u,0x42049FC8u,0x42049FCBu,0x42049FCDu,0x42049FCFu,0x42049FD1u,0x42049FD4u,0x42049FD6u,0x42049FD8u,0x42049FDAu,0x42049FDDu,0x42049FE0u,0x42049FE1u,0x42049FE2u,0x42049FE4u,0x42049FE6u,0x42049FECu,0x42049FF2u,0x42049FF3u,0x42050E46u,0x42050E48u,0x42050E49u,0x42050E4Bu,0x42050E4Cu,0x42050E4Du,0x42050E50u,0x42050E51u,0x42050E52u,0x42050E55u,0x42050E5Au,0x42050E5Bu,0x42050E5Cu,0x42050E5Eu,0x42050E60u,0x42050E63u,0x42050E64u,0x42050E65u,0x42050E68u,0x42050E6Du,0x42050E70u,0x42050E72u,0x42050E74u,0x42050E75u,0x42050E76u,0x42050E78u,0x42050E7Bu,0x42050E7Du,0x42050E83u,0x42050E84u,0x42050E85u,0x42050E88u,0x42050E8Bu,0x42050E90u,0x42050E93u,0x42050E95u,0x42050E97u,0x42050E98u,0x42050E99u,0x42050E9Cu,0x42050E9Eu,0x42050EA0u,0x42050EA1u,0x42050EA2u,0x42050EA3u,0x42050EA5u,0x42050EA6u,0x42050EA7u,0x42050EA8u,0x42050EAAu,0x42050EACu,0x42050EADu,0x42050EAEu,0x42050EB0u,0x42050EB1u,0x42050EB3u,0x42050EB6u,0x42050EBBu,0x42050EBDu,0x42050EC2u,0x42050EC5u,0x42050EC7u,0x42050ECBu,0x42050ECDu,0x42050ECFu,0x42050ED1u,0x42050ED3u,0x42050ED6u,0x42050ED8u,0x42050EDAu,0x42050EDCu,0x42050EE2u,0x42050EE7u,0x42050EE9u,0x42050EEBu,0x42050EEDu,0x42050EF0u,0x42050EF3u,0x42050EF9u,0x42050EFBu,0x42050EFDu,0x42050F02u,0x42050F05u,0x42050F07u,0x42050F0Bu,0x42050F0Du,0x42050F0Fu,0x42050F11u,0x42050F13u,0x42050F16u,0x42050F18u,0x42050F1Au,0x42050F1Cu,0x42050F1Eu,0x42050F23u,0x42050F25u,0x42050F27u,0x42050F29u,0x42050F2Cu,0x42050F2Fu,0x42050F35u,0x42050F37u,0x42050F3Du,0x42050F42u,0x42050F44u,0x42050F47u,0x42050F49u,0x42050F4Du,0x42050F53u,0x42050F55u,0x42050F58u,0x42050F5Au,0x42050F5Cu,0x42050F5Fu,0x42050F65u,0x42050F67u,0x42050F69u,0x42050F6Cu,0x42050F6Fu,0x42050F71u,0x42050F73u,0x42050F75u,0x42050F77u,0x42050F7Au,0x42050F7Cu,0x42050F80u,0x42050F82u,0x42050F85u,0x42050F86u,0x42050F87u,0x42050F8Au,0x42050F8Fu,0x42050F91u,0x42050F94u,0x42050F95u,0x42050F96u,0x42050F98u,0x42050F9Au,0x42050F9Cu,0x42050F9Fu,0x42050FA1u,0x42050FA3u,0x42050FA5u,0x42050FABu,0x42050FAEu,0x42050FB0u,0x42050FB2u,0x42050FB4u,0x42050FB6u,0x42050FB8u,0x42050FBBu,0x42050FBDu,0x42050FC0u,0x42050FC2u,0x42050FC4u,0x42050FCAu,0x42050FCCu,0x42050FCEu,0x42050FD0u,0x42050FD3u,0x42050FD5u,0x42050FD7u,0x42050FD8u
    };
    auto union_rows=ordinary_rows;union_rows.insert(adversarial_rows.begin(),adversarial_rows.end());if(union_rows!=expected){std::cerr<<"missing new special rows:";for(U pc:expected)if(!union_rows.contains(pc))std::cerr<<' '<<std::hex<<pc;std::cerr<<std::dec<<'\n';}check(union_rows==expected,"new230-row source trace union equals static selected rows; adversarial additions separately identified");}
}
int main(){using namespace power_special_test;try{Numeric numeric;stage="classifications";classifications(numeric);stage="parities";parities(numeric);stage="special values";special_values(numeric);check(ordinary_rows.size()==226,"ordinary successful input corpus reaches exactly226 new rows before any adversarial mutation");stage="boundaries";preliminary_boundaries(numeric);stage="widths/current frames";widths_and_current_frames(numeric);stage="origins/failures";origins_and_failures(numeric);stage="captures/returns";captures_and_returns(numeric);stage="controls";control_matrix(numeric);stage="coverage";coverage();std::cout<<"power special helpers: "<<checks<<" checks passed; new230 rows (ordinary "<<ordinary_rows.size()<<", adversarial union "<<adversarial_rows.size()<<", additional4); native requested "<<numeric.hardware()<<"; separate admissions "<<numeric.compare.profile.admission_instructions<<'\n';return 0;}catch(const std::exception& e){std::cerr<<"power special "<<stage<<" after "<<checks<<": "<<e.what()<<'\n';return 1;}}
