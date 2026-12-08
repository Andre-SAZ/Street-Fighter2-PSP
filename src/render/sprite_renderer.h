#pragma once

#include "core/game_state.h"
#include "platform/input_psp.h"
#include "render/asset_manager.h"

#include <SDL2/SDL.h>

namespace sf2::render {

void render_match_frame(
    SDL_Renderer* renderer,
    const MatchAssets& assets,
    const sf2::core::GameState& state,
    sf2::platform::DummyMode dummy_mode,
    bool show_hitboxes
);

}  // namespace sf2::render
