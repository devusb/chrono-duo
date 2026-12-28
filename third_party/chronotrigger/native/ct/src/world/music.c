/* music.c: the songs and sounds of the world map: the steps of the scripts for them, and the song that goes with a
   region. */
#include "sound/sound.h"
#include "world/world_effects.h"
#include "world/world_map.h"
#include "world/world_people.h"
#include "world/world_scripts.h"

enum { BIG_TILE = 16 };

/* While the story has it so, one song plays everywhere: the one that the game notes as playing. */
static bool one_song_everywhere(void)
{
    return game.story[STORY_BATTLE_SONG_OFF] != 0;
}

static u8 song_of_region(int column, int row)
{
    return one_song_everywhere() ? game.song : world_map.region_songs[WorldReadRegion(column, row)];
}

static void play(u8 song)
{
    game.travel.song = song;
    SoundRequest(SOUND_SONG, song, SOUND_FULL, SOUND_MIDDLE);
}

/*
 * @routine C2:18C7 WorldScriptSound
 * @routine C2:18D0 WorldScriptSoundOther
 * @routine C2:18D7 WorldScriptSoundOrder
 * @routine C2:191F WorldScriptSoundAny
 *
 * WHAT IT DOES: A script's step: a request to the sound program, with its three values.
 */
WorldScriptGoes WorldStepSound(WorldObject *object, const WorldStep *step)
{
    (void)object;
    SoundRequest(step->what, (u8)step->x, (u8)(step->x >> 8), (u8)(step->x >> 16));
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:18F1 WorldScriptSongIfFree
 * @routine C2:18F9 WorldScriptSong
 *
 * WHAT IT DOES: A script's step: starts a song. By one of its two kinds only where the story does not have one song
 * play everywhere.
 */
WorldScriptGoes WorldStepSong(WorldObject *object, const WorldStep *step)
{
    enum { ONLY_IF_FREE = 1 };

    (void)object;
    if (step->to != ONLY_IF_FREE || !one_song_everywhere()) {
        game.travel.song = step->what;
        SoundRequest(SOUND_SONG, step->what, SOUND_FULL, SOUND_FULL);
    }
    return SCRIPT_GOES_ON;
}

/*
 * @routine C2:2F0F WorldStartRegionSong
 *
 * WHAT IT DOES: Starts the song of the region where the party arrives. World scripts run it.
 */
void WorldStartRegionSong(WorldObject *object, s32 given)
{
    (void)object;
    (void)given;
    play(song_of_region(game.arrival.x / 2, game.arrival.y / 2));
}

/*
 * @routine C2:2F4E WorldOrderPictureSong
 *
 * WHAT IT DOES: Starts the song of the region in the middle of the picture.
 */
void WorldOrderPictureSong(void)
{
    enum { MIDDLE_COLUMN = 8, MIDDLE_ROW = 7 };

    play(song_of_region(world_map.layers[0].x / BIG_TILE + MIDDLE_COLUMN,
        world_map.layers[0].y / BIG_TILE + MIDDLE_ROW));
}

/* ---- the object that keeps the music right ---- */

typedef enum MusicState { MUSIC_BEGINS, MUSIC_WATCHES, MUSIC_FADES } MusicState;

/* The song of where the leader's feet are, a big tile up. */
static u8 song_underfoot(void)
{
    return song_of_region(game.travel.walkers[0].x / BIG_TILE, game.travel.walkers[0].y / BIG_TILE - 1);
}

/*
 * @routine C2:2FAE WorldMusicWatch
 *
 * WHAT IT DOES: Watches whether the party has walked into a region with another song, and then fades the music out.
 *
 * HOW: Only on foot, while nothing else goes on. Where one song plays everywhere it is that one that is asked for, in
 * every frame: the sound program lets it go on.
 */
static void watch(WorldObject *music)
{
    enum { FADE_TIME = 12 };
    WorldMainState state = world_map.main_state;
    u8 song;

    if (one_song_everywhere()) {
        play(game.song);
        return;
    }
    if ((state != WORLD_BEGINS && state != WORLD_WALKS && state != WORLD_SCENE) || game.travel.by != BY_FOOT) {
        return;
    }
    song = song_underfoot();
    if (song != game.travel.song) {
        SoundRequest(SOUND_SONG_VOLUME, FADE_TIME, 0, 0);
        music->goal = song;             /* wherever the party walks while the old one fades */
        music->frames = 0;
        music->state = MUSIC_FADES;
    }
}

/*
 * @routine C2:303C WorldMusicFadeOut
 * @routine C2:304F WorldMusicFadeIn
 * @routine C2:3076 WorldOrderRegionSong
 *
 * WHAT IT DOES: Gives the old song a second to fade, then starts the region's song at full volume and goes on watching.
 */
static void fade(WorldObject *music)
{
    enum { ONE_SECOND = 60 };

    if (music->frames < ONE_SECOND) {
        return;
    }
    play((u8)music->goal);
    SoundRequest(SOUND_SONG_VOLUME, 0, SOUND_FULL, 0);
    music->state = MUSIC_WATCHES;
}

/*
 * @routine C2:2F94 WorldMusicRun
 * @routine C2:2FA5 WorldMusicStart
 *
 * WHAT IT DOES: A frame of the object that keeps the music right for the region that the party walks in.
 */
bool WorldMusicRun(WorldObject *music)
{
    switch ((MusicState)music->state) {
    case MUSIC_BEGINS:
        music->state = MUSIC_WATCHES;
        watch(music);
        break;
    case MUSIC_WATCHES:
        watch(music);
        break;
    case MUSIC_FADES:
        fade(music);
        break;
    }
    return false;
}
