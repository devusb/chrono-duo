/*
 * event_run.c: running the objects' scripts: whose turn it is, how long a turn lasts, and the ways the game itself
 * starts one of an object's functions.
 */
#include "field/field_events.h"

enum { LEVEL_TALK = 1, LEVEL_IDLE = EVENT_LEVELS - 1 };

/* The game's own scripts count the arrivals of the party's members in two of the variables. They are the party's
   `sending` and `gathering`, by which the rest of the game goes, and are kept the same for every command. */
enum { VARIABLE_SENDING = 0xFE, VARIABLE_GATHERING = 0xFF };

/* Runs one command of the object at work. */
static EventNext run_command(u16 at)
{
    u16 *sending = &event_variables[VARIABLE_SENDING], *gathering = &event_variables[VARIABLE_GATHERING];
    u8 sending_before = field_party.sending, gathering_before = field_party.gathering;
    EventNext next;

    event_low_byte(sending, sending_before);
    event_low_byte(gathering, gathering_before);
    next = event_commands[EventByte(at)](at);
    if ((u8)*sending != sending_before) {
        field_party.sending = (u8)*sending;
    }
    if ((u8)*gathering != gathering_before) {
        field_party.gathering = (u8)*gathering;
    }
    return next;
}

/* Whether a command has left the place. A movie only comes in between. */
static bool place_is_left(void)
{
    return field_leaves.way != WAY_NONE && field_leaves.way != WAY_MOVIE;
}

/* Runs commands one after the other in one go up to the next 0, without heeding those that want to wait. False when one
   of them leaves the place, or a movie comes in front of one: then the script stands there. */
static bool run_to_end(u16 *at)
{
    while (EventByte(*at) != 0) {
        if (EventMovieBefore(*at)) {
            return false;
        }
        *at = run_command(*at).at;
        if (place_is_left()) {
            return false;
        }
    }
    return true;
}

/*
 * @routine C0:595C EventRunPlaceScript
 * WHAT IT DOES: Runs the script of the place itself, object 0, from its second function up to the first 0 command. That
 *   makes the place what the story has made of it.
 */
void EventRunPlaceScript(void)
{
    u16 at = EventFunction(0, 1);

    current_object = 0;
    (void)run_to_end(&at);
}

/*
 * @routine C0:597D EventRestartObject
 * WHAT IT DOES: Runs an object's start-up part and forgets whatever else its script was doing. All objects begin so,
 *   and the characters again when the party has changed.
 * HOW: The first of its functions runs in one go up to its 0 command. From behind that the object goes on by itself, at
 *   the last level: nothing is running, and nothing is saved. If a movie comes in the start-up part, the rest of it is
 *   run after the movie, as the object's first turns.
 */
void EventRestartObject(u8 object)
{
    FieldObject *of = &field_objects[object];
    u16 at = EventFunction(object, 0);

    current_object = object;
    if (run_to_end(&at)) {
        at++;
    }
    of->script_at = at;
    for (unsigned level = 0; level < EVENT_LEVELS; level++) {
        of->saved_at[level] = 0;
    }
    of->level = LEVEL_IDLE;
}

/* Whether an object's script is due for a turn. The count of frames to it goes on. */
static bool is_due(FieldObject *object)
{
    if (object->script_off) {
        return false;
    }
    if (object->script_countdown != 0) {
        object->script_countdown--;
    }
    return object->script_countdown == 0;
}

/*
 * @routine C0:59D9 EventQueueObjects
 * WHAT IT DOES: Decides which objects' scripts have a turn in this frame.
 * HOW: Every object has a number of frames from turn to turn, and a count that goes down. At 0 it is due, and the count
 *   begins anew, unless a turn of its is still to come. Who is out of play is passed over.
 */
void EventQueueObjects(void)
{
    for (unsigned n = 0; n < object_count; n++) {
        FieldObject *object = &field_objects[n];

        if (is_due(object) && !object->out_of_play && !object->in_queue) {
            object->in_queue = true;
            object->script_countdown = object->script_delay;
        }
    }
}

/*
 * @routine C0:5A93 EventRunObject
 * WHAT IT DOES: One object's turn: runs its script until a command says that the object is done for now, or until it
 *   has run as many as a turn has. Where it has come to is kept for the next turn.
 */
static void run_object(u8 number)
{
    FieldObject *object = &field_objects[number];
    EventNext next = event_go_on(object->script_at);

    current_object = number;
    for (unsigned left = EVENT_COMMANDS_A_TURN; next.more && left != 0; left--) {
        if (EventMovieBefore(next.at)) {
            break;
        }
        next = run_command(next.at);
        if (field_leaves.way != WAY_NONE) {
            break;
        }
    }
    object->script_at = next.at;
}

/*
 * @routine C0:5A46 EventRunQueue
 * WHAT IT DOES: Gives all objects that are due their turns: the leader first, the others in their order. When a script
 *   leaves the place, or lets a movie come, those behind it do not run any more; after a movie they are first.
 */
void EventRunQueue(void)
{
    u8 order[FIELD_OBJECTS];
    unsigned count = 0;

    /* Who comes first is settled before anybody runs: a script can put another into the lead. */
    for (int leaders = 1; leaders >= 0; leaders--) {
        for (unsigned n = 0; n < object_count; n++) {
            if (field_objects[n].in_queue && (field_objects[n].type == OBJECT_LEADER) == (leaders == 1)) {
                order[count++] = (u8)n;
            }
        }
    }
    for (unsigned n = 0; n < count && field_leaves.way == WAY_NONE; n++) {
        field_objects[order[n]].in_queue = false;
        run_object(order[n]);
    }
}

/*
 * WHAT IT DOES: Has an object run a function at a level of its own from now on. Where it was is kept for the level it
 *   was at, a movement under way is dropped, and its turn comes at once.
 */
void EventBeginFunction(u8 object, u8 level, u16 at)
{
    FieldObject *of = &field_objects[object];

    of->saved_at[of->level] = of->script_at;
    of->script_at = at;
    of->level = level;
    of->command_under_way = false;
    of->steps_left = 0;
    of->script_countdown = 0;
}

/*
 * @routine C0:5AC5 EventTalkToObject
 * WHAT IT DOES: Starts the function an object has for being talked to or looked at. Nothing happens if it cannot be
 *   called, or is busy with something as urgent as talk or more so.
 */
void EventTalkToObject(u8 object)
{
    const FieldObject *of = &field_objects[object];

    if (of->functions_off || of->out_of_play || of->script_off || of->level <= LEVEL_TALK) {
        return;
    }
    EventBeginFunction(object, LEVEL_TALK, EventFunction(object, 1));
}

/*
 * @routine C0:5B1F EventStartGathering
 * WHAT IT DOES: Makes one of the party's followers run the first of the game's own little scripts, that goes to the
 *   leader. It comes before everything else the follower may be doing, unless that is as urgent.
 */
void EventStartGathering(u8 object)
{
    const FieldObject *of = &field_objects[object];

    if (!of->out_of_play && of->level != 0) {
        EventBeginFunction(object, 0, OWN_SCRIPT_GATHER);
    }
}
