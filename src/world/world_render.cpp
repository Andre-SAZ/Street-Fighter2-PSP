#include "world/world_state.h"

#include "core/fighter_def.h"
#include "core/game_state.h"
#include "render/menu_renderer.h"

#include <cstdio>
#include <cstring>

namespace sf2::world {

namespace {

constexpr int kAtlasCols = 8;
constexpr int kAtlasRows = 2;
constexpr int kAtlasW = kAtlasCols * kTileSize;  // 128 (<= 512 sceGu limit)
constexpr int kAtlasH = kAtlasRows * kTileSize;  // 32

constexpr uint32_t pack_rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
    return static_cast<uint32_t>(r) |
           (static_cast<uint32_t>(g) << 8) |
           (static_cast<uint32_t>(b) << 16) |
           (static_cast<uint32_t>(a) << 24);
}

void put_tile_px(uint32_t* pixels, TileId tid, int x, int y, uint8_t r, uint8_t g, uint8_t b) {
    if (x < 0 || x >= kTileSize || y < 0 || y >= kTileSize) return;
    const int idx = static_cast<int>(tid);
    const int ax = (idx % kAtlasCols) * kTileSize + x;
    const int ay = (idx / kAtlasCols) * kTileSize + y;
    pixels[ay * kAtlasW + ax] = pack_rgba(r, g, b, 255);
}

void fill_tile_rect(
    uint32_t* pixels, TileId tid,
    int x0, int y0, int w, int h,
    uint8_t r, uint8_t g, uint8_t b
) {
    for (int dy = 0; dy < h; ++dy) {
        for (int dx = 0; dx < w; ++dx) {
            put_tile_px(pixels, tid, x0 + dx, y0 + dy, r, g, b);
        }
    }
}

void bake_overworld_tileset(uint32_t* px) {
    // 0. Sidewalk
    fill_tile_rect(px, TileId::Sidewalk, 0, 0, 16, 16, 146, 152, 162);
    fill_tile_rect(px, TileId::Sidewalk, 1, 1, 14, 1, 164, 170, 180);
    fill_tile_rect(px, TileId::Sidewalk, 1, 1, 1, 14, 164, 170, 180);
    fill_tile_rect(px, TileId::Sidewalk, 0, 15, 16, 1, 114, 120, 130);
    fill_tile_rect(px, TileId::Sidewalk, 15, 0, 1, 16, 114, 120, 130);

    // 1. Asphalt
    fill_tile_rect(px, TileId::Asphalt, 0, 0, 16, 16, 48, 52, 62);
    put_tile_px(px, TileId::Asphalt, 3, 4, 60, 64, 76);
    put_tile_px(px, TileId::Asphalt, 11, 9, 40, 44, 52);
    put_tile_px(px, TileId::Asphalt, 7, 13, 60, 64, 76);

    // 2. RoadLine
    fill_tile_rect(px, TileId::RoadLine, 0, 0, 16, 16, 48, 52, 62);
    fill_tile_rect(px, TileId::RoadLine, 2, 7, 10, 2, 240, 196, 48);

    // 3. Crosswalk
    fill_tile_rect(px, TileId::Crosswalk, 0, 0, 16, 16, 48, 52, 62);
    fill_tile_rect(px, TileId::Crosswalk, 2, 2, 12, 3, 226, 232, 240);
    fill_tile_rect(px, TileId::Crosswalk, 2, 8, 12, 3, 226, 232, 240);
    fill_tile_rect(px, TileId::Crosswalk, 2, 13, 12, 2, 226, 232, 240);

    // 4. DojoFloor
    fill_tile_rect(px, TileId::DojoFloor, 0, 0, 16, 16, 156, 106, 58);
    for (int y = 3; y < 16; y += 4) {
        fill_tile_rect(px, TileId::DojoFloor, 0, y, 16, 1, 120, 78, 38);
    }
    put_tile_px(px, TileId::DojoFloor, 8, 0, 120, 78, 38);
    put_tile_px(px, TileId::DojoFloor, 8, 1, 120, 78, 38);
    put_tile_px(px, TileId::DojoFloor, 8, 2, 120, 78, 38);

    // 5. Tatami
    fill_tile_rect(px, TileId::Tatami, 0, 0, 16, 16, 146, 168, 92);
    for (int y = 1; y < 15; y += 2) {
        fill_tile_rect(px, TileId::Tatami, 1, y, 14, 1, 158, 180, 102);
    }
    fill_tile_rect(px, TileId::Tatami, 0, 0, 16, 1, 56, 86, 52);
    fill_tile_rect(px, TileId::Tatami, 0, 15, 16, 1, 56, 86, 52);
    fill_tile_rect(px, TileId::Tatami, 0, 0, 1, 16, 74, 104, 62);

    // 6. RingMat
    fill_tile_rect(px, TileId::RingMat, 0, 0, 16, 16, 54, 96, 156);
    fill_tile_rect(px, TileId::RingMat, 1, 1, 14, 14, 64, 110, 174);
    fill_tile_rect(px, TileId::RingMat, 0, 15, 16, 1, 186, 48, 52);

    // 7. PlazaTile
    fill_tile_rect(px, TileId::PlazaTile, 0, 0, 16, 16, 176, 168, 152);
    fill_tile_rect(px, TileId::PlazaTile, 0, 0, 8, 8, 192, 184, 168);
    fill_tile_rect(px, TileId::PlazaTile, 8, 8, 8, 8, 192, 184, 168);
    fill_tile_rect(px, TileId::PlazaTile, 0, 15, 16, 1, 138, 130, 116);

    // 8. BrickWall
    fill_tile_rect(px, TileId::BrickWall, 0, 0, 16, 16, 142, 62, 48);
    for (int y = 0; y < 16; y += 4) {
        fill_tile_rect(px, TileId::BrickWall, 0, y, 16, 1, 188, 174, 160);
        const int off = ((y / 4) % 2 == 0) ? 0 : 4;
        fill_tile_rect(px, TileId::BrickWall, off, y, 1, 4, 188, 174, 160);
        fill_tile_rect(px, TileId::BrickWall, off + 8, y, 1, 4, 188, 174, 160);
    }

    // 9. RoofTop
    fill_tile_rect(px, TileId::RoofTop, 0, 0, 16, 16, 46, 56, 78);
    for (int y = 3; y < 16; y += 4) {
        fill_tile_rect(px, TileId::RoofTop, 0, y, 16, 1, 34, 42, 60);
    }
    fill_tile_rect(px, TileId::RoofTop, 0, 0, 16, 2, 72, 86, 112);

    // 10. DojoWall
    fill_tile_rect(px, TileId::DojoWall, 0, 0, 16, 16, 92, 58, 34);
    fill_tile_rect(px, TileId::DojoWall, 2, 2, 12, 11, 232, 226, 210);
    fill_tile_rect(px, TileId::DojoWall, 7, 2, 2, 11, 110, 72, 42);
    fill_tile_rect(px, TileId::DojoWall, 2, 7, 12, 1, 110, 72, 42);

    // 11. NeonSign
    fill_tile_rect(px, TileId::NeonSign, 0, 0, 16, 16, 72, 46, 68);
    fill_tile_rect(px, TileId::NeonSign, 1, 3, 14, 10, 26, 32, 56);
    fill_tile_rect(px, TileId::NeonSign, 2, 4, 12, 2, 248, 202, 52);
    fill_tile_rect(px, TileId::NeonSign, 3, 8, 10, 3, 64, 224, 248);

    // 12. Tree
    fill_tile_rect(px, TileId::Tree, 0, 0, 16, 16, 146, 152, 162);
    fill_tile_rect(px, TileId::Tree, 4, 11, 8, 4, 106, 72, 44);
    fill_tile_rect(px, TileId::Tree, 2, 3, 12, 9, 38, 124, 54);
    fill_tile_rect(px, TileId::Tree, 3, 1, 10, 8, 56, 164, 72);
    fill_tile_rect(px, TileId::Tree, 5, 2, 5, 4, 88, 198, 96);

    // 13. StreetProp
    fill_tile_rect(px, TileId::StreetProp, 0, 0, 16, 16, 146, 152, 162);
    fill_tile_rect(px, TileId::StreetProp, 5, 12, 6, 3, 64, 70, 82);
    fill_tile_rect(px, TileId::StreetProp, 7, 4, 2, 9, 86, 94, 108);
    fill_tile_rect(px, TileId::StreetProp, 5, 2, 6, 3, 250, 218, 92);

    // 14. Fence
    fill_tile_rect(px, TileId::Fence, 0, 0, 16, 16, 120, 126, 136);
    fill_tile_rect(px, TileId::Fence, 0, 4, 16, 2, 72, 80, 96);
    fill_tile_rect(px, TileId::Fence, 0, 10, 16, 2, 72, 80, 96);
    for (int x = 2; x < 16; x += 5) {
        fill_tile_rect(px, TileId::Fence, x, 2, 2, 13, 182, 192, 208);
    }

    // 15. Crate
    fill_tile_rect(px, TileId::Crate, 0, 0, 16, 16, 112, 74, 38);
    fill_tile_rect(px, TileId::Crate, 2, 2, 12, 12, 164, 114, 62);
    for (int i = 2; i < 14; ++i) {
        put_tile_px(px, TileId::Crate, i, i, 124, 82, 42);
    }
}

int fighter_to_select_grid_idx(sf2::core::CharacterId id) {
    for (int i = 0; i < 12; ++i) {
        if (sf2::core::kSelectGridOrder[i] == id) {
            return i;
        }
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

void draw_overworld_character(
    SDL_Renderer* r,
    int sx,
    int sy,
    FacingDir facing,
    bool walking,
    uint16_t anim_ticks,
    uint8_t cloth_r, uint8_t cloth_g, uint8_t cloth_b,
    uint8_t trim_r, uint8_t trim_g, uint8_t trim_b,
    uint8_t skin_r = 238, uint8_t skin_g = 190, uint8_t skin_b = 148,
    uint8_t hair_r = 48, uint8_t hair_g = 34, uint8_t hair_b = 28
) {
    const int step = walking ? (((anim_ticks / 7u) % 2u == 0u) ? -1 : 1) : 0;

    // Ground shadow
    SDL_SetRenderDrawColor(r, 20, 24, 32, 160);
    SDL_Rect shadow{sx - 7, sy + 4, 14, 5};
    SDL_RenderFillRect(r, &shadow);

    // Boots / feet
    SDL_SetRenderDrawColor(r, 52, 42, 36, 255);
    SDL_Rect foot_l{sx - 5, sy + 3 + step, 4, 4};
    SDL_Rect foot_r{sx + 1, sy + 3 - step, 4, 4};
    SDL_RenderFillRect(r, &foot_l);
    SDL_RenderFillRect(r, &foot_r);

    // Outfit torso
    SDL_SetRenderDrawColor(r, cloth_r, cloth_g, cloth_b, 255);
    SDL_Rect torso{sx - 6, sy - 6, 12, 10};
    SDL_RenderFillRect(r, &torso);

    // Belt accent
    SDL_SetRenderDrawColor(r, trim_r, trim_g, trim_b, 255);
    SDL_Rect belt{sx - 6, sy, 12, 2};
    SDL_RenderFillRect(r, &belt);

    // Arms (skin tone)
    SDL_SetRenderDrawColor(r, skin_r, skin_g, skin_b, 255);
    SDL_Rect arm_l{sx - 8, sy - 5 - step, 2, 6};
    SDL_Rect arm_r{sx + 6, sy - 5 + step, 2, 6};
    SDL_RenderFillRect(r, &arm_l);
    SDL_RenderFillRect(r, &arm_r);

    // Head (skin tone)
    SDL_Rect head{sx - 5, sy - 15, 10, 9};
    SDL_RenderFillRect(r, &head);

    // Hair
    SDL_SetRenderDrawColor(r, hair_r, hair_g, hair_b, 255);
    SDL_Rect hair{sx - 5, sy - 16, 10, 3};
    SDL_RenderFillRect(r, &hair);

    // Headband
    SDL_SetRenderDrawColor(r, trim_r, trim_g, trim_b, 255);
    SDL_Rect band{sx - 5, sy - 13, 10, 2};
    SDL_RenderFillRect(r, &band);

    // Directional eyes
    if (facing != FacingDir::Up) {
        SDL_SetRenderDrawColor(r, 24, 24, 32, 255);
        int ex_l = sx - 3;
        int ex_r = sx + 2;
        if (facing == FacingDir::Left)  { ex_l = sx - 4; ex_r = sx - 1; }
        if (facing == FacingDir::Right) { ex_l = sx + 0; ex_r = sx + 3; }
        SDL_Rect eye_l{ex_l, sy - 10, 2, 2};
        SDL_Rect eye_r{ex_r, sy - 10, 2, 2};
        SDL_RenderFillRect(r, &eye_l);
        SDL_RenderFillRect(r, &eye_r);
    } else {
        SDL_SetRenderDrawColor(r, hair_r, hair_g, hair_b, 255);
        SDL_Rect back_hair{sx - 5, sy - 12, 10, 5};
        SDL_RenderFillRect(r, &back_hair);
    }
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

// Draws up to 2 lines of text cleanly wrapped at max_chars per line.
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
        if ((av.unlocked_moves_mask & (1u << i)) != 0u) {
            ++count;
        }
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

bool world_load_assets(WorldAssets& assets, SDL_Renderer* renderer) {
    world_unload_assets(assets);
    if (!renderer) return false;

    uint32_t pixels[kAtlasW * kAtlasH] = {};
    bake_overworld_tileset(pixels);

    SDL_Texture* tex = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_ABGR8888,
        SDL_TEXTUREACCESS_STATIC,
        kAtlasW,
        kAtlasH
    );
    if (!tex) {
        return false;
    }
    SDL_UpdateTexture(tex, nullptr, pixels, kAtlasW * static_cast<int>(sizeof(uint32_t)));
    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);

    assets.tileset_tex = tex;
    assets.loaded = true;
    return true;
}

void world_unload_assets(WorldAssets& assets) {
    if (assets.tileset_tex) {
        SDL_DestroyTexture(assets.tileset_tex);
        assets.tileset_tex = nullptr;
    }
    assets.loaded = false;
}

void world_render(
    SDL_Renderer* renderer,
    const WorldAssets& assets,
    const sf2::render::MenuAssets& menu_assets,
    const WorldState& world,
    sf2::scene::SceneId current_scene,
    uint32_t ui_frame
) {
    const auto& av = world.data.avatar;
    const auto& pal = avatar_get_palette(av.palette_id);
    const auto& skin = avatar_get_skin_tone(av.skin_tone);
    const auto& hair = avatar_get_hair_color(av.hair_color);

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

        // Right-side Live Avatar & Style Preview Card
        draw_framed_box(renderer, 322, 42, 142, 194, 14, 20, 38, 255);
        SDL_SetRenderDrawColor(renderer, 255, 212, 64, 255);
        const int nmw = sf2::render::measure_pixel_text(av.name, 1);
        sf2::render::draw_pixel_text(renderer, av.name, 393 - nmw / 2, 50, 1);

        // Live animated overworld sprite
        draw_overworld_character(
            renderer, 358, 92, FacingDir::Down, true, static_cast<uint16_t>(ui_frame),
            pal.cloth_r, pal.cloth_g, pal.cloth_b,
            pal.trim_r, pal.trim_g, pal.trim_b,
            skin.r, skin.g, skin.b,
            hair.r, hair.g, hair.b
        );
        // Real Capcom portrait of selected base style
        draw_framed_box(renderer, 398, 66, 56, 56, 10, 14, 26, 255);
        draw_fighter_portrait(renderer, menu_assets.select_portraits, av.base_style, 402, 70, 48, 48);

        // Color swatches (Outfit, Trim, Skin, Hair)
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
    // 1. WORLD_TRAVEL: World Map Fast Travel between the 4 Districts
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

        // Top Title Bar
        draw_framed_box(renderer, 8, 4, 464, 18, 14, 22, 46, 235);
        SDL_SetRenderDrawColor(renderer, 255, 214, 56, 255);
        sf2::render::draw_pixel_text(renderer, "WORLD TOUR - FAST TRAVEL MAP", 18, 9, 1);
        const char* ch_title = world_get_chapter_title(world.data.story_chapter);
        const int chw = sf2::render::measure_pixel_text(ch_title, 1);
        SDL_SetRenderDrawColor(renderer, 140, 238, 255, 255);
        sf2::render::draw_pixel_text(renderer, ch_title, 462 - chw, 9, 1);

        // Draw District Pins on the World Map
        for (uint16_t i = 0; i < kNumDistricts; ++i) {
            const auto& d = district_get_info(i);
            const bool unlocked = world_is_district_unlocked(world.data, i);
            const bool sel = (world.travel_cursor == i);
            const bool here = (world.data.map_id == i);

            if (sel && ((ui_frame / 10u) % 2u) == 0u) {
                SDL_SetRenderDrawColor(renderer, 255, 224, 68, 255);
                SDL_Rect ring{d.map_pin_x - 8, d.map_pin_y - 8, 16, 16};
                SDL_RenderDrawRect(renderer, &ring);
            }
            if (!unlocked) {
                SDL_SetRenderDrawColor(renderer, 120, 126, 138, 255);
            } else if (here) {
                SDL_SetRenderDrawColor(renderer, 96, 244, 142, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 248, 86, 68, 255);
            }
            SDL_Rect pin{d.map_pin_x - 4, d.map_pin_y - 4, 8, 8};
            SDL_RenderFillRect(renderer, &pin);

            char num[4] = {};
            std::snprintf(num, sizeof(num), "%u", static_cast<unsigned>(i + 1));
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            sf2::render::draw_pixel_text(renderer, num, d.map_pin_x + 7, d.map_pin_y - 4, 1);
        }

        // Bottom District List Panel
        draw_framed_box(renderer, 8, 172, 464, 96, 14, 24, 52, 245);
        for (uint16_t i = 0; i < kNumDistricts; ++i) {
            const auto& d = district_get_info(i);
            const bool unlocked = world_is_district_unlocked(world.data, i);
            const bool sel = (world.travel_cursor == i);
            const bool here = (world.data.map_id == i);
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
            if (!unlocked) {
                SDL_SetRenderDrawColor(renderer, 150, 156, 172, 255);
            } else if (sel) {
                SDL_SetRenderDrawColor(renderer, 255, 224, 68, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 224, 236, 252, 255);
            }
            sf2::render::draw_pixel_text(renderer, row_buf, 20, ry, 1);

            const int mw = sf2::render::measure_pixel_text(d.masters_summary, 1);
            SDL_SetRenderDrawColor(renderer, unlocked ? 142 : 120, unlocked ? 228 : 126, unlocked ? 168 : 138, 255);
            sf2::render::draw_pixel_text(renderer, d.masters_summary, 460 - mw, ry, 1);
        }

        // Footer Quest / Toast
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
    // 2. WORLD_CUSTOMIZE: Full Avatar & Moveset Customization Screen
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

        // Right-side Live Avatar Preview Card
        draw_framed_box(renderer, 322, 38, 142, 118, 14, 20, 38, 255);
        SDL_SetRenderDrawColor(renderer, 255, 212, 64, 255);
        const int nw = sf2::render::measure_pixel_text(av.name, 1);
        sf2::render::draw_pixel_text(renderer, av.name, 393 - nw / 2, 44, 1);

        draw_overworld_character(
            renderer, 360, 86, FacingDir::Down, true, static_cast<uint16_t>(ui_frame),
            pal.cloth_r, pal.cloth_g, pal.cloth_b,
            pal.trim_r, pal.trim_g, pal.trim_b,
            skin.r, skin.g, skin.b,
            hair.r, hair.g, hair.b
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

        // 17-Master Status Card with Real Portrait!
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
    // 3. WORLD_EXPLORE & WORLD_DIALOG: Scrolling 16x16 District Tilemap
    // =========================================================================
    SDL_SetRenderDrawColor(renderer, 24, 28, 38, 255);
    SDL_RenderClear(renderer);

    const int16_t start_col = static_cast<int16_t>(world.cam_x / kTileSize);
    const int16_t start_row = static_cast<int16_t>(world.cam_y / kTileSize);
    const int16_t end_col = static_cast<int16_t>((world.cam_x + sf2::core::kViewportWidth) / kTileSize + 1);
    const int16_t end_row = static_cast<int16_t>((world.cam_y + sf2::core::kViewportHeight) / kTileSize + 1);

    for (int16_t r = start_row; r <= end_row && r < kMapRows; ++r) {
        if (r < 0) continue;
        for (int16_t c = start_col; c <= end_col && c < kMapCols; ++c) {
            if (c < 0) continue;
            const TileId tid = tilemap_get(world.data.map_id, c, r);
            const int tidx = static_cast<int>(tid);
            SDL_Rect dst{
                c * kTileSize - world.cam_x,
                r * kTileSize - world.cam_y,
                kTileSize,
                kTileSize
            };
            if (assets.tileset_tex) {
                SDL_Rect src{
                    (tidx % kAtlasCols) * kTileSize,
                    (tidx / kAtlasCols) * kTileSize,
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

    // District Landmarks
    const auto& dinfo = district_get_info(world.data.map_id);
    SDL_SetRenderDrawColor(renderer, 248, 214, 92, 255);
    for (int i = 0; i < 3; ++i) {
        if (dinfo.landmarks[i].label && dinfo.landmarks[i].label[0] != '\0') {
            sf2::render::draw_pixel_text(
                renderer, dinfo.landmarks[i].label,
                dinfo.landmarks[i].x - world.cam_x,
                dinfo.landmarks[i].y - world.cam_y,
                1
            );
        }
    }

    // Draw NPCs / Masters + Quest / Teachable Indicators
    for (uint8_t i = 0; i < world.npc_count; ++i) {
        const auto& n = world.npcs[i];
        const int sx = n.x - world.cam_x;
        const int sy = n.y - world.cam_y;
        draw_overworld_character(
            renderer, sx, sy, n.facing, false, 0,
            n.primary_r, n.primary_g, n.primary_b,
            n.accent_r, n.accent_g, n.accent_b
        );

        const int nw = sf2::render::measure_pixel_text(n.name, 1);
        SDL_SetRenderDrawColor(renderer, n.is_master ? 255 : 178, n.is_master ? 218 : 226, n.is_master ? 68 : 255, 255);
        sf2::render::draw_pixel_text(renderer, n.name, sx - nw / 2, sy - 26, 1);

        // Floating Quest / New Move indicator
        if (current_scene == sf2::scene::SceneId::WORLD_EXPLORE &&
            world.nearby_npc_idx == static_cast<int8_t>(i)) {
            if (((ui_frame / 16u) % 2u) == 0u) {
                const char* prompt = "X: TALK";
                const int pw = sf2::render::measure_pixel_text(prompt, 1);
                draw_framed_box(renderer, sx - pw / 2 - 5, sy - 41, pw + 10, 13, 16, 28, 64, 230);
                SDL_SetRenderDrawColor(renderer, 120, 246, 152, 255);
                sf2::render::draw_pixel_text(renderer, prompt, sx - pw / 2, sy - 38, 1);
            }
        } else {
            const bool quest_tgt = is_story_target_npc(world, n);
            const bool can_teach = n.is_master && world_master_can_teach_now(world.data, n.master_id);
            if (quest_tgt || can_teach) {
                const int bob = ((ui_frame / 14u) % 2u == 0u) ? 0 : -2;
                const char* badge = quest_tgt ? "!" : "+";
                draw_framed_box(renderer, sx - 6, sy - 40 + bob, 12, 12, quest_tgt ? 186 : 36, quest_tgt ? 42 : 128, quest_tgt ? 46 : 72, 240);
                SDL_SetRenderDrawColor(renderer, 255, 236, 92, 255);
                sf2::render::draw_pixel_text(renderer, badge, sx - 2, sy - 37 + bob, 1);
            }
        }
    }

    // Draw Player Avatar
    draw_overworld_character(
        renderer,
        world.data.player_x - world.cam_x,
        world.data.player_y - world.cam_y,
        static_cast<FacingDir>(world.data.player_facing % 4u),
        world.is_walking && (current_scene == sf2::scene::SceneId::WORLD_EXPLORE),
        world.walk_anim_ticks,
        pal.cloth_r, pal.cloth_g, pal.cloth_b,
        pal.trim_r, pal.trim_g, pal.trim_b,
        skin.r, skin.g, skin.b,
        hair.r, hair.g, hair.b
    );

    // Top HUD Banner + Story Quest Bar
    draw_framed_box(renderer, 4, 4, 472, 28, 14, 22, 44, 224);
    SDL_SetRenderDrawColor(renderer, 255, 212, 56, 255);
    sf2::render::draw_pixel_text(renderer, dinfo.name, 10, 8, 1);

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

    // Dialog Box Overlay (WORLD_DIALOG) vs Explore Bottom Bar (WORLD_EXPLORE)
    if (current_scene == sf2::scene::SceneId::WORLD_DIALOG &&
        world.active_npc_idx >= 0 && world.active_npc_idx < world.npc_count) {
        const auto& npc = world.npcs[world.active_npc_idx];
        const auto& mdef = get_master_def(npc.master_id);
        const uint8_t aff = world.data.master_affinity[static_cast<uint8_t>(npc.master_id)];

        draw_framed_box(renderer, 8, 152, 464, 116, 16, 26, 56, 245);

        // Real Capcom Portrait on Left Side of Dialog!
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

        // Show next teachable move & required affinity right inside dialog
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

    SDL_RenderPresent(renderer);
}

}  // namespace sf2::world
