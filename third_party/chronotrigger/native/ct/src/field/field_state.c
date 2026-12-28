/* field_state.c: the state of a place that several files of the field share. What it all is, the headers say. The
   map's is in map_layer_setup.c, the picture's in field_video.c, the objects' palettes are in sprite_palettes.c. */
#include "field/field_colours.h"
#include "field/field_events.h"
#include "field/field_frame.h"
#include "system/state.h"

/* field_objects.h */
FieldObject field_objects[FIELD_OBJECTS];
u8 object_count;
u8 current_object;
u8 field_random_index;
FieldParty field_party;
u8 row_first[OBJECT_ROW_END - OBJECT_ROW_FIRST];
ObjectSprite object_sprites[FIELD_OBJECTS][LOOK_SPRITES_MOST];
ObjectRoom object_rooms[FIELD_OBJECTS];

/* field_events.h */
u8 script_data[SCRIPT_BYTES];
u16 event_variables[EVENT_VARIABLES];
FieldLeaves field_leaves;

/* field_colours.h */
MovingColours moving_colours[MOVING_COLOURS];

/* field_map.h */
FieldDoors field_doors;

/* field_frame.h */
u8 battle_objects[BATTLE_ENEMIES];
FieldRequests field_requests;
bool menu_forbidden, pause_forbidden;
bool no_fade_in;
u8 battle_song;
Buttons pad_pressed, script_action_pressed, script_pad_pressed;
ScreenFade brightness_fade, tint_fade;
Dialogue dialogue;
STATE_LINK(dialogue.writer.texts);
STATE_LINK(dialogue.writer.canvas.tiles);
FieldEffect field_effect;
Credits credits;
MovingTileState moving_tiles[MOVING_TILES];
