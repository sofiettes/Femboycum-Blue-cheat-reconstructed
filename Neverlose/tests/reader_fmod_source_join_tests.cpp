#include "reader_fmod_source_join_fixture.hpp"
namespace reader_fmod_join {
std::vector<U> direct_calls(const Joined& j){std::vector<U> result;for(U site:j.callers)if(std::find(direct_sites.begin(),direct_sites.end(),site)!=direct_sites.end())result.push_back(site);return result;}
void route_for(Joined& j,U site){if(site<=0x413FF03E)j.configure_history(bits(180),2);else j.configure_geometry(bits(10),bits(10),site<=0x413FF29A);}
void cases(){
    {Joined j;j.configure_geometry(bits(10),bits(10),true);check(j.result()==0,"required real collector and geometry tie retain literal Reader zero");
        check(direct_calls(j)==std::vector<U>{0x413FF1DD,0x413FF29A,0x413FF42C,0x413FF4F7},"initial preference and geometry run through four exact issued Reader math CALLs");}
    {Joined j;j.configure_history(bits(180),2);check(j.result()==1&&j.f.e.get(::Effects::reason)==3,"actual Update and Reader opposite-history path retains raw remap and reason");
        check(direct_calls(j)==std::vector<U>{0x413FEF72,0x413FF03E,0x413FEE43}&&j.bounds_calls==5&&j.resource_calls==1,"source history path follows real Update/History/Bounds/Resource and both equal native traces");}
    {Joined j;j.configure_geometry();check(j.result()==0,"actual zero-action Update leads through geometric tie and final preference");
        check(direct_calls(j)==std::vector<U>{0x413FF42C,0x413FF4F7,0x413FF5CF,0x413FF68C},"later preference enters its two distinct direct recovered fmod calls");}
    check(reader_sites==std::set<U>(direct_sites.begin(),direct_sites.end()),"authored source corridors reach all nine Reader fmod callsites");
    check(reader_stores==std::set<U>(stores.begin(),stores.end()),"all ten distinct Reader parent numerical store origins execute across literal source corridors");
    for(U residue=0;residue<16;++residue){Joined j(0x6000+residue);j.configure_history(bits(180),2);check(j.result()==1&&j.f.e.get(::Effects::reason)==3,"real Update/history/math frames retain all16 caller stack residues");}
    for(U raw:{0xC3AF0000u,0xC20C0000u,0x420C0000u,0x43AF0000u}){Joined j;j.configure_history(raw,0x89ABCDEF);check(j.result()==0x89ABCDEF&&j.f.e.get(::Effects::reason)==2,"literal positive/negative wrapping and exact35 history boundary retain unnormalized selected DWORD");
        check(direct_calls(j)==std::vector<U>{0x413FEF72},"accepted direct metric stops before opposite source math");}
    {Joined j;j.configure_history(0x7FC12345,0x12345678);check(j.result()==0x12345678,"actual classifier zeros nonfinite history before real fmod source");
        const auto p=std::find(j.callers.begin(),j.callers.end(),0x413FEF72u);check(p!=j.callers.end()&&j.arguments[std::size_t(p-j.callers.begin())][0]==0,"nonfinite history publishes literal zero in physical binary64 formal");}
    {Joined j;j.configure_history(bits(180),2);const U moved=j.frame+0x800;
        j.on_check=[&](const Entry&,Phase& p,FpPhase&){if(j.last_site!=0x413FEF72)return;for(U n=0;n<0x220;++n)j.f.e.memory[moved+n]=j.f.e.memory.at(j.frame+n);p.gp[U(R::Esi)]=moved;};
        check(j.result()==1&&j.reader_outgoing==j.frame,"actual returned ESI redirects Reader locals independently from fixed outgoing ESP");
        check(j.publications.size()==3&&j.publications.front().token==moved+0xAC&&j.f.e.get(moved+0xAC)==bits(180),"first and later narrowed results use current returned ESI while epilogue follows copied current frame metadata");}
    {Joined j;j.configure_history(bits(180),2);j.on_check=[&](const Entry& e,Phase&,FpPhase&){if(j.last_site==0x413FEF72){const std::array<std::uint8_t,2> changed{0x7F,0x0B};e.native().storage.write_bytes(e.reg(R::Ebp).read()-0xA4,changed);}};
        check(j.result()==1,"current changed saved CW survives recovered math while exact integer-angle result stays literal");const auto cw=j.fp.read_field({Field::X87ControlWord,0},0,2);check((U(cw.bytes[0])|(U(cw.bytes[1])<<8))==0xB7F,"source restores actual mutated CW instead of a cached caller control word");}
    {Joined j;j.configure_geometry();j.on_check=[&](const Entry&,Phase&,FpPhase&){if(j.last_site==0x413FF42C)j.f.e.put(::Effects::entry+0x74,bits(5));};
        check(j.result()==1&&direct_calls(j)==std::vector<U>{0x413FF42C,0x413FF4F7},"actual native checker mutation controls fresh second geometry input and earlier return");}
    {Joined j;j.configure_geometry();j.on_check=[&](const Entry&,Phase&,FpPhase&){if(j.last_site==0x413FF42C){j.f.memory.short_at=::Effects::entry+0x74;j.f.memory.short_size=2;}};
        rejected([&]{j.run();},"later reached Reader input remains unavailable until after the first recovered geometry result");
        check(j.last_site==0x413FF42C&&j.publications.back().site==0x413FF431&&j.f.e.get(::Effects::reason)==4,"late input failure preserves actual first narrowing and reason prefix");}
    for(U site:direct_sites){Joined j;route_for(j,site);j.fail_site=site;rejected([&]{j.run();},"each actual Reader math primitive failure escapes its own real issued child");
        check(j.last_site==site&&j.f.e.get(0x42500800)==0x76543210,"native failure keeps exact external mutation and reached parent prefix");
        check(std::none_of(j.publications.begin(),j.publications.end(),[site](auto s){return s.site==site+5;}),"failed source child supplies no fabricated current parent narrowing");
        rejected([&]{(void)j.f.cpu.reg(R::Esp).read();},"failed actual math primitive poisons outer CPU");rejected([&]{(void)j.fp.read_field({Field::Mxcsr,0},0,4);},"failed actual math primitive poisons outer FP");rejected([&]{(void)j.f.flags.read(1);},"failed actual math primitive poisons outer conditions");}
    {Joined j;j.configure_geometry();j.on_check=[&](const Entry&,Phase&,FpPhase&){if(j.last_site==0x413FF68C)j.origins.missing=0x4204885A;};rejected([&]{j.run();},"last Reader source math rejects a genuinely missing child origin lazily");check(j.last_site==0x413FF68C&&j.publications.back().site==0x413FF5D4,"missing final origin retains all earlier numerical publications without final store");}
    for(U prefix=0;prefix<4;++prefix){Joined j;j.configure_history(bits(35),0x12345678);j.on_check=[&](const Entry&,Phase&,FpPhase&){if(j.last_site==0x413FEF72){j.f.memory.failed_write=j.frame+0xAC;j.f.memory.prefix=prefix;}};
        rejected([&]{j.run();},"partial current-ESI parent store rejects after complete recovered fmod child");const auto& store=j.publications.back();const auto value=bits(35);
        check(store.site==0x413FEF77,"failure occurs at the reached first Reader narrowing");for(U n=0;n<4;++n)check(j.f.e.memory.at(store.token+n)==(n<prefix?std::uint8_t(value>>(8*n)):store.memory[n]),"exact parent store byte prefix retained independently of FP commit");
        for(auto key:keys()){const auto actual=j.fp.read_field(key,0,width(key)),expected=store.before.fields[index(key)];check(actual.size==expected.size&&std::equal(actual.bytes.begin(),actual.bytes.begin()+actual.size,expected.bytes.begin()),"failed parent narrowing commits no FP field: rawST,TW,controls and code/data environment all retain exact pre-store state");}}
}
}
int main(){try{reader_fmod_join::cases();std::cout<<"Reader/fmod source joins: "<<reader_fmod_join::checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Reader/fmod join after "<<reader_fmod_join::checks<<": "<<e.what()<<'\n';return 1;}}
