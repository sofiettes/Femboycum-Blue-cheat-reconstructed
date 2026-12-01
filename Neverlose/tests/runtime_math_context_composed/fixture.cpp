#include "context611_observer.hpp"
#include <optional>
#include "json.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace context611_test {
using namespace fc;
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using J=nlohmann::ordered_json;using Bytes=std::vector<std::uint8_t>;
using PhaseId=CandidateNativeCallPhase;using Call=CandidateNativeCallBoundary;
std::size_t checks{},normal_runs{},guard_runs{},poison_runs{},post_source_gp_queries{},post_source_fs0_queries{};
std::set<U> visited;
std::string diagnostic_case,diagnostic_mode,diagnostic_detail;U diagnostic_pc{};
struct AssertionFailure final:std::runtime_error{using std::runtime_error::runtime_error;};
struct AuthoredLowerFailure final:std::exception{};
void check(bool yes,const char* why){++checks;if(!yes)throw AssertionFailure(why);}
U num(const J& value){return value.get<U>();}
R reg(const std::string& name){
    if(name=="eax")return R::Eax;if(name=="ebx")return R::Ebx;if(name=="ecx")return R::Ecx;if(name=="edx")return R::Edx;
    if(name=="esi")return R::Esi;if(name=="edi")return R::Edi;if(name=="ebp")return R::Ebp;if(name=="esp")return R::Esp;
    throw AssertionFailure("unrecognized fixture register");
}
const char* name(R value){switch(value){case R::Eax:return "eax";case R::Ebx:return "ebx";case R::Ecx:return "ecx";case R::Edx:return "edx";
case R::Esi:return "esi";case R::Edi:return "edi";case R::Ebp:return "ebp";case R::Esp:return "esp";}throw AssertionFailure("invalid register enum");}
struct FlagBits{U mask{},bits{};};
FlagBits flags_of(CandidateNativeConditionState& state){
    (void)state.read(0);FlagBits f{};
    for(U bit:{1u,4u,0x10u,0x40u,0x80u,0x800u})try{f.bits|=state.read(bit);f.mask|=bit;}catch(const UnsupportedCandidateNativeAbiPath&){}
    return f;
}
template<class Fn>void rejected(Fn&& fn,const char* why){bool caught=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,why);}
struct Case;
Case* active{};
struct Memory final:CandidateStorageEffects {
    Case& c;std::map<U,std::uint8_t> cells;Bytes buffer;bool logging=false;
    explicit Memory(Case& owner):c(owner){}
    U peek(U at)const{U value=0;for(U n=0;n<4;++n){const auto i=cells.find(at+n);value|=U(i==cells.end()?0xCC:i->second)<<(8*n);}return value;}
    void put(U at,U value){for(U n=0;n<4;++n)cells[at+n]=static_cast<std::uint8_t>(value>>(8*n));}
    std::span<std::uint8_t> bind_bytes(U,U)override{throw AssertionFailure("unexpected unchecked binding");}
    std::span<const std::uint8_t> read_bytes(U,U)override;
    void write_bytes(U,std::span<const std::uint8_t>)override;
    U allocate_41da7b7c(U)override{throw AssertionFailure("unexpected allocation primitive");}
    void copy_4200c9a0(U,U,U)override{throw AssertionFailure("unexpected copy primitive");}
    void dispose_41da7be5(U,U)override{throw AssertionFailure("unexpected disposal primitive");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw AssertionFailure("unexpected aligned disposal primitive");}
};
struct Packet{PhaseId identity;const J* gp;const J* words;const J* fs0;std::string label;};
struct Inputs final:CandidateNativeAbiInputs,CandidateNativeFpInputs {
    Case& c;std::map<W,Packet> phases;Bytes buffer;U fs_queries{},fp_queries{};
    explicit Inputs(Case& owner):c(owner){}
    U register_after_call(PhaseId,R)override;
    std::span<const std::uint8_t> stack_bytes_after_call(PhaseId,U,U)override;
    U fs0_reply(std::optional<PhaseId>);
    U exception_chain_head_at_entry()override{return fs0_reply(std::nullopt);}
    U exception_chain_head_after_call(PhaseId id)override{return fs0_reply(id);}
    std::span<const std::uint8_t> bytes_at_entry(CandidateNativeFpFieldKey,U,U)override{++fp_queries;throw AssertionFailure("unexpected entry FP query");}
    std::span<const std::uint8_t> bytes_after_call(PhaseId,CandidateNativeFpFieldKey,U,U)override{++fp_queries;throw AssertionFailure("unexpected returned FP query");}
};
struct ActualCalls final:RuntimeMathErrorContextComposedNativeUnresolvedCallBindings {
    Case& c;explicit ActualCalls(Case& x):c(x){}
    void unresolved_direct_call(U,const CandidateNativeMathReporterContext&)override;
    void unresolved_indirect_call(U,const CandidateNativeMathReporterContext&)override;
};
struct Case {
    const J& data;const J& cfg;const J& oracle;const J& initial;
    bool observed,source_window=false,inspecting=false;W identity;U current_pc{};Call entered{};
    const J* inspector_descriptor=nullptr;std::string inspector_destination;
    J post_queries=J::array(),post_effects=J::array();
    Memory memory;Inputs inputs;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState flags;
    ActualCalls actual_calls;RuntimeMathErrorContextComposedSourceNativeComponents components;
    bool inspecting_fs0=false;std::size_t fqi{};
    std::size_t ri{},wi{},qi{},ei{},ti{},ci{},typed_entries{},opaque_seen{};
    std::map<U,U> occurrences,opaque_occ;std::vector<std::size_t> used_packets;
    explicit Case(const J& value,bool trace_mode,W id)
      :data(value),cfg(value.at("configuration")),oracle(value.at("oracle")),initial(value.at("initial")),observed(trace_mode),identity(id),
       memory(*this),inputs(*this),cpu(memory,{initial.at("bounds")[0].get<W>(),initial.at("bounds")[1].get<W>(),"explicit finite source611 fixture envelope"},inputs,id),
       fp(inputs,id),flags(id),actual_calls(*this),components{actual_calls}{}
    const J& next(const char* key,std::size_t& index){const auto& a=oracle.at(key);check(index<a.size(),"unexpected extra observable event");return a.at(index++);}
    void pc(U expected){diagnostic_pc=expected;if(observed&&source_window)check(current_pc==expected,"observable event belongs to reached source PC");}
    Call boundary(const J& b)const{
        const U entry=num(b.at("entry_esp"));return {{identity,b.at("ordinal").get<W>()},num(b.at("site")),num(b.at("return_eip")),b.contains("pre_call_esp")?num(b.at("pre_call_esp")):entry+4u,entry};
    }
    void same_call(const Call& actual,const J& expected){const Call b=boundary(expected);
        check(actual.phase==b.phase&&actual.instruction==b.instruction&&actual.return_eip==b.return_eip&&actual.pre_call_esp==b.pre_call_esp&&actual.entry_esp==b.entry_esp,"actual issued CALL identity and physical geometry");}
    bool match(const J& hook,U at,U occurrence)const{return !hook.is_null()&&num(hook.at("pc"))==at&&hook.value("occ",1u)==occurrence;}
    J hook(const char* key)const{return cfg.contains(key)?cfg.at(key):J();}
    void effect_gp(U at,const std::string& r,U value,const char* reason);
    void effect_word(U at,U address,U value,const char* reason);
    void callback(const J& hook_value,U at);
    void load_memory();void setup();void on_trace(U,const Call&);void lower(U,const CandidateNativeMathReporterContext&);void invoke();void finish(bool,bool);void inspect_retained();void inspect_fs0();void run();
};

void Case::effect_gp(U at,const std::string& r,U value,const char* reason){
    if(inspecting){post_effects.push_back(J{{"kind","define_GP"},{"register",r},{"value",value},{"reason",reason}});cpu.define_register(reg(r),value);return;}
    const auto& e=next("explicit_provider_backing_and_lower_effects",ei);check(num(e.at("pc"))==at&&e.at("kind")=="define_GP"&&e.at("register")==r&&num(e.at("value"))==value&&e.at("reason")==reason,"literal GP callback effect order/value");cpu.define_register(reg(r),value);
}
void Case::effect_word(U at,U address,U value,const char* reason){
    const auto& e=next("explicit_provider_backing_and_lower_effects",ei);check(num(e.at("pc"))==at&&e.at("kind")=="backing_word"&&num(e.at("address"))==address&&num(e.at("value"))==value&&e.at("reason")==reason,"literal backing callback effect order/value");memory.put(address,value);
}
void Case::callback(const J& h,U at){if(h.contains("define"))for(const auto& item:h.at("define").items())effect_gp(at,item.key(),num(item.value()),"physical source write after commit");}

std::span<const std::uint8_t> Memory::read_bytes(U address,U count){
    check(W(address)+count<=W(1)<<32,"backing read stays inside flat32 extent");
    if(!logging)throw AssertionFailure("unexpected backing read during fixture setup");
    const auto& e=c.next("source_directional_reads",c.ri);const U at=num(e.at("pc")),occ=num(e.at("occurrence"));c.pc(at);
    check(num(e.at("address"))==address&&num(e.at("count"))==count,"directional read address/extent order");
    if(c.match(c.hook("fail_read"),at,occ))throw UnsupportedCandidateNativeAbiPath("authored rejected backing read");
    buffer.clear();for(U n=0;n<count;++n){check(cells.contains(address+n),"checked source byte has explicit backing");buffer.push_back(cells.at(address+n));}
    if(c.match(c.hook("short_read"),at,occ)){check(!buffer.empty(),"short read has a byte to omit");buffer.pop_back();return buffer;}
    check(count==4&&num(e.at("captured_word"))==peek(address),"captured directional DWORD matches literal oracle");
    const J h=c.hook("read_hook");
    if(c.match(h,at,occ)){
        if(h.contains("define"))for(const auto& item:h.at("define").items())c.effect_gp(at,item.key(),num(item.value()),"backing read after word capture");
        if(h.contains("words"))for(const auto& item:h.at("words")){const U target=item[0].is_string()?address:num(item[0]);c.effect_word(at,target,num(item[1]),"backing read after word capture");}
    }
    return buffer;
}
void Memory::write_bytes(U address,std::span<const std::uint8_t> bytes){
    check(W(address)+bytes.size()<=W(1)<<32,"backing write stays inside flat32 extent");
    if(!logging){for(std::size_t n=0;n<bytes.size();++n)cells[address+static_cast<U>(n)]=bytes[n];return;}
    const auto& e=c.next("source_and_import_writes",c.wi);const U at=num(e.at("pc")),occ=num(e.at("occurrence")),width=e.value("width",4u);c.pc(at);
    check(num(e.at("address"))==address&&bytes.size()==width,"physical write address/width order");
    const U value=num(e.at("value"));for(U n=0;n<width;++n)check(bytes[n]==static_cast<std::uint8_t>(value>>(8*n)),"physical captured output bytes");
    if(width==4)check(num(e.at("before"))==peek(address),"physical DWORD write before bytes");
    else for(U n=0;n<width;++n){const auto& b=e.at("before_bytes")[n];check(b.is_null()?!cells.contains(address+n):(cells.contains(address+n)&&num(b)==cells.at(address+n)),"physical WORD write before bytes");}
    const J fault=c.hook(e.at("kind")=="phase-import"?"partial_import":"partial_write");
    const U amount=c.match(fault,at,occ)?num(fault.at("bytes")):width;
    check(amount==num(e.at("bytes_written"))&&amount<=width,"configured physical prefix extent");
    for(U n=0;n<amount;++n)cells[address+n]=bytes[n];
    if(width==4)check(num(e.at("after"))==peek(address),"physical DWORD prefix after bytes");
    else for(U n=0;n<width;++n){const auto& b=e.at("after_bytes")[n];check(b.is_null()?!cells.contains(address+n):(cells.contains(address+n)&&num(b)==cells.at(address+n)),"physical WORD prefix after bytes");}
    if(amount!=width)throw UnsupportedCandidateNativeAbiPath("authored physical write prefix");
    if(e.at("kind")=="CALL-return"){
        const auto& call=c.next("actual_issued_CALL_boundaries",c.ci);
        check(num(call.at("site"))==at&&num(call.at("entry_esp"))==address&&num(call.at("return_eip"))==value,"successful physical source CALL return store");
    }
    const J h=c.hook("write_hook");if(c.match(h,at,occ)&&h.contains("define"))for(const auto& item:h.at("define").items())c.effect_gp(at,item.key(),num(item.value()),width==2?"physical source WORD write after commit":"physical source write after commit");
}
U Inputs::register_after_call(PhaseId id,R r){
    if(c.inspecting){
        check(!c.source_window&&c.inspector_descriptor!=nullptr,"post-source query has a retained descriptor owner");
        const auto& d=*c.inspector_descriptor;
        check(d.at("kind")=="pending"&&id.invocation==c.identity&&id.ordinal==d.at("phase_ordinal").get<W>()&&d.at("register_identity")==name(r),"post-source query retains exact original phase/register identity");
        check(phases.contains(id.ordinal)&&phases.at(id.ordinal).identity==id,"post-source query uses installed full identity");
        const Packet& p=phases.at(id.ordinal);check(d.at("phase_label")==p.label,"post-source query retains literal phase label");
        const auto& item=p.gp->at(name(r));
        check((item.is_null()&&d.at("provider_value").is_null())||(!item.is_null()&&!d.at("provider_value").is_null()&&num(item)==num(d.at("provider_value"))),"post-source literal provider value/null matches retained oracle");
        ++post_source_gp_queries;c.post_queries.push_back(J{{"destination",c.inspector_destination},{"ordinal",id.ordinal},{"identity_register",name(r)},{"available",!item.is_null()}});
        if(item.is_null())throw UnsupportedCandidateNativeAbiPath("authored unavailable post-source GP input");
        const U captured=num(item);const J h=c.hook("GP_hook");
        if(!h.is_null()&&h.at("label")==p.label&&h.at("register")==name(r)&&h.contains("define"))for(const auto& x:h.at("define").items())c.effect_gp(0,x.key(),num(x.value()),"post-source GP provider after reply capture");
        return captured;
    }
    const auto& q=c.next("source_ABI_queries_before_inspectors",c.qi);const U at=num(q.at("pc"));c.pc(at);
    check(q.at("kind")=="GP"&&q.at("register")==name(r)&&q.at("phase_ordinal").get<W>()==id.ordinal&&id.invocation==c.identity,"actual GP query phase/register order");
    check(phases.contains(id.ordinal)&&phases.at(id.ordinal).identity==id,"GP query uses installed full phase identity");
    const Packet& p=phases.at(id.ordinal);check(q.at("phase_label")==p.label,"GP query uses original literal packet label");
    const auto& item=p.gp->at(name(r));if(item.is_null())throw UnsupportedCandidateNativeAbiPath("authored unavailable GP input");
    const U captured=num(item);const J h=c.hook("GP_hook");
    if(!h.is_null()&&h.at("label")==p.label&&h.at("register")==name(r)&&h.contains("define"))for(const auto& x:h.at("define").items())c.effect_gp(at,x.key(),num(x.value()),"current-GP-provider after reply capture");
    return captured;
}
std::span<const std::uint8_t> Inputs::stack_bytes_after_call(PhaseId id,U address,U count){
    const auto& q=c.next("source_ABI_queries_before_inspectors",c.qi);const U at=num(q.at("pc")),occ=num(q.at("occurrence"));c.pc(at);
    check(q.at("kind")=="Stack"&&num(q.at("address"))==address&&num(q.at("count"))==count&&q.at("phase_ordinal").get<W>()==id.ordinal&&id.invocation==c.identity,"actual stack query phase/address/extent order");
    check(phases.contains(id.ordinal)&&phases.at(id.ordinal).identity==id,"stack query uses installed full phase identity");
    const Packet& p=phases.at(id.ordinal);check(q.at("phase_label")==p.label,"stack query uses literal packet label");
    if(c.match(c.hook("missing_word"),at,occ))throw UnsupportedCandidateNativeAbiPath("authored unavailable stack input");
    const std::string key=std::to_string(address);check(count==4&&p.words->contains(key),"current DWORD is explicitly supplied");
    const U value=num(p.words->at(key));buffer.clear();for(U n=0;n<4;++n)buffer.push_back(static_cast<std::uint8_t>(value>>(8*n)));
    if(c.match(c.hook("short_word"),at,occ))buffer.pop_back();else check(q.contains("reply_word")&&num(q.at("reply_word"))==value,"current imported word matches literal input oracle");
    return buffer;
}
void Case::lower(U target,const CandidateNativeMathReporterContext& context){
    const Call& call=context.native.call;const auto& calls=oracle.at("actual_issued_CALL_boundaries");
    const auto i=std::find_if(calls.begin(),calls.end(),[&](const J& j){return j.at("ordinal").get<W>()==call.phase.ordinal;});
    check(i!=calls.end()&&i->at("kind")=="actual-opaque","only actual opaque sites use lower bindings");same_call(call,*i);
    check(num(i->at("target"))==target,"actual captured indirect target or direct evidence identity");
    check(memory.peek(call.entry_esp)==call.return_eip,"fixture inspection confirms source physical return bytes");
    const auto& entries=oracle.at("actual_CALL_entry_state_ledger");
    const auto e=std::find_if(entries.begin(),entries.end(),[&](const J& j){return j.at("call").at("ordinal").get<W>()==call.phase.ordinal;});
    check(e!=entries.end(),"actual opaque entry has literal state ledger");const FlagBits f=flags_of(flags);
    check(f.mask==num(e->at("conditions_known_mask"))&&f.bits==(num(e->at("conditions_bits"))&f.mask),"conditions at actual opaque entry preserve source computation");
    const U occurrence=++opaque_occ[call.instruction];const auto& ps=cfg.at("normal_inputs");
    const auto p=std::find_if(ps.begin(),ps.end(),[&](const J& j){return num(j.at("site"))==call.instruction&&j.value("occurrence",1u)==occurrence;});
    check(p!=ps.end(),"opaque continuation has a literal configured packet");used_packets.push_back(static_cast<std::size_t>(p-ps.begin()));++opaque_seen;
    if(p->contains("backing_effect_words"))for(const auto& w:p->at("backing_effect_words"))effect_word(call.instruction,num(w[0]),num(w[1]),"literal opaque binding backing effect");
    if(p->value("throw",false))throw AuthoredLowerFailure();
    // Store only plain phase identity and pointers to immutable literal data.
    // No GP read view, deferred word or primitive-entry snapshot is retained.
    check(inputs.phases.emplace(call.phase.ordinal,Packet{call.phase,&p->at("GP"),&p->at("stack_words"),&p->at("FS0"),p->at("label").get<std::string>()}).second,"normal phase installed once");
}
void ActualCalls::unresolved_direct_call(U target,const CandidateNativeMathReporterContext& ctx){c.lower(target,ctx);}
void ActualCalls::unresolved_indirect_call(U target,const CandidateNativeMathReporterContext& ctx){c.lower(target,ctx);}

U Inputs::fs0_reply(std::optional<PhaseId> phase){
    const J* literal=&c.cfg.at("entry_FS0");
    if(phase){
        check(phase->invocation==c.identity&&phases.contains(phase->ordinal)&&phases.at(phase->ordinal).identity==*phase,"FS0 uses the exact installed actual normal phase");
        literal=phases.at(phase->ordinal).fs0;
    }
    if(c.inspecting_fs0){
        ++post_source_fs0_queries;
        const auto& retained=c.oracle.at("retained_virtual_FS0");
        check(retained.at("known").is_null(),"known retained FS0 never queries a provider");
        check(phase?(!retained.at("phase_ordinal").is_null()&&retained.at("phase_ordinal").get<W>()==phase->ordinal):retained.at("phase_ordinal").is_null(),"post-source FS0 query retains its captured input source");
        if(literal->is_null())throw UnsupportedCandidateNativeAbiPath("authored unavailable post-source FS0");
        return num(*literal);
    }
    ++fs_queries;
    const auto& q=c.next("source_virtual_FS0_queries_before_inspectors",c.fqi);const U at=num(q.at("pc"));c.pc(at);
    check(phase?(!q.at("phase_ordinal").is_null()&&q.at("phase_ordinal").get<W>()==phase->ordinal):q.at("phase_ordinal").is_null(),"source FS0 query has exact entry/normal identity");
    const std::string label=phase?phases.at(phase->ordinal).label:"Entry";
    check(q.at("phase_label")==label&&q.at("captured_reply")==*literal,"source FS0 reply is literal and captured before provider effects");
    const J captured=*literal;const J hook=c.hook("FS0_hook");
    if(!hook.is_null()){
        // The admitted callback profiles have one reached FS0 query at their
        // unique hook row. This is a finite fixture condition, not a source cap.
        const auto& queries=c.oracle.at("source_virtual_FS0_queries_before_inspectors");
        const auto& path=c.oracle.at("source_PC_trace");
        check(queries.size()==1&&std::count(path.begin(),path.end(),hook.at("pc"))==1,"bounded FS0 callback profile has one unique reached hook");
        if(c.match(hook,at,1)){
            if(hook.contains("define_FS0"))c.cpu.define_exception_chain_head(num(hook.at("define_FS0")));
            if(hook.contains("define_GP"))for(const auto& item:hook.at("define_GP").items())c.effect_gp(at,item.key(),num(item.value()),"FS0 provider after captured reply");
            if(hook.value("throw",false))throw UnsupportedCandidateNativeAbiPath("authored FS0 provider failure");
        }
    }
    if(captured.is_null())throw UnsupportedCandidateNativeAbiPath("authored unavailable current FS0");
    return num(captured);
}

void Case::load_memory(){
    memory.cells.clear();for(const auto& block:initial.at("memory_blocks")){const U address=num(block.at("address"));const auto& bytes=block.at("bytes");check(W(address)+bytes.size()<=W(1)<<32,"literal setup block has flat32 extent");for(std::size_t n=0;n<bytes.size();++n)memory.cells[address+static_cast<U>(n)]=bytes[n].get<std::uint8_t>();}
}
void Case::setup(){
    load_memory();const U S=num(initial.at("S"));
    check(initial.at("seed_packet").is_null(),"all admitted611 profiles use explicit unbound/known entry data");
    for(const auto& x:initial.at("source_initial_GP_descriptors").items()){
        if(x.key()=="esp")continue;const auto& d=x.value();
        if(d[0]=="known")cpu.define_register(reg(x.key()),num(d[1]));else check(d[0]=="unavailable","entry has no inferred pending register");
    }
    cpu.define_register(R::Esp,S+4u);
    const auto& f=cfg.at("literal_entry_conditions");const U mask=num(f.at("known_mask"));
    flags.apply({mask,num(f.at("bits")),0x8D5u&~mask});
    current_pc=0x42100000u;entered=cpu.begin_call(num(initial.at("driver").at("site")),num(initial.at("driver").at("size")));
    same_call(entered,initial.at("driver"));check(entered.entry_esp==S,"source entry has real driver CALL stack geometry");
    memory.logging=true;source_window=true;
}
void Case::on_trace(U at,const Call& source_call){
    check(observed&&source_window,"ordinary source never calls an observer");current_pc=at;diagnostic_pc=at;++occurrences[at];
    const auto& path=oracle.at("source_PC_trace");check(ti<path.size()&&num(path[ti])==at,"exact original source row trace");
    const auto& h=oracle.at("source_row_flag_headers")[ti];const FlagBits f=flags_of(flags);
    check(num(h.at("pc"))==at&&num(h.at("known_mask"))==f.mask&&(num(h.at("bits"))&f.mask)==f.bits,"condition masks and bits before actual instruction");
    const auto& entries=oracle.at("source_frame_entry_ledger");
    if(source_call.phase==entered.phase){same_call(source_call,initial.at("driver"));}
    else {
        const auto owner=std::find_if(entries.begin(),entries.end(),[&](const J& e){return e.at("call").at("ordinal").get<W>()==source_call.phase.ordinal;});
        check(owner!=entries.end(),"trace forwards a real selected child ticket");same_call(source_call,owner->at("call"));
    }
    (void)cpu.primitive_context(source_call); // Live call metadata, never GP/FS0/FP acquisition.
    if(ti==0)check(at==num(cfg.at("entry"))&&source_call.phase==entered.phase,"first trace has the actual root ticket");
    else if(typed_entries<entries.size()&&num(entries[typed_entries].at("entry"))==at&&entries[typed_entries].at("call").at("ordinal").get<W>()==source_call.phase.ordinal){
        same_call(source_call,entries[typed_entries].at("call"));++typed_entries;
    }
    ++ti;visited.insert(at);
}
void observe(U at,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,const Call& source_call){
    check(active!=nullptr,"observer has a live invocation owner");
    check(&cpu==&active->cpu&&&fp==&active->fp&&&flags==&active->flags,"all source descendants share the same state objects");
    active->on_trace(at,source_call);
}
void Case::invoke(){
    switch(num(cfg.at("entry"))){
    case 0x4204D016u:if(observed)observed_composed_4204d016(entered,cpu,fp,flags,components);else apply_runtime_math_context_cleanup_4204d016_ordinary(entered,cpu,fp,flags,components);break;
    case 0x4204D331u:if(observed)observed_composed_4204d331(entered,cpu,fp,flags,components);else apply_runtime_math_context_cleanup_4204d331_ordinary(entered,cpu,fp,flags,components);break;
    case 0x4204D775u:if(observed)observed_composed_4204d775(entered,cpu,fp,flags,components);else apply_runtime_math_context_range_4204d775_ordinary(entered,cpu,fp,flags,components);break;
    case 0x4204D415u:if(observed)observed_composed_4204d415(entered,cpu,fp,flags,components);else apply_runtime_math_context_range_cleanup_4204d415_ordinary(entered,cpu,fp,flags,components);break;
    case 0x4203D838u:if(observed)observed_composed_4203d838(entered,cpu,fp,flags,components);else apply_runtime_math_context_storage_release_4203d838_ordinary(entered,cpu,fp,flags,components);break;
    case 0x4203DC15u:if(observed)observed_composed_4203dc15(entered,cpu,fp,flags,components);else resolve_runtime_math_context_4203dc15_ordinary(entered,cpu,fp,flags,components);break;
    case 0x42026FB4u:if(observed)observed_composed_42026fb4(entered,cpu,fp,flags,components);else resolve_runtime_math_error_slot_42026fb4_ordinary(entered,cpu,fp,flags,components);break;
    case 0x42027255u:if(observed)observed_composed_42027255(entered,cpu,fp,flags,components);else set_runtime_math_error_code_42027255_ordinary(entered,cpu,fp,flags,components);break;
    case 0x4203DE01u:if(observed)observed_composed_4203de01(entered,cpu,fp,flags,components);else apply_runtime_math_context_fields_4203de01_ordinary(entered,cpu,fp,flags,components);break;
    case 0x42040C56u:if(observed)observed_composed_42040c56(entered,cpu,fp,flags,components);else allocate_runtime_math_context_42040c56_ordinary(entered,cpu,fp,flags,components);break;
    case 0x42025F67u:if(observed)observed_composed_42025f67(entered,cpu,fp,flags,components);else handle_runtime_math_allocation_42025f67_ordinary(entered,cpu,fp,flags,components);break;
    case 0x42025FA2u:if(observed)observed_composed_42025fa2(entered,cpu,fp,flags,components);else get_runtime_math_allocation_handler_42025fa2_ordinary(entered,cpu,fp,flags,components);break;
    case 0x42025FF0u:if(observed)observed_composed_42025ff0(entered,cpu,fp,flags,components);else finish_runtime_math_handler_lookup_42025ff0_ordinary(entered,cpu,fp,flags,components);break;
    case 0x4202A185u:if(observed)observed_composed_4202a185(entered,cpu,fp,flags,components);else apply_runtime_math_indexed_enter_4202a185_ordinary(entered,cpu,fp,flags,components);break;
    case 0x4202A19Cu:if(observed)observed_composed_4202a19c(entered,cpu,fp,flags,components);else apply_runtime_math_indexed_leave_4202a19c_ordinary(entered,cpu,fp,flags,components);break;
    case 0x4203DFB9u:if(observed)observed_composed_4203dfb9(entered,cpu,fp,flags,components);else apply_runtime_math_context_record_4203dfb9_ordinary(entered,cpu,fp,flags,components);break;
    case 0x4203DDB6u:if(observed)observed_composed_4203ddb6(entered,cpu,fp,flags,components);else apply_runtime_math_context_link_4203ddb6_ordinary(entered,cpu,fp,flags,components);break;
    case 0x4203E007u:if(observed)observed_composed_4203e007(entered,cpu,fp,flags,components);else finish_runtime_math_context_record_4203e007_ordinary(entered,cpu,fp,flags,components);break;
    case 0x4202605Eu:if(observed)observed_composed_4202605e(entered,cpu,fp,flags);else decode_runtime_math_handler_4202605e_ordinary(entered,cpu,fp,flags);break;
    case 0x42026FFDu:if(observed)observed_composed_42026ffd(entered,cpu,fp,flags);else map_runtime_math_error_code_42026ffd_ordinary(entered,cpu,fp,flags);break;
    case 0x4204C914u:if(observed)observed_composed_4204c914(entered,cpu,fp,flags);else query_runtime_math_allocation_mode_4204c914_ordinary(entered,cpu,fp,flags);break;
    case 0x41E02A10u:if(observed)observed_composed_41e02a10(entered,cpu,fp,flags);else apply_runtime_math_exception_frame_41e02a10_ordinary(entered,cpu,fp,flags);break;
    default:throw AssertionFailure("fixture root outside selected22 entries");
    }
}
void Case::finish(bool returned,bool lower_threw){
    source_window=false;memory.logging=false;
    const bool expected_normal=oracle.at("closed").get<bool>(),expected_poison=oracle.at("poisoned").get<bool>();
    check(returned==expected_normal&&lower_threw==expected_poison,"normal/source-guard/opaque-poison terminal classification");
    check(ri==oracle.at("source_directional_reads").size()&&wi==oracle.at("source_and_import_writes").size()&&qi==oracle.at("source_ABI_queries_before_inspectors").size()&&ei==oracle.at("explicit_provider_backing_and_lower_effects").size(),"all expected directional/query/effect events consumed exactly");
    check(ci==oracle.at("actual_issued_CALL_boundaries").size(),"all source CALL physical returns consumed exactly");
    std::size_t expected_opaque=0;for(const auto& x:oracle.at("actual_issued_CALL_boundaries"))if(x.at("kind")=="actual-opaque")++expected_opaque;
    check(opaque_seen==expected_opaque&&used_packets==oracle.at("consumed_literal_normal_input_indices").get<std::vector<std::size_t>>(),"only reached actual opaque packets are consumed in order");
    if(observed)check(ti==oracle.at("source_PC_trace").size()&&typed_entries==oracle.at("source_frame_entry_ledger").size(),"all observer rows and actual ordinary source entries consumed");else check(ti==0&&typed_entries==0,"ordinary variant remains uninstrumented");
    if(expected_poison){
        rejected([&]{(void)cpu.reg(R::Eax).read_masked(0);},"actual lower throw poisons CPU");
        rejected([&]{(void)flags.read(0);},"actual lower throw poisons conditions");
        rejected([&]{(void)fp.read_field({CandidateNativeFpField::X87ControlWord,0},0,0);},"actual lower throw poisons FP");++poison_runs;
    }else{
        check(cpu.reg(R::Eax).read_masked(0)==0&&flags.read(0)==0,"ordinary source failures do not poison coupled state");
        check(fp.read_field({CandidateNativeFpField::X87ControlWord,0},0,0).size==0,"zero-extent FP guard remains valid without acquisition");
        const FlagBits f=flags_of(flags);const auto& e=oracle.at("retained_conditions");check(f.mask==num(e.at("known_mask"))&&f.bits==(num(e.at("bits"))&f.mask),"retained source condition masks/bits");
        if(!expected_normal){const auto& frames=oracle.at("remaining_call_frames");check(!frames.empty(),"source guard retains its current source frame");(void)cpu.primitive_context(boundary(frames.back()));++guard_runs;}else ++normal_runs;
    }
    check(inputs.fp_queries==0&&fqi==oracle.at("source_virtual_FS0_queries_before_inspectors").size()&&inputs.fs_queries==fqi,"source FP remains unused and every FS0 demand is consumed exactly");
    check(memory.peek(0x00300000u)==num(oracle.at("slot_DWORD_after_source")),"literal watched slot backing after source");
    for(const auto& x:oracle.at("watched_backing_words").items())check(memory.peek(static_cast<U>(std::stoull(x.key())))==num(x.value()),"literal watched backing output");
    // All source observations, final flags/backing and guard ownership are
    // verified before retained metadata is copied for separate inspection.
    if(!expected_poison){inspect_fs0();inspect_retained();}
    else rejected([&]{(void)cpu.exception_chain_head();},"actual lower throw poisons FS0 before any input query");
}
void Case::inspect_fs0(){
    check(!source_window&&!memory.logging&&!inspecting,"FS0 endpoint inspection starts after frozen source observations");
    const auto& retained=oracle.at("retained_virtual_FS0");
    const std::size_t source_fqi=fqi,source_qi=qi,before=post_source_fs0_queries;
    const J* literal=&cfg.at("entry_FS0");
    if(!retained.at("phase_ordinal").is_null())literal=inputs.phases.at(retained.at("phase_ordinal").get<W>()).fs0;
    inspecting_fs0=true;
    if(!retained.at("known").is_null())check(cpu.exception_chain_head()==num(retained.at("known")),"retained known FS0 value");
    else if(literal->is_null())rejected([&]{(void)cpu.exception_chain_head();},"retained unavailable FS0 rejects after source");
    else check(cpu.exception_chain_head()==num(*literal),"retained unknown FS0 acquires its exact current literal reply");
    inspecting_fs0=false;
    check(post_source_fs0_queries-before==(retained.at("known").is_null()?1u:0u),"post-source FS0 acquisition accounting is separate and exact");
    check(fqi==source_fqi&&qi==source_qi&&inputs.fs_queries==fqi,"FS0 inspectors do not change source observation cursors");
}
void Case::inspect_retained(){
    check(!source_window&&!memory.logging,"retained inspection starts after source observations are frozen");
    const auto& descriptors=oracle.at("retained_GP_before_inspectors");
    std::map<std::string,std::unique_ptr<CandidateNativeDeferredWord>> snapshots;
    for(const auto& x:descriptors.items())snapshots.emplace(x.key(),std::make_unique<CandidateNativeDeferredWord>(cpu.reg(reg(x.key()))));
    std::set<std::pair<W,std::string>> acquired;
    for(const auto& x:descriptors.items()){const auto& d=x.value();if(d.at("kind")=="pending"&&d.at("already_acquired").get<bool>())acquired.emplace(d.at("phase_ordinal").get<W>(),d.at("register_identity").get<std::string>());}
    const auto source_q=qi,source_r=ri,source_w=wi,source_e=ei;
    inspecting=true;
    for(const auto& x:descriptors.items()){
        const auto& d=x.value();inspector_descriptor=&d;inspector_destination=x.key();diagnostic_detail="post-source:"+x.key();
        const std::size_t before=post_source_gp_queries;bool expected_query=false;
        if(d.at("kind")=="known")check(snapshots.at(x.key())->read()==num(d.at("value")),"retained known snapshot value");
        else if(d.at("kind")=="unavailable")rejected([&]{(void)snapshots.at(x.key())->read();},"retained unbound snapshot rejects");
        else{
            check(d.at("kind")=="pending","all retained descriptor kinds supported");
            const auto key=std::make_pair(d.at("phase_ordinal").get<W>(),d.at("register_identity").get<std::string>());
            expected_query=!acquired.contains(key);
            if(d.at("provider_value").is_null())rejected([&]{(void)snapshots.at(x.key())->read();},"retained pending missing literal rejects");
            else{check(snapshots.at(x.key())->read()==num(d.at("provider_value")),"retained pending snapshot returns original literal value");acquired.insert(key);}
        }
        check(post_source_gp_queries-before==(expected_query?1u:0u),"retained snapshot query/cache accounting is separate and exact");
    }
    inspecting=false;inspector_descriptor=nullptr;diagnostic_detail.clear();
    check(qi==source_q&&ri==source_r&&wi==source_w&&ei==source_e,"post-source inspectors do not change source observation cursors");
    check(cpu.reg(R::Eax).read_masked(0)==0&&flags.read(0)==0,"missing post-source inputs do not poison ABI/conditions");
    check(fp.read_field({CandidateNativeFpField::X87ControlWord,0},0,0).size==0&&inputs.fp_queries==0&&inputs.fs_queries==fqi,"retained GP inspection preserves source FS0 counters and FP guard");
}
void Case::run(){
    check(active==nullptr,"one active fixture invocation");active=this;
    struct Reset{~Reset(){active=nullptr;}}reset;
    setup();bool returned=false,lower_threw=false;
    try{invoke();returned=true;}catch(const AuthoredLowerFailure&){lower_threw=true;}catch(const UnsupportedCandidateNativeAbiPath&){}
    finish(returned,lower_threw);
}
} // namespace context611_test

int main(int argc,char** argv){
    using namespace context611_test;
    try{
        check(argc==2,"one explicit immutable fixture-data path required");std::ifstream input(argv[1]);check(bool(input),"fixture data opens");
        const J data=J::parse(input);check(data.at("version")==2&&data.at("cases").size()==294,"exact frozen294 composed export schema");
        std::size_t index=0;
        for(const auto& c:data.at("cases")){diagnostic_case=c.at("id").get<std::string>();for(bool observed:{false,true}){
            diagnostic_mode=observed?"observer":"ordinary";diagnostic_pc=0;Case run(c,observed,700000u+2u*index+(observed?1u:0u));run.run();}++index;}
        const auto& expected=data.at("expected");
        check(normal_runs==expected.at("normal_runs").get<std::size_t>()&&guard_runs==expected.at("guard_runs").get<std::size_t>()&&poison_runs==expected.at("poison_runs").get<std::size_t>(),"paired terminal totals match reviewed finite plan");
        check(post_source_gp_queries==expected.at("post_source_gp_queries").get<std::size_t>()&&post_source_fs0_queries==expected.at("post_source_fs0_queries").get<std::size_t>(),"paired endpoint inspectors have exact separately computed provider attempts");
        const auto expected_rows=expected.at("covered_PC_set").get<std::set<U>>();
        check(visited==expected_rows&&visited.size()==611,"all selected original source rows observed exactly");
        std::cout<<"PASS 294 cases / 588 paired invocations / "<<checks<<" checks / "<<visited.size()<<" selected rows / "<<post_source_gp_queries<<" post-source GP queries / "<<post_source_fs0_queries<<" post-source FS0 queries\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<diagnostic_case<<' '<<diagnostic_mode<<" pc="<<std::hex<<diagnostic_pc<<std::dec<<" inspector="<<diagnostic_detail<<" after "<<checks<<" checks: "<<e.what()<<'\n';return 1;}
    catch(...){std::cerr<<"FAIL nonstandard fixture exception\n";return 1;}
}
