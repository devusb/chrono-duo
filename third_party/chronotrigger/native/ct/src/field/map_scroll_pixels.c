/* map_scroll_pixels.c: the three map layers moving by whole dots. */
#include "field/field_map.h"

/*
 * @routine C0:93E1 MapScrollLayers, C0:944B MapLayer1Right, C0:947D MapLayer1Left, C0:94AD MapLayer1Down, C0:94DF
 *   MapLayer1Up, C0:950F MapLayer2Right, C0:9545 MapLayer2Left, C0:9579 MapLayer2Down, C0:95AF MapLayer2Up, C0:95E3
 *   MapLayer2SlowRight, C0:9619 MapLayer2SlowLeft, C0:964D MapLayer2SlowDown, C0:9683 MapLayer2SlowUp, C0:96B7
 *   MapLayer3Right, C0:96ED MapLayer3Left, C0:9721 MapLayer3Down, C0:975F MapLayer3Up
 * WHAT IT DOES: Scrolls the three layers by the dots worked out for them: to the right and down, or to the left and up
 *   where they are below 0. For a layer of half speed they are halves of a dot.
 * HOW: The maps are drawn whole, so a layer's new place is all there is to it, but for tiles that wait until they are
 *   off the screen. The waves on the layers go along with layer 3 up and down, four of their lines a dot.
 */
void MapScrollLayers(int dots_x[FIELD_LAYERS], int dots_y[FIELD_LAYERS])
{
    enum { WAVE_LINES_A_DOT = 4 };

    for (unsigned layer = 0; layer < FIELD_LAYERS; layer++) {
        MapLayer *of = &field_map.layers[layer];

        of->x += dots_x[layer];
        of->y += dots_y[layer];
        field_screen.scroll_x[layer] = MapLayerX(of);
        field_screen.scroll_y[layer] = MapLayerY(of);
    }
    MapDrawWaiting();
    field_screen.wave_line = (u8)(field_screen.wave_line + dots_y[LAYER_3] * WAVE_LINES_A_DOT);
}
