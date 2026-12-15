#include "world/avatar.h"

#include "core/simulation.h"

#include <cstring>

namespace sf2::world {

namespace {

using sf2::core::CharacterId;
using sf2::core::MotionType;
using sf2::core::MoveId;

constexpr AvatarPalettePreset kPalettes[kAvatarPaletteCount] = {
    {"WHITE DOJO",     236, 240, 248, 220,  48,  48},
    {"MIDNIGHT GOLD",   44,  68, 138, 242, 198,  52},
    {"CRIMSON DRAGON", 204,  42,  48, 240, 212,  68},
    {"JADE EMERALD",    48, 158,  92, 238, 232, 188},
    {"SHADOW VIOLET",  108,  54, 156,  86, 222, 238},
    {"METRO DENIM",     58, 136, 214, 245, 118,  44},
};

constexpr AvatarColorSwatch kSkinTones[kAvatarSkinToneCount] = {
    {"LIGHT",      244, 204, 168},
    {"TAN",        226, 174, 126},
    {"BRONZE",     184, 126,  82},
    {"DEEP",       126,  82,  54},
};

constexpr AvatarColorSwatch kHairColors[kAvatarHairColorCount] = {
    {"DARK BROWN",  52,  36,  28},
    {"JET BLACK",   26,  26,  34},
    {"BLONDE",     236, 202,  76},
    {"CRIMSON",    196,  42,  44},
    {"SILVER",     204, 212, 224},
    {"INDIGO",      58,  72, 164},
};

constexpr AvatarBuildPreset kBuilds[kAvatarBuildCount] = {
    {"BALANCED", "+0 HP   CLASSIC WARRIOR",  0},
    {"VANGUARD", "+50 HP  STURDY FIGHTER",  50},
    {"TITAN",    "+100 HP HEAVY BRAWLER",  100},
};

// 4 ergonomic, non-overlapping command slots tailored for the PSP D-Pad:
constexpr AvatarSlotBinding kSlotBindings[kAvatarSpecialSlots] = {
    {"D,DF,F + P", MotionType::QuarterCircleForward, sf2::core::kAnyPunchMask},
    {"D,DB,B + P", MotionType::QuarterCircleBack,    sf2::core::kAnyPunchMask},
    {"F,D,DF + P", MotionType::DragonPunch,          sf2::core::kAnyPunchMask},
    {"D,DB,B + K", MotionType::QuarterCircleBack,    sf2::core::kAnyKickMask},
};

constexpr uint32_t move_bit(MoveId id) {
    const uint8_t idx = static_cast<uint8_t>(id);
    return (idx < 32u) ? (1u << idx) : 0u;
}

}  // namespace

void avatar_set_name(AvatarProfile& profile, const char* name) {
    std::memset(profile.name, 0, sizeof(profile.name));
    if (!name || name[0] == '\0') {
        std::memcpy(profile.name, "ROOKIE", 7);
        return;
    }
    uint8_t len = 0;
    for (; name[len] != '\0' && len < kAvatarNameMaxLen; ++len) {
        char c = name[len];
        if (c >= 'a' && c <= 'z') {
            c = static_cast<char>(c - 'a' + 'A');
        }
        profile.name[len] = c;
    }
    profile.name[len] = '\0';
}

MoveId avatar_get_starting_move(CharacterId style) {
    switch (style) {
        case CharacterId::Ryu:     return MoveId::Hadouken;
        case CharacterId::Ken:     return MoveId::Shoryuken;
        case CharacterId::ChunLi:  return MoveId::LightningLegs;
        case CharacterId::Guile:   return MoveId::SonicBoom;
        case CharacterId::Honda:   return MoveId::SumoHeadbutt;
        case CharacterId::Blanka:  return MoveId::RollingAttack;
        case CharacterId::Zangief: return MoveId::SpinningPiledriver;
        case CharacterId::Dhalsim: return MoveId::YogaFire;
        case CharacterId::Balrog:  return MoveId::DashStraight;
        case CharacterId::Vega:    return MoveId::FlyingBarcelona;
        case CharacterId::Sagat:   return MoveId::TigerShot;
        case CharacterId::Bison:   return MoveId::PsychoCrusher;
        default:                   return MoveId::Hadouken;
    }
}

void avatar_init_default(AvatarProfile& profile) {
    profile = AvatarProfile{};
    avatar_set_name(profile, "ROOKIE");
    profile.base_style = CharacterId::Ryu;
    profile.palette_id = 0;
    profile.skin_tone = 0;
    profile.hair_color = 0;
    profile.build_type = 0;
    profile.level = 1;
    profile.bonus_hp = 0;
    profile.xp = 0;
    profile.unlocked_moves_mask = move_bit(MoveId::Hadouken);
    profile.equipped_specials[0] = MoveId::Hadouken;
    profile.equipped_specials[1] = MoveId::None;
    profile.equipped_specials[2] = MoveId::None;
    profile.equipped_specials[3] = MoveId::None;
}

void avatar_apply_creation_defaults(AvatarProfile& profile) {
    profile.level = 1;
    profile.xp = 0;
    profile.bonus_hp = avatar_get_build(profile.build_type).bonus_hp;
    const MoveId starter = avatar_get_starting_move(profile.base_style);
    profile.unlocked_moves_mask = move_bit(starter);
    profile.equipped_specials[0] = starter;
    profile.equipped_specials[1] = MoveId::None;
    profile.equipped_specials[2] = MoveId::None;
    profile.equipped_specials[3] = MoveId::None;
}

bool avatar_is_move_unlocked(const AvatarProfile& profile, MoveId id) {
    if (id == MoveId::None) return true;
    return (profile.unlocked_moves_mask & move_bit(id)) != 0u;
}

void avatar_unlock_move(AvatarProfile& profile, MoveId id) {
    if (id == MoveId::None) return;
    profile.unlocked_moves_mask |= move_bit(id);
}

int16_t avatar_compute_max_hp(const AvatarProfile& profile) {
    const auto& base = sf2::core::get_fighter_profile(profile.base_style);
    const int32_t total = static_cast<int32_t>(base.max_health) +
                          static_cast<int32_t>(profile.bonus_hp) +
                          static_cast<int32_t>(profile.level > 1 ? (profile.level - 1) * 15 : 0);
    return static_cast<int16_t>((total > 1500) ? 1500 : total);
}

void avatar_apply_to_match(
    const AvatarProfile& profile,
    sf2::core::GameState& state,
    uint8_t player_idx
) {
    MotionType motions[kAvatarSpecialSlots] = {};
    uint16_t buttons[kAvatarSpecialSlots] = {};
    for (uint8_t s = 0; s < kAvatarSpecialSlots; ++s) {
        motions[s] = kSlotBindings[s].motion;
        buttons[s] = kSlotBindings[s].button_mask;
    }
    sf2::core::sim_configure_custom_fighter(
        state,
        player_idx,
        profile.base_style,
        avatar_compute_max_hp(profile),
        profile.equipped_specials,
        motions,
        buttons
    );
}

const AvatarPalettePreset& avatar_get_palette(uint8_t palette_id) {
    return kPalettes[palette_id % kAvatarPaletteCount];
}

const AvatarColorSwatch& avatar_get_skin_tone(uint8_t skin_id) {
    return kSkinTones[skin_id % kAvatarSkinToneCount];
}

const AvatarColorSwatch& avatar_get_hair_color(uint8_t hair_id) {
    return kHairColors[hair_id % kAvatarHairColorCount];
}

const AvatarBuildPreset& avatar_get_build(uint8_t build_id) {
    return kBuilds[build_id % kAvatarBuildCount];
}

const AvatarSlotBinding& avatar_get_slot_binding(uint8_t slot_idx) {
    return kSlotBindings[slot_idx % kAvatarSpecialSlots];
}

}  // namespace sf2::world
