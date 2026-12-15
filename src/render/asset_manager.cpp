#include "render/asset_manager.h"
#include "render/menu_renderer.h"

#include <SDL2/SDL_image.h>
#include <cstdlib>
#include <cstring>

namespace sf2::render {

namespace {

SDL_Texture* load_png_texture(
    SDL_Renderer* renderer,
    const char* path,
    FighterPaletteTint tint = {}
) {
    SDL_Surface* raw = IMG_Load(path);
    if (!raw) {
        return nullptr;
    }

    SDL_Surface* surf = raw;
    if (tint.enabled) {
        SDL_Surface* rgba = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_ABGR8888, 0);
        if (rgba) {
            SDL_FreeSurface(raw);
            surf = rgba;
            if (SDL_LockSurface(surf) == 0) {
                const int total = surf->w * surf->h;
                auto* px = static_cast<uint32_t*>(surf->pixels);
                for (int i = 0; i < total; ++i) {
                    const uint32_t c = px[i];
                    const uint8_t a = static_cast<uint8_t>((c >> 24) & 0xFFu);
                    if (a < 16) continue;
                    const int r = static_cast<int>(c & 0xFFu);
                    const int g = static_cast<int>((c >> 8) & 0xFFu);
                    const int b = static_cast<int>((c >> 16) & 0xFFu);

                    const int max_c = (r > g) ? ((r > b) ? r : b) : ((g > b) ? g : b);
                    const int min_c = (r < g) ? ((r < b) ? r : b) : ((g < b) ? g : b);
                    // Detect outfit pixels across Ryu (white gi), Ken (red gi), Chun-Li (blue qipao), Guile (green fatigues)
                    // while preserving warm skin tones (R > G > B with moderate R-G and G-B) and dark outlines!
                    const bool neutral_gi = (max_c >= 105) && ((max_c - min_c) <= 28);
                    const bool red_gi     = (r >= 105) && (r > g + 48) && (r > b + 48);
                    const bool blue_dress = (b >= 95)  && (b > r + 36) && (b > g + 14);
                    const bool green_vest = (g >= 80)  && (g > r + 14) && (g > b + 18);

                    if (neutral_gi || red_gi || blue_dress || green_vest) {
                        int nr = (max_c * static_cast<int>(tint.cloth_r)) / 228;
                        int ng = (max_c * static_cast<int>(tint.cloth_g)) / 228;
                        int nb = (max_c * static_cast<int>(tint.cloth_b)) / 228;
                        if (nr > 255) nr = 255;
                        if (ng > 255) ng = 255;
                        if (nb > 255) nb = 255;
                        px[i] = static_cast<uint32_t>(nr) |
                                (static_cast<uint32_t>(ng) << 8) |
                                (static_cast<uint32_t>(nb) << 16) |
                                (static_cast<uint32_t>(a) << 24);
                    }
                }
                SDL_UnlockSurface(surf);
            }
        }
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
    menu.title_logo_turbo = load_png_texture(renderer, "assets/ui/title_logo_turbo.png");
    menu.title_cursor     = load_png_texture(renderer, "assets/ui/title_cursor.png");
    menu.world_map        = load_png_texture(renderer, "assets/ui/world_map.png");
    menu.select_portraits = load_png_texture(renderer, "assets/ui/select_portraits.png");
    menu.beaten_portraits = load_png_texture(renderer, "assets/ui/beaten_portraits.png");
    menu.vs_emblem        = load_png_texture(renderer, "assets/ui/vs_emblem.png");
    menu.capcom_logo      = load_png_texture(renderer, "assets/ui/capcom_logo.png");
    menu.arcade_font      = load_png_texture(renderer, "assets/ui/arcade_font.png");
    menu.hud_atlas        = load_png_texture(renderer, "assets/ui/hud_atlas.png");
    set_arcade_font_texture(menu.arcade_font);
    return (menu.title_logo != nullptr) && (menu.world_map != nullptr) && (menu.select_portraits != nullptr);
}

void assets_unload_menu(MenuAssets& menu) {
    set_arcade_font_texture(nullptr);
    auto destroy = [](SDL_Texture*& t) {
        if (t) {
            SDL_DestroyTexture(t);
            t = nullptr;
        }
    };
    destroy(menu.title_logo);
    destroy(menu.title_logo_turbo);
    destroy(menu.title_cursor);
    destroy(menu.world_map);
    destroy(menu.select_portraits);
    destroy(menu.beaten_portraits);
    destroy(menu.vs_emblem);
    destroy(menu.capcom_logo);
    destroy(menu.arcade_font);
    destroy(menu.hud_atlas);
    menu.img_initialized = false;
}

bool intro_open(IntroPlayer& player, SDL_Renderer* renderer, const char* path) {
    intro_close(player);
    std::FILE* f = std::fopen(path, "rb");
    if (!f) {
        return false;
    }
    char magic[4] = {};
    uint16_t w = 0, h = 0, div = 2;
    uint32_t count = 0;
    if (std::fread(magic, 1, 4, f) != 4 || std::memcmp(magic, "SF2I", 4) != 0 ||
        std::fread(&w, 2, 1, f) != 1 || std::fread(&h, 2, 1, f) != 1 ||
        std::fread(&count, 4, 1, f) != 1 || std::fread(&div, 2, 1, f) != 1 ||
        w == 0 || h == 0 || w > 512 || h > 272 || count == 0) {
        std::fclose(f);
        return false;
    }

    SDL_Texture* tex = SDL_CreateTexture(
        renderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, w, h
    );
    if (!tex) {
        std::fclose(f);
        return false;
    }

    const size_t pixel_count = static_cast<size_t>(w) * static_cast<size_t>(h);
    uint16_t* fbuf = static_cast<uint16_t*>(std::calloc(pixel_count, sizeof(uint16_t)));
    uint16_t* rbuf = static_cast<uint16_t*>(std::malloc(pixel_count * 2u * sizeof(uint16_t)));
    if (!fbuf || !rbuf) {
        std::free(fbuf);
        std::free(rbuf);
        SDL_DestroyTexture(tex);
        std::fclose(f);
        return false;
    }

    player.file = f;
    player.texture = tex;
    player.frame_buf = fbuf;
    player.rle_buf = rbuf;
    player.width = w;
    player.height = h;
    player.total_frames = count;
    player.current_frame = 0;
    player.fps_div = (div == 0) ? 1 : div;
    player.tick = 0;
    return true;
}

bool intro_step_and_render(IntroPlayer& player, SDL_Renderer* renderer) {
    if (!player.file || !player.texture || player.current_frame >= player.total_frames) {
        return false;
    }

    if (player.tick == 0) {
        uint32_t byte_len = 0;
        if (std::fread(&byte_len, 4, 1, player.file) != 1) {
            return false;
        }
        const size_t pixel_count = static_cast<size_t>(player.width) * static_cast<size_t>(player.height);
        const size_t max_bytes = pixel_count * 2u * sizeof(uint16_t);
        if (byte_len == 0 || byte_len > max_bytes ||
            std::fread(player.rle_buf, 1, byte_len, player.file) != byte_len) {
            return false;
        }

        const size_t pairs = byte_len / 4u;
        size_t dst_idx = 0;
        for (size_t i = 0; i < pairs && dst_idx < pixel_count; ++i) {
            const uint16_t run = player.rle_buf[i * 2u];
            const uint16_t col = player.rle_buf[i * 2u + 1u];
            size_t end = dst_idx + run;
            if (end > pixel_count) end = pixel_count;
            while (dst_idx < end) {
                player.frame_buf[dst_idx++] = col;
            }
        }

        SDL_UpdateTexture(player.texture, nullptr, player.frame_buf, player.width * 2);
        ++player.current_frame;
    }

    player.tick = static_cast<uint16_t>((player.tick + 1u) % player.fps_div);

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    // Authentic 4:3 SNES presentation centered cleanly on PSP 480x272 (312x272)
    SDL_Rect dst{84, 0, 312, 272};
    SDL_RenderCopy(renderer, player.texture, nullptr, &dst);
    SDL_RenderPresent(renderer);
    return (player.current_frame < player.total_frames);
}

void intro_close(IntroPlayer& player) {
    if (player.file) {
        std::fclose(player.file);
        player.file = nullptr;
    }
    if (player.texture) {
        SDL_DestroyTexture(player.texture);
        player.texture = nullptr;
    }
    if (player.frame_buf) {
        std::free(player.frame_buf);
        player.frame_buf = nullptr;
    }
    if (player.rle_buf) {
        std::free(player.rle_buf);
        player.rle_buf = nullptr;
    }
    player.width = 0;
    player.height = 0;
    player.total_frames = 0;
    player.current_frame = 0;
    player.tick = 0;
}

bool assets_load_match(
    MatchAssets& assets,
    SDL_Renderer* renderer,
    const char* stage_path,
    const char* p1_sheet_path,
    const char* p2_sheet_path,
    FighterPaletteTint p1_tint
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
    destroy(assets.stage_b);
    destroy(assets.fighters[0]);
    destroy(assets.fighters[1]);
    destroy(assets.fighters_ext[0]);
    destroy(assets.fighters_ext[1]);
    destroy(assets.fx_atlas);
    destroy(assets.hud_atlas);
    destroy(assets.hadouken);
    destroy(assets.bonus_props);

    assets.stage       = load_png_texture(renderer, stage_path);
    // Optional 2nd stage animation frame (<stage>_b.png) if present!
    if (stage_path) {
        char b_path[128] = {};
        const char* dot = std::strrchr(stage_path, '.');
        if (dot && static_cast<size_t>(dot - stage_path) < sizeof(b_path) - 8) {
            const size_t base_len = static_cast<size_t>(dot - stage_path);
            std::memcpy(b_path, stage_path, base_len);
            std::snprintf(b_path + base_len, sizeof(b_path) - base_len, "_b.png");
            assets.stage_b = load_png_texture(renderer, b_path);
        }
    }

    auto load_ext = [&](const char* base_sheet, FighterPaletteTint tint) -> SDL_Texture* {
        if (!base_sheet) return nullptr;
        char ext_path[128] = {};
        const char* dot = std::strrchr(base_sheet, '.');
        if (dot && static_cast<size_t>(dot - base_sheet) < sizeof(ext_path) - 10) {
            const size_t base_len = static_cast<size_t>(dot - base_sheet);
            std::memcpy(ext_path, base_sheet, base_len);
            std::snprintf(ext_path + base_len, sizeof(ext_path) - base_len, "_ext.png");
            return load_png_texture(renderer, ext_path, tint);
        }
        return nullptr;
    };

    assets.fighters[0]     = load_png_texture(renderer, p1_sheet_path, p1_tint);
    assets.fighters[1]     = load_png_texture(renderer, p2_sheet_path);
    assets.fighters_ext[0] = load_ext(p1_sheet_path, p1_tint);
    assets.fighters_ext[1] = load_ext(p2_sheet_path, FighterPaletteTint{});
    assets.fx_atlas        = load_png_texture(renderer, "assets/fx/fx_atlas.png");
    assets.hud_atlas       = load_png_texture(renderer, "assets/ui/hud_atlas.png");
    assets.hadouken        = load_png_texture(renderer, "assets/fx/hadouken.png");
    assets.bonus_props     = load_png_texture(renderer, "assets/fx/bonus_props.png");
    assets.p1_hud_name     = nullptr;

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
    if (assets.fighters_ext[slot]) {
        SDL_DestroyTexture(assets.fighters_ext[slot]);
        assets.fighters_ext[slot] = nullptr;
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
    destroy(assets.stage_b);
    destroy(assets.fighters[0]);
    destroy(assets.fighters[1]);
    destroy(assets.fighters_ext[0]);
    destroy(assets.fighters_ext[1]);
    destroy(assets.fx_atlas);
    destroy(assets.hud_atlas);
    destroy(assets.hadouken);
    destroy(assets.bonus_props);
    assets.p1_hud_name = nullptr;
}

}  // namespace sf2::render
