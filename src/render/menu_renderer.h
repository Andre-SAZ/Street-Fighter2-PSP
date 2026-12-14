#pragma once

#include "core/fighter_def.h"
#include "core/game_state.h"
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
    int turbo_stars,
    bool in_submenu,
    bool submenu_turbo,
    int submenu_cursor
);

void render_options_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    int cursor,
    int turbo_stars,
    int cpu_difficulty,
    bool time_limit_on,
    sf2::platform::ControlScheme scheme,
    bool show_hitboxes,
    int bgm_test_idx,
    int se_test_idx
);

void render_vs_setup_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t frame,
    int p1_grid_idx,
    int p2_grid_idx,
    int setup_cursor,
    int p1_handicap,
    int p2_handicap,
    int stage_grid_idx
);

void render_map_travel_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t frame,
    sf2::core::CharacterId from_char,
    sf2::core::CharacterId to_char,
    int arcade_stage,
    int progress_pct,
    int bonus_kind = 0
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
    const MenuAssets& menu,
    uint32_t frame,
    sf2::core::CharacterId champ_char,
    uint32_t final_score,
    SDL_Texture* champ_sheet,
    SDL_Texture* champ_ext_sheet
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
    const MenuAssets& menu,
    uint32_t frame,
    int countdown_seconds,
    int player_grid_idx
);

struct BonusBarrel {
    bool active = false;
    int16_t x = 0;
    int16_t y = 0;
    int16_t vx = 0;
    int16_t vy = 0;
};

struct BonusStageView {
    int kind = 1;           // 1 = Car, 2 = Falling Barrels, 3 = Flaming Drums
    int timer_frames = 0;   // 40 * 60
    int targets_left = 0;
    int max_targets = 1;
    int car_x = 390;
    int car_damage_stage = 0;  // 0 = Intact, 1 = Dented, 2 = Wrecked
    bool completed = false;
    int end_pause = 0;
    BonusBarrel barrels[4] = {};
};

void render_bonus_stage_frame(
    SDL_Renderer* r,
    const MatchAssets& assets,
    const sf2::core::GameState& state,
    const BonusStageView& bonus,
    bool show_hitboxes
);

}  // namespace sf2::render
