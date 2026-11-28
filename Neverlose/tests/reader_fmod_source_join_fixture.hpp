#pragma once
#pragma push_macro("main")
#undef main
#define main unused_reader_fmod_compatibility_suite
#include "target_feedback_reader_native_tests.cpp"
#undef main
#pragma pop_macro("main")
#include "reader_fmod_policy_fixture.hpp"
#include "native_fmod_source_join_fixture.hpp"
#include "native_fmod_x87_fixture.hpp"
#include "native_cmpeqps_fixture.hpp"
#include "native_packed_add_sub_fixture.hpp"
#include "native_scalar_min_max_fixture.hpp"

namespace reader_fmod_join {
using namespace reader_native_fixture;
using Bytes=fc::CandidateNativeFpBytes;using Request=fc::CandidateNativeFpInstruction;
inline std::size_t checks{};inline std::set<U> reader_sites,reader_stores;
inline void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool caught=false;try{fn();}catch(const std::exception&){caught=true;}check(caught,why);}
inline const std::vector<Key>& keys(){static const auto value=[] {std::vector<Key> result{{Field::X87ControlWord,0},{Field::X87StatusWord,0},{Field::X87TagWord,0}};for(U n=0;n<8;++n)result.push_back({Field::X87PhysicalRegister,std::uint8_t(n)});for(U n=0;n<8;++n)result.push_back({Field::XmmRegister,std::uint8_t(n)});result.push_back({Field::Mxcsr,0});for(auto f:{Field::X87Opcode,Field::X87InstructionPointer,Field::X87InstructionSelector,Field::X87DataPointer,Field::X87DataSelector})result.push_back({f,0});return result;}();return value;}
inline U width(Key k){return k.field==Field::X87PhysicalRegister?10u:k.field==Field::XmmRegister?16u:k.field==Field::Mxcsr||k.field==Field::X87InstructionPointer||k.field==Field::X87DataPointer?4u:2u;}
inline U index(Key k){const auto found=std::find(keys().begin(),keys().end(),k);if(found==keys().end())throw std::runtime_error("unknown joined FP field");return U(found-keys().begin());}
struct FpPhase {std::array<Bytes,25> fields{};};
inline void field(FpPhase& p,Key k,U value){auto& b=p.fields[index(k)];b.size=std::uint8_t(width(k));for(U n=0;n<b.size;++n)b.bytes[n]=std::uint8_t(value>>(8*n));}
inline FpPhase snapshot(const View& before){FpPhase result;for(auto k:keys())result.fields[index(k)]=before.read_field(k,0,width(k));return result;}
struct FullFpInputs final:fc::CandidateNativeFpInputs {
    FpPhase initial;std::map<W,FpPhase> phases;
    FullFpInputs(){for(auto k:keys())initial.fields[index(k)].size=std::uint8_t(width(k));field(initial,{Field::X87ControlWord,0},0x37F);field(initial,{Field::X87TagWord,0},0xFFFF);field(initial,{Field::Mxcsr,0},0x1F80);}
    std::span<const std::uint8_t> read(const FpPhase& p,Key k,U o,U n){const auto& b=p.fields[index(k)];if(o+n>b.size)throw std::runtime_error("short joined FP phase");return {b.bytes.data()+o,n};}
    std::span<const std::uint8_t> bytes_at_entry(Key k,U o,U n)override{return read(initial,k,o,n);}
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase p,Key k,U o,U n)override{return read(phases.at(p.ordinal),k,o,n);}
};
inline void returned_float(FpPhase& p,U bits){
    auto scalar=[&](Field f){const auto& b=p.fields[index({f,0})];return U(b.bytes[0])|(U(b.bytes[1])<<8);};
    const U sw=scalar(Field::X87StatusWord),top=(((sw>>11)&7)+7)&7,tw=scalar(Field::X87TagWord),magnitude=bits&0x7FFFFFFF;
    const U tag=magnitude==0?1u:(magnitude>=0x7F800000?2u:0u);field(p,{Field::X87StatusWord,0},(sw&~0x3800u)|(top<<11));field(p,{Field::X87TagWord,0},(tw&~(3u<<(top*2)))|(tag<<(top*2)));
    auto& b=p.fields[index({Field::X87PhysicalRegister,std::uint8_t(top)})];b.size=10;const auto raw=raw80(bits);std::copy(raw.begin(),raw.end(),b.bytes.begin());
}
inline constexpr std::array<U,9> direct_sites{0x413FEE43,0x413FEF72,0x413FF03E,0x413FF1DD,0x413FF29A,0x413FF42C,0x413FF4F7,0x413FF5CF,0x413FF68C};
inline constexpr std::array<U,10> stores{0x413FEE48,0x413FEF77,0x413FF043,0x413FF1E2,0x413FF29F,0x413FF3B3,0x413FF431,0x413FF4FC,0x413FF5D4,0x413FF691};
inline constexpr std::array<U,10> offsets{0xA4,0xAC,0xA8,0xA0,0x9C,0x98,0x94,0x90,0x8C,0x88};
struct Joined;
struct Numeric final:fc::CandidateNativeFpInstructionBackend {
    Joined& j;NativeFmodX87Fixture actual;NativeCmpEqPsFixture equality;NativePackedAddSubFixture packed;NativeScalarMinMaxFixture clamps;
    std::vector<Request> requests;explicit Numeric(Joined& j):j(j){}
    fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request&,const View&)override;
};
struct Bindings final:fc::WrapperInstructionOperands {
    Joined& j;explicit Bindings(Joined& j):j(j){}
    U instruction_operand_word(U)override;
};
struct Effects final:fc::CandidateFeedbackQueryNativeEffects,fc::CandidateEntityHandleNativeEffects,
    fc::TargetFeedbackReaderNativeEffects,fc::TargetFeedbackCompactNativeEffects,
    fc::TargetFeedbackCollectionNativeEffects,fc::CandidatePointerInsertNativeEffects,
    fc::CandidateResourceCrtNativeEffects,fc::PointScalarArmorNativeEffects,
    fc::CandidateHistorySuppressionNativeEffects,fc::CandidateFeedbackBoundsNativeEffects,
    fc::CandidateActorResourceNativeEffects,fc::NativeFmodSharedNativeEffects,fc::TargetFeedbackUpdateNativeEffects {
    Joined& j;explicit Effects(Joined& j):j(j){}
    [[noreturn]]static void unavailable(){throw std::runtime_error("unavailable whole-child or unreached native primitive");}
    void legacy(Primitive,const Entry&,const View&,U=0,U=0);
    void virtual28_from_target(const Entry&,const View&,U,U)override{unavailable();}
    void virtual20_from_target(const Entry& e,const View& v,U t,U p)override{legacy(Primitive::Query,e,v,t,p);}
    void virtual10_from_target(const Entry& e,const View& v,U t,U p)override{legacy(Primitive::Entity,e,v,t,p);}
    void selection_41348a60(const Entry&,const View&)override{unavailable();}
    void predicate_413353e0(const Entry&,const View&)override{unavailable();}
    void update_413fd8f0(const Entry&,const View&)override{unavailable();}
    void grow_insert_412f0f50(const Entry&,const View&)override{unavailable();}
    void append_41335240(const Entry&,const View&)override{unavailable();}
    void destroy_412a25c0(const Entry&,const View&)override{unavailable();}
    void runtime_fmod_42031040(const Entry&,const View&)override{unavailable();}
    void runtime_atan2_4202f7d0(const Entry& e,const View& v)override{atan2_4202f7d0(e,v);}
    void collect_414c3840(const Entry&,const View&)override{unavailable();}
    void release_41da7be5(const Entry& e,const View& v)override{legacy(Primitive::Release,e,v);}
    void terminal_42028cef(const Entry&,const View&)override{unavailable();}
    void atan2_4202f7d0(const Entry&,const View&)override;
    void fmod_42031040(const Entry&,const View&)override{unavailable();}
    void grow_412f0f50(const Entry&,const View&)override{unavailable();}
    void allocate_41da7b7c(const Entry&,const View&)override;
    void copy_4200c9a0(const Entry&,const View&)override;
    void length_failure_412a24c0(const Entry&,const View&)override{unavailable();}
    void invalid_header_42028cef(const Entry&,const View&)override{unavailable();}
    void thread_header_41da7c6a(const Entry& e,const View& v)override{legacy(Primitive::Header,e,v);}
    void thread_footer_41da7ce4(const Entry& e,const View& v)override{legacy(Primitive::Footer,e,v);}
    void register_atexit_41da7e9b(const Entry& e,const View& v)override{legacy(Primitive::Atexit,e,v);}
    void actor_virtual24_from_target(const Entry&,const View&,U,U)override{unavailable();}
    void actor_virtual28_from_target(const Entry&,const View&,U,U)override{unavailable();}
    void diagnostic_formatter_41bc0660(const Entry&,const View&)override{unavailable();}
    void virtual34_from_target(const Entry&,const View&,U,U)override{unavailable();}
    void object_virtual14_from_target(const Entry&,const View&,U,U)override;
    void model_virtual20_from_target(const Entry&,const View&,U,U)override;
    void model_info_virtual80_from_target(const Entry&,const View&,U,U)override{unavailable();}
    void resource_virtual08_from_target(const Entry&,const View&,U,U)override;
    void history_413f3ac0(const Entry&,const View&)override{unavailable();}
    void bounds_412f6f30(const Entry&,const View&)override{unavailable();}
    void resource_41b68fe0(const Entry&,const View&)override{unavailable();}
    void scalar_4136df20(const Entry&,const View&)override{unavailable();}
    void trace_virtual14_from_target(const Entry&,const View&,U,U)override;
    void guard_check_from_target(const Entry&,const View&,U,U)override;
    void report_42051423(const Entry&,const View&)override{unavailable();}
};
struct Store {U site{},token{};FpPhase before;std::array<std::uint8_t,4> memory{};};
struct Joined {
    Fixture f;FullFpInputs fpin;fc::CandidateNativeFpState fp;Numeric numeric;Bindings bindings;Effects effects;
    native_fmod_join_fixture::Origins origins;fc::NativeFmodSharedNativeComponents math;
    fc::CandidatePointerInsertNativeComponents growth;fc::TargetFeedbackCollectionNativeComponents collection;
    fc::TargetFeedbackCompactNativeComponents compact;fc::TargetFeedbackReaderNativeComponents common;
    fc::TargetFeedbackReaderBaselineNativeComponents baseline;RequiredPolicy policy;
    fc::TargetFeedbackReaderConnectedNativeComponents& components;
    fc::TargetFeedbackReaderNativeOrigins reader_origins;Call parent;U top,frame,fail_site{},fail_occurrence{},last_site{},guards{},bounds_calls{},resource_calls{};
    std::vector<U> callers;std::vector<std::array<W,2>> arguments;std::vector<Store> publications;
    std::optional<U> reader_outgoing;
    std::function<void(const Entry&,Phase&,FpPhase&)> on_check;
    explicit Joined(U top=0x6000,U caller=0x413F3AA4):f(false),fp(fpin,1230),numeric(*this),bindings(*this),effects(*this),math{effects,numeric,origins},growth{effects},collection{f.data,effects,effects,effects,numeric,{}},compact{collection,effects,growth},common{f.common,f.data,effects,effects,effects,effects,effects,effects,bindings,numeric},baseline{common,compact},policy{baseline,effects,effects,effects,effects},components(policy.components),top(top),frame(((top-20)&~15u)-0x220){
        f.e.fill(top-0x2000,0x2300);for(U n=0;n<8;++n)f.cpu.define_register(R(n),0x11111111u*(n+1));f.cpu.define_register(R::Esp,top);f.cpu.define_register(R::Ecx,::Effects::entry);f.cpu.define_exception_chain_head(Fixture::entry_fs);
        parent=f.cpu.begin_call(caller,5);f.e.put(top,::Effects::object);f.e.put(top+4,f.e.target);f.e.put(top+8,f.e.worker);f.e.put(top+12,::Effects::reason);
        native_fmod_join_fixture::seed(f.memory);f.e.put(::Effects::context+0xF64,f.e.get(::Effects::time));
        const U slot=::Effects::owner+f.e.target*68;f.e.put(slot+0x20,0x1A0000);f.e.put(slot+0x2C,0);f.e.put(slot+0x30,0);
        f.e.put(::Effects::entry+0xB4,0x7FFFFFFF);f.e.fill(::Effects::entry+0x100,0xB000);f.e.fill(::Effects::object,0x240);f.e.fill(f.e.entity,0x200);
        f.e.put(::Effects::object,0x60430000);f.e.put(0x60430014,0x60440014);f.e.put(0x60400000,0x60410000);f.e.put(0x60410020,0x60420020);
        f.e.put(0x60450000,0x60460000);f.e.put(0x60460080,0x60470080);
        f.e.put(0x60300000,0x60310000);f.e.put(0x60310008,0x60320008);f.e.put(0x424B03B4,0);f.e.put(0x424B0028,0x120);f.e.put(0x42508430,0);
        f.e.put(f.e.entity+0x120,1);
        f.e.put(0x60500000,0x60510000);f.e.put(0x60501000,0x60520000);f.e.put(0x60510014,0x60530014);f.e.put(0x60520014,0x60540014);
        f.e.put(0x4205AF40,0xC1900000);f.e.put(0x4205AC74,0x42800000);f.e.put(0x4205A5C4,0);f.e.put(0x4205A554,0x3F800000);f.e.put(0x4205A580,0x40800000);
        f.e.fill(f.e.worker,16);f.e.put(0x4205A518,0x3F000000);f.e.put(0x4205A5CC,0x34000000);f.e.put(0x4205AFC0,0x41800000);f.e.put(0x4206CDBC,0x3DCCCCCD);
        f.e.put(0x420747F0,0x42000000);f.e.put(0x420747F8,0xC2B40000);f.e.put(0x420747FC,0x42B40000);f.e.put(0x4209FD28,0x42B40000);f.e.put(0x4209FD2C,0x43870000);
        for(U n=0;n<4;++n){f.e.put(0x4205A520+n*4,n<2?0x3F000000:0);f.e.put(0x4206D060+n*4,n<2?0xBF000000:0);f.e.put(0x4205A560+n*4,0x80000000);f.e.put(0x4205A5D0+n*4,n==0?0x3F800000:0);f.e.put(0x4205AF30+n*4,n==1?0xBF800000:0);}
        for(U n=0;n<10;++n){auto& o=reader_origins.result_stores[n];o.virtual_instruction=0x75000000+n*8;o.code_selector=std::uint16_t(0x33+n*8);o.data_selector=std::uint16_t(0x2B+n*8);o.x87_opcode=std::uint16_t{0x19E};}
        for(U n=0;n<9;++n){auto& o=collection.origins.result_stores[n];o.virtual_instruction=0x76000000+n*8;o.code_selector=std::uint16_t{0x43};o.data_selector=std::uint16_t{0x3B};o.x87_opcode=std::uint16_t{0x15D};}
        f.memory.reads.clear();f.memory.writes.clear();
    }
    void publish(const Entry& e,const View& before,U cleanup=0,std::optional<U> eax={},std::optional<U> value={}){
        const auto call=e.native().call;Phase p;for(U n=0;n<8;++n){try{p.gp[n]=e.reg(R(n)).read();}catch(const std::exception&){}}p.gp[U(R::Esp)]=call.entry_esp+4+cleanup;if(eax)p.gp[U(R::Eax)]=*eax;p.fs=0xF0000000+U(call.phase.ordinal);
        p.stack=f.e.memory;f.inputs.phases.emplace(call.phase.ordinal,std::move(p));auto returned=snapshot(before);if(value)returned_float(returned,*value);fpin.phases.emplace(call.phase.ordinal,std::move(returned));
    }
    void configure_geometry(U a78=0x41200000,U a74=0x41200000,bool preference=false){f.e.memory[::Effects::entry+0xB0]=std::uint8_t(preference?1:0);f.e.put(::Effects::entry+0x74,a74);f.e.put(::Effects::entry+0x78,a78);}
    void configure_history(U angle,U chosen=0x12345678,U base=0){f.e.enable_history();f.e.put(::Effects::context+0xF64,bits(90));f.e.put(::Effects::entry+0x68,base);f.e.history_cell(0,angle,chosen);}
    void run(){fc::read_target_feedback_reader_with_abi_baseline_ordinary(parent,f.cpu,fp,f.flags,components,math,reader_origins);}
    U result(){run();normal();return f.cpu.reg(R::Eax).read();}
    void normal(){check(f.cpu.reg(R::Esp).read()==top+16,"required Reader owns physical RET16 after recovered math and children");check(f.cpu.reg(R::Ebp).read()==0x44444444&&f.cpu.reg(R::Ebx).read()==0x11111111&&f.cpu.reg(R::Edi).read()==0x33333333&&f.cpu.reg(R::Esi).read()==0x22222222,"Reader restores all four actual saved GP cells");check(f.cpu.exception_chain_head()==Fixture::entry_fs,"Reader restores actual saved FS0 after nested real child phases");check(f.e.mods.empty()&&f.e.collection_count==0,"required Reader uses no completed fmod or collection result");}
};
inline U Bindings::instruction_operand_word(U site){if(site==0x41B6908C)return 0x60300000;if(site==0x412F701E)return 0x60450000;if(site==0x413FE387)return 0x60500000;if(site==0x413FE465)return 0x60501000;if(site!=0x413FEA3C&&site!=0x41313165)throw std::runtime_error("unbound Reader child operand "+std::to_string(site));return j.f.operands.instruction_operand_word(site);}
inline void Effects::legacy(Primitive kind,const Entry& e,const View& before,U table,U target){j.f.effects.method(kind,e,before,table,target);auto numeric=snapshot(before);const auto& phase=j.f.inputs.phases.at(e.native().call.phase.ordinal);if(phase.return_float)returned_float(numeric,*phase.return_float);j.fpin.phases.emplace(e.native().call.phase.ordinal,std::move(numeric));}
inline void Effects::atan2_4202f7d0(const Entry& e,const View& before){
    const auto a=j.f.double_bits(e,4),b=j.f.double_bits(e,12);const double y=std::bit_cast<double>(a),x=std::bit_cast<double>(b);check(y==0.,"authored named atan2 profile receives an exact zero y axis");j.f.e.atans.push_back({y,x});j.f.calls.push_back(e.native().call.instruction);j.publish(e,before,0,{},x<0?std::optional<U>{0x40490FDB}:std::optional<U>{0});
}
inline void Effects::allocate_41da7b7c(const Entry& e,const View& before){const U count=j.f.get_stack(e,4),token=j.f.e.next_heap;j.f.e.next_heap+=0x10000;j.f.e.fill(token,count);j.publish(e,before,0,token);}
inline void Effects::copy_4200c9a0(const Entry& e,const View& before){const U to=j.f.get_stack(e,4),from=j.f.get_stack(e,8),count=j.f.get_stack(e,12);if(count){const auto b=e.native().storage.read_bytes(from,count);const std::vector<std::uint8_t> captured(b.begin(),b.end());e.native().storage.write_bytes(to,captured);}j.publish(e,before,0,to);}
inline void Effects::object_virtual14_from_target(const Entry& e,const View& before,U table,U target){check(table==0x60430000&&target==0x60440014,"actual required Bounds captures current object14 target");++j.bounds_calls;j.publish(e,before,0,0x60400000);}
inline void Effects::model_virtual20_from_target(const Entry& e,const View& before,U table,U target){check(table==0x60410000&&target==0x60420020,"actual required Bounds captures model20 target");j.publish(e,before,0,0);}
inline void Effects::resource_virtual08_from_target(const Entry& e,const View& before,U table,U target){check(table==0x60310000&&target==0x60320008,"actual required Resource captures current virtual08 target");++j.resource_calls;j.publish(e,before,4,0);}
inline void Effects::trace_virtual14_from_target(const Entry& e,const View& before,U table,U target){
    check((table==0x60510000&&target==0x60530014)||(table==0x60520000&&target==0x60540014),"actual Update captures each independent trace14 table and target");
    check(j.f.get_stack(e,8)==0x0600400B,"actual fallback trace keeps native physical mask");const U output=j.f.get_stack(e,16);std::array<std::uint8_t,4> half{0,0,0,0x3F};e.native().storage.write_bytes(output+0x2C,half);j.publish(e,before,16);
}
inline void Effects::guard_check_from_target(const Entry& e,const View& before,U checker,U checked){
    const auto call=e.native().call;check(call.instruction==0x420507B4&&checker==0x41DA96E0&&(checked==0x420498D0||checked==0x420507F0),"actual source fmod retains target-aware native checker");
    check(j.f.get_stack(e,0)==0x420507BA,"math checker owns actual physical return word");const U bp=e.reg(R::Ebp).read();const auto word=e.stack_bytes(bp+4,4);U caller=0;for(U n=0;n<4;++n)caller|=U(word[n])<<(8*n);const U site=caller-5;j.last_site=site;++j.guards;j.callers.push_back(site);if(std::find(direct_sites.begin(),direct_sites.end(),site)!=direct_sites.end()){reader_sites.insert(site);if(!j.reader_outgoing)j.reader_outgoing=bp+8;check(bp+8==*j.reader_outgoing,"Reader numerical calls retain independent fixed outgoing area and plain child RET");}
    std::array<W,2> a{};for(U n=0;n<2;++n){const auto b=e.stack_bytes(bp+8+n*8,8);for(U k=0;k<8;++k)a[n]|=W(b[k])<<(k*8);}j.arguments.push_back(a);check(a[1]==0x4076800000000000ull,"recovered math receives literal binary64 modulus360");
    if(j.fail_site==site&&(!j.fail_occurrence||j.guards==j.fail_occurrence)){j.f.e.put(0x42500800,0x76543210);throw std::runtime_error("actual Reader math primitive failure");}
    Phase p;for(U n=0;n<8;++n){try{p.gp[n]=e.reg(R(n)).read();}catch(const std::exception&){}}p.gp[U(R::Esp)]=call.entry_esp+4;p.fs=0xFA000000+U(call.phase.ordinal);auto numeric=snapshot(before);if(j.on_check)j.on_check(e,p,numeric);p.stack=j.f.e.memory;j.f.inputs.phases.emplace(call.phase.ordinal,std::move(p));j.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
}
inline fc::CandidateNativeFpInstructionEffects Numeric::prepare_instruction(const Request& r,const View& before){
    requests.push_back(r);const auto found=std::find(stores.begin(),stores.end(),r.origin.evidence_instruction);
    if(found!=stores.end()){const U n=U(found-stores.begin());reader_stores.insert(*found);const auto& origin=j.reader_origins.result_stores[n];check(r.origin.virtual_instruction==origin.virtual_instruction&&r.origin.code_selector==origin.code_selector&&r.origin.data_selector==origin.data_selector&&r.origin.x87_opcode==std::uint16_t{0x19E},"all10 Reader numerical stores keep genuine FOP and separately supplied execution metadata");check(r.origin.memory_token==j.f.cpu.reg(R::Esi).read()+offsets[n],"parent numerical store captures actual current ESI cell");Store recorded{*found,*r.origin.memory_token,snapshot(before),{}};for(U b=0;b<4;++b)recorded.memory[b]=j.f.e.memory.at(recorded.token+b);j.publications.push_back(std::move(recorded));}
    else if(std::find_if(native_fmod_join_fixture::origin_sites.begin(),native_fmod_join_fixture::origin_sites.end(),[&](auto s){return s.evidence==r.origin.evidence_instruction;})!=native_fmod_join_fixture::origin_sites.end()){const auto origin=j.origins.value(r.origin.evidence_instruction);check(r.origin.virtual_instruction==origin.virtual_instruction&&r.origin.code_selector==origin.code_selector&&r.origin.data_selector==origin.data_selector&&r.origin.x87_opcode==origin.x87_opcode,"nested math computations preserve exact independent46-site origin contract");}
    if(native_fmod_join_fixture::handles_x87(r.opcode))return actual.prepare_instruction(r,before);
    if(r.opcode==Op::CmpEqPs)return equality.prepare_instruction(r,before);if(r.opcode==Op::Addps||r.opcode==Op::Subps)return packed.prepare_instruction(r,before);if(r.opcode==Op::Maxss||r.opcode==Op::Minss)return clamps.prepare_instruction(r,before);
    if(r.opcode==Op::Divss)return j.f.backend.scalar.prepare_instruction(r,before);
    return j.f.backend.prepare_instruction(r,before);
}
}
