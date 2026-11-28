#pragma once

#include <cstdint>

namespace fc {

// Pure raw input projection. Reads preserve calculation inputs and retain x86
// modulo32 addresses/valid aliases; missing consumed cells raise unsupported.
// No guessed field meanings, successful-query callbacks or initialized defaults.
class TargetSelectionHelperInputs {
public:
    virtual ~TargetSelectionHelperInputs() = default;
    virtual std::uint32_t global_word(std::uint32_t address) = 0;
    virtual std::uint32_t read_word(std::uint32_t object, std::uint32_t offset) = 0;
    virtual std::uint8_t read_byte(std::uint32_t object, std::uint32_t offset) = 0;
};

// Complete44-row414B4D50, native ECX=receiver/stack(index,word50),RET8.
// Begin/end at1154/1158 and global424F4B18 are cached at native stages. Each
// F1A0-byte record reads1C,18,CC,A8,B0 in order, including when earlier tests
// fail. Empty returns0; nonempty returns(word50&FFFFFF00)|BooleanAL.
// Valid finite strided storage is required; no malformed-vector count/limit or
// alternate native fault/unwind behavior is invented. No memory is written.
std::uint32_t qualify_target_return_bits_ordinary(std::uint32_t receiver,
    std::uint32_t target_index, std::uint32_t scalar_word50,
    TargetSelectionHelperInputs& inputs);

// Complete21-row413F6D50, native ECX=entry/plainRET. All additions, signed
// halving/min/max and final comparison preserve32-bit wrap/overflow flags.
// AL is Boolean; high24 bits retain the actual loaded/calculated maximum.
// The selector consumes AL only. This API preserves the full native EAX bits.
// No external callee, memory write, FP state or incoming-register seed exists.
std::uint32_t target_entry_gate_return_bits_ordinary(std::uint32_t entry,
    TargetSelectionHelperInputs& inputs);

} // namespace fc
