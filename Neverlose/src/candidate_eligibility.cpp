#include "fc/candidate_eligibility.hpp"

#include <array>
#include <bit>
#include <cstring>

namespace fc {
namespace {
using U = std::uint32_t;
std::int32_t signed_bits(U value) noexcept { return std::bit_cast<std::int32_t>(value); }
void require_hot(U cached, U thread) {
    if (signed_bits(cached) > signed_bits(thread))
        throw UnsupportedCandidateEligibilityPath("candidate eligibility enters an unreconstructed TLS initializer");
}
U current_epoch(CandidateEligibilityEffects& effects) {
    const auto index = effects.global_word(0x42518540u);
    return effects.thread_epoch(index);
}
U offset(U epoch_address, U offset_address, CandidateEligibilityEffects& effects) {
    const auto cached = effects.global_word(epoch_address);
    require_hot(cached, current_epoch(effects));
    return effects.global_word(offset_address);
}
void environment(CandidateEligibilityEffects& effects) {
    const auto object = effects.process_environment();
    auto sum = effects.read_word(object, 0xA8);
    sum += effects.read_word(object, 0xA4);
    sum += effects.read_word(object, 0xB8);
    sum += effects.read_word(object, 0xBC);
    sum += effects.read_word(object, 0x64);
    if (sum != 0x20u)
        throw UnsupportedCandidateEligibilityPath("candidate relation enters an unsupported environment branch");
}
struct RelationFormat {
    std::array<std::uint8_t, 16> first, second, fourth;
    std::array<std::uint8_t, 32> third;
    void call(CandidateEligibilityEffects& effects) {
        static constexpr char format[16] = "%s %s %s is 0\n";
        static constexpr char member[16] = "m_iTeam";
        static constexpr char table[32] = "DT_PlayerResource";
        std::memcpy(first.data(), format, sizeof(format));
        std::memcpy(second.data(), member, sizeof(member));
        std::memcpy(third.data(), table, sizeof(table));
        std::memcpy(fourth.data(), member, sizeof(member));
        effects.format_41bc0660(first, second, third, fourth);
    }
};
U relation_array_offset(RelationFormat& buffers, CandidateEligibilityEffects& effects) {
    auto result = offset(0x42515DA8u, 0x42515DA0u, effects);
    if (result == 0) {
        buffers.call(effects);
        result = effects.global_word(0x42515DA0u);
    }
    return result;
}
void triplet(U destination, U destination_offset, U source, U source_offset,
             CandidateEligibilityEffects& effects) {
    for (U i = 0; i < 3; ++i) {
        const auto value = effects.read_word(source, source_offset + i * 4u);
        effects.write_word(destination, destination_offset + i * 4u, value);
    }
}
} // namespace

UnsupportedCandidateEligibilityPath::UnsupportedCandidateEligibilityPath(const char* reason)
    : std::runtime_error(reason) {}

std::uint32_t candidate_type_object_ordinary(U entity, CandidateEligibilityEffects& effects) {
    const auto property = offset(0x42515D58u, 0x42515CC4u, effects);
    return (entity | 1u) + property;
}

namespace {
std::uint8_t relation(U entity, U other, CandidateEligibilityEffects& effects,
    WrapperInstructionOperands* operands) {
    if (other == 0) return 0;
    if (entity == other) return 1;
    environment(effects);
    const U mode_object = operands ? operands->instruction_operand_word(0x41B70B14u) : 0x28F36348u;
    const auto mode_vtable = effects.read_word(mode_object, 0);
    const auto mode = effects.virtual34_raw(mode_object, mode_vtable);
    if (mode == 6u) {
        const auto first_offset = offset(0x42515D90u, 0x42515DB0u, effects);
        const auto first = effects.read_word(other, first_offset);
        if (first == 0xFFFFFFFFu) return 0;
        const auto second_offset = offset(0x42515D90u, 0x42515DB0u, effects);
        return static_cast<std::uint8_t>(first == effects.read_word(entity, second_offset));
    }
    const auto network = entity + 8u;
    const auto network_vtable = effects.read_word(entity, 8);
    const auto dormant = effects.virtual24_al(network, network_vtable);
    const auto shared_epoch = current_epoch(effects);
    RelationFormat buffers;
    if (dormant != 0) {
        require_hot(effects.global_word(0x42515CE0u), shared_epoch);
        const auto resource_cell = effects.global_word(0x42515C80u);
        if (resource_cell == 0) return 0;
        const auto resource = effects.read_word(resource_cell, 0);
        if (resource == 0) return 0;
        const auto first_offset = relation_array_offset(buffers, effects);
        const auto first_array = resource + first_offset;
        const auto other_vtable = effects.read_word(other, 8);
        const auto other_index = effects.virtual28_raw(other + 8u, other_vtable);
        const auto first = effects.read_word(first_array, other_index * 4u);
        const auto second_offset = relation_array_offset(buffers, effects);
        const auto second_array = resource + second_offset;
        const auto current_vtable = effects.read_word(network, 0);
        const auto entity_index = effects.virtual28_raw(network, current_vtable);
        if (first != effects.read_word(second_array, entity_index * 4u)) return 0;
    } else {
        const auto cached = effects.global_word(0x424FDD98u);
        require_hot(cached, shared_epoch);
        const auto first_offset = effects.global_word(0x424FDDBCu);
        const auto first = effects.read_word(other, first_offset);
        require_hot(cached, shared_epoch);
        const auto second_offset = effects.global_word(0x424FDDBCu);
        if (first != effects.read_word(entity, second_offset)) return 0;
    }
    const auto convar = offset(0x42515D68u, 0x42515D80u, effects);
    if (convar == 0) return 1;
    const auto vtable = effects.read_word(convar, 0);
    return static_cast<std::uint8_t>(effects.virtual34_raw(convar, vtable) == 0);
}

std::uint32_t eligibility(U entity, CandidateEligibilityEffects& effects,
    WrapperInstructionOperands* operands) {
    if (entity == 0) return 0;
    const auto vtable = effects.read_word(entity, 0);
    if (vtable == 0)
        throw UnsupportedCandidateEligibilityPath("candidate eligibility enters a zero-vtable opaque branch");
    if (effects.virtual278_al(entity, vtable) == 0) return 0;
    const auto network = entity + 8u;
    const auto network_vtable = effects.read_word(entity, 8);
    const auto index = effects.virtual28_raw(network, network_vtable);
    if (signed_bits(index) <= 0)
        throw UnsupportedCandidateEligibilityPath("candidate eligibility enters a nonpositive-index opaque branch");
    const auto timing = effects.global_word(0x4223CA04u);
    if (signed_bits(index) > signed_bits(effects.read_word(timing, 0x18)))
        throw UnsupportedCandidateEligibilityPath("candidate eligibility enters an index-limit opaque branch");
    const auto live_network_vtable = effects.read_word(network, 0);
    if (effects.virtual24_al(network, live_network_vtable) != 0) return 0;
    const auto first_property = offset(0x424B1C7Cu, 0x424F4A88u, effects);
    if (signed_bits(effects.read_word(entity, first_property)) <= 0) return 0;
    const auto local_cell = effects.global_word(0x424AFD68u);
    const auto local = effects.read_word(local_cell, 0);
    if (local != 0 && local <= 0xFFFu)
        throw UnsupportedCandidateEligibilityPath("candidate eligibility enters a low-local-pointer opaque branch");
    if (relation(entity, local, effects, operands) != 0) return 0;
    const auto blocked = offset(0x42500B7Cu, 0x42500B88u, effects);
    if (effects.read_byte(entity, blocked) != 0) return 0;
    const auto flags = offset(0x424B0408u, 0x424F6398u, effects);
    if ((effects.read_byte(entity, flags) & 0x40u) != 0) return 0;
    const auto type = candidate_type_object_ordinary(entity, effects);
    const auto accepted = static_cast<U>(effects.read_byte(type, 0) != 8u);
    return (type & 0xFFFFFF00u) | accepted;
}
} // namespace

std::uint8_t candidate_relation_al_ordinary(U entity, U other, CandidateEligibilityEffects& effects) {
    return relation(entity, other, effects, nullptr);
}
std::uint8_t candidate_relation_al_baseline_ordinary(U entity, U other,
    CandidateEligibilityEffects& effects, WrapperInstructionOperands& operands) {
    return relation(entity, other, effects, &operands);
}
std::uint32_t candidate_eligibility_return_bits_ordinary(U entity, CandidateEligibilityEffects& effects) {
    return eligibility(entity, effects, nullptr);
}
std::uint32_t candidate_eligibility_return_bits_baseline_ordinary(U entity,
    CandidateEligibilityEffects& effects, WrapperInstructionOperands& operands) {
    return eligibility(entity, effects, &operands);
}

void update_candidate_history_ordinary(U record, U entity, CandidateEligibilityEffects& effects) {
    auto collision = offset(0x424FDDA0u, 0x425006E8u, effects);
    std::array<std::uint8_t, 16> first, second, third, fourth;
    if (collision == 0) {
        static constexpr char format[16] = "%s %s %s is 0\n";
        static constexpr char member[16] = "m_Collision";
        static constexpr char table[16] = "DT_BaseEntity";
        std::memcpy(first.data(), format, sizeof(format));
        std::memcpy(second.data(), member, sizeof(member));
        std::memcpy(third.data(), table, sizeof(table));
        std::memcpy(fourth.data(), member, sizeof(member));
        effects.format_41bc0660(first, second, third, fourth);
        collision = effects.global_word(0x425006E8u);
    }
    const auto position_vtable = effects.read_word(entity, 0);
    const auto position = effects.virtual28_raw(entity, position_vtable);
    triplet(record, 0, position, 0, effects);
    const auto origin = offset(0x424FD7ACu, 0x424F4B24u, effects);
    triplet(record, 0xC, entity, origin, effects);
    const auto angle_vtable = effects.read_word(entity, 0);
    const auto angles = effects.virtual2c_raw(entity, angle_vtable);
    triplet(record, 0x3C, angles, 0, effects);
    for (U i = 0; i < 6; ++i) {
        const auto value = effects.read_word(entity, collision + 8u + 4u * i);
        effects.write_word(record, 0x24u + 4u * i, value);
    }
    const auto shared_epoch = current_epoch(effects);
    require_hot(effects.global_word(0x424B0408u), shared_epoch);
    const auto flags = effects.global_word(0x424F6398u);
    effects.write_word(record, 0x48, effects.read_word(entity, flags));
    require_hot(effects.global_word(0x425006BCu), shared_epoch);
    const auto scalar = effects.global_word(0x425008C0u);
    effects.write_word(record, 0x4C, effects.read_word(entity, scalar));
    require_hot(effects.global_word(0x424F6640u), shared_epoch);
    const auto velocity = effects.global_word(0x424B0010u);
    triplet(record, 0x18, entity, velocity, effects);
    const auto count = effects.read_word(entity, 0x2920);
    const auto bytes = (count << 4) * 3u;
    const auto source = effects.read_word(entity, 0x2914);
    effects.copy_4200c9a0(record + 0x50u, source, bytes);
}

} // namespace fc
