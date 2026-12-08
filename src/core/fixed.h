#pragma once

#include <cstdint>

namespace sf2::core {

// 24.8 fixed-point: 1 pixel = 256 subpixels (zero floating-point in simulation).
using Fixed = int32_t;

inline constexpr int kFixedShift = 8;
inline constexpr Fixed kFixedOne = 1 << kFixedShift;

constexpr Fixed to_fixed(int32_t px) {
    return px * kFixedOne;
}

constexpr int32_t to_px(Fixed value) {
    return value >> kFixedShift;
}

constexpr Fixed fixed_from_fraction(int32_t num, int32_t den) {
    return (num * kFixedOne) / den;
}

struct Vec2 {
    Fixed x = 0;
    Fixed y = 0;
};

struct Rect {
    Fixed x = 0;
    Fixed y = 0;
    Fixed w = 0;
    Fixed h = 0;
};

constexpr bool rect_intersects(const Rect& a, const Rect& b) {
    return a.x < (b.x + b.w) &&
           (a.x + a.w) > b.x &&
           a.y < (b.y + b.h) &&
           (a.y + a.h) > b.y;
}

// Builds a world-space box relative to fighter origin (center X, feet Y).
// off_x extends forward (mirrored when facing == -1); off_y extends upward from feet.
constexpr Rect make_box_relative(
    Fixed origin_x,
    Fixed origin_y,
    int8_t facing,
    int16_t off_x,
    int16_t off_y,
    int16_t w,
    int16_t h
) {
    const Fixed fx = (facing >= 0)
        ? (origin_x + to_fixed(off_x))
        : (origin_x - to_fixed(off_x + w));
    const Fixed fy = origin_y - to_fixed(off_y + h);
    return Rect{fx, fy, to_fixed(w), to_fixed(h)};
}

}  // namespace sf2::core
