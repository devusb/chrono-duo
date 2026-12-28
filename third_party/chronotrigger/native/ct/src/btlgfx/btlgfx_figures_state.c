/* btlgfx_figures_state.c: the state of the figures and of all that moves, and what the picture of a battle is made of
   (btlgfx_figures.h, btlgfx_ways.h, btlgfx_art.h). */
#include "btlgfx/btlgfx_figures.h"

TileSet battle_sprite_tiles = TILES(16, BATTLE_SPRITE_TILES);
TileSet effect_layer_tiles = TILES(4, EFFECT_LAYER_TILES_COUNT);
TileMap effect_layer_map = MAP(EFFECT_MAP_CELLS, EFFECT_MAP_ROWS);

Mover movers[MOVERS];
Point leap_peak;
u16 leap_wait;
u16 dash_wait;

BattleFigure figures[FIGHTERS];
EnemyFigure enemy_figures[ENEMIES];
MemberFigure member_figures[MEMBERS];
EffectSprite effect_sprites[EFFECT_SPRITES];

FigureShow figure_show;
ColourRound colour_round;
SpecialEnemy special_enemy;

u8 ground_map[FIELD_SQUARES];
u8 taken_squares[FIELD_SQUARES];
Point box_places[FIGHTERS];
Box boxes[FIGHTERS];
bool ground_free;

void battle_text_put(unsigned row, unsigned column, Cell cell)
{
    map_put(&field_maps[LAYER_3], column, FIELD_BATTLE_ROWS + row, cell);
    map_put(&effect_layer_map, column, EFFECT_PICTURE_ROWS + row, cell);
}
