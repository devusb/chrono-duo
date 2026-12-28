/* field_side_noise.c: shapes that never come twice, for the pictures that are worked out beside a place: the same numbers
 * each time, from where a dot is and which shape it belongs to. */
#include <math.h>

#include "base.h"
#include "field_side_noise.h"

double side_noise_dot(int shape, int x, int y)
{
    u32 value = (u32)x * 374761393u + (u32)y * 668265263u + (u32)shape * 2147483647u + 12345u;

    value = (value ^ value >> 13) * 1274126177u;
    return ((value ^ value >> 16) & 0xFFFF) / 32768.0 - 1;
}

/* A surface through such numbers, one for each whole x and y. */
static double smooth(int shape, double x, double y)
{
    int column = (int)floor(x), row = (int)floor(y);
    double right = x - column, down = y - row, above, below;

    right *= right * (3 - 2 * right);
    down *= down * (3 - 2 * down);
    above = side_noise_dot(shape, column, row) * (1 - right) + side_noise_dot(shape, column + 1, row) * right;
    if (down == 0) {
        return above;
    }
    below = side_noise_dot(shape, column, row + 1) * (1 - right) + side_noise_dot(shape, column + 1, row + 1) * right;
    return above * (1 - down) + below * down;
}

double side_noise_rough(int shape, double x, double y, int finer, double much)
{
    double total = 0, high = 1, most = 0;
    int n;

    for (n = 0; n < finer; n++) {
        total += high * smooth(shape + n, x, y);
        most += high;
        high *= much;
        x = x * 2 + 3.7;
        y = y * 2 + 1.3;
    }
    return total / most;
}

double side_noise_lead(double far, double over)
{
    double left = MAX(0, 1 - far / over);

    return left * left * (3 - 2 * left);
}
