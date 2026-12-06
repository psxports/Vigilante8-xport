#include <string.h>

#include "camera_view.h"
#include "game.h"
#include "xport_trace.h"

CAMERA_VIEW camera_view;

void camera_set_viewport(uint32 width, uint32 height, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x8001D994u, "SLUS_005.10");
    camera_view.width = width;
    camera_view.height = height;
    geometry_set_offset(x, y);
}

static void camera_update_clip_planes(const MATRIX *matrix)
{
    MATRIX plane_basis;
    SVECTOR planes[3];
    uint32 proj, width, height, i;
    FUNCTION_MARKER(0x8001D898u, "SLUS_005.10");
    memset(&plane_basis, 0, sizeof(plane_basis));
    memset(planes, 0, sizeof(planes));
    proj = (uint16)camera_view.proj;
    width = -camera_view.width;
    width += width >> 31;
    width = ((sint32)width >> 1);
    height = -camera_view.height;
    height += height >> 31;
    height = ((sint32)height >> 1);
    planes[0].vx = (sint16)proj;
    planes[0].vz = (sint16)width;
    planes[1].vx = (sint16)-proj;
    planes[1].vz = (sint16)width;
    planes[2].vy = (sint16)-proj;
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
    FUNCTION_MARKER(0x8001D9C0u, "SLUS_005.10");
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
    FUNCTION_MARKER(0x8001DB24u, "SLUS_005.10");
    matrix = object_world_matrix(object);
    camera_set(matrix, height);
}
