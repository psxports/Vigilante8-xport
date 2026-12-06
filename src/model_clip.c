#include <string.h>

#include "game.h"
#include "psx_gpu.h"
#include "game_error.h"

enum
{
    MODEL_CLIP_BUFFER_COUNT = 2,
    MODEL_CLIP_PACKET_WORD_COUNT = 4096
};

typedef struct MODEL_CLIP_PACKETS
{
    uint32 packets[MODEL_CLIP_BUFFER_COUNT][MODEL_CLIP_PACKET_WORD_COUNT];
    uint32 *cursor;
    uint32 *end;
    sint32 registered;
} MODEL_CLIP_PACKETS;

static MODEL_CLIP_PACKETS clip_packets;

static uint32 model_clip_add(uint32 left, uint32 right, uint32 instruction)
{
    uint32 result = left + right;
    if ((~(left ^ right) & (left ^ result) & 0x80000000) != 0)
        xport_mips_overflow_exception(instruction);
    return result;
}

static void model_clip_load_n(const SVECTOR *ns, uint32 count, uint32 offset, uint32 idx)
{
    const SVECTOR *n;
    uint32 word;
    XASSERT((offset & 7u) == 0u && offset / 8u < count);
    if ((offset & 7u) != 0u || offset / 8u >= count)
        game_fatal("Invalid clipped model normal");
    n = ns + offset / 8u;
    memcpy(&word, n, sizeof(word));
    xport_gte_write_data(idx * 2, word);
    memcpy(&word, (const uint8 *)n + 4u, sizeof(word));
    xport_gte_write_data(idx * 2 + 1, word);
}

uint32 model_clip_triangle(MODEL_CLIP_MODE mode, const MODEL *model, const MODEL_SOURCE_PRIM *prim, const uint8 *packet, uint32 color, uint32 n_offset, uint32 ordering_base, uint32 ordering_shift, uint32 *host_ordering)
{
    const SVECTOR *vertices = model->vertices, *ns = model->ns, *v;
    uint32 vertex_count = model->vertex_count, n_count = model->n_count;
    uint32 kind, lit = 0, bypass = 0, color_add = 0;
    uint32 geometry_offset0;
    uint32 geometry_offset1;
    uint32 geometry_offset2;
    uint32 packed;
    uint32 a;
    uint32 b;
    uint32 c;
    sint32 slot;
    uint32 budget;
    uint32 *native_work, *next, *native_slot;
    uintptr begin, end;
    sint32 winding = 1;
    RCPOLY_INPUT clip_input = {0};
    RCPOLY_VERTEX clip_vertex[3] = {0};
    RCPOLY_NODE clip_nodes[2] = {0};
    FUNCTION_MARKER(0x8001CDE0, "SLUS_005.10");
    switch (mode)
    {
        case MODEL_CLIP_F3_LIT:
            kind = 0;
            lit = 1;
            color_add = 0x8001CDF0;
            break;
        case MODEL_CLIP_F3:
            kind = 0;
            break;
        case MODEL_CLIP_F3_UNCULLED:
            kind = 0;
            bypass = 1;
            break;
        case MODEL_CLIP_G3_LIT:
            kind = 2;
            lit = 1;
            color_add = 0x8001CF24;
            break;
        case MODEL_CLIP_G3:
            kind = 2;
            break;
        case MODEL_CLIP_FT3_LIT:
            kind = 1;
            lit = 1;
            color_add = 0x8001D090;
            break;
        case MODEL_CLIP_FT3:
            kind = 1;
            break;
        case MODEL_CLIP_FT3_UNCULLED:
            kind = 1;
            bypass = 1;
            break;
        case MODEL_CLIP_GT3_LIT:
            kind = 3;
            lit = 1;
            color_add = 0x8001D1EC;
            break;
        case MODEL_CLIP_GT3:
            kind = 3;
            break;
        default:
            abort();
    }
    if (!bypass)
    {
        xport_gte_execute(0x1400006);
        winding = xport_gte_read_data(24);
    }
    if (lit)
        color = model_clip_add(color, 0x10000000, color_add);
    if (winding <= 0)
        return 0;
    if (lit)
    {
        xport_gte_write_data(6, color);
        if (kind & 2)
        {
            packed = ((const MODEL_SOURCE_MULTI_INDEX *)prim)->extra_idx[1] | ((uint32)((const MODEL_SOURCE_MULTI_INDEX *)prim)->extra_idx[2] << 16u);
            geometry_offset0 = n_offset;
            geometry_offset1 = packed & 0xFFFF;
            geometry_offset2 = packed >> 16;
            model_clip_load_n(ns, n_count, geometry_offset0, 0);
            model_clip_load_n(ns, n_count, geometry_offset1, 1);
            model_clip_load_n(ns, n_count, geometry_offset2, 2);
            xport_gte_execute(0x118043F);
        }
        else
        {
            geometry_offset0 = n_offset;
            model_clip_load_n(ns, n_count, geometry_offset0, 0);
            xport_gte_execute(0x108041B);
        }
    }
    else if (kind & 2)
    {
        xport_gte_write_data(20, kind == 2 ? ((const POLY_G3 *)packet)->p[0].rgbc.rgbc : ((const POLY_GT3 *)packet)->p[0].rgbc.rgbc);
        xport_gte_write_data(21, (kind == 2 ? ((const POLY_G3 *)packet)->p[1].rgbc.rgbc : ((const POLY_GT3 *)packet)->p[1].rgbc.rgbc));
        xport_gte_write_data(22, (kind == 2 ? ((const POLY_G3 *)packet)->p[2].rgbc.rgbc : ((const POLY_GT3 *)packet)->p[2].rgbc.rgbc));
    }
    else
        xport_gte_write_data(22, (kind == 0 ? ((const POLY_F3 *)packet)->rgbc.rgbc : ((const POLY_FT3 *)packet)->rgbc.rgbc));

    geometry_offset0 = prim->vertex[0];
    geometry_offset1 = prim->vertex[1];
    geometry_offset2 = prim->vertex[2];
    XASSERT(((geometry_offset0 | geometry_offset1 | geometry_offset2) & 7u) == 0u && geometry_offset0 / 8u < vertex_count && geometry_offset1 / 8u < vertex_count && geometry_offset2 / 8u < vertex_count);
    if (((geometry_offset0 | geometry_offset1 | geometry_offset2) & 7u) != 0u || geometry_offset0 / 8u >= vertex_count || geometry_offset1 / 8u >= vertex_count || geometry_offset2 / 8u >= vertex_count)
        game_fatal("Invalid clipped model vertex");
    v = vertices + geometry_offset0 / 8u;
    memcpy(&a, v, sizeof(a));
    memcpy(&b, (const uint8 *)v + 4u, sizeof(b));
    memcpy(&clip_vertex[0].position, &a, sizeof(a));
    memcpy((uint8 *)&clip_vertex[0].position + 4u, &b, sizeof(b));
    v = vertices + geometry_offset1 / 8u;
    memcpy(&a, v, sizeof(a));
    memcpy(&b, (const uint8 *)v + 4u, sizeof(b));
    memcpy(&clip_vertex[1].position, &a, sizeof(a));
    memcpy((uint8 *)&clip_vertex[1].position + 4u, &b, sizeof(b));
    v = vertices + geometry_offset2 / 8u;
    memcpy(&a, v, sizeof(a));
    memcpy(&b, (const uint8 *)v + 4u, sizeof(b));
    memcpy(&clip_vertex[2].position, &a, sizeof(a));
    memcpy((uint8 *)&clip_vertex[2].position + 4u, &b, sizeof(b));
    if (kind & 1)
    {
        a = (kind == 1 ? ((const POLY_FT3 *)packet)->p[0].uv.uv : ((const POLY_GT3 *)packet)->p[0].uv.uv);
        b = (kind == 1 ? ((const POLY_FT3 *)packet)->p[1].uv.uv : ((const POLY_GT3 *)packet)->p[1].uv.uv);
        c = (kind == 1 ? ((const POLY_FT3 *)packet)->p[2].uv.uv : ((const POLY_GT3 *)packet)->p[2].uv.uv);
        clip_vertex[0].uv.uv = (uint16)a;
        clip_vertex[1].uv.uv = (uint16)b;
        clip_vertex[2].uv.uv = (uint16)c;
    }
    if (kind & 2)
    {
        clip_vertex[0].color.rgbc = xport_gte_read_data(20);
        clip_vertex[1].color.rgbc = xport_gte_read_data(21);
        clip_vertex[2].color.rgbc = xport_gte_read_data(22);
    }
    clip_input.flat.rgbc = xport_gte_read_data(22);
    clip_vertex[0].screen.xy = xport_gte_read_data(12);
    clip_vertex[1].screen.xy = xport_gte_read_data(13);
    clip_vertex[2].screen.xy = xport_gte_read_data(14);
    clip_vertex[0].depth = xport_gte_read_data(17);
    clip_vertex[1].depth = xport_gte_read_data(18);
    clip_vertex[2].depth = xport_gte_read_data(19);
    xport_gte_execute(0x158002D);
    if (kind & 1)
    {
        a = (kind == 1 ? ((const POLY_FT3 *)packet)->p[0].attr : ((const POLY_GT3 *)packet)->p[0].attr);
        b = (kind == 1 ? ((const POLY_FT3 *)packet)->p[1].attr : ((const POLY_GT3 *)packet)->p[1].attr);
        clip_input.clut = (uint16)a;
        clip_input.page = (uint16)b;
    }
    a = xport_gte_read_data(7) >> (ordering_shift & 31);
    a <<= 2;
    slot = model_clip_add(a, ordering_base, kind == 0 ? 0x8001CEBC : kind == 1 ? 0x8001D184 : kind == 2 ? 0x8001D028 : 0x8001D318);
    clip_input.width = 320;
    clip_input.height = 240;
    clip_input.depth = 2;
    if (clip_packets.cursor == NULL || clip_packets.end == NULL)
        game_fatal("Clipped model packets were not prepared");
    budget = kind == 0 ? 0x280 : kind == 1 ? 0x400 : kind == 2 ? 0x380 : 0x500;
    if ((uint32)(clip_packets.end - clip_packets.cursor) < budget / sizeof(uint32))
        return 1;
    native_work = clip_packets.cursor;
    native_slot = host_ordering != NULL ? video_ordering_slot(host_ordering, slot / 4) : NULL;
    next = RCpolyNative(native_work, &clip_input, clip_vertex, clip_nodes, 2u, native_slot, (RCPOLY_KIND)kind);
    begin = (uintptr)native_work;
    end = (uintptr)next;
    if (end < begin || end - begin > budget || ((end - begin) & 3) != 0)
        abort();
    clip_packets.cursor = next;
    return 1;
}

uint32 model_draw_prepare(void)
{
    uint32 idx;
    sint32 proj;
    FUNCTION_MARKER(0x8001D370u, "SLUS_005.10");
    idx = video_state.ot_buffer_idx;
    XASSERT(idx < MODEL_CLIP_BUFFER_COUNT);
    if (idx >= MODEL_CLIP_BUFFER_COUNT)
        game_fatal("Invalid clipped model packet buffer");
    if (!clip_packets.registered)
    {
        if (!gpu_register_packet_range(clip_packets.packets, sizeof(clip_packets.packets)))
            game_fatal("Cannot register clipped model packets");
        clip_packets.registered = 1;
    }
    clip_packets.cursor = clip_packets.packets[idx];
    clip_packets.end = clip_packets.cursor + MODEL_CLIP_PACKET_WORD_COUNT;
    SetColorMatrix(&lighting.color);
    SetBackColor(64, 64, 64);
    proj = camera_view.proj;
    return SetFogNearFar(2048, 8192, proj);
}
