#pragma once

#include "core/move_data.h"

#include <cstdint>

namespace sf2::world {

inline constexpr int16_t kTileSize = 16;
inline constexpr int16_t kMapCols = 40;  // 40 * 16 = 640 px (> 480 viewport)
inline constexpr int16_t kMapRows = 26;  // 26 * 16 = 416 px (> 272 viewport)
inline constexpr int16_t kMapPixelWidth = kMapCols * kTileSize;
inline constexpr int16_t kMapPixelHeight = kMapRows * kTileSize;
inline constexpr uint16_t kNumDistricts = 4;

enum class DistrictId : uint16_t {
    MetroDojo = 0,
    HarborBase = 1,
    WorldArena = 2,
    ShadalooHQ = 3
};

struct DistrictLandmark {
    const char* label = "";
    int16_t x = 0;
    int16_t y = 0;
};

struct DistrictInfo {
    uint16_t id = 0;
    const char* name = "";
    const char* region = "";
    const char* masters_summary = "";
    int16_t spawn_x = 200;
    int16_t spawn_y = 168;
    int16_t map_pin_x = 240;
    int16_t map_pin_y = 120;
    sf2::core::CharacterId bgm_char = sf2::core::CharacterId::Ryu;
    uint8_t base_cpu_diff = 2;
    DistrictLandmark landmarks[3] = {};
};

enum class TileId : uint8_t {
    Sidewalk = 0,
    Asphalt,
    RoadLine,
    Crosswalk,
    DojoFloor,
    Tatami,
    RingMat,
    PlazaTile,
    // Solid / collidable tiles (>= BrickWall)
    BrickWall,
    RoofTop,
    DojoWall,
    NeonSign,
    Tree,
    StreetProp,
    Fence,
    Crate,
    Count
};

const DistrictInfo& district_get_info(uint16_t map_id);

TileId tilemap_get(uint16_t map_id, int16_t col, int16_t row);
TileId tilemap_get(int16_t col, int16_t row);
bool tile_is_solid(TileId t);

bool tilemap_rect_collides(uint16_t map_id, int16_t center_x, int16_t center_y, int16_t half_w, int16_t half_h);
bool tilemap_rect_collides(int16_t center_x, int16_t center_y, int16_t half_w, int16_t half_h);

// Moves an entity by (dx, dy) with axis-separated wall sliding so corners never snag on D-Pad.
void tilemap_move_and_slide(
    uint16_t map_id,
    int16_t& x,
    int16_t& y,
    int16_t dx,
    int16_t dy,
    int16_t half_w,
    int16_t half_h
);
void tilemap_move_and_slide(
    int16_t& x,
    int16_t& y,
    int16_t dx,
    int16_t dy,
    int16_t half_w,
    int16_t half_h
);

// Centers 480x272 PSP camera on target and clamps cleanly to map boundaries.
void tilemap_update_camera(
    int16_t target_x,
    int16_t target_y,
    int16_t& out_cam_x,
    int16_t& out_cam_y
);

}  // namespace sf2::world
