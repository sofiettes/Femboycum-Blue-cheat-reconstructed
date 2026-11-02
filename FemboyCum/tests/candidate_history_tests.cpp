#include "fc/candidate_history.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <functional>
#include <emmintrin.h>
#include <iostream>
#include <limits>
#include <map>
#include <string>
#include <vector>

namespace {
using U=std::uint32_t;
using Frame=fc::CandidateCollectionCallFrame;
std::size_t checks{};
void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
U bits(float value){return std::bit_cast<U>(value);}
float number(U value){return std::bit_cast<float>(value);}
struct Binding{U token,count;};
struct Fixture final:fc::CandidateStorageEffects,fc::CandidateHistoryEffects {
    static constexpr U slot=0x10000000,entry=0x12000000,actor=0x200000,context=0x13000000,owner=0x70000000,peb=0x60000000,timing=0x60001000,header=0x410000,metadata=0x400000;
    std::map<U,std::vector<std::uint8_t>> blocks;
    std::vector<Binding> binds;
    std::vector<U> calls,copy_dest,copy_source,copy_count,process_dest,process_actors;
    std::vector<std::array<U,4>> tests,states;
    std::vector<std::array<U,3>> frame_calls;
    std::vector<std::array<U,2>> index_calls;
    std::vector<double> modulo_inputs;
    std::function<void(U)> hook;
    Frame outer{0x50000000,0x50000200};
    U expected_receiver=actor+8;
    U next_frame=0x51000000,index=1,context_result=context,position_result=0,integer_result=1,float_result=0,test_result=1,entity_result=actor,query_result=123,converted_result=77;
    U fmod_override_call{},fmod_override_value{};
    U format_offset=0x1000,formats{},processes{},mods{},sins{},cosines{},atan64s{},atan32s{};
    std::uint8_t actor_valid=1;
    Fixture(){
        add(slot,0x10940,0);add(entry,0xF100,0);add(actor,0x2000,0);add(context,0x1200,0);add(header,0x200,0);add(metadata,0x100,0);add(0x420000,0x100,0);
        add(0x11000000,0x100,0);add(0x11100000,0x100,0);add(0x11200000,0x100,0);
        add(peb,0x100,0);add(timing,0x100,0);add(owner,0x100,0);add(owner+0x435940,8,0);add(0x2E18D9F8,4,0);add(0x2CF551DC,4,0);add(0x7FFE0000,0x300,0);add(outer.stack_base-0x100,0x500,0xA5);
        set(slot,0x11100000);set(0x11100000,0x11200000);set(0x11200000+4,0x11000000);set(0x11200000+8,2);set(slot+4,0x11000000);set(slot+8,2);set(slot+0xC,0);set(slot+0x10,1);set(0x11000000,entry);set(0x11000004,entry);
        set(actor,0x310000);set(actor+8,0x310008);set(actor+0x1000,metadata);set(metadata,header);set(metadata+0x30,0x420000);set(0x420000,0x100);set(header+0x9C,0);
        global(0x42518540,7);global(0x424B03A8,0);global(0x424FD7A8,0);global(0x424F4AE8,0x1000);global(0x42501CA4,0);global(0x42241C4C,0);global(0x424B1C74,100);global(0x424F4B7C,0);global(0x424F4B18,0x87654321);global(0x4223CA04,timing);global(0x424B004C,owner);global(0x4223F428,0x60002000);add(0x60002000,0x200,0);
        global(0x42501CBC,0);global(0x42500974,0);global(0x42500660,0);global(0x42501CB4,0);global(0x4223DC24,100);global(0x42508430,0);global(0x424AFD68,0x60003000);add(0x60003000,4,0);global(0x424B0020,0x40);
        set(peb+0xA8,0x20);set(timing+0x18,64);set(timing+0x20,bits(1));set(entry+0x94,bits(100));set(entry+0xB4,0x7FFFFFFF);set(entry+0x3C,1);set(0x7FFE0000+0x270,0xADB39A48);
    }
    void add(U address,U size,std::uint8_t fill){check(blocks.emplace(address,std::vector<std::uint8_t>(size,fill)).second,"fixture duplicate block");}
    std::span<std::uint8_t> quiet(U address,U count){auto it=blocks.upper_bound(address);if(it==blocks.begin())throw std::runtime_error("fixture unmapped bytes");--it;U offset=address-it->first;if(offset>it->second.size()||count>it->second.size()-offset)throw std::runtime_error("fixture byte extent address="+std::to_string(address)+" count="+std::to_string(count)+" base="+std::to_string(it->first)+" size="+std::to_string(it->second.size()));return std::span(it->second).subspan(offset,count);}
    void global(U address,U value){add(address,4,0);set(address,value);}
    U get(U address){auto in=quiet(address,4);return U(in[0])|U(in[1])<<8|U(in[2])<<16|U(in[3])<<24;}
    void set(U address,U value){auto out=quiet(address,4);for(unsigned i=0;i<4;++i)out[i]=static_cast<std::uint8_t>(value>>(8*i));}
    void byte(U address,std::uint8_t value){quiet(address,1)[0]=value;}
    void hit(U site){calls.push_back(site);if(hook)hook(site);}
    std::span<std::uint8_t> bind_bytes(U token,U count)override{binds.push_back({token,count});return quiet(token,count);}
    U allocate_41da7b7c(U)override{throw std::runtime_error("unexpected allocation");}
    void copy_4200c9a0(U to,U from,U count)override{copy_dest.push_back(to);copy_source.push_back(from);copy_count.push_back(count);hit(0x4200C9A0);auto input=quiet(from,count),out=quiet(to,count);std::memmove(out.data(),input.data(),count);}
    void dispose_41da7be5(U,U)override{throw std::runtime_error("unexpected disposal");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw std::runtime_error("unexpected aligned disposal");}
    Frame frame_for_call(U callee,U site,U parent)override{frame_calls.push_back({callee,site,parent});Frame result{next_frame,next_frame+0x200};next_frame+=0x1000;add(result.stack_base-0x100,0x500,0xA5);return result;}
    U thread_epoch(U tls)override{check(tls==7,"TLS index");return 1;}
    U peb_object()override{return peb;}
    U actor_index_virtual28(U receiver)override{check(receiver==expected_receiver,"index receiver");hit(0x28);return index;}
    U actor_index_virtual28_from_vtable(U receiver,U table)override{index_calls.push_back({receiver,table});return actor_index_virtual28(receiver);}
    U integer_virtual34(U)override{hit(0x34);return integer_result;}
    U float_virtual30_return_bits(U receiver)override{check(receiver==0x2E18D9F8,"float receiver");hit(0x30);return float_result;}
    U context_41343b20(U)override{hit(0x41343B20);return context_result;}
    U history_index_413341e0(U,U)override{hit(0x413341E0);return 0;}
    U history_4135f0e0(U,U)override{hit(0x4135F0E0);return position_result;}
    U fallback_414f2d80_eax()override{throw std::runtime_error("unexpected whole fallback callback");}
    void format_41bc0660(U format,U studio,U table,U property)override{++formats;check(std::string(reinterpret_cast<const char*>(quiet(format,16).data()))=="%s %s %s is 0\n","format bytes");check(std::string(reinterpret_cast<const char*>(quiet(studio,16).data()))=="m_pStudioHdr","studio bytes");check(std::string(reinterpret_cast<const char*>(quiet(table,32).data()))=="DT_BaseAnimating","table bytes");check(std::string(reinterpret_cast<const char*>(quiet(property,32).data()))=="m_hLightingOrigin","property bytes");hit(0x41BC0660);set(0x424F4AE8,format_offset);}
    void fill_4200cf20(U,std::uint8_t,U)override{throw std::runtime_error("unexpected fill");}
    std::uint8_t test_413ffe80_al(U object,U value,U option,fc::CandidateStorageEffects& storage)override{check(&storage==static_cast<fc::CandidateStorageEffects*>(this),"test shared storage");tests.push_back({object,value,option,0});hit(0x413FFE80);return static_cast<std::uint8_t>(test_result);}
    void state_41b65ac0(U output,U object,U time,U option,fc::CandidateStorageEffects& storage)override{check(&storage==static_cast<fc::CandidateStorageEffects*>(this),"state shared storage");states.push_back({output,object,time,option});byte(output,0);std::fill(quiet(output+4,0x2C).begin(),quiet(output+4,0x2C).end(),std::uint8_t{0});hit(0x41B65AC0);}
    void process_41b6d170(U object,U matrix,U mask,U,fc::CandidateStorageEffects& storage)override{check((object==actor||object==0x220000)&&mask==0x7FF00&&&storage==static_cast<fc::CandidateStorageEffects*>(this),"process contract");process_dest.push_back(matrix);process_actors.push_back(object);++processes;hit(0x41B6D170);}
    U query_413130e0(U address)override{check(address==0x40,"time getter property address");hit(0x413130E0);return query_result;}
    U conversion_414f2a50(U value)override{check(value==query_result,"time getter conversion input");hit(0x414F2A50);return converted_result;}
    U entity_virtual0c(U receiver,U value)override{check(receiver==0x2CF551DC&&value==1,"entity lookup arguments");hit(0xC);return entity_result;}
    std::uint8_t actor_virtual278_al(U value)override{check(value==actor,"actor gate receiver");hit(0x278);return actor_valid;}
    U fmod_42031040_binary32(double value,double modulus)override{check(modulus==360.0,"modulus");modulo_inputs.push_back(value);++mods;hit(0x42031040);return mods==fmod_override_call?fmod_override_value:bits(static_cast<float>(std::fmod(value,modulus)));}
    U sin_420338d0_binary32(double value)override{++sins;hit(0x420338D0);return bits(static_cast<float>(std::sin(value)));}
    U cos_42030390_binary32(double value)override{++cosines;hit(0x42030390);return bits(static_cast<float>(std::cos(value)));}
    std::uint64_t atan2_4202f7d0_binary64(double y,double x)override{++atan64s;hit(0x4202F7D0);return std::bit_cast<std::uint64_t>(std::atan2(y,x));}
    U atan2_4202f7d0_binary32(double y,double x)override{++atan32s;hit(0x4202F7D0);return bits(static_cast<float>(std::atan2(y,x)));}
    U select(U a=0){return fc::select_candidate_history_ordinary(slot,a,actor,outer,*this,*this);}
    U update(U a=0,U out=0x16000000){if(!blocks.contains(out))add(out,4,0xCC);return fc::update_candidate_history_state_ordinary(slot,a,actor,out,outer,*this,*this);}
    void prepare(U value=0,U option=1){fc::prepare_candidate_history_entry_ordinary(entry,value,option,outer,*this,*this);}
    void heavy(){set(0x42241C4C,1);set(slot+0x10,0);set(context+0x4C,0);set(entry+0x94,bits(100));set(context+0xF04+0x1C,bits(100));}
    void pose(U pointer,float x,float y,float z,float time){set(pointer+4,bits(x));set(pointer+8,bits(y));set(pointer+0xC,bits(z));set(pointer+0x1C,bits(time));}
    void identity(U pointer,float x=0,float y=0,float z=0){for(U i=0;i<12;++i)set(pointer+i*4,0);set(pointer,bits(1));set(pointer+0x14,bits(1));set(pointer+0x28,bits(1));set(pointer+0xC,bits(x));set(pointer+0x1C,bits(y));set(pointer+0x2C,bits(z));}
};
template<class Call>void failure(Call call,const char* message){bool caught=false;try{call();}catch(const std::exception&){caught=true;}check(caught,message);}
float normalized(float x){if(!std::isfinite(x))x=0;float r=std::fmod(x,360.0f);if(r>180)r-=360;if(r<-180)r+=360;return r;}
void angular_cases(){
    Fixture f;
    for(int a=-1080;a<=1080;a+=37)for(int b=-900;b<=900;b+=83){float first=static_cast<float>(a),second=static_cast<float>(b);U result=fc::history_angular_delta_return_bits_ordinary(bits(first),bits(second),f.outer,f,f);float expected=normalized(normalized(first)-normalized(second));check(number(result)==expected,"independent angle grid");}
    for(U first:{0u,0x80000000u,1u,0x80000001u,0x7F800000u,0xFF800000u,0x7FC12345u,0x7F812345u}){U result=fc::history_angular_delta_return_bits_ordinary(first,bits(7),f.outer,f,f);float expected=normalized(normalized(number(first))-7);check(number(result)==expected,"angle classification and raw signed input");check(f.get(f.outer.stack_base+0x24)==0&&f.get(f.outer.stack_base+0x28)==0&&f.get(f.outer.stack_base+0x2C)==0,"angle packed high lanes defined");}
    for(unsigned stop=1;stop<=3;++stop){Fixture x;unsigned seen{};x.hook=[&](U site){if(site==0x42031040&&++seen==stop)throw std::runtime_error("math failure");};failure([&]{fc::history_angular_delta_return_bits_ordinary(bits(720),bits(15),x.outer,x,x);},"angle actual failure");check(seen==stop,"angle failure position");if(stop==1)check(x.get(x.outer.stack_base+0x1C)==0xA5A5A5A5,"first narrowing retained on throw");else check(x.get(x.outer.stack_base+0x1C)==0,"first narrowing published");}
}
void short_and_metadata(){
    {Fixture f;f.set(Fixture::slot+0x10,0);check(f.select()==0&&f.calls.empty(),"empty selector is lazy");}
    for(U delta:{0u,1u,2u,3u,0xFFFFFFFFu,0xFFFFFFFEu,0x80000000u}){Fixture f;f.byte(Fixture::entry+0xB1,8);f.set(0x60002000+0x16C,delta);U expected=(delta<=2||delta>=0xFFFFFFFE)?Fixture::entry:0;check(f.select()==expected,"marked record magnitude");check(f.calls.empty(),"marked record skips all queries");if(expected)check(f.get(Fixture::entry+0xAC)==0x87654321,"marked current stamp");}
    {Fixture f;f.context_result=0;check(f.select()==0,"null selector context");check(f.calls==std::vector<U>({0x28,0x41343B20}),"null context read order");}
    {Fixture f;f.set(0x42241C4C,1);f.set(Fixture::context+0xB0,1);check(f.select()==0,"gated context count");}
    {Fixture f;f.set(0x424F4AE8,0);check(f.select()==Fixture::entry,"diagnostic then real updater fast branch");check(f.formats==1,"one diagnostic");check(f.get(f.outer.stack_base+0x30)==0,"updater output starts zero");}
    {Fixture f;f.set(Fixture::actor+0x1000,0);check(f.select()==0,"missing metadata pointer");check(std::find(f.calls.begin(),f.calls.end(),0x413341E0u)==f.calls.end(),"metadata rejection skips updater");}
    {Fixture f;f.set(0x424B03A8,2);failure([&]{f.select();},"cold selector cache");check(f.copy_dest.empty(),"cold selector retains matrices");}
    {Fixture f;check(f.update()==1,"updater ordinary fast mode");check(f.get(0x16000000)==0xCCCCCCCC,"fast updater retains output");check(f.calls==std::vector<U>({0x28,0x41343B20,0x28,0x28,0x413341E0,0x4135F0E0}),"updater index/query order");}
}
void updater_paths(){
    {Fixture f;f.heavy();f.pose(Fixture::context+0xF04,1,2,3,100);f.set(Fixture::context+0xF04+0x20,bits(17));f.set(Fixture::context+0xF04+0x28,bits(30));f.set(Fixture::context+0xF04+0x2C,bits(40));f.set(Fixture::entry+0x34,bits(7));f.set(Fixture::entry+0x38,bits(8));f.set(Fixture::entry+0x80,0xABCDEF00);f.byte(Fixture::context+0xF04,3);check(f.update()==2,"fallback state publication");check(f.get(Fixture::slot+0x1870)==bits(1)&&f.get(Fixture::slot+0x1878)==bits(3),"chosen pose origin");check(f.get(Fixture::slot+0x18A8)==bits(17)&&f.get(Fixture::slot+0x18D8)==bits(30)&&f.get(Fixture::slot+0x18D4)==bits(40),"later native overrides");check(f.get(Fixture::slot+0x18F0)==0xABCDEF03,"raw chosen byte OR");check(f.quiet(Fixture::slot+0x1915,2)[0]==1,"state ready byte");check(f.get(f.outer.stack_base+0x38)==0&&f.get(f.outer.stack_base+0x3C)==0&&f.get(f.outer.stack_base+0x40)==0,"updater full CVTT packed lanes");}
    {Fixture f;f.heavy();f.set(Fixture::peb+0xA8,0);failure([&]{f.update();},"updater PEB guard");check(f.get(f.outer.stack_base+0x48)==0x20,"guard spill before failure");check(f.copy_dest.empty(),"updater guard no copies");}
    {Fixture f;f.heavy();f.add(0x14000000,0x100,0);f.add(0x14100000,0x100,0);f.position_result=0x14100000;f.set(Fixture::context+0xF3C,0x14000000);f.set(Fixture::context+0xF40,0x14000070);f.pose(0x14100000,0,0,0,100);f.pose(0x14000000,1,2,3,100);f.pose(0x14000038,0,0,0,101);f.byte(0x14000001,1);f.byte(0x14000039,1);check(f.update(100)==2,"reverse history chooses bounded sample");check(f.get(Fixture::slot+0x1870)==bits(1),"reverse sample published");}
    for(bool valid:{false,true}){Fixture f;f.heavy();f.set(Fixture::timing+0x20,bits(0.01f));f.set(Fixture::entry+0x94,bits(1));f.add(0x14000000,0x100,0);f.add(0x14100000,0x100,0);f.position_result=0x14100000;f.set(Fixture::context+0xF3C,0x14000000);f.set(Fixture::context+0xF40,0x14000070);f.pose(0x14100000,0,0,0,1);f.pose(0x14000000,1000,0,0,1);f.pose(0x14000038,0,0,0,1.01f);f.byte(0x14000001,1);f.byte(0x14000039,1);check(f.update(valid?101u:0u)==2,"reverse distance invokes real window");check(f.get(Fixture::slot+0x1904)==bits(valid?1.01f:1.0f),"real window selects candidate vs fallback");check(std::count(f.calls.begin(),f.calls.end(),0x30u)==2,"real window float call executed");check(std::any_of(f.frame_calls.begin(),f.frame_calls.end(),[](auto c){return c[0]==0x41400BF0&&c[1]==0x413F9AC3;}),"real window actual child frame");}
}
void diagnostic_argument_store_prefix(){
    for(bool prepare:{false,true})for(bool fail:{false,true}){
        Fixture f;f.set(0x424F4AE8,0);bool observed=false,caught=false;
        if(prepare){f.set(Fixture::entry+0xB4,0xFFFFFFFFu);f.test_result=0;}
        const U s=f.outer.stack_base;
        const std::array<U,4> expected=prepare?std::array<U,4>{s+0x90,s+0x70,s+0x40,s+0x60}:
            std::array<U,4>{s+0xB0,s+0x60,s+0x30,s+0x50};
        f.hook=[&](U site){if(site==0x41BC0660){
            observed=true;
            for(U i=0;i<4;++i)check(f.get(s-4*(i+1))==expected[i],"formatter native PUSH store prefix");
            if(prepare)check(f.states.size()==1&&f.copy_dest.empty(),"prepare formatter retains prior state before copy");
            if(fail)throw std::runtime_error("diagnostic formatter failure");
        }};
        try{if(prepare)f.prepare(bits(2),1);else check(f.select()==Fixture::entry,"selection diagnostic success");}
        catch(const std::exception&){caught=true;}
        check(observed&&caught==fail&&f.formats==1,"diagnostic formatter reached exact success/throw stage");
        if(fail){
            for(U i=0;i<4;++i)check(f.get(s-4*(i+1))==expected[i],"formatter throw retains native PUSH stores");
            check(f.get(0x424F4AE8)==0&&f.copy_dest.empty(),"formatter throw skips cache reload and copies");
            if(prepare)check(f.get(Fixture::entry+0xB4)==0xFFFFFFFFu,"formatter throw retains entry completion marker");
        }else if(prepare)check(f.processes==1&&f.get(Fixture::entry+0xB4)==0,"prepare diagnostic normal continuation");
    }
}

void prepare_paths(){
    {Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.set(f.outer.stack_base+0xF0,0xDEADBEEF);f.set(f.outer.stack_base+0xF4,0xC0FFEE77);f.prepare(bits(2),1);check(f.tests.size()==1&&f.tests[0][1]==0xDEADBEEF&&f.tests[0][2]==0xC0FFEE00,"prepare independent raw nested seed");check(f.states.empty(),"test true skips prepare rest");}
    {Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.test_result=0;f.entity_result=0;f.prepare();check(f.states.empty()&&f.get(Fixture::entry+0xB4)==0xFFFFFFFF,"null entity retains entry");}
    for(U option:{0u,1u,0xFFFFFF00u,0xABCDEF01u}){Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.test_result=0;f.set(f.outer.stack_base+0xBC,0x123456FF);f.prepare(bits(2.5f),option);check(f.states.size()==1&&f.states[0][3]==0x12345601,"state constructor preserves own high24 seed");check(f.states[0][2]==bits((option&255)?2.5f:77.0f),"prepare low option byte only");check(f.processes==1&&f.get(Fixture::entry+0xB4)==0,"full prepare normal completion");check(f.get(f.outer.stack_base+0xD4)==f.get(Fixture::entry)&&f.get(f.outer.stack_base+0xE0)==f.get(Fixture::entry+0x38),"prepared packed entry state");}
    {Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.set(Fixture::entry+0xB0,0xE0);f.test_result=0;f.prepare(bits(1),1);check(f.process_dest==std::vector<U>({Fixture::entry+0x78C0,Fixture::entry+0x90C0,Fixture::entry+0xA8C0,Fixture::entry+0xC0C0,Fixture::entry+0xD8C0}),"all prepare flag branches");check(f.copy_source==std::vector<U>({Fixture::entry+0xC0,Fixture::entry+0x18C0,Fixture::entry+0x30C0,Fixture::entry+0x48C0,Fixture::entry+0x60C0}),"prepare exact source order");}
    {Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.test_result=0;f.add(0x15000000,0x100,0);f.set(0x15000000+0xB4,0xBADC0FFE);f.hook=[&](U site){if(site==0x41B6D170)f.set(f.outer.stack_base+0xC,0x15000000);};f.prepare();check(f.get(Fixture::entry+0xB4)==0&&f.get(0x15000000+0xB4)==0xBADC0FFE,"prepare restored entry cached before process");}
    {Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.test_result=0;f.hook=[](U site){if(site==0x41B65AC0)throw std::runtime_error("state failure");};failure([&]{f.prepare(bits(3),1);},"state failure");check(f.states.size()==1,"injected state constructor throw was reached");check(f.get(f.outer.stack_base+0xB8)==bits(3)&&f.get(f.outer.stack_base+0xBC)==0xA5A5A501,"state failure initialized prefix");check(f.copy_dest.empty()&&f.get(Fixture::entry+0xB4)==0xFFFFFFFF,"state failure skips copy/publication");}
}

void live_aliases_and_exceptional_values(){
    {Fixture f;f.context_result=0;f.expected_receiver=f.outer.stack_base+0x4C;f.set(f.expected_receiver,0x12345678);check(fc::select_candidate_history_ordinary(Fixture::slot,0,f.outer.stack_base+0x44,f.outer,f,f)==0,"coherent frame actor alias");check(f.index_calls==std::vector<std::array<U,2>>({{f.expected_receiver,0x12345678}}),"selector captures vtable before saved network store");check(f.get(f.expected_receiver)==f.expected_receiver,"selector saved network store remains");}

    {Fixture f;f.binds.clear();f.select();check(f.binds.size()>7,"selector binding sequence");const U expected[]={f.outer.frame_pointer+8,f.outer.frame_pointer+0xC,Fixture::slot+0x10,Fixture::slot+8,Fixture::slot+0xC,Fixture::slot+4,0x11000000};for(unsigned i=0;i<7;++i)check(f.binds[i].token==expected[i],"native selector ring field acquisition order");}
    {Fixture f;f.add(0x210000,0x20,0);f.set(0x210008,0x12345678);f.hook=[&](U site){if(site==0x41343B20)f.set(f.outer.stack_base+0x68,0x210000);};check(f.update()==1,"redirected actor argument fast updater");check(f.index_calls==std::vector<std::array<U,2>>({{Fixture::actor+8,0x310008},{Fixture::actor+8,0x310008},{Fixture::actor+8,0x12345678}}),"third call cached receiver and fresh dispatch table");}
    {Fixture f;f.set(0x424F4AE8,0);f.add(0x15000000,0x100,0);f.hook=[&](U site){if(site==0x41BC0660)f.set(f.outer.stack_base+0x2C,0x15000000);};check(f.select()==Fixture::entry,"formatter cannot replace already cached entry");check(f.get(Fixture::entry+0xAC)==0x87654321&&f.get(0x15000000+0xAC)==0,"cached entry receives fast stamp");}
    {Fixture f;f.heavy();f.add(0x19000000,0xC0,0);f.set(0x19000000+0x94,bits(100));f.set(0x19000000+0x30,bits(33));f.hook=[&](U site){if(site==0x4135F0E0)f.set(f.outer.stack_base+0x14,0x19000000);};check(f.update()==2,"live saved latest entry after query");check(f.get(Fixture::slot+0x18A0)==bits(33),"publication uses fresh local14 entry");}
    for(U interval:{0u,0x7F800000u,0x7FC12345u,bits(-1)}){Fixture f;f.heavy();f.set(Fixture::timing+0x20,interval);check(f.update()==2,"exceptional interval ordinary control");check(f.get(f.outer.stack_base+0x38)==0&&f.get(f.outer.stack_base+0x3C)==0&&f.get(f.outer.stack_base+0x40)==0,"exceptional interval packed lanes");}
    {Fixture f;f.heavy();f.float_result=0x7FC12345;check(f.update()==2,"NaN virtual time follows MAXSS/CVTT path");check(f.get(f.outer.stack_base+0x34)==0xCF000000,"NaN conversion indefinite promoted tofloat");}
    for(std::array<U,3> input:std::vector<std::array<U,3>>{{0x80000000,0,0x80000000},{0,0x80000000,0},{bits(-360),0,0x80000000},{bits(360),0,0}}){Fixture f;check(fc::history_angular_delta_return_bits_ordinary(input[0],input[1],f.outer,f,f)==input[2],"angle raw signed zero");}
    {Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.test_result=0;f.hook=[&](U site){if(site==0x413FFE80)f.set(f.outer.frame_pointer+0xC,0);};f.prepare(bits(2.5f),1);check(f.states[0][2]==bits(77),"prepare option reread after nested test");}
    {Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.test_result=0;f.set(Fixture::entry+0xB0,0xE0);f.set(Fixture::header+0x9C,128);unsigned copies{};f.hook=[&](U site){if(site==0x4200C9A0&&++copies==1)f.set(f.outer.stack_base+0x38,0);};f.prepare();check(f.copy_count==std::vector<U>({0x1800,0,0,0,0}),"subsequent prepare copies reread byte count");check(f.processes==5,"zero copies still invoke actual process");}
    {Fixture f;f.heavy();f.set(Fixture::entry+0x40,0);f.set(0x60002000+0x16C,1);f.set(0x42501CBC,100);f.set(Fixture::context+0xF04+0x10,bits(3));f.global(0x310100,0);f.set(0x42501CA4,0x310100);unsigned integers{};f.hook=[&](U site){if(site==0x34&&++integers==2){f.integer_result=0;f.set(0x42241C4C,0);f.set(Fixture::slot+0x18B0,3);}};check(f.update()==2,"late convar mode update");check(integers==2&&f.quiet(Fixture::slot+0x1916,1)[0]==1,"late convar reloads live state18B0");}
    for(bool valid:{false,true}){Fixture f;f.heavy();f.set(Fixture::slot+0x10,3);f.set(Fixture::slot+8,4);f.set(0x11200000+8,4);f.set(Fixture::timing+0x20,bits(0.01f));f.set(Fixture::entry+0x94,bits(1.01f));f.pose(Fixture::context+0xF04,0,0,0,1);f.add(0x18000000,0xA0,0);f.set(0x11000004,0x18000000);f.set(0x18000000,bits(1000));f.set(0x18000000+0x94,bits(1.02f));f.add(0x16001000,4,0xDD);f.add(0x1A000000,0x10940,0);f.add(0x1B000000,0x38,0);f.pose(0x1B000000,4,5,6,1);unsigned floats{};f.hook=[&](U site){if(site==0x30){++floats;if(floats==1&&valid){f.set(f.outer.stack_base+0x64,101);f.set(f.outer.stack_base+0x6C,0x16001000);}if(floats==2&&!valid){f.set(f.outer.stack_base+0x2C,0x1A000000);f.set(f.outer.stack_base+0x1C,0x1B000000);}}};check(f.update(0)==(valid?1u:2u),"ring discontinuity real window result");check(floats==2,"ring discontinuity calls real window");if(valid){check(f.get(0x16001000)==Fixture::entry&&f.get(0x16000000)==0xCCCCCCCC,"successful ring uses live output pointer");}else{check(f.get(0x1A000000+0x1904)==bits(1)&&f.quiet(0x1A000000+0x1916,1)[0]==1&&f.get(0x1A000000+0x1870)==bits(4)&&f.get(Fixture::slot+0x1904)==0,"unsuccessful ring restores live2C/1C and carries ordered comparison");}}
}

void setup_correction(Fixture& f,U flags=0){f.heavy();f.set(Fixture::slot+0x10,1);f.set(Fixture::context+0xB0,2);f.set(Fixture::context+0xA0,0x11100000);f.set(Fixture::context+0xAC,1);f.add(0x17000000,4,0);f.set(0x11000004,0x17000000);f.set(Fixture::entry,bits(1000));f.pose(Fixture::context+0xF04,10,20,30,100);f.set(Fixture::context+0xF04+0x28,bits(90));f.set(Fixture::entry+0xB0,flags);f.set(Fixture::header+0x9C,1);for(U off:{0xC0u,0x18C0u,0x30C0u,0x48C0u,0x60C0u})f.identity(Fixture::entry+off,1000,0,0);}
void final_call_and_math_edges(){
    {Fixture f;setup_correction(f);bool changed_pitch=false,changed_translation=false;f.hook=[&](U site){if(site==0x420338D0&&!f.frame_calls.empty()){U current=f.frame_calls.back()[0],stack=f.next_frame-0x1000;if(current==0x41573520&&!changed_pitch){f.set(f.get(stack+0x78),bits(30));changed_pitch=true;}if(current==0x415730C0&&!changed_translation){f.set(f.get(stack+0x80),bits(1234));changed_translation=true;}}};check(f.select()==Fixture::slot+0x1870,"CRT mutated live angle and translation cells");check(changed_pitch&&changed_translation,"both actual CRT mutations applied");check(std::fabs(number(f.get(Fixture::slot+0x1950))+0.5f)<0.001f&&f.get(Fixture::slot+0x193C)==bits(1234),"later angle/translation acquisitions remain live");}

    {Fixture f;f.hook=[&](U site){if(site==0x42031040&&f.mods==1)f.set(f.outer.stack_base+0x44,bits(30));};check(fc::history_angular_delta_return_bits_ordinary(bits(90),bits(0),f.outer,f,f)==bits(60),"CRT mutation reaches fresh second angular input");}
    {Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.set(Fixture::entry+0xB0,0xE0);f.test_result=0;f.add(0x220000,0x2000,0);f.hook=[&](U site){if(site==0x41B6D170&&f.processes==1)f.set(f.outer.stack_base+0x3C,0x220000);};f.prepare();check(f.process_actors==std::vector<U>({Fixture::actor,Fixture::actor,Fixture::actor,Fixture::actor,0x220000}),"middle process actors cached and final40 freshly restored");}
    for(bool nan:{false,true}){Fixture f;setup_correction(f);for(U i=0;i<12;++i)f.set(Fixture::entry+0xC0+i*4,0);f.set(Fixture::entry+0xCC,bits(1000));if(nan)f.set(Fixture::entry+0xC0,0x7FC12345);check(f.select()==Fixture::slot+0x1870,"epsilon/unordered matrix path completes");check(f.atan64s==2&&f.atan32s==0,"epsilon/unordered branch skips roll atan2");if(nan)check(std::isnan(number(f.get(Fixture::slot+0x1930))),"unordered matrix result remains NaN");else check(std::fabs(number(f.get(Fixture::slot+0x1930))-1)<0.001f,"zero matrix angle fallback rebuilds identity");}
    {Fixture f;setup_correction(f);f.fmod_override_call=3;f.fmod_override_value=0x7FC12345;check(f.select()==Fixture::slot+0x1870,"NaN delta native unordered early return");check(f.sins==0&&f.cosines==0&&f.atan64s==0&&f.atan32s==0,"NaN delta skips all matrix math calls");check(f.get(Fixture::slot+0x1930)==bits(1)&&f.get(Fixture::slot+0x193C)==bits(10),"NaN delta retains orientation after translation");}
    {Fixture f;setup_correction(f,0xE0);f.hook=[](U site){if(site==0x420338D0)throw std::runtime_error("matrix CRT failure");};failure([&]{f.select();},"matrix actual call failure");check(f.sins==1,"injected first matrix CRT throw was reached");check(f.copy_dest.size()==5&&f.get(Fixture::slot+0x193C)==bits(10),"matrix failure retains completed copies and translation");check(f.get(Fixture::slot+0x1924)==0xFFFFFFFF&&f.get(Fixture::slot+0x1920)==0,"matrix failure skips final flags/counter");}
    for(bool no_change:{false,true}){Fixture f;setup_correction(f);if(no_change){f.set(Fixture::entry,0);f.set(Fixture::context+0xAC,0);f.set(0x11000004,Fixture::entry);f.add(0x14000000,0x100,0);f.add(0x14100000,0x100,0);f.position_result=0x14100000;f.set(Fixture::context+0xF3C,0x14000000);f.set(Fixture::context+0xF40,0x14000070);f.pose(0x14100000,0,0,0,100);f.pose(0x14000000,0,0,0,100);f.pose(0x14000038,0,0,0,101);f.byte(0x14000001,1);f.byte(0x14000039,1);f.set(Fixture::context+0xF04+0x28,0);}f.add(0x1A000000,0x10940,0xA5);f.add(0x1C000000,12,0);f.hook=[&](U site){if(site==0x413FFE80){f.set(f.outer.stack_base+0x4C,0x1C000000);f.set(f.outer.stack_base+0x90,0x1A000000);}};check(f.select(no_change?100u:0u)==0x1C000000,"final prepare returns fresh redirected4C");check(f.tests.size()==1&&f.tests[0][0]==Fixture::slot+0x1870,"prepare receives pre-call captured pointer");check(f.get(Fixture::slot+0x1924)==0x7FFFFFFF&&f.get(0x1A000000+0x1924)==0xA5A5A5A5,"final counter uses cached slot despite90 mutation");if(no_change)check(f.sins==0&&f.get(f.outer.stack_base+0x90)==0x1A000000,"no-correction final path retains incoming pair until callback");}
}
void selection_correction(){
    for(bool rotate:{false,true}){Fixture f;f.heavy();f.set(Fixture::slot+0x10,1);f.set(Fixture::context+0xB0,2);f.set(Fixture::context+0xA0,0x11100000);f.set(Fixture::context+0xAC,1);f.add(0x17000000,4,0);f.set(0x11000004,0x17000000);f.set(Fixture::entry,bits(1000));f.pose(Fixture::context+0xF04,10,20,30,100);f.set(Fixture::context+0xF04+0x28,bits(rotate?90.0f:0.0f));f.set(Fixture::entry+0xB0,0xE0);f.set(Fixture::header+0x9C,1);for(U off:{0xC0u,0x18C0u,0x30C0u,0x48C0u,0x60C0u})f.identity(Fixture::entry+off,1000,0,0);f.set(f.outer.stack_base+0xD8,0xDEADBEEF);f.set(f.outer.stack_base+0xDC,0x12345678);check(f.select()==Fixture::slot+0x1870,"corrected selector returns live summary token");check(f.copy_dest.size()==5,"all corrected source matrix copies");check(f.get(Fixture::slot+0x1920)==0xE0&&f.get(Fixture::slot+0x1924)==0x7FFFFFFF,"correction final flags and counter");for(U off:{0x1930u,0x3130u,0x4930u,0x6130u,0x7930u}){check(std::fabs(number(f.get(Fixture::slot+off+0xC))-10)<0.001f&&std::fabs(number(f.get(Fixture::slot+off+0x1C))-20)<0.001f&&std::fabs(number(f.get(Fixture::slot+off+0x2C))-30)<0.001f,"actual rotation preserves translated center");check(std::fabs(number(f.get(Fixture::slot+off))-(rotate?0.0f:1.0f))<0.001f,"actual rotation basis");}check(f.sins==(rotate?30u:0u)&&f.cosines==f.sins,"actual six trig calls per matrix");check(f.atan64s==(rotate?10u:0u)&&f.atan32s==(rotate?5u:0u),"actual atan2 narrowing sites");check(std::count_if(f.frame_calls.begin(),f.frame_calls.end(),[](auto c){return c[0]==0x413F4620;})==1,"real special transform frame");auto prepare_frame=std::find_if(f.frame_calls.begin(),f.frame_calls.end(),[](auto c){return c[0]==0x413F3AC0;});check(prepare_frame!=f.frame_calls.end(),"real prepare dependency");check(f.get(f.outer.stack_base-8)==0xDEADBEEF&&f.get(f.outer.stack_base-4)==0x12345600,"selection own independent seed");}
}
}
int main(){try{check((_mm_getcsr()&0xFFC0u)==0x1F80u,"required SSE2 nearest/even masked gradual FP controls");angular_cases();short_and_metadata();updater_paths();prepare_paths();live_aliases_and_exceptional_values();final_call_and_math_edges();selection_correction();diagnostic_argument_store_prefix();std::cout<<checks<<" candidate history checks passed\n";return 0;}catch(const std::exception& error){std::cerr<<"after "<<checks<<" checks: "<<error.what()<<'\n';return 1;}}
