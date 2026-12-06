#ifndef VECTOR_MATH_H
#define VECTOR_MATH_H

#include <stddef.h>

#include "psx.h"

#include "xport.h"

typedef union VECTOR3
{
    struct
    {
        sint32 x, y, z;
    };

    sint32 v[3];
    /* retain unsigned low-word working arithmetic */
    uint32 u[3];
} VECTOR3;

typedef char VECTOR3_LAYOUT_CHECK[sizeof(VECTOR3) == 12 && offsetof(VECTOR3, x) == 0 && offsetof(VECTOR3, y) == 4 && offsetof(VECTOR3, z) == 8 ? 1 : -1];

typedef union VECTOR3_SHORT
{
    struct
    {
        sint16 x, y, z;
    };

    sint16 v[3];
} VECTOR3_SHORT;

typedef char VECTOR3_SHORT_LAYOUT_CHECK[sizeof(VECTOR3_SHORT) == 6 && offsetof(VECTOR3_SHORT, x) == 0 && offsetof(VECTOR3_SHORT, y) == 2 && offsetof(VECTOR3_SHORT, z) == 4 ? 1 : -1];

uint32 math_sqrt64_approx(uint64 val);

uint64 vector_dot(const VECTOR3 *v0, const VECTOR3 *v1);
uint32 vector_len(const VECTOR3 *vector);
uint32 vector_distance(const VECTOR3 *v0, const VECTOR3 *v1);

sint32 vector_dot_short(const sint16 *left, const sint16 *right);
sint16 *vector_normalize_components(const VECTOR3 *vector, sint16 *n);
sint16 *vector_dir(sint16 *n, const VECTOR3 *v0, const VECTOR3 *v1);

/* preserve the distinct original 32-bit and GTE arithmetic variants */

uint32 vector_len_sq_short_gte(const sint16 *vector);

sint64 vector_dot_n(const sint32 *vector, const SVECTOR *n);
SVECTOR *matrix_rotate_short_dir(const SVECTOR *src, SVECTOR *dst);
void geometry_set_offset(uint32 x, uint32 y);
void geometry_set_proj(uint32 proj);

#endif
