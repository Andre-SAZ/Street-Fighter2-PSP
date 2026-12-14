#include "render/menu_renderer.h"

#include "core/fixed.h"
#include "core/game_state.h"
#include "core/move_table.h"
#include "core/simulation.h"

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

void draw_star_colored(SDL_Renderer* r, int x, int y, bool filled, uint8_t cr, uint8_t cg, uint8_t cb) {
    if (g_arcade_font) {
        SDL_Rect src{5 * 8, 0, 8, 8};
        SDL_Rect dst{x, y - 1, 9, 9};
        if (filled) {
            SDL_SetTextureColorMod(g_arcade_font, cr, cg, cb);
            SDL_SetTextureAlphaMod(g_arcade_font, 255);
        } else {
            SDL_SetTextureColorMod(g_arcade_font, 58, 66, 92);
            SDL_SetTextureAlphaMod(g_arcade_font, 150);
        }
        SDL_RenderCopy(r, g_arcade_font, &src, &dst);
        SDL_SetTextureColorMod(g_arcade_font, 255, 255, 255);
        SDL_SetTextureAlphaMod(g_arcade_font, 255);
        return;
    }
    SDL_SetRenderDrawColor(r, filled ? cr : 60, filled ? cg : 65, filled ? cb : 85, 255);
    SDL_Rect c{x + 1, y + 1, 7, 7};
    SDL_RenderFillRect(r, &c);
}

void draw_star(SDL_Renderer* r, int x, int y, bool filled) {
    draw_star_colored(r, x, y, filled, 255, 206, 48);
}

void draw_mini_flag(SDL_Renderer* r, sf2::core::CharacterId id, int x, int y, int w, int h) {
    SDL_Rect bg{x, y, w, h};
    switch (id) {
        case sf2::core::CharacterId::Ryu:
        case sf2::core::CharacterId::Honda: {
            SDL_SetRenderDrawColor(r, 245, 245, 248, 255);
            SDL_RenderFillRect(r, &bg);
            SDL_SetRenderDrawColor(r, 215, 28, 38, 255);
            SDL_Rect sun{x + w / 2 - 2, y + h / 2 - 2, 5, 5};
            SDL_RenderFillRect(r, &sun);
            break;
        }
        case sf2::core::CharacterId::Blanka: {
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
        case sf2::core::CharacterId::Balrog: {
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
        case sf2::core::CharacterId::ChunLi: {
            SDL_SetRenderDrawColor(r, 212, 32, 36, 255);
            SDL_RenderFillRect(r, &bg);
            SDL_SetRenderDrawColor(r, 248, 216, 46, 255);
            SDL_Rect st{x + 2, y + 2, 4, 4};
            SDL_RenderFillRect(r, &st);
            break;
        }
        case sf2::core::CharacterId::Zangief: {
            SDL_SetRenderDrawColor(r, 198, 24, 28, 255);
            SDL_RenderFillRect(r, &bg);
            SDL_SetRenderDrawColor(r, 245, 210, 42, 255);
            SDL_Rect hs{x + 2, y + 2, 5, 4};
            SDL_RenderFillRect(r, &hs);
            break;
        }
        case sf2::core::CharacterId::Dhalsim: {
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
        case sf2::core::CharacterId::Vega: {
            SDL_SetRenderDrawColor(r, 205, 32, 36, 255);
            SDL_RenderFillRect(r, &bg);
            SDL_SetRenderDrawColor(r, 245, 206, 38, 255);
            SDL_Rect mid{x, y + h / 4, w, h / 2};
            SDL_RenderFillRect(r, &mid);
            break;
        }
        default: {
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

void draw_fighter_win_preview(
    SDL_Renderer* r,
    SDL_Texture* base_sheet,
    SDL_Texture* ext_sheet,
    uint32_t frame,
    int x,
    int y,
    int w,
    int h
) {
    SDL_Texture* tex = ext_sheet ? ext_sheet : base_sheet;
    if (!tex) return;
    // Slots 30 & 31 in _ext sheet are cells 14 & 15 (col 2,3 of row 3)
    const int cell = ext_sheet ? (14 + static_cast<int>((frame / 20u) % 2u)) : 0;
    SDL_Rect src{(cell % 4) * 128 + 10, (cell / 4) * 128 + 12, 100, 112};
    SDL_Rect dst{x, y, w, h};
    SDL_SetTextureColorMod(tex, 255, 255, 255);
    SDL_RenderCopy(r, tex, &src, &dst);
}

struct EndingStory {
    const char* headline;
    const char* lines[4];
};

const EndingStory& get_ending_story(sf2::core::CharacterId id) {
    static constexpr EndingStory kStories[12] = {
        // Ryu
        { "THE LONE WANDERER", {
            "BEFORE THE TROPHY CEREMONY EVEN BEGINS,",
            "RYU QUIETLY WALKS AWAY INTO THE HORIZON.",
            "VICTORY MEANS NOTHING. THE FIGHT IS ALL,",
            "AND A NEW CHALLENGE ALREADY AWAITS HIM!"
        }},
        // E. Honda
        { "PRIDE OF THE SUMO DOJO", {
            "RETURNING HOME TO HIS TOKYO BATHHOUSE,",
            "HONDA PROVES SUMO IS SECOND TO NONE!",
            "HIS DISCIPLES CHEER AS HE SERVES HUGE",
            "BOWLS OF CHANKONABE TO CELEBRATE!"
        }},
        // Blanka
        { "REUNION IN BRAZIL", {
            "SAMANTHA RECOGNIZES THE ANKLE BRACELET",
            "ON THE GREEN WARRIOR FROM THE JUNGLE.",
            "\"JIMMY! IT IS TRULY YOU, MY SON!\"",
            "TEARS OF JOY END YEARS OF SEPARATION."
        }},
        // Guile
        { "JUSTICE FOR CHARLIE", {
            "M. BISON FALLS TO HIS KNEES IN DEFEAT.",
            "JANE AND AMY RUSH IN TO STOP GUILE:",
            "\"REVENGE WILL NOT BRING CHARLIE BACK.",
            "PLEASE COME HOME WITH US, DADDY!\""
        }},
        // Ken
        { "WEDDING BELLS IN AMERICA", {
            "WITH THE TOURNAMENT CROWN SECURED,",
            "ELIZA RUSHES INTO KEN'S ARMS AT LAST.",
            "\"NO MORE STREET FIGHTS FOR A WHILE...\"",
            "WEDDING BELLS RING FOR THE NEW CHAMP!"
        }},
        // Chun-Li
        { "PEACE AT FATHER'S GRAVE", {
            "CHUN-LI KNEELS BEFORE HER FATHER'S GRAVE",
            "WITH HER INTERPOL CASE FINALLY CLOSED.",
            "\"FATHER, SHADALOO HAS BEEN DESTROYED.",
            "REST IN PEACE... MY NEW LIFE BEGINS!\""
        }},
        // Zangief
        { "HERO OF THE MOTHERLAND", {
            "MUSIC FILLS MOSCOW AS THE PRESIDENT",
            "ARRIVES TO CONGRATULATE THE RED CYCLONE!",
            "TOGETHER THEY DANCE THE COSSACK HOPAK",
            "CELEBRATING TRUE SOVIET WRESTLING MIGHT!"
        }},
        // Dhalsim
        { "RETURN TO ENLIGHTENMENT", {
            "WELCOMED HOME BY HIS WIFE SARI AND",
            "HIS SON DATTA ON ELEPHANT BACK,",
            "DHALSIM VOWS TO LAY HIS FISTS TO REST",
            "AND MEDITATE IN PEACE WITH HIS FAMILY."
        }},
        // Balrog
        { "KING OF LAS VEGAS", {
            "SWIMMING IN MOUNTAINS OF PRIZE MONEY,",
            "BALROG LAUGHS AT SHADALOO'S COLLAPSE.",
            "\"THE CHAMPIONSHIP PURSE IS ALL MINE!",
            "NOBODY IN VEGAS CAN TOUCH ME NOW!\""
        }},
        // Sagat
        { "THE EMPEROR'S VOW", {
            "SAGAT STARES ACROSS THE RUINS OF SIAM,",
            "TOUCHING THE SCAR ACROSS HIS CHEST.",
            "\"THIS CROWN MEANS NOTHING UNTIL I BEAT",
            "RYU IN A TRUE REMATCH WITH MY TIGER SHOT!\""
        }},
        // Vega
        { "ETERNAL NARCISSISM", {
            "ADMIRING HIS REFLECTION IN MADRID,",
            "VEGA TOSSES A RED ROSE TO THE CROWD.",
            "\"BEAUTY AND GRACE ALWAYS TRIUMPH OVER",
            "UGLINESS! MY PERFECTION IS ABSOLUTE!\""
        }},
        // M. Bison
        { "PAX BISONICA", {
            "WITH EVERY WORLD WARRIOR CRUSHED,",
            "PSYCHO POWER ENGULFS THE ENTIRE GLOBE.",
            "\"BOW DOWN BEFORE SHADALOO'S SUPREME",
            "DICTATOR! THE EARTH BELONGS TO ME!\""
        }}
    };
    const uint8_t idx = static_cast<uint8_t>(id);
    return kStories[(idx < 12) ? idx : 0];
}

void draw_cursor_icon(SDL_Renderer* r, SDL_Texture* cursor_tex, uint32_t frame, int x, int y) {
    const int cx = x + (((frame / 10u) % 2u == 0u) ? 0 : 2);
    if (cursor_tex) {
        SDL_Rect dst{cx, y - 3, 16, 14};
        SDL_RenderCopy(r, cursor_tex, nullptr, &dst);
    } else {
        SDL_SetRenderDrawColor(r, 255, 230, 72, 255);
        draw_pixel_text(r, ">", cx, y, 2);
    }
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
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
    if (intro_frame < 110u && menu.capcom_logo) {
        SDL_Rect dst{130, 100, 220, 62};
        SDL_RenderCopy(r, menu.capcom_logo, nullptr, &dst);
    } else if (menu.title_logo) {
        SDL_Rect dst{84, 24, 312, 162};
        SDL_RenderCopy(r, menu.title_logo, nullptr, &dst);
        if ((intro_frame / 16u) % 2u == 0u) {
            SDL_SetRenderDrawColor(r, 255, 212, 52, 255);
            draw_centered_text(r, "PUSH START", 216, 2);
        }
    }
    SDL_RenderPresent(r);
}

void render_title_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t frame,
    int selected_item,
    int turbo_stars,
    bool in_submenu,
    bool submenu_turbo,
    int submenu_cursor
) {
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);

    // Authentic SNES Title Logo: switches to cyan-white TURBO stamp logo when TURBO submenu is active!
    SDL_Texture* logo = (in_submenu && submenu_turbo && menu.title_logo_turbo)
        ? menu.title_logo_turbo
        : menu.title_logo;
    if (logo) {
        SDL_SetTextureColorMod(logo, 255, 255, 255);
        SDL_SetTextureAlphaMod(logo, 255);
        SDL_Rect logo_dst{84, 0, 312, 162};
        SDL_RenderCopy(r, logo, nullptr, &logo_dst);
    } else {
        SDL_SetRenderDrawColor(r, 255, 224, 58, 255);
        draw_centered_text(r, "STREET FIGHTER II TURBO", 42, 4);
        SDL_SetRenderDrawColor(r, 252, 206, 128, 255);
        draw_centered_text(r, "HYPER FIGHTING", 135, 2);
    }

    if (in_submenu) {
        // Exact SNES 2-option Submenu: GAME START / V.S. BATTLE!
        const char* sub_items[2] = {"GAME START", "V.S. BATTLE"};
        for (int i = 0; i < 2; ++i) {
            const int y = 186 + i * 20;
            const bool sel = (i == submenu_cursor);
            if (sel) {
                draw_cursor_icon(r, menu.title_cursor, frame, 166, y);
            }
            SDL_SetRenderDrawColor(r, sel ? 255 : 236, sel ? 226 : 156, sel ? 96 : 44, 255);
            draw_pixel_text(r, sub_items[i], 192, y, 2);
        }
    } else {
        // Exact SNES Mode Menu: TURBO (with Capcom stars!), NORMAL, OPTION (+ bonus WORLD TOUR)
        const char* items[4] = {"TURBO", "NORMAL", "OPTION", "WORLD TOUR"};
        for (int i = 0; i < 4; ++i) {
            const int y = 172 + i * 19;
            const bool sel = (i == selected_item);
            if (sel) {
                draw_cursor_icon(r, menu.title_cursor, frame, 156, y);
            }
            SDL_SetRenderDrawColor(r, sel ? 255 : 236, sel ? 226 : 156, sel ? 96 : 44, 255);
            draw_pixel_text(r, items[i], 182, y, 2);

            if (i == 0) {
                const int max_vis = (turbo_stars > 4) ? 10 : 4;
                for (int s = 0; s < max_vis; ++s) {
                    // Up to 10 stars just like the SNES 10-star Turbo code!
                    const bool gold = (s < turbo_stars);
                    draw_star_colored(
                        r, 240 + s * 11, y, gold,
                        (s >= 4) ? 110 : 255, (s >= 4) ? 235 : 196, (s >= 4) ? 255 : 44
                    );
                }
            }
        }
    }

    SDL_SetRenderDrawColor(r, 210, 172, 58, 255);
    draw_centered_text(r, "@ CAPCOM 1991, 92, 93   ALL RIGHTS RESERVED", 258, 1);

    SDL_RenderPresent(r);
}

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
) {
    // 100% Authentic SNES OPTION MODE: pure black background + dark-grey watermark SF2 Turbo logo!
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);

    if (menu.title_logo) {
        SDL_SetTextureColorMod(menu.title_logo, 90, 92, 102);
        SDL_SetTextureAlphaMod(menu.title_logo, 75);
        SDL_Rect wm{84, 54, 312, 162};
        SDL_RenderCopy(r, menu.title_logo, nullptr, &wm);
        SDL_SetTextureColorMod(menu.title_logo, 255, 255, 255);
        SDL_SetTextureAlphaMod(menu.title_logo, 255);
    }

    SDL_SetRenderDrawColor(r, 255, 206, 48, 255);
    draw_centered_text(r, "OPTION MODE", 12, 3);

    const char* labels[8] = {
        "DIFFICULTY",
        "TURBO SPEED",
        "TIME LIMIT",
        "CONTROL SET",
        "HITBOX VIEW",
        "BGM  TEST",
        "S.E. TEST",
        "EXIT"
    };

    static constexpr const char* kBgmNames[21] = {
        "00 OFF",       "01 RYU",      "02 E.HONDA", "03 BLANKA",  "04 GUILE",
        "05 KEN",       "06 CHUN-LI",  "07 ZANGIEF", "08 DHALSIM", "09 BALROG",
        "0A VEGA",      "0B SAGAT",    "0C M.BISON", "0D BONUS",   "0E SELECT",
        "0F VS SCREEN", "10 OPENING",  "11 VICTORY", "12 CONTINUE","13 PINCH",
        "14 ENDING"
    };
    static constexpr const char* kSeNames[25] = {
        "00 CURSOR",    "01 CONFIRM",   "02 WHIFF",      "03 LIGHT HIT", "04 MED HIT",
        "05 HEAVY HIT", "06 BLOCK",     "07 KNOCKDOWN",  "08 DIZZY",     "09 SPECIAL",
        "0A HADOUKEN",  "0B ROUND 1",   "0C MALE K.O.",  "0D SHORYUKEN", "0E TATSUMAKI",
        "0F SONIC BOOM","10 YOGA FIRE", "11 TIGER!",     "12 YOU WIN!",  "13 YOU LOSE!",
        "14 PERFECT!",  "15 ROUND 2",   "16 FINAL RND",  "17 FEMALE KO", "18 YATTA!"
    };

    for (int i = 0; i < 8; ++i) {
        const int y = 48 + i * 24;
        const bool sel = (i == cursor);
        if (sel) {
            draw_cursor_icon(r, menu.title_cursor, static_cast<uint32_t>(cursor * 10), 48, y);
            SDL_SetRenderDrawColor(r, 255, 232, 92, 255);
        } else {
            SDL_SetRenderDrawColor(r, 232, 152, 42, 255);
        }
        draw_pixel_text(r, labels[i], 72, y, 2);

        if (i == 0) {
            for (int s = 0; s < 8; ++s) {
                draw_star(r, 226 + s * 12, y, s < cpu_difficulty);
            }
        } else if (i == 1) {
            for (int s = 0; s < 10; ++s) {
                draw_star_colored(
                    r, 226 + s * 12, y, s < turbo_stars,
                    (s >= 4) ? 110 : 255, (s >= 4) ? 235 : 202, (s >= 4) ? 255 : 46
                );
            }
        } else if (i == 2) {
            SDL_SetRenderDrawColor(r, 130, 230, 255, 255);
            draw_pixel_text(r, time_limit_on ? "ON  (99 SEC)" : "OFF (INFINITE)", 226, y, 2);
        } else if (i == 3) {
            const char* val = (scheme == sf2::platform::ControlScheme::Classic6Button)
                ? "6-BTN ARCADE" : "4-BTN SIMPLE";
            SDL_SetRenderDrawColor(r, 130, 230, 255, 255);
            draw_pixel_text(r, val, 226, y, 2);
        } else if (i == 4) {
            SDL_SetRenderDrawColor(r, show_hitboxes ? 110 : 185, show_hitboxes ? 245 : 190, 140, 255);
            draw_pixel_text(r, show_hitboxes ? "ON" : "OFF", 226, y, 2);
        } else if (i == 5) {
            const int idx = (bgm_test_idx >= 0 && bgm_test_idx < 21) ? bgm_test_idx : 0;
            SDL_SetRenderDrawColor(r, sel ? 120 : 185, sel ? 245 : 210, 255, 255);
            draw_pixel_text(r, kBgmNames[idx], 226, y, 2);
        } else if (i == 6) {
            const int idx = (se_test_idx >= 0 && se_test_idx < 25) ? se_test_idx : 0;
            SDL_SetRenderDrawColor(r, sel ? 120 : 185, sel ? 245 : 210, 255, 255);
            draw_pixel_text(r, kSeNames[idx], 226, y, 2);
        }
    }

    SDL_SetRenderDrawColor(r, 185, 198, 225, 255);
    draw_centered_text(r, "LEFT/RIGHT: SELECT   X/START: PLAY TEST   O: EXIT", 252, 1);

    SDL_RenderPresent(r);
}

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
) {
    // 100% Authentic SNES HANDICAP / STAGE SELECT Screen (matching vs_handicap_stage_ref.ppm!)
    SDL_SetRenderDrawColor(r, 0, 8, 92, 255);
    SDL_RenderClear(r);

    const auto p1_id = sf2::core::kSelectGridOrder[p1_grid_idx % 12];
    const auto p2_id = sf2::core::kSelectGridOrder[p2_grid_idx % 12];
    const auto st_id = sf2::core::kSelectGridOrder[stage_grid_idx % 12];
    const auto& p1_p = sf2::core::get_fighter_profile(p1_id);
    const auto& p2_p = sf2::core::get_fighter_profile(p2_id);
    const auto& st_p = sf2::core::get_fighter_profile(st_id);

    // Translucent background portraits & VS watermark (exact SNES layout!)
    if (menu.select_portraits) {
        SDL_SetTextureColorMod(menu.select_portraits, 130, 130, 145);
        SDL_SetTextureAlphaMod(menu.select_portraits, 120);
        draw_portrait_cell(r, menu.select_portraits, p1_grid_idx % 12, 34, 42, 112, 112, false);
        draw_portrait_cell(r, menu.select_portraits, p2_grid_idx % 12, 334, 42, 112, 112, true);
        SDL_SetTextureColorMod(menu.select_portraits, 255, 255, 255);
        SDL_SetTextureAlphaMod(menu.select_portraits, 255);
    }
    if (menu.vs_emblem) {
        SDL_SetTextureColorMod(menu.vs_emblem, 140, 120, 120);
        SDL_SetTextureAlphaMod(menu.vs_emblem, 95);
        SDL_Rect vs_wm{196, 152, 88, 88};
        SDL_RenderCopy(r, menu.vs_emblem, nullptr, &vs_wm);
        SDL_SetTextureColorMod(menu.vs_emblem, 255, 255, 255);
        SDL_SetTextureAlphaMod(menu.vs_emblem, 255);
    }

    SDL_SetRenderDrawColor(r, 185, 225, 255, 255);
    draw_centered_text(r, "HANDICAP", 10, 2);

    // 1P & 2P Names + ATTACK LEVEL stars
    SDL_SetRenderDrawColor(r, 72, 224, 255, 255);
    draw_tall_arcade_text(r, "1P", 24, 26, 3);
    SDL_SetRenderDrawColor(r, 255, 186, 42, 255);
    draw_tall_arcade_text(r, p1_p.name, 56, 26, 3);

    SDL_SetRenderDrawColor(r, 255, 92, 68, 255);
    draw_tall_arcade_text(r, "2P", 312, 26, 3);
    SDL_SetRenderDrawColor(r, 255, 186, 42, 255);
    draw_tall_arcade_text(r, p2_p.name, 344, 26, 3);

    SDL_SetRenderDrawColor(r, (setup_cursor == 0) ? 255 : 210, 240, 255, 255);
    draw_pixel_text(r, "ATTACK LEVEL", 28, 56, 2);
    for (int s = 0; s < 7; ++s) {
        draw_star_colored(r, 34 + s * 12, 70, s < p1_handicap, 90, 224, 255);
    }
    if (setup_cursor == 0) {
        draw_cursor_icon(r, menu.title_cursor, frame, 8, 56);
    }

    SDL_SetRenderDrawColor(r, (setup_cursor == 1) ? 255 : 210, 240, 255, 255);
    draw_pixel_text(r, "ATTACK LEVEL", 320, 56, 2);
    for (int s = 0; s < 7; ++s) {
        draw_star_colored(r, 326 + s * 12, 70, s < p2_handicap, 90, 224, 255);
    }
    if (setup_cursor == 1) {
        draw_cursor_icon(r, menu.title_cursor, frame, 300, 56);
    }

    // STAGE SELECT section + 2x6 country flag grid!
    SDL_SetRenderDrawColor(r, (setup_cursor == 2) ? 255 : 235, (setup_cursor == 2) ? 216 : 155, 48, 255);
    draw_centered_text(r, "STAGE SELECT", 96, 2);
    if (setup_cursor == 2) {
        draw_cursor_icon(r, menu.title_cursor, frame, 162, 96);
    }

    char stg_title[40] = {};
    std::snprintf(stg_title, sizeof(stg_title), "%s STAGE", st_p.name);
    SDL_SetRenderDrawColor(r, 255, 198, 46, 255);
    draw_centered_text(r, stg_title, 114, 3);

    for (int idx = 0; idx < 12; ++idx) {
        const int col = idx % 6;
        const int row = idx / 6;
        const int fx = 96 + col * 50;
        const int fy = 152 + row * 48;
        const auto cid = sf2::core::kSelectGridOrder[idx];
        const auto& cp = sf2::core::get_fighter_profile(cid);
        draw_mini_flag(r, cid, fx, fy, 28, 18);

        if (idx == stage_grid_idx) {
            if (((frame / 6u) % 2u) == 0u || setup_cursor != 2) {
                SDL_SetRenderDrawColor(r, 255, 232, 64, 255);
                SDL_Rect hi{fx - 2, fy - 2, 32, 22};
                SDL_RenderDrawRect(r, &hi);
            }
            SDL_SetRenderDrawColor(r, 255, 80, 68, 255);
        } else {
            SDL_SetRenderDrawColor(r, 175, 185, 205, 255);
        }
        const int cw = measure_pixel_text(cp.country, 1);
        draw_pixel_text(r, cp.country, fx + 14 - cw / 2, fy + 22, 1);
    }

    SDL_SetRenderDrawColor(r, 190, 215, 245, 255);
    draw_centered_text(r, "SELECT/UP/DOWN: SECTION   START/X: FIGHT!", 254, 1);

    SDL_RenderPresent(r);
}

void render_map_travel_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t frame,
    sf2::core::CharacterId from_char,
    sf2::core::CharacterId to_char,
    int arcade_stage,
    int progress_pct,
    int bonus_kind
) {
    SDL_SetRenderDrawColor(r, 0, 0, 128, 255);
    SDL_RenderClear(r);

    const auto& from_p = sf2::core::get_fighter_profile(from_char);
    const auto& to_p = sf2::core::get_fighter_profile(to_char);

    char hdr[48] = {};
    if (bonus_kind > 0) {
        std::snprintf(hdr, sizeof(hdr), "BONUS STAGE %d!", bonus_kind);
    } else {
        std::snprintf(hdr, sizeof(hdr), "NEXT STAGE %d  -  %s", arcade_stage, to_p.country);
    }
    SDL_SetRenderDrawColor(r, 255, 222, 48, 255);
    draw_centered_text(r, hdr, 7, 2);

    draw_world_map(r, menu.world_map);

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

    if ((frame / 8u) % 2u == 0u) {
        SDL_SetRenderDrawColor(r, 255, 225, 55, 255);
        SDL_Rect dest{to_p.map_x - 10, to_p.map_y - 8, 20, 16};
        SDL_RenderDrawRect(r, &dest);
    }

    if (bonus_kind == 1) {
        SDL_SetRenderDrawColor(r, 255, 232, 72, 255);
        draw_centered_text(r, "DESTROY THE CAR!", 168, 3);
    } else if (bonus_kind == 2) {
        SDL_SetRenderDrawColor(r, 255, 232, 72, 255);
        draw_centered_text(r, "BREAK THE BARRELS!", 168, 3);
    } else if (bonus_kind == 3) {
        SDL_SetRenderDrawColor(r, 255, 232, 72, 255);
        draw_centered_text(r, "SMASH THE DRUMS!", 168, 3);
    } else {
        char sub[48] = {};
        std::snprintf(sub, sizeof(sub), "NEXT OPPONENT: %s", to_p.name);
        SDL_SetRenderDrawColor(r, 245, 248, 255, 255);
        draw_centered_text(r, sub, 168, 3);
        SDL_SetRenderDrawColor(r, 155, 215, 255, 255);
        draw_centered_text(r, to_p.country, 210, 2);
    }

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
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);

    const auto win_id = sf2::core::kSelectGridOrder[winner_grid_idx % 12];
    const auto& win_p = sf2::core::get_fighter_profile(win_id);

    char sc_buf[28] = {};
    std::snprintf(sc_buf, sizeof(sc_buf), "1P  %06u", static_cast<unsigned>(score));
    SDL_SetRenderDrawColor(r, 255, 196, 48, 255);
    draw_pixel_text(r, sc_buf, 20, 10, 2);

    if (perfect) {
        SDL_SetRenderDrawColor(r, 255, 210, 48, 255);
        draw_centered_text(r, "PERFECT!", 10, 2);
    }

    if ((frame / 18u) % 2u == 0u) {
        SDL_SetRenderDrawColor(r, 255, 196, 48, 255);
        draw_pixel_text(r, "PUSH START", 384, 10, 2);
    }

    const int wg = winner_grid_idx % 12;
    const int lg = loser_grid_idx % 12;

    if (menu.select_portraits) {
        SDL_Rect wsrc{(wg % 6) * 64, (wg / 6) * 64, 64, 64};
        SDL_Rect wdst{68, 44, 128, 128};
        SDL_SetTextureColorMod(menu.select_portraits, 255, 255, 255);
        SDL_RenderCopyEx(r, menu.select_portraits, &wsrc, &wdst, 0.0, nullptr, SDL_FLIP_NONE);
    }

    SDL_Texture* loser_tex = menu.beaten_portraits ? menu.beaten_portraits : menu.select_portraits;
    if (loser_tex) {
        SDL_Rect lsrc{(lg % 6) * 64, (lg / 6) * 64, 64, 64};
        SDL_Rect ldst{284, 44, 128, 128};
        SDL_SetTextureColorMod(loser_tex, 255, 255, 255);
        SDL_RenderCopyEx(r, loser_tex, &lsrc, &ldst, 0.0, nullptr, SDL_FLIP_HORIZONTAL);
    }

    SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
    const char* q = win_p.win_quote;
    const int max_w = 432;
    if (measure_pixel_text(q, 2) <= max_w) {
        draw_centered_text(r, q, 202, 2);
    } else {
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
        draw_centered_text(r, line1, 194, 2);
        draw_centered_text(r, line2, 214, 2);
    }

    SDL_RenderPresent(r);
}

void render_ending_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t frame,
    sf2::core::CharacterId champ_char,
    uint32_t final_score,
    SDL_Texture* champ_sheet,
    SDL_Texture* champ_ext_sheet
) {
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);

    const auto& p = sf2::core::get_fighter_profile(champ_char);
    const EndingStory& story = get_ending_story(champ_char);

    // Phase 1 (0..540 = 9s): Character's Individual SF2 Turbo Story Ending + Live Win Pose!
    if (frame < 540u) {
        SDL_SetRenderDrawColor(r, 255, 206, 48, 255);
        draw_centered_text(r, story.headline, 12, 3);

        // Portrait + Live Win Pose side-by-side in cinematic frame
        int grid_idx = 0;
        for (int i = 0; i < 12; ++i) {
            if (sf2::core::kSelectGridOrder[i] == champ_char) { grid_idx = i; break; }
        }
        if (menu.select_portraits) {
            draw_portrait_cell(r, menu.select_portraits, grid_idx, 108, 48, 96, 96, false);
        }
        draw_fighter_win_preview(r, champ_sheet, champ_ext_sheet, frame, 266, 40, 104, 112);

        // Typewriter reveal of the 4 story lines!
        const int visible_lines = static_cast<int>(frame / 55u) + 1;
        SDL_SetRenderDrawColor(r, 245, 248, 255, 255);
        for (int ln = 0; ln < 4 && ln < visible_lines; ++ln) {
            draw_centered_text(r, story.lines[ln], 164 + ln * 18, 2);
        }
    } else {
        // Phase 2 (540+): Classic Capcom Staff Roll & Final Champion Score!
        SDL_SetRenderDrawColor(r, 255, 212, 48, 255);
        draw_centered_text(r, "CONGRATULATIONS!", 16, 3);

        char champ_line[48] = {};
        std::snprintf(champ_line, sizeof(champ_line), "MASTER FIGHTER: %s", p.name);
        SDL_SetRenderDrawColor(r, 115, 232, 255, 255);
        draw_centered_text(r, champ_line, 48, 2);

        draw_fighter_win_preview(r, champ_sheet, champ_ext_sheet, frame, 188, 66, 104, 112);

        static constexpr const char* kCredits[5] = {
            "ORIGINAL GAME: CAPCOM 1991, 1992, 1993",
            "STREET FIGHTER II TURBO HYPER FIGHTING",
            "PSP NATIVE C++17 / SDL2 / PSPDEV ENGINE",
            "60 HZ DETERMINISTIC FIXED-POINT CORE",
            "THANK YOU FOR PLAYING!"
        };
        for (int c = 0; c < 5; ++c) {
            SDL_SetRenderDrawColor(r, (c == 4) ? 255 : 220, (c == 4) ? 215 : 228, (c == 4) ? 65 : 245, 255);
            draw_centered_text(r, kCredits[c], 184 + c * 12, 1);
        }

        char sc_buf[36] = {};
        std::snprintf(sc_buf, sizeof(sc_buf), "FINAL SCORE  %07u", static_cast<unsigned>(final_score));
        SDL_SetRenderDrawColor(r, 255, 206, 48, 255);
        draw_centered_text(r, sc_buf, 250, 2);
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
    SDL_SetRenderDrawColor(r, 0, 0, 128, 255);
    SDL_RenderClear(r);

    SDL_SetRenderDrawColor(r, 255, 202, 42, 255);
    draw_centered_text(r, "PLAYER  SELECT", 3, 3);

    draw_world_map(r, menu.world_map);

    const sf2::core::CharacterId p1_id = sf2::core::kSelectGridOrder[p1_grid_idx];
    const sf2::core::CharacterId p2_id = sf2::core::kSelectGridOrder[p2_grid_idx];
    const sf2::core::FighterProfile& p1_prof = sf2::core::get_fighter_profile(p1_id);
    const sf2::core::FighterProfile& p2_prof = sf2::core::get_fighter_profile(p2_id);

    if ((frame / 8u) % 2u == 0u) {
        const sf2::core::FighterProfile& active_p = picking_p2 ? p2_prof : p1_prof;
        SDL_SetRenderDrawColor(r, 255, picking_p2 ? 65 : 230, picking_p2 ? 65 : 48, 255);
        SDL_Rect pin{active_p.map_x - 13, active_p.map_y - 10, 26, 20};
        SDL_RenderDrawRect(r, &pin);
        SDL_Rect pin2{active_p.map_x - 12, active_p.map_y - 9, 24, 18};
        SDL_RenderDrawRect(r, &pin2);
    }

    // Left 1P Portrait Panel
    SDL_Rect p1_panel{8, 144, 102, 118};
    SDL_SetRenderDrawColor(r, 10, 22, 72, 255);
    SDL_RenderFillRect(r, &p1_panel);
    draw_portrait_cell(r, menu.select_portraits, p1_grid_idx, 11, 147, 96, 90, false);
    SDL_SetRenderDrawColor(r, 70, 195, 255, 255);
    SDL_RenderDrawRect(r, &p1_panel);
    SDL_SetRenderDrawColor(r, 255, 214, 52, 255);
    draw_pixel_text(r, p1_prof.name, 14, 240, 2);
    SDL_SetRenderDrawColor(r, 165, 205, 248, 255);
    draw_pixel_text(r, p1_prof.country, 14, 252, 1);

    // Right 2P/CPU Portrait Panel
    SDL_Rect p2_panel{sf2::core::kViewportWidth - 110, 144, 102, 118};
    SDL_SetRenderDrawColor(r, 10, 22, 72, 255);
    SDL_RenderFillRect(r, &p2_panel);
    draw_portrait_cell(r, menu.select_portraits, p2_grid_idx, sf2::core::kViewportWidth - 107, 147, 96, 90, true);
    SDL_SetRenderDrawColor(r, 255, 75, 75, 255);
    SDL_RenderDrawRect(r, &p2_panel);
    SDL_SetRenderDrawColor(r, 255, 214, 52, 255);
    const int p2nw = measure_pixel_text(p2_prof.name, 2);
    draw_pixel_text(r, p2_prof.name, sf2::core::kViewportWidth - 14 - p2nw, 240, 2);
    SDL_SetRenderDrawColor(r, 245, 175, 175, 255);
    const int p2cw = measure_pixel_text(p2_prof.country, 1);
    draw_pixel_text(r, p2_prof.country, sf2::core::kViewportWidth - 14 - p2cw, 252, 1);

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

        if (idx == p1_grid_idx) {
            const bool blink = !picking_p2 && ((frame / 7u) % 2u == 0u);
            SDL_SetRenderDrawColor(r, blink ? 220 : 60, blink ? 250 : 210, 255, 255);
            SDL_Rect b1{x - 2, y - 2, kCellW + 4, kCellH + 4};
            SDL_RenderDrawRect(r, &b1);
            SDL_Rect b2{x - 1, y - 1, kCellW + 2, kCellH + 2};
            SDL_RenderDrawRect(r, &b2);
            draw_pixel_text(r, "1P", x + 2, y - 8, 1);
        }

        if (idx == p2_grid_idx && (!vs_cpu || picking_p2)) {
            const bool blink = picking_p2 && ((frame / 7u) % 2u == 0u);
            SDL_SetRenderDrawColor(r, 255, blink ? 175 : 58, blink ? 160 : 58, 255);
            SDL_Rect b1{x - 3, y - 3, kCellW + 6, kCellH + 6};
            SDL_RenderDrawRect(r, &b1);
            draw_pixel_text(r, vs_cpu ? "CPU" : "2P", x + kCellW - 14, y + kCellH + 2, 1);
        }
    }

    SDL_SetRenderDrawColor(r, 175, 210, 250, 255);
    draw_centered_text(r, "X: ORIGINAL COLOR   START: TURBO P2 COLOR", 262, 1);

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
    SDL_SetRenderDrawColor(r, 0, 8, 86, 255);
    SDL_RenderClear(r);

    for (int i = 0; i < 14; ++i) {
        const int y = static_cast<int>(((i * 21 + frame * 4) % sf2::core::kViewportHeight));
        SDL_SetRenderDrawColor(r, 24, 58, 158, 200);
        SDL_RenderDrawLine(r, 0, y, sf2::core::kViewportWidth, y);
    }

    const sf2::core::CharacterId p1_char = sf2::core::kSelectGridOrder[p1_grid_idx];
    const sf2::core::CharacterId p2_char = sf2::core::kSelectGridOrder[p2_grid_idx];
    const sf2::core::FighterProfile& p1 = sf2::core::get_fighter_profile(p1_char);
    const sf2::core::FighterProfile& p2 = sf2::core::get_fighter_profile(p2_char);

    SDL_Rect f1{26, 30, 148, 148};
    SDL_Rect f2{sf2::core::kViewportWidth - 174, 30, 148, 148};
    draw_portrait_cell(r, menu.select_portraits, p1_grid_idx, f1.x, f1.y, f1.w, f1.h, false);
    draw_portrait_cell(r, menu.select_portraits, p2_grid_idx, f2.x, f2.y, f2.w, f2.h, true);
    SDL_SetRenderDrawColor(r, 245, 245, 250, 255);
    SDL_RenderDrawRect(r, &f1);
    SDL_RenderDrawRect(r, &f2);

    if (menu.vs_emblem) {
        SDL_Rect vs_dst{(sf2::core::kViewportWidth - 96) / 2, 74, 96, 96};
        SDL_RenderCopy(r, menu.vs_emblem, nullptr, &vs_dst);
    } else {
        SDL_SetRenderDrawColor(r, 255, 220, 46, 255);
        draw_centered_text(r, "VS", 95, 7);
    }

    draw_mini_flag(r, p1_char, 26, 194, 22, 14);
    SDL_SetRenderDrawColor(r, 255, 208, 48, 255);
    draw_pixel_text(r, p1.name, 54, 190, 3);

    const int p2w = measure_pixel_text(p2.name, 3);
    draw_pixel_text(r, p2.name, sf2::core::kViewportWidth - 54 - p2w, 190, 3);
    draw_mini_flag(r, p2_char, sf2::core::kViewportWidth - 48, 194, 22, 14);

    char stage_buf[36] = {};
    if (vs_cpu && arcade_stage > 0) {
        std::snprintf(stage_buf, sizeof(stage_buf), "STAGE %d  -  %s", arcade_stage, p2.country);
    } else {
        std::snprintf(stage_buf, sizeof(stage_buf), "BATTLE IN %s", p2.country);
    }
    SDL_SetRenderDrawColor(r, 150, 230, 255, 255);
    draw_centered_text(r, stage_buf, 242, 2);

    SDL_RenderPresent(r);
}

void render_continue_screen(
    SDL_Renderer* r,
    const MenuAssets& menu,
    uint32_t frame,
    int countdown_seconds,
    int player_grid_idx
) {
    // 100% Authentic SNES CONTINUE? Screen: pure black background + giant real Capcom bruised portrait!
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);

    const int pg = (player_grid_idx >= 0) ? (player_grid_idx % 12) : 0;
    const auto cid = sf2::core::kSelectGridOrder[pg];
    const auto& p = sf2::core::get_fighter_profile(cid);

    SDL_SetRenderDrawColor(r, 255, 198, 44, 255);
    draw_centered_text(r, "CONTINUE?", 18, 4);

    SDL_Texture* beaten = menu.beaten_portraits ? menu.beaten_portraits : menu.select_portraits;
    if (beaten) {
        SDL_SetTextureColorMod(beaten, 255, 255, 255);
        draw_portrait_cell(r, beaten, pg, 92, 66, 128, 128, false);
    }

    char num[12] = {};
    std::snprintf(num, sizeof(num), "%d", (countdown_seconds < 0) ? 0 : countdown_seconds);
    SDL_SetRenderDrawColor(r, 255, (countdown_seconds <= 3) ? 82 : 210, 48, 255);
    draw_tall_arcade_text(r, num, 294, 88, 11);

    SDL_SetRenderDrawColor(r, 240, 175, 48, 255);
    draw_pixel_text(r, p.name, 120, 204, 2);

    if ((frame / 16u) % 2u == 0u) {
        SDL_SetRenderDrawColor(r, 255, 232, 92, 255);
        draw_centered_text(r, "PUSH START TO CONTINUE", 238, 2);
    }

    SDL_RenderPresent(r);
}

void render_bonus_stage_frame(
    SDL_Renderer* r,
    const MatchAssets& assets,
    const sf2::core::GameState& state,
    const BonusStageView& bonus,
    bool show_hitboxes
) {
    const int cam_x = sf2::core::to_px(state.camera_x);

    // 1. Bonus Stage Background
    SDL_Texture* stg = assets.stage;
    if (assets.stage_b && ((state.frame / 16u) % 2u == 1u)) {
        stg = assets.stage_b;
    }
    if (stg) {
        const int cam_delta = cam_x - (sf2::core::kStageWidth - sf2::core::kViewportWidth) / 2;
        SDL_Rect sky_src{0, 0, 480, 272};
        SDL_Rect sky_dst{-cam_delta / 3 - 56, 0, sf2::core::kViewportWidth + 112, 272};
        SDL_RenderCopy(r, stg, &sky_src, &sky_dst);
    } else {
        SDL_SetRenderDrawColor(r, 22, 30, 52, 255);
        SDL_RenderClear(r);
    }

    const int ground_y = sf2::core::to_px(sf2::core::kGroundY);

    // 2. Real Bonus Stage Props (Car with 3 real SNES damage states, Falling Barrels, Flaming Drums)
    if (bonus.kind == 1) {
        const int cx = bonus.car_x - cam_x;
        if (assets.bonus_props) {
            SDL_Rect csrc{0, 0, 128, 72};
            if (bonus.car_damage_stage == 1) {
                csrc = SDL_Rect{128, 0, 128, 72};
            } else if (bonus.car_damage_stage >= 2) {
                csrc = SDL_Rect{0, 72, 128, 72};
            }
            const int shake = (state.spark_timer > 6) ? (((state.frame % 2u) == 0u) ? -3 : 3) : 0;
            SDL_Rect cdst{cx - 76 + shake, ground_y - 74, 152, 82};
            SDL_RenderCopy(r, assets.bonus_props, &csrc, &cdst);
        }
    } else {
        for (int b = 0; b < 4; ++b) {
            if (!bonus.barrels[b].active) continue;
            const int bx = bonus.barrels[b].x - cam_x;
            const int by = bonus.barrels[b].y;
            if (assets.bonus_props) {
                SDL_Rect bsrc = (bonus.kind == 3)
                    ? SDL_Rect{176, 72, 48, 56}
                    : SDL_Rect{128, 72, 48, 48};
                SDL_Rect bdst{bx - 22, by - 44, 44, (bonus.kind == 3) ? 50 : 44};
                const SDL_RendererFlip fl = (((state.frame / 5u) + static_cast<uint32_t>(b)) % 2u == 0u)
                    ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;
                SDL_RenderCopyEx(r, assets.bonus_props, &bsrc, &bdst, 0.0, nullptr, fl);
            }
        }
    }

    // 3. P1 Floor Shadow + P1 Fighter Sprite + Projectiles + Hitsparks!
    const auto& f = state.fighters[0];
    const int fx = sf2::core::to_px(f.x) - cam_x;
    const int fy = sf2::core::to_px(f.y);
    if (assets.fx_atlas) {
        SDL_Rect sh_src{128, 96, 64, 32};
        SDL_Rect sh_dst{fx - 32, ground_y - 14, 64, 24};
        SDL_SetTextureAlphaMod(assets.fx_atlas, 185);
        SDL_RenderCopy(r, assets.fx_atlas, &sh_src, &sh_dst);
        SDL_SetTextureAlphaMod(assets.fx_atlas, 255);
    }

    if (assets.fighters[0]) {
        const bool has_ext = (assets.fighters_ext[0] != nullptr);
        int idx = 0;
        if (bonus.completed && has_ext) {
            idx = 30 + static_cast<int>((state.frame / 16u) % 2u);
        } else if (f.action == sf2::core::FighterAction::Jump) {
            idx = (has_ext && f.vy > 0) ? 24 : 5;
        } else if (f.action == sf2::core::FighterAction::Crouch) {
            idx = 4;
        } else if (f.action == sf2::core::FighterAction::WalkForward ||
                   f.action == sf2::core::FighterAction::WalkBack) {
            idx = ((f.action_frame / 8u) % 2u == 0u) ? 2 : 3;
        } else if (f.action == sf2::core::FighterAction::Attack) {
            const auto& m = sf2::core::get_move_def(f.current_move);
            const bool act = (f.action_frame >= m.startup_frames);
            if (f.current_move == sf2::core::MoveId::Shoryuken || f.current_move == sf2::core::MoveId::FlashKick) idx = act ? 14 : 4;
            else if (f.current_move == sf2::core::MoveId::Tatsumaki || f.current_move == sf2::core::MoveId::RollingAttack || f.current_move == sf2::core::MoveId::PsychoCrusher) idx = 15;
            else if (f.current_move == sf2::core::MoveId::StandKick || f.current_move == sf2::core::MoveId::JumpKick) idx = act ? (has_ext && f.move_strength == 2 ? 19 : 13) : 6;
            else if (f.current_move == sf2::core::MoveId::CrouchKick) idx = act ? 8 : 4;
            else if (f.current_move == sf2::core::MoveId::Hadouken || f.current_move == sf2::core::MoveId::SonicBoom || f.current_move == sf2::core::MoveId::YogaFire || f.current_move == sf2::core::MoveId::TigerShot || f.current_move == sf2::core::MoveId::Kikoken) idx = act ? 9 : 6;
            else idx = act ? (has_ext && f.move_strength == 2 ? 17 : 7) : 6;
        } else {
            idx = ((f.action_frame / 18u) % 2u == 0u) ? 0 : 1;
        }

        SDL_Texture* sheet = assets.fighters[0];
        if (idx >= 16 && assets.fighters_ext[0]) {
            sheet = assets.fighters_ext[0];
            idx -= 16;
        } else if (idx >= 16) {
            idx = 0;
        }
        const bool flip_left = (f.facing < 0);
        SDL_Rect fsrc{(idx % 4) * 128, (idx / 4) * 128, 128, 128};
        SDL_Rect fdst{fx - (flip_left ? 80 : 48), fy - 120, 128, 128};
        SDL_SetTextureColorMod(sheet, 255, 255, 255);
        SDL_RenderCopyEx(r, sheet, &fsrc, &fdst, 0.0, nullptr, flip_left ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    }

    // Projectiles & Hitsparks
    if (assets.fx_atlas) {
        SDL_SetTextureColorMod(assets.fx_atlas, 255, 255, 255);
        for (uint8_t i = 0; i < sf2::core::kMaxProjectiles; ++i) {
            const auto& p = state.projectiles[i];
            if (!p.active) continue;
            const int px = sf2::core::to_px(p.x) - cam_x;
            const int py = sf2::core::to_px(p.y);
            const int fidx = static_cast<int>((state.frame / 3u) % 2u);
            SDL_Rect psrc{fidx * 64, 0, 64, 48};
            SDL_Rect pdst{px - 20, py - 15, 64, 48};
            SDL_RenderCopyEx(r, assets.fx_atlas, &psrc, &pdst, 0.0, nullptr, (p.vx < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
        }
        if (state.spark_timer > 0) {
            const int sx = sf2::core::to_px(state.spark_x) - cam_x;
            const int sy = sf2::core::to_px(state.spark_y);
            SDL_Rect ssrc{(state.spark_timer > 5) ? 64 : 96, 144, 32, 32};
            SDL_Rect sdst{sx - 18, sy - 18, 36, 36};
            SDL_RenderCopy(r, assets.fx_atlas, &ssrc, &sdst);
        }
    }

    // 4. Bonus Stage HUD
    char sc[24] = {};
    std::snprintf(sc, sizeof(sc), "1P  %06u", static_cast<unsigned>(state.score[0]));
    SDL_SetRenderDrawColor(r, 248, 182, 42, 255);
    draw_pixel_text(r, sc, 24, 6, 2);

    const char* title = (bonus.kind == 1) ? "BONUS: DESTROY CAR"
                      : ((bonus.kind == 2) ? "BONUS: BARRELS" : "BONUS: FLAME DRUMS");
    draw_centered_text(r, title, 6, 2);

    char tgt[24] = {};
    std::snprintf(tgt, sizeof(tgt), "LEFT: %02d", bonus.targets_left);
    SDL_SetRenderDrawColor(r, 125, 235, 255, 255);
    draw_pixel_text(r, tgt, 372, 6, 2);

    const int sec = (bonus.timer_frames + 59) / 60;
    if (assets.hud_atlas) {
        const int csec = (sec > 99) ? 99 : ((sec < 0) ? 0 : sec);
        SDL_Rect t10{ (csec / 10) * 8, 16, 8, 16 };
        SDL_Rect t1 { (csec % 10) * 8, 16, 8, 16 };
        SDL_Rect d10{ sf2::core::kViewportWidth / 2 - 12, 18, 12, 20 };
        SDL_Rect d1 { sf2::core::kViewportWidth / 2,      18, 12, 20 };
        SDL_RenderCopy(r, assets.hud_atlas, &t10, &d10);
        SDL_RenderCopy(r, assets.hud_atlas, &t1,  &d1);
    }

    if (bonus.completed) {
        SDL_SetRenderDrawColor(r, 255, 212, 48, 255);
        draw_centered_text(r, "PERFECT!  +30000", 88, 4);
    } else if (bonus.timer_frames <= 0) {
        SDL_SetRenderDrawColor(r, 255, 198, 48, 255);
        draw_centered_text(r, "TIME OVER", 88, 4);
    }

    (void)show_hitboxes;
    SDL_RenderPresent(r);
}

}  // namespace sf2::render
