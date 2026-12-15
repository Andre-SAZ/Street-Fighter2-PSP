#pragma once

#include "core/move_data.h"
#include "world/master_db.h"

#include <cstdint>

namespace sf2::scene {

// High-level Scene State Machine:
// Separates Classic Menu/Arcade flow, World Tour states, and the 1v1 Combat Engine.
enum class SceneId : uint8_t {
    MAIN_MENU = 0,
    WORLD_CREATE,
    WORLD_EXPLORE,
    WORLD_DIALOG,
    WORLD_CUSTOMIZE,
    WORLD_TRAVEL,
    FIGHT_1V1
};

enum class FightOrigin : uint8_t {
    Arcade = 0,
    Versus,
    WorldTour
};

// Flat payload passed when transitioning into FIGHT_1V1.
struct FightRequest {
    FightOrigin origin = FightOrigin::Arcade;
    sf2::core::CharacterId p1_char = sf2::core::CharacterId::Ryu;
    sf2::core::CharacterId p2_char = sf2::core::CharacterId::Ken;
    bool use_custom_avatar = false;
    uint8_t avatar_palette_id = 0;
    uint8_t cpu_difficulty = 3;
    bool is_master_fight = true;
    int16_t world_npc_idx = -1;
    sf2::world::MasterId world_master = sf2::world::MasterId::Ryu;
    const char* stage_path = nullptr;
};

// Flat payload returned from FIGHT_1V1 back to WORLD_EXPLORE (or Arcade/Versus).
struct FightResult {
    bool completed = false;
    bool p1_won = false;
    bool perfect = false;
    bool is_master_fight = true;
    uint8_t rounds_won_p1 = 0;
    uint8_t rounds_won_p2 = 0;
    int16_t world_npc_idx = -1;
    sf2::world::MasterId world_master = sf2::world::MasterId::Ryu;
    uint16_t xp_gained = 0;
    uint8_t affinity_gained = 0;
};

}  // namespace sf2::scene
