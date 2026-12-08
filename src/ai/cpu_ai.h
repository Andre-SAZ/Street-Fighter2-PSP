#pragma once

#include "core/game_state.h"
#include "core/input.h"

#include <cstdint>

namespace sf2::ai {

// 100% deterministic CPU fighter AI (difficulty: 0..7 stars).
sf2::core::InputFrame cpu_ai_decide(
    const sf2::core::GameState& state,
    uint8_t cpu_idx,
    uint8_t difficulty = 3
);

}  // namespace sf2::ai
