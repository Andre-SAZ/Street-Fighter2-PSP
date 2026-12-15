#pragma once

#include "core/move_data.h"

#include <cstdint>

namespace sf2::world {

// 16 classic World Warriors + New Challengers, plus 1 reserved hidden slot for Akuma (17 total).
enum class MasterId : uint8_t {
    Ryu = 0,
    Ken,
    ChunLi,
    Guile,
    Honda,
    Blanka,
    Zangief,
    Dhalsim,
    Balrog,
    Vega,
    Sagat,
    Bison,
    // Super SF2 "New Challengers" slots (prepared & locked until assets arrive)
    Cammy,
    FeiLong,
    DeeJay,
    THawk,
    // Secret 17th Master slot
    Akuma,
    Count
};

inline constexpr uint8_t kCoreRosterMasterCount = 16;
inline constexpr uint8_t kTotalMasterSlots = static_cast<uint8_t>(MasterId::Count);

struct MasterDef {
    MasterId id = MasterId::Ryu;
    const char* name = "RYU";
    const char* title = "ETERNAL WANDERER";
    const char* region = "JAPAN";
    bool implemented = true;

    sf2::core::CharacterId fighter_id = sf2::core::CharacterId::Ryu;

    // Up to 3 special moves unlockable as Master Affinity increases
    sf2::core::MoveId teach_moves[3] = {
        sf2::core::MoveId::None,
        sf2::core::MoveId::None,
        sf2::core::MoveId::None
    };
    uint8_t unlock_affinity[3] = {0, 0, 0};

    // Overworld top-down sprite palette (primary outfit + headband/accent)
    uint8_t primary_r = 235;
    uint8_t primary_g = 238;
    uint8_t primary_b = 245;
    uint8_t accent_r = 220;
    uint8_t accent_g = 45;
    uint8_t accent_b = 45;

    const char* greet_line = "";
    const char* spar_line = "";
    const char* teach_line = "";
};

const MasterDef& get_master_def(MasterId id);
const char* get_move_display_name(sf2::core::MoveId id);

}  // namespace sf2::world
