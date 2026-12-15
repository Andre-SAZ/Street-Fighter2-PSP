#pragma once

#include "platform/input_psp.h"
#include "render/asset_manager.h"
#include "scene/scene_manager.h"
#include "world/avatar.h"
#include "world/master_db.h"
#include "world/tilemap.h"
#include "world/world_npc.h"
#include "world/world_save.h"

#include <SDL2/SDL.h>
#include <cstdint>

namespace sf2::world {

// Lightweight overworld textures (strictly freed before entering FIGHT_1V1!).
struct WorldAssets {
    SDL_Texture* tileset_tex = nullptr;  // 128x32 baked 16x16 tileset (~16 KB VRAM)
    bool loaded = false;
};

struct WorldState {
    WorldTourSave data = {};

    int16_t cam_x = 0;
    int16_t cam_y = 0;
    uint16_t walk_anim_ticks = 0;
    bool is_walking = false;

    uint8_t npc_count = 0;
    WorldNpc npcs[kMaxMapNpcs] = {};
    int8_t nearby_npc_idx = -1;
    int8_t active_npc_idx = -1;

    // WORLD_CREATE state
    uint8_t create_cursor = 0;  // 0=Name, 1=Style, 2=Build, 3=Outfit, 4=Skin, 5=Hair, 6=Start!
    uint8_t create_name_preset = 0;
    bool create_editing_name = false;
    uint8_t create_name_char_idx = 0;

    // WORLD_DIALOG state
    uint8_t dialog_cursor = 0;  // 0=TALK, 1=SPAR/FIGHT, 2=LEARN MOVE, 3=LEAVE
    const char* dialog_text = "";

    // WORLD_CUSTOMIZE state
    // 0=Style, 1=Outfit, 2=Skin, 3=Hair, 4..7=Specials 1..4, 8=Masters Roster, 9=Save & Return
    uint8_t customize_cursor = 0;
    uint8_t master_view_idx = 0;

    // WORLD_TRAVEL state
    uint8_t travel_cursor = 0;  // 0..3 districts

    // Transient HUD toast notification
    char toast_msg[64] = {};
    uint16_t toast_timer = 0;

    // Chapter intro / clear banner
    char banner_title[48] = {};
    char banner_sub[64] = {};
    uint16_t banner_timer = 0;

    // Edge-triggers for Square (WORLD_CUSTOMIZE) and Triangle (WORLD_TRAVEL)
    bool prev_customize_btn = false;
    bool prev_travel_btn = false;
};

void world_init(WorldState& world, bool try_load_save = true);
void world_populate_district_npcs(WorldState& world, uint16_t map_id);

bool world_load_assets(WorldAssets& assets, SDL_Renderer* renderer);
void world_unload_assets(WorldAssets& assets);

// Story & progression helpers
const char* world_get_chapter_title(uint8_t chapter);
const char* world_get_quest_objective(const WorldTourSave& data);
bool world_master_can_teach_now(const WorldTourSave& data, MasterId mid);
int world_count_masters_defeated(const WorldTourSave& data);
bool world_is_district_unlocked(const WorldTourSave& data, uint16_t map_id);

// Steps WORLD_CREATE, WORLD_EXPLORE, WORLD_DIALOG, WORLD_CUSTOMIZE, or WORLD_TRAVEL at 60 Hz.
// Returns the next active SceneId; if transitioning to SceneId::FIGHT_1V1, fills out_fight.
sf2::scene::SceneId world_update(
    WorldState& world,
    sf2::scene::SceneId current_scene,
    const sf2::platform::PollResult& poll,
    sf2::scene::FightRequest& out_fight,
    bool& out_play_blip,
    bool& out_play_confirm
);

// Receives 1v1 combat outcome when returning from FIGHT_1V1 back to WORLD_EXPLORE.
void world_on_fight_complete(WorldState& world, const sf2::scene::FightResult& result);

void world_render(
    SDL_Renderer* renderer,
    const WorldAssets& assets,
    const sf2::render::MenuAssets& menu_assets,
    const WorldState& world,
    sf2::scene::SceneId current_scene,
    uint32_t ui_frame
);

}  // namespace sf2::world
