/* song_play.c: asking for a song, and for the same one anew. */
#include "data/sound_tables.h"
#include "sound/message.h"

static u8 asked_song = SOUND_NO_SONG;   /* the last one, unless the music was stopped since */
static bool asked_second_part;

void SoundForgetSong(void)
{
    asked_song = SOUND_NO_SONG;
}

/*
 * @routine C7:01A1 SoundPlaySong
 * @routine C7:0A39 SoundAnnounceSong
 * @routine C7:0734 SoundSongKeepsOther
 * WHAT IT DOES: Asks for a song. The sound program lets it go on if it is playing already. One past the last does
 * nothing.
 * HOW: The record has room for songs that always keep the one before them, and names none.
 */
void SoundPlaySong(u8 song, bool second_part, bool keep_before)
{
    if (song >= sound_song_count) {
        return;
    }
    asked_song = song;
    asked_second_part = second_part;
    SoundSend((SoundMessage){ .kind = MESSAGE_SONG, .sound = song, .second_part = second_part,
                              .keep_before = keep_before });
}

void SoundPlayAnew(void)
{
    u8 song = asked_song;
    bool second_part = asked_second_part;

    SoundSendDirect(SOUND_PAUSE, false, 0, 0);
    SoundRequest(SOUND_STOP_ALL, 0, 0, 0);
    SoundRequest(SOUND_VOLUME, 0, SOUND_FULL, 0);
    if (song != SOUND_NO_SONG) {
        SoundPlaySong(song, second_part, false);
    }
}
