#include "world/world_state.h"

#include "core/fighter_def.h"
#include "core/game_state.h"
#include "render/menu_renderer.h"

#include <SDL2/SDL_image.h>
#include <cstdio>
#include <cstring>

namespace sf2::world {

namespace {

constexpr int kTilesetCols = 16;
constexpr int kCharW = 16;
constexpr int kCharH = 24;
constexpr int kAvatarSheetW = kCharW * 12;  // 192 px (4 dirs x 3 frames)
constexpr int kAvatarSheetH = kCharH;       // 24 px

constexpr uint32_t pack_rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
    return static_cast<uint32_t>(r) |
           (static_cast<uint32_t>(g) << 8) |
           (static_cast<uint32_t>(b) << 16) |
           (static_cast<uint32_t>(a) << 24);
}

uint32_t shade_rgba(uint8_t r, uint8_t g, uint8_t b, int num, int den) {
    auto clamp8 = [](int v) -> uint8_t {
        if (v < 0) return 0;
        if (v > 255) return 255;
        return static_cast<uint8_t>(v);
    };
    return pack_rgba(clamp8(r * num / den), clamp8(g * num / den), clamp8(b * num / den), 255);
}

void put_px(uint32_t* buf, int w, int h, int x, int y, uint32_t c) {
    if (x >= 0 && x < w && y >= 0 && y < h) {
        buf[y * w + x] = c;
    }
}

void fill_px(uint32_t* buf, int w, int h, int x0, int y0, int rw, int rh, uint32_t c) {
    for (int y = y0; y < y0 + rh; ++y) {
        for (int x = x0; x < x0 + rw; ++x) {
            put_px(buf, w, h, x, y, c);
        }
    }
}

// Bakes a 16x24 rounded 16-bit JRPG chibi sprite frame (matching assets/world/world_chars.png)
// directly into the 192x24 dynamic Avatar sheet using the player's customized colors!
void bake_avatar_frame(
    uint32_t* sheet,
    int dir,       // 0=Down, 1=Up, 2=Left, 3=Right
    int step_idx,  // 0=StepL, 1=Idle, 2=StepR
    uint8_t cr, uint8_t cg, uint8_t cb,
    uint8_t tr, uint8_t tg, uint8_t tb,
    uint8_t sr, uint8_t sg, uint8_t sb,
    uint8_t hr, uint8_t hg, uint8_t hb
) {
    uint32_t tmp[kCharW * kCharH] = {};
    const bool flip = (dir == 3);
    const int d = flip ? 2 : dir;

    const uint32_t kOutline = pack_rgba(24, 20, 32, 255);
    const uint32_t kShadow  = pack_rgba(20, 22, 34, 140);
    const uint32_t kBoot    = pack_rgba(56, 46, 52, 255);
    const uint32_t kBootHi  = pack_rgba(88, 74, 82, 255);
    const uint32_t kEyeCol  = pack_rgba(48, 108, 186, 255);
    const uint32_t kWhite   = pack_rgba(250, 252, 255, 255);

    const uint32_t c_hi  = shade_rgba(cr, cg, cb, 118, 100);
    const uint32_t c_mid = pack_rgba(cr, cg, cb, 255);
    const uint32_t c_lo  = shade_rgba(cr, cg, cb, 72, 100);
    const uint32_t t_mid = pack_rgba(tr, tg, tb, 255);
    const uint32_t t_lo  = shade_rgba(tr, tg, tb, 72, 100);
    const uint32_t s_mid = pack_rgba(sr, sg, sb, 255);
    const uint32_t s_lo  = shade_rgba(sr, sg, sb, 80, 100);
    const uint32_t h_hi  = shade_rgba(hr, hg, hb, 132, 100);
    const uint32_t h_mid = pack_rgba(hr, hg, hb, 255);
    const uint32_t h_lo  = shade_rgba(hr, hg, hb, 68, 100);

    const int bob = (step_idx != 1) ? -1 : 0;

    // Ground shadow
    fill_px(tmp, kCharW, kCharH, 4, 21, 8, 2, kShadow);
    fill_px(tmp, kCharW, kCharH, 3, 22, 10, 1, kShadow);

    if (d == 0 || d == 1) {
        const int l_off = (step_idx == 0) ? -1 : ((step_idx == 2) ? 1 : 0);
        const int r_off = -l_off;
        fill_px(tmp, kCharW, kCharH, 4, 18 + l_off, 3, 4, kOutline);
        fill_px(tmp, kCharW, kCharH, 5, 18 + l_off, 2, 3, kBoot);
        put_px(tmp, kCharW, kCharH, 5, 19 + l_off, kBootHi);

        fill_px(tmp, kCharW, kCharH, 9, 18 + r_off, 3, 4, kOutline);
        fill_px(tmp, kCharW, kCharH, 9, 18 + r_off, 2, 3, kBoot);
        put_px(tmp, kCharW, kCharH, 10, 19 + r_off, kBootHi);

        // Torso
        fill_px(tmp, kCharW, kCharH, 3, 12 + bob, 10, 7, kOutline);
        fill_px(tmp, kCharW, kCharH, 4, 13 + bob, 8, 5, c_mid);
        fill_px(tmp, kCharW, kCharH, 5, 13 + bob, 6, 2, c_hi);
        fill_px(tmp, kCharW, kCharH, 4, 17 + bob, 8, 1, c_lo);
        if (d == 0) fill_px(tmp, kCharW, kCharH, 7, 13 + bob, 2, 2, s_lo);
        fill_px(tmp, kCharW, kCharH, 4, 16 + bob, 8, 1, t_mid);
        fill_px(tmp, kCharW, kCharH, 7, 16 + bob, 2, 2, t_lo);

        // Arms
        const int al_y = 13 + bob + ((step_idx == 0) ? 1 : ((step_idx == 2) ? -1 : 0));
        const int ar_y = 13 + bob + ((step_idx == 0) ? -1 : ((step_idx == 2) ? 1 : 0));
        fill_px(tmp, kCharW, kCharH, 2, al_y, 2, 5, kOutline);
        put_px(tmp, kCharW, kCharH, 2, al_y + 1, c_lo);
        put_px(tmp, kCharW, kCharH, 2, al_y + 3, s_mid);
        fill_px(tmp, kCharW, kCharH, 12, ar_y, 2, 5, kOutline);
        put_px(tmp, kCharW, kCharH, 13, ar_y + 1, c_lo);
        put_px(tmp, kCharW, kCharH, 13, ar_y + 3, s_mid);

        // Rounded chibi head outline
        fill_px(tmp, kCharW, kCharH, 5, 2 + bob, 6, 1, kOutline);
        fill_px(tmp, kCharW, kCharH, 4, 3 + bob, 8, 1, kOutline);
        fill_px(tmp, kCharW, kCharH, 3, 4 + bob, 10, 7, kOutline);
        fill_px(tmp, kCharW, kCharH, 4, 11 + bob, 8, 1, kOutline);
        fill_px(tmp, kCharW, kCharH, 5, 12 + bob, 6, 1, kOutline);

        if (d == 0) {
            fill_px(tmp, kCharW, kCharH, 4, 6 + bob, 8, 5, s_mid);
            fill_px(tmp, kCharW, kCharH, 5, 11 + bob, 6, 1, s_lo);
            fill_px(tmp, kCharW, kCharH, 5, 6 + bob, 6, 1, s_lo);
            // 2px tall JRPG eyes
            fill_px(tmp, kCharW, kCharH, 5, 8 + bob, 2, 2, kOutline);
            put_px(tmp, kCharW, kCharH, 5, 8 + bob, kWhite);
            put_px(tmp, kCharW, kCharH, 6, 9 + bob, kEyeCol);
            fill_px(tmp, kCharW, kCharH, 9, 8 + bob, 2, 2, kOutline);
            put_px(tmp, kCharW, kCharH, 9, 8 + bob, kWhite);
            put_px(tmp, kCharW, kCharH, 10, 9 + bob, kEyeCol);
            // 3-tone hair + headband
            fill_px(tmp, kCharW, kCharH, 5, 3 + bob, 6, 1, h_mid);
            fill_px(tmp, kCharW, kCharH, 4, 4 + bob, 8, 3, h_mid);
            fill_px(tmp, kCharW, kCharH, 5, 4 + bob, 6, 1, h_hi);
            put_px(tmp, kCharW, kCharH, 4, 6 + bob, h_lo);
            put_px(tmp, kCharW, kCharH, 7, 6 + bob, h_lo);
            put_px(tmp, kCharW, kCharH, 8, 6 + bob, h_lo);
            put_px(tmp, kCharW, kCharH, 11, 6 + bob, h_lo);
            fill_px(tmp, kCharW, kCharH, 3, 6 + bob, 1, 4, h_lo);
            fill_px(tmp, kCharW, kCharH, 12, 6 + bob, 1, 4, h_lo);
            fill_px(tmp, kCharW, kCharH, 4, 5 + bob, 8, 1, t_mid);
        } else {
            fill_px(tmp, kCharW, kCharH, 5, 3 + bob, 6, 1, h_mid);
            fill_px(tmp, kCharW, kCharH, 4, 4 + bob, 8, 7, h_mid);
            fill_px(tmp, kCharW, kCharH, 5, 4 + bob, 6, 2, h_hi);
            fill_px(tmp, kCharW, kCharH, 5, 10 + bob, 6, 2, h_lo);
            fill_px(tmp, kCharW, kCharH, 4, 5 + bob, 8, 1, t_mid);
            fill_px(tmp, kCharW, kCharH, 7, 6 + bob, 2, 3, t_mid);
        }
    } else {
        const int stride = (step_idx == 0) ? -2 : ((step_idx == 2) ? 2 : 0);
        fill_px(tmp, kCharW, kCharH, 7 - stride / 2, 18, 4, 4, kOutline);
        fill_px(tmp, kCharW, kCharH, 8 - stride / 2, 19, 2, 2, kBoot);
        fill_px(tmp, kCharW, kCharH, 5 + stride / 2, 18, 4, 4, kOutline);
        fill_px(tmp, kCharW, kCharH, 6 + stride / 2, 19, 2, 2, kBootHi);

        fill_px(tmp, kCharW, kCharH, 4, 12 + bob, 8, 7, kOutline);
        fill_px(tmp, kCharW, kCharH, 5, 13 + bob, 6, 5, c_mid);
        fill_px(tmp, kCharW, kCharH, 5, 13 + bob, 3, 3, c_hi);
        fill_px(tmp, kCharW, kCharH, 5, 16 + bob, 6, 1, t_mid);
        const int arm_x = 6 + ((step_idx == 0) ? 1 : ((step_idx == 2) ? -1 : 0));
        fill_px(tmp, kCharW, kCharH, arm_x, 13 + bob, 3, 5, kOutline);
        fill_px(tmp, kCharW, kCharH, arm_x + 1, 14 + bob, 1, 2, c_lo);
        put_px(tmp, kCharW, kCharH, arm_x + 1, 16 + bob, s_mid);

        fill_px(tmp, kCharW, kCharH, 5, 2 + bob, 6, 1, kOutline);
        fill_px(tmp, kCharW, kCharH, 4, 3 + bob, 8, 1, kOutline);
        fill_px(tmp, kCharW, kCharH, 3, 4 + bob, 10, 7, kOutline);
        fill_px(tmp, kCharW, kCharH, 4, 11 + bob, 8, 1, kOutline);
        fill_px(tmp, kCharW, kCharH, 5, 12 + bob, 6, 1, kOutline);

        fill_px(tmp, kCharW, kCharH, 4, 6 + bob, 5, 5, s_mid);
        fill_px(tmp, kCharW, kCharH, 5, 11 + bob, 4, 1, s_lo);
        fill_px(tmp, kCharW, kCharH, 5, 8 + bob, 2, 2, kOutline);
        put_px(tmp, kCharW, kCharH, 5, 8 + bob, kWhite);
        put_px(tmp, kCharW, kCharH, 6, 9 + bob, kEyeCol);

        fill_px(tmp, kCharW, kCharH, 5, 3 + bob, 6, 1, h_mid);
        fill_px(tmp, kCharW, kCharH, 4, 4 + bob, 8, 3, h_mid);
        fill_px(tmp, kCharW, kCharH, 5, 4 + bob, 5, 1, h_hi);
        fill_px(tmp, kCharW, kCharH, 8, 6 + bob, 4, 5, h_mid);
        fill_px(tmp, kCharW, kCharH, 9, 9 + bob, 3, 2, h_lo);
        fill_px(tmp, kCharW, kCharH, 4, 5 + bob, 8, 1, t_mid);
        fill_px(tmp, kCharW, kCharH, 12, 5 + bob, 2, 2, t_mid);
    }

    const int col = dir * 3 + step_idx;
    const int ox = col * kCharW;
    for (int y = 0; y < kCharH; ++y) {
        for (int x = 0; x < kCharW; ++x) {
            const int sx = flip ? (kCharW - 1 - x) : x;
            sheet[y * kAvatarSheetW + ox + x] = tmp[y * kCharW + sx];
        }
    }
}

void ensure_avatar_texture_baked(SDL_Renderer* renderer, WorldAssets& assets, const AvatarProfile& av) {
    const uint32_t key = static_cast<uint32_t>(av.palette_id) |
                         (static_cast<uint32_t>(av.skin_tone) << 8) |
                         (static_cast<uint32_t>(av.hair_color) << 16);
    if (assets.avatar_tex && assets.avatar_bake_key == key) {
        return;
    }
    if (!assets.avatar_tex) {
        assets.avatar_tex = SDL_CreateTexture(
            renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC,
            kAvatarSheetW, kAvatarSheetH
        );
        if (!assets.avatar_tex) return;
        SDL_SetTextureBlendMode(assets.avatar_tex, SDL_BLENDMODE_BLEND);
    }

    const auto& pal = avatar_get_palette(av.palette_id);
    const auto& skin = avatar_get_skin_tone(av.skin_tone);
    const auto& hair = avatar_get_hair_color(av.hair_color);

    uint32_t pixels[kAvatarSheetW * kAvatarSheetH] = {};
    for (int d = 0; d < 4; ++d) {
        for (int s = 0; s < 3; ++s) {
            bake_avatar_frame(
                pixels, d, s,
                pal.cloth_r, pal.cloth_g, pal.cloth_b,
                pal.trim_r, pal.trim_g, pal.trim_b,
                skin.r, skin.g, skin.b,
                hair.r, hair.g, hair.b
            );
        }
    }
    SDL_UpdateTexture(assets.avatar_tex, nullptr, pixels, kAvatarSheetW * static_cast<int>(sizeof(uint32_t)));
    assets.avatar_bake_key = key;
}

void draw_jrpg_sheet_sprite(
    SDL_Renderer* r,
    SDL_Texture* sheet,
    int row,
    FacingDir facing,
    bool walking,
    uint16_t anim_ticks,
    int center_x,
    int foot_y,
    int scale = 1
) {
    if (!sheet) return;
    static constexpr int kWalkCycle[4] = {0, 1, 2, 1};
    const int step = walking ? kWalkCycle[(anim_ticks / 7u) % 4u] : 1;
    const int dir = static_cast<int>(facing) % 4;
    const int col = dir * 3 + step;

    SDL_Rect src{col * kCharW, row * kCharH, kCharW, kCharH};
    const int dw = kCharW * scale;
    const int dh = kCharH * scale;
    SDL_Rect dst{center_x - dw / 2, foot_y - dh + 4 * scale, dw, dh};
    SDL_RenderCopy(r, sheet, &src, &dst);
}

int fighter_to_select_grid_idx(sf2::core::CharacterId id) {
    for (int i = 0; i < 12; ++i) {
        if (sf2::core::kSelectGridOrder[i] == id) return i;
    }
    return 0;
}

void draw_fighter_portrait(
    SDL_Renderer* r,
    SDL_Texture* portraits_atlas,
    sf2::core::CharacterId id,
    int x, int y, int w, int h
) {
    if (!portraits_atlas) return;
    const int grid_idx = fighter_to_select_grid_idx(id);
    SDL_Rect src{(grid_idx % 6) * 64, (grid_idx / 6) * 64, 64, 64};
    SDL_Rect dst{x, y, w, h};
    SDL_RenderCopy(r, portraits_atlas, &src, &dst);
}

void draw_framed_box(
    SDL_Renderer* r,
    int x, int y, int w, int h,
    uint8_t bg_r, uint8_t bg_g, uint8_t bg_b, uint8_t bg_a
) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, bg_r, bg_g, bg_b, bg_a);
    SDL_Rect fill{x, y, w, h};
    SDL_RenderFillRect(r, &fill);

    SDL_SetRenderDrawColor(r, 240, 200, 64, 255);
    SDL_RenderDrawRect(r, &fill);
    SDL_Rect inner{x + 2, y + 2, w - 4, h - 4};
    SDL_SetRenderDrawColor(r, 72, 128, 216, 255);
    SDL_RenderDrawRect(r, &inner);
}

void draw_wrapped_text(SDL_Renderer* r, const char* text, int x, int y, int max_chars, int line_h) {
    if (!text) return;
    const size_t len = std::strlen(text);
    if (static_cast<int>(len) <= max_chars) {
        sf2::render::draw_pixel_text(r, text, x, y, 1);
        return;
    }
    int split = max_chars;
    for (int i = max_chars; i > 0; --i) {
        if (text[i] == ' ') {
            split = i;
            break;
        }
    }
    char line1[80] = {};
    const int n1 = (split < 79) ? split : 79;
    std::memcpy(line1, text, static_cast<size_t>(n1));
    line1[n1] = '\0';
    sf2::render::draw_pixel_text(r, line1, x, y, 1);

    const char* rest = text + split;
    while (*rest == ' ') ++rest;
    if (*rest != '\0') {
        sf2::render::draw_pixel_text(r, rest, x, y + line_h, 1);
    }
}

int count_unlocked_moves(const AvatarProfile& av) {
    int count = 0;
    for (uint8_t i = 1; i < static_cast<uint8_t>(sf2::core::MoveId::Count); ++i) {
        if ((av.unlocked_moves_mask & (1u << i)) != 0u) ++count;
    }
    return count;
}

bool is_story_target_npc(const WorldState& world, const WorldNpc& npc) {
    if (!npc.is_master) return false;
    const uint8_t ch = world.data.story_chapter;
    const uint8_t st = world.data.story_step;
    if (ch == 1) {
        if (st == 0) return npc.master_id == MasterId::Ryu;
        if (st == 1) return npc.master_id == MasterId::Ken;
        return npc.master_id == MasterId::ChunLi;
    }
    if (ch == 2) return npc.master_id == MasterId::Guile;
    if (ch == 3) return npc.master_id == MasterId::Balrog;
    if (ch == 4) {
        const bool vega_done = (world.data.masters_defeated_mask & (1u << static_cast<uint8_t>(MasterId::Vega))) != 0u;
        const bool sagat_done = (world.data.masters_defeated_mask & (1u << static_cast<uint8_t>(MasterId::Sagat))) != 0u;
        if (!vega_done && npc.master_id == MasterId::Vega) return true;
        if (!sagat_done && npc.master_id == MasterId::Sagat) return true;
        if (vega_done && sagat_done && npc.master_id == MasterId::Bison) return true;
    }
    return false;
}

}  // namespace

void unload_room_textures(WorldAssets& assets) {
    for (int i = 0; i < 4; ++i) {
        if (assets.room_tex[i]) {
            SDL_DestroyTexture(assets.room_tex[i]);
            assets.room_tex[i] = nullptr;
        }
    }
    assets.loaded_room_id = 0xFFFFu;
    assets.room_has_hd = false;
    assets.room_is_quads = false;
}

void ensure_room_textures_loaded(SDL_Renderer* renderer, WorldAssets& assets, uint16_t map_id) {
    if (assets.loaded_room_id == map_id) return;
    unload_room_textures(assets);
    assets.loaded_room_id = map_id;
    if (!renderer) return;

    const auto& meta = map_get_meta(map_id);
    char path[96] = {};
    if (!meta.is_interior) {
        bool all_ok = true;
        for (int q = 0; q < 4; ++q) {
            std::snprintf(path, sizeof(path), "assets/world/maps/map_%02u_q%d.png", static_cast<unsigned>(map_id), q);
            assets.room_tex[q] = IMG_LoadTexture(renderer, path);
            if (!assets.room_tex[q]) {
                all_ok = false;
                break;
            }
        }
        if (all_ok) {
            assets.room_has_hd = true;
            assets.room_is_quads = true;
        } else {
            unload_room_textures(assets);
            assets.loaded_room_id = map_id;
        }
    } else {
        std::snprintf(path, sizeof(path), "assets/world/maps/map_%02u.png", static_cast<unsigned>(map_id));
        assets.room_tex[0] = IMG_LoadTexture(renderer, path);
        if (assets.room_tex[0]) {
            assets.room_has_hd = true;
            assets.room_is_quads = false;
        }
    }
}

bool world_load_assets(WorldAssets& assets, SDL_Renderer* renderer) {
    world_unload_assets(assets);
    if (!renderer) return false;

    assets.tileset_tex = IMG_LoadTexture(renderer, "assets/world/world_tileset.png");
    if (assets.tileset_tex) {
        SDL_SetTextureBlendMode(assets.tileset_tex, SDL_BLENDMODE_BLEND);
    }
    assets.chars_tex = IMG_LoadTexture(renderer, "assets/world/world_chars.png");
    if (assets.chars_tex) {
        SDL_SetTextureBlendMode(assets.chars_tex, SDL_BLENDMODE_BLEND);
    }
    assets.masters_hd_tex = IMG_LoadTexture(renderer, "assets/world/world_masters_hd.png");
    if (assets.masters_hd_tex) {
        SDL_SetTextureBlendMode(assets.masters_hd_tex, SDL_BLENDMODE_BLEND);
    }
    assets.avatar_bake_key = 0xFFFFFFFFu;
    assets.loaded = (assets.tileset_tex != nullptr) || (assets.masters_hd_tex != nullptr);
    return assets.loaded;
}

void world_unload_assets(WorldAssets& assets) {
    unload_room_textures(assets);
    if (assets.tileset_tex) {
        SDL_DestroyTexture(assets.tileset_tex);
        assets.tileset_tex = nullptr;
    }
    if (assets.chars_tex) {
        SDL_DestroyTexture(assets.chars_tex);
        assets.chars_tex = nullptr;
    }
    if (assets.masters_hd_tex) {
        SDL_DestroyTexture(assets.masters_hd_tex);
        assets.masters_hd_tex = nullptr;
    }
    if (assets.avatar_tex) {
        SDL_DestroyTexture(assets.avatar_tex);
        assets.avatar_tex = nullptr;
    }
    assets.avatar_bake_key = 0xFFFFFFFFu;
    assets.loaded = false;
}

void world_render(
    SDL_Renderer* renderer,
    WorldAssets& assets,
    const sf2::render::MenuAssets& menu_assets,
    const WorldState& world,
    sf2::scene::SceneId current_scene,
    uint32_t ui_frame
) {
    const auto& av = world.data.avatar;
    const auto& pal = avatar_get_palette(av.palette_id);
    const auto& skin = avatar_get_skin_tone(av.skin_tone);
    const auto& hair = avatar_get_hair_color(av.hair_color);

    ensure_avatar_texture_baked(renderer, assets, av);

    // =========================================================================
    // 0. WORLD_CREATE: First-Time Avatar Character Creation Screen
    // =========================================================================
    if (current_scene == sf2::scene::SceneId::WORLD_CREATE) {
        SDL_SetRenderDrawColor(renderer, 14, 20, 42, 255);
        SDL_RenderClear(renderer);

        draw_framed_box(renderer, 8, 6, 464, 260, 18, 28, 56, 255);
        SDL_SetRenderDrawColor(renderer, 255, 214, 56, 255);
        sf2::render::draw_pixel_text(renderer, "WORLD TOUR - CREATE YOUR FIGHTER", 20, 15, 2);

        const auto& base_prof = sf2::core::get_fighter_profile(av.base_style);
        const auto& bld = avatar_get_build(av.build_type);
        const auto starter_mv = avatar_get_starting_move(av.base_style);

        char lines[7][48] = {};
        if (world.create_editing_name) {
            std::snprintf(lines[0], sizeof(lines[0]), "NAME    : [ %s ] (EDIT)", av.name);
        } else {
            std::snprintf(lines[0], sizeof(lines[0]), "NAME    : < %s > (X:EDIT)", av.name);
        }
        std::snprintf(lines[1], sizeof(lines[1]), "STYLE   : < %s >", base_prof.name);
        std::snprintf(lines[2], sizeof(lines[2]), "BUILD   : < %s >", bld.name);
        std::snprintf(lines[3], sizeof(lines[3]), "OUTFIT  : < %s >", pal.name);
        std::snprintf(lines[4], sizeof(lines[4]), "SKIN    : < %s >", skin.name);
        std::snprintf(lines[5], sizeof(lines[5]), "HAIR    : < %s >", hair.name);
        std::snprintf(lines[6], sizeof(lines[6]), ">>> START WORLD TOUR! <<<");

        for (int row = 0; row < 7; ++row) {
            const int ry = 46 + row * 26;
            const bool sel = (static_cast<int>(world.create_cursor) == row);
            if (sel) {
                SDL_SetRenderDrawColor(renderer, row == 6 ? 44 : 52, row == 6 ? 128 : 84, row == 6 ? 76 : 156, 255);
                SDL_Rect hi{18, ry - 4, 294, 20};
                SDL_RenderFillRect(renderer, &hi);
                SDL_SetRenderDrawColor(renderer, 255, 228, 72, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 222, 234, 250, 255);
            }
            sf2::render::draw_pixel_text(renderer, lines[row], 24, ry, 1);

            if (row == 0 && world.create_editing_name && ((ui_frame / 12u) % 2u) == 0u) {
                const int cx = 24 + (12 + static_cast<int>(world.create_name_char_idx)) * 6;
                SDL_SetRenderDrawColor(renderer, 120, 250, 156, 255);
                SDL_Rect cur{cx, ry + 10, 6, 2};
                SDL_RenderFillRect(renderer, &cur);
            }
        }

        // Right-side Live 2x JRPG Avatar & Style Portrait Preview
        draw_framed_box(renderer, 322, 42, 142, 194, 14, 20, 38, 255);
        SDL_SetRenderDrawColor(renderer, 255, 212, 64, 255);
        const int nmw = sf2::render::measure_pixel_text(av.name, 1);
        sf2::render::draw_pixel_text(renderer, av.name, 393 - nmw / 2, 50, 1);

        draw_jrpg_sheet_sprite(
            renderer, assets.avatar_tex, 0, FacingDir::Down, true,
            static_cast<uint16_t>(ui_frame), 358, 114, 2
        );
        draw_framed_box(renderer, 398, 66, 56, 56, 10, 14, 26, 255);
        draw_fighter_portrait(renderer, menu_assets.select_portraits, av.base_style, 402, 70, 48, 48);

        SDL_SetRenderDrawColor(renderer, pal.cloth_r, pal.cloth_g, pal.cloth_b, 255);
        SDL_Rect sw1{334, 130, 26, 9}; SDL_RenderFillRect(renderer, &sw1);
        SDL_SetRenderDrawColor(renderer, pal.trim_r, pal.trim_g, pal.trim_b, 255);
        SDL_Rect sw2{364, 130, 26, 9}; SDL_RenderFillRect(renderer, &sw2);
        SDL_SetRenderDrawColor(renderer, skin.r, skin.g, skin.b, 255);
        SDL_Rect sw3{394, 130, 26, 9}; SDL_RenderFillRect(renderer, &sw3);
        SDL_SetRenderDrawColor(renderer, hair.r, hair.g, hair.b, 255);
        SDL_Rect sw4{424, 130, 26, 9}; SDL_RenderFillRect(renderer, &sw4);

        char hp_buf[32] = {};
        std::snprintf(hp_buf, sizeof(hp_buf), "BASE HP: %d", static_cast<int>(avatar_compute_max_hp(av)));
        SDL_SetRenderDrawColor(renderer, 232, 240, 255, 255);
        sf2::render::draw_pixel_text(renderer, hp_buf, 334, 148, 1);
        SDL_SetRenderDrawColor(renderer, 162, 224, 255, 255);
        sf2::render::draw_pixel_text(renderer, bld.desc, 334, 162, 1);

        SDL_SetRenderDrawColor(renderer, 255, 206, 68, 255);
        sf2::render::draw_pixel_text(renderer, "STARTER MOVE:", 334, 182, 1);
        SDL_SetRenderDrawColor(renderer, 124, 248, 148, 255);
        sf2::render::draw_pixel_text(renderer, get_move_display_name(starter_mv), 334, 196, 1);

        SDL_SetRenderDrawColor(renderer, 186, 206, 236, 255);
        sf2::render::draw_pixel_text(renderer, "CH.1: METRO CITY", 334, 218, 1);

        SDL_SetRenderDrawColor(renderer, 176, 198, 228, 255);
        if (world.create_editing_name) {
            sf2::render::draw_pixel_text(renderer, "UP/DN:LETTER  L/R:POS  X/O:DONE", 22, 246, 1);
        } else {
            sf2::render::draw_pixel_text(renderer, "UP/DN:ROW  L/R:CHANGE  X:CONFIRM  O:TITLE", 22, 246, 1);
        }
        SDL_RenderPresent(renderer);
        return;
    }

    // =========================================================================
    // 1. WORLD_TRAVEL: World Map Fast Travel
    // =========================================================================
    if (current_scene == sf2::scene::SceneId::WORLD_TRAVEL) {
        SDL_SetRenderDrawColor(renderer, 12, 20, 44, 255);
        SDL_RenderClear(renderer);

        if (menu_assets.world_map) {
            SDL_Rect map_dst{24, 24, 432, 144};
            SDL_RenderCopy(renderer, menu_assets.world_map, nullptr, &map_dst);
            SDL_SetRenderDrawColor(renderer, 240, 200, 64, 255);
            SDL_RenderDrawRect(renderer, &map_dst);
        } else {
            draw_framed_box(renderer, 24, 24, 432, 144, 20, 42, 82, 255);
        }

        draw_framed_box(renderer, 8, 4, 464, 18, 14, 22, 46, 235);
        SDL_SetRenderDrawColor(renderer, 255, 214, 56, 255);
        sf2::render::draw_pixel_text(renderer, "WORLD TOUR - FAST TRAVEL MAP", 18, 9, 1);
        const char* ch_title = world_get_chapter_title(world.data.story_chapter);
        const int chw = sf2::render::measure_pixel_text(ch_title, 1);
        SDL_SetRenderDrawColor(renderer, 140, 238, 255, 255);
        sf2::render::draw_pixel_text(renderer, ch_title, 462 - chw, 9, 1);

        const uint16_t cur_district = map_get_meta(world.data.map_id).parent_district;
        for (uint16_t i = 0; i < kNumDistricts; ++i) {
            const auto& d = district_get_info(i);
            const bool unlocked = world_is_district_unlocked(world.data, i);
            const bool sel = (world.travel_cursor == i);
            const bool here = (cur_district == i);

            if (sel && ((ui_frame / 10u) % 2u) == 0u) {
                SDL_SetRenderDrawColor(renderer, 255, 224, 68, 255);
                SDL_Rect ring{d.map_pin_x - 8, d.map_pin_y - 8, 16, 16};
                SDL_RenderDrawRect(renderer, &ring);
            }
            if (!unlocked) SDL_SetRenderDrawColor(renderer, 120, 126, 138, 255);
            else if (here) SDL_SetRenderDrawColor(renderer, 96, 244, 142, 255);
            else           SDL_SetRenderDrawColor(renderer, 248, 86, 68, 255);
            SDL_Rect pin{d.map_pin_x - 4, d.map_pin_y - 4, 8, 8};
            SDL_RenderFillRect(renderer, &pin);

            char num[4] = {};
            std::snprintf(num, sizeof(num), "%u", static_cast<unsigned>(i + 1));
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            sf2::render::draw_pixel_text(renderer, num, d.map_pin_x + 7, d.map_pin_y - 4, 1);
        }

        draw_framed_box(renderer, 8, 172, 464, 96, 14, 24, 52, 245);
        for (uint16_t i = 0; i < kNumDistricts; ++i) {
            const auto& d = district_get_info(i);
            const bool unlocked = world_is_district_unlocked(world.data, i);
            const bool sel = (world.travel_cursor == i);
            const bool here = (cur_district == i);
            const int ry = 179 + static_cast<int>(i) * 18;

            if (sel) {
                SDL_SetRenderDrawColor(renderer, 46, 82, 152, 255);
                SDL_Rect hi{14, ry - 2, 452, 15};
                SDL_RenderFillRect(renderer, &hi);
            }
            char row_buf[64] = {};
            std::snprintf(
                row_buf, sizeof(row_buf), "%u. %s  [%s]",
                static_cast<unsigned>(i + 1),
                d.name,
                !unlocked ? "LOCKED" : (here ? "HERE" : "OPEN")
            );
            if (!unlocked) SDL_SetRenderDrawColor(renderer, 150, 156, 172, 255);
            else if (sel)  SDL_SetRenderDrawColor(renderer, 255, 224, 68, 255);
            else           SDL_SetRenderDrawColor(renderer, 224, 236, 252, 255);
            sf2::render::draw_pixel_text(renderer, row_buf, 20, ry, 1);

            const int mw = sf2::render::measure_pixel_text(d.masters_summary, 1);
            SDL_SetRenderDrawColor(renderer, unlocked ? 142 : 120, unlocked ? 228 : 126, unlocked ? 168 : 138, 255);
            sf2::render::draw_pixel_text(renderer, d.masters_summary, 460 - mw, ry, 1);
        }

        if (world.toast_timer > 0) {
            SDL_SetRenderDrawColor(renderer, 255, 136, 124, 255);
            sf2::render::draw_pixel_text(renderer, world.toast_msg, 20, 254, 1);
        } else {
            SDL_SetRenderDrawColor(renderer, 176, 206, 240, 255);
            sf2::render::draw_pixel_text(renderer, "UP/DN:SELECT  X:TRAVEL  O:BACK", 20, 254, 1);
        }
        SDL_RenderPresent(renderer);
        return;
    }

    // =========================================================================
    // 2. WORLD_CUSTOMIZE
    // =========================================================================
    if (current_scene == sf2::scene::SceneId::WORLD_CUSTOMIZE) {
        SDL_SetRenderDrawColor(renderer, 16, 24, 46, 255);
        SDL_RenderClear(renderer);

        draw_framed_box(renderer, 8, 6, 464, 260, 20, 30, 58, 255);
        SDL_SetRenderDrawColor(renderer, 255, 212, 56, 255);
        sf2::render::draw_pixel_text(renderer, "WORLD TOUR - AVATAR & MOVESET", 20, 14, 2);

        const auto& base_prof = sf2::core::get_fighter_profile(av.base_style);

        char lines[10][44] = {};
        std::snprintf(lines[0], sizeof(lines[0]), "STYLE   : < %s >", base_prof.name);
        std::snprintf(lines[1], sizeof(lines[1]), "OUTFIT  : < %s >", pal.name);
        std::snprintf(lines[2], sizeof(lines[2]), "SKIN    : < %s >", skin.name);
        std::snprintf(lines[3], sizeof(lines[3]), "HAIR    : < %s >", hair.name);
        for (uint8_t s = 0; s < kAvatarSpecialSlots; ++s) {
            const auto& bind = avatar_get_slot_binding(s);
            std::snprintf(
                lines[4 + s], sizeof(lines[4 + s]),
                "%s : < %s >",
                bind.cmd_label,
                get_move_display_name(av.equipped_specials[s])
            );
        }
        const auto m_id = static_cast<MasterId>(world.master_view_idx % kTotalMasterSlots);
        const auto& m_def = get_master_def(m_id);
        std::snprintf(
            lines[8], sizeof(lines[8]),
            "MASTERS : < %02u/%02u %s >",
            static_cast<unsigned>(world.master_view_idx + 1),
            static_cast<unsigned>(kTotalMasterSlots),
            m_def.name
        );
        std::snprintf(lines[9], sizeof(lines[9]), "SAVE & RETURN TO MAP");

        for (int row = 0; row < 10; ++row) {
            const int ry = 40 + row * 20;
            const bool sel = (static_cast<int>(world.customize_cursor) == row);
            if (sel) {
                SDL_SetRenderDrawColor(renderer, 46, 78, 146, 255);
                SDL_Rect hi{16, ry - 3, 298, 16};
                SDL_RenderFillRect(renderer, &hi);
                SDL_SetRenderDrawColor(renderer, 255, 224, 68, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 220, 232, 248, 255);
            }
            sf2::render::draw_pixel_text(renderer, lines[row], 22, ry, 1);
        }

        // Right-side Live 2x JRPG Avatar Preview Card
        draw_framed_box(renderer, 322, 38, 142, 118, 14, 20, 38, 255);
        SDL_SetRenderDrawColor(renderer, 255, 212, 64, 255);
        const int nw = sf2::render::measure_pixel_text(av.name, 1);
        sf2::render::draw_pixel_text(renderer, av.name, 393 - nw / 2, 44, 1);

        draw_jrpg_sheet_sprite(
            renderer, assets.avatar_tex, 0, FacingDir::Down, true,
            static_cast<uint16_t>(ui_frame), 360, 102, 2
        );
        draw_framed_box(renderer, 404, 58, 50, 50, 10, 14, 26, 255);
        draw_fighter_portrait(renderer, menu_assets.select_portraits, av.base_style, 407, 61, 44, 44);

        char stat1[32] = {};
        char stat2[32] = {};
        char stat3[32] = {};
        std::snprintf(stat1, sizeof(stat1), "LV.%u  HP:%d", static_cast<unsigned>(av.level), static_cast<int>(avatar_compute_max_hp(av)));
        std::snprintf(stat2, sizeof(stat2), "XP:%u  MOVES:%d", static_cast<unsigned>(av.xp), count_unlocked_moves(av));
        std::snprintf(stat3, sizeof(stat3), "MASTERS BEAT: %d/12", world_count_masters_defeated(world.data));
        SDL_SetRenderDrawColor(renderer, 240, 244, 255, 255);
        sf2::render::draw_pixel_text(renderer, stat1, 330, 114, 1);
        sf2::render::draw_pixel_text(renderer, stat2, 330, 126, 1);
        SDL_SetRenderDrawColor(renderer, 124, 242, 152, 255);
        sf2::render::draw_pixel_text(renderer, stat3, 330, 138, 1);

        // 17-Master Status Card with Real Portrait
        draw_framed_box(renderer, 322, 162, 142, 78, 14, 20, 38, 255);
        if (m_def.implemented) {
            draw_fighter_portrait(renderer, menu_assets.select_portraits, m_def.fighter_id, 328, 170, 44, 44);
            SDL_SetRenderDrawColor(renderer, 255, 206, 56, 255);
            sf2::render::draw_pixel_text(renderer, m_def.name, 378, 170, 1);
            char aff_buf[24] = {};
            std::snprintf(
                aff_buf, sizeof(aff_buf), "AFF: %u/10",
                static_cast<unsigned>(world.data.master_affinity[world.master_view_idx % kTotalMasterSlots])
            );
            SDL_SetRenderDrawColor(renderer, 110, 238, 136, 255);
            sf2::render::draw_pixel_text(renderer, aff_buf, 378, 184, 1);
            SDL_SetRenderDrawColor(renderer, 200, 216, 238, 255);
            sf2::render::draw_pixel_text(renderer, m_def.region, 378, 198, 1);
            const bool beaten = (world.data.masters_defeated_mask & (1u << (world.master_view_idx % 12u))) != 0u;
            SDL_SetRenderDrawColor(renderer, beaten ? 255 : 156, beaten ? 220 : 168, beaten ? 72 : 192, 255);
            sf2::render::draw_pixel_text(renderer, beaten ? "DEFEATED!" : "UNDEFEATED", 328, 222, 1);
        } else {
            SDL_SetRenderDrawColor(renderer, 255, 206, 56, 255);
            sf2::render::draw_pixel_text(renderer, m_def.name, 332, 174, 1);
            SDL_SetRenderDrawColor(renderer, 238, 118, 118, 255);
            sf2::render::draw_pixel_text(renderer, "LOCKED SLOT", 332, 192, 1);
            SDL_SetRenderDrawColor(renderer, 170, 180, 198, 255);
            sf2::render::draw_pixel_text(renderer, "NEW CHALLENGER", 332, 208, 1);
        }

        SDL_SetRenderDrawColor(renderer, 176, 198, 228, 255);
        sf2::render::draw_pixel_text(renderer, "UP/DN:SELECT  L/R:CHANGE  O:BACK", 22, 246, 1);
        SDL_RenderPresent(renderer);
        return;
    }

    // =========================================================================
    // 3. WORLD_EXPLORE & WORLD_DIALOG: 32-bit PSP HD Rooms (with Tilemap Fallback)
    // =========================================================================
    const auto& meta = map_get_meta(world.data.map_id);
    ensure_room_textures_loaded(renderer, assets, world.data.map_id);

    SDL_SetRenderDrawColor(renderer, meta.is_interior ? 10 : 18, meta.is_interior ? 12 : 24, meta.is_interior ? 20 : 36, 255);
    SDL_RenderClear(renderer);

    if (assets.room_has_hd) {
        if (assets.room_is_quads) {
            constexpr int kQuadW = 320;
            constexpr int kQuadH = 208;
            for (int q = 0; q < 4; ++q) {
                if (!assets.room_tex[q]) continue;
                SDL_Rect dst{
                    (q % 2) * kQuadW - world.cam_x,
                    (q / 2) * kQuadH - world.cam_y,
                    kQuadW,
                    kQuadH
                };
                SDL_RenderCopy(renderer, assets.room_tex[q], nullptr, &dst);
            }
        } else if (assets.room_tex[0]) {
            SDL_Rect dst{
                -world.cam_x,
                -world.cam_y,
                meta.cols * kTileSize,
                meta.rows * kTileSize
            };
            SDL_RenderCopy(renderer, assets.room_tex[0], nullptr, &dst);
        }
    } else {
        for (int16_t r = 0; r < meta.rows; ++r) {
            const int dy = r * kTileSize - world.cam_y;
            if (dy + kTileSize < 0 || dy > sf2::core::kViewportHeight) continue;
            for (int16_t c = 0; c < meta.cols; ++c) {
                const int dx = c * kTileSize - world.cam_x;
                if (dx + kTileSize < 0 || dx > sf2::core::kViewportWidth) continue;

                const TileId tid = tilemap_get(world.data.map_id, c, r);
                const int tidx = static_cast<int>(tid);
                SDL_Rect dst{dx, dy, kTileSize, kTileSize};
                if (assets.tileset_tex) {
                    SDL_Rect src{
                        (tidx % kTilesetCols) * kTileSize,
                        (tidx / kTilesetCols) * kTileSize,
                        kTileSize,
                        kTileSize
                    };
                    SDL_RenderCopy(renderer, assets.tileset_tex, &src, &dst);
                } else {
                    const bool solid = tile_is_solid(tid);
                    SDL_SetRenderDrawColor(renderer, solid ? 128 : 82, solid ? 64 : 90, solid ? 54 : 104, 255);
                    SDL_RenderFillRect(renderer, &dst);
                }
            }
        }
    }

    // Building / Room Landmarks
    SDL_SetRenderDrawColor(renderer, 255, 224, 96, 255);
    for (int i = 0; i < 3; ++i) {
        if (meta.landmarks[i].label && meta.landmarks[i].label[0] != '\0') {
            sf2::render::draw_pixel_text(
                renderer, meta.landmarks[i].label,
                meta.landmarks[i].x - world.cam_x,
                meta.landmarks[i].y - world.cam_y,
                1
            );
        }
    }

    // Draw NPCs (32-bit HD Master Sprites from world_masters_hd.png, or chars_tex for trainees)
    for (uint8_t i = 0; i < world.npc_count; ++i) {
        const auto& n = world.npcs[i];
        const int sx = n.x - world.cam_x;
        const int sy = n.y - world.cam_y;
        int label_y = sy - 28;

        if (n.is_master && n.sprite_row < 12 && assets.masters_hd_tex) {
            const int breathe = (((ui_frame + i * 17u) / 28u) % 2u == 0u) ? 0 : -1;
            // Soft ground shadow
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer, 12, 14, 24, 130);
            SDL_Rect sh{sx - 9, sy + 2, 18, 5};
            SDL_RenderFillRect(renderer, &sh);

            SDL_Rect src{static_cast<int>(n.sprite_row) * 32, 0, 32, 32};
            SDL_Rect dst{sx - 16, sy - 27 + breathe, 32, 32};
            const SDL_RendererFlip flip = (n.facing == FacingDir::Left) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(renderer, assets.masters_hd_tex, &src, &dst, 0.0, nullptr, flip);
            label_y = sy - 35;
        } else {
            draw_jrpg_sheet_sprite(renderer, assets.chars_tex, n.sprite_row, n.facing, false, 0, sx, sy, 1);
        }

        const int nw = sf2::render::measure_pixel_text(n.name, 1);
        SDL_SetRenderDrawColor(renderer, n.is_master ? 255 : 178, n.is_master ? 218 : 226, n.is_master ? 68 : 255, 255);
        sf2::render::draw_pixel_text(renderer, n.name, sx - nw / 2, label_y, 1);

        if (current_scene == sf2::scene::SceneId::WORLD_EXPLORE &&
            world.nearby_npc_idx == static_cast<int8_t>(i)) {
            if (((ui_frame / 16u) % 2u) == 0u) {
                const char* prompt = "X: TALK";
                const int pw = sf2::render::measure_pixel_text(prompt, 1);
                draw_framed_box(renderer, sx - pw / 2 - 5, label_y - 15, pw + 10, 13, 16, 28, 64, 230);
                SDL_SetRenderDrawColor(renderer, 120, 246, 152, 255);
                sf2::render::draw_pixel_text(renderer, prompt, sx - pw / 2, label_y - 12, 1);
            }
        } else {
            const bool quest_tgt = is_story_target_npc(world, n);
            const bool can_teach = n.is_master && world_master_can_teach_now(world.data, n.master_id);
            if (quest_tgt || can_teach) {
                const int bob = ((ui_frame / 14u) % 2u == 0u) ? 0 : -2;
                const char* badge = quest_tgt ? "!" : "+";
                draw_framed_box(renderer, sx - 6, label_y - 14 + bob, 12, 12, quest_tgt ? 186 : 36, quest_tgt ? 42 : 128, quest_tgt ? 46 : 72, 240);
                SDL_SetRenderDrawColor(renderer, 255, 236, 92, 255);
                sf2::render::draw_pixel_text(renderer, badge, sx - 2, label_y - 11 + bob, 1);
            }
        }
    }

    // Draw Player Avatar (16x24 Dynamic JRPG Chibi Sprite!)
    draw_jrpg_sheet_sprite(
        renderer,
        assets.avatar_tex,
        0,
        static_cast<FacingDir>(world.data.player_facing % 4u),
        world.is_walking && (current_scene == sf2::scene::SceneId::WORLD_EXPLORE),
        world.walk_anim_ticks,
        world.data.player_x - world.cam_x,
        world.data.player_y - world.cam_y,
        1
    );

    // Top HUD Banner + Story Quest Bar
    draw_framed_box(renderer, 4, 4, 472, 28, 14, 22, 44, 224);
    SDL_SetRenderDrawColor(renderer, 255, 212, 56, 255);
    sf2::render::draw_pixel_text(renderer, meta.name, 10, 8, 1);

    char hud_r[48] = {};
    std::snprintf(
        hud_r, sizeof(hud_r), "%s LV.%u  M:%d/12",
        av.name,
        static_cast<unsigned>(av.level),
        world_count_masters_defeated(world.data)
    );
    const int hrw = sf2::render::measure_pixel_text(hud_r, 1);
    SDL_SetRenderDrawColor(renderer, 220, 238, 255, 255);
    sf2::render::draw_pixel_text(renderer, hud_r, 468 - hrw, 8, 1);

    SDL_SetRenderDrawColor(renderer, 128, 242, 168, 255);
    sf2::render::draw_pixel_text(renderer, world_get_quest_objective(world.data), 10, 20, 1);

    // Chapter Intro / Clear Celebration Banner
    if (world.banner_timer > 0 && current_scene == sf2::scene::SceneId::WORLD_EXPLORE) {
        draw_framed_box(renderer, 36, 98, 408, 52, 16, 26, 62, 244);
        const int tw = sf2::render::measure_pixel_text(world.banner_title, 1);
        const int sw = sf2::render::measure_pixel_text(world.banner_sub, 1);
        SDL_SetRenderDrawColor(renderer, 255, 218, 64, 255);
        sf2::render::draw_pixel_text(renderer, world.banner_title, 240 - tw / 2, 110, 1);
        SDL_SetRenderDrawColor(renderer, 228, 242, 255, 255);
        sf2::render::draw_pixel_text(renderer, world.banner_sub, 240 - sw / 2, 128, 1);
    }

    // Dialog Box Overlay vs Explore Bottom Bar
    if (current_scene == sf2::scene::SceneId::WORLD_DIALOG &&
        world.active_npc_idx >= 0 && world.active_npc_idx < world.npc_count) {
        const auto& npc = world.npcs[world.active_npc_idx];
        const auto& mdef = get_master_def(npc.master_id);
        const uint8_t aff = world.data.master_affinity[static_cast<uint8_t>(npc.master_id)];

        draw_framed_box(renderer, 8, 152, 464, 116, 16, 26, 56, 245);
        draw_framed_box(renderer, 14, 158, 58, 58, 10, 14, 28, 255);
        draw_fighter_portrait(renderer, menu_assets.select_portraits, npc.challenger_char, 17, 161, 52, 52);

        char header[64] = {};
        if (npc.is_master) {
            std::snprintf(header, sizeof(header), "%s [%s]  AFF:%u/10  DIFF:%u*", npc.name, npc.role_badge, static_cast<unsigned>(aff), static_cast<unsigned>(npc.cpu_difficulty));
        } else {
            std::snprintf(header, sizeof(header), "%s [%s]  DIFF:%u*", npc.name, npc.role_badge, static_cast<unsigned>(npc.cpu_difficulty));
        }
        SDL_SetRenderDrawColor(renderer, 255, 214, 58, 255);
        sf2::render::draw_pixel_text(renderer, header, 78, 160, 1);

        if (npc.is_master) {
            char teach_info[64] = {};
            bool found_locked = false;
            for (int k = 0; k < 3; ++k) {
                const auto mv = mdef.teach_moves[k];
                if (mv == sf2::core::MoveId::None) continue;
                if (!avatar_is_move_unlocked(av, mv)) {
                    std::snprintf(
                        teach_info, sizeof(teach_info), "NEXT MOVE: %s (AFF %u)",
                        get_move_display_name(mv), static_cast<unsigned>(mdef.unlock_affinity[k])
                    );
                    found_locked = true;
                    break;
                }
            }
            if (!found_locked) {
                std::snprintf(teach_info, sizeof(teach_info), "ALL MASTER MOVES LEARNED!");
            }
            SDL_SetRenderDrawColor(renderer, 128, 244, 168, 255);
            sf2::render::draw_pixel_text(renderer, teach_info, 78, 172, 1);
        }

        SDL_SetRenderDrawColor(renderer, 236, 244, 255, 255);
        draw_wrapped_text(renderer, world.dialog_text, 78, 186, 60, 12);

        static constexpr const char* kOpts[4] = {
            "TALK",
            "SPAR / FIGHT (1V1)",
            "LEARN MASTER MOVE",
            "LEAVE"
        };
        for (int i = 0; i < 4; ++i) {
            const int ox = (i < 2) ? 20 : 244;
            const int oy = 224 + (i % 2) * 18;
            const bool sel = (static_cast<int>(world.dialog_cursor) == i);
            if (sel) {
                SDL_SetRenderDrawColor(renderer, 54, 92, 172, 255);
                SDL_Rect hi{ox - 4, oy - 3, 206, 14};
                SDL_RenderFillRect(renderer, &hi);
                SDL_SetRenderDrawColor(renderer, 255, 224, 68, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 200, 214, 234, 255);
            }
            sf2::render::draw_pixel_text(renderer, kOpts[i], ox, oy, 1);
        }
    } else {
        draw_framed_box(renderer, 4, 252, 472, 16, 14, 22, 44, 220);
        if (world.toast_timer > 0) {
            SDL_SetRenderDrawColor(renderer, 118, 248, 148, 255);
            sf2::render::draw_pixel_text(renderer, world.toast_msg, 12, 256, 1);
        } else {
            SDL_SetRenderDrawColor(renderer, 206, 222, 244, 255);
            sf2::render::draw_pixel_text(renderer, "D-PAD:MOVE  X:TALK  SQ:AVATAR  TRI:TRAVEL  O:TITLE", 12, 256, 1);
        }
    }

    // Smooth black fade overlay during door/room transitions
    if (world.fade_alpha > 0) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, world.fade_alpha);
        SDL_Rect full{0, 0, sf2::core::kViewportWidth, sf2::core::kViewportHeight};
        SDL_RenderFillRect(renderer, &full);
    }

    SDL_RenderPresent(renderer);
}

}  // namespace sf2::world
