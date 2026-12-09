#pragma once

#include <SDL2/SDL.h>

namespace sf2::render {

struct MenuAssets {
    SDL_Texture* title_logo = nullptr;
    SDL_Texture* world_map = nullptr;
    SDL_Texture* select_portraits = nullptr;
    SDL_Texture* capcom_logo = nullptr;
    SDL_Texture* intro_city = nullptr;
    bool img_initialized = false;
};

bool assets_load_menu(MenuAssets& menu, SDL_Renderer* renderer);
void assets_unload_menu(MenuAssets& menu);

// Holds ONLY the active match assets (2 fighters + 1 stage + shared FX)
// to stay well within the PSP-1000 32 MB RAM budget.
struct MatchAssets {
    SDL_Texture* stage = nullptr;
    SDL_Texture* fighters[2] = {nullptr, nullptr};
    SDL_Texture* hadouken = nullptr;
    bool img_initialized = false;
};

bool assets_load_match(
    MatchAssets& assets,
    SDL_Renderer* renderer,
    const char* stage_path,
    const char* p1_sheet_path,
    const char* p2_sheet_path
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
