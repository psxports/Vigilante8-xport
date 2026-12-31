#include <stdlib.h>
#include <string.h>

#include "camera.h"
#include "game.h"
#include "online_game.h"
#include "xport_trace.h"

CAMERA_VIEW camera_view;

void camera_set_viewport(uint32 width, uint32 height, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x8001D994, "SLUS_005.10");
    camera_view.width = width;
    camera_view.height = height;
    geometry_set_offset(x, y);
}

static void camera_update_clip_planes(const MATRIX *matrix)
{
    MATRIX plane_basis;
    SVECTOR planes[3];
    uint32 proj, width, height, i;
    FUNCTION_MARKER(0x8001D898, "SLUS_005.10");
    memset(&plane_basis, 0, sizeof(plane_basis));
    memset(planes, 0, sizeof(planes));
    proj = (uint16)camera_view.proj;
    width = 0 - camera_view.width;
    width += width >> 31;
    width = (sint32)width >> 1;
    height = 0 - camera_view.height;
    height += height >> 31;
    height = (sint32)height >> 1;
    planes[0].vx = (sint16)proj;
    planes[0].vz = (sint16)width;
    planes[1].vx = (sint16)(0 - proj);
    planes[1].vz = (sint16)width;
    planes[2].vy = (sint16)(0 - proj);
    planes[2].vz = (sint16)height;
    for (i = 0; i < 3; ++i)
    {
        VectorNormalSS(&planes[i], &planes[i]);
        plane_basis.m[i][0] = planes[i].vx;
        plane_basis.m[i][1] = planes[i].vy;
        plane_basis.m[i][2] = planes[i].vz;
    }
    MulMatrix0(&plane_basis, (MATRIX *)matrix, &camera_view.clip_planes);
}

void camera_set(const MATRIX *src, uint32 proj)
{
    FUNCTION_MARKER(0x8001D9C0, "SLUS_005.10");
    memcpy(&camera_view.pose, src, sizeof(camera_view.pose));
    memcpy(&camera_view.background_pose, &camera_view.pose, sizeof(camera_view.background_pose));
    matrix_inverse(src, &camera_view.view);
    camera_view.proj = proj;
    geometry_set_proj(proj);
    MulMatrix0(&lighting.world, (MATRIX *)src, &lighting.camera_product);
    camera_update_clip_planes(&camera_view.view);
    memcpy(&camera_view.flat_view, &camera_view.view, sizeof(camera_view.flat_view));
    matrix_remove_yaw(&camera_view.flat_view);
}

void camera_set_object(const OBJECT *object, sint32 height)
{
    const MATRIX *matrix;
    FUNCTION_MARKER(0x8001DB24, "SLUS_005.10");
    matrix = object_world_matrix(object);
    camera_set(matrix, height);
}

uint32 visibility_test(const sint32 *pos, uint32 bound)
{
    uint32 gte_word0;
    uint32 gte_word1;
    uint32 gte_word2;
    sint32 y;
    sint32 z;
    sint32 ty;
    sint32 tz;
    sint32 limit;
    FUNCTION_MARKER(0x8001DB54, "SLUS_005.10");
    memcpy(&gte_word0, ((const uint8 *)&camera_view.clip_planes), sizeof(gte_word0));
    memcpy(&gte_word1, (const uint8 *)&camera_view.clip_planes + 4, sizeof(gte_word1));
    xport_gte_write_control(0, gte_word0);
    xport_gte_write_control(1, gte_word1);
    memcpy(&gte_word0, (const uint8 *)&camera_view.clip_planes + 8, sizeof(gte_word0));
    memcpy(&gte_word1, (const uint8 *)&camera_view.clip_planes + 12, sizeof(gte_word1));
    memcpy(&gte_word2, (const uint8 *)&camera_view.clip_planes + 16, sizeof(gte_word2));
    xport_gte_write_control(2, gte_word0);
    xport_gte_write_control(3, gte_word1);
    xport_gte_write_control(4, gte_word2);
    y = pos[1];
    ty = camera_view.pose.t[1];
    z = pos[2];
    tz = camera_view.pose.t[2];
    xport_gte_write_data(9, (pos[0] - camera_view.pose.t[0]) >> 8);
    xport_gte_write_data(10, (y - ty) >> 8);
    xport_gte_write_data(11, (z - tz) >> 8);
    xport_gte_mvmva(0x49E012);
    limit = (sint32)bound >> 8;
    if ((sint32)xport_gte_read_data(9) >= limit || (sint32)xport_gte_read_data(10) >= limit)
        return 0;
    return (sint32)xport_gte_read_data(11) < limit;
}

static sint32 follow_camera_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);

static void follow_camera_release_payload(OBJECT *object)
{
    timed_path_release(&((FOLLOW_CAMERA *)object)->path);
}

const OBJECT_TYPE follow_camera_type = {sizeof(FOLLOW_CAMERA), follow_camera_release_payload};
const OBJECT_HANDLER follow_camera_handler = {follow_camera_callback};

uint32 follow_camera_set_viewport(FOLLOW_CAMERA *camera)
{
    uint32 mode;
    uint32 result;
    FUNCTION_MARKER(0x8003D898, "SLUS_005.10");
    mode = video_state.split_layout;
    camera->pitch = mode == 1 ? -160 : -256;
    result = mode == 1 ? 80 : 160;
    camera->pitch_offset = result;
    return result;
}

uint32 follow_camera_reset(FOLLOW_CAMERA *camera)
{
    FUNCTION_MARKER(0x8003D8C4, "SLUS_005.10");
#if USE_NET
    if (online_game_replaying())
        return 11444;
#endif
    if (camera->owner.object == NULL)
        return 11444;
    hd_transform_reset(&camera->object.hd_transform);
    hd_game_reset_camera(&camera->object);
    follow_camera_set_viewport(camera);
    camera->yaw = 0;
    camera->range = camera->owner.object->extent + 122880;
    camera->max_step = 11444;
    camera->prev_range = 204800;
    return 11444;
}

FOLLOW_CAMERA *follow_camera_create(OBJECT *owner, uint32 mode)
{
    FOLLOW_CAMERA *camera;
    FUNCTION_MARKER(0x8003D918, "SLUS_005.10");
    camera = (FOLLOW_CAMERA *)object_allocate(&follow_camera_type);
    camera->object.handler = &follow_camera_handler;
    object_ref_set(&camera->owner, &camera->object, owner);
    camera->mode = mode;
    camera->object.flags |= 0x10000;
    follow_camera_reset(camera);
    return camera;
}

MATRIX *follow_camera_place(FOLLOW_CAMERA *camera)
{
    SVECTOR angles;
    MATRIX rot;
    uint32 z;
    sint32 desired;
    sint32 terrain;
    uint32 heading;
    FUNCTION_MARKER(0x8003DA98, "SLUS_005.10");
#if USE_NET
    if (online_game_replaying())
        return &camera->object.matrix;
#endif
    if (camera->owner.object == NULL)
        return &camera->object.matrix;
    angles.vx = camera->pitch;
    heading = (uint16)camera->owner.object->rot.y;
    angles.vz = 0;
    angles.vy = (sint16)(heading + camera->yaw);
    RotMatrixYXZ(&angles, &rot);
    camera->object.pos.x = camera->owner.object->matrix.t[0] - (sint32)(rot.m[0][2] * (uint32)camera->range) / 4096;
    z = camera->owner.object->matrix.t[2] - (sint32)(rot.m[2][2] * (uint32)camera->range) / 4096;
    camera->object.pos.z = z;
    desired = camera->owner.object->matrix.t[1] - (sint32)(rot.m[1][2] * (uint32)camera->range) / 4096;
    terrain = terrain_height_at(camera->object.pos.x, z) - 0x8000;
    if (desired < terrain)
        terrain = desired;
    camera->object.pos.y = terrain;
    return object_update_matrix(&camera->object);
}

static sint32 follow_camera_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
#if USE_NET
    if (online_game_replaying())
        return 0;
#endif
    FOLLOW_CAMERA *camera = (FOLLOW_CAMERA *)object;
    OBJECT *owner;
    uint32 ticks = event != NULL ? event->val.scalar : 0;
    uint32 i;
    sint32 range_word;
    sint32 old_range;
    sint32 pos;
    sint32 coord;
    VECTOR3 offset;
    sint32 step, limit, range, half, height, prev_height;
    sint64 ratio = 0;
    SVECTOR dir;
    FUNCTION_MARKER(0x8003D214, "SLUS_005.10");
    if (mode != 0)
    {
        if (mode == 2)
            object->flags &= 0xFFEBFFFF;
        return 0;
    }
    if (camera->owner.object == NULL)
        return 0;
    if ((object->flags & 0x100000) != 0)
    {
        if (timed_path_step(&object->pos, &camera->path, ticks) == 0)
        {
            timed_path_release(&camera->path);
            object->flags &= ~0x100000;
        }
        goto update_camera_orientation;
    }
    if ((object->flags & 0x40000) != 0)
    {
        object->pos.x += camera->vel.x;
        object->pos.y += camera->vel.y;
        object->pos.z += camera->vel.z;
    }
    else
    {
        old_range = camera->prev_range;
        dir.vx = ((uint16)rsin(((uint16)camera->yaw) & 4095));
        dir.vy = (sint16)(0 - (uint16)rsin((uint16)camera->pitch & 4095));
        dir.vz = ((uint16)rcos((uint16)camera->yaw & 4095));
        dir.pad = 0;
        if ((object->flags & 0x20000) != 0)
        {
            range_word = camera->range + 2288u;
            if (range_word >= 1433600)
                range_word = 1433600;
            camera->range = range_word;
            camera->yaw += 8;
        }
        else
            ApplyMatrixSV(&camera->owner.object->matrix, &dir, &dir);
        for (i = 0; i < 3; ++i)
        {
            uint32 displacement;
            displacement = (uint32)(((sint64)(i == 0 ? dir.vx : i == 1 ? dir.vy : dir.vz) * camera->range) >> 12);
            coord = camera->owner.object->matrix.t[i];
            pos = object->pos.v[i];
            offset.v[i] = coord - displacement - pos;
        }
        range = vector_len(&offset);
        half = old_range / 2;
        if (half < 0)
            half = -half;
        if (range > half)
            ratio = (uint64)((sint64)((uint64)(sint64)(range - half) << 12) / (sint64)range);
        if (ratio >= 257 && (object->flags & 0x80000) == 0)
        {
            object->pos.x += (uint32)((offset.x * ratio) >> 12);
            object->pos.y += (uint32)((offset.y * ratio) >> 12);
            object->pos.z += (uint32)((offset.z * ratio) >> 12);
        }
        else
        {
            if (ratio < 257)
            {
                if ((object->flags & 0x80000) != 0)
                    object->flags &= ~0x80000;
            }
            for (i = 0; i < 3; ++i)
            {
                step = offset.v[i] / (i == 1 ? 16 : 8);
                limit = (sint16)(uint16)camera->max_step;
                if (step < -limit)
                    step = -limit;
                else if (step > limit)
                    step = limit;
                object->pos.v[i] += (uint32)step;
            }
        }
    }
update_camera_orientation:
    owner = camera->owner.object;
    height = terrain_height_at(owner->pos.x, owner->pos.z);
    prev_height = owner->pos.y;
    if (prev_height < height)
    {
        prev_height = object->pos.y;
        height = terrain_height_at(object->pos.x, object->pos.z) - 0x8000;
        if (prev_height < height)
            height = prev_height;
        object->pos.y = height;
    }
    owner = camera->owner.object;
    object_look_at(object, owner->matrix.t[0], owner->matrix.t[1], owner->matrix.t[2]);
    object->rot.x += camera->pitch_offset;
    object_update_matrix(object);
    return 0;
}

uint32 follow_camera_start_path(FOLLOW_CAMERA *camera, TIMED_PATH_POINT *points)
{
    uint32 flags;
    FUNCTION_MARKER(0x8003DBB0, "SLUS_005.10");
#if USE_NET
    if (online_game_replaying())
    {
        free(points);
        return camera->object.flags;
    }
#endif
    timed_path_set(&camera->path, points);
    flags = camera->object.flags | 0x180000;
    camera->object.flags = flags;
    return flags;
}
