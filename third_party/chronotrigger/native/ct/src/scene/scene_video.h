/*
 * scene_video.h: the tiles and maps that the scenes show. One scene is there at a time and has them all;
 * SceneVideoClear empties them for the next.
 */
#ifndef CT_SCENE_VIDEO_H
#define CT_SCENE_VIDEO_H

#include "video/picture.h"

enum {
    SCENE_PLANE_CELLS = 128,            /* the plane's map, each way */
    SCENE_MAP_WIDTH = 256, SCENE_MAP_HEIGHT = 64    /* a layer's: wider than any window that a scene is likely to be
                                                       seen in, so that nothing is there twice */
};

extern TileSet scene_sprite_tiles;      /* 2048 of 16 colours */
extern TileSet scene_tiles;             /* 1024 of 16 colours, for the layers that lie flat */
extern TileSet scene_fine_tiles;        /* 512 of 256 colours: the one large picture that has so many */
extern TileSet scene_over_tiles;        /* 512 of 4 colours, for layer 3 */
extern TileSet scene_plane_tiles;       /* 256 of 256 colours, for what is turned */
extern TileMap scene_plane_map;
extern TileMap scene_maps[LAYERS];

void SceneVideoClear(void);
/* Cells row by row, `wide` in a row, to a place of a map. */
void SceneMapPut(TileMap *map, u32 x, u32 y, u32 wide, u32 high, const Cell *cells);
/* Only a turned plane (scene_ground.c) and sprites: the picture's mode for it, and what is past the plane's edges. */
void ScenePlaneShows(GroundOutside outside);
void SceneLayerShows(unsigned layer, TileSet *tiles);
/* The colour of a dot of a layer, by its row and column, which go round at the map's size: 0 see-through, else the
   number in picture.colours. */
u8 SceneDotOf(TileSet *tiles, TileMap *map, int x, int y);

/* The scenes that begin with the place's own picture take over its layers (field/field_video.h): what the window shows
   of one, on the map cells of the same numbers, as far as the place goes. Its scroll is SceneFieldScrollX and Y. */
void SceneTakeFieldLayer(unsigned layer, TileMap *to);
int SceneFieldScrollX(unsigned layer);
int SceneFieldScrollY(unsigned layer);

#endif
