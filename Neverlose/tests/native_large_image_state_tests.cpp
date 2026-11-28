#include "fc/candidate_native_fp_large_image.hpp"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <vector>

namespace allocation_fault {
bool tracking=false;std::size_t count=0,fail_at=static_cast<std::size_t>(-1);
void begin(std::size_t n=static_cast<std::size_t>(-1)){count=0;fail_at=n;tracking=true;}
std::size_t end(){tracking=false;return count;}
}
void* operator new(std::size_t n){
    if(allocation_fault::tracking&&allocation_fault::count++==allocation_fault::fail_at){allocation_fault::tracking=false;throw std::bad_alloc();}
    if(void* p=std::malloc(n?n:1))return p;throw std::bad_alloc();
}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete[](void* p)noexcept{std::free(p);}
void operator delete[](void* p,std::size_t)noexcept{std::free(p);}

namespace {
using namespace fc;using U=std::uint32_t;using W=std::uint64_t;
using F=CandidateNativeFpField;using K=CandidateNativeFpFieldKey;using B=CandidateNativeFpBytes;
using I=CandidateNativeLargeFpInstruction;using E=CandidateNativeLargeFpEffects;
using R=CandidateNativeRegister;using Op=CandidateNativeLargeFpOpcode;
constexpr K cw{F::X87ControlWord,0},sw{F::X87StatusWord,0},tags{F::X87TagWord,0};
constexpr U All=0x8D5;std::size_t checks=0;
void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn&& fn){bool yes=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){yes=true;}check(yes,"expected unsupported Large108 path");}
U key(K k){return static_cast<U>(k.field)*8u+k.index;}
B bytes(U value,U n){B b{};b.size=static_cast<std::uint8_t>(n);for(U i=0;i<n;++i)b.bytes[i]=static_cast<std::uint8_t>(value>>(8u*i));return b;}
std::span<const std::uint8_t> span(const B& b){return {b.bytes.data(),b.size};}
U word(const B& b){U v{};for(U i=0;i<std::min<U>(b.size,4);++i)v|=U(b.bytes[i])<<(8u*i);return v;}
void put(CandidateNativeX87Image108& a,U p,U v,U n){for(U i=0;i<n;++i)a[p+i]=static_cast<std::uint8_t>(v>>(8u*i));}
CandidateNativeX87ReservedEnvironment32 reserved(){CandidateNativeX87ReservedEnvironment32 r{};for(U p:std::array<U,8>{2,3,6,7,10,11,26,27})r.bits[p]=r.known_mask[p]=0xFF;r.known_mask[19]=0xF8;return r;}
I save_request(){I i{};i.opcode=Op::FnsaveProtected32;i.layout=CandidateNativeX87ImageLayout::Protected32Operand32;i.origin.evidence_instruction=0x4204627C;i.captured_save_reserved=reserved();return i;}
I restore_request(){I i{};i.opcode=Op::FrstorProtected32;i.layout=CandidateNativeX87ImageLayout::Protected32Operand32;i.origin.evidence_instruction=0x42046288;
    CandidateNativeX87Image108 a{};a.fill(static_cast<std::uint8_t>(0x53));put(a,0,0x027F,2);put(a,4,0xFFFF,2);put(a,8,0xFFFF,2);put(a,12,0x11223344,4);put(a,16,0x1234,2);put(a,18,0x0432,2);put(a,20,0x55667788,4);put(a,24,0x5678,2);i.captured_restore=a;return i;}
struct Inputs final:CandidateNativeFpInputs{
    struct Read{W phase;K field;U offset,count;};std::vector<Read> calls;
    std::map<U,B> values;bool fail_all=false;std::optional<U> missing,short_field;std::function<void()> on_read;
    Inputs(){
        values[key(cw)]=bytes(0x0040,2);values[key(sw)]=bytes(0x8081,2);values[key(tags)]=bytes(0xFFFF,2);
        for(U p=0;p<8;++p){B b{};b.size=10;for(U n=0;n<10;++n)b.bytes[n]=static_cast<std::uint8_t>(p*19+n+1);values[key({F::X87PhysicalRegister,static_cast<std::uint8_t>(p)})]=b;}
        values[key({F::X87Opcode,0})]=bytes(0x0432,2);values[key({F::X87InstructionPointer,0})]=bytes(0x11223344,4);
        values[key({F::X87InstructionSelector,0})]=bytes(0x1234,2);values[key({F::X87DataPointer,0})]=bytes(0x55667788,4);values[key({F::X87DataSelector,0})]=bytes(0x5678,2);
    }
    std::span<const std::uint8_t> read(W phase,K k,U offset,U n){calls.push_back({phase,k,offset,n});auto hook=std::move(on_read);if(hook)hook();if(fail_all||missing==key(k)||!values.contains(key(k)))throw UnsupportedCandidateNativeAbiPath("authored unavailable Large108 input");const auto& b=values.at(key(k));if(offset+n>b.size)throw UnsupportedCandidateNativeAbiPath("authored field extent");return {b.bytes.data()+offset,n-(short_field==key(k)&&n?1u:0u)};}
    std::span<const std::uint8_t> bytes_at_entry(K k,U p,U n)override{return read(0,k,p,n);}
    std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase phase,K k,U p,U n)override{return read(phase.ordinal,k,p,n);}
};
struct Storage final:CandidateStorageEffects{
    std::array<std::uint8_t,0x5000> data{};std::optional<U> failed_prefix,short_count;U writes=0,reads=0;
    Storage(){data.fill(0xA5);}
    std::span<std::uint8_t> bind_bytes(U p,U n)override{if(p>data.size()||n>data.size()-p)throw UnsupportedCandidateNativeAbiPath("authored unavailable memory");return {data.data()+p,n};}
    std::span<const std::uint8_t> read_bytes(U p,U n)override{++reads;auto b=bind_bytes(p,n);return b.first(short_count?std::min(n,*short_count):n);}
    void write_bytes(U p,std::span<const std::uint8_t> b)override{++writes;auto dest=bind_bytes(p,static_cast<U>(b.size()));const U n=failed_prefix?std::min<U>(*failed_prefix,static_cast<U>(b.size())):static_cast<U>(b.size());std::copy_n(b.begin(),n,dest.begin());if(failed_prefix)throw UnsupportedCandidateNativeAbiPath("authored partial memory write");}
    U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("unused allocation");}
    void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("unused copy");}
    void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("unused disposal");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("unused aligned disposal");}
};
struct AbiInputs final:CandidateNativeAbiInputs{
    std::array<std::uint8_t,16> scratch{};
    std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase,U,U n)override{if(n>scratch.size())throw UnsupportedCandidateNativeAbiPath("short authored phase");return {scratch.data(),n};}
    U register_after_call(CandidateNativeCallPhase,R r)override{return r==R::Esp?0x3000:0xF1230000u+static_cast<U>(r);}
    U exception_chain_head_at_entry()override{return 0x1111;}
    U exception_chain_head_after_call(CandidateNativeCallPhase)override{return 0x2222;}
};
struct Case{
    Inputs inputs;Storage storage;AbiInputs abi_inputs;CandidateNativeAbiState cpu;
    CandidateNativeFpState fp;CandidateNativeConditionState conditions;
    CandidateNativeLargeFpSourceJoinBackend backend;
    explicit Case(W identity=108):cpu(storage,{0,0x5000,"authored shared Large108 stack"},abi_inputs,identity),fp(inputs,identity),conditions(identity),backend(CandidateNativeLargeFpProcessorProfile::ObservedAmdProtected32SourceJoin){cpu.define_register(R::Esp,0x3000);conditions.apply({All,0x845,0});}
    auto prepare(const I& i){return prepare_native_large_fp_instruction(fp,conditions,i,backend);}
};
void invalid_access(CandidateNativeLargeFpPrepared& p){rejected([&]{(void)p.completion();});rejected([&]{(void)p.writeback();});rejected([&]{(void)p.result_destination();});rejected([&]{(void)p.captured_output_bytes();});rejected([&]{(void)p.delivery();});}
void restore_and_save(){
    Case f;f.inputs.fail_all=true;auto i=restore_request();auto old=f.fp.snapshot_view();auto p=f.prepare(i);
    check(f.inputs.calls.empty(),"restore acquired overwritten old x87 or unrelated SIMD state");check(!p.captured_output_bytes()&&!p.delivery(),"restore invented output or delivery");
    commit_native_large_fp_instruction(f.fp,f.conditions,p);check(word(f.fp.read_field(cw,0,2))==0x027F&&word(f.fp.read_field(sw,0,2))==0x7F7F,"actual restored architectural words");
    check(word(f.fp.read_field(tags,0,2))==0xFFFF,"empty full tags retained");check(f.conditions.read(All)==0x845,"large restore changed integer condition values");
    for(U slot=0;slot<8;++slot){const auto b=f.fp.read_field({F::X87PhysicalRegister,static_cast<std::uint8_t>((7+slot)&7)},0,10);check(std::equal(b.bytes.begin(),b.bytes.begin()+10,i.captured_restore->begin()+28+10*slot),"actual raw bytes in restored physical register");}
    rejected([&]{(void)old->read_field(cw,0,2);});rejected([&]{(void)f.fp.read_field({F::XmmRegister,0},0,1);});invalid_access(p);
    Case s;auto save=s.prepare(save_request());auto output=save.captured_output_bytes();check(output.has_value(),"save omitted owned108 output");
    check(word(s.fp.read_field(cw,0,2))==0x0040&&word(s.fp.read_field(sw,0,2))==0x8081,"prepare prematurely reset or rejected pending serialized state");
    auto moved=std::move(save);invalid_access(save);check(moved.captured_output_bytes()==output,"move changed owned image");
    commit_native_large_fp_instruction(s.fp,s.conditions,moved);check(word(s.fp.read_field(cw,0,2))==0x037F&&word(s.fp.read_field(sw,0,2))==0&&word(s.fp.read_field(tags,0,2))==0xFFFF,"complete exact environment reset");
    for(U r=0;r<8;++r){const K k{F::X87PhysicalRegister,static_cast<std::uint8_t>(r)};check(s.fp.read_field(k,0,10).bytes==s.inputs.values.at(key(k)).bytes,"save reset erased physical raw register");}
    check(s.conditions.read(All)==0x845,"save changed integer conditions");invalid_access(moved);rejected([&]{commit_native_large_fp_instruction(s.fp,s.conditions,moved);});
    check(std::none_of(s.inputs.calls.begin(),s.inputs.calls.end(),[](auto x){return x.field.field==F::XmmRegister||x.field.field==F::Mxcsr;}),"save acquired unrelated SIMD state");
}
I checked_restore(Storage& memory,U address){auto i=restore_request();const auto b=memory.read_bytes(address,108);if(b.size()!=108)throw UnsupportedCandidateNativeAbiPath("actual restore input short");std::copy(b.begin(),b.end(),i.captured_restore->begin());return i;}
void memory_prefixes(){
    for(U done=0;done<108;++done){Case f;auto p=f.prepare(save_request());const auto output=*p.captured_output_bytes();f.storage.failed_prefix=done;
        rejected([&]{f.storage.write_bytes(0x2000,output);commit_native_large_fp_instruction(f.fp,f.conditions,p);});
        for(U n=0;n<108;++n)check(f.storage.data[0x2000+n]==(n<done?output[n]:0xA5),"actual partial108 memory prefix");
        check(word(f.fp.read_field(cw,0,2))==0x0040&&word(f.fp.read_field(sw,0,2))==0x8081,"failed store committed reset");check(f.cpu.reg(R::Esp).read()==0x3000&&f.conditions.read(All)==0x845,"failed store changed stack or conditions");
    }
    Case full;auto p=full.prepare(save_request());const auto output=*p.captured_output_bytes();full.storage.write_bytes(0x2000,output);commit_native_large_fp_instruction(full.fp,full.conditions,p);check(word(full.fp.read_field(sw,0,2))==0&&std::equal(output.begin(),output.end(),full.storage.data.begin()+0x2000),"successful complete108 store precedes reset");
    for(U n=0;n<108;++n){Case f;const auto old=bytes(0x0040,2);f.fp.write_field(cw,0,span(old));f.storage.short_count=n;
        rejected([&]{auto request=checked_restore(f.storage,0x2000);auto unused=f.prepare(request);(void)unused;});
        check(word(f.fp.read_field(cw,0,2))==0x0040&&f.inputs.calls.empty(),"short actual108 read changed/acquired FP state");
    }
    Case alias;auto i=restore_request();std::copy(i.captured_restore->begin(),i.captured_restore->end(),alias.storage.data.begin()+0x3000);auto captured=checked_restore(alias.storage,alias.cpu.reg(R::Esp).read());
    alias.storage.data[0x3000]=0;auto restored=alias.prepare(captured);commit_native_large_fp_instruction(alias.fp,alias.conditions,restored);check(word(alias.fp.read_field(cw,0,2))==0x027F,"restore capture aliased later mutable memory");
}
struct Ordinary final:CandidateNativeFpInstructionBackend{CandidateNativeFpInstructionEffects prepare_instruction(const CandidateNativeFpInstruction&,const CandidateNativeFpReadView&)override{CandidateNativeFpInstructionEffects e{};e.completion=CandidateNativeFpCompletion::Advanced;return e;}};
CandidateNativeFpInstruction ordinary_request(){CandidateNativeFpInstruction i{};i.opcode=CandidateNativeFpOpcode::Wait;i.origin.evidence_instruction=0x4204627B;return i;}
void generations_and_identities(){
    Case a,b;auto p=a.prepare(restore_request());rejected([&]{commit_native_large_fp_instruction(b.fp,a.conditions,p);});rejected([&]{commit_native_large_fp_instruction(a.fp,b.conditions,p);});check(!p.captured_output_bytes(),"foreign commit consumed valid ticket");
    CandidateNativeConditionState other(999);rejected([&]{(void)prepare_native_large_fp_instruction(a.fp,other,restore_request(),a.backend);});
    for(U which=0;which<5;++which){Case f;auto t=f.prepare(restore_request());if(which==0)f.conditions.apply({1,1,0});else if(which==1){const auto v=bytes(0x0040,2);f.fp.write_field(cw,0,span(v));}else if(which==2)f.fp.copy_field({F::XmmRegister,1},0,{F::XmmRegister,0},0,1);else if(which==3)f.fp.unbind_environment_field({F::X87InstructionPointer,0});else{Ordinary o;auto q=f.fp.prepare_instruction(ordinary_request(),o,f.conditions);f.fp.commit_instruction(q,f.conditions);}invalid_access(t);rejected([&]{commit_native_large_fp_instruction(f.fp,f.conditions,t);});}
    Case reverse;Ordinary o;auto ordinary=reverse.fp.prepare_instruction(ordinary_request(),o,reverse.conditions);auto large=reverse.prepare(restore_request());commit_native_large_fp_instruction(reverse.fp,reverse.conditions,large);rejected([&]{reverse.fp.commit_instruction(ordinary,reverse.conditions);});
    Case lazy;auto t=lazy.prepare(restore_request());(void)lazy.fp.read_field(cw,0,2);commit_native_large_fp_instruction(lazy.fp,lazy.conditions,t);check(word(lazy.fp.read_field(cw,0,2))==0x027F,"lazy materialization falsely invalidated ticket");
    std::optional<CandidateNativeLargeFpPrepared> expired;
    {Inputs in;CandidateNativeFpState fp(in,77);CandidateNativeConditionState c(77);CandidateNativeLargeFpSourceJoinBackend backend(CandidateNativeLargeFpProcessorProfile::ObservedAmdProtected32SourceJoin);expired.emplace(prepare_native_large_fp_instruction(fp,c,restore_request(),backend));}
    invalid_access(*expired);
    for(bool expire_fp:{false,true}){
        Inputs in;auto fp=std::make_unique<CandidateNativeFpState>(in,78);auto c=std::make_unique<CandidateNativeConditionState>(78);
        CandidateNativeLargeFpSourceJoinBackend backend(CandidateNativeLargeFpProcessorProfile::ObservedAmdProtected32SourceJoin);
        auto ticket=prepare_native_large_fp_instruction(*fp,*c,restore_request(),backend);
        if(expire_fp)fp.reset();else c.reset();invalid_access(ticket);
    }
}
void opaque_and_allocation(){
    for(bool complete:{false,true}){Case f;auto p=f.prepare(restore_request());const auto call=f.cpu.begin_call(0x420454D7,5);
        {CandidateNativeOpaqueFpCall guard(call,f.cpu,f.fp,f.conditions);invalid_access(p);if(complete)guard.complete();}
        invalid_access(p);rejected([&]{commit_native_large_fp_instruction(f.fp,f.conditions,p);});
        if(!complete){rejected([&]{f.fp.write_field(cw,0,{});});rejected([&]{f.conditions.apply({All,0,0});});rejected([&]{f.cpu.define_register(R::Eax,0);});}
    }
    Case f;auto p=f.prepare(restore_request());allocation_fault::begin(0);commit_native_large_fp_instruction(f.fp,f.conditions,p);const auto allocations=allocation_fault::end();check(allocations==0,"large atomic commit allocated");
    Case fail;const auto old=bytes(0x0040,2);fail.fp.write_field(cw,0,span(old));bool threw=false;allocation_fault::begin(0);try{auto unused=fail.prepare(restore_request());(void)unused;}catch(const std::bad_alloc&){threw=true;}allocation_fault::end();check(threw&&word(fail.fp.read_field(cw,0,2))==0x0040&&fail.conditions.read(All)==0x845,"prepare allocation failure changed live state");
}
struct Mutator final:CandidateNativeLargeFpInstructionBackend{
    CandidateNativeLargeFpSourceJoinBackend real{CandidateNativeLargeFpProcessorProfile::ObservedAmdProtected32SourceJoin};std::function<void(E&)> mutate;
    E prepare_large_instruction(const I& i,const CandidateNativeFpReadView& view)override{auto e=real.prepare_large_instruction(i,view);mutate(e);return e;}
};
struct Preset final:CandidateNativeLargeFpInstructionBackend{E effects;E prepare_large_instruction(const I&,const CandidateNativeFpReadView&)override{return effects;}};
void malformed_and_missing(){
    std::vector<std::function<void(E&)>> bad{
      [](E& e){e.completion=CandidateNativeFpCompletion::Unspecified;},[](E& e){e.completion=CandidateNativeFpCompletion::ExceptionDelivered;},
      [](E& e){e.delivery=CandidateNativeFpDelivery{};},[](E& e){e.writeback=CandidateNativeFpWriteback::Suppressed;},
      [](E& e){e.result_destination=CandidateNativeFpResultDestination::LowAx;},[](E& e){e.write_count=0;},[](E& e){e.write_count=17;},
      [](E& e){e.writes[0].captured.size=0;},[](E& e){e.writes[0].captured.size=17;},[](E& e){e.writes[0].captured.size=1;},
      [](E& e){e.writes[0].offset=1;},[](E& e){e.writes[0].field.index=8;},[](E& e){e.writes[0].field.field=static_cast<F>(999);},
      [](E& e){e.writes[1]=e.writes[0];},[](E& e){e.writes[0].captured.bytes[0]^=1;},[](E& e){e.memory_output.reset();},
      [](E& e){(*e.memory_output)[107]^=1;},[](E& e){e.writes[0].field={F::Mxcsr,0};}};
    for(auto mutate:bad){Case f;Mutator m;m.mutate=mutate;rejected([&]{auto unused=prepare_native_large_fp_instruction(f.fp,f.conditions,save_request(),m);(void)unused;});check(word(f.fp.read_field(cw,0,2))==0x0040&&f.conditions.read(All)==0x845,"bad save effects changed live state");}
    for(U which=0;which<5;++which){Case f;Mutator m;m.mutate=[which](E& e){if(which==0)e.memory_output=CandidateNativeX87Image108{};else if(which==1)e.writeback=CandidateNativeFpWriteback::Produced;else if(which==2)e.writes[0].captured.bytes[0]^=1;else if(which==3)e.writes[1]=e.writes[0];else e.writes[8].captured.bytes[0]^=1;};rejected([&]{auto unused=prepare_native_large_fp_instruction(f.fp,f.conditions,restore_request(),m);(void)unused;});check(f.inputs.calls.empty(),"invalid restore effects acquired old FP fields");}
    for(U which=0;which<6;++which){Case f;auto i=save_request();if(which==0)i.opcode=static_cast<Op>(999);else if(which==1)i.layout=static_cast<CandidateNativeX87ImageLayout>(999);else if(which==2)i.captured_restore=CandidateNativeX87Image108{};else if(which==3)i.captured_save_reserved.reset();else if(which==4)i.captured_save_reserved->known_mask[19]=0;else i.captured_save_reserved->known_mask[2]=0;rejected([&]{auto unused=f.prepare(i);(void)unused;});}
    for(bool short_input:{false,true})for(const auto& [field,value]:Inputs{}.values){(void)value;Case f;if(short_input)f.inputs.short_field=field;else f.inputs.missing=field;rejected([&]{auto unused=f.prepare(save_request());(void)unused;});check(f.conditions.read(All)==0x845,"missing genuine serialized field changed conditions");}
    for(bool change_fp:{false,true}){Case f;Mutator m;m.mutate=[&](E&){if(change_fp){const auto b=bytes(0x1234,2);f.fp.write_field(cw,0,span(b));}else f.conditions.apply({All,0x40,0});};
        rejected([&]{auto unused=prepare_native_large_fp_instruction(f.fp,f.conditions,restore_request(),m);(void)unused;});
        check(change_fp?word(f.fp.read_field(cw,0,2))==0x1234:f.conditions.read(All)==0x40,"stale preparation rolled back an actual external semantic mutation");
    }
    Case reference,validation;Preset preset;preset.effects=reference.backend.prepare_large_instruction(save_request(),reference.fp);
    validation.inputs.on_read=[&]{validation.conditions.apply({All,0x40,0});};
    rejected([&]{auto unused=prepare_native_large_fp_instruction(validation.fp,validation.conditions,save_request(),preset);(void)unused;});
    check(validation.conditions.read(All)==0x40&&word(validation.fp.read_field(cw,0,2))==0x0040,"post-validator generation check missed a materialization callback mutation");
    rejected([&]{CandidateNativeLargeFpSourceJoinBackend bad_profile(static_cast<CandidateNativeLargeFpProcessorProfile>(999));});
}
}
int main(){try{restore_and_save();memory_prefixes();generations_and_identities();opaque_and_allocation();malformed_and_missing();std::cout<<"native Large108 shared state: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){allocation_fault::end();std::cerr<<"Large108 state after "<<checks<<": "<<e.what()<<'\n';return 1;}}
