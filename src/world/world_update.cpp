#include "world/world_state.h"

#include <cstdio>
#include <cstring>

namespace sf2::world {

namespace {

constexpr int16_t kPlayerHalfW = 5;
constexpr int16_t kPlayerHalfH = 5;
constexpr int16_t kWalkSpeed = 2;
constexpr int16_t kInteractRadius = 26;

int16_t iabs16(int16_t v) {
    return (v >= 0) ? v : static_cast<int16_t>(-v);
}

void set_toast(WorldState& world, const char* msg, uint16_t frames = 150) {
    std::snprintf(world.toast_msg, sizeof(world.toast_msg), "%s", msg ? msg : "");
    world.toast_timer = frames;
}

void set_banner(WorldState& world, const char* title, const char* sub, uint16_t frames = 210) {
    std::snprintf(world.banner_title, sizeof(world.banner_title), "%s", title ? title : "");
    std::snprintf(world.banner_sub, sizeof(world.banner_sub), "%s", sub ? sub : "");
    world.banner_timer = frames;
}

constexpr const char* kNamePresets[] = {
    "ROOKIE", "STRIKER", "DRAGON", "SHADOW", "BLAZE", "VIPER", "KAZE", "NOVA"
};
constexpr int kNumNamePresets = static_cast<int>(sizeof(kNamePresets) / sizeof(kNamePresets[0]));

constexpr char kNameAlphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ";
constexpr int kNameAlphabetLen = static_cast<int>(sizeof(kNameAlphabet) - 1);

char step_name_char(char c, int dir) {
    int idx = 0;
    for (int i = 0; i < kNameAlphabetLen; ++i) {
        if (kNameAlphabet[i] == c) {
            idx = i;
            break;
        }
    }
    idx = (idx + dir + kNameAlphabetLen) % kNameAlphabetLen;
    return kNameAlphabet[idx];
}

void trim_trailing_spaces(char* s, size_t cap) {
    size_t len = std::strlen(s);
    while (len > 0 && s[len - 1] == ' ') {
        s[--len] = '\0';
    }
    if (len == 0 && cap >= 7) {
        std::memcpy(s, "ROOKIE", 7);
    }
}

WorldNpc make_master_npc(
    MasterId mid,
    const char* stage_path,
    uint8_t cpu_diff,
    int16_t x,
    int16_t y,
    const char* role_override = nullptr
) {
    const auto& m = get_master_def(mid);
    return WorldNpc{
        m.name,
        role_override ? role_override : "MASTER",
        true,
        mid,
        m.fighter_id,
        stage_path,
        cpu_diff,
        static_cast<uint8_t>(mid),  // rows 0..11 in world_chars.png match MasterId 0..11!
        x,
        y,
        FacingDir::Down,
        m.primary_r, m.primary_g, m.primary_b,
        m.accent_r, m.accent_g, m.accent_b,
        m.greet_line
    };
}

bool collides_with_any_npc(const WorldState& world, int16_t x, int16_t y) {
    for (uint8_t i = 0; i < world.npc_count; ++i) {
        const auto& n = world.npcs[i];
        if (iabs16(static_cast<int16_t>(x - n.x)) < 13 &&
            iabs16(static_cast<int16_t>(y - n.y)) < 13) {
            return true;
        }
    }
    return false;
}

constexpr sf2::core::MoveId kSelectableSpecials[] = {
    sf2::core::MoveId::None,
    sf2::core::MoveId::Hadouken,
    sf2::core::MoveId::Shoryuken,
    sf2::core::MoveId::Tatsumaki,
    sf2::core::MoveId::SonicBoom,
    sf2::core::MoveId::FlashKick,
    sf2::core::MoveId::Kikoken,
    sf2::core::MoveId::LightningLegs,
    sf2::core::MoveId::SumoHeadbutt,
    sf2::core::MoveId::RollingAttack,
    sf2::core::MoveId::SpinningPiledriver,
    sf2::core::MoveId::YogaFire,
    sf2::core::MoveId::DashStraight,
    sf2::core::MoveId::TigerShot,
    sf2::core::MoveId::FlyingBarcelona,
    sf2::core::MoveId::PsychoCrusher,
};
constexpr int kNumSelectableSpecials = static_cast<int>(sizeof(kSelectableSpecials) / sizeof(kSelectableSpecials[0]));

constexpr sf2::core::CharacterId kAllBaseStyles[12] = {
    sf2::core::CharacterId::Ryu,
    sf2::core::CharacterId::Ken,
    sf2::core::CharacterId::ChunLi,
    sf2::core::CharacterId::Guile,
    sf2::core::CharacterId::Honda,
    sf2::core::CharacterId::Blanka,
    sf2::core::CharacterId::Zangief,
    sf2::core::CharacterId::Dhalsim,
    sf2::core::CharacterId::Balrog,
    sf2::core::CharacterId::Vega,
    sf2::core::CharacterId::Sagat,
    sf2::core::CharacterId::Bison,
};

sf2::core::CharacterId cycle_base_style(sf2::core::CharacterId cur, int dir) {
    int idx = 0;
    for (int i = 0; i < 12; ++i) {
        if (kAllBaseStyles[i] == cur) {
            idx = i;
            break;
        }
    }
    idx = (idx + dir + 12) % 12;
    return kAllBaseStyles[idx];
}

sf2::core::MoveId cycle_unlocked_special(const AvatarProfile& av, sf2::core::MoveId cur, int dir) {
    int idx = 0;
    for (int i = 0; i < kNumSelectableSpecials; ++i) {
        if (kSelectableSpecials[i] == cur) {
            idx = i;
            break;
        }
    }
    for (int step = 0; step < kNumSelectableSpecials; ++step) {
        idx = (idx + dir + kNumSelectableSpecials) % kNumSelectableSpecials;
        const auto cand = kSelectableSpecials[idx];
        if (avatar_is_move_unlocked(av, cand)) {
            return cand;
        }
    }
    return sf2::core::MoveId::None;
}

const char* get_story_talk_line(const WorldState& world, const WorldNpc& npc) {
    const uint8_t ch = world.data.story_chapter;
    const uint8_t st = world.data.story_step;
    if (!npc.is_master) return npc.talk_line;

    if (ch == 1) {
        if (npc.master_id == MasterId::Ryu) {
            return (st == 0)
                ? "WELCOME TO SUZAKU DOJO! TEST YOUR SPIRIT AGAINST KEN INSIDE THE FIGHT CLUB!"
                : "YOUR KI GROWS STRONGER. VISIT CHUN-LI AT ICPO METRO HQ SOON.";
        }
        if (npc.master_id == MasterId::Ken) {
            return (st <= 1)
                ? "SO RYU SENT YOU? STEP INTO THE RING AND SHOW ME WHAT YOU GOT!"
                : "NICE FIGHT! HEAD OVER TO ICPO HQ — CHUN-LI HAS A LEAD ON SHADALOO!";
        }
        if (npc.master_id == MasterId::ChunLi) {
            return (st < 2)
                ? "ICPO IS TRACKING SHADALOO! DEFEAT KEN AT FIGHT CLUB FIRST SO I KNOW YOU ARE READY."
                : "SHADALOO IS RECRUITING AT PACIFIC HARBOR! PRESS TRIANGLE TO FLY THERE!";
        }
    } else if (ch == 2) {
        if (npc.master_id == MasterId::Guile) {
            return (st == 0)
                ? "SHADALOO AGENTS HIT THESE DOCKS. BEAT ME IN THIS HANGAR TO EARN MY INTEL!"
                : "HEAD TO WORLD ARENA GROUNDS. BALROG IS RUNNING SHADALOO'S VEGAS PIT!";
        }
        if (npc.master_id == MasterId::Honda) return "SHADALOO RUFFIANS TRIED TO CRASH MY SUMO HALL! LET US TRAIN!";
        if (npc.master_id == MasterId::Blanka) return "GRRR! STRANGE SOLDIERS IN CAPE CAME BY BOAT! FIGHT BLANKA!";
    } else if (ch == 3) {
        if (npc.master_id == MasterId::Balrog) return "LOOKIN' FOR BISON'S HIDEOUT? BEAT ME IN THIS PIT FIRST, ROOKIE!";
        if (npc.master_id == MasterId::Zangief) return "BALROG GUARDS SHADALOO'S SECRETS IN THE VEGAS PIT! CRUSH HIM!";
        if (npc.master_id == MasterId::Dhalsim) return "DARK PSYCHO POWER GATHERS IN THAILAND. PREPARE YOUR MIND AND BODY.";
    } else if (ch == 4) {
        if (npc.master_id == MasterId::Vega) return "YOU DARE ENTER SHADALOO STRONGHOLD? MY CLAW WILL END YOUR JOURNEY!";
        if (npc.master_id == MasterId::Sagat) return "BEFORE YOU ENTER THE THRONE ROOM, SURVIVE THE EMPEROR'S TIGER!";
        if (npc.master_id == MasterId::Bison) {
            return (st == 0)
                ? "FOOL! DEFEAT MY GENERALS VEGA AND SAGAT OUTSIDE BEFORE CHALLENGING ME!"
                : "IMPRESSIVE... NOW WITNESS THE FULL WRATH OF PSYCHO POWER!";
        }
    } else if (ch >= 5) {
        if (npc.master_id == MasterId::Bison) return "THIS DEFEAT IS TEMPORARY... SHADALOO SHALL RISE AGAIN!";
        if (npc.master_id == MasterId::Ryu) return "YOU DEFEATED BISON! NOW MASTER EVERY STYLE TO REACH TRUE STRENGTH!";
    }
    return npc.talk_line;
}

}  // namespace

const char* world_get_chapter_title(uint8_t chapter) {
    switch (chapter) {
        case 1:  return "CH.1: THE WANDERING ROOKIE";
        case 2:  return "CH.2: SHADOWS AT THE HARBOR";
        case 3:  return "CH.3: THE WORLD WARRIORS";
        case 4:  return "CH.4: INFILTRATE SHADALOO";
        default: return "CH.5: TRUE WORLD WARRIOR";
    }
}

const char* world_get_quest_objective(const WorldTourSave& data) {
    switch (data.story_chapter) {
        case 1:
            if (data.story_step == 0) return "QUEST: ENTER SUZAKU DOJO & TALK TO RYU";
            if (data.story_step == 1) return "QUEST: ENTER FIGHT CLUB & DEFEAT KEN";
            return "QUEST: ENTER ICPO HQ & REPORT TO CHUN-LI";
        case 2:
            if (data.story_step == 0) return "QUEST: FLY TO HARBOR (TRI) & ENTER AIR HANGAR";
            return "QUEST: DEFEAT GUILE INSIDE AIR HANGAR";
        case 3:
            return "QUEST: FLY TO WORLD ARENA & DEFEAT BALROG IN VEGAS PIT";
        case 4: {
            const bool vega_done = (data.masters_defeated_mask & (1u << static_cast<uint8_t>(MasterId::Vega))) != 0u;
            const bool sagat_done = (data.masters_defeated_mask & (1u << static_cast<uint8_t>(MasterId::Sagat))) != 0u;
            if (!vega_done && !sagat_done) return "QUEST: DEFEAT VEGA & SAGAT IN SHADALOO COURTYARD";
            if (!vega_done) return "QUEST: DEFEAT VEGA AT THE CLAW CAGE";
            if (!sagat_done) return "QUEST: DEFEAT SAGAT AT TIGER TEMPLE";
            return "QUEST: ENTER THRONE ROOM & DEFEAT M.BISON!";
        }
        default:
            return "FREE TOUR: MASTER ALL 12 WARRIORS & MOVES!";
    }
}

bool world_master_can_teach_now(const WorldTourSave& data, MasterId mid) {
    const uint8_t m_idx = static_cast<uint8_t>(mid);
    if (m_idx >= kTotalMasterSlots) return false;
    const MasterDef& mdef = get_master_def(mid);
    if (!mdef.implemented) return false;
    const uint8_t aff = data.master_affinity[m_idx];
    for (int k = 0; k < 3; ++k) {
        const auto mv = mdef.teach_moves[k];
        if (mv == sf2::core::MoveId::None) continue;
        if (!avatar_is_move_unlocked(data.avatar, mv) && aff >= mdef.unlock_affinity[k]) {
            return true;
        }
    }
    return false;
}

int world_count_masters_defeated(const WorldTourSave& data) {
    int count = 0;
    for (uint8_t i = 0; i < 12; ++i) {
        if ((data.masters_defeated_mask & (1u << i)) != 0u) ++count;
    }
    return count;
}

bool world_is_district_unlocked(const WorldTourSave& data, uint16_t district_id) {
    if (district_id >= kNumDistricts) return false;
    return (data.unlocked_districts_mask & (1u << district_id)) != 0u;
}

void world_populate_district_npcs(WorldState& world, uint16_t map_id) {
    world.npc_count = 0;
    world.nearby_npc_idx = -1;
    world.active_npc_idx = -1;

    switch (map_id % kTotalMaps) {
        // --- 4 EXTERIOR DISTRICTS ---
        case MAP_METRO_CITY:
            world.npc_count = 1;
            world.npcs[0] = WorldNpc{
                "DOJO DISCIPLE", "TRAINEE", false, MasterId::Ryu,
                sf2::core::CharacterId::Ryu, "assets/stages/dojo.png", 1, 12,
                216, 360, FacingDir::Right,
                198, 206, 224, 72, 132, 214,
                "ENTER THE BUILDINGS TO MEET THE MASTERS! OR SPAR WITH ME FOR XP!"
            };
            break;

        case MAP_HARBOR_BASE:
            world.npc_count = 2;
            world.npcs[0] = make_master_npc(MasterId::Blanka, "assets/stages/blanka.png", 3, 456, 328);
            world.npcs[1] = WorldNpc{
                "DOCK BRAWLER", "STREET", false, MasterId::Guile,
                sf2::core::CharacterId::Honda, "assets/stages/honda.png", 2, 13,
                152, 328, FacingDir::Right,
                142, 112, 74, 218, 92, 52,
                "GUILE IS INSIDE THE AIR HANGAR, AND HONDA IS IN THE SUMO HALL!"
            };
            break;

        case MAP_WORLD_ARENA:
            world.npc_count = 2;
            world.npcs[0] = make_master_npc(MasterId::Zangief, "assets/stages/zangief.png", 4, 152, 88);
            world.npcs[1] = WorldNpc{
                "ARENA FIGHTER", "STREET", false, MasterId::Zangief,
                sf2::core::CharacterId::Zangief, "assets/stages/zangief.png", 3, 14,
                152, 344, FacingDir::Right,
                186, 62, 68, 236, 198, 64,
                "DHALSIM MEDITATES IN THE TEMPLE AND BALROG RUNS THE VEGAS PIT!"
            };
            break;

        case MAP_SHADALOO_HQ:
            world.npc_count = 3;
            world.npcs[0] = make_master_npc(MasterId::Vega,  "assets/stages/vega.png",  5, 120, 328, "GENERAL");
            world.npcs[1] = make_master_npc(MasterId::Sagat, "assets/stages/sagat.png", 5, 488, 328, "GENERAL");
            world.npcs[2] = WorldNpc{
                "SHADALOO GUARD", "SOLDIER", false, MasterId::Bison,
                sf2::core::CharacterId::Balrog, "assets/stages/balrog.png", 4, 15,
                184, 216, FacingDir::Right,
                56, 64, 92, 206, 44, 52,
                "INTRUDER! LORD BISON AWAITS BEYOND THE NORTH THRONE GATE!"
            };
            break;

        // --- 8 ENTERABLE INTERIOR ROOMS ---
        case MAP_INT_DOJO:
            world.npc_count = 1;
            world.npcs[0] = make_master_npc(MasterId::Ryu, "assets/stages/ryu.png", 2, 160, 88);
            break;

        case MAP_INT_ICPO:
            world.npc_count = 1;
            world.npcs[0] = make_master_npc(MasterId::ChunLi, "assets/stages/chunli.png", 2, 160, 88);
            break;

        case MAP_INT_FIGHT_CLUB:
            world.npc_count = 1;
            world.npcs[0] = make_master_npc(MasterId::Ken, "assets/stages/ken.png", 2, 160, 88, "RIVAL");
            break;

        case MAP_INT_HANGAR:
            world.npc_count = 1;
            world.npcs[0] = make_master_npc(MasterId::Guile, "assets/stages/guile.png", 3, 160, 88);
            break;

        case MAP_INT_SUMO_HALL:
            world.npc_count = 1;
            world.npcs[0] = make_master_npc(MasterId::Honda, "assets/stages/honda.png", 3, 160, 88);
            break;

        case MAP_INT_YOGA_TEMPLE:
            world.npc_count = 1;
            world.npcs[0] = make_master_npc(MasterId::Dhalsim, "assets/stages/dhalsim.png", 4, 160, 88);
            break;

        case MAP_INT_VEGAS_PIT:
            world.npc_count = 1;
            world.npcs[0] = make_master_npc(MasterId::Balrog, "assets/stages/balrog.png", 4, 160, 88, "BOSS");
            break;

        case MAP_INT_THRONE_ROOM:
            world.npc_count = 1;
            world.npcs[0] = make_master_npc(MasterId::Bison, "assets/stages/bison.png", 6, 160, 80, "OVERLORD");
            break;

        default:
            break;
    }
}

void world_init(WorldState& world, bool try_load_save) {
    world = WorldState{};
    if (!try_load_save || !world_save_read(world.data)) {
        world_save_init_default(world.data);
    }
    if (world.data.map_id >= kTotalMaps) {
        world.data.map_id = MAP_METRO_CITY;
    }
    if (world.data.story_chapter < 1 || world.data.story_chapter > 5) {
        world.data.story_chapter = 1;
    }
    world.data.unlocked_districts_mask |= 0x01u;

    const auto& meta = map_get_meta(world.data.map_id);
    if (tilemap_rect_collides(world.data.map_id, world.data.player_x, world.data.player_y, kPlayerHalfW, kPlayerHalfH)) {
        world.data.player_x = meta.spawn_x;
        world.data.player_y = meta.spawn_y;
    }
    world_populate_district_npcs(world, world.data.map_id);
    tilemap_update_camera(world.data.map_id, world.data.player_x, world.data.player_y, world.cam_x, world.cam_y);
}

sf2::scene::SceneId world_update(
    WorldState& world,
    sf2::scene::SceneId current_scene,
    const sf2::platform::PollResult& poll,
    sf2::scene::FightRequest& out_fight,
    bool& out_play_blip,
    bool& out_play_confirm
) {
    out_play_blip = false;
    out_play_confirm = false;

    if (world.toast_timer > 0) --world.toast_timer;
    if (world.banner_timer > 0) --world.banner_timer;
    if (world.warp_cooldown > 0) --world.warp_cooldown;

    const bool sq_now = poll.p1_input.has(sf2::core::kBtnLP);
    const bool sq_just_pressed = sq_now && !world.prev_customize_btn;
    world.prev_customize_btn = sq_now;

    const bool tri_now = poll.p1_input.has(sf2::core::kBtnMP);
    const bool tri_just_pressed = tri_now && !world.prev_travel_btn;
    world.prev_travel_btn = tri_now;

    // Handle smooth room fade-out -> warp -> fade-in
    if (current_scene == sf2::scene::SceneId::WORLD_EXPLORE && world.fade_phase != 0) {
        world.is_walking = false;
        if (world.fade_phase == 1) {
            if (world.fade_alpha + 24 >= 255) {
                world.fade_alpha = 255;
                world.data.map_id = world.pending_warp.target_map;
                world.data.player_x = world.pending_warp.target_x;
                world.data.player_y = world.pending_warp.target_y;
                world.data.player_facing = world.pending_warp.target_facing;
                world_populate_district_npcs(world, world.data.map_id);
                tilemap_update_camera(world.data.map_id, world.data.player_x, world.data.player_y, world.cam_x, world.cam_y);
                world.warp_cooldown = 18;
                world.fade_phase = 2;
                const auto& meta = map_get_meta(world.data.map_id);
                set_toast(world, meta.name, 110);
            } else {
                world.fade_alpha = static_cast<uint8_t>(world.fade_alpha + 24);
            }
        } else if (world.fade_phase == 2) {
            if (world.fade_alpha <= 24) {
                world.fade_alpha = 0;
                world.fade_phase = 0;
            } else {
                world.fade_alpha = static_cast<uint8_t>(world.fade_alpha - 24);
            }
        }
        return sf2::scene::SceneId::WORLD_EXPLORE;
    }

    // 0. WORLD_CREATE: First-Time Character Creation
    if (current_scene == sf2::scene::SceneId::WORLD_CREATE) {
        auto& av = world.data.avatar;

        if (world.create_editing_name) {
            if (poll.menu_back || poll.menu_confirm) {
                trim_trailing_spaces(av.name, sizeof(av.name));
                world.create_editing_name = false;
                out_play_confirm = true;
                return sf2::scene::SceneId::WORLD_CREATE;
            }
            if (poll.menu_left && world.create_name_char_idx > 0) {
                --world.create_name_char_idx;
                out_play_blip = true;
            }
            if (poll.menu_right && world.create_name_char_idx + 1 < kAvatarNameMaxLen) {
                ++world.create_name_char_idx;
                if (av.name[world.create_name_char_idx] == '\0') {
                    av.name[world.create_name_char_idx] = 'A';
                    av.name[world.create_name_char_idx + 1] = '\0';
                }
                out_play_blip = true;
            }
            if (poll.menu_up || poll.menu_down) {
                const int dir = poll.menu_up ? 1 : -1;
                char& ch = av.name[world.create_name_char_idx];
                if (ch == '\0') ch = 'A';
                ch = step_name_char(ch, dir);
                out_play_blip = true;
            }
            return sf2::scene::SceneId::WORLD_CREATE;
        }

        if (poll.menu_back) {
            out_play_blip = true;
            return sf2::scene::SceneId::MAIN_MENU;
        }
        if (poll.menu_up) {
            world.create_cursor = static_cast<uint8_t>((world.create_cursor + 6) % 7);
            out_play_blip = true;
        }
        if (poll.menu_down) {
            world.create_cursor = static_cast<uint8_t>((world.create_cursor + 1) % 7);
            out_play_blip = true;
        }

        if (poll.menu_left || poll.menu_right) {
            const int dir = poll.menu_right ? 1 : -1;
            if (world.create_cursor == 0) {
                world.create_name_preset = static_cast<uint8_t>((world.create_name_preset + dir + kNumNamePresets) % kNumNamePresets);
                avatar_set_name(av, kNamePresets[world.create_name_preset]);
                out_play_blip = true;
            } else if (world.create_cursor == 1) {
                av.base_style = cycle_base_style(av.base_style, dir);
                out_play_blip = true;
            } else if (world.create_cursor == 2) {
                av.build_type = static_cast<uint8_t>((av.build_type + dir + kAvatarBuildCount) % kAvatarBuildCount);
                av.bonus_hp = avatar_get_build(av.build_type).bonus_hp;
                out_play_blip = true;
            } else if (world.create_cursor == 3) {
                av.palette_id = static_cast<uint8_t>((av.palette_id + dir + kAvatarPaletteCount) % kAvatarPaletteCount);
                out_play_blip = true;
            } else if (world.create_cursor == 4) {
                av.skin_tone = static_cast<uint8_t>((av.skin_tone + dir + kAvatarSkinToneCount) % kAvatarSkinToneCount);
                out_play_blip = true;
            } else if (world.create_cursor == 5) {
                av.hair_color = static_cast<uint8_t>((av.hair_color + dir + kAvatarHairColorCount) % kAvatarHairColorCount);
                out_play_blip = true;
            }
        }

        if (poll.menu_confirm) {
            if (world.create_cursor == 0) {
                world.create_editing_name = true;
                world.create_name_char_idx = 0;
                if (av.name[0] == '\0') avatar_set_name(av, "ROOKIE");
                out_play_confirm = true;
            } else if (world.create_cursor == 6) {
                trim_trailing_spaces(av.name, sizeof(av.name));
                avatar_apply_creation_defaults(av);
                world.data.avatar_created = 1;
                world.data.map_id = MAP_METRO_CITY;
                const auto& m0 = map_get_meta(MAP_METRO_CITY);
                world.data.player_x = m0.spawn_x;
                world.data.player_y = m0.spawn_y;
                world.data.story_chapter = 1;
                world.data.story_step = 0;
                world.data.unlocked_districts_mask = 0x01u;
                world_populate_district_npcs(world, MAP_METRO_CITY);
                tilemap_update_camera(MAP_METRO_CITY, world.data.player_x, world.data.player_y, world.cam_x, world.cam_y);
                world_save_write(world.data);
                set_banner(world, "CHAPTER 1: THE WANDERING ROOKIE", "ENTER SUZAKU DOJO TO MEET MASTER RYU!", 240);
                out_play_confirm = true;
                return sf2::scene::SceneId::WORLD_EXPLORE;
            }
        }
        return sf2::scene::SceneId::WORLD_CREATE;
    }

    // 1. WORLD_EXPLORE: Top-Down Tile Movement, Door Warps, Camera & NPC Detection
    if (current_scene == sf2::scene::SceneId::WORLD_EXPLORE) {
        if (poll.menu_back) {
            world_save_write(world.data);
            out_play_blip = true;
            return sf2::scene::SceneId::MAIN_MENU;
        }

        if (sq_just_pressed) {
            world.customize_cursor = 0;
            out_play_confirm = true;
            return sf2::scene::SceneId::WORLD_CUSTOMIZE;
        }

        if (tri_just_pressed) {
            const auto& meta = map_get_meta(world.data.map_id);
            world.travel_cursor = static_cast<uint8_t>(meta.parent_district % kNumDistricts);
            out_play_confirm = true;
            return sf2::scene::SceneId::WORLD_TRAVEL;
        }

        int16_t dx = 0;
        int16_t dy = 0;
        const auto in = poll.p1_input;
        if (in.has(sf2::core::kDirLeft))  { dx = static_cast<int16_t>(dx - kWalkSpeed); world.data.player_facing = static_cast<uint8_t>(FacingDir::Left); }
        if (in.has(sf2::core::kDirRight)) { dx = static_cast<int16_t>(dx + kWalkSpeed); world.data.player_facing = static_cast<uint8_t>(FacingDir::Right); }
        if (in.has(sf2::core::kDirUp))    { dy = static_cast<int16_t>(dy - kWalkSpeed); world.data.player_facing = static_cast<uint8_t>(FacingDir::Up); }
        if (in.has(sf2::core::kDirDown))  { dy = static_cast<int16_t>(dy + kWalkSpeed); world.data.player_facing = static_cast<uint8_t>(FacingDir::Down); }

        world.is_walking = (dx != 0 || dy != 0);
        if (world.is_walking) {
            ++world.walk_anim_ticks;
            int16_t nx = world.data.player_x;
            int16_t ny = world.data.player_y;
            tilemap_move_and_slide(world.data.map_id, nx, ny, dx, 0, kPlayerHalfW, kPlayerHalfH);
            if (!collides_with_any_npc(world, nx, world.data.player_y)) {
                world.data.player_x = nx;
            }
            ny = world.data.player_y;
            tilemap_move_and_slide(world.data.map_id, world.data.player_x, ny, 0, dy, kPlayerHalfW, kPlayerHalfH);
            if (!collides_with_any_npc(world, world.data.player_x, ny)) {
                world.data.player_y = ny;
            }
        }

        // Check door / exit mat warp triggers!
        if (world.warp_cooldown == 0) {
            if (const WarpTrigger* warp = map_find_warp_at(world.data.map_id, world.data.player_x, world.data.player_y)) {
                world.pending_warp = *warp;
                world.fade_phase = 1;
                world.fade_alpha = 0;
                out_play_confirm = true;
                return sf2::scene::SceneId::WORLD_EXPLORE;
            }
        }

        tilemap_update_camera(world.data.map_id, world.data.player_x, world.data.player_y, world.cam_x, world.cam_y);

        // Find nearest interactable NPC within radius
        world.nearby_npc_idx = -1;
        int32_t best_d2 = static_cast<int32_t>(kInteractRadius) * kInteractRadius;
        for (uint8_t i = 0; i < world.npc_count; ++i) {
            const int32_t ddx = static_cast<int32_t>(world.data.player_x) - world.npcs[i].x;
            const int32_t ddy = static_cast<int32_t>(world.data.player_y) - world.npcs[i].y;
            const int32_t d2 = ddx * ddx + ddy * ddy;
            if (d2 <= best_d2) {
                best_d2 = d2;
                world.nearby_npc_idx = static_cast<int8_t>(i);
            }
        }

        if (poll.menu_confirm) {
            if (world.nearby_npc_idx >= 0) {
                world.active_npc_idx = world.nearby_npc_idx;
                world.dialog_cursor = 0;
                auto& npc = world.npcs[world.active_npc_idx];
                const int16_t rdx = static_cast<int16_t>(world.data.player_x - npc.x);
                const int16_t rdy = static_cast<int16_t>(world.data.player_y - npc.y);
                if (iabs16(rdx) > iabs16(rdy)) {
                    npc.facing = (rdx >= 0) ? FacingDir::Right : FacingDir::Left;
                } else {
                    npc.facing = (rdy >= 0) ? FacingDir::Down : FacingDir::Up;
                }

                world.dialog_text = get_story_talk_line(world, npc);
                if (npc.is_master) {
                    if (world.data.story_chapter == 1 && world.data.story_step == 0 && npc.master_id == MasterId::Ryu) {
                        world.data.story_step = 1;
                        world_save_write(world.data);
                        set_toast(world, "OBJECTIVE: ENTER FIGHT CLUB & CHALLENGE KEN!", 180);
                    } else if (world.data.story_chapter == 1 && world.data.story_step == 2 && npc.master_id == MasterId::ChunLi) {
                        world.data.story_chapter = 2;
                        world.data.story_step = 0;
                        world.data.unlocked_districts_mask |= (1u << 1);
                        world_save_write(world.data);
                        set_banner(world, "CHAPTER 2: SHADOWS AT THE HARBOR", "PACIFIC HARBOR UNLOCKED! PRESS TRIANGLE TO FLY!", 240);
                    } else if (world.data.story_chapter == 2 && world.data.story_step == 0 && npc.master_id == MasterId::Guile) {
                        world.data.story_step = 1;
                        world_save_write(world.data);
                        set_toast(world, "OBJECTIVE: DEFEAT GUILE INSIDE AIR HANGAR!", 180);
                    }
                }

                out_play_confirm = true;
                return sf2::scene::SceneId::WORLD_DIALOG;
            } else if (poll.request_reset) {
                world.customize_cursor = 0;
                out_play_confirm = true;
                return sf2::scene::SceneId::WORLD_CUSTOMIZE;
            }
        }

        return sf2::scene::SceneId::WORLD_EXPLORE;
    }

    // 2. WORLD_DIALOG
    if (current_scene == sf2::scene::SceneId::WORLD_DIALOG) {
        if (world.active_npc_idx < 0 || world.active_npc_idx >= world.npc_count) {
            return sf2::scene::SceneId::WORLD_EXPLORE;
        }
        const WorldNpc& npc = world.npcs[world.active_npc_idx];
        const MasterDef& mdef = get_master_def(npc.master_id);
        const uint8_t m_idx = static_cast<uint8_t>(npc.master_id);
        const uint8_t affinity = world.data.master_affinity[m_idx];

        if (poll.menu_back) {
            out_play_blip = true;
            return sf2::scene::SceneId::WORLD_EXPLORE;
        }
        if (poll.menu_up) {
            world.dialog_cursor = static_cast<uint8_t>((world.dialog_cursor + 3) % 4);
            out_play_blip = true;
        }
        if (poll.menu_down) {
            world.dialog_cursor = static_cast<uint8_t>((world.dialog_cursor + 1) % 4);
            out_play_blip = true;
        }

        if (poll.menu_confirm) {
            if (world.dialog_cursor == 0) {
                world.dialog_text = get_story_talk_line(world, npc);
                out_play_blip = true;
            } else if (world.dialog_cursor == 1) {
                out_fight = sf2::scene::FightRequest{};
                out_fight.origin = sf2::scene::FightOrigin::WorldTour;
                out_fight.p1_char = world.data.avatar.base_style;
                out_fight.p2_char = npc.challenger_char;
                out_fight.use_custom_avatar = true;
                out_fight.avatar_palette_id = world.data.avatar.palette_id;
                out_fight.cpu_difficulty = npc.cpu_difficulty;
                out_fight.is_master_fight = npc.is_master;
                out_fight.world_npc_idx = world.active_npc_idx;
                out_fight.world_master = npc.master_id;
                out_fight.stage_path = npc.stage_path;
                out_play_confirm = true;
                return sf2::scene::SceneId::FIGHT_1V1;
            } else if (world.dialog_cursor == 2) {
                if (!npc.is_master) {
                    world.dialog_text = "I AM JUST A CHALLENGER! TALK TO A MASTER TO LEARN SPECIALS.";
                    out_play_blip = true;
                    return sf2::scene::SceneId::WORLD_DIALOG;
                }
                bool learned_any = false;
                sf2::core::MoveId next_locked = sf2::core::MoveId::None;
                uint8_t req_rank = 0;
                for (int k = 0; k < 3; ++k) {
                    const auto mv = mdef.teach_moves[k];
                    if (mv == sf2::core::MoveId::None) continue;
                    if (!avatar_is_move_unlocked(world.data.avatar, mv)) {
                        if (affinity >= mdef.unlock_affinity[k]) {
                            avatar_unlock_move(world.data.avatar, mv);
                            for (uint8_t s = 0; s < kAvatarSpecialSlots; ++s) {
                                if (world.data.avatar.equipped_specials[s] == sf2::core::MoveId::None) {
                                    world.data.avatar.equipped_specials[s] = mv;
                                    break;
                                }
                            }
                            world_save_write(world.data);
                            world.dialog_text = mdef.teach_line;
                            char buf[64] = {};
                            std::snprintf(buf, sizeof(buf), "UNLOCKED %s!", get_move_display_name(mv));
                            set_toast(world, buf, 180);
                            learned_any = true;
                            out_play_confirm = true;
                            break;
                        } else if (next_locked == sf2::core::MoveId::None) {
                            next_locked = mv;
                            req_rank = mdef.unlock_affinity[k];
                        }
                    }
                }
                if (!learned_any) {
                    out_play_blip = true;
                    if (next_locked != sf2::core::MoveId::None) {
                        world.dialog_text = "SPAR MORE TO RAISE AFFINITY AND LEARN MY NEXT SECRET!";
                        char buf[64] = {};
                        std::snprintf(buf, sizeof(buf), "NEED AFFINITY %u FOR %s", static_cast<unsigned>(req_rank), get_move_display_name(next_locked));
                        set_toast(world, buf, 160);
                    } else {
                        world.dialog_text = "YOU HAVE LEARNED ALL MY TECHNIQUES! EQUIP THEM IN AVATAR MENU!";
                    }
                }
            } else {
                out_play_blip = true;
                return sf2::scene::SceneId::WORLD_EXPLORE;
            }
        }
        return sf2::scene::SceneId::WORLD_DIALOG;
    }

    // 3. WORLD_CUSTOMIZE
    if (current_scene == sf2::scene::SceneId::WORLD_CUSTOMIZE) {
        if (poll.menu_back) {
            world_save_write(world.data);
            out_play_blip = true;
            return sf2::scene::SceneId::WORLD_EXPLORE;
        }
        if (poll.menu_up) {
            world.customize_cursor = static_cast<uint8_t>((world.customize_cursor + 9) % 10);
            out_play_blip = true;
        }
        if (poll.menu_down) {
            world.customize_cursor = static_cast<uint8_t>((world.customize_cursor + 1) % 10);
            out_play_blip = true;
        }

        if (poll.menu_left || poll.menu_right) {
            const int dir = poll.menu_right ? 1 : -1;
            auto& av = world.data.avatar;
            if (world.customize_cursor == 0) {
                av.base_style = cycle_base_style(av.base_style, dir);
                out_play_blip = true;
            } else if (world.customize_cursor == 1) {
                av.palette_id = static_cast<uint8_t>((av.palette_id + dir + kAvatarPaletteCount) % kAvatarPaletteCount);
                out_play_blip = true;
            } else if (world.customize_cursor == 2) {
                av.skin_tone = static_cast<uint8_t>((av.skin_tone + dir + kAvatarSkinToneCount) % kAvatarSkinToneCount);
                out_play_blip = true;
            } else if (world.customize_cursor == 3) {
                av.hair_color = static_cast<uint8_t>((av.hair_color + dir + kAvatarHairColorCount) % kAvatarHairColorCount);
                out_play_blip = true;
            } else if (world.customize_cursor >= 4 && world.customize_cursor <= 7) {
                const uint8_t slot = static_cast<uint8_t>(world.customize_cursor - 4);
                av.equipped_specials[slot] = cycle_unlocked_special(av, av.equipped_specials[slot], dir);
                out_play_blip = true;
            } else if (world.customize_cursor == 8) {
                world.master_view_idx = static_cast<uint8_t>((world.master_view_idx + dir + kTotalMasterSlots) % kTotalMasterSlots);
                out_play_blip = true;
            }
        }

        if (poll.menu_confirm && world.customize_cursor == 9) {
            world_save_write(world.data);
            set_toast(world, "AVATAR PROFILE SAVED!", 120);
            out_play_confirm = true;
            return sf2::scene::SceneId::WORLD_EXPLORE;
        }
        return sf2::scene::SceneId::WORLD_CUSTOMIZE;
    }

    // 4. WORLD_TRAVEL
    if (current_scene == sf2::scene::SceneId::WORLD_TRAVEL) {
        if (poll.menu_back) {
            out_play_blip = true;
            return sf2::scene::SceneId::WORLD_EXPLORE;
        }
        if (poll.menu_up || poll.menu_left) {
            world.travel_cursor = static_cast<uint8_t>((world.travel_cursor + kNumDistricts - 1) % kNumDistricts);
            out_play_blip = true;
        }
        if (poll.menu_down || poll.menu_right) {
            world.travel_cursor = static_cast<uint8_t>((world.travel_cursor + 1) % kNumDistricts);
            out_play_blip = true;
        }
        if (poll.menu_confirm) {
            if (!world_is_district_unlocked(world.data, world.travel_cursor)) {
                set_toast(world, "LOCKED! ADVANCE STORY QUEST TO UNLOCK!", 140);
                out_play_blip = true;
                return sf2::scene::SceneId::WORLD_TRAVEL;
            }
            const auto& dest = district_get_info(world.travel_cursor);
            world.data.map_id = dest.id;
            world.data.player_x = dest.spawn_x;
            world.data.player_y = dest.spawn_y;
            world.data.player_facing = static_cast<uint8_t>(FacingDir::Down);
            world.warp_cooldown = 12;
            world_populate_district_npcs(world, dest.id);
            tilemap_update_camera(dest.id, world.data.player_x, world.data.player_y, world.cam_x, world.cam_y);
            world_save_write(world.data);
            char buf[64] = {};
            std::snprintf(buf, sizeof(buf), "ARRIVED AT %s", dest.name);
            set_toast(world, buf, 160);
            out_play_confirm = true;
            return sf2::scene::SceneId::WORLD_EXPLORE;
        }
        return sf2::scene::SceneId::WORLD_TRAVEL;
    }

    return current_scene;
}

void world_on_fight_complete(WorldState& world, const sf2::scene::FightResult& result) {
    if (!result.completed) return;

    ++world.data.total_fights;
    const uint16_t base_xp = result.is_master_fight
        ? (result.p1_won ? (result.perfect ? 180u : 120u) : 45u)
        : (result.p1_won ? (result.perfect ? 110u : 75u) : 30u);
    world.data.avatar.xp += base_xp;

    while (world.data.avatar.level < 50 &&
           world.data.avatar.xp >= static_cast<uint32_t>(world.data.avatar.level) * 150u) {
        world.data.avatar.xp -= static_cast<uint32_t>(world.data.avatar.level) * 150u;
        ++world.data.avatar.level;
    }

    const uint8_t m_idx = static_cast<uint8_t>(result.world_master);
    if (result.is_master_fight && m_idx < kTotalMasterSlots) {
        const uint8_t add_aff = result.p1_won ? 2u : 1u;
        const uint16_t next = static_cast<uint16_t>(world.data.master_affinity[m_idx]) + add_aff;
        world.data.master_affinity[m_idx] = static_cast<uint8_t>((next > 10u) ? 10u : next);
    }

    if (result.p1_won) {
        ++world.data.total_wins;
        if (result.is_master_fight && m_idx < 12u) {
            world.data.masters_defeated_mask |= static_cast<uint16_t>(1u << m_idx);
        }

        if (result.is_master_fight) {
            if (world.data.story_chapter == 1 && result.world_master == MasterId::Ken) {
                world.data.story_step = 2;
                set_toast(world, "KEN DEFEATED! REPORT TO CHUN-LI AT ICPO HQ!", 210);
            } else if (world.data.story_chapter == 2 && result.world_master == MasterId::Guile) {
                world.data.story_chapter = 3;
                world.data.story_step = 0;
                world.data.unlocked_districts_mask |= (1u << 2);
                set_banner(world, "CHAPTER 3: THE WORLD WARRIORS", "WORLD ARENA GROUNDS UNLOCKED! DEFEAT BALROG!", 240);
            } else if (world.data.story_chapter == 3 && result.world_master == MasterId::Balrog) {
                world.data.story_chapter = 4;
                world.data.story_step = 0;
                world.data.unlocked_districts_mask |= (1u << 3);
                set_banner(world, "CHAPTER 4: INFILTRATE SHADALOO", "SHADALOO STRONGHOLD UNLOCKED! FACE THE GENERALS!", 240);
            } else if (world.data.story_chapter == 4) {
                const bool vega_done = (world.data.masters_defeated_mask & (1u << static_cast<uint8_t>(MasterId::Vega))) != 0u;
                const bool sagat_done = (world.data.masters_defeated_mask & (1u << static_cast<uint8_t>(MasterId::Sagat))) != 0u;
                if (vega_done && sagat_done && world.data.story_step == 0) {
                    world.data.story_step = 1;
                    set_toast(world, "GENERALS FALLEN! ENTER THRONE ROOM & FACE M.BISON!", 210);
                }
                if (result.world_master == MasterId::Bison) {
                    world.data.story_chapter = 5;
                    world.data.story_step = 0;
                    world.data.unlocked_districts_mask = 0x0Fu;
                    set_banner(world, "WORLD TOUR COMPLETE! CHAPTER 5", "YOU DEFEATED M.BISON! MASTER ALL 12 WARRIORS!", 300);
                }
            }
        }

        if (world.toast_timer == 0) {
            char buf[64] = {};
            std::snprintf(
                buf, sizeof(buf),
                result.is_master_fight ? "VICTORY! +%u XP  AFFINITY UP!" : "VICTORY! +%u XP!",
                static_cast<unsigned>(base_xp)
            );
            set_toast(world, buf, 180);
        }
    } else {
        char buf[64] = {};
        std::snprintf(buf, sizeof(buf), "GOOD SPAR! +%u XP  KEEP TRAINING!", static_cast<unsigned>(base_xp));
        set_toast(world, buf, 180);
    }

    tilemap_update_camera(world.data.map_id, world.data.player_x, world.data.player_y, world.cam_x, world.cam_y);
    world_save_write(world.data);
}

}  // namespace sf2::world
