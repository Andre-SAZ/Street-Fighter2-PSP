#pragma once

#include "core/fixed.h"
#include "core/move_data.h"

#include <cstdint>

namespace sf2::core {

inline constexpr uint8_t kMaxMoveSlots = 12;

struct FighterProfile {
    CharacterId id = CharacterId::Ryu;
    const char* name = "RYU";
    const char* country = "JAPAN";
    const char* sheet_path = "assets/fighters/ryu.png";
    const char* sheet_p2_path = "assets/fighters/ryu_p2.png";
    const char* stage_path = "assets/stages/ryu.png";
    const char* win_quote = "YOU MUST DEFEAT SHENG LONG TO STAND A CHANCE!";

    int16_t map_x = 396;
    int16_t map_y = 68;

    uint8_t color_r = 232;
    uint8_t color_g = 236;
    uint8_t color_b = 245;

    Fixed walk_forward_speed = fixed_from_fraction(5, 2);
    Fixed walk_back_speed    = fixed_from_fraction(9, 5);
    Fixed jump_vel_y         = to_fixed(-11);
    int16_t max_health       = 1000;

    MoveId move_slots[kMaxMoveSlots] = {};
};

inline constexpr FighterProfile kFighterProfiles[static_cast<uint8_t>(CharacterId::Count)] = {
    FighterProfile{
        CharacterId::Ryu, "RYU", "JAPAN", "assets/fighters/ryu.png", "assets/fighters/ryu_p2.png", "assets/stages/ryu.png",
        "YOU MUST DEFEAT SHENG LONG TO STAND A CHANCE!",
        252, 86, 232, 236, 245,
        fixed_from_fraction(5, 2), fixed_from_fraction(9, 5), to_fixed(-11), 1000,
        { MoveId::Shoryuken, MoveId::Hadouken, MoveId::Tatsumaki, MoveId::Throw,
          MoveId::CrouchKick, MoveId::CrouchPunch, MoveId::StandKick, MoveId::StandPunch,
          MoveId::JumpKick, MoveId::JumpPunch }
    },
    FighterProfile{
        CharacterId::Honda, "E.HONDA", "JAPAN", "assets/fighters/honda.png", "assets/fighters/honda_p2.png", "assets/stages/honda.png",
        "CAN ANYONE STOP MY HUNDRED HAND SLAP?",
        260, 58, 72, 138, 215,
        fixed_from_fraction(11, 5), fixed_from_fraction(8, 5), to_fixed(-10), 1120,
        { MoveId::SumoHeadbutt, MoveId::Throw, MoveId::CrouchKick, MoveId::CrouchPunch,
          MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick, MoveId::JumpPunch,
          MoveId::None, MoveId::None }
    },
    FighterProfile{
        CharacterId::Blanka, "BLANKA", "BRAZIL", "assets/fighters/blanka.png", "assets/fighters/blanka_p2.png", "assets/stages/blanka.png",
        "SEEING YOU IN ACTION IS A JOKE!",
        316, 108, 72, 198, 68,
        fixed_from_fraction(13, 5), fixed_from_fraction(2, 1), fixed_from_fraction(-57, 5), 1020,
        { MoveId::RollingAttack, MoveId::Throw, MoveId::CrouchKick, MoveId::CrouchPunch,
          MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick, MoveId::JumpPunch,
          MoveId::None, MoveId::None }
    },
    FighterProfile{
        CharacterId::Guile, "GUILE", "U.S.A.", "assets/fighters/guile.png", "assets/fighters/guile_p2.png", "assets/stages/guile.png",
        "GO HOME AND BE A FAMILY MAN!",
        290, 48, 76, 148, 72,
        fixed_from_fraction(12, 5), fixed_from_fraction(19, 10), to_fixed(-11), 1050,
        { MoveId::FlashKick, MoveId::SonicBoom, MoveId::Throw, MoveId::CrouchKick,
          MoveId::CrouchPunch, MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick,
          MoveId::JumpPunch, MoveId::None }
    },
    FighterProfile{
        CharacterId::Ken, "KEN", "U.S.A.", "assets/fighters/ken.png", "assets/fighters/ken_p2.png", "assets/stages/ken.png",
        "ATTACK ME IF YOU DARE! I WILL CRUSH YOU!",
        328, 38, 218, 52, 56,
        fixed_from_fraction(27, 10), fixed_from_fraction(19, 10), to_fixed(-11), 1000,
        { MoveId::Shoryuken, MoveId::Hadouken, MoveId::Tatsumaki, MoveId::Throw,
          MoveId::CrouchKick, MoveId::CrouchPunch, MoveId::StandKick, MoveId::StandPunch,
          MoveId::JumpKick, MoveId::JumpPunch }
    },
    FighterProfile{
        CharacterId::ChunLi, "CHUN-LI", "CHINA", "assets/fighters/chunli.png", "assets/fighters/chunli_p2.png", "assets/stages/chunli.png",
        "I AM THE STRONGEST WOMAN IN THE WORLD!",
        226, 44, 56, 128, 228,
        fixed_from_fraction(31, 10), fixed_from_fraction(23, 10), fixed_from_fraction(-59, 5), 950,
        { MoveId::LightningLegs, MoveId::Kikoken, MoveId::Throw, MoveId::CrouchKick,
          MoveId::CrouchPunch, MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick,
          MoveId::JumpPunch, MoveId::None }
    },
    FighterProfile{
        CharacterId::Zangief, "ZANGIEF", "U.S.S.R.", "assets/fighters/zangief.png", "assets/fighters/zangief_p2.png", "assets/stages/zangief.png",
        "NEXT TIME WE MEET I AM GONNA BREAK YOUR ARMS!",
        176, 48, 205, 48, 42,
        fixed_from_fraction(19, 10), fixed_from_fraction(3, 2), to_fixed(-10), 1200,
        { MoveId::SpinningPiledriver, MoveId::Throw, MoveId::CrouchKick, MoveId::CrouchPunch,
          MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick, MoveId::JumpPunch,
          MoveId::None, MoveId::None }
    },
    FighterProfile{
        CharacterId::Dhalsim, "DHALSIM", "INDIA", "assets/fighters/dhalsim.png", "assets/fighters/dhalsim_p2.png", "assets/stages/dhalsim.png",
        "NOW YOU HAVE REALIZED THE INNER MYSTERIES OF YOGA!",
        180, 84, 232, 168, 52,
        fixed_from_fraction(9, 5), fixed_from_fraction(8, 5), fixed_from_fraction(-52, 5), 960,
        { MoveId::YogaFire, MoveId::Throw, MoveId::CrouchKick, MoveId::CrouchPunch,
          MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick, MoveId::JumpPunch,
          MoveId::None, MoveId::None }
    },
    FighterProfile{
        CharacterId::Balrog, "BALROG", "U.S.A.", "assets/fighters/balrog.png", "assets/fighters/balrog_p2.png", "assets/stages/balrog.png",
        "HEY! WHAT HAPPENED? I AM NOT THROUGH WITH YOU YET!",
        334, 74, 54, 92, 185,
        fixed_from_fraction(26, 10), fixed_from_fraction(2, 1), to_fixed(-11), 1100,
        { MoveId::DashStraight, MoveId::Throw, MoveId::CrouchKick, MoveId::CrouchPunch,
          MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick, MoveId::JumpPunch,
          MoveId::None, MoveId::None }
    },
    FighterProfile{
        CharacterId::Sagat, "SAGAT", "THAILAND", "assets/fighters/sagat.png", "assets/fighters/sagat_p2.png", "assets/stages/sagat.png",
        "YOU ARE NOT A WARRIOR! YOU ARE A BEGINNER!",
        220, 102, 224, 154, 48,
        fixed_from_fraction(23, 10), fixed_from_fraction(9, 5), to_fixed(-11), 1120,
        { MoveId::Shoryuken, MoveId::TigerShot, MoveId::Throw, MoveId::CrouchKick,
          MoveId::CrouchPunch, MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick,
          MoveId::JumpPunch, MoveId::None }
    },
    FighterProfile{
        CharacterId::Vega, "VEGA", "SPAIN", "assets/fighters/vega.png", "assets/fighters/vega_p2.png", "assets/stages/vega.png",
        "HANDSOME FIGHTERS NEVER LOSE BATTLES!",
        130, 38, 220, 72, 152,
        fixed_from_fraction(32, 10), fixed_from_fraction(12, 5), fixed_from_fraction(-60, 5), 960,
        { MoveId::FlyingBarcelona, MoveId::Throw, MoveId::CrouchKick, MoveId::CrouchPunch,
          MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick, MoveId::JumpPunch,
          MoveId::None, MoveId::None }
    },
    FighterProfile{
        CharacterId::Bison, "M.BISON", "THAILAND", "assets/fighters/bison.png", "assets/fighters/bison_p2.png", "assets/stages/bison.png",
        "GET LOST! YOU CANNOT COMPARE WITH MY POWERS!",
        220, 102, 188, 32, 46,
        fixed_from_fraction(29, 10), fixed_from_fraction(11, 5), fixed_from_fraction(-56, 5), 1140,
        { MoveId::PsychoCrusher, MoveId::Throw, MoveId::CrouchKick, MoveId::CrouchPunch,
          MoveId::StandKick, MoveId::StandPunch, MoveId::JumpKick, MoveId::JumpPunch,
          MoveId::None, MoveId::None }
    },
};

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
