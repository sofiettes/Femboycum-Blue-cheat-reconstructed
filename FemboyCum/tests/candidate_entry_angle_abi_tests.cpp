#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_native_abi.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <functional>
#include <iostream>
#include <map>
#include <numbers>
#include <optional>
#include <vector>
#include <xmmintrin.h>

namespace {
using U=std::uint32_t;using W=std::uint64_t;using Register=fc::CandidateNativeRegister;
using Phase=fc::CandidateNativeCallPhase;using Call=fc::CandidateNativeCallBoundary;
std::size_t checks{};
void check(bool value,const char* reason){++checks;if(!value)throw std::runtime_error(reason);}
U bits(float value){return std::bit_cast<U>(value);}
struct Missing final:std::runtime_error{Missing():std::runtime_error("missing authored native input") {}};
struct ActualFailure final:std::runtime_error{ActualFailure():std::runtime_error("reached authored actual CRT failure") {}};
template<class F>void unsupported(F&& function){
    bool caught{};try{function();}catch(const fc::UnsupportedCandidateNativeAbiPath&){caught=true;}
    catch(const fc::UnsupportedCandidateEntryStatePath&){caught=true;}check(caught,"explicit unsupported source boundary");
}
template<class E,class F>void caught(F&& function){bool yes{};try{function();}catch(const E&){yes=true;}check(yes,"actual named input/effect failure propagated");}
struct Region{U token;std::vector<std::uint8_t> bytes;};
struct Snapshot{std::vector<Region> regions;std::array<U,8> registers;};
struct Access{U token,count;};
struct ByteRequest{Phase phase;U token,count;};
struct MathCall{bool sine;double argument;Call call;};
struct Fixture final:fc::CandidateStorageEffects,fc::CandidateEntryCollectionEffects,
    fc::CandidateEntryStateEffects,fc::CandidateNativeAbiInputs{
    static constexpr U stack=0x01000000,P=stack+0x2000,S=P-0x8C,parent=P+0x10;
    static constexpr U angles=0x02000000,alternate=angles+0x100;
    static constexpr U output0=0x03000000,output1=output0+0x40,output2=output0+0x80;
    static constexpr U saved_bp=0x11112222,saved_bx=0x33334444,saved_si=0x55556666,saved_di=0x77778888;
    std::vector<Region> regions{{stack,std::vector<std::uint8_t>(0x4000,0xA5)},
        {angles,std::vector<std::uint8_t>(0x200,0xA5)},{output0,std::vector<std::uint8_t>(0x200,0xA5)}};
    std::map<std::pair<W,W>,Snapshot> snapshots;
    std::vector<Access> reads,writes;
    std::vector<ByteRequest> byte_requests;
    std::vector<std::pair<Phase,Register>> register_requests;
    std::vector<std::array<U,3>> frames;
    std::vector<MathCall> math_calls;
    std::function<void(Fixture&,const fc::CandidateNativePrimitiveCallContext&)> on_math;
    std::optional<U> missing_snapshot,short_snapshot,missing_read;
    U body_bp=angles,body_bx=output0,body_di=output1,body_si=output2;
    U fail_math{},legacy_calls{},math_entries{};
    bool missing_frame{},wrong_frame{},provide_abi=true,allow_legacy{};
    std::unique_ptr<fc::CandidateNativeAbiState> abi;
    Call outer{};
    Fixture(){xyz(angles,0,0,0);xyz(alternate,0,0,0);}
    std::span<std::uint8_t> raw(U token,U count){
        for(auto& region:regions){const W begin=token,end=begin+count;
            if(begin>=region.token&&end<=W(region.token)+region.bytes.size())return{region.bytes.data()+(token-region.token),count};}
        throw Missing{};
    }
    std::span<std::uint8_t> bind_bytes(U token,U count)override{return raw(token,count);}
    std::span<const std::uint8_t> read_bytes(U token,U count)override{
        reads.push_back({token,count});if(missing_read&&token==*missing_read)throw Missing{};return raw(token,count);
    }
    void write_bytes(U token,std::span<const std::uint8_t> value)override{
        writes.push_back({token,static_cast<U>(value.size())});const auto target=raw(token,static_cast<U>(value.size()));
        if(!value.empty())std::memmove(target.data(),value.data(),value.size());
    }
    U word(U token){const auto bytes=raw(token,4);U value;std::memcpy(&value,bytes.data(),4);return value;}
    void put(U token,U value){const auto bytes=raw(token,4);std::memcpy(bytes.data(),&value,4);}
    void xyz(U token,float x,float y,float z){put(token,bits(x));put(token+4,bits(y));put(token+8,bits(z));}
    std::vector<std::uint8_t> saved(U token,U count){const auto bytes=raw(token,count);return{bytes.begin(),bytes.end()};}
    void start(U site=0x4146BD47){
        put(P,angles);put(P+4,output0);put(P+8,output1);put(P+0xC,output2);
        abi=std::make_unique<fc::CandidateNativeAbiState>(*this,
            fc::CandidateNativeStackBounds{stack,stack+0x4000,"authored complete reached CPU-stack-address contract"},*this,31);
        abi->define_register(Register::Esp,P);abi->define_register(Register::Ebp,saved_bp);
        abi->define_register(Register::Ebx,saved_bx);abi->define_register(Register::Esi,saved_si);abi->define_register(Register::Edi,saved_di);
        reads.clear();writes.clear();outer=abi->begin_call(site,5);
    }
    void execute(){fc::candidate_entry_angle_vectors_with_abi_ordinary(outer,parent,*abi,*this,*this);}
    void run(U site=0x4146BD47){start(site);execute();}
    fc::CandidateCollectionCallFrame frame_for_call(U callee,U site,U origin)override{
        frames.push_back({callee,site,origin});if(missing_frame)throw Missing{};
        check(callee==0x41574070&&site==outer.instruction&&origin==parent,"actual angle frame acquisition site/origin");
        check(word(P-8)==saved_bp&&word(P-0xC)==saved_bx&&word(P-0x10)==saved_di&&word(P-0x14)==saved_si,
            "all four native prologue saves precede pure frame acquisition");
        return{S+(wrong_frame?4u:0u),0xDEADFADE}; // No formal EBP frame is invented.
    }
    U thread_epoch(U)override{throw Missing{};}U peb_object()override{throw Missing{};}
    U actor_index_virtual28(U)override{throw Missing{};}U integer_virtual34(U)override{throw Missing{};}
    U float_virtual30_return_bits(U)override{throw Missing{};}U context_41343b20(U)override{throw Missing{};}
    U history_index_413341e0(U,U)override{throw Missing{};}U history_4135f0e0(U,U)override{throw Missing{};}
    U fallback_414f2d80_eax()override{throw Missing{};}void format_41bc0660(U,U,U,U)override{throw Missing{};}
    void fill_4200cf20(U,std::uint8_t,U)override{throw Missing{};}
    U allocate_41da7b7c(U)override{throw Missing{};}void copy_4200c9a0(U,U,U)override{throw Missing{};}
    void dispose_41da7be5(U,U)override{throw Missing{};}void dispose_aligned_41da7bf3(U,U,U)override{throw Missing{};}
    U instruction_operand_word(U)override{throw Missing{};}
    U actor_index_virtual28_from_target(U,U,U)override{throw Missing{};}
    U convar_integer_virtual34_from_target(U,U,U)override{throw Missing{};}
    std::uint8_t engine_virtual174_al_from_target(U,U,U)override{throw Missing{};}
    U sin_420338d0_binary32(double argument)override{
        ++legacy_calls;if(!allow_legacy)throw Missing{};return bits(static_cast<float>(std::sin(argument)));
    }
    U cos_42030390_binary32(double argument)override{
        ++legacy_calls;if(!allow_legacy)throw Missing{};return bits(static_cast<float>(std::cos(argument)));
    }
    U math(bool sine,double argument,const fc::CandidateNativePrimitiveCallContext& context){
        ++math_entries;
        static constexpr std::array<U,6> sites{0x415740AF,0x415740CE,0x415740FE,0x4157411D,0x4157414D,0x4157416C};
        const auto ordinal=math_calls.size();check(ordinal<6&&context.call.instruction==sites[ordinal],"all six literal actual CRT sites");
        check(sine==(ordinal%2==0)&&context.call.return_eip==sites[ordinal]+5,"actual sin/cos order and five-byte CALL");
        check(&context.storage==&abi->storage(),"actual CRT receives coherent checked storage");
        const auto return_bytes=context.storage.read_bytes(context.call.entry_esp,4);U return_word;
        std::memcpy(&return_word,return_bytes.data(),4);check(return_word==context.call.return_eip,"native CALL return word precedes actual backend entry");
        const auto argument_bytes=context.storage.read_bytes(context.call.pre_call_esp,8);double actual_argument;
        std::memcpy(&actual_argument,argument_bytes.data(),8);
        check(std::bit_cast<W>(actual_argument)==std::bit_cast<W>(argument),"actual widened argument shares its native stack cell");
        math_calls.push_back({sine,argument,context.call});
        if(on_math)on_math(*this,context);
        if(fail_math==math_calls.size())throw ActualFailure{};
        U returned_esp=context.call.pre_call_esp;
        if(shift_first&&math_calls.size()==1)returned_esp+=0x100;
        const auto phase=context.call.phase;
        snapshots[{phase.invocation,phase.ordinal}]={regions,{body_bx,body_si,body_di,body_bp,returned_esp,
            0xEA000000u+static_cast<U>(phase.ordinal),0xEC000000u+static_cast<U>(phase.ordinal),0xED000000u+static_cast<U>(phase.ordinal)}};
        return bits(static_cast<float>(sine?std::sin(argument):std::cos(argument)));
    }
    bool shift_first{};
    U sin_420338d0_binary32_with_abi(double argument,const fc::CandidateNativePrimitiveCallContext& context)override{
        if(!provide_abi)return fc::CandidateEntryStateEffects::sin_420338d0_binary32_with_abi(argument,context);
        return math(true,argument,context);
    }
    U cos_42030390_binary32_with_abi(double argument,const fc::CandidateNativePrimitiveCallContext& context)override{
        return math(false,argument,context);
    }
    std::span<const std::uint8_t> stack_bytes_after_call(Phase phase,U token,U count)override{
        byte_requests.push_back({phase,token,count});if(missing_snapshot&&token==*missing_snapshot)throw Missing{};
        const auto& snapshot=snapshots.at({phase.invocation,phase.ordinal});
        for(const auto& region:snapshot.regions){const W begin=token,end=begin+count;
            if(begin>=region.token&&end<=W(region.token)+region.bytes.size())return{region.bytes.data()+(token-region.token),short_snapshot&&token==*short_snapshot?count-1:count};}
        throw Missing{};
    }
    U register_after_call(Phase phase,Register reg)override{
        register_requests.emplace_back(phase,reg);return snapshots.at({phase.invocation,phase.ordinal}).registers[static_cast<std::size_t>(reg)];
    }
    U exception_chain_head_at_entry()override{throw Missing{};}
    U exception_chain_head_after_call(Phase)override{throw Missing{};}
};
void exact_vector(Fixture& f,U token,std::array<U,3> expected){for(U i=0;i<3;++i)check(f.word(token+i*4)==expected[i],"independent analytic vector bits");}
void zero_angles_and_source_return(){
    for(U site:{0x4146BD47u,0x4146C3CAu}){
        Fixture f;f.run(site);exact_vector(f,Fixture::output0,{0x3F800000,0,0x80000000});
        exact_vector(f,Fixture::output1,{0,0xBF800000,0x80000000});exact_vector(f,Fixture::output2,{0,0,0x3F800000});
        check(f.math_calls.size()==6&&f.legacy_calls==0&&f.frames.size()==1,"real complete source uses six explicit actual CRT calls only");
        check(f.abi->reg(Register::Esp).read()==Fixture::P&&f.abi->reg(Register::Ebp).read()==Fixture::saved_bp&&
            f.abi->reg(Register::Ebx).read()==Fixture::saved_bx&&f.abi->reg(Register::Edi).read()==Fixture::saved_di&&f.abi->reg(Register::Esi).read()==Fixture::saved_si,
            "actual prologue/POPs and plain RET restore current saved registers without caller cleanup");
        const auto phase=f.math_calls.back().call.phase;
        check(f.abi->reg(Register::Eax).read()==0xEA000000u+static_cast<U>(phase.ordinal),"x87 FSTP32 payload never fabricates native EAX");
        f.abi->reg(Register::Esp)+=0x10;
        check(f.abi->reg(Register::Esp).read()==Fixture::parent,"native caller owns its subsequent ADD ESP,10");
    }
}
void nonzero_finite_rotation_through_both_routes(){
    Fixture native;native.xyz(Fixture::angles,20,-35,15);native.run();
    Fixture ordinary;ordinary.allow_legacy=true;ordinary.xyz(Fixture::angles,20,-35,15);
    fc::candidate_entry_angle_vectors_ordinary(Fixture::angles,Fixture::output0,Fixture::output1,Fixture::output2,
        {Fixture::S,0},ordinary,ordinary);
    // Independent double rotation matrix from degree inputs. Native float
    // normalization/products may round;2e-6 covers those finite errors without
    // using the source's spill layout or packed SSE construction as an oracle.
    const double p=20*std::numbers::pi/180,y=-35*std::numbers::pi/180,r=15*std::numbers::pi/180;
    const double cp=std::cos(p),sp=std::sin(p),cy=std::cos(y),sy=std::sin(y),cr=std::cos(r),sr=std::sin(r);
    const std::array<std::array<double,3>,3> expected{{
        {cp*cy,cp*sy,-sp},
        {-sr*sp*cy+cr*sy,-sr*sp*sy-cr*cy,-sr*cp},
        {cr*sp*cy+sr*sy,cr*sp*sy-sr*cy,cr*cp}}};
    const std::array<U,3> outputs{Fixture::output0,Fixture::output1,Fixture::output2};
    for(std::size_t row=0;row<outputs.size();++row){
        for(U column=0;column<3;++column){
            const double actual=std::bit_cast<float>(native.word(outputs[row]+column*4));
            check(std::abs(actual-expected[row][column])<2e-6,"nonzero native vectors match independent finite rotation matrix within float tolerance");
        }
        check(native.saved(outputs[row],12)==ordinary.saved(outputs[row],12),
            "both real source routes retain identical finite output bits as a secondary check");
    }
    check(native.math_calls.size()==6&&native.legacy_calls==0&&ordinary.legacy_calls==6&&ordinary.math_calls.empty(),
        "nonzero finite case traverses six explicit ABI calls and six ordinary calls separately");
}
void returned_stack_and_missing_reload(){
    Fixture f;f.shift_first=true;f.missing_snapshot=Fixture::S+0x120;
    caught<Missing>([&]{f.run();});
    check(f.word(Fixture::S+0x118)==0&&f.saved(Fixture::S+0x168,16)==std::vector<std::uint8_t>(16,0),
        "actual returned ESP redirects reached FSTP32 and full MOVUPS writes before missing reload");
    check(f.word(Fixture::S+0x18)==0xA5A5A5A5&&f.saved(Fixture::S+0x68,16)==std::vector<std::uint8_t>(16,0xA5),
        "old physical frame spill cells are not retained as false current ESP");
    check(f.math_calls.size()==1&&f.byte_requests.back().token==Fixture::S+0x120&&f.byte_requests.back().count==8,
        "missing actual cached-double reload stops before the first cosine");
    check(f.register_requests.size()==1&&f.register_requests[0].second==Register::Esp&&f.register_requests[0].first==f.math_calls[0].call.phase,
        "only reached physical ESP is acquired before this failure");
}
void pointer_liveness_and_actual_save_aliases(){
    Fixture changed;changed.missing_read=Fixture::angles+4;changed.xyz(Fixture::alternate,0,90,0);
    changed.on_math=[](Fixture& f,const auto&){if(f.math_calls.size()==2)f.body_bp=Fixture::alternate;};
    changed.run();
    check(std::bit_cast<W>(changed.math_calls[2].argument)==0x3FF921FB60000000ull,
        "third actual argument uses changed EBP angle pointer and rounded binary32 ninety-degree product");
    check(std::none_of(changed.register_requests.begin(),changed.register_requests.end(),[&](const auto& item){return item.first==changed.math_calls[0].call.phase&&item.second==Register::Ebp;}),
        "first sine's returned EBP is not eagerly queried before cosine replaces its phase");
    Fixture saves;saves.on_math=[](Fixture& f,const auto&){if(f.math_calls.size()==6)f.body_bx=Fixture::P-0x14;};saves.run();
    check(saves.abi->reg(Register::Esi).read()==0x3F800000&&saves.abi->reg(Register::Edi).read()==0&&
        saves.abi->reg(Register::Ebx).read()==0x80000000&&saves.abi->reg(Register::Ebp).read()==Fixture::saved_bp&&saves.abi->reg(Register::Esp).read()==Fixture::P,
        "real forward stores alias saved SI/DI/BX and are consumed by actual final POPs");
    Fixture redirected;redirected.on_math=[](Fixture& f,const auto&){if(f.math_calls.size()==6)f.body_di=Fixture::P-8;};
    unsupported([&]{redirected.run();});
    check(redirected.word(Fixture::P-8)==0&&redirected.word(Fixture::P-4)==0xBF800000&&redirected.word(Fixture::P)==0x80000000,
        "real right-vector stores overwrite saved BP, actual RET and the earlier angle argument");
    exact_vector(redirected,Fixture::output2,{0,0,0x3F800000});
    check(redirected.abi->reg(Register::Ebp).read()==0&&redirected.abi->reg(Register::Esp).read()==Fixture::P-4,
        "all four POPs finish before a changed closed RET leaves ordinary source continuation");
    check(std::none_of(redirected.byte_requests.begin(),redirected.byte_requests.end(),[](const auto& request){return request.token<=Fixture::P-4&&W(request.token)+request.count>Fixture::P-4;}),
        "source-written RET bytes override older opaque snapshots rather than being rematerialized");
}
void frame_and_actual_failure_prefixes(){
    Fixture missing;missing.missing_frame=true;missing.start();const auto before=missing.saved(Fixture::S,0x78);
    caught<Missing>([&]{missing.execute();});
    check(missing.abi->reg(Register::Esp).read()==Fixture::S&&missing.math_calls.empty()&&missing.reads.empty()&&missing.saved(Fixture::S,0x78)==before,
        "missing frame follows known prologue and precedes argument loads or local initialization");
    check(missing.word(Fixture::P-4)==missing.outer.return_eip&&missing.word(Fixture::P-8)==Fixture::saved_bp&&missing.word(Fixture::P-0xC)==Fixture::saved_bx&&
        missing.word(Fixture::P-0x10)==Fixture::saved_di&&missing.word(Fixture::P-0x14)==Fixture::saved_si,
        "missing frame retains every actual CALL/prologue store");
    Fixture wrong;wrong.wrong_frame=true;unsupported([&]{wrong.run();});check(wrong.reads.empty()&&wrong.math_calls.empty(),"wrong actual argument frame never falls back to a shadow");
    for(U ordinal:{1u,2u,6u}){
        Fixture failing;failing.fail_math=ordinal;
        failing.on_math=[](Fixture& f,const auto& context){const std::array<std::uint8_t,1> byte{0x77};context.storage.write_bytes(Fixture::output0+0x20,byte);(void)f;};
        caught<ActualFailure>([&]{failing.run();});
        check(failing.math_calls.size()==ordinal&&failing.raw(Fixture::output0+0x20,1)[0]==0x77&&failing.word(Fixture::output0)==0xA5A5A5A5,
            "actual CRT throw retains earlier mutations and stops before any vector output");
        unsupported([&]{(void)failing.abi->reg(Register::Esp).read();});
    }
    Fixture absent;absent.provide_abi=false;caught<std::runtime_error>([&]{absent.run();});
    check(absent.legacy_calls==0&&absent.word(Fixture::S-4)==0x415740B4,"missing explicit actual CRT route keeps CALL prefix and has no legacy fallback");
    Fixture short_value;short_value.short_snapshot=Fixture::S+0x20;unsupported([&]{short_value.run();});
    check(short_value.math_calls.size()==1&&short_value.word(Fixture::S+0x18)==0,"short cached-double input fails after completed first FSTP32");
    Fixture argument;argument.missing_read=Fixture::S;
    caught<Missing>([&]{argument.run();});
    check(argument.math_entries==1&&argument.math_calls.empty()&&argument.word(Fixture::S-4)==0x415740B4,
        "argument read fails in actual backend after source CALL word, not at a fabricated pre-CALL load");
    check(argument.word(Fixture::S)==0&&argument.word(Fixture::S+4)==0&&argument.word(Fixture::S+0x18)==0xA5A5A5A5,
        "reached argument failure retains prior double store and occurs before FSTP32");
}
} // namespace
int main(){
    static_assert(sizeof(void*)==4,"authored ABI validation targets x86");
    try{
        check((_mm_getcsr()&0xFFC0u)==0x1F80u,"strict masked nearest/even gradual-underflow SSE domain");
        zero_angles_and_source_return();nonzero_finite_rotation_through_both_routes();
        returned_stack_and_missing_reload();pointer_liveness_and_actual_save_aliases();frame_and_actual_failure_prefixes();
        std::cout<<"candidate entry angle ABI: "<<checks<<" checks passed\n";return 0;
    }catch(const std::exception& error){std::cerr<<"candidate entry angle ABI after "<<checks<<": "<<error.what()<<'\n';return 1;}
}
