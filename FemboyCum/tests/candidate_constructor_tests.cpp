#include "fc/candidate_constructor.hpp"
#include "fc/candidate_history.hpp"
#include "fc/candidate_entry_state.hpp"
#include <algorithm>
#include <bit>
#include <cfenv>
#include <cmath>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
using U=std::uint32_t;unsigned checks{};
void check(bool x,const char* reason){++checks;if(!x)throw std::runtime_error(reason);}
U bits(float x){return std::bit_cast<U>(x);}
struct Failure{};
struct Math final:fc::CandidateGeometryMath{
    double atan2_value(double y,double x)noexcept override{return std::atan2(y,x);}
    double fmod_value(double a,double b)noexcept override{return std::fmod(a,b);}
    float sqrt_value(float a)noexcept override{return std::sqrt(a);}
};
struct Region{std::vector<std::uint8_t> bytes;bool live=true;};
struct Allocation{U payload{},requested{};std::vector<fc::CandidateResultRecord> records;std::array<std::uint8_t,32> header;bool live=true;};
struct Frame{
    U token;fc::CandidateConstructorFrameSite site;U identity;
    std::array<std::uint8_t,0xBC> backing;
    std::span<std::uint8_t,0xB8> bytes{backing.data()+4,0xB8};
};
struct Fixture final:fc::CandidateConstructorEffects,fc::CandidatePopulationEffects{
    static constexpr U arguments=0x10000,descriptor=0x20000,actor=0x100000,alternate_actor=0x110000,cell=0x200000,metadata=0x300000,
        pointer_array=0x400000,owner=0x500000,context=0x600000,entry_base=0x700000,reference=0x800000;
    std::map<U,Region> regions;
    std::map<U,Allocation> allocations;
    std::vector<std::unique_ptr<Frame>> frames;
    std::vector<std::string> events;
    std::vector<std::array<U,2>> frees;
    std::vector<U> index_receivers;
    std::span<std::uint8_t> retained_property;
    std::function<void(const std::string&)> hook;
    Math math;
    U next_allocation{0x1000000},next_frame{0x2000000},index{3},context_value{},history_result{0xFFFFFFFFu};
    U collected_count{},last_collector_actor{},last_mode{},last_a{},last_b{},last_history_context{},last_history_index{},last_forwarded_index{},last_delta{};
    unsigned record_frames{};
    U last_frame_identity{};
    fc::CandidateConstructorFrameSite last_frame_site{};
    Frame* prepared_argument_frame{};
    bool missing_frame{},collector_throw_after_clear{};
    U population_peb{},population_receiver{},population_value{};
    unsigned population_float_calls{};
    explicit Fixture(U count=3):collected_count(count){
        add(arguments,28);add(descriptor,12);add(actor,0x200);add(alternate_actor,0x200);add(cell,4);add(metadata,0x300);add(reference,12);
        add(0x424A0000u,0x80000);add(owner,0x50000);add(context,0x100);
        put(arguments,actor);put(arguments+4,64);put(arguments+8,200);put(arguments+12,reference);put(arguments+16,descriptor);
        put(0x424F4AE8u,0x100);put(actor+0x100,cell);put(cell,metadata);
        put(0x424F4ABCu,0x104);put(actor+0x104,0);put(metadata+0xAC,1);put(metadata+0xB0,0x200);put(metadata+0x204,1);
        put(0x424F4A88u,0x108);put(actor+0x108,64);locate(0x424B34C8u+index*72u,1)[0]=1;
        put(alternate_actor+0x100,cell);put(alternate_actor+0x104,0);put(alternate_actor+0x108,99);
        put(0x424B004Cu,owner);put(0x424B1C74u,5);put(0x424F4B7Cu,8);put(owner+index*0x10940u+0x10930,12);put(context+0x4C,7);
        if(count!=0){add(pointer_array,count*4u);for(U i=0;i<count;++i){const auto e=(count>256?0x3000000u:entry_base)+i*0x1000u;add(e,0xB4);put(pointer_array+i*4u,e);
            put(e,bits(static_cast<float>(i+1)));put(e+4,bits(2));put(e+8,bits(3));
            put(e+0x24,bits(-1));put(e+0x28,bits(-2));put(e+0x2C,bits(-3));put(e+0x30,bits(1));put(e+0x34,bits(2));put(e+0x38,bits(3));}}
        add(0x42501CA4u,4);add(0x42241C4Cu,4);
    }
    void add(U token,U size,std::uint8_t seed=0){regions.emplace(token,Region{std::vector<std::uint8_t>(size,seed),true});}
    std::span<std::uint8_t> locate(U token,U count,bool require_live=true){
        for(auto& f:frames){const auto delta=token-(f->token-4u);if(delta<=f->backing.size()&&count<=f->backing.size()-delta)return{f->backing.data()+delta,count};}
        for(auto& [base,a]:allocations){
            const auto delta=token-a.payload;
            if(delta<a.records.size()*0x170u){const auto object=delta/0x170u,offset=delta%0x170u;
                if(count<=0x170u-offset){if(require_live&&!a.live)throw Failure{};return{a.records[object].data()+offset,count};}}
            const auto header_delta=token-base;if(a.payload!=base&&header_delta<=32&&count<=32-header_delta){
                if(require_live&&!a.live)throw Failure{};return{a.header.data()+header_delta,count};}
        }
        for(auto& [base,r]:regions){const auto delta=token-base;if(delta<=r.bytes.size()&&count<=r.bytes.size()-delta){
            if(require_live&&!r.live)throw Failure{};return{r.bytes.data()+delta,count};}}
        throw fc::UnsupportedCandidateConstructorPath("undefined fixture raw bytes");
    }
    U get(U token){const auto b=locate(token,4,false);return static_cast<U>(b[0])|static_cast<U>(b[1])<<8|static_cast<U>(b[2])<<16|static_cast<U>(b[3])<<24;}
    void put(U token,U value){auto b=locate(token,4,false);for(unsigned i=0;i<4;++i)b[i]=static_cast<std::uint8_t>(value>>(8*i));}
    void event(std::string name){events.push_back(name);if(hook)hook(name);}
    std::span<std::uint8_t> bind_bytes(U token,U count)override{event("bind:"+std::to_string(token)+":"+std::to_string(count));return locate(token,count);}
    U allocate_41da7b7c(U count)override{
        const auto token=next_allocation;next_allocation+=0x10000;
        const bool aligned=count%0x170u==0x23u;const auto n=count/0x170u;
        check(n<2048,"fixture allocation unexpectedly large");Allocation a;a.payload=aligned?token+32u:token;a.requested=count;a.header.fill(0xA5);
        a.records.resize(n);for(auto& r:a.records)r.fill(0xA5);allocations.emplace(token,std::move(a));event("allocate");return token;
    }
    void copy_4200c9a0(U to,U from,U count)override{
        std::vector<std::uint8_t> old;old.reserve(count);for(U i=0;i<count;++i)old.push_back(locate(from+i,1)[0]);
        for(U i=0;i<count;++i)locate(to+i,1)[0]=old[i];event("copy");
    }
    void dispose_41da7be5(U token,U count)override{
        if(auto it=allocations.find(token);it!=allocations.end())it->second.live=false;
        else if(auto r=regions.find(token);r!=regions.end())r->second.live=false;
        else throw Failure{};frees.push_back({token,count});event("free");
    }
    void dispose_aligned_41da7bf3(U token,U count,U alignment)override{check(alignment==16||alignment==32,"nested alignment differs");dispose_41da7be5(token,count);}
    fc::CandidateConstructorWorkingFrame working_frame(fc::CandidateConstructorFrameSite site,U identity)override{
        last_frame_site=site;last_frame_identity=identity;
        event("frame");if(missing_frame)throw fc::UnsupportedCandidateConstructorPath("fixture missing frame seed");
        if(prepared_argument_frame&&site==fc::CandidateConstructorFrameSite::Construction){
            auto* ready=prepared_argument_frame;prepared_argument_frame=nullptr;return{ready->token,ready->bytes};}
        auto f=std::make_unique<Frame>();f->token=next_frame;next_frame+=0x1000;f->site=site;f->identity=identity;f->backing.fill(0xBD);
        if(site==fc::CandidateConstructorFrameSite::RecordInitialization)++record_frames;
        const auto token=f->token;frames.push_back(std::move(f));return{token,frames.back()->bytes};
    }
    void alias_arguments_to_constructor_frame(){
        auto frame=std::make_unique<Frame>();frame->token=arguments+4;frame->site=fc::CandidateConstructorFrameSite::Construction;
        frame->identity=arguments;frame->backing.fill(0xBD);const auto arguments_copy=regions.at(arguments).bytes;
        std::copy(arguments_copy.begin(),arguments_copy.end(),frame->backing.begin());regions.erase(arguments);
        prepared_argument_frame=frame.get();frames.push_back(std::move(frame));
    }
    fc::CandidateResultRecord& candidate_record(U token)override{
        event("candidate");
        for(auto& [base,a]:allocations){(void)base;const auto delta=token-a.payload;
            if(delta<a.records.size()*0x170u&&delta%0x170u==0&&a.live)return a.records[delta/0x170u];}
        throw fc::UnsupportedCandidateConstructorPath("fixture missing actual record array");
    }
    std::span<const std::uint8_t> reference_bytes(U token)override{event("reference");return locate(token,12);}
    U thread_epoch()override{event("epoch");return 0;}
    U index_virtual28(U receiver)override{check(receiver==actor+8u||receiver==alternate_actor+8u,"actor+8 query receiver differs");index_receivers.push_back(receiver);event("index");return index;}
    U context_41343b20(U i)override{last_history_index=i;event("context");return context_value;}
    U history_413341e0_eax(U delta,U i)override{last_delta=delta;last_history_index=i;event("history-search");return history_result;}
    U history_4135f0e0(U c,U i)override{last_history_context=c;last_history_index=i;last_forwarded_index=i;event("history-entry");return 0;}
    void format_41bc0660(std::span<std::uint8_t> f,std::span<std::uint8_t> m,std::span<std::uint8_t> t,std::span<std::uint8_t> p)override{
        auto string=[](auto x){return std::string(reinterpret_cast<const char*>(x.data()));};
        check(string(f)=="%s %s %s is 0\n"&&string(m)=="m_pStudioHdr"&&string(t)=="DT_BaseAnimating"&&string(p)=="m_hLightingOrigin",
            "literal decoded property diagnostic differs");retained_property=p;event("format");put(0x424F4AE8u,0x100);
    }
    void collect_414b4220(U output,U a,std::uint8_t mode,U b,U first,fc::CandidateStorageEffects& storage)override{
        auto write=[&](U at,U value){auto bytes=storage.bind_bytes(at,4);for(unsigned i=0;i<4;++i)bytes[i]=static_cast<std::uint8_t>(value>>(8*i));};
        write(output,0);write(output+4,0);write(output+8,0);event("collect-clear");if(collector_throw_after_clear)throw Failure{};
        last_collector_actor=a;last_mode=mode;last_a=first;last_b=b;
        if(collected_count!=0){write(output,pointer_array);write(output+4,pointer_array+collected_count*4u);write(output+8,pointer_array+collected_count*4u);}
        event("collect");
    }
    U global_word(U token)override{return get(token);}
    std::uint8_t global_byte(U token)override{return locate(token,1)[0];}
    U read_word(U object,U offset)override{return get(object+offset);}
    std::array<U,2> read_pair(U object,U offset)override{return{get(object+offset),get(object+offset+4)};}
    std::uint8_t read_byte(U object,U offset)override{return locate(object+offset,1)[0];}
    std::array<U,4> read_history_quad4(U)override{throw Failure{};}
    std::array<U,2> view_angles_xy()override{return{};}
    U peb_object()override{if(!population_peb)throw Failure{};return population_peb;}
    U integer_virtual34(U)override{throw Failure{};}
    U float_virtual30_return_bits(U receiver)override{
        if(!population_receiver)throw Failure{};
        check(receiver==population_receiver,"constructor baseline population receiver differs");
        ++population_float_calls;event("population-float");return population_value;
    }
    std::uint8_t condition_414f21d0_al()override{throw Failure{};}
    U fallback_414f2d80_eax()override{throw Failure{};}
    void direction_angles_41575170(const fc::PointScalarBits3&,fc::PointScalarBits3&)override{throw Failure{};}
    U angle_metric_41573e80_return_bits(const std::array<U,2>&,const fc::PointScalarBits3&)override{throw Failure{};}
    void run(){fc::construct_candidates_ordinary(arguments,{math,*this},*this);}
};

// Actual runtime providers for the connected default path. The constructor's
// existing explicit collector fixture stays intact above; this separate adapter
// deliberately does not override collect_414b4220.
struct ConnectedCollectionEffects final:fc::CandidateHistoryEffects{
    Fixture& data;U output{},next_frame{0x2100000u};unsigned index_calls{},history_frames{};
    std::map<std::array<U,3>,fc::CandidateCollectionCallFrame> frames;
    explicit ConnectedCollectionEffects(Fixture& value):data(value){}
    fc::CandidateCollectionCallFrame frame_for_call(U callee,U site,U parent)override{
        const std::array<U,3> key{callee,site,parent};if(auto i=frames.find(key);i!=frames.end())return i->second;
        const auto token=next_frame;next_frame+=0x1000;data.add(token,0x400,0xD7);
        const fc::CandidateCollectionCallFrame frame{token,token+(callee==0x414B4220u?0x3Cu:0x120u)};
        if(callee==0x413F9E00u)++history_frames;frames.emplace(key,frame);return frame;
    }
    U thread_epoch(U)override{return data.thread_epoch();}
    U peb_object()override{throw fc::UnsupportedCandidateConstructorPath("unbound actual PEB input");}
    U actor_index_virtual28(U receiver)override{
        if(index_calls++==0)check(data.get(output)==0&&data.get(output+4)==0&&data.get(output+8)==0,
            "default actual collector did not initialize the constructor's same live descriptor");
        return data.index_virtual28(receiver);
    }
    U actor_index_virtual28_from_vtable(U receiver,U table)override{
        check(table==data.get(receiver),"connected actual history table token differs");return actor_index_virtual28(receiver);
    }
    U context_41343b20(U index)override{return data.context_41343b20(index);}
    U history_index_413341e0(U delta,U word4)override{return data.history_413341e0_eax(delta,word4);}
    U history_4135f0e0(U context,U index)override{return data.history_4135f0e0(context,index);}
    U integer_virtual34(U)override{throw fc::UnsupportedCandidateConstructorPath("unbound actual integer virtual");}
    U float_virtual30_return_bits(U)override{throw fc::UnsupportedCandidateConstructorPath("unbound actual float virtual");}
    U fallback_414f2d80_eax()override{throw fc::UnsupportedCandidateConstructorPath("unbound actual fallback");}
    void format_41bc0660(U,U,U,U)override{throw fc::UnsupportedCandidateConstructorPath("unbound actual collection formatter");}
    void fill_4200cf20(U token,std::uint8_t value,U bytes)override{
        auto span=data.locate(token,bytes);std::fill(span.begin(),span.end(),value);
    }
    std::uint8_t test_413ffe80_al(U,U,U,fc::CandidateStorageEffects&)override{throw fc::UnsupportedCandidateConstructorPath("unbound actual entry test");}
    void state_41b65ac0(U,U,U,U,fc::CandidateStorageEffects&)override{throw fc::UnsupportedCandidateConstructorPath("unbound actual state");}
    void process_41b6d170(U,U,U,U,fc::CandidateStorageEffects&)override{throw fc::UnsupportedCandidateConstructorPath("unbound actual bone call");}
    U query_413130e0(U)override{throw fc::UnsupportedCandidateConstructorPath("unbound actual query");}
    U conversion_414f2a50(U)override{throw fc::UnsupportedCandidateConstructorPath("unbound actual conversion");}
    U entity_virtual0c(U,U)override{throw fc::UnsupportedCandidateConstructorPath("unbound actual entity lookup");}
    std::uint8_t actor_virtual278_al(U)override{throw fc::UnsupportedCandidateConstructorPath("unbound actual actor gate");}
    U fmod_42031040_binary32(double,double)override{throw fc::UnsupportedCandidateConstructorPath("unbound actual CRT fmod");}
    U sin_420338d0_binary32(double)override{throw fc::UnsupportedCandidateConstructorPath("unbound actual CRT sin");}
    U cos_42030390_binary32(double)override{throw fc::UnsupportedCandidateConstructorPath("unbound actual CRT cos");}
    std::uint64_t atan2_4202f7d0_binary64(double,double)override{throw fc::UnsupportedCandidateConstructorPath("unbound actual CRT atan2");}
    U atan2_4202f7d0_binary32(double,double)override{throw fc::UnsupportedCandidateConstructorPath("unbound actual CRT atan2");}
};

struct DefaultConstructorFixture final:fc::CandidateConstructorEffects,fc::CandidateEntryStateEffects{
    Fixture data{1};ConnectedCollectionEffects collection{data};unsigned providers{},raw_pointer_allocations{};
    U raw_pointer_token{},before_output{};bool missing_inputs{};
    std::vector<U> operand_calls;bool missing_operand{};unsigned state_calls{};
    DefaultConstructorFixture(){
        const auto slot=Fixture::owner+data.index*0x10940u;
        data.add(0x900000u,4);data.put(0x900000u,slot);data.put(slot,0x900000u);
        data.put(slot+4,Fixture::pointer_array);data.put(slot+8,4);data.put(slot+0xC,0);data.put(slot+0x10,1);
        data.locate(Fixture::entry_base+0xB1,1)[0]=8;data.put(Fixture::entry_base+0x84,8);
        data.add(0x4223FE60u,4);data.add(0x4223F428u,4);data.add(0xA00000u,0x200);
        data.put(0x4223F428u,0xA00000u);data.put(0xA0016Cu,8);data.put(0x424F4B18u,0x13572468u);
    }
    std::span<std::uint8_t> bind_bytes(U token,U count)override{return data.bind_bytes(token,count);}
    U allocate_41da7b7c(U count)override{
        if(count<0x170u){
            check(count==4,"connected pointer allocation must be raw four-byte storage");++raw_pointer_allocations;
            const auto token=data.next_allocation;data.next_allocation+=0x10000;data.add(token,count,0xC9);
            raw_pointer_token=token;data.event("allocate-pointer");return token;
        }
        return data.allocate_41da7b7c(count);
    }
    void copy_4200c9a0(U to,U from,U count)override{data.copy_4200c9a0(to,from,count);}
    void dispose_41da7be5(U token,U count)override{data.dispose_41da7be5(token,count);}
    void dispose_aligned_41da7bf3(U token,U count,U alignment)override{data.dispose_aligned_41da7bf3(token,count,alignment);}
    fc::CandidateConstructorWorkingFrame working_frame(fc::CandidateConstructorFrameSite site,U identity)override{return data.working_frame(site,identity);}
    fc::CandidateResultRecord& candidate_record(U token)override{return data.candidate_record(token);}
    std::span<const std::uint8_t> reference_bytes(U token)override{return data.reference_bytes(token);}
    U thread_epoch()override{return data.thread_epoch();}
    U index_virtual28(U receiver)override{return data.index_virtual28(receiver);}
    U context_41343b20(U index)override{return data.context_41343b20(index);}
    U history_413341e0_eax(U delta,U index)override{return data.history_413341e0_eax(delta,index);}
    U history_4135f0e0(U context,U index)override{return data.history_4135f0e0(context,index);}
    void format_41bc0660(std::span<std::uint8_t> f,std::span<std::uint8_t> m,std::span<std::uint8_t> t,std::span<std::uint8_t> p)override{data.format_41bc0660(f,m,t,p);}
    fc::CandidateConstructorCollectionInputs collection_inputs_414b4220(U output)override{
        ++providers;collection.output=output;before_output=data.get(output);
        if(missing_inputs)return fc::CandidateConstructorEffects::collection_inputs_414b4220(output);
        const auto parent=data.frames.front()->token;
        return{collection.frame_for_call(0x414B4220u,0x4149BB0Au,parent),collection,collection};
    }
    void run(){fc::construct_candidates_ordinary(Fixture::arguments,{data.math,data},*this);}
    void run_baseline(){fc::CandidateHistoryBaselineComponents baseline{*this,*this};fc::construct_candidates_baseline_ordinary(Fixture::arguments,{data.math,data},*this,baseline);}
    U instruction_operand_word(U cell)override{
        operand_calls.push_back(cell);check(cell==0x41400CDEu,"constructor consumed an unexpected runtime operand");
        if(missing_operand)throw Failure{};return data.population_receiver;
    }
    U actor_index_virtual28_from_target(U,U,U)override{++state_calls;throw fc::UnsupportedCandidateConstructorPath("unbound actual state index");}
    U convar_integer_virtual34_from_target(U,U,U)override{++state_calls;throw fc::UnsupportedCandidateConstructorPath("unbound actual state convar");}
    std::uint8_t engine_virtual174_al_from_target(U,U,U)override{++state_calls;throw fc::UnsupportedCandidateConstructorPath("unbound actual state engine");}
    U sin_420338d0_binary32(double)override{++state_calls;throw fc::UnsupportedCandidateConstructorPath("unbound actual state sin");}
    U cos_42030390_binary32(double)override{++state_calls;throw fc::UnsupportedCandidateConstructorPath("unbound actual state cos");}
};

bool retained(U offset){return offset==0x1F||(offset>=0x6C&&offset<=0xBF)||(offset>=0xC1&&offset<=0xC7)||
    (offset>=0x139&&offset<=0x13B)||offset>=0x16C;}
void record_stores_and_field_policy(){
    for(U value:{0u,1u,2u,100u,0x80000000u,0x7FFFFFFFu,0xFFFFFFFFu}){
        Fixture f;const auto token=f.allocate_41da7b7c(0x170);f.put(Fixture::actor+0x108,value);
        check(fc::initialize_candidate_record_ordinary(token,Fixture::actor,f)==token,"record initializer EAX differs");
        check(f.get(token)==Fixture::actor&&f.get(token+0x4C)==3&&f.get(token+0x50)==(std::bit_cast<std::int32_t>(value)>=2?value:1u),
            "record object/index/signed scalar property policy differs");
        for(U i=0;i<0x170;++i)if(retained(i))check(f.locate(token+i,1)[0]==0xA5,"record initializer cleared an incoming gap");
        check(f.get(token+0xD8)==0xFFFFFFFF&&f.locate(token+0x1C,1)[0]==1&&f.locate(token+0xC0,1)[0]==0,
            "record literal defaults differ");
    }
    Fixture empty;const auto token=empty.allocate_41da7b7c(0x170);fc::initialize_candidate_record_ordinary(token,0,empty);
    check(empty.get(token)==0&&empty.get(token+0x4C)==0&&empty.get(token+0x50)==100,"null actor changed initialized zero index/default scalar");
    Fixture bad;const auto rejected=bad.allocate_41da7b7c(0x170);bad.put(Fixture::actor+0x100,0);
    fc::initialize_candidate_record_ordinary(rejected,Fixture::actor,bad);check(bad.get(rejected)==0&&bad.get(rejected+0x50)==100,"missing metadata did not clear object while retaining defaults");
    Fixture decoded;const auto target=decoded.allocate_41da7b7c(0x170);decoded.put(0x424F4AE8u,0);
    fc::initialize_candidate_record_ordinary(target,Fixture::actor,decoded);check(decoded.get(target)==Fixture::actor&&decoded.record_frames==1,"record diagnostic path lost cache reread or native frame");
}
void raw_selection_and_real_population(){
    for(U count:{0u,1u,2u,3u,5u})for(U mode:{0u,1u,2u,255u})for(U option:{0u,1u,2u,3u,255u}){
        Fixture f(count);f.put(Fixture::arguments+20,0xABCDEF00u|mode);f.put(Fixture::arguments+24,0x12345600u|option);f.run();
        std::vector<U> selected;
        for(U i=0;i<count;++i){bool take;
            if(mode!=0)take=(option^1u)==1u;
            else if(count==1||i==0)take=true;
            else take=static_cast<U>((i+1==count?1u:0u)|(option^1u))==1u;
            if(take)selected.push_back(i);
        }
        const auto begin=f.get(Fixture::descriptor),end=f.get(Fixture::descriptor+4);
        check(end-begin==selected.size()*0x170u,"raw XOR1/OR/CMP1 candidate selection differs");
        if(count!=0)check(f.last_collector_actor==Fixture::actor&&f.last_mode==mode&&f.last_a==64&&f.last_b==200,
            "collector raw mode/B/A caller protocol differs");
        for(U j=0;j<selected.size();++j){const auto record=begin+j*0x170u;const auto i=selected[j];
            check(f.get(record+4)==Fixture::entry_base+i*0x1000u&&f.get(record+8)==bits(static_cast<float>(i+1)),"real population was replaced or used wrong selected entry");
            check(f.locate(record+0x18,1)[0]==mode&&f.locate(record+0x1E,1)[0]==option&&
                f.locate(record+0x1D,1)[0]==static_cast<std::uint8_t>(count==1||i==0||i+1==count),"constructor raw/position bytes differ");
            check(f.locate(record+0x14,1)[0]==1&&f.locate(record+0x15,1)[0]==1&&f.get(record+0xD8)==3,"real population connected flag/calculation stage skipped");
            check(f.locate(record+0x1F,1)[0]==0xA5&&f.locate(record+0x139,1)[0]==0xA5,"pipeline invented zero for record gaps");
        }
        check(f.frees.size()==static_cast<std::size_t>(count!=0)&&
            (count==0||f.frees.back()[0]==Fixture::pointer_array),"temporary pointer vector normal release differs");
    }
}
void insertion_and_history(){
    for(U old_count:{0u,1u,3u,11u})for(U position_index:{0u,1u}){
        if(position_index>old_count)continue;
        Fixture f;U old_begin=0;
        if(old_count){old_begin=f.allocate_41da7b7c(old_count*0x170u);for(U i=0;i<old_count;++i){
            fc::initialize_candidate_record_ordinary(old_begin+i*0x170u,Fixture::actor,f);f.put(old_begin+i*0x170u+0x54,0xAB000000u+i);}}
        f.put(Fixture::descriptor,old_begin);f.put(Fixture::descriptor+4,old_begin+old_count*0x170u);f.put(Fixture::descriptor+8,old_begin+old_count*0x170u);
        const auto result=fc::append_candidate_record_ordinary(Fixture::descriptor,old_begin+position_index*0x170u,Fixture::arguments,f);
        const auto begin=f.get(Fixture::descriptor);
        check(result==begin+position_index*0x170u&&f.get(Fixture::descriptor+4)==begin+(old_count+1u)*0x170u,"real append returned/published wrong inserted record");
        check(f.get(result)==Fixture::actor&&f.locate(result+0x1F,1)[0]==0xA5,"append real initialization/default gap differs");
        for(U i=0;i<old_count;++i){const auto output=i<position_index?i:i+1u;check(f.get(begin+output*0x170u+0x54)==0xAB000000u+i,"append actual move constructor lost source order/payload");}
    }
    Fixture h;h.context_value=Fixture::context;h.run();
    check(h.last_delta==6&&h.last_history_context==Fixture::context&&h.last_forwarded_index==0xFFFFFFFFu,
        "signed history max/wrapped delta or raw negative result forwarding differs");
    Fixture decoded;decoded.put(0x424F4AE8u,0);decoded.run();check(decoded.get(Fixture::descriptor+4)-decoded.get(Fixture::descriptor)==3*0x170u,"constructor diagnostic path did not reuse request90 storage");
    Fixture failed;failed.collector_throw_after_clear=true;bool caught=false;try{failed.run();}catch(const Failure&){caught=true;}
    check(caught&&failed.get(failed.frames.front()->token+0x10)==0&&failed.get(failed.frames.front()->token+0x14)==0&&failed.get(failed.frames.front()->token+0x18)==0,
        "actual collector exception lost native descriptor-clear prefix");
}
void exhaustive_raw_byte_selection(){
    // Independent policy table for three entries: mode zero admits the first
    // unconditionally; canonical option1 additionally admits the last. Every
    // nonzero mode admits all three only for the literal option0 byte.
    auto run=[](U mode,U option){
        Fixture f;f.put(Fixture::arguments+20,0xF0E1D200u|mode);f.put(Fixture::arguments+24,0xA1B2C300u|option);f.run();
        const U expected=mode==0?(option==0?3u:option==1?2u:1u):(option==0?3u:0u);
        const auto begin=f.get(Fixture::descriptor);
        check(f.get(Fixture::descriptor+4)-begin==expected*0x170u,"exhaustive raw mode/option admission table differs");
        for(U j=0;j<expected;++j){const auto token=begin+j*0x170u;const auto source=mode==0&&option==1&&j==1?2u:j;
            check(f.get(token+4)==Fixture::entry_base+source*0x1000u,"raw mode/option admitted wrong entry order");
            check(f.locate(token+0x18,1)[0]==mode&&f.locate(token+0x1E,1)[0]==option,"raw option or mode was Boolean-normalized");}
    };
    for(U option=0;option<256;++option){run(0,option);run(255,option);}
    for(U mode=0;mode<256;++mode){run(mode,0);run(mode,1);}
}
void live_storage_and_argument_boundaries(){
    Fixture request;request.put(0x424F4AE8u,0);bool changed_request=false;
    request.hook=[&](const std::string& event){if(event=="allocate"&&!changed_request){
        check(request.retained_property.size()==32,"formatter property buffer was not retained");
        check(request.retained_property.data()==request.frames.front()->bytes.data()+0x90,"request90 lost exact formatter buffer alias");
        check(request.get(request.frames.front()->token+0x90)==3,"reserve did not publish request over property90");
        request.put(request.frames.front()->token+0x90,1);changed_request=true;
    }};
    request.run();
    check(changed_request&&request.allocations.size()==3,"live request90 reread did not constrain first capacity and force two appends");
    check(request.get(Fixture::descriptor+4)-request.get(Fixture::descriptor)==3*0x170u,"request alias path lost records");
    check(request.get(request.frames.front()->token+0x90)==1&&request.retained_property[4]=='i',"request store changed unrelated decoded property suffix");

    Fixture actor_change(1);bool changed_actor=false;
    actor_change.hook=[&](const std::string& event){if(event=="index"&&!changed_actor){actor_change.put(Fixture::arguments,Fixture::alternate_actor);changed_actor=true;}};
    actor_change.run();const auto changed=actor_change.get(Fixture::descriptor);
    check(actor_change.last_collector_actor==Fixture::actor,"collector reloaded actor argument instead of cached actor");
    check(actor_change.get(changed)==Fixture::alternate_actor&&actor_change.get(changed+0x50)==99,"record initializer did not reread current actor argument");
    check(actor_change.index_receivers.size()==2&&actor_change.index_receivers[0]==Fixture::actor+8&&actor_change.index_receivers[1]==Fixture::alternate_actor+8,
        "constructor and initializer actor query boundaries differ");

    Fixture target;const auto original=target.allocate_41da7b7c(0x170),redirected=target.allocate_41da7b7c(0x170);
    target.put(redirected,Fixture::alternate_actor);
    target.hook=[&](const std::string& event){if(event=="index")target.put(target.frames.back()->token+0x28,redirected);};
    check(fc::initialize_candidate_record_ordinary(original,Fixture::actor,target)==redirected,"initializer did not return live saved target28");
    check(target.get(original+0x4C)==0&&target.get(original+0x50)==100,"initializer index/property were written to stale target");
    check(target.get(redirected+0x4C)==3&&target.get(redirected+0x50)==99,"redirected initializer target did not supply fresh object for property query");
    check(target.locate(redirected+0x1C,1)[0]==0xA5,"initializer invented default stores on redirected target");

    Fixture destination(1);const auto first=destination.allocate_41da7b7c(0x170),second=destination.allocate_41da7b7c(0x170);
    fc::initialize_candidate_record_ordinary(first,Fixture::actor,destination);fc::initialize_candidate_record_ordinary(second,Fixture::alternate_actor,destination);
    constexpr U second_descriptor=0x30000;destination.add(second_descriptor,12);
    destination.put(Fixture::descriptor,first);destination.put(Fixture::descriptor+4,first);destination.put(Fixture::descriptor+8,first+0x170);
    destination.put(second_descriptor,second);destination.put(second_descriptor+4,second);destination.put(second_descriptor+8,second+0x170);
    bool changed_descriptor=false;destination.hook=[&](const std::string& event){
        if(event=="index"&&destination.frames.back()->site==fc::CandidateConstructorFrameSite::RecordInitialization){
            destination.put(Fixture::arguments+16,second_descriptor);changed_descriptor=true;}};
    destination.run();
    check(changed_descriptor&&destination.get(Fixture::descriptor+4)==first&&destination.get(second_descriptor+4)==second+0x170,
        "in-place initialization did not reload live destination descriptor/end");
    check(destination.get(first+4)==0&&destination.get(second)==Fixture::alternate_actor&&destination.get(second+4)==Fixture::entry_base,
        "population did not follow fresh output end while preserving separately initialized slot");
}

std::array<std::uint8_t,0x170> initial_record(U actor){
    std::array<std::uint8_t,0x170> expected;expected.fill(0xA5);
    for(U i=0;i<0x170;++i)if(!retained(i))expected[i]=0;
    auto word=[&](U offset,U value){for(unsigned i=0;i<4;++i)expected[offset+i]=static_cast<std::uint8_t>(value>>(8*i));};
    word(0,actor);expected[0x1C]=1;word(0x50,100);word(0xD8,0xFFFFFFFFu);return expected;
}
void initialization_oracles_and_failure_prefixes(){
    Fixture null;const auto token=null.allocate_41da7b7c(0x170);fc::initialize_candidate_record_ordinary(token,0,null);
    const auto expected=initial_record(0);for(U i=0;i<0x170;++i)check(null.locate(token+i,1)[0]==expected[i],"complete null initializer byte oracle differs");
    for(U count:{0u,1u,0x7FFFFFFFu,0x80000000u,0xFFFFFFFFu})for(U selector:{0u,1u,0x7FFFFFFFu,0x80000000u,0xFFFFFFFFu}){
        Fixture f;const auto target=f.allocate_41da7b7c(0x170);f.put(Fixture::metadata+0xAC,count);f.put(Fixture::actor+0x104,selector);
        fc::initialize_candidate_record_ordinary(target,Fixture::actor,f);
        const bool reject=std::bit_cast<std::int32_t>(count)<std::bit_cast<std::int32_t>(selector);
        check(f.get(target)==(reject?0u:Fixture::actor),"initializer signed metadata count/selector comparison differs");
        check(f.index_receivers.size()==static_cast<std::size_t>(!reject),"rejected metadata eagerly queried actor index");
    }
    Fixture cold;const auto cold_target=cold.allocate_41da7b7c(0x170);cold.put(0x424B03A8u,1);bool unsupported=false;
    try{fc::initialize_candidate_record_ordinary(cold_target,Fixture::actor,cold);}catch(const fc::UnsupportedCandidateConstructorPath&){unsupported=true;}
    const auto cold_expected=initial_record(Fixture::actor);
    check(unsupported&&cold.index_receivers.empty(),"cold initializer guard did not stop before index query");
    for(U i=0;i<0x170;++i)check(cold.locate(cold_target+i,1)[0]==cold_expected[i],"cold initializer guard lost initial-store prefix");
    Fixture index_failure;const auto failed=index_failure.allocate_41da7b7c(0x170);
    index_failure.hook=[](const std::string& event){if(event=="index")throw Failure{};};bool thrown=false;
    try{fc::initialize_candidate_record_ordinary(failed,Fixture::actor,index_failure);}catch(const Failure&){thrown=true;}
    check(thrown&&index_failure.get(failed+0x4C)==0&&index_failure.get(failed+0x50)==100,"index exception published post-call fields");
    check(index_failure.get(index_failure.frames.back()->token+0x28)==failed&&index_failure.get(index_failure.frames.back()->token+0x2C)==failed+0x13C,
        "index exception lost saved native target/nested pointers");
    Fixture opaque;opaque.index=65;bool bounded=false;try{opaque.run();}catch(const fc::UnsupportedCandidateConstructorPath&){bounded=true;}
    check(bounded&&opaque.allocations.empty()&&opaque.get(opaque.frames.front()->token+0x10)==0xBDBDBDBDu,"opaque index branch was ordinary failure or invented collector zero stores");
    Fixture excessive;excessive.hook=[&](const std::string& event){if(event=="collect"){
        excessive.put(excessive.frames.front()->token+0x14,Fixture::pointer_array+0xB21643u*4u);
        excessive.put(excessive.frames.front()->token+0x18,Fixture::pointer_array+0xB21643u*4u);}};
    bool length=false;try{excessive.run();}catch(const fc::UnsupportedCandidateConstructorPath&){length=true;}
    check(length&&excessive.allocations.empty()&&excessive.frees.empty()&&excessive.get(excessive.frames.front()->token+0x90)==0xB21643u,
        "reserve terminal guard lost request publication or performed allocation/release");
    Fixture append_length;append_length.put(Fixture::descriptor+4,0x50);bool append_bounded=false;
    try{fc::append_candidate_record_ordinary(Fixture::descriptor,0,Fixture::arguments,append_length);}catch(const fc::UnsupportedCandidateConstructorPath&){append_bounded=true;}
    check(append_bounded&&append_length.allocations.empty()&&append_length.frames.empty(),"append raw SAR/IMUL length path entered initialization");
}
void decoded_frames_and_throw_retention(){
    // Literal bytes and definedness are independently captured from the native
    // XOR store stream. Only native pointer relocations are substituted below.
    constexpr const char* native_bytes[]={
        "00000000000000000000000000000000075b82646e5a692384471b678f65ca6f891205716cab0f684651d270cdc962de000000000000000000000000000000006d5f7053747564696f4864720000000000000000000000001000001000000000257320257320257320697320300a000044545f42617365416e696d6174696e67000000000000000000000000000000006d5f684c69676874696e674f726967696e0000000000000000000000000000000000000000000000",
        "075b82646e5a692384471b678f65ca6f891205716cab0f684651d270cdc962de0000000000000000000000303c0100306d5f7053747564696f4864720000000000000010000000000000000000000000257320257320257320697320300a000044545f42617365416e696d6174696e6700000000000000000000000000000000000000000000000000000000000000006d5f684c69676874696e674f726967696e0000000000000000000000000000000000000000000000"};
    constexpr const char* native_masks[]={
        "00000000000000000000000000000000010101010101010101010101010101010101010101010101010101010101010100000000000000000000000000000000010101010101010101010101010101010000000000000000010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010000000000000000",
        "01010101010101010101010101010101010101010101010101010101010101010000000000000000010101010101010101010101010101010101010101010101010101010101010100000000000000000101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010000000000000000000000000000000001010101010101010101010101010101010101010101010101010101010101010000000000000000"};
    auto hex=[](char c)->unsigned{return c>='0'&&c<='9'?static_cast<unsigned>(c-'0'):static_cast<unsigned>(c-'a'+10);};
    for(unsigned record=0;record<2;++record){Fixture f;f.put(0x424F4AE8u,0);const auto target=record?f.allocate_41da7b7c(0x170):0;
        f.hook=[](const std::string& event){if(event=="format")throw Failure{};};bool thrown=false;
        try{if(record)fc::initialize_candidate_record_ordinary(target,Fixture::actor,f);else f.run();}catch(const Failure&){thrown=true;}
        check(thrown&&f.frames.size()==1,"formatter failure lost its actual working frame");
        std::array<std::uint8_t,0xB8> expected;expected.fill(0xBD);
        for(unsigned i=0;i<expected.size();++i)if(native_masks[record][2*i+1]=='1')
            expected[i]=static_cast<std::uint8_t>(hex(native_bytes[record][2*i])*16+hex(native_bytes[record][2*i+1]));
        auto put=[&](unsigned offset,U value){for(unsigned i=0;i<4;++i)expected[offset+i]=static_cast<std::uint8_t>(value>>(8*i));};
        if(record){put(0x28,target);put(0x2C,target+0x13C);put(0x40,f.frames[0]->token);}
        else put(0x58,f.frames[0]->token+0x10);
        for(unsigned i=0;i<expected.size();++i)check(f.frames[0]->bytes[i]==expected[i],"native decoded bytes, pointer relocation or retained seed differ");
        if(record){const auto initial=initial_record(Fixture::actor);for(U i=0;i<initial.size();++i)
            check(f.locate(target+i,1)[0]==initial[i],"formatter throw lost prior initializer record stores");}
    }
}

std::vector<std::uint8_t> mutable_state(Fixture& f){
    std::vector<std::uint8_t> output;
    auto word=[&](U value){for(unsigned i=0;i<4;++i)output.push_back(static_cast<std::uint8_t>(value>>(8*i)));};
    auto bytes=[&](auto span){output.insert(output.end(),span.begin(),span.end());};
    bytes(f.locate(Fixture::arguments,28,false));bytes(f.locate(Fixture::descriptor,12,false));
    word(static_cast<U>(f.frames.size()));for(const auto& frame:f.frames){word(frame->token);word(frame->identity);word(static_cast<U>(frame->site));bytes(frame->bytes);}
    word(static_cast<U>(f.allocations.size()));for(const auto& [token,a]:f.allocations){word(token);word(a.payload);word(a.requested);word(a.live);bytes(a.header);
        word(static_cast<U>(a.records.size()));for(const auto& record:a.records)bytes(record);}
    word(static_cast<U>(f.frees.size()));for(const auto& free:f.frees){word(free[0]);word(free[1]);}
    word(static_cast<U>(f.regions.at(Fixture::pointer_array).live));
    return output;
}
void dependency_failure_snapshots(){
    // The snapshot at each actual/pure dependency boundary is captured before
    // that dependency returns. Throwing there must retain precisely that prefix.
    Fixture baseline;baseline.put(0x424F4AE8u,0);baseline.context_value=Fixture::context;
    std::vector<std::vector<std::uint8_t>> prefixes;
    baseline.hook=[&](const std::string&){prefixes.push_back(mutable_state(baseline));};baseline.run();
    check(prefixes.size()>100,"dependency prefix fixture did not reach substantial constructor path");
    for(std::size_t boundary=0;boundary<prefixes.size();++boundary){
        Fixture f;f.put(0x424F4AE8u,0);f.context_value=Fixture::context;std::size_t seen=0;bool thrown=false;
        f.hook=[&](const std::string&){if(seen++==boundary)throw Failure{};};
        try{f.run();}catch(const Failure&){thrown=true;}
        check(thrown&&seen==boundary+1,"injected dependency boundary was not consumed exactly once");
        check(mutable_state(f)==prefixes[boundary],"dependency exception changed completed frame/record/ownership prefix");
    }
}
void normal_release_and_header_boundaries(){
    for(U count:{1023u,1024u}){
        Fixture f(count);f.put(Fixture::arguments+20,1);f.put(Fixture::arguments+24,1);
        U original=Fixture::pointer_array;
        if(count==1024){original-=32;auto node=f.regions.extract(Fixture::pointer_array);node.key()=original;
            node.mapped().bytes.insert(node.mapped().bytes.begin(),32,0xC7);f.regions.insert(std::move(node));f.put(Fixture::pointer_array-4,original);}
        f.run();
        check(f.get(Fixture::descriptor)==f.get(Fixture::descriptor+4)&&f.record_frames==0,"nonzero mode/option1 unexpectedly initialized a candidate");
        check(f.get(Fixture::descriptor+8)-f.get(Fixture::descriptor)==count*0x170u,"unselected collector entries did not reserve native full count");
        check(f.frees.size()==1&&f.frees[0][0]==original&&f.frees[0][1]==count*4u+(count>=1024?0x23u:0u),
            "pointer vector release threshold/header/size differs");
    }
    for(U distance:{32u,35u,36u}){
        Fixture f(1024);f.put(Fixture::arguments+20,1);f.put(Fixture::arguments+24,1);const U original=Fixture::pointer_array-distance;
        auto node=f.regions.extract(Fixture::pointer_array);node.key()=original;
        node.mapped().bytes.insert(node.mapped().bytes.begin(),distance,0xC7);f.regions.insert(std::move(node));f.put(Fixture::pointer_array-4,original);
        bool unsupported=false;try{f.run();}catch(const fc::UnsupportedCandidateConstructorPath&){unsupported=true;}
        check(unsupported==(distance==36),"unsigned header slack31/32 boundary differs");
        check(f.frees.size()==static_cast<std::size_t>(distance!=36),"terminal header branch performed ordinary release");
        check(f.get(Fixture::descriptor+8)-f.get(Fixture::descriptor)==1024*0x170u,"late release guard rolled back published candidate capacity");
    }
}
void overlapping_arguments_and_cached_descriptor(){
    Fixture f;f.add(3,12);f.alias_arguments_to_constructor_frame();
    unsigned frame_calls=0;f.hook=[&](const std::string& event){if(event=="frame"&&++frame_calls==2)throw Failure{};};
    bool thrown=false;try{f.run();}catch(const Failure&){thrown=true;}
    const auto allocated=f.get(3);
    check(thrown&&f.last_frame_site==fc::CandidateConstructorFrameSite::RecordInitialization,"overlapping argument/frame fixture missed selected record initialization");
    check(allocated!=0&&f.get(3+4)==allocated&&f.get(3+8)==allocated+3*0x170u&&f.get(Fixture::descriptor)==0,
        "reserve failed to reload argument4 after aliased localC index store");
    check(f.get(Fixture::arguments+16)==Fixture::pointer_array&&f.last_frame_identity==allocated,
        "loop failed to retain output descriptor captured before localC overwrote argument4");
    check(f.locate(Fixture::arguments,28).data()+16==f.frames.front()->bytes.data()+0xC,
        "argument4/localC fixture does not share actual byte storage");
}
void baseline_default_constructor_pipeline(){
    DefaultConstructorFixture raw,baseline;raw.run();baseline.run_baseline();
    const U raw_record=raw.data.get(Fixture::descriptor),baseline_record=baseline.data.get(Fixture::descriptor);
    check(raw.data.candidate_record(raw_record)==baseline.data.candidate_record(baseline_record),
        "baseline constructor changed the shared real fast collection/population policy");
    check(baseline.providers==1&&baseline.collection.history_frames==1&&baseline.operand_calls.empty()&&baseline.state_calls==0,
        "baseline constructor skipped actual default collector or acquired unused runtime/state inputs");

    const auto configure=[](DefaultConstructorFixture& f){
        auto& d=f.data;d.add(0x4223CA04u,4);d.add(0xB00000u,0x100);d.put(0x4223CA04u,0xB00000u);
        d.put(0xB00020u,bits(0.015625f));d.add(0x4223E328u,4);d.add(0x42241A3Cu,4);
        d.locate(0x425009DCu,1)[0]=1;d.put(Fixture::entry_base+0x94,bits(1));
        d.add(Fixture::owner+0x435940u,8);d.add(0xB10000u,0x100);d.put(0xB100A8u,0x20);
        d.population_peb=0xB10000u;d.population_receiver=0xB20000u;d.population_value=bits(0.2f);
        d.hook=[&f](const std::string& event){if(event=="index"&&
            f.data.last_frame_site==fc::CandidateConstructorFrameSite::RecordInitialization)
            f.data.put(0x42241C4Cu,1);
        };
    };
    DefaultConstructorFixture live;configure(live);live.run_baseline();
    const U record=live.data.get(Fixture::descriptor);
    check(live.operand_calls==std::vector<U>{0x41400CDEu}&&live.data.population_float_calls==1&&live.state_calls==0,
        "real baseline constructor did not acquire the surviving population-window operand");
    check(live.data.get(record+4)==Fixture::entry_base&&live.data.locate(record+0x14,1)[0]==1&&
        live.data.locate(record+0x15,1)[0]==0&&live.data.locate(record+0x1D,1)[0]==1,
        "real default collection/population did not retain actual nonfast flags and selected entry");
    check(live.providers==1&&live.collection.history_frames==1&&live.data.frees==std::vector<std::array<U,2>>{{live.raw_pointer_token,4}},
        "baseline constructor changed actual collector frame/lifetime or normal cleanup");

    DefaultConstructorFixture missing;configure(missing);missing.missing_operand=true;bool caught=false;
    try{missing.run_baseline();}catch(const Failure&){caught=true;}
    const U partial=missing.data.get(Fixture::descriptor);
    check(caught&&missing.operand_calls==std::vector<U>{0x41400CDEu}&&missing.data.population_float_calls==0&&
        partial!=0&&missing.data.get(Fixture::descriptor+4)==partial+0x170u&&missing.data.get(partial+4)==Fixture::entry_base,
        "missing baseline population operand fabricated fallback or lost published record/geometry");
    check(missing.data.frees.empty()&&missing.data.regions.at(missing.raw_pointer_token).live&&
        missing.data.locate(partial+0x14,1)[0]==0&&missing.data.locate(partial+0x15,1)[0]==0,
        "missing operand invented constructor cleanup or completed window flags");

    DefaultConstructorFixture guard;configure(guard);guard.data.put(0xB100A8u,0x21);caught=false;
    try{guard.run_baseline();}catch(const fc::UnsupportedCandidatePopulationPath&){caught=true;}
    check(caught&&guard.operand_calls.empty()&&guard.data.population_float_calls==0&&guard.data.frees.empty(),
        "failed effective PEB guard acquired later operand or invented cleanup");

    DefaultConstructorFixture failed_call;configure(failed_call);
    failed_call.data.hook=[&](const std::string& event){
        if(event=="index"&&failed_call.data.last_frame_site==fc::CandidateConstructorFrameSite::RecordInitialization)
            failed_call.data.put(0x42241C4Cu,1);
        if(event=="population-float"){
            const U current=failed_call.data.get(Fixture::descriptor);
            failed_call.data.locate(current+0x17,1)[0]=0x6D;throw Failure{};
        }
    };caught=false;
    try{failed_call.run_baseline();}catch(const Failure&){caught=true;}
    const U failed_record=failed_call.data.get(Fixture::descriptor);
    check(caught&&failed_call.data.population_float_calls==1&&failed_call.operand_calls==std::vector<U>{0x41400CDEu}&&
        failed_call.data.locate(failed_record+0x17,1)[0]==0x6D&&failed_call.data.get(failed_record+4)==Fixture::entry_base,
        "actual baseline population call failure lost record/geometry or its live mutation");
    check(failed_call.data.frees.empty()&&failed_call.data.regions.at(failed_call.raw_pointer_token).live,
        "actual baseline population failure invented constructor cleanup");

    DefaultConstructorFixture unavailable;unavailable.missing_inputs=true;caught=false;
    try{unavailable.run_baseline();}catch(const fc::UnsupportedCandidateConstructorPath&){caught=true;}
    const U out=unavailable.data.frames.front()->token+0x10;
    check(caught&&unavailable.providers==1&&unavailable.collection.index_calls==0&&unavailable.operand_calls.empty()&&
        unavailable.data.get(out)==0xBDBDBDBDu&&unavailable.data.get(out+4)==0xBDBDBDBDu&&
        unavailable.data.get(out+8)==0xBDBDBDBDu,"missing baseline collector inputs fabricated output stores or consumed later bindings");
    DefaultConstructorFixture lazy;lazy.missing_inputs=true;lazy.data.put(Fixture::arguments,0);lazy.run_baseline();
    check(lazy.providers==0&&lazy.operand_calls.empty()&&lazy.state_calls==0,
        "null actor baseline constructor acquired unused child bindings");
}

void default_actual_collector_pipeline(){
    DefaultConstructorFixture f;f.run();auto& data=f.data;
    const auto record=data.get(Fixture::descriptor);
    check(f.providers==1&&f.before_output==0xBDBDBDBDu&&data.last_collector_actor==0,
        "default provider/default collector were replaced by the legacy explicit collector override");
    check(f.collection.index_calls==2&&f.collection.history_frames==1&&data.index_receivers.size()==4,
        "default chain did not call actual fast/history selection plus real record initializer");
    check(record!=0&&data.get(Fixture::descriptor+4)==record+0x170u&&data.get(Fixture::descriptor+8)==record+0x170u,
        "default real collection did not feed real candidate reserve/storage");
    check(data.get(record)==Fixture::actor&&data.get(record+4)==Fixture::entry_base&&data.get(record+8)==bits(1),
        "default chain lost actual selected entry or real geometry population");
    check(data.get(record+0x4C)==3&&data.get(record+0x50)==64&&data.get(record+0xD8)==3,
        "default chain skipped actual record metadata/index/property or geometry result");
    check(data.locate(record+0x14,1)[0]==1&&data.locate(record+0x15,1)[0]==1&&data.locate(record+0x1D,1)[0]==1&&
        data.locate(record+0x1F,1)[0]==0xA5,"default chain lost native flags/position or incoming record gap");
    check(data.get(Fixture::entry_base+0xAC)==0x13572468u&&data.get(Fixture::owner+data.index*0x10940u+0x10930u)==13,
        "real history selection/time stores absent from default constructor chain");
    check(f.raw_pointer_allocations==1&&data.allocations.size()==1&&data.regions.at(f.raw_pointer_token).bytes.size()==4&&
        data.allocations.find(f.raw_pointer_token)==data.allocations.end(),"collector pointer allocation was reinterpreted as a candidate array");
    check(data.frees==std::vector<std::array<U,2>>({{f.raw_pointer_token,4}})&&!data.regions.at(f.raw_pointer_token).live,
        "constructor failed to release actual collector raw pointer buffer");
    const auto output=data.frames.front()->token+0x10;
    check(f.collection.output==output&&data.get(output)==f.raw_pointer_token&&data.get(output+4)==f.raw_pointer_token+4&&
        data.get(output+8)==f.raw_pointer_token+4,"default collector did not retain same constructor-frame descriptor identity");
    DefaultConstructorFixture missing;missing.missing_inputs=true;bool unsupported=false;
    try{missing.run();}catch(const fc::UnsupportedCandidateConstructorPath&){unsupported=true;}
    check(unsupported&&missing.providers==1&&missing.collection.index_calls==0&&missing.data.allocations.empty()&&missing.raw_pointer_allocations==0,
        "missing default bindings did not fail lazily before actual collector calls");
    const auto missing_output=missing.data.frames.front()->token+0x10;
    check(missing.data.get(missing_output)==0xBDBDBDBDu&&missing.data.get(missing_output+4)==0xBDBDBDBDu&&
        missing.data.get(missing_output+8)==0xBDBDBDBDu,"missing inputs invented collector zero stores or cleanup");
    DefaultConstructorFixture lazy;lazy.missing_inputs=true;lazy.data.put(Fixture::arguments,0);lazy.run();
    check(lazy.providers==0&&lazy.collection.index_calls==0&&lazy.data.allocations.empty(),
        "null actor consumed unneeded default collector bindings");
    DefaultConstructorFixture partial;partial.data.hook=[&](const std::string& event){
        if(event=="index"&&partial.data.index_receivers.size()==2)throw Failure{};};
    bool thrown=false;try{partial.run();}catch(const Failure&){thrown=true;}
    const auto partial_output=partial.data.frames.front()->token+0x10;
    check(thrown&&partial.providers==1&&partial.collection.index_calls==1&&partial.data.get(partial_output)==0&&
        partial.data.get(partial_output+4)==0&&partial.data.get(partial_output+8)==0&&partial.raw_pointer_allocations==0,
        "actual default collector exception lost prior same-frame zero stores or invented cleanup");
}
}
int main(){try{
    check(std::fegetround()==FE_TONEAREST,"nearest/even required");check((_mm_getcsr()&0xFFC0u)==0x1F80u,"masked SSE/gradual underflow required");
    record_stores_and_field_policy();raw_selection_and_real_population();insertion_and_history();
    exhaustive_raw_byte_selection();live_storage_and_argument_boundaries();initialization_oracles_and_failure_prefixes();
    decoded_frames_and_throw_retention();dependency_failure_snapshots();
    normal_release_and_header_boundaries();
    overlapping_arguments_and_cached_descriptor();
    default_actual_collector_pipeline();
    baseline_default_constructor_pipeline();
    std::cout<<"candidate constructor: "<<checks<<" checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"candidate constructor failed after "<<checks<<" checks: "<<e.what()<<'\n';return 1;}}
