#pragma once

#include "core/fighter_def.h"
#include "core/game_state.h"
#include "core/input.h"
#include "core/move_data.h"

#include <cstdint>
#include <type_traits>

namespace sf2::world {

inline constexpr uint8_t kAvatarPaletteCount = 6;
inline constexpr uint8_t kAvatarSkinToneCount = 4;
inline constexpr uint8_t kAvatarHairColorCount = 6;
inline constexpr uint8_t kAvatarBuildCount = 3;
inline constexpr uint8_t kAvatarSpecialSlots = 4;
inline constexpr uint8_t kAvatarNameMaxLen = 10;

struct AvatarPalettePreset {
    const char* name = "WHITE DOJO";
    uint8_t cloth_r = 236;
    uint8_t cloth_g = 240;
    uint8_t cloth_b = 248;
    uint8_t trim_r = 220;
    uint8_t trim_g = 48;
    uint8_t trim_b = 48;
};

struct AvatarColorSwatch {
    const char* name = "DEFAULT";
    uint8_t r = 238;
    uint8_t g = 190;
    uint8_t b = 148;
};

struct AvatarBuildPreset {
    const char* name = "BALANCED";
    const char* desc = "+0 HP  ALL-ROUNDER";
    int16_t bonus_hp = 0;
};

struct AvatarSlotBinding {
    const char* cmd_label = "QCF + P";
    sf2::core::MotionType motion = sf2::core::MotionType::QuarterCircleForward;
    uint16_t button_mask = sf2::core::kAnyPunchMask;
};

// Flat POD Avatar profile (100% serializable inside WorldTourSave).
struct AvatarProfile {
    char name[12] = {'R', 'O', 'O', 'K', 'I', 'E', '\0'};
    sf2::core::CharacterId base_style = sf2::core::CharacterId::Ryu;
    uint8_t palette_id = 0;    // 0..5 outfit palette
    uint8_t skin_tone = 0;     // 0..3 skin tone
    uint8_t hair_color = 0;    // 0..5 hair color
    uint8_t build_type = 0;    // 0..2 body/vitality archetype
    uint8_t level = 1;
    int16_t bonus_hp = 0;
    uint32_t xp = 0;
    uint32_t unlocked_moves_mask = 0;
    sf2::core::MoveId equipped_specials[kAvatarSpecialSlots] = {};
};

static_assert(std::is_trivially_copyable_v<AvatarProfile>, "AvatarProfile must be flat POD for binary save");

void avatar_init_default(AvatarProfile& profile);
void avatar_set_name(AvatarProfile& profile, const char* name);
void avatar_apply_creation_defaults(AvatarProfile& profile);
sf2::core::MoveId avatar_get_starting_move(sf2::core::CharacterId style);

bool avatar_is_move_unlocked(const AvatarProfile& profile, sf2::core::MoveId id);
void avatar_unlock_move(AvatarProfile& profile, sf2::core::MoveId id);
int16_t avatar_compute_max_hp(const AvatarProfile& profile);

// Injects the Avatar's base style, vitality, and 4 custom special slots into GameState.
void avatar_apply_to_match(
    const AvatarProfile& profile,
    sf2::core::GameState& state,
    uint8_t player_idx = 0
);

const AvatarPalettePreset& avatar_get_palette(uint8_t palette_id);
const AvatarColorSwatch& avatar_get_skin_tone(uint8_t skin_id);
const AvatarColorSwatch& avatar_get_hair_color(uint8_t hair_id);
const AvatarBuildPreset& avatar_get_build(uint8_t build_id);
const AvatarSlotBinding& avatar_get_slot_binding(uint8_t slot_idx);

}  // namespace sf2::world
