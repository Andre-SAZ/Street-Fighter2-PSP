#include "render/menu_renderer.h"

#include "core/game_state.h"

#include <cstdio>
#include <cstdint>

namespace sf2::render {

namespace {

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

void draw_world_map(SDL_Renderer* r) {
    // Classic SF2 Turbo royal blue ocean box
    SDL_Rect ocean{52, 26, 376, 108};
    SDL_SetRenderDrawColor(r, 14, 38, 128, 255);
    SDL_RenderFillRect(r, &ocean);

    // Subtle ocean latitude grid lines
    SDL_SetRenderDrawColor(r, 24, 56, 152, 255);
    for (int y = 40; y < 130; y += 16) {
        SDL_RenderDrawLine(r, 52, y, 428, y);
    }

    // Stylized classic SF2 continents (olive green with dark coast border)
    constexpr SDL_Rect kLandmasses[] = {
        // North America
        {72, 40, 82, 36}, {92, 76, 46, 16}, {122, 92, 20, 10},
        // South America
        {146, 98, 44, 24}, {154, 122, 24, 10},
        // Europe & USSR
        {214, 42, 48, 28}, {262, 34, 122, 34},
        // Africa
        {220, 74, 52, 44},
        // Asia, India, SE Asia, Japan
        {284, 68, 92, 30}, {310, 98, 28, 18}, {348, 96, 28, 16}, {392, 64, 18, 26},
        // Australia
        {376, 114, 34, 16}
    };

    for (const SDL_Rect& m : kLandmasses) {
        SDL_Rect border{m.x - 1, m.y - 1, m.w + 2, m.h + 2};
        SDL_SetRenderDrawColor(r, 12, 26, 76, 255);
        SDL_RenderFillRect(r, &border);
        SDL_SetRenderDrawColor(r, 112, 156, 72, 255);
        SDL_RenderFillRect(r, &m);
    }

    // Draw all 12 fighter country flags on the map
    for (int i = 0; i < 12; ++i) {
        const auto cid = static_cast<sf2::core::CharacterId>(i);
        const sf2::core::FighterProfile& prof = sf2::core::get_fighter_profile(cid);
        draw_mini_flag(r, cid, prof.map_x - 7, prof.map_y - 5, 14, 10);
    }

    SDL_SetRenderDrawColor(r, 95, 145, 235, 255);
    SDL_RenderDrawRect(r, &ocean);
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

int measure_pixel_text(const char* text, int scale) {
    int len = 0;
    while (text[len] != '\0') ++len;
    if (len == 0) return 0;
    return len * (4 * scale) - scale;
}

void draw_pixel_text(SDL_Renderer* r, const char* text, int x, int y, int scale) {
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

void render_title_screen(
    SDL_Renderer* r,
    uint32_t frame,
    int selected_item,
    int turbo_stars
) {
    // Classic SF2 Turbo black arcade screen
    SDL_SetRenderDrawColor(r, 6, 6, 12, 255);
    SDL_RenderClear(r);

    // Subtle glowing crimson-blue accent band behind logo
    for (int i = 0; i < 6; ++i) {
        SDL_SetRenderDrawColor(r, static_cast<uint8_t>(22 + i * 6), 12, static_cast<uint8_t>(48 - i * 4), 255);
        SDL_Rect band{24 + i * 8, 18 + i * 4, sf2::core::kViewportWidth - 48 - i * 16, 86 - i * 8};
        SDL_RenderFillRect(r, &band);
    }

    // Iconic STREET FIGHTER II beveled gold/red logo
    SDL_SetRenderDrawColor(r, 120, 18, 14, 255);
    draw_centered_text(r, "STREET FIGHTER II", 27, 5);
    SDL_SetRenderDrawColor(r, 238, 112, 24, 255);
    draw_centered_text(r, "STREET FIGHTER II", 25, 5);
    SDL_SetRenderDrawColor(r, 255, 224, 58, 255);
    draw_centered_text(r, "STREET FIGHTER II", 23, 5);

    // Iconic neon cyan/magenta TURBO emblem
    SDL_SetRenderDrawColor(r, 185, 24, 145, 255);
    draw_centered_text(r, "TURBO", 64, 5);
    SDL_SetRenderDrawColor(r, 70, 238, 255, 255);
    draw_centered_text(r, "TURBO", 61, 5);

    SDL_SetRenderDrawColor(r, 235, 235, 248, 255);
    draw_centered_text(r, "HYPER FIGHTING", 94, 2);

    // Authentic SF2 Turbo SNES mode menu (+ World Tour 2D!)
    const char* items[5] = {
        "NORMAL",
        "TURBO",
        "VS BATTLE",
        "WORLD TOUR",
        "OPTION"
    };

    for (int i = 0; i < 5; ++i) {
        const int y = 118 + i * 21;
        const bool sel = (i == selected_item);
        if (sel) {
            SDL_SetRenderDrawColor(r, 255, 215, 42, 255);
            if ((frame / 10u) % 2u == 0) {
                draw_pixel_text(r, ">", 138, y, 2);
            }
        } else {
            SDL_SetRenderDrawColor(r, 185, 195, 220, 255);
        }
        draw_pixel_text(r, items[i], 158, y, 2);

        if (i == 1) {
            for (int s = 0; s < 4; ++s) {
                draw_star(r, 242 + s * 14, y, s < turbo_stars);
            }
        }
    }

    // Bottom classic arcade footer
    SDL_SetRenderDrawColor(r, 120, 145, 195, 255);
    draw_centered_text(r, "X/START: OK   LEFT/RIGHT: TURBO STARS", 236, 1);
    SDL_SetRenderDrawColor(r, 220, 195, 72, 255);
    draw_centered_text(r, "SF2 TURBO NATIVE PSP ENGINE", 252, 1);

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
    uint32_t frame,
    sf2::core::CharacterId from_char,
    sf2::core::CharacterId to_char,
    int arcade_stage,
    int progress_pct
) {
    SDL_SetRenderDrawColor(r, 16, 40, 136, 255);
    SDL_RenderClear(r);

    const auto& from_p = sf2::core::get_fighter_profile(from_char);
    const auto& to_p = sf2::core::get_fighter_profile(to_char);

    char hdr[40] = {};
    std::snprintf(hdr, sizeof(hdr), "NEXT STAGE %d  -  %s", arcade_stage, to_p.country);
    SDL_SetRenderDrawColor(r, 255, 222, 48, 255);
    draw_centered_text(r, hdr, 7, 2);

    draw_world_map(r);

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
    sf2::core::CharacterId winner_char,
    sf2::core::CharacterId loser_char,
    uint32_t score,
    bool perfect,
    SDL_Texture* winner_sheet
) {
    (void)loser_char;
    SDL_SetRenderDrawColor(r, 12, 22, 68, 255);
    SDL_RenderClear(r);

    const auto& win_p = sf2::core::get_fighter_profile(winner_char);

    // Winner portrait box
    SDL_Rect box{28, 28, 126, 126};
    SDL_SetRenderDrawColor(r, 20, 38, 108, 255);
    SDL_RenderFillRect(r, &box);
    SDL_SetRenderDrawColor(r, 255, 215, 52, 255);
    SDL_RenderDrawRect(r, &box);
    draw_fighter_preview(r, winner_sheet, 36, 36, 110, 110, false);

    // Winner name & score
    draw_mini_flag(r, winner_char, 174, 34, 22, 14);
    SDL_SetRenderDrawColor(r, 255, 225, 55, 255);
    draw_pixel_text(r, win_p.name, 204, 32, 3);
    SDL_SetRenderDrawColor(r, 120, 235, 255, 255);
    draw_pixel_text(r, "WINS!", 204, 60, 3);

    char sc_buf[32] = {};
    std::snprintf(sc_buf, sizeof(sc_buf), "SCORE: %06u", static_cast<unsigned>(score));
    SDL_SetRenderDrawColor(r, 245, 245, 250, 255);
    draw_pixel_text(r, sc_buf, 174, 98, 2);

    if (perfect) {
        SDL_SetRenderDrawColor(r, 255, 215, 45, 255);
        draw_pixel_text(r, "PERFECT BONUS +30000!", 174, 124, 2);
    }

    // Classic SF2 win quote banner at bottom
    SDL_Rect qbox{18, 174, sf2::core::kViewportWidth - 36, 56};
    SDL_SetRenderDrawColor(r, 8, 12, 34, 240);
    SDL_RenderFillRect(r, &qbox);
    SDL_SetRenderDrawColor(r, 95, 145, 235, 255);
    SDL_RenderDrawRect(r, &qbox);

    SDL_SetRenderDrawColor(r, 255, 248, 220, 255);
    draw_centered_text(r, win_p.win_quote, 196, 1);

    SDL_SetRenderDrawColor(r, 155, 210, 255, 255);
    draw_centered_text(r, "PRESS X OR START TO CONTINUE", 246, 1);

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
    uint32_t frame,
    int p1_grid_idx,
    int p2_grid_idx,
    bool picking_p2,
    bool vs_cpu,
    SDL_Texture* p1_preview_sheet,
    SDL_Texture* p2_preview_sheet
) {
    // Signature SF2 Turbo royal blue screen
    SDL_SetRenderDrawColor(r, 16, 40, 136, 255);
    SDL_RenderClear(r);

    // Header
    SDL_SetRenderDrawColor(r, 255, 222, 48, 255);
    draw_centered_text(r, "PLAYER SELECT", 7, 2);

    // 1. Classic World Map in top half
    draw_world_map(r);

    const sf2::core::CharacterId p1_id = sf2::core::kSelectGridOrder[p1_grid_idx];
    const sf2::core::CharacterId p2_id = sf2::core::kSelectGridOrder[p2_grid_idx];
    const sf2::core::FighterProfile& p1_prof = sf2::core::get_fighter_profile(p1_id);
    const sf2::core::FighterProfile& p2_prof = sf2::core::get_fighter_profile(p2_id);

    // Blinking country pin on World Map
    if ((frame / 8u) % 2u == 0) {
        const sf2::core::FighterProfile& active_p = picking_p2 ? p2_prof : p1_prof;
        SDL_SetRenderDrawColor(r, picking_p2 ? 255 : 70, picking_p2 ? 65 : 225, picking_p2 ? 65 : 255, 255);
        SDL_Rect pin{active_p.map_x - 10, active_p.map_y - 8, 20, 16};
        SDL_RenderDrawRect(r, &pin);
    }

    // 2. Left P1 Portrait Panel
    SDL_Rect p1_panel{10, 144, 102, 114};
    SDL_SetRenderDrawColor(r, 10, 22, 72, 255);
    SDL_RenderFillRect(r, &p1_panel);
    SDL_SetRenderDrawColor(r, 70, 195, 255, 255);
    SDL_RenderDrawRect(r, &p1_panel);
    draw_fighter_preview(r, p1_preview_sheet, 18, 148, 86, 86, false);
    draw_mini_flag(r, p1_id, 14, 148, 16, 11);
    SDL_SetRenderDrawColor(r, 255, 228, 60, 255);
    draw_pixel_text(r, p1_prof.name, 16, 238, 2);
    SDL_SetRenderDrawColor(r, 160, 200, 245, 255);
    draw_pixel_text(r, p1_prof.country, 16, 250, 1);

    // 3. Right P2/CPU Portrait Panel
    SDL_Rect p2_panel{sf2::core::kViewportWidth - 112, 144, 102, 114};
    SDL_SetRenderDrawColor(r, 10, 22, 72, 255);
    SDL_RenderFillRect(r, &p2_panel);
    SDL_SetRenderDrawColor(r, 255, 75, 75, 255);
    SDL_RenderDrawRect(r, &p2_panel);
    draw_fighter_preview(r, p2_preview_sheet, sf2::core::kViewportWidth - 104, 148, 86, 86, true);
    draw_mini_flag(r, p2_id, sf2::core::kViewportWidth - 30, 148, 16, 11);
    SDL_SetRenderDrawColor(r, 255, 228, 60, 255);
    const int p2nw = measure_pixel_text(p2_prof.name, 2);
    draw_pixel_text(r, p2_prof.name, sf2::core::kViewportWidth - 16 - p2nw, 238, 2);
    SDL_SetRenderDrawColor(r, 245, 175, 175, 255);
    const int p2cw = measure_pixel_text(p2_prof.country, 1);
    draw_pixel_text(r, p2_prof.country, sf2::core::kViewportWidth - 16 - p2cw, 250, 1);

    // 4. Center Iconic 2x6 Fighter Grid (12 fighters!)
    constexpr int kCellW = 36;
    constexpr int kCellH = 48;
    constexpr int kGapX = 4;
    constexpr int kGapY = 6;
    constexpr int kGridW = 6 * kCellW + 5 * kGapX;
    constexpr int kGridX = (sf2::core::kViewportWidth - kGridW) / 2;
    constexpr int kGridY = 148;

    for (int idx = 0; idx < 12; ++idx) {
        const int col = idx % 6;
        const int row = idx / 6;
        const int x = kGridX + col * (kCellW + kGapX);
        const int y = kGridY + row * (kCellH + kGapY);
        const sf2::core::CharacterId cid = sf2::core::kSelectGridOrder[idx];
        const sf2::core::FighterProfile& prof = sf2::core::get_fighter_profile(cid);

        SDL_Rect cell{x, y, kCellW, kCellH};
        SDL_SetRenderDrawColor(r, 18, 26, 56, 255);
        SDL_RenderFillRect(r, &cell);

        // Distinct fighter color swatch + flag + short name
        SDL_Rect swatch{x + 3, y + 3, kCellW - 6, 26};
        SDL_SetRenderDrawColor(r, prof.color_r, prof.color_g, prof.color_b, 255);
        SDL_RenderFillRect(r, &swatch);
        draw_mini_flag(r, cid, x + 5, y + 5, 12, 8);

        // Short 4-char label
        char short_name[5] = {};
        for (int c = 0; c < 4 && prof.name[c] != '\0'; ++c) {
            short_name[c] = prof.name[c];
        }
        SDL_SetRenderDrawColor(r, 240, 244, 255, 255);
        const int sw = measure_pixel_text(short_name, 1);
        draw_pixel_text(r, short_name, x + (kCellW - sw) / 2, y + 35, 1);

        SDL_SetRenderDrawColor(r, 92, 118, 178, 255);
        SDL_RenderDrawRect(r, &cell);

        // P1 cursor (bright blue)
        if (idx == p1_grid_idx) {
            const bool blink = !picking_p2 && ((frame / 8u) % 2u == 0);
            SDL_SetRenderDrawColor(r, blink ? 160 : 60, blink ? 235 : 190, 255, 255);
            SDL_Rect b1{x - 2, y - 2, kCellW + 4, kCellH + 4};
            SDL_RenderDrawRect(r, &b1);
            SDL_Rect b2{x - 1, y - 1, kCellW + 2, kCellH + 2};
            SDL_RenderDrawRect(r, &b2);
            draw_pixel_text(r, "1P", x + 2, y - 9, 1);
        }

        // P2 / CPU cursor (bright red)
        if (idx == p2_grid_idx) {
            const bool blink = picking_p2 && ((frame / 8u) % 2u == 0);
            SDL_SetRenderDrawColor(r, 255, blink ? 140 : 62, blink ? 140 : 62, 255);
            SDL_Rect b1{x - 3, y - 3, kCellW + 6, kCellH + 6};
            SDL_RenderDrawRect(r, &b1);
            draw_pixel_text(r, vs_cpu ? "CPU" : "2P", x + kCellW - 14, y + kCellH + 2, 1);
        }
    }

    SDL_RenderPresent(r);
}

void render_vs_screen(
    SDL_Renderer* r,
    uint32_t frame,
    sf2::core::CharacterId p1_char,
    sf2::core::CharacterId p2_char,
    int arcade_stage,
    bool vs_cpu,
    SDL_Texture* p1_sheet,
    SDL_Texture* p2_sheet
) {
    // Classic dark blue VS screen with dynamic horizontal energy lines
    SDL_SetRenderDrawColor(r, 10, 18, 62, 255);
    SDL_RenderClear(r);

    for (int i = 0; i < 12; ++i) {
        const int y = static_cast<int>(((i * 23 + frame * 3) % sf2::core::kViewportHeight));
        SDL_SetRenderDrawColor(r, 24, 52, 140, 180);
        SDL_RenderDrawLine(r, 0, y, sf2::core::kViewportWidth, y);
    }

    const sf2::core::FighterProfile& p1 = sf2::core::get_fighter_profile(p1_char);
    const sf2::core::FighterProfile& p2 = sf2::core::get_fighter_profile(p2_char);

    // Large P1 & P2 fighter sprites facing each other
    draw_fighter_preview(r, p1_sheet, 26, 44, 150, 150, false);
    draw_fighter_preview(r, p2_sheet, sf2::core::kViewportWidth - 176, 44, 150, 150, true);

    // Giant beveled VS emblem
    SDL_SetRenderDrawColor(r, 130, 22, 18, 255);
    draw_centered_text(r, "VS", 98, 7);
    SDL_SetRenderDrawColor(r, 255, 220, 46, 255);
    draw_centered_text(r, "VS", 95, 7);

    // Names & flags
    draw_mini_flag(r, p1_char, 28, 206, 22, 14);
    SDL_SetRenderDrawColor(r, 255, 240, 110, 255);
    draw_pixel_text(r, p1.name, 56, 206, 3);

    const int p2w = measure_pixel_text(p2.name, 3);
    draw_pixel_text(r, p2.name, sf2::core::kViewportWidth - 56 - p2w, 206, 3);
    draw_mini_flag(r, p2_char, sf2::core::kViewportWidth - 50, 206, 22, 14);

    // Stage banner
    char stage_buf[32] = {};
    if (vs_cpu && arcade_stage > 0) {
        std::snprintf(stage_buf, sizeof(stage_buf), "STAGE %d  -  %s", arcade_stage, p2.country);
    } else {
        std::snprintf(stage_buf, sizeof(stage_buf), "VERSUS BATTLE");
    }
    SDL_SetRenderDrawColor(r, 140, 225, 255, 255);
    draw_centered_text(r, stage_buf, 244, 2);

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
