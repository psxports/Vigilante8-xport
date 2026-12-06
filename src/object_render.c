#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_text.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "psx_gpu.h"
#include "game.h"
#include "object_render.h"

static void object_update_ground_model(OBJECT *object);

void render_object(OBJECT *object)
{
    uint32 height_light;
    MATRIX composed, alternate_matrix = {0};
    MATRIX *sel;
    uint32 flags;
    uint32 result;
    sint32 camera_depth;
    uint32 x;
    uint32 z;
    sint32 brightness;
    uint32 limit;
    MODEL *model;
    OBJECT *child;
    TERRAIN_ZONE *page;
    FUNCTION_MARKER(0x8001DE08, "SLUS_005.10");
    result = object->flags & 2u;
    if (result != 0u)
        return;
    if (visibility_test(object->transform.t, object->extent) == 0)
        return;
    sel = &composed;
    (void)CompMatrixLV(&camera_view.view, &object->transform.sdk, &composed);
    camera_depth = composed.t[2];
    if (camera_depth > 0x3FFFFF)
        return;
    flags = object->flags;
    if ((flags & 0x10u) != 0u)
    {
        if ((flags & 0x400u) != 0u)
        {
            memcpy(alternate_matrix.m, object->transform.m, sizeof(alternate_matrix.m));
            memcpy(alternate_matrix.t, composed.t, sizeof(alternate_matrix.t));
            sel = &alternate_matrix;
        }
        else
        {
            if (object->transform.scale_hint != 0u)
                matrix_remove_yaw(&composed);
            else
                memcpy(composed.m, camera_view.flat_view.m, sizeof(composed.m));
        }
    }
    flags = object->flags;
    brightness = 64u;
    if ((flags & 0x2000u) != 0u)
    {
        x = object->pos.x;
        if ((sint32)x < 0)
            x += 0xFFFFu;
        z = object->pos.z;
        x = ((sint32)x >> 16);
        if ((sint32)z < 0)
            z += 0xFFFFu;
        z = ((sint32)z >> 16);
        page = terrain_zone_at(x, z);
        height_light = page->height_light[x & 63u][z & 63u];
        brightness = (height_light & 0xF800u) >> 8;
    }
    SetBackColor(brightness, brightness, brightness);
    limit = object->lod_distance;
    if (limit != 0u)
        camera_depth = composed.t[2];
    if (limit != 0u && (sint32)limit < camera_depth)
    {
        model = object->lod_model;
        if (model != NULL)
        {
            flags = object->flags;
            if ((flags & 0x1010u) == 0x1000u)
            {
                if ((flags & 0x400u) != 0u)
                    memcpy(composed.m, psx_identity_matrix.m, sizeof(composed.m));
                else if (object->transform.scale_hint != 0u)
                    matrix_remove_yaw(&composed);
                else
                    memcpy(composed.m, camera_view.flat_view.m, sizeof(composed.m));
            }
            model = object->lod_model;
            model_draw(model, sel, video_state.ordering);
        }
    }
    else
    {
        model = object->model;
        if (model != NULL)
            model_draw(model, sel, video_state.ordering);
        child = object->child;
        if (child != NULL)
            render_node_tree(child, &composed);
    }
    flags = object->flags;
    result = flags & 0x200u;
    if ((flags & 8u) != 0u)
    {
        if (result == 0u)
            object_update_ground_model(object);
        ground_model_draw(object->attachment.ground);
    }
}

void render_node_tree(OBJECT *object, const MATRIX *parent_matrix)
{
    MATRIX composed, alternate_matrix = {0};
    MATRIX *matrix = &composed;
    uint32 result, flags;
    OBJECT *child;
    MODEL *model;
    FUNCTION_MARKER(0x8001DCC8, "SLUS_005.10");
    do
    {
        (void)CompMatrixLV((MATRIX *)parent_matrix, &object->transform.sdk, &composed);
        flags = object->flags;
        result = flags & 0x400u;
        if ((flags & 16u) != 0u)
        {
            if (result != 0u)
            {
                memcpy(alternate_matrix.m, object->transform.m, sizeof(alternate_matrix.m));
                memcpy(alternate_matrix.t, composed.t, sizeof(alternate_matrix.t));
                matrix = &alternate_matrix;
            }
            else
            {
                if (object->transform.scale_hint != 0u)
                    matrix_remove_yaw(matrix);
                else
                    memcpy(composed.m, camera_view.flat_view.m, sizeof(composed.m));
            }
        }
        model = object->model;
        if (model != NULL)
            model_draw(model, matrix, video_state.ordering);
        child = object->child;
        if (child != NULL)
            render_node_tree(child, &composed);
        object = object->next;
        matrix = &composed;
    } while (object != NULL);
}

void object_list_draw(const OBJECT_LIST *list)
{
    OBJECT_NODE *node, *next;
    FUNCTION_MARKER(0x800206F0, "SLUS_005.10");
    node = list->head.next;
    next = node->next;
    while (next != NULL)
    {
        render_object(node->object);
        node = next;
        next = next->next;
    }
}

static void object_scale_ground_matrix(const MATRIX *matrix, const sint32 *scale, MATRIX *output)
{
    uint32 packed;
    uint32 next;
    sint32 low;
    sint32 high;
    uint32 i;
    static const uint8 columns[9] = {0u, 1u, 2u, 0u, 1u, 2u, 0u, 1u, 2u};
    memcpy(&packed, matrix, sizeof(packed));
    for (i = 0u; i < 4u; ++i)
    {
        memcpy(&next, (const uint8 *)matrix + 4u * (i + 1u), sizeof(next));
        low = (((sint16)packed)) * (uint32)scale[columns[2u * i]];
        high = ((sint32)packed >> 16) * (uint32)scale[columns[2u * i + 1u]];
        packed = ((low >> 12) & 0xFFFFu) | ((uint32)(high >> 12) << 16);
        memcpy((uint8 *)output + i * 4u, &packed, sizeof(packed));
        packed = next;
    }
    low = (((sint16)packed)) * (uint32)scale[2];
    packed = (low >> 12);
    memcpy((uint8 *)output + 16u, &packed, sizeof(packed));
}

static void object_update_ground_model(OBJECT *object)
{
    GROUND_MODEL *ground;
    MODEL *definition;
    uint32 x, z, height, result = 0;
    OBJECT *overlay;
    uint32 slope_x, slope_z, scale_x, scale_z;
    MATRIX scaled = {0};
    sint32 n_x;
    sint32 n_y;
    sint32 n_z;
    VECTOR3 scale;
    SVECTOR n;
    sint16 heading;
    MATRIX slope = {0};
    FUNCTION_MARKER(0x8003E2FC, "SLUS_005.10");
    x = object->transform.t[0];
    z = object->transform.t[2];
    ground = object->attachment.ground;
    height = terrain_height_at(x, z);
    x = object->transform.t[0];
    ground->transform.t[0] = x;
    z = object->transform.t[2];
    ground->transform.t[2] = z;
    overlay = object->support.object;
    if (overlay != 0)
    {
        result = object_col_height(overlay, height, object->transform.t, &n.vx);
        if (result == 0)
        {
            overlay = object->target.link.object;
            if (overlay != 0)
                result = object_col_height(overlay, height, object->transform.t, &n.vx);
        }
    }
    if (result != 0)
        ground->transform.t[1] = result;
    else
    {
        ground->transform.t[1] = height;
        x = object->transform.t[0];
        z = object->transform.t[2];
        terrain_smooth_n(x, z, &n.vx);
    }
    definition = ground->model;
    if ((definition->flags & 8) != 0)
    {
        scale.v[0] = ground->scale_x;
        scale.v[1] = 0;
        scale.v[2] = ground->scale_z;
        ground->transform.m[0][0] = 4096;
        ground->transform.m[2][2] = 4096;
        ground->transform.m[2][1] = 0;
        ground->transform.m[2][0] = 0;
        ground->transform.m[1][1] = 0;
        ground->transform.m[0][2] = 0;
        ground->transform.m[0][1] = 0;
        n_x = n.vx;
        n_y = n.vy;
        result = math_divide(((0u - n_x) << 12), n_y);
        ground->transform.m[1][0] = result;
        n_z = n.vz;
        n_y = n.vy;
        result = math_divide(((0u - n_z) << 12), n_y);
        ground->transform.m[1][2] = result;
        return;
    }
    n_x = n.vx;
    n_y = n.vy;
    slope.m[0][0] = 4096;
    slope.m[2][2] = 4096;
    slope_x = n_y != 0 ? math_divide(((0u - n_x) << 12), n_y) : (0u - n_x) << 4;
    n_z = n.vz;
    n_y = n.vy;
    slope.m[1][0] = (sint16)slope_x;
    slope_z = n_y != 0 ? math_divide(((0u - n_z) << 12), n_y) : (0u - n_z) << 4;
    slope.m[1][2] = (sint16)slope_z;
    heading = object->transform.m[1][1];
    scale_x = ground->scale_x;
    if (heading <= 0)
        scale_x = -scale_x;
    scale.v[0] = scale_x;
    scale.v[1] = 0;
    scale_z = ground->scale_z;
    scale.v[2] = scale_z;
    object_scale_ground_matrix(&object->transform.sdk, scale.v, &scaled);
    (void)MulMatrix0(&slope, &scaled, &ground->transform);
}

void scene_draw_directional_model(const OBJECT *object, const SVECTOR *light, uint32 *ordering)
{
    MATRIX sun_model_matrix;
    uint32 idx, word;
    FUNCTION_MARKER(0x80022CD0u, "SLUS_005.10");
    for (idx = 0u; idx < 5u; ++idx)
    {
        memcpy(&word, (const uint8 *)&camera_view.view + idx * 4u, sizeof(word));
        xport_gte_write_control(idx, word);
    }
    xport_gte_write_data(0u, (uint16)light->vx | ((uint32)(uint16)light->vy << 16u));
    xport_gte_write_data(1u, (uint16)light->vz | ((uint32)(uint16)light->pad << 16u));
    xport_gte_execute(0x00486012u);
    memcpy(&sun_model_matrix, &psx_identity_matrix, sizeof(sun_model_matrix));
    for (idx = 0u; idx < 3u; ++idx)
        sun_model_matrix.t[idx] = xport_gte_read_data(25u + idx) << 6u;
    (void)model_draw(object->model, &sun_model_matrix, ordering);
}

void scene_draw_point_model(ROAD_JUNCTION *object)
{
    MATRIX matrix;
    VECTOR3 point;
    MODEL *model;
    uint32 exponent, radius, bound;
    uint32 *ordering;
    FUNCTION_MARKER(0x80041C5C, "SLUS_005.10");
    model = object->model;
    exponent = model->scale;
    radius = model->radius;
    bound = radius << ((16 - exponent) & 31);
    if (visibility_test(object->pos.v, bound) == 0)
        return;
    matrix_transform_long(&camera_view.view, object->pos.v, point.v);
    if (point.v[2] > 0x1FFFFF)
        return;
    memcpy(&matrix, &camera_view.view, sizeof(matrix));
    matrix.t[0] = point.v[0];
    matrix.t[1] = point.v[1];
    matrix.t[2] = point.v[2];
    model = object->model;
    ordering = video_state.ordering;
    (void)model_draw(model, &matrix, ordering);
}
