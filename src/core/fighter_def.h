#pragma once

#include "core/fixed.h"
#include "core/move_data.h"

#include <cstdint>

namespace sf2::core {

inline constexpr uint8_t kMaxMoveSlots = 10;

struct FighterProfile {
    CharacterId id = CharacterId::Ryu;
    const char* name = "RYU";
    const char* country = "JAPAN";
    const char* sheet_path = "assets/fighters/ryu.png";

    // World map pin coordinates on 480x272 Player Select screen
    int16_t map_x = 390;
    int16_t map_y = 74;

    // Emblem accent color (RGB)
    uint8_t color_r = 230;
    uint8_t color_g = 234;
    uint8_t color_b = 244;

    Fixed walk_forward_speed = fixed_from_fraction(5, 2);
    Fixed walk_back_speed    = fixed_from_fraction(9, 5);
    Fixed jump_vel_y         = to_fixed(-11);
    int16_t max_health       = 1000;

    MoveId move_slots[kMaxMoveSlots] = {};
};

inline constexpr FighterProfile kFighterProfiles[static_cast<uint8_t>(CharacterId::Count)] = {
    // 0: Ryu
    FighterProfile{
        CharacterId::Ryu, "RYU", "JAPAN", "assets/fighters/ryu.png",
        396, 68, 232, 236, 245,
        fixed_from_fraction(5, 2), fixed_from_fraction(9, 5), to_fixed(-11), 1000,
        { MoveId::Shoryuken, MoveId::Hadouken, MoveId::Tatsumaki, MoveId::Throw,
          MoveId::CrouchKick, MoveId::CrouchPunch, MoveId::StandKick, MoveId::StandPunch,
          MoveId::JumpKick, MoveId::JumpPunch }
    },
    // 1: E. Honda
    FighterProfile{
        CharacterId::Honda, "E.HONDA", "JAPAN", "assets/fighters/honda.png",
        406, 78, 72, 138, 215,
        fixed_from_fraction(11, 5), fixed_from_fraction(8, 5), to_fixed(-10), 1120,
        { MoveId::SumoHeadbutt, MoveId::Throw, MoveId::CrouchKick, MoveId::CrouchPunch,
          MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick, MoveId::JumpPunch,
          MoveId::None, MoveId::None }
    },
    // 2: Blanka
    FighterProfile{
        CharacterId::Blanka, "BLANKA", "BRAZIL", "assets/fighters/blanka.png",
        178, 114, 72, 198, 68,
        fixed_from_fraction(13, 5), fixed_from_fraction(2, 1), fixed_from_fraction(-57, 5), 1020,
        { MoveId::RollingAttack, MoveId::Throw, MoveId::CrouchKick, MoveId::CrouchPunch,
          MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick, MoveId::JumpPunch,
          MoveId::None, MoveId::None }
    },
    // 3: Guile
    FighterProfile{
        CharacterId::Guile, "GUILE", "U.S.A.", "assets/fighters/guile.png",
        118, 66, 76, 148, 72,
        fixed_from_fraction(12, 5), fixed_from_fraction(19, 10), to_fixed(-11), 1050,
        { MoveId::FlashKick, MoveId::SonicBoom, MoveId::Throw, MoveId::CrouchKick,
          MoveId::CrouchPunch, MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick,
          MoveId::JumpPunch, MoveId::None }
    },
    // 4: Ken
    FighterProfile{
        CharacterId::Ken, "KEN", "U.S.A.", "assets/fighters/ken.png",
        142, 74, 218, 52, 56,
        fixed_from_fraction(27, 10), fixed_from_fraction(19, 10), to_fixed(-11), 1000,
        { MoveId::Shoryuken, MoveId::Hadouken, MoveId::Tatsumaki, MoveId::Throw,
          MoveId::CrouchKick, MoveId::CrouchPunch, MoveId::StandKick, MoveId::StandPunch,
          MoveId::JumpKick, MoveId::JumpPunch }
    },
    // 5: Chun-Li
    FighterProfile{
        CharacterId::ChunLi, "CHUN-LI", "CHINA", "assets/fighters/chunli.png",
        352, 76, 56, 128, 228,
        fixed_from_fraction(31, 10), fixed_from_fraction(23, 10), fixed_from_fraction(-59, 5), 950,
        { MoveId::LightningLegs, MoveId::Kikoken, MoveId::Throw, MoveId::CrouchKick,
          MoveId::CrouchPunch, MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick,
          MoveId::JumpPunch, MoveId::None }
    },
    // 6: Zangief
    FighterProfile{
        CharacterId::Zangief, "ZANGIEF", "U.S.S.R.", "assets/fighters/zangief.png",
        312, 46, 205, 48, 42,
        fixed_from_fraction(19, 10), fixed_from_fraction(3, 2), to_fixed(-10), 1200,
        { MoveId::SpinningPiledriver, MoveId::Throw, MoveId::CrouchKick, MoveId::CrouchPunch,
          MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick, MoveId::JumpPunch,
          MoveId::None, MoveId::None }
    },
    // 7: Dhalsim
    FighterProfile{
        CharacterId::Dhalsim, "DHALSIM", "INDIA", "assets/fighters/dhalsim.png",
        322, 92, 232, 168, 52,
        fixed_from_fraction(9, 5), fixed_from_fraction(8, 5), fixed_from_fraction(-52, 5), 960,
        { MoveId::YogaFire, MoveId::Throw, MoveId::CrouchKick, MoveId::CrouchPunch,
          MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick, MoveId::JumpPunch,
          MoveId::None, MoveId::None }
    },
    // 8: Balrog (Boxer)
    FighterProfile{
        CharacterId::Balrog, "BALROG", "U.S.A.", "assets/fighters/balrog.png",
        104, 78, 54, 92, 185,
        fixed_from_fraction(26, 10), fixed_from_fraction(2, 1), to_fixed(-11), 1100,
        { MoveId::DashStraight, MoveId::Throw, MoveId::CrouchKick, MoveId::CrouchPunch,
          MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick, MoveId::JumpPunch,
          MoveId::None, MoveId::None }
    },
    // 9: Sagat
    FighterProfile{
        CharacterId::Sagat, "SAGAT", "THAILAND", "assets/fighters/sagat.png",
        356, 98, 224, 154, 48,
        fixed_from_fraction(23, 10), fixed_from_fraction(9, 5), to_fixed(-11), 1120,
        { MoveId::Shoryuken, MoveId::TigerShot, MoveId::Throw, MoveId::CrouchKick,
          MoveId::CrouchPunch, MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick,
          MoveId::JumpPunch, MoveId::None }
    },
    // 10: Vega (Claw)
    FighterProfile{
        CharacterId::Vega, "VEGA", "SPAIN", "assets/fighters/vega.png",
        232, 68, 220, 72, 152,
        fixed_from_fraction(32, 10), fixed_from_fraction(12, 5), fixed_from_fraction(-60, 5), 960,
        { MoveId::FlyingBarcelona, MoveId::Throw, MoveId::CrouchKick, MoveId::CrouchPunch,
          MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick, MoveId::JumpPunch,
          MoveId::None, MoveId::None }
    },
    // 11: M. Bison (Dictator)
    FighterProfile{
        CharacterId::Bison, "M.BISON", "THAILAND", "assets/fighters/bison.png",
        366, 104, 188, 32, 46,
        fixed_from_fraction(29, 10), fixed_from_fraction(11, 5), fixed_from_fraction(-56, 5), 1140,
        { MoveId::PsychoCrusher, MoveId::Throw, MoveId::CrouchKick, MoveId::CrouchPunch,
          MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick, MoveId::JumpPunch,
          MoveId::None, MoveId::None }
    },
};

// Classic SF2 Turbo 2x6 Character Select Grid Order:
// Row 0: RYU, E.HONDA, BLANKA, GUILE, BALROG, VEGA
// Row 1: KEN, CHUN-LI, ZANGIEF, DHALSIM, SAGAT, M.BISON
inline constexpr CharacterId kSelectGridOrder[12] = {
    CharacterId::Ryu,    CharacterId::Honda,   CharacterId::Blanka,
    CharacterId::Guile,  CharacterId::Balrog,  CharacterId::Vega,
    CharacterId::Ken,    CharacterId::ChunLi,  CharacterId::Zangief,
    CharacterId::Dhalsim, CharacterId::Sagat,  CharacterId::Bison
};

constexpr const FighterProfile& get_fighter_profile(CharacterId id) {
    const uint8_t idx = static_cast<uint8_t>(id);
    if (idx >= static_cast<uint8_t>(CharacterId::Count)) {
        return kFighterProfiles[0];
    }
    return kFighterProfiles[idx];
}

}  // namespace sf2::core
