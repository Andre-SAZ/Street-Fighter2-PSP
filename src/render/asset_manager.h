#pragma once

#include <SDL2/SDL.h>
#include <cstdint>
#include <cstdio>

namespace sf2::render {

struct MenuAssets {
    SDL_Texture* title_logo = nullptr;
    SDL_Texture* title_logo_turbo = nullptr;
    SDL_Texture* title_cursor = nullptr;
    SDL_Texture* world_map = nullptr;
    SDL_Texture* select_portraits = nullptr;
    SDL_Texture* beaten_portraits = nullptr;
    SDL_Texture* vs_emblem = nullptr;
    SDL_Texture* capcom_logo = nullptr;
    SDL_Texture* arcade_font = nullptr;
    SDL_Texture* hud_atlas = nullptr;
    bool img_initialized = false;
};

bool assets_load_menu(MenuAssets& menu, SDL_Renderer* renderer);
void assets_unload_menu(MenuAssets& menu);

// Zero-allocation streaming player for the real SNES SF2 Turbo intro (assets/ui/intro_snes.rle).
// Uses a single 114 KB RGB565 frame buffer and frees all memory immediately when closed.
struct IntroPlayer {
    std::FILE* file = nullptr;
    SDL_Texture* texture = nullptr;
    uint16_t* frame_buf = nullptr;
    uint16_t* rle_buf = nullptr;
    uint16_t width = 0;
    uint16_t height = 0;
    uint32_t total_frames = 0;
    uint32_t current_frame = 0;
    uint16_t fps_div = 2;
    uint16_t tick = 0;
};

bool intro_open(IntroPlayer& player, SDL_Renderer* renderer, const char* path);
bool intro_step_and_render(IntroPlayer& player, SDL_Renderer* renderer);
void intro_close(IntroPlayer& player);

struct FighterPaletteTint {
    bool enabled = false;
    uint8_t cloth_r = 255;
    uint8_t cloth_g = 255;
    uint8_t cloth_b = 255;
};

// Holds ONLY the active match assets (2 fighters + 1 stage + shared FX)
// to stay well within the PSP-1000 32 MB RAM budget.
struct MatchAssets {
    SDL_Texture* stage = nullptr;
    SDL_Texture* stage_b = nullptr;
    SDL_Texture* fighters[2] = {nullptr, nullptr};
    SDL_Texture* fighters_ext[2] = {nullptr, nullptr};
    SDL_Texture* fx_atlas = nullptr;
    SDL_Texture* hud_atlas = nullptr;
    SDL_Texture* hadouken = nullptr;
    SDL_Texture* bonus_props = nullptr;
    const char* p1_hud_name = nullptr;
    bool img_initialized = false;
};

bool assets_load_match(
    MatchAssets& assets,
    SDL_Renderer* renderer,
    const char* stage_path,
    const char* p1_sheet_path,
    const char* p2_sheet_path,
    FighterPaletteTint p1_tint = {}
);

// Replaces only a single fighter slot texture (for lightweight Character Select live previews).
void assets_load_fighter_slot(
    MatchAssets& assets,
    SDL_Renderer* renderer,
    int slot,
    const char* sheet_path
);

void assets_unload_match(MatchAssets& assets);

}  // namespace sf2::render
