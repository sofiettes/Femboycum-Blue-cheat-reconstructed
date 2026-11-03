#pragma once
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_leaf.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cfenv>
#include <cmath>
#include <cstring>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <xmmintrin.h>
namespace {
using U=std::uint32_t;using Frame=fc::CandidateCollectionCallFrame;inline unsigned checks{};
U bits(float x){return std::bit_cast<U>(x);}float number(U x){return std::bit_cast<float>(x);}
void check(bool x,const char* why){++checks;if(!x)throw std::runtime_error(why);}
template<class E,class F>void caught(F f){bool seen=false;try{f();}catch(const E&){seen=true;}check(seen,"required failure reached");}
struct Failure{};
struct Case:fc::CandidateStorageEffects,fc::CandidateEntryCollectionEffects,fc::CandidateEntryStateEffects{
    static constexpr U actor=0x100000,other=0x110000,out=0x200000,local_cell=0x300000,timing=0x400000,matrices=0x500000,state=0x600000,
        peb=0x700000,engine=0x800000,table=0x810000,metadata_outer=0xA00000,model=0xA10000,masks=0xA20000;
    std::map<U,std::vector<std::uint8_t>> regions;
    std::map<U,U> operands;
    std::vector<std::string> events;
    std::vector<std::array<U,3>> virtuals;
    std::vector<std::array<U,3>> frame_calls;
    std::vector<std::array<U,4>> format_calls;
    std::vector<std::pair<char,double>> trig_calls;
    U epoch{},index{},convar_result{};std::uint8_t engine_result{1};unsigned epochs{},peb_reads{},engine_calls{},index_calls{},convar_calls{};
    std::function<void(U)> on_operand;
    std::function<void()> on_engine,on_index,on_trig,on_format,on_epoch;
    Case(){
        map(0x42230000u,0x300000u);map(actor,0x400);map(other,0x400);map(out,0x40,0xA6);
        map(local_cell,4);map(timing,0x100);map(matrices,0x4000);map(state,0x40,0xB5);map(peb,0x1000);
        map(engine,4);map(table,0x200);map(0x820000u,0x100);map(0x9000000u,0x20000,0xC7);
        map(metadata_outer,0x100);map(model,0x400);map(masks,0x400);
        put(0x42518540u,7);put(0x4223CA04u,timing);put(timing+0x10,bits(2));put(timing+0x20,bits(0.015625f));
        put(0x424F6398u,0x100);putb(actor+0x100,0xFF);putb(other+0x100,0xFE);
        put(0x424B03D0u,0x104);put(actor+0x10C,bits(3));put(other+0x10C,bits(30));
        put(0x42500658u,0x110);put(actor+0x110,bits(4));put(other+0x110,bits(40));
        put(0x425008D0u,0x114);put(actor+0x114,bits(5));put(other+0x114,bits(50));
        put(0x424F4B24u,0x120);xyz(actor+0x120,6,7,8);xyz(other+0x120,60,70,80);
        put(0x425006E8u,0x130);put(actor+0x14C,bits(9));put(other+0x14C,bits(90));
        put(0x42500650u,0x150);xyz(actor+0x150,10,11,12);xyz(other+0x150,100,110,120);
        put(0x424FDD7Cu,0x160);xyz(actor+0x160,13,14,15);xyz(other+0x160,130,140,150);
        put(0x42506C8Cu,0x170);put(0x424AFD68u,local_cell);put(peb+0xA8,0x20);
        put(engine,table);put(table+0x174,0x12345678u);put(actor+8,0x820000u);put(other+8,0x820000u);put(0x820028u,0xABCDEF12u);
        operands.emplace(0x41B664BCu,engine);operands.emplace(0x41B6DBE5u,0xD00001u);operands.emplace(0x41B6DC3Du,0xD00001u);
    }
    void map(U token,U count,std::uint8_t seed=0){regions.emplace(token,std::vector<std::uint8_t>(count,seed));}
    std::span<std::uint8_t> bind_bytes(U token,U count)override{
        auto it=regions.upper_bound(token);if(it==regions.begin())throw fc::UnsupportedCandidateEntryStatePath("missing fixture bytes");--it;
        const U delta=token-it->first;
        if(delta>it->second.size()||count>it->second.size()-delta)throw fc::UnsupportedCandidateEntryStatePath("missing fixture bytes");
        return{it->second.data()+delta,count};
    }
    U get(U token){U value;const auto b=bind_bytes(token,4);std::memcpy(&value,b.data(),4);return value;}
    void put(U token,U value){const auto b=bind_bytes(token,4);std::memcpy(b.data(),&value,4);}
    std::uint8_t getb(U token){return bind_bytes(token,1)[0];}void putb(U token,std::uint8_t value){bind_bytes(token,1)[0]=value;}
    void xyz(U token,float x,float y,float z){put(token,bits(x));put(token+4,bits(y));put(token+8,bits(z));}
    void matrix(U index_value,float x,float y,float z){
        const U p=matrices+index_value*48u;const auto b=bind_bytes(p,48);std::fill(b.begin(),b.end(),std::uint8_t{0});
        put(p,bits(1));put(p+0x14,bits(1));put(p+0x28,bits(1));put(p+0xC,bits(x));put(p+0x1C,bits(y));put(p+0x2C,bits(z));
    }
    std::vector<std::uint8_t> snapshot(U token,U count){const auto b=bind_bytes(token,count);return{b.begin(),b.end()};}
    U allocate_41da7b7c(U)override{throw Failure{};}
    void copy_4200c9a0(U,U,U)override{throw Failure{};}
    void dispose_41da7be5(U,U)override{throw Failure{};}
    void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    Frame frame_for_call(U callee,U site,U parent)override{
        frame_calls.push_back({callee,site,parent});
        if(callee==0x41574070u)return{parent-0x9Cu,0};
        if(callee==0x107E7560u){const U argument_base=parent-0x14u;const U bp=(argument_base-8u)&~15u;return{bp-0x50u,bp};}
        if(callee==0x107E7780u){const U argument_base=parent-0x1Cu;const U bp=(argument_base-8u)&~15u;return{bp-0xD0u,bp};}
        if(callee==0x107E73A0u){const U bp=parent-0x10u;return{bp,bp};}
        throw fc::UnsupportedCandidateEntryStatePath("unknown actual frame site");
    }
    U thread_epoch(U tls)override{check(tls==7,"actual TLS input index");++epochs;const U saved=epoch;if(on_epoch)on_epoch();return saved;}
    U peb_object()override{++peb_reads;return peb;}
    U actor_index_virtual28(U)override{throw Failure{};}
    U integer_virtual34(U)override{throw Failure{};}
    U float_virtual30_return_bits(U)override{throw Failure{};}
    U context_41343b20(U)override{throw Failure{};}
    U history_index_413341e0(U,U)override{throw Failure{};}
    U history_4135f0e0(U,U)override{throw Failure{};}
    U fallback_414f2d80_eax()override{throw Failure{};}
    void format_41bc0660(U a,U b,U c,U d)override{
        format_calls.push_back({a,b,c,d});events.emplace_back("format");if(on_format)on_format();
    }
    void fill_4200cf20(U,std::uint8_t,U)override{throw Failure{};}
    U instruction_operand_word(U cell)override{
        events.emplace_back("operand");if(on_operand)on_operand(cell);
        const auto found=operands.find(cell);if(found==operands.end())throw fc::UnsupportedCandidateEntryStatePath("missing actual wrapper operand");return found->second;
    }
    U actor_index_virtual28_from_target(U receiver,U vtable,U target)override{
        ++index_calls;virtuals.push_back({receiver,vtable,target});events.emplace_back("index");const U saved=index;if(on_index)on_index();return saved;
    }
    U convar_integer_virtual34_from_target(U receiver,U vtable,U target)override{
        ++convar_calls;virtuals.push_back({receiver,vtable,target});events.emplace_back("convar");return convar_result;
    }
    std::uint8_t engine_virtual174_al_from_target(U receiver,U vtable,U target)override{
        ++engine_calls;virtuals.push_back({receiver,vtable,target});events.emplace_back("engine");const auto saved=engine_result;if(on_engine)on_engine();return saved;
    }
    U sin_420338d0_binary32(double angle)override{trig_calls.emplace_back('s',angle);if(on_trig)on_trig();return bits(static_cast<float>(std::sin(angle)));}
    U cos_42030390_binary32(double angle)override{trig_calls.emplace_back('c',angle);if(on_trig)on_trig();return bits(static_cast<float>(std::cos(angle)));}
    Frame state_frame()const{return{0x9001000u,0x90010C0u};}
    Frame process_frame()const{return{0x9001000u,0x9001150u};}
    U construct(U raw_option=1,U time=0x3F800000u){return fc::construct_candidate_entry_state_ordinary(out,actor,time,raw_option,state_frame(),*this,*this,*this);}
    void process_inputs(U count=3){
        put(0x424F4AE8u,0x180);put(actor+0x180,metadata_outer);put(metadata_outer,model);put(metadata_outer+0x30,masks);
        put(model+0x9C,count);putb(0x424B34C8u,1);put(0x424B34CCu,0);put(0x424B34D4u,0);put(0x424B34D8u,1);
        const auto bytes=bind_bytes(state,0x30);std::fill(bytes.begin(),bytes.end(),std::uint8_t{0});put(state+4,bits(1));
        for(U i=0;i<256;++i){matrix(i,0,0,float(10+i*10));put(masks+i*4u,0x7FF00u);}
    }
    U process(){return fc::process_candidate_entry_matrices_return_bits_ordinary(actor,matrices,0x7FF00u,state,process_frame(),*this,*this,*this);}
};

} // namespace
