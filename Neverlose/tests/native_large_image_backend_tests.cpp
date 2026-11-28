#include "fc/candidate_native_fp_large_image.hpp"
#include "../src/candidate_native_fp_large_image_detail.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <vector>

namespace {
using U = std::uint32_t;
using Q = std::uint64_t;
using Field = fc::CandidateNativeFpField;
using Key = fc::CandidateNativeFpFieldKey;
using Bytes = fc::CandidateNativeFpBytes;
using Image = fc::CandidateNativeX87Image108;
using Effects = fc::CandidateNativeLargeFpEffects;
using Instruction = fc::CandidateNativeLargeFpInstruction;
using Op = fc::CandidateNativeLargeFpOpcode;
using Profile = fc::CandidateNativeLargeFpProcessorProfile;
using Backend = fc::CandidateNativeLargeFpSourceJoinBackend;
Q checks = 0;
void check(bool value, const char* label) { ++checks; if (!value) throw std::runtime_error(label); }
template<class Exception=fc::UnsupportedCandidateNativeAbiPath, class Function>
void rejected(Function&& function) {
    bool caught = false;
    try { function(); } catch (const Exception&) { caught = true; }
    check(caught,"expected explicit reached failure");
}
U key_id(Key key) { return (static_cast<U>(key.field)<<8) | key.index; }
Bytes bytes(U value, U count) {
    Bytes result{}; result.size = static_cast<std::uint8_t>(count);
    for (U i=0; i<count; ++i) result.bytes[i] = static_cast<std::uint8_t>(value>>(8u*i));
    return result;
}
U get(std::span<const std::uint8_t> data, std::size_t offset, U count) {
    U result = 0;
    for (U i=0; i<count; ++i) result |= U(data[offset+i])<<(8u*i);
    return result;
}
void put(Image& image, U offset, U count, U value) {
    for (U i=0; i<count; ++i) image[offset+i] = static_cast<std::uint8_t>(value>>(8u*i));
}
std::uint8_t digit(char value) {
    if (value >= '0' && value <= '9') return static_cast<std::uint8_t>(value-'0');
    if (value >= 'a' && value <= 'f') return static_cast<std::uint8_t>(value-'a'+10);
    throw std::runtime_error("invalid authored golden hex");
}
Bytes hex_bytes(std::string_view text) {
    check((text.size()&1u)==0 && text.size()<=32,"authored field hex extent");
    Bytes result{}; result.size = static_cast<std::uint8_t>(text.size()/2);
    for (std::size_t i=0; i<text.size()/2; ++i)
        result.bytes[i] = static_cast<std::uint8_t>((digit(text[i*2])<<4)|digit(text[i*2+1]));
    return result;
}
Image golden_image() {
    // Literal independent oracle: TOP3, physical canonical tags89E1, distinct
    // genuine reserved/environment bytes and all eight logical raw80 slots.
    constexpr std::string_view literal =
        "7e03a1a2c5d8b1b2e189c1c2785634125713abddefcdab896824d1d2"
        "88776655443322113412" "00000000000000000080"
        "01000000000000000000" "fffffffffffffffffe7f"
        "01000000000000c0ff7f" "00000000000000000000"
        "0000000000000080ff3f" "0000000000000080ff7f";
    check(literal.size()==216,"literal complete108 image");
    Image result{};
    for (std::size_t i=0; i<result.size(); ++i)
        result[i] = static_cast<std::uint8_t>((digit(literal[i*2])<<4)|digit(literal[i*2+1]));
    return result;
}
struct Missing final : std::runtime_error { Missing() : std::runtime_error("authored missing architectural input") {} };
struct View final : fc::CandidateNativeFpReadView {
    std::map<U,Bytes> fields;
    mutable std::vector<Key> reads;
    std::optional<Key> missing, short_field;
    void define(Key key, const Bytes& value) { fields[key_id(key)] = value; }
    Bytes read_field(Key key,U offset,U count) const override {
        reads.push_back(key);
        if (missing && *missing==key) throw Missing{};
        const auto found = fields.find(key_id(key));
        if (found==fields.end() || offset>found->second.size || count>static_cast<U>(found->second.size)-offset)
            throw Missing{};
        Bytes result{}; result.size = static_cast<std::uint8_t>(count);
        std::copy_n(found->second.bytes.begin()+offset,count,result.bytes.begin());
        if (short_field && *short_field==key) --result.size;
        return result;
    }
};
struct ForbiddenView final : fc::CandidateNativeFpReadView {
    mutable U calls = 0;
    Bytes read_field(Key,U,U) const override { ++calls; throw Missing{}; }
};
constexpr std::array<Key,16> saved_fields{{
    {Field::X87ControlWord,0},{Field::X87StatusWord,0},{Field::X87TagWord,0},
    {Field::X87PhysicalRegister,0},{Field::X87PhysicalRegister,1},
    {Field::X87PhysicalRegister,2},{Field::X87PhysicalRegister,3},
    {Field::X87PhysicalRegister,4},{Field::X87PhysicalRegister,5},
    {Field::X87PhysicalRegister,6},{Field::X87PhysicalRegister,7},
    {Field::X87Opcode,0},{Field::X87InstructionPointer,0},{Field::X87InstructionSelector,0},
    {Field::X87DataPointer,0},{Field::X87DataSelector,0}}};
View literal_view() {
    View view;
    view.define({Field::X87ControlWord,0},bytes(0x037E,2));
    view.define({Field::X87StatusWord,0},bytes(0xD8C5,2));
    view.define({Field::X87TagWord,0},bytes(0x92D8,2));
    constexpr std::array<std::string_view,8> physical{
        "00000000000000000000","0000000000000080ff3f","0000000000000080ff7f",
        "88776655443322113412","00000000000000000080","01000000000000000000",
        "fffffffffffffffffe7f","01000000000000c0ff7f"};
    for (U p=0; p<8; ++p) view.define({Field::X87PhysicalRegister,static_cast<std::uint8_t>(p)},hex_bytes(physical[p]));
    view.define({Field::X87Opcode,0},bytes(0x05AB,2));
    view.define({Field::X87InstructionPointer,0},bytes(0x12345678,4));
    view.define({Field::X87InstructionSelector,0},bytes(0x1357,2));
    view.define({Field::X87DataPointer,0},bytes(0x89ABCDEF,4));
    view.define({Field::X87DataSelector,0},bytes(0x2468,2));
    return view;
}
fc::CandidateNativeX87ReservedEnvironment32 reserved_from(const Image& observation) {
    fc::CandidateNativeX87ReservedEnvironment32 result{};
    constexpr std::array<U,8> whole{2,3,6,7,10,11,26,27};
    for (U i:whole) { result.bits[i]=observation[i]; result.known_mask[i]=0xFF; }
    result.bits[19] = observation[19]; result.known_mask[19]=0xF8;
    return result;
}
Instruction save_request(const Image& observation) {
    Instruction instruction{}; instruction.opcode=Op::FnsaveProtected32;
    instruction.layout=fc::CandidateNativeX87ImageLayout::Protected32Operand32;
    instruction.origin.evidence_instruction=0x4204627C;
    instruction.captured_save_reserved=reserved_from(observation);
    return instruction;
}
Instruction restore_request(const Image& image) {
    Instruction instruction{}; instruction.opcode=Op::FrstorProtected32;
    instruction.layout=fc::CandidateNativeX87ImageLayout::Protected32Operand32;
    instruction.origin.evidence_instruction=0x42046288; instruction.captured_restore=image;
    return instruction;
}
bool whole_field(const Effects& effects,Key key,std::span<const std::uint8_t> expected) {
    if (effects.write_count>effects.writes.size()) return false;
    for (U i=0; i<effects.write_count; ++i) {
        const auto& write=effects.writes[i];
        if (write.field==key) return write.offset==0 && write.captured.size==expected.size() &&
            std::equal(expected.begin(),expected.end(),write.captured.bytes.begin());
    }
    return false;
}
bool whole_word(const Effects& effects,Field field,U value,U count=2) {
    const auto expected=bytes(value,count);
    return whole_field(effects,{field,0},{expected.bytes.data(),count});
}
const Image& output(const Effects& effects) {
    check(effects.completion==fc::CandidateNativeFpCompletion::Advanced &&
          effects.writeback==fc::CandidateNativeFpWriteback::Produced &&
          effects.result_destination==fc::CandidateNativeFpResultDestination::MemoryOperand &&
          effects.memory_output.has_value() && !effects.delivery,"actual Produced108 memory result");
    return *effects.memory_output;
}
void reset_fields(const Effects& effects) {
    check(effects.write_count==8,"exact8 reset fields");
    check(whole_word(effects,Field::X87ControlWord,0x037F) && whole_word(effects,Field::X87StatusWord,0) &&
          whole_word(effects,Field::X87TagWord,0xFFFF),"literal reset CW/SW/tags");
    check(whole_word(effects,Field::X87Opcode,0) && whole_word(effects,Field::X87InstructionPointer,0,4) &&
          whole_word(effects,Field::X87InstructionSelector,0) && whole_word(effects,Field::X87DataPointer,0,4) &&
          whole_word(effects,Field::X87DataSelector,0),"literal reset five environment fields, raw data not erased");
}
void literal_and_missing_inputs(Backend& backend) {
    auto view=literal_view(); const auto golden=golden_image(); auto instruction=save_request(golden);
    const auto effects=backend.prepare_large_instruction(instruction,view);
    check(output(effects)==golden,"literal all108 bytes independent of implementation mapping"); reset_fields(effects);
    check(view.reads.size()==16,"save consumes exactly all16 genuine fields, including empty raw80");
    for (const auto key:saved_fields)
        check(std::count(view.reads.begin(),view.reads.end(),key)==1,"every consumed field acquired once, no unrelated field");
    auto extra=instruction; extra.captured_save_reserved->known_mask.fill(0xFF);
    extra.captured_save_reserved->bits.fill(0xFF);
    const auto overwritten=backend.prepare_large_instruction(extra,view);
    const auto& overwritten_image=output(overwritten);
    check(overwritten_image[18]==0xAB && (overwritten_image[19]&7u)==5,"extra reserved knowledge never overrides genuine active FOP");
    for (const auto key:saved_fields) {
        auto missing=literal_view(); missing.missing=key;
        rejected<Missing>([&]{ (void)backend.prepare_large_instruction(instruction,missing); });
        auto short_input=literal_view(); short_input.short_field=key;
        rejected([&]{ (void)backend.prepare_large_instruction(instruction,short_input); });
    }
    for (U byte=0; byte<28; ++byte) for (U bit=0; bit<8; ++bit) {
        if ((instruction.captured_save_reserved->known_mask[byte]&(1u<<bit))==0) continue;
        auto unavailable=instruction;
        unavailable.captured_save_reserved->known_mask[byte]&=static_cast<std::uint8_t>(~(1u<<bit));
        ForbiddenView forbidden;
        rejected([&]{ (void)backend.prepare_large_instruction(unavailable,forbidden); });
        check(forbidden.calls==0,"missing reserved knowledge rejected before architectural reads");
    }
    ForbiddenView forbidden;
    rejected([&]{ Backend unsupported(static_cast<Profile>(99)); (void)unsupported; });
    auto malformed=instruction; malformed.opcode=static_cast<Op>(99);
    rejected([&]{ (void)backend.prepare_large_instruction(malformed,forbidden); });
    malformed=instruction; malformed.layout=static_cast<fc::CandidateNativeX87ImageLayout>(99);
    rejected([&]{ (void)backend.prepare_large_instruction(malformed,forbidden); });
    malformed=instruction; malformed.captured_save_reserved.reset();
    rejected([&]{ (void)backend.prepare_large_instruction(malformed,forbidden); });
    malformed=instruction; malformed.captured_restore=golden;
    rejected([&]{ (void)backend.prepare_large_instruction(malformed,forbidden); });
    auto image=golden; put(image,0,2,0x027F); auto restoring=restore_request(image);
    const auto restored=backend.prepare_large_instruction(restoring,forbidden);
    check(restored.write_count==16 && !restored.memory_output && !restored.delivery &&
          restored.writeback==fc::CandidateNativeFpWriteback::None &&
          restored.result_destination==fc::CandidateNativeFpResultDestination::None,"restore exact16 fields without external output");
    check(whole_word(restored,Field::X87ControlWord,0x027F) && whole_word(restored,Field::X87StatusWord,0x5845),
          "raw ES/B image bits normalize while masked sticky/SF/C/TOP remain");
    check(whole_word(restored,Field::X87TagWord,0x89E1) && whole_word(restored,Field::X87Opcode,0x05AB),
          "restore canonical tags and only active FOP bits");
    malformed=restoring; malformed.captured_restore.reset();
    rejected([&]{ (void)backend.prepare_large_instruction(malformed,forbidden); });
    malformed=restoring; malformed.captured_save_reserved=reserved_from(golden);
    rejected([&]{ (void)backend.prepare_large_instruction(malformed,forbidden); });
    for (U cw:std::array<U,5>{0,0x037E,0xFFFF,0x047F,0x007E}) {
        malformed=restoring; put(*malformed.captured_restore,0,2,cw);
        rejected([&]{ (void)backend.prepare_large_instruction(malformed,forbidden); });
    }
    check(forbidden.calls==0,"every accepted restore and malformed request avoids all old providers");
    // The strict validator must reject literal data corruption, not just accept
    // any shape-compatible backend result. A whole-field permutation is valid.
    fc::large_fp_detail::validate_effects(instruction,effects,view);
    for (U byte=0; byte<108; ++byte) {
        auto wrong=effects; (*wrong.memory_output)[byte]^=1;
        rejected([&]{ fc::large_fp_detail::validate_effects(instruction,wrong,view); });
    }
    auto permuted=restored; std::reverse(permuted.writes.begin(),permuted.writes.end());
    fc::large_fp_detail::validate_effects(restoring,permuted,forbidden);
    for (U field=0; field<16; ++field) {
        auto wrong=restored; wrong.writes[field].captured.bytes[0]^=1;
        rejected([&]{ fc::large_fp_detail::validate_effects(restoring,wrong,forbidden); });
    }
    auto wrong=restored; wrong.writes[0]=wrong.writes[1];
    rejected([&]{ fc::large_fp_detail::validate_effects(restoring,wrong,forbidden); });
    wrong=restored; wrong.writes[0].captured.size=1;
    rejected([&]{ fc::large_fp_detail::validate_effects(restoring,wrong,forbidden); });
    wrong=restored; wrong.writes[0].field={Field::Mxcsr,0};
    rejected([&]{ fc::large_fp_detail::validate_effects(restoring,wrong,forbidden); });
    check(forbidden.calls==0,"strict restore value validation also has no old-state demand");
}

std::vector<std::uint8_t> fixture(const std::filesystem::path& path,std::size_t expected_size) {
    // Only the pinned lowercase-hex source fixture is accepted. There is no
    // binary file fallback or dependence on an external research directory.
    const auto length=std::filesystem::file_size(path);
    check(length>=expected_size*2u && length<=expected_size*2u+2u,"hex fixture exact encoded extent");
    std::ifstream file(path,std::ios::binary);
    check(static_cast<bool>(file),"open frozen authored fixture");
    std::vector<std::uint8_t> encoded(static_cast<std::size_t>(length));
    file.read(reinterpret_cast<char*>(encoded.data()),static_cast<std::streamsize>(encoded.size()));
    check(file.gcount()==static_cast<std::streamsize>(encoded.size()) && static_cast<bool>(file),"read entire frozen authored hex fixture");
    std::vector<std::uint8_t> data(expected_size);
    for (std::size_t i=0; i<expected_size; ++i)
        data[i]=static_cast<std::uint8_t>((digit(static_cast<char>(encoded[i*2]))<<4)|digit(static_cast<char>(encoded[i*2+1])));
    check(std::all_of(encoded.begin()+static_cast<std::ptrdiff_t>(expected_size*2u),encoded.end(),
          [](std::uint8_t byte){return byte=='\r' || byte=='\n';}),"only final line ending follows exact decoded bytes");
    return data;
}
Image image_at(std::span<const std::uint8_t> data,std::size_t offset) {
    Image result{}; std::copy_n(data.begin()+static_cast<std::ptrdiff_t>(offset),108,result.begin()); return result;
}
View hardware_view(const Image& environment,const Image& physical_image,U tags) {
    View view;
    view.define({Field::X87ControlWord,0},bytes(get(environment,0,2),2));
    view.define({Field::X87StatusWord,0},bytes(get(environment,4,2),2));
    view.define({Field::X87TagWord,0},bytes(tags,2));
    for (U p=0; p<8; ++p) {
        Bytes captured{}; captured.size=10;
        std::copy_n(physical_image.begin()+28+p*10,10,captured.bytes.begin());
        view.define({Field::X87PhysicalRegister,static_cast<std::uint8_t>(p)},captured);
    }
    view.define({Field::X87Opcode,0},bytes(get(environment,18,2)&0x7FFu,2));
    view.define({Field::X87InstructionPointer,0},bytes(get(environment,12,4),4));
    view.define({Field::X87InstructionSelector,0},bytes(get(environment,16,2),2));
    view.define({Field::X87DataPointer,0},bytes(get(environment,20,4),4));
    view.define({Field::X87DataSelector,0},bytes(get(environment,24,2),2));
    return view;
}
void compare_restore(const Effects& restored,const Image& observed,const Image& physical) {
    check(restored.completion==fc::CandidateNativeFpCompletion::Advanced && restored.write_count==16 &&
          restored.writeback==fc::CandidateNativeFpWriteback::None &&
          restored.result_destination==fc::CandidateNativeFpResultDestination::None &&
          !restored.memory_output && !restored.delivery,"hardware oracle restore shape");
    check(whole_word(restored,Field::X87ControlWord,get(observed,0,2)) &&
          whole_word(restored,Field::X87StatusWord,get(observed,4,2)) &&
          whole_word(restored,Field::X87TagWord,get(observed,8,2)),"hardware frozen CW/SW/canonical tags");
    for (U p=0; p<8; ++p)
        check(whole_field(restored,{Field::X87PhysicalRegister,static_cast<std::uint8_t>(p)},
              {physical.data()+28+p*10,10}),"hardware second-save TOP0 independently exposes restored physical raw80");
    check(whole_word(restored,Field::X87Opcode,get(observed,18,2)&0x7FFu) &&
          whole_word(restored,Field::X87InstructionPointer,get(observed,12,4),4) &&
          whole_word(restored,Field::X87InstructionSelector,get(observed,16,2)) &&
          whole_word(restored,Field::X87DataPointer,get(observed,20,4),4) &&
          whole_word(restored,Field::X87DataSelector,get(observed,24,2)),"hardware captured active environment fields");
}
void raw80_corpus(Backend& backend,const std::filesystem::path& root) {
    constexpr U count=5120, record_size=340;
    const auto data=fixture(root/"raw80-top-images.hex",8u+std::size_t(count)*record_size);
    constexpr std::string_view magic="X87IMG32";
    check(std::equal(magic.begin(),magic.end(),data.begin()),"raw80/TOP corpus magic");
    ForbiddenView forbidden;
    for (U n=0; n<count; ++n) {
        const std::size_t start=8u+std::size_t(n)*record_size;
        check(get(data,start,4)==n/256u && get(data,start+4,4)==((n/32u)&7u) &&
              get(data,start+8,4)==((n/4u)&7u) && get(data,start+12,4)==(n&3u),"frozen20pattern8TOP8slot4tag matrix order");
        const auto input=image_at(data,start+16), observed=image_at(data,start+124), reset=image_at(data,start+232);
        const auto restored=backend.prepare_large_instruction(restore_request(input),forbidden);
        compare_restore(restored,observed,reset);
        // The second hardware save has TOP0: its slots are physical raw bytes.
        // Feed these captured bytes independently of the candidate restorer.
        auto before=hardware_view(observed,reset,get(input,8,2));
        const auto saved=backend.prepare_large_instruction(save_request(observed),before);
        check(output(saved)==observed,"all108 first-save bytes match independent frozen hardware oracle");
        reset_fields(saved);
        for (U i=0; i<saved.write_count; ++i) before.define(saved.writes[i].field,saved.writes[i].captured);
        const auto second=backend.prepare_large_instruction(save_request(reset),before);
        check(output(second)==reset,"all108 second-save bytes preserve physical raw data through reset");
    }
    check(forbidden.calls==0,"entire raw80 hardware corpus restore avoided old inputs");
}
bool source_cw(U cw) { return cw==0x007F || cw==0x017F || cw==0x027F || cw==0x037F; }
void expected_input(U n,U& group,U& cw,U& sw) {
    constexpr U source_count=262144, all_cw_count=65536;
    constexpr std::array<U,4> source{0x007F,0x017F,0x027F,0x037F};
    constexpr std::array<U,8> unmasked{0x037E,0x037D,0x037B,0x0377,0x036F,0x035F,0x0340,0};
    constexpr std::array<U,4> summary{0,0x80,0x8000,0x8080};
    if (n<source_count) { group=0; cw=source[n/65536u]; sw=n&0xFFFFu; }
    else if (n<source_count+all_cw_count) { group=1; cw=n-source_count; sw=0; }
    else { const U index=n-source_count-all_cw_count; group=2; cw=unmasked[index/256u]; sw=0x6D40u|((index/4u)&63u)|summary[index&3u]; }
}
Image word_image(U cw,U sw) {
    Image image{}; put(image,0,2,cw); put(image,4,2,sw); put(image,8,2,0xFFFF);
    put(image,12,4,0x12345678); put(image,16,2,0x1357); put(image,18,2,0x03AB);
    put(image,20,4,0x87654321); put(image,24,2,0x2468); return image;
}
void word_corpus(Backend& backend,const std::filesystem::path& root,bool observer) {
    constexpr U count=329728;
    const U record_size=observer?20u:16u;
    const auto data=fixture(root/(observer?"observer-words.hex":"roundtrip-words.hex"),32u+std::size_t(count)*record_size);
    const std::string_view magic=observer?"X87OBSW1":"X87CWSW1";
    check(std::equal(magic.begin(),magic.end(),data.begin()),"CW/SW corpus identity");
    check(get(data,8,4)==count && get(data,12,4)==record_size && get(data,16,4)==262144 &&
          get(data,20,4)==65536 && get(data,24,4)==2048 && get(data,28,4)==1,"CW/SW exact matrix header");
    ForbiddenView forbidden; U accepted=0,rejected_count=0;
    for (U n=0; n<count; ++n) {
        const std::size_t start=32u+std::size_t(n)*record_size;
        U group=0,cw=0,sw=0; expected_input(n,group,cw,sw);
        check(get(data,start,2)==group && get(data,start+2,2)==cw && get(data,start+4,2)==sw &&
              get(data,start+record_size-6,2)==0xFFFF && get(data,start+record_size-4,4)==3,"exact authored case order and non-word invariants");
        const auto instruction=restore_request(word_image(cw,sw));
        if (source_cw(cw)) {
            const auto actual=backend.prepare_large_instruction(instruction,forbidden);
            const U observed_cw=get(data,start+6,2), observed_sw=get(data,start+8,2);
            check(whole_word(actual,Field::X87ControlWord,observed_cw) && whole_word(actual,Field::X87StatusWord,observed_sw),
                  "actual restored live words match frozen direct/roundtrip observation");
            if (observer) check(get(data,start+10,2)==observed_cw && get(data,start+12,2)==observed_sw,
                                "direct before-save word oracle separately agrees with saved image");
            ++accepted;
        } else {
            rejected([&]{ (void)backend.prepare_large_instruction(instruction,forbidden); }); ++rejected_count;
        }
    }
    check(accepted==262148 && accepted+rejected_count==count && forbidden.calls==0,
          "all sourceSW accepted and otherCW rejected without old-field demand");
}
void sample_corpus(Backend& backend,const std::filesystem::path& root,bool observer) {
    constexpr U count=84;
    const U record_size=observer?20u:16u, sample_size=record_size+216u;
    const auto data=fixture(root/(observer?"observer-samples.hex":"roundtrip-samples.hex"),std::size_t(count)*sample_size);
    ForbiddenView forbidden; U source_samples=0;
    for (U n=0; n<count; ++n) {
        const std::size_t start=std::size_t(n)*sample_size;
        const auto input=image_at(data,start+record_size), observed=image_at(data,start+record_size+108u);
        check(get(input,0,2)==get(data,start+2,2) && get(input,4,2)==get(data,start+4,2),"full sample original image retained");
        // These word-isolation samples contain all-empty tags and genuine zero
        // raw data. TOP therefore cannot obscure their physical-register oracle.
        if (source_cw(get(input,0,2))) {
            const auto restored=backend.prepare_large_instruction(restore_request(input),forbidden);
            compare_restore(restored,observed,observed); ++source_samples;
        } else rejected([&]{ (void)backend.prepare_large_instruction(restore_request(input),forbidden); });
        auto before=hardware_view(observed,observed,get(observed,8,2));
        const auto saved=backend.prepare_large_instruction(save_request(observed),before);
        check(output(saved)==observed,"all108 sample save bytes retain genuine current masked/unmasked/pending state");
        reset_fields(saved);
    }
    check(source_samples==18 && forbidden.calls==0,"sample source domain and no old restore reads");
}
}
int main(int argc,char** argv) {
    try {
        static_assert(!std::is_default_constructible_v<Backend>);
        check(argc==2,"provide the explicit authored fixture directory");
        Backend backend(Profile::ObservedAmdProtected32SourceJoin);
        literal_and_missing_inputs(backend);
        const std::filesystem::path root(argv[1]);
        raw80_corpus(backend,root);
        word_corpus(backend,root,false); word_corpus(backend,root,true);
        sample_corpus(backend,root,false); sample_corpus(backend,root,true);
        std::cout<<"native large image backend: "<<checks<<" checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr<<"native large image backend after "<<checks<<": "<<error.what()<<'\n'; return 1;
    }
}
