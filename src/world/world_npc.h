#pragma once

#include "core/move_data.h"
#include "world/master_db.h"

#include <cstdint>

namespace sf2::world {

enum class FacingDir : uint8_t {
    Down = 0,
    Up,
    Left,
    Right
};

struct WorldNpc {
    const char* name = "NPC";
    const char* role_badge = "MASTER";
    bool is_master = true;
    MasterId master_id = MasterId::Ryu;
    sf2::core::CharacterId challenger_char = sf2::core::CharacterId::Ken;
    const char* stage_path = "assets/stages/ryu.png";
    uint8_t cpu_difficulty = 2;
    uint8_t sprite_row = 0;  // 0..15 row in assets/world/world_chars.png

    int16_t x = 0;
    int16_t y = 0;
    FacingDir facing = FacingDir::Down;

    uint8_t primary_r = 220;
    uint8_t primary_g = 220;
    uint8_t primary_b = 230;
    uint8_t accent_r = 220;
    uint8_t accent_g = 48;
    uint8_t accent_b = 48;

    const char* talk_line = "";
};

inline constexpr uint8_t kMaxMapNpcs = 6;

}  // namespace sf2::world
