#ifndef FIXED_MATH_H
#define FIXED_MATH_H

#include <stddef.h>

#include "psx.h"
#include "xport.h"

typedef struct RANDOM_GENERATOR
{
    uint32 state;
    uint8 feedback;
} RANDOM_GENERATOR;

#if USE_NET
RANDOM_GENERATOR random_get_state(void);
void random_set_state(RANDOM_GENERATOR state);
#endif

typedef union VECTOR3_UNSIGNED
{
    struct
    {
        uint32 x, y, z;
    };

    uint32 v[3];
} VECTOR3_UNSIGNED;

typedef union VECTOR3
{
    struct
    {
        sint32 x, y, z;
    };

    sint32 v[3];
    /* retain unsigned low-word working arithmetic */
    VECTOR3_UNSIGNED u;
} VECTOR3;

typedef char VECTOR3_LAYOUT_CHECK[sizeof(VECTOR3) == 12 && sizeof(VECTOR3_UNSIGNED) == 12 && offsetof(VECTOR3, x) == 0 && offsetof(VECTOR3, y) == 4 && offsetof(VECTOR3, z) == 8 && offsetof(VECTOR3, u) == 0 && offsetof(VECTOR3_UNSIGNED, x) == 0 && offsetof(VECTOR3_UNSIGNED, y) == 4 && offsetof(VECTOR3_UNSIGNED, z) == 8 ? 1 : -1];

typedef union SVECTOR3
{
    struct
    {
        sint16 x, y, z;
    };

    sint16 v[3];
} SVECTOR3;

typedef char SVECTOR3_LAYOUT_CHECK[sizeof(SVECTOR3) == 6 && offsetof(SVECTOR3, x) == 0 && offsetof(SVECTOR3, y) == 2 && offsetof(SVECTOR3, z) == 4 ? 1 : -1];

typedef char MATRIX_LAYOUT_CHECK[sizeof(MATRIX) == 32 && offsetof(MATRIX, t) == 20 ? 1 : -1];

/* preserve the distinct original 32-bit and GTE arithmetic variants */

typedef struct TIMED_PATH_POINT
{
    VECTOR3 pos;
    sint32 time;
} TIMED_PATH_POINT;

typedef uint8 TIMED_PATH_POINT_LAYOUT_CHECK[sizeof(TIMED_PATH_POINT) == 16 && offsetof(TIMED_PATH_POINT, time) == 12 ? 1 : -1];

typedef struct TIMED_PATH
{
    TIMED_PATH_POINT *points;
    VECTOR3 cubic, quadratic, linear, constant;
    uint16 idx, elapsed;
} TIMED_PATH;

sint32 vector_dot_short(const SVECTOR3 *left, const SVECTOR3 *right);
uint32 vector_len_sq_short_gte(const SVECTOR3 *vector);
uint32 vector_len(const VECTOR3 *vector);
uint32 vector_distance(const VECTOR3 *v0, const VECTOR3 *v1);
SVECTOR3 *vector_normalize_components(const VECTOR3 *vector, SVECTOR3 *n);
SVECTOR3 *vector_dir(SVECTOR3 *n, const VECTOR3 *v0, const VECTOR3 *v1);
sint32 matrix_get_pitch(const MATRIX *matrix);
sint32 matrix_get_yaw(const MATRIX *matrix);
sint32 matrix_get_roll(const MATRIX *matrix);
void matrix_set_identity(MATRIX *matrix);
MATRIX *matrix_inverse(const MATRIX *src, MATRIX *dst);
void matrix_remove_yaw(MATRIX *matrix);
MATRIX *matrix_from_n(MATRIX *output, const sint16 *n);
uint32 math_sqrt64_approx(uint64 val);
void random_seed(uint32 seed);
uint32 random_next(void);
uint32 random_next_word(void);
#if USE_NET
uint32 random_sound(void);
#else
    #define random_sound random_next
#endif
uint64 vector_dot(const VECTOR3 *v0, const VECTOR3 *v1);
sint64 vector_dot_n(const VECTOR3 *vector, const SVECTOR *n);
MATRIX *matrix_apply_small_rot(MATRIX *output, MATRIX *src, const SVECTOR *rot);
void timed_path_set(TIMED_PATH *state, TIMED_PATH_POINT *points);
void timed_path_release(TIMED_PATH *state);
VECTOR3 *timed_path_step(VECTOR3 *output, TIMED_PATH *state, uint32 ticks);
SVECTOR *matrix_rotate_short_dir(const SVECTOR *src, SVECTOR *dst);
sint32 *matrix_rotate_loaded_long(const sint32 *src, sint32 *dst);
void matrix_rotate_long(const MATRIX *matrix, const sint32 *input, sint32 *output);
void matrix_transform_long(const MATRIX *matrix, const sint32 *input, sint32 *output);
uint32 matrix_inverse_rotate_n(const MATRIX *matrix, const SVECTOR *n, sint32 *output);
void matrix_inverse_rotate_long(const MATRIX *matrix, const sint32 *input, sint32 *output);
void matrix_inverse_transform_long(const MATRIX *matrix, const sint32 *input, sint32 *output);
uint32 matrix_load_transpose(const MATRIX *matrix);
void matrix_scale(MATRIX *matrix, const SVECTOR *scale);
void matrix_load(const MATRIX *matrix);
void matrix_rotate_axes(MATRIX *matrix, uint32 x, uint32 y, uint32 z);
void geometry_set_offset(uint32 x, uint32 y);
void geometry_set_proj(uint32 proj);

uint32 math_lzc(uint32 flags);
uint16 matrix_get_scale_hint(const MATRIX *matrix);
uint32 matrix_inverse_rotate_short(const MATRIX *matrix, sint16 *vector);
void matrix_set_scale_hint(MATRIX *matrix, uint16 hint);

#endif
