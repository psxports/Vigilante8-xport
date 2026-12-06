#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_text.h"
#include "game_diagnostics.h"
#include "game.h"
#include "psx.h"
#include "xport.h"

COLLISION_CONTACT col_contact;

static const uint8 vehicle_col_sound[12] = {255, 255, 0, 1, 2, 3, 4, 5, 6, 6, 7, 7};

static void col_transform_long(sint32 *vector)
{
    uint32 input[3], high[3], i;
    for (i = 0u; i < 3u; ++i)
    {
        input[i] = vector[i];
        xport_gte_write_data(9u + i, (vector[i] >> 15));
    }
    xport_gte_execute(0x41E012u);
    for (i = 0u; i < 3u; ++i)
        high[i] = xport_gte_read_data(25u + i) << 3;
    for (i = 0u; i < 3u; ++i)
        xport_gte_write_data(9u + i, input[i] & 0x7FFFu);
    xport_gte_execute(0x49E012u);
    for (i = 0u; i < 3u; ++i)
        vector[i] = (xport_gte_read_data(25u + i) + high[i]);
}

static uint32 col_absolute_pair(uint32 val)
{
    if ((sint32)val < 0)
        val = -val;
    if ((val & 0x8000u) != 0u)
        val ^= 0xFFFFu;
    return val;
}

static uint32 col_boxes_overlap(const COLLISION_BOUNDS *box0, const MATRIX *transform0, const COLLISION_BOUNDS *box1, const MATRIX *transform1)
{
    uint32 matrix0[8], matrix1[8];
    uint32 relative[5], column[3][3], i, j, val;
    VECTOR3 delta;
    VECTOR3 center;
    VECTOR3 extent;
    FUNCTION_MARKER(0x8001E1C0u, "SLUS_005.10");
    memcpy(matrix0, transform0, sizeof(matrix0));
    memcpy(matrix1, transform1, sizeof(matrix1));
    for (i = 0u; i < 3u; ++i)
    {
        delta.v[i] = (matrix1[5u + i] - matrix0[5u + i]);
        val = box1->lower.v[i] + (uint32)box1->upper.v[i];
        center.v[i] = (sint32)val / 2;
        val = box1->upper.v[i] - (uint32)box1->lower.v[i];
        extent.v[i] = (sint32)val / 2;
    }
    xport_gte_write_control(0u, (matrix0[0] & 0xFFFFu) | (matrix0[1] & 0xFFFF0000u));
    xport_gte_write_control(3u, (matrix0[1] & 0xFFFFu) | (matrix0[2] & 0xFFFF0000u));
    xport_gte_write_control(1u, (matrix0[0] & 0xFFFF0000u) | (matrix0[3] & 0xFFFFu));
    xport_gte_write_control(2u, (matrix0[3] & 0xFFFF0000u) | (matrix0[2] & 0xFFFFu));
    xport_gte_write_control(4u, matrix0[4]);
    col_transform_long(delta.v);
    for (i = 0u; i < 3u; ++i)
    {
        uint32 xy, z;
        if (i == 0u)
        {
            xy = (matrix1[0] & 0xFFFFu) | (matrix1[1] & 0xFFFF0000u);
            z = matrix1[3];
        }
        else if (i == 1u)
        {
            xy = (matrix1[0] >> 16) | (matrix1[2] << 16);
            z = (((sint16)(matrix1[3] >> 16)));
        }
        else
        {
            xy = (matrix1[1] & 0xFFFFu) | (matrix1[2] & 0xFFFF0000u);
            z = matrix1[4];
        }
        xport_gte_write_data(0u, xy);
        xport_gte_write_data(1u, z);
        xport_gte_execute(0x486012u);
        for (j = 0u; j < 3u; ++j)
            column[i][j] = xport_gte_read_data(9u + j);
    }
    relative[0] = (column[0][0] & 0xFFFFu) | (column[1][0] << 16);
    relative[1] = (column[2][0] & 0xFFFFu) | (column[0][1] << 16);
    relative[2] = (column[1][1] & 0xFFFFu) | (column[2][1] << 16);
    relative[3] = (column[0][2] & 0xFFFFu) | (column[1][2] << 16);
    relative[4] = column[2][2];
    for (i = 0u; i < 5u; ++i)
        xport_gte_write_control(i, relative[i]);
    col_transform_long(center.v);
    for (i = 0u; i < 3u; ++i)
        center.v[i] = (center.v[i] + (uint32)delta.v[i]);
    for (i = 0u; i < 4u; ++i)
        xport_gte_write_control(i, col_absolute_pair(relative[i]));
    val = (((sint16)relative[4]));
    if ((sint32)val < 0)
        val = -val;
    xport_gte_write_control(4u, val);
    col_transform_long(extent.v);
    for (i = 0u; i < 3u; ++i)
    {
        if (box0->upper.v[i] < (sint32)(center.v[i] - (uint32)extent.v[i]) || (sint32)(center.v[i] + (uint32)extent.v[i]) < box0->lower.v[i])
            return 0u;
    }
    return 1u;
}

static uint32 col_box_plane_overlap(const COLLISION_BOUNDS *box, const MATRIX *box_transform, const COLLISION_PLANE *plane, const MATRIX *plane_transform)
{
    uint32 box_matrix[8], plane_matrix[8];
    VECTOR3_SHORT n;
    VECTOR3 local_n;
    sint32 coord;
    sint32 distance;
    sint64 dot = 0;
    uint32 i;
    sint32 center;
    uint32 product;
    uint32 proj = 0u;
    FUNCTION_MARKER(0x8001E408u, "SLUS_005.10");
    memcpy(box_matrix, box_transform, sizeof(box_matrix));
    memcpy(plane_matrix, plane_transform, sizeof(plane_matrix));
    for (i = 0u; i < 5u; ++i)
        xport_gte_write_control(i, plane_matrix[i]);
    xport_gte_write_data(0u, plane->n_xy);
    xport_gte_write_data(1u, plane->n_z_pad);
    xport_gte_execute(0x486012u);
    for (i = 0u; i < 3u; ++i)
        n.v[i] = (sint16)xport_gte_read_data(9u + i);
    for (i = 0u; i < 3u; ++i)
    {
        center = box->lower.v[i] + (uint32)box->upper.v[i];
        coord = (box_matrix[5u + i] + (center / 2) - plane_matrix[5u + i]);
        dot += (sint64)n.v[i] * coord;
    }
    distance = ((uint32)(dot >> 12) - plane->distance);
    if (distance < 0)
        return 1u;
    xport_gte_write_data(0u, ((uint16)n.v[0]) | ((uint32)(uint16)n.v[1] << 16));
    xport_gte_write_data(1u, ((uint16)n.v[2]));
    xport_gte_write_control(0u, (box_matrix[0] & 0xFFFFu) | (box_matrix[1] & 0xFFFF0000u));
    xport_gte_write_control(3u, (box_matrix[1] & 0xFFFFu) | (box_matrix[2] & 0xFFFF0000u));
    xport_gte_write_control(1u, (box_matrix[0] & 0xFFFF0000u) | (box_matrix[3] & 0xFFFFu));
    xport_gte_write_control(2u, (box_matrix[3] & 0xFFFF0000u) | (box_matrix[2] & 0xFFFFu));
    xport_gte_write_control(4u, box_matrix[4]);
    xport_gte_execute(0x486012u);
    for (i = 0u; i < 3u; ++i)
        local_n.v[i] = xport_gte_read_data(9u + i);
    for (i = 0u; i < 3u; ++i)
    {
        product = local_n.v[i] * (box->upper.v[i] - (uint32)box->lower.v[i]);
        if ((sint32)product < 0)
            product = -product;
        proj += product;
    }
    return (distance - (uint32)((sint32)proj / 8192)) >> 31;
}

static uint32 col_find_shape_pair(const COLLISION_SHAPE *shape0, const COLLISION_SHAPE *shape_base1, const MATRIX *matrix0, const MATRIX *matrix1, const COLLISION_SHAPE **hit0, const COLLISION_SHAPE **hit1)
{
    const COLLISION_SHAPE *shape1;
    const COLLISION_BOUNDS *box0, *box1;
    const COLLISION_PLANE *plane;
    uint32 kind0, kind1, idx, count, intersects;
    if (shape0 == NULL || shape_base1 == NULL)
        return 0u;
    while ((kind0 = shape0->kind) != 0u)
    {
        shape1 = shape_base1;
        if (kind0 != 1u && kind0 != 2u)
            continue;
        box0 = kind0 == 1u ? &((const COLLISION_BOX *)shape0)->bounds : NULL;
        while ((kind1 = shape1->kind) != 0u)
        {
            box1 = kind1 == 1u ? &((const COLLISION_BOX *)shape1)->bounds : NULL;
            intersects = 0u;
            if (kind0 == 1u && kind1 == 1u)
            {
                intersects = col_boxes_overlap(box0, matrix0, box1, matrix1);
                if (intersects != 0u)
                    intersects = col_boxes_overlap(box1, matrix1, box0, matrix0);
                if (intersects == 0u)
                    shape1 = (const COLLISION_SHAPE *)((const COLLISION_BOX *)shape1 + 1);
            }
            else if (kind0 == 1u && kind1 == 2u)
            {
                count = shape1->count;
                intersects = 1u;
                for (idx = 0u; idx < count; ++idx)
                {
                    plane = (const COLLISION_PLANE *)(shape1 + 1) + idx;
                    if (col_box_plane_overlap(box0, matrix0, plane, matrix1) == 0u)
                    {
                        intersects = 0u;
                        break;
                    }
                }
                if (intersects == 0u)
                    shape1 = (const COLLISION_SHAPE *)((const COLLISION_PLANE *)(shape1 + 1) + shape1->count);
            }
            else if (kind0 == 2u && kind1 == 1u)
            {
                count = shape0->count;
                intersects = 1u;
                for (idx = 0u; idx < count; ++idx)
                {
                    plane = (const COLLISION_PLANE *)(shape0 + 1) + idx;
                    if (col_box_plane_overlap(box1, matrix1, plane, matrix0) == 0u)
                    {
                        intersects = 0u;
                        break;
                    }
                }
                if (intersects == 0u)
                    shape1 = (const COLLISION_SHAPE *)((const COLLISION_BOX *)shape1 + 1);
            }
            else if (kind0 == 2u && kind1 == 2u)
            {
                shape1 = (const COLLISION_SHAPE *)((const COLLISION_PLANE *)(shape1 + 1) + shape1->count);
            }
            if (intersects != 0u)
            {
                *hit0 = shape0;
                *hit1 = shape1;
                return 1u;
            }
        }
        shape0 = kind0 == 1u ? (const COLLISION_SHAPE *)((const COLLISION_BOX *)shape0 + 1) : (const COLLISION_SHAPE *)((const COLLISION_PLANE *)(shape0 + 1) + shape0->count);
    }
    return 0u;
}

static COLLISION_CONTACT *col_find_object_contact(OBJECT *object0, OBJECT *object1, const MATRIX *matrix0, const MATRIX *matrix1)
{
    const COLLISION_SHAPE *shape0, *shape1, *hit0, *hit1;
    FUNCTION_MARKER(0x8001E9A0u, "SLUS_005.10");
    shape0 = object0->shape.recs;
    if (shape0 == NULL)
        return NULL;
    shape1 = object1->shape.recs;
    if (shape1 == NULL)
        return NULL;
    if (col_find_shape_pair(shape0, shape1, matrix0, matrix1, &hit0, &hit1) == 0u)
        return NULL;
    col_contact.shape0 = hit0;
    col_contact.shape1 = hit1;
    col_contact.object0 = object0;
    col_contact.object1 = object1;
    return &col_contact;
}

static uint32 object_dispatch_col(OBJECT *object, uint32 mode, COLLISION_CONTACT *contact)
{
    OBJECT_EVENT event = {0};
    FUNCTION_MARKER(0x8001E120u, "SLUS_005.10");
    event.contact = contact;
    return object_event(object->handler, object, mode, &event);
}

static void col_rotate_n(const uint32 *matrix, const sint16 *input, sint16 *output, uint32 transpose)
{
    uint32 i;
    xport_gte_write_data(0u, ((uint16)input[0]) | ((uint32)(uint16)input[1] << 16));
    xport_gte_write_data(1u, ((uint16)input[2]));
    if (transpose != 0u)
    {
        xport_gte_write_control(0u, (matrix[0] & 0xFFFFu) | (matrix[1] & 0xFFFF0000u));
        xport_gte_write_control(3u, (matrix[1] & 0xFFFFu) | (matrix[2] & 0xFFFF0000u));
        xport_gte_write_control(1u, (matrix[0] & 0xFFFF0000u) | (matrix[3] & 0xFFFFu));
        xport_gte_write_control(2u, (matrix[3] & 0xFFFF0000u) | (matrix[2] & 0xFFFFu));
        xport_gte_write_control(4u, matrix[4]);
    }
    else
    {
        for (i = 0u; i < 5u; ++i)
            xport_gte_write_control(i, matrix[i]);
    }
    xport_gte_execute(0x486012u);
    for (i = 0u; i < 3u; ++i)
        output[i] = (sint16)xport_gte_read_data(9u + i);
}

static sint32 col_box_plane_depth(const COLLISION_BOUNDS *box, const MATRIX *box_matrix, const COLLISION_PLANE *plane, const MATRIX *plane_matrix)
{
    SVECTOR n = {0, 0, 0, 0};
    SVECTOR plane_n;
    uint32 min_x, min_y, min_z, max_x, max_y, max_z;
    uint32 plane_x, plane_y, plane_z, matrix_x, matrix_y, matrix_z;
    uint32 product_x;
    uint32 product_y;
    uint32 product_z;
    sint32 proj;
    sint32 x;
    sint32 y;
    sint32 z;
    uint32 distance;
    sint64 dot;

    FUNCTION_MARKER(0x8001E6DC, "SLUS_005.10");
    memcpy(&plane_n, plane, sizeof(plane_n));
    ApplyMatrixSV((MATRIX *)plane_matrix, &plane_n, &n);
    min_x = box->lower.x;
    max_x = box->upper.x;
    plane_x = plane_matrix->t[0];
    min_y = box->lower.y;
    max_y = box->upper.y;
    matrix_x = box_matrix->t[0];
    matrix_y = box_matrix->t[1];
    plane_y = plane_matrix->t[1];
    max_z = box->upper.z;
    min_z = box->lower.z;
    matrix_z = box_matrix->t[2];
    plane_z = plane_matrix->t[2];
    x = (matrix_x + ((sint32)(min_x + max_x) / 2) - plane_x);
    y = (matrix_y + ((sint32)(min_y + max_y) / 2) - plane_y);
    z = (matrix_z + ((sint32)(min_z + max_z) / 2) - plane_z);
    dot = (sint64)n.vx * x + (sint64)n.vy * y + (sint64)n.vz * z;
    distance = ((uint32)(dot >> 12) - plane->distance);
    matrix_load_transpose(box_matrix);
    matrix_rotate_short_dir(&n, &n);
    max_x = box->upper.x;
    min_x = box->lower.x;
    max_y = box->upper.y;
    min_y = box->lower.y;
    max_z = box->upper.z;
    min_z = box->lower.z;
    product_x = (n.vx) * (max_x - min_x);
    product_y = (n.vy) * (max_y - min_y);
    product_z = (n.vz) * (max_z - min_z);
    if ((sint32)product_x < 0)
        product_x = -product_x;
    if ((sint32)product_y < 0)
        product_y = -product_y;
    if ((sint32)product_z < 0)
        product_z = -product_z;
    proj = product_x + product_y + product_z;
    return (distance - (proj / 8192));
}

static void col_resolve_geometry(const COLLISION_BOUNDS *box, const COLLISION_SHAPE *shape, uint32 kind, const MATRIX *object_matrix, const MATRIX *other_matrix, COLLISION_RESULT *result)
{
    const COLLISION_PLANE *sel_plane;
    const COLLISION_BOUNDS *box1;
    uint32 i, j, count, sel = 0;
    COLLISION_PLANE plane = {0, 0, 0};
    SVECTOR input = {0, 0, 0, 0};
    sint32 depth, best = -2147483647 - 1;
    if (kind == 1)
    {
        box1 = &((const COLLISION_BOX *)shape)->bounds;
        for (i = 0; i < 6; ++i)
        {
            input.vx = i == 0 ? -4096 : (i == 3 ? 4096 : 0);
            input.vy = i == 1 ? -4096 : (i == 4 ? 4096 : 0);
            input.vz = i == 2 ? -4096 : (i == 5 ? 4096 : 0);
            plane.n_xy = (uint16)input.vx | ((uint32)(uint16)input.vy << 16);
            plane.n_z_pad = (uint16)input.vz;
            plane.distance = i < 3 ? box1->lower.v[i] : box1->upper.v[i - 3];
            if (i < 3)
                plane.distance = -(uint32)plane.distance;
            depth = col_box_plane_depth(box, object_matrix, &plane, other_matrix);
            if (best < depth)
            {
                best = depth;
                sel = i;
            }
        }
        input.vx = sel == 0 ? -4096 : (sel == 3 ? 4096 : 0);
        input.vy = sel == 1 ? -4096 : (sel == 4 ? 4096 : 0);
        input.vz = sel == 2 ? -4096 : (sel == 5 ? 4096 : 0);
        ApplyMatrixSV((MATRIX *)other_matrix, &input, &result->world_n);
    }
    else
    {
        count = shape->count;
        i = 0;
        while (i < count)
        {
            depth = col_box_plane_depth(box, object_matrix, (const COLLISION_PLANE *)(shape + 1) + i, other_matrix);
            if (best < depth)
            {
                best = depth;
                sel = i;
            }
            count = shape->count;
            ++i;
        }
        sel_plane = (const COLLISION_PLANE *)(shape + 1) + sel;
        ApplyMatrixSV((MATRIX *)other_matrix, (SVECTOR *)sel_plane, &result->world_n);
    }
    {
        VECTOR3_SHORT n;
        n.v[0] = result->world_n.vx;
        n.v[1] = result->world_n.vy;
        n.v[2] = result->world_n.vz;
        matrix_inverse_rotate_short(object_matrix, n.v);
        result->local_n.vx = n.v[0];
        result->local_n.vy = n.v[1];
        result->local_n.vz = n.v[2];
    }
    for (j = 0; j < 3; ++j)
    {
        uint32 corner;
        sint16 n = j == 0 ? result->local_n.vx : (j == 1 ? result->local_n.vy : result->local_n.vz);
        corner = (n < 0 ? box->upper.v[j] : box->lower.v[j]);
        result->point.v[j] = corner;
    }
    result->depth = best;
}

COLLISION_CONTACT *col_resolve_contact(const OBJECT *object, COLLISION_CONTACT *contact)
{
    const COLLISION_SHAPE *shape;
    const COLLISION_BOUNDS *box;
    uint32 kind;
    const MATRIX *other_matrix;
    FUNCTION_MARKER(0x8001F5A0, "SLUS_005.10");
    other_matrix = object_world_matrix(contact->object1);
    shape = contact->shape0;
    if (shape->kind != 1)
        return contact;
    box = &((const COLLISION_BOX *)shape)->bounds;
    shape = contact->shape1;
    kind = shape->kind;
    if (kind != 1 && kind != 2)
        return contact;
    col_resolve_geometry(box, shape, kind, &object->transform.sdk, other_matrix, &contact->result);
    return contact;
}

COLLISION_CONTACT *col_reverse_contact(OBJECT *object, const COLLISION_CONTACT *contact, COLLISION_CONTACT *dst)
{
    OBJECT *other;
    FUNCTION_MARKER(0x8001F974u, "SLUS_005.10");
    dst->object = object;
    dst->shape0 = contact->shape1;
    dst->shape1 = contact->shape0;
    dst->object0 = contact->object1;
    dst->object1 = contact->object0;
    other = contact->object;
    return col_resolve_contact(other, dst);
}

uint32 col_apply_impulse(RIGID_OBJECT *object, const sint32 *impulse, const sint32 *point)
{
    FUNCTION_MARKER(0x80017594u, "SLUS_005.10");
    VECTOR3 t;
    VECTOR3 lever;
    sint32 product;
    uint32 i, mac, result = 0, velocity_y, velocity_z;
    SetRotMatrix(&object->object.transform.sdk);
    for (i = 0; i < 3; ++i)
        t.v[i] = impulse[i];
    col_transform_long(t.v);
    for (i = 0; i < 3; ++i)
        lever.v[i] = point[i];
    for (i = 0; i < 3; ++i)
        xport_gte_write_control(i * 2, lever.v[i] >> 4);
    for (i = 0; i < 3; ++i)
        xport_gte_write_data(9 + i, impulse[i] >> 3);
    xport_gte_execute(0x178000C);
    object->velocity.v[0] = (uint32)object->velocity.v[0] + t.v[0];
    velocity_y = object->velocity.v[1];
    velocity_z = object->velocity.v[2];
    object->velocity.v[1] = velocity_y + t.v[1];
    object->velocity.v[2] = velocity_z + t.v[2];
    for (i = 0; i < 3; ++i)
    {
        mac = xport_gte_read_data(25 + i);
        product = mac * (object->inverse_inertia.v[i]);
        result = (uint32)object->angular_velocity.v[i] + product / 64;
        object->angular_velocity.v[i] = result;
    }
    return result;
}

static sint32 col_divide(sint32 dividend, sint32 divisor)
{
    if (divisor == 0)
        return dividend < 0 ? 1 : -1;
    if (dividend == (sint32)0x80000000u && divisor == -1)
        return dividend;
    return dividend / divisor;
}

static COLLISION_CONTACT *col_find_child_contact(OBJECT *object0, OBJECT *object1, const MATRIX *matrix)
{
    OBJECT *child = object1->child;
    COLLISION_CONTACT *result;
    MATRIX child_matrix;
    MATRIX composed;
    FUNCTION_MARKER(0x8001ECC4u, "SLUS_005.10");
    while (child != 0u)
    {
        if (child->shape.recs != NULL && (child->flags & 0x20u) == 0u)
        {
            MATRIX matrix0;
            memcpy(&child_matrix, &child->transform.sdk, sizeof(child_matrix));
            CompMatrixLV((MATRIX *)matrix, &child_matrix, &composed);
            memcpy(&matrix0, &object0->transform.sdk, sizeof(matrix0));
            result = col_find_object_contact(object0, child, &matrix0, &composed);
            if (result != 0u)
                return result;
            if ((child->flags & 0x800u) != 0u)
            {
                result = col_find_child_contact(object0, child, &composed);
                if (result != 0u)
                    return result;
            }
        }
        else if ((child->flags & 0x800u) != 0u)
        {
            memcpy(&child_matrix, &child->transform.sdk, sizeof(child_matrix));
            CompMatrixLV((MATRIX *)matrix, &child_matrix, &composed);
            result = col_find_child_contact(object0, child, &composed);
            if (result != 0u)
                return result;
        }
        child = child->next;
    }
    return NULL;
}

static uint32 col_process_pair(OBJECT *object0, OBJECT *object1)
{
    sint32 radius, distance;
    uint32 i, result;
    COLLISION_CONTACT *contact = NULL;
    const COLLISION_SHAPE *shape0, *shape1;
    OBJECT *hit_object0, *hit_object1;
    const MATRIX *matrix0, *matrix1;
    uint32 component0, component1;
    sint32 id0, id1;
    FUNCTION_MARKER(0x8001EDB4, "SLUS_005.10");
    id0 = object0->id;
    id1 = object1->id;
    if (id0 == id1)
        return 0;
    component0 = object0->extent;
    component1 = object1->extent;
    radius = (component0 + component1);
    for (i = 0; i < 3; ++i)
    {
        component0 = object0->transform.t[i];
        component1 = object1->transform.t[i];
        distance = (component0 - component1);
        if (distance < 0)
            distance = (0u - distance);
        if (distance >= radius)
            return 0;
    }
    if ((object1->flags & 0x40) != 0)
    {
        if (object0->support.object != NULL)
            object_ref_set(&object0->target.link, object0, object1);
        else
            object_ref_set(&object0->support, object0, object1);
    }
    if ((object1->flags & 0x800) != 0)
    {
        matrix1 = &object1->transform.sdk;
        contact = col_find_child_contact(object0, object1, matrix1);
    }
    if (contact == 0)
    {
        matrix0 = &object0->transform.sdk;
        matrix1 = &object1->transform.sdk;
        contact = col_find_object_contact(object0, object1, matrix0, matrix1);
    }
    if (contact == 0)
        return 0;
    object_borrow_begin();
    contact->object = object1;
    result = object_dispatch_col(object0, 3, contact);
    if (result != 0 && result != 0xFFFFFFFF)
    {
        result >>= 31;
        goto pair_complete;
    }
    shape0 = contact->shape0;
    shape1 = contact->shape1;
    hit_object0 = contact->object0;
    hit_object1 = contact->object1;
    contact->object = object0;
    contact->shape0 = shape1;
    contact->shape1 = shape0;
    contact->object0 = hit_object1;
    contact->object1 = hit_object0;
    result >>= 31;
    if ((sint32)object_dispatch_col(object1, 3, contact) < 0)
        result |= 2;
pair_complete:
    object_borrow_end();
    return result;
}

static uint32 col_process_tree(OBJECT_TREE *tree, OBJECT *object)
{
    uint32 kind = tree->kind, coord, radius;
    OBJECT_NODE *node, *next;
    OBJECT *other;
    uint32 pos;
    sint32 plane;
    FUNCTION_MARKER(0x80020F14, "SLUS_005.10");
    if (kind == 0)
    {
        node = tree->objects.head.next;
        next = node->next;
        while (next != 0)
        {
            other = node->object;
            if ((other->flags & 0x20) == 0 && col_process_pair(object, other) != 0)
                return 0;
            node = next;
            next = next->next;
        }
        return 1;
    }
    if (kind != 1 && kind != 2)
        return 2;
    coord = kind == 1 ? 0 : 2;
    pos = object->transform.t[coord];
    radius = object->extent;
    plane = tree->branch.split;
    if ((sint32)(pos - radius) < plane && col_process_tree(tree->branch.child[0], object) == 0)
        return 0;
    pos = object->transform.t[coord];
    radius = object->extent;
    plane = tree->branch.split;
    if (plane < (sint32)(pos + radius) && col_process_tree(tree->branch.child[1], object) == 0)
        return 0;
    return 1;
}

static void col_update_objects(void)
{
    OBJECT_NODE *node = object_active.head.next, *next = node->next, *candidate, *following;
    OBJECT *object, *other;
    uint32 flags;
    FUNCTION_MARKER(0x8002169C, "SLUS_005.10");
    while (next != 0)
    {
        object = node->object;
        if ((object->flags & 0x20) == 0)
        {
            object_ref_clear(&object->target.link);
            object_ref_clear(&object->support);
            candidate = next;
            following = candidate->next;
            while (following != 0)
            {
                other = candidate->object;
                flags = other->flags;
                if ((flags & 0x20) == 0 && (flags & object->flags & 0x200) == 0 && col_process_pair(object, other) != 0)
                    return;
                candidate = following;
                following = following->next;
            }
            if ((object->flags & 0x100) == 0)
                (void)col_process_tree(object_tree, object);
        }
        node = next;
        next = next->next;
    }
}

void col_update(void)
{
    FUNCTION_MARKER(0x80021678, "SLUS_005.10");
    col_update_objects();
}

void col_rotate_height_vector(const MATRIX *transform, sint32 *vector, uint32 transpose)
{
    uint32 matrix[5], i;
    for (i = 0; i < 5; ++i)
        memcpy(&matrix[i], (const uint8 *)transform + 4 * i, sizeof(matrix[i]));
    if (transpose != 0)
    {
        xport_gte_write_control(0, (matrix[0] & 0xFFFF) | (matrix[1] & 0xFFFF0000));
        xport_gte_write_control(3, (matrix[1] & 0xFFFF) | (matrix[2] & 0xFFFF0000));
        xport_gte_write_control(1, (matrix[0] & 0xFFFF0000) | (matrix[3] & 0xFFFF));
        xport_gte_write_control(2, (matrix[3] & 0xFFFF0000) | (matrix[2] & 0xFFFF));
        xport_gte_write_control(4, matrix[4]);
    }
    else
    {
        for (i = 0; i < 5; ++i)
            xport_gte_write_control(i, matrix[i]);
    }
    col_transform_long(vector);
}

uint32 vehicle_handle_col(VEHICLE *object, COLLISION_CONTACT *contact)
{
    OBJECT *other;
    OBJECT *base = &object->rigid.object;
    VEHICLE *owner, *other_vehicle;
    const OBJECT_HANDLER *callback;
    uint32 kind, flags, i, count, product, voice, sample, tag, mass, component, other_mass, other_component;
    VECTOR3 velocity;
    VECTOR3 impulse;
    sint32 impact;
    sint32 transfer;
    sint32 damage;
    sint32 scale;
    sint32 player_kind;
    sint32 coefficient;
    char message[64];
    COLLISION_RESULT *resolved;
    FUNCTION_MARKER(0x8002D82Cu, "SLUS_005.10");
    kind = contact->object1->kind;
    other = contact->object;
    if (kind == 3u)
        return 0u;
    col_resolve_contact(&object->rigid.object, contact);
    resolved = &contact->result;
    kind = other->kind;
    if (kind == 7u)
    {
        if (object->timer[VEHICLE_TIMER_VULNERABILITY] != 0u)
        {
            vehicle_show_shield(object);
            return 0u;
        }
        if ((other->flags & 0x800000u) != 0u)
        {
            owner = (VEHICLE *)((OWNED_PROJECTILE *)other)->owner.object;
            if (owner != NULL)
            {
                if (owner->controls.combo_timer != 0u && base->id == owner->controls.combo_target_id && other->template_idx != owner->controls.combo_weapon_template)
                {
                    count = (owner->controls.combo_count + 1u) & 0xFFu;
                    owner->controls.combo_count = count;
                    owner->controls.combo_timer = 30u;
                    product = other->health * (count + 1u);
                    tag = (uint8)other->template_idx;
                    other->health = product < 0xFFFFu ? product : 0xFFFFu;
                }
                else
                {
                    owner->controls.combo_timer = owner->controls.combo_count != 0u ? 1u : 30u;
                    owner->controls.combo_target_id = (uint8)base->id;
                    tag = (uint8)other->template_idx;
                }
                owner->controls.combo_weapon_template = tag;
            }
            flags = other->flags & 0xFF7FFFFFu;
            other->flags = flags;
            if (base->health == 0u && (flags & 0x1000000u) != 0u)
            {
                if (owner != NULL && owner->rigid.object.id < 0)
                {
                    const uint8 *name = object_disp_name(object);
                    (void)game_format_string((uint8 *)message, sizeof(message), RESULT_TEXT_TOTALED, name);
                    hud_message_center(video_state.split_layout != 0u ? 0u - (owner->rigid.object.id) : 0u, message);
                }
                vehicle_destroy(object);
                effect_flash_at(base->transform.t, 0x080000FFu);
                component = object->rigid.velocity.v[1];
                object->rigid.angular_velocity.v[1] = 50000u;
                object->rigid.velocity.v[1] = component - 976512u;
                if (owner != NULL)
                {
                    vehicle_play_voice(owner);
                    owner->controls.totaled_count = owner->controls.totaled_count + 1u;
                }
            }
        }
        vehicle_apply_damage(object, -other->health, resolved->point.v, 1u);
        return 0u;
    }
    if (kind == 1u)
    {
        if ((other->flags & 0x10000u) != 0u)
        {
            if (other->type == &effect_tumble_type)
            {
                other->flags |= 0x20u;
                return 0u;
            }
            coefficient = (sint32)other->extent / 256;
            product = (((uint16)other->debris.spin.z) | ((uint32)other->debris.active << 16) | ((uint32)other->debris.bounces << 24));
        }
        else
        {
            product = vector_len(&other->debris.velocity);
            coefficient = (sint32)other->extent / 256;
        }
        damage = (sint32)(product * coefficient) / 4096;
        mass = base->health >> 2;
        if (damage >= (sint32)mass)
            damage = mass;
        other->flags = other->flags | 0x20u;
        vehicle_apply_damage_if_vulnerable(object, (0u - damage), resolved->point.v, 0u);
        return 0u;
    }
    if (kind == 2u)
    {
        other_vehicle = (VEHICLE *)other;
        for (i = 0u; i < 3u; ++i)
        {
            mass = object->rigid.mass >> 6;
            component = object->rigid.velocity.v[i];
            other_mass = other_vehicle->rigid.mass >> 6;
            other_component = other_vehicle->rigid.velocity.v[i];
            velocity.v[i] = (component * mass - other_component * other_mass);
        }
        impact = (sint32)(vector_dot_n(velocity.v, &resolved->world_n) >> 13);
        if (impact < 0)
        {
            transfer = col_divide(impact, object->rigid.mass >> 6);
            matrix_inverse_rotate_n(&base->transform.sdk, &resolved->world_n, impulse.v);
            scale = (-(resolved->depth * 2u + transfer));
            for (i = 0u; i < 3u; ++i)
                impulse.v[i] = (sint32)((sint64)impulse.v[i] * scale >> 12);
            col_apply_impulse(&object->rigid, impulse.v, resolved->point.v);
            damage = transfer / 8192;
            if (damage < -8)
            {
                vehicle_apply_damage_if_vulnerable(object, damage, resolved->point.v, 1u);
                player_kind = base->id;
                if (player_kind < 0)
                    input_rumble_start(~(uint32)player_kind, 10u, 192u, 0u, 64u);
            }
            matrix_transform_long(&base->transform.sdk, resolved->point.v, resolved->point.v);
            matrix_inverse_transform_long(&other->transform.sdk, resolved->point.v, resolved->point.v);
            transfer = col_divide(impact, other_vehicle->rigid.mass >> 6);
            matrix_inverse_rotate_n(&other->transform.sdk, &resolved->world_n, impulse.v);
            scale = (resolved->depth * 2u + transfer);
            for (i = 0u; i < 3u; ++i)
                impulse.v[i] = (sint32)((sint64)impulse.v[i] * scale >> 12);
            col_apply_impulse(&other_vehicle->rigid, impulse.v, resolved->point.v);
            damage = transfer / 8192;
            if (damage < -8)
            {
                vehicle_apply_damage_if_vulnerable(other_vehicle, damage, resolved->point.v, 1u);
                player_kind = other->id;
                if (player_kind < 0)
                    input_rumble_start(~(uint32)player_kind, 10u, 192u, 0u, 64u);
            }
            if ((base->flags & 0x8000u) == 0u && object->speed >= 458)
            {
                voice = audio_find_voice();
                audio_play_at_point(voice, audio_playback.main_bank, 30u, other->pos.v);
            }
        }
        base->flags = base->flags | 0x18000u;
        return 1u;
    }
    if ((base->support.object == other || base->target.link.object == other) && resolved->world_n.vy < -2048)
        return 0u;
    impact = (sint32)(vector_dot_n(object->rigid.velocity.v, &resolved->world_n) >> 13);
    if (impact >= 0)
        return 0u;
    transfer = (sint32)(0u - impact) / 16384;
    transfer = (sint32)((uint32)transfer * object->rigid.mass) / 4096;
    callback = other->handler;
    {
        OBJECT_EVENT damage = {0};
        damage.val.scalar = transfer;
        damage.contact = contact;
        if (callback != NULL && object_event(callback, other, 8u, &damage) != 0u)
            return 0u;
    }
    matrix_inverse_rotate_n(&base->transform.sdk, &resolved->world_n, impulse.v);
    scale = (-(resolved->depth + (uint32)impact));
    for (i = 0u; i < 3u; ++i)
        impulse.v[i] = (sint32)((sint64)impulse.v[i] * scale >> 12);
    col_apply_impulse(&object->rigid, impulse.v, resolved->point.v);
    if ((base->flags & 0x8000u) == 0u)
    {
        damage = -other->health;
        if (damage < impact / 16384)
            damage = impact / 16384;
        vehicle_apply_damage_if_vulnerable(object, damage, resolved->point.v, 0u);
        player_kind = base->id;
        if (player_kind < 0)
            input_rumble_set_decay(~(uint32)player_kind, 255u, 0u, 64u);
        if (object->speed >= 458)
        {
            sample = (uint16)other->id >> 4;
            if (sample >= 11u)
                sample = 11u;
            sample = vehicle_col_sound[sample];
            if (sample != 255u)
            {
                voice = audio_find_voice();
                audio_play_at_point(voice, audio_playback.main_bank, sample, other->transform.t);
            }
        }
    }
    base->flags = base->flags | 0x18000u;
    return 0u;
}
