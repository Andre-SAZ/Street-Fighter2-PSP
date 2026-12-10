#include "render/menu_renderer.h"

#include "core/game_state.h"

#include <cstdio>
#include <cstdint>

namespace sf2::render {

namespace {

SDL_Texture* g_arcade_font = nullptr;

uint16_t get_glyph(char ch) {
    if (ch >= 'a' && ch <= 'z') {
        ch = static_cast<char>(ch - 'a' + 'A');
    }
    switch (ch) {
        case '0': return 0b111'101'101'101'111;
        case '1': return 0b010'110'010'010'111;
        case '2': return 0b111'001'111'100'111;
        case '3': return 0b111'001'111'001'111;
        case '4': return 0b101'101'111'001'001;
        case '5': return 0b111'100'111'001'111;
        case '6': return 0b111'100'111'101'111;
        case '7': return 0b111'001'001'001'001;
        case '8': return 0b111'101'111'101'111;
        case '9': return 0b111'101'111'001'111;
        case 'A': return 0b010'101'111'101'101;
        case 'B': return 0b110'101'110'101'110;
        case 'C': return 0b011'100'100'100'011;
        case 'D': return 0b110'101'101'101'110;
        case 'E': return 0b111'100'110'100'111;
        case 'F': return 0b111'100'110'100'100;
        case 'G': return 0b011'100'101'101'011;
        case 'H': return 0b101'101'111'101'101;
        case 'I': return 0b111'010'010'010'111;
        case 'J': return 0b001'001'001'101'010;
        case 'K': return 0b101'101'110'101'101;
        case 'L': return 0b100'100'100'100'111;
        case 'M': return 0b101'111'101'101'101;
        case 'N': return 0b110'101'101'101'101;
        case 'O': return 0b010'101'101'101'010;
        case 'P': return 0b110'101'110'100'100;
        case 'Q': return 0b010'101'101'011'001;
        case 'R': return 0b110'101'110'101'101;
        case 'S': return 0b011'100'010'001'110;
        case 'T': return 0b111'010'010'010'010;
        case 'U': return 0b101'101'101'101'111;
        case 'V': return 0b101'101'101'101'010;
        case 'W': return 0b101'101'101'111'101;
        case 'X': return 0b101'101'010'101'101;
        case 'Y': return 0b101'101'010'010'010;
        case 'Z': return 0b111'001'010'100'111;
        case '-': return 0b000'000'111'000'000;
        case ':': return 0b000'010'000'010'000;
        case '.': return 0b000'000'000'000'010;
        case '!': return 0b010'010'010'000'010;
        case '?': return 0b110'001'010'000'010;
        case '/': return 0b001'001'010'100'100;
        case '>': return 0b100'010'001'010'100;
        case '*': return 0b010'111'010'101'000;
        default:  return 0;
    }
}

void draw_centered_text(SDL_Renderer* r, const char* text, int y, int scale) {
    const int w = measure_pixel_text(text, scale);
    draw_pixel_text(r, text, (sf2::core::kViewportWidth - w) / 2, y, scale);
}

void draw_star(SDL_Renderer* r, int x, int y, bool filled) {
    if (g_arcade_font) {
        // Real SNES Capcom Turbo Star glyph ('%' = tile 0x0A25 in SNES VRAM!)
        SDL_Rect src{5 * 8, 0, 8, 8};
        SDL_Rect dst{x, y - 1, 10, 10};
        if (filled) {
            SDL_SetTextureColorMod(g_arcade_font, 255, 210, 48);
            SDL_SetTextureAlphaMod(g_arcade_font, 255);
        } else {
            SDL_SetTextureColorMod(g_arcade_font, 70, 76, 98);
            SDL_SetTextureAlphaMod(g_arcade_font, 170);
        }
        SDL_RenderCopy(r, g_arcade_font, &src, &dst);
        SDL_SetTextureColorMod(g_arcade_font, 255, 255, 255);
        SDL_SetTextureAlphaMod(g_arcade_font, 255);
        return;
    }
    if (filled) {
        SDL_SetRenderDrawColor(r, 255, 222, 42, 255);
    } else {
        SDL_SetRenderDrawColor(r, 65, 70, 92, 255);
    }
    SDL_Rect h{x, y + 3, 9, 3};
    SDL_Rect v{x + 3, y, 3, 9};
    SDL_Rect c{x + 2, y + 2, 5, 5};
    SDL_RenderFillRect(r, &h);
    SDL_RenderFillRect(r, &v);
    SDL_RenderFillRect(r, &c);
}

void draw_mini_flag(SDL_Renderer* r, sf2::core::CharacterId id, int x, int y, int w, int h) {
    SDL_Rect bg{x, y, w, h};
    switch (id) {
        case sf2::core::CharacterId::Ryu:
        case sf2::core::CharacterId::Honda: {  // Japan
            SDL_SetRenderDrawColor(r, 245, 245, 248, 255);
            SDL_RenderFillRect(r, &bg);
            SDL_SetRenderDrawColor(r, 215, 28, 38, 255);
            SDL_Rect sun{x + w / 2 - 2, y + h / 2 - 2, 5, 5};
            SDL_RenderFillRect(r, &sun);
            break;
        }
        case sf2::core::CharacterId::Blanka: {  // Brazil
            SDL_SetRenderDrawColor(r, 28, 155, 62, 255);
            SDL_RenderFillRect(r, &bg);
            SDL_SetRenderDrawColor(r, 242, 212, 36, 255);
            SDL_Rect dia{x + 3, y + 2, w - 6, h - 4};
            SDL_RenderFillRect(r, &dia);
            SDL_SetRenderDrawColor(r, 28, 62, 168, 255);
            SDL_Rect orb{x + w / 2 - 2, y + h / 2 - 1, 4, 3};
            SDL_RenderFillRect(r, &orb);
            break;
        }
        case sf2::core::CharacterId::Guile:
        case sf2::core::CharacterId::Ken:
        case sf2::core::CharacterId::Balrog: {  // U.S.A.
            SDL_SetRenderDrawColor(r, 210, 38, 42, 255);
            SDL_RenderFillRect(r, &bg);
            SDL_SetRenderDrawColor(r, 242, 242, 246, 255);
            for (int sy = y + 2; sy < y + h; sy += 3) {
                SDL_Rect st{x, sy, w, 1};
                SDL_RenderFillRect(r, &st);
            }
            SDL_SetRenderDrawColor(r, 32, 62, 165, 255);
            SDL_Rect canton{x, y, w / 2, h / 2 + 1};
            SDL_RenderFillRect(r, &canton);
            break;
        }
        case sf2::core::CharacterId::ChunLi: {  // China
            SDL_SetRenderDrawColor(r, 212, 32, 36, 255);
            SDL_RenderFillRect(r, &bg);
            SDL_SetRenderDrawColor(r, 248, 216, 46, 255);
            SDL_Rect st{x + 2, y + 2, 4, 4};
            SDL_RenderFillRect(r, &st);
            break;
        }
        case sf2::core::CharacterId::Zangief: {  // U.S.S.R.
            SDL_SetRenderDrawColor(r, 198, 24, 28, 255);
            SDL_RenderFillRect(r, &bg);
            SDL_SetRenderDrawColor(r, 245, 210, 42, 255);
            SDL_Rect hs{x + 2, y + 2, 5, 4};
            SDL_RenderFillRect(r, &hs);
            break;
        }
        case sf2::core::CharacterId::Dhalsim: {  // India
            SDL_Rect top{x, y, w, h / 3};
            SDL_Rect mid{x, y + h / 3, w, h / 3};
            SDL_Rect bot{x, y + (2 * h) / 3, w, h - (2 * h) / 3};
            SDL_SetRenderDrawColor(r, 242, 138, 36, 255);
            SDL_RenderFillRect(r, &top);
            SDL_SetRenderDrawColor(r, 245, 245, 248, 255);
            SDL_RenderFillRect(r, &mid);
            SDL_SetRenderDrawColor(r, 26, 148, 56, 255);
            SDL_RenderFillRect(r, &bot);
            break;
        }
        case sf2::core::CharacterId::Vega: {  // Spain
            SDL_SetRenderDrawColor(r, 205, 32, 36, 255);
            SDL_RenderFillRect(r, &bg);
            SDL_SetRenderDrawColor(r, 245, 206, 38, 255);
            SDL_Rect mid{x, y + h / 4, w, h / 2};
            SDL_RenderFillRect(r, &mid);
            break;
        }
        default: {  // Thailand (Sagat / M. Bison)
            SDL_SetRenderDrawColor(r, 205, 32, 42, 255);
            SDL_RenderFillRect(r, &bg);
            SDL_SetRenderDrawColor(r, 245, 245, 248, 255);
            SDL_Rect wstripe{x, y + 2, w, h - 4};
            SDL_RenderFillRect(r, &wstripe);
            SDL_SetRenderDrawColor(r, 32, 52, 148, 255);
            SDL_Rect bstripe{x, y + 4, w, h - 8};
            SDL_RenderFillRect(r, &bstripe);
            break;
        }
    }
    SDL_SetRenderDrawColor(r, 22, 24, 36, 255);
    SDL_RenderDrawRect(r, &bg);
}

void draw_world_map(SDL_Renderer* r, SDL_Texture* map_tex) {
    // Preserve exact SNES World Map aspect ratio (188x85 -> 252x114 centered on 480x272)
    // Real SNES world_map.png already includes all authentic Capcom flags & country names!
    SDL_Rect dst{114, 24, 252, 114};
    if (map_tex) {
        SDL_RenderCopy(r, map_tex, nullptr, &dst);
    } else {
        SDL_SetRenderDrawColor(r, 0, 0, 128, 255);
        SDL_RenderFillRect(r, &dst);
    }
}

void draw_portrait_cell(SDL_Renderer* r, SDL_Texture* atlas, int grid_idx, int x, int y, int w, int h, bool flip_left) {
    if (!atlas || grid_idx < 0 || grid_idx >= 12) return;
    SDL_Rect src{(grid_idx % 6) * 64, (grid_idx / 6) * 64, 64, 64};
    SDL_Rect dst{x, y, w, h};
    SDL_RenderCopyEx(r, atlas, &src, &dst, 0.0, nullptr, flip_left ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

void draw_fighter_preview(SDL_Renderer* r, SDL_Texture* sheet, int x, int y, int w, int h, bool flip_left) {
    if (!sheet) return;
    // Frame 0 (Idle_0) lives at (0, 0, 128, 128); crop tightly around fighter body (12, 26, 92, 98)
    SDL_Rect src{12, 26, 92, 98};
    SDL_Rect dst{x, y, w, h};
    SDL_SetTextureColorMod(sheet, 255, 255, 255);
    SDL_RenderCopyEx(r, sheet, &src, &dst, 0.0, nullptr, flip_left ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

}  // namespace

void set_arcade_font_texture(SDL_Texture* font_tex) {
    g_arcade_font = font_tex;
}

int measure_pixel_text(const char* text, int scale) {
    if (!text) return 0;
    int len = 0;
    while (text[len] != '\0') ++len;
    if (len == 0) return 0;
    if (g_arcade_font) {
        const int adv = (scale <= 1) ? 6 : (4 * scale);
        return len * adv;
    }
    return len * (4 * scale) - scale;
}

void draw_tall_arcade_text(SDL_Renderer* r, const char* text, int x, int y, int scale) {
    if (!text) return;
    if (!g_arcade_font) {
        draw_pixel_text(r, text, x, y, scale);
        return;
    }
    uint8_t cr = 255, cg = 255, cb = 255, ca = 255;
    SDL_GetRenderDrawColor(r, &cr, &cg, &cb, &ca);
    SDL_SetTextureColorMod(g_arcade_font, cr, cg, cb);
    SDL_SetTextureAlphaMod(g_arcade_font, ca);

    const int gw = (scale <= 1) ? 8 : (4 * scale);
    const int gh = (scale <= 1) ? 16 : (8 * scale);
    int cursor_x = x;
    for (int i = 0; text[i] != '\0'; ++i) {
        char ch = text[i];
        if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
        if (ch == '*') ch = '%';
        if (ch > 0x20 && ch < 0x60) {
            const int idx = static_cast<int>(ch) - 0x20;
            // Check if tall 8x16 glyph exists (0..9, A..Z, ! " , - . : ?); else use 8x8 stretched cleanly
            const bool has_tall =
                (ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z') ||
                ch == '!' || ch == '"' || ch == ',' || ch == '-' || ch == '.' || ch == ':' || ch == '?';
            SDL_Rect src = has_tall
                ? SDL_Rect{(idx % 16) * 8, 32 + (idx / 16) * 16, 8, 16}
                : SDL_Rect{(idx % 16) * 8, (idx / 16) * 8, 8, 8};
            SDL_Rect dst{cursor_x, y, gw, has_tall ? gh : (gh / 2)};
            SDL_RenderCopy(r, g_arcade_font, &src, &dst);
        }
        cursor_x += gw;
    }
    SDL_SetTextureColorMod(g_arcade_font, 255, 255, 255);
    SDL_SetTextureAlphaMod(g_arcade_font, 255);
}

void draw_pixel_text(SDL_Renderer* r, const char* text, int x, int y, int scale) {
    if (!text) return;
    if (g_arcade_font) {
        if (scale >= 3) {
            draw_tall_arcade_text(r, text, x, y, scale);
            return;
        }
        uint8_t cr = 255, cg = 255, cb = 255, ca = 255;
        SDL_GetRenderDrawColor(r, &cr, &cg, &cb, &ca);
        SDL_SetTextureColorMod(g_arcade_font, cr, cg, cb);
        SDL_SetTextureAlphaMod(g_arcade_font, ca);

        const int gw = (scale <= 1) ? 6 : 8;
        const int gh = (scale <= 1) ? 7 : 8;
        int cursor_x = x;
        for (int i = 0; text[i] != '\0'; ++i) {
            char ch = text[i];
            if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
            if (ch == '*') ch = '%';
            if (ch > 0x20 && ch < 0x60) {
                const int idx = static_cast<int>(ch) - 0x20;
                SDL_Rect src{(idx % 16) * 8, (idx / 16) * 8, 8, 8};
                SDL_Rect dst{cursor_x, y, gw, gh};
                SDL_RenderCopy(r, g_arcade_font, &src, &dst);
            }
            cursor_x += gw;
        }
        SDL_SetTextureColorMod(g_arcade_font, 255, 255, 255);
        SDL_SetTextureAlphaMod(g_arcade_font, 255);
        return;
    }

    int cursor_x = x;
    for (int i = 0; text[i] != '\0'; ++i) {
        const uint16_t bits = get_glyph(text[i]);
        if (bits != 0) {
            for (int row = 0; row < 5; ++row) {
                for (int col = 0; col < 3; ++col) {
                    const int bit_idx = (4 - row) * 3 + (2 - col);
                    if ((bits & (1u << bit_idx)) != 0) {
                        SDL_Rect px{cursor_x + col * scale, y + row * scale, scale, scale};
                        SDL_RenderFillRect(r, &px);
                    }
                }
            }
        }
        cursor_x += 4 * scale;
    }
}

void render_intro_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t intro_frame
) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);

    // -------------------------------------------------------------------------
    // PHASE 1 (frames 0..109): Classic SNES CAPCOM Splash with golden shine!
    // -------------------------------------------------------------------------
    if (intro_frame < 110u) {
        uint8_t alpha = 255;
        if (intro_frame < 20u) {
            alpha = static_cast<uint8_t>((intro_frame * 255u) / 20u);
        } else if (intro_frame > 88u) {
            alpha = static_cast<uint8_t>(((110u - intro_frame) * 255u) / 22u);
        }

        if (menu.capcom_logo) {
            SDL_SetTextureAlphaMod(menu.capcom_logo, alpha);
            SDL_Rect dst{100, 104, 280, 56};
            SDL_RenderCopy(r, menu.capcom_logo, nullptr, &dst);
            SDL_SetTextureAlphaMod(menu.capcom_logo, 255);
        } else {
            SDL_SetRenderDrawColor(r, 252, 212, 32, alpha);
            draw_centered_text(r, "CAPCOM", 118, 4);
        }

        // Diagonal golden shine sweep across CAPCOM (frames 32..68)
        if (intro_frame >= 32u && intro_frame <= 68u) {
            const int sweep_x = 92 + static_cast<int>(intro_frame - 32u) * 9;
            for (int row = 0; row < 56; ++row) {
                SDL_SetRenderDrawColor(r, 255, 255, 235, 190);
                SDL_Rect gl{sweep_x - row / 3, 104 + row, 14, 1};
                SDL_RenderFillRect(r, &gl);
            }
        }

        SDL_SetRenderDrawColor(r, 170, 180, 210, alpha);
        draw_centered_text(r, "PRESENTS", 172, 1);

        SDL_RenderPresent(r);
        return;
    }

    // -------------------------------------------------------------------------
    // PHASE 2..4 (frames 110..480):
    //   110..249: Iconic SF2 street fight punch in front of the crowd
    //   250..389: Classic vertical camera pan up the skyscraper into night sky
    //   390..480: STREET FIGHTER II TURBO logo slams down with flash & shake!
    // -------------------------------------------------------------------------
    int scroll_y = 272;  // 272 = street level, 0 = rooftop & starry night sky
    if (intro_frame >= 250u && intro_frame < 390u) {
        const uint32_t t = intro_frame - 250u;  // 0..139
        scroll_y = 272 - static_cast<int>((t * 272u) / 140u);
    } else if (intro_frame >= 390u) {
        scroll_y = 0;
    }

    // Screen shake on punch impact (180..198) and logo slam (395..412)
    int shake_x = 0;
    int shake_y = 0;
    if ((intro_frame >= 180u && intro_frame < 198u) ||
        (intro_frame >= 395u && intro_frame < 412u)) {
        shake_x = ((intro_frame % 2u) == 0u) ? 5 : -5;
        shake_y = ((intro_frame % 3u) == 0u) ? 3 : -3;
    }

    (void)menu;

    // Draw the two iconic SF2 intro street fighters while street is visible (scroll_y > 110)
    if (scroll_y > 110) {
        const int base_y = 248 + (272 - scroll_y) + shake_y;
        const int breathe = ((intro_frame / 14u) % 2u == 0u) ? 0 : 2;

        // Left fighter (classic blonde brawler in white shirt & blue jeans)
        int p1_x = 176 + shake_x;
        bool punching = false;
        if (intro_frame >= 165u && intro_frame < 180u) {
            // Winding up & lunging forward!
            p1_x += static_cast<int>(intro_frame - 165u) * 3;
        } else if (intro_frame >= 180u) {
            p1_x += 45;
            punching = (intro_frame < 230u);
        }

        // Right fighter (classic tall brawler in yellow shirt & dark pants)
        int p2_x = 278 + shake_x;
        int p2_y_off = 0;
        bool knocked = (intro_frame >= 180u);
        if (knocked) {
            const int kt = static_cast<int>(intro_frame - 180u);
            p2_x += (kt < 36) ? kt * 3 : 108;
            p2_y_off = (kt < 20) ? -(kt) : (kt < 36 ? -(36 - kt) : 8);
        }

        // --- Render Left Fighter (White Tee + Blue Jeans + Blonde Hair) ---
        const int l_y = base_y + breathe;
        // Shadow
        SDL_SetRenderDrawColor(r, 12, 14, 24, 180);
        SDL_Rect l_sh{p1_x - 20, base_y - 4, 48, 8};
        SDL_RenderFillRect(r, &l_sh);
        // Blue jeans legs
        SDL_SetRenderDrawColor(r, 38, 82, 168, 255);
        SDL_Rect l_leg1{p1_x - 14, l_y - 42, 14, 40};
        SDL_Rect l_leg2{p1_x + 4, l_y - 42, 14, 40};
        SDL_RenderFillRect(r, &l_leg1);
        SDL_RenderFillRect(r, &l_leg2);
        // Sneakers
        SDL_SetRenderDrawColor(r, 235, 235, 240, 255);
        SDL_Rect l_shoe1{p1_x - 16, l_y - 6, 18, 6};
        SDL_Rect l_shoe2{p1_x + 4, l_y - 6, 20, 6};
        SDL_RenderFillRect(r, &l_shoe1);
        SDL_RenderFillRect(r, &l_shoe2);
        // White T-shirt torso
        SDL_SetRenderDrawColor(r, 242, 244, 248, 255);
        SDL_Rect l_torso{p1_x - 14, l_y - 80, 32, 40};
        SDL_RenderFillRect(r, &l_torso);
        // Head + blonde hair
        SDL_SetRenderDrawColor(r, 244, 194, 152, 255);
        SDL_Rect l_head{p1_x - 8, l_y - 102, 20, 22};
        SDL_RenderFillRect(r, &l_head);
        SDL_SetRenderDrawColor(r, 248, 208, 64, 255);
        SDL_Rect l_hair{p1_x - 10, l_y - 108, 24, 10};
        SDL_RenderFillRect(r, &l_hair);
        // Punching or guard arm
        SDL_SetRenderDrawColor(r, 244, 194, 152, 255);
        if (punching) {
            SDL_Rect l_arm{p1_x + 14, l_y - 78, 46, 12};
            SDL_RenderFillRect(r, &l_arm);
            // Red-taped fist
            SDL_SetRenderDrawColor(r, 230, 52, 42, 255);
            SDL_Rect l_fist{p1_x + 56, l_y - 80, 14, 16};
            SDL_RenderFillRect(r, &l_fist);
        } else {
            SDL_Rect l_arm{p1_x + 12, l_y - 74, 20, 12};
            SDL_RenderFillRect(r, &l_arm);
        }

        // --- Render Right Fighter (Yellow Shirt + Dark Pants) ---
        const int r_y = base_y + p2_y_off + (knocked ? 0 : -breathe);
        SDL_SetRenderDrawColor(r, 12, 14, 24, 180);
        SDL_Rect r_sh{p2_x - 20, base_y - 4, 48, 8};
        SDL_RenderFillRect(r, &r_sh);
        // Dark trousers
        SDL_SetRenderDrawColor(r, 42, 44, 58, 255);
        SDL_Rect r_leg1{p2_x - 12, r_y - 44, 14, 42};
        SDL_Rect r_leg2{p2_x + 6, r_y - 44, 14, 42};
        SDL_RenderFillRect(r, &r_leg1);
        SDL_RenderFillRect(r, &r_leg2);
        // Yellow collared shirt
        SDL_SetRenderDrawColor(r, 248, 196, 36, 255);
        SDL_Rect r_torso{p2_x - 14, r_y - 86, 34, 44};
        SDL_RenderFillRect(r, &r_torso);
        // Head (tilted back when punched!)
        const int head_tilt = knocked ? 10 : 0;
        SDL_SetRenderDrawColor(r, 142, 92, 62, 255);
        SDL_Rect r_head{p2_x - 8 + head_tilt, r_y - 108, 20, 22};
        SDL_RenderFillRect(r, &r_head);
        SDL_SetRenderDrawColor(r, 24, 22, 28, 255);
        SDL_Rect r_hair{p2_x - 8 + head_tilt, r_y - 112, 22, 8};
        SDL_RenderFillRect(r, &r_hair);
        // Arms
        SDL_SetRenderDrawColor(r, 142, 92, 62, 255);
        SDL_Rect r_arm{p2_x - 28 + (knocked ? 18 : 0), r_y - 78, 20, 12};
        SDL_RenderFillRect(r, &r_arm);

        // Iconic Giant Hitspark Burst on punch impact (frames 180..196)!
        if (intro_frame >= 180u && intro_frame < 196u) {
            const int rad = 18 + static_cast<int>(intro_frame - 180u) * 3;
            const int hx = p1_x + 64;
            const int hy = l_y - 74;
            SDL_SetRenderDrawColor(r, 255, 160, 24, 220);
            SDL_Rect sp1{hx - rad, hy - 6, rad * 2, 12};
            SDL_Rect sp2{hx - 6, hy - rad, 12, rad * 2};
            SDL_RenderFillRect(r, &sp1);
            SDL_RenderFillRect(r, &sp2);
            SDL_SetRenderDrawColor(r, 255, 255, 240, 255);
            SDL_Rect core{hx - rad / 2, hy - rad / 2, rad, rad};
            SDL_RenderFillRect(r, &core);
        }
    }

    // -------------------------------------------------------------------------
    // PHASE 4 (frames 390..480): STREET FIGHTER II TURBO Logo Slam at Rooftop!
    // -------------------------------------------------------------------------
    if (intro_frame >= 390u && menu.title_logo) {
        const int t = static_cast<int>(intro_frame - 390u);
        int logo_y = 14 + shake_y;
        int logo_w = 412;
        int logo_h = 116;
        if (t < 8) {
            // Fast zoom-in slam from above!
            const int extra = (8 - t) * 18;
            logo_w += extra * 2;
            logo_h += extra;
            logo_y -= (8 - t) * 12;
        }
        SDL_Rect dst{(480 - logo_w) / 2 + shake_x, logo_y, logo_w, logo_h};
        SDL_RenderCopy(r, menu.title_logo, nullptr, &dst);

        if (intro_frame >= 420u && ((intro_frame / 14u) % 2u == 0u)) {
            SDL_SetRenderDrawColor(r, 255, 232, 64, 255);
            draw_centered_text(r, "PRESS START", 224, 2);
        }
    }

    // White impact flashes (punch at 180..186, logo slam at 395..402)
    if ((intro_frame >= 180u && intro_frame < 186u) ||
        (intro_frame >= 395u && intro_frame < 402u)) {
        SDL_SetRenderDrawColor(r, 255, 255, 255, 210);
        SDL_Rect full{0, 0, 480, 272};
        SDL_RenderFillRect(r, &full);
    }

    // Smooth fade-in from black entering the street fight (frames 110..124)
    if (intro_frame >= 110u && intro_frame < 124u) {
        const uint8_t a = static_cast<uint8_t>(((124u - intro_frame) * 255u) / 14u);
        SDL_SetRenderDrawColor(r, 0, 0, 0, a);
        SDL_Rect full{0, 0, 480, 272};
        SDL_RenderFillRect(r, &full);
    }

    SDL_RenderPresent(r);
}

void render_title_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t frame,
    int selected_item,
    int turbo_stars
) {
    // Authentic pure black SF2 Turbo SNES title screen
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);

    // Exact SNES Street Fighter II Turbo Title Logo + Royal Blue Bar + HYPER FIGHTING
    // extracted directly from the SNES ROM (256x152, scaled cleanly centered on 480x272)
    if (menu.title_logo) {
        SDL_Rect logo_dst{84, 0, 312, 162};
        SDL_RenderCopy(r, menu.title_logo, nullptr, &logo_dst);
    } else {
        SDL_SetRenderDrawColor(r, 255, 224, 58, 255);
        draw_centered_text(r, "STREET FIGHTER II TURBO", 42, 4);
        SDL_SetRenderDrawColor(r, 252, 206, 128, 255);
        draw_centered_text(r, "HYPER FIGHTING", 135, 2);
    }

    // Authentic SF2 Turbo SNES mode menu order: TURBO first (with 3 default stars)!
    const char* items[5] = {
        "TURBO",
        "NORMAL",
        "VS BATTLE",
        "WORLD TOUR",
        "OPTION"
    };

    for (int i = 0; i < 5; ++i) {
        const int y = 166 + i * 18;
        const bool sel = (i == selected_item);

        if (sel) {
            const int cx = 152 + (((frame / 10u) % 2u == 0u) ? 0 : 2);
            if (menu.title_cursor) {
                // Exact pixel-art cursor sprite extracted directly from the SNES ROM!
                SDL_Rect cur_dst{cx, y - 3, 18, 16};
                SDL_RenderCopy(r, menu.title_cursor, nullptr, &cur_dst);
            } else {
                SDL_SetRenderDrawColor(r, 255, 232, 72, 255);
                draw_pixel_text(r, ">", cx, y, 2);
            }
        }

        // SNES-style warm gold/orange bevel text with deep blue/dark drop shadow
        SDL_SetRenderDrawColor(r, 24, 48, 168, 255);
        draw_pixel_text(r, items[i], 179, y + 1, 2);
        if (sel) {
            SDL_SetRenderDrawColor(r, 255, 230, 108, 255);
        } else {
            SDL_SetRenderDrawColor(r, 240, 160, 48, 255);
        }
        draw_pixel_text(r, items[i], 178, y, 2);

        if (i == 0) {
            for (int s = 0; s < 4; ++s) {
                draw_star(r, 264 + s * 14, y, s < turbo_stars);
            }
        }
    }

    // Classic Capcom bottom footer
    SDL_SetRenderDrawColor(r, 210, 172, 58, 255);
    draw_centered_text(r, "CAPCOM 1991,92,93  -  NATIVE PSP PORT", 260, 1);

    SDL_RenderPresent(r);
}

void render_options_screen(
    SDL_Renderer* r,
    int cursor,
    int turbo_stars,
    int cpu_difficulty,
    sf2::platform::ControlScheme scheme,
    bool show_hitboxes
) {
    SDL_SetRenderDrawColor(r, 14, 26, 78, 255);
    SDL_RenderClear(r);

    SDL_SetRenderDrawColor(r, 255, 218, 52, 255);
    draw_centered_text(r, "OPTION MODE", 20, 3);

    const char* labels[5] = {
        "TURBO SPEED",
        "DIFFICULTY",
        "CONTROLS",
        "HITBOXES",
        "EXIT"
    };

    for (int i = 0; i < 5; ++i) {
        const int y = 66 + i * 30;
        const bool sel = (i == cursor);
        if (sel) {
            SDL_SetRenderDrawColor(r, 255, 220, 50, 255);
            draw_pixel_text(r, ">", 52, y, 2);
        } else {
            SDL_SetRenderDrawColor(r, 200, 215, 240, 255);
        }
        draw_pixel_text(r, labels[i], 72, y, 2);

        if (i == 0) {
            for (int s = 0; s < 4; ++s) {
                draw_star(r, 250 + s * 16, y, s < turbo_stars);
            }
        } else if (i == 1) {
            for (int s = 0; s < 7; ++s) {
                draw_star(r, 250 + s * 14, y, s < cpu_difficulty);
            }
        } else if (i == 2) {
            const char* val = (scheme == sf2::platform::ControlScheme::Classic6Button) ? "6 BUTTONS" : "4 BUTTONS";
            SDL_SetRenderDrawColor(r, 110, 235, 255, 255);
            draw_pixel_text(r, val, 250, y, 2);
        } else if (i == 3) {
            const char* val = show_hitboxes ? "ON" : "OFF";
            SDL_SetRenderDrawColor(r, show_hitboxes ? 100 : 210, show_hitboxes ? 245 : 130, 120, 255);
            draw_pixel_text(r, val, 250, y, 2);
        }
    }

    SDL_SetRenderDrawColor(r, 175, 195, 230, 255);
    draw_centered_text(r, "LEFT/RIGHT: CHANGE   O/START: BACK", 240, 1);

    SDL_RenderPresent(r);
}

void render_map_travel_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t frame,
    sf2::core::CharacterId from_char,
    sf2::core::CharacterId to_char,
    int arcade_stage,
    int progress_pct
) {
    SDL_SetRenderDrawColor(r, 0, 0, 128, 255);
    SDL_RenderClear(r);

    const auto& from_p = sf2::core::get_fighter_profile(from_char);
    const auto& to_p = sf2::core::get_fighter_profile(to_char);

    char hdr[40] = {};
    std::snprintf(hdr, sizeof(hdr), "NEXT STAGE %d  -  %s", arcade_stage, to_p.country);
    SDL_SetRenderDrawColor(r, 255, 222, 48, 255);
    draw_centered_text(r, hdr, 7, 2);

    draw_world_map(r, menu.world_map);

    // Dotted red flight path + animated airplane!
    const int steps = 14;
    for (int i = 0; i <= steps; ++i) {
        const int px = from_p.map_x + ((to_p.map_x - from_p.map_x) * i) / steps;
        const int py = from_p.map_y + ((to_p.map_y - from_p.map_y) * i) / steps;
        if (i * 100 <= progress_pct * steps) {
            SDL_SetRenderDrawColor(r, 255, 65, 65, 255);
            SDL_Rect dot{px - 1, py - 1, 3, 3};
            SDL_RenderFillRect(r, &dot);
        }
    }

    const int ax = from_p.map_x + ((to_p.map_x - from_p.map_x) * progress_pct) / 100;
    const int ay = from_p.map_y + ((to_p.map_y - from_p.map_y) * progress_pct) / 100;
    SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
    SDL_Rect plane_body{ax - 6, ay - 2, 12, 4};
    SDL_Rect plane_wing{ax - 2, ay - 6, 4, 12};
    SDL_RenderFillRect(r, &plane_body);
    SDL_RenderFillRect(r, &plane_wing);

    if ((frame / 8u) % 2u == 0) {
        SDL_SetRenderDrawColor(r, 255, 225, 55, 255);
        SDL_Rect dest{to_p.map_x - 10, to_p.map_y - 8, 20, 16};
        SDL_RenderDrawRect(r, &dest);
    }

    char sub[48] = {};
    std::snprintf(sub, sizeof(sub), "%s  VS  %s", from_p.name, to_p.name);
    SDL_SetRenderDrawColor(r, 245, 248, 255, 255);
    draw_centered_text(r, sub, 168, 3);

    SDL_SetRenderDrawColor(r, 155, 215, 255, 255);
    draw_centered_text(r, to_p.country, 210, 2);

    SDL_RenderPresent(r);
}

void render_win_quote_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t frame,
    int winner_grid_idx,
    int loser_grid_idx,
    uint32_t score,
    bool perfect
) {
    // 100% authentic SNES SF2 Turbo post-match Win Quote screen:
    // Pure black background, winner portrait on left, REAL Capcom bruised portrait on right,
    // crisp white arcade win quote underneath!
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);

    const auto win_id = sf2::core::kSelectGridOrder[winner_grid_idx % 12];
    const auto& win_p = sf2::core::get_fighter_profile(win_id);

    // Top-left score & top-right blinking PRESS START (matching real SNES Arcade Win Quote!)
    char sc_buf[28] = {};
    std::snprintf(sc_buf, sizeof(sc_buf), "1P %06u", static_cast<unsigned>(score));
    SDL_SetRenderDrawColor(r, 255, 224, 56, 255);
    draw_pixel_text(r, sc_buf, 20, 10, 2);

    if (perfect) {
        SDL_SetRenderDrawColor(r, 255, 210, 48, 255);
        draw_centered_text(r, "PERFECT!", 10, 2);
    }

    if ((frame / 18u) % 2u == 0u) {
        SDL_SetRenderDrawColor(r, 255, 216, 48, 255);
        draw_pixel_text(r, "PRESS START", 364, 10, 1);
    }

    const int wg = winner_grid_idx % 12;
    const int lg = loser_grid_idx % 12;

    // Left: Giant real Capcom portrait of WINNER (facing right)
    if (menu.select_portraits) {
        SDL_Rect wsrc{(wg % 6) * 64, (wg / 6) * 64, 64, 64};
        SDL_Rect wdst{68, 44, 128, 128};
        SDL_SetTextureColorMod(menu.select_portraits, 255, 255, 255);
        SDL_RenderCopyEx(r, menu.select_portraits, &wsrc, &wdst, 0.0, nullptr, SDL_FLIP_NONE);
    }

    // Right: Giant REAL Capcom BRUISED portrait of LOSER (facing left!)
    SDL_Texture* loser_tex = menu.beaten_portraits ? menu.beaten_portraits : menu.select_portraits;
    if (loser_tex) {
        SDL_Rect lsrc{(lg % 6) * 64, (lg / 6) * 64, 64, 64};
        SDL_Rect ldst{284, 44, 128, 128};
        SDL_SetTextureColorMod(loser_tex, 255, 255, 255);
        SDL_RenderCopyEx(r, loser_tex, &lsrc, &ldst, 0.0, nullptr, SDL_FLIP_HORIZONTAL);
    }

    // Classic SF2 Turbo crisp white win quote wrapped cleanly across 2 lines on pure black background!
    SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
    const char* q = win_p.win_quote;
    const int max_w = 432;
    if (measure_pixel_text(q, 2) <= max_w) {
        draw_centered_text(r, q, 200, 2);
    } else {
        // Split cleanly near midpoint at a space
        char line1[64] = {};
        char line2[64] = {};
        int len = 0;
        while (q[len] != '\0' && len < 63) ++len;
        int split = len / 2;
        while (split > 0 && q[split] != ' ') --split;
        if (split <= 0) split = len / 2;
        for (int i = 0; i < split && i < 63; ++i) line1[i] = q[i];
        int j = 0;
        for (int i = (q[split] == ' ' ? split + 1 : split); i < len && j < 63; ++i) line2[j++] = q[i];
        draw_centered_text(r, line1, 192, 2);
        draw_centered_text(r, line2, 214, 2);
    }

    SDL_RenderPresent(r);
}

void render_ending_screen(
    SDL_Renderer* r,
    uint32_t frame,
    sf2::core::CharacterId champ_char,
    uint32_t final_score,
    SDL_Texture* champ_sheet
) {
    SDL_SetRenderDrawColor(r, 8, 10, 24, 255);
    SDL_RenderClear(r);

    const auto& p = sf2::core::get_fighter_profile(champ_char);

    SDL_SetRenderDrawColor(r, 255, 215, 42, 255);
    draw_centered_text(r, "CONGRATULATIONS!", 18, 3);
    SDL_SetRenderDrawColor(r, 110, 235, 255, 255);
    draw_centered_text(r, "WORLD WARRIOR CHAMPION", 46, 2);

    draw_fighter_preview(r, champ_sheet, (sf2::core::kViewportWidth - 110) / 2, 66, 110, 110, false);

    SDL_SetRenderDrawColor(r, 255, 240, 130, 255);
    draw_centered_text(r, p.name, 182, 3);

    char sc_buf[36] = {};
    std::snprintf(sc_buf, sizeof(sc_buf), "FINAL SCORE: %07u", static_cast<unsigned>(final_score));
    SDL_SetRenderDrawColor(r, 245, 248, 255, 255);
    draw_centered_text(r, sc_buf, 212, 2);

    if ((frame / 20u) % 2u == 0) {
        SDL_SetRenderDrawColor(r, 175, 200, 235, 255);
        draw_centered_text(r, "THANK YOU FOR PLAYING! PRESS START", 244, 1);
    }

    SDL_RenderPresent(r);
}

void render_char_select_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t frame,
    int p1_grid_idx,
    int p2_grid_idx,
    bool picking_p2,
    bool vs_cpu
) {
    // Signature SF2 Turbo exact SNES navy blue screen (blends seamlessly with real SNES world_map.png!)
    SDL_SetRenderDrawColor(r, 0, 0, 128, 255);
    SDL_RenderClear(r);

    SDL_SetRenderDrawColor(r, 255, 222, 48, 255);
    draw_centered_text(r, "PLAYER SELECT", 6, 2);

    // 1. Authentic SNES pixel-art World Map in exact aspect ratio
    draw_world_map(r, menu.world_map);

    const sf2::core::CharacterId p1_id = sf2::core::kSelectGridOrder[p1_grid_idx];
    const sf2::core::CharacterId p2_id = sf2::core::kSelectGridOrder[p2_grid_idx];
    const sf2::core::FighterProfile& p1_prof = sf2::core::get_fighter_profile(p1_id);
    const sf2::core::FighterProfile& p2_prof = sf2::core::get_fighter_profile(p2_id);

    // Blinking country flag highlight box aligned to the real SNES World Map flags!
    if ((frame / 8u) % 2u == 0) {
        const sf2::core::FighterProfile& active_p = picking_p2 ? p2_prof : p1_prof;
        SDL_SetRenderDrawColor(r, picking_p2 ? 255 : 255, picking_p2 ? 65 : 230, picking_p2 ? 65 : 48, 255);
        SDL_Rect pin{active_p.map_x - 13, active_p.map_y - 10, 26, 20};
        SDL_RenderDrawRect(r, &pin);
        SDL_Rect pin2{active_p.map_x - 12, active_p.map_y - 9, 24, 18};
        SDL_RenderDrawRect(r, &pin2);
    }

    // 2. Left 1P Giant Close-up Portrait Panel
    SDL_Rect p1_panel{8, 144, 102, 118};
    SDL_SetRenderDrawColor(r, 10, 22, 72, 255);
    SDL_RenderFillRect(r, &p1_panel);
    draw_portrait_cell(r, menu.select_portraits, p1_grid_idx, 11, 147, 96, 90, false);
    draw_mini_flag(r, p1_id, 13, 149, 18, 12);
    SDL_SetRenderDrawColor(r, 70, 195, 255, 255);
    SDL_RenderDrawRect(r, &p1_panel);
    SDL_SetRenderDrawColor(r, 255, 228, 60, 255);
    draw_pixel_text(r, p1_prof.name, 14, 240, 2);
    SDL_SetRenderDrawColor(r, 165, 205, 248, 255);
    draw_pixel_text(r, p1_prof.country, 14, 253, 1);

    // 3. Right 2P/CPU Giant Close-up Portrait Panel
    SDL_Rect p2_panel{sf2::core::kViewportWidth - 110, 144, 102, 118};
    SDL_SetRenderDrawColor(r, 10, 22, 72, 255);
    SDL_RenderFillRect(r, &p2_panel);
    draw_portrait_cell(r, menu.select_portraits, p2_grid_idx, sf2::core::kViewportWidth - 107, 147, 96, 90, true);
    draw_mini_flag(r, p2_id, sf2::core::kViewportWidth - 31, 149, 18, 12);
    SDL_SetRenderDrawColor(r, 255, 75, 75, 255);
    SDL_RenderDrawRect(r, &p2_panel);
    SDL_SetRenderDrawColor(r, 255, 228, 60, 255);
    const int p2nw = measure_pixel_text(p2_prof.name, 2);
    draw_pixel_text(r, p2_prof.name, sf2::core::kViewportWidth - 14 - p2nw, 240, 2);
    SDL_SetRenderDrawColor(r, 245, 175, 175, 255);
    const int p2cw = measure_pixel_text(p2_prof.country, 1);
    draw_pixel_text(r, p2_prof.country, sf2::core::kViewportWidth - 14 - p2cw, 253, 1);

    // 4. Center Iconic 2x6 REAL SNES Portrait Grid (12 fighters!)
    constexpr int kCellW = 38;
    constexpr int kCellH = 50;
    constexpr int kGapX = 3;
    constexpr int kGapY = 6;
    constexpr int kGridW = 6 * kCellW + 5 * kGapX;
    constexpr int kGridX = (sf2::core::kViewportWidth - kGridW) / 2;
    constexpr int kGridY = 148;

    for (int idx = 0; idx < 12; ++idx) {
        const int col = idx % 6;
        const int row = idx / 6;
        const int x = kGridX + col * (kCellW + kGapX);
        const int y = kGridY + row * (kCellH + kGapY);

        SDL_Rect cell{x, y, kCellW, kCellH};
        draw_portrait_cell(r, menu.select_portraits, idx, x + 1, y + 1, kCellW - 2, kCellH - 2, false);

        SDL_SetRenderDrawColor(r, 110, 145, 215, 255);
        SDL_RenderDrawRect(r, &cell);

        // 1P cursor (classic glowing cyan/blue double bevel)
        if (idx == p1_grid_idx) {
            const bool blink = !picking_p2 && ((frame / 7u) % 2u == 0);
            SDL_SetRenderDrawColor(r, blink ? 220 : 60, blink ? 250 : 210, 255, 255);
            SDL_Rect b1{x - 2, y - 2, kCellW + 4, kCellH + 4};
            SDL_RenderDrawRect(r, &b1);
            SDL_Rect b2{x - 1, y - 1, kCellW + 2, kCellH + 2};
            SDL_RenderDrawRect(r, &b2);
            draw_pixel_text(r, "1P", x + 2, y - 8, 1);
        }

        // 2P / CPU cursor (classic glowing red double bevel)
        if (idx == p2_grid_idx) {
            const bool blink = picking_p2 && ((frame / 7u) % 2u == 0);
            SDL_SetRenderDrawColor(r, 255, blink ? 175 : 58, blink ? 160 : 58, 255);
            SDL_Rect b1{x - 3, y - 3, kCellW + 6, kCellH + 6};
            SDL_RenderDrawRect(r, &b1);
            draw_pixel_text(r, vs_cpu ? "CPU" : "2P", x + kCellW - 14, y + kCellH + 2, 1);
        }
    }

    SDL_RenderPresent(r);
}

void render_vs_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t frame,
    int p1_grid_idx,
    int p2_grid_idx,
    int arcade_stage,
    bool vs_cpu
) {
    SDL_SetRenderDrawColor(r, 10, 18, 62, 255);
    SDL_RenderClear(r);

    for (int i = 0; i < 14; ++i) {
        const int y = static_cast<int>(((i * 21 + frame * 4) % sf2::core::kViewportHeight));
        SDL_SetRenderDrawColor(r, 28, 64, 165, 200);
        SDL_RenderDrawLine(r, 0, y, sf2::core::kViewportWidth, y);
    }

    const sf2::core::CharacterId p1_char = sf2::core::kSelectGridOrder[p1_grid_idx];
    const sf2::core::CharacterId p2_char = sf2::core::kSelectGridOrder[p2_grid_idx];
    const sf2::core::FighterProfile& p1 = sf2::core::get_fighter_profile(p1_char);
    const sf2::core::FighterProfile& p2 = sf2::core::get_fighter_profile(p2_char);

    // Giant framed close-up portraits facing each other!
    SDL_Rect f1{22, 34, 152, 152};
    SDL_Rect f2{sf2::core::kViewportWidth - 174, 34, 152, 152};
    draw_portrait_cell(r, menu.select_portraits, p1_grid_idx, f1.x, f1.y, f1.w, f1.h, false);
    draw_portrait_cell(r, menu.select_portraits, p2_grid_idx, f2.x, f2.y, f2.w, f2.h, true);
    SDL_SetRenderDrawColor(r, 95, 210, 255, 255);
    SDL_RenderDrawRect(r, &f1);
    SDL_SetRenderDrawColor(r, 255, 85, 85, 255);
    SDL_RenderDrawRect(r, &f2);

    // Authentic SNES flaming VS emblem extracted directly from the ROM!
    if (menu.vs_emblem) {
        SDL_Rect vs_dst{(sf2::core::kViewportWidth - 96) / 2, 76, 96, 96};
        SDL_RenderCopy(r, menu.vs_emblem, nullptr, &vs_dst);
    } else {
        SDL_SetRenderDrawColor(r, 130, 22, 18, 255);
        draw_centered_text(r, "VS", 98, 7);
        SDL_SetRenderDrawColor(r, 255, 220, 46, 255);
        draw_centered_text(r, "VS", 95, 7);
    }

    // Names & flags
    draw_mini_flag(r, p1_char, 24, 200, 22, 14);
    SDL_SetRenderDrawColor(r, 255, 240, 110, 255);
    draw_pixel_text(r, p1.name, 52, 200, 3);

    const int p2w = measure_pixel_text(p2.name, 3);
    draw_pixel_text(r, p2.name, sf2::core::kViewportWidth - 52 - p2w, 200, 3);
    draw_mini_flag(r, p2_char, sf2::core::kViewportWidth - 46, 200, 22, 14);

    char stage_buf[32] = {};
    if (vs_cpu && arcade_stage > 0) {
        std::snprintf(stage_buf, sizeof(stage_buf), "STAGE %d  -  %s", arcade_stage, p2.country);
    } else {
        std::snprintf(stage_buf, sizeof(stage_buf), "VERSUS BATTLE");
    }
    SDL_SetRenderDrawColor(r, 140, 225, 255, 255);
    draw_centered_text(r, stage_buf, 242, 2);

    SDL_RenderPresent(r);
}

void render_continue_screen(
    SDL_Renderer* r,
    uint32_t frame,
    int countdown_seconds,
    sf2::core::CharacterId player_char
) {
    SDL_SetRenderDrawColor(r, 12, 8, 18, 255);
    SDL_RenderClear(r);

    const sf2::core::FighterProfile& p = sf2::core::get_fighter_profile(player_char);
    SDL_SetRenderDrawColor(r, 235, 62, 52, 255);
    draw_centered_text(r, "CONTINUE?", 36, 4);

    char num[4] = {};
    std::snprintf(num, sizeof(num), "%d", countdown_seconds);
    SDL_SetRenderDrawColor(r, 255, 224, 54, 255);
    draw_centered_text(r, num, 96, 10);

    SDL_SetRenderDrawColor(r, 210, 215, 230, 255);
    draw_centered_text(r, p.name, 188, 2);

    if ((frame / 16u) % 2u == 0) {
        SDL_SetRenderDrawColor(r, 110, 230, 255, 255);
        draw_centered_text(r, "PRESS START OR X TO CONTINUE", 224, 2);
    }

    SDL_RenderPresent(r);
}

}  // namespace sf2::render
