#include "world/world_save.h"

#include <cstdio>
#include <cstring>

namespace sf2::world {

namespace {

uint32_t compute_save_checksum(const WorldTourSave& s) {
    WorldTourSave copy = s;
    copy.checksum = 0;
    const auto* bytes = reinterpret_cast<const uint8_t*>(&copy);
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < sizeof(WorldTourSave); ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

}  // namespace

void world_save_init_default(WorldTourSave& save) {
    save = WorldTourSave{};
    save.magic = kWorldSaveMagic;
    save.version = kWorldSaveVersion;
    save.map_id = 0;
    save.player_x = 200;
    save.player_y = 168;
    save.player_facing = 0;
    save.avatar_created = 0;
    save.story_chapter = 1;
    save.story_step = 0;
    save.unlocked_districts_mask = 0x01u;
    save.masters_defeated_mask = 0;
    avatar_init_default(save.avatar);
    save.checksum = compute_save_checksum(save);
}

bool world_save_write(const WorldTourSave& save, const char* path) {
    if (!path) return false;
    WorldTourSave out = save;
    out.magic = kWorldSaveMagic;
    out.version = kWorldSaveVersion;
    out.checksum = compute_save_checksum(out);

    std::FILE* f = std::fopen(path, "wb");
    if (!f) {
        return false;
    }
    const size_t written = std::fwrite(&out, sizeof(WorldTourSave), 1, f);
    std::fclose(f);
    return (written == 1);
}

bool world_save_read(WorldTourSave& out_save, const char* path) {
    if (!path) return false;
    std::FILE* f = std::fopen(path, "rb");
    if (!f) {
        return false;
    }
    WorldTourSave temp{};
    const size_t n = std::fread(&temp, sizeof(WorldTourSave), 1, f);
    std::fclose(f);
    if (n != 1 || temp.magic != kWorldSaveMagic || temp.version != kWorldSaveVersion) {
        return false;
    }
    if (temp.checksum != compute_save_checksum(temp)) {
        return false;
    }
    out_save = temp;
    return true;
}

}  // namespace sf2::world
