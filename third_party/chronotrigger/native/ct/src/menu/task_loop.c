/* task_loop.c: the menus' tasks: eight of them take turns within a frame, each a chain of routines of its own. */
#include "menu/menu_core.h"
#include "menu/menu_gear.h"
#include "menu/menu_items.h"
#include "menu/menu_party.h"
#include "menu/menu_saves.h"
#include "menu/menu_settings.h"
#include "menu/menu_shops.h"
#include "menu/menu_tech.h"

u8 menu_screen, menu_step;

typedef struct TaskSlot {
    u8 task;                            /* MenuTask */
    bool begins;                        /* at its next turn, from its beginning */
    bool held;
    FlowChain chain;
} TaskSlot;
static TaskSlot slots[MENU_SLOTS];

static Flow (*const tasks[MENU_TASKS])(void) = {
    [TASK_FADE_IN] = MenuFadeInTask, [TASK_MAIN] = MenuMainTask, [TASK_SPRITES] = MenuSpriteTask,
    [TASK_HELP] = MenuHelpTask, [TASK_SETTING_TEXT] = MenuSettingTextTask,
    [TASK_SETTING_CHOICE] = MenuSettingChoiceTask,
    [TASK_EXCHANGE_SONG] = MenuExchangeSongTask, [TASK_EXCHANGE_PATTERN] = MenuExchangePatternTask,
    [TASK_SCROLL_BAR] = MenuScrollBarTask, [TASK_FIGURES] = MenuFiguresTask, [TASK_BAG_HAND] = MenuBagHandTask,
    [TASK_ORDER_HAND] = MenuOrderHandTask, [TASK_SHOP_HAND] = MenuShopHandTask, [TASK_ALL_HANDS] = MenuAllHandsTask,
    [TASK_NUMBERS] = MenuNumbersTask
};

/* Each screen's steps, by menu_step. */
enum { STEPS_MOST = 9 };
static Flow (*const screen_steps[MENU_SCREENS][STEPS_MOST])(void) = {
    [SCREEN_MAIN] = { MenuMainBegin, MenuMainChoose },
    [SCREEN_EQUIPMENT] = { MenuEquipBegin, MenuEquipChooseMember, MenuEquipChoosePlace, MenuEquipChooseItem },
    [SCREEN_ITEMS] = { MenuItemsBegin, MenuItemsChooseAction, MenuItemsChooseFirst, MenuItemsChooseSecond,
                       MenuItemsSort, MenuItemsShowFacts },
    [SCREEN_TECHNIQUES] = { MenuTechsBegin, MenuTechsDrawWindows, MenuTechsChooseMember, MenuTechsChooseTech,
                            MenuTechsChooseTarget },
    [SCREEN_SETTINGS] = { MenuSettingsStart, MenuSettingsStep, MenuSettingsButtonsStep, MenuSettingsGaugeStep },
    [SCREEN_ORDER] = { MenuOrderStart, MenuOrderTakeStep, MenuOrderPutStep },
    [SCREEN_SAVING] = { MenuSaveStart, MenuSaveSlotStep, MenuSaveQuestionStep, MenuSaveNoticeStep },
    [SCREEN_EXCHANGE] = { MenuExchangeOpen, MenuExchangeStep, MenuOrderPutStep },
    [SCREEN_SAVE_ALONE] = { MenuSaveAloneStart, MenuSaveAloneStep, MenuSaveQuestionStep, MenuSaveNoticeStep },
    [SCREEN_SHOP] = { ShopStart, ShopCommandStep, ShopBuyStep, ShopSellStep, ShopSellCountStep, ShopBuyCountStep,
                      ShopMemberStep, ShopWornStep, ShopPutOnStep },
    [SCREEN_NAMING] = { MenuNameStart, MenuNameStep, MenuModeStep, MenuNameShow, MenuNameNoticeStep },
    [SCREEN_FILES] = { MenuFileStart, MenuFileStep, MenuFileFinishedStep, MenuFileDeleteStep },
    [SCREEN_LEAVE] = { MenuLeave }
};

/*
 * @routine C2:8249 MenuTaskStart
 * WHAT IT DOES: Starts a task in a slot, in place of the one that was there. It begins at the slot's next turn, which
 * is in this frame when a slot before it has the turn now.
 */
void MenuTaskStart(MenuSlot slot, MenuTask task)
{
    slots[slot].task = (u8)task;
    slots[slot].begins = true;
    slots[slot].held = false;
}

/*
 * @routine C2:8255 MenuTasksStop
 * WHAT IT DOES: Stops several tasks.
 */
void MenuTasksStop(u8 which)
{
    for (unsigned slot = 0; slot < MENU_SLOTS; slot++) {
        if ((which & SLOT_BIT(slot)) != 0) {
            slots[slot].task = TASK_NONE;
        }
    }
}

bool MenuTaskRuns(MenuSlot slot)
{
    return slots[slot].task != TASK_NONE;
}

void MenuTaskHold(MenuSlot slot, bool held)
{
    slots[slot].held = held;
}

/*
 * @routine C2:822B MenuTaskPauseFrames
 * WHAT IT DOES: The running task waits for some frames: the end of a movement, or a moment that is meant to be seen.
 */
Flow MenuTaskPauseFrames(u8 frames)
{
    enum { BEGIN, WAITING };
    struct { u8 left; } *k;
    FlowStep *step = FLOW_ENTER(k);

    switch (step->at) {
    case BEGIN:
        k->left = frames != 0 ? frames : 1;
        step->at = WAITING;
        /* fall through */
    case WAITING:
        if (k->left != 0) {
            k->left--;
            return flow_wait();
        }
    }
    return flow_done();
}

/*
 * @routine C2:81D1 MenuTaskTry
 * @routine C2:81E8 MenuTaskRun
 * @routine C2:8216 MenuTaskEnd
 * @routine C2:8236 MenuTaskStop
 * WHAT IT DOES: Gives a slot's task its turn. One that is over leaves the slot free, unless it has started another
 * there. HOW: A task that stops its own slot and waits goes on nevertheless: so the menus can stop everything and still
 * fade out.
 */
static void MenuTaskTurn(TaskSlot *slot)
{
    u8 task = slot->task;

    if (task == TASK_NONE || slot->held) {
        return;
    }
    if (slot->begins) {
        slot->begins = false;
        flow_chain_restart(&slot->chain);
    }
    if (flow_chain_run(&slot->chain, tasks[task]) == FLOW_WAITS) {
        if (!slot->begins) {
            slot->task = task;
        }
    } else if (!slot->begins) {
        slot->task = TASK_NONE;
    }
}

/*
 * @routine C2:81B9 MenuTasksNextFrame
 * @routine C2:81DA MenuTaskNextSlot
 * WHAT IT DOES: Gives all tasks their turns of a frame, from the first slot to the last.
 */
void MenuTasksTurn(void)
{
    for (unsigned slot = 0; slot < MENU_SLOTS; slot++) {
        MenuTaskTurn(&slots[slot]);
    }
}

/*
 * @routine C2:8190 MenuTasksBegin
 * WHAT IT DOES: Sets the menus' tasks going: the main task, which runs the screens, and the hand's.
 */
void MenuTasksBegin(void)
{
    MenuTasksStop(0xFF);
    menu_step = 0;
    MenuTaskStart(SLOT_MAIN, TASK_MAIN);
    MenuTaskStart(SLOT_HAND, TASK_SPRITES);
}

/*
 * @routine C2:826F MenuMainTask
 * @routine C2:826C MenuMainTaskPause
 * WHAT IT DOES: The main task: runs the present step of the present screen, once a frame. A step that waits goes on in
 * the next frame, whichever step comes after it.
 */
Flow MenuMainTask(void)
{
    enum { NEXT_STEP, IN_STEP };
    struct { u8 screen, step; } *k;
    FlowStep *step = FLOW_ENTER(k);

    if (step->at == NEXT_STEP) {
        k->screen = menu_screen;
        k->step = menu_step;
        step->at = IN_STEP;
    }
    if (screen_steps[k->screen][k->step]() == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    step->at = NEXT_STEP;
    return flow_wait();
}
