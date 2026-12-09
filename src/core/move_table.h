#pragma once

#include "core/input.h"
#include "core/move_data.h"

namespace sf2::core {

inline constexpr MoveDef kMoveTable[static_cast<uint8_t>(MoveId::Count)] = {
    // MoveId::None
    MoveDef{},

    // StandPunch
    MoveDef{
        MoveId::StandPunch, 5, 4, 11, 85, 0, 15, 11, 6,
        to_fixed(18), to_fixed(14), HitHeight::Mid,
        true, false, false, false, 0, 0, 0,
        BoxDef{16, 48, 42, 18}, false, 0, 0, BoxDef{},
        MotionType::None, kAnyPunchMask, false
    },

    // StandKick
    MoveDef{
        MoveId::StandKick, 7, 5, 13, 100, 0, 17, 13, 7,
        to_fixed(22), to_fixed(16), HitHeight::Mid,
        true, false, false, false, 0, 0, 0,
        BoxDef{16, 44, 48, 22}, false, 0, 0, BoxDef{},
        MotionType::None, kAnyKickMask, false
    },

    // CrouchPunch
    MoveDef{
        MoveId::CrouchPunch, 4, 3, 8, 60, 0, 12, 9, 5,
        to_fixed(12), to_fixed(10), HitHeight::Mid,
        true, false, false, false, 0, 0, 0,
        BoxDef{14, 30, 38, 16}, false, 0, 0, BoxDef{},
        MotionType::None, kAnyPunchMask, true
    },

    // CrouchKick (low sweep + knockdown)
    MoveDef{
        MoveId::CrouchKick, 6, 4, 15, 90, 0, 16, 12, 7,
        to_fixed(18), to_fixed(14), HitHeight::Low,
        true, false, true, false, 0, 0, 0,
        BoxDef{14, 4, 48, 16}, false, 0, 0, BoxDef{},
        MotionType::None, kAnyKickMask, true
    },

    // JumpPunch (overhead)
    MoveDef{
        MoveId::JumpPunch, 4, 12, 6, 85, 0, 16, 12, 6,
        to_fixed(14), to_fixed(12), HitHeight::High,
        false, true, false, false, 0, 0, 0,
        BoxDef{12, 26, 36, 24}, false, 0, 0, BoxDef{},
        MotionType::None, kAnyPunchMask, false
    },

    // JumpKick (deep overhead)
    MoveDef{
        MoveId::JumpKick, 5, 14, 6, 105, 0, 18, 14, 7,
        to_fixed(16), to_fixed(14), HitHeight::High,
        false, true, false, false, 0, 0, 0,
        BoxDef{14, 12, 44, 28}, false, 0, 0, BoxDef{},
        MotionType::None, kAnyKickMask, false
    },

    // Hadouken (Ryu / Ken: QCF + Punch)
    MoveDef{
        MoveId::Hadouken, 11, 1, 24, 95, 15, 18, 14, 7,
        to_fixed(22), to_fixed(16), HitHeight::Mid,
        false, false, false, false, 0, 0, 0,
        BoxDef{}, true, 11, fixed_from_fraction(9, 2), BoxDef{28, 44, 24, 18},
        MotionType::QuarterCircleForward, kAnyPunchMask, false
    },

    // Shoryuken (Ryu / Ken: DP + Punch)
    MoveDef{
        MoveId::Shoryuken, 3, 12, 22, 145, 20, 22, 16, 9,
        to_fixed(26), to_fixed(20), HitHeight::Mid,
        false, false, true, false, 8,
        fixed_from_fraction(2, 1), to_fixed(-10),
        BoxDef{14, 34, 36, 56}, false, 0, 0, BoxDef{},
        MotionType::DragonPunch, kAnyPunchMask, false
    },

    // Tatsumaki (Ryu / Ken: QCB + Kick — 3-hit spinning hurricane kick!)
    MoveDef{
        MoveId::Tatsumaki, 6, 21, 12, 50, 7, 18, 12, 5,
        to_fixed(10), to_fixed(8), HitHeight::Mid,
        false, false, true, false, 0,
        fixed_from_fraction(18, 5), to_fixed(-3),
        BoxDef{-10, 32, 54, 26}, false, 0, 0, BoxDef{},
        MotionType::QuarterCircleBack, kAnyKickMask, false
    },

    // SonicBoom (Guile: Charge Back -> Fwd + Punch)
    MoveDef{
        MoveId::SonicBoom, 9, 1, 16, 90, 15, 17, 14, 7,
        to_fixed(20), to_fixed(15), HitHeight::Mid,
        false, false, false, false, 0, 0, 0,
        BoxDef{}, true, 9, fixed_from_fraction(5, 1), BoxDef{28, 46, 26, 16},
        MotionType::ChargeBackForward, kAnyPunchMask, false
    },

    // FlashKick (Guile: Charge Down -> Up + Kick)
    MoveDef{
        MoveId::FlashKick, 4, 13, 24, 150, 20, 22, 16, 9,
        to_fixed(28), to_fixed(20), HitHeight::Mid,
        false, false, true, false, 8,
        fixed_from_fraction(3, 2), to_fixed(-10),
        BoxDef{6, 36, 52, 56}, false, 0, 0, BoxDef{},
        MotionType::ChargeDownUp, kAnyKickMask, false
    },

    // Kikoken (Chun-Li: QCF + Punch)
    MoveDef{
        MoveId::Kikoken, 10, 1, 20, 85, 14, 16, 13, 6,
        to_fixed(18), to_fixed(14), HitHeight::Mid,
        false, false, false, false, 0, 0, 0,
        BoxDef{}, true, 10, fixed_from_fraction(4, 1), BoxDef{26, 44, 22, 18},
        MotionType::QuarterCircleForward, kAnyPunchMask, false
    },

    // LightningLegs (Chun-Li: Mash Kick — true 5-hit rapid Hyakuretsukyaku!)
    MoveDef{
        MoveId::LightningLegs, 5, 25, 10, 34, 6, 16, 12, 4,
        to_fixed(7), to_fixed(6), HitHeight::Mid,
        false, false, false, false, 0, 0, 0,
        BoxDef{14, 20, 56, 48}, false, 0, 0, BoxDef{},
        MotionType::MashKick, kAnyKickMask, false
    },

    // SumoHeadbutt (E. Honda: Charge Back -> Fwd + Punch)
    MoveDef{
        MoveId::SumoHeadbutt, 5, 18, 16, 140, 20, 20, 15, 8,
        to_fixed(26), to_fixed(18), HitHeight::Mid,
        false, false, true, false, 4,
        fixed_from_fraction(22, 5), to_fixed(-2),
        BoxDef{10, 32, 48, 32}, false, 0, 0, BoxDef{},
        MotionType::ChargeBackForward, kAnyPunchMask, false
    },

    // RollingAttack (Blanka: Charge Back -> Fwd + Punch)
    MoveDef{
        MoveId::RollingAttack, 5, 18, 16, 130, 18, 20, 14, 8,
        to_fixed(26), to_fixed(22), HitHeight::Mid,
        false, false, true, false, 0,
        fixed_from_fraction(24, 5), to_fixed(-2),
        BoxDef{4, 24, 44, 38}, false, 0, 0, BoxDef{},
        MotionType::ChargeBackForward, kAnyPunchMask, false
    },

    // SpinningPiledriver (Zangief: QCF/DP + Punch close unblockable command grab!)
    MoveDef{
        MoveId::SpinningPiledriver, 3, 5, 22, 220, 0, 24, 0, 10,
        to_fixed(40), 0, HitHeight::Mid,
        false, false, true, true, 4,
        fixed_from_fraction(1, 1), to_fixed(-9),
        BoxDef{0, 24, 58, 52}, false, 0, 0, BoxDef{},
        MotionType::QuarterCircleForward, kAnyPunchMask, false
    },

    // YogaFire (Dhalsim: QCF + Punch slow high-damage fireball)
    MoveDef{
        MoveId::YogaFire, 13, 1, 24, 105, 18, 18, 14, 7,
        to_fixed(22), to_fixed(16), HitHeight::Mid,
        false, false, false, false, 0, 0, 0,
        BoxDef{}, true, 13, fixed_from_fraction(3, 1), BoxDef{26, 44, 24, 20},
        MotionType::QuarterCircleForward, kAnyPunchMask, false
    },

    // DashStraight (Balrog: Charge Back -> Fwd + Punch)
    MoveDef{
        MoveId::DashStraight, 6, 14, 14, 135, 18, 20, 15, 8,
        to_fixed(26), to_fixed(18), HitHeight::Mid,
        false, false, true, false, 0,
        fixed_from_fraction(23, 5), 0,
        BoxDef{14, 40, 48, 24}, false, 0, 0, BoxDef{},
        MotionType::ChargeBackForward, kAnyPunchMask, false
    },

    // TigerShot (Sagat: QCF + Punch fast heavy fireball)
    MoveDef{
        MoveId::TigerShot, 10, 1, 20, 110, 18, 18, 14, 7,
        to_fixed(24), to_fixed(18), HitHeight::Mid,
        false, false, false, false, 0, 0, 0,
        BoxDef{}, true, 10, fixed_from_fraction(11, 2), BoxDef{30, 52, 26, 18},
        MotionType::QuarterCircleForward, kAnyPunchMask, false
    },

    // FlyingBarcelona (Vega: Charge Down -> Up + Kick)
    MoveDef{
        MoveId::FlyingBarcelona, 5, 16, 18, 135, 18, 20, 15, 8,
        to_fixed(26), to_fixed(18), HitHeight::High,
        false, false, true, false, 4,
        fixed_from_fraction(4, 1), to_fixed(-10),
        BoxDef{8, 24, 52, 40}, false, 0, 0, BoxDef{},
        MotionType::ChargeDownUp, kAnyKickMask, false
    },

    // PsychoCrusher (M. Bison: Charge Back -> Fwd + Punch flaming torpedo!)
    MoveDef{
        MoveId::PsychoCrusher, 6, 20, 16, 155, 24, 22, 16, 9,
        to_fixed(30), to_fixed(20), HitHeight::Mid,
        false, false, true, false, 4,
        fixed_from_fraction(25, 5), to_fixed(-2),
        BoxDef{4, 30, 58, 30}, false, 0, 0, BoxDef{},
        MotionType::ChargeBackForward, kAnyPunchMask, false
    },

    // Throw (Close + Forward/Back + MP/HP: unblockable!)
    MoveDef{
        MoveId::Throw, 3, 3, 18, 130, 0, 20, 0, 8,
        to_fixed(36), 0, HitHeight::Mid,
        false, false, true, true, 0, 0, 0,
        BoxDef{4, 34, 38, 36}, false, 0, 0, BoxDef{},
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
