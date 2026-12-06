#include "game.h"
#include "follow_camera.h"

static uint32 follow_camera_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);

static void follow_camera_release_payload(OBJECT *object)
{
    FOLLOW_CAMERA *camera = (FOLLOW_CAMERA *)object;
    timed_path_release(&camera->path);
}

static const OBJECT_TYPE follow_camera_type = {sizeof(FOLLOW_CAMERA), follow_camera_release_payload};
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
    OBJECT *object;
    uint32 size;
    FUNCTION_MARKER(0x8003D8C4, "SLUS_005.10");
    follow_camera_set_viewport(camera);
    object = camera->owner;
    camera->yaw = 0;
    size = object->extent;
    camera->max_step = 11444;
    camera->prev_range = 204800;
    camera->range = size + 122880;
    return 11444;
}

FOLLOW_CAMERA *follow_camera_create(OBJECT *owner, uint32 mode)
{
    FOLLOW_CAMERA *camera;
    uint32 flags;
    FUNCTION_MARKER(0x8003D918u, "SLUS_005.10");
    camera = (FOLLOW_CAMERA *)object_allocate(&follow_camera_type);
    flags = camera->object.flags;
    camera->object.handler = &follow_camera_handler;
    camera->owner = owner;
    camera->mode = mode;
    camera->object.flags = flags | 0x10000u;
    follow_camera_reset(camera);
    return camera;
}

MATRIX *follow_camera_place(FOLLOW_CAMERA *camera)
{
    SVECTOR angles;
    MATRIX rotation;
    OBJECT *owner;
    sint32 val;
    uint32 x;
    uint32 z;
    sint32 desired;
    sint32 terrain;
    uint32 yaw_offset;
    uint32 heading;
    FUNCTION_MARKER(0x8003DA98u, "SLUS_005.10");
    angles.vx = ((uint16)camera->pitch);
    owner = camera->owner;
    yaw_offset = (uint16)camera->yaw;
    heading = (uint16)owner->rotation.y;
    angles.vz = 0;
    angles.vy = (sint16)(heading + yaw_offset);
    (void)RotMatrixYXZ(&angles, &rotation);
    val = (rotation.m[0][2]) * (uint32)camera->range;
    owner = camera->owner;
    x = owner->transform.t[0] - (uint32)(val / 4096);
    camera->object.pos.x = x;
    val = (rotation.m[2][2]) * (uint32)camera->range;
    owner = camera->owner;
    z = owner->transform.t[2] - (uint32)(val / 4096);
    camera->object.pos.z = z;
    val = (rotation.m[1][2]) * (uint32)camera->range;
    owner = camera->owner;
    desired = owner->transform.t[1] - (uint32)(val / 4096);
    terrain = terrain_height_at(camera->object.pos.x, z) - 0x8000u;
    if (desired < terrain)
        terrain = desired;
    camera->object.pos.y = terrain;
    return object_update_matrix(&camera->object);
}

static uint32 follow_camera_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FOLLOW_CAMERA *camera = (FOLLOW_CAMERA *)object;
    OBJECT *owner;
    uint32 ticks = event != NULL ? event->val.scalar : 0;
    uint32 flags;
    uint32 i;
    sint32 range_word;
    sint32 old_range;
    uint32 heading;
    uint32 pos;
    uint32 coord;
    uint32 angle;
    uint32 x, y, z;
    VECTOR3 offset;
    sint32 step, limit, range, half, height, prev_height, velocity;
    sint64 ratio = 0;
    SVECTOR dir;
    FUNCTION_MARKER(0x8003D214u, "SLUS_005.10");
    if (mode != 0u)
    {
        if (mode == 2u)
            object->flags = object->flags & 0xFFEBFFFFu;
        return 0u;
    }
    flags = object->flags;
    if ((flags & 0x100000u) != 0u)
    {
        if (timed_path_step(object->pos.v, &camera->path, ticks) == 0u)
        {
            (void)timed_path_release(&camera->path);
            object->flags = object->flags & ~0x100000u;
        }
        goto update_camera_orientation;
    }
    if ((flags & 0x40000u) != 0u)
    {
        for (i = 0u; i < 3u; ++i)
        {
            velocity = camera->velocity.v[i];
            pos = object->pos.v[i];
            object->pos.v[i] = pos + velocity;
        }
    }
    else
    {
        heading = (uint16)camera->yaw;
        old_range = camera->prev_range;
        dir.vx = ((uint16)rsin(heading & 4095u));
        dir.vy = (sint16)(0u - (uint16)rsin((uint16)camera->pitch & 4095u));
        dir.vz = ((uint16)rcos((uint16)camera->yaw & 4095u));
        dir.pad = 0;
        flags = object->flags;
        if ((flags & 0x20000u) != 0u)
        {
            range_word = camera->range + 2288u;
            if (range_word >= 1433600)
                range_word = 1433600u;
            heading = (uint16)camera->yaw;
            camera->range = range_word;
            camera->yaw = heading + 8u;
        }
        else
            ApplyMatrixSV(&camera->owner->transform.sdk, &dir, &dir);
        for (i = 0u; i < 3u; ++i)
        {
            sint32 component = i == 0u ? dir.vx : i == 1u ? dir.vy : dir.vz;
            uint32 displacement;
            range_word = camera->range;
            displacement = (uint32)(((sint64)component * range_word) >> 12);
            owner = camera->owner;
            coord = owner->transform.t[i];
            pos = object->pos.v[i];
            offset.v[i] = (coord - displacement - pos);
        }
        range = vector_len(&offset);
        half = old_range / 2;
        if (half < 0)
            half = -half;
        if (range > half)
            ratio = __divdi3PSX((uint64)(sint64)(range - half) << 12, ((sint64)range));
        if (ratio >= 257 && (object->flags & 0x80000u) == 0u)
        {
            for (i = 0u; i < 3u; ++i)
                object->pos.v[i] = object->pos.v[i] + (uint32)((offset.v[i] * ratio) >> 12);
        }
        else
        {
            if (ratio < 257)
            {
                flags = object->flags;
                if ((flags & 0x80000u) != 0u)
                    object->flags = flags & ~0x80000u;
            }
            for (i = 0u; i < 3u; ++i)
            {
                step = offset.v[i] / (i == 1u ? 16 : 8);
                limit = (sint16)(uint16)camera->max_step;
                if (step < -limit)
                    step = -limit;
                else if (step > limit)
                    step = limit;
                object->pos.v[i] = object->pos.v[i] + (uint32)step;
            }
        }
    }
update_camera_orientation:
    owner = camera->owner;
    x = owner->pos.x;
    z = owner->pos.z;
    height = terrain_height_at(x, z);
    prev_height = owner->pos.y;
    if (prev_height < height)
    {
        x = object->pos.x;
        z = object->pos.z;
        prev_height = object->pos.y;
        height = (terrain_height_at(x, z) - 0x8000u);
        if (prev_height < height)
            height = prev_height;
        object->pos.y = height;
    }
    owner = camera->owner;
    x = owner->transform.t[0];
    y = owner->transform.t[1];
    z = owner->transform.t[2];
    (void)object_look_at(object, x, y, z);
    angle = (uint16)object->rotation.x;
    heading = (uint16)camera->pitch_offset;
    object->rotation.x = angle + heading;
    (void)object_update_matrix(object);
    return 0u;
}

uint32 follow_camera_start_path(FOLLOW_CAMERA *camera, TIMED_PATH_POINT *points)
{
    uint32 flags;
    FUNCTION_MARKER(0x8003DBB0u, "SLUS_005.10");
    timed_path_set(&camera->path, points);
    flags = camera->object.flags | 0x180000u;
    camera->object.flags = flags;
    return flags;
}
