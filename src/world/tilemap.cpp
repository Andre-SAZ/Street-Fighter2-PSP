#include "world/tilemap.h"

#include "core/game_state.h"

namespace sf2::world {

namespace {

// Tile ASCII Legend (all 38 tiles in assets/world/world_tileset.png):
// Walkable (0..15):
//   '.' = Sidewalk    ',' = Asphalt     '=' = RoadLine    '#' = Crosswalk
//   'd' = DojoFloor   't' = Tatami      'r' = RingMat     'p' = PlazaTile
//   'g' = Grass       'w' = PierWood    'o' = OfficeTile  'c' = RedCarpet
//   'h' = HangarFloor 's' = StoneFloor  'D' = DoorEntry   'E' = ExitMat
// Solid (16..37):
//   'B' = BrickWall   'R' = RoofBlue    'Q' = RoofDojo    'W' = DojoWall
//   'I' = WindowWall  'N' = NeonSign    'T' = Tree        'L' = StreetProp
//   'F' = Fence       'C' = Crate       '~' = Water       'M' = MetalWall
//   'S' = ShadalooWall'X' = ShadalooBan 'K' = DojoScroll  'U' = ComputerDesk
//   'P' = PunchingBag 'H' = ThroneChair '[' = CarLeft     ']' = CarRight
//   'V' = PottedPlant 'O' = PsychoOrb

// 0. EXTERIOR: Metro City - Dojo District (40x26)
// Closed buildings with real facades, roofs, windows, cars & 3 enterable doors!
constexpr const char* kMapMetroCity[kMapRows] = {
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT",
    "Tgggggggggggggggg..ggggggggggggggggggggT",
    "TgQQQQQQQQQQQQQQg..gRRRRRRRRRRRRRRRRRRgT",
    "TgQQQQQQQQQQQQQQg..gRRRRRRRRRRRRRRRRRRgT",
    "TgWWWWWWWWWWWWWWg..gBIIBBIIBBBBIIBBIIBgT",
    "TgWWWWWWDWWWWWWWg..gBNNNNBBBBBBBBNNNNBgT",
    "Tg....T.d.T.....g..gBBBBBBBBDBBBBBBBBBgT",
    "Tggggg..d..gggggg..ggggggggg.ggggggggggT",
    "........d...................p...........",
    "..L.....d.......T....T......p........L..",
    "........................................",
    ".......#..........................#.....",
    ",,,,,,,#,,,,[],,,,,,,,,,,,,,[],,,,#,,,,,",
    "=======#==========================#=====",
    ",,,,,,,#,,,,,,,,,,,,,,,,,,,,,,,,,,#,,,,,",
    ".......#..........................#.....",
    "..L.............T....T...............L..",
    "........................................",
    "..RRRRRRRRRRRR........RRRRRRRRRRRRRR....",
    "..RRRRRRRRRRRR........RRRRRRRRRRRRRR....",
    "..BIIBBIIBBIIB...C....BNNNNNNNNNNNNB..C.",
    "..BBBBBBBBBBBB...CC...BBBBBBDBBBBBBB....",
    "....T.......................p...........",
    "........L...................p........T..",
    "gggggggggggggggggggggggggggggggggggggggg",
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT",
};

// 1. EXTERIOR: Pacific Harbor & Air Base (40x26)
constexpr const char* kMapHarborBase[kMapRows] = {
    "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
    "~~RRRRRRRRRRRRRR~~~~QQQQQQQQQQQQQQQQQQ~~",
    "~~RRRRRRRRRRRRRR~~~~QQQQQQQQQQQQQQQQQQ~~",
    "~~MMMMMMMMMMMMMM~~~~WWWWWWWWWWWWWWWWWW~~",
    "~~MMMMMMMDMMMMMM~~~~WWWWWWWWWDWWWWWWWW~~",
    "~~hhhhhhh.hhhhhh~~~~wwwwwwwwwdwwwwwwww~~",
    "~~hhhhhhh.hhhhhh~~~~wwwwwwwwwdwwwwwwww~~",
    "~~hhhhhhh.hhhhhh~~~~wwwwwwwwwdwwwwwwww~~",
    "~~FFFFFF...FFFFF~~~~wwwwwwwwwdwwwwwwww~~",
    "........................................",
    "..L.........C............L...........C..",
    ",,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
    "=========[]=================[]==========",
    ",,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,",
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
    "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
    "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
};

// 2. EXTERIOR: World Arena Grounds (40x26)
constexpr const char* kMapWorldArena[kMapRows] = {
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT",
    "Tggggggggggggggg....gggggggggggggggggggT",
    "TgFFFFFFFFFFFFFF....gQQQQQQQQQQQQQQQQQgT",
    "TgFrrrrrrrrrrrrF....gQQQQQQQQQQQQQQQQQgT",
    "TgFrpppppppppprF....gWWWWWWWWWWWWWWWWQgT",
    "TgFrpppppppppprF....gWWWWWWWWDWWWWWWWQgT",
    "TgFrrrrrrrrrrrrF....g........d........gT",
    "TgFFFFFrrrrFFFFF....gggggggg.d.ggggggggT",
    ".......rrrr..................d..........",
    "..L.............T....T...............L..",
    "........................................",
    "......#..........................#......",
    ",,,,,,#,,,,,,[],,,,,,,,,,[],,,,,,#,,,,,,",
    "======#==========================#======",
    ",,,,,,#,,,,,,,,,,,,,,,,,,,,,,,,,,#,,,,,,",
    "......#..........................#......",
    "........................................",
    "..T.............L....L...............T..",
    "..RRRRRRRRRR..........RRRRRRRRRRRRRR....",
    "..BIIBBIIBBB..........RRRRRRRRRRRRRR....",
    "..BNNNNNNNNB..........BNNNNNNNNNNNNB....",
    "......................BBBBBBDBBBBBBB....",
    "....CC......................p...........",
    "............................p...........",
    "gggggggggggggggggggggggggggggggggggggggg",
    "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTTT",
};

// 3. EXTERIOR: Shadaloo Stronghold (40x26)
constexpr const char* kMapShadalooHQ[kMapRows] = {
    "SSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSS",
    "SSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSS",
    "SSXSSSSSSSSSXSSSSSSSSSSSSSSXSSSSSSSSSXSS",
    "SSssssssssssSSSSSSSSSSSSSSSSssssssssssSS",
    "SSssssssssssSSXSSSSSSSXSSSSSssssssssssSS",
    "SSssssssssssSSSSSSSDSSSSSSSSssssssssssSS",
    "SSssssssssssSSSSSSScSSSSSSSSssssssssssSS",
    "SSSSSSSSSSSSssssssLcLsssssssSSSSSSSSSSSS",
    "............ssssssscscssssss............",
    "....L.......SSSSSScccSSSSSSS.......L....",
    "..................ccc...................",
    "..................ccc...................",
    "..................ccc...................",
    "..................ccc...................",
    "..................ccc...................",
    "....L.............ccc..............L....",
    "..................ccc...................",
    "..FFFFFFFFFFFF....ccc.....WWWWWWWWWWWW..",
    "..FssssssssssF....ccc.....WddddddddddW..",
    "..FssrrrrrrssF....ccc.....WdttttttttdW..",
    "..FssrrrrrrssF....ccc.....WdttttttttdW..",
    "..FssrrrrrrssF....ccc.....WdttttttttdW..",
    "..FFFFssssFFFF....ccc.....WWWWddddWWWW..",
    "......ssss........ccc.........dddd......",
    "..................ccc...................",
    "SSSSSSSSSSSSSSSS..ccc...SSSSSSSSSSSSSSSS",
};

// =============================================================================
// 8 ENTERABLE INTERIOR ROOMS (20x15 = 320x240 px, centered on 480x272 screen!)
// =============================================================================

// 4. INTERIOR: Suzaku Dojo (Master Ryu)
constexpr const char* kMapIntDojo[kInteriorRows] = {
    "WWWWWWWWWWWWWWWWWWWW",
    "WWKWWKWWWWWWWWKWWKWW",
    "WddddddddddddddddddW",
    "WdPddddddddddddddPdW",
    "WdddttttttttttttdddW",
    "WdddttttttttttttdddW",
    "WdddttttttttttttdddW",
    "WdddttttttttttttdddW",
    "WdddttttttttttttdddW",
    "WdddttttttttttttdddW",
    "WdPddddddddddddddPdW",
    "WddddddddddddddddddW",
    "WddddddddddddddddddW",
    "WWWWWWWWWEEWWWWWWWWW",
    "WWWWWWWWWWWWWWWWWWWW",
};

// 5. INTERIOR: ICPO Metro HQ (Master Chun-Li)
constexpr const char* kMapIntIcpo[kInteriorRows] = {
    "BBBBBBBBBBBBBBBBBBBB",
    "BIIBBIIBBBBBBIIBBIIB",
    "BoVooooooooooooooVoB",
    "BoUUooooooooooooUUoB",
    "BooooooooooooooooooB",
    "BooooooppppppooooooB",
    "BooooooppppppooooooB",
    "BooooooppppppooooooB",
    "BooooooooooooooooooB",
    "BoUUooooooooooooUUoB",
    "BoVooooooooooooooVoB",
    "BooooooooooooooooooB",
    "BooooooooooooooooooB",
    "BBBBBBBBBEEBBBBBBBBB",
    "BBBBBBBBBBBBBBBBBBBB",
};

// 6. INTERIOR: Metro Street Fight Club (Rival Ken)
constexpr const char* kMapIntFightClub[kInteriorRows] = {
    "BBBBBBBBBBBBBBBBBBBB",
    "BNNNBBBBBBBBBBBBNNNB",
    "BddddddddddddddddddB",
    "BdPddddddddddddddPdB",
    "BdddrrrrrrrrrrrrdddB",
    "BdddrrrrrrrrrrrrdddB",
    "BdddrrrrrrrrrrrrdddB",
    "BdddrrrrrrrrrrrrdddB",
    "BdddrrrrrrrrrrrrdddB",
    "BdddrrrrrrrrrrrrdddB",
    "BdPddddddddddddddPdB",
    "BddddddddddddddddddB",
    "BddddddddddddddddddB",
    "BBBBBBBBBEEBBBBBBBBB",
    "BBBBBBBBBBBBBBBBBBBB",
};

// 7. INTERIOR: Air Force Hangar (Master Guile)
constexpr const char* kMapIntHangar[kInteriorRows] = {
    "MMMMMMMMMMMMMMMMMMMM",
    "MMCCMMMMMMMMMMMMCCMM",
    "MhhhhhhhhhhhhhhhhhhM",
    "MhChhhhhhhhhhhhhhChM",
    "MhhhppppppppppppphhM",
    "MhhhppppppppppppphhM",
    "MhhhppppppppppppphhM",
    "MhhhppppppppppppphhM",
    "MhhhppppppppppppphhM",
    "MhChhhhhhhhhhhhhhChM",
    "MhCChhhhhhhhhhhhCChM",
    "MhhhhhhhhhhhhhhhhhhM",
    "MhhhhhhhhhhhhhhhhhhM",
    "MMMMMMMMMEEMMMMMMMMM",
    "MMMMMMMMMMMMMMMMMMMM",
};

// 8. INTERIOR: Honda's Sumo Hall (Master E. Honda)
constexpr const char* kMapIntSumoHall[kInteriorRows] = {
    "WWWWWWWWWWWWWWWWWWWW",
    "WWKWWKWWWWWWWWKWWKWW",
    "WwwwwwwwwwwwwwwwwwwW",
    "WwwddddddddddddddwwW",
    "WwwddttttttttttddwwW",
    "WwwddttttttttttddwwW",
    "WwwddttttttttttddwwW",
    "WwwddttttttttttddwwW",
    "WwwddttttttttttddwwW",
    "WwwddddddddddddddwwW",
    "WwwwwwwwwwwwwwwwwwwW",
    "WwwwwwwwwwwwwwwwwwwW",
    "WwwwwwwwwwwwwwwwwwwW",
    "WWWWWWWWWEEWWWWWWWWW",
    "WWWWWWWWWWWWWWWWWWWW",
};

// 9. INTERIOR: Yoga Sanctuary (Master Dhalsim)
constexpr const char* kMapIntYogaTemple[kInteriorRows] = {
    "WWWWWWWWWWWWWWWWWWWW",
    "WWKWWWWKWWWWKWWWWKWW",
    "WddVddddddddddddVddW",
    "WddddddddddddddddddW",
    "WdddttttttttttttdddW",
    "WdddttttttttttttdddW",
    "WdddttttttttttttdddW",
    "WdddttttttttttttdddW",
    "WdddttttttttttttdddW",
    "WddddddddddddddddddW",
    "WddVddddddddddddVddW",
    "WddddddddddddddddddW",
    "WddddddddddddddddddW",
    "WWWWWWWWWEEWWWWWWWWW",
    "WWWWWWWWWWWWWWWWWWWW",
};

// 10. INTERIOR: Vegas Underground Pit (Master Balrog)
constexpr const char* kMapIntVegasPit[kInteriorRows] = {
    "BBBBBBBBBBBBBBBBBBBB",
    "BNNNNBBBBBBBBBBNNNNB",
    "BssssssssssssssssssB",
    "BsPssssssssssssssPsB",
    "BsssrrrrrrrrrrrrsssB",
    "BsssrrrrrrrrrrrrsssB",
    "BsssrrrrrrrrrrrrsssB",
    "BsssrrrrrrrrrrrrsssB",
    "BsssrrrrrrrrrrrrsssB",
    "BsPssssssssssssssPsB",
    "BssssssssssssssssssB",
    "BssssssssssssssssssB",
    "BssssssssssssssssssB",
    "BBBBBBBBBEEBBBBBBBBB",
    "BBBBBBBBBBBBBBBBBBBB",
};

// 11. INTERIOR: Shadaloo Throne Room (Overlord M. Bison)
constexpr const char* kMapIntThroneRoom[kInteriorRows] = {
    "SSSSSSSSSSSSSSSSSSSS",
    "SSXSSXSSSSSSSSXSSXSS",
    "SsOssssssHHssssssOsS",
    "SssssssssccssssssssS",
    "SssssssssccssssssssS",
    "SssOsssssccsssssOssS",
    "SssssssssccssssssssS",
    "SssssssssccssssssssS",
    "SssssssssccssssssssS",
    "SssOsssssccsssssOssS",
    "SssssssssccssssssssS",
    "SssssssssccssssssssS",
    "SssssssssccssssssssS",
    "SSSSSSSSSEESSSSSSSSS",
    "SSSSSSSSSSSSSSSSSSSS",
};

constexpr DistrictInfo kDistricts[kNumDistricts] = {
    DistrictInfo{
        0, "METRO CITY - DOJO DISTRICT", "U.S.A. / JAPAN", "RYU, CHUN-LI, KEN",
        200, 168, 128, 86, sf2::core::CharacterId::Ryu, 2,
        {{"SUZAKU DOJO", 80, 22}, {"ICPO HQ", 424, 22}, {"FIGHT CLUB", 420, 286}}
    },
    DistrictInfo{
        1, "PACIFIC HARBOR & AIR BASE", "PACIFIC RIM", "GUILE, E.HONDA, BLANKA",
        304, 216, 362, 92, sf2::core::CharacterId::Guile, 3,
        {{"AIR HANGAR", 96, 22}, {"SUMO HALL", 424, 22}, {"CARGO DOCK", 420, 294}}
    },
    DistrictInfo{
        2, "WORLD ARENA GROUNDS", "EURASIA / VEGAS", "ZANGIEF, DHALSIM, BALROG",
        304, 216, 286, 76, sf2::core::CharacterId::Dhalsim, 4,
        {{"CYCLONE RING", 76, 22}, {"YOGA TEMPLE", 424, 22}, {"VEGAS PIT", 420, 286}}
    },
    DistrictInfo{
        3, "SHADALOO STRONGHOLD", "THAILAND", "VEGA, SAGAT, M.BISON",
        320, 360, 344, 118, sf2::core::CharacterId::Bison, 5,
        {{"THRONE GATE", 268, 26}, {"CLAW CAGE", 76, 278}, {"TIGER TEMPLE", 442, 278}}
    },
};

constexpr MapMeta kMapMetas[kTotalMaps] = {
    // 0: Metro City Exterior
    MapMeta{
        MAP_METRO_CITY, 0, false, kMapCols, kMapRows,
        "METRO CITY - DOJO DISTRICT", 200, 168, sf2::core::CharacterId::Ryu,
        3,
        {
            {8,  5, MAP_INT_DOJO,       160, 196, 1, "SUZAKU DOJO"},
            {28, 6, MAP_INT_ICPO,       160, 196, 1, "ICPO METRO HQ"},
            {28, 21, MAP_INT_FIGHT_CLUB, 160, 196, 1, "FIGHT CLUB"},
            {}
        },
        {{"SUZAKU DOJO", 80, 22}, {"ICPO HQ", 424, 22}, {"FIGHT CLUB", 420, 286}}
    },
    // 1: Pacific Harbor Exterior
    MapMeta{
        MAP_HARBOR_BASE, 1, false, kMapCols, kMapRows,
        "PACIFIC HARBOR & AIR BASE", 304, 216, sf2::core::CharacterId::Guile,
        2,
        {
            {9,  4, MAP_INT_HANGAR,    160, 196, 1, "AIR HANGAR"},
            {29, 4, MAP_INT_SUMO_HALL, 160, 196, 1, "SUMO HALL"},
            {}, {}
        },
        {{"AIR HANGAR", 96, 22}, {"SUMO HALL", 424, 22}, {"CARGO DOCK", 420, 294}}
    },
    // 2: World Arena Exterior
    MapMeta{
        MAP_WORLD_ARENA, 2, false, kMapCols, kMapRows,
        "WORLD ARENA GROUNDS", 304, 216, sf2::core::CharacterId::Dhalsim,
        2,
        {
            {29, 5,  MAP_INT_YOGA_TEMPLE, 160, 196, 1, "YOGA TEMPLE"},
            {28, 21, MAP_INT_VEGAS_PIT,   160, 196, 1, "VEGAS PIT"},
            {}, {}
        },
        {{"CYCLONE RING", 76, 22}, {"YOGA TEMPLE", 424, 22}, {"VEGAS PIT", 420, 286}}
    },
    // 3: Shadaloo Stronghold Exterior
    MapMeta{
        MAP_SHADALOO_HQ, 3, false, kMapCols, kMapRows,
        "SHADALOO STRONGHOLD", 320, 360, sf2::core::CharacterId::Bison,
        1,
        {
            {19, 5, MAP_INT_THRONE_ROOM, 160, 196, 1, "THRONE ROOM"},
            {}, {}, {}
        },
        {{"THRONE GATE", 268, 26}, {"CLAW CAGE", 76, 278}, {"TIGER TEMPLE", 442, 278}}
    },
    // 4: Suzaku Dojo Interior
    MapMeta{
        MAP_INT_DOJO, 0, true, kInteriorCols, kInteriorRows,
        "SUZAKU DOJO (INTERIOR)", 160, 196, sf2::core::CharacterId::Ryu,
        2,
        {
            {9,  13, MAP_METRO_CITY, 136, 108, 0, "EXIT"},
            {10, 13, MAP_METRO_CITY, 136, 108, 0, "EXIT"},
            {}, {}
        },
        {{"MASTER RYU", 128, 36}, {"", 0, 0}, {"", 0, 0}}
    },
    // 5: ICPO Metro HQ Interior
    MapMeta{
        MAP_INT_ICPO, 0, true, kInteriorCols, kInteriorRows,
        "ICPO METRO HQ (INTERIOR)", 160, 196, sf2::core::CharacterId::ChunLi,
        2,
        {
            {9,  13, MAP_METRO_CITY, 456, 124, 0, "EXIT"},
            {10, 13, MAP_METRO_CITY, 456, 124, 0, "EXIT"},
            {}, {}
        },
        {{"ICPO OFFICE", 124, 36}, {"", 0, 0}, {"", 0, 0}}
    },
    // 6: Metro Street Fight Club Interior
    MapMeta{
        MAP_INT_FIGHT_CLUB, 0, true, kInteriorCols, kInteriorRows,
        "METRO FIGHT CLUB (INTERIOR)", 160, 196, sf2::core::CharacterId::Ken,
        2,
        {
            {9,  13, MAP_METRO_CITY, 456, 364, 0, "EXIT"},
            {10, 13, MAP_METRO_CITY, 456, 364, 0, "EXIT"},
            {}, {}
        },
        {{"FIGHT RING", 128, 36}, {"", 0, 0}, {"", 0, 0}}
    },
    // 7: Air Force Hangar Interior
    MapMeta{
        MAP_INT_HANGAR, 1, true, kInteriorCols, kInteriorRows,
        "AIR FORCE HANGAR (INTERIOR)", 160, 196, sf2::core::CharacterId::Guile,
        2,
        {
            {9,  13, MAP_HARBOR_BASE, 152, 92, 0, "EXIT"},
            {10, 13, MAP_HARBOR_BASE, 152, 92, 0, "EXIT"},
            {}, {}
        },
        {{"COMMAND HANGAR", 116, 36}, {"", 0, 0}, {"", 0, 0}}
    },
    // 8: Honda's Sumo Hall Interior
    MapMeta{
        MAP_INT_SUMO_HALL, 1, true, kInteriorCols, kInteriorRows,
        "HONDA'S SUMO HALL (INTERIOR)", 160, 196, sf2::core::CharacterId::Honda,
        2,
        {
            {9,  13, MAP_HARBOR_BASE, 472, 92, 0, "EXIT"},
            {10, 13, MAP_HARBOR_BASE, 472, 92, 0, "EXIT"},
            {}, {}
        },
        {{"SUMO DOHYO", 128, 36}, {"", 0, 0}, {"", 0, 0}}
    },
    // 9: Yoga Sanctuary Interior
    MapMeta{
        MAP_INT_YOGA_TEMPLE, 2, true, kInteriorCols, kInteriorRows,
        "YOGA SANCTUARY (INTERIOR)", 160, 196, sf2::core::CharacterId::Dhalsim,
        2,
        {
            {9,  13, MAP_WORLD_ARENA, 472, 108, 0, "EXIT"},
            {10, 13, MAP_WORLD_ARENA, 472, 108, 0, "EXIT"},
            {}, {}
        },
        {{"YOGA ALTAR", 128, 36}, {"", 0, 0}, {"", 0, 0}}
    },
    // 10: Vegas Underground Pit Interior
    MapMeta{
        MAP_INT_VEGAS_PIT, 2, true, kInteriorCols, kInteriorRows,
        "VEGAS FIGHT PIT (INTERIOR)", 160, 196, sf2::core::CharacterId::Balrog,
        2,
        {
            {9,  13, MAP_WORLD_ARENA, 456, 364, 0, "EXIT"},
            {10, 13, MAP_WORLD_ARENA, 456, 364, 0, "EXIT"},
            {}, {}
        },
        {{"VEGAS RING", 128, 36}, {"", 0, 0}, {"", 0, 0}}
    },
    // 11: Shadaloo Throne Room Interior
    MapMeta{
        MAP_INT_THRONE_ROOM, 3, true, kInteriorCols, kInteriorRows,
        "SHADALOO THRONE ROOM", 160, 196, sf2::core::CharacterId::Bison,
        2,
        {
            {9,  13, MAP_SHADALOO_HQ, 312, 108, 0, "EXIT"},
            {10, 13, MAP_SHADALOO_HQ, 312, 108, 0, "EXIT"},
            {}, {}
        },
        {{"LORD BISON", 128, 36}, {"", 0, 0}, {"", 0, 0}}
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
        case 'g': return TileId::Grass;
        case 'w': return TileId::PierWood;
        case 'o': return TileId::OfficeTile;
        case 'c': return TileId::RedCarpet;
        case 'h': return TileId::HangarFloor;
        case 's': return TileId::StoneFloor;
        case 'D': return TileId::DoorEntry;
        case 'E': return TileId::ExitMat;
        case 'B': return TileId::BrickWall;
        case 'R': return TileId::RoofBlue;
        case 'Q': return TileId::RoofDojo;
        case 'W': return TileId::DojoWall;
        case 'I': return TileId::WindowWall;
        case 'N': return TileId::NeonSign;
        case 'T': return TileId::Tree;
        case 'L': return TileId::StreetProp;
        case 'F': return TileId::Fence;
        case 'C': return TileId::Crate;
        case '~': return TileId::Water;
        case 'M': return TileId::MetalWall;
        case 'S': return TileId::ShadalooWall;
        case 'X': return TileId::ShadalooBanner;
        case 'K': return TileId::DojoScroll;
        case 'U': return TileId::ComputerDesk;
        case 'P': return TileId::PunchingBag;
        case 'H': return TileId::ThroneChair;
        case '[': return TileId::CarLeft;
        case ']': return TileId::CarRight;
        case 'V': return TileId::PottedPlant;
        case 'O': return TileId::PsychoOrb;
        default:  return TileId::Sidewalk;
    }
}

const char* const* get_map_rows(uint16_t map_id) {
    switch (map_id % kTotalMaps) {
        case MAP_METRO_CITY:      return kMapMetroCity;
        case MAP_HARBOR_BASE:     return kMapHarborBase;
        case MAP_WORLD_ARENA:     return kMapWorldArena;
        case MAP_SHADALOO_HQ:     return kMapShadalooHQ;
        case MAP_INT_DOJO:        return kMapIntDojo;
        case MAP_INT_ICPO:        return kMapIntIcpo;
        case MAP_INT_FIGHT_CLUB:  return kMapIntFightClub;
        case MAP_INT_HANGAR:      return kMapIntHangar;
        case MAP_INT_SUMO_HALL:   return kMapIntSumoHall;
        case MAP_INT_YOGA_TEMPLE: return kMapIntYogaTemple;
        case MAP_INT_VEGAS_PIT:   return kMapIntVegasPit;
        case MAP_INT_THRONE_ROOM: return kMapIntThroneRoom;
        default:                  return kMapMetroCity;
    }
}

}  // namespace

const DistrictInfo& district_get_info(uint16_t district_id) {
    return kDistricts[district_id % kNumDistricts];
}

const MapMeta& map_get_meta(uint16_t map_id) {
    return kMapMetas[map_id % kTotalMaps];
}

const WarpTrigger* map_find_warp_at(uint16_t map_id, int16_t pixel_x, int16_t pixel_y) {
    const auto& meta = map_get_meta(map_id);
    const int16_t col = static_cast<int16_t>(pixel_x / kTileSize);
    const int16_t row = static_cast<int16_t>(pixel_y / kTileSize);
    for (uint8_t i = 0; i < meta.warp_count; ++i) {
        if (meta.warps[i].tile_col == col && meta.warps[i].tile_row == row) {
            return &meta.warps[i];
        }
    }
    return nullptr;
}

TileId tilemap_get(uint16_t map_id, int16_t col, int16_t row) {
    const auto& meta = map_get_meta(map_id);
    if (col < 0 || col >= meta.cols || row < 0 || row >= meta.rows) {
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
    const auto& meta = map_get_meta(map_id);
    const int16_t map_w = static_cast<int16_t>(meta.cols * kTileSize);
    const int16_t map_h = static_cast<int16_t>(meta.rows * kTileSize);

    const int16_t left = static_cast<int16_t>(center_x - half_w);
    const int16_t right = static_cast<int16_t>(center_x + half_w - 1);
    const int16_t top = static_cast<int16_t>(center_y - half_h);
    const int16_t bottom = static_cast<int16_t>(center_y + half_h - 1);

    if (left < 4 || top < 4 || right >= map_w - 4 || bottom >= map_h - 4) {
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
    uint16_t map_id,
    int16_t target_x,
    int16_t target_y,
    int16_t& out_cam_x,
    int16_t& out_cam_y
) {
    const auto& meta = map_get_meta(map_id);
    const int16_t map_w = static_cast<int16_t>(meta.cols * kTileSize);
    const int16_t map_h = static_cast<int16_t>(meta.rows * kTileSize);

    if (map_w <= sf2::core::kViewportWidth) {
        out_cam_x = static_cast<int16_t>(-(sf2::core::kViewportWidth - map_w) / 2);
    } else {
        int16_t cx = static_cast<int16_t>(target_x - sf2::core::kViewportWidth / 2);
        const int16_t max_cx = static_cast<int16_t>(map_w - sf2::core::kViewportWidth);
        if (cx < 0) cx = 0;
        if (cx > max_cx) cx = max_cx;
        out_cam_x = cx;
    }

    if (map_h <= sf2::core::kViewportHeight) {
        out_cam_y = static_cast<int16_t>(-(sf2::core::kViewportHeight - map_h) / 2);
    } else {
        int16_t cy = static_cast<int16_t>(target_y - sf2::core::kViewportHeight / 2);
        const int16_t max_cy = static_cast<int16_t>(map_h - sf2::core::kViewportHeight);
        if (cy < 0) cy = 0;
        if (cy > max_cy) cy = max_cy;
        out_cam_y = cy;
    }
}

void tilemap_update_camera(
    int16_t target_x,
    int16_t target_y,
    int16_t& out_cam_x,
    int16_t& out_cam_y
) {
    tilemap_update_camera(0, target_x, target_y, out_cam_x, out_cam_y);
}

}  // namespace sf2::world
