#pragma once

#include "core/fighter_def.h"
#include <SDL2/SDL_mixer.h>
#include <cstdint>

namespace sf2::platform {

enum class BgmTrack : uint8_t {
    None = 0,
    Intro,
    Menu,
    Vs,
    Fight,
    FightPinch,
    Victory,
    Continue,
    Bonus,
    Ending
};

struct AudioContext {
    bool initialized = false;
    BgmTrack current_bgm = BgmTrack::None;
    uint8_t current_stage_char = 255;
    Mix_Music* music = nullptr;

    Mix_Chunk* sfx_whiff = nullptr;
    Mix_Chunk* sfx_hit_light = nullptr;
    Mix_Chunk* sfx_hit_med = nullptr;
    Mix_Chunk* sfx_hit_heavy = nullptr;
    Mix_Chunk* sfx_block = nullptr;
    Mix_Chunk* sfx_hadouken = nullptr;
    Mix_Chunk* sfx_special = nullptr;
    Mix_Chunk* sfx_knockdown = nullptr;
    Mix_Chunk* sfx_dizzy = nullptr;
    Mix_Chunk* sfx_fight = nullptr;
    Mix_Chunk* sfx_ko = nullptr;
    Mix_Chunk* sfx_menu_blip = nullptr;
    Mix_Chunk* sfx_menu_confirm = nullptr;
    Mix_Chunk* vox[12] = {};
};

bool audio_init(AudioContext& ctx);
void audio_set_bgm(AudioContext& ctx, BgmTrack track);
void audio_set_stage_bgm(AudioContext& ctx, sf2::core::CharacterId stage_char);
void audio_play_events(const AudioContext& ctx, uint32_t event_mask);
void audio_play_menu_blip(const AudioContext& ctx);
void audio_play_menu_confirm(const AudioContext& ctx);
void audio_play_bgm_test(AudioContext& ctx, int track_idx);
void audio_play_se_test(const AudioContext& ctx, int se_idx);
void audio_shutdown(AudioContext& ctx);

}  // namespace sf2::platform
