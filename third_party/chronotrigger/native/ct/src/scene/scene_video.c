/* scene_video.c: the scenes' tiles and maps. */
#include <string.h>

#include "field/field_video.h"
#include "scene/scene_video.h"

TileSet scene_sprite_tiles = TILES(16, 2048);
TileSet scene_tiles = TILES(16, 1024);
TileSet scene_fine_tiles = TILES(256, 512);
TileSet scene_over_tiles = TILES(4, 512);
TileSet scene_plane_tiles = TILES(256, 256);
TileMap scene_plane_map = MAP(SCENE_PLANE_CELLS, SCENE_PLANE_CELLS);
TileMap scene_maps[LAYERS] = {
    MAP(SCENE_MAP_WIDTH, SCENE_MAP_HEIGHT), MAP(SCENE_MAP_WIDTH, SCENE_MAP_HEIGHT),
    MAP(SCENE_MAP_WIDTH, SCENE_MAP_HEIGHT), MAP(SCENE_MAP_WIDTH, SCENE_MAP_HEIGHT)
};

void SceneVideoClear(void)
{
    TileSet *const sets[] = {
        &scene_sprite_tiles, &scene_tiles, &scene_fine_tiles, &scene_over_tiles, &scene_plane_tiles
    };

    for (unsigned i = 0; i < COUNT(sets); i++) {
        tiles_clear(sets[i], 0, sets[i]->count);
    }
    map_fill(&scene_plane_map, 0, 0, SCENE_PLANE_CELLS, SCENE_PLANE_CELLS, (Cell){ 0 });
    for (unsigned i = 0; i < LAYERS; i++) {
        map_fill(&scene_maps[i], 0, 0, SCENE_MAP_WIDTH, SCENE_MAP_HEIGHT, (Cell){ 0 });
    }
}

void SceneMapPut(TileMap *map, u32 x, u32 y, u32 wide, u32 high, const Cell *cells)
{
    for (u32 row = 0; row < high; row++) {
        for (u32 column = 0; column < wide; column++) {
            *map_at(map, x + column, y + row) = *cells++;
        }
        map_changed(map, (y + row) % map->height, 1);
    }
}

void ScenePlaneShows(GroundOutside outside)
{
    picture.mode = 3;
    picture.ground.outside = (u8)outside;
    picture.sprite_tiles = &scene_sprite_tiles;
}

void SceneLayerShows(unsigned layer, TileSet *tiles)
{
    picture.layer[layer].tiles = tiles;
    picture.layer[layer].map = &scene_maps[layer];
}

u8 SceneDotOf(TileSet *tiles, TileMap *map, int x, int y)
{
    enum { DOTS = 8 };
    Cell cell = *map_at(map, (u32)(x >> 3), (u32)(y >> 3));
    unsigned column = (unsigned)x % DOTS, row = (unsigned)y % DOTS;
    const Tile *tile = tile_at(tiles, cell.tile);
    u8 dot = tile->dots[cell.vflip ? DOTS - 1 - row : row][cell.hflip ? DOTS - 1 - column : column];

    return (u8)(dot != 0 ? cell.palette * tiles->colours + dot : 0);
}

int SceneFieldScrollX(unsigned layer)
{
    return field_screen.scroll_x[layer] - field_slide_x;
}

int SceneFieldScrollY(unsigned layer)
{
    return field_screen.scroll_y[layer] - field_slide_y;
}

void SceneTakeFieldLayer(unsigned layer, TileMap *to)
{
    enum { DOTS = 8, AROUND_COLUMNS = 32, AROUND_ROWS = 28 };
    int scroll_x = SceneFieldScrollX(layer), scroll_y = SceneFieldScrollY(layer) + 1;
    int left = (scroll_x >> 3) - (to->width - AROUND_COLUMNS) / 2;
    int top = (scroll_y >> 3) - (to->height - AROUND_ROWS) / 2;

    for (int row = top; row < top + to->height; row++) {
        int line = row * DOTS - scroll_y;
        bool there = line + DOTS > field_cut.top && line <= field_cut.foot;

        for (int column = left; column < left + to->width; column++) {
            int x = column * DOTS - scroll_x;

            *map_at(to, (u32)column, (u32)row) = there && x + DOTS > field_cut.left && x <= field_cut.right
                ? *map_at(&field_maps[layer], (u32)column % FIELD_MAP_CELLS, (u32)row % FIELD_MAP_CELLS) : (Cell){ 0 };
        }
    }
    map_changed(to, 0, to->height);
}
