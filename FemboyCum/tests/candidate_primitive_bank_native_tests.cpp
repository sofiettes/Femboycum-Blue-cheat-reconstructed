#include "fc/candidate_primitive_bank_native.hpp"
#include "candidate_primitive_bank_fixture.hpp"
#include <memory>
#include <set>

namespace{
using Abi=fc::CandidateNativeAbiState;using Reg=fc::CandidateNativeRegister;using Word=fc::CandidateNativeDeferredWord;
using Boundary=fc::CandidateNativeCallBoundary;using Ctx=fc::CandidatePrimitiveBankCallContext;
struct NativeFixture:BaseFixture,fc::CandidatePrimitiveBankNativeEffects,fc::CandidateNativeAbiInputs{
    struct Phase{
        Boundary call;std::array<Word,8> gp;std::map<U,Block> blocks;
        Phase(const Ctx&c,const std::map<U,Block>&snapshot_blocks):call(c.native().call),
            gp{c.reg(Reg::Ebx),c.reg(Reg::Esi),c.reg(Reg::Edi),c.reg(Reg::Ebp),c.reg(Reg::Esp),c.reg(Reg::Eax),c.reg(Reg::Ecx),c.reg(Reg::Edx)},blocks(snapshot_blocks){gp[4]=call.pre_call_esp;}
    };
    std::unique_ptr<Abi> abi;std::map<std::uint64_t,std::unique_ptr<Phase>> phases;
    std::vector<std::pair<U,Reg>> gp_reads;std::vector<std::array<U,3>> phase_reads;
    std::vector<U> sites;std::set<U> protected_bytes;
    std::optional<std::pair<U,Reg>> missing_gp;
    std::optional<U> missing_phase_byte,missing_directional,fail_write;
    std::function<void(const Ctx&)> before_return;
    std::function<void(Phase&)> after_phase;
    Boundary entry{};U initial_bp=0xB0B00003,initial_bx=0xB0B00000,initial_di=0xB0B00002,initial_si=0xB0B00001;
    NativeFixture(U count=1,U active=1,U capacity=1,U scale=0x3F800000u):BaseFixture(count,active,capacity,scale){
        for(auto [token,value]:std::array<std::pair<U,U>,3>{{{0x4205AF48,0x3F7FFFFE},{0x4206CF18,0x3F800001},{0x4205A554,0x3F800000}}}){map(token,4);put(token,value);}
        map(0x4209FBE0,16,0);put(0x4209FBEC,0xFFFFFFFF);
    }
    void reset(){phases.clear();abi.reset();abi=std::make_unique<Abi>(*this,fc::CandidateNativeStackBounds{0,0x100000000ull,"authored complete32-bit CPU-stack envelope"},*this,0x517u);}
    void incoming(){abi->define_register(Reg::Ebp,initial_bp);abi->define_register(Reg::Ebx,initial_bx);abi->define_register(Reg::Edi,initial_di);abi->define_register(Reg::Esi,initial_si);}
    std::span<const std::uint8_t> read_bytes(U p,U n)override{
        if(missing_directional&&std::uint64_t(p)<=*missing_directional&&*missing_directional<std::uint64_t(p)+n)throw Failure();
        return BaseFixture::bind_bytes(p,n);
    }
    void write_bytes(U p,std::span<const std::uint8_t>b)override{
        if(fail_write&&std::uint64_t(p)<=*fail_write&&*fail_write<std::uint64_t(p)+b.size())throw Failure();
        for(U i=0;i<b.size();++i)if(protected_bytes.contains(p+i))throw Failure();
        auto out=raw(p,static_cast<U>(b.size()));std::memmove(out.data(),b.data(),b.size());
    }
    U arg(const Ctx&c,U i){const auto b=c.stack_bytes(c.native().call.entry_esp+4u+i*4u,4);U value;std::memcpy(&value,b.data(),4);return value;}
    void finish(const Ctx&c,std::optional<U> eax={}){
        sites.push_back(c.native().call.instruction);if(before_return)before_return(c);
        auto phase=std::make_unique<Phase>(c,blocks);if(eax)phase->gp[5]=*eax;if(after_phase)after_phase(*phase);phases.emplace(c.native().call.phase.ordinal,std::move(phase));
    }
    U allocate_aligned_41da7bac(const Ctx&c)override{
        const U count=arg(c,0),alignment=arg(c,1);events.emplace_back("allocate");allocations.push_back({count,alignment});
        if(count>0x100000)throw Failure();const U result=next;next+=0x10000;map(result,count,0xCC);finish(c,result);return result;
    }
    void fill_4200cf20(const Ctx&c)override{
        const U destination=arg(c,0),value=arg(c,1),count=arg(c,2);events.emplace_back("fill");fills.push_back({destination,value,count});
        if(count){std::vector<std::uint8_t>b(count,static_cast<std::uint8_t>(value));c.native().storage.write_bytes(destination,b);}finish(c,destination);
    }
    void copy_4200c9a0(const Ctx&c)override{
        const U destination=arg(c,0),source_token=arg(c,1),count=arg(c,2);events.emplace_back("copy");copies.push_back({destination,source_token,count});
        if(count){const auto in=c.native().storage.read_bytes(source_token,count);const std::vector<std::uint8_t>b(in.begin(),in.end());c.native().storage.write_bytes(destination,b);}finish(c,destination);
    }
    void dispose_aligned_41da7bf3(const Ctx&c)override{
        const U allocation=arg(c,0),count=arg(c,1),alignment=arg(c,2);events.emplace_back("free");frees.push_back({allocation,count,alignment});
        blocks.at(allocation).live=false;finish(c);
    }
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U token,U count)override{
        auto&phase=*phases.at(p.ordinal);phase_reads.push_back({phase.call.instruction,token,count});
        if(missing_phase_byte&&std::uint64_t(token)<=*missing_phase_byte&&*missing_phase_byte<std::uint64_t(token)+count)throw Failure();
        for(auto&[base,b]:phase.blocks){const auto offset=std::uint64_t(token)-base;if(token>=base&&offset+count<b.bytes.size()&&b.live)return {b.bytes.data()+1+static_cast<std::size_t>(offset),count};}
        throw Failure();
    }
    U register_after_call(fc::CandidateNativeCallPhase p,Reg r)override{
        auto&phase=*phases.at(p.ordinal);gp_reads.emplace_back(phase.call.instruction,r);if(missing_gp==std::pair{phase.call.instruction,r})throw Failure();return phase.gp[static_cast<unsigned>(r)].read();
    }
    U exception_chain_head_at_entry()override{throw Failure();}
    U exception_chain_head_after_call(fc::CandidateNativeCallPhase p)override{return 0xF5000000u+static_cast<U>(p.ordinal);}
    void begin_bank(U source_word=source){reset();incoming();abi->define_register(Reg::Ecx,source_word);abi->define_register(Reg::Esp,s+0xA8);entry=abi->begin_call(0x41478D34,5);}
    void bank(){fc::build_candidate_primitive_bank_with_abi_ordinary(entry,*abi,*this);}
    void run_native(U source_word=source){begin_bank(source_word);bank();check(abi->reg(Reg::Esp).read()==s+0xB8,"bank owns complete RET10");}
    void begin_growth(U requested,U descriptor=output,U argument=s+0x14){reset();incoming();put(argument,requested);abi->define_register(Reg::Ecx,descriptor);abi->define_register(Reg::Esp,argument);entry=abi->begin_call(0x41343D6C,5);}
    void growth(){fc::grow_candidate_primitive_storage_with_abi_ordinary(entry,*abi,*this);}
    void column(U matrix_word,U vector,U index){reset();abi->define_register(Reg::Esp,s+0xC);abi->push_word(index);abi->push_word(vector);abi->push_word(matrix_word);entry=abi->begin_call(0x413442D9,5);fc::write_candidate_primitive_column_with_abi_ordinary(entry,*abi);}
};
template<class F>void unsupported(F&&f){bool failed=false;try{f();}catch(const fc::UnsupportedCandidateNativeAbiPath&){failed=true;}check(failed,"expected explicit native ABI boundary");}
void numeric_bank(){
    constexpr std::array<U,9>scales{0x3F7FFFFD,0x3F7FFFFE,0x3F7FFFFF,0x3F800000,0x3F800001,0x3F800002,0x40000000,0xBF800000,0x3E800000};
    constexpr std::array<U,7>radii{0,0x80000000,0xBF800000,0x3F800000,0x7F800000,0x7FC12345,0xFFC12345};
    for(U scale:scales)for(U radius:radii){NativeFixture f(2,2,2,scale);f.matrix(BaseFixture::matrices,bone);for(U i=0;i<2;++i){f.matrix(BaseFixture::entries+i*64,local);f.put(BaseFixture::shapes+i*64+0x30,radius);}f.run_native();
        for(U i=0;i<2;++i)exact_record(f,BaseFixture::data+i*80,oracle(bone,local,bounds,reference,scale,radius,i));
        check(f.events.empty(),"native equal count made CRT call");check(f.abi->reg(Reg::Ebx).read()==f.initial_bx&&f.abi->reg(Reg::Ebp).read()==f.initial_bp,"native bank POPs did not restore source saved cells");}
    for(U scale:std::array<U,6>{0,0x80000000,0x7F800000,0xFF800000,0x7FC12345,0x7FA12345}){NativeFixture f(1,1,1,scale);f.real(BaseFixture::shapes+0x30,-1);f.run_native();for(U i=0;i<6;++i)check(f.word(BaseFixture::data+0x30+i*4)==bits(bounds[i]),"native exceptional scale raw endpoint branch");check(f.abi->reg(Reg::Eax).read()==f.word(BaseFixture::entries+0x30),"native residual EAX lost final shape pointer");}
}
void resize_and_growth(){
    for(U count=0;count<=4;++count)for(U active=0;active<=4;++active){NativeFixture f(count,active,4);const auto tail=f.saved(BaseFixture::data+count*80,(4-count)*80);f.run_native();
        check(f.word(BaseFixture::output+4)==BaseFixture::data+count*80,"native resize active end");check(f.saved(BaseFixture::data+count*80,(4-count)*80)==tail,"native resize changed inactive records");check(f.fills.size()==(count>active?1u:0u),"native direct fill reachability");
        for(U i=0;i<count;++i)exact_record(f,BaseFixture::data+i*80,oracle(identity,identity,bounds,reference,bits(1),bits(1),i));}
    NativeFixture f(2,1,1);f.run_native();check(f.events==std::vector<std::string>{"allocate","fill","copy","free"},"native bank did not call full real growth order");check(f.word(BaseFixture::output)==0x700000&&f.word(BaseFixture::output+4)==0x7000A0,"native growth descriptor publication");
    check(f.word(BaseFixture::s-0xC)==0x41343D71,"native growth own CALL return");check(f.word(BaseFixture::s-0x1C)==BaseFixture::data+80,"native growth saved SI data");
    for(U i=0;i<2;++i)exact_record(f,0x700000+i*80,oracle(identity,identity,bounds,reference,bits(1),bits(1),i));
    for(U count:{0U,1U,51U,52U,74U}){NativeFixture g(0,0,0);g.put(BaseFixture::output,0);g.put(BaseFixture::output+4,0);g.put(BaseFixture::output+8,0);g.begin_growth(count);g.growth();
        const U begin=g.word(BaseFixture::output);check(g.abi->reg(Reg::Esp).read()==BaseFixture::s+0x1C,"native growth RET8");check(g.word(BaseFixture::output+4)==begin+count*80&&g.abi->reg(Reg::Eax).read()==g.word(BaseFixture::output+8),"native growth exact raw EAX capacity/end");
        check(g.copies.size()==1&&g.copies[0][2]==0,"native growth did not call zero-byte copy");if(count)check(g.allocations[0]==std::array<U,2>{count*80,count>=52?32U:16U},"native growth alignment threshold");}
}
void column_entries(){
    NativeFixture f;f.real(BaseFixture::ref,2);f.real(BaseFixture::ref+4,3);f.real(BaseFixture::ref+8,5);f.column(BaseFixture::data,BaseFixture::ref,3);
    check(f.word(BaseFixture::data+12)==bits(2)&&f.word(BaseFixture::data+28)==bits(3)&&f.word(BaseFixture::data+44)==bits(5),"native column XYZ stores");
    check(f.abi->reg(Reg::Eax).read()==3&&f.abi->reg(Reg::Ecx).read()==BaseFixture::data&&f.abi->reg(Reg::Edx).read()==BaseFixture::ref,"native column captured GP outputs");check(f.abi->reg(Reg::Esp).read()==BaseFixture::s,"native column plain RET consumed caller arguments");
    NativeFixture alias;alias.put(BaseFixture::data,0x11111111);alias.put(BaseFixture::data+4,0x22222222);alias.put(BaseFixture::data+8,0x33333333);alias.column(BaseFixture::data-8,BaseFixture::data,3);
    check(alias.word(BaseFixture::data+4)==0x11111111&&alias.word(BaseFixture::data+20)==0x11111111,"native column snapshotted vector instead of fresh sequential Y load");
}
void captured_put(const Ctx&c,U token,U value){const auto b=std::bit_cast<std::array<std::uint8_t,4>>(value);c.native().storage.write_bytes(token,b);}
void source_role_and_return_aliases(){
    {
        NativeFixture f(0,0,1);const U destination=BaseFixture::s+0xA0,ret=0x41478D39;
        f.initial_bp=ret-0x50;f.put(BaseFixture::s+0xA8,destination);f.begin_bank();unsupported([&]{f.bank();});
        check(f.word(BaseFixture::s+0xA4)==ret-0x50,"closed bank shrink did not overwrite actual RET alias");
        check(f.abi->reg(Reg::Esp).read()==BaseFixture::s+0xA4&&f.abi->reg(Reg::Ebp).read()==ret-0x50,"bank RET alias failed before real POP prefix or invented cleanup");
        check(f.abi->reg(Reg::Esi).read()==f.initial_si&&f.abi->reg(Reg::Edi).read()==f.initial_di&&f.abi->reg(Reg::Ebx).read()==f.initial_bx,"bank own RET failure lost four restored words");
        check(f.events.empty(),"closed shrink RET alias unexpectedly invoked CRT");
        BaseFixture old(0,0,1);old.put(BaseFixture::s+0xA8,destination);old.put(destination,ret-0x50);old.put(destination+4,ret);old.run();
        check(old.word(destination+4)==ret-0x50,"body projection comparison did not publish corrupted return cell normally");
    }
    {
        NativeFixture f;f.put(BaseFixture::s+0x94,0);f.put(BaseFixture::s+0x98,0);f.initial_si=BaseFixture::entries;f.initial_di=BaseFixture::entries+64;
        f.run_native(BaseFixture::s+0x94);check(f.events.empty()&&f.word(BaseFixture::output+4)==BaseFixture::data+80,"bank prologue saved SI/DI did not supply source descriptor");
        exact_record(f,BaseFixture::data,oracle(identity,identity,bounds,reference,bits(1),bits(1),0));
        BaseFixture old;old.put(BaseFixture::s+0x94,0);old.put(BaseFixture::s+0x98,0);fc::build_candidate_primitive_bank_ordinary(BaseFixture::s+0x94,{BaseFixture::s},old);
        check(old.word(BaseFixture::output+4)==BaseFixture::data,"missing source prologue did not yield distinct empty body route");
    }
    {
        NativeFixture f(1,0,1);const U descriptor=BaseFixture::s-0x14;f.put(descriptor,BaseFixture::entries);f.put(descriptor+4,BaseFixture::entries+64);f.begin_bank(descriptor);
        expect_failure([&]{f.bank();});check(f.word(descriptor+4)==0x41343D82,"bank fill CALL did not overwrite aliased source end");
        check(f.word(BaseFixture::output+4)==BaseFixture::data+80,"CALL/source-end alias lost completed end publication");
        exact_record(f,BaseFixture::data,oracle(identity,identity,bounds,reference,bits(1),bits(1),0));
        check(f.abi->reg(Reg::Esp).read()==BaseFixture::s,"source-end alias fault used stale current ESP");
        BaseFixture old(1,0,1);old.put(descriptor,BaseFixture::entries);old.put(descriptor+4,BaseFixture::entries+64);fc::build_candidate_primitive_bank_ordinary(descriptor,{BaseFixture::s},old);
        check(old.word(descriptor+4)==BaseFixture::entries+64,"body-only CALL omission did not retain its prior source end");
    }
    {
        NativeFixture f;f.put(BaseFixture::ref,0xDEADBEEF);f.put(BaseFixture::ref+4,0x11223344);f.put(BaseFixture::ref+8,0x55667788);
        const U entry=BaseFixture::s-4,matrix=entry-0xC;unsupported([&]{f.column(matrix,BaseFixture::ref,3);});
        check(f.word(entry)==0xDEADBEEF&&f.word(entry+0x10)==0x11223344&&f.word(entry+0x20)==0x55667788,"column RET alias lost completed ordered XYZ stores");
        check(f.abi->reg(Reg::Esp).read()==entry&&f.abi->reg(Reg::Eax).read()==3&&f.abi->reg(Reg::Ecx).read()==matrix&&f.abi->reg(Reg::Edx).read()==BaseFixture::ref,"column actual RET failure lost source GP outputs");
    }
    {
        NativeFixture f(1,0,1);f.before_return=[](const Ctx&c){if(c.native().call.instruction==0x41343D7D){captured_put(c,BaseFixture::s+0x9C,0x11223344);captured_put(c,BaseFixture::s+0x94,0x55667788);}};
        f.run_native();check(f.abi->reg(Reg::Ebx).read()==0x11223344&&f.abi->reg(Reg::Esi).read()==0x55667788,"source-owned saved BX/SI aliases were ignored by bank POPs");
        check(f.word(BaseFixture::output+4)==BaseFixture::data+80,"saved-cell aliases incorrectly changed current register publication");
    }
}
void actual_bank_returned_data(){
    for(Reg changed:{Reg::Ebx,Reg::Esi,Reg::Ebp}){
        NativeFixture f(1,0,1);constexpr U alternate=BaseFixture::output+0x100;f.map(alternate,12);f.put(alternate,BaseFixture::data);f.put(alternate+4,BaseFixture::data);f.put(alternate+8,BaseFixture::data+80);
        f.after_phase=[&,changed](NativeFixture::Phase&p){if(p.call.instruction==0x41343D7D){p.gp[static_cast<unsigned>(changed)]=changed==Reg::Ebx?160U:changed==Reg::Esi?BaseFixture::data+0x100:alternate;f.missing_directional=BaseFixture::s+0xB4;}};
        f.begin_bank();expect_failure([&]{f.bank();});
        const U descriptor=changed==Reg::Ebp?alternate:BaseFixture::output;
        const U expected=BaseFixture::data+(changed==Reg::Ebx?160U:changed==Reg::Esi?0x150U:80U);
        check(f.word(descriptor+4)==expected,"bank end publication used old returned BX/SI/BP");
        if(changed==Reg::Ebp)check(f.word(BaseFixture::output+4)==BaseFixture::data,"changed actual BP still published old descriptor");
    }
    {
        NativeFixture f(1,0,1);f.after_phase=[](NativeFixture::Phase&p){if(p.call.instruction==0x41343D7D)p.gp[4]=BaseFixture::s+0x100-0xC;};f.missing_directional=BaseFixture::s+0x1B4;
        f.begin_bank();expect_failure([&]{f.bank();});check(f.abi->reg(Reg::Esp).read()==BaseFixture::s+0x100,"bank ADD/local acquisition used old returned ESP");
        check(f.word(BaseFixture::output+4)==BaseFixture::data+80,"shifted ESP failed before completed SI/end publication");
    }
    {
        NativeFixture f(1,0,1);constexpr U alternate=BaseFixture::source+0x100;f.map(alternate,12);f.put(alternate,BaseFixture::entries+64);f.put(alternate+4,BaseFixture::entries+64);
        f.after_phase=[](NativeFixture::Phase&p){if(p.call.instruction==0x41343D7D)p.gp[2]=alternate;};f.run_native();
        check(f.word(BaseFixture::data)==0&&f.word(BaseFixture::output+4)==BaseFixture::data+80,"bank did not reload source descriptor from actual returned EDI");
    }
    for(Reg missing:{Reg::Esp,Reg::Esi,Reg::Ebx,Reg::Ebp,Reg::Edi}){
        NativeFixture f(1,0,1);f.missing_gp=std::pair{0x41343D7DU,missing};f.begin_bank();expect_failure([&]{f.bank();});
        check(!f.gp_reads.empty()&&f.gp_reads.back().second==missing,"missing returned GP failed at wrong source acquisition");
        check(f.word(BaseFixture::s-0x10)==0x41343D82,"missing returned GP lost actual bank fill CALL prefix");
    }
    for(Reg unused:{Reg::Eax,Reg::Ecx,Reg::Edx}){
        NativeFixture f(1,0,1);f.missing_gp=std::pair{0x41343D7DU,unused};f.run_native();
        check(std::none_of(f.gp_reads.begin(),f.gp_reads.end(),[&](auto x){return x==*f.missing_gp;}),"bank queried unused overwritten opaque GP");
    }
}
void actual_growth_returned_data(){
    {
        NativeFixture f(0,1,1);f.after_phase=[](NativeFixture::Phase&p){if(p.call.instruction==0x41342898)p.gp[0]=0;};f.begin_growth(2);f.growth();
        check(f.fills[0]==std::array<U,3>{0x700000,0,160},"growth tail fill used captured old size instead of actual returned BX");
        check(f.word(BaseFixture::output+4)==0x7000A0,"growth post-allocate BX route failed publication");
    }
    {
        NativeFixture f(0,0,0);f.put(BaseFixture::output,0);f.put(BaseFixture::output+4,0);f.put(BaseFixture::output+8,0);
        f.before_return=[](const Ctx&c){if(c.native().call.instruction==0x41342898)captured_put(c,BaseFixture::s+0x114,2);};
        f.after_phase=[](NativeFixture::Phase&p){if(p.call.instruction==0x41342898)p.gp[4]=BaseFixture::s+0x100-8;};f.missing_directional=BaseFixture::s+0x114;f.begin_growth(1);
        expect_failure([&]{f.growth();});check(f.abi->reg(Reg::Esp).read()==BaseFixture::s+0x100,"growth request reread ignored actual returned ESP");
        check(f.allocations.size()==1&&f.fills.empty()&&f.word(BaseFixture::s+0x14)==1,"growth request failure used fixed old argument token or ran fill");
    }
    {
        NativeFixture f(0,1,1);constexpr U descriptor=BaseFixture::output+0x100;f.map(descriptor,12);f.put(descriptor,0xAAAAAAAA);f.put(descriptor+4,0xBBBBBBBB);f.put(descriptor+8,0xCCCCCCCC);
        f.before_return=[](const Ctx&c){if(c.native().call.instruction==0x413428F6){for(auto [offset,value]:std::array<std::pair<U,U>,6>{{{0,0x11111111},{4,0x22222222},{8,0x33333333},{0xC,0x44444444},{0x10,0x41343D71},{0x14,3}}})captured_put(c,BaseFixture::s+0x100+offset,value);}};
        f.after_phase=[](NativeFixture::Phase&p){if(p.call.instruction==0x413428F6){p.gp[4]=BaseFixture::s+0x100-0xC;p.gp[1]=descriptor;p.gp[2]=0x700040;p.gp[3]=5;}};
        f.begin_growth(2);f.growth();check(f.word(descriptor)==0x700040&&f.word(descriptor+4)==0x700130&&f.word(descriptor+8)==0x7001D0,"growth final publication ignored current SI/DI/BP or fresh shifted request");
        check(f.abi->reg(Reg::Eax).read()==0x7001D0&&f.abi->reg(Reg::Esp).read()==BaseFixture::s+0x11C,"growth dynamic RET8/raw EAX changed");
        check(f.abi->reg(Reg::Esi).read()==0x11111111&&f.abi->reg(Reg::Edi).read()==0x22222222&&f.abi->reg(Reg::Ebx).read()==0x33333333&&f.abi->reg(Reg::Ebp).read()==0x44444444,"growth dynamic POPs used initial frame");
        check(f.word(BaseFixture::output)==BaseFixture::data,"growth changed returned SI still published original descriptor");
    }
}
void terminal_directional_and_request_cases(){
    {
        NativeFixture f;f.put(BaseFixture::output+8,BaseFixture::data+0x20);f.begin_growth(0);unsupported([&]{f.growth();});
        check(f.word(BaseFixture::s-4)==0x41342931&&f.abi->reg(Reg::Esp).read()==BaseFixture::s-4&&f.events.empty(),"growth second guard omitted actual terminal CALL or demanded descriptor end");
        check(f.abi->reg(Reg::Ecx).read()==0x9999999A&&f.abi->reg(Reg::Ebp).read()==0xE6666667,"growth malformed capacity lost signed SAR/modular IMUL semantics");
    }
    {
        NativeFixture f(0,0,0);f.put(BaseFixture::output,0);f.put(BaseFixture::output+4,0);f.put(BaseFixture::output+8,0);f.missing_directional=BaseFixture::s+0x18;
        f.begin_growth(1);f.growth();check(f.word(BaseFixture::output+4)==0x700050,"growth read the unused native tag argument");
    }
    {
        NativeFixture f(1,0,1);f.protected_bytes.insert(BaseFixture::output+4);f.begin_bank();expect_failure([&]{f.bank();});
        check(f.fills.size()==1&&f.word(BaseFixture::data)==0&&f.word(BaseFixture::output+4)==BaseFixture::data,"read-only bank end output lost actual fill or wrote rejected publication");
        check(f.abi->reg(Reg::Esp).read()==BaseFixture::s,"rejected bank publication performed epilogue cleanup");
    }
    {
        NativeFixture f(0,1,1);f.after_phase=[&](NativeFixture::Phase&p){if(p.call.instruction==0x413428F6)f.protected_bytes.insert(BaseFixture::output+8);};f.begin_growth(2);expect_failure([&]{f.growth();});
        check(f.events==std::vector<std::string>{"allocate","fill","copy","free"}&&f.word(BaseFixture::output)==0x700000&&f.word(BaseFixture::output+4)==0x7000A0&&f.word(BaseFixture::output+8)==BaseFixture::data+80,"growth capacity failure lost earlier publication or accepted read-only output");
        check(f.abi->reg(Reg::Esp).read()==BaseFixture::s,"growth rejected capacity publication performed POPs/RET");
    }
    {
        NativeFixture f(0,1,1);f.before_return=[](const Ctx&c){if(c.native().call.instruction==0x413428F6)captured_put(c,BaseFixture::s+0x10,0xDEADBEEF);};f.begin_growth(2);unsupported([&]{f.growth();});
        check(f.word(BaseFixture::output+8)==0x7000A0&&f.abi->reg(Reg::Esp).read()==BaseFixture::s+0x10,"growth RET corruption lost completed publication/POP prefix or invented RET8 cleanup");
        check(f.abi->reg(Reg::Esi).read()==f.initial_si&&f.abi->reg(Reg::Edi).read()==f.initial_di&&f.abi->reg(Reg::Ebx).read()==f.initial_bx&&f.abi->reg(Reg::Ebp).read()==f.initial_bp,"growth corrupted RET bypassed source POPs");
    }
    {
        NativeFixture f(0,0,0);const U descriptor=BaseFixture::s+0x14;f.map(0x2000,80);f.put(descriptor,0x2000);f.put(descriptor+4,0x2050);f.put(descriptor+8,0x2050);
        f.begin_growth(0x2000,descriptor);f.growth();
        check(f.word(descriptor)==0x700000&&f.word(descriptor+4)==0x23700000&&f.word(descriptor+8)==0x7A0000,"growth begin/request cell alias used typed argument overlay or reread after end publication");
        check(f.allocations[0]==std::array<U,2>{0xA0000,32}&&f.abi->reg(Reg::Esp).read()==BaseFixture::s+0x1C,"growth concrete request alias did not retain complete native allocation/RET8 path");
    }
}
void missing_prefixes_and_write_only(){
    for(unsigned field=0;field<3;++field){NativeFixture f;f.begin_bank();auto forged=f.entry;if(field==0)++forged.phase.ordinal;else if(field==1)++forged.instruction;else ++forged.return_eip;
        unsupported([&]{fc::build_candidate_primitive_bank_with_abi_ordinary(forged,*f.abi,f);});
        for(U offset:{0x94U,0x98U,0x9CU,0xA0U})check(f.word(BaseFixture::s+offset)==0xA5A5A5A5,"forged bank entry wrote save prefix");check(f.events.empty(),"forged bank entry reached primitive");}
    {
        NativeFixture f;f.begin_bank();f.abi->reg(Reg::Esp)+=4;unsupported([&]{f.bank();});check(f.word(BaseFixture::s+0xA0)==0xA5A5A5A5,"mismatched physical entry wrote prologue");
    }
    for(unsigned absent=0;absent<4;++absent){NativeFixture f;f.reset();const std::array<Reg,4>saved{Reg::Ebp,Reg::Ebx,Reg::Edi,Reg::Esi};for(unsigned i=0;i<4;++i)if(i!=absent)f.abi->define_register(saved[i],0xABC00000+i);
        f.abi->define_register(Reg::Esp,BaseFixture::s+0xA8);f.entry=f.abi->begin_call(0x41478D34,5);unsupported([&]{f.bank();});
        check(f.abi->reg(Reg::Esp).read()==f.entry.entry_esp-absent*4,"unbound incoming saved GP used zero seed or lost prior PUSHes");}
    {
        NativeFixture f;f.fail_write=BaseFixture::s+0xA0;f.begin_bank();expect_failure([&]{f.bank();});check(f.abi->reg(Reg::Esp).read()==f.entry.entry_esp,"failed PUSH write invented ESP update");
    }
    {
        NativeFixture f(1,0,1);f.missing_directional=BaseFixture::s-0xC;f.begin_bank();expect_failure([&]{f.bank();});
        check(f.word(BaseFixture::s-0x10)==0x41343D82&&f.events.empty(),"argument read failure was marshalled before own CALL");unsupported([&]{(void)f.abi->reg(Reg::Esp).read();});
    }
    {
        NativeFixture f(1,0,1);f.missing_phase_byte=BaseFixture::data;f.run_native();exact_record(f,BaseFixture::data,oracle(identity,identity,bounds,reference,bits(1),bits(1),0));
        check(std::none_of(f.phase_reads.begin(),f.phase_reads.end(),[](auto q){return q[1]<=BaseFixture::data&&std::uint64_t(BaseFixture::data)<std::uint64_t(q[1])+q[2];}),"unconditional output store acquired old destination snapshot");
    }
    {
        NativeFixture f(1,0,1);f.before_return=[](const Ctx&c){if(c.native().call.instruction==0x41343D7D)throw Failure();};f.begin_bank();expect_failure([&]{f.bank();});
        check(f.word(BaseFixture::data)==0&&f.word(BaseFixture::output+4)==BaseFixture::data,"actual fill throw lost bytes or invented publication");unsupported([&]{(void)f.abi->reg(Reg::Esp).read();});
    }
    {
        NativeFixture f(0,0,0);f.missing_directional=0x4205AF48;f.begin_bank();expect_failure([&]{f.bank();});check(f.events.empty(),"missing actual constant read used fallback or invoked CRT");
    }
    {
        NativeFixture f(1,0,1);f.missing_phase_byte=BaseFixture::s+0xB4;f.begin_bank();expect_failure([&]{f.bank();});
        check(f.word(BaseFixture::output+4)==BaseFixture::data+80,"missing fresh scale snapshot lost prior end publication");
    }
    {
        NativeFixture f;f.begin_growth(0x03333334);unsupported([&]{f.growth();});
        check(f.word(BaseFixture::s-4)==0x4134292C&&f.abi->reg(Reg::Esp).read()==BaseFixture::s-4&&f.events.empty(),"growth length terminal omitted real CALL/prefix");
    }
}
} // namespace
int main(){try{_mm_setcsr(0x1F80);numeric_bank();resize_and_growth();column_entries();source_role_and_return_aliases();actual_bank_returned_data();actual_growth_returned_data();terminal_directional_and_request_cases();missing_prefixes_and_write_only();std::cout<<"native primitive bank: "<<checks<<" checks passed\n";return 0;}catch(const std::exception&e){std::cerr<<"native primitive bank after "<<checks<<": "<<e.what()<<'\n';return 1;}}
