#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "game_text.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "psx_gpu.h"
#include "psx_spu.h"
#include "xport.h"
#include "asset_stream.h"
#include "xport_trace.h"

static void scene_draw_static_objects(void);

static void scene_draw_objects(void)
{
    FUNCTION_MARKER(0x800215D0, "SLUS_005.10");
    object_list_draw(&object_active);
    scene_draw_static_objects();
}

static void scene_draw_static_objects(void)
{
    SVECTOR left, right;
    uint32 width = camera_view.width, distance = (uint16)camera_view.proj;
    sint32 minimum, maximum;
    uint32 base_x;
    uint32 base_z;
    sint32 min_x;
    sint32 max_x;
    sint32 min_z;
    sint32 max_z;
    OBJECT_TREE *root;
    FUNCTION_MARKER(0x80021460, "SLUS_005.10");
    left.vx = (sint16)((sint32)(-width) / 2);
    left.vy = 0;
    left.vz = (sint16)distance;
    right.vx = (sint16)((sint32)width / 2);
    right.vy = 0;
    right.vz = (sint16)distance;
    (void)VectorNormalSS(&left, &left);
    (void)VectorNormalSS(&right, &right);
    SetRotMatrix(&camera_view.pose);
    (void)matrix_rotate_short_dir(&left, &left);
    (void)matrix_rotate_short_dir(&right, &right);
    root = object_tree;
    base_x = camera_view.pose.t[0];
    minimum = left.vx < right.vx ? left.vx : right.vx;
    maximum = left.vx > right.vx ? left.vx : right.vx;
    min_x = base_x + ((uint32)(minimum < 0 ? minimum : 0) << 10);
    max_x = base_x + ((uint32)(maximum > 0 ? maximum : 0) << 10);
    base_z = camera_view.pose.t[2];
    minimum = left.vz < right.vz ? left.vz : right.vz;
    maximum = left.vz > right.vz ? left.vz : right.vz;
    min_z = base_z + ((uint32)(minimum < 0 ? minimum : 0) << 10);
    max_z = base_z + ((uint32)(maximum > 0 ? maximum : 0) << 10);
    object_tree_draw_bounds(root, min_x, max_x, min_z, max_z);
}

void scene_draw(void)
{
    OBJECT *object;
    const OBJECT_HANDLER *callback;
    FUNCTION_MARKER(0x80021600, "SLUS_005.10");
    terrain_draw();
    (void)model_draw_prepare();
    road_surface_draw();
    scene_draw_objects();
    scene_draw_background();
    object = level_objects.controller;
    callback = level_objects.handler;
    (void)object_event(callback, object, 16, NULL);
    object = level_objects.sun_lens_flare;
    if (object != 0)
        scene_draw_directional_model(object, &level_sun_dir, video_state.ordering + 1023u);
}

uint32 scene_init(uint32 mode)
{
    uint32 idx;
    FUNCTION_MARKER(0x800251FCu, "SLUS_005.10");
    terrain_mode = mode;
    background_tex.ready = 0u;
    terrain_initialize();
    for (idx = 0u; idx < 2u; ++idx)
    {
        POLY_F4 *poly = background_packets.horizon[idx];
        setPolyF4(&poly[0]);
        setPolyF4(&poly[1]);
        MargePrimNative(&poly[0].tag, &poly[1].tag);
    }
    return 0u;
}
