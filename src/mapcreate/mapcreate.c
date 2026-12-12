#include <stdio.h>
#include <windows.h>
#include <stdint.h>
#include <stdbool.h>

#define MAP_VERSION 1
#define MAP_HEIGHT 50
#define MAP_WIDTH  50
#define MAX_TILES  (MAP_WIDTH * MAP_HEIGHT)

#pragma pack(push, 1)

typedef struct {
    uint8_t tile;
    bool isDeadly : 1;
    bool isLevelTransition : 1;
    bool isDoor : 1;
    bool pad3 : 1;
    bool pad4 : 1;
    bool pad5 : 1;
    bool pad6 : 1;
    bool pad7 : 1;
} MapTile;

typedef struct {
    uint8_t version;
    uint8_t width;
    uint8_t height;
    uint8_t total_levels;
    uint32_t pad;
} MapHeader;

#pragma pack(pop)
// Solid Walls
#define _  { .tile = 0, .isDeadly = false, .isLevelTransition = false, .isDoor = false} // floor
#define P  { .tile = 3, .isDeadly = false, .isLevelTransition = false, .isDoor = true} // pillar/door
#define W  { .tile = 4, .isDeadly = false, .isLevelTransition = false, .isDoor = false} // wall
#define V  { .tile = 5, .isDeadly = false, .isLevelTransition = false, .isDoor = false} // vent
#define D  { .tile = 6, .isDeadly = false, .isLevelTransition = false, .isDoor = false} // door
// Deadly walls
#define K  { .tile = 1, .isDeadly = true, .isLevelTransition = false, .isDoor = false} // deadly wall
// Level Transitions
#define T  { .tile = 2, .isDeadly = false, .isLevelTransition = true, .isDoor = false} // level transition



static const MapTile maps[][MAX_TILES] = {
    {
        W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, W, W, D, W, W, W, V, W, W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, W, V, W, W, _, _, _, _, _, _, _, W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, W, _, W, W, D, W, W, _, W, W, V, W, W, W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        D, _, _, _, _, _, W, V, W, W, W, _, _, _, _, _, _, W, W, V, W, W, D, W, W, D, W, W, D, W, W, W, W, V, W, W, W, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, W, W, W, _, W, _, _, _, W, W, D, W, W, W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, W, _, _, _, W, _, W, _, _, _, _, W, _, W, _, W, V, W, D, W, W, D, W, W, D, W, W, W, W, _, _, _, V, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, W, W, _, W, _, W, _, _, _, D, _, _, _, _, D, _, W, _, W, _, _, _, _, _, _, _, _, _, _, W, _, W, _, _, _, W, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, D, _, W, _, W, _, W, _, _, _, _, W, _, D, _, W, _, W, V, W, W, D, W, W, W, _, W, _, W, _, W, _, V, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, W, _, W, _, _, _, W, _, _, _, _, W, _, W, _, W, _, W, _, _, _, _, _, _, W, _, D, _, D, _, _, _, W, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, W, W, W, W, _, W, W, D, W, W, W, W, V, W, W, _, W, _, V, _, W, _, W, _, _, W, W, W, _, W, _, W, _, W, _, W, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, D, _, W, _, D, _, _, _, _, _, _, _, _, W, _, W, _, _, _, W, _, _, _, _, _, _, _, _, _, _, _, _, W,
        D, _, W, W, W, W, D, W, W, W, W, D, W, W, W, W, _, W, _, W, _, W, _, W, _, _, W, W, W, _, W, _, W, W, W, W, W, W, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, W, _, _, _, _, _, _, _, _, _, _, _, _, V, _, W, _, W, _, W, _, _, _, _, _, _, W, _, D, _, _, _, _, _, _, W, W, V, W, W, W, _, _, _, _, _, _, W,
        W, _, W, _, _, _, _, _, _, _, _, _, _, _, _, W, _, W, W, W, _, W, W, W, W, W, W, W, W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, T, _, _, _, _, _, W,
        W, _, W, W, W, W, V, W, D, W, W, W, W, W, W, W, _, W, _, W, _, _, _, _, _, _, _, _, _, _, W, W, W, W, V, W, D, W, W, D, W, W, W, _, _, _, _, _, _, W,
        W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W, W, W, W, W, W, W, D, W, W, _, W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, W, W, _, W, V, W, W, W, W, W, D, W, V, W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        D, _, W, _, _, _, _, W, _, _, _, _, _, _, _, W, _, W, _, W, W, W, _, W, W, W, D, W, W, W, W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, W, _, W, W, _, D, _, _, _, _, _, _, _, W, V, W, V, W, _, W, _, W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, V, _, _, _, _, W, _, _, _, _, _, _, _, _, _, _, _, _, _, W, _, W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, W, W, _, W, W, W, _, _, _, _, _, _, _, _, _, _, _, _, _, W, _, V, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, W, _, _, _, _, D, _, _, _, _, _, _, _, _, _, _, _, W, W, W, _, W, W, W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        D, _, W, W, W, _, _, W, _, _, _, _, _, _, _, _, _, _, _, V, _, _, _, _, _, W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, W, _, _, _, _, W, _, _, _, _, _, _, _, _, _, _, _, W, _, W, _, W, _, V, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, W, W, W, W, W, W, _, _, _, _, _, _, _, _, _, _, _, W, _, _, _, _, _, W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        V, _, _, W, _, _, _, _, _, W, _, _, _, _, _, _, _, _, _, W, _, W, _, W, _, W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, _, _, W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W, _, _, _, _, _, W, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, W,
        W, D, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W,
    }
};

#undef _
#undef W
#undef K
#undef P
#undef T
#undef D
#undef V

#define AVAILABLE_LEVELS (sizeof(maps) / sizeof(maps[0]))

bool SaveMapsToFile(const char *filepath, const MapTile *map_data, uint16_t num_levels) {
    FILE *fp = fopen(filepath, "wb");
    if (!fp) {
        perror("Failed to open file for writing");
        return false;
    }

    MapHeader header = {
        .version = MAP_VERSION,
        .width = MAP_WIDTH,
        .height = MAP_HEIGHT,
        .total_levels = (uint8_t)num_levels,
        .pad = 0
    };

    if (fwrite(&header, sizeof(MapHeader), 1, fp) != 1) {
        perror("Failed to write header");
        fclose(fp);
        return false;
    }

    size_t total_tiles = (size_t)num_levels * MAX_TILES;
    size_t written = fwrite(map_data, sizeof(MapTile), total_tiles, fp);

    fclose(fp);
    return written == total_tiles;
}

int main(void) {
    const char *filepath = "level.gmap";
    uint16_t num_levels = (uint16_t)AVAILABLE_LEVELS;

    printf("Welcome to the map creation tool!\n");
    printf("Map Version: %d\n", MAP_VERSION);
    printf("Available levels in template: %u\n", num_levels);
    printf("Map Height: %d  Map Width: %d\n", MAP_HEIGHT, MAP_WIDTH);
    printf("Writing map to '%s'...\n", filepath);
    Sleep(1000);
    if (SaveMapsToFile(filepath, (const MapTile *)maps, num_levels)) {
        printf("Map successfully written to '%s'!\n", filepath);
    } else {
        printf("Failed to write map file.\n");
    }

    return 0;
}