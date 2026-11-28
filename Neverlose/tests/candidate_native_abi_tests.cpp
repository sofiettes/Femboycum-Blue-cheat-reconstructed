#include "fc/candidate_native_abi.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <iostream>
#include <map>
#include <optional>
#include <vector>

namespace {
using U = std::uint32_t;
using W = std::uint64_t;
using Register = fc::CandidateNativeRegister;
using Phase = fc::CandidateNativeCallPhase;
using Call = fc::CandidateNativeCallBoundary;
std::size_t checks{};
void check(bool yes, const char* why) { ++checks; if (!yes) throw std::runtime_error(why); }
template<class F> void unsupported(F&& function) {
    bool caught{};
    try { function(); } catch (const fc::UnsupportedCandidateNativeAbiPath&) { caught = true; }
    check(caught, "required explicit ABI unsupported failure");
}
struct Region { U token; std::vector<std::uint8_t> bytes; };
struct Backing final : fc::CandidateStorageEffects {
    std::vector<Region> regions{{0x1000, std::vector<std::uint8_t>(0x1000, 0xA5)},
        {0x5000, std::vector<std::uint8_t>(0x200, 0xB6)}};
    std::vector<std::pair<U,U>> binds;
    std::vector<std::pair<U,U>> directional_reads, directional_writes;
    std::optional<U> reject_write;
    bool reject_reads{}, short_directional_read{};
    U actual_copies{};
    std::span<std::uint8_t> bind_bytes(U token, U count) override {
        binds.emplace_back(token, count);
        for (auto& region : regions) {
            const W begin = token, end = begin + count;
            if (begin >= region.token && end <= W(region.token) + region.bytes.size())
                return {region.bytes.data() + (token - region.token), count};
        }
        throw std::runtime_error("missing authored backing");
    }
    std::span<const std::uint8_t> read_bytes(U token,U count) override {
        directional_reads.emplace_back(token,count);
        if(reject_reads)throw std::runtime_error("authored read override rejected access");
        const auto result=fc::CandidateStorageEffects::read_bytes(token,count);
        return short_directional_read&&!result.empty()?result.first(result.size()-1):result;
    }
    void write_bytes(U token,std::span<const std::uint8_t> value) override {
        directional_writes.emplace_back(token,static_cast<U>(value.size()));
        if(reject_write&&token==*reject_write)throw std::runtime_error("authored write override rejected access");
        fc::CandidateStorageEffects::write_bytes(token,value);
    }
    U allocate_41da7b7c(U) override { throw std::runtime_error("unexpected actual allocation"); }
    void copy_4200c9a0(U to,U from,U count) override {
        ++actual_copies;const auto source=bind_bytes(from,count),target=bind_bytes(to,count);
        std::memmove(target.data(),source.data(),count);
    }
    void dispose_41da7be5(U,U) override { throw std::runtime_error("unexpected actual disposal"); }
    void dispose_aligned_41da7bf3(U,U,U) override { throw std::runtime_error("unexpected aligned disposal"); }
    void put(U token, U value) { auto out = bind_bytes(token,4); std::memcpy(out.data(),&value,4); }
    U word(U token) { U value; const auto in=bind_bytes(token,4);std::memcpy(&value,in.data(),4);return value; }
};
using PhaseKey = std::pair<W,W>;
PhaseKey key(Phase phase) { return {phase.invocation,phase.ordinal}; }
struct Snapshot { std::vector<Region> regions; std::array<U,8> regs; U fs; };
struct Request { Phase phase; U token,count; };
struct Inputs final : fc::CandidateNativeAbiInputs {
    std::map<PhaseKey,Snapshot> snapshots;
    std::vector<Request> reads;
    std::vector<std::pair<Phase,Register>> registers;
    std::vector<Phase> heads;
    U entry_head_reads{};
    bool short_read{};
    std::optional<std::span<const std::uint8_t>> override_read;
    void capture(Phase phase, const Backing& backing, U returned_esp=0x1800,
        U bp=0x1900, U bx=0xABAB0011, U si=0xCDCD0022, U di=0xEFEF0033) {
        snapshots[key(phase)] = {backing.regions,{bx,si,di,bp,returned_esp,0xEAEAE001,0xECECE002,0xEDEDE003},0xFACE0000u+static_cast<U>(phase.ordinal)};
    }
    std::span<const std::uint8_t> stack_bytes_after_call(Phase phase,U token,U count) override {
        reads.push_back({phase,token,count});
        if(override_read)return *override_read;
        const auto& snapshot=snapshots.at(key(phase));
        for(const auto& region:snapshot.regions) {
            const W begin=token,end=begin+count;
            if(begin>=region.token&&end<=W(region.token)+region.bytes.size())
                return {region.bytes.data()+(token-region.token),short_read?count-1:count};
        }
        throw std::runtime_error("missing authored snapshot");
    }
    U register_after_call(Phase phase,Register reg) override {
        registers.emplace_back(phase,reg);return snapshots.at(key(phase)).regs[static_cast<std::size_t>(reg)];
    }
    U exception_chain_head_at_entry() override {++entry_head_reads;return 0x12345678;}
    U exception_chain_head_after_call(Phase phase) override {heads.push_back(phase);return snapshots.at(key(phase)).fs;}
};
std::array<std::uint8_t,4> encoded(U word) {
    return {static_cast<std::uint8_t>(word),static_cast<std::uint8_t>(word>>8),
        static_cast<std::uint8_t>(word>>16),static_cast<std::uint8_t>(word>>24)};
}
U read_word(fc::CandidateStorageEffects& storage,U token) {
    const auto bytes=storage.read_bytes(token,4);U value;std::memcpy(&value,bytes.data(),4);return value;
}
U decoded(std::span<const std::uint8_t> bytes) {
    U value;std::memcpy(&value,bytes.data(),sizeof(value));return value;
}
void put_word(fc::CandidateStorageEffects& storage,U token,U word) {const auto bytes=encoded(word);storage.write_bytes(token,bytes);}
fc::CandidateNativeStackBounds narrow() {return {0x1000,0x2000,"authored complete CPU-stack-address contract"};}

void whole_range_and_known_writes() {
    Backing backing;Inputs input;fc::CandidateNativeAbiState state(backing,narrow(),input,7);
    state.define_register(Register::Esp,0x1800);state.define_register(Register::Ebx,0x11112222);
    const auto call=state.begin_call(0x413432CC,5);
    check(call.entry_esp==0x17FC&&backing.word(0x17FC)==0x413432D1,"actual known CALL word and size");
    const auto context=state.primitive_context(call);
    check(&context.storage==&state.storage()&&input.reads.empty(),"actual backend sees the same checked backing at entry");
    check(read_word(context.storage,0x17FC)==0x413432D1,"entry read does not look ahead to future return bytes");
    backing.put(0x1F00,0x10203040);backing.put(0x17FC,0xDEADBEEF);
    input.capture(call.phase,backing,0x1820);state.complete_opaque_call(call);
    check(input.reads.empty()&&input.registers.empty(),"opaque normal return has no fabricated oldRET check or eager GP reads");
    check(read_word(state.storage(),0x1F00)==0x10203040,"above-return stack alias consumes actual return bytes");
    check(input.reads.size()==1&&input.reads[0].token==0x1F00&&input.reads[0].phase==call.phase,"whole actual envelope invalidation");
    check(read_word(state.storage(),0x17FC)==0xDEADBEEF,"old CALL word is uncertain too and may differ after a true opaque return");
    const auto before=input.reads.size();put_word(state.storage(),0x1500,0x55667788);
    check(read_word(state.storage(),0x1500)==0x55667788&&input.reads.size()==before,"write-only unknown destination needs no previous contents");
    check(read_word(state.storage(),0x5000)==0xB6B6B6B6&&input.reads.size()==before,"proved nonstack bytes remain live and unqueried");
    check(state.reg(Register::Esp).read()==0x1820,"actual returned physical ESP overrides typed cleanup assumptions");
}
void mixed_runs_zero_and_alias_materialization() {
    Backing backing;Inputs input;fc::CandidateNativeAbiState state(backing,narrow(),input,9);
    state.define_register(Register::Esp,0x1800);const auto call=state.begin_call(0x4146B5C2,3);
    for(U i=0;i<8;++i)backing.bind_bytes(0x1600+i,1)[0]=static_cast<std::uint8_t>(i+1);
    input.capture(call.phase,backing);state.complete_opaque_call(call);
    const std::array<std::uint8_t,2> known{0xAA,0xBB};state.storage().write_bytes(0x1602,known);
    const auto bytes=state.storage().read_bytes(0x1600,8);
    check(std::equal(bytes.begin(),bytes.end(),std::array<std::uint8_t,8>{1,2,0xAA,0xBB,5,6,7,8}.begin()),"mixed actual and source-written bytes share one backing");
    check(input.reads.size()==2&&input.reads[0].token==0x1600&&input.reads[0].count==2&&input.reads[1].token==0x1604&&input.reads[1].count==4,"only exact maximal unknown runs are requested");
    const auto consumed=input.reads.size(),bound=backing.binds.size();
    check(state.storage().read_bytes(0xFFFFFFFE,0).empty(),"zero load consumes no domain input");
    state.storage().write_bytes(0xFFFFFFFE,{});
    check(input.reads.size()==consumed&&backing.binds.size()==bound,"zero accesses do not bind backing");
    input.override_read=std::span<const std::uint8_t>(backing.bind_bytes(0x1700,4));
    backing.put(0x1700,0x44332211);
    check(read_word(state.storage(),0x1701)==0x44332211,"provider range overlapping destination is captured before materialization");
}
void deferred_register_snapshots_and_heads() {
    Backing backing;Inputs input;fc::CandidateNativeAbiState state(backing,narrow(),input,11);
    unsupported([&]{(void)state.reg(Register::Edi).read();});
    state.define_register(Register::Esp,0x1800);const auto call=state.begin_call(0x4146B5EA,6);
    input.capture(call.phase,backing,0x1840,0x1880,0x12340001,0x56780002,0x9ABC0003);state.complete_opaque_call(call);
    auto retained=state.reg(Register::Ebx);state.reg(Register::Edi)=state.reg(Register::Ebx);
    check(input.registers.empty(),"source MOV and retained snapshot copy deferred values without acquiring them");
    state.reg(Register::Ebx)=0x9999;
    check(retained.read()==0x12340001&&state.reg(Register::Edi).read()==0x12340001&&state.reg(Register::Ebx).read()==0x9999,"saved deferred snapshot survives later mutable register assignment");
    check(input.registers.size()==1&&input.registers[0].second==Register::Ebx,"copied value resolves its immutable original phase/register exactly once");
    state.reg(Register::Esi)=7;check(state.reg(Register::Esi).read()==7&&input.registers.size()==1,"source overwrite cancels an unused returnedGP dependency");
    state.push_word(state.reg(Register::Edi).read());
    check(backing.word(0x183C)==0x12340001&&state.reg(Register::Esp).read()==0x183C,"PUSH consumes actual returnedESP and captured GP in native order");
    check(state.pop_word()==0x12340001&&state.reg(Register::Esp).read()==0x1840,"POP reads the actual physical stack");
    check(state.exception_chain_head()==0xFACE0001&&input.entry_head_reads==0&&input.heads.size()==1,"first reached FS0 read after opaque call uses that phase");
    state.define_exception_chain_head(0x18A0);check(state.exception_chain_head()==0x18A0&&input.heads.size()==1,"known virtual FS0 installation owns its exact value");
    Backing entry;Inputs original;fc::CandidateNativeAbiState before(entry,narrow(),original,12);
    check(before.exception_chain_head()==0x12345678&&before.exception_chain_head()==0x12345678&&original.entry_head_reads==1,"initial FS0 is lazy actual input and cached");
}
void later_phases_and_dynamic_closed_return() {
    Backing backing;Inputs input;fc::CandidateNativeAbiState state(backing,narrow(),input,13);
    state.define_register(Register::Esp,0x1800);const auto outer=state.begin_call(0x4135F495,5);
    const auto first=state.begin_call(0x413432CC,5);backing.put(0x1500,0x11111111);input.capture(first.phase,backing,0x17F8);state.complete_opaque_call(first);
    check(read_word(state.storage(),0x1500)==0x11111111,"first phase actual bytes");
    state.reg(Register::Esp)=0x17F8;const auto second=state.begin_call(0x413432CC,5);
    backing.put(0x1500,0x22222222);backing.put(0x18FC,0xA1);backing.put(0x1900,0xB2);backing.put(0x1904,0xC3);backing.put(0x1908,0xD4);backing.put(0x190C,outer.return_eip);
    input.capture(second.phase,backing,0x17F8,0x1908);state.complete_opaque_call(second);
    check(first.phase.ordinal+1==second.phase.ordinal&&first.phase.invocation==second.phase.invocation,"same callsite has distinct monotonically identified phases");
    check(read_word(state.storage(),0x1500)==0x22222222&&input.reads.back().phase==second.phase,"later phase invalidates the same address again");
    state.reg(Register::Esp)=state.reg(Register::Ebp).read()-0xCu;
    state.reg(Register::Esi)=state.pop_word();state.reg(Register::Edi)=state.pop_word();state.reg(Register::Ebx)=state.pop_word();state.reg(Register::Ebp)=state.pop_word();
    state.return_from_closed(outer.return_eip,4);
    check(state.reg(Register::Esi).read()==0xA1&&state.reg(Register::Edi).read()==0xB2&&state.reg(Register::Ebx).read()==0xC3&&state.reg(Register::Ebp).read()==0xD4&&state.reg(Register::Esp).read()==0x1914,"closed epilogue POPs and RET derive from actual changed EBP rather than original saved frame");
}
void volatile_incoming_words_are_lazy_too() {
    Backing backing;Inputs input;fc::CandidateNativeAbiState state(backing,narrow(),input,15);
    state.define_register(Register::Esp,0x1800);const auto call=state.begin_call(0x4146B5C2,3);
    input.capture(call.phase,backing,0x1840);state.complete_opaque_call(call);
    auto retained=state.reg(Register::Eax);
    state.reg(Register::Eax)=0x12345678;state.reg(Register::Edx)=0x9ABCDEF0;
    check(input.registers.empty()&&state.reg(Register::Eax).read()==0x12345678&&state.reg(Register::Edx).read()==0x9ABCDEF0,
        "typed actual return assignments clear only their own slots without acquiring other GP data");
    // Source-equivalent PUSH ECX; PUSH ECX before a later MOV ECX. The proved
    // rounding fallback has this exact incoming-volatile consumption pattern.
    state.push_word(state.reg(Register::Ecx).read());state.push_word(state.reg(Register::Ecx).read());
    check(backing.word(0x183C)==0xECECE002&&backing.word(0x1838)==0xECECE002,
        "incoming volatile ECX is actual phase data at both prologue saves, never a zero seed");
    check(input.registers.size()==2&&input.registers[0].second==Register::Ecx&&input.registers[1].second==Register::Esp,
        "only consumed ECX and physical ESP are acquired; second PUSH reuses exact captured value");
    check(retained.read()==0xEAEAE001&&state.reg(Register::Eax).read()==0x12345678,
        "retained volatile snapshot survives the typed EAX result assignment");
    check(input.registers.size()==3&&input.registers.back().second==Register::Eax,
        "the old EAX phase is queried only when its retained value is consumed");
}
void missing_extents_coverage_and_failure() {
    Backing backing;Inputs input;fc::CandidateNativeAbiState state(backing,narrow(),input,17);
    state.define_register(Register::Esp,0x1800);const auto call=state.begin_call(0x41343483,5);
    backing.put(0x1400,0x10203040);input.capture(call.phase,backing);backing.put(0x1400,0xA5A5A5A5);state.complete_opaque_call(call);
    input.short_read=true;unsupported([&]{(void)read_word(state.storage(),0x1400);});
    check(backing.word(0x1400)==0xA5A5A5A5,"short actual input does not fabricate or partially publish destination bytes");
    input.short_read=false;check(read_word(state.storage(),0x1400)==0x10203040,"missing input can be reacquired at the same actual phase");
    state.reg(Register::Esp)=0x5004;const auto count=backing.binds.size();unsupported([&]{state.push_word(1);});
    check(backing.binds.size()==count,"dynamic stack redirect outside supplied envelope fails at its actual store");
    unsupported([&]{(void)state.read_stack_bytes(0x5000,4);});
    unsupported([&]{fc::CandidateNativeAbiState bad(backing,{0x1000,0x2000,{}},input,18);});
    Backing all;Inputs full;fc::CandidateNativeAbiState total(all,{0,W(1)<<32,{}},full,19);
    total.define_register(Register::Esp,0x5004);const auto opaque=total.begin_call(0x413432CC,5);full.capture(opaque.phase,all,0x5004);total.complete_opaque_call(opaque);
    check(read_word(total.storage(),0x5000)==0x413432D1&&full.reads.size()==1,"full address domain covers CPU stack redirected into an otherwise heap allocation");
    total.reg(Register::Esp)=0x1800;const auto failed=total.begin_call(0x4146B2C2,3);all.put(0x5010,0x76543210);total.fail_opaque_call(failed);
    check(all.word(0x5010)==0x76543210,"actual backing mutation survives opaque failure");
    unsupported([&]{(void)total.reg(Register::Esp).read();});
    unsupported([&]{(void)total.storage().read_bytes(0x5010,4);});
}
void retained_word_expiry() {
    Backing backing;Inputs input;
    std::unique_ptr<fc::CandidateNativeDeferredWord> known,deferred;
    {
        fc::CandidateNativeAbiState state(backing,narrow(),input,21);
        state.define_register(Register::Ebx,0x12345678);known=std::make_unique<fc::CandidateNativeDeferredWord>(state.reg(Register::Ebx));
        state.define_register(Register::Esp,0x1800);const auto call=state.begin_call(0x4146B5C2,3);
        input.capture(call.phase,backing);state.complete_opaque_call(call);
        deferred=std::make_unique<fc::CandidateNativeDeferredWord>(state.reg(Register::Ecx));
    }
    unsupported([&]{(void)known->read();});unsupported([&]{(void)deferred->read();});
    unsupported([&]{*known=7u;});unsupported([&]{*deferred=*known;});
    unsupported([&]{fc::CandidateNativeDeferredWord copied(*known);});
    check(input.registers.empty(),"expired known/deferred snapshots fail before touching disposed invocation or input references");
}
void checked_primitive_route_and_directional_overrides() {
    Backing backing;Inputs input;fc::CandidateNativeAbiState state(backing,narrow(),input,23);
    state.define_register(Register::Esp,0x1800);const auto previous=state.begin_call(0x4146B5C2,3);
    backing.put(0x1500,0x33445566);input.capture(previous.phase,backing);backing.put(0x1500,0xA5A5A5A5);state.complete_opaque_call(previous);
    unsupported([&]{state.storage().copy_4200c9a0(0x5000,0x1500,4);});
    unsupported([&]{(void)state.storage().allocate_41da7b7c(4);});
    unsupported([&]{state.storage().dispose_41da7be5(0x5000,4);});
    unsupported([&]{state.storage().dispose_aligned_41da7bf3(0x5000,4,16);});
    check(backing.actual_copies==0&&backing.word(0x5000)==0xB6B6B6B6&&input.reads.empty(),
        "legacy unchecked effects cannot copy stale stack data into a nonstack destination");
    const auto call=state.begin_call(0x4134E4A4,5);const auto actual_context=state.primitive_context(call);
    // Authored actual named primitive contract for this one four-byte effect.
    // No generic native memcpy body is implemented by the shared ABI layer.
    const auto captured=read_word(actual_context.storage,0x1500);put_word(actual_context.storage,0x5000,captured);
    input.capture(call.phase,backing);state.complete_opaque_call(call);
    check(backing.word(0x5000)==0x33445566&&backing.actual_copies==0&&input.reads.size()==1&&input.reads[0].phase==previous.phase,
        "explicit actual primitive reads current checked aliases rather than retaining original backing");
    const auto reads=backing.directional_reads.size(),inputs=input.reads.size();backing.reject_reads=true;
    put_word(state.storage(),0x1400,0x778899AA);
    check(backing.directional_reads.size()==reads&&input.reads.size()==inputs&&backing.word(0x1400)==0x778899AA,
        "completed source store honors backing setter without reading unknown destination");
    backing.reject_reads=false;const auto queries=input.reads.size();
    check(read_word(state.storage(),0x1400)==0x778899AA&&input.reads.size()==queries&&backing.directional_reads.size()==reads+1,
        "known source bytes honor backing directional read override");
    backing.reject_write=0x1404;bool rejected{};
    try{(void)state.storage().read_bytes(0x1400,8);}catch(const std::runtime_error&){rejected=true;}
    check(rejected&&backing.word(0x1400)==0x778899AA,"materialization setter throw preserves earlier completed source bytes");
    const auto attempts=input.reads.size();
    check(read_word(state.storage(),0x1400)==0x778899AA&&input.reads.size()==attempts,"failed later run does not discard earlier known state");
    backing.reject_write.reset();check(read_word(state.storage(),0x1404)==0xA5A5A5A5&&input.reads.size()==attempts+1,
        "uncompleted materialization run remains unknown and is reacquired");
    backing.reject_write=0x1410;const auto before_failed_store=input.reads.size();rejected=false;
    try{put_word(state.storage(),0x1410,0xDEADBEEF);}catch(const std::runtime_error&){rejected=true;}
    check(rejected&&input.reads.size()==before_failed_store&&backing.word(0x1410)==0xA5A5A5A5,
        "rejected source store neither reads unknown destination nor marks an uncompleted write known");
    backing.reject_write.reset();check(read_word(state.storage(),0x1410)==0xA5A5A5A5&&input.reads.size()==before_failed_store+1,
        "actual bytes remain required after a source setter rejects its store");
    backing.short_directional_read=true;unsupported([&]{(void)state.storage().read_bytes(0x1400,4);});
}
void nested_completion_order_and_retained_phase() {
    Backing backing;Inputs input;fc::CandidateNativeAbiState state(backing,narrow(),input,29);
    state.define_register(Register::Esp,0x1800);
    const auto outer=state.begin_call(0x4146B5C2,3);
    const auto inner=state.begin_call(0x413432CC,5);
    backing.put(0x1650,0xBBBBBBBB);input.capture(inner.phase,backing,0x17FC,0x18B0,0xBBBB0011);
    state.complete_opaque_call(inner);
    auto retained_inner=state.reg(Register::Ebx);
    check(input.registers.empty(),"retained inner-phase GP stays unqueried before outer completion");
    backing.put(0x1650,0xAAAAAAAA);input.capture(outer.phase,backing,0x1800,0x18A0,0xAAAA0022);
    state.complete_opaque_call(outer);
    check(outer.phase.ordinal==1&&inner.phase.ordinal==2,"nested entry ordinals follow actual CALL issue order");
    check(retained_inner.read()==0xBBBB0011&&input.registers.size()==1&&input.registers[0].first==inner.phase,
        "first late query of retained inner GP still consumes its immutable inner-return phase");
    check(state.reg(Register::Ebx).read()==0xAAAA0022&&input.registers.back().first==outer.phase,
        "current GP phase follows latest completion even when its ordinal is smaller");
    check(read_word(state.storage(),0x1650)==0xAAAAAAAA&&input.reads.back().phase==outer.phase,
        "current stack bytes follow outer normal return rather than maximum issued ordinal");
    check(state.exception_chain_head()==0xFACE0001&&input.heads.back()==outer.phase,
        "current virtualFS0 uses the last completed outer phase");
    const auto next=state.begin_call(0x4146B5C2,3);
    check(next.phase.ordinal==3&&next.pre_call_esp==0x1800&&input.registers.back().first==outer.phase&&input.registers.back().second==Register::Esp,
        "next CALL gets ordinal3 and consumes actual ESP from latest completion phase");
    check(retained_inner.read()==0xBBBB0011&&std::count_if(input.registers.begin(),input.registers.end(),
        [&](const auto& request){return request.first==inner.phase&&request.second==Register::Ebx;})==1,
        "retained phase capture remains stable and cached across a later issued call");
}
void partial_unbound_and_known_source_words() {
    Backing backing; Inputs input;
    fc::CandidateNativeAbiState state(backing,narrow(),input,31);
    auto& eax=state.reg(Register::Eax);
    eax.write_masked(0xFF,0xDEADBEEF);
    check(eax.read_masked(0xFF)==0xEF&&input.registers.empty(),
        "AL write defines only its captured low byte without acquiring high bits");
    check(eax.read_masked(0)==0,"zero bit consumption requires no unbound data");
    unsupported([&]{(void)eax.read_masked(0x100);});
    unsupported([&]{(void)eax.read();});
    eax.write_masked(0xFF00,0xAB00);
    check(eax.read_masked(0xFFFF)==0xABEF,"AH write preserves the separately known AL byte");
    unsupported([&]{(void)eax.read();});
    eax.write_masked(0xFFFF0000,0x12340000);
    check(eax.read()==0x1234ABEF&&input.registers.empty(),
        "separate source writes define a complete word without any entry seed");
    eax=0x11223344;
    eax.write_masked(0xFF00,0xFFFFAAFF);
    check(eax.read()==0x1122AA44,"AH update ignores input bits outside the write mask");
    eax.write_masked(0xA5A50000,0xFFFFFFFF);
    check(eax.read()==0xB5A7AA44,"noncontiguous write mask preserves every unselected known bit");
    check(eax.read_masked(0xFFFF0000)==0xB5A70000,"masked read retains original bit positions");
    eax.write_masked(0,0xFFFFFFFF);
    check(eax.read()==0xB5A7AA44,"zero mask neither defines nor overwrites source bits");
}
void typed_al_and_deferred_high_snapshot() {
    Backing backing; Inputs input;
    fc::CandidateNativeAbiState state(backing,narrow(),input,33);
    state.define_register(Register::Esp,0x1800);
    const auto call=state.begin_call(0x4135F3CE,6);
    input.capture(call.phase,backing);
    input.snapshots.at(key(call.phase)).regs[static_cast<std::size_t>(Register::Eax)]=0xA1B2C301;
    state.complete_opaque_call(call);
    auto& eax=state.reg(Register::Eax);
    eax.write_masked(0xFF,1); // actual typed AL result, after opaque completion
    auto retained=eax;
    state.reg(Register::Edx)=eax; // MOV preserves pending high bits and typed AL
    check(eax.read_masked(0xFF)==1&&input.registers.empty(),
        "TEST AL after actual actor278 return needs no full returned EAX input");
    eax.write_masked(0xFF,0);
    check(retained.read_masked(0xFF)==1&&eax.read_masked(0xFF)==0&&input.registers.empty(),
        "retained AL snapshot survives a later source AL overwrite");
    state.reg(Register::Edx).write_masked(0xFF00,0x7700);
    check(state.reg(Register::Edx).read()==0xA1B27701,
        "MOV plus AH source update combines with the original returned high bits");
    check(input.registers.size()==1&&input.registers[0].first==call.phase&&input.registers[0].second==Register::Eax,
        "first consumed unknown bit acquires exactly the original phase and source register");
    check(eax.read()==0xA1B2C300&&retained.read()==0xA1B2C301&&input.registers.size()==1,
        "overlays stay independent while copies share one actual full-register capture");
}
void partial_phase_changes_and_full_overwrites() {
    Backing backing; Inputs input;
    fc::CandidateNativeAbiState state(backing,narrow(),input,35);
    state.define_register(Register::Esp,0x1800);
    const auto first=state.begin_call(0x4135F3CE,6);
    input.capture(first.phase,backing);
    input.snapshots.at(key(first.phase)).regs[static_cast<std::size_t>(Register::Eax)]=0x11112233;
    state.complete_opaque_call(first);
    state.reg(Register::Eax).write_masked(0xFF,0x44);
    auto retained=state.reg(Register::Eax);
    state.reg(Register::Esp)=0x1800;
    const auto second=state.begin_call(0x4135F3E5,3);
    input.capture(second.phase,backing);
    input.snapshots.at(key(second.phase)).regs[static_cast<std::size_t>(Register::Eax)]=0xAAAABBCC;
    state.complete_opaque_call(second);
    check(state.reg(Register::Eax).read_masked(0xFF)==0xCC&&input.registers.size()==1&&
        input.registers[0].first==second.phase,
        "next opaque completion discards prior known AL instead of preserving it");
    state.reg(Register::Eax).write_masked(0xFFFF,0x7788);
    check(state.reg(Register::Eax).read()==0xAAAA7788&&input.registers.size()==1,
        "source AX update preserves the correct current captured upper half");
    check(retained.read()==0x11112244&&input.registers.size()==2&&input.registers.back().first==first.phase,
        "first late masked snapshot acquisition retains its earlier exact phase");
    state.reg(Register::Esp)=0x1800;
    const auto third=state.begin_call(0x4135F3CE,6);
    // No register snapshot is supplied for this phase. Full source definition
    // through partial writes must cancel the otherwise missing dependency.
    state.complete_opaque_call(third);
    state.reg(Register::Eax).write_masked(0xFFFF,0x3344);
    state.reg(Register::Eax).write_masked(0xFFFF0000,0x11220000);
    check(state.reg(Register::Eax).read()==0x11223344&&input.registers.size()==2,
        "complete coverage by partial writes cancels a missing full-register input");
    state.reg(Register::Ecx)=0x55667788;
    check(state.reg(Register::Ecx).read_masked(0xFF00)==0x7700&&input.registers.size()==2,
        "full assignment cancels all pending bits for a selected later read");
}
void partial_lifetime_poison_and_owner_guards() {
    Backing backing; Inputs input;
    std::unique_ptr<fc::CandidateNativeDeferredWord> held;
    {
        fc::CandidateNativeAbiState state(backing,narrow(),input,37);
        state.reg(Register::Eax).write_masked(0xFF,1);
        held=std::make_unique<fc::CandidateNativeDeferredWord>(state.reg(Register::Eax));
    }
    unsupported([&]{(void)held->read_masked(0xFF);});
    unsupported([&]{(void)held->read_masked(0);});
    unsupported([&]{held->write_masked(0,0);});
    unsupported([&]{held->write_masked(0xFF,2);});
    fc::CandidateNativeAbiState first(backing,narrow(),input,39);
    fc::CandidateNativeAbiState second(backing,narrow(),input,41);
    first.reg(Register::Eax).write_masked(0xFF,1);
    second.reg(Register::Eax).write_masked(0xFF,2);
    unsupported([&]{first.reg(Register::Eax)=second.reg(Register::Eax);});
    check(first.reg(Register::Eax).read_masked(0xFF)==1,
        "rejected cross-invocation MOV leaves destination bit knowledge unchanged");
    first.define_register(Register::Esp,0x1800);
    const auto call=first.begin_call(0x4135F3CE,6);
    first.fail_opaque_call(call);
    unsupported([&]{(void)first.reg(Register::Eax).read_masked(0xFF);});
    unsupported([&]{first.reg(Register::Eax).write_masked(0xFF,3);});
    check(input.registers.empty(),"expired or poisoned partial words never reach actual input provider");
}
void immutable_primitive_entry_words_and_live_storage() {
    Backing backing;Inputs input;fc::CandidateNativeAbiState state(backing,narrow(),input,43);
    state.define_register(Register::Esp,0x1800);
    const auto previous=state.begin_call(0x4146B5C2,3);
    input.capture(previous.phase,backing,0x1800);state.complete_opaque_call(previous);
    state.reg(Register::Eax).write_masked(0xFF,0x77);
    const auto call=state.begin_call(0x413432CC,5);
    const auto gp_before=input.registers.size();
    fc::CandidateNativePrimitiveEntry entry(call,state);
    check(input.registers.size()==gp_before,"primitive entry captures metadata without acquiring incoming words");
    check(entry.native().call.phase==call.phase && &entry.native().storage==&state.storage(),
        "primitive entry keeps the exact source CALL and checked shared storage");
    check(entry.reg(Register::Esp).read()==0x17FC&&entry.reg(Register::Eax).read_masked(0xFF)==0x77,
        "entry ESP includes actual CALL push and partial EAX keeps known source byte");
    state.reg(Register::Eax)=0x12345678;state.reg(Register::Ebx)=0x87654321;
    check(entry.reg(Register::Eax).read_masked(0xFF)==0x77&&input.registers.size()==gp_before,
        "later mutable source assignments cannot alter captured entry bits");
    check(entry.reg(Register::Eax).read()==0xEAEAE077&&entry.reg(Register::Ebx).read()==0xABAB0011,
        "captured high EAX and BX retain immutable previous return-phase metadata");
    check(input.registers.size()==gp_before+2&&input.registers[gp_before].first==previous.phase,
        "only actually consumed pending entry words acquire their original phase");
    check(decoded(entry.stack_bytes(call.entry_esp,4))==call.return_eip,"primitive sees its real stored CALL word");
    put_word(entry.native().storage,0x1500,0x11223344);
    check(read_word(state.storage(),0x1500)==0x11223344,"entry writes preserve the same live alias backing");
    unsupported([&]{(void)entry.stack_bytes(0x5000,4);});
    unsupported([&]{(void)entry.reg(static_cast<Register>(99));});
}
void primitive_entry_nested_calls_and_missing_words() {
    Backing backing;Inputs input;fc::CandidateNativeAbiState state(backing,narrow(),input,45);
    state.define_register(Register::Esp,0x1800);state.define_register(Register::Ecx,0xAABBCCDD);
    const auto outer=state.begin_call(0x4146B5C2,3);
    fc::CandidateNativePrimitiveEntry entry(outer,state);
    const auto inner=state.begin_call(0x413432CC,5);
    check(entry.native().call.phase==outer.phase&&entry.reg(Register::Ecx).read()==0xAABBCCDD,
        "outer immutable entry remains usable during a nested issued primitive");
    backing.put(0x1500,0x55667788);input.capture(inner.phase,backing,0x17FC);state.complete_opaque_call(inner);
    check(decoded(entry.stack_bytes(0x1500,4))==0x55667788&&input.reads.back().phase==inner.phase,
        "entry storage is live after nested return rather than an obsolete memory snapshot");
    check(entry.reg(Register::Ecx).read()==0xAABBCCDD,"nested completion does not replace incoming GP entry metadata");
    unsupported([&]{(void)entry.reg(Register::Edx).read();});
    check(input.registers.empty(),"unbound entry word has no zero seed or later phase fallback");
    // Do not retain an entry after its actual primitive returns. These snapshots
    // deliberately remain within the still-issued outer primitive's scope.
}
void primitive_entry_rejected_identity_expiry_and_poison() {
    Backing backing;Inputs input;
    fc::CandidateNativeAbiState state(backing,narrow(),input,47);
    state.define_register(Register::Esp,0x1800);const auto call=state.begin_call(0x413432CC,5);
    auto forged=call;forged.phase.ordinal+=1;
    const auto writes=backing.directional_writes.size();
    unsupported([&]{fc::CandidateNativePrimitiveEntry bad(forged,state);});
    check(input.registers.empty()&&backing.directional_writes.size()==writes,"forged primitive entry fails before data acquisition or storage effects");
    fc::CandidateNativePrimitiveEntry live(call,state);state.fail_opaque_call(call);
    unsupported([&]{(void)live.native();});
    unsupported([&]{(void)live.reg(Register::Esp);});
    unsupported([&]{(void)live.stack_bytes(0x1800,0);});
    std::unique_ptr<fc::CandidateNativePrimitiveEntry> expired;
    {
        fc::CandidateNativeAbiState owned(backing,narrow(),input,49);owned.define_register(Register::Esp,0x1800);
        const auto current=owned.begin_call(0x413432CC,5);expired=std::make_unique<fc::CandidateNativePrimitiveEntry>(current,owned);
    }
    unsupported([&]{(void)expired->native();});
    unsupported([&]{(void)expired->reg(Register::Eax);});
    unsupported([&]{(void)expired->stack_bytes(0x1800,0);});
    check(input.registers.empty(),"expired entry guards precede dangling ABI or checked-storage use");
}
} // namespace
int main() {
    static_assert(sizeof(void*)==4,"authored x86 ABI tests");
    try {
        whole_range_and_known_writes();mixed_runs_zero_and_alias_materialization();deferred_register_snapshots_and_heads();
        later_phases_and_dynamic_closed_return();volatile_incoming_words_are_lazy_too();missing_extents_coverage_and_failure();
        retained_word_expiry();checked_primitive_route_and_directional_overrides();
        nested_completion_order_and_retained_phase();
        partial_unbound_and_known_source_words();typed_al_and_deferred_high_snapshot();
        partial_phase_changes_and_full_overwrites();partial_lifetime_poison_and_owner_guards();
        immutable_primitive_entry_words_and_live_storage();primitive_entry_nested_calls_and_missing_words();
        primitive_entry_rejected_identity_expiry_and_poison();
        std::cout<<"candidate native ABI: "<<checks<<" checks passed\n";return 0;
    } catch(const std::exception& error) {std::cerr<<"after "<<checks<<": "<<error.what()<<'\n';return 1;}
}
