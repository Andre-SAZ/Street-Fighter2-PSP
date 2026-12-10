#pragma once

#include "core/fighter_def.h"
#include "platform/input_psp.h"
#include "render/asset_manager.h"

#include <SDL2/SDL.h>
#include <cstdint>

namespace sf2::render {

void set_arcade_font_texture(SDL_Texture* font_tex);
void draw_pixel_text(SDL_Renderer* r, const char* text, int x, int y, int scale);
void draw_tall_arcade_text(SDL_Renderer* r, const char* text, int x, int y, int scale);
int measure_pixel_text(const char* text, int scale);

void render_intro_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t intro_frame
);

void render_title_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t frame,
    int selected_item,
    int turbo_stars
);

void render_options_screen(
    SDL_Renderer* r,
    int cursor,
    int turbo_stars,
    int cpu_difficulty,
    sf2::platform::ControlScheme scheme,
    bool show_hitboxes
);

void render_map_travel_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t frame,
    sf2::core::CharacterId from_char,
    sf2::core::CharacterId to_char,
    int arcade_stage,
    int progress_pct
);

void render_win_quote_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t frame,
    int winner_grid_idx,
    int loser_grid_idx,
    uint32_t score,
    bool perfect
);

void render_ending_screen(
    SDL_Renderer* r,
    uint32_t frame,
    sf2::core::CharacterId champ_char,
    uint32_t final_score,
    SDL_Texture* champ_sheet
);

void render_char_select_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t frame,
    int p1_grid_idx,
    int p2_grid_idx,
    bool picking_p2,
    bool vs_cpu
);

void render_vs_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t frame,
    int p1_grid_idx,
    int p2_grid_idx,
    int arcade_stage,
    bool vs_cpu
);

void render_continue_screen(
    SDL_Renderer* r,
    uint32_t frame,
    int countdown_seconds,
    sf2::core::CharacterId player_char
);

}  // namespace sf2::render
