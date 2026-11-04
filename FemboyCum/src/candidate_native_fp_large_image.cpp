#include "fc/candidate_native_fp_large_image.hpp"
#include "candidate_native_fp_large_image_detail.hpp"
#include <algorithm>
#include <array>
#include <span>

namespace fc {
namespace {
using U = std::uint32_t;
using Field = CandidateNativeFpField;
using Key = CandidateNativeFpFieldKey;
using Bytes = CandidateNativeFpBytes;
using Image = CandidateNativeX87Image108;
using Instruction = CandidateNativeLargeFpInstruction;
using Effects = CandidateNativeLargeFpEffects;
using Op = CandidateNativeLargeFpOpcode;
using Profile = CandidateNativeLargeFpProcessorProfile;
constexpr std::array<std::uint8_t, 28> reserved_masks{
    0,0,0xFF,0xFF,0,0,0xFF,0xFF,0,0,0xFF,0xFF,0,0,0,0,0,0,0,0xF8,0,0,0,0,0,0,0xFF,0xFF};
constexpr std::array<Key, 8> reset_keys{{
    {Field::X87ControlWord,0}, {Field::X87StatusWord,0}, {Field::X87TagWord,0},
    {Field::X87Opcode,0}, {Field::X87InstructionPointer,0}, {Field::X87InstructionSelector,0},
    {Field::X87DataPointer,0}, {Field::X87DataSelector,0}}};
constexpr std::array<Key, 16> restore_keys{{
    {Field::X87ControlWord,0}, {Field::X87StatusWord,0}, {Field::X87TagWord,0},
    {Field::X87PhysicalRegister,0}, {Field::X87PhysicalRegister,1},
    {Field::X87PhysicalRegister,2}, {Field::X87PhysicalRegister,3},
    {Field::X87PhysicalRegister,4}, {Field::X87PhysicalRegister,5},
    {Field::X87PhysicalRegister,6}, {Field::X87PhysicalRegister,7},
    {Field::X87Opcode,0}, {Field::X87InstructionPointer,0}, {Field::X87InstructionSelector,0},
    {Field::X87DataPointer,0}, {Field::X87DataSelector,0}}};

[[noreturn]] void unsupported(const char* reason) { throw UnsupportedCandidateNativeAbiPath(reason); }
void validate_profile(Profile profile) {
    if (profile != Profile::ObservedAmdProtected32SourceJoin)
        unsupported("unsupported explicit Large108 processor/source profile");
}
U width(Key key) {
    switch (key.field) {
    case Field::X87PhysicalRegister: return 10;
    case Field::X87InstructionPointer: case Field::X87DataPointer: return 4;
    default: return 2; // Only keys in the closed schemas below reach this helper.
    }
}
U get(const Image& image, U offset, U count) {
    U value = 0;
    for (U i=0; i<count; ++i) value |= U(image[offset+i]) << (8u*i);
    return value;
}
void put(Image& image, U offset, U count, U value) {
    for (U i=0; i<count; ++i) image[offset+i] = static_cast<std::uint8_t>(value >> (8u*i));
}
Bytes read(const CandidateNativeFpReadView& before, Key key) {
    const U count = width(key);
    const auto value = before.read_field(key,0,count);
    if (static_cast<U>(value.size) != count) unsupported("Large108 consumed a short architectural field");
    return value;
}
U word(const Bytes& value) {
    U result = 0;
    for (U i=0; i<static_cast<U>(value.size); ++i) result |= U(value.bytes[i]) << (8u*i);
    return result;
}
U classify(const Bytes& raw) {
    const U exponent = U(raw.bytes[8]) | (U(raw.bytes[9] & 0x7Fu) << 8);
    const bool zero_significand = std::all_of(raw.bytes.begin(),raw.bytes.begin()+8,
        [](std::uint8_t byte) { return byte == 0; });
    if (exponent == 0 && zero_significand) return 1;
    if (exponent != 0 && exponent < 0x7FFFu && (raw.bytes[7] & 0x80u) != 0) return 0;
    return 2;
}
Bytes image_raw(const Image& image, U slot) {
    Bytes value{}; value.size = 10;
    for (U i=0; i<10; ++i) value.bytes[i] = image[28u+slot*10u+i];
    return value;
}
U canonical_tags(U input_tags, const std::array<Bytes,8>& physical) {
    U result = 0;
    for (U p=0; p<8; ++p) {
        const U tag = ((input_tags >> (p*2u)) & 3u) == 3u ? 3u : classify(physical[p]);
        result |= tag << (p*2u);
    }
    return result;
}
void append(Effects& effects, Key key, const Bytes& captured) {
    effects.writes[effects.write_count++] = {key,0,captured};
}
void append_word(Effects& effects, Key key, U value) {
    Bytes captured{}; captured.size = static_cast<std::uint8_t>(width(key));
    for (U i=0; i<static_cast<U>(captured.size); ++i)
        captured.bytes[i] = static_cast<std::uint8_t>(value >> (8u*i));
    append(effects,key,captured);
}
Effects save(const Instruction& instruction, const CandidateNativeFpReadView& before) {
    // Every active/reserved image bit is assigned genuine input below. The
    // initial container bytes are not a fallback for unavailable fields.
    Image image{};
    const U cw = word(read(before,{Field::X87ControlWord,0}));
    const U sw = word(read(before,{Field::X87StatusWord,0}));
    const U tags = word(read(before,{Field::X87TagWord,0}));
    std::array<Bytes,8> physical{};
    for (U p=0; p<8; ++p)
        physical[p] = read(before,{Field::X87PhysicalRegister,static_cast<std::uint8_t>(p)});
    const U fop = word(read(before,{Field::X87Opcode,0})) & 0x07FFu;
    const U fip = word(read(before,{Field::X87InstructionPointer,0}));
    const U fcs = word(read(before,{Field::X87InstructionSelector,0}));
    const U fdp = word(read(before,{Field::X87DataPointer,0}));
    const U fds = word(read(before,{Field::X87DataSelector,0}));
    put(image,0,2,cw); put(image,4,2,sw); put(image,8,2,canonical_tags(tags,physical));
    put(image,12,4,fip); put(image,16,2,fcs); put(image,18,2,fop);
    put(image,20,4,fdp); put(image,24,2,fds);
    const auto& reserved = *instruction.captured_save_reserved;
    for (U i=0; i<28; ++i) {
        const U mask = reserved_masks[i];
        image[i] = static_cast<std::uint8_t>((U(image[i]) & (0xFFu ^ mask)) | (U(reserved.bits[i]) & mask));
    }
    const U top = (sw >> 11) & 7u;
    for (U slot=0; slot<8; ++slot)
        for (U byte=0; byte<10; ++byte) image[28u+slot*10u+byte] = physical[(top+slot)&7u].bytes[byte];
    Effects effects{};
    effects.completion = CandidateNativeFpCompletion::Advanced;
    effects.writeback = CandidateNativeFpWriteback::Produced;
    effects.result_destination = CandidateNativeFpResultDestination::MemoryOperand;
    effects.memory_output = image;
    append_word(effects,reset_keys[0],0x037F); append_word(effects,reset_keys[1],0);
    append_word(effects,reset_keys[2],0xFFFF);
    for (U i=3; i<8; ++i) append_word(effects,reset_keys[i],0);
    return effects;
}
Effects restore(const Instruction& instruction) {
    // No old-state view is accepted here: every overwritten field comes from
    // the owned actual image, including empty-register raw data and TOP.
    const auto& image = *instruction.captured_restore;
    const U cw = (get(image,0,2) & 0x1F3Fu) | 0x0040u;
    const U raw_sw = get(image,4,2);
    const U pending = raw_sw & ~cw & 0x003Fu;
    const U sw = (raw_sw & 0x7F7Fu) | (pending != 0 ? 0x8080u : 0u);
    const U top = (sw >> 11) & 7u;
    std::array<Bytes,8> physical{};
    for (U slot=0; slot<8; ++slot) physical[(top+slot)&7u] = image_raw(image,slot);
    Effects effects{};
    effects.completion = CandidateNativeFpCompletion::Advanced;
    effects.writeback = CandidateNativeFpWriteback::None;
    effects.result_destination = CandidateNativeFpResultDestination::None;
    append_word(effects,restore_keys[0],cw); append_word(effects,restore_keys[1],sw);
    append_word(effects,restore_keys[2],canonical_tags(get(image,8,2),physical));
    for (U p=0; p<8; ++p)
        append(effects,{Field::X87PhysicalRegister,static_cast<std::uint8_t>(p)},physical[p]);
    append_word(effects,{Field::X87Opcode,0},get(image,18,2)&0x07FFu);
    append_word(effects,{Field::X87InstructionPointer,0},get(image,12,4));
    append_word(effects,{Field::X87InstructionSelector,0},get(image,16,2));
    append_word(effects,{Field::X87DataPointer,0},get(image,20,4));
    append_word(effects,{Field::X87DataSelector,0},get(image,24,2));
    return effects;
}
Effects canonical_effects(const Instruction& instruction, const CandidateNativeFpReadView& before) {
    if (instruction.opcode == Op::FnsaveProtected32) return save(instruction,before);
    return restore(instruction);
}
std::span<const Key> expected_keys(Op opcode) {
    if (opcode == Op::FnsaveProtected32) return reset_keys;
    return restore_keys;
}
}

namespace large_fp_detail {
void validate_instruction(const Instruction& instruction) {
    if (instruction.layout != CandidateNativeX87ImageLayout::Protected32Operand32)
        unsupported("Large108 requires protected32 operand32 layout");
    switch (instruction.opcode) {
    case Op::FnsaveProtected32:
        if (instruction.captured_restore || !instruction.captured_save_reserved)
            unsupported("FNSAVE requires only its genuine reserved-bit binding");
        for (U i=0; i<28; ++i)
            if ((instruction.captured_save_reserved->known_mask[i] & reserved_masks[i]) != reserved_masks[i])
                unsupported("FNSAVE reserved image bits have no genuine binding");
        break;
    case Op::FrstorProtected32: {
        if (!instruction.captured_restore || instruction.captured_save_reserved)
            unsupported("FRSTOR requires only its actual owned108-byte image");
        const U cw = get(*instruction.captured_restore,0,2);
        if (cw != 0x007Fu && cw != 0x017Fu && cw != 0x027Fu && cw != 0x037Fu)
            unsupported("FRSTOR control word is outside the accepted source-image profile");
        break;
    }
    default: unsupported("unknown Large108 instruction opcode");
    }
}
void validate_effects(const Instruction& instruction, const Effects& effects,
    const CandidateNativeFpReadView& before) {
    validate_instruction(instruction);
    if (effects.completion != CandidateNativeFpCompletion::Advanced || effects.delivery)
        unsupported("Large108 normal-source operation cannot invent exception completion");
    const bool saving = instruction.opcode == Op::FnsaveProtected32;
    if (effects.writeback != (saving ? CandidateNativeFpWriteback::Produced : CandidateNativeFpWriteback::None) ||
        effects.result_destination != (saving ? CandidateNativeFpResultDestination::MemoryOperand : CandidateNativeFpResultDestination::None) ||
        effects.memory_output.has_value() != saving)
        unsupported("Large108 operation has the wrong output destination or extent");
    const auto keys = expected_keys(instruction.opcode);
    if (static_cast<std::size_t>(effects.write_count) != keys.size())
        unsupported("Large108 operation omitted or exceeded its exact full-field set");
    std::array<bool,16> seen{};
    for (U i=0; i<static_cast<U>(effects.write_count); ++i) {
        const auto& actual = effects.writes[i];
        const auto found = std::find(keys.begin(),keys.end(),actual.field);
        if (found == keys.end()) unsupported("Large108 operation writes an unrelated field or register");
        const auto index = static_cast<std::size_t>(found-keys.begin());
        if (seen[index] || actual.offset != 0 || static_cast<U>(actual.captured.size) != width(actual.field))
            unsupported("Large108 operation has duplicate, partial or overlapping field writes");
        seen[index] = true;
    }
    const auto expected = canonical_effects(instruction,before);
    if (effects.memory_output != expected.memory_output)
        unsupported("FNSAVE output differs from the genuine canonical108-byte image");
    for (U i=0; i<static_cast<U>(effects.write_count); ++i) {
        const auto& actual = effects.writes[i];
        const auto found = std::find_if(expected.writes.begin(),expected.writes.begin()+expected.write_count,
            [&](const CandidateNativeFpFieldWrite& candidate) { return candidate.field == actual.field; });
        if (found == expected.writes.begin()+expected.write_count ||
            !std::equal(found->captured.bytes.begin(),found->captured.bytes.begin()+found->captured.size,actual.captured.bytes.begin()))
            unsupported("Large108 restored/reset field differs from the actual instruction algorithm");
    }
}
}

CandidateNativeLargeFpSourceJoinBackend::CandidateNativeLargeFpSourceJoinBackend(Profile profile) : profile_(profile) {
    validate_profile(profile_);
}
Effects CandidateNativeLargeFpSourceJoinBackend::prepare_large_instruction(
    const Instruction& instruction, const CandidateNativeFpReadView& before) {
    validate_profile(profile_);
    large_fp_detail::validate_instruction(instruction);
    return canonical_effects(instruction,before);
}
}
