/*
 * world_people.h: the party on foot, how it gets on its craft and off again, and the Dactyls.
 *
 * game.travel.walkers has the places of the three, the leader's being the party's. What each does goes by
 * game.travel.by and game.travel.guidance; when one of the two has changed since the frame before, they begin anew
 * (state 0). WorldTravelRun, which runs after them, notes both for the next frame.
 */
#ifndef CT_WORLD_PEOPLE_H
#define CT_WORLD_PEOPLE_H

#include "world/world_objects.h"

typedef enum WorldTravelBy {            /* game.travel.by */
    BY_FOOT = 0, BY_NOTHING = 1, BY_EPOCH = 2, BY_DACTYLS = 3, BY_GETTING_ON = 4, BY_GETTING_OFF = 5
} WorldTravelBy;
/* game.travel.craft: BY_EPOCH or BY_DACTYLS, the one got on or off */
typedef enum WorldGuidance { LED_BY_PAD, LED_BY_SCRIPT } WorldGuidance;
/* game.travel.place_signs */
enum { SIGN_LOOK = 1, SIGN_ON_MARK = 2 };       /* look for exits and events; the leader is on a marked tile */
/* the lowest two bits of epoch_status and dactyl_status: how many are aboard */
enum { ABOARD = 3 };
/* game.travel.dactyl_status */
enum { DACTYLS_COME_DOWN = 0x20, DACTYLS_UNDER_WAY = 0x40, DACTYLS_THERE = 0x80 };

/* What the scripts give an object that they start here: numbers[NUMBER_WHICH] is 1 or 2, for the first or the second
   follower, the Dactyl under them and its shadow. The pictures of somebody who walks count the steps in
   numbers[NUMBER_STEPS], which says with which foot the next one begins. */
enum { NUMBER_WHICH = 2, NUMBER_STEPS = 4 };

WorldObjectRun WorldTravelRun, WorldPlaceWatchRun, WorldLeaderRun;
WorldObjectRun WorldFollowerRun;
WorldObjectRun WorldDactylRun, WorldDactylShadowRun;
WorldObjectRun WorldWingDactylRun, WorldWingShadowRun;

/* ---- steps and tiles, for all that walks and flies (walker_steps.c) ---- */

WorldGround WorldGroundRound(int x, int y);             /* the four small tiles round a place in dots */
WorldGround WorldGroundBelow(int x, int y);             /* the two under those, as above_left and above_right */
static inline u8 world_any_ground(WorldGround ground)
{
    return ground.above_left | ground.above_right | ground.left | ground.right;
}
bool WorldGroundIsMarked(WorldGround ground);           /* both upper ones */
bool WorldGroundBlocksWalking(WorldGround ground);      /* one of the upper ones */
void WorldTargetNextTile(WorldObject *object);          /* 8 dots on by its speed's way, round the world */
bool WorldAtTarget(const WorldObject *object);
void WorldPartyTileFromPlace(void);                     /* game.arrival's x and y by the leader's place */
static inline void world_walker_stops(WorldObject *object)
{
    object->x_speed = 0;
    object->y_speed = 0;
}
/* A look for whoever is on the map, sorted by height. In one of the worlds those who walk are drawn over everything
   that those who fly are over elsewhere: WorldWalkerDepth. */
enum { DEPTH_ON_GROUND = 2, DEPTH_IN_AIR = 3 };
u8 WorldWalkerDepth(void);
void WorldWalkerLook(WorldObject *object, u8 depth, u8 palette, u16 tile);
void WorldWalkerSpeed(WorldObject *object, u8 way);     /* a dot a frame that way */
/* The two layers go along with the one who leads, by its speed in whole dots. */
void WorldPictureGoesAlong(const WorldObject *object);

void WorldTrailFill(void);
void WorldTrailAdd(const WorldObject *leader);
Spot WorldTrailPlace(unsigned back);                    /* 1: the newest */

/* The pictures, by the character. The first two set walk.moves, too. */
void WorldWalkerShowWalking(WorldObject *object, u8 character);
void WorldWalkerShowStanding(WorldObject *object, u8 character);
void WorldWalkerTurn(WorldObject *object, u8 way, u8 character);        /* walking that way, unless it does already */
void WorldWalkerIdles(WorldObject *object, unsigned member, u8 waiting_picture);        /* a frame of standing about */

/* ---- between these files ---- */

bool WorldLeaderBoards(WorldObject *leader);            /* leader_boarding.c */
bool WorldLeaderLeavesCraft(WorldObject *leader);
void WorldCraftCountBoarder(void);
void WorldPlaceTriggersRun(void);                       /* leader_place_triggers.c */

static inline unsigned world_which(const WorldObject *object) { return object->numbers[NUMBER_WHICH]; }
bool WorldFollowerBoards(WorldObject *follower);        /* follower_boarding.c */
bool WorldFollowerLeavesCraft(WorldObject *follower);
void WorldFollowerPlan(WorldObject *follower);          /* follower_path.c: the way to walk.target_x and target_y */
void WorldFollowerTargetTrail(WorldObject *follower);   /* follower_walk.c */
void WorldFollowerSetsOut(WorldObject *follower);       /* on the first leg of the planned way */
bool WorldFollowerWalks(WorldObject *follower);         /* a frame of it; true: there was none of it left */
void WorldFollowerShowStanding(WorldObject *follower);

/* The Dactyls rise for so many frames and come down for so many, and are so far above the tile they hover over. */
enum { DACTYL_RISE_FRAMES = 48, DACTYL_SINK_FRAMES = 49, DACTYL_HEIGHT = 24 };
enum { PICTURE_DACTYL_ON_GROUND = 0x24 };
static inline Spot world_spot_below(Spot spot, int dots) { return (Spot){ spot.x, (u16)world_wrap_y(spot.y + dots) }; }
/* Where the followers' two are, 16.16 dots: game.travel.wings with its fractions, for their shadows. */
typedef struct WorldExactPlace { s32 x, y; } WorldExactPlace;
extern WorldExactPlace world_wings_exact[PARTY - 1];
/* To a place in 48 frames, which becomes its target (dactyl_followers.c). */
void WorldObjectSpeedFor48Frames(WorldObject *object, Spot to);

/* What the button to act does here, for the touch controls: the craft beside the leader. */
bool WorldEpochInReach(void);                           /* travel_change.c */
bool WorldDactylsInReach(void);

#endif
