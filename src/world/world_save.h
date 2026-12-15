#pragma once

#include "world/avatar.h"
#include "world/master_db.h"

#include <cstdint>
#include <type_traits>

namespace sf2::world {

inline constexpr uint32_t kWorldSaveMagic = 0x57324653u;  // "SF2W" little-endian
inline constexpr uint16_t kWorldSaveVersion = 2;
inline constexpr const char* kDefaultWorldSavePath = "world_tour.sav";

// Flat, pointer-free binary save structure for PSP Memory Stick persistence.
struct WorldTourSave {
    uint32_t magic = kWorldSaveMagic;
    uint16_t version = kWorldSaveVersion;
    uint16_t map_id = 0;

    int16_t player_x = 200;
    int16_t player_y = 168;
    uint8_t player_facing = 0;
    uint8_t avatar_created = 0;

    // 5-Chapter Story Campaign progress
    uint8_t story_chapter = 1;            // 1..5
    uint8_t story_step = 0;               // Sub-objective within chapter
    uint8_t unlocked_districts_mask = 1;  // Bitmask for 4 districts (bit 0 = Metro City)
    uint8_t pad_story = 0;
    uint16_t masters_defeated_mask = 0;   // Bitmask for 12 SF2 Turbo masters
    uint16_t pad_masters = 0;

    AvatarProfile avatar = {};
    uint8_t master_affinity[kTotalMasterSlots] = {};
    uint8_t pad_align[3] = {};

    uint32_t total_fights = 0;
    uint32_t total_wins = 0;
    uint32_t checksum = 0;
};

static_assert(std::is_trivially_copyable_v<WorldTourSave>, "WorldTourSave must be flat POD");

void world_save_init_default(WorldTourSave& save);
bool world_save_write(const WorldTourSave& save, const char* path = kDefaultWorldSavePath);
bool world_save_read(WorldTourSave& out_save, const char* path = kDefaultWorldSavePath);

}  // namespace sf2::world
