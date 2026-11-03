#include "fc/candidate_native_leaf.hpp"
#include <array>

namespace fc {
namespace {
using U=std::uint32_t;
using Register=CandidateNativeRegister;
using Abi=CandidateNativeAbiState;
using Boundary=CandidateNativeCallBoundary;
struct Flags { bool carry{},zero{},sign{},overflow{}; };
U mask(unsigned width) { return width==8?0xFFu:width==16?0xFFFFu:0xFFFFFFFFu; }
Flags test_flags(U value,unsigned width=32) {
    value&=mask(width);return {false,value==0,(value&(U(1)<<(width-1)))!=0,false};
}
Flags sub_flags(U left,U right,unsigned width=32) {
    const U m=mask(width),top=U(1)<<(width-1);left&=m;right&=m;const U result=(left-right)&m;
    return {left<right,result==0,(result&top)!=0,((left^right)&(left^result)&top)!=0};
}
Flags add_flags(U left,U right,unsigned width=32) {
    const U m=mask(width),top=U(1)<<(width-1);left&=m;right&=m;const U result=(left+right)&m;
    return {std::uint64_t(left)+right>m,result==0,(result&top)!=0,((~(left^right))&(left^result)&top)!=0};
}
class Memory {
    Abi& abi;
    U read(U token,U count,bool stack) {
        const auto bytes=stack?abi.read_stack_bytes(token,count):abi.storage().read_bytes(token,count);
        if(bytes.size()!=count)throw UnsupportedCandidateNativeAbiPath("native leaf short integer operand");
        U value=0;for(U i=0;i<count;++i)value|=U(bytes[i])<<(8*i);return value;
    }
public:
    explicit Memory(Abi& state):abi(state){}
    U word(U token){return read(token,4,false);}
    U half(U token){return read(token,2,false);}
    U stack_word(U token){return read(token,4,true);}
};
void entered(const Boundary& call,Abi& abi) {
    (void)abi.primitive_context(call);
    if(abi.reg(Register::Esp).read()!=call.entry_esp)
        throw UnsupportedCandidateNativeAbiPath("native leaf ESP differs from issued CALL");
}
void virtual34(U instruction,Abi& abi,CandidateNativeLeafEffects& effects) {
    Memory m(abi);const U table=abi.reg(Register::Eax).read();
    const U target=m.word(table+0x34u); // implicit target read precedes CALL store
    const auto call=abi.begin_call(instruction,3);
    try {
        CandidateNativePrimitiveEntry entry(call,abi);
        const U result=effects.integer_virtual34_from_target(entry,table,target);
        abi.complete_opaque_call(call);abi.reg(Register::Eax)=result;
    } catch(...) { abi.fail_opaque_call(call);throw; }
}
} // namespace

void candidate_history_suppressed_with_abi_ordinary(const Boundary& call,Abi& abi,CandidateNativeLeafEffects& effects) {
    entered(call,abi);Memory m(abi);auto& eax=abi.reg(Register::Eax);auto& ecx=abi.reg(Register::Ecx);
    ecx=m.word(0x42508430u); //41B8AD90
    const bool zero=ecx.read()==0; //41B8AD96
    if(zero) { //41B8AD98 ->41B8ADA5
        eax=0u; //41B8ADA5
        abi.return_from_closed(call.return_eip,0);return; //41B8ADA7
    }
    eax=m.word(ecx.read()); //41B8AD9A
    virtual34(0x41B8AD9Cu,abi,effects); //41B8AD9C
    const bool result=eax.read()!=0; //41B8AD9F
    eax.write_masked(0xFFu,U(result)); //41B8ADA1
    abi.return_from_closed(call.return_eip,0); //41B8ADA4
}
void candidate_population_fast_gate_with_abi_ordinary(const Boundary& call,Abi& abi,CandidateNativeLeafEffects& effects) {
    entered(call,abi);Memory m(abi);auto& eax=abi.reg(Register::Eax);auto& ecx=abi.reg(Register::Ecx);
    ecx=m.word(0x42501CA4u); //413F6DB0
    const bool null_receiver=ecx.read()==0; //413F6DB6
    if(!null_receiver) { //413F6DB8 ->413F6DC6 when null
        eax=m.word(ecx.read()); //413F6DBA
        virtual34(0x413F6DBCu,abi,effects); //413F6DBC
        const bool zero=eax.read()==0; //413F6DBF
        if(!zero) { //413F6DC1
            eax=0u; //413F6DC3
            abi.return_from_closed(call.return_eip,0);return; //413F6DC5
        }
    }
    const bool global_zero=m.word(0x42241C4Cu)==0; //413F6DC6
    eax.write_masked(0xFFu,U(global_zero)); //413F6DCD
    abi.return_from_closed(call.return_eip,0); //413F6DD0
}
void candidate_entry_geometry_with_abi_ordinary(const Boundary& call,Abi& abi) {
    entered(call,abi);Memory m(abi);auto& eax=abi.reg(Register::Eax);auto& ecx=abi.reg(Register::Ecx);
    auto& edx=abi.reg(Register::Edx);auto& esp=abi.reg(Register::Esp);Flags flags{};U pc=0x413F45C0u;
    for(;;)switch(pc) {
    case 0x413F45C0: eax=ecx;pc=0x413F45C2;break; //MOV EAX,ECX
    case 0x413F45C2: ecx=m.word(ecx.read()+0xB0u);pc=0x413F45C8;break;
    case 0x413F45C8: flags=sub_flags(m.stack_word(esp.read()+8),1);pc=0x413F45CD;break;
    case 0x413F45CD: pc=flags.zero?0x413F45CFu:0x413F45DEu;break;
    case 0x413F45CF: edx=ecx;pc=0x413F45D1;break;
    case 0x413F45D1: edx=edx.read_masked(0x40u);flags=test_flags(edx.read());pc=0x413F45D4;break;
    case 0x413F45D4: pc=flags.zero?0x413F45DEu:0x413F45D6u;break;
    case 0x413F45D6: {const U left=eax.read();eax=left+0x60C0u;flags=add_flags(left,0x60C0u);pc=0x413F45DB;break;}
    case 0x413F45DB: abi.return_from_closed(call.return_eip,8);return;
    case 0x413F45DE: flags=test_flags(ecx.read_masked(0x20u),8);pc=0x413F45E1;break;
    case 0x413F45E1: pc=flags.zero?0x413F45E3u:0x413F45EBu;break;
    case 0x413F45E3: {const U left=eax.read();eax=left+0xC0u;flags=add_flags(left,0xC0u);pc=0x413F45E8;break;}
    case 0x413F45E8: abi.return_from_closed(call.return_eip,8);return;
    case 0x413F45EB: edx=m.stack_word(esp.read()+4);pc=0x413F45EF;break;
    case 0x413F45EF: flags=sub_flags(edx.read(),3);pc=0x413F45F2;break;
    case 0x413F45F2: pc=(!flags.carry&&!flags.zero)?0x413F45E3u:0x413F45F4u;break;
    case 0x413F45F4: pc=m.word(0x42074868u+edx.read()*4u);break; //same issued CALL; no extra word
    case 0x413F45FB: {const U left=eax.read();eax=left+0x30C0u;flags=add_flags(left,0x30C0u);pc=0x413F4600;break;}
    case 0x413F4600: abi.return_from_closed(call.return_eip,8);return;
    case 0x413F4603: flags=test_flags(ecx.read_masked(0xFFu),8);pc=0x413F4605;break;
    case 0x413F4605: pc=flags.sign?0x413F460Fu:0x413F4607u;break;
    case 0x413F4607: {const U left=eax.read();eax=left+0x18C0u;flags=add_flags(left,0x18C0u);pc=0x413F460C;break;}
    case 0x413F460C: abi.return_from_closed(call.return_eip,8);return;
    case 0x413F460F: {const U left=eax.read();eax=left+0x48C0u;flags=add_flags(left,0x48C0u);pc=0x413F4614;break;}
    case 0x413F4614: abi.return_from_closed(call.return_eip,8);return;
    default: throw UnsupportedCandidateNativeAbiPath("native geometry JMP leaves its closed source CFG");
    }
}

// The following full37-row body is rehomed from the frozen native Gen source.
void candidate_context_float_classification_with_abi_ordinary(const Boundary& call,Abi& abi) {
    entered(call,abi);Memory m(abi);
    auto& eax=abi.reg(Register::Eax);auto& ecx=abi.reg(Register::Ecx);auto& edx=abi.reg(Register::Edx);
    auto& edi=abi.reg(Register::Edi);auto& esi=abi.reg(Register::Esi);auto& esp=abi.reg(Register::Esp);auto& ebp=abi.reg(Register::Ebp);
    Flags flags{};
    edi=edi; //42026D1B
    abi.push_word(ebp.read()); //42026D1D
    ebp=esp; //42026D1E
    ecx=m.stack_word(ebp+8); //42026D20
    abi.push_word(esi.read()); //42026D23
    esi=0x7f80u; //42026D24
    eax=m.half(ecx+2); //42026D29
    edx=eax; //42026D2D
    {const U left=edx.read(),right=esi.read();const U result=left&right;flags=test_flags(result,32);edx=result;} //42026D2F
    flags=sub_flags((edx.read_masked(0xFFFFu)>>0),(esi.read_masked(0xFFFFu)>>0),16); //42026D31
    esi=abi.pop_word(); //42026D34
    if(!flags.zero)goto label_42026D4B; //42026D35
    flags=test_flags(((eax.read_masked(0x7Fu)>>0)&127u),8); //42026D37
    if(!flags.zero)goto label_42026D46; //42026D39
    flags=sub_flags(m.half(ecx),0u,16); //42026D3B
    if(!flags.zero)goto label_42026D46; //42026D3F
    {flags=test_flags(0u,32);eax=0u;} //42026D41
    {const U left=eax.read();const bool carry=flags.carry;flags=add_flags(left,1u,32);flags.carry=carry;eax=left+1u;} //42026D43
    ebp=abi.pop_word(); //42026D44
    abi.return_from_closed(call.return_eip,0u);return; //42026D45
label_42026D46:;
    abi.push_word(2u); //42026D46
    eax=abi.pop_word(); //42026D48
    ebp=abi.pop_word(); //42026D49
    abi.return_from_closed(call.return_eip,0u);return; //42026D4A
label_42026D4B:;
    flags=test_flags((eax.read_masked(0xFFFF7FFFu)&4294934527u),32); //42026D4B
    if(!flags.zero)goto label_42026D5C; //42026D50
    flags=sub_flags(m.half(ecx),0u,16); //42026D52
    if(!flags.zero)goto label_42026D5C; //42026D56
    {flags=test_flags(0u,32);eax=0u;} //42026D58
    ebp=abi.pop_word(); //42026D5A
    abi.return_from_closed(call.return_eip,0u);return; //42026D5B
label_42026D5C:;
    {flags=test_flags(0u,32);eax=0u;} //42026D5C
    flags=test_flags((edx.read_masked(0xFFFFu)>>0)&(edx.read_masked(0xFFFFu)>>0),16); //42026D5E
    eax.write_masked(0xFFu,(U(!flags.zero))<<0); //42026D61
    {const U left=eax.read(),right=2u;const U result=left-right;flags=sub_flags(left,right,32);eax=result;} //42026D64
    ebp=abi.pop_word(); //42026D67
    abi.return_from_closed(call.return_eip,0u);return; //42026D68
}

} // namespace fc
