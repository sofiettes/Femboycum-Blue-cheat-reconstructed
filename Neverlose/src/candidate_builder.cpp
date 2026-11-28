#include "fc/candidate_builder.hpp"
#include <bit>
#include <optional>

namespace fc {
namespace {
using U=std::uint32_t;
using Bytes=std::span<std::uint8_t>;
using ConstBytes=std::span<const std::uint8_t>;
std::int32_t signed_bits(U x) noexcept{return std::bit_cast<std::int32_t>(x);}
U count(U bytes) noexcept{return std::bit_cast<U>(signed_bits(bytes)>>4)*0xE9BD37A7u;}
U load(ConstBytes value) noexcept{return static_cast<U>(value[0])|static_cast<U>(value[1])<<8|static_cast<U>(value[2])<<16|static_cast<U>(value[3])<<24;}
void store(Bytes value,U x) noexcept{for(unsigned i=0;i<4;++i)value[i]=static_cast<std::uint8_t>(x>>(8*i));}

class Memory final:public CandidateStorageEffects {
public:
    CandidateBuilderEffects& effects;
    U arguments;
    Bytes args;
    CandidateBuilderWorkingFrame frame;
    Bytes data;
    std::optional<CandidateBuilderConstructorArguments> child;
    Memory(U token,Bytes arguments_bytes,CandidateBuilderWorkingFrame working,CandidateBuilderEffects& e)
        :effects(e),arguments(token),args(arguments_bytes),frame(working),
        data(reinterpret_cast<std::uint8_t*>(&working.storage),sizeof(working.storage)){}
    std::optional<Bytes> range(U token,U size,U base,Bytes value){
        const auto delta=token-base;
        if(delta<value.size()){
            if(size>value.size()-delta)throw UnsupportedCandidateBuilderPath("builder view crosses supplied live storage");
            return value.subspan(delta,size);
        }
        return std::nullopt;
    }
    std::optional<Bytes> local(U token,U size){
        if(auto value=range(token,size,frame.token,data))return value;
        if(auto value=range(token,size,arguments,args))return value;
        if(child)if(auto value=range(token,size,child->token,child->bytes))return value;
        return std::nullopt;
    }
    Bytes bind_bytes(U token,U size)override{
        if(auto value=local(token,size))return *value;
        auto value=effects.bind_bytes(token,size);
        if(value.size()!=size)throw UnsupportedCandidateBuilderPath("builder external byte view has the wrong extent");
        return value;
    }
    U word(U token){return load(bind_bytes(token,4));}
    std::uint8_t byte(U token){return bind_bytes(token,1)[0];}
    void put(U token,U x){store(bind_bytes(token,4),x);}
    void put_byte(U token,std::uint8_t x){bind_bytes(token,1)[0]=x;}
    U address(U offset)const{return frame.token+offset;}
    U get(U offset){return word(address(offset));}
    void set(U offset,U x){put(address(offset),x);}
    U arg(U i){return word(arguments+i*4u);}
    std::optional<ConstBytes> reference(U token){
        if(token-frame.token<data.size())return data.subspan(token-frame.token);
        if(token-arguments<args.size())return args.subspan(token-arguments);
        if(child&&token-child->token<child->bytes.size())return child->bytes.subspan(token-child->token);
        return std::nullopt;
    }
    U allocate_41da7b7c(U size)override{return effects.allocate_41da7b7c(size);}
    void copy_4200c9a0(U to,U from,U size)override{effects.copy_4200c9a0(to,from,size);}
    void dispose_41da7be5(U token,U size)override{effects.dispose_41da7be5(token,size);}
    void dispose_aligned_41da7bf3(U token,U size,U alignment)override{effects.dispose_aligned_41da7bf3(token,size,alignment);}
};

class Eligibility final:public CandidateEligibilityEffects {
    Memory& memory;
    CandidateEligibilityEffects& base;
public:
    Eligibility(Memory& m,CandidateEligibilityEffects& b):memory(m),base(b){}
    U global_word(U a)override{if(auto value=memory.local(a,4))return load(*value);return base.global_word(a);}
    U thread_epoch(U i)override{return base.thread_epoch(i);}
    U read_word(U object,U offset)override{if(auto value=memory.local(object+offset,4))return load(*value);return base.read_word(object,offset);}
    std::uint8_t read_byte(U object,U offset)override{if(auto value=memory.local(object+offset,1))return (*value)[0];return base.read_byte(object,offset);}
    void write_word(U object,U offset,U x)override{if(auto value=memory.local(object+offset,4))store(*value,x);else base.write_word(object,offset,x);}
    U process_environment()override{return base.process_environment();}
    std::uint8_t virtual278_al(U receiver,U table)override{return base.virtual278_al(receiver,table);}
    std::uint8_t virtual24_al(U receiver,U table)override{return base.virtual24_al(receiver,table);}
    U virtual28_raw(U receiver,U table)override{return base.virtual28_raw(receiver,table);}
    U virtual2c_raw(U receiver,U table)override{return base.virtual2c_raw(receiver,table);}
    U virtual34_raw(U receiver,U table)override{return base.virtual34_raw(receiver,table);}
    void format_41bc0660(Bytes a,Bytes b,Bytes c,Bytes d)override{base.format_41bc0660(a,b,c,d);}
    void copy_4200c9a0(U to,U from,U size)override{base.copy_4200c9a0(to,from,size);}
};
class Constructor final:public CandidateConstructorEffects {
    Memory& memory;
    CandidateConstructorEffects& base;
public:
    Constructor(Memory& m,CandidateConstructorEffects& b):memory(m),base(b){}
    Bytes bind_bytes(U token,U size)override{if(auto value=memory.local(token,size))return *value;return base.bind_bytes(token,size);}
    U allocate_41da7b7c(U size)override{return base.allocate_41da7b7c(size);}
    void copy_4200c9a0(U to,U from,U size)override{base.copy_4200c9a0(to,from,size);}
    void dispose_41da7be5(U token,U size)override{base.dispose_41da7be5(token,size);}
    void dispose_aligned_41da7bf3(U token,U size,U alignment)override{base.dispose_aligned_41da7bf3(token,size,alignment);}
    CandidateConstructorWorkingFrame working_frame(CandidateConstructorFrameSite site,U identity)override{return base.working_frame(site,identity);}
    CandidateResultRecord& candidate_record(U token)override{return base.candidate_record(token);}
    ConstBytes reference_bytes(U token)override{if(auto value=memory.reference(token))return *value;return base.reference_bytes(token);}
    U thread_epoch()override{return base.thread_epoch();}
    U index_virtual28(U receiver)override{return base.index_virtual28(receiver);}
    U context_41343b20(U index)override{return base.context_41343b20(index);}
    U history_413341e0_eax(U delta,U index)override{return base.history_413341e0_eax(delta,index);}
    U history_4135f0e0(U context,U index)override{return base.history_4135f0e0(context,index);}
    void format_41bc0660(Bytes a,Bytes b,Bytes c,Bytes d)override{base.format_41bc0660(a,b,c,d);}
    void collect_414b4220(U out,U actor,std::uint8_t mode,U b,U a,CandidateStorageEffects& storage)override{base.collect_414b4220(out,actor,mode,b,a,storage);}
    void collect_baseline_414b4220(U out,U actor,std::uint8_t mode,U b,U a,CandidateStorageEffects& storage,
        CandidateHistoryBaselineComponents& baseline)override{base.collect_baseline_414b4220(out,actor,mode,b,a,storage,baseline);}
};
class DispatchBindings final:public CandidateDispatchBindings {
    Memory& memory;
    CandidateDispatchBindings& base;
public:
    DispatchBindings(Memory& m,CandidateDispatchBindings& b):memory(m),base(b){}
    std::span<const std::uint8_t,16> context_bytes(U token)override{
        if(auto value=memory.local(token,16))return std::span<const std::uint8_t,16>{value->data(),16};
        return base.context_bytes(token);
    }
    CandidateResultRecord& candidate_record(U token)override{return base.candidate_record(token);}
    CandidateDispatchWorkerInputs worker_inputs(U candidate,U context)override{return base.worker_inputs(candidate,context);}
    U descriptor_token(CandidateDispatchDescriptor& descriptor)override{
        if(&descriptor!=&memory.frame.storage.dispatch)throw UnsupportedCandidateBuilderPath("builder dispatch descriptor lost actual subobject identity");
        return memory.address(0x10);
    }
    U stack_handle_base(U size,U count_value)override{return base.stack_handle_base(size,count_value);}
    std::span<std::uint8_t,4> handle_slot(U token)override{
        if(auto value=memory.local(token,4))return std::span<std::uint8_t,4>{value->data(),4};
        return base.handle_slot(token);
    }
};
class DispatchEffects final:public CandidateDispatchEffects {
    Memory& memory;
    CandidateDispatchEffects& base;
public:
    DispatchEffects(Memory& m,CandidateDispatchEffects& b):memory(m),base(b){}
    U pool_global_425008fc()override{if(auto value=memory.local(0x425008FCu,4))return load(*value);return base.pool_global_425008fc();}
    U read_word(U object,U offset)override{if(auto value=memory.local(object+offset,4))return load(*value);return base.read_word(object,offset);}
    void write_word(U object,U offset,U x)override{if(auto value=memory.local(object+offset,4))store(*value,x);else base.write_word(object,offset,x);}
    U pool_query_virtual1c(U pool,U table)override{return base.pool_query_virtual1c(pool,table);}
    void stack_probe_41da7e70(U size)override{base.stack_probe_41da7e70(size);}
    U allocate_41da7b7c(U size)override{return base.allocate_41da7b7c(size);}
    void pool_submit_virtual50(U pool,U table,U task,std::span<std::uint8_t,4> out,U zero,U eight)override{base.pool_submit_virtual50(pool,table,task,out,zero,eight);}
    void pool_submit_baseline_virtual50(U pool,U table,U task,std::span<std::uint8_t,4> out,U zero,U eight,
        CandidateDispatchBaselineClaim claim)override{base.pool_submit_baseline_virtual50(pool,table,task,out,zero,eight,claim);}
    void join_414ac330(U handle)override{base.join_414ac330(handle);}
    void release_virtual4(U handle,U table)override{base.release_virtual4(handle,table);}
};

void cache(Memory& memory,Eligibility& effects,U address){
    const auto old=memory.word(address);
    const auto epoch=effects.thread_epoch(memory.word(0x42518540u));
    if(signed_bits(old)>signed_bits(epoch))throw UnsupportedCandidateBuilderPath("builder enters an unreconstructed cold TLS initializer");
}
template<std::size_t N>void literal(Memory& memory,U offset,const char(&text)[N]){
    auto bytes=memory.bind_bytes(memory.address(offset),static_cast<U>(N));
    for(std::size_t i=0;i<N;++i)bytes[i]=static_cast<std::uint8_t>(text[i]);
}
void format_metadata(Memory& memory,Eligibility& effects){
    // Final exact bytes of the uninterrupted native XOR stores. Unwritten
    // data-local bytes retain their supplied seed and live aliases.
    constexpr std::array<U,8> key{0x64825B07u,0x23695A6Eu,0x671B4784u,0x6FCA658Fu,
        0x71051289u,0x680FAB6Cu,0x70D25146u,0xDE62C9CDu};
    for(U i=0;i<key.size();++i)memory.set(0x10+i*4u,key[i]);
    static constexpr char member[16]="m_pStudioHdr",format[16]="%s %s %s is 0\n";
    static constexpr char table[32]="DT_BaseAnimating",property[32]="m_hLightingOrigin";
    literal(memory,0x40,member);memory.set(0x58,memory.address(0x10));memory.set(0x5C,0);
    literal(memory,0x60,format);literal(memory,0x70,table);literal(memory,0x90,property);
    effects.format_41bc0660(memory.bind_bytes(memory.address(0x60),16),memory.bind_bytes(memory.address(0x40),16),
        memory.bind_bytes(memory.address(0x70),32),memory.bind_bytes(memory.address(0x90),32));
}
void read_page(Memory& memory){
    U sum=0;
    for(U offset:{0x270u,0x26Cu,0x30u,0x2E8u,0x2BCu,0x23Cu})sum+=memory.word(0x7FFE0000u+offset);
    for(U offset=0x274;offset<=0x2B0;offset+=4u){const auto packed=memory.word(0x7FFE0000u+offset);
        for(unsigned i=0;i<4;++i)sum+=(packed>>(8*i))&0xFFu;}
    (void)sum;
    // The supplied wrapper NOPs the post-MOV fold and changes41493FCF to EB.
    // Reads and this surviving literal store remain observable; equality is
    // no longer a working-package condition.
    memory.set(0x10,0x79A719u);
}
void guard_peb(Memory& memory,Eligibility& effects){
    const auto peb=effects.process_environment();
    U sum=memory.word(peb+0xA8);sum+=memory.word(peb+0xA4);sum+=memory.word(peb+0xB8);
    sum+=memory.word(peb+0xBC);sum+=memory.word(peb+0x64);memory.set(0x10,0x20);
    if(memory.get(0x10)!=sum)throw UnsupportedCandidateBuilderPath("builder PEB checksum reaches an opaque successor");
}
U compact(Memory& memory,U descriptor){
    auto scan=memory.word(descriptor),end=memory.word(descriptor+4u);
    if(scan==end)return (scan&0xFFFFFF00u)|static_cast<U>(scan!=memory.word(descriptor));
    U next=0;bool setup=true;
    for(;;){
        if(setup){next=scan+0x170u;memory.set(0x54,scan);memory.set(0x3C,next);}
        if(memory.byte(scan+0xCAu)!=0){
            auto tail=end;
            if(next!=end){memory.set(0xC,end);auto cursor=scan;
                do{const auto source=cursor+0x170u;move_candidate_storage_ordinary(cursor,source,memory);
                    end=memory.get(0xC);const auto after=cursor+0x2E0u;cursor=source;if(after==end)break;}while(true);
                descriptor=memory.arg(3);tail=memory.word(descriptor+4u);scan=memory.get(0x54);
            }
            destroy_candidate_storage_ordinary(tail-0x170u,memory);
            end=memory.word(descriptor+4u)-0x170u;memory.put(descriptor+4u,end);
            const bool done=scan==end;next=memory.get(0x3C);
            if(done)return (scan&0xFFFFFF00u)|static_cast<U>(scan!=memory.word(descriptor));
            setup=false;continue;
        }
        const auto flag=memory.byte(scan+0x1Bu);const auto output=memory.arg(5);
        memory.put_byte(output,static_cast<std::uint8_t>(memory.byte(output)|flag));
        if(memory.word(scan+4u)!=0&&memory.word(scan)!=0&&memory.byte(scan+0xC0u)!=0){
            end=memory.word(descriptor+4u);scan=next;
            if(scan==end)return (end&0xFFFFFF00u)|static_cast<U>(end!=memory.word(descriptor));
            setup=true;continue;
        }
        end=memory.word(descriptor+4u);auto tail=next;
        if(next!=end){memory.set(0xC,end);auto cursor=scan;
            do{const auto source=cursor+0x170u;move_candidate_storage_ordinary(cursor,source,memory);
                end=memory.get(0xC);const auto after=cursor+0x2E0u;cursor=source;if(after==end)break;}while(true);
            descriptor=memory.arg(3);tail=memory.word(descriptor+4u);scan=memory.get(0x54);
        }
        destroy_candidate_storage_ordinary(tail-0x170u,memory);
        end=memory.word(descriptor+4u)-0x170u;memory.put(descriptor+4u,end);
        if(scan==end)return (end&0xFFFFFF00u)|static_cast<U>(end!=memory.word(descriptor));
        setup=true;
    }
}
} // namespace

UnsupportedCandidateBuilderPath::UnsupportedCandidateBuilderPath(const char* reason):std::runtime_error(reason){}

U build_candidates_return_bits_ordinary(U arguments,CandidateBuilderComponents components,CandidateBuilderEffects& effects,
    CandidateHistoryBaselineComponents& baseline){
    auto args=effects.bind_bytes(arguments,28);
    if(args.size()!=28)throw UnsupportedCandidateBuilderPath("builder seven-DWORD arguments are unavailable");
    auto frame=effects.working_frame(arguments);
    if((frame.token&15u)!=0)throw UnsupportedCandidateBuilderPath("builder frame token is not native16-aligned");
    Memory memory(arguments,args,frame,effects);Eligibility eligibility(memory,components.eligibility);
    auto descriptor=memory.arg(3);auto begin=memory.word(descriptor),old_end=memory.word(descriptor+4u);
    if(begin!=old_end){auto cursor=begin;do{destroy_candidate_storage_ordinary(cursor,memory);cursor+=0x170u;}while(cursor!=old_end);
        descriptor=memory.arg(3);begin=memory.word(descriptor);memory.put(descriptor+4u,begin);
    }else descriptor=memory.arg(3);
    auto pointers=memory.arg(4);memory.set(0x10,160);
    if(count(memory.word(descriptor+8u)-begin)<=159u){reserve_candidate_storage_ordinary(descriptor,memory.address(0x10),memory);pointers=memory.arg(4);}
    memory.set(0x10,64);
    if(memory.word(pointers+8u)-memory.word(pointers)<=255u)
        reserve_candidate_pointer_storage_ordinary(memory.arg(4),memory.address(0x10),memory);
    const auto first=effects.cpuid_leaf(0x80000002u,0);const auto first_xor=first[2]^first[0];memory.set(0xC,first[3]);
    const auto second=effects.cpuid_leaf(0x80000003u,0);const auto checksum=second[3]^memory.get(0xC)^first_xor;
    memory.set(0x10,0x43303F7Bu);
    if(memory.get(0x10)!=checksum)throw UnsupportedCandidateBuilderPath("builder CPUID checksum reaches an opaque successor");
    auto index=0u;
    if(signed_bits(memory.word(memory.word(0x4223CA04u)+0x18))>0)for(;;){
        read_page(memory);guard_peb(memory,eligibility);++index;
        memory.set(0x10,effects.instruction_operand_word(0x414940A3u));
        const auto receiver=memory.get(0x10);const auto table=memory.word(receiver);memory.set(0xC,index);
        auto entity=effects.virtual_c(receiver,table,index);U selected=0;
        if(entity!=0){const auto entity_table=memory.word(entity);
            if(entity_table==0)throw UnsupportedCandidateBuilderPath("builder entity vtable enters an opaque successor");
            if(eligibility.virtual278_al(entity,entity_table)!=0){
                const auto queried=eligibility.virtual28_raw(entity+8u,memory.word(entity+8u));
                if(signed_bits(queried)<=0)throw UnsupportedCandidateBuilderPath("builder nonpositive entity index reaches an opaque successor");
                if(signed_bits(queried)>signed_bits(memory.word(memory.word(0x4223CA04u)+0x18)))
                    throw UnsupportedCandidateBuilderPath("builder entity index exceeds its fresh signed maximum");
                selected=entity;
            }
        }
        memory.set(0x38,selected);
        const auto eligible=candidate_eligibility_return_bits_baseline_ordinary(selected,eligibility,baseline.operands);index=memory.get(0xC);
        if((eligible&0xFFu)!=0){
            entity=memory.get(0x38);cache(memory,eligibility,0x424B03A8u);auto offset=memory.word(0x424F4AE8u);
            if(offset==0){format_metadata(memory,eligibility);offset=memory.word(0x424F4AE8u);}
            const auto cell=memory.word(entity+offset);
            if(cell!=0){const auto metadata=memory.word(cell);
                if(metadata!=0){memory.set(0x3C,memory.get(0x38));cache(memory,eligibility,0x424F46DCu);
                    const auto selector_offset=memory.word(0x424F4ABCu);const auto slots=memory.word(metadata+0xAC);
                    if(signed_bits(slots)>=signed_bits(memory.word(memory.get(0x3C)+selector_offset))){
                        auto actor=memory.get(0x38);bool allowed=true;
                        if(static_cast<std::uint8_t>(memory.arg(6))!=0){const auto object=effects.call_41615f60(actor);
                            const auto value=effects.virtual90(object,memory.word(object));
                            allowed=value!=0&&effects.call_41559570_al(value+0x8A0u)!=0;
                            if(allowed)actor=memory.get(0x38);
                        }
                        if(allowed){const auto owner=memory.word(0x424B004Cu);
                            const auto actual_index=eligibility.virtual28_raw(actor+8u,memory.word(actor+8u));
                            if(actual_index>=65u)throw UnsupportedCandidateBuilderPath("builder history index reaches an opaque successor");
                            update_candidate_history_ordinary(owner+actual_index*0x10940u+0x14u,memory.get(0x38),eligibility);
                            pointers=memory.arg(4);const auto position=memory.word(pointers+4u);
                            if(position==memory.word(pointers+8u)){
                                const auto call_frame=effects.pointer_insert_frame(0x41493DEDu,frame.token);
                                insert_candidate_entry_pointer_ordinary(pointers,position,memory.address(0x38),call_frame,memory);
                            }else{memory.put(position,memory.get(0x38));memory.put(pointers+4u,memory.word(pointers+4u)+4u);}
                            index=memory.get(0xC);
                        }
                    }
                }
            }
        }
        if(signed_bits(index)>=signed_bits(memory.word(memory.word(0x4223CA04u)+0x18)))break;
    }
    pointers=memory.arg(4);auto iterator=memory.word(pointers);const auto pointer_end=memory.word(pointers+4u);
    if(iterator==pointer_end)return 0;
    memory.set(0xC,static_cast<std::uint8_t>(memory.arg(6)));Constructor constructor(memory,components.constructor);U ordinal=0;
    do{
        memory.child=effects.constructor_arguments(0x41494823u,ordinal++,frame.token);
        memory.put(memory.child->token+24u,0);memory.put(memory.child->token+20u,memory.get(0xC));
        memory.put(memory.child->token+16u,memory.arg(3));memory.put(memory.child->token+12u,memory.arg(2));
        memory.put(memory.child->token+8u,memory.arg(1));memory.put(memory.child->token+4u,memory.arg(0));memory.put(memory.child->token,memory.word(iterator));
        construct_candidates_baseline_ordinary(memory.child->token,components.construction,constructor,baseline);iterator+=4u;
    }while(iterator!=pointer_end);
    descriptor=memory.arg(3);begin=memory.word(descriptor);const auto end=memory.word(descriptor+4u);
    if(begin==end)return 0;
    auto reference=memory.arg(2);memory.set(0x98,memory.word(reference+8u));reference=memory.arg(2);
    const auto xy=memory.bind_bytes(reference,8);const auto x=load(xy.first(4)),y=load(xy.subspan(4,4));
    memory.set(0x90,x);memory.set(0x94,y);memory.set(0x9C,memory.arg(0));
    memory.set(0x18,0);memory.set(0x1C,0);
    (void)std::atomic_ref<U>{frame.storage.dispatch.cursor}.exchange(0,std::memory_order_seq_cst);
    memory.set(0x10,0x414A2500u);memory.set(0x14,memory.address(0x90));
    DispatchBindings bindings(memory,components.dispatch_bindings);DispatchEffects dispatch_effects(memory,components.dispatch_effects);
    dispatch_candidates_baseline_ordinary(frame.storage.dispatch,begin,count(end-begin),bindings,dispatch_effects,baseline.operands);
    return compact(memory,descriptor);
}

} // namespace fc
