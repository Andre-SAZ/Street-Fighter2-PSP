#pragma once

#include "core/game_state.h"
#include "core/input.h"

#include <cstdint>

namespace sf2::ai {

// 100% deterministic CPU fighter AI: reads only const GameState& and outputs an InputFrame.
sf2::core::InputFrame cpu_ai_decide(const sf2::core::GameState& state, uint8_t cpu_idx);

}  // namespace sf2::ai
