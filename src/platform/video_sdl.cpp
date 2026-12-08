#include "platform/video_sdl.h"

namespace sf2::platform {

bool video_init(VideoContext& ctx, const char* title) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK) != 0) {
        return false;
    }

    ctx.window = SDL_CreateWindow(
        title,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        kLogicalWidth,
        kLogicalHeight,
        SDL_WINDOW_SHOWN
    );
    if (!ctx.window) {
        SDL_Quit();
        return false;
    }

    ctx.renderer = SDL_CreateRenderer(
        ctx.window,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );
    if (!ctx.renderer) {
        ctx.renderer = SDL_CreateRenderer(ctx.window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!ctx.renderer) {
        SDL_DestroyWindow(ctx.window);
        ctx.window = nullptr;
        SDL_Quit();
        return false;
    }

    SDL_RenderSetLogicalSize(ctx.renderer, kLogicalWidth, kLogicalHeight);
    SDL_SetRenderDrawBlendMode(ctx.renderer, SDL_BLENDMODE_BLEND);
    return true;
}

void video_shutdown(VideoContext& ctx) {
    if (ctx.renderer) {
        SDL_DestroyRenderer(ctx.renderer);
        ctx.renderer = nullptr;
    }
    if (ctx.window) {
        SDL_DestroyWindow(ctx.window);
        ctx.window = nullptr;
    }
    SDL_Quit();
}

}  // namespace sf2::platform
