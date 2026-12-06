#include <stdlib.h>
#include "game.h"
#include "timed_path.h"

static void timed_path_prepare(TIMED_PATH *state)
{
    uint32 coord0, coord1;
    uint32 idx;
    uint32 duration;
    uint32 prev;
    uint32 constant_x;
    uint32 constant_y;
    uint32 axis;
    sint32 val;
    const TIMED_PATH_POINT *points;
    sint32 factor;
    VECTOR3 left;
    VECTOR3 right;
    FUNCTION_MARKER(0x8003DC10u, "SLUS_005.10");
    idx = state->idx;
    points = state->points + idx;
    if (idx != 0u)
    {
        duration = points[0].time;
        if (idx >= 2u)
        {
            prev = points[-2].time;
            duration -= prev;
        }
        factor = math_divide(4096, duration);
        for (axis = 0u; axis < 3u; ++axis)
        {
            coord0 = points[1].pos.v[axis];
            coord1 = points[-1].pos.v[axis];
            left.v[axis] = (sint32)((coord0 - coord1) * factor) / 4096;
        }
    }
    else
    {
        left.v[0] = 0;
        left.v[1] = 0;
        left.v[2] = 0;
    }
    duration = points[1].time;
    if (duration != 0u)
    {
        if (state->idx != 0u)
        {
            prev = points[-1].time;
            duration -= prev;
        }
        factor = math_divide(4096, duration);
        for (axis = 0u; axis < 3u; ++axis)
        {
            coord0 = points[2].pos.v[axis];
            coord1 = points[0].pos.v[axis];
            right.v[axis] = (sint32)((coord0 - coord1) * factor) / 4096;
        }
    }
    else
    {
        right.v[0] = 0;
        right.v[1] = 0;
        right.v[2] = 0;
    }
    for (axis = 0u; axis < 3u; ++axis)
    {
        coord0 = points[0].pos.v[axis];
        coord1 = points[1].pos.v[axis];
        val = ((coord0 - coord1) << 1) + left.v[axis] + right.v[axis];
        state->cubic.v[axis] = val / 16;
    }
    for (axis = 0u; axis < 3u; ++axis)
    {
        coord0 = points[0].pos.v[axis];
        coord1 = points[1].pos.v[axis];
        val = coord1 * 3u - coord0 * 3u - ((uint32)left.v[axis] << 1) - right.v[axis];
        state->quadratic.v[axis] = val / 16;
    }
    for (axis = 0u; axis < 3u; ++axis)
        state->linear.v[axis] = left.v[axis] / 16;
    constant_x = points[0].pos.x;
    constant_y = points[0].pos.y;
    val = points[0].pos.z;
    state->constant.x = constant_x;
    state->constant.y = constant_y;
    state->constant.z = val;
}

void timed_path_release(TIMED_PATH *state)
{
    FUNCTION_MARKER(0x8003DFD8u, "SLUS_005.10");
    free(state->points);
    state->points = NULL;
}

void timed_path_set(TIMED_PATH *state, TIMED_PATH_POINT *points)
{
    FUNCTION_MARKER(0x8003DFB0u, "SLUS_005.10");
    timed_path_release(state);
    state->points = points;
    state->idx = 0;
    state->elapsed = 0;
    timed_path_prepare(state);
}

sint32 *timed_path_step(sint32 *output, TIMED_PATH *state, uint32 ticks)
{
    uint32 sample_x, sample_y, sample_z;
    uint32 elapsed, idx, time, prev, cubic_component, quadratic_component, linear_component, axis;
    const TIMED_PATH_POINT *table;
    sint32 val;
    uint32 constant;
    uint32 fraction;
    uint32 sq;
    uint32 cubed;
    FUNCTION_MARKER(0x8003DFFCu, "SLUS_005.10");
    elapsed = state->elapsed;
    idx = state->idx;
    table = state->points;
    elapsed += ticks;
    state->elapsed = elapsed;
    time = table[idx].time;
    elapsed &= 0xFFFFu;
    if ((sint32)time < (sint32)elapsed)
    {
        state->idx = idx + 1u;
        time = table[(uint16)(idx + 1u)].time;
        if (time == 0u)
        {
            idx = state->idx;
            sample_x = table[idx].pos.x;
            sample_y = table[idx].pos.y;
            sample_z = table[idx].pos.z;
            output[0] = sample_x;
            output[1] = sample_y;
            output[2] = sample_z;
            return NULL;
        }
        (void)timed_path_prepare(state);
    }
    idx = state->idx;
    prev = 0u;
    if (idx != 0u)
    {
        table = state->points;
        prev = table[idx - 1u].time;
    }
    idx = state->idx;
    table = state->points;
    time = table[idx].time;
    fraction = math_divide(((elapsed - prev) << 12), (time - prev));
    sq = (sint32)(fraction * fraction) / 4096;
    cubed = (sint32)(sq * fraction) / 4096;
    for (axis = 0u; axis < 3u; ++axis)
    {
        cubic_component = state->cubic.v[axis];
        quadratic_component = state->quadratic.v[axis];
        linear_component = state->linear.v[axis];
        val = cubic_component * cubed + quadratic_component * sq + linear_component * fraction;
        constant = state->constant.v[axis];
        output[axis] = (val / 256) + constant;
    }
    return output;
}
