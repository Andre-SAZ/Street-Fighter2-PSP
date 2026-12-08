#pragma once

#include "core/input.h"
#include "core/move_data.h"

namespace sf2::core {

// Data-driven move definitions (no character-specific hardcoded logic).
// Future characters or World Tour avatars simply reference MoveId entries.
inline constexpr MoveDef kMoveTable[static_cast<uint8_t>(MoveId::Count)] = {
    // MoveId::None
    MoveDef{},

    // MoveId::StandPunch (classic SF2 standing medium/heavy punch feel)
    MoveDef{
        MoveId::StandPunch,
        5,   // startup
        4,   // active
        11,  // recovery
        85,  // damage
        0,   // chip_damage
        15,  // hitstun
        11,  // blockstun
        6,   // hitstop
        to_fixed(18),  // hit_pushback
        to_fixed(14),  // block_pushback
        HitHeight::Mid,
        true,  // cancellable_into_special (punch -> Hadouken cancel!)
        BoxDef{16, 48, 42, 18},  // hitbox
        false,
        0,
        0,
        BoxDef{},
        MotionType::None,
        kAnyPunchMask,
        false
    },

    // MoveId::CrouchKick (low poke / footsies tool)
    MoveDef{
        MoveId::CrouchKick,
        6,   // startup
        4,   // active
        13,  // recovery
        75,  // damage
        0,   // chip_damage
        14,  // hitstun
        10,  // blockstun
        6,   // hitstop
        to_fixed(16),  // hit_pushback
        to_fixed(12),  // block_pushback
        HitHeight::Low,
        true,  // cancellable_into_special
        BoxDef{14, 4, 48, 16},  // low hitbox
        false,
        0,
        0,
        BoxDef{},
        MotionType::None,
        kAnyKickMask,
        true
    },

    // MoveId::Hadouken (QCF + Punch fireball)
    MoveDef{
        MoveId::Hadouken,
        12,  // startup
        1,   // active (spawn frame)
        24,  // recovery
        95,  // damage
        15,  // chip_damage
        18,  // hitstun
        14,  // blockstun
        7,   // hitstop
        to_fixed(22),  // hit_pushback
        to_fixed(16),  // block_pushback
        HitHeight::Mid,
        false,
        BoxDef{},  // no melee hitbox; spawns projectile
        true,
        12,  // spawns on frame 12
        fixed_from_fraction(9, 2),  // 4.5 px/frame
        BoxDef{28, 44, 24, 18},
        MotionType::QuarterCircleForward,
        kAnyPunchMask,
        false
    },
};

constexpr const MoveDef& get_move_def(MoveId id) {
    const uint8_t idx = static_cast<uint8_t>(id);
    if (idx >= static_cast<uint8_t>(MoveId::Count)) {
        return kMoveTable[0];
    }
    return kMoveTable[idx];
}

}  // namespace sf2::core
