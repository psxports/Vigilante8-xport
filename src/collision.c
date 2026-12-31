#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "collision.h"
#include "text.h"
#include "game.h"
#include "psx.h"
#include "xport.h"

COLLISION_CONTACT col_contact;

static const uint8 vehicle_col_sound[12] = {255, 255, 0, 1, 2, 3, 4, 5, 6, 6, 7, 7};

static void col_transform_long(sint32 *vector)
{
    uint32 input[3], high[3], i;
    for (i = 0; i < 3; ++i)
    {
        input[i] = vector[i];
        xport_gte_write_data(9 + i, vector[i] >> 15);
    }
    xport_gte_execute(0x41E012);
    for (i = 0; i < 3; ++i)
    {
        high[i] = xport_gte_read_data(25 + i) << 3;
    }
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, input[i] & 0x7FFF);
    }
    xport_gte_execute(0x49E012);
    for (i = 0; i < 3; ++i)
    {
        vector[i] = xport_gte_read_data(25 + i) + high[i];
    }
}

static uint32 col_absolute_pair(uint32 val)
{
    if ((sint32)val < 0)
        val = 0 - val;
    if ((val & 0x8000) != 0)
        val ^= 0xFFFF;
    return val;
}

static uint32 col_boxes_overlap(const COLLISION_BOUNDS *box0, const MATRIX *transform0, const COLLISION_BOUNDS *box1, const MATRIX *transform1)
{
    uint32 matrix0[8], matrix1[8];
    uint32 relative[5], column[3][3], i, j, val;
    VECTOR3 delta;
    VECTOR3 center;
    VECTOR3 extent;
    FUNCTION_MARKER(0x8001E1C0, "SLUS_005.10");
    memcpy(matrix0, transform0, sizeof(matrix0));
    memcpy(matrix1, transform1, sizeof(matrix1));
    for (i = 0; i < 3; ++i)
    {
        delta.v[i] = matrix1[5 + i] - matrix0[5 + i];
        val = box1->lower.v[i] + (uint32)box1->upper.v[i];
        center.v[i] = (sint32)val / 2;
        val = box1->upper.v[i] - (uint32)box1->lower.v[i];
        extent.v[i] = (sint32)val / 2;
    }
    xport_gte_write_control(0, matrix0[0] & 0xFFFF | matrix0[1] & 0xFFFF0000);
    xport_gte_write_control(3, matrix0[1] & 0xFFFF | matrix0[2] & 0xFFFF0000);
    xport_gte_write_control(1, matrix0[0] & 0xFFFF0000 | matrix0[3] & 0xFFFF);
    xport_gte_write_control(2, matrix0[3] & 0xFFFF0000 | matrix0[2] & 0xFFFF);
    xport_gte_write_control(4, matrix0[4]);
    col_transform_long(delta.v);
    for (i = 0; i < 3; ++i)
    {
        uint32 xy, z;
        if (i == 0)
        {
            xy = matrix1[0] & 0xFFFF | matrix1[1] & 0xFFFF0000;
            z = matrix1[3];
        }
        else if (i == 1)
        {
            xy = matrix1[0] >> 16 | matrix1[2] << 16;
            z = ((sint16)(matrix1[3] >> 16));
        }
        else
        {
            xy = matrix1[1] & 0xFFFF | matrix1[2] & 0xFFFF0000;
            z = matrix1[4];
        }
        xport_gte_write_data(0, xy);
        xport_gte_write_data(1, z);
        xport_gte_execute(0x486012);
        for (j = 0; j < 3; ++j)
        {
            column[i][j] = xport_gte_read_data(9 + j);
        }
    }
    relative[0] = column[0][0] & 0xFFFF | column[1][0] << 16;
    relative[1] = column[2][0] & 0xFFFF | column[0][1] << 16;
    relative[2] = column[1][1] & 0xFFFF | column[2][1] << 16;
    relative[3] = column[0][2] & 0xFFFF | column[1][2] << 16;
    relative[4] = column[2][2];
    for (i = 0; i < 5; ++i)
    {
        xport_gte_write_control(i, relative[i]);
    }
    col_transform_long(center.v);
    center.x += delta.x;
    center.y += delta.y;
    center.z += delta.z;
    for (i = 0; i < 4; ++i)
    {
        xport_gte_write_control(i, col_absolute_pair(relative[i]));
    }
    val = ((sint16)relative[4]);
    if ((sint32)val < 0)
        val = 0 - val;
    xport_gte_write_control(4, val);
    col_transform_long(extent.v);
    for (i = 0; i < 3; ++i)
    {
        if (box0->upper.v[i] < (sint32)(center.v[i] - (uint32)extent.v[i]) || (sint32)(center.v[i] + (uint32)extent.v[i]) < box0->lower.v[i])
            return 0;
    }
    return 1;
}

static uint32 col_box_plane_overlap(const COLLISION_BOUNDS *box, const MATRIX *box_transform, const COLLISION_PLANE *plane, const MATRIX *plane_transform)
{
    uint32 box_matrix[8], plane_matrix[8];
    SVECTOR3 n;
    VECTOR3 local_n;
    sint32 distance;
    sint64 dot = 0;
    uint32 i;
    uint32 product;
    sint32 proj = 0;
    FUNCTION_MARKER(0x8001E408, "SLUS_005.10");
    memcpy(box_matrix, box_transform, sizeof(box_matrix));
    memcpy(plane_matrix, plane_transform, sizeof(plane_matrix));
    for (i = 0; i < 5; ++i)
    {
        xport_gte_write_control(i, plane_matrix[i]);
    }
    xport_gte_write_data(0, plane->n_xy);
    xport_gte_write_data(1, plane->n_z_pad);
    xport_gte_execute(0x486012);
    for (i = 0; i < 3; ++i)
    {
        n.v[i] = (sint16)xport_gte_read_data(9 + i);
    }
    for (i = 0; i < 3; ++i)
    {
        dot += (sint64)n.v[i] * (sint32)(box_matrix[5 + i] + (sint32)(box->lower.v[i] + (uint32)box->upper.v[i]) / 2 - plane_matrix[5 + i]);
    }
    distance = (uint32)(dot >> 12) - plane->distance;
    if (distance < 0)
        return 1;
    xport_gte_write_data(0, ((uint16)n.x) | (uint32)(uint16)n.y << 16);
    xport_gte_write_data(1, ((uint16)n.z));
    xport_gte_write_control(0, box_matrix[0] & 0xFFFF | box_matrix[1] & 0xFFFF0000);
    xport_gte_write_control(3, box_matrix[1] & 0xFFFF | box_matrix[2] & 0xFFFF0000);
    xport_gte_write_control(1, box_matrix[0] & 0xFFFF0000 | box_matrix[3] & 0xFFFF);
    xport_gte_write_control(2, box_matrix[3] & 0xFFFF0000 | box_matrix[2] & 0xFFFF);
    xport_gte_write_control(4, box_matrix[4]);
    xport_gte_execute(0x486012);
    for (i = 0; i < 3; ++i)
    {
        local_n.v[i] = xport_gte_read_data(9 + i);
    }
    for (i = 0; i < 3; ++i)
    {
        product = local_n.v[i] * (box->upper.v[i] - (uint32)box->lower.v[i]);
        if ((sint32)product < 0)
            product = 0 - product;
        proj += product;
    }
    return (distance - (uint32)(proj / 8192)) >> 31;
}

static uint32 col_find_shape_pair(const COLLISION_SHAPE *shape0, const COLLISION_SHAPE *shape_base1, const MATRIX *matrix0, const MATRIX *matrix1, const COLLISION_SHAPE **hit0, const COLLISION_SHAPE **hit1)
{
    const COLLISION_SHAPE *shape1;
    const COLLISION_BOUNDS *box0, *box1;
    const COLLISION_PLANE *plane;
    uint32 kind0, kind1, idx, count, intersects;
    if (shape0 == NULL || shape_base1 == NULL)
        return 0;
    while ((kind0 = shape0->kind) != 0)
    {
        shape1 = shape_base1;
        if (kind0 != 1 && kind0 != 2)
            continue;
        box0 = kind0 == 1 ? &((const COLLISION_BOX *)shape0)->bounds : NULL;
        while ((kind1 = shape1->kind) != 0)
        {
            box1 = kind1 == 1 ? &((const COLLISION_BOX *)shape1)->bounds : NULL;
            intersects = 0;
            if (kind0 == 1 && kind1 == 1)
            {
                intersects = col_boxes_overlap(box0, matrix0, box1, matrix1);
                if (intersects != 0)
                    intersects = col_boxes_overlap(box1, matrix1, box0, matrix0);
                if (intersects == 0)
                    shape1 = (const COLLISION_SHAPE *)((const COLLISION_BOX *)shape1 + 1);
            }
            else if (kind0 == 1 && kind1 == 2)
            {
                count = shape1->count;
                intersects = 1;
                for (idx = 0; idx < count; ++idx)
                {
                    plane = (const COLLISION_PLANE *)(shape1 + 1) + idx;
                    if (col_box_plane_overlap(box0, matrix0, plane, matrix1) == 0)
                    {
                        intersects = 0;
                        break;
                    }
                }
                if (intersects == 0)
                    shape1 = (const COLLISION_SHAPE *)((const COLLISION_PLANE *)(shape1 + 1) + shape1->count);
            }
            else if (kind0 == 2 && kind1 == 1)
            {
                count = shape0->count;
                intersects = 1;
                for (idx = 0; idx < count; ++idx)
                {
                    plane = (const COLLISION_PLANE *)(shape0 + 1) + idx;
                    if (col_box_plane_overlap(box1, matrix1, plane, matrix0) == 0)
                    {
                        intersects = 0;
                        break;
                    }
                }
                if (intersects == 0)
                    shape1 = (const COLLISION_SHAPE *)((const COLLISION_BOX *)shape1 + 1);
            }
            else if (kind0 == 2 && kind1 == 2)
            {
                shape1 = (const COLLISION_SHAPE *)((const COLLISION_PLANE *)(shape1 + 1) + shape1->count);
            }
            if (intersects != 0)
            {
                *hit0 = shape0;
                *hit1 = shape1;
                return 1;
            }
        }
        shape0 = kind0 == 1 ? (const COLLISION_SHAPE *)((const COLLISION_BOX *)shape0 + 1) : (const COLLISION_SHAPE *)((const COLLISION_PLANE *)(shape0 + 1) + shape0->count);
    }
    return 0;
}

static COLLISION_CONTACT *col_find_object_contact(OBJECT *object0, OBJECT *object1, const MATRIX *matrix0, const MATRIX *matrix1)
{
    const COLLISION_SHAPE *shape0, *shape1, *hit0, *hit1;
    FUNCTION_MARKER(0x8001E9A0, "SLUS_005.10");
    shape0 = object0->shape.recs;
    if (shape0 == NULL)
        return NULL;
    shape1 = object1->shape.recs;
    if (shape1 == NULL)
        return NULL;
    if (col_find_shape_pair(shape0, shape1, matrix0, matrix1, &hit0, &hit1) == 0)
        return NULL;
    col_contact.shape0 = hit0;
    col_contact.shape1 = hit1;
    col_contact.object0 = object0;
    col_contact.object1 = object1;
    return &col_contact;
}

static sint32 object_dispatch_col(OBJECT *object, uint32 mode, COLLISION_CONTACT *contact)
{
    OBJECT_EVENT event = {0};
    FUNCTION_MARKER(0x8001E120, "SLUS_005.10");
    event.contact = contact;
    return object_event(object->handler, object, mode, &event);
}

static void col_rotate_n(const uint32 *matrix, const sint16 *input, sint16 *output, uint32 transpose)
{
    uint32 i;
    xport_gte_write_data(0, ((uint16)input[0]) | (uint32)(uint16)input[1] << 16);
    xport_gte_write_data(1, ((uint16)input[2]));
    if (transpose != 0)
    {
        xport_gte_write_control(0, matrix[0] & 0xFFFF | matrix[1] & 0xFFFF0000);
        xport_gte_write_control(3, matrix[1] & 0xFFFF | matrix[2] & 0xFFFF0000);
        xport_gte_write_control(1, matrix[0] & 0xFFFF0000 | matrix[3] & 0xFFFF);
        xport_gte_write_control(2, matrix[3] & 0xFFFF0000 | matrix[2] & 0xFFFF);
        xport_gte_write_control(4, matrix[4]);
    }
    else
    {
        for (i = 0; i < 5; ++i)
        {
            xport_gte_write_control(i, matrix[i]);
        }
    }
    xport_gte_execute(0x486012);
    for (i = 0; i < 3; ++i)
    {
        output[i] = (sint16)xport_gte_read_data(9 + i);
    }
}

static sint32 col_box_plane_depth(const COLLISION_BOUNDS *box, const MATRIX *box_matrix, const COLLISION_PLANE *plane, const MATRIX *plane_matrix)
{
    SVECTOR n = {0, 0, 0, 0};
    SVECTOR plane_n;
    sint32 product_x;
    sint32 product_y;
    sint32 product_z;
    uint32 distance;
    FUNCTION_MARKER(0x8001E6DC, "SLUS_005.10");
    memcpy(&plane_n, plane, sizeof(plane_n));
    ApplyMatrixSV((MATRIX *)plane_matrix, &plane_n, &n);
    distance = (uint32)(((sint64)n.vx * (box_matrix->t[0] + (box->lower.x + box->upper.x) / 2 - plane_matrix->t[0]) + (sint64)n.vy * (box_matrix->t[1] + (box->lower.y + box->upper.y) / 2 - plane_matrix->t[1]) + (sint64)n.vz * (box_matrix->t[2] + (box->lower.z + box->upper.z) / 2 - plane_matrix->t[2])) >> 12) - plane->distance;
    matrix_load_transpose(box_matrix);
    matrix_rotate_short_dir(&n, &n);
    product_x = n.vx * (box->upper.x - box->lower.x);
    product_y = n.vy * (box->upper.y - box->lower.y);
    product_z = n.vz * (box->upper.z - box->lower.z);
    if (product_x < 0)
        product_x = -product_x;
    if (product_y < 0)
        product_y = -product_y;
    if (product_z < 0)
        product_z = -product_z;
    return distance - (product_x + product_y + product_z) / 8192;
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
            plane.n_xy = (uint16)input.vx | (uint32)(uint16)input.vy << 16;
            plane.n_z_pad = (uint16)input.vz;
            plane.distance = i < 3 ? box1->lower.v[i] : box1->upper.v[i - 3];
            if (i < 3)
                plane.distance = 0 - ((uint32)plane.distance);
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
        SVECTOR3 n;
        n.x = result->world_n.vx;
        n.y = result->world_n.vy;
        n.z = result->world_n.vz;
        matrix_inverse_rotate_short(object_matrix, n.v);
        result->local_n.vx = n.x;
        result->local_n.vy = n.y;
        result->local_n.vz = n.z;
    }
    for (j = 0; j < 3; ++j)
    {
        sint32 corner;
        corner = ((sint16)(j == 0 ? result->local_n.vx : (j == 1 ? result->local_n.vy : result->local_n.vz)) < 0 ? box->upper.v[j] : box->lower.v[j]);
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
    col_resolve_geometry(box, shape, kind, &object->matrix, other_matrix, &contact->result);
    return contact;
}

COLLISION_CONTACT *col_reverse_contact(OBJECT *object, const COLLISION_CONTACT *contact, COLLISION_CONTACT *dst)
{
    OBJECT *other;
    FUNCTION_MARKER(0x8001F974, "SLUS_005.10");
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
    FUNCTION_MARKER(0x80017594, "SLUS_005.10");
    VECTOR3 t;
    VECTOR3 lever;
    uint32 i;
    uint32 mac;
    uint32 result = 0;
    SetRotMatrix(&object->object.matrix);
    for (i = 0; i < 3; ++i)
    {
        t.v[i] = impulse[i];
    }
    col_transform_long(t.v);
    for (i = 0; i < 3; ++i)
    {
        lever.v[i] = point[i];
    }
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_control(i * 2, lever.v[i] >> 4);
    }
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, impulse[i] >> 3);
    }
    xport_gte_execute(0x178000C);
    object->vel.x += t.x;
    object->vel.y += t.y;
    object->vel.z += t.z;
    for (i = 0; i < 3; ++i)
    {
        mac = xport_gte_read_data(25 + i);
        result = (uint32)object->angular_vel.v[i] + (sint32)(mac * object->inverse_inertia.v[i]) / 64;
        object->angular_vel.v[i] = result;
    }
    return result;
}

static COLLISION_CONTACT *col_find_child_contact(OBJECT *object0, OBJECT *object1, const MATRIX *matrix)
{
    OBJECT *child = object1->child;
    COLLISION_CONTACT *result;
    MATRIX child_matrix;
    MATRIX composed;
    FUNCTION_MARKER(0x8001ECC4, "SLUS_005.10");
    while (child != 0)
    {
        if (child->shape.recs != NULL && (child->flags & 0x20) == 0)
        {
            MATRIX matrix0;
            memcpy(&child_matrix, &child->matrix, sizeof(child_matrix));
            CompMatrixLV((MATRIX *)matrix, &child_matrix, &composed);
            memcpy(&matrix0, &object0->matrix, sizeof(matrix0));
            result = col_find_object_contact(object0, child, &matrix0, &composed);
            if (result != 0)
                return result;
            if ((child->flags & 0x800) != 0)
            {
                result = col_find_child_contact(object0, child, &composed);
                if (result != 0)
                    return result;
            }
        }
        else if ((child->flags & 0x800) != 0)
        {
            memcpy(&child_matrix, &child->matrix, sizeof(child_matrix));
            CompMatrixLV((MATRIX *)matrix, &child_matrix, &composed);
            result = col_find_child_contact(object0, child, &composed);
            if (result != 0)
                return result;
        }
        child = child->next;
    }
    return NULL;
}

#if USE_NET
static sint32 col_query_node(OBJECT_NODE *node, void *context)
{
    OBJECT *object = context, *other = node->object;
    uint32 axis;
    sint64 radius = (sint64)object->extent + other->extent;
    if (object == other || (other->flags & 0x20))
        return 0;
    for (axis = 0; axis < 3; ++axis)
    {
        sint64 delta = (sint64)object->matrix.t[axis] - other->matrix.t[axis];
        if (delta <= -radius || delta >= radius)
            return 0;
    }
    if ((other->flags & 0x800) && col_find_child_contact(object, other, &other->matrix) != NULL)
        return 1;
    return col_find_object_contact(object, other, &object->matrix, &other->matrix) != NULL;
}

sint32 object_intersects_world(OBJECT *object)
{
    COLLISION_CONTACT saved = col_contact;
    sint32 result = object_list_visit(&object_active, col_query_node, object, 0);
    if (!result && object_tree != NULL)
        result = object_tree_visit(object_tree, col_query_node, object);
    col_contact = saved;
    return result;
}
#endif

static uint32 col_process_pair(OBJECT *object0, OBJECT *object1)
{
    sint32 radius, distance;
    uint32 i, result;
    sint32 status;
    COLLISION_CONTACT *contact = NULL;
    const COLLISION_SHAPE *shape0, *shape1;
    OBJECT *hit_object0;
    const MATRIX *matrix0, *matrix1;
    FUNCTION_MARKER(0x8001EDB4, "SLUS_005.10");
    if (object0->id == object1->id)
        return 0;
    radius = object0->extent + object1->extent;
    for (i = 0; i < 3; ++i)
    {
        distance = object0->matrix.t[i] - object1->matrix.t[i];
        if (distance < 0)
            distance = -distance;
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
        matrix1 = &object1->matrix;
        contact = col_find_child_contact(object0, object1, matrix1);
    }
    if (contact == 0)
    {
        matrix0 = &object0->matrix;
        matrix1 = &object1->matrix;
        contact = col_find_object_contact(object0, object1, matrix0, matrix1);
    }
    if (contact == 0)
        return 0;
    object_borrow_begin();
    contact->object = object1;
    status = object_dispatch_col(object0, 3, contact);
    if (status != 0 && status != -1)
    {
        result = status < 0;
        goto pair_complete;
    }
    shape0 = contact->shape0;
    shape1 = contact->shape1;
    hit_object0 = contact->object0;
    contact->object = object0;
    contact->shape0 = shape1;
    contact->shape1 = shape0;
    contact->object0 = contact->object1;
    contact->object1 = hit_object0;
    result = status < 0;
    if (object_dispatch_col(object1, 3, contact) < 0)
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
    sint32 pos;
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
    pos = object->matrix.t[coord];
    radius = object->extent;
    plane = tree->branch.split;
    if ((sint32)(pos - radius) < plane && col_process_tree(tree->branch.child[0], object) == 0)
        return 0;
    pos = object->matrix.t[coord];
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
                col_process_tree(object_tree, object);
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

void col_rotate_height_vector(const MATRIX *matrix, sint32 *vector, uint32 transpose)
{
    uint32 words[5], i;
    for (i = 0; i < 5; ++i)
    {
        memcpy(&words[i], (const uint8 *)matrix + 4 * i, sizeof(words[i]));
    }
    if (transpose != 0)
    {
        xport_gte_write_control(0, words[0] & 0xFFFF | words[1] & 0xFFFF0000);
        xport_gte_write_control(3, words[1] & 0xFFFF | words[2] & 0xFFFF0000);
        xport_gte_write_control(1, words[0] & 0xFFFF0000 | words[3] & 0xFFFF);
        xport_gte_write_control(2, words[3] & 0xFFFF0000 | words[2] & 0xFFFF);
        xport_gte_write_control(4, words[4]);
    }
    else
    {
        for (i = 0; i < 5; ++i)
        {
            xport_gte_write_control(i, words[i]);
        }
    }
    col_transform_long(vector);
}

uint32 vehicle_handle_col(VEHICLE *object, COLLISION_CONTACT *contact)
{
    OBJECT *other;
    OBJECT *base = &object->rigid.object;
    VEHICLE *owner, *other_vehicle;
    const OBJECT_HANDLER *callback;
    uint32 flags;
    uint32 count;
    uint32 product;
    uint32 voice;
    uint32 sample;
    sint32 mass;
    VECTOR3 vel;
    VECTOR3 impulse;
    sint32 impact;
    sint32 transfer;
    sint32 damage;
    sint32 scale;
    sint32 player_kind;
    char message[64];
    COLLISION_RESULT *resolved;
    FUNCTION_MARKER(0x8002D82C, "SLUS_005.10");
    other = contact->object;
    if (contact->object1->kind == 3)
        return 0;
    col_resolve_contact(&object->rigid.object, contact);
    resolved = &contact->result;
    if ((uint32)other->kind == 7)
    {
        if (object->timer[VEHICLE_TIMER_VULNERABILITY] != 0)
        {
            vehicle_show_shield(object);
            return 0;
        }
        if ((other->flags & 0x800000) != 0)
        {
            owner = (VEHICLE *)((OWNED_PROJECTILE *)other)->owner.object;
            if (owner != NULL)
            {
                if (owner->controls.combo_timer != 0 && base->id == owner->controls.combo_target_id && other->tpl != owner->controls.combo_weapon_template)
                {
                    count = owner->controls.combo_count + 1 & 0xFF;
                    owner->controls.combo_count = count;
                    owner->controls.combo_timer = 30;
                    product = other->counter * (count + 1);
                    other->counter = product < 0xFFFF ? product : 0xFFFF;
                }
                else
                {
                    owner->controls.combo_timer = owner->controls.combo_count != 0 ? 1 : 30;
                    owner->controls.combo_target_id = (uint8)base->id;
                }
                owner->controls.combo_weapon_template = ((uint8)other->tpl);
            }
            flags = other->flags & 0xFF7FFFFF;
            other->flags = flags;
            if (base->counter == 0 && (flags & 0x1000000) != 0)
            {
                if (owner != NULL && owner->rigid.object.id < 0)
                {
                    const uint8 *name = object_disp_name(object);
                    game_format_string((uint8 *)message, sizeof(message), RESULT_TEXT_TOTALED, name);
                    hud_message_player(owner->rigid.object.id, message);
                }
                vehicle_destroy(object);
                effect_flash_at(base->matrix.t, 0x080000FF);
                object->rigid.angular_vel.y = 50000;
                object->rigid.vel.y -= 976512;
                if (owner != NULL)
                {
                    vehicle_play_voice(owner);
                    owner->controls.totaled_count += 1;
                }
            }
        }
        vehicle_damage_from(object, -other->counter, resolved->point.v, 1, other);
        return 0;
    }
    if ((uint32)other->kind == 1)
    {
        if ((other->flags & 0x10000) != 0)
        {
            if (other->type == &effect_tumble_type)
            {
                other->flags |= 0x20;
                return 0;
            }
            product = ((uint16)other->debris.spin.z) | (uint32)other->debris.active << 16 | (uint32)other->debris.bounces << 24;
        }
        else
        {
            product = vector_len(&other->debris.vel);
        }
        damage = (sint32)(product * ((sint32)other->extent / 256)) / 4096;
        mass = base->counter >> 2;
        if (damage >= mass)
            damage = mass;
        other->flags |= 0x20;
        vehicle_apply_damage_if_vulnerable(object, 0u - damage, resolved->point.v, 0);
        return 0;
    }
    if ((uint32)other->kind == 2)
    {
        other_vehicle = (VEHICLE *)other;
        vel.x = object->rigid.vel.x * (object->rigid.mass >> 6) - other_vehicle->rigid.vel.x * (other_vehicle->rigid.mass >> 6);
        vel.y = object->rigid.vel.y * (object->rigid.mass >> 6) - other_vehicle->rigid.vel.y * (other_vehicle->rigid.mass >> 6);
        vel.z = object->rigid.vel.z * (object->rigid.mass >> 6) - other_vehicle->rigid.vel.z * (other_vehicle->rigid.mass >> 6);
        impact = (sint32)(vector_dot_n(&vel, &resolved->world_n) >> 13);
        if (impact < 0)
        {
            transfer = impact / (object->rigid.mass >> 6);
            matrix_inverse_rotate_n(&base->matrix, &resolved->world_n, impulse.v);
            scale = 0 - (resolved->depth * 2u + transfer);
            impulse.x = (sint32)(((sint64)impulse.x * scale) >> 12);
            impulse.y = (sint32)(((sint64)impulse.y * scale) >> 12);
            impulse.z = (sint32)(((sint64)impulse.z * scale) >> 12);
            col_apply_impulse(&object->rigid, impulse.v, resolved->point.v);
            damage = transfer / 8192;
            if (damage < -8)
            {
                vehicle_hit_from(object, damage, resolved->point.v, 1, other);
                player_kind = base->id;
                if (player_kind < 0)
                    input_rumble_start(~player_kind, 10, 192, 0, 64);
            }
            matrix_transform_long(&base->matrix, resolved->point.v, resolved->point.v);
            matrix_inverse_transform_long(&other->matrix, resolved->point.v, resolved->point.v);
            transfer = impact / (other_vehicle->rigid.mass >> 6);
            matrix_inverse_rotate_n(&other->matrix, &resolved->world_n, impulse.v);
            scale = resolved->depth * 2u + transfer;
            impulse.x = (sint32)(((sint64)impulse.x * scale) >> 12);
            impulse.y = (sint32)(((sint64)impulse.y * scale) >> 12);
            impulse.z = (sint32)(((sint64)impulse.z * scale) >> 12);
            col_apply_impulse(&other_vehicle->rigid, impulse.v, resolved->point.v);
            damage = transfer / 8192;
            if (damage < -8)
            {
                vehicle_hit_from(other_vehicle, damage, resolved->point.v, 1, base);
                player_kind = other->id;
                if (player_kind < 0)
                    input_rumble_start(~player_kind, 10, 192, 0, 64);
            }
            if ((base->flags & 0x8000) == 0 && object->speed >= 458)
            {
                voice = audio_find_voice();
                audio_play_at_point(voice, audio_playback.main_bank, 30, other->pos.v);
            }
        }
        base->flags |= 0x18000;
        return 1;
    }
    if ((base->support.object == other || base->target.link.object == other) && resolved->world_n.vy < -2048)
        return 0;
    impact = (sint32)(vector_dot_n(&object->rigid.vel, &resolved->world_n) >> 13);
    if (impact >= 0)
        return 0;
    transfer = (sint32)(0u - impact) / 16384;
    transfer = (sint32)((uint32)transfer * object->rigid.mass) / 4096;
    callback = other->handler;
    {
        OBJECT_EVENT damage = {0};
        damage.val.scalar = transfer;
        damage.contact = contact;
        if (callback != NULL && object_event(callback, other, 8, &damage) != 0)
            return 0;
    }
    matrix_inverse_rotate_n(&base->matrix, &resolved->world_n, impulse.v);
    scale = 0 - (resolved->depth + (uint32)impact);
    impulse.x = (sint32)(((sint64)impulse.x * scale) >> 12);
    impulse.y = (sint32)(((sint64)impulse.y * scale) >> 12);
    impulse.z = (sint32)(((sint64)impulse.z * scale) >> 12);
    col_apply_impulse(&object->rigid, impulse.v, resolved->point.v);
    if ((base->flags & 0x8000) == 0)
    {
        damage = -other->counter;
        if (damage < impact / 16384)
            damage = impact / 16384;
        vehicle_apply_damage_if_vulnerable(object, damage, resolved->point.v, 0);
        player_kind = base->id;
        if (player_kind < 0)
            input_rumble_set_decay(~player_kind, 255, 0, 64);
        if (object->speed >= 458)
        {
            sample = (uint16)other->id >> 4;
            if (sample >= 11)
                sample = 11;
            sample = vehicle_col_sound[sample];
            if (sample != 255)
            {
                voice = audio_find_voice();
                audio_play_at_point(voice, audio_playback.main_bank, sample, other->matrix.t);
            }
        }
    }
    base->flags |= 0x18000;
    return 0;
}

uint32 col_apply_contact_impulse(RIGID_OBJECT *object, const COLLISION_RESULT *contact)
{
    uint32 impact;
    SVECTOR3 n;
    VECTOR3 impulse;
    sint64 scale;
    FUNCTION_MARKER(0x80017BA8, "SLUS_005.10");
    impact = vector_dot_n(&object->vel, &contact->world_n) >> 15;
    if ((sint32)impact >= 0)
        return impact;
    n.x = contact->world_n.vx;
    n.y = contact->world_n.vy;
    n.z = contact->world_n.vz;
    matrix_inverse_rotate_short(&object->object.matrix, n.v);
    scale = (sint64)(sint32)(0 - ((uint32)contact->depth)) - (sint32)(impact << 1);
    impulse.x = (n.x * scale) >> 12;
    impulse.y = (n.y * scale) >> 12;
    impulse.z = (n.z * scale) >> 12;
    return col_apply_impulse(object, impulse.v, contact->point.v);
}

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
        {
            vector.v[i] = src[i];
        }
        col_rotate_height_vector(matrix, vector.v, transpose);
        for (i = 0; i < 3; ++i)
        {
            dst[i] = vector.v[i];
        }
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
    sint32 world;
    sint32 candidate;
    uint64 numerator;
    const COLLISION_BOUNDS *box;
    const COLLISION_PLANE *planes, *plane;
    uint32 i;
    uint32 val;
    sint32 translation;
    uint32 idx;
    uint32 rejected;
    uint32 x;
    uint32 z;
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
        if ((uint32)shape->kind == 1)
        {
            box = &((const COLLISION_BOX *)shape)->bounds;
            height_rotate(matrix, src_kind, delta.v, local.v, 1);
            if (local.x >= box->upper.x || box->lower.x >= local.x || local.z >= box->upper.z || box->lower.z >= local.z || local.y >= box->upper.y)
            {
                shape = (const COLLISION_SHAPE *)((const COLLISION_BOX *)shape + 1);
                continue;
            }
            if (local.y >= box->lower.y + 10240 || box->lower.y - 10240 >= local.y)
            {
                shape = (const COLLISION_SHAPE *)((const COLLISION_BOX *)shape + 1);
                continue;
            }
            if (matrix->t[1] + box->lower.y >= height_signed)
            {
                if ((sint32)(height + 65536) >= (sint32)(uint32)point[1])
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
                    val = 0 - val;
                    n[i] = (sint16)val;
                }
            }
            local.y = box->lower.y;
            height_rotate(matrix, src_kind, local.v, local.v, 0);
            return (uint32)matrix->t[1] + local.y;
        }
        if ((uint32)shape->kind != 2)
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
                numerator = (sint64)plane->distance * 4096;
                val = xport_gte_read_data(9);
                numerator -= (sint64)(sint32)val * delta.x;
                val = xport_gte_read_data(11);
                numerator -= (sint64)(sint32)val * delta.z;
                if ((sint32)xport_gte_read_data(10) < 0)
                {
                    candidate = (uint32)(uint64)((sint64)numerator / (sint64)(sint32)xport_gte_read_data(10));
                    if (lower < candidate)
                    {
                        lower = candidate;
                        best_n.x = (sint16)xport_gte_read_data(9);
                        best_n.y = (sint16)xport_gte_read_data(10);
                        best_n.z = (sint16)xport_gte_read_data(11);
                    }
                }
                else
                {
                    if ((sint32)xport_gte_read_data(10) > 0)
                    {
                        candidate = (uint32)(uint64)((sint64)numerator / (sint64)(sint32)xport_gte_read_data(10));
                        if (candidate < delta.y)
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
            world = lower + matrix->t[1];
            if (world < height_signed)
            {
                if ((sint32)((uint32)point[1] - 10240) < world && best_n.y < -2048)
                {
                    if (n != NULL)
                    {
                        n[0] = (sint16)best_n.x;
                        n[1] = (sint16)best_n.y;
                        n[2] = (sint16)best_n.z;
                    }
                    return (uint32)matrix->t[1] + lower;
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
                CompMatrixLV(&input, &child->matrix, &composed);
            }
            else
            {
                CompMatrixLV((MATRIX *)matrix, &child->matrix, &composed);
            }
            middle = composed.m[1][1];
            if (middle > 0)
                dot = 2049;
            else
            {
                dot = composed.m[0][1] * object->matrix.m[0][1];
                dot += middle * object->matrix.m[1][1];
                dot += composed.m[2][1] * object->matrix.m[2][1];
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
                CompMatrixLV(&input, &child->matrix, &composed);
            }
            else
            {
                CompMatrixLV((MATRIX *)matrix, &child->matrix, &composed);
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
    const MATRIX *matrix = &object->matrix;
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
    FUNCTION_MARKER(0x8001D748, "SLUS_005.10");
    height = terrain_height_at(point[0], point[2]);
    candidate = object->support.object;
    if (candidate != 0)
    {
        result = object_col_height(candidate, height, point, n);
        if (result == 0)
        {
            candidate = object->target.link.object;
            if (candidate != 0)
                result = object_col_height(candidate, height, point, n);
        }
        if (result != 0)
        {
            if (surface_out != NULL)
                *surface_out = NULL;
            return result;
        }
    }
    if (n != NULL)
    {
        terrain_triangle_n(point[0], point[2], n);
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
