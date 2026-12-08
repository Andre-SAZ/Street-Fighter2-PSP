#include "platform/audio_sdl.h"

#include "core/game_state.h"

#include <SDL2/SDL.h>

namespace sf2::platform {

bool audio_init(AudioContext& ctx) {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        return false;
    }
    if (Mix_OpenAudio(22050, AUDIO_S16SYS, 2, 1024) != 0) {
        return false;
    }
    Mix_AllocateChannels(8);

    ctx.sfx_whiff    = Mix_LoadWAV("assets/sfx/whiff.wav");
    ctx.sfx_hit      = Mix_LoadWAV("assets/sfx/hit.wav");
    ctx.sfx_block    = Mix_LoadWAV("assets/sfx/block.wav");
    ctx.sfx_hadouken = Mix_LoadWAV("assets/sfx/hadouken.wav");
    ctx.sfx_ko       = Mix_LoadWAV("assets/sfx/ko.wav");

    ctx.initialized = true;
    return true;
}

void audio_play_events(const AudioContext& ctx, uint16_t event_mask) {
    if (!ctx.initialized || event_mask == 0) {
        return;
    }
    if ((event_mask & sf2::core::kSfxWhiff) && ctx.sfx_whiff) {
        Mix_PlayChannel(-1, ctx.sfx_whiff, 0);
    }
    if ((event_mask & sf2::core::kSfxHit) && ctx.sfx_hit) {
        Mix_PlayChannel(-1, ctx.sfx_hit, 0);
    }
    if ((event_mask & sf2::core::kSfxBlock) && ctx.sfx_block) {
        Mix_PlayChannel(-1, ctx.sfx_block, 0);
    }
    if ((event_mask & sf2::core::kSfxHadouken) && ctx.sfx_hadouken) {
        Mix_PlayChannel(-1, ctx.sfx_hadouken, 0);
    }
    if ((event_mask & sf2::core::kSfxKo) && ctx.sfx_ko) {
        Mix_PlayChannel(-1, ctx.sfx_ko, 0);
    }
}

void audio_play_menu_blip(const AudioContext& ctx) {
    if (ctx.initialized && ctx.sfx_block) {
        Mix_PlayChannel(-1, ctx.sfx_block, 0);
    }
}

void audio_play_menu_confirm(const AudioContext& ctx) {
    if (ctx.initialized && ctx.sfx_hit) {
        Mix_PlayChannel(-1, ctx.sfx_hit, 0);
    }
}

void audio_shutdown(AudioContext& ctx) {
    auto free_chunk = [](Mix_Chunk*& c) {
        if (c) {
            Mix_FreeChunk(c);
            c = nullptr;
        }
    };
    free_chunk(ctx.sfx_whiff);
    free_chunk(ctx.sfx_hit);
    free_chunk(ctx.sfx_block);
    free_chunk(ctx.sfx_hadouken);
    free_chunk(ctx.sfx_ko);

    if (ctx.initialized) {
        Mix_CloseAudio();
        ctx.initialized = false;
    }
}

}  // namespace sf2::platform
