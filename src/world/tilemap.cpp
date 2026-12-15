#include "world/tilemap.h"

#include "core/game_state.h"

namespace sf2::world {

namespace {

// Legend for all 4 World Tour Districts (40 cols x 26 rows = 640x416 px):
// '.' = Sidewalk     ',' = Asphalt      '=' = RoadLine     '#' = Crosswalk
// 'd' = DojoFloor    't' = Tatami       'r' = RingMat      'p' = PlazaTile
// 'B' = BrickWall    'R' = RoofTop      'W' = DojoWall     'N' = NeonSign
// 'T' = Tree         'L' = StreetProp   'F' = Fence        'C' = Crate

// District 0: Metro City - Dojo District (Ryu, Chun-Li, Ken)
constexpr const char* kMetroDojoRows[kMapRows] = {
    "RRRRRRRRRRRRRRRR..BBBBBBBBBBBBBBBBBBBBBB",
    "WWWWWWWWWWWWWWWW..BNNNNNNBBBBBBBBNNNNNNB",
    "WddddddddddddddW..BppppppppppppppppppppB",
    "WdttttttttttttdW..BppppTppppppppppTppppB",
    "WdttttttttttttdW..BppppppppppppppppppppB",
    "WdttttttttttttdW..BppppppppppppppppppppB",
    "WdttttttttttttdW..BppppTppppppppppTppppB",
    "WddddddddddddddW..BppppppppppppppppppppB",
    "WWWWWWddddWWWWWW..BBBBBBBppppppppBBBBBBB",
    ".....TddddT.............LppppppppL......",
    "..L..................................L..",
    ".......#..........................#.....",
    ",,,,,,,#,,,,,,,,,,,,,,,,,,,,,,,,,,#,,,,,",
    "=======#==========================#=====",
    ",,,,,,,#,,,,,,,,,,,,,,,,,,,,,,,,,,#,,,,,",
    ".......#..........................#.....",
    "..L..............T......T............L..",
    "........................................",
    "..BBBBBBBBBB..........FFFFFFFFFFFFFF....",
    "..BRRRRRRRRB..........FrrrrrrrrrrrrF....",
    "..BNNNNNNNNB....C.....FrrrrrrrrrrrrF..C.",
    "................CC....FrrrrrrrrrrrrF....",
    "....T.................FrrrrrrrrrrrrF....",
    "........L.............FFFFFrrrrFFFFF....",
    ".....................................T..",
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT",
};

// District 1: Pacific Harbor & Air Base (Guile, E. Honda, Blanka)
constexpr const char* kHarborBaseRows[kMapRows] = {
    "FFFFFFFFFFFFFFFF..WWWWWWWWWWWWWWWWWWWWWW",
    "FppppppppppppppF..WddddddddddddddddddddW",
    "FppppppppppppppF..WdttttttttttttttttttdW",
    "FppLppppppppLppF..WdttttttttttttttttttdW",
    "FppppppppppppppF..WdttttttttttttttttttdW",
    "FppppppppppppppF..WdttttttttttttttttttdW",
    "FppppppppppppppF..WdttttttttttttttttttdW",
    "FppppppppppppppF..WddddddddddddddddddddW",
    "FFFFFFppppFFFFFF..WWWWWWWddddddddWWWWWWW",
    "......pppp...............dddddddd.......",
    "..C............L......................C.",
    ",,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    "========================================",
    "........................................",
    "........................................",
    "..L.........#..............#.........L..",
    "............#..............#............",
    "....CC......#..............#......CC....",
    "..CCCCCCCC............FFFFFFFFFFFFFF....",
    "..C......C............FppppppppppppF....",
    "..C...................FppTppppppTppF....",
    "..C...................FppppppppppppF....",
    "..C......C............FppppppppppppF....",
    "..CC....CC............FFFFFppppFFFFF....",
    "........................................",
    "BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB",
};

// District 2: World Arena Grounds (Zangief, Dhalsim, Balrog)
constexpr const char* kWorldArenaRows[kMapRows] = {
    "BBBBBBBBBBBBBBBB..BBBBBBBBBBBBBBBBBBBBBB",
    "BFFFFFFFFFFFFFFB..BWWWWWWWWWWWWWWWWWWWWB",
    "BFrrrrrrrrrrrrFB..BWddddddddddddddddddWB",
    "BFrppppppppppFFB..BWdttttttttttttttttdWB",
    "BFrpppppppppprFB..BWdttttttttttttttttdWB",
    "BFrpppppppppprFB..BWdttttttttttttttttdWB",
    "BFrrrrrrrrrrrrFB..BWdttttttttttttttttdWB",
    "BFFFFFrrrrFFFFFB..BWWWWWWWddddddWWWWWWWB",
    "......rrrr................dddddd........",
    "..L............T......T..............L..",
    "........................................",
    "......#..........................#......",
    ",,,,,,#,,,,,,,,,,,,,,,,,,,,,,,,,,#,,,,,,",
    "======#==========================#======",
    ",,,,,,#,,,,,,,,,,,,,,,,,,,,,,,,,,#,,,,,,",
    "......#..........................#......",
    "........................................",
    "..T............L......L..............T..",
    "..BBBBBBBBBB..........BBBBBBBBBBBBBB....",
    "..BNNNNNNNNB..........BNNNNNNNNNNNNB....",
    "......................BrrrrrrrrrrrrB....",
    "....CC................BrrrrrrrrrrrrB....",
    "......................BrrrrrrrrrrrrB....",
    "......................BBBBBrrrrBBBBB....",
    "........................................",
    "RRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRR",
};

// District 3: Shadaloo Stronghold (Vega, Sagat, M. Bison)
constexpr const char* kShadalooHQRows[kMapRows] = {
    "BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB",
    "BRRRRRRRRRRRRBBBBBBBBBBBBBBBRRRRRRRRRRRB",
    "BNNNNNNNNNNNBppppppppppppppBNNNNNNNNNNNB",
    "BpppppppppppBppprrrrrrrrpppBpppppppppppB",
    "BpppppppppppBppprrrrrrrrpppBpppppppppppB",
    "BpppppppppppBppprrrrrrrrpppBpppppppppppB",
    "BpppppppppppBppppppppppppppBpppppppppppB",
    "BBBBBBBBBBBBBpppppLppLpppppBBBBBBBBBBBBB",
    "............BppppppppppppppB............",
    "....L.......BBBBBBppppBBBBBB.......L....",
    "..................pppp..................",
    "..................pppp..................",
    "..................pppp..................",
    "........................................",
    "........................................",
    "....L..............................L....",
    "........................................",
    "..FFFFFFFFFFFF............WWWWWWWWWWWW..",
    "..FppppppppppF............WddddddddddW..",
    "..FpprrrrrrppF............WdttttttttdW..",
    "..FpprrrrrrppF............WdttttttttdW..",
    "..FpprrrrrrppF............WdttttttttdW..",
    "..FFFFppppFFFF............WWWWddddWWWW..",
    "......pppp....................dddd......",
    "........................................",
    "BBBBBBBBBBBBBBBB..pppp..BBBBBBBBBBBBBBBB",
};

constexpr DistrictInfo kDistricts[kNumDistricts] = {
    DistrictInfo{
        0, "METRO CITY - DOJO DISTRICT", "U.S.A. / JAPAN", "RYU, CHUN-LI, KEN",
        200, 168, 128, 86, sf2::core::CharacterId::Ryu, 2,
        {{"SUZAKU DOJO", 80, 22}, {"ICPO PLAZA", 420, 22}, {"STREET RING", 418, 294}}
    },
    DistrictInfo{
        1, "PACIFIC HARBOR & AIR BASE", "PACIFIC RIM", "GUILE, E.HONDA, BLANKA",
        304, 216, 362, 92, sf2::core::CharacterId::Guile, 3,
        {{"AIR FORCE BASE", 68, 22}, {"SUMO PIER", 424, 22}, {"CARGO DOCK", 420, 294}}
    },
    DistrictInfo{
        2, "WORLD ARENA GROUNDS", "EURASIA / VEGAS", "ZANGIEF, DHALSIM, BALROG",
        304, 216, 286, 76, sf2::core::CharacterId::Dhalsim, 4,
        {{"CYCLONE RING", 72, 22}, {"YOGA TEMPLE", 420, 22}, {"VEGAS FIGHT PIT", 408, 294}}
    },
    DistrictInfo{
        3, "SHADALOO STRONGHOLD", "THAILAND", "VEGA, SAGAT, M.BISON",
        320, 360, 344, 118, sf2::core::CharacterId::Bison, 5,
        {{"SHADALOO THRONE", 252, 22}, {"CLAW CAGE", 76, 278}, {"TIGER TEMPLE", 442, 278}}
    },
};

constexpr TileId decode_tile(char c) {
    switch (c) {
        case '.': return TileId::Sidewalk;
        case ',': return TileId::Asphalt;
        case '=': return TileId::RoadLine;
        case '#': return TileId::Crosswalk;
        case 'd': return TileId::DojoFloor;
        case 't': return TileId::Tatami;
        case 'r': return TileId::RingMat;
        case 'p': return TileId::PlazaTile;
        case 'B': return TileId::BrickWall;
        case 'R': return TileId::RoofTop;
        case 'W': return TileId::DojoWall;
        case 'N': return TileId::NeonSign;
        case 'T': return TileId::Tree;
        case 'L': return TileId::StreetProp;
        case 'F': return TileId::Fence;
        case 'C': return TileId::Crate;
        default:  return TileId::Sidewalk;
    }
}

const char* const* get_map_rows(uint16_t map_id) {
    switch (map_id % kNumDistricts) {
        case 0:  return kMetroDojoRows;
        case 1:  return kHarborBaseRows;
        case 2:  return kWorldArenaRows;
        case 3:  return kShadalooHQRows;
        default: return kMetroDojoRows;
    }
}

}  // namespace

const DistrictInfo& district_get_info(uint16_t map_id) {
    return kDistricts[map_id % kNumDistricts];
}

TileId tilemap_get(uint16_t map_id, int16_t col, int16_t row) {
    if (col < 0 || col >= kMapCols || row < 0 || row >= kMapRows) {
        return TileId::BrickWall;
    }
    const char* const* rows = get_map_rows(map_id);
    return decode_tile(rows[row][col]);
}

TileId tilemap_get(int16_t col, int16_t row) {
    return tilemap_get(0, col, row);
}

bool tile_is_solid(TileId t) {
    return static_cast<uint8_t>(t) >= static_cast<uint8_t>(TileId::BrickWall);
}

bool tilemap_rect_collides(uint16_t map_id, int16_t center_x, int16_t center_y, int16_t half_w, int16_t half_h) {
    const int16_t left = static_cast<int16_t>(center_x - half_w);
    const int16_t right = static_cast<int16_t>(center_x + half_w - 1);
    const int16_t top = static_cast<int16_t>(center_y - half_h);
    const int16_t bottom = static_cast<int16_t>(center_y + half_h - 1);

    if (left < 4 || top < 4 || right >= kMapPixelWidth - 4 || bottom >= kMapPixelHeight - 4) {
        return true;
    }

    const int16_t c0 = static_cast<int16_t>(left / kTileSize);
    const int16_t c1 = static_cast<int16_t>(right / kTileSize);
    const int16_t r0 = static_cast<int16_t>(top / kTileSize);
    const int16_t r1 = static_cast<int16_t>(bottom / kTileSize);

    for (int16_t r = r0; r <= r1; ++r) {
        for (int16_t c = c0; c <= c1; ++c) {
            if (tile_is_solid(tilemap_get(map_id, c, r))) {
                return true;
            }
        }
    }
    return false;
}

bool tilemap_rect_collides(int16_t center_x, int16_t center_y, int16_t half_w, int16_t half_h) {
    return tilemap_rect_collides(0, center_x, center_y, half_w, half_h);
}

void tilemap_move_and_slide(
    uint16_t map_id,
    int16_t& x,
    int16_t& y,
    int16_t dx,
    int16_t dy,
    int16_t half_w,
    int16_t half_h
) {
    if (dx != 0) {
        const int16_t nx = static_cast<int16_t>(x + dx);
        if (!tilemap_rect_collides(map_id, nx, y, half_w, half_h)) {
            x = nx;
        }
    }
    if (dy != 0) {
        const int16_t ny = static_cast<int16_t>(y + dy);
        if (!tilemap_rect_collides(map_id, x, ny, half_w, half_h)) {
            y = ny;
        }
    }
}

void tilemap_move_and_slide(
    int16_t& x,
    int16_t& y,
    int16_t dx,
    int16_t dy,
    int16_t half_w,
    int16_t half_h
) {
    tilemap_move_and_slide(0, x, y, dx, dy, half_w, half_h);
}

void tilemap_update_camera(
    int16_t target_x,
    int16_t target_y,
    int16_t& out_cam_x,
    int16_t& out_cam_y
) {
    int16_t cx = static_cast<int16_t>(target_x - sf2::core::kViewportWidth / 2);
    int16_t cy = static_cast<int16_t>(target_y - sf2::core::kViewportHeight / 2);

    const int16_t max_cx = static_cast<int16_t>(kMapPixelWidth - sf2::core::kViewportWidth);
    const int16_t max_cy = static_cast<int16_t>(kMapPixelHeight - sf2::core::kViewportHeight);

    if (cx < 0) cx = 0;
    if (cy < 0) cy = 0;
    if (cx > max_cx) cx = max_cx;
    if (cy > max_cy) cy = max_cy;

    out_cam_x = cx;
    out_cam_y = cy;
}

}  // namespace sf2::world
