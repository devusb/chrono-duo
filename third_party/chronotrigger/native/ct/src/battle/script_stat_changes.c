/* Actions of the enemies' scripts that change the enemy's own figures: alone, or with something else he does. */
#include "battle/battle_enemies.h"
#include "btlgfx/btlgfx.h"

enum { MOST_FIGURE = 0xFF };

/*
 * @routine C1:A3D1 BattleChangeStat
 * WHAT IT DOES: Sets, raises or lowers figures of the enemy who acts, one after the other, within 0 and 255.
 */
void BattleChangeStat(const ScriptAction *action)
{
    unsigned n;

    for (n = 0; n < action->change_count; n++) {
        const ScriptChange *change = &action->changes[n];
        u8 *figure = fighter_field(&fighters[turn_actor], change->field);

        if (figure == NULL) {
            continue;
        }
        switch (change->way) {
        case CHANGE_SET:
            *figure = change->value;
            break;
        case CHANGE_ADD:
            *figure = change->value > MOST_FIGURE - *figure ? MOST_FIGURE : (u8)(*figure + change->value);
            break;
        case CHANGE_TAKE:
            *figure = change->value > *figure ? 0 : (u8)(*figure - change->value);
            break;
        }
    }
}

/*
 * @routine C1:A188 BattleScriptChangeOwnStats
 * @routine C1:9D1B BattleScriptSetOwnFigure
 * @routine C1:9D72 BattleScriptAddToOwnFigure
 * @routine C1:9F5A BattleScriptSetOwnFigures
 * @routine C1:9E63 BattleScriptSpeak
 * WHAT IT DOES: The enemy changes figures of his own, or none, and may say something. The script then goes on to its
 * next action.
 */
Flow BattleScriptChangeOwnStats(const ScriptAction *action)
{
    enum { CHANGES, SPEAKS };
    FlowStep *step = FLOW_ENTER_PLAIN();

    if (step->at == CHANGES) {
        BattleChangeStat(action);
        script_next_step = SCRIPT_GOES_ON;
        step->at = SPEAKS;
    }
    if (action->line != 0 && BattleGfxEnemySpeech(action->line) == FLOW_WAITS) {
        return FLOW_WAITS;
    }
    return flow_done();
}
