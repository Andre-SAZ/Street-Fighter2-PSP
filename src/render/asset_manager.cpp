#include "render/asset_manager.h"

#include <SDL2/SDL_image.h>

namespace sf2::render {

namespace {

SDL_Texture* load_png_texture(SDL_Renderer* renderer, const char* path) {
    SDL_Surface* surf = IMG_Load(path);
    if (!surf) {
        return nullptr;
    }
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_FreeSurface(surf);
    if (tex) {
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    }
    return tex;
}

}  // namespace

bool assets_load_menu(MenuAssets& menu, SDL_Renderer* renderer) {
    if (!menu.img_initialized) {
        if ((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) == 0) {
            return false;
        }
        menu.img_initialized = true;
    }
    menu.title_logo       = load_png_texture(renderer, "assets/ui/title_logo.png");
    menu.world_map        = load_png_texture(renderer, "assets/ui/world_map.png");
    menu.select_portraits = load_png_texture(renderer, "assets/ui/select_portraits.png");
    menu.capcom_logo      = load_png_texture(renderer, "assets/ui/capcom_logo.png");
    menu.intro_city       = load_png_texture(renderer, "assets/ui/intro_city.png");
    return (menu.title_logo != nullptr) && (menu.world_map != nullptr) && (menu.select_portraits != nullptr);
}

void assets_unload_menu(MenuAssets& menu) {
    auto destroy = [](SDL_Texture*& t) {
        if (t) {
            SDL_DestroyTexture(t);
            t = nullptr;
        }
    };
    destroy(menu.title_logo);
    destroy(menu.world_map);
    destroy(menu.select_portraits);
    destroy(menu.capcom_logo);
    destroy(menu.intro_city);
    menu.img_initialized = false;
}

bool assets_load_match(
    MatchAssets& assets,
    SDL_Renderer* renderer,
    const char* stage_path,
    const char* p1_sheet_path,
    const char* p2_sheet_path
) {
    if (!assets.img_initialized) {
        if ((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) == 0) {
            return false;
        }
        assets.img_initialized = true;
    }

    // Free any previously loaded match textures before loading new fighters (32 MB RAM discipline)
    auto destroy = [](SDL_Texture*& t) {
        if (t) {
            SDL_DestroyTexture(t);
            t = nullptr;
        }
    };
    destroy(assets.stage);
    destroy(assets.fighters[0]);
    destroy(assets.fighters[1]);
    destroy(assets.hadouken);

    assets.stage       = load_png_texture(renderer, stage_path);
    assets.fighters[0] = load_png_texture(renderer, p1_sheet_path);
    assets.fighters[1] = load_png_texture(renderer, p2_sheet_path);
    assets.hadouken    = load_png_texture(renderer, "assets/fx/hadouken.png");

    return (assets.fighters[0] != nullptr) && (assets.fighters[1] != nullptr);
}

void assets_load_fighter_slot(
    MatchAssets& assets,
    SDL_Renderer* renderer,
    int slot,
    const char* sheet_path
) {
    if (slot < 0 || slot > 1) return;
    if (!assets.img_initialized) {
        if ((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) == 0) return;
        assets.img_initialized = true;
    }
    if (assets.fighters[slot]) {
        SDL_DestroyTexture(assets.fighters[slot]);
        assets.fighters[slot] = nullptr;
    }
    assets.fighters[slot] = load_png_texture(renderer, sheet_path);
}

void assets_unload_match(MatchAssets& assets) {
    auto destroy = [](SDL_Texture*& t) {
        if (t) {
            SDL_DestroyTexture(t);
            t = nullptr;
        }
    };
    destroy(assets.stage);
    destroy(assets.fighters[0]);
    destroy(assets.fighters[1]);
    destroy(assets.hadouken);

    if (assets.img_initialized) {
        IMG_Quit();
        assets.img_initialized = false;
    }
}

}  // namespace sf2::render
