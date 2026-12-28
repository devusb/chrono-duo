/* layer_drift.c: the layers that move by themselves, as clouds and water do, while a battle is fought in the place. */
#include "field/field.h"
#include "field/field_map.h"

/* Adds a layer's drift to what it had left to go, and moves it by the whole dots in that. The rest keeps its sign. */
static void drift(s32 *place, s32 *shown, s8 *rest, s8 step)
{
    int sum = (s8)(*rest + step);
    int dots = sum / STEP_DOT;

    *rest = (s8)(sum - dots * STEP_DOT);
    *place += dots;
    *shown += dots;
}

/*
 * @routine C0:2C41 FieldDriftLayers
 * WHAT IT DOES: Moves layers 2 and 3 a frame on, if they drift by themselves. For each way there is a signed speed in
 *   16ths of a dot, which is added to a count; whole dots go from the count to the layer's place.
 */
static void drift_layers(void)
{
    for (unsigned layer = LAYER_2; layer <= LAYER_3; layer++) {
        MapLayer *of = &field_map.layers[layer];

        if (of->goes_round) {
            drift(&of->x, &field_screen.scroll_x[layer], &of->rest_x, of->drift_x);
            drift(&of->y, &field_screen.scroll_y[layer], &of->rest_y, of->drift_y);
        }
    }
}

/*
 * @routine C0:0002 FieldEnterBattlePicture
 * WHAT IT DOES: The place's part of a battle's picture, once a frame: the layers that move by themselves go on, and the
 *   place is shown.
 */
void FieldBattlePicture(void)
{
    drift_layers();
    FieldScreenShow();
}
