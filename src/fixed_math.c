#include <stdlib.h>
#include <string.h>

#include "fixed_math.h"
#include "xport_trace.h"
#if USE_NET
    #include "input.h"
#endif

/* original process defaults; explicit seed calls reset both fields */
static RANDOM_GENERATOR generator = {0x31415926u, 0u};
#if USE_NET
static RANDOM_GENERATOR sound_generator = {0x31415926u, 0u};

RANDOM_GENERATOR random_get_state(void)
{
    return generator;
}

void random_set_state(RANDOM_GENERATOR state)
{
    generator = state;
}
#endif

static uint32 vector_dot_wrapped(const VECTOR3 *v0, const VECTOR3 *v1);
static sint32 n_component(sint32 component, uint32 len);
static uint32 negate_checked(uint32 val, uint32 pc);
static SVECTOR *rotate_short_dir_result(SVECTOR *dst);
static void inverse_transform_vector(const MATRIX *matrix, const sint32 *input, sint32 *output, uint32 subtract_translation);
static void timed_path_prepare(TIMED_PATH *state);
static uint32 rotate_short_loaded(const MATRIX *matrix, sint16 *output);

sint32 vector_dot_short(const SVECTOR3 *left, const SVECTOR3 *right)
{
    FUNCTION_MARKER(0x80016810, "SLUS_005.10");
    return (uint32)(left->x * right->x) + left->y * right->y + left->z * right->z;
}

static uint32 vector_dot_wrapped(const VECTOR3 *v0, const VECTOR3 *v1)
{
    FUNCTION_MARKER(0x80016860, "SLUS_005.10");
    return v0->u.x * v1->u.x + v0->u.y * v1->u.y + v0->u.z * v1->u.z;
}

uint32 vector_len_sq_short_gte(const SVECTOR3 *vector)
{
    FUNCTION_MARKER(0x80016988, "SLUS_005.10");
    uint32 sum;
    xport_gte_write_data(9, (uint16)vector->x);
    xport_gte_write_data(10, (uint16)vector->y);
    xport_gte_write_data(11, (uint16)vector->z);
    xport_gte_execute(0xA00428);
    sum = xport_gte_read_data(25);
    sum += xport_gte_read_data(26);
    return sum + xport_gte_read_data(27);
}

uint32 vector_len(const VECTOR3 *vector)
{
    uint64 pair;
    FUNCTION_MARKER(0x80016A20, "SLUS_005.10");
    pair = vector_dot(vector, vector);
    return math_sqrt64_approx(pair);
}

uint32 vector_distance(const VECTOR3 *v0, const VECTOR3 *v1)
{
    VECTOR3 delta;

    FUNCTION_MARKER(0x80016AAC, "SLUS_005.10");
    delta.x = v0->x - v1->x;
    delta.y = v0->y - v1->y;
    delta.z = v0->z - v1->z;
    return vector_len(&delta);
}

SVECTOR3 *vector_normalize_components(const VECTOR3 *vector, SVECTOR3 *n)
{
    FUNCTION_MARKER(0x80016B08, "SLUS_005.10");
    sint32 shift, divisor;
    uint32 len;
    len = vector_len(vector);
    if (len == 0)
    {
        n->x = 0;
        n->y = 0;
        n->z = 0;
        return n;
    }
    xport_gte_write_data(30, len);
    shift = (sint32)xport_gte_read_data(31) - 1;
    if ((len & 0x80000000) != 0)
    {
        n->x = (sint16)((sint64)vector->x * 4096 / len);
        n->y = (sint16)((sint64)vector->y * 4096 / len);
        n->z = (sint16)((sint64)vector->z * 4096 / len);
        return n;
    }
    if (shift > 12)
        shift = 12;
    divisor = (sint32)len >> (12 - shift);
    n->x = (sint16)((sint32)(vector->u.x << shift) / divisor);
    n->y = (sint16)((sint32)(vector->u.y << shift) / divisor);
    n->z = (sint16)((sint32)(vector->u.z << shift) / divisor);
    return n;
}

SVECTOR3 *vector_dir(SVECTOR3 *n, const VECTOR3 *v0, const VECTOR3 *v1)
{
    FUNCTION_MARKER(0x80016BD8, "SLUS_005.10");
    VECTOR3 direction;
    direction.x = v1->x - v0->x;
    direction.y = v1->y - v0->y;
    direction.z = v1->z - v0->z;
    return vector_normalize_components(&direction, n);
}

sint32 matrix_get_pitch(const MATRIX *matrix)
{
    FUNCTION_MARKER(0x80016C54, "SLUS_005.10");
    return (sint16) - (uint32)ratan2(matrix->m[1][2], matrix->m[2][2]);
}

sint32 matrix_get_yaw(const MATRIX *matrix)
{
    FUNCTION_MARKER(0x80016C88, "SLUS_005.10");
    return (sint16)ratan2(matrix->m[0][2], matrix->m[2][2]);
}

sint32 matrix_get_roll(const MATRIX *matrix)
{
    FUNCTION_MARKER(0x80016CB8, "SLUS_005.10");
    return (sint16) - (uint32)ratan2(matrix->m[1][0], matrix->m[0][0]);
}

void matrix_set_identity(MATRIX *matrix)
{
    FUNCTION_MARKER(0x80016DA8, "SLUS_005.10");
    memcpy(matrix, psx_identity_rotation_words, sizeof(psx_identity_rotation_words));
    matrix->t[0] = psx_identity_matrix.t[0];
    matrix->t[1] = psx_identity_matrix.t[1];
    matrix->t[2] = psx_identity_matrix.t[2];
}

MATRIX *matrix_inverse(const MATRIX *src, MATRIX *dst)
{
    FUNCTION_MARKER(0x80016DFC, "SLUS_005.10");
    TransposeMatrix((MATRIX *)src, dst);
    matrix_rotate_long(dst, src->t, dst->t);
    dst->t[0] = -dst->t[0];
    dst->t[1] = -dst->t[1];
    dst->t[2] = -dst->t[2];
    return dst;
}

void matrix_remove_yaw(MATRIX *matrix)
{
    uint32 scaled_x;
    uint32 x, z, root, reciprocal, matrix_component, scaled_z, nx, nz, a, result;
    FUNCTION_MARKER(0x80016E64, "SLUS_005.10");
    x = matrix->m[0][0];
    z = matrix->m[2][0];
    root = SquareRoot0(x * x + z * z);
    reciprocal = root == 0 ? 0xFFFFFFFF : (uint32)((sint64)0x1000000 / (sint32)root);
    scaled_x = matrix->m[0][0] * reciprocal;
    if ((sint32)scaled_x < 0)
        scaled_x += 4095;
    scaled_z = matrix->m[2][0] * reciprocal;
    nx = (sint32)scaled_x >> 12;
    if ((sint32)scaled_z < 0)
        scaled_z += 4095;
    matrix->m[2][2] = (sint16)root;
    a = matrix->m[1][0];
    nz = (sint32)scaled_z >> 12;
    result = nx * a - nz * matrix->m[1][2];
    matrix->m[2][0] = 0;
    if ((sint32)result < 0)
        result += 4095;
    matrix->m[1][0] = (sint16)((sint32)result >> 12);
    result = nz * a + nx * matrix->m[1][2];
    if ((sint32)result < 0)
        result += 4095;
    matrix_component = (sint32)result >> 12;
    result = nx * matrix->m[0][0] - nz * matrix->m[0][2];
    matrix->m[1][2] = (sint16)matrix_component;
    if ((sint32)result < 0)
        result += 4095;
    matrix->m[0][0] = (sint16)((sint32)result >> 12);
    matrix->m[0][2] = 0;
}

MATRIX *matrix_from_n(MATRIX *output, const sint16 *n)
{
    VECTOR right, up;
    FUNCTION_MARKER(0x80016FA8, "SLUS_005.10");
    right.vx = -n[0];
    right.vy = -n[1];
    right.vz = -n[2];
    up.vx = -n[1];
    up.vz = 0;
    up.vy = n[0];
    VectorNormal(&up, &up);
    VectorNormal(&right, &right);
    xport_gte_write_control(0, up.vx);
    xport_gte_write_control(2, up.vy);
    xport_gte_write_control(4, up.vz);
    xport_gte_write_data(11, right.vz);
    xport_gte_write_data(9, right.vx);
    xport_gte_write_data(10, right.vy);
    xport_gte_execute(0x178000C);
    output->m[0][0] = up.vx;
    output->m[1][0] = up.vy;
    output->m[2][0] = up.vz;
    output->m[0][1] = right.vx;
    output->m[1][1] = right.vy;
    output->m[2][1] = right.vz;
    output->m[0][2] = xport_gte_read_data(25);
    output->m[1][2] = xport_gte_read_data(26);
    output->m[2][2] = xport_gte_read_data(27);
    return output;
}

uint32 math_sqrt64_approx(uint64 val)
{
    uint32 low = (uint32)val;
    uint32 high = (uint32)(val >> 32);
    uint32 leading;
    uint32 scale;
    uint32 shift;
    sint32 upper_shift;
    uint32 n;
    FUNCTION_MARKER(0x800170C8, "SLUS_005.10");
    xport_gte_write_data(30, high);
    leading = xport_gte_read_data(31);
    if ((high & 0x80000000) != 0)
        leading = 0;
    scale = (35 - leading) >> 1;
    shift = scale << 1;
    upper_shift = shift << 26;
    if (upper_shift < 0)
    {
        n = high >> (shift & 31);
    }
    else
    {
        n = low >> (shift & 31);
        if (upper_shift != 0)
            n |= high << ((0 - shift) & 31);
    }
    return SquareRoot0(n) << (scale & 31);
}

void random_seed(uint32 seed)
{
    FUNCTION_MARKER(0x8001714Cu, "SLUS_005.10");
    generator.state = seed;
    generator.feedback = 0;
#if USE_NET
    sound_generator = generator;
#endif
}

#if USE_NET
uint32 random_sound(void)
{
    uint32 value;
    RANDOM_GENERATOR saved;
    if (!input_players_active())
        return random_next();
    // sound allocation and listener visibility must not consume gameplay randomness
    saved = generator;
    generator = sound_generator;
    value = random_next();
    sound_generator = generator;
    generator = saved;
    return value;
}
#endif

uint32 random_next(void)
{
    uint32 prev_feedback, prev_state, state;
    FUNCTION_MARKER(0x80017160u, "SLUS_005.10");
    prev_feedback = generator.feedback;
    prev_state = generator.state;
    generator.feedback = (uint8)prev_state;
    state = (prev_state >> 1) + (prev_feedback << 31);
    state ^= prev_state << 12;
    state ^= state >> 20;
    generator.state = state;
    return state & 0x7FFF;
}

uint32 random_next_word(void)
{
    uint32 prev_feedback, prev_state, state;
    FUNCTION_MARKER(0x8001719Cu, "SLUS_005.10");
    prev_feedback = generator.feedback;
    prev_state = generator.state;
    generator.feedback = (uint8)prev_state;
    state = (prev_state >> 1) + (prev_feedback << 31);
    state ^= prev_state << 12;
    state ^= state >> 20;
    generator.state = state;
    return state;
}

uint64 vector_dot(const VECTOR3 *v0, const VECTOR3 *v1)
{
    FUNCTION_MARKER(0x800171D4, "SLUS_005.10");
    return (uint64)v0->x * v1->x + (uint64)v0->y * v1->y + (uint64)v0->z * v1->z;
}

sint64 vector_dot_n(const VECTOR3 *vector, const SVECTOR *n)
{
    FUNCTION_MARKER(0x80017240, "SLUS_005.10");
    return (sint64)vector->x * n->vx + (sint64)vector->y * n->vy + (sint64)vector->z * n->vz;
}

MATRIX *matrix_apply_small_rot(MATRIX *output, MATRIX *src, const SVECTOR *rot)
{
    MATRIX delta;
    uint32 angle;
    FUNCTION_MARKER(0x800172B4, "SLUS_005.10");
    memset(&delta, 0, sizeof(delta));
    delta.m[2][2] = 4096;
    delta.m[1][1] = 4096;
    delta.m[0][0] = 4096;
    angle = (uint16)rot->vx;
    delta.m[2][1] = angle;
    delta.m[1][2] = 0 - angle;
    angle = (uint16)rot->vy;
    delta.m[0][2] = angle;
    delta.m[2][0] = 0 - angle;
    angle = (uint16)rot->vz;
    delta.m[1][0] = angle;
    delta.m[0][1] = 0 - angle;
    MulMatrix0(&delta, src, output);
    return output;
}

static void timed_path_prepare(TIMED_PATH *state)
{
    sint32 coord0;
    sint32 coord1;
    sint32 duration;
    sint32 constant_y;
    uint32 axis;
    sint32 val;
    const TIMED_PATH_POINT *points;
    sint32 factor;
    VECTOR3 left;
    VECTOR3 right;
    FUNCTION_MARKER(0x8003DC10, "SLUS_005.10");
    points = state->points + (uint32)state->idx;
    if ((uint32)state->idx != 0)
    {
        duration = points[0].time;
        if ((uint32)state->idx >= 2)
        {
            duration -= points[-2].time;
        }
        factor = 4096 / (sint32)duration;
        for (axis = 0; axis < 3; ++axis)
        {
            coord0 = points[1].pos.v[axis];
            coord1 = points[-1].pos.v[axis];
            left.v[axis] = (sint32)((coord0 - (uint32)coord1) * factor) / 4096;
        }
    }
    else
    {
        left.x = 0;
        left.y = 0;
        left.z = 0;
    }
    duration = points[1].time;
    if (duration != 0)
    {
        if (state->idx != 0)
        {
            duration -= points[-1].time;
        }
        factor = 4096 / (sint32)duration;
        right.x = (points[2].pos.x - points[0].pos.x) * factor / 4096;
        right.y = (points[2].pos.y - points[0].pos.y) * factor / 4096;
        right.z = (points[2].pos.z - points[0].pos.z) * factor / 4096;
    }
    else
    {
        right.x = 0;
        right.y = 0;
        right.z = 0;
    }
    state->cubic.x = ((points[0].pos.x - points[1].pos.x) * 2 + left.x + right.x) / 16;
    state->cubic.y = ((points[0].pos.y - points[1].pos.y) * 2 + left.y + right.y) / 16;
    state->cubic.z = ((points[0].pos.z - points[1].pos.z) * 2 + left.z + right.z) / 16;
    state->quadratic.x = (points[1].pos.x * 3 - points[0].pos.x * 3 - left.x * 2 - right.x) / 16;
    state->quadratic.y = (points[1].pos.y * 3 - points[0].pos.y * 3 - left.y * 2 - right.y) / 16;
    state->quadratic.z = (points[1].pos.z * 3 - points[0].pos.z * 3 - left.z * 2 - right.z) / 16;
    state->linear.x = left.x / 16;
    state->linear.y = left.y / 16;
    state->linear.z = left.z / 16;
    constant_y = points[0].pos.y;
    val = points[0].pos.z;
    state->constant.x = points[0].pos.x;
    state->constant.y = constant_y;
    state->constant.z = val;
}

void timed_path_set(TIMED_PATH *state, TIMED_PATH_POINT *points)
{
    FUNCTION_MARKER(0x8003DFB0, "SLUS_005.10");
    timed_path_release(state);
    state->points = points;
    state->idx = 0;
    state->elapsed = 0;
    timed_path_prepare(state);
}

void timed_path_release(TIMED_PATH *state)
{
    FUNCTION_MARKER(0x8003DFD8, "SLUS_005.10");
    free(state->points);
    state->points = NULL;
}

VECTOR3 *timed_path_step(VECTOR3 *output, TIMED_PATH *state, uint32 ticks)
{
    FUNCTION_MARKER(0x8003DFFC, "SLUS_005.10");
    sint32 elapsed, prev;
    uint32 idx;
    const TIMED_PATH_POINT *table;
    sint32 fraction;
    sint32 sq;
    sint32 cubed;
    idx = state->idx;
    table = state->points;
    state->elapsed += ticks;
    elapsed = state->elapsed;
    if (table[idx].time < elapsed)
    {
        state->idx = idx + 1;
        if (!table[state->idx].time)
        {
            *output = table[state->idx].pos;
            return NULL;
        }
        timed_path_prepare(state);
    }
    prev = (uint32)state->idx != 0 ? state->points[(uint32)state->idx - 1].time : 0;
    table = state->points;
    fraction = (sint32)((uint32)(elapsed - prev) << 12) / (table[state->idx].time - prev);
    sq = (sint32)(fraction * (uint32)fraction) / 4096;
    cubed = (sint32)(sq * (uint32)fraction) / 4096;
    /* fixed-point products retain their original low word */
    output->x = (sint32)(state->cubic.u.x * cubed + state->quadratic.u.x * sq + state->linear.u.x * fraction) / 256 + state->constant.u.x;
    output->y = (sint32)(state->cubic.u.y * cubed + state->quadratic.u.y * sq + state->linear.u.y * fraction) / 256 + state->constant.u.y;
    output->z = (sint32)(state->cubic.u.z * cubed + state->quadratic.u.z * sq + state->linear.u.z * fraction) / 256 + state->constant.u.z;
    return output;
}

SVECTOR *matrix_rotate_short_dir(const SVECTOR *src, SVECTOR *dst)
{
    FUNCTION_MARKER(0x8004316C, "SLUS_005.10");
    xport_gte_write_data(0, (uint16)src->vx | (uint32)(uint16)src->vy << 16);
    xport_gte_write_data(1, (uint16)src->vz);
    return rotate_short_dir_result(dst);
}

sint32 *matrix_rotate_loaded_long(const sint32 *src, sint32 *dst)
{
    FUNCTION_MARKER(0x80043248, "SLUS_005.10");
    uint32 input[3];
    uint32 high[3];
    uint32 low[3];
    uint32 i;
    for (i = 0; i < 3; ++i)
    {
        input[i] = src[i];
    }
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, (sint32)input[i] >> 15);
    }
    xport_gte_execute(0x41E012);
    for (i = 0; i < 3; ++i)
    {
        high[i] = xport_gte_read_data(25 + i);
    }
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, input[i] & 0x7FFF);
    }
    xport_gte_execute(0x49E012);
    for (i = 0; i < 3; ++i)
    {
        low[i] = xport_gte_read_data(25 + i);
    }
    for (i = 0; i < 3; ++i)
    {
        dst[i] = low[i] + (high[i] << 3);
    }
    return dst;
}

void matrix_rotate_long(const MATRIX *matrix, const sint32 *input, sint32 *output)
{
    FUNCTION_MARKER(0x80043358, "SLUS_005.10");
    uint32 words[5];
    uint32 x, y, z, high_x, high_y, high_z;
    memcpy(words, matrix, sizeof(words));
    xport_gte_write_control(0, words[0]);
    xport_gte_write_control(1, words[1]);
    xport_gte_write_control(2, words[2]);
    xport_gte_write_control(3, words[3]);
    xport_gte_write_control(4, words[4]);
    x = input[0];
    y = input[1];
    z = input[2];
    xport_gte_write_data(9, (sint32)x >> 15);
    xport_gte_write_data(10, (sint32)y >> 15);
    xport_gte_write_data(11, (sint32)z >> 15);
    x &= 0x7FFF;
    y &= 0x7FFF;
    xport_gte_execute(0x41E012);
    z &= 0x7FFF;
    high_x = xport_gte_read_data(25);
    high_y = xport_gte_read_data(26);
    high_z = xport_gte_read_data(27);
    xport_gte_write_data(9, x);
    xport_gte_write_data(10, y);
    xport_gte_write_data(11, z);
    high_x <<= 3;
    high_y <<= 3;
    xport_gte_mvmva(0x49E012);
    high_z <<= 3;
    x = xport_gte_read_data(25);
    y = xport_gte_read_data(26);
    z = xport_gte_read_data(27);
    x += high_x;
    y += high_y;
    z += high_z;
    output[0] = x;
    output[1] = y;
    output[2] = z;
}

void matrix_transform_long(const MATRIX *matrix, const sint32 *input_vector, sint32 *dst)
{
    FUNCTION_MARKER(0x80043408, "SLUS_005.10");
    uint32 rot[5];
    uint32 translation[3];
    uint32 input[3];
    uint32 high[3];
    uint32 low[3];
    uint32 i;

    memcpy(rot, matrix, sizeof(rot));
    for (i = 0; i < 5; ++i)
    {
        xport_gte_write_control(i, rot[i]);
    }
    for (i = 0; i < 3; ++i)
    {
        input[i] = input_vector[i];
    }
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, (sint32)input[i] >> 15);
    }
    xport_gte_execute(0x0041E012);
    translation[0] = matrix->t[0];
    translation[1] = matrix->t[1];
    translation[2] = matrix->t[2];
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_control(5 + i, translation[i]);
    }
    for (i = 0; i < 3; ++i)
    {
        high[i] = xport_gte_read_data(25 + i);
    }
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, input[i] & 0x7FFF);
    }
    xport_gte_execute(0x00498012);
    for (i = 0; i < 3; ++i)
    {
        low[i] = xport_gte_read_data(25 + i);
    }
    for (i = 0; i < 3; ++i)
    {
        dst[i] = low[i] + (high[i] << 3);
    }
}

uint32 matrix_inverse_rotate_n(const MATRIX *matrix, const SVECTOR *n, sint32 *output)
{
    FUNCTION_MARKER(0x800434D0, "SLUS_005.10");
    uint32 result, idx, val;
    xport_gte_write_data(0, (uint16)n->vx | (uint32)(uint16)n->vy << 16);
    xport_gte_write_data(1, (uint16)n->vz);
    result = matrix_load_transpose(matrix);
    xport_gte_execute(0x486012);
    for (idx = 0; idx < 3; ++idx)
    {
        val = xport_gte_read_data(9 + idx);
        output[idx] = val;
    }
    return result;
}

void matrix_inverse_rotate_long(const MATRIX *matrix, const sint32 *input, sint32 *output)
{
    FUNCTION_MARKER(0x8004352C, "SLUS_005.10");
    inverse_transform_vector(matrix, input, output, 0);
}

void matrix_inverse_transform_long(const MATRIX *matrix, const sint32 *input, sint32 *output)
{
    FUNCTION_MARKER(0x800435C0, "SLUS_005.10");
    inverse_transform_vector(matrix, input, output, 1);
}

uint32 matrix_load_transpose(const MATRIX *matrix)
{
    uint32 matrix_word0, matrix_word1, matrix_word2, matrix_word3, last, result;
    FUNCTION_MARKER(0x8004366C, "SLUS_005.10");
    memcpy(&matrix_word0, ((const uint8 *)matrix), sizeof(matrix_word0));
    memcpy(&matrix_word1, (const uint8 *)matrix + 4, sizeof(matrix_word1));
    memcpy(&matrix_word2, (const uint8 *)matrix + 8, sizeof(matrix_word2));
    xport_gte_write_control(0, matrix_word0 & 0xFFFF | matrix_word1 & 0xFFFF0000);
    memcpy(&matrix_word3, (const uint8 *)matrix + 12, sizeof(matrix_word3));
    xport_gte_write_control(3, matrix_word1 & 0xFFFF | matrix_word2 & 0xFFFF0000);
    result = matrix_word0 & 0xFFFF0000 | matrix_word3 & 0xFFFF;
    matrix_word3 = matrix_word3 & 0xFFFF0000 | matrix_word2 & 0xFFFF;
    memcpy(&last, (const uint8 *)matrix + 16, sizeof(last));
    xport_gte_write_control(1, result);
    xport_gte_write_control(2, matrix_word3);
    xport_gte_write_control(4, last);
    return result;
}

void matrix_scale(MATRIX *matrix, const SVECTOR *scale)
{
    VECTOR factors;
    sint32 last;
    sint16 padding;
    FUNCTION_MARKER(0x80043864, "SLUS_005.10");
    factors.vx = scale->vx;
    factors.vy = scale->vy;
    factors.vz = scale->vz;
    factors.pad = 0;
    last = matrix->m[2][2] * factors.vz;
    ScaleMatrix(matrix, &factors);
    /* the original final word also writes the matrix padding */
    padding = last >> 28;
    memcpy((uint8 *)matrix + 18, &padding, sizeof(padding));
}

void matrix_load(const MATRIX *matrix)
{
    FUNCTION_MARKER(0x80043974, "SLUS_005.10");
    SetRotMatrix((MATRIX *)matrix);
    SetTransMatrix((MATRIX *)matrix);
}

void matrix_rotate_axes(MATRIX *matrix, uint32 x, uint32 y, uint32 z)
{
    uint32 a, b, c, d, e, ir_x, ir_y, ir_z, negative_z;
    uint32 rot[5];
    FUNCTION_MARKER(0x800439B8, "SLUS_005.10");
    memcpy(rot, matrix->m, sizeof(rot));
    b = rot[1];
    c = rot[2];
    d = rot[3];
    e = rot[4];
    xport_gte_write_control(0, rot[0]);
    xport_gte_write_control(1, b);
    xport_gte_write_control(2, c);
    xport_gte_write_control(3, d);
    xport_gte_write_control(4, e);
    xport_gte_write_data(9, 4096);
    xport_gte_write_data(10, z);
    xport_gte_write_data(11, negate_checked(y, 0x800439EC));
    negative_z = negate_checked(z, 0x800439F4);
    xport_gte_mvmva(0x49E012);
    ir_x = xport_gte_read_data(9);
    ir_y = xport_gte_read_data(10);
    ir_z = xport_gte_read_data(11);
    xport_gte_write_data(9, negative_z);
    xport_gte_write_data(10, 4096);
    xport_gte_write_data(11, x);
    xport_gte_mvmva(0x49E012);
    matrix->m[0][0] = ir_x;
    matrix->m[1][0] = ir_y;
    matrix->m[2][0] = ir_z;
    a = negate_checked(x, 0x80043A28);
    ir_x = xport_gte_read_data(9);
    ir_y = xport_gte_read_data(10);
    ir_z = xport_gte_read_data(11);
    xport_gte_write_data(9, y);
    xport_gte_write_data(10, a);
    xport_gte_write_data(11, 4096);
    xport_gte_mvmva(0x49E012);
    matrix->m[0][1] = ir_x;
    matrix->m[1][1] = ir_y;
    matrix->m[2][1] = ir_z;
    ir_x = xport_gte_read_data(9);
    ir_y = xport_gte_read_data(10);
    ir_z = xport_gte_read_data(11);
    matrix->m[0][2] = ir_x;
    matrix->m[1][2] = ir_y;
    matrix->m[2][2] = ir_z;
}

void geometry_set_offset(uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x8004D524, "SLUS_005.10");
    SetGeomOffset(((sint16)(uint16)x), ((sint16)(uint16)y));
}

void geometry_set_proj(uint32 proj)
{
    FUNCTION_MARKER(0x8004D544, "SLUS_005.10");
    gte_write_h((uint16)proj);
    return;
}

static void inverse_transform_vector(const MATRIX *matrix, const sint32 *input, sint32 *output, uint32 subtract_translation)
{
    uint32 vals[3], translation[3], difference, high[3], low[3], i;
    matrix_load_transpose(matrix);
    for (i = 0; i < 3; ++i)
    {
        vals[i] = input[i];
    }
    if (subtract_translation != 0)
    {
        translation[0] = matrix->t[0];
        translation[1] = matrix->t[1];
        translation[2] = matrix->t[2];
        for (i = 0; i < 3; ++i)
        {
            difference = vals[i] - translation[i];
            if (((vals[i] ^ translation[i]) & (vals[i] ^ difference) & 0x80000000) != 0)
                xport_mips_overflow_exception(0x800435E4 + 4 * i);
            vals[i] = difference;
        }
    }
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, (sint32)vals[i] >> 15);
    }
    xport_gte_execute(0x0041E012);
    for (i = 0; i < 3; ++i)
    {
        high[i] = xport_gte_read_data(25 + i);
    }
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, vals[i] & 0x7FFF);
    }
    xport_gte_execute(0x0049E012);
    for (i = 0; i < 3; ++i)
    {
        low[i] = xport_gte_read_data(25 + i);
    }
    for (i = 0; i < 3; ++i)
    {
        output[i] = low[i] + (high[i] << 3);
    }
}

uint32 math_lzc(uint32 flags)
{
    xport_gte_write_data(30, flags);
    xport_gte_read_data(31);
    return Lzc(flags);
}

uint16 matrix_get_scale_hint(const MATRIX *matrix)
{
    uint16 hint;
    memcpy(&hint, (const uint8 *)matrix + sizeof(matrix->m), sizeof(hint));
    return hint;
}

uint32 matrix_inverse_rotate_short(const MATRIX *matrix, sint16 *vector)
{
    xport_gte_write_data(0, (uint16)vector[0] | (uint32)(uint16)vector[1] << 16);
    xport_gte_write_data(1, (uint16)vector[2]);
    return rotate_short_loaded(matrix, vector);
}

void matrix_set_scale_hint(MATRIX *matrix, uint16 hint)
{
    memcpy((uint8 *)matrix + sizeof(matrix->m), &hint, sizeof(hint));
}

static sint32 n_component(sint32 component, uint32 len)
{
    sint32 numerator = component * 4096;
    if (len == 0)
        return numerator < 0 ? 1 : -1;
    return numerator / (sint32)len;
}

static uint32 negate_checked(uint32 val, uint32 pc)
{
    if (val == 0x80000000)
        xport_mips_overflow_exception(pc);
    return 0 - val;
}

static SVECTOR *rotate_short_dir_result(SVECTOR *dst)
{
    sint16 x, y, z;
    xport_gte_execute(0x486012);
    x = (sint16)xport_gte_read_data(9);
    y = (sint16)xport_gte_read_data(10);
    z = (sint16)xport_gte_read_data(11);
    dst->vx = x;
    dst->vy = y;
    dst->vz = z;
    return dst;
}

static uint32 rotate_short_loaded(const MATRIX *matrix, sint16 *output)
{
    uint32 result = matrix_load_transpose(matrix);
    uint32 x;
    uint32 y;
    uint32 z;
    xport_gte_execute(0x00486012);
    x = xport_gte_read_data(9);
    y = xport_gte_read_data(10);
    z = xport_gte_read_data(11);
    output[0] = x;
    output[1] = y;
    output[2] = z;
    return result;
}
