/* game.c: the game that is played, and what its parts hand each other (game.h). */
#include "system/game.h"

Game game;
bool play_time_stopped;
u8 last_saved_place;
BattleRequest battle_request;
u16 screen_colours[256];
u16 shown_colours[256];
SceneRequest scene_request;
