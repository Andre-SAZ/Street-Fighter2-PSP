#pragma once

#include "core/move_data.h"

#include <cstdint>

namespace sf2::world {

inline constexpr int16_t kTileSize = 16;
inline constexpr int16_t kMapCols = 40;  // Exterior width: 40 * 16 = 640 px
inline constexpr int16_t kMapRows = 26;  // Exterior height: 26 * 16 = 416 px
inline constexpr int16_t kInteriorCols = 20;  // Interior width: 20 * 16 = 320 px
inline constexpr int16_t kInteriorRows = 15;  // Interior height: 15 * 16 = 240 px
inline constexpr int16_t kMapPixelWidth = kMapCols * kTileSize;
inline constexpr int16_t kMapPixelHeight = kMapRows * kTileSize;

inline constexpr uint16_t kNumDistricts = 4;
inline constexpr uint16_t kTotalMaps = 12;  // 0..3 exteriors, 4..11 interiors

enum MapId : uint16_t {
    MAP_METRO_CITY = 0,
    MAP_HARBOR_BASE = 1,
    MAP_WORLD_ARENA = 2,
    MAP_SHADALOO_HQ = 3,
    // Enterable Interior Rooms
    MAP_INT_DOJO = 4,
    MAP_INT_ICPO = 5,
    MAP_INT_FIGHT_CLUB = 6,
    MAP_INT_HANGAR = 7,
    MAP_INT_SUMO_HALL = 8,
    MAP_INT_YOGA_TEMPLE = 9,
    MAP_INT_VEGAS_PIT = 10,
    MAP_INT_THRONE_ROOM = 11,
};

struct DistrictLandmark {
    const char* label = "";
    int16_t x = 0;
    int16_t y = 0;
};

struct WarpTrigger {
    int16_t tile_col = 0;
    int16_t tile_row = 0;
    uint16_t target_map = 0;
    int16_t target_x = 0;
    int16_t target_y = 0;
    uint8_t target_facing = 0;  // 0=Down, 1=Up, 2=Left, 3=Right
    const char* label = "";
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

struct MapMeta {
    uint16_t id = 0;
    uint16_t parent_district = 0;
    bool is_interior = false;
    int16_t cols = kMapCols;
    int16_t rows = kMapRows;
    const char* name = "";
    int16_t spawn_x = 200;
    int16_t spawn_y = 168;
    sf2::core::CharacterId bgm_char = sf2::core::CharacterId::Ryu;
    uint8_t warp_count = 0;
    WarpTrigger warps[4] = {};
    DistrictLandmark landmarks[3] = {};
};

// Matches the 16x8 grid in assets/world/world_tileset.png!
// Walkable tiles: 0..15 | Solid tiles: >= 16 (BrickWall)
enum class TileId : uint8_t {
    Sidewalk = 0,
    Asphalt = 1,
    RoadLine = 2,
    Crosswalk = 3,
    DojoFloor = 4,
    Tatami = 5,
    RingMat = 6,
    PlazaTile = 7,
    Grass = 8,
    PierWood = 9,
    OfficeTile = 10,
    RedCarpet = 11,
    HangarFloor = 12,
    StoneFloor = 13,
    DoorEntry = 14,   // Walkable doorway trigger!
    ExitMat = 15,     // Walkable interior exit trigger!
    // Solid / collidable tiles (>= 16)
    BrickWall = 16,
    RoofBlue = 17,
    RoofDojo = 18,
    DojoWall = 19,
    WindowWall = 20,
    NeonSign = 21,
    Tree = 22,
    StreetProp = 23,
    Fence = 24,
    Crate = 25,
    Water = 26,
    MetalWall = 27,
    ShadalooWall = 28,
    ShadalooBanner = 29,
    DojoScroll = 30,
    ComputerDesk = 31,
    PunchingBag = 32,
    ThroneChair = 33,
    CarLeft = 34,
    CarRight = 35,
    PottedPlant = 36,
    PsychoOrb = 37,
    Count
};

const DistrictInfo& district_get_info(uint16_t district_id);
const MapMeta& map_get_meta(uint16_t map_id);
const WarpTrigger* map_find_warp_at(uint16_t map_id, int16_t pixel_x, int16_t pixel_y);

TileId tilemap_get(uint16_t map_id, int16_t col, int16_t row);
TileId tilemap_get(int16_t col, int16_t row);
bool tile_is_solid(TileId t);

bool tilemap_rect_collides(uint16_t map_id, int16_t center_x, int16_t center_y, int16_t half_w, int16_t half_h);
bool tilemap_rect_collides(int16_t center_x, int16_t center_y, int16_t half_w, int16_t half_h);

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

// Centers 480x272 PSP camera on target; for small interior rooms (< 480x272), centers the room cleanly!
void tilemap_update_camera(
    uint16_t map_id,
    int16_t target_x,
    int16_t target_y,
    int16_t& out_cam_x,
    int16_t& out_cam_y
);
void tilemap_update_camera(
    int16_t target_x,
    int16_t target_y,
    int16_t& out_cam_x,
    int16_t& out_cam_y
);

}  // namespace sf2::world
