/* field_side_noise.h: shapes that never come twice (field_side_noise.c). */
#ifndef CONVERT_FIELD_SIDE_NOISE_H
#define CONVERT_FIELD_SIDE_NOISE_H

#define SIDE_ROUGH 4, .55                       /* the usual `finer` and `much` */

double side_noise_dot(int shape, int x, int y);         /* from -1 to 1 */
/* A surface through such numbers with ever finer ones on it, each `much` as high as the one before. */
double side_noise_rough(int shape, double x, double y, int finer, double much);
/* How much of the original's edge there still is so far from it: all at 0, nothing from `over` on. */
double side_noise_lead(double far, double over);

#endif
