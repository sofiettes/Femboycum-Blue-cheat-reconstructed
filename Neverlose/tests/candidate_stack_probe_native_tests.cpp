#include "fc/candidate_stack_probe_native.hpp"
#include <array>
#include <cstring>
#include <iostream>
#include <optional>
#include <vector>

namespace {
using U=std::uint32_t;using W=std::uint64_t;
using Abi=fc::CandidateNativeAbiState;using Reg=fc::CandidateNativeRegister;
using Call=fc::CandidateNativeCallBoundary;using Phase=fc::CandidateNativeCallPhase;
constexpr U site=0x4147853Eu,ret=site+5u,saved_cx=0xA1B2C3D4u;
std::size_t checks{};W identity{};
void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
template<class F>void fails(F&& f){bool caught{};try{f();}catch(const std::runtime_error&){caught=true;}check(caught,"required explicit unsupported/read/write failure");}
std::array<std::uint8_t,4> bytes(U x){return{static_cast<std::uint8_t>(x),static_cast<std::uint8_t>(x>>8),static_cast<std::uint8_t>(x>>16),static_cast<std::uint8_t>(x>>24)};}
struct Event {
    char kind;U address,count;std::vector<std::uint8_t> captured;
    bool operator==(const Event&)const=default;
};
Event read(U address){return{'R',address,4,{}};}
Event write(U address,U word){const auto b=bytes(word);return{'W',address,4,{b.begin(),b.end()}};}
struct Region {U address;std::vector<std::uint8_t> data;};
struct Backing final:fc::CandidateStorageEffects {
    std::vector<Region> regions{{0,std::vector<std::uint8_t>(0x20000u,0xA5)},
        {0x002F0000u,std::vector<std::uint8_t>(0x20000u,0xA5)},
        {0x7FFF0000u,std::vector<std::uint8_t>(0x20000u,0xA5)},
        {0xFFFF0000u,std::vector<std::uint8_t>(0x10000u,0xA5)}};
    std::vector<Event> events;std::size_t reads{},writes{};
    std::optional<std::size_t> fail_read,short_read,fail_write,partial_write;
    std::size_t partial_count{};
    std::span<std::uint8_t> view(U address,U count){
        for(auto& region:regions)if(W(address)>=region.address&&W(address)+count<=W(region.address)+region.data.size())
            return{region.data.data()+(address-region.address),count};
        throw std::runtime_error("missing authored backing");
    }
    std::span<std::uint8_t> bind_bytes(U,U)override{throw std::runtime_error("unexpected legacy read/write bind");}
    std::span<const std::uint8_t> read_bytes(U address,U count)override{
        const auto ordinal=reads++;events.push_back({'R',address,count,{}});
        if(fail_read&&ordinal==*fail_read)throw std::runtime_error("authored missing read");
        const auto result=view(address,count);
        return short_read&&ordinal==*short_read?result.first(count-1u):result;
    }
    void write_bytes(U address,std::span<const std::uint8_t> captured)override{
        const auto ordinal=writes++;events.push_back({'W',address,static_cast<U>(captured.size()),{captured.begin(),captured.end()}});
        if(fail_write&&ordinal==*fail_write)throw std::runtime_error("authored read-only write rejection");
        const auto destination=view(address,static_cast<U>(captured.size()));
        if(partial_write&&ordinal==*partial_write){std::memcpy(destination.data(),captured.data(),partial_count);throw std::runtime_error("authored partial write rejection");}
        std::memcpy(destination.data(),captured.data(),captured.size());
    }
    U allocate_41da7b7c(U)override{throw std::runtime_error("unexpected allocation");}
    void copy_4200c9a0(U,U,U)override{throw std::runtime_error("unexpected actual copy");}
    void dispose_41da7be5(U,U)override{throw std::runtime_error("unexpected disposal");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw std::runtime_error("unexpected aligned disposal");}
    void clear(){events.clear();reads=0;writes=0;}
    U word(U address){U x{};const auto b=view(address,4);std::memcpy(&x,b.data(),4);return x;}
    void put(U address,U x){const auto b=bytes(x);std::memcpy(view(address,4).data(),b.data(),4);}
};
struct Inputs final:fc::CandidateNativeAbiInputs {
    std::vector<std::pair<Phase,Reg>> gp;std::vector<Phase> heads;U stack_queries{},entry_heads{};
    bool allow_gp{},allow_head{};
    std::span<const std::uint8_t> stack_bytes_after_call(Phase,U,U)override{++stack_queries;throw std::runtime_error("unexpected opaque stack snapshot");}
    U register_after_call(Phase p,Reg r)override{gp.emplace_back(p,r);if(!allow_gp)throw std::runtime_error("unexpected opaque GP snapshot");return 0xB0000000u+static_cast<U>(r);}
    U exception_chain_head_at_entry()override{++entry_heads;throw std::runtime_error("unexpected entry FS0 acquisition");}
    U exception_chain_head_after_call(Phase p)override{heads.push_back(p);if(!allow_head)throw std::runtime_error("unexpected opaque FS0 snapshot");return 0xFACE1234u;}
};
struct Case {
    Backing backing;Inputs input;Abi abi;Call call{};U entry,amount,cx;
    Case(U s=0x00300004u,U n=0x18F0u,U c=saved_cx,
        fc::CandidateNativeStackBounds bounds={0,W(1)<<32,"complete authored actual stack words including every reached page base"})
        :abi(backing,bounds,input,++identity),entry(s),amount(n),cx(c){
        abi.define_register(Reg::Esp,s+4u);abi.define_register(Reg::Eax,n);abi.define_register(Reg::Ecx,c);
        call=abi.begin_call(site,5);backing.clear();
    }
    void run(){fc::candidate_stack_probe_with_abi_ordinary(call,abi);}
};
U target(U entry,U amount){return entry>=amount?entry-amount:0u;}
std::vector<U> expected_pages(U entry,U amount){
    const U t=target(entry,amount),q=(entry-4u)&0xFFFFF000u;
    const U count=t>=q?0u:static_cast<U>((W(q)-t+0xFFFu)/0x1000u);
    std::vector<U> pages;for(U i=1;i<=count;++i)pages.push_back(q-i*0x1000u);return pages;
}
std::vector<Event> expected_events(U entry,U amount,U cx,U original_ret=ret){
    std::vector<Event> result{write(entry-4u,cx)};
    for(U p:expected_pages(entry,amount))result.push_back(read(p));
    result.push_back(read(entry-4u));result.push_back(read(entry));
    result.push_back(write(target(entry,amount),original_ret));result.push_back(read(target(entry,amount)));return result;
}
void no_actual_queries(const Inputs& input){check(input.gp.empty()&&input.heads.empty()&&input.stack_queries==0&&input.entry_heads==0,"closed source has no opaque GP/stack/FS0 acquisitions");}
void normal(U entry,U amount){
    Case c(entry,amount);c.run();const U t=target(entry,amount);
    check(c.abi.reg(Reg::Esp).read()==t+4u,"actual relocated RET advances targetESP by4 with native wrap");
    check(c.abi.reg(Reg::Eax).read()==ret&&c.abi.reg(Reg::Ecx).read()==saved_cx,"actual old RET and restored saved ECX are native returned words");
    check(c.backing.word(t)==ret,"source stores actual original RET at target");
    check(c.backing.events==expected_events(entry,amount,saved_cx),"every actual page/save/oldRET/relocatedRET read/write retains source order and extent");
    no_actual_queries(c.input);
    for(Reg r:{Reg::Ebx,Reg::Edx,Reg::Esi,Reg::Edi,Reg::Ebp})fails([&]{(void)c.abi.reg(r).read();});
    check(c.backing.events==expected_events(entry,amount,saved_cx),"checking unbound untouched GP adds no storage effects");
    fails([&]{(void)c.abi.primitive_context(c.call);});
}
void normal_domains(){
    // The final current-call check is intentionally separate: a successful
    // source RET consumes the original issued call, including a relocated RET.
    for(auto pair:std::array<std::pair<U,U>,14>{{{0x300004,0},{0x300004,1},{0x300004,3},{0x300004,4},
        {0x300004,0x1000},{0x300004,0x1004},{0x300004,0x18F0},
        {0x1000,0x1000},{0x1000,0x1001},{0x1000,0xFFFFFFFFu},{0x10004,0x10005},
        {0x80000000u,0},{0xFFFFFFFCu,0},{0xFFFFFFFCu,1}}})normal(pair.first,pair.second);
    for(U offset=0;offset<0x1000;offset+=16){
        const U a=0x00300000u+offset,entry=a-4u;Case c(entry,0x18F0);c.run();
        check(c.abi.reg(Reg::Esp).read()==a-0x18F0u,"parent18F0 physical frame follows real probe at every16-byte page alignment");
        check(c.abi.reg(Reg::Eax).read()==ret&&c.abi.reg(Reg::Ecx).read()==saved_cx,"all parent alignments restore actual ECX and oldRET value");
        check(c.backing.events==expected_events(entry,0x18F0,saved_cx),"all parent page touches and relocatedRET effects match independent closed-form oracle");
        no_actual_queries(c.input);
        fails([&]{(void)c.abi.primitive_context(c.call);});
    }
}
void boundary_and_lazy_inputs(){
    for(U mode=0;mode<5;++mode){Case c;auto forged=c.call;
        if(mode==0)++forged.phase.invocation;else if(mode==1)++forged.phase.ordinal;
        else if(mode==2)++forged.instruction;else if(mode==3)++forged.return_eip;else ++forged.entry_esp;
        fails([&]{fc::candidate_stack_probe_with_abi_ordinary(forged,c.abi);});
        check(c.backing.events.empty()&&c.abi.reg(Reg::Esp).read()==c.entry,"forged current CALL identity fails before source effects");
    }
    Case wrong;wrong.abi.reg(Reg::Esp)=wrong.entry-4u;
    fails([&]{wrong.run();});check(wrong.backing.events.empty()&&wrong.abi.reg(Reg::Ecx).read()==saved_cx,"wrong physical entryESP fails before PUSH or ECX acquisition");
    Case nested;const auto inner=nested.abi.begin_call(0x41478580u,5);nested.backing.clear();
    fails([&]{nested.run();});check(nested.backing.events.empty()&&nested.abi.reg(Reg::Esp).read()==inner.entry_esp,"a non-current outer CALL cannot enter this helper");
    Case stale(0x300004,4);stale.run();stale.backing.clear();fails([&]{stale.run();});check(stale.backing.events.empty(),"completed issued CALL cannot be reused");
    Case poisoned;poisoned.abi.fail_opaque_call(poisoned.call);fails([&]{poisoned.run();});check(poisoned.backing.events.empty(),"poisoned invocation fails before any source prefix");
    for(bool bind_cx:{false,true}){
        Backing backing;Inputs input;Abi abi(backing,{0,W(1)<<32,"complete authored stack words"},input,++identity);
        abi.define_register(Reg::Esp,0x300008);if(bind_cx)abi.define_register(Reg::Ecx,saved_cx);else abi.define_register(Reg::Eax,0x18F0);
        const auto call=abi.begin_call(site,5);backing.clear();
        fails([&]{fc::candidate_stack_probe_with_abi_ordinary(call,abi);});
        check(backing.events==(bind_cx?std::vector<Event>{write(0x300000,saved_cx)}:std::vector<Event>{}),"missing GP fails at its real PUSH or later SUB consumption");
        check(abi.reg(Reg::Esp).read()==(bind_cx?0x300000u:0x300004u),"required GP failure retains completed PUSH physicalESP only");
        if(bind_cx)check(abi.reg(Reg::Ecx).read()==0x300004u,"missing allocation fails after actual LEAECX,S");
        no_actual_queries(input);
    }
    Backing backing;Inputs input;Abi abi(backing,{0,W(1)<<32,"whole actual stack"},input,++identity);
    abi.define_register(Reg::Esp,0x300008);const auto old=abi.begin_call(0x41478580,5);abi.complete_opaque_call(old);
    abi.define_register(Reg::Esp,0x300008);abi.define_register(Reg::Eax,4);abi.define_register(Reg::Ecx,saved_cx);
    const auto call=abi.begin_call(site,5);backing.clear();fc::candidate_stack_probe_with_abi_ordinary(call,abi);
    no_actual_queries(input);input.allow_gp=true;input.allow_head=true;
    for(Reg r:{Reg::Ebx,Reg::Edx,Reg::Esi,Reg::Edi,Reg::Ebp})check(abi.reg(r).read()==0xB0000000u+static_cast<U>(r),"untouched deferred GP remains tied to its actual original phase");
    check(input.gp.size()==5,"only intentionally consumed untouched GP acquires input after the helper");
    for(const auto& query:input.gp)check(query.first==old.phase,"closed helper does not invent a new opaque GP phase");
    check(abi.exception_chain_head()==0xFACE1234u&&input.heads==std::vector<Phase>{old.phase},"untouched FS0 retains original deferred phase until real later consumption");
}
void precise_read_failures(){
    Case zero_page(0x10004,0x10005);zero_page.backing.fail_read=15u;
    fails([&]{zero_page.run();});
    check(zero_page.backing.events.back()==read(0)&&zero_page.abi.reg(Reg::Eax).read()==0&&zero_page.abi.reg(Reg::Ecx).read()==0,
        "underflow saturation still consumes actual page0 TEST read when EAX is zero and its logical result would be zero");
    check(zero_page.abi.reg(Reg::Esp).read()==0x10000&&zero_page.backing.word(0x10000)==saved_cx,
        "missing page0 retains all prior page reads and actual savedECX before POP or relocatedRET");
    for(bool short_value:{false,true})for(std::size_t ordinal:{0u,1u}){
        const U a=0x3008F0u,entry=a-4u;Case c(entry,0x18F0);const auto pages=expected_pages(entry,0x18F0);
        if(short_value)c.backing.short_read=ordinal;else c.backing.fail_read=ordinal;
        fails([&]{c.run();});
        check(c.abi.reg(Reg::Esp).read()==entry-4u&&c.abi.reg(Reg::Eax).read()==pages[ordinal]&&c.abi.reg(Reg::Ecx).read()==target(entry,0x18F0),"page failure retains saved physicalESP, current pageEAX and saturated targetECX");
        std::vector<Event> expected{write(entry-4u,saved_cx)};for(std::size_t i=0;i<=ordinal;++i)expected.push_back(read(pages[i]));
        check(c.backing.events==expected&&c.backing.word(entry)==ret&&c.backing.word(entry-4u)==saved_cx,"missing/short page retains exact PUSH and prior reads before POP/relocation");no_actual_queries(c.input);
    }
    for(bool short_value:{false,true})for(std::size_t ordinal:{0u,1u,2u}){
        Case c(0x300004,4);if(short_value)c.backing.short_read=ordinal;else c.backing.fail_read=ordinal;
        fails([&]{c.run();});const U t=c.entry-4u;
        check(c.abi.reg(Reg::Esp).read()==t,"POP/oldRET/finalRET failure leaves exact pre-completion physicalESP");
        check(c.abi.reg(Reg::Ecx).read()==(ordinal==0?t:saved_cx),"POP failure does not manufacture restored ECX");
        check(c.abi.reg(Reg::Eax).read()==(ordinal==0?t:ordinal==1?c.entry:ret),"oldRET load and finalRET failure retain exact EAX prefix");
        std::vector<Event> expected{write(t,saved_cx),read(t)};
        if(ordinal>=1)expected.push_back(read(c.entry));
        if(ordinal>=2){expected.push_back(write(t,ret));expected.push_back(read(t));}
        check(c.backing.events==expected,"read failure source order includes relocation only when actually reached");
        check(c.backing.word(t)==(ordinal<2?saved_cx:ret),"read failure retains exactly the reached relocatedRET store");no_actual_queries(c.input);
    }
    const U a=0x3008F0u,entry=a-4u,t=target(entry,0x18F0);
    Case envelope(entry,0x18F0,saved_cx,{t,0x310000,"deliberately insufficient envelope begins at relocated RET"});
    fails([&]{envelope.run();});
    check(envelope.backing.events==std::vector<Event>{write(entry-4u,saved_cx),read(0x2FF000)},"below-frame page access fails coverage before acquiring unchecked backing");
    check(envelope.abi.reg(Reg::Eax).read()==0x2FE000&&envelope.abi.reg(Reg::Esp).read()==entry-4u,"failed below-frame page keeps current source page and savedESP");
}
void write_failures_and_return_aliases(){
    for(std::size_t ordinal:{0u,1u}){Case c(0x300004,4);c.backing.fail_write=ordinal;fails([&]{c.run();});const U t=c.entry-4u;
        check(c.abi.reg(Reg::Esp).read()==(ordinal==0?c.entry:t),"read-only PUSH or relocatedRET retains precise physicalESP");
        check(c.abi.reg(Reg::Eax).read()==(ordinal==0?4u:ret)&&c.abi.reg(Reg::Ecx).read()==saved_cx,"read-only failure retains exact input/restored GP stage");
        check(c.backing.events==(ordinal==0?std::vector<Event>{write(t,saved_cx)}:std::vector<Event>{write(t,saved_cx),read(t),read(c.entry),write(t,ret)}),"write-only failure has no destination pre-read or unreached RET access");
        check(c.backing.word(t)==(ordinal==0?0xA5A5A5A5u:saved_cx),"read-only destination retains previous bytes");
    }
    for(std::size_t ordinal:{0u,1u})for(std::size_t prefix:{1u,2u,3u}){
        Case c(0x300004,4);c.backing.partial_write=ordinal;c.backing.partial_count=prefix;fails([&]{c.run();});const U t=c.entry-4u;
        auto expected=bytes(ordinal==0?0xA5A5A5A5u:saved_cx);const auto captured=bytes(ordinal==0?saved_cx:ret);
        for(std::size_t i=0;i<prefix;++i)expected[i]=captured[i];
        check(std::memcmp(c.backing.view(t,4).data(),expected.data(),4)==0,"directional partial failure retains only completed source write bytes");
        check(c.abi.reg(Reg::Esp).read()==(ordinal==0?c.entry:t)&&c.abi.reg(Reg::Eax).read()==(ordinal==0?4u:ret),"partial write failure retains GP transition prefix without invented RET/cleanup");
        check(c.backing.reads==(ordinal==0?0u:2u),"partial write-only failure performs no destination read and no later RET");
    }
    // Explicit pre-entry fault injection. No pure page read or native source
    // alias is claimed to corrupt the original RET before this helper loads it.
    Case injected(0x300004,4);injected.backing.put(injected.entry,0xBAD0CA11u);
    fails([&]{injected.run();});const U t=injected.entry-4u;
    check(injected.backing.events==expected_events(injected.entry,4,saved_cx,0xBAD0CA11u),"fault-injected original RET is actually read/copied before closedRET rejects it");
    check(injected.backing.word(t)==0xBAD0CA11u&&injected.abi.reg(Reg::Eax).read()==0xBAD0CA11u&&injected.abi.reg(Reg::Esp).read()==t,"bad RET failure retains relocation and no advance past rejected RET");
}
} // namespace
int main(){try{
    normal_domains();boundary_and_lazy_inputs();precise_read_failures();write_failures_and_return_aliases();
    std::cout<<"candidate stack probe native: "<<checks<<" checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"candidate stack probe native after "<<checks<<": "<<e.what()<<'\n';return 1;}}
