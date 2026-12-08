#pragma once

#include "core/game_state.h"
#include "platform/input_psp.h"

#include <SDL2/SDL.h>

namespace sf2::render {

void render_debug_frame(
    SDL_Renderer* renderer,
    const sf2::core::GameState& state,
    sf2::platform::DummyMode dummy_mode
);

}  // namespace sf2::render
