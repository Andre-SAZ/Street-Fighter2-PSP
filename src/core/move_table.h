#pragma once

#include "core/input.h"
#include "core/move_data.h"

namespace sf2::core {

// Data-driven move definitions (zero character-specific hardcoded logic).
// Future characters and World Tour avatars reference MoveId entries directly.
inline constexpr MoveDef kMoveTable[static_cast<uint8_t>(MoveId::Count)] = {
    // MoveId::None
    MoveDef{},

    // MoveId::StandPunch
    MoveDef{
        MoveId::StandPunch,
        5, 4, 11,
        85, 0, 15, 11, 6,
        to_fixed(18), to_fixed(14),
        HitHeight::Mid,
        true, false, false, false, 0,
        0, 0,
        BoxDef{16, 48, 42, 18},
        false, 0, 0, BoxDef{},
        MotionType::None, kAnyPunchMask, false
    },

    // MoveId::StandKick (high kick poke)
    MoveDef{
        MoveId::StandKick,
        7, 5, 13,
        100, 0, 17, 13, 7,
        to_fixed(22), to_fixed(16),
        HitHeight::Mid,
        true, false, false, false, 0,
        0, 0,
        BoxDef{16, 44, 48, 22},
        false, 0, 0, BoxDef{},
        MotionType::None, kAnyKickMask, false
    },

    // MoveId::CrouchPunch (fast crouching jab)
    MoveDef{
        MoveId::CrouchPunch,
        4, 3, 8,
        60, 0, 12, 9, 5,
        to_fixed(12), to_fixed(10),
        HitHeight::Mid,
        true, false, false, false, 0,
        0, 0,
        BoxDef{14, 30, 38, 16},
        false, 0, 0, BoxDef{},
        MotionType::None, kAnyPunchMask, true
    },

    // MoveId::CrouchKick (low sweep with knockdown!)
    MoveDef{
        MoveId::CrouchKick,
        6, 4, 15,
        90, 0, 16, 12, 7,
        to_fixed(18), to_fixed(14),
        HitHeight::Low,
        true, false, true, false, 0,
        0, 0,
        BoxDef{14, 4, 48, 16},
        false, 0, 0, BoxDef{},
        MotionType::None, kAnyKickMask, true
    },

    // MoveId::JumpPunch (aerial overhead)
    MoveDef{
        MoveId::JumpPunch,
        4, 12, 6,
        85, 0, 16, 12, 6,
        to_fixed(14), to_fixed(12),
        HitHeight::High,
        false, true, false, false, 0,
        0, 0,
        BoxDef{12, 26, 36, 24},
        false, 0, 0, BoxDef{},
        MotionType::None, kAnyPunchMask, false
    },

    // MoveId::JumpKick (deep aerial overhead)
    MoveDef{
        MoveId::JumpKick,
        5, 14, 6,
        105, 0, 18, 14, 7,
        to_fixed(16), to_fixed(14),
        HitHeight::High,
        false, true, false, false, 0,
        0, 0,
        BoxDef{14, 12, 44, 28},
        false, 0, 0, BoxDef{},
        MotionType::None, kAnyKickMask, false
    },

    // MoveId::Hadouken (QCF + Punch)
    MoveDef{
        MoveId::Hadouken,
        11, 1, 24,
        95, 15, 18, 14, 7,
        to_fixed(22), to_fixed(16),
        HitHeight::Mid,
        false, false, false, false, 0,
        0, 0,
        BoxDef{},
        true, 11, fixed_from_fraction(9, 2), BoxDef{28, 44, 24, 18},
        MotionType::QuarterCircleForward, kAnyPunchMask, false
    },

    // MoveId::Shoryuken (DP + Punch: invincible anti-air rising uppercut + knockdown!)
    MoveDef{
        MoveId::Shoryuken,
        3, 12, 22,
        145, 20, 22, 16, 9,
        to_fixed(26), to_fixed(20),
        HitHeight::Mid,
        false, false, true, false, 8,
        fixed_from_fraction(2, 1), to_fixed(-10),
        BoxDef{14, 34, 36, 56},
        false, 0, 0, BoxDef{},
        MotionType::DragonPunch, kAnyPunchMask, false
    },

    // MoveId::Tatsumaki (QCB + Kick: advancing spinning hurricane kick + knockdown!)
    MoveDef{
        MoveId::Tatsumaki,
        6, 20, 12,
        125, 18, 20, 14, 8,
        to_fixed(24), to_fixed(16),
        HitHeight::Mid,
        false, false, true, false, 0,
        fixed_from_fraction(18, 5), to_fixed(-3),
        BoxDef{-10, 32, 54, 26},
        false, 0, 0, BoxDef{},
        MotionType::QuarterCircleBack, kAnyKickMask, false
    },

    // MoveId::Throw (Close + Forward/Back + MP/HP: unblockable!)
    MoveDef{
        MoveId::Throw,
        3, 3, 18,
        130, 0, 20, 0, 8,
        to_fixed(36), 0,
        HitHeight::Mid,
        false, false, true, true, 0,
        0, 0,
        BoxDef{4, 34, 38, 36},
        false, 0, 0, BoxDef{},
        MotionType::CloseThrow, kBtnMP | kBtnHP, false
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
