/* scene_tasks.c: the scenes' two lists of tasks, one for each frame and one for each vertical blank. */
#include <string.h>

#include "scene/scene_routines.h"
#include "scene/scene_state.h"

enum { FRAME_TASKS = 16, BLANK_TASKS = 8 };

static u8 frame_tasks[FRAME_TASKS], blank_tasks[BLANK_TASKS];   /* SceneRoutine; RUN_NONE where nothing stands */
static u8 running;                      /* the place of the task that is at work */
static bool blank_runs;                 /* in which of the lists */

static void put_in(u8 *list, unsigned places, SceneRoutine task)
{
    for (unsigned i = 0; i < places; i++) {
        if (list[i] == RUN_NONE) {
            list[i] = (u8)task;
            return;
        }
    }
}

static void take_out(u8 *list, unsigned places, SceneRoutine task)
{
    for (unsigned i = 0; i < places; i++) {
        if (list[i] == task) {
            list[i] = RUN_NONE;
            return;
        }
    }
}

/*
 * @routine 7E:395E SceneAddFrameTask
 * @routine C3:0CE2 ScenePutInFrameTask
 * WHAT IT DOES: Puts a routine into the list of those that run every frame, from the next one on.
 */
void SceneAddFrameTask(SceneRoutine task)
{
    put_in(frame_tasks, FRAME_TASKS, task);
}

/*
 * @routine 7E:3934 SceneRemoveFrameTask
 * @routine C3:0CB8 SceneTakeOutFrameTask
 * WHAT IT DOES: Takes a routine out of the list of those that run every frame.
 */
void SceneRemoveFrameTask(SceneRoutine task)
{
    take_out(frame_tasks, FRAME_TASKS, task);
}

/*
 * @routine 7E:3974 SceneAddBlankTask
 * @routine C3:0CF8 ScenePutInBlankTask
 * WHAT IT DOES: Puts a routine into the list of those that run in every vertical blank.
 */
void SceneAddBlankTask(SceneRoutine task)
{
    put_in(blank_tasks, BLANK_TASKS, task);
}

/*
 * @routine 7E:3949 SceneRemoveBlankTask
 * @routine C3:0CCD SceneTakeOutBlankTask
 * WHAT IT DOES: Takes a routine out of the list of those that run in every vertical blank.
 */
void SceneRemoveBlankTask(SceneRoutine task)
{
    take_out(blank_tasks, BLANK_TASKS, task);
}

/*
 * @routine 7E:7EF1 SceneFrameTasksCopy
 * @routine 7E:7EF8 SceneFrameTasksClear
 * WHAT IT DOES: Gives the frame a new list of tasks.
 */
void SceneFrameTasks(const u8 *tasks, unsigned count)
{
    memset(frame_tasks, RUN_NONE, sizeof frame_tasks);
    if (count != 0) {
        memcpy(frame_tasks, tasks, count);
    }
}

/*
 * @routine 7E:7F05 SceneVblankTasksClear
 * WHAT IT DOES: Empties both lists of tasks.
 */
void SceneNoTasks(void)
{
    memset(frame_tasks, 0, sizeof frame_tasks);
    memset(blank_tasks, 0, sizeof blank_tasks);
}

/*
 * @routine 7E:39A7 SceneEndFrameTask
 * @routine 7E:39DE SceneEndBlankTask
 * WHAT IT DOES: The running task is done for good: it is taken off its list.
 */
void SceneEndTask(void)
{
    SceneReplaceTask(RUN_NONE);
}

/*
 * @routine 7E:39B1 SceneReplaceFrameTask
 * WHAT IT DOES: The running task leaves its place to another, from the next frame on.
 */
void SceneReplaceTask(SceneRoutine task)
{
    (blank_runs ? blank_tasks : frame_tasks)[running] = (u8)task;
}

/*
 * @routine 7E:398A SceneRunFrameTasks
 * @routine 7E:398F SceneRunFrameTask
 * @routine 7E:399F SceneNextFrameTask
 * WHAT IT DOES: Runs the frame's tasks, one after the other.
 * HOW: The list that is gone through is a copy, so that what a task changes in it counts from the next frame on.
 */
void SceneRunFrameTasks(void)
{
    u8 now[FRAME_TASKS];

    memcpy(now, frame_tasks, sizeof now);
    blank_runs = false;
    for (running = 0; running < FRAME_TASKS; running++) {
        SceneRunRoutine((SceneRoutine)now[running]);
    }
}

/*
 * @routine 7E:39BE SceneRunBlankTasks
 * @routine 7E:39C3 SceneRunBlankTask
 * @routine 7E:39D6 SceneNextBlankTask
 * WHAT IT DOES: Runs the tasks of the vertical blank, one after the other.
 * HOW: The list is the living one, so that a task put into it further on runs in the same blank.
 */
void SceneRunBlankTasks(void)
{
    blank_runs = true;
    for (running = 0; running < BLANK_TASKS; running++) {
        SceneRunRoutine((SceneRoutine)blank_tasks[running]);
    }
}
