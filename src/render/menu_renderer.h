#pragma once

#include "core/fighter_def.h"

#include <SDL2/SDL.h>
#include <cstdint>

namespace sf2::render {

// Lightweight 3x5 bitmap text renderer (zero SDL_ttf, zero heap allocations).
void draw_pixel_text(SDL_Renderer* r, const char* text, int x, int y, int scale);
int measure_pixel_text(const char* text, int scale);

void render_title_screen(
    SDL_Renderer* r,
    uint32_t frame,
    int selected_item,
    bool turbo_speed
);

void render_char_select_screen(
    SDL_Renderer* r,
    uint32_t frame,
    sf2::core::CharacterId p1_char,
    sf2::core::CharacterId p2_char,
    bool picking_p2,
    bool vs_cpu
);

}  // namespace sf2::render
