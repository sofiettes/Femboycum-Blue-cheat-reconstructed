#include "fc/candidate_storage.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {
using U=std::uint32_t;
unsigned checks{};
void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
struct Failure final:std::runtime_error{Failure():std::runtime_error("authored dependency failure"){} };
struct Event{char kind;U a{},b{},c{};};
struct Region{std::vector<std::uint8_t> data;bool live=true;};
struct Memory final:fc::CandidateStorageEffects{
    static constexpr U descriptor=0x1000,request=0x2000,source=0x100000,destination=0x200000;
    std::map<U,Region> regions;
    std::vector<Event> events;
    std::function<void(Memory&,const Event&)> actual_hook;
    U next_allocation=0x800000,fail_binding{};
    bool fail_allocate{},wrong_count{};
    std::span<std::uint8_t> locate(U token,U count,bool require_live=true){
        for(auto& [base,region]:regions){const auto delta=token-base;
            if(delta<=region.data.size()&&count<=region.data.size()-delta){
                if(require_live&&!region.live)throw Failure{};
                return {region.data.data()+delta,count};
            }
        }throw Failure{};
    }
    void add(U token,U count,std::uint8_t seed=0){regions.emplace(token,Region{std::vector<std::uint8_t>(count,seed),true});}
    U get(U token){const auto b=locate(token,4,false);U v=0;for(unsigned i=0;i<4;++i)v|=static_cast<U>(b[i])<<(8*i);return v;}
    void put(U token,U value){auto b=locate(token,4,false);for(unsigned i=0;i<4;++i)b[i]=static_cast<std::uint8_t>(value>>(8*i));}
    std::vector<std::uint8_t> snapshot(U token,U count){const auto v=locate(token,count,false);return {v.begin(),v.end()};}
    std::span<std::uint8_t> bind_bytes(U token,U count)override{
        events.push_back({'b',token,count});if(token==fail_binding)throw Failure{};
        auto result=locate(token,count);if(wrong_count&&count!=0)return result.first(count-1);return result;
    }
    void event(Event e){events.push_back(e);if(actual_hook)actual_hook(*this,e);}
    U allocate_41da7b7c(U count)override{
        if(fail_allocate){event({'a',count});throw Failure{};}
        const auto token=next_allocation;next_allocation+=0x100000;add(token,count,0xA5);event({'a',count,token});return token;
    }
    void copy_4200c9a0(U dst,U src,U count)override{
        if(count){const auto source_bytes=locate(src,count);const std::vector<std::uint8_t> old(source_bytes.begin(),source_bytes.end());auto target=locate(dst,count);std::copy(old.begin(),old.end(),target.begin());}
        event({'c',dst,src,count});
    }
    void dispose(U token){
        const auto found=regions.find(token);if(found==regions.end()||!found->second.live)throw Failure{};found->second.live=false;
    }
    void dispose_41da7be5(U token,U count)override{dispose(token);event({'f',token,count});}
    void dispose_aligned_41da7bf3(U token,U count,U alignment)override{dispose(token);event({'d',token,count,alignment});}
    std::vector<Event> calls(char kind)const{std::vector<Event> out;for(const auto e:events)if(e.kind==kind)out.push_back(e);return out;}
    void descriptor_at(U begin,U end,U cap,U requested){add(descriptor,12);add(request,4);put(descriptor,begin);put(descriptor+4,end);put(descriptor+8,cap);put(request,requested);}
    static constexpr std::array<U,9> offsets{0xF8,0x104,0x110,0x11C,0x128,0x13C,0x148,0x154,0x160};
    void record(U token,std::uint8_t seed){
        add(token,0x170);auto b=locate(token,0x170);for(U i=0;i<0x170;++i)b[i]=static_cast<std::uint8_t>(seed+i*7u);
        for(U off:offsets){put(token+off,0);put(token+off+4,0);put(token+off+8,0);}
    }
    std::array<U,9> vectors(U record_token,U data_base,U size=32){
        std::array<U,9> tokens{};for(U i=0;i<9;++i){const auto token=data_base+i*0x10000u;add(token,size,static_cast<std::uint8_t>(i+1));
            put(record_token+offsets[i],token);put(record_token+offsets[i]+4,token+size/2);put(record_token+offsets[i]+8,token+size);tokens[i]=token;}return tokens;
    }
};
template<class Error,class Fn>bool throws(Fn&& fn){try{fn();}catch(const Error&){return true;}return false;}
void copy_range(std::vector<std::uint8_t>& dst,const std::vector<std::uint8_t>& src,U first,U count){std::copy_n(src.begin()+first,count,dst.begin()+first);}

void destruction_order_nulls_and_failures(){
    Memory m;m.record(Memory::source,0x17);const auto tokens=m.vectors(Memory::source,0x300000,0x1000);
    fc::destroy_candidate_storage_ordinary(Memory::source,m);
    const std::array<U,9> order{8,7,6,5,4,3,2,1,0};const auto calls=m.calls('d');
    check(calls.size()==9,"candidate destruction skipped an owned vector");
    for(U i=0;i<9;++i){check(calls[i].a==tokens[order[i]]&&calls[i].b==0x1000&&calls[i].c==32,"nested/main release order or alignment differs");
        for(U j=0;j<3;++j)check(m.get(Memory::source+Memory::offsets[i]+j*4)==0,"released descriptor was not cleared");}
    Memory empty;empty.record(Memory::source,0x31);for(U off:Memory::offsets){empty.put(Memory::source+off+4,0x12345678);empty.put(Memory::source+off+8,0x89ABCDEF);}
    const auto before=empty.snapshot(Memory::source,0x170);fc::destroy_candidate_storage_ordinary(Memory::source,empty);
    check(empty.snapshot(Memory::source,0x170)==before&&empty.calls('d').empty(),"null begin cleared stale end/capacity or released data");
    for(unsigned fail=0;fail<9;++fail){Memory x;x.record(Memory::source,0);const auto owned=x.vectors(Memory::source,0x300000);unsigned called=0;
        x.actual_hook=[&](Memory&,const Event& e){if(e.kind=='d'&&called++==fail)throw Failure{};};
        check(throws<Failure>([&]{fc::destroy_candidate_storage_ordinary(Memory::source,x);}),"release exception was swallowed");
        for(unsigned i=0;i<9;++i){const auto slot=order[i];check(x.get(Memory::source+Memory::offsets[slot])==(i<fail?0:owned[slot]),"destruction throw rolled back or cleared the failing/later descriptor");}
        check(x.calls('d').size()==fail+1,"destruction continued after failure");
    }
}

void separate_assignment_and_padding(){
    for(std::uint8_t source_active:{std::uint8_t{0},std::uint8_t{1},std::uint8_t{2}})
    for(std::uint8_t target_active:{std::uint8_t{0},std::uint8_t{1},std::uint8_t{0x80}}){
        Memory m;m.record(Memory::source,0x10);m.record(Memory::destination,0x53);
        m.locate(Memory::source+0xC0,1)[0]=source_active;m.locate(Memory::destination+0xC0,1)[0]=target_active;
        const auto moved=m.vectors(Memory::source,0x300000),old=m.vectors(Memory::destination,0x500000);
        const auto src=m.snapshot(Memory::source,0x170),dst=m.snapshot(Memory::destination,0x170);auto expected=dst;
        copy_range(expected,src,0,0x6C);copy_range(expected,src,0xC8,0x30);
        if(source_active){copy_range(expected,src,0x70,0x50);expected[0xC0]=target_active?target_active:1;}else expected[0xC0]=0;
        for(U off:Memory::offsets)copy_range(expected,src,off,12);copy_range(expected,src,0x134,4);expected[0x138]=src[0x138];
        check(fc::move_candidate_storage_ordinary(Memory::destination,Memory::source,m)==Memory::destination,"assignment EAX destination differs");
        check(m.snapshot(Memory::destination,0x170)==expected,"assignment copied padding/inactive point incorrectly or lost raw payload");
        for(U off:Memory::offsets)for(U j=0;j<3;++j)check(m.get(Memory::source+off+j*4)==0,"assignment retained transferred source descriptor");
        const auto released=m.calls('d');check(released.size()==9,"assignment did not release all destination ownership");
        for(U i=0;i<9;++i)check(released[i].a==old[i]&&m.regions.at(moved[i]).live,"assignment release order or source lifetime differs");
    }
    Memory self;self.record(Memory::source,0x7F);self.vectors(Memory::source,0x300000);const auto original=self.snapshot(Memory::source,0x170);
    check(fc::move_candidate_storage_ordinary(Memory::source,Memory::source,self)==Memory::source&&self.snapshot(Memory::source,0x170)==original&&self.calls('d').empty(),"candidate self assignment released ownership or changed bytes");
    Memory nested;check(fc::move_candidate_nested_storage_ordinary(0xBAD,0xBAD,nested)==0xBAD&&nested.events.empty(),"nested self move demanded storage");
}

void construction_and_exact_overlap(){
    Memory m;m.record(Memory::source,0x11);m.record(Memory::destination,0xA5);m.vectors(Memory::source,0x300000);
    const auto original=m.snapshot(Memory::source,0x170);auto expected=m.snapshot(Memory::destination,0x170);
    copy_range(expected,original,0,0xF8);for(U off:Memory::offsets)copy_range(expected,original,off,12);
    copy_range(expected,original,0x134,4);expected[0x138]=original[0x138];
    check(fc::construct_candidate_storage_move_ordinary(Memory::destination,Memory::source,m)==Memory::destination&&m.snapshot(Memory::destination,0x170)==expected,"move construction touched padding or lost owned descriptors");
    const auto copies=m.calls('c');check(copies.size()==1&&copies[0].a==Memory::destination&&copies[0].b==Memory::source&&copies[0].c==0xF8,"move construction replaced actual prefix copy contract");
    for(U off:Memory::offsets)for(U j=0;j<3;++j)check(m.get(Memory::source+off+j*4)==0,"move construction did not clear source ownership");
    Memory self;self.record(Memory::source,0x77);self.vectors(Memory::source,0x300000);const auto before=self.snapshot(Memory::source,0x170);
    fc::construct_candidate_storage_move_ordinary(Memory::source,Memory::source,self);
    check(self.snapshot(Memory::source,0x170)==before&&self.calls('c').size()==1&&self.calls('d').empty(),"self construction did not restore captured descriptor values");
    for(bool forward:{false,true}){
        Memory x;x.add(Memory::source,0x3C);std::array<U,5> data{};for(U i=0;i<5;++i){data[i]=0x300000+i*0x10000;x.add(data[i],16);x.put(Memory::source+i*12,data[i]);x.put(Memory::source+i*12+4,data[i]+4);x.put(Memory::source+i*12+8,data[i]+16);}
        const auto dst=Memory::source+(forward?12:0),src=Memory::source+(forward?0:12);
        fc::move_candidate_nested_storage_ordinary(dst,src,x);
        if(forward){for(U i=0;i<4;++i)check(x.get(Memory::source+i*12)==0,"overlapping forward ownership move did not clear propagated source");check(x.get(Memory::source+48)==data[0]&&x.calls('d').size()==4,"overlap was simplified to memmove instead of sequential propagation");}
        else{for(U i=0;i<4;++i)check(x.get(Memory::source+i*12)==data[i+1],"reverse overlapping ownership move changed a later source");check(x.get(Memory::source+48)==0&&x.calls('d').size()==1,"reverse overlap released a transferred descriptor");}
    }
    Memory preloads;preloads.add(Memory::source,0x190);for(U i=0;i<16;++i)preloads.locate(Memory::source+0x24+i,1)[0]=static_cast<std::uint8_t>(0x60+i);
    fc::move_candidate_storage_ordinary(Memory::source+16,Memory::source,preloads);
    for(U i=0;i<16;++i)check(preloads.locate(Memory::source+0x34+i,1)[0]==0x60+i&&preloads.locate(Memory::source+0x24+i,1)[0]==0,"front two-chunk preload was reduced to ordered scalar copy");
    Memory first;first.add(Memory::source,0x190);first.locate(Memory::source+0xC0,1)[0]=1;
    for(U i=0;i<16;++i)first.locate(Memory::source+0x80+i,1)[0]=static_cast<std::uint8_t>(0x80+i);
    fc::move_candidate_storage_ordinary(Memory::source+16,Memory::source,first);
    for(U i=0;i<16;++i)check(first.locate(Memory::source+0x90+i,1)[0]==0x80+i,"first-result70/80 preloads were not captured before overlapping stores");
    Memory replace;replace.add(Memory::source,0x190);replace.locate(Memory::source+0xC0,1)[0]=1;replace.locate(Memory::source+0xC4,1)[0]=2;
    for(U i=0;i<16;++i)replace.locate(Memory::source+0x98+i,1)[0]=static_cast<std::uint8_t>(0xA0+i);
    fc::move_candidate_storage_ordinary(Memory::source+4,Memory::source,replace);
    for(U i=0;i<16;++i)check(replace.locate(Memory::source+0x9C+i,1)[0]==0xA0+i,"replacement88/98 preloads were reordered across aliasing stores");
}

void basic_reserves_and_alignment(){
    for(bool candidates:{false,true})for(U requested:candidates?std::array<U,4>{0,1,11,12}:std::array<U,4>{0,1,1023,1024}){
        Memory m;m.descriptor_at(0,0,0,requested);const auto stride=candidates?0x170u:4u;
        const auto result=candidates?fc::reserve_candidate_storage_ordinary(Memory::descriptor,Memory::request,m):fc::reserve_candidate_pointer_storage_ordinary(Memory::descriptor,Memory::request,m);
        const auto begin=m.get(Memory::descriptor);check(m.get(Memory::descriptor+4)==begin&&result==begin+requested*stride&&m.get(Memory::descriptor+8)==result,"empty reserve publication/capacity differs");
        const auto calls=m.calls('a');if(requested==0)check(calls.empty()&&begin==0,"zero reserve invented allocation");
        else{const bool aligned=requested>=(candidates?12u:1024u);check(calls.size()==1&&calls[0].a==requested*stride+(aligned?0x23u:0u),"reserve allocation byte count/threshold differs");
            check(begin==(aligned?(calls[0].b+0x23u)&0xFFFFFFE0u:calls[0].b),"reserve alignment arithmetic differs");
            if(aligned)check(m.get(begin-4)==calls[0].b,"aligned allocation header was not published");}
        check(m.calls('c').size()==(candidates?0u:1u),"empty pointer reserve skipped actual zero-byte copy or candidate reserve invented copy");
    }
    Memory p;p.add(Memory::source,16);p.put(Memory::source,0x11223344);p.put(Memory::source+4,0x55667788);p.descriptor_at(Memory::source,Memory::source+8,Memory::source+16,64);
    fc::reserve_candidate_pointer_storage_ordinary(Memory::descriptor,Memory::request,p);const auto pb=p.get(Memory::descriptor);
    check(p.get(pb)==0x11223344&&p.get(pb+4)==0x55667788&&p.get(Memory::descriptor+4)==pb+8&&p.calls('f')[0].b==16,"pointer reserve data/size/free contract differs");
    Memory c;c.record(Memory::source,0x14);c.vectors(Memory::source,0x300000);const auto original=c.snapshot(Memory::source,0x170);c.descriptor_at(Memory::source,Memory::source+0x170,Memory::source+0x170,5);
    fc::reserve_candidate_storage_ordinary(Memory::descriptor,Memory::request,c);const auto cb=c.get(Memory::descriptor);auto expected=std::vector<std::uint8_t>(0x170,0xA5);
    copy_range(expected,original,0,0xF8);for(U off:Memory::offsets)copy_range(expected,original,off,12);copy_range(expected,original,0x134,4);expected[0x138]=original[0x138];
    check(c.snapshot(cb,0x170)==expected&&c.get(Memory::descriptor+4)==cb+0x170&&c.get(Memory::descriptor+8)==cb+5*0x170&&c.calls('d').empty(),"candidate reserve failed real move/destructor/padding integration");
    check(c.calls('f').size()==1&&c.calls('f')[0].a==Memory::source&&c.calls('f')[0].b==0x170,"candidate reserve freed transferred pointees or wrong oldblock");
    for(bool candidates:{false,true}){
        Memory x;const U raw=0x100000,aligned=raw+0x20;x.add(raw,0x1020);x.put(aligned-4,raw);x.descriptor_at(aligned,aligned,aligned+0x1000,1);
        if(candidates)fc::reserve_candidate_storage_ordinary(Memory::descriptor,Memory::request,x);else fc::reserve_candidate_pointer_storage_ordinary(Memory::descriptor,Memory::request,x);
        const auto free=x.calls('f');check(free.size()==1&&free[0].a==raw&&free[0].b==0x1023,"large old allocation header/base/size adjustment differs");
    }
}

void live_reserve_reads_and_terminal_prefixes(){
    Memory p;p.add(0x30000,8);p.add(0x40000,4);p.add(0x50000,8);p.put(0x40000,0xDEADBEEF);p.descriptor_at(0x30000,0x30008,0x30008,8);
    p.actual_hook=[](Memory& x,const Event& e){if(e.kind=='a'){x.put(Memory::descriptor,0x40000);x.put(Memory::descriptor+4,0x40004);x.put(Memory::descriptor+8,0x40004);}if(e.kind=='c'){x.put(Memory::request,6);x.put(Memory::descriptor,0x50000);x.put(Memory::descriptor+4,0x50004);x.put(Memory::descriptor+8,0x50008);}if(e.kind=='f')x.put(Memory::request,2);};
    fc::reserve_candidate_pointer_storage_ordinary(Memory::descriptor,Memory::request,p);const auto pb=p.get(Memory::descriptor);
    check(p.get(pb)==0xDEADBEEF&&p.get(Memory::descriptor+4)==pb+8&&p.get(Memory::descriptor+8)==pb+24&&p.calls('f')[0].a==0x50000,
          "pointer reserve cached post-call copy/free/request inputs or lost preallocation size snapshot");
    Memory c;c.record(0x30000,1);c.add(0x30000+0x170,0x170);c.record(0x40000,2);c.record(0x50000,3);c.descriptor_at(0x30000,0x302E0,0x302E0,8);
    c.actual_hook=[](Memory& x,const Event& e){if(e.kind=='a'){x.put(Memory::descriptor,0x40000);x.put(Memory::descriptor+4,0x40170);x.put(Memory::descriptor+8,0x40170);}if(e.kind=='c'){x.put(Memory::request,6);x.put(Memory::descriptor,0x50000);x.put(Memory::descriptor+4,0x50170);x.put(Memory::descriptor+8,0x50170);}if(e.kind=='f')x.put(Memory::request,2);};
    fc::reserve_candidate_storage_ordinary(Memory::descriptor,Memory::request,c);const auto cb=c.get(Memory::descriptor);
    check(c.get(Memory::descriptor+4)==cb+0x2E0&&c.get(Memory::descriptor+8)==cb+6*0x170&&c.calls('f')[0].a==0x50000,
          "candidate reserve failed fresh transfer/free/request joins or original-size publication");
    for(const auto value:{0xB21643u,0xFFFFFFFFu}){Memory x;x.add(Memory::request,4);x.put(Memory::request,value);check(throws<fc::UnsupportedCandidateStoragePath>([&]{fc::reserve_candidate_storage_ordinary(Memory::descriptor,Memory::request,x);})&&x.calls('a').empty(),"candidate length guard consumed descriptor or allocated");}
    for(const auto value:{0x40000000u,0xFFFFFFFFu}){Memory x;x.add(Memory::request,4);x.put(Memory::request,value);check(throws<fc::UnsupportedCandidateStoragePath>([&]{fc::reserve_candidate_pointer_storage_ordinary(Memory::descriptor,Memory::request,x);})&&x.calls('a').empty(),"pointer primary length guard consumed descriptor or allocated");}
    Memory lazy;lazy.add(Memory::request,4);lazy.put(Memory::request,0x3FFFFFF8u);
    check(throws<Failure>([&]{fc::reserve_candidate_pointer_storage_ordinary(Memory::descriptor,Memory::request,lazy);}),"pointer secondary length guard moved before descriptor acquisitions");
    for(bool candidates:{false,true}){
        Memory x;x.descriptor_at(0,0,0,candidates?0xB21642u:0x3FFFFFF7u);x.fail_allocate=true;
        check(throws<Failure>([&]{if(candidates)fc::reserve_candidate_storage_ordinary(Memory::descriptor,Memory::request,x);else fc::reserve_candidate_pointer_storage_ordinary(Memory::descriptor,Memory::request,x);})&&x.calls('a')[0].a==(candidates?0xFFFFFF03u:0xFFFFFFFFu),"largest valid allocation count was rejected or widened");
        Memory bad;const U raw=0x30000,aligned=raw+0x24;bad.add(raw,0x1024);bad.put(aligned-4,raw);bad.descriptor_at(aligned,aligned,aligned+0x1000,1);const auto before=bad.snapshot(Memory::descriptor,12);
        check(throws<fc::UnsupportedCandidateStoragePath>([&]{if(candidates)fc::reserve_candidate_storage_ordinary(Memory::descriptor,Memory::request,bad);else fc::reserve_candidate_pointer_storage_ordinary(Memory::descriptor,Memory::request,bad);})&&bad.calls('a').size()==1&&bad.calls('f').empty()&&bad.snapshot(Memory::descriptor,12)==before,"invalid allocator slack lost prior allocation, freed bad block or published descriptor");
    }
    Memory wrong;wrong.record(Memory::source,0);wrong.wrong_count=true;
    check(throws<fc::UnsupportedCandidateStoragePath>([&]{fc::destroy_candidate_storage_ordinary(Memory::source,wrong);}),"incorrect binding extent was accepted");
}

void actual_failure_prefixes_and_request_alias(){
    for(unsigned fail=0;fail<9;++fail){
        Memory x;x.record(Memory::source,0x10);x.record(Memory::destination,0x60);
        const auto incoming=x.vectors(Memory::source,0x300000),old=x.vectors(Memory::destination,0x500000);
        unsigned called=0;x.actual_hook=[&](Memory&,const Event& e){if(e.kind=='d'&&called++==fail)throw Failure{};};
        check(throws<Failure>([&]{fc::move_candidate_storage_ordinary(Memory::destination,Memory::source,x);})&&x.get(Memory::destination)==x.get(Memory::source),"assignment throw lost its already copied prefix");
        for(unsigned i=0;i<9;++i){
            check(x.get(Memory::source+Memory::offsets[i])==(i<fail?0:incoming[i]),"assignment failure changed later source ownership");
            check(x.get(Memory::destination+Memory::offsets[i])==(i<fail?incoming[i]:old[i]),"assignment failure cleared failing destination or rolled back earlier transfer");
        }
        check(x.calls('d').size()==fail+1,"assignment continued releasing after failure");
    }
    Memory copied;copied.record(Memory::source,0x17);copied.record(Memory::destination,0x73);const auto owned=copied.vectors(Memory::source,0x300000);
    const auto prefix=copied.snapshot(Memory::source,0xF8);copied.actual_hook=[](Memory&,const Event& e){if(e.kind=='c')throw Failure{};};
    check(throws<Failure>([&]{fc::construct_candidate_storage_move_ordinary(Memory::destination,Memory::source,copied);})&&copied.snapshot(Memory::destination,0xF8)==prefix,
          "move-constructor actual copy throw rolled back already written bytes");
    for(U i=0;i<9;++i)check(copied.get(Memory::source+Memory::offsets[i])==owned[i],"copy failure consumed later source ownership");
    for(bool candidates:{false,true})for(char failure:{'c','f'}){
        Memory x;const auto stride=candidates?0x170u:4u;
        if(candidates)x.record(Memory::source,0x11);else{x.add(Memory::source,4);x.put(Memory::source,0x12345678);}
        x.descriptor_at(Memory::source,Memory::source+stride,Memory::source+stride,4);
        const auto before=x.snapshot(Memory::descriptor,12);x.actual_hook=[&](Memory&,const Event& e){if(e.kind==failure)throw Failure{};};
        check(throws<Failure>([&]{if(candidates)fc::reserve_candidate_storage_ordinary(Memory::descriptor,Memory::request,x);else fc::reserve_candidate_pointer_storage_ordinary(Memory::descriptor,Memory::request,x);}),"reserve swallowed actual copy/free exception");
        check(x.snapshot(Memory::descriptor,12)==before&&x.calls('a').size()==1&&x.regions.at(x.calls('a')[0].b).live,"failed reserve published descriptor or invented new-buffer cleanup");
        check(x.calls('f').size()==static_cast<unsigned>(failure=='f'),"reserve failure reordered old-block disposal");
    }
    Memory alias;alias.record(Memory::source,0x19);alias.put(Memory::source+0x100,2);
    alias.descriptor_at(Memory::source,Memory::source+0x170,Memory::source+0x170,0);
    const auto cap=fc::reserve_candidate_storage_ordinary(Memory::descriptor,Memory::source+0x100,alias);
    const auto begin=alias.get(Memory::descriptor);
    check(cap==begin&&alias.get(Memory::descriptor+4)==begin+0x170&&alias.get(begin+0x100)==2,
          "request pointer aliased to transferred source capacity was not reread after real move construction");
    for(bool candidates:{false,true})for(U stop:{4u,8u}){
        Memory x;const U stride=candidates?0x170u:4u;
        if(candidates)x.record(Memory::source,0);else x.add(Memory::source,4);
        x.descriptor_at(Memory::source,Memory::source+stride,Memory::source+stride,4);
        x.actual_hook=[&](Memory& state,const Event& e){if(e.kind=='f')state.fail_binding=Memory::descriptor+stop;};
        check(throws<Failure>([&]{if(candidates)fc::reserve_candidate_storage_ordinary(Memory::descriptor,Memory::request,x);else fc::reserve_candidate_pointer_storage_ordinary(Memory::descriptor,Memory::request,x);}),"publication binding failure was swallowed");
        const auto allocated=x.calls('a')[0].b;
        check(x.get(Memory::descriptor)==allocated&&x.get(Memory::descriptor+4)==(stop==4?Memory::source+stride:allocated+stride)&&
              x.get(Memory::descriptor+8)==Memory::source+stride&&x.regions.at(allocated).live,
              "failed publication did not preserve exact begin/end/capacity prefix or invented cleanup");
    }
}
} // namespace

int main(){try{
    destruction_order_nulls_and_failures();separate_assignment_and_padding();construction_and_exact_overlap();
    basic_reserves_and_alignment();live_reserve_reads_and_terminal_prefixes();actual_failure_prefixes_and_request_alias();
    std::cout<<"candidate storage authored checks: "<<checks<<'\n';return 0;
}catch(const std::exception& failure){std::cerr<<"candidate storage failed after "<<checks<<" checks: "<<failure.what()<<'\n';return 1;}}
