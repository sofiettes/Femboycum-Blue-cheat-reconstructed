#include "fc/target_selection_helpers.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using U = std::uint32_t;
using I = std::int64_t;
unsigned checks;
void check(bool value,const char* reason){++checks;if(!value)throw std::runtime_error(reason);}
struct Missing final : std::runtime_error { Missing():std::runtime_error("missing fixture input"){} };
I signed_value(U value){return value<=0x7FFFFFFFu?static_cast<I>(value):static_cast<I>(value)-0x100000000LL;}
U wrap(I value){return static_cast<U>(value);}
std::string event(char kind,U address){return std::string(1,kind)+std::to_string(address);}

struct Inputs final : fc::TargetSelectionHelperInputs {
    static constexpr U receiver=0x100000,entry=0x200000,begin=0x300000;
    std::map<U,std::uint8_t> bytes;
    std::vector<std::string> events;
    U fail_address{};
    void put(U address,U value){for(unsigned i=0;i<4;++i)bytes[address+i]=static_cast<std::uint8_t>(value>>(8*i));}
    U get(U address){U value=0;for(unsigned i=0;i<4;++i){const auto found=bytes.find(address+i);if(found==bytes.end())throw Missing{};value|=static_cast<U>(found->second)<<(8*i);}return value;}
    U acquire(char kind,U address){events.push_back(event(kind,address));if(address==fail_address)throw Missing{};return get(address);}
    U global_word(U address)override{return acquire('g',address);}
    U read_word(U object,U offset)override{return acquire('w',object+offset);}
    std::uint8_t read_byte(U object,U offset)override{
        const auto address=object+offset;events.push_back(event('b',address));
        if(address==fail_address)throw Missing{};const auto found=bytes.find(address);if(found==bytes.end())throw Missing{};return found->second;
    }
    void vector(U first,U count){put(receiver+0x1154,first);put(receiver+0x1158,first+count*0xF1A0u);}
    void record(U address,U stamp,U index,std::uint8_t flag,U threshold,U scalar){
        put(address+0x1C,stamp);put(address+0x18,index);bytes[address+0xCC]=flag;
        put(address+0xA8,threshold);put(address+0xB0,scalar);
    }
    void gate(U half_source,U first,U time_base,U ticks,U cap,U offset){
        put(0x4223DC24u,half_source);put(entry+0x40,first);put(0x424B1C74u,time_base);
        put(0x424F4B7Cu,ticks);put(0x4223E328u,cap);put(entry+0x84,offset);
    }
};

std::vector<std::string> qualification_prefix(){return {event('w',Inputs::receiver+0x1154),event('w',Inputs::receiver+0x1158),event('g',0x424F4B18u)};}
void append_record_reads(std::vector<std::string>& events,U address){
    for(auto [kind,offset]:std::array<std::pair<char,U>,5>{{{'w',0x1C},{'w',0x18},{'b',0xCC},{'w',0xA8},{'w',0xB0}}})events.push_back(event(kind,address+offset));
}

void empty_raw_bits_and_traversal(){
    for(U address:{0u,Inputs::begin,0xFFFF8000u}){
        Inputs in;in.vector(address,0);const auto before=in.bytes;
        check(fc::qualify_target_return_bits_ordinary(Inputs::receiver,0xFFFFFFFFu,0xDEADBEEFu,in)==0,"empty qualification did not clear fullEAX");
        check(in.events==std::vector<std::string>{event('w',Inputs::receiver+0x1154),event('w',Inputs::receiver+0x1158)},"empty qualification consumed global or record inputs");
        check(in.bytes==before,"qualification wrote input storage");
    }
    for(U first:{Inputs::begin,0xFFFF8000u})for(bool hit:{false,true}){
        Inputs in;in.vector(first,3);in.put(0x424F4B18u,100);
        in.record(first,100,9,1,91,1);
        in.record(first+0xF1A0u,100,7,0xFF,91,0x80000100u);
        if(!hit)in.record(first+2u*0xF1A0u,100,7,0,91,0x80000100u);
        const U argument=0x80000000u;
        const auto before=in.bytes;
        const auto result=fc::qualify_target_return_bits_ordinary(Inputs::receiver,hit?7u:8u,argument,in);
        check(result==(0x80000000u|static_cast<U>(hit)),"nonempty raw high24 or match result differs");
        auto expected=qualification_prefix();append_record_reads(expected,first);append_record_reads(expected,first+0xF1A0u);
        if(!hit)append_record_reads(expected,first+2u*0xF1A0u);
        check(in.events==expected,"qualification stride/end snapshot or early-hit traversal differs");
        check(in.bytes==before,"qualification modified aliased raw storage");
    }
}

void qualification_boundaries(){
    constexpr std::array<U,12> deltas{0u,1u,31u,32u,33u,0xFFFFFFFFu,0xFFFFFFE1u,0xFFFFFFE0u,0xFFFFFFDFu,0x80000000u,0x7FFFFFFFu,0x80000001u};
    constexpr std::array<U,7> thresholds{0u,90u,91u,92u,0x7FFFFFFFu,0x80000000u,0xFFFFFFFFu};
    constexpr std::array<std::pair<U,U>,6> scalars{{{0,1},{1,1},{1,0},{0x7FFFFFFFu,0x80000000u},{0x80000000u,0x7FFFFFFFu},{0xA5A50000u,0xA5A50001u}}};
    for(U delta:deltas)for(bool index_match:{false,true})for(std::uint8_t flag:{std::uint8_t{0},std::uint8_t{1},std::uint8_t{0xFF}})
    for(U threshold:thresholds)for(auto [argument,record_scalar]:scalars){
        Inputs in;in.vector(Inputs::begin,1);const U now=0x7FFFFFFFu;in.put(0x424F4B18u,now);
        in.record(Inputs::begin,now-delta,index_match?0xFFFFFFFFu:0u,flag,threshold,record_scalar);
        const auto age=signed_value(delta);const auto distance=age<0?-age:age;
        const bool match=distance<32&&index_match&&flag!=0&&signed_value(threshold)>=91&&signed_value(record_scalar)>signed_value(argument);
        const auto expected=(argument&0xFFFFFF00u)|static_cast<U>(match);
        check(fc::qualify_target_return_bits_ordinary(Inputs::receiver,0xFFFFFFFFu,argument,in)==expected,"qualification signed/recency/rawEAX boundary differs");
        auto order=qualification_prefix();append_record_reads(order,Inputs::begin);
        check(in.events==order,"qualification short-circuited required native record reads");
    }
    Inputs missing;missing.vector(Inputs::begin,1);missing.put(0x424F4B18u,0);
    missing.record(Inputs::begin,1000,99,0,0,0);missing.fail_address=Inputs::begin+0xB0;
    bool caught=false;try{fc::qualify_target_return_bits_ordinary(Inputs::receiver,7,0,missing);}catch(const Missing&){caught=true;}
    check(caught&&missing.events.back()==event('w',Inputs::begin+0xB0),"false earlier gates incorrectly bypassed missing scalar input");
}

U gate_oracle(U half_source,U first,U time_base,U ticks,U cap,U offset){
    const I half=signed_value(half_source)/2;
    const I maximum=std::max(signed_value(wrap(signed_value(first)+8)),half);
    const I limit=std::min(maximum,signed_value(wrap(signed_value(cap)+16)));
    const I deadline=signed_value(wrap(limit+signed_value(offset)));
    const I now=signed_value(wrap(signed_value(time_base)+signed_value(ticks)));
    return (wrap(maximum)&0xFFFFFF00u)|static_cast<U>(now>deadline);
}

void gate_integer_oracle_and_order(){
    constexpr std::array<U,10> values{0u,1u,0xFFFFFFFFu,0x80000000u,0x7FFFFFFFu,0x7FFFFFF8u,0x80000008u,0x12345678u,0xFFFFFFF0u,91u};
    const std::vector<std::string> order{event('g',0x4223DC24u),event('w',Inputs::entry+0x40),event('g',0x424B1C74u),event('g',0x424F4B7Cu),event('g',0x4223E328u),event('w',Inputs::entry+0x84)};
    for(std::size_t i=0;i<values.size();++i)for(std::size_t j=0;j<values.size();++j)for(std::size_t k=0;k<values.size();++k){
        const U half_source=values[i],first=values[j],cap=values[k],offset=values[(i+j+k)%values.size()];
        const U time_base=values[(i+2*j+k)%values.size()],ticks=values[(2*i+j+3*k)%values.size()];
        Inputs in;in.gate(half_source,first,time_base,ticks,cap,offset);const auto before=in.bytes;
        check(fc::target_entry_gate_return_bits_ordinary(Inputs::entry,in)==gate_oracle(half_source,first,time_base,ticks,cap,offset),"entry gate wrapping/signedhalf/minmax/rawEAX oracle differs");
        check(in.events==order,"entry gate property/global read order differs");
        check(in.bytes==before,"entry gate wrote inputs");
    }
    for(U original:{0xFFFFFFFFu,0xFFFFFFFDu,0x80000000u,0x80000001u}){
        Inputs in;in.gate(original,0x80000000u,0,0,0x7FFFFFEFu,0);
        const auto result=fc::target_entry_gate_return_bits_ordinary(Inputs::entry,in);
        check(result==gate_oracle(original,0x80000000u,0,0,0x7FFFFFEFu,0),"negative odd half did not truncate towardzero");
    }
    for(U now:{9u,10u,11u}){
        Inputs in;in.gate(0,0,now,0,100,2);
        check((fc::target_entry_gate_return_bits_ordinary(Inputs::entry,in)&0xFFu)==static_cast<U>(now>10),"entry gate equality is not strict signedgreater");
    }
    for(std::size_t failure=0;failure<order.size();++failure){
        Inputs in;in.gate(2,10,100,1,20,3);
        constexpr std::array<U,6> addresses{0x4223DC24u,Inputs::entry+0x40,0x424B1C74u,0x424F4B7Cu,0x4223E328u,Inputs::entry+0x84};
        in.fail_address=addresses[failure];const auto before=in.bytes;
        bool caught=false;try{fc::target_entry_gate_return_bits_ordinary(Inputs::entry,in);}catch(const Missing&){caught=true;}
        check(caught&&in.events==std::vector<std::string>(order.begin(),order.begin()+static_cast<std::ptrdiff_t>(failure+1)),"missing entry-gate input did not stop at native access");
        check(in.bytes==before,"missing input invented preceding stores");
    }
}
} // namespace

int main(){try{
    empty_raw_bits_and_traversal();qualification_boundaries();gate_integer_oracle_and_order();
    std::cout<<"target selection helpers: "<<checks<<" checks passed\n";return 0;
}catch(const std::exception& error){std::cerr<<"target selection helpers failed after "<<checks<<" checks: "<<error.what()<<'\n';return 1;}}
