/*
 * whirl_figures.c: the four who are taken along by the whirl: three of the party, who circle about its middle, and the
 * one who called it, who stays where he is. They are drawn as in a place, by their poses (data/field_figures_tables.h).
 */
#include <math.h>
#include <string.h>

#include "data/field_figures_tables.h"
#include "data/scene_whirl_tables.h"
#include "scene/scene_own.h"
#include "scene/scene_routines.h"
#include "scene/scene_state.h"
#include "scene/scene_video.h"

enum {
    WHIRLED = 4, CALLER = 3,            /* the last of them */
    CALLERS_LOOK = 6,                   /* of character_looks */
    MIDDLE_X = 0x80, MIDDLE_Y = 0x70,
    SPRITE_COLOURS_FIRST = 128,
    ROOMS = 2                           /* for its tiles: a new pose is made in the one that is not seen */
};

typedef struct WhirledFigure {
    bool there;
    u8 look;                            /* of character_looks */
    u8 pose, pose_made;
    u8 room;
    u8 facing, facing_shown;            /* as in whirl_looks */
    bool begins;                        /* its animation is to begin */
    u8 step, frames_left;               /* of the animation */
    float x, y;
    float angle, distance;              /* from the middle; an angle as SceneCosine has it */
} WhirledFigure;
static WhirledFigure figures[WHIRLED];

/*
 * @routine 7E:5872 SceneFigureAngle
 * @routine 7E:7649 SceneFigureToCircle
 * WHAT IT DOES: Works out at which angle and how far from the middle of the screen a figure stands.
 */
static void to_circle(WhirledFigure *figure)
{
    float across = figure->x - MIDDLE_X, down = figure->y - MIDDLE_Y;

    figure->angle = atan2f(-down, -across) * (HALF_TURN / 3.14159265f);
    figure->distance = hypotf(across, down);
}

/*
 * @routine 7E:74F5 SceneFigureStartAll
 * @routine 7E:762E SceneFigurePickMotion
 * WHAT IT DOES: Sets up the four figures, where they stood and in the pose they had.
 * HOW: That is what a battle is told when it begins (battle_request).
 */
void WhirlFiguresStart(void)
{
    memset(figures, 0, sizeof figures);
    for (unsigned i = 0; i < WHIRLED; i++) {
        WhirledFigure *figure = &figures[i];
        const BattlePlace *stood = i < CALLER ? &battle_request.party[i] : &battle_request.enemies[0].place;
        const FigureLook *look;

        figure->there = i == CALLER || member_there(i);
        if (!figure->there) {
            continue;
        }
        figure->look = i < CALLER ? game.march[i] & 7 : CALLERS_LOOK;
        figure->pose = stood->pose;
        figure->pose_made = (u8)~stood->pose;
        figure->begins = true;
        figure->x = (float)(stood->column * 16 + stood->dot_x);
        figure->y = (float)(stood->row * 16 + stood->dot_y);
        to_circle(figure);
        look = &character_looks[figure->look];
        memcpy(&shown_colours[SPRITE_COLOURS_FIRST + 16 * i + 1], figure_colours[look->colours],
               sizeof figure_colours[0]);
    }
    picture.sprite_tiles = &scene_sprite_tiles;
    picture.sprite_small = 8;
    picture.sprite_large = 16;
    SceneFigureDrawAll();
    SceneSendSprites();
}

/*
 * @routine 7E:72FF SceneWhirlDrawIn
 * @routine 7E:7316 SceneWhirlDrawInOne
 * WHAT IT DOES: A frame task: draws the figures in to the middle of the screen, a dot a frame.
 */
void SceneWhirlDrawIn(void)
{
    for (unsigned i = 0; i < CALLER; i++) {
        figures[i].distance = fmaxf(figures[i].distance - 1.0f, 0.0f);
    }
}

/*
 * @routine 7E:76A5 SceneFigureCircle
 * @routine 7E:76BC SceneFigurePlace
 * WHAT IT DOES: A frame task: moves the three characters on along their circles.
 * HOW: The windows' script has the speed. The quarter of the circle a figure is in says which way it looks.
 */
void SceneFigureCircle(void)
{
    whirl.turned = fmodf(whirl.turned + scene_moving.whirl.circling, TURN);
    for (unsigned i = 0; i < CALLER; i++) {
        WhirledFigure *figure = &figures[i];
        float angle = figure->angle + whirl.turned;
        int eighth_on = (int)floorf(angle) + QUARTER_TURN / 2;

        figure->facing = whirl_looks[(unsigned)(eighth_on & (TURN - 1)) / QUARTER_TURN];
        figure->x = MIDDLE_X + figure->distance * SceneCosineFine(angle);
        figure->y = MIDDLE_Y + figure->distance * SceneSineFine(angle);
    }
}

static u32 room_tile(unsigned number)
{
    enum { ACROSS = 2, ROOM_COLUMNS = 8, ROOM_TILES_DOWN = 32 };
    unsigned room = number * ROOMS + figures[number].room;

    return room / ACROSS * ROOM_TILES_DOWN + room % ACROSS * ROOM_COLUMNS;
}

/*
 * @routine 7E:6E42 SceneFigureBuildPicture
 * @routine 7E:6E9E SceneFigureCopyTile
 * @routine 7E:7868 SceneFigureUpload
 * WHAT IT DOES: Puts the tiles of a figure's pose together, where a sprite of 16 dots wants them.
 */
static void make_pose(unsigned number)
{
    enum { NEXT_ROW = 16, DOTS = 8 };
    WhirledFigure *figure = &figures[number];
    const FigureLook *look = &character_looks[figure->look];
    const PoseSprite *sprites = figure_pose(look, figure->pose);
    const Tile *tiles = (const Tile *)(const void *)block(&figure_tiles, look->figure).at;
    u32 first;

    figure->room ^= 1;
    first = room_tile(number);
    for (u32 n = 0; n < look_sprites(look->size); n++) {
        for (u32 part = 0; part < 4; part++) {
            u16 entry = sprites[n].tiles[part];
            u32 at = first + 2 * n + (part & 1) + (part >> 1) * NEXT_ROW;
            Tile *to = tile_at(&scene_sprite_tiles, at);

            *to = tiles[entry & POSE_TILE];
            for (unsigned row = 0; row < DOTS && (entry & POSE_TILE_FLIPPED) != 0; row++) {
                for (unsigned column = 0; column < DOTS; column++) {
                    to->dots[row][column] = tiles[entry & POSE_TILE].dots[row][DOTS - 1 - column];
                }
            }
            tiles_changed(&scene_sprite_tiles, at, 1);
        }
    }
    figure->pose_made = figure->pose;
}

/*
 * @routine 7E:7787 SceneFigureDraw
 * @routine 7E:701E SceneFigureDrawSprites
 * @routine 7E:74DD SceneFigurePoseOffset
 * @routine 7E:74EB SceneFigureCharacterOffset
 * WHAT IT DOES: Draws one figure.
 */
static void draw(unsigned number)
{
    enum { PARTS = 256 };
    const WhirledFigure *figure = &figures[number];
    const FigureLook *look = &character_looks[figure->look];
    const PoseSprite *sprites = figure_pose(look, figure->pose);
    float x = floorf(figure->x), y = floorf(figure->y);

    for (u32 n = 0; n < look_sprites(look->size); n++) {
        SceneSpriteAdd((Sprite){
            .x = (s16)((int)x + sprites[n].dx), .y = (s16)((int)y + sprites[n].dy),
            .x_part = (u8)((figure->x - x) * PARTS), .y_part = (u8)((figure->y - y) * PARTS),
            .tile = (u16)(room_tile(number) + 2 * n), .palette = (u8)number, .priority = 3, .large = true
        });
    }
}

/*
 * @routine 7E:77AE SceneFigureStepPose
 * @routine 7E:77E7 SceneFigureFindMotion
 * WHAT IT DOES: Moves a figure's animation on: when the time of a pose is up, the next one comes.
 * HOW: After the last the first comes again. When it looks another way the animation begins again at once.
 */
static void step_pose(WhirledFigure *figure)
{
    const FigureAnimations *animations = &figure_animations[character_looks[figure->look].animation];
    unsigned first = whirl_motions[figure->look] * ANIMATION_STEPS;
    const u8 *poses;

    if (figure->facing != figure->facing_shown || figure->begins) {
        figure->facing_shown = figure->facing;
        figure->begins = false;
        figure->step = 0;
    } else if (--figure->frames_left != 0) {
        return;
    } else {
        figure->step++;
    }
    poses = &figure_animation_poses[animations->pose_first + figure->facing * animations->steps + first];
    if (figure->step >= ANIMATION_STEPS || poses[figure->step] == ANIMATION_POSE_END) {
        figure->step = 0;
    }
    figure->pose = poses[figure->step];
    figure->frames_left = figure_animation_times[animations->time_first + first + figure->step];
}

/*
 * @routine 7E:7721 SceneFigureDrawAll
 * @routine 7E:7774 SceneFigureNextTurn
 * WHAT IT DOES: A frame task: draws the four figures and moves their animations on.
 * HOW: The original had time for the tiles of one new pose a frame, for which the figures took turns.
 */
void SceneFigureDrawAll(void)
{
    for (unsigned i = 0; i < WHIRLED; i++) {
        if (figures[i].there) {
            if (figures[i].pose != figures[i].pose_made) {
                make_pose(i);
            }
            draw(i);
            step_pose(&figures[i]);
        }
    }
}
