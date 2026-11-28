#include "fc/candidate_property_lookup_native.hpp"
#include <array>
#include <bit>
#ifndef FC_PROPERTY_LOOKUP_SOURCE_TRACE
#define FC_PROPERTY_LOOKUP_SOURCE_TRACE(va) ((void)0)
#endif
namespace fc {
namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
class PropertySource {
    CandidateNativeCallBoundary call;CandidateNativeAbiState& cpu;CandidateNativeConditionState& flags;
    U g(R r){return cpu.reg(r).read();}
    void set(R r,U value){cpu.define_register(r,value);}
    U word(U address,bool stack=false){
        const auto b=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(b.size()!=4)throw UnsupportedCandidateNativeAbiPath("property lookup consumed a short DWORD");
        U out=0;for(U i=0;i<4;++i)out|=U(b[i])<<(i*8u);return out;
    }
    void put(U address,U value){
        std::array<std::uint8_t,4> b{};for(U i=0;i<4;++i)b[i]=static_cast<std::uint8_t>(value>>(i*8u));
        cpu.storage().write_bytes(address,b);
    }
    void arithmetic(U left,U right,U out,bool addition){
        const bool carry=addition?W(left)+right>0xFFFFFFFFull:left<right;
        const bool overflow=addition?((~(left^right)&(left^out)&0x80000000u)!=0):(((left^right)&(left^out)&0x80000000u)!=0);
        const U value=(carry?CF:0)|(overflow?OF:0)|(out==0?ZF:0)|((out&0x80000000u)?SF:0)|
            (((left^right^out)&0x10u)?AF:0)|((std::popcount(out&0xFFu)%2==0)?PF:0);
        flags.apply({All,value,0});
    }
    void cmp(U left,U right){arithmetic(left,right,left-right,false);}
    void add(R r,U right){const U left=g(r),out=left+right;set(r,out);arithmetic(left,right,out,true);}
    void test(U value){flags.apply({All&~AF,(value==0?ZF:0)|((value&0x80000000u)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});}
    void zero(R r){set(r,0);test(0);}
    bool equal(){return flags.read(ZF)!=0;}
    void recurse(U site){const auto child_call=cpu.begin_call(site,5);PropertySource(child_call,cpu,flags).child();}
public:
    PropertySource(const CandidateNativeCallBoundary& c,CandidateNativeAbiState& s,CandidateNativeConditionState& f):call(c),cpu(s),flags(f){
        (void)cpu.primitive_context(call);
        if(g(R::Esp)!=call.entry_esp)throw UnsupportedCandidateNativeAbiPath("property lookup entry ESP differs from issued CALL");
    }
    void outer(){
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89800u);cpu.push_word(g(R::Ebp));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89801u);cpu.push_word(g(R::Ebx));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89802u);cpu.push_word(g(R::Edi));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89803u);cpu.push_word(g(R::Esi));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89804u);set(R::Edi,word(g(R::Ecx)));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89806u);set(R::Ebx,word(g(R::Ecx)+4u));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89809u);zero(R::Eax);
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B8980Bu);cmp(g(R::Edi),g(R::Ebx));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B8980Du);if(equal())goto outer_exit;
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B8980Fu);set(R::Esi,word(g(R::Esp)+0x18u,true));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89813u);set(R::Ebp,word(g(R::Esp)+0x14u,true));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89817u);goto outer_compare;
    outer_next:
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89820u);add(R::Edi,0x2Cu);
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89823u);cmp(g(R::Edi),g(R::Ebx));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89825u);if(equal())goto outer_miss;
    outer_compare:
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89827u);cmp(word(g(R::Edi)),g(R::Ebp));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89829u);if(!equal())goto outer_next;
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B8982Bu);cpu.push_word(word(g(R::Esp)+0x1Cu,true));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B8982Fu);cpu.push_word(g(R::Esi));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89830u);cpu.push_word(g(R::Edi));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89831u);recurse(0x41B89831u);
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89836u);add(R::Esp,0xCu);
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89839u);test(g(R::Eax));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B8983Bu);if(equal())goto outer_next;
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B8983Du);goto outer_exit;
    outer_miss:
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B8983Fu);zero(R::Eax);
    outer_exit:
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89841u);set(R::Esi,cpu.pop_word());
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89842u);set(R::Edi,cpu.pop_word());
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89843u);set(R::Ebx,cpu.pop_word());
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89844u);set(R::Ebp,cpu.pop_word());
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89845u);cpu.return_from_closed(call.return_eip,12);
    }
    void child(){
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89240u);cpu.push_word(g(R::Ebp));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89241u);cpu.push_word(g(R::Ebx));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89242u);cpu.push_word(g(R::Edi));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89243u);cpu.push_word(g(R::Esi));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89244u);set(R::Esi,word(g(R::Esp)+0x1Cu,true));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89248u);set(R::Ebp,word(g(R::Esp)+0x18u,true));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B8924Cu);set(R::Edx,word(g(R::Esp)+0x14u,true));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89250u);set(R::Eax,word(g(R::Edx)+0x10u));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89253u);set(R::Ecx,word(g(R::Edx)+0x14u));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89256u);cmp(g(R::Eax),g(R::Ecx));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89258u);if(equal())goto child_nested;
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B8925Au); // Architectural NOP, no address acquisition.
    leaf_compare:
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89260u);cmp(word(g(R::Eax)),g(R::Ebp));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89262u);if(equal())goto leaf_hit;
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89264u);add(R::Eax,8);
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89267u);cmp(g(R::Eax),g(R::Ecx));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89269u);if(!equal())goto leaf_compare;
    child_nested:
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B8926Bu);set(R::Edi,word(g(R::Edx)+0x1Cu));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B8926Eu);set(R::Ebx,word(g(R::Edx)+0x20u));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89271u);cmp(g(R::Edi),g(R::Ebx));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89273u);if(equal())goto child_miss;
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89275u); // Architectural NOP, no CS/address acquisition.
    nested_compare:
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89280u);cmp(word(g(R::Edi)+8u),g(R::Ebp));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89283u);if(equal())goto nested_hit;
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89285u);cpu.push_word(g(R::Esi));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89286u);cpu.push_word(g(R::Ebp));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89287u);cpu.push_word(g(R::Edi));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89288u);recurse(0x41B89288u);
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B8928Du);add(R::Esp,0xCu);
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89290u);test(g(R::Eax));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89292u);if(!equal())goto recursive_hit;
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89294u);add(R::Edi,0x2Cu);
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89297u);cmp(g(R::Edi),g(R::Ebx));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B89299u);if(!equal())goto nested_compare;
    child_miss:
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B8929Bu);zero(R::Ecx);
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B8929Du);goto child_exit;
    leaf_hit:
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B8929Fu);test(g(R::Esi));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892A1u);if(equal())goto leaf_offset;
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892A3u);set(R::Ecx,word(g(R::Eax)+4u));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892A6u);put(g(R::Esi),g(R::Ecx));
    leaf_offset:
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892A8u);set(R::Eax,word(g(R::Eax)+4u));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892ABu);set(R::Ecx,word(g(R::Eax)+0x2Cu));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892AEu);add(R::Ecx,word(g(R::Edx)+0xCu));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892B1u);goto child_exit;
    nested_hit:
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892B3u);test(g(R::Esi));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892B5u);if(equal())goto nested_offset;
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892B7u);set(R::Eax,word(g(R::Edi)+4u));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892BAu);put(g(R::Esi),g(R::Eax));
    nested_offset:
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892BCu);set(R::Ecx,word(g(R::Edi)+0xCu));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892BFu);set(R::Eax,word(g(R::Esp)+0x14u,true));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892C3u);add(R::Ecx,word(g(R::Eax)+0xCu));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892C6u);goto child_exit;
    recursive_hit:
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892C8u);set(R::Ecx,word(g(R::Esp)+0x14u,true));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892CCu);add(R::Eax,word(g(R::Ecx)+0xCu));
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892CFu);cpu.reg(R::Ecx)=cpu.reg(R::Eax);
    child_exit:
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892D1u);cpu.reg(R::Eax)=cpu.reg(R::Ecx);
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892D3u);set(R::Esi,cpu.pop_word());
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892D4u);set(R::Edi,cpu.pop_word());
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892D5u);set(R::Ebx,cpu.pop_word());
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892D6u);set(R::Ebp,cpu.pop_word());
        FC_PROPERTY_LOOKUP_SOURCE_TRACE(0x41B892D7u);cpu.return_from_closed(call.return_eip,0);
    }
};
}
void lookup_property_41b89800_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeConditionState& flags){PropertySource(call,cpu,flags).outer();}
void lookup_property_child_41b89240_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeConditionState& flags){PropertySource(call,cpu,flags).child();}
}
