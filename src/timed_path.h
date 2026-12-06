#ifndef TIMED_PATH_H
#define TIMED_PATH_H
#include <stddef.h>
#include "xport.h"
#include "vector_math.h"

typedef struct TIMED_PATH_POINT
{
    VECTOR3 pos;
    uint32 time;
} TIMED_PATH_POINT;

typedef uint8 TIMED_PATH_POINT_LAYOUT_CHECK[sizeof(TIMED_PATH_POINT) == 16 && offsetof(TIMED_PATH_POINT, time) == 12 ? 1 : -1];

typedef struct TIMED_PATH
{
    TIMED_PATH_POINT *points;
    VECTOR3 cubic, quadratic, linear, constant;
    uint16 idx, elapsed;
} TIMED_PATH;

void timed_path_release(TIMED_PATH *state);
void timed_path_set(TIMED_PATH *state, TIMED_PATH_POINT *points);
sint32 *timed_path_step(sint32 *output, TIMED_PATH *state, uint32 ticks);
#endif
