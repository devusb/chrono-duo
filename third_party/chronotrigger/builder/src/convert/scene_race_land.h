/* scene_race_land.h: the race's land for a wide window (scene_race_land.c). */
#ifndef CONVERT_SCENE_RACE_LAND_H
#define CONVERT_SCENE_RACE_LAND_H

#include "base.h"

/* The land, `side` tiles each way, as numbers of tiles, and those tiles in `made`: the art's own (`tiles`) first. */
int *race_wide_land(const u8 *art, const Bytes *tiles, int side, Bytes *made);

#endif
