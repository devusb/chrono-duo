/* figure_slots.c: the little figures that stand and walk in the menus: the party's members, the shop's people and the
   sign beside the order. Each has tiles, sprites and colours of its own. */
#include "data/btlgfx_actions_tables.h"
#include "data/field_figures_tables.h"
#include "menu/menu_core.h"
#include "menu/menu_party.h"

MenuFigure menu_figures[MENU_FIGURES];

/* What a figure shows when it has not been drawn yet. */
enum { NO_MOVEMENT = 0xFF, NO_POSE = ANIMATION_POSE_END };
enum { TO_PLAYER = 1 };                 /* a facing */
/* A figure's palette: the see-through colour, its own twelve, and those of the weapon in its hand. */
enum { FIRST_OWN_COLOUR = 1, WEAPON_COLOURS = 3, FIRST_WEAPON_COLOUR = FIRST_OWN_COLOUR + FIGURE_COLOURS,
       PALETTE_COLOURS = 16 };

static const FigureLook *look_of(const MenuFigure *figure)
{
    return figure->list == FIGURES_CHARACTERS ? &character_looks[figure->number % CHARACTER_LOOKS]
                                              : &person_looks[figure->number];
}

/* ---- colours ---- */

/*
 * @routine FF:F628 ShopFigureColours
 * @routine C2:F5ED MenuWeaponColours
 * @routine C2:CCB3 MenuOrderDarken
 * WHAT IT DOES: Gives a figure its colours, with those of the weapon a character has in hand, as they are or half as
 * bright: those who cannot use a ware, or have to stay where they are, stand in the dark.
 */
void MenuFigureLight(unsigned slot, bool dark)
{
    const MenuFigure *figure = &menu_figures[slot];
    u16 *colours = figure_palette(slot);
    const u16 *own = figure_colours[look_of(figure)->colours];
    const u16 *weapon = weapon_colours[game.characters[figure->number % CHARACTERS].weapon];

    for (unsigned n = 0; n < FIGURE_COLOURS; n++) {
        colours[FIRST_OWN_COLOUR + n] = own[n];
    }
    for (unsigned n = 0; n < WEAPON_COLOURS; n++) {
        colours[FIRST_WEAPON_COLOUR + n] = figure->list == FIGURES_CHARACTERS ? weapon[n] : 0;
    }
    for (unsigned n = FIRST_OWN_COLOUR; dark && n < PALETTE_COLOURS; n++) {
        colours[n] = half_as_bright(colours[n]);
    }
}

/*
 * @routine C2:F5A7 MenuFigureColours
 * WHAT IT DOES: Loads the seven characters' colours, and those of the weapons in their hands.
 */
void MenuFigureColours(void)
{
    for (unsigned slot = 0; slot < CHARACTERS; slot++) {
        MenuFigureLight(slot, false);
    }
}

/* ---- the slots ---- */

/*
 * @routine C2:F422 MenuFigureLoad
 * WHAT IT DOES: Makes a slot's figure another one: its tiles and its colours. It is there and seen, and begins its
 * movement anew.
 */
void MenuFigureLoad(unsigned slot)
{
    MenuFigure *figure = &menu_figures[slot];

    figure->there = true;
    figure->hidden = false;
    figure->still = false;
    figure->movement_shown = NO_MOVEMENT;
    figure->pose_shown = NO_POSE;
    MenuFigureLight(slot, false);
}

/*
 * @routine C2:F3CA MenuFiguresStart
 * WHAT IT DOES: Sets up the figures of the seven characters, standing and turned to the player, and leaves the two
 * slots behind them empty.
 */
void MenuFiguresStart(void)
{
    for (unsigned slot = 0; slot < MENU_FIGURES; slot++) {
        bool character = slot < CHARACTERS;

        menu_figures[slot] = (MenuFigure){
            .list = FIGURES_CHARACTERS, .number = (u8)(character ? slot : 0), .facing = TO_PLAYER,
            .palette = (u8)(FIGURE_PALETTE + slot), .movement_shown = NO_MOVEMENT, .pose_shown = NO_POSE
        };
        if (character) {
            MenuFigureLoad(slot);
        }
    }
}

static void stand(MenuFigure *figure)
{
    figure->movement = 0;
    figure->once = false;
    figure->still = false;
}

/*
 * @routine C2:F566 MenuCharactersHide
 * WHAT IT DOES: Makes the seven characters stand and hides them.
 */
void MenuCharactersHide(void)
{
    for (unsigned slot = 0; slot < CHARACTERS; slot++) {
        stand(&menu_figures[slot]);
        menu_figures[slot].there = true;
        menu_figures[slot].hidden = true;
    }
}

/*
 * @routine C2:F588 MenuFiguresClear
 * WHAT IT DOES: Empties the slots of the seven characters and of the shop's figure.
 */
void MenuFiguresClear(void)
{
    for (unsigned slot = 0; slot <= FIGURE_SHOP; slot++) {
        stand(&menu_figures[slot]);
        menu_figures[slot].there = false;
        menu_figures[slot].hidden = false;
    }
}

/* ---- the movements ---- */

/*
 * @routine C2:F6F7 MenuFigureStep
 * @routine C2:F6E0 MenuFigureMovementEnd
 * WHAT IT DOES: Begins the present step of a figure's movement. Behind the last one the movement begins anew, or goes
 * on from step_after when it is one that is done once.
 * HOW: A step that lasts no frames is the end. A movement may have more steps than the four of its row: it goes on into
 * the next one. One without any step is left as it is.
 */
static void begin_step(MenuFigure *figure)
{
    const FigureAnimations *all = &figure_animations[look_of(figure)->animation];

    for (unsigned tries = 0; tries < 2; tries++) {
        unsigned step = figure->movement * ANIMATION_STEPS + figure->step;
        u8 frames = step < all->steps ? figure_animation_times[all->time_first + step] : 0;

        if (frames != 0) {
            figure->frames_left = frames - 1;
            return;
        }
        figure->step = figure->once ? figure->step_after : 0;
    }
    figure->frames_left = 0;
}

/*
 * @routine C2:F69B MenuFigureNextStep
 * @routine C2:F69D MenuFigureMovement
 * WHAT IT DOES: Moves a figure on by a frame. Another movement than before begins at its first step; standing has no
 * other step.
 */
static void move_on(MenuFigure *figure)
{
    if (figure->movement != figure->movement_shown) {
        figure->movement_shown = figure->movement;
        figure->step = 0;
        begin_step(figure);
    } else if (figure->movement != 0 || figure->once) {
        if (figure->frames_left != 0) {
            figure->frames_left--;
            return;
        }
        figure->step++;
        begin_step(figure);
    }
}

/* The pose of the present step, by the way the figure looks. */
static u8 present_pose(const MenuFigure *figure)
{
    const FigureAnimations *all = &figure_animations[look_of(figure)->animation];

    unsigned step = figure->movement * ANIMATION_STEPS + figure->step;

    return figure_animation_poses[all->pose_first + figure->facing * all->steps + step];
}

/* ---- the picture ---- */

static void put_tile(Tile *to, const Tile *tiles, u16 tile)
{
    const Tile *from = &tiles[tile & POSE_TILE];
    unsigned last = COUNT(to->dots[0]) - 1;

    if (tile == 0) {
        *to = (Tile){ 0 };
        return;
    }
    for (unsigned row = 0; row < COUNT(to->dots); row++) {
        for (unsigned column = 0; column <= last; column++) {
            unsigned of = (tile & POSE_TILE_FLIPPED) != 0 ? last - column : column;

            to->dots[row][column] = from->dots[row][of];
        }
    }
}

/* The first of a sprite's four tiles in the block of its figure: eight sprites a row, each two tiles wide and high. */
static u16 sprite_tile(unsigned slot, unsigned sprite)
{
    enum { SPRITES_A_ROW = 8, TILES_A_ROW = 16 };

    return (u16)(SPRITE_TILES_FIGURES + slot * FIGURE_TILES + sprite / SPRITES_A_ROW * 2 * TILES_A_ROW
                 + sprite % SPRITES_A_ROW * 2);
}

/*
 * @routine C2:F75C MenuFigureTilesSend
 * WHAT IT DOES: Puts the tiles of a pose together in the figure's own block.
 */
static void MenuFigureTilesSend(unsigned slot, const FigureLook *look, const PoseSprite *pose)
{
    enum { TILES_A_ROW = 16 };
    static const u8 places[] = { 0, 1, TILES_A_ROW, TILES_A_ROW + 1 };
    const Tile *tiles = (const Tile *)(const void *)block(&figure_tiles, look->figure).at;

    for (unsigned sprite = 0; sprite < look_sprites(look->size); sprite++) {
        for (unsigned part = 0; part < COUNT(places); part++) {
            put_tile(tile_at(&menu_sprite_tiles, sprite_tile(slot, sprite) + places[part]), tiles,
                     pose[sprite].tiles[part]);
        }
    }
    tiles_changed(&menu_sprite_tiles, SPRITE_TILES_FIGURES + slot * FIGURE_TILES, FIGURE_TILES);
}

/*
 * @routine C2:F871 MenuFigureDraw
 * WHAT IT DOES: Shows a figure's sprites, each where its pose has it from the spot the figure stands on.
 */
static void MenuFigureDraw(unsigned slot)
{
    enum { BEHIND_LETTERS = 2 };
    MenuFigure *figure = &menu_figures[slot];
    const FigureLook *look = look_of(figure);
    u8 number = present_pose(figure);
    const PoseSprite *pose;

    if (number == NO_POSE) {
        return;
    }
    pose = figure_pose(look, number);
    if (number != figure->pose_shown) {
        figure->pose_shown = number;
        MenuFigureTilesSend(slot, look, pose);
    }
    for (unsigned sprite = 0; sprite < look_sprites(look->size); sprite++) {
        picture.sprites[SPRITES_FIGURES + slot * FIGURE_SPRITES + sprite] = (Sprite){
            .x = figure->x + pose[sprite].dx, .y = figure->y + pose[sprite].dy, .tile = sprite_tile(slot, sprite),
            .palette = figure->palette, .priority = BEHIND_LETTERS, .large = true, .shown = true
        };
    }
}

/* ---- the task ---- */

/*
 * @routine C2:F643 MenuFiguresTaskStart
 * WHAT IT DOES: Starts the task that moves and shows the figures.
 */
void MenuFiguresTaskStart(void)
{
    MenuTaskStart(SLOT_FIGURES, TASK_FIGURES);
}

/*
 * @routine C2:F657 MenuFiguresTask
 * WHAT IT DOES: Task: moves the figures on and shows them, frame after frame. One that is still stays in its pose; one
 * that is hidden goes on moving unseen.
 */
Flow MenuFiguresTask(void)
{
    for (unsigned slot = 0; slot < MENU_FIGURES; slot++) {
        MenuFigure *figure = &menu_figures[slot];

        if (!figure->there) {
            continue;
        }
        if (!figure->still) {
            move_on(figure);
        }
        if (!figure->hidden) {
            MenuFigureDraw(slot);
        }
    }
    return FLOW_WAITS;
}
