#pragma once

#include "core/fixed.h"
#include "core/move_data.h"

#include <cstdint>

namespace sf2::core {

inline constexpr uint8_t kMaxMoveSlots = 10;

struct FighterProfile {
    CharacterId id = CharacterId::Ryu;
    const char* name = "RYU";
    const char* sheet_path = "assets/fighters/ryu.png";

    Fixed walk_forward_speed = fixed_from_fraction(5, 2);
    Fixed walk_back_speed    = fixed_from_fraction(9, 5);
    Fixed jump_vel_y         = to_fixed(-11);
    int16_t max_health       = 1000;

    MoveId move_slots[kMaxMoveSlots] = {};
};

inline constexpr FighterProfile kFighterProfiles[static_cast<uint8_t>(CharacterId::Count)] = {
    // Ryu
    FighterProfile{
        CharacterId::Ryu,
        "RYU",
        "assets/fighters/ryu.png",
        fixed_from_fraction(5, 2),   // 2.50 px/f
        fixed_from_fraction(9, 5),   // 1.80 px/f
        to_fixed(-11),
        1000,
        {
            MoveId::Shoryuken, MoveId::Hadouken, MoveId::Tatsumaki, MoveId::Throw,
            MoveId::CrouchKick, MoveId::CrouchPunch, MoveId::StandKick, MoveId::StandPunch,
            MoveId::JumpKick, MoveId::JumpPunch
        }
    },

    // Ken (slightly faster footsies)
    FighterProfile{
        CharacterId::Ken,
        "KEN",
        "assets/fighters/ken.png",
        fixed_from_fraction(27, 10),  // 2.70 px/f
        fixed_from_fraction(19, 10),  // 1.90 px/f
        to_fixed(-11),
        1000,
        {
            MoveId::Shoryuken, MoveId::Hadouken, MoveId::Tatsumaki, MoveId::Throw,
            MoveId::CrouchKick, MoveId::CrouchPunch, MoveId::StandKick, MoveId::StandPunch,
            MoveId::JumpKick, MoveId::JumpPunch
        }
    },

    // Guile (Charge specialist: Sonic Boom & Flash Kick)
    FighterProfile{
        CharacterId::Guile,
        "GUILE",
        "assets/fighters/guile.png",
        fixed_from_fraction(12, 5),   // 2.40 px/f
        fixed_from_fraction(19, 10),  // 1.90 px/f
        to_fixed(-11),
        1050,
        {
            MoveId::FlashKick, MoveId::SonicBoom, MoveId::Throw, MoveId::CrouchKick,
            MoveId::CrouchPunch, MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick,
            MoveId::JumpPunch, MoveId::None
        }
    },

    // Chun-Li (Fastest walk & jump: Kikoken & Lightning Legs)
    FighterProfile{
        CharacterId::ChunLi,
        "CHUN-LI",
        "assets/fighters/chunli.png",
        fixed_from_fraction(31, 10),  // 3.10 px/f
        fixed_from_fraction(23, 10),  // 2.30 px/f
        fixed_from_fraction(-59, 5),  // -11.8 px/f
        950,
        {
            MoveId::LightningLegs, MoveId::Kikoken, MoveId::Throw, MoveId::CrouchKick,
            MoveId::CrouchPunch, MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick,
            MoveId::JumpPunch, MoveId::None
        }
    },
};

constexpr const FighterProfile& get_fighter_profile(CharacterId id) {
    const uint8_t idx = static_cast<uint8_t>(id);
    if (idx >= static_cast<uint8_t>(CharacterId::Count)) {
        return kFighterProfiles[0];
    }
    return kFighterProfiles[idx];
}

}  // namespace sf2::core
