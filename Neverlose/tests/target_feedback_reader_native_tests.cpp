// Reuse the independently authored ordinary-policy fixture as primitive data.
// Its renamed suite is not run here; native source owns all reader decisions.
#pragma push_macro("main")
#undef main
#define main unused_ordinary_reader_suite
#include "target_feedback_reader_tests.cpp"
#undef main
#pragma pop_macro("main")
#include "target_feedback_reader_native_test_access.hpp"
#include "candidate_feedback_query_native_fixture.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include "fc/candidate_feedback_cache_native.hpp"
#include "fc/candidate_pointer_insert_native.hpp"
#include "fc/target_feedback_collection_native.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "native_mulps_fixture.hpp"
#include "native_ucomiss_memory_fixture.hpp"
#include "ucomiss_fixture_fp.hpp"

namespace reader_native_fixture {
using R=fc::CandidateNativeRegister;using Field=fc::CandidateNativeFpField;
using Key=fc::CandidateNativeFpFieldKey;using View=fc::CandidateNativeFpReadView;
using Entry=fc::CandidateNativePrimitiveEntry;using Op=fc::CandidateNativeFpOpcode;
using Call=fc::CandidateNativeCallBoundary;using W=std::uint64_t;
std::size_t native_checks{};std::set<U> coverage;
void require(bool value,const char* why){++native_checks;if(!value)throw std::runtime_error(why);}
template<class Fn>void reject(Fn fn,const char* why){bool failed=false;try{fn();}catch(...){failed=true;}require(failed,why);}
struct Memory final:fc::CandidateStorageEffects {
    Effects& policy;explicit Memory(Effects& e):policy(e){}
    std::vector<std::uint8_t> scratch;std::vector<std::pair<U,U>> reads,writes;
    std::optional<U> short_at,failed_write;U short_size{},prefix{};
    std::function<void(U,U)> before_read;
    std::span<std::uint8_t> bind_bytes(U,U)override{throw std::runtime_error("fixture noncontiguous sparse binding");}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{
        reads.emplace_back(a,n);if(before_read)before_read(a,n);scratch.clear();
        for(U i=0;i<n;++i){auto cell=policy.memory.find(a+i);if(cell==policy.memory.end())throw std::runtime_error("fixture missing source byte "+std::to_string(a+i));scratch.push_back(cell->second);}
        return {scratch.data(),short_at==a?std::min(n,short_size):n};
    }
    void write_bytes(U a,std::span<const std::uint8_t> bytes)override{
        writes.emplace_back(a,U(bytes.size()));for(U n=0;n<bytes.size();++n){if(failed_write==a&&n==prefix)throw std::runtime_error("fixture partial source store");policy.memory[a+n]=bytes[n];}
    }
    U allocate_41da7b7c(U)override{throw std::runtime_error("unreached native allocation");}
    void copy_4200c9a0(U,U,U)override{throw std::runtime_error("unreached native copy");}
    void dispose_41da7be5(U,U)override{throw std::runtime_error("unreached native disposal");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw std::runtime_error("unreached native aligned disposal");}
};
struct Phase {
    std::array<std::optional<U>,8> gp{};std::map<U,std::uint8_t> stack;U fs{};
    std::optional<U> return_float;
};
struct Inputs final:fc::CandidateNativeAbiInputs {
    std::map<W,Phase> phases;std::vector<std::uint8_t> scratch;
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{
        if(!phases.contains(p.ordinal))throw std::runtime_error("missing actual native phase");scratch.clear();
        for(U i=0;i<n;++i){const auto it=phases.at(p.ordinal).stack.find(a+i);if(it==phases.at(p.ordinal).stack.end())throw std::runtime_error("missing actual returned stack byte");scratch.push_back(it->second);}return scratch;
    }
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{if(!phases.contains(p.ordinal)||!phases.at(p.ordinal).gp[U(r)])throw std::runtime_error("missing returned GP");return *phases.at(p.ordinal).gp[U(r)];}
    U exception_chain_head_at_entry()override{throw std::runtime_error("missing entryFS0");}
    U exception_chain_head_after_call(fc::CandidateNativeCallPhase p)override{return phases.at(p.ordinal).fs;}
};
std::array<std::uint8_t,10> raw80(U bits32) {
    const U sign=bits32>>31,exponent=(bits32>>23)&255,part=bits32&0x7FFFFF;
    W significand=0;U extended=0;
    if(exponent==255){extended=0x7FFF;significand=(W(1)<<63)|(W(part)<<40);}
    else if(exponent){extended=exponent+16256;significand=(W(0x800000|part)<<40);}
    else if(part){const U lead=31u-U(std::countl_zero(part));extended=16234+lead;significand=W(part)<<(63-lead);}
    std::array<std::uint8_t,10> bytes{};for(U n=0;n<8;++n)bytes[n]=std::uint8_t(significand>>(n*8));extended|=sign<<15;bytes[8]=std::uint8_t(extended);bytes[9]=std::uint8_t(extended>>8);return bytes;
}
struct FpInputs final:fc::CandidateNativeFpInputs {
    Inputs& cpu;explicit FpInputs(Inputs& i):cpu(i){}std::array<std::uint8_t,16> scratch{};
    std::span<const std::uint8_t> get(W phase,Key key,U offset,U count){
        std::fill(scratch.begin(),scratch.end(),std::uint8_t{0});const auto value=phase?cpu.phases.at(phase).return_float:std::optional<U>{};
        if(key.field==Field::XmmRegister){if(offset+count>16)throw std::runtime_error("bad fixture XMM extent");return {scratch.data()+offset,count};}
        U scalar=0;
        if(key.field==Field::Mxcsr)scalar=0x1F80;
        else if(key.field==Field::X87ControlWord)scalar=0x37F;
        else if(key.field==Field::X87StatusWord)scalar=value?0x3800u:0u;
        else if(key.field==Field::X87TagWord){
            if(value){const U magnitude=*value&0x7FFFFFFFu;const U tag=magnitude==0?1u:((magnitude&0x7F800000u)==0x7F800000u?2u:0u);scalar=0x3FFFu|(tag<<14);}
            else scalar=0xFFFFu;
        }
        else if(key.field==Field::X87PhysicalRegister&&key.index==7&&value){const auto raw=raw80(*value);std::copy(raw.begin(),raw.end(),scratch.begin());return {scratch.data()+offset,count};}
        else throw std::runtime_error("unbound fixture FP field");
        for(U n=0;n<4;++n)scratch[n]=std::uint8_t(scalar>>(n*8));return {scratch.data()+offset,count};
    }
    std::span<const std::uint8_t> bytes_at_entry(Key k,U o,U n)override{return get(0,k,o,n);}
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase p,Key k,U o,U n)override{return get(p.ordinal,k,o,n);}
};
struct Backend final:fc::CandidateNativeFpInstructionBackend {
    fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;
    NativeMulpsFixture packed;fc::fixtures::UcomissFixtureFp reg_compare;fc::fixtures::UcomissMemoryFixtureFp mem_compare;
    std::vector<fc::CandidateNativeFpInstruction> requests;
    fc::CandidateNativeFpInstructionEffects prepare_instruction(const fc::CandidateNativeFpInstruction& r,const View& before)override{
        requests.push_back(r);
        if(r.opcode==Op::Mulps)return packed.prepare_instruction(r,before);
        if(r.opcode==Op::Ucomiss)return r.operand_kind==fc::CandidateNativeFpOperandKind::CapturedMemory?mem_compare.prepare_instruction(r,before):reg_compare.prepare_instruction(r,before);
        if(r.opcode==Op::Addss||r.opcode==Op::Subss||r.opcode==Op::Sqrtss||r.opcode==Op::CmpLtSs)return scalar.prepare_instruction(r,before);
        return ordinary.prepare_instruction(r,before);
    }
};
struct Data final:fc::CandidateEntryStateNativeData {
    std::vector<U> sites;U tls_array_word_for_fs2c_load(U site)override{sites.push_back(site);return 0x180000;}
};
struct Operands final:fc::WrapperInstructionOperands {
    std::vector<U> sites;bool missing=false;
    U instruction_operand_word(U site)override{sites.push_back(site);require(site==0x413FEA3C||site==0x41313165,"actual reader or entity interface operand only");if(missing)throw std::runtime_error("missing actual engine binding");return site==0x413FEA3C?0x60000000:0x60020000;}
};
using Common=query_fixture::Common;
struct Fixture;
enum class Primitive {Query,Selection,Predicate,Entity,Update,Grow,Append,Destroy,Fmod,Atan2,Collect,Release,Header,Footer,Atexit};
struct NativeEffects final:fc::CandidateFeedbackQueryNativeEffects,fc::CandidateEntityHandleNativeEffects,fc::TargetFeedbackReaderNativeEffects,
    fc::CandidateResourceCrtNativeEffects,fc::PointScalarArmorNativeEffects,fc::TargetFeedbackCompactNativeEffects {
    Fixture& f;explicit NativeEffects(Fixture& owner):f(owner){}
    void method(Primitive,const Entry&,const View&,U table=0,U target=0);
    void virtual28_from_target(const Entry&,const View&,U,U)override{throw std::runtime_error("unreached queryvirtual28");}
    void virtual20_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Query,e,v,t,p);}
    void selection_41348a60(const Entry& e,const View& v)override{method(Primitive::Selection,e,v);}
    void predicate_413353e0(const Entry& e,const View& v)override{method(Primitive::Predicate,e,v);}
    void virtual10_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Entity,e,v,t,p);}
    void update_413fd8f0(const Entry& e,const View& v)override{method(Primitive::Update,e,v);}
    void grow_insert_412f0f50(const Entry& e,const View& v)override{method(Primitive::Grow,e,v);}
    void append_41335240(const Entry& e,const View& v)override{method(Primitive::Append,e,v);}
    void destroy_412a25c0(const Entry& e,const View& v)override{method(Primitive::Destroy,e,v);}
    void runtime_fmod_42031040(const Entry& e,const View& v)override{method(Primitive::Fmod,e,v);}
    void runtime_atan2_4202f7d0(const Entry& e,const View& v)override{method(Primitive::Atan2,e,v);}
    void collect_414c3840(const Entry& e,const View& v)override{method(Primitive::Collect,e,v);}
    void release_41da7be5(const Entry& e,const View& v)override{method(Primitive::Release,e,v);}
    void terminal_42028cef(const Entry&,const View&)override{throw std::runtime_error("actual nonreturning allocation boundary");}
    void thread_header_41da7c6a(const Entry& e,const View& v)override{method(Primitive::Header,e,v);}
    void thread_footer_41da7ce4(const Entry& e,const View& v)override{method(Primitive::Footer,e,v);}
    void register_atexit_41da7e9b(const Entry& e,const View& v)override{method(Primitive::Atexit,e,v);}
    void actor_virtual24_from_target(const Entry&,const View&,U,U)override{throw std::runtime_error("unreached actorvirtual24");}
    void actor_virtual28_from_target(const Entry&,const View&,U,U)override{throw std::runtime_error("unreached actorvirtual28");}
    void diagnostic_formatter_41bc0660(const Entry&,const View&)override{throw std::runtime_error("unreached formatter");}
};
struct Fixture {
    static constexpr U q=0x6000,s=q-4,bp=s-4,frame=((s-16)&~15u)-0x220,entry_fs=0x12349876;
    ::Effects e;Memory memory;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;
    fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
    Common common;Data data;Operands operands;Backend backend;NativeEffects effects;
    fc::TargetFeedbackReaderNativeComponents components;fc::TargetFeedbackReaderNativeOrigins origins;
    Call parent;bool trace;std::vector<U> rows,calls;U throw_site{};
    fc::feedback_reader_tests::Observer observer;
    std::function<void(Fixture&,Primitive,const Entry&,Phase&)> on_return;
    explicit Fixture(bool traced=true):memory(e),fpin(inputs),cpu(memory,{0x1000,0x9000,"authored reader aligned stack and transitive frames"},inputs,1230),
        fp(fpin,1230),flags(1230),effects(*this),components{common,data,effects,effects,effects,effects,effects,effects,operands,backend},trace(traced) {
        e.fill(frame-0x300,0x800);for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));
        cpu.define_register(R::Esp,q);cpu.define_register(R::Ecx,Effects::entry);cpu.define_exception_chain_head(entry_fs);
        parent=cpu.begin_call(0x413F3AA4,5);e.put(s+4,Effects::object);e.put(s+8,e.target);e.put(s+12,e.worker);e.put(s+16,Effects::reason);
        common.page=Effects::peb;e.put(0x60000000,0x60010000);e.put(0x60010020,0x60112233);
        e.put(0x60020000,0x60030000);e.put(0x60030010,0x60223344);e.put(0x42262700,0xC39A6271);
        e.put(0x424F45B0+e.target*4,Effects::context);e.put(0x424B1C98,Effects::owner);
        e.put(0x42518540,3);e.put(0x18000C,0x180100);e.put(0x180108,0);
        e.put(0x4223FE60,0);e.put(0x424B1C50,0);
        e.fill(Effects::profile+0x296D4,3);e.fill(Effects::profile+0x5EC,3);
        for(U n=0;n<4;++n)e.put(0x4205A540+n*4,0x7FFFFFFF);
        e.put(0x4205A9F8,bits(2));e.put(0x4205AC84,bits(5));
        const auto modulus=std::bit_cast<W>(360.0);e.put(0x4206CDC8,U(modulus&0xFFFFFFFFull));e.put(0x4206CDCC,U(modulus>>32));
        e.put(0x4206CDD0,bits(-360));e.put(0x4206CDD4,bits(180));e.put(0x4206CDD8,bits(360));e.put(0x4206CDDC,bits(-180));
        e.put(0x4206CDE0,bits(35));e.put(0x4206CEE0,0x42652EE0);e.put(0x4206CEE8,bits(10));
        e.put(0x420747CC+4,2);e.put(0x420747CC+8,1);e.put(0x420747CC+12,1);
        seed_properties();memory.reads.clear();memory.writes.clear();
    }
    void seed_properties(U handle=0x1000,U origin=0x2000) {
        e.put(0x424F4B04,0x190000);e.put(0x424F4B08,0x190058);e.put(0x424F4B0C,0x190058);
        const std::array<U,2> classes{0xBC62981A,0x66A47C54},keys{0x0DD6C43F,0xA07B2CB7},values{handle,origin};
        for(U n=0;n<2;++n){const U r=0x190000+n*44,list=0x191000+n*0x100,p=0x192000+n*0x100;e.fill(r,44);e.put(r,classes[n]);e.put(r+0x10,list);e.put(r+0x14,list+8);e.put(r+0x1C,0x194000);e.put(r+0x20,0x194000);e.put(list,keys[n]);e.put(list+4,p);e.put(p+0x2C,values[n]);}
    }
    U get_stack(const Entry& entry,U displacement){const auto b=entry.stack_bytes(entry.native().call.entry_esp+displacement,4);return U(b[0])|U(b[1])<<8|U(b[2])<<16|U(b[3])<<24;}
    W double_bits(const Entry& entry,U displacement){return W(get_stack(entry,displacement))|(W(get_stack(entry,displacement+4))<<32);}
    fc::TargetFeedbackPointerVector vector(U address){return {e.get(address),e.get(address+4),e.get(address+8)};}
    void publish(U address,const fc::TargetFeedbackPointerVector& v){e.put(address,v.begin);e.put(address+4,v.end);e.put(address+8,v.capacity);}
    void run(){try{if(trace)fc::feedback_reader_tests::traced(parent,cpu,fp,flags,components,origins,rows,observer?&observer:nullptr);else fc::read_target_feedback_reader_with_abi_baseline_ordinary(parent,cpu,fp,flags,components,origins);}catch(...){coverage.insert(rows.begin(),rows.end());throw;}coverage.insert(rows.begin(),rows.end());}
    U result(){run();normal();return cpu.reg(R::Eax).read();}
    void normal(){require(cpu.reg(R::Esp).read()==q+16,"reader actual RET16");require(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Esi).read()==0x22222222,"reader actual four saved GP POPs");require(cpu.exception_chain_head()==entry_fs,"reader actual saved FS0 restore");}
};
void NativeEffects::method(Primitive kind,const Entry& entry,const View&,U table,U target) {
    const auto call=entry.native().call;f.calls.push_back(call.instruction);
    require(f.get_stack(entry,0)==call.return_eip,"issued reader primitive real return word");
    const auto a=[&](U n){return f.get_stack(entry,4+n*4);};U cleanup=0,result=entry.reg(R::Eax).read();std::optional<U> float_result;
    switch(kind){
    case Primitive::Query:{require(table==0x60010000&&target==0x60112233&&entry.reg(R::Ecx).read()==0x60000000,"actual runtime engine binding and captured virtual target");require(a(0)==f.e.target,"actual query target argument");f.e.event("query");const auto out=a(1);if(f.e.query.output_flag)f.e.memory[out+0x13C]=*f.e.query.output_flag;result=0xABCD0000u|f.e.query.result_al;cleanup=8;break;}
    case Primitive::Selection:result=f.e.selection_41348a60(a(0),a(1),a(2));break;
    case Primitive::Predicate:result=0xABCD0000u|f.e.predicate_413353e0(entry.reg(R::Ecx).read(),a(0));cleanup=4;break;
    case Primitive::Entity:
        require(table==0x60030000&&target==0x60223344&&entry.reg(R::Ecx).read()==0x60020000,"real entity source captures runtime interface and virtual target");
        require(a(0)==f.e.get(f.e.get(Effects::actor_cell)+f.e.get(0x424B0020)),"real entity source consumes actual current property handle");
        f.e.event("entity");result=f.e.entity;cleanup=4;break;
    case Primitive::Update:f.e.update_413fd8f0(entry.reg(R::Ecx).read(),a(0),a(1),a(2));cleanup=12;break;
    case Primitive::Collect:{const U descriptor=a(0);auto v=f.vector(descriptor);f.e.collect_414c3840(entry.reg(R::Ecx).read(),v,a(1),a(2));f.publish(descriptor,v);cleanup=12;break;}
    case Primitive::Release:f.e.release_41da7be5(a(0),a(1));break;
    case Primitive::Grow:{const U descriptor=entry.reg(R::Ecx).read();auto v=f.vector(descriptor);f.e.grow_insert_412f0f50(v,a(0),a(1));f.publish(descriptor,v);cleanup=8;break;}
    case Primitive::Append:{const U descriptor=entry.reg(R::Ecx).read(),source=a(0);auto v=f.vector(descriptor);const bool local=source>=Fixture::frame&&source<Fixture::frame+0x220;f.e.append_41335240(v,{!local,local?f.e.get(source):source});f.publish(descriptor,v);cleanup=4;break;}
    case Primitive::Destroy:{const U descriptor=entry.reg(R::Ecx).read();auto v=f.vector(descriptor);f.e.destroy_412a25c0(v);f.publish(descriptor,v);break;}
    case Primitive::Fmod:float_result=f.e.fmod_return_bits(std::bit_cast<double>(f.double_bits(entry,4)),std::bit_cast<double>(f.double_bits(entry,12)));break;
    case Primitive::Atan2:float_result=f.e.atan2_return_bits(std::bit_cast<double>(f.double_bits(entry,4)),std::bit_cast<double>(f.double_bits(entry,12)));break;
    case Primitive::Header:f.e.put(a(0),0xFFFFFFFF);break;
    case Primitive::Footer:f.e.put(a(0),0);if(a(0)==0x424B1C50)f.seed_properties();break;
    case Primitive::Atexit:require(a(0)==0x412E8B30,"actual registered metadata cleanup pointer");break;
    }
    if(call.instruction==f.throw_site){f.e.put(0x42500800,0x13579BDF);throw std::runtime_error("authored actual primitive failure");}
    Phase phase;for(U n=0;n<8;++n)phase.gp[n]=entry.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4+cleanup;phase.gp[U(R::Eax)]=result;phase.fs=0xF0000000u+U(call.phase.ordinal);phase.return_float=float_result;
    if(f.on_return)f.on_return(f,kind,entry,phase);phase.stack=f.e.memory;f.inputs.phases.emplace(call.phase.ordinal,std::move(phase));
}
void early_routes(bool trace) {
    {Fixture f(trace);f.e.query={1,std::uint8_t{1}};require(f.result()==0&&f.e.get(Effects::reason)==0,"query bypass returns source zero after initial reason clear");require(f.calls==std::vector<U>{0x413FEA7C},"query bypass consumes only real virtual call");}
    {Fixture f(trace);f.e.memory[Effects::profile+0x8BC]=1;f.e.put(Effects::owner+0x1144,f.e.target);require(f.result()==0xDEADBEEF,"actual selection algorithm returns full EAX through source EDX");}
    {Fixture f(trace);f.e.predicate=0x80;f.e.memory[Effects::entry+0xB0]=4;f.e.put(Effects::entry+0x90,0x87654321);require(f.result()==0x87654321&&f.e.get(Effects::reason)==1,"native predicateAL and reason1 early path");}
    {Fixture f(trace);f.e.entity=0;require(f.result()==0&&f.e.collections.empty(),"native missing entity returns before collection");}
    {Fixture f(trace);f.e.memory[Effects::entry+0xB0]=0x40;f.e.memory[Effects::profile+0x5EC]=1;f.e.put(Effects::entry+0x54,1000);f.e.put(Effects::entry+0x50,1);require(f.result()==0&&f.e.collections.empty(),"native existing compact cache1 path");}
    {Fixture f(trace);f.e.memory[Effects::entry+0xB0]=0x40;f.e.memory[Effects::profile+0x5EC]=1;const U a=f.e.sequence(2,0,1,2),b=f.e.sequence(2,0,1,17);f.e.plans={{a},{b}};require(f.result()==17&&f.e.get(Effects::entry+0x50)==2,"native direct compact reader joins actual larger policy");}
    for(U choice:{0u,1u,0x80000000u,0xDEADBEEFu}) {Fixture f(trace);f.e.marker_plan(choice);require(f.result()==choice&&f.e.get(Effects::reason)==6,"marked selection preserves raw DWORD including signed high bit");}
}
void current_and_options(bool trace) {
    {Fixture f(trace);f.e.put(Effects::entry+0x48,9);f.e.plans={{f.e.sequence(0)}};f.e.hook=[&](const std::string& e){if(e=="collect")f.e.put(Effects::entry+0x48,11);};require(f.result()==11&&f.e.get(Effects::reason)==5,"no-state current selection uses fresh current48 after real collection");}
    {Fixture f(trace);f.e.put(Effects::entry+0x48,9);f.e.plans={{f.e.sequence(2,0,1,9)}};require(f.result()==9&&f.e.get(Effects::reason)==5,"marked current preservation native join");}
    {Fixture f(trace);f.e.put(Effects::entry+0x48,9);f.e.plans={{f.e.sequence(2,9,0)}};require(f.result()==9&&f.e.get(Effects::reason)==7,"matching previous result native reason7 join");}
    {Fixture f(trace);f.e.put(Effects::entry+0x48,9);const U p=f.e.sequence(4,0,0);f.e.pairs(p,{{0,9}});f.e.plans={{p}};require(f.result()==9&&f.e.get(Effects::reason)==8,"single pair current preservation reason8");}
    for(U flag:{0u,0x80u})for(U first:{0u,1u,2u,3u,0xFFFFFFFFu})for(U second:{0u,1u,2u,3u,0xFFFFFFFFu}) {
        Fixture f(trace);f.e.memory[Effects::entry+0xB0]=std::uint8_t(flag);f.e.plans={{f.e.sequence(0,first),f.e.sequence(0,second)}};
        U expected;if(flag&&(first!=1&&first!=2))expected=first==0?3u:first==3?2u:0u;else if(first==second||(second!=1&&second!=2))expected=first==1?2u:1u;else expected=0;
        require(f.result()==expected&&f.e.get(Effects::reason)==6,"native no-state previous-value policy");
    }
    {Fixture f(trace);const U p=f.e.sequence(2,7,0);f.e.pairs(p,{{0,9},{1,99},{0,7}});f.e.plans={{p}};require(f.result()==7&&f.e.growth_calls==1,"native real option growth/filtering/prior membership");}
    for(bool first_has:{false,true})for(bool second_has:{false,true}) {
        Fixture f(trace);const U a=f.e.sequence(4,1,0),b=f.e.sequence(5,2,0);f.e.put(a+4,100);f.e.put(b+4,100);if(first_has)f.e.pairs(a,{{1,2}});if(second_has)f.e.pairs(b,{{1,1}});f.e.plans={{a,b}};
        require(f.result()==(first_has&&second_has?1u:0u),"native recent pair exclusion ranking");
    }
    {Fixture f(trace);const U p=f.e.sequence(6,0,0);f.e.pairs(p,{{0,2},{0,1},{0,3}});f.e.plans={{p,f.e.sequence(6,2,0),f.e.sequence(6,1,0)}};require(f.result()==3,"native missing option rank wins");}
    {Fixture f(trace);f.e.memory[Effects::entry+0xB0]=0x80;f.e.plans={{f.e.sequence(6,0,0)}};require(f.result()==3&&f.e.append_calls==4,"native optional default option3 insertion");}
}
void math_and_history(bool trace) {
    for(U chosen:{0u,1u,2u,3u,0xDEADBEEFu}) {
        Fixture direct(trace);direct.e.enable_history();direct.e.history_cell(0,bits(35),chosen);require(direct.result()==chosen&&direct.e.get(Effects::reason)==2,"native direct history35degree boundary/raw choice");
        Fixture reverse(trace);reverse.e.enable_history();reverse.e.history_cell(0,bits(180),chosen);const U expected=chosen==1?2u:chosen==2||chosen==3?1u:chosen;
        require(reverse.result()==expected&&reverse.e.get(Effects::reason)==3,"native opposite-history remapping");
    }
    for(U count:{0u,0xFFFFFFFFu,0x80000000u}) {Fixture f(trace);f.e.enable_history(count);f.e.marker_plan(17);require(f.result()==17&&f.e.get(Effects::reason)==6,"native signed nonpositive history count");}
    for(U speed:{bits(2),0x7FC12345u}) {Fixture f(trace);f.e.enable_history();f.e.put(Effects::entry+0x18,speed);f.e.marker_plan(17);require(f.result()==17,"native equality/unordered speed gate");}
    {Fixture f(trace);f.e.enable_history(1,9);f.e.history_cell(0,0,0x12345678);require(f.result()==0x12345678,"native ring index masks to eight slots");}
    {Fixture f(trace);f.e.enable_history();f.e.history_cell(0,0,9,101);f.e.marker_plan(17);require(f.result()==17&&f.e.mods.empty(),"native future stamp skips angle work");}
    {Fixture f(trace);f.e.enable_history();f.e.history_cell(0,0,9,100);f.e.put(0x424F4B7C,0x80000064);f.e.put(0x4223DC24,0);require(f.result()==9,"native NEG/CMOVS preserves INTMIN quirk");}
    {Fixture f(trace);f.e.memory[Effects::entry+0xB0]=1;f.e.put(Effects::entry+0x74,bits(30));f.e.put(Effects::entry+0x78,bits(50));require(f.result()==2&&f.e.atans.empty()&&f.e.get(Effects::reason)==4,"native empty-vector angle preference precedes origin geometry");}
    for(const auto values:{std::array<U,3>{bits(5),bits(90),2},std::array<U,3>{bits(10),bits(5),1},std::array<U,3>{bits(10),bits(10),0}}) {
        Fixture f(trace);f.e.put(Effects::entry+0x78,values[0]);f.e.put(Effects::entry+0x74,values[1]);require(f.result()==values[2]&&f.e.atans==std::vector<std::array<double,2>>{{0,10}},"native widened atan2 geometry/strict10degree boundaries");
    }
}
void frames_and_failures(bool trace) {
    {Fixture f(trace);f.e.query={1,std::uint8_t{1}};f.on_return=[](Fixture& x,Primitive,const Entry&,Phase& p){x.e.put(Fixture::frame+0x210,0xCAFEBABE);p.gp[U(R::Esi)]=Fixture::frame;};f.run();require(f.cpu.exception_chain_head()==0xCAFEBABE,"native return reads changed current savedFS0 word");}
    {Fixture f(trace);f.operands.missing=true;reject([&]{f.run();},"missing real engine operand rejects at its surviving MOV");require(f.e.get(Effects::reason)==0&&f.calls.empty(),"missing operand retains reason clear and no virtual call");}
    {Fixture f(trace);f.e.put(Effects::peb+0xA8,0);reject([&]{f.run();},"failed PEB sum remains explicit opaque alternative");require(f.e.get(Effects::reason)==0&&f.operands.sites.empty(),"PEB failure prefix precedes runtime operand acquisition");}
    for(U pointer:{1u,0x3FFFFu}) {Fixture f(trace);f.e.put(Effects::actor_cell,pointer);reject([&]{f.run();},"low nonzero local actor pointer remains explicit opaque alternative");require(f.e.get(Effects::reason)==0,"low pointer failure keeps initial reason clear");}
    for(U prefix=0;prefix<4;++prefix) {Fixture f(trace);f.e.put(Effects::reason,0xA5A5A5A5);f.memory.failed_write=Effects::reason;f.memory.prefix=prefix;reject([&]{f.run();},"initial reason clear partial memory failure");for(U n=0;n<4;++n)require(f.e.getb(Effects::reason+n)==(n<prefix?0:0xA5),"exact retained initial reason write prefix");require(f.calls.empty(),"partial initial reason clear precedes all external algorithms");}
    for(U site:{0x413FEA7Cu,0x413FEB1Bu,0x413FEB4Du,0x41313198u,0x413FEC0Au,0x413FF121u}) {
        Fixture f(trace);f.throw_site=site;
        if(site==0x413FEB1B){f.e.memory[Effects::profile+0x8BC]=1;f.e.put(Effects::owner+0x1144,f.e.target);}
        f.e.marker_plan();reject([&]{f.run();},"actual reached native algorithm failure");require(f.e.get(0x42500800)==0x13579BDF,"prior external failure effect retained");
    }
}
void cold_properties_and_release(bool trace) {
    for(U guard:{0x424FD7A8u,0x424FD7ACu})for(bool shared:{false,true}) {
        Fixture f(trace);f.e.put(guard,1);f.e.put(0x424B1C50,shared?1u:0u);
        if(guard==0x424FD7A8)f.e.entity=0;
        const U result=f.result();require(result==0,"cold property source returns actual ordinary path result");
        require(f.e.get(guard)==0,"actual footer publishes finished guard epoch");
        require(f.e.get(guard==0x424FD7A8?0x424B0020:0x424F4B24)==(guard==0x424FD7A8?0x1000u:0x2000u),"real recursive property source publishes expected raw offset");
    }
    for(bool current:{false,true})for(U capacity:{0xFFFu,0x1000u,0xFFFFFFFFu})for(U slack:{0u,0x1Fu,0x20u}) {
        Fixture f(trace);f.e.collection_capacity=capacity;
        if(current){f.e.put(Effects::entry+0x48,9);f.e.plans={{f.e.sequence(2,0,1,9)}};}
        else f.e.marker_plan(0xDEADBEEF);
        f.e.put(0x100000-4,(0x100000-4)-slack);
        if(capacity>=0x1000&&slack==0x20){reject([&]{f.run();},"invalid retained allocation metadata enters actual terminal CALL");require(f.e.releases.empty(),"terminal prefix never performs normal release");}
        else {require(f.result()==(current?9u:0xDEADBEEFu),"large allocation adjustment retains native selected result");require(f.e.releases==std::vector<std::array<U,2>>{{capacity>=0x1000?(0x100000u-4)-slack:0x100000u,capacity>=0x1000?capacity+0x23u:capacity}},"actual allocation header and wrapped byte size operands");}
    }
    for(U a5:{0u,1u})for(U b1:{0u,4u})for(U time:{bits(0),bits(90),0x7FC12345u}) {
        Fixture f(trace);f.e.put(Effects::entry+0x48,9);f.e.memory[Effects::entry+0x44]=1;f.e.memory[Effects::entry+0xA5]=std::uint8_t(a5);f.e.memory[Effects::entry+0xB1]=std::uint8_t(b1);f.e.put(Effects::context+0xF60,time);f.e.plans={{f.e.sequence(4,3,0)},{f.e.sequence(2,0,1,17)}};
        const bool keep=time==bits(0)&&(a5!=0||b1!=0);require(f.result()==(keep?9u:17u)&&f.e.releases.size()==(keep?1u:2u),"native stale-current scalar compare and later flag decision");
    }
    {Fixture f(trace);f.e.put(Effects::entry+0x48,9);f.e.plans={{f.e.sequence(2,9,1,99)},{f.e.sequence(2,0,1,17)}};require(f.result()==17,"marked mismatching current retains later pair/current continuation");}
}
void nonfinite_and_loop_routes(bool trace) {
    {Fixture f(trace);f.e.enable_history();f.e.history_cell(0,0x7FC12345,91);require(f.result()==91&&f.e.mods.front()[0]==0,"actual classifier NaN resets first history angle before fmod");}
    for(bool change_base:{false,true}) {
        Fixture f(trace);f.e.enable_history();const U cell=f.e.history_cell(0,bits(90),92);
        f.e.hook=[&](const std::string& event){if(event=="fmod"&&f.e.mods.empty())f.e.put(change_base?Effects::entry+0x68:cell,0x7FC12345);};
        require(f.result()==92&&f.e.get(Effects::reason)==3,"actual math-call mutation reaches later fresh history/base NaN reads");
    }
    {Fixture f(trace);f.e.enable_history();f.e.history_cell(0,bits(90),93);f.e.marker_plan(17);require(f.result()==17&&f.e.mods.size()==3,"failed direct and opposite metrics reload actual history count before collection");}
    for(U changed:{Effects::entry+0x74,Effects::entry+0x78}) {
        Fixture f(trace);f.e.memory[Effects::entry+0xB0]=1;f.e.put(changed,0x7FC12345);
        require(f.result()==(changed==Effects::entry+0x74?2u:1u),"nonfinite preference operand is classified and zeroed at its actual source site");
    }
    {Fixture f(trace);f.e.put(Effects::entry+0x78,0x7FC12345);require(f.result()==2,"nonfinite first geometry angle is classified before strict10degree gate");}
    {Fixture f(trace);f.e.put(Effects::entry+0x74,0x7FC12345);require(f.result()==1,"nonfinite second geometry angle is classified before its gate");}
    for(U changed:{Effects::entry+0x74,Effects::entry+0x78}) {
        Fixture f(trace);f.e.hook=[&](const std::string& event){if(event=="fmod"&&f.e.mods.size()==1)f.e.put(changed,0x7FC12345);};
        require(f.result()==(changed==Effects::entry+0x74?2u:1u),"later preference rereads angle changed during second actual geometry fmod");
    }
    {Fixture f(trace);const U p=f.e.sequence(4,1,0);f.e.put(p+4,100);f.e.plans={{p}};require(f.result()==0,"single accepted recent entry reaches actual source-end join");}
    for(bool first_has:{false,true}) {
        Fixture f(trace);const U a=f.e.sequence(4,1,0),b=f.e.sequence(5,2,0);f.e.put(a+4,100);f.e.put(b+4,100);
        f.e.pairs(a,first_has?std::initializer_list<std::array<U,2>>{{1,99},{1,2}}:std::initializer_list<std::array<U,2>>{{1,99},{1,98}});
        f.e.pairs(b,{{1,99},{1,98}});f.e.plans={{a,b}};require(f.result()==0,"actual recent-pair loops traverse unmatched first and second members");
    }
    {Fixture f(trace);f.e.plans={{f.e.sequence(6,0,0),f.e.sequence(6,2,0),f.e.sequence(6,1,0)}};require(f.result()==1,"all default options found in source order reach final ranking-loop join");}
    {Fixture f(trace);const U p=f.e.sequence(4,1,0);f.e.put(p+4,100);f.e.plans={{p}};
        f.on_return=[](Fixture& x,Primitive primitive,const Entry& entry,Phase&){if(primitive==Primitive::Append&&entry.reg(R::Ecx).read()==Fixture::frame+0x78)x.e.put(Fixture::frame+0x1C,x.e.get(Fixture::frame+0x18));};
        require(f.result()==0,"ranking consumes actual returned empty option descriptor without a private retained end");}
}
struct UnusedCacheAlgorithms final:fc::CandidateFeedbackCachedReaderNativeEffects,fc::TargetFeedbackCollectionNativeEffects,
    fc::CandidatePointerInsertNativeEffects,fc::TargetFeedbackCompactNativeEffects {
    void reader_413fe970(const Entry&,const View&)override{throw std::runtime_error("baseline cache must enter actual reader source");}
    void atan2_4202f7d0(const Entry&,const View&)override{throw std::runtime_error("unreached baseline collector atan2");}
    void fmod_42031040(const Entry&,const View&)override{throw std::runtime_error("unreached baseline collector fmod");}
    void grow_412f0f50(const Entry&,const View&)override{throw std::runtime_error("unreached baseline collector growth");}
    void allocate_41da7b7c(const Entry&,const View&)override{throw std::runtime_error("unreached baseline allocation");}
    void copy_4200c9a0(const Entry&,const View&)override{throw std::runtime_error("unreached baseline copy");}
    void release_41da7be5(const Entry&,const View&)override{throw std::runtime_error("unreached baseline release");}
    void length_failure_412a24c0(const Entry&,const View&)override{throw std::runtime_error("unreached baseline length failure");}
    void invalid_header_42028cef(const Entry&,const View&)override{throw std::runtime_error("unreached baseline invalid header");}
    void collect_414c3840(const Entry&,const View&)override{throw std::runtime_error("baseline reader must enter real collection source");}
    void terminal_42028cef(const Entry&,const View&)override{throw std::runtime_error("unreached baseline terminal");}
};
void connected_cache_miss() {
    Fixture f(false);f.e.memory[Effects::entry+0xB0]=0x20;f.e.memory[Effects::profile+0x5EC]=1;f.e.put(Effects::entry+0x4C,999);f.e.query={1,std::uint8_t{1}};
    f.on_return=[](Fixture& x,Primitive primitive,const Entry&,Phase&){if(primitive==Primitive::Query)x.e.put(0x424F4B18,0x2468ACE0);};
    UnusedCacheAlgorithms unused;
    fc::TargetFeedbackCollectionNativeComponents collection{f.data,f.effects,f.effects,unused,f.backend,{}};
    fc::CandidatePointerInsertNativeComponents growth{unused};
    fc::TargetFeedbackCompactNativeComponents compact{collection,f.effects,growth};
    fc::CandidateFeedbackCacheNativeComponents common{f.data,f.effects,f.effects,f.effects,unused};
    fc::CandidateFeedbackCacheBaselineNativeComponents cache{common,compact,f.components,f.origins};
    fc::read_target_feedback_cached_with_abi_baseline_ordinary(f.parent,f.cpu,f.fp,f.flags,cache);
    require(f.cpu.reg(R::Eax).read()==0&&f.cpu.reg(R::Esp).read()==Fixture::q+12,"baseline cache miss runs actual reader and owns RET12");
    require(f.e.get(Effects::entry+0x8C)==0&&f.e.get(Effects::entry+0x58)==0&&f.e.get(Effects::entry+0x4C)==0x2468ACE0,"baseline cache publishes actual reader result and fresh mutated stamp");
    require(f.calls==std::vector<U>{0x413FEA7C},"connected cache uses actual reader virtual boundary and no completed-reader callback");
}
struct CollectionMathBridge final:fc::TargetFeedbackCollectionNativeEffects {
    Fixture& f;explicit CollectionMathBridge(Fixture& value):f(value){}
    void atan2_4202f7d0(const Entry& entry,const View& fp)override{f.effects.method(Primitive::Atan2,entry,fp);}
    void fmod_42031040(const Entry& entry,const View& fp)override{f.effects.method(Primitive::Fmod,entry,fp);}
    void grow_412f0f50(const Entry&,const View&)override{throw std::runtime_error("empty real collection cannot grow");}
};
void connected_real_collection() {
    Fixture f(false);UnusedCacheAlgorithms unused;CollectionMathBridge math(f);
    const U slot=Effects::owner+f.e.target*68;
    f.e.put(slot+0x20,0x1A0000);f.e.put(slot+0x2C,0);f.e.put(slot+0x30,0);
    f.e.put(Effects::entry+0x80,0);f.e.put(Effects::entry,0);f.e.put(Effects::entry+4,0);
    f.e.put(Effects::context+0xF64,f.e.get(Effects::time));
    fc::CandidatePointerInsertNativeComponents growth{unused};
    fc::TargetFeedbackCollectionNativeComponents collection{f.data,f.effects,f.effects,math,f.backend,{}};
    fc::TargetFeedbackCompactNativeComponents compact{collection,unused,growth};
    fc::TargetFeedbackReaderNativeComponents common{f.common,f.data,f.effects,f.effects,f.effects,f.effects,unused,f.effects,f.operands,f.backend};
    fc::TargetFeedbackReaderBaselineNativeComponents source{common,compact};
    fc::read_target_feedback_reader_with_abi_baseline_ordinary(f.parent,f.cpu,f.fp,f.flags,source,f.origins);
    f.normal();require(f.cpu.reg(R::Eax).read()==0&&f.e.get(Effects::reason)==4,"modern reader derives empty-ring result through real collection source");
    require(f.e.collection_count==0,"real collection route never invokes the authored complete-collection callback");
    require(std::count(f.calls.begin(),f.calls.end(),0x414C3920u)==1,"real collector reaches its exact atan2 CALL");
    require(std::count_if(f.calls.begin(),f.calls.end(),[](U site){return site>=0x414C3840&&site<0x414C4460;})==4,"empty real collector owns one atan2 and three fmod calls");
    require(f.e.get(Fixture::frame+0x24)==0&&f.e.get(Fixture::frame+0x28)==0&&f.e.get(Fixture::frame+0x2C)==0,"real collector preserves actual empty physical pointer descriptor");
}
void connected_real_predicate() {
    for(bool above:{false,true}) {
        Fixture f(false);UnusedCacheAlgorithms unused;
        f.e.memory[Effects::entry+0xB0]=4;f.e.put(Effects::entry+0x90,0x87654321);
        f.e.put(Effects::context+0xF64,bits(above?110.0f:100.0f));f.e.entity=0;
        f.on_return=[](Fixture&,Primitive primitive,const Entry&,Phase&){
            if(primitive==Primitive::Predicate)throw std::runtime_error("modern reader must enter actual predicate source");
        };
        fc::CandidatePointerInsertNativeComponents growth{unused};
        fc::TargetFeedbackCollectionNativeComponents collection{f.data,f.effects,f.effects,unused,f.backend,{}};
        fc::TargetFeedbackCompactNativeComponents compact{collection,unused,growth};
        fc::TargetFeedbackReaderBaselineNativeComponents source{f.components,compact};
        fc::read_target_feedback_reader_with_abi_baseline_ordinary(f.parent,f.cpu,f.fp,f.flags,source,f.origins);
        f.normal();require(f.cpu.reg(R::Eax).read()==(above?0x87654321u:0u),"modern reader consumes real SETA predicate result");
        require(f.e.get(Effects::reason)==(above?1u:0u),"real predicate controls reason1 before entity path");
        require(std::count(f.calls.begin(),f.calls.end(),0x413FEB4Du)==0,"recovered predicate has no opaque completion callback");
        require(std::count(f.calls.begin(),f.calls.end(),0x41313198u)==(above?0:1),"false real predicate proceeds to exact entity virtual call");
        require(std::count_if(f.backend.requests.begin(),f.backend.requests.end(),[](const auto& request){return request.origin.evidence_instruction==0x413353F8;})==1,"reader and predicate share actual numeric state");
    }
}
struct RealVectorAlgorithms final:fc::CandidatePointerInsertNativeEffects {
    Fixture& f;U next=0x210000;std::vector<U> sizes;
    std::vector<std::array<U,3>> copies;std::vector<std::array<U,2>> releases;
    explicit RealVectorAlgorithms(Fixture& value):f(value){}
    U arg(const Entry& entry,U n){return f.get_stack(entry,4+n*4);}
    void complete(const Entry& entry,U result){
        const auto call=entry.native().call;Phase phase;
        require(f.get_stack(entry,0)==call.return_eip,"real reader vector primitive owns exact physical return word");
        for(U n=0;n<8;++n)phase.gp[n]=entry.reg(R(n)).read();
        phase.gp[U(R::Esp)]=call.entry_esp+4;phase.gp[U(R::Eax)]=result;
        phase.fs=f.cpu.exception_chain_head();phase.stack=f.e.memory;
        f.calls.push_back(call.instruction);f.inputs.phases.emplace(call.phase.ordinal,std::move(phase));
    }
    void allocate_41da7b7c(const Entry& entry,const View&)override{
        require(entry.native().call.instruction==0x412F0FD2,"reader allocation entered actual insertion source");
        const U size=arg(entry,0),token=next;next+=0x1000;sizes.push_back(size);f.e.fill(token,size);complete(entry,token);
    }
    void copy_4200c9a0(const Entry& entry,const View&)override{
        const U to=arg(entry,0),from=arg(entry,1),count=arg(entry,2);copies.push_back({to,from,count});
        if(count){const auto bytes=entry.native().storage.read_bytes(from,count);const std::vector<std::uint8_t> owned(bytes.begin(),bytes.end());entry.native().storage.write_bytes(to,owned);}
        complete(entry,to);
    }
    void release_41da7be5(const Entry& entry,const View&)override{releases.push_back({arg(entry,0),arg(entry,1)});complete(entry,0);}
    void length_failure_412a24c0(const Entry&,const View&)override{throw std::runtime_error("unreached connected vector length terminal");}
    void invalid_header_42028cef(const Entry&,const View&)override{throw std::runtime_error("unreached connected vector allocation terminal");}
};
void connected_real_vectors() {
    Fixture f(false);UnusedCacheAlgorithms unused;CollectionMathBridge math(f);RealVectorAlgorithms algorithms(f);
    const U ring_cell=0x1A0000,ring=0x1A1000,array=0x1A2000,slot=Effects::owner+f.e.target*68;
    const U sequence=f.e.sequence(6,0,0);f.e.fill(sequence+0x18,0x20);f.e.memory[sequence+0x19]=1;f.e.memory[sequence+0x34]=1;
    f.e.put(slot+0x20,ring_cell);f.e.put(slot+0x2C,0);f.e.put(slot+0x30,1);
    f.e.put(ring_cell,ring);f.e.put(ring+4,array);f.e.put(ring+8,8);f.e.put(array,sequence);
    f.e.put(Effects::context+0xF64,f.e.get(Effects::time));f.e.put(Effects::entry,0);f.e.put(Effects::entry+4,0);
    f.e.memory[Effects::entry+0xB0]=0x80;
    f.on_return=[](Fixture&,Primitive primitive,const Entry&,Phase&){
        if(primitive==Primitive::Collect||primitive==Primitive::Grow||primitive==Primitive::Append||primitive==Primitive::Destroy)
            throw std::runtime_error("modern reader must enter recovered collector and vector bodies");
    };
    fc::CandidatePointerInsertNativeComponents growth{algorithms};
    fc::TargetFeedbackCollectionNativeComponents collection{f.data,f.effects,f.effects,math,f.backend,{}};
    fc::TargetFeedbackCompactNativeComponents compact{collection,f.effects,growth};
    fc::TargetFeedbackReaderBaselineNativeComponents source{f.components,compact};
    fc::read_target_feedback_reader_with_abi_baseline_ordinary(f.parent,f.cpu,f.fp,f.flags,source,f.origins);
    f.normal();require(f.cpu.reg(R::Eax).read()==3,"real collector and vector source preserve default option ranking");
    require(f.e.collection_count==0&&f.e.append_calls==0&&f.e.growth_calls==0&&f.e.destructions.empty(),"connected reader consumes no completed collector/vector callbacks");
    require(algorithms.sizes==std::vector<U>({4,4,8,12,16}),"real collector and four default option insertions request literal native capacities");
    require(algorithms.copies==std::vector<std::array<U,3>>{{0x210000,0,0},{0x211000,0,0},{0x212000,0x211000,4},{0x213000,0x212000,8},{0x214000,0x213000,12}},"joined vector source issues exact prefix copies before publishing descriptors");
    require(algorithms.releases==std::vector<std::array<U,2>>{{0x211000,4},{0x212000,8},{0x213000,12},{0x214000,16}},"real insertion and destruction release actual prior and final capacities");
    require(f.e.releases==std::vector<std::array<U,2>>{{0x210000,4}},"reader also releases the real collector allocation through its distinct native site");
    const std::array<U,4> options{0,3,2,1};
    for(U n=0;n<options.size();++n)require(f.e.get(0x214000+n*4)==options[n],"all four source option values retain original insertion order through cleanup");
    for(U offset:{0x18u,0x78u})require(f.e.get(Fixture::frame+offset)==0&&f.e.get(Fixture::frame+offset+4)==0&&f.e.get(Fixture::frame+offset+8)==0,"real destruction clears physical local descriptor after cleanup");
}
}
int main(){try{for(bool trace:{false,true}){reader_native_fixture::early_routes(trace);reader_native_fixture::current_and_options(trace);reader_native_fixture::math_and_history(trace);reader_native_fixture::frames_and_failures(trace);reader_native_fixture::cold_properties_and_release(trace);reader_native_fixture::nonfinite_and_loop_routes(trace);}reader_native_fixture::connected_cache_miss();reader_native_fixture::connected_real_collection();reader_native_fixture::connected_real_predicate();reader_native_fixture::connected_real_vectors();
    reader_native_fixture::require(reader_native_fixture::coverage.size()==1230,"all1230 selected native reader source rows must remain covered");
    std::ofstream out("feedback-reader-coverage.txt");for(U address:reader_native_fixture::coverage)out<<std::hex<<address<<'\n';
    std::cout<<"feedback reader native: "<<(reader_native_fixture::native_checks+checks)<<" checks passed; "<<reader_native_fixture::coverage.size()<<" of1230 selected rows reached\n";return 0;
}catch(const std::exception& error){std::cerr<<"native reader after "<<(reader_native_fixture::native_checks+checks)<<": "<<error.what()<<'\n';return 1;}}
