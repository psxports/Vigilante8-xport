#include <stdlib.h>

#include "game.h"
#include "ski_snow.h"
#include "game_diagnostics.h"

/* event7 of SKIRESRT 0x16c now belongs to the factory */
static uint32 ski_snow_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);

static OBJECT *ski_snow_create(RESOURCE *resource, uint32 idx)
{
    OBJECT *object = object_allocate(&object_base_type);
    object->resource = resource;
    object->template_idx = idx;
    return object;
}

const OBJECT_FACTORY ski_snow_factory = {&object_base_type, ski_snow_create};
const OBJECT_HANDLER ski_snow_handler = {ski_snow_callback};

static uint32 ski_snow_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *child;
    uint32 idx, random;
    uint32 x, y, z, old_x, old_y, old_z, dx, dy, dz;
    sint16 coefficient_x, coefficient_y, coefficient_z;
    FUNCTION_MARKER(0x0000016Cu, "SKIRESRT.DLL");
    if (mode == 1)
    {
        if ((sint8)match_state.mode >= 3)
        {
            object_dispose(object);
            return 0xFFFFFFFFu;
        }
        object->flags |= 0xA0u;
        for (idx = 0; idx < 64; ++idx)
        {
            child = object_create_hierarchy(object->resource, object->template_idx, &object_base_type, 0);
            XASSERT(child != NULL && child->model != NULL);
            if (child == NULL || child->model == NULL)
                game_fatal("Snow template requires a model");
            child->flags |= 0x410u;
            random = random_next() << 17;
            child->pos.x = (sint32)random >> 13;
            random = random_next() << 17;
            child->pos.y = (sint32)random >> 13;
            random = random_next() << 17;
            child->pos.z = (sint32)random >> 13;
            random = random_next();
            child->rotation.z = random;
            child->model->render_flags = 64;
            object_update_matrix(child);
            object_append_child(object, child);
        }
        return 0;
    }
    if (mode != 0 || event == NULL)
        return 0;
    XASSERT(event->val_kind == OBJECT_EVENT_SCALAR);
    if (event->val.scalar == 0)
        return 0;
    child = object->child;
    coefficient_x = camera_view.pose.m[0][2];
    x = camera_view.pose.t[0];
    coefficient_y = camera_view.pose.m[1][2];
    y = camera_view.pose.t[1];
    coefficient_z = camera_view.pose.m[2][2];
    z = camera_view.pose.t[2];
    old_x = object->transform.t[0];
    old_y = object->transform.t[1];
    old_z = object->transform.t[2];
    x += (uint32)coefficient_x << 6;
    y += (uint32)coefficient_y << 6;
    z += (uint32)coefficient_z << 6;
    object->transform.t[0] = x;
    dx = old_x - x;
    dy = old_y - y + event->val.scalar * 762u;
    dz = old_z - z;
    object->transform.t[1] = y;
    object->transform.t[2] = z;
    while (child != NULL)
    {
        x = child->transform.t[0];
        y = child->transform.t[1];
        z = child->transform.t[2];
        x = ((x + dx + 0x20000u) & 0x3FFFFu) - 0x20000u;
        y = ((y + dy + 0x20000u) & 0x3FFFFu) - 0x20000u;
        z = ((z + dz + 0x20000u) & 0x3FFFFu) - 0x20000u;
        child->transform.t[0] = x;
        child->transform.t[1] = y;
        child->transform.t[2] = z;
        child = child->next;
    }
    return 0;
}
