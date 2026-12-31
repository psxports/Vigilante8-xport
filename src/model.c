#include <stdlib.h>
#include <string.h>

#include "model.h"
#include "game.h"
#include "psx_gpu.h"
#include "object.h"
#include "psx.h"
#include "xport_trace.h"
#include "hd.h"

const MODEL_PRIM_FORMAT model_prim_formats[MODEL_BUILD_COUNT] = {
    {12, 20, MODEL_PREP_NONE      },
    {28, 40, MODEL_PREP_GT3       },
    {20, 28, MODEL_PREP_G3        },
    {28, 40, MODEL_PREP_GT3       },
    {12, 20, MODEL_PREP_INDEX3    },
    {20, 32, MODEL_PREP_INDEX3    },
    {12, 16, MODEL_PREP_NONE      },
    {20, 32, MODEL_PREP_INDEX3    },
    {16, 28, MODEL_PREP_INDEX3_5  },
    {24, 40, MODEL_PREP_INDEX3_5  },
    {12, 0,  MODEL_PREP_SKIP_WORDS},
    {24, 40, MODEL_PREP_INDEX3_5  },
    {20, 32, MODEL_PREP_INDEX3_5  },
    {20, 32, MODEL_PREP_SET_BIT0  },
    {0,  0,  MODEL_PREP_NONE      },
    {20, 32, MODEL_PREP_SET_BIT0  },
};

MODEL *model_create(RESOURCE *res, uint32 idx)
{
    const TEXTURE *tex;
    POLY_F3 *poly_f3;
    POLY_G3 *poly_g3;
    POLY_FT3 *poly_ft3;
    POLY_GT3 *poly_gt3;
    POLY_FT4 *quad;
    LINE_F2 *line;
    RGBC *packet_color;
    MODEL_SOURCE_PRIM *prim;
    const MODEL_SOURCE_G3 *prim_g3;
    const MODEL_SOURCE_GT3 *prim_gt3;
    const MODEL_SOURCE_TEXTURED *prim_tex;
    const MODEL_SOURCE_MULTI_TEXTURED *prim_multi_tex;
    MODEL_SOURCE_HEIGHT *prim_height;
    const MODEL_SOURCE_RUN_ENTRY *run_entry;
    const MODEL_PART *part;
    RESOURCE_MODEL *view;
    MODEL *model;
    uint8 *prim_cursor, *run_cursor, *packet, *packet_end, *src_end;
    uint32 src_step, packet_step;
    uint32 val, other, argument0, argument1, argument3;
    uint32 byte_count, color_mask;
    uint32 tmp, loop_idx, special;
    FUNCTION_MARKER(0x8001B49C, "SLUS_005.10");
    idx &= 0xFFFF;
    XASSERT(idx < res->model_count);
    view = &res->models[idx];
    part = view->rec;
    src_end = res->bin.data + res->bin.bytes;
    model = calloc(1, sizeof(*model));
    XASSERT(model != NULL);
#if USE_NET
    model->net_resource = res;
    model->net_index = idx;
#endif
    model->material_count = part->material_slots;
    model->materials = calloc(model->material_count, sizeof(*model->materials));
    XASSERT((model->material_count == 0) || (model->materials != NULL));
    byte_count = 0;
    loop_idx = 0;
    special = 0;
    if (part->material_slots == 0)
        goto block_8001B548;
block_8001B51C:
    argument1 = 0;
    model->materials[loop_idx] = res_get_tex(res, argument1);
    tmp = loop_idx;
    val = part->material_slots;
    tmp += 0x00000001;
    val = (sint32)tmp < (sint32)val;
    loop_idx = tmp;
    if (val != 0)
        goto block_8001B51C;
block_8001B548:
    other = part->prim_count;
    loop_idx = 0;
    prim_cursor = (uint8 *)view->prims;
    argument3 = 0x0000000A;
    if (other == 0)
        goto block_8001B5C8;
    argument1 = other;
block_8001B568:
    XASSERT((!((uintptr)prim_cursor & 3u)) && ((uint32)(src_end - prim_cursor) >= sizeof(*prim)));
    prim = (MODEL_SOURCE_PRIM *)prim_cursor;
    val = prim->color.code;
    val >>= 2;
    argument0 = val & 0x0000000F;
    val = argument0 << 2;
    if (argument0 != argument3)
        goto block_8001B5A0;
    val = prim->argument.run_count;
    other = val << 2;
    XASSERT(other <= (uint32)(src_end - prim_cursor) - sizeof(*prim));
    val = other + val;
    val <<= 3;
    XASSERT(val <= 0xFFFFFFFF - byte_count);
    byte_count += val;
    prim_cursor = prim_cursor + other;
    val = argument0 << 2;
block_8001B5A0:
    other = model_prim_formats[val >> 2].packet_size;
    tmp = loop_idx;
    val = model_prim_formats[val >> 2].src_size;
    tmp += 0x00000001;
    XASSERT((other <= 0xFFFFFFFF - byte_count) && (val <= (uint32)(src_end - prim_cursor)));
    byte_count += other;
    prim_cursor = prim_cursor + val;
    loop_idx = tmp;
    if ((sint32)tmp < (sint32)argument1)
        goto block_8001B568;
block_8001B5C8:
    model->flags = 0;
    model->packet_bytes = byte_count;
    model->vertex_count = part->vertex_count;
    model->vertices = view->vertices;
    model->n_count = part->n_count;
    model->ns = view->ns;
    model->prim_count = part->prim_count;
    model->prims = view->prims;
    model->prim_bytes = (uint32)(prim_cursor - (uint8 *)view->prims);
    model->packet_capacity = byte_count != 0 ? byte_count : 4;
    packet = gpu_packet_alloc(model->packet_capacity);
    XASSERT(packet != NULL);
    model->packets[0] = packet;
    model->packets[1] = NULL;
    model->render_flags = 0;
    model->scale = part->scale;
    model->material_base = part->material_base;
    model->radius = part->radius;
    loop_idx = 0;
    prim_cursor = (uint8 *)view->prims;
    color_mask = 0x00FF0000;
    if (part->prim_count == 0)
        goto block_8001BD44;
    color_mask |= 0x0000FFFF;
block_8001B670:
    XASSERT((!((uintptr)prim_cursor & 3u)) && ((uint32)(src_end - prim_cursor) >= sizeof(*prim)));
    prim = (MODEL_SOURCE_PRIM *)prim_cursor;
    val = prim->color.code;
    val &= 0x00000080;
    if (val == 0)
        goto block_8001B6A8;
    prim->color.r = level_colors.horizon[0].r;
    prim->color.g = level_colors.horizon[0].g;
    prim->color.b = level_colors.horizon[0].b;
block_8001B6A8:;
    other = (uint32)prim->color.code >> 2 & 0x0000000F;
    src_step = model_prim_formats[other].src_size;
    packet_step = model_prim_formats[other].packet_size;
    if (other == 10)
    {
        src_step += prim->argument.run_count * 4;
        packet_step += prim->argument.run_count * 40;
    }
    XASSERT((src_step <= (uint32)(src_end - prim_cursor)) && (packet_step <= model->packet_capacity - (uint32)(packet - model->packets[0])));
    switch (other)
    {
        case MODEL_BUILD_F3:
            goto block_8001B6E0;
        case MODEL_BUILD_GT3_MATERIAL:
            goto block_8001B700;
        case MODEL_BUILD_G3:
            goto block_8001B7B8;
        case MODEL_BUILD_GT3:
            goto block_8001B7F8;
        case MODEL_BUILD_F3_SPECIAL:
            goto block_8001B838;
        case MODEL_BUILD_FT3_MATERIAL_SPECIAL:
            goto block_8001B860;
        case MODEL_BUILD_LINE_F2:
            goto block_8001B90C;
        case MODEL_BUILD_FT3_SPECIAL:
            goto block_8001B92C;
        case MODEL_BUILD_G3_SPECIAL:
            goto block_8001B954;
        case MODEL_BUILD_GT3_MATERIAL_SPECIAL:
            goto block_8001B97C;
        case MODEL_BUILD_FT4_RUN:
            goto block_8001BA28;
        case MODEL_BUILD_GT3_SPECIAL:
            goto block_8001BB44;
        case MODEL_BUILD_FT3_HEIGHT:
            goto block_8001BB78;
        case MODEL_BUILD_FT3_UV:
            goto block_8001BC18;
        case MODEL_BUILD_NONE:
            goto block_8001BD08;
        case MODEL_BUILD_FT3:
            goto block_8001BCE0;
    }
block_8001B6E0:
    poly_f3 = (POLY_F3 *)packet;
    packet_color = &poly_f3->rgbc;
    val = prim->color.rgbc;
    other = prim->color.code;
    poly_f3->tag = 0x04000000;
    val &= color_mask;
    other &= 0x00000003;
    other |= 0x00000020;
    goto block_8001BB68;
block_8001B700:
    prim_gt3 = (const MODEL_SOURCE_GT3 *)prim_cursor;
    poly_gt3 = (POLY_GT3 *)packet;
    packet_color = &poly_gt3->p[0].rgbc;
    val = prim_gt3->textured.material;
    argument1 = part->material_base;
    val &= 0x00003FFF;
    argument1 += val;
    argument1 &= 0x0000FFFF;
    tex = res_acquire_tex(res, argument1);
    argument1 = prim->color.rgbc;
    other = prim->color.code;
    poly_gt3->tag = 0x09000000;
    argument1 &= color_mask;
    other &= 0x00000003;
    other |= 0x00000034;
    other <<= 24;
    argument1 |= other;
    packet_color->rgbc = argument1;
    other = prim_gt3->colors[0].rgbc;
    poly_gt3->p[1].rgbc.rgbc = other;
    other = prim_gt3->colors[1].rgbc;
    poly_gt3->p[2].rgbc.rgbc = other;
    other = tex->clut;
    poly_gt3->p[0].attr = other;
    other = prim_gt3->textured.material;
    argument0 = tex->page;
    other &= 0x0000C000;
    other >>= 9;
    argument0 |= other;
    poly_gt3->p[1].attr = argument0;
    other = prim_gt3->textured.uv[0].uv;
    other += tex->uv.uv;
    poly_gt3->p[0].uv.uv = other;
    other = prim_gt3->textured.uv[1].uv;
    other += tex->uv.uv;
    poly_gt3->p[1].uv.uv = other;
    other = prim_gt3->textured.uv[2].uv;
    other += tex->uv.uv;
    goto block_8001BA20;
block_8001B7B8:
    prim_g3 = (const MODEL_SOURCE_G3 *)prim_cursor;
    poly_g3 = (POLY_G3 *)packet;
    packet_color = &poly_g3->p[0].rgbc;
    argument0 = prim->color.rgbc;
    val = prim->color.code;
    poly_g3->tag = 0x06000000;
    argument0 &= color_mask;
    val &= 0x00000003;
    val |= 0x00000030;
    val <<= 24;
    argument0 |= val;
    packet_color->rgbc = argument0;
    val = prim_g3->colors[0].rgbc;
    poly_g3->p[1].rgbc.rgbc = val;
    val = prim_g3->colors[1].rgbc;
    poly_g3->p[2].rgbc.rgbc = val;
    goto block_8001BD08;
block_8001B7F8:
    prim_gt3 = (const MODEL_SOURCE_GT3 *)prim_cursor;
    poly_gt3 = (POLY_GT3 *)packet;
    packet_color = &poly_gt3->p[0].rgbc;
    argument0 = prim->color.rgbc;
    val = prim->color.code;
    poly_gt3->tag = 0x09000000;
    argument0 &= color_mask;
    val &= 0x00000003;
    val |= 0x00000034;
    val <<= 24;
    argument0 |= val;
    packet_color->rgbc = argument0;
    val = prim_gt3->colors[0].rgbc;
    poly_gt3->p[1].rgbc.rgbc = val;
    val = prim_gt3->colors[1].rgbc;
    poly_gt3->p[2].rgbc.rgbc = val;
    goto block_8001BD08;
block_8001B838:
    poly_f3 = (POLY_F3 *)packet;
    packet_color = &poly_f3->rgbc;
    val = prim->color.rgbc;
    other = prim->color.code;
    special = 0x00000001;
    poly_f3->tag = 0x04000000;
    val &= color_mask;
    other &= 0x00000003;
    other |= 0x00000020;
    goto block_8001BB68;
block_8001B860:
    prim_tex = (const MODEL_SOURCE_TEXTURED *)prim_cursor;
    poly_ft3 = (POLY_FT3 *)packet;
    packet_color = &poly_ft3->rgbc;
    val = prim_tex->material;
    argument1 = part->material_base;
    val &= 0x00003FFF;
    argument1 += val;
    argument1 &= 0x0000FFFF;
    tex = res_acquire_tex(res, argument1);
    argument0 = prim->color.rgbc;
    other = prim->color.code;
    poly_ft3->tag = 0x07000000;
    argument0 &= color_mask;
    other &= 0x00000003;
    other |= 0x00000024;
    other <<= 24;
    argument0 |= other;
    packet_color->rgbc = argument0;
    other = tex->clut;
    poly_ft3->p[0].attr = other;
    other = prim_tex->material;
    argument0 = tex->page;
    other &= 0x0000C000;
    other >>= 9;
    argument0 |= other;
    poly_ft3->p[1].attr = argument0;
    other = prim_tex->uv[0].uv;
    other += tex->uv.uv;
    poly_ft3->p[0].uv.uv = other;
    other = prim_tex->uv[1].uv;
    other += tex->uv.uv;
    poly_ft3->p[1].uv.uv = other;
    other = prim_tex->uv[2].uv;
    special = 0x00000001;
    other += tex->uv.uv;
    poly_ft3->p[2].uv.uv = other;
    goto block_8001BD08;
block_8001B90C:
    line = (LINE_F2 *)packet;
    packet_color = &line->rgbc;
    val = prim->color.rgbc;
    other = prim->color.code;
    line->tag = 0x03000000;
    val &= color_mask;
    other &= 0x00000003;
    other |= 0x00000040;
    goto block_8001BB68;
block_8001B92C:
    poly_ft3 = (POLY_FT3 *)packet;
    packet_color = &poly_ft3->rgbc;
    other = prim->color.rgbc;
    val = prim->color.code;
    special = 0x00000001;
    poly_ft3->tag = 0x07000000;
    other &= color_mask;
    val &= 0x00000003;
    val |= 0x00000024;
    goto block_8001BCFC;
block_8001B954:
    poly_g3 = (POLY_G3 *)packet;
    packet_color = &poly_g3->p[0].rgbc;
    val = prim->color.rgbc;
    other = prim->color.code;
    special = 0x00000001;
    poly_g3->tag = 0x06000000;
    val &= color_mask;
    other &= 0x00000003;
    other |= 0x00000030;
    goto block_8001BB68;
block_8001B97C:
    prim_multi_tex = (const MODEL_SOURCE_MULTI_TEXTURED *)prim_cursor;
    poly_gt3 = (POLY_GT3 *)packet;
    packet_color = &poly_gt3->p[0].rgbc;
    val = prim_multi_tex->material;
    argument1 = part->material_base;
    val &= 0x00003FFF;
    argument1 += val;
    argument1 &= 0x0000FFFF;
    tex = res_acquire_tex(res, argument1);
    argument1 = prim->color.rgbc;
    other = prim->color.code;
    poly_gt3->tag = 0x09000000;
    argument1 &= color_mask;
    other &= 0x00000003;
    other |= 0x00000034;
    other <<= 24;
    argument1 |= other;
    packet_color->rgbc = argument1;
    other = tex->clut;
    poly_gt3->p[0].attr = other;
    other = prim_multi_tex->material;
    argument0 = tex->page;
    other &= 0x0000C000;
    other >>= 9;
    argument0 |= other;
    poly_gt3->p[1].attr = argument0;
    other = prim_multi_tex->uv[0].uv;
    other += tex->uv.uv;
    poly_gt3->p[0].uv.uv = other;
    other = prim_multi_tex->uv[1].uv;
    other += tex->uv.uv;
    poly_gt3->p[1].uv.uv = other;
    other = prim_multi_tex->uv[2].uv;
    special = 0x00000001;
    other += tex->uv.uv;
block_8001BA20:
    poly_gt3->p[2].uv.uv = other;
    goto block_8001BD08;
block_8001BA28:;
    packet_end = packet;
    byte_count = 0;
    if (prim->argument.run_count == 0)
        goto block_8001BB30;
    run_cursor = prim_cursor;
block_8001BA44:
    run_entry = (const MODEL_SOURCE_RUN_ENTRY *)(run_cursor + 12);
    quad = (POLY_FT4 *)packet_end;
    val = run_entry->material;
    argument1 = part->material_base;
    val &= 0x00003FFF;
    argument1 += val;
    argument1 &= 0x0000FFFF;
    tex = res_acquire_tex(res, argument1);
    quad->rgbc.code = 0x0000002F;
    other = tex->page;
    other |= 0x00000020;
    quad->p[1].attr = other;
    other = tex->clut;
    quad->p[0].attr = other;
    other = tex->uv.u;
    quad->p[0].uv.u = other;
    other = tex->uv.uv;
    other >>= 8;
    quad->p[0].uv.v = other;
    other = tex->uv.u;
    argument0 = (uint8)tex->width;
    other += 0x000000FF;
    argument0 += other;
    quad->p[1].uv.u = argument0;
    other = tex->uv.uv;
    other >>= 8;
    quad->p[1].uv.v = other;
    other = tex->uv.u;
    quad->p[2].uv.u = other;
    other = tex->uv.uv;
    argument0 = (uint8)tex->height;
    other >>= 8;
    other += 0x000000FF;
    argument0 += other;
    quad->p[2].uv.v = argument0;
    other = tex->uv.u;
    argument0 = (uint8)tex->width;
    other += 0x000000FF;
    argument0 += other;
    quad->p[3].uv.u = argument0;
    other = tex->uv.uv;
    val = (uint8)tex->height;
    other >>= 8;
    other += 0x000000FF;
    val += other;
    quad->p[3].uv.v = val;
    run_cursor = run_cursor + 0x00000004;
    byte_count += 0x00000001;
    packet_end = packet_end + 0x00000028;
    if ((sint32)byte_count < prim->argument.run_count)
        goto block_8001BA44;
block_8001BB30:
    val = prim->argument.run_count;
    packet = packet_end;
    val <<= 2;
    prim_cursor = prim_cursor + val;
    goto block_8001BD08;
block_8001BB44:
    poly_gt3 = (POLY_GT3 *)packet;
    packet_color = &poly_gt3->p[0].rgbc;
    val = prim->color.rgbc;
    other = prim->color.code;
    special = 0x00000001;
    poly_gt3->tag = 0x09000000;
    val &= color_mask;
    other &= 0x00000003;
    other |= 0x00000034;
block_8001BB68:
    other <<= 24;
    val |= other;
    packet_color->rgbc = val;
    goto block_8001BD08;
block_8001BB78:
    prim_height = (MODEL_SOURCE_HEIGHT *)prim_cursor;
    poly_ft3 = (POLY_FT3 *)packet;
    packet_color = &poly_ft3->rgbc;
    other = prim_height->material & 0x00003FFF;
    if (other != 0x00003FFF)
        goto block_8001BBA4;
    tex = &fallback_tex;
    prim_height->height = ((uint8)tex->height);
    goto block_8001BBBC;
block_8001BBA4:
    argument1 = part->material_base;
    argument1 += other;
    argument1 &= 0x0000FFFF;
    tex = res_acquire_tex(res, argument1);
block_8001BBBC:
    val = tex->uv.uv;
    other = prim->color.rgbc;
    val >>= 8;
    prim_height->base_v = val;
    val = prim->color.code;
    other &= color_mask;
    poly_ft3->tag = 0x07000000;
    val &= 0x00000003;
    val |= 0x00000024;
    val <<= 24;
    other |= val;
    packet_color->rgbc = other;
    val = tex->clut;
    poly_ft3->p[0].attr = val;
    val = prim_height->material;
    other = tex->page;
    val &= 0x0000C000;
    val >>= 9;
    other |= val;
    poly_ft3->p[1].attr = other;
    goto block_8001BD08;
block_8001BC18:
    prim_tex = (const MODEL_SOURCE_TEXTURED *)prim_cursor;
    poly_ft3 = (POLY_FT3 *)packet;
    packet_color = &poly_ft3->rgbc;
    other = prim_tex->material;
    if (other == 0x0000FFFF)
        goto block_8001BC4C;
    argument1 = part->material_base;
    argument1 += other & 0x00003FFF;
    argument1 &= 0x0000FFFF;
    tex = res_acquire_tex(res, argument1);
    goto block_8001BC54;
block_8001BC4C:
    tex = &fallback_tex;
block_8001BC54:
    other = prim->color.rgbc;
    val = prim->color.code;
    poly_ft3->tag = 0x07000000;
    other &= color_mask;
    val &= 0x00000003;
    val |= 0x00000025;
    val <<= 24;
    other |= val;
    packet_color->rgbc = other;
    val = tex->clut;
    poly_ft3->p[0].attr = val;
    val = prim_tex->material;
    other = tex->page;
    val &= 0x0000C000;
    val >>= 9;
    other |= val;
    poly_ft3->p[1].attr = other;
    val = prim_tex->uv[0].uv;
    val += tex->uv.uv;
    poly_ft3->p[0].uv.uv = val;
    val = prim_tex->uv[1].uv;
    val += tex->uv.uv;
    poly_ft3->p[1].uv.uv = val;
    val = prim_tex->uv[2].uv;
    val += tex->uv.uv;
    poly_ft3->p[2].uv.uv = val;
    goto block_8001BD08;
block_8001BCE0:
    poly_ft3 = (POLY_FT3 *)packet;
    packet_color = &poly_ft3->rgbc;
    other = prim->color.rgbc;
    val = prim->color.code;
    poly_ft3->tag = 0x07000000;
    other &= color_mask;
    val &= 0x00000003;
    val |= 0x00000025;
block_8001BCFC:
    val <<= 24;
    other |= val;
    packet_color->rgbc = other;
block_8001BD08:
    other = prim->color.code;
    tmp = loop_idx;
    other = (other & 0x0000003C) >> 2;
    argument0 = model_prim_formats[other].packet_size;
    other = model_prim_formats[other].src_size;
    val = part->prim_count;
    tmp += 0x00000001;
    loop_idx = tmp;
    packet = packet + argument0;
    val = (sint32)tmp < (sint32)val;
    prim_cursor = prim_cursor + other;
    if (val != 0)
        goto block_8001B670;
block_8001BD44:;
    if (special == 0)
        goto block_8001BD6C;
    val = model->flags;
    val |= 0x00000001;
    model->flags = val;
block_8001BD6C:
    hd_model_attach(model, res);
    return model;
}

static const MODEL_SOURCE_PRIM *model_src_at(const MODEL *model, uint32 offset)
{
    XASSERT((offset <= model->prim_bytes) && (sizeof(MODEL_SOURCE_PRIM) <= model->prim_bytes - offset));
    return (const MODEL_SOURCE_PRIM *)((const uint8 *)model->prims + offset);
}

static void model_load_vector(const SVECTOR *base, uint32 count, uint32 offset, uint32 reg)
{
    const SVECTOR *vector;
    uint32 word;
    XASSERT((offset & 7u) == 0u && offset / 8u < count);
    vector = base + offset / 8;
    memcpy(&word, vector, sizeof(word));
    xport_gte_write_data(reg, word);
    memcpy(&word, (const uint8 *)vector + 4, sizeof(word));
    xport_gte_write_data(reg + 1, word);
}

static void model_draw_packets(MODEL *model, const MATRIX *matrix, uint32 *host_ordering)
{
    uint32 base_uv;
    uint32 bits;
    uint32 component;
    uint32 difference;
    sint32 gte_flags;
    uint32 ir_x0;
    uint32 ir_x1;
    uint32 ir_x2;
    uint32 ir_y0;
    uint32 ir_y1, ir_y2, ir_z0, ir_z1, ir_z2;
    uint32 light_word, link_tag, mac_x0, mac_y0;
    uint32 mac_z0, material_bits, old_link;
    uint32 operand0, operand1, operand2, ot_depth, packed_offsets0;
    uint32 packed_offsets1, packet_link, product0, rgbc_word0;
    uint32 rgbc_word1, rot0, rot1, rot2, rot3;
    uint32 rot4, scr_xy, shifted0, shifted1, sum0;
    uint32 sum1, sum2, sum3, sum4, tex_attr0;
    uint32 tex_attr1, tex_attrs, tex_v_bits, trans_y;
    uint32 trans_z, u, uv0, uv1, uv2;
    uint32 uv3, v, vector_offset0, vector_offset1, vector_offset2;
    uint32 vector_offset3, z_depth;
    sint32 branch;
    uint32 alternate_draw, packet_offset, src_offset, remaining_count, flags, ordering_shift, ordering_base;
    sint16 matrix_element;
    PsxGteSnapshot snapshot;
    SVECTOR vectors[3];
    uint32 colors[3], buffer, src_step, packet_step;
    uint8 *packet_data, *poly_data;
    uint32 *tag;
    POLY_F3 *poly_f3;
    POLY_G3 *poly_g3;
    POLY_GT3 *poly_gt3;
    POLY_FT3 *poly_ft3;
    LINE_F2 *line;
    const SVECTOR *vertex_base, *n_base;
    const MODEL_SOURCE_PRIM *next_prim, *prim;
    const TEXTURE *tex;
    flags = model->flags;
    if ((flags & 0x0001) == 0)
        goto set_model_rot;
    memcpy(&rot0, ((const uint8 *)&lighting.camera_product), sizeof(uint32));
    memcpy(&rot1, (const uint8 *)&lighting.camera_product + 4, sizeof(uint32));
    memcpy(&rot2, (const uint8 *)&lighting.camera_product + 8, sizeof(uint32));
    memcpy(&rot3, (const uint8 *)&lighting.camera_product + 12, sizeof(uint32));
    memcpy(&rot4, (const uint8 *)&lighting.camera_product + 16, sizeof(uint32));
    xport_gte_write_control(0, rot0);
    xport_gte_write_control(1, rot1);
    xport_gte_write_control(2, rot2);
    xport_gte_write_control(3, rot3);
    xport_gte_write_control(4, rot4);
    memcpy(&matrix_element, ((const uint8 *)matrix), sizeof(matrix_element));
    ir_x0 = matrix_element;
    memcpy(&matrix_element, (const uint8 *)matrix + 0x00000006, sizeof(matrix_element));
    ir_y0 = matrix_element;
    memcpy(&matrix_element, (const uint8 *)matrix + 0x0000000C, sizeof(matrix_element));
    ir_z0 = matrix_element;
    xport_gte_write_data(9, ir_x0);
    xport_gte_write_data(10, ir_y0);
    xport_gte_write_data(11, ir_z0);
    xport_gte_mvmva(0x49E012);
    memcpy(&matrix_element, (const uint8 *)matrix + 0x00000002, sizeof(matrix_element));
    ir_x1 = matrix_element;
    memcpy(&matrix_element, (const uint8 *)matrix + 0x00000008, sizeof(matrix_element));
    ir_y1 = matrix_element;
    memcpy(&matrix_element, (const uint8 *)matrix + 0x0000000E, sizeof(matrix_element));
    ir_z1 = matrix_element;
    ir_x0 = xport_gte_read_data(9);
    ir_y0 = xport_gte_read_data(10);
    ir_z0 = xport_gte_read_data(11);
    xport_gte_write_data(9, ir_x1);
    xport_gte_write_data(10, ir_y1);
    xport_gte_write_data(11, ir_z1);
    xport_gte_mvmva(0x49E012);
    memcpy(&matrix_element, (const uint8 *)matrix + 0x00000004, sizeof(matrix_element));
    ir_x1 = matrix_element;
    memcpy(&matrix_element, (const uint8 *)matrix + 0x0000000A, sizeof(matrix_element));
    ir_y2 = matrix_element;
    memcpy(&matrix_element, (const uint8 *)matrix + 0x00000010, sizeof(matrix_element));
    ir_z1 = matrix_element;
    ir_x2 = xport_gte_read_data(9);
    ir_y1 = xport_gte_read_data(10);
    ir_z2 = xport_gte_read_data(11);
    xport_gte_write_data(9, ir_x1);
    xport_gte_write_data(10, ir_y2);
    xport_gte_write_data(11, ir_z1);
    xport_gte_mvmva(0x49E012);
    shifted0 = ir_x2 << 16;
    light_word = ir_x0 + shifted0;
    if ((~(ir_x0 ^ shifted0) & (ir_x0 ^ light_word) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001BF48);
    psx_gte_snapshot(&snapshot);
    snapshot.light.m[0][0] = (sint16)light_word;
    snapshot.light.m[0][1] = (sint16)(light_word >> 16);
    SetLightMatrix(&snapshot.light);
    shifted0 = ir_z2 << 16;
    light_word = ir_z0 + shifted0;
    if ((~(ir_z0 ^ shifted0) & (ir_z0 ^ light_word) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001BF54);
    psx_gte_snapshot(&snapshot);
    snapshot.light.m[2][0] = (sint16)light_word;
    snapshot.light.m[2][1] = (sint16)(light_word >> 16);
    SetLightMatrix(&snapshot.light);
    ir_x0 = xport_gte_read_data(9);
    ir_y2 = xport_gte_read_data(10);
    ir_z0 = xport_gte_read_data(11);
    shifted0 = ir_y0 << 16;
    light_word = shifted0 + ir_x0;
    if ((~(shifted0 ^ ir_x0) & (shifted0 ^ light_word) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001BF6C);
    psx_gte_snapshot(&snapshot);
    snapshot.light.m[0][2] = (sint16)light_word;
    snapshot.light.m[1][0] = (sint16)(light_word >> 16);
    SetLightMatrix(&snapshot.light);
    shifted0 = ir_y2 << 16;
    light_word = ir_y1 + shifted0;
    if ((~(ir_y1 ^ shifted0) & (ir_y1 ^ light_word) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001BF78);
    psx_gte_snapshot(&snapshot);
    snapshot.light.m[1][1] = (sint16)light_word;
    snapshot.light.m[1][2] = (sint16)(light_word >> 16);
    SetLightMatrix(&snapshot.light);
    psx_gte_snapshot(&snapshot);
    snapshot.light.m[2][2] = (sint16)ir_z0;
    SetLightMatrix(&snapshot.light);
set_model_rot:;
    memcpy(&rot0, ((const uint8 *)matrix), sizeof(uint32));
    memcpy(&rot1, (const uint8 *)matrix + 0x00000004, sizeof(uint32));
    memcpy(&rot2, (const uint8 *)matrix + 0x00000008, sizeof(uint32));
    memcpy(&rot3, (const uint8 *)matrix + 0x0000000C, sizeof(uint32));
    memcpy(&rot4, (const uint8 *)matrix + 0x00000010, sizeof(uint32));
    xport_gte_write_control(0, rot0);
    xport_gte_write_control(1, rot1);
    xport_gte_write_control(2, rot2);
    xport_gte_write_control(3, rot3);
    xport_gte_write_control(4, rot4);
    ordering_shift = ((sint16)model->scale);
    sum0 = 0x00000010;
    difference = sum0 - ordering_shift;
    if (((sum0 ^ ordering_shift) & (sum0 ^ difference) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001BFB4);
    branch = (flags & 0x0002) == 0;
    sum0 = ordering_shift + 0xfffffff9;
    if ((~(ordering_shift ^ 0xfffffff9) & (ordering_shift ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001BFC0);
    ordering_shift = sum0;
    if (branch)
        goto set_model_translation;
    ordering_shift = 0x00000010;
set_model_translation:;
    memcpy(&operand0, (const uint8 *)matrix + 0x00000014, sizeof(uint32));
    memcpy(&operand1, (const uint8 *)matrix + 0x00000018, sizeof(uint32));
    memcpy(&operand2, (const uint8 *)matrix + 0x0000001C, sizeof(uint32));
    trans_y = (sint32)operand1 >> (difference & 31);
    trans_z = (sint32)operand2 >> (difference & 31);
    xport_gte_write_control(5, (uint32)((sint32)operand0 >> (difference & 31)));
    xport_gte_write_control(6, trans_y);
    xport_gte_write_control(7, trans_z);
    alternate_draw = (flags & 4) != 0;
    ordering_base = 0;
    buffer = video_state.ot_buffer_idx;
    XASSERT(buffer < 2u);
    packet_data = model->packets[buffer];
    shifted0 = (uint32)((sint16)model->render_flags) << 2;
    sum0 = ordering_base + shifted0;
    if ((~(ordering_base ^ shifted0) & (ordering_base ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C028);
    ordering_base = sum0;
    if (packet_data == NULL)
    {
        XASSERT((model->packet_bytes <= model->packet_capacity) && (model->packets[1 - buffer] != NULL));
        packet_data = gpu_packet_alloc(model->packet_capacity);
        XASSERT(packet_data != NULL);
        model->packets[buffer] = packet_data;
        memcpy(packet_data, model->packets[1 - buffer], model->packet_bytes);
    }
    /* packet and source offsets index the resource and GPU streams */
    packet_offset = 0;
    src_offset = 0;
    remaining_count = model->prim_count;
reload_vector_streams:;
    vertex_base = model->vertices;
    n_base = model->ns;
load_prim:;
    if (remaining_count == 0)
        goto finish_draw;
    next_prim = model_src_at(model, src_offset);
    memcpy(&packed_offsets0, next_prim->vertex, sizeof(uint32));
    memcpy(&packed_offsets1, &next_prim->vertex[2], sizeof(uint32));
    vector_offset1 = packed_offsets0 >> 16;
    vector_offset0 = packed_offsets1 >> 16;
    vector_offset3 = packed_offsets1 & 0xFFFF;
    model_load_vector(vertex_base, model->vertex_count, packed_offsets0 & 0xFFFF, 0);
    model_load_vector(vertex_base, model->vertex_count, vector_offset1, 2);
    model_load_vector(vertex_base, model->vertex_count, vector_offset3, 4);
    rgbc_word0 = next_prim->color.rgbc;
    sum0 = remaining_count + 0xffffffff;
    if ((~(remaining_count ^ 0xffffffff) & (remaining_count ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C0BC);
    remaining_count = sum0;
    xport_gte_execute(0x280030);
    prim = next_prim;
    src_step = model_prim_formats[rgbc_word0 >> 26 & 15].src_size;
    packet_step = model_prim_formats[rgbc_word0 >> 26 & 15].packet_size;
    if ((rgbc_word0 >> 26 & 15) == 10)
    {
        src_step += prim->argument.run_count * 4;
        packet_step += prim->argument.run_count * 40;
    }
    XASSERT(((src_step <= model->prim_bytes - src_offset) && (packet_offset <= model->packet_capacity)) && (packet_step <= model->packet_capacity - packet_offset));
    poly_data = packet_data + packet_offset;
    tag = (uint32 *)poly_data;
    poly_f3 = (POLY_F3 *)poly_data;
    switch (rgbc_word0 >> 26 & 15)
    {
        case MODEL_BUILD_F3:
            goto draw_f3;
        case MODEL_BUILD_GT3_MATERIAL:
            goto draw_gt3_material;
        case MODEL_BUILD_G3:
            goto draw_g3;
        case MODEL_BUILD_GT3:
            goto draw_gt3;
        case MODEL_BUILD_F3_SPECIAL:
            if (alternate_draw != 0)
                goto draw_f3;
            goto draw_f3_special;
        case MODEL_BUILD_FT3_MATERIAL_SPECIAL:
            if (alternate_draw != 0)
                goto draw_ft3_uv;
            goto draw_ft3_material_special;
        case MODEL_BUILD_LINE_F2:
            goto draw_line_f2;
        case MODEL_BUILD_FT3_SPECIAL:
            if (alternate_draw != 0)
                goto draw_ft3;
            goto draw_ft3_special;
        case MODEL_BUILD_G3_SPECIAL:
            if (alternate_draw != 0)
                goto draw_g3_special_alt;
            goto draw_g3_special;
        case MODEL_BUILD_GT3_MATERIAL_SPECIAL:
            if (alternate_draw != 0)
                goto draw_gt3_material_alt;
            goto draw_gt3_material_special;
        case MODEL_BUILD_FT4_RUN:
            goto queue_ft4_run;
        case MODEL_BUILD_GT3_SPECIAL:
            if (alternate_draw != 0)
                goto draw_gt3_special_alt;
            goto draw_gt3_special;
        case MODEL_BUILD_FT3_HEIGHT:
            goto draw_ft3_height;
        case MODEL_BUILD_FT3_UV:
            goto draw_ft3_uv;
        case MODEL_BUILD_NONE:
            goto finish_draw;
        case MODEL_BUILD_FT3:
            goto draw_ft3;
    }
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x14;
    if ((~(packet_offset ^ 0x14) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C0E4);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0xc;
    if ((~(src_offset ^ 0xc) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C0EC);
    src_offset = sum0;
    if (branch)
    {
        if (model_clip_triangle(MODEL_CLIP_F3_UNCULLED, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering))
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    poly_f3->p[0].xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_f3->p[1].xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_f3->p[2].xy = snapshot.sxy[2];
    goto average_prim_depth;
draw_f3:;
    poly_f3 = (POLY_F3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x14;
    if ((~(packet_offset ^ 0x14) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C104);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0xc;
    if ((~(src_offset ^ 0xc) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C10C);
    src_offset = sum0;
    if (branch)
    {
        if (model_clip_triangle(MODEL_CLIP_F3, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering))
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    if (snapshot.mac0 <= 0)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    poly_f3->p[0].xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_f3->p[1].xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_f3->p[2].xy = snapshot.sxy[2];
    goto average_prim_depth;
draw_gt3_material:;
    poly_gt3 = (POLY_GT3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x28;
    if ((~(packet_offset ^ 0x28) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C138);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0x1c;
    if ((~(src_offset ^ 0x1c) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C140);
    src_offset = sum0;
    if (branch)
    {
        if (model_clip_triangle(MODEL_CLIP_GT3, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering))
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    if (snapshot.mac0 <= 0)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[0].xy.xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[1].xy.xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[2].xy.xy = snapshot.sxy[2];
    goto average_prim_depth;
draw_g3:;
    poly_g3 = (POLY_G3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x1c;
    if ((~(packet_offset ^ 0x1c) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C16C);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0x14;
    if ((~(src_offset ^ 0x14) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C174);
    src_offset = sum0;
    if (branch)
    {
        if (model_clip_triangle(MODEL_CLIP_G3, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering))
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    if (snapshot.mac0 <= 0)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    poly_g3->p[0].xy.xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_g3->p[1].xy.xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_g3->p[2].xy.xy = snapshot.sxy[2];
    goto average_prim_depth;
draw_gt3:;
    poly_gt3 = (POLY_GT3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x28;
    if ((~(packet_offset ^ 0x28) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C1A0);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0x1c;
    if ((~(src_offset ^ 0x1c) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C1A8);
    src_offset = sum0;
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    if (snapshot.mac0 <= 0)
        goto load_prim;
    material_bits = ((const MODEL_SOURCE_TEXTURED *)prim)->material;
    bits = material_bits & 0x3FFF;
    XASSERT(bits < model->material_count);
    XASSERT((bits < model->material_count) && (model->materials[bits] != NULL));
    tex = model->materials[bits];
    tex_attrs = tex->page | (uint32)tex->clut << 16;
    tex_attr0 = tex_attrs >> 16;
    tex_attr1 = tex_attrs | (material_bits & 0xC000) >> 9;
    poly_gt3->p[1].attr = tex_attr1;
    poly_gt3->p[0].attr = tex_attr0;
    base_uv = tex->uv.uv;
    uv3 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[0].uv;
    uv2 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[1].uv;
    uv0 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[2].uv;
    uv1 = uv3 + base_uv;
    if ((~(uv3 ^ base_uv) & (uv3 ^ uv1) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C204);
    uv3 = uv2 + base_uv;
    if ((~(uv2 ^ base_uv) & (uv2 ^ uv3) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C208);
    uv2 = uv0 + base_uv;
    if ((~(uv0 ^ base_uv) & (uv0 ^ uv2) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C20C);
    poly_gt3->p[0].uv.uv = uv1;
    poly_gt3->p[1].uv.uv = uv3;
    poly_gt3->p[2].uv.uv = uv2;
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[0].xy.xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[1].xy.xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[2].xy.xy = snapshot.sxy[2];
    goto average_prim_depth;
draw_f3_special:;
    poly_f3 = (POLY_F3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x14;
    if ((~(packet_offset ^ 0x14) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C230);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0xc;
    if ((~(src_offset ^ 0xc) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C238);
    src_offset = sum0;
    if (branch)
    {
        if (model_clip_triangle(MODEL_CLIP_F3_LIT, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering))
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    branch = snapshot.mac0 <= 0;
    rgbc_word1 = rgbc_word0 + 0x10000000;
    if ((~(rgbc_word0 ^ 0x10000000) & (rgbc_word0 ^ rgbc_word1) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C24C);
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    poly_f3->p[0].xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_f3->p[1].xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_f3->p[2].xy = snapshot.sxy[2];
    xport_gte_write_data(6, rgbc_word1);
    model_load_vector(n_base, model->n_count, vector_offset0, 0);
    psx_gte_snapshot(&snapshot);
    vectors[0].vx = snapshot.v0[0];
    vectors[0].vy = snapshot.v0[1];
    vectors[0].vz = snapshot.v0[2];
    gte_normal_color_col(&vectors[0], snapshot.rgbc);
    psx_gte_snapshot(&snapshot);
    poly_f3->rgbc.rgbc = snapshot.rgb[2];
    goto average_prim_depth;
draw_ft3_material_special:;
    poly_ft3 = (POLY_FT3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x20;
    if ((~(packet_offset ^ 0x20) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C284);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0x14;
    if ((~(src_offset ^ 0x14) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C28C);
    src_offset = sum0;
    if (branch)
    {
        if (model_clip_triangle(MODEL_CLIP_FT3_LIT, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering))
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    branch = snapshot.mac0 <= 0;
    rgbc_word1 = rgbc_word0 + 0x10000000;
    if ((~(rgbc_word0 ^ 0x10000000) & (rgbc_word0 ^ rgbc_word1) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C2A0);
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[0].xy.xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[1].xy.xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[2].xy.xy = snapshot.sxy[2];
    xport_gte_write_data(6, rgbc_word1);
    model_load_vector(n_base, model->n_count, vector_offset0, 0);
    psx_gte_snapshot(&snapshot);
    vectors[0].vx = snapshot.v0[0];
    vectors[0].vy = snapshot.v0[1];
    vectors[0].vz = snapshot.v0[2];
    gte_normal_color_col(&vectors[0], snapshot.rgbc);
    psx_gte_snapshot(&snapshot);
    poly_ft3->rgbc.rgbc = snapshot.rgb[2];
    goto average_prim_depth;
draw_line_f2:;
    line = (LINE_F2 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x10;
    if ((~(packet_offset ^ 0x10) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C2D8);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0xc;
    if ((~(src_offset ^ 0xc) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C2E0);
    src_offset = sum0;
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    line->p[0].xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    line->p[1].xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    ot_depth = (snapshot.sz[1] & 0xFFFF) >> 2;
    goto link_prim_and_prefetch;
draw_ft3_special:;
    poly_ft3 = (POLY_FT3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x20;
    if ((~(packet_offset ^ 0x20) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C2FC);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0x14;
    if ((~(src_offset ^ 0x14) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C304);
    src_offset = sum0;
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    branch = snapshot.mac0 <= 0;
    rgbc_word1 = rgbc_word0 + 0x8000000;
    if ((~(rgbc_word0 ^ 0x8000000) & (rgbc_word0 ^ rgbc_word1) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C318);
    if (branch)
        goto load_prim;
    xport_gte_write_data(6, rgbc_word1);
    model_load_vector(n_base, model->n_count, vector_offset0, 0);
    material_bits = ((const MODEL_SOURCE_TEXTURED *)prim)->material;
    psx_gte_snapshot(&snapshot);
    vectors[0].vx = snapshot.v0[0];
    vectors[0].vy = snapshot.v0[1];
    vectors[0].vz = snapshot.v0[2];
    gte_normal_color_col(&vectors[0], snapshot.rgbc);
    bits = material_bits & 0x3FFF;
    XASSERT(bits < model->material_count);
    XASSERT((bits < model->material_count) && (model->materials[bits] != NULL));
    tex = model->materials[bits];
    tex_attrs = tex->page | (uint32)tex->clut << 16;
    tex_attr0 = tex_attrs >> 16;
    tex_attr1 = tex_attrs | (material_bits & 0xC000) >> 9;
    poly_ft3->p[1].attr = tex_attr1;
    poly_ft3->p[0].attr = tex_attr0;
    base_uv = tex->uv.uv;
    uv3 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[0].uv;
    uv2 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[1].uv;
    uv0 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[2].uv;
    uv1 = uv3 + base_uv;
    if ((~(uv3 ^ base_uv) & (uv3 ^ uv1) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C374);
    uv3 = uv2 + base_uv;
    if ((~(uv2 ^ base_uv) & (uv2 ^ uv3) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C378);
    uv2 = uv0 + base_uv;
    if ((~(uv0 ^ base_uv) & (uv0 ^ uv2) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C37C);
    poly_ft3->p[0].uv.uv = uv1;
    poly_ft3->p[1].uv.uv = uv3;
    poly_ft3->p[2].uv.uv = uv2;
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[0].xy.xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[1].xy.xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[2].xy.xy = snapshot.sxy[2];
    psx_gte_snapshot(&snapshot);
    poly_ft3->rgbc.rgbc = snapshot.rgb[2];
    goto average_prim_depth;
draw_g3_special_alt:;
    poly_g3 = (POLY_G3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x1c;
    if ((~(packet_offset ^ 0x1c) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C3A4);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0x10;
    if ((~(src_offset ^ 0x10) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C3AC);
    src_offset = sum0;
    if (branch)
    {
        if (model_clip_triangle(MODEL_CLIP_G3, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering))
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    if (snapshot.mac0 <= 0)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    poly_g3->p[0].xy.xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_g3->p[1].xy.xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_g3->p[2].xy.xy = snapshot.sxy[2];
    goto average_prim_depth;
draw_g3_special:;
    poly_g3 = (POLY_G3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x1c;
    if ((~(packet_offset ^ 0x1c) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C3D8);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0x10;
    if ((~(src_offset ^ 0x10) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C3E0);
    src_offset = sum0;
    if (branch)
    {
        if (model_clip_triangle(MODEL_CLIP_G3_LIT, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering))
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    branch = snapshot.mac0 <= 0;
    rgbc_word1 = rgbc_word0 + 0x10000000;
    if ((~(rgbc_word0 ^ 0x10000000) & (rgbc_word0 ^ rgbc_word1) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C3F4);
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    AverageZ3(snapshot.sz[1], snapshot.sz[2], snapshot.sz[3]);
    xport_gte_write_data(6, rgbc_word1);
    memcpy(&packed_offsets0, &((const MODEL_SOURCE_MULTI_INDEX *)prim)->extra_idx[1], sizeof(uint32));
    vector_offset1 = packed_offsets0 >> 16;
    vector_offset2 = packed_offsets0 & 0xFFFF;
    model_load_vector(n_base, model->n_count, vector_offset0, 0);
    model_load_vector(n_base, model->n_count, vector_offset2, 2);
    model_load_vector(n_base, model->n_count, vector_offset1, 4);
    psx_gte_snapshot(&snapshot);
    ot_depth = snapshot.otz & 0xFFFF;
    psx_gte_snapshot(&snapshot);
    vectors[0].vx = snapshot.v0[0];
    vectors[0].vy = snapshot.v0[1];
    vectors[0].vz = snapshot.v0[2];
    vectors[1].vx = snapshot.v1[0];
    vectors[1].vy = snapshot.v1[1];
    vectors[1].vz = snapshot.v1[2];
    vectors[2].vx = snapshot.v2[0];
    vectors[2].vy = snapshot.v2[1];
    vectors[2].vz = snapshot.v2[2];
    gte_normal_color_col3(vectors, snapshot.rgbc, colors);
    shifted0 = ot_depth >> (ordering_shift & 31);
    shifted0 <<= 2;
    sum0 = shifted0 + ordering_base;
    if ((~(shifted0 ^ ordering_base) & (shifted0 ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C444);
    packet_link = gpu_packet_link((uintptr)poly_data);
    old_link = *video_ordering_slot(host_ordering, (sint32)sum0 / 4);
    *video_ordering_slot(host_ordering, (sint32)sum0 / 4) = packet_link;
    link_tag = old_link + 0x6000000;
    if ((~(old_link ^ 0x6000000) & (old_link ^ link_tag) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C45C);
    *tag = link_tag;
    psx_gte_snapshot(&snapshot);
    poly_g3->p[0].xy.xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_g3->p[1].xy.xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_g3->p[2].xy.xy = snapshot.sxy[2];
    psx_gte_snapshot(&snapshot);
    poly_g3->p[0].rgbc.rgbc = snapshot.rgb[0];
    psx_gte_snapshot(&snapshot);
    poly_g3->p[1].rgbc.rgbc = snapshot.rgb[1];
    psx_gte_snapshot(&snapshot);
    poly_g3->p[2].rgbc.rgbc = snapshot.rgb[2];
    goto load_prim;
draw_gt3_material_alt:;
    poly_gt3 = (POLY_GT3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x28;
    if ((~(packet_offset ^ 0x28) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C484);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0x18;
    if ((~(src_offset ^ 0x18) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C48C);
    src_offset = sum0;
    if (branch)
    {
        if (model_clip_triangle(MODEL_CLIP_GT3, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering))
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    if (snapshot.mac0 <= 0)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[0].xy.xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[1].xy.xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[2].xy.xy = snapshot.sxy[2];
    goto average_prim_depth;
draw_gt3_material_special:;
    poly_gt3 = (POLY_GT3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x28;
    if ((~(packet_offset ^ 0x28) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C4B8);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0x18;
    if ((~(src_offset ^ 0x18) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C4C0);
    src_offset = sum0;
    if (branch)
    {
        if (model_clip_triangle(MODEL_CLIP_GT3_LIT, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering))
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    branch = snapshot.mac0 <= 0;
    rgbc_word1 = rgbc_word0 + 0x10000000;
    if ((~(rgbc_word0 ^ 0x10000000) & (rgbc_word0 ^ rgbc_word1) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C4D4);
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    AverageZ3(snapshot.sz[1], snapshot.sz[2], snapshot.sz[3]);
    xport_gte_write_data(6, rgbc_word1);
    memcpy(&packed_offsets0, &((const MODEL_SOURCE_MULTI_INDEX *)prim)->extra_idx[1], sizeof(uint32));
    vector_offset1 = packed_offsets0 >> 16;
    vector_offset2 = packed_offsets0 & 0xFFFF;
    model_load_vector(n_base, model->n_count, vector_offset0, 0);
    model_load_vector(n_base, model->n_count, vector_offset2, 2);
    model_load_vector(n_base, model->n_count, vector_offset1, 4);
    psx_gte_snapshot(&snapshot);
    ot_depth = snapshot.otz & 0xFFFF;
    psx_gte_snapshot(&snapshot);
    vectors[0].vx = snapshot.v0[0];
    vectors[0].vy = snapshot.v0[1];
    vectors[0].vz = snapshot.v0[2];
    vectors[1].vx = snapshot.v1[0];
    vectors[1].vy = snapshot.v1[1];
    vectors[1].vz = snapshot.v1[2];
    vectors[2].vx = snapshot.v2[0];
    vectors[2].vy = snapshot.v2[1];
    vectors[2].vz = snapshot.v2[2];
    gte_normal_color_col3(vectors, snapshot.rgbc, colors);
    shifted0 = ot_depth >> (ordering_shift & 31);
    shifted0 <<= 2;
    sum0 = shifted0 + ordering_base;
    if ((~(shifted0 ^ ordering_base) & (shifted0 ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C524);
    packet_link = gpu_packet_link((uintptr)poly_data);
    old_link = *video_ordering_slot(host_ordering, (sint32)sum0 / 4);
    *video_ordering_slot(host_ordering, (sint32)sum0 / 4) = packet_link;
    link_tag = old_link + 0x9000000;
    if ((~(old_link ^ 0x9000000) & (old_link ^ link_tag) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C53C);
    *tag = link_tag;
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[0].xy.xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[1].xy.xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[2].xy.xy = snapshot.sxy[2];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[0].rgbc.rgbc = snapshot.rgb[0];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[1].rgbc.rgbc = snapshot.rgb[1];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[2].rgbc.rgbc = snapshot.rgb[2];
    goto load_prim;
queue_ft4_run:;
    operand0 = prim->argument.idx;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    shifted0 = operand0 << 2;
    sum0 = operand0 + shifted0;
    if ((~(operand0 ^ shifted0) & (operand0 ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C56C);
    shifted1 = sum0 << 3;
    sum0 = packet_offset + shifted1;
    if ((~(packet_offset ^ shifted1) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C574);
    packet_offset = sum0;
    sum0 = src_offset + shifted0;
    if ((~(src_offset ^ shifted0) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C578);
    src_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0xc;
    if ((~(src_offset ^ 0xc) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C580);
    src_offset = sum0;
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    z_depth = snapshot.sz[1] & 0xFFFF;
    psx_gte_snapshot(&snapshot);
    scr_xy = snapshot.sxy[0];
    shifted0 = z_depth >> 2;
    shifted0 >>= ordering_shift & 31;
    sum0 = shifted0 + 0xfffffff8;
    if ((~(shifted0 ^ 0xfffffff8) & (shifted0 ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C594);
    shifted0 = sum0 << 2;
    sum0 = ordering_base + shifted0;
    if ((~(ordering_base ^ shifted0) & (ordering_base ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C5A0);
    flare_enqueue(scr_xy, video_ordering_slot(host_ordering, (sint32)sum0 / 4), prim, (POLY_FT4 *)poly_data);
    if (0 >= 0)
        goto reload_vector_streams;
draw_gt3_special_alt:;
    poly_gt3 = (POLY_GT3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x28;
    if ((~(packet_offset ^ 0x28) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C5B0);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0x18;
    if ((~(src_offset ^ 0x18) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C5B8);
    src_offset = sum0;
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    material_bits = ((const MODEL_SOURCE_MULTI_TEXTURED *)prim)->material;
    bits = material_bits & 0x3FFF;
    if (snapshot.mac0 <= 0)
        goto load_prim;
    XASSERT(bits < model->material_count);
    XASSERT((bits < model->material_count) && (model->materials[bits] != NULL));
    tex = model->materials[bits];
    tex_attrs = tex->page | (uint32)tex->clut << 16;
    tex_attr0 = tex_attrs >> 16;
    tex_attr1 = tex_attrs | (material_bits & 0xC000) >> 9;
    poly_gt3->p[1].attr = tex_attr1;
    poly_gt3->p[0].attr = tex_attr0;
    base_uv = tex->uv.uv;
    uv3 = ((const MODEL_SOURCE_MULTI_TEXTURED *)prim)->uv[0].uv;
    uv2 = ((const MODEL_SOURCE_MULTI_TEXTURED *)prim)->uv[1].uv;
    uv0 = ((const MODEL_SOURCE_MULTI_TEXTURED *)prim)->uv[2].uv;
    uv1 = uv3 + base_uv;
    if ((~(uv3 ^ base_uv) & (uv3 ^ uv1) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C608);
    uv3 = uv2 + base_uv;
    if ((~(uv2 ^ base_uv) & (uv2 ^ uv3) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C60C);
    uv2 = uv0 + base_uv;
    if ((~(uv0 ^ base_uv) & (uv0 ^ uv2) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C610);
    poly_gt3->p[0].uv.uv = uv1;
    poly_gt3->p[1].uv.uv = uv3;
    poly_gt3->p[2].uv.uv = uv2;
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[0].xy.xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[1].xy.xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[2].xy.xy = snapshot.sxy[2];
    goto average_prim_depth;
draw_gt3_special:;
    poly_gt3 = (POLY_GT3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x28;
    if ((~(packet_offset ^ 0x28) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C634);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0x18;
    if ((~(src_offset ^ 0x18) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C63C);
    src_offset = sum0;
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    branch = snapshot.mac0 <= 0;
    rgbc_word1 = rgbc_word0 + 0x8000000;
    if ((~(rgbc_word0 ^ 0x8000000) & (rgbc_word0 ^ rgbc_word1) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C650);
    if (branch)
        goto load_prim;
    xport_gte_write_data(6, rgbc_word1);
    memcpy(&packed_offsets0, &((const MODEL_SOURCE_MULTI_INDEX *)prim)->extra_idx[1], sizeof(uint32));
    vector_offset1 = packed_offsets0 >> 16;
    vector_offset2 = packed_offsets0 & 0xFFFF;
    model_load_vector(n_base, model->n_count, vector_offset0, 0);
    model_load_vector(n_base, model->n_count, vector_offset2, 2);
    model_load_vector(n_base, model->n_count, vector_offset1, 4);
    material_bits = ((const MODEL_SOURCE_MULTI_TEXTURED *)prim)->material;
    psx_gte_snapshot(&snapshot);
    vectors[0].vx = snapshot.v0[0];
    vectors[0].vy = snapshot.v0[1];
    vectors[0].vz = snapshot.v0[2];
    vectors[1].vx = snapshot.v1[0];
    vectors[1].vy = snapshot.v1[1];
    vectors[1].vz = snapshot.v1[2];
    vectors[2].vx = snapshot.v2[0];
    vectors[2].vy = snapshot.v2[1];
    vectors[2].vz = snapshot.v2[2];
    gte_normal_color_col3(vectors, snapshot.rgbc, colors);
    bits = material_bits & 0x3FFF;
    XASSERT(bits < model->material_count);
    XASSERT((bits < model->material_count) && (model->materials[bits] != NULL));
    tex = model->materials[bits];
    tex_attrs = tex->page | (uint32)tex->clut << 16;
    tex_attr0 = tex_attrs >> 16;
    tex_attr1 = tex_attrs | (material_bits & 0xC000) >> 9;
    poly_gt3->p[1].attr = tex_attr1;
    poly_gt3->p[0].attr = tex_attr0;
    base_uv = tex->uv.uv;
    uv3 = ((const MODEL_SOURCE_MULTI_TEXTURED *)prim)->uv[0].uv;
    uv2 = ((const MODEL_SOURCE_MULTI_TEXTURED *)prim)->uv[1].uv;
    uv0 = ((const MODEL_SOURCE_MULTI_TEXTURED *)prim)->uv[2].uv;
    uv1 = uv3 + base_uv;
    if ((~(uv3 ^ base_uv) & (uv3 ^ uv1) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C6D0);
    uv3 = uv2 + base_uv;
    if ((~(uv2 ^ base_uv) & (uv2 ^ uv3) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C6D4);
    uv2 = uv0 + base_uv;
    if ((~(uv0 ^ base_uv) & (uv0 ^ uv2) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C6D8);
    poly_gt3->p[0].uv.uv = uv1;
    poly_gt3->p[1].uv.uv = uv3;
    poly_gt3->p[2].uv.uv = uv2;
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[0].xy.xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[1].xy.xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[2].xy.xy = snapshot.sxy[2];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[0].rgbc.rgbc = snapshot.rgb[0];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[1].rgbc.rgbc = snapshot.rgb[1];
    psx_gte_snapshot(&snapshot);
    poly_gt3->p[2].rgbc.rgbc = snapshot.rgb[2];
    goto average_prim_depth;
draw_ft3_height:;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x20;
    if ((~(packet_offset ^ 0x20) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C720);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0x14;
    if ((~(src_offset ^ 0x14) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C728);
    src_offset = sum0;
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    if (snapshot.mac0 <= 0)
        goto load_prim;
    poly_ft3 = (POLY_FT3 *)poly_data;
    model_load_vector(vertex_base, model->vertex_count, ((sint16)prim->vertex[0]), 0);
    xport_gte_mvmva(0x480012);
    vector_offset0 = prim->argument.idx;
    mac_x0 = xport_gte_read_data(25);
    mac_y0 = xport_gte_read_data(26);
    mac_z0 = xport_gte_read_data(27);
    model_load_vector(n_base, model->n_count, vector_offset0, 0);
    xport_gte_mvmva(0x486012);
    product0 = xport_gte_read_data(25) * mac_x0;
    sum0 = product0 + xport_gte_read_data(26) * mac_y0;
    product0 = xport_gte_read_data(27) * mac_z0;
    sum0 += product0;
    shifted0 = (sint32)sum0 >> 11;
    sum2 = mac_x0 + ((sint32)(shifted0 * xport_gte_read_data(25)) >> 12);
    sum0 = mac_y0 + ((sint32)(shifted0 * xport_gte_read_data(26)) >> 12);
    shifted0 = (sint32)(shifted0 * xport_gte_read_data(27)) >> 12;
    sum1 = mac_z0 + shifted0;
    model_load_vector(vertex_base, model->vertex_count, ((sint16)prim->vertex[1]), 0);
    sum3 = sum2;
    if ((sint32)sum2 >= 0)
        goto height_uv0_u_depth;
    difference = 0 - sum3;
    if (((0 ^ sum3) & (0 ^ difference) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C828);
    sum3 = difference;
height_uv0_u_depth:;
    xport_gte_mvmva(0x480012);
    sum4 = sum1;
    if ((sint32)sum1 >= 0)
        goto height_uv0_u_test;
    difference = 0 - sum4;
    if (((0 ^ sum4) & (0 ^ difference) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C838);
    sum4 = difference;
height_uv0_u_test:;
    operand0 = (sint32)sum3 < (sint32)sum4;
    shifted0 = sum1 << 7;
    if (operand0 != 0)
        goto height_uv0_u_divide;
    if (sum2 == 0)
        component = (sint32)shifted0 < 0 ? 1 : 0xFFFFFFFF;
    else if (shifted0 == 0x80000000 && sum2 == 0xFFFFFFFF)
        component = 0x80000000;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum2);
    goto height_uv0_u_apply;
height_uv0_u_divide:;
    shifted0 = sum2 << 7;
    if (sum1 == 0)
        component = (sint32)shifted0 < 0 ? 1 : 0xFFFFFFFF;
    else if (shifted0 == 0x80000000 && sum1 == 0xFFFFFFFF)
        component = 0x80000000;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum1);
height_uv0_u_apply:;
    u = component + 0x80;
    if ((~(component ^ 0x80) & (component ^ u) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C85C);
    poly_ft3->p[0].uv.u = u;
    sum2 = sum0;
    if ((sint32)sum0 >= 0)
        goto height_uv0_v_depth;
    difference = 0 - sum2;
    if (((0 ^ sum2) & (0 ^ difference) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C86C);
    sum2 = difference;
height_uv0_v_depth:;
    sum3 = sum1;
    if ((sint32)sum1 >= 0)
        goto height_uv0_v_test;
    difference = 0 - sum3;
    if (((0 ^ sum3) & (0 ^ difference) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C878);
    sum3 = difference;
height_uv0_v_test:;
    operand0 = (sint32)sum2 < (sint32)sum3;
    shifted0 = sum1 << 7;
    if (operand0 != 0)
        goto height_uv0_v_divide;
    if (sum0 == 0)
        component = (sint32)shifted0 < 0 ? 1 : 0xFFFFFFFF;
    else if (shifted0 == 0x80000000 && sum0 == 0xFFFFFFFF)
        component = 0x80000000;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum0);
    goto height_uv0_v_scale;
height_uv0_v_divide:;
    shifted0 = sum0 << 7;
    if (sum1 == 0)
        component = (sint32)shifted0 < 0 ? 1 : 0xFFFFFFFF;
    else if (shifted0 == 0x80000000 && sum1 == 0xFFFFFFFF)
        component = 0x80000000;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum1);
height_uv0_v_scale:;
    tex_v_bits = ((const MODEL_SOURCE_HEIGHT *)prim)->base_v | ((const MODEL_SOURCE_HEIGHT *)prim)->height << 8;
    shifted0 = tex_v_bits >> 8;
    operand0 = shifted0 - component;
    if (((shifted0 ^ component) & (shifted0 ^ operand0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C8A4);
    bits = tex_v_bits & 0x00FF;
    if ((sint32)operand0 >= 0)
        goto height_uv0_v_apply;
    operand0 = 0;
height_uv0_v_apply:;
    v = operand0 + bits;
    if ((~(operand0 ^ bits) & (operand0 ^ v) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C8B4);
    poly_ft3->p[0].uv.v = v;
    vector_offset0 = ((const MODEL_SOURCE_MULTI_INDEX *)prim)->extra_idx[1];
    mac_x0 = xport_gte_read_data(25);
    mac_y0 = xport_gte_read_data(26);
    mac_z0 = xport_gte_read_data(27);
    model_load_vector(n_base, model->n_count, vector_offset0, 0);
    xport_gte_mvmva(0x486012);
    product0 = xport_gte_read_data(25) * mac_x0;
    sum0 = product0 + xport_gte_read_data(26) * mac_y0;
    product0 = xport_gte_read_data(27) * mac_z0;
    sum0 += product0;
    shifted0 = (sint32)sum0 >> 11;
    sum2 = mac_x0 + ((sint32)(shifted0 * xport_gte_read_data(25)) >> 12);
    sum0 = mac_y0 + ((sint32)(shifted0 * xport_gte_read_data(26)) >> 12);
    shifted0 = (sint32)(shifted0 * xport_gte_read_data(27)) >> 12;
    sum1 = mac_z0 + shifted0;
    model_load_vector(vertex_base, model->vertex_count, ((sint16)prim->vertex[2]), 0);
    sum3 = sum2;
    if ((sint32)sum2 >= 0)
        goto height_uv1_u_depth;
    difference = 0 - sum3;
    if (((0 ^ sum3) & (0 ^ difference) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C984);
    sum3 = difference;
height_uv1_u_depth:;
    xport_gte_mvmva(0x480012);
    sum4 = sum1;
    if ((sint32)sum1 >= 0)
        goto height_uv1_u_test;
    difference = 0 - sum4;
    if (((0 ^ sum4) & (0 ^ difference) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C994);
    sum4 = difference;
height_uv1_u_test:;
    operand0 = (sint32)sum3 < (sint32)sum4;
    shifted0 = sum1 << 7;
    if (operand0 != 0)
        goto height_uv1_u_divide;
    if (sum2 == 0)
        component = (sint32)shifted0 < 0 ? 1 : 0xFFFFFFFF;
    else if (shifted0 == 0x80000000 && sum2 == 0xFFFFFFFF)
        component = 0x80000000;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum2);
    goto height_uv1_u_apply;
height_uv1_u_divide:;
    shifted0 = sum2 << 7;
    if (sum1 == 0)
        component = (sint32)shifted0 < 0 ? 1 : 0xFFFFFFFF;
    else if (shifted0 == 0x80000000 && sum1 == 0xFFFFFFFF)
        component = 0x80000000;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum1);
height_uv1_u_apply:;
    u = component + 0x80;
    if ((~(component ^ 0x80) & (component ^ u) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C9B8);
    poly_ft3->p[1].uv.u = u;
    sum2 = sum0;
    if ((sint32)sum0 >= 0)
        goto height_uv1_v_depth;
    difference = 0 - sum2;
    if (((0 ^ sum2) & (0 ^ difference) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C9C8);
    sum2 = difference;
height_uv1_v_depth:;
    sum3 = sum1;
    if ((sint32)sum1 >= 0)
        goto height_uv1_v_test;
    difference = 0 - sum3;
    if (((0 ^ sum3) & (0 ^ difference) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001C9D4);
    sum3 = difference;
height_uv1_v_test:;
    operand0 = (sint32)sum2 < (sint32)sum3;
    shifted0 = sum1 << 7;
    if (operand0 != 0)
        goto height_uv1_v_divide;
    if (sum0 == 0)
        component = (sint32)shifted0 < 0 ? 1 : 0xFFFFFFFF;
    else if (shifted0 == 0x80000000 && sum0 == 0xFFFFFFFF)
        component = 0x80000000;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum0);
    goto height_uv1_v_scale;
height_uv1_v_divide:;
    shifted0 = sum0 << 7;
    if (sum1 == 0)
        component = (sint32)shifted0 < 0 ? 1 : 0xFFFFFFFF;
    else if (shifted0 == 0x80000000 && sum1 == 0xFFFFFFFF)
        component = 0x80000000;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum1);
height_uv1_v_scale:;
    tex_v_bits = ((const MODEL_SOURCE_HEIGHT *)prim)->base_v | ((const MODEL_SOURCE_HEIGHT *)prim)->height << 8;
    shifted0 = tex_v_bits >> 8;
    operand0 = shifted0 - component;
    if (((shifted0 ^ component) & (shifted0 ^ operand0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CA00);
    bits = tex_v_bits & 0x00FF;
    if ((sint32)operand0 >= 0)
        goto height_uv1_v_apply;
    operand0 = 0;
height_uv1_v_apply:;
    v = operand0 + bits;
    if ((~(operand0 ^ bits) & (operand0 ^ v) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CA10);
    poly_ft3->p[1].uv.v = v;
    vector_offset0 = ((const MODEL_SOURCE_MULTI_INDEX *)prim)->extra_idx[2];
    mac_x0 = xport_gte_read_data(25);
    mac_y0 = xport_gte_read_data(26);
    mac_z0 = xport_gte_read_data(27);
    model_load_vector(n_base, model->n_count, vector_offset0, 0);
    xport_gte_mvmva(0x486012);
    product0 = xport_gte_read_data(25) * mac_x0;
    sum0 = product0 + xport_gte_read_data(26) * mac_y0;
    product0 = xport_gte_read_data(27) * mac_z0;
    sum0 += product0;
    shifted0 = (sint32)sum0 >> 11;
    sum2 = mac_x0 + ((sint32)(shifted0 * xport_gte_read_data(25)) >> 12);
    sum0 = mac_y0 + ((sint32)(shifted0 * xport_gte_read_data(26)) >> 12);
    shifted0 = (sint32)(shifted0 * xport_gte_read_data(27)) >> 12;
    sum1 = mac_z0 + shifted0;
    sum3 = sum2;
    if ((sint32)sum2 >= 0)
        goto height_uv2_u_depth;
    difference = 0 - sum3;
    if (((0 ^ sum3) & (0 ^ difference) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CACC);
    sum3 = difference;
height_uv2_u_depth:;
    sum4 = sum1;
    if ((sint32)sum1 >= 0)
        goto height_uv2_u_test;
    difference = 0 - sum4;
    if (((0 ^ sum4) & (0 ^ difference) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CAD8);
    sum4 = difference;
height_uv2_u_test:;
    operand0 = (sint32)sum3 < (sint32)sum4;
    shifted0 = sum1 << 7;
    if (operand0 != 0)
        goto height_uv2_u_divide;
    if (sum2 == 0)
        component = (sint32)shifted0 < 0 ? 1 : 0xFFFFFFFF;
    else if (shifted0 == 0x80000000 && sum2 == 0xFFFFFFFF)
        component = 0x80000000;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum2);
    goto height_uv2_u_apply;
height_uv2_u_divide:;
    shifted0 = sum2 << 7;
    if (sum1 == 0)
        component = (sint32)shifted0 < 0 ? 1 : 0xFFFFFFFF;
    else if (shifted0 == 0x80000000 && sum1 == 0xFFFFFFFF)
        component = 0x80000000;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum1);
height_uv2_u_apply:;
    u = component + 0x80;
    if ((~(component ^ 0x80) & (component ^ u) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CAFC);
    poly_ft3->p[2].uv.u = u;
    sum2 = sum0;
    if ((sint32)sum0 >= 0)
        goto height_uv2_v_depth;
    difference = 0 - sum2;
    if (((0 ^ sum2) & (0 ^ difference) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CB0C);
    sum2 = difference;
height_uv2_v_depth:;
    sum3 = sum1;
    if ((sint32)sum1 >= 0)
        goto height_uv2_v_test;
    difference = 0 - sum3;
    if (((0 ^ sum3) & (0 ^ difference) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CB18);
    sum3 = difference;
height_uv2_v_test:;
    operand0 = (sint32)sum2 < (sint32)sum3;
    shifted0 = sum1 << 7;
    if (operand0 != 0)
        goto height_uv2_v_divide;
    if (sum0 == 0)
        component = (sint32)shifted0 < 0 ? 1 : 0xFFFFFFFF;
    else if (shifted0 == 0x80000000 && sum0 == 0xFFFFFFFF)
        component = 0x80000000;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum0);
    goto height_uv2_v_scale;
height_uv2_v_divide:;
    shifted0 = sum0 << 7;
    if (sum1 == 0)
        component = (sint32)shifted0 < 0 ? 1 : 0xFFFFFFFF;
    else if (shifted0 == 0x80000000 && sum1 == 0xFFFFFFFF)
        component = 0x80000000;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum1);
height_uv2_v_scale:;
    tex_v_bits = ((const MODEL_SOURCE_HEIGHT *)prim)->base_v | ((const MODEL_SOURCE_HEIGHT *)prim)->height << 8;
    shifted0 = tex_v_bits >> 8;
    operand0 = shifted0 - component;
    if (((shifted0 ^ component) & (shifted0 ^ operand0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CB44);
    bits = tex_v_bits & 0x00FF;
    if ((sint32)operand0 >= 0)
        goto height_uv2_v_apply;
    operand0 = 0;
height_uv2_v_apply:;
    poly_ft3 = (POLY_FT3 *)poly_data;
    v = operand0 + bits;
    if ((~(operand0 ^ bits) & (operand0 ^ v) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CB54);
    poly_ft3->p[2].uv.v = v;
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[0].xy.xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[1].xy.xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[2].xy.xy = snapshot.sxy[2];
    goto average_prim_depth;
draw_ft3_uv:;
    poly_ft3 = (POLY_FT3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x20;
    if ((~(packet_offset ^ 0x20) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CB90);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0x14;
    if ((~(src_offset ^ 0x14) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CB98);
    src_offset = sum0;
    if (branch)
    {
        if (model_clip_triangle(MODEL_CLIP_FT3, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering))
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    if (snapshot.mac0 <= 0)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[0].xy.xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[1].xy.xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[2].xy.xy = snapshot.sxy[2];
    goto average_prim_depth;
draw_ft3:;
    poly_ft3 = (POLY_FT3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x20;
    if ((~(packet_offset ^ 0x20) & (packet_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CBDC);
    packet_offset = sum0;
    branch = gte_flags < 0;
    sum0 = src_offset + 0x14;
    if ((~(src_offset ^ 0x14) & (src_offset ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CBE4);
    src_offset = sum0;
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    if (snapshot.mac0 <= 0)
        goto load_prim;
    poly_ft3 = (POLY_FT3 *)poly_data;
    material_bits = ((const MODEL_SOURCE_TEXTURED *)prim)->material;
    bits = material_bits & 0x3FFF;
    XASSERT(bits < model->material_count);
    XASSERT((bits < model->material_count) && (model->materials[bits] != NULL));
    tex = model->materials[bits];
    tex_attrs = tex->page | (uint32)tex->clut << 16;
    tex_attr0 = tex_attrs >> 16;
    tex_attr1 = tex_attrs | (material_bits & 0xC000) >> 9;
    poly_ft3->p[1].attr = tex_attr1;
    poly_ft3->p[0].attr = tex_attr0;
    base_uv = tex->uv.uv;
    uv3 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[0].uv;
    uv2 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[1].uv;
    uv0 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[2].uv;
    uv1 = uv3 + base_uv;
    if ((~(uv3 ^ base_uv) & (uv3 ^ uv1) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CC40);
    uv3 = uv2 + base_uv;
    if ((~(uv2 ^ base_uv) & (uv2 ^ uv3) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CC44);
    uv2 = uv0 + base_uv;
    if ((~(uv0 ^ base_uv) & (uv0 ^ uv2) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CC48);
    poly_ft3->p[0].uv.uv = uv1;
    poly_ft3->p[1].uv.uv = uv3;
    poly_ft3->p[2].uv.uv = uv2;
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[0].xy.xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[1].xy.xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[2].xy.xy = snapshot.sxy[2];
average_prim_depth:;
    psx_gte_snapshot(&snapshot);
    AverageZ3(snapshot.sz[1], snapshot.sz[2], snapshot.sz[3]);
    psx_gte_snapshot(&snapshot);
    ot_depth = snapshot.otz & 0xFFFF;
link_prim_and_prefetch:;
    rgbc_word0 = ot_depth >> (ordering_shift & 31);
    if (remaining_count == 0)
        goto link_last_prim;
    shifted0 = rgbc_word0 << 2;
    sum0 = ordering_base + shifted0;
    if ((~(ordering_base ^ shifted0) & (ordering_base ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CC80);
    next_prim = model_src_at(model, src_offset);
    memcpy(&packed_offsets0, next_prim->vertex, sizeof(uint32));
    memcpy(&packed_offsets1, &next_prim->vertex[2], sizeof(uint32));
    vector_offset1 = packed_offsets0 >> 16;
    vector_offset0 = packed_offsets1 >> 16;
    vector_offset3 = packed_offsets1 & 0xFFFF;
    model_load_vector(vertex_base, model->vertex_count, packed_offsets0 & 0xFFFF, 0);
    model_load_vector(vertex_base, model->vertex_count, vector_offset1, 2);
    model_load_vector(vertex_base, model->vertex_count, vector_offset3, 4);
    rgbc_word0 = next_prim->color.rgbc;
    sum1 = remaining_count + 0xffffffff;
    if ((~(remaining_count ^ 0xffffffff) & (remaining_count ^ sum1) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CCC4);
    remaining_count = sum1;
    xport_gte_execute(0x280030);
    operand0 = *tag;
    old_link = *video_ordering_slot(host_ordering, (sint32)sum0 / 4);
    shifted0 = operand0 >> 24;
    shifted0 <<= 24;
    link_tag = shifted0 | old_link;
    *tag = link_tag;
    packet_link = gpu_packet_link((uintptr)poly_data);
    *video_ordering_slot(host_ordering, (sint32)sum0 / 4) = packet_link;
    prim = next_prim;
    src_step = model_prim_formats[rgbc_word0 >> 26 & 15].src_size;
    packet_step = model_prim_formats[rgbc_word0 >> 26 & 15].packet_size;
    if ((rgbc_word0 >> 26 & 15) == 10)
    {
        src_step += prim->argument.run_count * 4;
        packet_step += prim->argument.run_count * 40;
    }
    XASSERT(((src_step <= model->prim_bytes - src_offset) && (packet_offset <= model->packet_capacity)) && (packet_step <= model->packet_capacity - packet_offset));
    poly_data = packet_data + packet_offset;
    tag = (uint32 *)poly_data;
    poly_f3 = (POLY_F3 *)poly_data;
    switch (rgbc_word0 >> 26 & 15)
    {
        case MODEL_BUILD_F3:
            goto draw_f3;
        case MODEL_BUILD_GT3_MATERIAL:
            goto draw_gt3_material;
        case MODEL_BUILD_G3:
            goto draw_g3;
        case MODEL_BUILD_GT3:
            goto draw_gt3;
        case MODEL_BUILD_F3_SPECIAL:
            if (alternate_draw != 0)
                goto draw_f3;
            goto draw_f3_special;
        case MODEL_BUILD_FT3_MATERIAL_SPECIAL:
            if (alternate_draw != 0)
                goto draw_ft3_uv;
            goto draw_ft3_material_special;
        case MODEL_BUILD_LINE_F2:
            goto draw_line_f2;
        case MODEL_BUILD_FT3_SPECIAL:
            if (alternate_draw != 0)
                goto draw_ft3;
            goto draw_ft3_special;
        case MODEL_BUILD_G3_SPECIAL:
            if (alternate_draw != 0)
                goto draw_g3_special_alt;
            goto draw_g3_special;
        case MODEL_BUILD_GT3_MATERIAL_SPECIAL:
            if (alternate_draw != 0)
                goto draw_gt3_material_alt;
            goto draw_gt3_material_special;
        case MODEL_BUILD_FT4_RUN:
            goto queue_ft4_run;
        case MODEL_BUILD_GT3_SPECIAL:
            if (alternate_draw != 0)
                goto draw_gt3_special_alt;
            goto draw_gt3_special;
        case MODEL_BUILD_FT3_HEIGHT:
            goto draw_ft3_height;
        case MODEL_BUILD_FT3_UV:
            goto draw_ft3_uv;
        case MODEL_BUILD_NONE:
            goto finish_draw;
        case MODEL_BUILD_FT3:
            goto draw_ft3;
    }
link_last_prim:;
    shifted0 = rgbc_word0 << 2;
    sum0 = ordering_base + shifted0;
    if ((~(ordering_base ^ shifted0) & (ordering_base ^ sum0) & 0x80000000) != 0)
        xport_mips_overflow_exception(0x8001CD10);
    operand0 = *tag;
    old_link = *video_ordering_slot(host_ordering, (sint32)sum0 / 4);
    shifted0 = operand0 >> 24;
    shifted0 <<= 24;
    link_tag = shifted0 | old_link;
    *tag = link_tag;
    packet_link = gpu_packet_link((uintptr)poly_data);
    *video_ordering_slot(host_ordering, (sint32)sum0 / 4) = packet_link;
finish_draw:;
    return;
}

void model_draw(MODEL *model, const MATRIX *matrix, uint32 *ordering)
{
    FUNCTION_MARKER(0x8001BE5C, "SLUS_005.10");
    XASSERT(ordering != NULL);

    model_draw_packets(model, matrix, ordering);
}

void model_destroy(MODEL *model)
{
    uint32 idx;
    uint8 *packets;
    FUNCTION_MARKER(0x8001BDDC, "SLUS_005.10");
    if (model == NULL)
        return;
    hd_model_detach(model);
    idx = video_state.ot_buffer_idx;
    XASSERT(idx < 2u);
    packets = model->packets[idx];
    if (packets != NULL)
        video_defer_packets(packets);
    idx = video_state.ot_buffer_idx;
    XASSERT(idx < 2u);
    packets = model->packets[1 - idx];
    if (packets != NULL)
        gpu_packet_free(packets);
    free(model->materials);
    free(model);
}

MODEL *model_create_from_table(RESOURCE *res, uint32 idx)
{
    const OBJECT_TEMPLATE *desc;
    FUNCTION_MARKER(0x8001BDA0, "SLUS_005.10");
    idx &= 0xFFFF;
    XASSERT(idx < res->template_count);
    desc = &res->templates[idx];
    return model_create(res, desc->model & 0x7FF);
}

GROUND_MODEL *ground_model_create(MODEL *model, sint32 x, sint32 z)
{
    GROUND_MODEL *ground;
    FUNCTION_MARKER(0x8003E254, "SLUS_005.10");
    ground = malloc(sizeof(*ground));
    XASSERT(ground != NULL);

    ground->model = model;
    ground->hd = NULL;
    ground->scale_x = x / 16;
    ground->scale_z = z / 16;
    return ground;
}

void ground_model_destroy(GROUND_MODEL *ground)
{
    FUNCTION_MARKER(0x8003E2C4, "SLUS_005.10");
    if (ground != NULL)
    {
        hd_ground_detach(ground);
        model_destroy(ground->model);
        free(ground);
    }
}

void ground_model_draw(GROUND_MODEL *ground)
{
    MATRIX matrix;
    FUNCTION_MARKER(0x8003E520, "SLUS_005.10");
    CompMatrixLV(&camera_view.view, &ground->matrix, &matrix);
    model_draw(ground->model, &matrix, video_state.ordering);
}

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
    n = ns + offset / 8;
    memcpy(&word, n, sizeof(word));
    xport_gte_write_data(idx * 2, word);
    memcpy(&word, (const uint8 *)n + 4, sizeof(word));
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
            XASSERT(0);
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
            packed = ((const MODEL_SOURCE_MULTI_INDEX *)prim)->extra_idx[1] | (uint32)((const MODEL_SOURCE_MULTI_INDEX *)prim)->extra_idx[2] << 16;
            geometry_offset1 = packed & 0xFFFF;
            geometry_offset2 = packed >> 16;
            model_clip_load_n(ns, n_count, n_offset, 0);
            model_clip_load_n(ns, n_count, geometry_offset1, 1);
            model_clip_load_n(ns, n_count, geometry_offset2, 2);
            xport_gte_execute(0x118043F);
        }
        else
        {
            model_clip_load_n(ns, n_count, n_offset, 0);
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
    v = vertices + geometry_offset0 / 8;
    memcpy(&a, v, sizeof(a));
    memcpy(&b, (const uint8 *)v + 4, sizeof(b));
    memcpy(&clip_vertex[0].position, &a, sizeof(a));
    memcpy((uint8 *)&clip_vertex[0].position + 4, &b, sizeof(b));
    v = vertices + geometry_offset1 / 8;
    memcpy(&a, v, sizeof(a));
    memcpy(&b, (const uint8 *)v + 4, sizeof(b));
    memcpy(&clip_vertex[1].position, &a, sizeof(a));
    memcpy((uint8 *)&clip_vertex[1].position + 4, &b, sizeof(b));
    v = vertices + geometry_offset2 / 8;
    memcpy(&a, v, sizeof(a));
    memcpy(&b, (const uint8 *)v + 4, sizeof(b));
    memcpy(&clip_vertex[2].position, &a, sizeof(a));
    memcpy((uint8 *)&clip_vertex[2].position + 4, &b, sizeof(b));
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
    XASSERT((clip_packets.cursor != NULL) && (clip_packets.end != NULL));
    budget = kind == 0 ? 0x280 : kind == 1 ? 0x400 : kind == 2 ? 0x380 : 0x500;
    if ((uint32)(clip_packets.end - clip_packets.cursor) < budget / sizeof(uint32))
        return 1;
    native_work = clip_packets.cursor;
    native_slot = host_ordering != NULL ? video_ordering_slot(host_ordering, slot / 4) : NULL;
    next = RCpolyNative(native_work, &clip_input, clip_vertex, clip_nodes, 2, native_slot, (RCPOLY_KIND)kind);
    begin = (uintptr)native_work;
    end = (uintptr)next;
    XASSERT(((end >= begin) && (end - begin <= budget)) && (((end - begin) & 3) == 0));
    clip_packets.cursor = next;
    return 1;
}

uint32 model_draw_prepare(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x8001D370, "SLUS_005.10");
    idx = video_state.ot_buffer_idx;
    XASSERT(idx < MODEL_CLIP_BUFFER_COUNT);
    if (!clip_packets.registered)
    {
        if (!gpu_register_packet_range(clip_packets.packets, sizeof(clip_packets.packets)))
            XASSERT(0 && "Cannot register clipped model packets");
        clip_packets.registered = 1;
    }
    clip_packets.cursor = clip_packets.packets[idx];
    clip_packets.end = clip_packets.cursor + MODEL_CLIP_PACKET_WORD_COUNT;
    SetColorMatrix(&lighting.color);
    SetBackColor(64, 64, 64);
    return SetFogNearFar(2048, 8192, camera_view.proj);
}
