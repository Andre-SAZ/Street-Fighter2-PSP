#pragma once

#include <SDL2/SDL_mixer.h>
#include <cstdint>

namespace sf2::platform {

struct AudioContext {
    bool initialized = false;
    Mix_Chunk* sfx_whiff = nullptr;
    Mix_Chunk* sfx_hit = nullptr;
    Mix_Chunk* sfx_block = nullptr;
    Mix_Chunk* sfx_hadouken = nullptr;
    Mix_Chunk* sfx_ko = nullptr;
};

bool audio_init(AudioContext& ctx);
void audio_play_events(const AudioContext& ctx, uint16_t event_mask);
void audio_play_menu_blip(const AudioContext& ctx);
void audio_play_menu_confirm(const AudioContext& ctx);
void audio_shutdown(AudioContext& ctx);

}  // namespace sf2::platform
