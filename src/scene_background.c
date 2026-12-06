#include <string.h>

#include "game.h"
#include "scene_background.h"
#include "psx_gpu.h"

BACKGROUND_PACKETS background_packets;
TEXTURE background_tex;
uint32 scene_flash_color;

SVECTOR background_vertices[2][3] = {{{-2048, -1472, 0, 0}, {2048, -1472, 0, 0}, {6144, -1472, 0, 0}}, {{-2048, 0, 0, 0}, {2048, 0, 0, 0}, {6144, 0, 0, 0}}};

static sint32 scene_divide_product(uint32 left, uint32 right, sint32 divisor)
{
    sint32 product = (left * right);
    if (divisor == 0)
        return product < 0 ? 1 : -1;
    return (sint32)((sint64)product / divisor);
}

static void scene_background_link(uint32 *tag)
{
    uint32 *ordering = video_state.ordering + 4095u;
    uint32 head = *ordering;
    *ordering = gpu_packet_link((uintptr)tag);
    *tag = (*tag & 0xFF000000u) | head;
}

void scene_draw_background(void)
{
    MATRIX matrix, inverse = {0};
    POLY_F4 *horizon;
    POLY_FT4 *backdrop;
    uint32 idx, i, vertex_word;
    uint32 yaw_word, pitch_word, width, height;
    sint32 yaw, pitch, angle, x0, x1, y0, y1;
    uint32 center_x;
    uint32 center_y;
    sint32 dir_x;
    sint32 dir_z;
    uint32 edge_offset0;
    uint32 edge_offset1;
    FUNCTION_MARKER(0x80029750, "SLUS_005.10");
    idx = video_state.ot_buffer_idx;
    memcpy(&matrix, &camera_view.background_pose, sizeof(matrix));
    horizon = background_packets.horizon[idx];
    backdrop = background_packets.backdrop[idx];
    yaw = matrix_get_yaw(&matrix);
    (void)RotMatrixY(-yaw, &matrix);
    angle = matrix_get_pitch(&matrix);
    pitch_word = angle;
    if ((angle < 0 ? -angle : angle) > 1024)
        pitch_word = 2048 - pitch_word;
    pitch = -((sint16)pitch_word);
    (void)RotMatrixX(pitch, &matrix);
    yaw_word = (yaw & 0xFFF) * 5;
    matrix.t[0] = yaw_word & 0xFFF;
    matrix.t[1] = pitch * 5;
    matrix.t[2] = -3328;
    (void)matrix_inverse(&matrix, &inverse);
    matrix_load(&inverse);
    for (i = 0; i < 6; ++i)
    {
        memcpy(&vertex_word, (const uint8 *)background_vertices[0] + i * 4, sizeof(vertex_word));
        xport_gte_write_data(i, vertex_word);
    }
    xport_gte_execute(0x280030);
    scene_background_link(&backdrop[0].tag);
    backdrop[0].p[0].xy.xy = xport_gte_read_data(12);
    backdrop[0].p[1].xy.xy = xport_gte_read_data(13);
    backdrop[1].p[1].xy.xy = xport_gte_read_data(14);
    backdrop[1].p[0].xy.xy = xport_gte_read_data(13);
    for (i = 0; i < 6; ++i)
    {
        memcpy(&vertex_word, (const uint8 *)background_vertices[1] + i * 4, sizeof(vertex_word));
        xport_gte_write_data(i, vertex_word);
    }
    xport_gte_execute(0x280030);
    scene_background_link(&backdrop[1].tag);
    backdrop[0].p[2].xy.xy = xport_gte_read_data(12);
    backdrop[0].p[3].xy.xy = xport_gte_read_data(13);
    backdrop[1].p[3].xy.xy = xport_gte_read_data(14);
    backdrop[1].p[2].xy.xy = xport_gte_read_data(13);
    x0 = backdrop[0].p[1].xy.x;
    x1 = backdrop[0].p[3].xy.x;
    y0 = backdrop[0].p[1].xy.y;
    y1 = backdrop[0].p[3].xy.y;
    dir_x = inverse.m[0][0];
    center_x = (x0 + x1) / 2;
    center_y = (y0 + y1) / 2;
    dir_z = inverse.m[1][0];
    if (dir_x >= 2897 || dir_x < -2896)
    {
        edge_offset0 = scene_divide_product(-center_x, dir_z, dir_x);
        edge_offset1 = scene_divide_product(camera_view.width - center_x, dir_z, dir_x);
        height = (uint16)camera_view.height;
        width = (uint16)camera_view.width;
        horizon[0].p[3].y = (sint16)(dir_x >= 2897 ? 0 : height);
        horizon[0].p[2].y = (sint16)(dir_x >= 2897 ? 0 : height);
        horizon[1].p[3].y = (sint16)(dir_x >= 2897 ? height : 0);
        horizon[1].p[2].y = (sint16)(dir_x >= 2897 ? height : 0);
        horizon[0].p[2].x = (sint16)(0);
        horizon[0].p[0].x = (sint16)(0);
        horizon[1].p[2].x = (sint16)(0);
        horizon[1].p[0].x = (sint16)(0);
        horizon[0].p[3].x = (sint16)(width);
        horizon[0].p[1].x = (sint16)(width);
        horizon[1].p[3].x = (sint16)(width);
        horizon[1].p[1].x = (sint16)(width);
        horizon[1].p[0].y = (sint16)(center_y + edge_offset0);
        horizon[0].p[0].y = (sint16)(center_y + edge_offset0);
        horizon[1].p[1].y = (sint16)(center_y + edge_offset1);
        horizon[0].p[1].y = (sint16)(center_y + edge_offset1);
    }
    else
    {
        edge_offset0 = scene_divide_product(-center_y, dir_x, dir_z);
        edge_offset1 = scene_divide_product(camera_view.height - center_y, dir_x, dir_z);
        width = (uint16)camera_view.width;
        height = (uint16)camera_view.height;
        horizon[0].p[3].x = (sint16)(dir_z > 0 ? width : 0);
        horizon[0].p[2].x = (sint16)(dir_z > 0 ? width : 0);
        horizon[1].p[3].x = (sint16)(dir_z > 0 ? 0 : width);
        horizon[1].p[2].x = (sint16)(dir_z > 0 ? 0 : width);
        horizon[0].p[2].y = (sint16)(0);
        horizon[0].p[0].y = (sint16)(0);
        horizon[1].p[2].y = (sint16)(0);
        horizon[1].p[0].y = (sint16)(0);
        horizon[0].p[3].y = (sint16)(height);
        horizon[0].p[1].y = (sint16)(height);
        horizon[1].p[3].y = (sint16)(height);
        horizon[1].p[1].y = (sint16)(height);
        horizon[1].p[0].x = (sint16)(center_x + edge_offset0);
        horizon[0].p[0].x = (sint16)(center_x + edge_offset0);
        horizon[1].p[1].x = (sint16)(center_x + edge_offset1);
        horizon[0].p[1].x = (sint16)(center_x + edge_offset1);
    }
    scene_background_link(&horizon[0].tag);
}

void scene_initialize_flash(void)
{
    uint32 *packet = background_packets.flash;
    DR_MODE *mode = (DR_MODE *)packet;
    TILE *tile = (TILE *)(packet + 2);
    setlen(mode, 1);
    mode->code[0] = 0xE1000220u;
    setlen(tile, 3);
    tile->rgbc.code = 0x62u;
    tile->p[0].x = 0;
    tile->w = 320;
    tile->h = 240;
    (void)MargePrimNative(packet, (uint32 *)tile);
}

void scene_link_flash(uint32 *ordering)
{
    TILE *tile = (TILE *)(background_packets.flash + 2);
    uint32 color = scene_flash_color;
    if (color != 0u)
    {
        tile->rgbc.rgbc = (tile->rgbc.rgbc & 0xFF000000u) | color;
        AddPrim(ordering, background_packets.flash);
    }
    scene_flash_color = 0u;
}
