#include "platform/audio_sdl.h"

#include "core/game_state.h"

#include <SDL2/SDL.h>

namespace sf2::platform {

namespace {

const char* bgm_path(BgmTrack track) {
    switch (track) {
        case BgmTrack::Intro:      return "assets/bgm/intro_snes.wav";
        case BgmTrack::Menu:       return "assets/bgm/menu.wav";
        case BgmTrack::Fight:      return "assets/bgm/fight.wav";
        case BgmTrack::FightPinch: return "assets/bgm/fight_pinch.wav";
        case BgmTrack::Victory:    return "assets/bgm/victory.wav";
        default:                   return nullptr;
    }
}

}  // namespace

bool audio_init(AudioContext& ctx) {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        return false;
    }
    if (Mix_OpenAudio(22050, AUDIO_S16SYS, 2, 1024) != 0) {
        return false;
    }
    Mix_AllocateChannels(12);
    Mix_Volume(-1, 128);  // Full punchy arcade SFX & announcer voices
    Mix_VolumeMusic(54);  // Keep BGM slightly under announcer & hit SFX

    ctx.sfx_whiff        = Mix_LoadWAV("assets/sfx/whiff.wav");
    ctx.sfx_hit_light    = Mix_LoadWAV("assets/sfx/hit_light.wav");
    ctx.sfx_hit_med      = Mix_LoadWAV("assets/sfx/hit.wav");
    ctx.sfx_hit_heavy    = Mix_LoadWAV("assets/sfx/hit_heavy.wav");
    ctx.sfx_block        = Mix_LoadWAV("assets/sfx/block.wav");
    ctx.sfx_hadouken     = Mix_LoadWAV("assets/sfx/hadouken.wav");
    ctx.sfx_special      = Mix_LoadWAV("assets/sfx/special.wav");
    ctx.sfx_knockdown    = Mix_LoadWAV("assets/sfx/knockdown.wav");
    ctx.sfx_dizzy        = Mix_LoadWAV("assets/sfx/dizzy.wav");
    ctx.sfx_fight        = Mix_LoadWAV("assets/sfx/fight.wav");
    ctx.sfx_ko           = Mix_LoadWAV("assets/sfx/ko.wav");
    ctx.sfx_menu_blip    = Mix_LoadWAV("assets/sfx/menu_blip.wav");
    ctx.sfx_menu_confirm = Mix_LoadWAV("assets/sfx/menu_confirm.wav");
    static constexpr const char* kVox[8] = {
        "assets/sfx/shoryuken.wav", "assets/sfx/tatsumaki.wav", "assets/sfx/sonic_boom.wav",
        "assets/sfx/yoga_fire.wav", "assets/sfx/tiger.wav", "assets/sfx/you_win.wav",
        "assets/sfx/you_lose.wav", "assets/sfx/perfect.wav"
    };
    for (int i = 0; i < 8; ++i) ctx.vox[i] = Mix_LoadWAV(kVox[i]);

    ctx.initialized = true;
    return true;
}

void audio_set_bgm(AudioContext& ctx, BgmTrack track) {
    if (!ctx.initialized || ctx.current_bgm == track) {
        return;
    }
    Mix_HaltMusic();
    if (ctx.music) {
        Mix_FreeMusic(ctx.music);
        ctx.music = nullptr;
    }
    ctx.current_bgm = track;
    ctx.current_stage_char = 255;

    const char* path = bgm_path(track);
    if (!path) {
        return;
    }
    ctx.music = Mix_LoadMUS(path);
    if (ctx.music) {
        const int loops = (track == BgmTrack::Intro || track == BgmTrack::Victory) ? 0 : -1;
        Mix_PlayMusic(ctx.music, loops);
    }
}

void audio_set_stage_bgm(AudioContext& ctx, sf2::core::CharacterId stage_char) {
    if (!ctx.initialized) {
        return;
    }
    const uint8_t cid = static_cast<uint8_t>(stage_char);
    if (ctx.current_bgm == BgmTrack::Fight && ctx.current_stage_char == cid) {
        return;
    }
    Mix_HaltMusic();
    if (ctx.music) {
        Mix_FreeMusic(ctx.music);
        ctx.music = nullptr;
    }
    ctx.current_bgm = BgmTrack::Fight;
    ctx.current_stage_char = cid;

    static constexpr const char* kStageThemes[12] = {
        "assets/bgm/stage_ryu.wav",
        "assets/bgm/stage_honda.wav",
        "assets/bgm/stage_blanka.wav",
        "assets/bgm/stage_guile.wav",
        "assets/bgm/stage_ken.wav",
        "assets/bgm/stage_chunli.wav",
        "assets/bgm/stage_zangief.wav",
        "assets/bgm/stage_dhalsim.wav",
        "assets/bgm/stage_balrog.wav",
        "assets/bgm/stage_vega.wav",
        "assets/bgm/stage_sagat.wav",
        "assets/bgm/stage_bison.wav"
    };
    const char* path = (cid < 12) ? kStageThemes[cid] : "assets/bgm/fight.wav";
    ctx.music = Mix_LoadMUS(path);
    if (!ctx.music) {
        ctx.music = Mix_LoadMUS("assets/bgm/fight.wav");
    }
    if (ctx.music) {
        Mix_PlayMusic(ctx.music, -1);
    }
}

void audio_play_events(const AudioContext& ctx, uint32_t event_mask) {
    if (!ctx.initialized || event_mask == 0) {
        return;
    }
    for (int i = 0; i < 8; ++i) {
        if ((event_mask & (1u << (11 + i))) && ctx.vox[i]) {
            Mix_PlayChannel(-1, ctx.vox[i], 0);
        }
    }
    if ((event_mask & sf2::core::kSfxWhiff) && ctx.sfx_whiff) {
        Mix_PlayChannel(-1, ctx.sfx_whiff, 0);
    }
    if ((event_mask & sf2::core::kSfxHitLight) && ctx.sfx_hit_light) {
        Mix_PlayChannel(-1, ctx.sfx_hit_light, 0);
    }
    if ((event_mask & sf2::core::kSfxHitMed) && ctx.sfx_hit_med) {
        Mix_PlayChannel(-1, ctx.sfx_hit_med, 0);
    }
    if ((event_mask & sf2::core::kSfxHit) && ctx.sfx_hit_heavy) {
        Mix_PlayChannel(-1, ctx.sfx_hit_heavy, 0);
    }
    if ((event_mask & sf2::core::kSfxBlock) && ctx.sfx_block) {
        Mix_PlayChannel(-1, ctx.sfx_block, 0);
    }
    if ((event_mask & sf2::core::kSfxHadouken) && ctx.sfx_hadouken) {
        Mix_PlayChannel(-1, ctx.sfx_hadouken, 0);
    }
    if ((event_mask & sf2::core::kSfxSpecial) && ctx.sfx_special) {
        Mix_PlayChannel(-1, ctx.sfx_special, 0);
    }
    if ((event_mask & sf2::core::kSfxKnockdown) && ctx.sfx_knockdown) {
        Mix_PlayChannel(-1, ctx.sfx_knockdown, 0);
    }
    if ((event_mask & sf2::core::kSfxDizzy) && ctx.sfx_dizzy) {
        Mix_PlayChannel(-1, ctx.sfx_dizzy, 0);
    }
    if ((event_mask & sf2::core::kSfxFight) && ctx.sfx_fight) {
        Mix_PlayChannel(-1, ctx.sfx_fight, 0);
    }
    if ((event_mask & sf2::core::kSfxKo) && ctx.sfx_ko) {
        Mix_PlayChannel(-1, ctx.sfx_ko, 0);
    }
}

void audio_play_menu_blip(const AudioContext& ctx) {
    if (ctx.initialized && ctx.sfx_menu_blip) {
        Mix_PlayChannel(-1, ctx.sfx_menu_blip, 0);
    }
}

void audio_play_menu_confirm(const AudioContext& ctx) {
    if (ctx.initialized && ctx.sfx_menu_confirm) {
        Mix_PlayChannel(-1, ctx.sfx_menu_confirm, 0);
    }
}

void audio_shutdown(AudioContext& ctx) {
    if (ctx.initialized) {
        Mix_HaltMusic();
        Mix_HaltChannel(-1);
    }
    if (ctx.music) {
        Mix_FreeMusic(ctx.music);
        ctx.music = nullptr;
    }
    auto free_chunk = [](Mix_Chunk*& c) {
        if (c) {
            Mix_FreeChunk(c);
            c = nullptr;
        }
    };
    free_chunk(ctx.sfx_whiff);
    free_chunk(ctx.sfx_hit_light);
    free_chunk(ctx.sfx_hit_med);
    free_chunk(ctx.sfx_hit_heavy);
    free_chunk(ctx.sfx_block);
    free_chunk(ctx.sfx_hadouken);
    free_chunk(ctx.sfx_special);
    free_chunk(ctx.sfx_knockdown);
    free_chunk(ctx.sfx_dizzy);
    free_chunk(ctx.sfx_fight);
    free_chunk(ctx.sfx_ko);
    free_chunk(ctx.sfx_menu_blip);
    free_chunk(ctx.sfx_menu_confirm);
    for (auto& v : ctx.vox) free_chunk(v);

    if (ctx.initialized) {
        Mix_CloseAudio();
        ctx.initialized = false;
    }
}

}  // namespace sf2::platform
