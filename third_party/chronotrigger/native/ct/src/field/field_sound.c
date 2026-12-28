/* field_sound.c: what the map itself asks of the sound program: a place's music, doors and chests, and the change of
   music around a battle. */
#include "field/field.h"
#include "field/field_frame.h"
#include "field/field_objects.h"
#include "sound/sound.h"

/*
 * @routine C0:1B53 FieldStartMusic
 * WHAT IT DOES: Starts the music of the place that is being entered.
 * HOW: The place's record names the song; a number with the top bit set leaves the music as it is. Its volume is set to
 *   full first. If the story says that the music is to be kept, the song that was playing is asked for again.
 */
void FieldStartMusic(void)
{
    enum { MUSIC_STAYS = 0x80 };

    if (game.story[STORY_BATTLE_SONG_OFF] == 0) {
        SoundRequest(SOUND_SONG_VOLUME, 0, SOUND_FULL, 0xFF);
        if (place_record->song & MUSIC_STAYS) {
            return;
        }
        game.song = place_record->song;
    }
    SoundRequest(SOUND_SONG, game.song, 0, 0);
}

/*
 * @routine C0:1B92 FieldPlaySoundAtLeader
 * WHAT IT DOES: Plays a sound that comes from where the party's leader stands on the original's screen.
 */
static void play_at_leader(u8 sound)
{
    const FieldObject *leader = party_object(0);

    SoundRequest(SOUND_EFFECT_LOWER, sound, leader == NULL ? SOUND_MIDDLE : (u8)leader->screen_x, 0);
}

/*
 * @routine C0:1B90 FieldPlayDoorSound
 * WHAT IT DOES: Plays the sound of an opening door. A place can have its own.
 */
void FieldPlayDoorSound(void)
{
    play_at_leader(field_doors.door_sound);
}

/*
 * @routine C0:1BA7 FieldPlayChestSound
 * WHAT IT DOES: Plays the sound of an opening chest. A place can have its own.
 */
void FieldPlayChestSound(void)
{
    play_at_leader(field_doors.chest_sound);
}

/*
 * @routine C0:1BAB FieldStartBattleMusic, C0:0008 FieldEnterBattleMusic
 * WHAT IT DOES: Changes from the place's music to the battle's.
 * HOW: Usually the place's song is kept, so that it can be taken up again later. A battle whose options let the music
 *   play on only changes the set of effects.
 */
void FieldBattleMusic(void)
{
    if (battle_request.options & BATTLE_MUSIC_PLAYS_ON) {
        SoundRequest(SOUND_EFFECT_SET, SOUND_SET_OF_BATTLES, 0, 0);
        return;
    }
    SoundWantEffectSet(SOUND_SET_OF_BATTLES);
    SoundRequest(SOUND_SONG_KEEP, battle_song, 0, 0);
}

/* Silence, the song, and then its volume and that of the effects up again, the song's in so many steps. */
static void change_song(SoundCommand command, u8 song, u8 steps)
{
    SoundWantEffectSet(SOUND_SET_OF_PLACES);
    SoundRequest(SOUND_SONG_VOLUME, 0, 0, 0xFF);
    SoundRequest((u8)command, song, 0, 0);
    SoundRequest(SOUND_SONG_VOLUME, steps, SOUND_FULL, 0xFF);
    SoundRequest(SOUND_EFFECT_VOLUME, 0, SOUND_FULL, 0);
    SoundRequest(SOUND_EFFECT_LOWER_VOLUME, 0, SOUND_FULL, 0);
}

/*
 * @routine C0:1BE6 FieldBringMusicBack, C0:000B FieldEnterMusicBack
 * WHAT IT DOES: Changes the music after a battle: back to the place's song, or to the song of defeat.
 * HOW: The place's song is taken up where it was left. After a lost battle that is not allowed the song of defeat is
 *   played instead and rises more slowly. When the music played on through the battle, only the set of effects changes
 *   back.
 */
void FieldMusicBack(void)
{
    enum { SONG_OF_DEFEAT = 0x26, STEPS_OF_DEFEAT = 0x80, STEPS_OF_PLACE = 0x40 };

    if (game.story[STORY_BATTLE_RESULT] == BATTLE_LOST && !(battle_request.options & BATTLE_MAY_BE_LOST)) {
        change_song(SOUND_SONG_KEEP, SONG_OF_DEFEAT, STEPS_OF_DEFEAT);
    } else if (battle_request.options & BATTLE_MUSIC_PLAYS_ON) {
        SoundRequest(SOUND_EFFECT_SET, SOUND_SET_OF_PLACES, 0, 0);
    } else {
        change_song(SOUND_SONG_SECOND_PART, game.song, STEPS_OF_PLACE);
    }
}
