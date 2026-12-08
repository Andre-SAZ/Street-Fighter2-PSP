#pragma once

#include <SDL2/SDL.h>

namespace sf2::platform {

inline constexpr int kLogicalWidth = 480;
inline constexpr int kLogicalHeight = 272;

struct VideoContext {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
};

bool video_init(VideoContext& ctx, const char* title);
void video_shutdown(VideoContext& ctx);

}  // namespace sf2::platform
