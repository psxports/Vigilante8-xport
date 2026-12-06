#include <string.h>

#include "game.h"

typedef enum HEIGHT_TRANSFORM_SOURCE
{
    HEIGHT_OBJECT_TRANSFORM,
    HEIGHT_COMPOSED_TRANSFORM
} HEIGHT_TRANSFORM_SOURCE;

static void height_rotate(const MATRIX *matrix, HEIGHT_TRANSFORM_SOURCE src_kind, const sint32 *src, sint32 *dst, uint32 transpose)
{
    VECTOR3 vector;
    uint32 i;
    if (src_kind == HEIGHT_COMPOSED_TRANSFORM)
    {
        for (i = 0; i < 3; ++i)
            vector.v[i] = src[i];
        col_rotate_height_vector(matrix, vector.v, transpose);
        for (i = 0; i < 3; ++i)
            dst[i] = vector.v[i];
    }
    else if (transpose != 0)
    {
        matrix_inverse_rotate_long(matrix, src, dst);
    }
    else
    {
        matrix_rotate_long(matrix, src, dst);
    }
}

static uint32 height_geometry(const COLLISION_SHAPE *shape, const MATRIX *matrix, HEIGHT_TRANSFORM_SOURCE src_kind, uint32 height, const sint32 *point, sint16 *n)
{
    VECTOR3 delta;
    VECTOR3 local;
    VECTOR3 best_n = {.v = {0}};
    sint32 lower;
    sint32 upper;
    uint32 floor;
    sint32 world;
    sint32 candidate;
    sint32 ir_y;
    sint32 divisor;
    uint64 numerator;
    const COLLISION_BOUNDS *box;
    const COLLISION_PLANE *planes, *plane;
    uint32 i, kind, val, translation, idx, rejected, x, z;
    if (shape == NULL)
        return 0;
    for (i = 0; i < 3; ++i)
    {
        val = point[i];
        translation = matrix->t[i];
        delta.v[i] = val - translation;
    }
    const sint32 height_signed = height;
    while (shape->kind != 0)
    {
        kind = shape->kind;
        if (kind == 1)
        {
            box = &((const COLLISION_BOX *)shape)->bounds;
            height_rotate(matrix, src_kind, delta.v, local.v, 1);
            if (local.v[0] >= box->upper.x || box->lower.x >= local.v[0] || local.v[2] >= box->upper.z || box->lower.z >= local.v[2] || local.v[1] >= box->upper.y)
            {
                shape = (const COLLISION_SHAPE *)((const COLLISION_BOX *)shape + 1);
                continue;
            }
            floor = box->lower.y;
            if (local.v[1] >= (sint32)(floor + 10240) || (sint32)(floor - 10240) >= local.v[1])
            {
                shape = (const COLLISION_SHAPE *)((const COLLISION_BOX *)shape + 1);
                continue;
            }
            translation = matrix->t[1];
            world = translation + floor;
            if (world >= height_signed)
            {
                val = point[1];
                if ((sint32)(height + 65536) >= (sint32)val)
                {
                    x = point[0];
                    z = point[2];
                    if (terrain_surface_at(x, z)->corner[0].page != 0)
                    {
                        shape = (const COLLISION_SHAPE *)((const COLLISION_BOX *)shape + 1);
                        continue;
                    }
                }
            }
            if (n != NULL)
            {
                for (i = 0; i < 3; ++i)
                {
                    val = (uint16)matrix->m[i][1];
                    val = -val;
                    n[i] = (sint16)val;
                }
            }
            local.v[1] = box->lower.y;
            height_rotate(matrix, src_kind, local.v, local.v, 0);
            translation = matrix->t[1];
            return translation + local.v[1];
        }
        if (kind != 2)
            continue;
        planes = (const COLLISION_PLANE *)(shape + 1);
        SetRotMatrix((MATRIX *)matrix);
        lower = 0x80010000;
        upper = 0x7FFF0000;
        rejected = 0;
        idx = 0;
        if (shape->count != 0)
        {
            do
            {
                plane = planes + idx;
                xport_gte_write_data(0, plane->n_xy);
                xport_gte_write_data(1, plane->n_z_pad);
                xport_gte_execute(0x486012);
                numerator = ((sint64)plane->distance * 4096);
                val = xport_gte_read_data(9);
                numerator -= (uint64)((sint64)(sint32)val * delta.v[0]);
                val = xport_gte_read_data(11);
                numerator -= (uint64)((sint64)(sint32)val * delta.v[2]);
                ir_y = xport_gte_read_data(10);
                if (ir_y < 0)
                {
                    divisor = xport_gte_read_data(10);
                    candidate = (uint32)__divdi3PSX(numerator, ((sint64)divisor));
                    if (lower < candidate)
                    {
                        lower = candidate;
                        best_n.v[0] = (sint16)xport_gte_read_data(9);
                        best_n.v[1] = (sint16)xport_gte_read_data(10);
                        best_n.v[2] = (sint16)xport_gte_read_data(11);
                    }
                }
                else
                {
                    ir_y = xport_gte_read_data(10);
                    if (ir_y > 0)
                    {
                        divisor = xport_gte_read_data(10);
                        candidate = (uint32)__divdi3PSX(numerator, ((sint64)divisor));
                        if (candidate < delta.v[1])
                        {
                            rejected = 1;
                            break;
                        }
                        if (candidate < upper)
                            upper = candidate;
                    }
                    else if ((sint64)numerator < 0)
                    {
                        rejected = 1;
                        break;
                    }
                }
                val = shape->count;
                ++idx;
            } while (idx < val);
        }
        if (rejected == 0 && lower < upper)
        {
            translation = matrix->t[1];
            world = lower + translation;
            if (world < height_signed)
            {
                val = point[1];
                if ((sint32)(val - 10240) < world && best_n.v[1] < -2048)
                {
                    if (n != NULL)
                    {
                        n[0] = (sint16)best_n.v[0];
                        n[1] = (sint16)best_n.v[1];
                        n[2] = (sint16)best_n.v[2];
                    }
                    translation = matrix->t[1];
                    return translation + lower;
                }
            }
        }
        shape = (const COLLISION_SHAPE *)(planes + shape->count);
    }
    return 0;
}

static uint32 height_children(const OBJECT *object, const MATRIX *matrix, HEIGHT_TRANSFORM_SOURCE src_kind, uint32 height, const sint32 *point, sint16 *n)
{
    OBJECT *child;
    const COLLISION_SHAPE *shape;
    uint32 result, dot;
    sint16 middle;
    MATRIX composed = {0}, input;
    child = object->child;
    while (child != 0)
    {
        shape = child->shape.recs;
        if (shape != 0)
        {
            if (src_kind == HEIGHT_COMPOSED_TRANSFORM)
            {
                memcpy(&input, matrix, sizeof(input));
                CompMatrixLV(&input, &child->transform.sdk, &composed);
            }
            else
            {
                CompMatrixLV((MATRIX *)matrix, &child->transform.sdk, &composed);
            }
            middle = composed.m[1][1];
            if (middle > 0)
                dot = 2049;
            else
            {
                dot = composed.m[0][1] * object->transform.m[0][1];
                dot += middle * object->transform.m[1][1];
                dot += composed.m[2][1] * object->transform.m[2][1];
            }
            if ((sint32)dot >= 2049)
            {
                shape = child->shape.recs;
                result = height_geometry(shape, &composed, HEIGHT_COMPOSED_TRANSFORM, height, point, n);
                if (result != 0)
                    return result;
            }
            if ((child->flags & 0x800) != 0)
            {
                result = height_children(child, &composed, HEIGHT_COMPOSED_TRANSFORM, height, point, n);
                if (result != 0)
                    return result;
            }
        }
        else if ((child->flags & 0x800) != 0)
        {
            if (src_kind == HEIGHT_COMPOSED_TRANSFORM)
            {
                memcpy(&input, matrix, sizeof(input));
                CompMatrixLV(&input, &child->transform.sdk, &composed);
            }
            else
            {
                CompMatrixLV((MATRIX *)matrix, &child->transform.sdk, &composed);
            }
            result = height_children(child, &composed, HEIGHT_COMPOSED_TRANSFORM, height, point, n);
            if (result != 0)
                return result;
        }
        child = child->next;
    }
    return 0;
}

static uint32 col_shape_height(const COLLISION_SHAPE *shape, const MATRIX *matrix, uint32 height, const sint32 *point, sint16 *n)
{
    return height_geometry(shape, matrix, HEIGHT_OBJECT_TRANSFORM, height, point, n);
}

static uint32 col_children_height(const OBJECT *object, const MATRIX *matrix, uint32 height, const sint32 *point, sint16 *n)
{
    return height_children(object, matrix, HEIGHT_OBJECT_TRANSFORM, height, point, n);
}

uint32 object_col_height(const OBJECT *object, uint32 height, const sint32 *point, sint16 *n)
{
    const MATRIX *matrix = &object->transform.sdk;
    uint32 result;
    const COLLISION_SHAPE *shape;
    FUNCTION_MARKER(0x8001F51C, "SLUS_005.10");
    if ((object->flags & 0x800) != 0)
    {
        result = col_children_height(object, matrix, height, point, n);
        if (result != 0)
            return result;
    }
    shape = object->shape.recs;
    return col_shape_height(shape, matrix, height, point, n);
}

sint32 object_ground_height(const OBJECT *object, const sint32 *point, sint16 *n, const TERRAIN_SURFACE **surface_out)
{
    sint32 height;
    OBJECT *candidate;
    uint32 result, x, z;
    FUNCTION_MARKER(0x8001D748u, "SLUS_005.10");
    x = point[0];
    z = point[2];
    height = terrain_height_at(x, z);
    candidate = object->support.object;
    if (candidate != 0u)
    {
        result = object_col_height(candidate, height, point, n);
        if (result == 0u)
        {
            candidate = object->target.link.object;
            if (candidate != 0u)
                result = object_col_height(candidate, height, point, n);
        }
        if (result != 0u)
        {
            if (surface_out != NULL)
                *surface_out = NULL;
            return result;
        }
    }
    if (n != NULL)
    {
        x = point[0];
        z = point[2];
        terrain_triangle_n(x, z, n);
        VectorNormalSS((SVECTOR *)n, (SVECTOR *)n);
    }
    if (surface_out != NULL)
    {
        x = point[0];
        z = point[2];
        *surface_out = terrain_surface_at(x, z);
    }
    return height;
}
