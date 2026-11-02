#include "fc/candidate_constructor.hpp"
#include "fc/candidate_history.hpp"
#include <array>
#include <bit>
#include <optional>

namespace fc {
namespace {
using U = std::uint32_t;
using Bytes = std::span<std::uint8_t>;
using ConstBytes = std::span<const std::uint8_t>;
std::int32_t signed_bits(U value) noexcept { return std::bit_cast<std::int32_t>(value); }
U raw(std::int32_t value) noexcept { return std::bit_cast<U>(value); }
U load(ConstBytes bytes) noexcept {
    return static_cast<U>(bytes[0]) | static_cast<U>(bytes[1]) << 8 |
        static_cast<U>(bytes[2]) << 16 | static_cast<U>(bytes[3]) << 24;
}
void store(Bytes bytes, U value) noexcept {
    for (unsigned i = 0; i < 4; ++i) bytes[i] = static_cast<std::uint8_t>(value >> (8 * i));
}
U candidate_count(U bytes) noexcept { return raw(signed_bits(bytes) >> 4) * 0xE9BD37A7u; }

class Memory final : public CandidateStorageEffects {
public:
    CandidateConstructorEffects& effects;
    CandidateStorageEffects& parent;
    Memory* local_parent;
    std::optional<CandidateConstructorWorkingFrame> frame;
    U arguments{};
    Bytes argument_bytes;
    Memory(CandidateConstructorEffects& e, CandidateStorageEffects& p, Memory* previous = nullptr)
        : effects(e), parent(p), local_parent(previous) {}
    void acquire(CandidateConstructorFrameSite site, U identity) {
        frame = effects.working_frame(site, identity);
    }
    std::optional<Bytes> local(U token, U size) {
        if (frame) {
            const auto delta = token - frame->token;
            if (delta < frame->bytes.size()) {
                if (size > frame->bytes.size() - delta)
                    throw UnsupportedCandidateConstructorPath("constructor view crosses its supplied data-local frame");
                return frame->bytes.subspan(delta, size);
            }
        }
        if (!argument_bytes.empty()) {
            const auto delta = token - arguments;
            if (delta < argument_bytes.size()) {
                if (size > argument_bytes.size() - delta)
                    throw UnsupportedCandidateConstructorPath("constructor view crosses its supplied argument block");
                return argument_bytes.subspan(delta, size);
            }
        }
        if (local_parent) return local_parent->local(token, size);
        return std::nullopt;
    }
    Bytes bind_bytes(U token, U size) override {
        if (auto value = local(token, size)) return *value;
        auto value = parent.bind_bytes(token, size);
        if (value.size() != size)
            throw UnsupportedCandidateConstructorPath("constructor external byte binding has the wrong extent");
        return value;
    }
    U word(U token) { return load(bind_bytes(token, 4)); }
    std::uint8_t byte(U token) { return bind_bytes(token, 1)[0]; }
    void put(U token, U value) { store(bind_bytes(token, 4), value); }
    void put_byte(U token, std::uint8_t value) { bind_bytes(token, 1)[0] = value; }
    void zero(U token, U size) { auto out = bind_bytes(token, size); for (auto& value : out) value = 0; }
    U address(U offset) const { return frame->token + offset; }
    U get(U offset) { return word(address(offset)); }
    void set(U offset, U value) { put(address(offset), value); }
    std::uint8_t get_byte(U offset) { return byte(address(offset)); }
    void set_byte(U offset, std::uint8_t value) { put_byte(address(offset), value); }
    U arg(U index) { return word(arguments + index * 4u); }
    std::span<const std::uint8_t> reference(U token) {
        if (frame && token - frame->token < frame->bytes.size())
            return frame->bytes.subspan(token - frame->token);
        if (!argument_bytes.empty() && token - arguments < argument_bytes.size())
            return argument_bytes.subspan(token - arguments);
        if (local_parent) return local_parent->reference(token);
        return effects.reference_bytes(token);
    }
    U allocate_41da7b7c(U bytes) override { return parent.allocate_41da7b7c(bytes); }
    void copy_4200c9a0(U to, U from, U size) override { parent.copy_4200c9a0(to, from, size); }
    void dispose_41da7be5(U allocation, U size) override { parent.dispose_41da7be5(allocation, size); }
    void dispose_aligned_41da7bf3(U allocation, U size, U alignment) override {
        parent.dispose_aligned_41da7bf3(allocation, size, alignment);
    }
};

void cache(Memory& memory, U epoch, bool thread_first) {
    U cached, current;
    if (thread_first) { current = memory.effects.thread_epoch(); cached = memory.word(epoch); }
    else { cached = memory.word(epoch); current = memory.effects.thread_epoch(); }
    if (signed_bits(cached) > signed_bits(current))
        throw UnsupportedCandidateConstructorPath("constructor enters an unreconstructed cold TLS initializer");
}
template<std::size_t Size>
void literal(Memory& memory, U offset, const char (&value)[Size]) {
    auto bytes = memory.bind_bytes(memory.address(offset), static_cast<U>(Size));
    for (std::size_t i = 0; i < Size; ++i) bytes[i] = static_cast<std::uint8_t>(value[i]);
}
void decoded_format(Memory& memory, bool record, U target = 0) {
    // Exact final initialized bytes of the proved XOR decoder. No callback or
    // fallible acquisition occurs between its literal stores. Unwritten local
    // bytes retain the supplied seed. These are derived data, not guessed names.
    static constexpr std::array<U, 8> key{0x64825B07u,0x23695A6Eu,0x671B4784u,0x6FCA658Fu,
        0x71051289u,0x680FAB6Cu,0x70D25146u,0xDE62C9CDu};
    const U key_offset = record ? 0u : 0x10u;
    for (U i = 0; i < key.size(); ++i) memory.set(key_offset + i * 4u, key[i]);
    static constexpr char format[16] = "%s %s %s is 0\n";
    static constexpr char member[16] = "m_pStudioHdr";
    static constexpr char table[32] = "DT_BaseAnimating";
    static constexpr char property[32] = "m_hLightingOrigin";
    if (record) {
        memory.set(0x28, target); memory.set(0x2C, target + 0x13Cu);
        literal(memory, 0x30, member); memory.set(0x40, memory.address(0)); memory.set(0x44, 0);
        literal(memory, 0x50, format); literal(memory, 0x60, table); literal(memory, 0x90, property);
        memory.effects.format_41bc0660(memory.bind_bytes(memory.address(0x50),16),
            memory.bind_bytes(memory.address(0x30),16), memory.bind_bytes(memory.address(0x60),32),
            memory.bind_bytes(memory.address(0x90),32));
    } else {
        literal(memory, 0x40, member); memory.set(0x58, memory.address(0x10)); memory.set(0x5C, 0);
        literal(memory, 0x60, format); literal(memory, 0x70, table); literal(memory, 0x90, property);
        memory.effects.format_41bc0660(memory.bind_bytes(memory.address(0x60),16),
            memory.bind_bytes(memory.address(0x40),16), memory.bind_bytes(memory.address(0x70),32),
            memory.bind_bytes(memory.address(0x90),32));
    }
}

U initialize(U target, U actor, CandidateConstructorEffects& effects, CandidateStorageEffects& parent, Memory* previous) {
    Memory memory(effects, parent, previous);
    memory.acquire(CandidateConstructorFrameSite::RecordInitialization, target);
    memory.put(target, actor);
    memory.zero(target + 4u,16); memory.put(target + 0x18u,0); memory.put(target + 0x14u,0);
    memory.put_byte(target + 0x1Cu,1); memory.put_byte(target + 0x1Du,0); memory.put_byte(target + 0x1Eu,0);
    memory.zero(target + 0x20u,16); memory.zero(target + 0x30u,16); memory.zero(target + 0x40u,16);
    memory.put(target + 0x50u,100); memory.put_byte(target + 0xC0u,0); memory.zero(target + 0x54u,16);
    memory.put(target + 0x68u,0); memory.put(target + 0x64u,0); memory.zero(target + 0xC8u,16);
    memory.put(target + 0xD8u,0xFFFFFFFFu);
    for (U offset : {0x13Cu,0x14Cu,0x15Cu,0x129u,0x11Cu,0x10Cu,0xFCu,0xECu,0xDCu})
        memory.zero(target + offset,16);
    if (actor == 0) return target;
    U nested = target + 0x13Cu;
    cache(memory,0x424B03A8u,false);
    auto offset = memory.word(0x424F4AE8u);
    if (offset == 0) {
        decoded_format(memory,true,target);
        offset = memory.word(0x424F4AE8u); target = memory.get(0x28); nested = memory.get(0x2C);
    }
    const auto cell = memory.word(actor + offset);
    if (cell == 0) { memory.put(target,0); return target; }
    const auto metadata = memory.word(cell);
    if (metadata == 0) { memory.put(target,0); return target; }
    memory.set(0x4C,memory.word(target));
    cache(memory,0x424F46DCu,false);
    const auto selector_offset = memory.word(0x424F4ABCu);
    const auto count = memory.word(metadata + 0xACu);
    const auto selected_actor = memory.get(0x4C);
    const auto selector = memory.word(selected_actor + selector_offset);
    if (signed_bits(count) < signed_bits(selector)) { memory.put(target,0); return target; }
    memory.set(0x2C,nested); memory.set(0x28,target);
    const auto index_actor = memory.word(target);
    const auto index = effects.index_virtual28(index_actor + 8u);
    target = memory.get(0x28); memory.put(target + 0x4Cu,index);
    const auto property_actor = memory.word(target);
    cache(memory,0x424B1C7Cu,false);
    const auto property_offset = memory.word(0x424F4A88u);
    const auto value = memory.word(property_actor + property_offset);
    memory.put(target + 0x50u,signed_bits(value) >= 2 ? value : 1u);
    return target;
}

void release(U begin, U bytes, CandidateStorageEffects& memory) {
    if (bytes >= 0x1000u) {
        const auto original = load(memory.bind_bytes(begin - 4u,4));
        if (begin - 4u - original >= 0x20u)
            throw UnsupportedCandidateConstructorPath("constructor allocation-header check reaches a terminal path");
        bytes += 0x23u; begin = original;
    }
    memory.dispose_41da7be5(begin,bytes);
}

U append(U descriptor, U position, U actor_pointer, CandidateConstructorEffects& effects,
    CandidateStorageEffects& parent, Memory* previous) {
    Memory memory(effects,parent,previous);
    const auto old_begin = memory.word(descriptor);
    const auto old_size = candidate_count(memory.word(descriptor + 4u) - old_begin);
    const auto new_size = old_size + 1u;
    const auto old_capacity = candidate_count(memory.word(descriptor + 8u) - old_begin);
    const auto half = old_capacity >> 1;
    auto capacity = old_capacity + half;
    if (capacity <= new_size) capacity = new_size;
    if (old_capacity > 0xB21642u - half) capacity = 0xB21642u;
    if (capacity >= 0xB21643u)
        throw UnsupportedCandidateConstructorPath("candidate insertion capacity reaches its terminal length path");
    const auto position_index = candidate_count(position - old_begin);
    const auto byte_count = capacity * 0x170u;
    U allocation;
    if (capacity >= 12u) {
        const auto original = memory.allocate_41da7b7c(byte_count + 0x23u);
        allocation = (original + 0x23u) & 0xFFFFFFE0u; memory.put(allocation - 4u,original);
    } else if (capacity != 0) allocation = memory.allocate_41da7b7c(byte_count);
    else allocation = 0;
    const auto inserted = allocation + position_index * 0x170u;
    const auto following = inserted + 0x170u;
    const auto actor = memory.word(actor_pointer);
    initialize(inserted,actor,effects,memory,&memory);
    auto begin = memory.word(descriptor), end = memory.word(descriptor + 4u);
    if (end != position) {
        if (begin != position) {
            auto output = allocation;
            do {
                construct_candidate_storage_move_ordinary(output,begin,memory);
                output += 0x170u; begin += 0x170u;
            } while (begin != position);
            end = memory.word(descriptor + 4u);
        }
        auto source = position, output = following;
        if (end != source) do {
            construct_candidate_storage_move_ordinary(output,source,memory);
            output += 0x170u; source += 0x170u;
        } while (source != end);
        begin = memory.word(descriptor);
    } else {
        if (begin != position) {
            auto output = allocation;
            do {
                construct_candidate_storage_move_ordinary(output,begin,memory);
                output += 0x170u; begin += 0x170u;
            } while (begin != position);
            begin = memory.word(descriptor);
        } else begin = position;
    }
    if (begin != 0) {
        const auto end_snapshot = memory.word(descriptor + 4u);
        auto source = begin;
        if (source != end_snapshot) {
            do { destroy_candidate_storage_ordinary(source,memory); source += 0x170u; } while (source != end_snapshot);
            begin = memory.word(descriptor);
        }
        release(begin,memory.word(descriptor + 8u) - begin,memory);
    }
    memory.put(descriptor,allocation); memory.put(descriptor + 4u,allocation + new_size * 0x170u);
    memory.put(descriptor + 8u,allocation + byte_count);
    return inserted;
}

class Population final : public CandidatePopulationEffects {
    Memory& memory;
    CandidatePopulationEffects& base;
public:
    Population(Memory& m,CandidatePopulationEffects& b):memory(m),base(b){}
    U global_word(U address) override { if(auto x=memory.local(address,4))return load(*x);return base.global_word(address); }
    std::uint8_t global_byte(U address) override { if(auto x=memory.local(address,1))return (*x)[0];return base.global_byte(address); }
    U read_word(U object,U offset) override {if(auto x=memory.local(object+offset,4))return load(*x);return base.read_word(object,offset);}
    std::array<U,2> read_pair(U object,U offset) override {
        if(auto x=memory.local(object+offset,8))return {load(x->first(4)),load(x->subspan(4,4))};
        return base.read_pair(object,offset);
    }
    std::uint8_t read_byte(U object,U offset) override {if(auto x=memory.local(object+offset,1))return (*x)[0];return base.read_byte(object,offset);}
    std::array<U,4> read_history_quad4(U index) override {
        if(auto x=memory.local(0x42504EDCu+index*4u,16))return{load(x->subspan(0,4)),load(x->subspan(4,4)),load(x->subspan(8,4)),load(x->subspan(12,4))};
        return base.read_history_quad4(index);
    }
    std::array<U,2> view_angles_xy() override {
        if(auto x=memory.local(0x424AFD14u,8))return{load(x->first(4)),load(x->subspan(4,4))};
        return base.view_angles_xy();
    }
    U peb_object() override{return base.peb_object();}
    U integer_virtual34(U receiver) override{return base.integer_virtual34(receiver);}
    U float_virtual30_return_bits(U receiver) override{return base.float_virtual30_return_bits(receiver);}
    std::uint8_t condition_414f21d0_al() override{return base.condition_414f21d0_al();}
    U fallback_414f2d80_eax() override{return base.fallback_414f2d80_eax();}
    U context_41343b20(U index) override{return base.context_41343b20(index);}
    void direction_angles_41575170(const PointScalarBits3& direction,PointScalarBits3& out) override{base.direction_angles_41575170(direction,out);}
    U angle_metric_41573e80_return_bits(const std::array<U,2>& view,const PointScalarBits3& angles) override{return base.angle_metric_41573e80_return_bits(view,angles);}
};
} // namespace

UnsupportedCandidateConstructorPath::UnsupportedCandidateConstructorPath(const char* reason):std::runtime_error(reason){}

CandidateConstructorCollectionInputs CandidateConstructorEffects::collection_inputs_414b4220(U) {
    throw UnsupportedCandidateConstructorPath("default collector requires explicit frame and actual dependency bindings");
}

void CandidateConstructorEffects::collect_414b4220(U output, U actor, std::uint8_t mode,
    U local_b, U local_a, CandidateStorageEffects& storage) {
    const auto inputs = collection_inputs_414b4220(output);
    (void)collect_candidate_entries_ordinary(output, actor, mode, local_b, local_a,
        inputs.frame, storage, inputs.effects, inputs.history);
}

void CandidateConstructorEffects::collect_baseline_414b4220(U output,U actor,std::uint8_t mode,
    U local_b,U local_a,CandidateStorageEffects& storage,CandidateHistoryBaselineComponents& baseline) {
    const auto inputs=collection_inputs_414b4220(output);
    (void)collect_candidate_entries_baseline_ordinary(output,actor,mode,local_b,local_a,
        inputs.frame,storage,inputs.effects,inputs.history,baseline);
}

U initialize_candidate_record_ordinary(U record,U actor,CandidateConstructorEffects& effects) {
    return initialize(record,actor,effects,effects,nullptr);
}
U append_candidate_record_ordinary(U descriptor,U position,U actor_pointer,CandidateConstructorEffects& effects) {
    return append(descriptor,position,actor_pointer,effects,effects,nullptr);
}

namespace {
void construct(U arguments,CandidateConstructorComponents components,CandidateConstructorEffects& effects,
    CandidateHistoryBaselineComponents* baseline) {
    Memory memory(effects,effects);
    memory.arguments=arguments; memory.argument_bytes=effects.bind_bytes(arguments,28);
    if(memory.argument_bytes.size()!=28)throw UnsupportedCandidateConstructorPath("constructor seven-DWORD arguments are unavailable");
    memory.acquire(CandidateConstructorFrameSite::Construction,arguments);
    const auto original_actor=memory.arg(0);
    if(original_actor==0)return;
    cache(memory,0x424B03A8u,false);
    auto metadata_offset=memory.word(0x424F4AE8u);
    if(metadata_offset==0){decoded_format(memory,false);metadata_offset=memory.word(0x424F4AE8u);}
    const auto cell=memory.word(original_actor+metadata_offset);
    if(cell==0)return;
    auto metadata=memory.word(cell);if(metadata==0)return;
    auto actor=memory.arg(0);
    cache(memory,0x424F46DCu,false);
    const auto selected_offset=memory.word(0x424F4ABCu);
    const auto selector=memory.word(actor+selected_offset);
    if(signed_bits(memory.word(metadata+0xACu))<signed_bits(selector))return;
    metadata+=memory.word(metadata+0xB0u);
    if(signed_bits(memory.word(metadata+selector*12u+4u))<=0)return;
    auto index=effects.index_virtual28(actor+8u);
    if(index>=65u)throw UnsupportedCandidateConstructorPath("constructor actor index reaches its opaque branch");
    if(memory.byte(0x424B34C8u+index*72u)==0)return;
    const auto collect_mode=static_cast<std::uint8_t>(memory.arg(5));
    const auto collect_a=memory.arg(1),collect_b=memory.arg(2);
    if(baseline)effects.collect_baseline_414b4220(memory.address(0x10),actor,collect_mode,collect_b,collect_a,memory,*baseline);
    else effects.collect_414b4220(memory.address(0x10),actor,collect_mode,collect_b,collect_a,memory);
    auto end=memory.get(0x14);
    const auto pointer_bytes=end-memory.get(0x10);
    if(pointer_bytes!=0){
        const auto descriptor=memory.arg(4);
        const auto pointer_count=raw(signed_bits(pointer_bytes)>>2);
        const auto begin=memory.word(descriptor);
        const auto requested=candidate_count(memory.word(descriptor+4u)-begin)+pointer_count;
        memory.set(0x90,requested);
        const auto capacity=candidate_count(memory.word(descriptor+8u)-begin);
        memory.set(0xC,index);
        if(capacity<requested){
            if(requested>=0xB21643u)throw UnsupportedCandidateConstructorPath("constructor reserve reaches its terminal length path");
            reserve_candidate_storage_ordinary(memory.arg(4),memory.address(0x90),memory);
            index=memory.get(0xC);
        }
        memory.set(0x3C,memory.word(0x424B004Cu));
        if(index>=65u)throw UnsupportedCandidateConstructorPath("constructor history index reaches its opaque branch");
        const auto context=effects.context_41343b20(index);
        const auto history_index=memory.get(0xC);
        if(context!=0){
            const auto history=memory.word(memory.get(0x3C)+history_index*0x10940u+0x10930u);
            auto selected=memory.word(0x424B1C74u);selected+=memory.word(0x424F4B7Cu);
            if(signed_bits(selected)<=signed_bits(history))selected=history;
            const auto delta=selected-memory.word(context+0x4Cu);
            memory.set(0xC,context);
            const auto history_result=effects.history_413341e0_eax(delta,history_index);
            (void)effects.history_4135f0e0(memory.get(0xC),history_result);
        }
        const auto option=static_cast<std::uint8_t>(memory.arg(6));
        auto iterator=memory.get(0x10);end=memory.get(0x14);
        memory.set(0x3C,end-iterator);memory.set_byte(0x3B,static_cast<std::uint8_t>(option^1u));
        auto live_output=memory.arg(4);
        while(iterator!=end){
            bool select;
            if(static_cast<std::uint8_t>(memory.arg(5))!=0)select=memory.get_byte(0x3B)==1;
            else if(memory.get(0x3C)==4u||iterator==memory.get(0x10))select=true;
            else{
                const auto last=static_cast<std::uint8_t>(iterator==end-4u);
                select=static_cast<std::uint8_t>(last|memory.get_byte(0x3B))==1;
            }
            if(!select){iterator+=4u;continue;}
            memory.set(0xC,iterator);
            const auto output=live_output;
            auto record=memory.word(output+4u);
            if(record!=memory.word(output+8u)){
                initialize(record,memory.arg(0),effects,memory,&memory);
                const auto reloaded_output=memory.arg(4);record=memory.word(reloaded_output+4u);
                memory.put(reloaded_output+4u,record+0x170u);
            }else record=append(output,record,arguments,effects,memory,&memory);
            const auto node=memory.get(0xC);
            const auto is_position=memory.get(0x3C)==4u||node==memory.get(0x10)||node==memory.get(0x14)-4u;
            memory.put_byte(record+0x1Du,static_cast<std::uint8_t>(is_position));
            memory.put_byte(record+0x1Eu,static_cast<std::uint8_t>(memory.arg(6)));
            memory.put_byte(record+0x18u,static_cast<std::uint8_t>(memory.arg(5)));
            const auto local_b=memory.arg(2);const auto local_a=memory.arg(1);
            const auto reference_token=memory.arg(3);const auto entry=memory.word(node);
            auto& candidate=effects.candidate_record(record);
            const auto reference=memory.reference(reference_token);
            Population population(memory,components.population);
            if(baseline)populate_candidate_baseline_ordinary(candidate,entry,reference,local_a,local_b,
                components.math,population,baseline->operands);
            else populate_candidate_ordinary(candidate,entry,reference,local_a,local_b,components.math,population);
            end=memory.get(0x14);live_output=memory.arg(4);iterator=memory.get(0xC)+4u;
        }
        end=memory.get(0x10);
    }
    if(end!=0)release(end,memory.get(0x18)-end,memory);
}

} // namespace

void construct_candidates_ordinary(U arguments,CandidateConstructorComponents components,CandidateConstructorEffects& effects) {
    construct(arguments,components,effects,nullptr);
}

void construct_candidates_baseline_ordinary(U arguments,CandidateConstructorComponents components,
    CandidateConstructorEffects& effects,CandidateHistoryBaselineComponents& baseline) {
    construct(arguments,components,effects,&baseline);
}

} // namespace fc
