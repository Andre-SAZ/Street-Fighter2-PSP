#include "render/asset_manager.h"

#include <SDL2/SDL_image.h>
#include <cstdlib>
#include <cstring>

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
    menu.title_cursor     = load_png_texture(renderer, "assets/ui/title_cursor.png");
    menu.world_map        = load_png_texture(renderer, "assets/ui/world_map.png");
    menu.select_portraits = load_png_texture(renderer, "assets/ui/select_portraits.png");
    menu.beaten_portraits = load_png_texture(renderer, "assets/ui/beaten_portraits.png");
    menu.vs_emblem        = load_png_texture(renderer, "assets/ui/vs_emblem.png");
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
    destroy(menu.title_cursor);
    destroy(menu.world_map);
    destroy(menu.select_portraits);
    destroy(menu.beaten_portraits);
    destroy(menu.vs_emblem);
    destroy(menu.capcom_logo);
    destroy(menu.intro_city);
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
