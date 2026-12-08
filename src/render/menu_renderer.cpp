#include "render/menu_renderer.h"

#include "core/game_state.h"

#include <cstdint>

namespace sf2::render {

namespace {

// Compact 3x5 bitmap glyphs (MSB = top-left, 15 bits per glyph).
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
        case '/': return 0b001'001'010'100'100;
        case '>': return 0b100'010'001'010'100;
        default:  return 0;
    }
}

void draw_centered_text(SDL_Renderer* r, const char* text, int y, int scale) {
    const int w = measure_pixel_text(text, scale);
    draw_pixel_text(r, text, (sf2::core::kViewportWidth - w) / 2, y, scale);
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
    bool turbo_speed
) {
    // Classic dark blue-to-crimson arcade backdrop
    for (int y = 0; y < sf2::core::kViewportHeight; y += 4) {
        const uint8_t red = static_cast<uint8_t>(18 + (y * 38) / sf2::core::kViewportHeight);
        const uint8_t grn = static_cast<uint8_t>(14 + (y * 12) / sf2::core::kViewportHeight);
        const uint8_t blu = static_cast<uint8_t>(48 - (y * 20) / sf2::core::kViewportHeight);
        SDL_SetRenderDrawColor(r, red, grn, blu, 255);
        SDL_Rect strip{0, y, sf2::core::kViewportWidth, 4};
        SDL_RenderFillRect(r, &strip);
    }

    // Logo shadow + gold/orange gradient bars
    SDL_SetRenderDrawColor(r, 15, 10, 22, 230);
    draw_centered_text(r, "STREET FIGHTER II", 36, 5);
    SDL_SetRenderDrawColor(r, 250, 195, 38, 255);
    draw_centered_text(r, "STREET FIGHTER II", 33, 5);

    SDL_SetRenderDrawColor(r, 20, 10, 24, 230);
    draw_centered_text(r, "TURBO PSP", 74, 4);
    SDL_SetRenderDrawColor(r, 245, 72, 48, 255);
    draw_centered_text(r, "TURBO PSP", 71, 4);

    // Menu options
    const char* items[3] = {
        "ARCADE 1P VS CPU",
        "TRAINING / VERSUS",
        turbo_speed ? "SPEED: TURBO 72HZ" : "SPEED: NORMAL 60HZ"
    };

    for (int i = 0; i < 3; ++i) {
        const int y = 132 + i * 28;
        const bool sel = (i == selected_item);
        if (sel) {
            SDL_SetRenderDrawColor(r, 235, 185, 38, 60);
            SDL_Rect hi{96, y - 4, sf2::core::kViewportWidth - 192, 20};
            SDL_RenderFillRect(r, &hi);
            SDL_SetRenderDrawColor(r, 255, 225, 70, 255);
            draw_pixel_text(r, ">", 104, y, 2);
        } else {
            SDL_SetRenderDrawColor(r, 195, 205, 225, 255);
        }
        draw_centered_text(r, items[i], y, 2);
    }

    // Blinking prompt
    if ((frame / 24u) % 2u == 0) {
        SDL_SetRenderDrawColor(r, 130, 220, 255, 255);
        draw_centered_text(r, "PRESS X OR START", 232, 2);
    }

    SDL_RenderPresent(r);
}

void render_char_select_screen(
    SDL_Renderer* r,
    uint32_t frame,
    sf2::core::CharacterId p1_char,
    sf2::core::CharacterId p2_char,
    bool picking_p2,
    bool vs_cpu
) {
    SDL_SetRenderDrawColor(r, 16, 26, 52, 255);
    SDL_RenderClear(r);

    // Header
    SDL_SetRenderDrawColor(r, 255, 215, 55, 255);
    draw_centered_text(r, "PLAYER SELECT", 18, 3);

    // 4 fighter cards across center
    struct CardStyle {
        const char* name;
        const char* tag;
        uint8_t cr, cg, cb;
    };
    constexpr CardStyle kCards[4] = {
        {"RYU",     "SHOTO",  230, 234, 244},
        {"KEN",     "SHOTO",  215, 52,  56},
        {"GUILE",   "CHARGE", 76,  148, 72},
        {"CHUN-LI", "MASH",   56,  126, 224},
    };

    constexpr int kCardW = 96;
    constexpr int kCardH = 104;
    constexpr int kGap = 14;
    constexpr int kStartX = (sf2::core::kViewportWidth - (4 * kCardW + 3 * kGap)) / 2;
    constexpr int kStartY = 66;

    for (int i = 0; i < 4; ++i) {
        const int x = kStartX + i * (kCardW + kGap);
        SDL_Rect box{x, kStartY, kCardW, kCardH};

        // Card fill
        SDL_SetRenderDrawColor(r, 28, 38, 66, 255);
        SDL_RenderFillRect(r, &box);

        // Character emblem strip
        SDL_Rect emblem{x + 8, kStartY + 10, kCardW - 16, 44};
        SDL_SetRenderDrawColor(r, kCards[i].cr, kCards[i].cg, kCards[i].cb, 255);
        SDL_RenderFillRect(r, &emblem);

        // Name & archetype
        SDL_SetRenderDrawColor(r, 245, 248, 255, 255);
        const int nw = measure_pixel_text(kCards[i].name, 2);
        draw_pixel_text(r, kCards[i].name, x + (kCardW - nw) / 2, kStartY + 64, 2);

        SDL_SetRenderDrawColor(r, 175, 195, 230, 255);
        const int tw = measure_pixel_text(kCards[i].tag, 1);
        draw_pixel_text(r, kCards[i].tag, x + (kCardW - tw) / 2, kStartY + 86, 1);

        // Border
        SDL_SetRenderDrawColor(r, 90, 110, 150, 255);
        SDL_RenderDrawRect(r, &box);

        // P1 cursor (blue)
        if (static_cast<int>(p1_char) == i) {
            const bool blink = !picking_p2 && ((frame / 12u) % 2u == 0);
            SDL_SetRenderDrawColor(r, blink ? 110 : 50, blink ? 210 : 155, 255, 255);
            SDL_Rect b1{x - 3, kStartY - 3, kCardW + 6, kCardH + 6};
            SDL_RenderDrawRect(r, &b1);
            SDL_Rect b2{x - 2, kStartY - 2, kCardW + 4, kCardH + 4};
            SDL_RenderDrawRect(r, &b2);
            draw_pixel_text(r, "1P", x + 4, kStartY - 16, 2);
        }

        // P2 / CPU cursor (red)
        if (static_cast<int>(p2_char) == i) {
            const bool blink = picking_p2 && ((frame / 12u) % 2u == 0);
            SDL_SetRenderDrawColor(r, 255, blink ? 120 : 68, blink ? 120 : 68, 255);
            SDL_Rect b1{x - 5, kStartY - 5, kCardW + 10, kCardH + 10};
            SDL_RenderDrawRect(r, &b1);
            draw_pixel_text(r, vs_cpu ? "CPU" : "2P", x + kCardW - 26, kStartY + kCardH + 8, 2);
        }
    }

    // Status & controls hint
    SDL_SetRenderDrawColor(r, 245, 235, 140, 255);
    if (!picking_p2) {
        draw_centered_text(r, "CHOOSE 1P FIGHTER", 204, 2);
    } else {
        draw_centered_text(r, vs_cpu ? "CHOOSE CPU OPPONENT" : "CHOOSE 2P FIGHTER", 204, 2);
    }

    SDL_SetRenderDrawColor(r, 165, 185, 215, 255);
    draw_centered_text(r, "X: CONFIRM   O: BACK", 236, 2);

    SDL_RenderPresent(r);
}

}  // namespace sf2::render
