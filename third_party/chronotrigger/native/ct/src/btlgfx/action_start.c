/*
 * action_start.c: what an action needs to be seen: which script, pictures, colours and frames belong to it, and the
 * start of its script's sixteen parts. The data has all of it by numbers (data/btlgfx_actions_tables.h), so nothing is
 * looked for or unpacked here.
 */
#include "btlgfx/btlgfx_menus.h"
#include "btlgfx/btlgfx_screen.h"
#include "btlgfx/btlgfx_scripts.h"
#include "data/btlgfx_actions_tables.h"

/* What is still to be started: the look, and the script that goes with it. */
typedef struct Chosen { const ActionArt *art; unsigned script; } Chosen;

/*
 * @routine C1:432C BattleGfxStartAttack
 * WHAT IT DOES: Finds the look of a plain attack.
 * HOW: For a member the weapon in hand gives the look and the character the script. Each has three of them: for a
 *   critical hit, for a blow at somebody who can be walked to, and for one from afar. An enemy has two attacks.
 */
static Chosen BattleGfxStartAttack(void)
{
    u8 actor = battle_action.actor;
    BlowLook look;
    const ActionArt *art;

    if (is_enemy(actor)) {
        art = &enemy_attack_looks[enemy_figures[actor - FIRST_ENEMY].kind][battle_action.number != 0];
        return (Chosen){ art, art->script };
    }
    BattleGfxMarkTakenSquares();
    BattleGfxAimAttacker();
    action_show.weapon = fighters[actor].weapon;
    look = battle_action.critical ? BLOW_CRITICAL : action_show.attack_reach == 0 ? BLOW_FROM_AFAR : BLOW_NEAR;
    return (Chosen){
        &weapon_looks[action_show.weapon][look], character_attack_scripts[look][member_figures[actor].character]
    };
}

/*
 * @routine C1:45A0 BattleGfxStartTech, C1:475B BattleGfxStartItem
 * WHAT IT DOES: Finds the look of any action by its kind and number: of a technique, the party's or an enemy's, of an
 *   item, or of an attack. ACTION_NOTHING has none.
 */
static Chosen choose_look(void)
{
    const ActionArt *art = NULL;

    switch (battle_action.kind) {
    case ACTION_ATTACK:
        return BattleGfxStartAttack();
    case ACTION_TECHNIQUE:
        art = is_enemy(battle_action.actor) ? &enemy_technique_looks[battle_action.number]
                                            : &party_technique_looks[battle_action.number];
        break;
    case ACTION_ITEM:
        art = &item_looks[battle_action.number - FIRST_ITEM_LOOK];
        break;
    default:
        return (Chosen){ NULL, 0 };
    }
    return (Chosen){ art, art->script };
}

/* The parts of a script begin, of its first set or of the one for an action that goes another way. */
static void start_parts(unsigned number)
{
    const u32 *places = action_script_heads[number].parts[battle_action.second_look];

    for (unsigned part = 0; part < SCRIPT_PARTS; part++) {
        script.parts[part].active = places[part] != SCRIPT_NO_PART;
        script.parts[part].place = script.parts[part].active ? places[part] : 0;
    }
}

/* The effect on the layers belongs to the first set of parts; one technique has it with either. */
static u8 layer_effect_of(const ActionArt *art)
{
    enum { TECHNIQUE_OWN_LAYER = 0x37 };

    return !battle_action.second_look || battle_action.number == TECHNIQUE_OWN_LAYER ? art->layer_effect
                                                                                      : NO_LAYER_EFFECT;
}

/*
 * @routine C1:4310 BattleGfxStartAction, C1:4833 BattleGfxLoadAction
 * WHAT IT DOES: Begins the animation of the action that is to be shown: its script's parts, its sprites' tiles, its
 *   lists of frames and colours, and its effect on the layers.
 * HOW: All is there at once. An effect on the layers runs for eleven frames before the figures begin: what the scripts
 *   of both do together hangs on that.
 */
Flow BattleGfxStartAction(void)
{
    enum { CHOOSE, EFFECT, AHEAD };
    enum { FRAMES_AHEAD = 11 };
    struct { u8 effect, frames; } *k;
    FlowStep *step = FLOW_ENTER(k);
    Chosen chosen;

    switch (step->at) {
    case CHOOSE:
        chosen = choose_look();
        if (chosen.art == NULL) {
            action_show.ended = true;
            return flow_done();
        }
        action_look = (ActionLook){
            .colour_list = chosen.art->colours, .frames = chosen.art->frames, .layouts = chosen.art->layouts
        };
        BattleGfxLoadFourSpriteSets(chosen.art->pictures);
        BattleGfxLoadTwoSpriteSets(chosen.art->pictures_2);
        start_parts(chosen.script);
        k->effect = layer_effect_of(chosen.art);
        if (k->effect == NO_LAYER_EFFECT) {
            return flow_done();
        }
        step->at = EFFECT;
        // fall through
    case EFFECT:
        if (BattleGfxStartScreenEffect(k->effect) == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        step->at = AHEAD;
        k->frames = 1;
        return flow_wait();
    case AHEAD:
        if (BattleGfxMenuAndEffectStep() == FLOW_WAITS) {
            return FLOW_WAITS;
        }
        if (k->frames == FRAMES_AHEAD) {
            return flow_done();
        }
        k->frames++;
        return flow_wait();
    }
    return flow_done();
}
