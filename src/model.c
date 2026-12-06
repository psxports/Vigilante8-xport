#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "psx_gpu.h"

MODEL *model_create(RESOURCE *resource, uint32 idx)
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
    uint32 branch_taken;
    FUNCTION_MARKER(0x8001B49Cu, "SLUS_005.10");
    idx &= 0xFFFFu;
    if (idx >= resource->model_count)
        game_fatal("Invalid model index");
    view = &resource->models[idx];
    part = view->rec;
    src_end = resource->bin.data + resource->bin.bytes;
    model = calloc(1, sizeof(*model));
    if (model == NULL)
        game_fatal("Cannot allocate model");
    model->material_count = part->material_slots;
    model->materials = calloc(model->material_count, sizeof(*model->materials));
    if (model->material_count != 0 && model->materials == NULL)
        game_fatal("Cannot allocate model materials");
    other = part->material_slots;
    byte_count = 0u;
    loop_idx = 0u;
    special = 0u;
    branch_taken = (other == 0u);
    if (branch_taken != 0u)
        goto block_8001B548;
block_8001B51C:
    argument1 = 0u;
    model->materials[loop_idx] = resource_get_tex(resource, argument1);
    tmp = loop_idx;
    val = part->material_slots;
    tmp = tmp + 0x00000001u;
    val = (sint32)tmp < (sint32)val;
    branch_taken = (val != 0u);
    loop_idx = tmp;
    if (branch_taken != 0u)
        goto block_8001B51C;
block_8001B548:
    other = part->prim_count;
    loop_idx = 0u;
    prim_cursor = (uint8 *)view->prims;
    branch_taken = (other == 0u);
    argument3 = 0x0000000Au;
    if (branch_taken != 0u)
        goto block_8001B5C8;
    argument1 = other;
block_8001B568:
    if ((uintptr)prim_cursor & 3u || (uint32)(src_end - prim_cursor) < sizeof(*prim))
        game_fatal("Invalid model primitive span");
    prim = (MODEL_SOURCE_PRIM *)(prim_cursor);
    val = prim->color.code;
    val = val >> 2;
    argument0 = val & 0x0000000Fu;
    branch_taken = (argument0 != argument3);
    val = argument0 << 2;
    if (branch_taken != 0u)
        goto block_8001B5A0;
    val = prim->argument.run_count;
    other = val << 2;
    if (other > (uint32)(src_end - prim_cursor) - sizeof(*prim))
        game_fatal("Invalid model run span");
    val = other + val;
    val = val << 3;
    if (val > 0xFFFFFFFFu - byte_count)
        game_fatal("Model packet size overflow");
    byte_count = byte_count + val;
    prim_cursor = prim_cursor + other;
    val = argument0 << 2;
block_8001B5A0:
    other = model_prim_formats[val >> 2].packet_size;
    tmp = loop_idx;
    val = model_prim_formats[val >> 2].src_size;
    tmp = tmp + 0x00000001u;
    if (other > 0xFFFFFFFFu - byte_count || val > (uint32)(src_end - prim_cursor))
        game_fatal("Invalid model packet size");
    byte_count = byte_count + other;
    prim_cursor = prim_cursor + val;
    val = (sint32)tmp < (sint32)argument1;
    branch_taken = (val != 0u);
    loop_idx = tmp;
    if (branch_taken != 0u)
        goto block_8001B568;
block_8001B5C8:
    model->flags = 0u;
    model->packet_bytes = byte_count;
    model->vertex_count = part->vertex_count;
    model->vertices = view->vertices;
    model->n_count = part->n_count;
    model->ns = view->ns;
    model->prim_count = part->prim_count;
    model->prims = view->prims;
    model->prim_bytes = (uint32)(prim_cursor - (uint8 *)view->prims);
    model->packet_capacity = byte_count != 0 ? byte_count : 4u;
    packet = gpu_packet_alloc(model->packet_capacity);
    if (packet == NULL)
        game_fatal("Cannot allocate model packets");
    model->packets[0] = packet;
    model->packets[1] = NULL;
    model->render_flags = 0u;
    model->scale = part->scale;
    model->material_base = part->material_base;
    model->radius = part->radius;
    val = part->prim_count;
    loop_idx = 0u;
    prim_cursor = (uint8 *)view->prims;
    branch_taken = (val == 0u);
    color_mask = 0x00FF0000u;
    if (branch_taken != 0u)
        goto block_8001BD44;
    color_mask = color_mask | 0x0000FFFFu;
block_8001B670:
    if ((uintptr)prim_cursor & 3u || (uint32)(src_end - prim_cursor) < sizeof(*prim))
        game_fatal("Invalid model primitive span");
    prim = (MODEL_SOURCE_PRIM *)(prim_cursor);
    val = prim->color.code;
    val = val & 0x00000080u;
    branch_taken = (val == 0u);
    if (branch_taken != 0u)
        goto block_8001B6A8;
    val = level_colors.horizon[0].r;
    prim->color.r = val;
    val = level_colors.horizon[0].g;
    prim->color.g = val;
    val = level_colors.horizon[0].b;
    prim->color.b = val;
block_8001B6A8:
    val = prim->color.code;
    other = (val >> 2) & 0x0000000Fu;
    src_step = model_prim_formats[other].src_size;
    packet_step = model_prim_formats[other].packet_size;
    if (other == 10u)
    {
        src_step += prim->argument.run_count * 4u;
        packet_step += prim->argument.run_count * 40u;
    }
    if (src_step > (uint32)(src_end - prim_cursor) || packet_step > model->packet_capacity - (uint32)(packet - model->packets[0]))
        game_fatal("Invalid model packet span");
    switch (model_prim_formats[other].build)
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
    poly_f3 = (POLY_F3 *)(packet);
    packet_color = &poly_f3->rgbc;
    val = prim->color.rgbc;
    other = prim->color.code;
    argument0 = 0x04000000u;
    poly_f3->tag = argument0;
    val = val & color_mask;
    other = other & 0x00000003u;
    other = other | 0x00000020u;
    goto block_8001BB68;
block_8001B700:
    prim_gt3 = (const MODEL_SOURCE_GT3 *)(prim_cursor);
    poly_gt3 = (POLY_GT3 *)(packet);
    packet_color = &poly_gt3->p[0].rgbc;
    val = prim_gt3->textured.material;
    argument1 = part->material_base;
    val = val & 0x00003FFFu;
    argument1 = argument1 + val;
    argument1 = argument1 & 0x0000FFFFu;
    tex = resource_acquire_tex(resource, argument1);
    argument1 = prim->color.rgbc;
    other = prim->color.code;
    argument0 = 0x09000000u;
    poly_gt3->tag = argument0;
    argument1 = argument1 & color_mask;
    other = other & 0x00000003u;
    other = other | 0x00000034u;
    other = other << 24;
    argument1 = argument1 | other;
    packet_color->rgbc = argument1;
    other = prim_gt3->colors[0].rgbc;
    poly_gt3->p[1].rgbc.rgbc = other;
    other = prim_gt3->colors[1].rgbc;
    poly_gt3->p[2].rgbc.rgbc = other;
    other = tex->clut;
    poly_gt3->p[0].attr = other;
    other = prim_gt3->textured.material;
    argument0 = tex->page;
    other = other & 0x0000C000u;
    other = other >> 9;
    argument0 = argument0 | other;
    poly_gt3->p[1].attr = argument0;
    other = prim_gt3->textured.uv[0].uv;
    argument0 = tex->uv.uv;
    other = other + argument0;
    poly_gt3->p[0].uv.uv = other;
    other = prim_gt3->textured.uv[1].uv;
    argument0 = tex->uv.uv;
    other = other + argument0;
    poly_gt3->p[1].uv.uv = other;
    other = prim_gt3->textured.uv[2].uv;
    val = tex->uv.uv;
    other = other + val;
    goto block_8001BA20;
block_8001B7B8:
    prim_g3 = (const MODEL_SOURCE_G3 *)(prim_cursor);
    poly_g3 = (POLY_G3 *)(packet);
    packet_color = &poly_g3->p[0].rgbc;
    argument0 = prim->color.rgbc;
    val = prim->color.code;
    other = 0x06000000u;
    poly_g3->tag = other;
    argument0 = argument0 & color_mask;
    val = val & 0x00000003u;
    val = val | 0x00000030u;
    val = val << 24;
    argument0 = argument0 | val;
    packet_color->rgbc = argument0;
    val = prim_g3->colors[0].rgbc;
    poly_g3->p[1].rgbc.rgbc = val;
    val = prim_g3->colors[1].rgbc;
    poly_g3->p[2].rgbc.rgbc = val;
    goto block_8001BD08;
block_8001B7F8:
    prim_gt3 = (const MODEL_SOURCE_GT3 *)(prim_cursor);
    poly_gt3 = (POLY_GT3 *)(packet);
    packet_color = &poly_gt3->p[0].rgbc;
    argument0 = prim->color.rgbc;
    val = prim->color.code;
    other = 0x09000000u;
    poly_gt3->tag = other;
    argument0 = argument0 & color_mask;
    val = val & 0x00000003u;
    val = val | 0x00000034u;
    val = val << 24;
    argument0 = argument0 | val;
    packet_color->rgbc = argument0;
    val = prim_gt3->colors[0].rgbc;
    poly_gt3->p[1].rgbc.rgbc = val;
    val = prim_gt3->colors[1].rgbc;
    poly_gt3->p[2].rgbc.rgbc = val;
    goto block_8001BD08;
block_8001B838:
    poly_f3 = (POLY_F3 *)(packet);
    packet_color = &poly_f3->rgbc;
    val = prim->color.rgbc;
    other = prim->color.code;
    tmp = 0x00000001u;
    argument0 = 0x04000000u;
    special = tmp;
    poly_f3->tag = argument0;
    val = val & color_mask;
    other = other & 0x00000003u;
    other = other | 0x00000020u;
    goto block_8001BB68;
block_8001B860:
    prim_tex = (const MODEL_SOURCE_TEXTURED *)(prim_cursor);
    poly_ft3 = (POLY_FT3 *)(packet);
    packet_color = &poly_ft3->rgbc;
    val = prim_tex->material;
    argument1 = part->material_base;
    val = val & 0x00003FFFu;
    argument1 = argument1 + val;
    argument1 = argument1 & 0x0000FFFFu;
    tex = resource_acquire_tex(resource, argument1);
    argument0 = prim->color.rgbc;
    other = prim->color.code;
    tmp = 0x07000000u;
    poly_ft3->tag = tmp;
    argument0 = argument0 & color_mask;
    other = other & 0x00000003u;
    other = other | 0x00000024u;
    other = other << 24;
    argument0 = argument0 | other;
    packet_color->rgbc = argument0;
    other = tex->clut;
    poly_ft3->p[0].attr = other;
    other = prim_tex->material;
    argument0 = tex->page;
    other = other & 0x0000C000u;
    other = other >> 9;
    argument0 = argument0 | other;
    poly_ft3->p[1].attr = argument0;
    other = prim_tex->uv[0].uv;
    argument0 = tex->uv.uv;
    other = other + argument0;
    poly_ft3->p[0].uv.uv = other;
    other = prim_tex->uv[1].uv;
    argument0 = tex->uv.uv;
    other = other + argument0;
    poly_ft3->p[1].uv.uv = other;
    other = prim_tex->uv[2].uv;
    val = tex->uv.uv;
    tmp = 0x00000001u;
    special = tmp;
    other = other + val;
    poly_ft3->p[2].uv.uv = other;
    goto block_8001BD08;
block_8001B90C:
    line = (LINE_F2 *)(packet);
    packet_color = &line->rgbc;
    val = prim->color.rgbc;
    other = prim->color.code;
    argument0 = 0x03000000u;
    line->tag = argument0;
    val = val & color_mask;
    other = other & 0x00000003u;
    other = other | 0x00000040u;
    goto block_8001BB68;
block_8001B92C:
    poly_ft3 = (POLY_FT3 *)(packet);
    packet_color = &poly_ft3->rgbc;
    other = prim->color.rgbc;
    val = prim->color.code;
    tmp = 0x00000001u;
    special = tmp;
    tmp = 0x07000000u;
    poly_ft3->tag = tmp;
    other = other & color_mask;
    val = val & 0x00000003u;
    val = val | 0x00000024u;
    goto block_8001BCFC;
block_8001B954:
    poly_g3 = (POLY_G3 *)(packet);
    packet_color = &poly_g3->p[0].rgbc;
    val = prim->color.rgbc;
    other = prim->color.code;
    tmp = 0x00000001u;
    argument0 = 0x06000000u;
    special = tmp;
    poly_g3->tag = argument0;
    val = val & color_mask;
    other = other & 0x00000003u;
    other = other | 0x00000030u;
    goto block_8001BB68;
block_8001B97C:
    prim_multi_tex = (const MODEL_SOURCE_MULTI_TEXTURED *)(prim_cursor);
    poly_gt3 = (POLY_GT3 *)(packet);
    packet_color = &poly_gt3->p[0].rgbc;
    val = prim_multi_tex->material;
    argument1 = part->material_base;
    val = val & 0x00003FFFu;
    argument1 = argument1 + val;
    argument1 = argument1 & 0x0000FFFFu;
    tex = resource_acquire_tex(resource, argument1);
    argument1 = prim->color.rgbc;
    other = prim->color.code;
    argument0 = 0x09000000u;
    poly_gt3->tag = argument0;
    argument1 = argument1 & color_mask;
    other = other & 0x00000003u;
    other = other | 0x00000034u;
    other = other << 24;
    argument1 = argument1 | other;
    packet_color->rgbc = argument1;
    other = tex->clut;
    poly_gt3->p[0].attr = other;
    other = prim_multi_tex->material;
    argument0 = tex->page;
    other = other & 0x0000C000u;
    other = other >> 9;
    argument0 = argument0 | other;
    poly_gt3->p[1].attr = argument0;
    other = prim_multi_tex->uv[0].uv;
    argument0 = tex->uv.uv;
    other = other + argument0;
    poly_gt3->p[0].uv.uv = other;
    other = prim_multi_tex->uv[1].uv;
    argument0 = tex->uv.uv;
    other = other + argument0;
    poly_gt3->p[1].uv.uv = other;
    other = prim_multi_tex->uv[2].uv;
    val = tex->uv.uv;
    tmp = 0x00000001u;
    special = tmp;
    other = other + val;
block_8001BA20:
    poly_gt3->p[2].uv.uv = other;
    goto block_8001BD08;
block_8001BA28:
    val = prim->argument.run_count;
    packet_end = packet;
    byte_count = 0u;
    branch_taken = (val == 0u);
    if (branch_taken != 0u)
        goto block_8001BB30;
    run_cursor = prim_cursor;
block_8001BA44:
    run_entry = (const MODEL_SOURCE_RUN_ENTRY *)(run_cursor + 12u);
    quad = (POLY_FT4 *)(packet_end);
    val = run_entry->material;
    argument1 = part->material_base;
    val = val & 0x00003FFFu;
    argument1 = argument1 + val;
    argument1 = argument1 & 0x0000FFFFu;
    tex = resource_acquire_tex(resource, argument1);
    other = 0x0000002Fu;
    quad->rgbc.code = other;
    other = tex->page;
    other = other | 0x00000020u;
    quad->p[1].attr = other;
    other = tex->clut;
    quad->p[0].attr = other;
    other = tex->uv.u;
    quad->p[0].uv.u = other;
    other = tex->uv.uv;
    other = other >> 8;
    quad->p[0].uv.v = other;
    other = tex->uv.u;
    argument0 = (uint8)tex->width;
    other = other + 0x000000FFu;
    argument0 = argument0 + other;
    quad->p[1].uv.u = argument0;
    other = tex->uv.uv;
    other = other >> 8;
    quad->p[1].uv.v = other;
    other = tex->uv.u;
    quad->p[2].uv.u = other;
    other = tex->uv.uv;
    argument0 = (uint8)tex->height;
    other = other >> 8;
    other = other + 0x000000FFu;
    argument0 = argument0 + other;
    quad->p[2].uv.v = argument0;
    other = tex->uv.u;
    argument0 = (uint8)tex->width;
    other = other + 0x000000FFu;
    argument0 = argument0 + other;
    quad->p[3].uv.u = argument0;
    other = tex->uv.uv;
    val = (uint8)tex->height;
    other = other >> 8;
    other = other + 0x000000FFu;
    val = val + other;
    quad->p[3].uv.v = val;
    val = prim->argument.run_count;
    run_cursor = run_cursor + 0x00000004u;
    byte_count = byte_count + 0x00000001u;
    packet_end = packet_end + 0x00000028u;
    val = (sint32)byte_count < (sint32)val;
    branch_taken = (val != 0u);
    if (branch_taken != 0u)
        goto block_8001BA44;
block_8001BB30:
    val = prim->argument.run_count;
    packet = packet_end;
    val = val << 2;
    prim_cursor = prim_cursor + val;
    goto block_8001BD08;
block_8001BB44:
    poly_gt3 = (POLY_GT3 *)(packet);
    packet_color = &poly_gt3->p[0].rgbc;
    val = prim->color.rgbc;
    other = prim->color.code;
    tmp = 0x00000001u;
    argument0 = 0x09000000u;
    special = tmp;
    poly_gt3->tag = argument0;
    val = val & color_mask;
    other = other & 0x00000003u;
    other = other | 0x00000034u;
block_8001BB68:
    other = other << 24;
    val = val | other;
    packet_color->rgbc = val;
    goto block_8001BD08;
block_8001BB78:
    prim_height = (MODEL_SOURCE_HEIGHT *)(prim_cursor);
    poly_ft3 = (POLY_FT3 *)(packet);
    packet_color = &poly_ft3->rgbc;
    val = prim_height->material;
    other = val & 0x00003FFFu;
    val = 0x00003FFFu;
    branch_taken = (other != val);
    if (branch_taken != 0u)
        goto block_8001BBA4;
    tex = &fallback_tex;
    val = (uint8)tex->height;
    prim_height->height = val;
    goto block_8001BBBC;
block_8001BBA4:
    argument1 = part->material_base;
    argument1 = argument1 + other;
    argument1 = argument1 & 0x0000FFFFu;
    tex = resource_acquire_tex(resource, argument1);

block_8001BBBC:
    val = tex->uv.uv;
    other = prim->color.rgbc;
    val = val >> 8;
    prim_height->base_v = val;
    val = prim->color.code;
    tmp = 0x07000000u;
    other = other & color_mask;
    poly_ft3->tag = tmp;
    val = val & 0x00000003u;
    val = val | 0x00000024u;
    val = val << 24;
    other = other | val;
    packet_color->rgbc = other;
    val = tex->clut;
    poly_ft3->p[0].attr = val;
    val = prim_height->material;
    other = tex->page;
    val = val & 0x0000C000u;
    val = val >> 9;
    other = other | val;
    poly_ft3->p[1].attr = other;
    goto block_8001BD08;
block_8001BC18:
    prim_tex = (const MODEL_SOURCE_TEXTURED *)(prim_cursor);
    poly_ft3 = (POLY_FT3 *)(packet);
    packet_color = &poly_ft3->rgbc;
    other = prim_tex->material;
    val = 0x0000FFFFu;
    branch_taken = (other == val);
    if (branch_taken != 0u)
        goto block_8001BC4C;
    argument1 = part->material_base;
    val = other & 0x00003FFFu;
    argument1 = argument1 + val;
    argument1 = argument1 & 0x0000FFFFu;
    tex = resource_acquire_tex(resource, argument1);

    goto block_8001BC54;
block_8001BC4C:
    tex = &fallback_tex;
block_8001BC54:
    other = prim->color.rgbc;
    val = prim->color.code;
    tmp = 0x07000000u;
    poly_ft3->tag = tmp;
    other = other & color_mask;
    val = val & 0x00000003u;
    val = val | 0x00000025u;
    val = val << 24;
    other = other | val;
    packet_color->rgbc = other;
    val = tex->clut;
    poly_ft3->p[0].attr = val;
    val = prim_tex->material;
    other = tex->page;
    val = val & 0x0000C000u;
    val = val >> 9;
    other = other | val;
    poly_ft3->p[1].attr = other;
    val = prim_tex->uv[0].uv;
    other = tex->uv.uv;
    val = val + other;
    poly_ft3->p[0].uv.uv = val;
    val = prim_tex->uv[1].uv;
    other = tex->uv.uv;
    val = val + other;
    poly_ft3->p[1].uv.uv = val;
    val = prim_tex->uv[2].uv;
    other = tex->uv.uv;
    val = val + other;
    poly_ft3->p[2].uv.uv = val;
    goto block_8001BD08;
block_8001BCE0:
    poly_ft3 = (POLY_FT3 *)(packet);
    packet_color = &poly_ft3->rgbc;
    other = prim->color.rgbc;
    val = prim->color.code;
    tmp = 0x07000000u;
    poly_ft3->tag = tmp;
    other = other & color_mask;
    val = val & 0x00000003u;
    val = val | 0x00000025u;
block_8001BCFC:
    val = val << 24;
    other = other | val;
    packet_color->rgbc = other;
block_8001BD08:
    other = prim->color.code;
    tmp = loop_idx;
    other = (other & 0x0000003Cu) >> 2;
    argument0 = model_prim_formats[other].packet_size;
    other = model_prim_formats[other].src_size;
    val = part->prim_count;
    tmp = tmp + 0x00000001u;
    loop_idx = tmp;
    packet = packet + argument0;
    val = (sint32)tmp < (sint32)val;
    branch_taken = (val != 0u);
    prim_cursor = prim_cursor + other;
    if (branch_taken != 0u)
        goto block_8001B670;
block_8001BD44:
    tmp = special;
    branch_taken = (tmp == 0u);
    if (branch_taken != 0u)
        goto block_8001BD6C;
    val = model->flags;
    val = val | 0x00000001u;
    model->flags = val;
block_8001BD6C:
    return model;
}

static const MODEL_SOURCE_PRIM *model_src_at(const MODEL *model, uint32 offset)
{
    if (offset > model->prim_bytes || sizeof(MODEL_SOURCE_PRIM) > model->prim_bytes - offset)
        game_fatal("Invalid model source cursor");
    return (const MODEL_SOURCE_PRIM *)((const uint8 *)model->prims + offset);
}

static void model_load_vector(const SVECTOR *base, uint32 count, uint32 offset, uint32 reg)
{
    const SVECTOR *vector;
    uint32 word;
    XASSERT((offset & 7u) == 0u && offset / 8u < count);
    if ((offset & 7u) != 0u || offset / 8u >= count)
        game_fatal("Invalid model draw geometry index");
    vector = base + offset / 8u;
    memcpy(&word, vector, sizeof(word));
    xport_gte_write_data(reg, word);
    memcpy(&word, (const uint8 *)vector + 4u, sizeof(word));
    xport_gte_write_data(reg + 1u, word);
}

static void model_draw_packets(MODEL *model, const MATRIX *matrix, uint32 *host_ordering)
{
    uint32 base_uv;
    uint32 bits;
    uint32 component;
    uint32 difference;
    sint32 gte_flags;
    sint32 gte_mac0;
    uint32 ir_x0;
    uint32 ir_x1;
    uint32 ir_x2;
    uint32 ir_y0;
    uint32 ir_y1, ir_y2, ir_z0, ir_z1, ir_z2;
    uint32 light_word, link_tag, mac_x0, mac_x1, mac_y0;
    uint32 mac_y1, mac_z0, mac_z1, material_bits, old_link;
    uint32 operand0, operand1, operand2, ot_depth, packed_offsets0;
    uint32 packed_offsets1, packet_link, product0, product1, rgbc_word0;
    uint32 rgbc_word1, rot0, rot1, rot2, rot3;
    uint32 rot4, scr_xy, shifted0, shifted1, sum0;
    uint32 sum1, sum2, sum3, sum4, tex_attr0;
    uint32 tex_attr1, tex_attrs, tex_v_bits, trans_x, trans_y;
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
    bits = flags & 0x0001u;
    branch = (bits == 0u);
    if (branch)
        goto set_model_rotation;
    memcpy(&rot0, (const uint8 *)&lighting.camera_product + 0u, sizeof(uint32));
    memcpy(&rot1, (const uint8 *)&lighting.camera_product + 4u, sizeof(uint32));
    memcpy(&rot2, (const uint8 *)&lighting.camera_product + 8u, sizeof(uint32));
    memcpy(&rot3, (const uint8 *)&lighting.camera_product + 12u, sizeof(uint32));
    memcpy(&rot4, (const uint8 *)&lighting.camera_product + 16u, sizeof(uint32));
    xport_gte_write_control(0u, rot0);
    xport_gte_write_control(1u, rot1);
    xport_gte_write_control(2u, rot2);
    xport_gte_write_control(3u, rot3);
    xport_gte_write_control(4u, rot4);
    memcpy(&matrix_element, (const uint8 *)matrix + 0x00000000u, sizeof(matrix_element));
    ir_x0 = (matrix_element);
    memcpy(&matrix_element, (const uint8 *)matrix + 0x00000006u, sizeof(matrix_element));
    ir_y0 = (matrix_element);
    memcpy(&matrix_element, (const uint8 *)matrix + 0x0000000Cu, sizeof(matrix_element));
    ir_z0 = (matrix_element);
    xport_gte_write_data(9u, ir_x0);
    xport_gte_write_data(10u, ir_y0);
    xport_gte_write_data(11u, ir_z0);
    xport_gte_mvmva(0x49E012u);
    memcpy(&matrix_element, (const uint8 *)matrix + 0x00000002u, sizeof(matrix_element));
    ir_x1 = (matrix_element);
    memcpy(&matrix_element, (const uint8 *)matrix + 0x00000008u, sizeof(matrix_element));
    ir_y1 = (matrix_element);
    memcpy(&matrix_element, (const uint8 *)matrix + 0x0000000Eu, sizeof(matrix_element));
    ir_z1 = (matrix_element);
    ir_x0 = xport_gte_read_data(9u);
    ir_y0 = xport_gte_read_data(10u);
    ir_z0 = xport_gte_read_data(11u);
    xport_gte_write_data(9u, ir_x1);
    xport_gte_write_data(10u, ir_y1);
    xport_gte_write_data(11u, ir_z1);
    xport_gte_mvmva(0x49E012u);
    memcpy(&matrix_element, (const uint8 *)matrix + 0x00000004u, sizeof(matrix_element));
    ir_x1 = (matrix_element);
    memcpy(&matrix_element, (const uint8 *)matrix + 0x0000000Au, sizeof(matrix_element));
    ir_y2 = (matrix_element);
    memcpy(&matrix_element, (const uint8 *)matrix + 0x00000010u, sizeof(matrix_element));
    ir_z1 = (matrix_element);
    ir_x2 = xport_gte_read_data(9u);
    ir_y1 = xport_gte_read_data(10u);
    ir_z2 = xport_gte_read_data(11u);
    xport_gte_write_data(9u, ir_x1);
    xport_gte_write_data(10u, ir_y2);
    xport_gte_write_data(11u, ir_z1);
    xport_gte_mvmva(0x49E012u);
    shifted0 = (ir_x2 << 16u);
    light_word = ir_x0 + shifted0;
    if ((~(ir_x0 ^ shifted0) & (ir_x0 ^ light_word) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001BF48u);
    psx_gte_snapshot(&snapshot);
    snapshot.light.m[0][0] = (sint16)light_word;
    snapshot.light.m[0][1] = (sint16)(light_word >> 16u);
    SetLightMatrix(&snapshot.light);
    shifted0 = (ir_z2 << 16u);
    light_word = ir_z0 + shifted0;
    if ((~(ir_z0 ^ shifted0) & (ir_z0 ^ light_word) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001BF54u);
    psx_gte_snapshot(&snapshot);
    snapshot.light.m[2][0] = (sint16)light_word;
    snapshot.light.m[2][1] = (sint16)(light_word >> 16u);
    SetLightMatrix(&snapshot.light);
    ir_x0 = xport_gte_read_data(9u);
    ir_y2 = xport_gte_read_data(10u);
    ir_z0 = xport_gte_read_data(11u);
    shifted0 = (ir_y0 << 16u);
    light_word = shifted0 + ir_x0;
    if ((~(shifted0 ^ ir_x0) & (shifted0 ^ light_word) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001BF6Cu);
    psx_gte_snapshot(&snapshot);
    snapshot.light.m[0][2] = (sint16)light_word;
    snapshot.light.m[1][0] = (sint16)(light_word >> 16u);
    SetLightMatrix(&snapshot.light);
    shifted0 = (ir_y2 << 16u);
    light_word = ir_y1 + shifted0;
    if ((~(ir_y1 ^ shifted0) & (ir_y1 ^ light_word) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001BF78u);
    psx_gte_snapshot(&snapshot);
    snapshot.light.m[1][1] = (sint16)light_word;
    snapshot.light.m[1][2] = (sint16)(light_word >> 16u);
    SetLightMatrix(&snapshot.light);
    psx_gte_snapshot(&snapshot);
    snapshot.light.m[2][2] = (sint16)ir_z0;
    SetLightMatrix(&snapshot.light);
set_model_rotation:;
    memcpy(&rot0, (const uint8 *)matrix + 0x00000000u, sizeof(uint32));
    memcpy(&rot1, (const uint8 *)matrix + 0x00000004u, sizeof(uint32));
    memcpy(&rot2, (const uint8 *)matrix + 0x00000008u, sizeof(uint32));
    memcpy(&rot3, (const uint8 *)matrix + 0x0000000Cu, sizeof(uint32));
    memcpy(&rot4, (const uint8 *)matrix + 0x00000010u, sizeof(uint32));
    xport_gte_write_control(0u, rot0);
    xport_gte_write_control(1u, rot1);
    xport_gte_write_control(2u, rot2);
    xport_gte_write_control(3u, rot3);
    xport_gte_write_control(4u, rot4);
    ordering_shift = (((sint16)model->scale));
    sum0 = 0u + 0x00000010u;
    difference = sum0 - ordering_shift;
    if (((sum0 ^ ordering_shift) & (sum0 ^ difference) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001BFB4u);
    bits = flags & 0x0002u;
    branch = (bits == 0u);
    sum0 = ordering_shift + 0xfffffff9u;
    if ((~(ordering_shift ^ 0xfffffff9u) & (ordering_shift ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001BFC0u);
    ordering_shift = sum0;
    if (branch)
        goto set_model_translation;
    ordering_shift = 0u + 0x00000010u;
set_model_translation:;
    memcpy(&operand0, (const uint8 *)matrix + 0x00000014u, sizeof(uint32));
    memcpy(&operand1, (const uint8 *)matrix + 0x00000018u, sizeof(uint32));
    memcpy(&operand2, (const uint8 *)matrix + 0x0000001Cu, sizeof(uint32));
    trans_x = ((sint32)operand0 >> (difference & 31u));
    trans_y = ((sint32)operand1 >> (difference & 31u));
    trans_z = ((sint32)operand2 >> (difference & 31u));
    xport_gte_write_control(5u, trans_x);
    xport_gte_write_control(6u, trans_y);
    xport_gte_write_control(7u, trans_z);
    alternate_draw = (flags & 4u) != 0u;
    ordering_base = 0u;
    buffer = video_state.ot_buffer_idx;
    XASSERT(buffer < 2u);
    if (buffer >= 2u)
        game_fatal("Invalid model packet buffer");
    packet_data = model->packets[buffer];
    component = (((sint16)model->render_flags));
    shifted0 = component << 2u;
    sum0 = ordering_base + shifted0;
    if ((~(ordering_base ^ shifted0) & (ordering_base ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C028u);
    ordering_base = sum0;
    if (packet_data == NULL)
    {
        if (model->packet_bytes > model->packet_capacity || model->packets[1u - buffer] == NULL)
            game_fatal("Invalid model packet copy");
        packet_data = gpu_packet_alloc(model->packet_capacity);
        if (packet_data == NULL)
            game_fatal("Cannot allocate model packets");
        model->packets[buffer] = packet_data;
        memcpy(packet_data, model->packets[1u - buffer], model->packet_bytes);
    }
    /* packet and source offsets index the resource and GPU streams */
    packet_offset = 0u;
    src_offset = 0u;
    remaining_count = model->prim_count;
reload_vector_streams:;
    vertex_base = model->vertices;
    n_base = model->ns;
load_prim:;
    branch = (remaining_count == 0u);
    if (branch)
        goto finish_draw;
    next_prim = model_src_at(model, src_offset);
    memcpy(&packed_offsets0, next_prim->vertex, sizeof(uint32));
    memcpy(&packed_offsets1, &next_prim->vertex[2], sizeof(uint32));
    vector_offset1 = (packed_offsets0 >> 16u);
    vector_offset2 = packed_offsets0 & 0xFFFFu;
    vector_offset0 = (packed_offsets1 >> 16u);
    vector_offset3 = packed_offsets1 & 0xFFFFu;
    model_load_vector(vertex_base, model->vertex_count, vector_offset2, 0u);
    model_load_vector(vertex_base, model->vertex_count, vector_offset1, 2u);
    model_load_vector(vertex_base, model->vertex_count, vector_offset3, 4u);
    rgbc_word0 = next_prim->color.rgbc;
    sum0 = remaining_count + 0xffffffffu;
    if ((~(remaining_count ^ 0xffffffffu) & (remaining_count ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C0BCu);
    remaining_count = sum0;
    xport_gte_execute(0x280030u);
    prim = next_prim;
    src_step = model_prim_formats[(rgbc_word0 >> 26u) & 15u].src_size;
    packet_step = model_prim_formats[(rgbc_word0 >> 26u) & 15u].packet_size;
    if (((rgbc_word0 >> 26u) & 15u) == 10u)
    {
        src_step += prim->argument.run_count * 4u;
        packet_step += prim->argument.run_count * 40u;
    }
    if (src_step > model->prim_bytes - src_offset || packet_offset > model->packet_capacity || packet_step > model->packet_capacity - packet_offset)
        game_fatal("Invalid model draw stream span");
    poly_data = packet_data + packet_offset;
    tag = (uint32 *)poly_data;
    poly_f3 = (POLY_F3 *)poly_data;
    switch (model_prim_formats[(rgbc_word0 >> 26u) & 15u].build)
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
            if (alternate_draw != 0u)
                goto draw_f3;
            goto draw_f3_special;
        case MODEL_BUILD_FT3_MATERIAL_SPECIAL:
            if (alternate_draw != 0u)
                goto draw_ft3_uv;
            goto draw_ft3_material_special;
        case MODEL_BUILD_LINE_F2:
            goto draw_line_f2;
        case MODEL_BUILD_FT3_SPECIAL:
            if (alternate_draw != 0u)
                goto draw_ft3;
            goto draw_ft3_special;
        case MODEL_BUILD_G3_SPECIAL:
            if (alternate_draw != 0u)
                goto draw_g3_special_alt;
            goto draw_g3_special;
        case MODEL_BUILD_GT3_MATERIAL_SPECIAL:
            if (alternate_draw != 0u)
                goto draw_gt3_material_alt;
            goto draw_gt3_material_special;
        case MODEL_BUILD_FT4_RUN:
            goto queue_ft4_run;
        case MODEL_BUILD_GT3_SPECIAL:
            if (alternate_draw != 0u)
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
    sum0 = packet_offset + 0x14u;
    if ((~(packet_offset ^ 0x14u) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C0E4u);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0xcu;
    if ((~(src_offset ^ 0xcu) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C0ECu);
    src_offset = sum0;
    if (branch)
    {
        branch = model_clip_triangle(MODEL_CLIP_F3_UNCULLED, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering);
        if (branch)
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
    sum0 = packet_offset + 0x14u;
    if ((~(packet_offset ^ 0x14u) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C104u);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0xcu;
    if ((~(src_offset ^ 0xcu) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C10Cu);
    src_offset = sum0;
    if (branch)
    {
        branch = model_clip_triangle(MODEL_CLIP_F3, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering);
        if (branch)
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    (void)NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    gte_mac0 = snapshot.mac0;
    branch = (gte_mac0 <= 0);
    if (branch)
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
    sum0 = packet_offset + 0x28u;
    if ((~(packet_offset ^ 0x28u) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C138u);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0x1cu;
    if ((~(src_offset ^ 0x1cu) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C140u);
    src_offset = sum0;
    if (branch)
    {
        branch = model_clip_triangle(MODEL_CLIP_GT3, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering);
        if (branch)
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    (void)NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    gte_mac0 = snapshot.mac0;
    branch = (gte_mac0 <= 0);
    if (branch)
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
    sum0 = packet_offset + 0x1cu;
    if ((~(packet_offset ^ 0x1cu) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C16Cu);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0x14u;
    if ((~(src_offset ^ 0x14u) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C174u);
    src_offset = sum0;
    if (branch)
    {
        branch = model_clip_triangle(MODEL_CLIP_G3, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering);
        if (branch)
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    (void)NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    gte_mac0 = snapshot.mac0;
    branch = (gte_mac0 <= 0);
    if (branch)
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
    sum0 = packet_offset + 0x28u;
    if ((~(packet_offset ^ 0x28u) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C1A0u);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0x1cu;
    if ((~(src_offset ^ 0x1cu) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C1A8u);
    src_offset = sum0;
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    (void)NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    gte_mac0 = snapshot.mac0;
    branch = (gte_mac0 <= 0);
    if (branch)
        goto load_prim;
    material_bits = ((const MODEL_SOURCE_TEXTURED *)prim)->material;
    bits = material_bits & 0x3FFFu;
    XASSERT(bits < model->material_count);
    if (bits >= model->material_count || model->materials[bits] == NULL)
        game_fatal("Invalid model material");
    tex = model->materials[bits];
    bits = material_bits & 0xC000u;
    tex_attrs = (tex->page | ((uint32)tex->clut << 16u));
    shifted0 = (bits >> 9u);
    tex_attr0 = (tex_attrs >> 16u);
    tex_attr1 = tex_attrs | shifted0;
    poly_gt3->p[1].attr = tex_attr1;
    poly_gt3->p[0].attr = tex_attr0;
    base_uv = tex->uv.uv;
    uv3 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[0].uv;
    uv2 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[1].uv;
    uv0 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[2].uv;
    uv1 = uv3 + base_uv;
    if ((~(uv3 ^ base_uv) & (uv3 ^ uv1) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C204u);
    uv3 = uv2 + base_uv;
    if ((~(uv2 ^ base_uv) & (uv2 ^ uv3) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C208u);
    uv2 = uv0 + base_uv;
    if ((~(uv0 ^ base_uv) & (uv0 ^ uv2) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C20Cu);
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
    sum0 = packet_offset + 0x14u;
    if ((~(packet_offset ^ 0x14u) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C230u);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0xcu;
    if ((~(src_offset ^ 0xcu) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C238u);
    src_offset = sum0;
    if (branch)
    {
        branch = model_clip_triangle(MODEL_CLIP_F3_LIT, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering);
        if (branch)
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    (void)NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    gte_mac0 = snapshot.mac0;
    branch = (gte_mac0 <= 0);
    rgbc_word1 = rgbc_word0 + 0x10000000u;
    if ((~(rgbc_word0 ^ 0x10000000u) & (rgbc_word0 ^ rgbc_word1) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C24Cu);
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    poly_f3->p[0].xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_f3->p[1].xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_f3->p[2].xy = snapshot.sxy[2];
    xport_gte_write_data(6u, rgbc_word1);
    model_load_vector(n_base, model->n_count, vector_offset0, 0u);
    psx_gte_snapshot(&snapshot);
    vectors[0].vx = snapshot.v0[0];
    vectors[0].vy = snapshot.v0[1];
    vectors[0].vz = snapshot.v0[2];
    (void)gte_normal_color_col(&vectors[0], snapshot.rgbc);
    psx_gte_snapshot(&snapshot);
    poly_f3->rgbc.rgbc = snapshot.rgb[2];
    goto average_prim_depth;
draw_ft3_material_special:;
    poly_ft3 = (POLY_FT3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x20u;
    if ((~(packet_offset ^ 0x20u) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C284u);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0x14u;
    if ((~(src_offset ^ 0x14u) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C28Cu);
    src_offset = sum0;
    if (branch)
    {
        branch = model_clip_triangle(MODEL_CLIP_FT3_LIT, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering);
        if (branch)
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    (void)NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    gte_mac0 = snapshot.mac0;
    branch = (gte_mac0 <= 0);
    rgbc_word1 = rgbc_word0 + 0x10000000u;
    if ((~(rgbc_word0 ^ 0x10000000u) & (rgbc_word0 ^ rgbc_word1) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C2A0u);
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[0].xy.xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[1].xy.xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    poly_ft3->p[2].xy.xy = snapshot.sxy[2];
    xport_gte_write_data(6u, rgbc_word1);
    model_load_vector(n_base, model->n_count, vector_offset0, 0u);
    psx_gte_snapshot(&snapshot);
    vectors[0].vx = snapshot.v0[0];
    vectors[0].vy = snapshot.v0[1];
    vectors[0].vz = snapshot.v0[2];
    (void)gte_normal_color_col(&vectors[0], snapshot.rgbc);
    psx_gte_snapshot(&snapshot);
    poly_ft3->rgbc.rgbc = snapshot.rgb[2];
    goto average_prim_depth;
draw_line_f2:;
    line = (LINE_F2 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x10u;
    if ((~(packet_offset ^ 0x10u) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C2D8u);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0xcu;
    if ((~(src_offset ^ 0xcu) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C2E0u);
    src_offset = sum0;
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    line->p[0].xy = snapshot.sxy[0];
    psx_gte_snapshot(&snapshot);
    line->p[1].xy = snapshot.sxy[1];
    psx_gte_snapshot(&snapshot);
    z_depth = snapshot.sz[1] & 0xFFFFu;
    ot_depth = (z_depth >> 2u);
    goto link_prim_and_prefetch;
draw_ft3_special:;
    poly_ft3 = (POLY_FT3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x20u;
    if ((~(packet_offset ^ 0x20u) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C2FCu);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0x14u;
    if ((~(src_offset ^ 0x14u) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C304u);
    src_offset = sum0;
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    (void)NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    gte_mac0 = snapshot.mac0;
    branch = (gte_mac0 <= 0);
    rgbc_word1 = rgbc_word0 + 0x8000000u;
    if ((~(rgbc_word0 ^ 0x8000000u) & (rgbc_word0 ^ rgbc_word1) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C318u);
    if (branch)
        goto load_prim;
    xport_gte_write_data(6u, rgbc_word1);
    model_load_vector(n_base, model->n_count, vector_offset0, 0u);
    material_bits = ((const MODEL_SOURCE_TEXTURED *)prim)->material;
    psx_gte_snapshot(&snapshot);
    vectors[0].vx = snapshot.v0[0];
    vectors[0].vy = snapshot.v0[1];
    vectors[0].vz = snapshot.v0[2];
    (void)gte_normal_color_col(&vectors[0], snapshot.rgbc);
    bits = material_bits & 0x3FFFu;
    XASSERT(bits < model->material_count);
    if (bits >= model->material_count || model->materials[bits] == NULL)
        game_fatal("Invalid model material");
    tex = model->materials[bits];
    bits = material_bits & 0xC000u;
    tex_attrs = (tex->page | ((uint32)tex->clut << 16u));
    shifted0 = (bits >> 9u);
    tex_attr0 = (tex_attrs >> 16u);
    tex_attr1 = tex_attrs | shifted0;
    poly_ft3->p[1].attr = tex_attr1;
    poly_ft3->p[0].attr = tex_attr0;
    base_uv = tex->uv.uv;
    uv3 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[0].uv;
    uv2 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[1].uv;
    uv0 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[2].uv;
    uv1 = uv3 + base_uv;
    if ((~(uv3 ^ base_uv) & (uv3 ^ uv1) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C374u);
    uv3 = uv2 + base_uv;
    if ((~(uv2 ^ base_uv) & (uv2 ^ uv3) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C378u);
    uv2 = uv0 + base_uv;
    if ((~(uv0 ^ base_uv) & (uv0 ^ uv2) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C37Cu);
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
    sum0 = packet_offset + 0x1cu;
    if ((~(packet_offset ^ 0x1cu) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C3A4u);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0x10u;
    if ((~(src_offset ^ 0x10u) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C3ACu);
    src_offset = sum0;
    if (branch)
    {
        branch = model_clip_triangle(MODEL_CLIP_G3, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering);
        if (branch)
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    (void)NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    gte_mac0 = snapshot.mac0;
    branch = (gte_mac0 <= 0);
    if (branch)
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
    sum0 = packet_offset + 0x1cu;
    if ((~(packet_offset ^ 0x1cu) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C3D8u);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0x10u;
    if ((~(src_offset ^ 0x10u) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C3E0u);
    src_offset = sum0;
    if (branch)
    {
        branch = model_clip_triangle(MODEL_CLIP_G3_LIT, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering);
        if (branch)
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    (void)NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    gte_mac0 = snapshot.mac0;
    branch = (gte_mac0 <= 0);
    rgbc_word1 = rgbc_word0 + 0x10000000u;
    if ((~(rgbc_word0 ^ 0x10000000u) & (rgbc_word0 ^ rgbc_word1) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C3F4u);
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    (void)AverageZ3(snapshot.sz[1], snapshot.sz[2], snapshot.sz[3]);
    xport_gte_write_data(6u, rgbc_word1);
    memcpy(&packed_offsets0, &((const MODEL_SOURCE_MULTI_INDEX *)prim)->extra_idx[1], sizeof(uint32));
    vector_offset1 = (packed_offsets0 >> 16u);
    vector_offset2 = packed_offsets0 & 0xFFFFu;
    model_load_vector(n_base, model->n_count, vector_offset0, 0u);
    model_load_vector(n_base, model->n_count, vector_offset2, 2u);
    model_load_vector(n_base, model->n_count, vector_offset1, 4u);
    psx_gte_snapshot(&snapshot);
    ot_depth = snapshot.otz & 0xFFFFu;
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
    shifted0 = (ot_depth >> (ordering_shift & 31u));
    shifted0 = (shifted0 << 2u);
    sum0 = shifted0 + ordering_base;
    if ((~(shifted0 ^ ordering_base) & (shifted0 ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C444u);
    packet_link = gpu_packet_link((uintptr)poly_data);
    old_link = *video_ordering_slot(host_ordering, (sint32)sum0 / 4);
    (void)(*video_ordering_slot(host_ordering, (sint32)sum0 / 4) = packet_link);
    link_tag = old_link + 0x6000000u;
    if ((~(old_link ^ 0x6000000u) & (old_link ^ link_tag) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C45Cu);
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
    sum0 = packet_offset + 0x28u;
    if ((~(packet_offset ^ 0x28u) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C484u);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0x18u;
    if ((~(src_offset ^ 0x18u) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C48Cu);
    src_offset = sum0;
    if (branch)
    {
        branch = model_clip_triangle(MODEL_CLIP_GT3, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering);
        if (branch)
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    (void)NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    gte_mac0 = snapshot.mac0;
    branch = (gte_mac0 <= 0);
    if (branch)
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
    sum0 = packet_offset + 0x28u;
    if ((~(packet_offset ^ 0x28u) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C4B8u);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0x18u;
    if ((~(src_offset ^ 0x18u) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C4C0u);
    src_offset = sum0;
    if (branch)
    {
        branch = model_clip_triangle(MODEL_CLIP_GT3_LIT, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering);
        if (branch)
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    (void)NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    gte_mac0 = snapshot.mac0;
    branch = (gte_mac0 <= 0);
    rgbc_word1 = rgbc_word0 + 0x10000000u;
    if ((~(rgbc_word0 ^ 0x10000000u) & (rgbc_word0 ^ rgbc_word1) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C4D4u);
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    (void)AverageZ3(snapshot.sz[1], snapshot.sz[2], snapshot.sz[3]);
    xport_gte_write_data(6u, rgbc_word1);
    memcpy(&packed_offsets0, &((const MODEL_SOURCE_MULTI_INDEX *)prim)->extra_idx[1], sizeof(uint32));
    vector_offset1 = (packed_offsets0 >> 16u);
    vector_offset2 = packed_offsets0 & 0xFFFFu;
    model_load_vector(n_base, model->n_count, vector_offset0, 0u);
    model_load_vector(n_base, model->n_count, vector_offset2, 2u);
    model_load_vector(n_base, model->n_count, vector_offset1, 4u);
    psx_gte_snapshot(&snapshot);
    ot_depth = snapshot.otz & 0xFFFFu;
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
    shifted0 = (ot_depth >> (ordering_shift & 31u));
    shifted0 = (shifted0 << 2u);
    sum0 = shifted0 + ordering_base;
    if ((~(shifted0 ^ ordering_base) & (shifted0 ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C524u);
    packet_link = gpu_packet_link((uintptr)poly_data);
    old_link = *video_ordering_slot(host_ordering, (sint32)sum0 / 4);
    (void)(*video_ordering_slot(host_ordering, (sint32)sum0 / 4) = packet_link);
    link_tag = old_link + 0x9000000u;
    if ((~(old_link ^ 0x9000000u) & (old_link ^ link_tag) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C53Cu);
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
    shifted0 = (operand0 << 2u);
    sum0 = operand0 + shifted0;
    if ((~(operand0 ^ shifted0) & (operand0 ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C56Cu);
    shifted1 = (sum0 << 3u);
    sum0 = packet_offset + shifted1;
    if ((~(packet_offset ^ shifted1) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C574u);
    packet_offset = sum0;
    sum0 = src_offset + shifted0;
    if ((~(src_offset ^ shifted0) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C578u);
    src_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0xcu;
    if ((~(src_offset ^ 0xcu) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C580u);
    src_offset = sum0;
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    z_depth = snapshot.sz[1] & 0xFFFFu;
    psx_gte_snapshot(&snapshot);
    scr_xy = snapshot.sxy[0];
    shifted0 = (z_depth >> 2u);
    shifted0 = (shifted0 >> (ordering_shift & 31u));
    sum0 = shifted0 + 0xfffffff8u;
    if ((~(shifted0 ^ 0xfffffff8u) & (shifted0 ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C594u);
    shifted0 = (sum0 << 2u);
    sum0 = ordering_base + shifted0;
    if ((~(ordering_base ^ shifted0) & (ordering_base ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C5A0u);
    flare_enqueue(scr_xy, video_ordering_slot(host_ordering, (sint32)sum0 / 4), prim, (POLY_FT4 *)poly_data);
    branch = ((sint32)0u >= 0);
    if (branch)
        goto reload_vector_streams;
draw_gt3_special_alt:;
    poly_gt3 = (POLY_GT3 *)poly_data;
    psx_gte_snapshot(&snapshot);
    gte_flags = snapshot.flag;
    sum0 = packet_offset + 0x28u;
    if ((~(packet_offset ^ 0x28u) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C5B0u);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0x18u;
    if ((~(src_offset ^ 0x18u) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C5B8u);
    src_offset = sum0;
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    (void)NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    gte_mac0 = snapshot.mac0;
    material_bits = ((const MODEL_SOURCE_MULTI_TEXTURED *)prim)->material;
    branch = (gte_mac0 <= 0);
    bits = material_bits & 0x3FFFu;
    if (branch)
        goto load_prim;
    XASSERT(bits < model->material_count);
    if (bits >= model->material_count || model->materials[bits] == NULL)
        game_fatal("Invalid model material");
    tex = model->materials[bits];
    bits = material_bits & 0xC000u;
    tex_attrs = (tex->page | ((uint32)tex->clut << 16u));
    shifted0 = (bits >> 9u);
    tex_attr0 = (tex_attrs >> 16u);
    tex_attr1 = tex_attrs | shifted0;
    poly_gt3->p[1].attr = tex_attr1;
    poly_gt3->p[0].attr = tex_attr0;
    base_uv = tex->uv.uv;
    uv3 = ((const MODEL_SOURCE_MULTI_TEXTURED *)prim)->uv[0].uv;
    uv2 = ((const MODEL_SOURCE_MULTI_TEXTURED *)prim)->uv[1].uv;
    uv0 = ((const MODEL_SOURCE_MULTI_TEXTURED *)prim)->uv[2].uv;
    uv1 = uv3 + base_uv;
    if ((~(uv3 ^ base_uv) & (uv3 ^ uv1) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C608u);
    uv3 = uv2 + base_uv;
    if ((~(uv2 ^ base_uv) & (uv2 ^ uv3) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C60Cu);
    uv2 = uv0 + base_uv;
    if ((~(uv0 ^ base_uv) & (uv0 ^ uv2) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C610u);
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
    sum0 = packet_offset + 0x28u;
    if ((~(packet_offset ^ 0x28u) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C634u);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0x18u;
    if ((~(src_offset ^ 0x18u) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C63Cu);
    src_offset = sum0;
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    (void)NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    gte_mac0 = snapshot.mac0;
    branch = (gte_mac0 <= 0);
    rgbc_word1 = rgbc_word0 + 0x8000000u;
    if ((~(rgbc_word0 ^ 0x8000000u) & (rgbc_word0 ^ rgbc_word1) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C650u);
    if (branch)
        goto load_prim;
    xport_gte_write_data(6u, rgbc_word1);
    memcpy(&packed_offsets0, &((const MODEL_SOURCE_MULTI_INDEX *)prim)->extra_idx[1], sizeof(uint32));
    vector_offset1 = (packed_offsets0 >> 16u);
    vector_offset2 = packed_offsets0 & 0xFFFFu;
    model_load_vector(n_base, model->n_count, vector_offset0, 0u);
    model_load_vector(n_base, model->n_count, vector_offset2, 2u);
    model_load_vector(n_base, model->n_count, vector_offset1, 4u);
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
    bits = material_bits & 0x3FFFu;
    XASSERT(bits < model->material_count);
    if (bits >= model->material_count || model->materials[bits] == NULL)
        game_fatal("Invalid model material");
    tex = model->materials[bits];
    bits = material_bits & 0xC000u;
    tex_attrs = (tex->page | ((uint32)tex->clut << 16u));
    shifted0 = (bits >> 9u);
    tex_attr0 = (tex_attrs >> 16u);
    tex_attr1 = tex_attrs | shifted0;
    poly_gt3->p[1].attr = tex_attr1;
    poly_gt3->p[0].attr = tex_attr0;
    base_uv = tex->uv.uv;
    uv3 = ((const MODEL_SOURCE_MULTI_TEXTURED *)prim)->uv[0].uv;
    uv2 = ((const MODEL_SOURCE_MULTI_TEXTURED *)prim)->uv[1].uv;
    uv0 = ((const MODEL_SOURCE_MULTI_TEXTURED *)prim)->uv[2].uv;
    uv1 = uv3 + base_uv;
    if ((~(uv3 ^ base_uv) & (uv3 ^ uv1) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C6D0u);
    uv3 = uv2 + base_uv;
    if ((~(uv2 ^ base_uv) & (uv2 ^ uv3) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C6D4u);
    uv2 = uv0 + base_uv;
    if ((~(uv0 ^ base_uv) & (uv0 ^ uv2) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C6D8u);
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
    sum0 = packet_offset + 0x20u;
    if ((~(packet_offset ^ 0x20u) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C720u);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0x14u;
    if ((~(src_offset ^ 0x14u) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C728u);
    src_offset = sum0;
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    (void)NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    gte_mac0 = snapshot.mac0;
    branch = (gte_mac0 <= 0);
    if (branch)
        goto load_prim;
    poly_ft3 = (POLY_FT3 *)poly_data;
    vector_offset0 = (((sint16)prim->vertex[0]));
    model_load_vector(vertex_base, model->vertex_count, vector_offset0, 0u);
    xport_gte_mvmva(0x480012u);
    vector_offset0 = prim->argument.idx;
    mac_x0 = xport_gte_read_data(25u);
    mac_y0 = xport_gte_read_data(26u);
    mac_z0 = xport_gte_read_data(27u);
    model_load_vector(n_base, model->n_count, vector_offset0, 0u);
    xport_gte_mvmva(0x486012u);
    mac_x1 = xport_gte_read_data(25u);
    product0 = mac_x1 * mac_x0;
    mac_y1 = xport_gte_read_data(26u);
    product1 = mac_y1 * mac_y0;
    sum0 = product0 + product1;
    mac_z1 = xport_gte_read_data(27u);
    product0 = mac_z1 * mac_z0;
    sum0 = sum0 + product0;
    shifted0 = ((sint32)sum0 >> 11u);
    mac_x1 = xport_gte_read_data(25u);
    product0 = shifted0 * mac_x1;
    shifted1 = ((sint32)product0 >> 12u);
    sum2 = mac_x0 + shifted1;
    mac_y1 = xport_gte_read_data(26u);
    product0 = shifted0 * mac_y1;
    shifted1 = ((sint32)product0 >> 12u);
    sum0 = mac_y0 + shifted1;
    mac_z1 = xport_gte_read_data(27u);
    product0 = shifted0 * mac_z1;
    shifted0 = ((sint32)product0 >> 12u);
    sum1 = mac_z0 + shifted0;
    vector_offset0 = (((sint16)prim->vertex[1]));
    model_load_vector(vertex_base, model->vertex_count, vector_offset0, 0u);
    branch = ((sint32)sum2 >= 0);
    sum3 = sum2 + 0u;
    if (branch)
        goto height_uv0_u_depth;
    difference = -sum3;
    if (((0u ^ sum3) & (0u ^ difference) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C828u);
    sum3 = difference;
height_uv0_u_depth:;
    xport_gte_mvmva(0x480012u);
    branch = ((sint32)sum1 >= 0);
    sum4 = sum1 + 0u;
    if (branch)
        goto height_uv0_u_test;
    difference = -sum4;
    if (((0u ^ sum4) & (0u ^ difference) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C838u);
    sum4 = difference;
height_uv0_u_test:;
    operand0 = ((sint32)sum3 < (sint32)sum4);
    branch = (operand0 != 0u);
    shifted0 = (sum1 << 7u);
    if (branch)
        goto height_uv0_u_divide;
    if (sum2 == 0u)
        component = (sint32)shifted0 < 0 ? 1u : 0xFFFFFFFFu;
    else if (shifted0 == 0x80000000u && sum2 == 0xFFFFFFFFu)
        component = 0x80000000u;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum2);
    goto height_uv0_u_apply;
height_uv0_u_divide:;
    shifted0 = (sum2 << 7u);
    if (sum1 == 0u)
        component = (sint32)shifted0 < 0 ? 1u : 0xFFFFFFFFu;
    else if (shifted0 == 0x80000000u && sum1 == 0xFFFFFFFFu)
        component = 0x80000000u;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum1);
height_uv0_u_apply:;
    u = component + 0x80u;
    if ((~(component ^ 0x80u) & (component ^ u) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C85Cu);
    poly_ft3->p[0].uv.u = u;
    branch = ((sint32)sum0 >= 0);
    sum2 = sum0 + 0u;
    if (branch)
        goto height_uv0_v_depth;
    difference = -sum2;
    if (((0u ^ sum2) & (0u ^ difference) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C86Cu);
    sum2 = difference;
height_uv0_v_depth:;
    branch = ((sint32)sum1 >= 0);
    sum3 = sum1 + 0u;
    if (branch)
        goto height_uv0_v_test;
    difference = -sum3;
    if (((0u ^ sum3) & (0u ^ difference) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C878u);
    sum3 = difference;
height_uv0_v_test:;
    operand0 = ((sint32)sum2 < (sint32)sum3);
    branch = (operand0 != 0u);
    shifted0 = (sum1 << 7u);
    if (branch)
        goto height_uv0_v_divide;
    if (sum0 == 0u)
        component = (sint32)shifted0 < 0 ? 1u : 0xFFFFFFFFu;
    else if (shifted0 == 0x80000000u && sum0 == 0xFFFFFFFFu)
        component = 0x80000000u;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum0);
    goto height_uv0_v_scale;
height_uv0_v_divide:;
    shifted0 = (sum0 << 7u);
    if (sum1 == 0u)
        component = (sint32)shifted0 < 0 ? 1u : 0xFFFFFFFFu;
    else if (shifted0 == 0x80000000u && sum1 == 0xFFFFFFFFu)
        component = 0x80000000u;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum1);
height_uv0_v_scale:;
    tex_v_bits = (((const MODEL_SOURCE_HEIGHT *)prim)->base_v | (((const MODEL_SOURCE_HEIGHT *)prim)->height << 8u));
    shifted0 = (tex_v_bits >> 8u);
    operand0 = shifted0 - component;
    if (((shifted0 ^ component) & (shifted0 ^ operand0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C8A4u);
    branch = ((sint32)operand0 >= 0);
    bits = tex_v_bits & 0x00FFu;
    if (branch)
        goto height_uv0_v_apply;
    operand0 = 0u + 0u;
height_uv0_v_apply:;
    v = operand0 + bits;
    if ((~(operand0 ^ bits) & (operand0 ^ v) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C8B4u);
    poly_ft3->p[0].uv.v = v;
    vector_offset0 = ((const MODEL_SOURCE_MULTI_INDEX *)prim)->extra_idx[1];
    mac_x0 = xport_gte_read_data(25u);
    mac_y0 = xport_gte_read_data(26u);
    mac_z0 = xport_gte_read_data(27u);
    model_load_vector(n_base, model->n_count, vector_offset0, 0u);
    xport_gte_mvmva(0x486012u);
    mac_x1 = xport_gte_read_data(25u);
    product0 = mac_x1 * mac_x0;
    mac_y1 = xport_gte_read_data(26u);
    product1 = mac_y1 * mac_y0;
    sum0 = product0 + product1;
    mac_z1 = xport_gte_read_data(27u);
    product0 = mac_z1 * mac_z0;
    sum0 = sum0 + product0;
    shifted0 = ((sint32)sum0 >> 11u);
    mac_x1 = xport_gte_read_data(25u);
    product0 = shifted0 * mac_x1;
    shifted1 = ((sint32)product0 >> 12u);
    sum2 = mac_x0 + shifted1;
    mac_y1 = xport_gte_read_data(26u);
    product0 = shifted0 * mac_y1;
    shifted1 = ((sint32)product0 >> 12u);
    sum0 = mac_y0 + shifted1;
    mac_z1 = xport_gte_read_data(27u);
    product0 = shifted0 * mac_z1;
    shifted0 = ((sint32)product0 >> 12u);
    sum1 = mac_z0 + shifted0;
    vector_offset0 = (((sint16)prim->vertex[2]));
    model_load_vector(vertex_base, model->vertex_count, vector_offset0, 0u);
    branch = ((sint32)sum2 >= 0);
    sum3 = sum2 + 0u;
    if (branch)
        goto height_uv1_u_depth;
    difference = -sum3;
    if (((0u ^ sum3) & (0u ^ difference) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C984u);
    sum3 = difference;
height_uv1_u_depth:;
    xport_gte_mvmva(0x480012u);
    branch = ((sint32)sum1 >= 0);
    sum4 = sum1 + 0u;
    if (branch)
        goto height_uv1_u_test;
    difference = -sum4;
    if (((0u ^ sum4) & (0u ^ difference) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C994u);
    sum4 = difference;
height_uv1_u_test:;
    operand0 = ((sint32)sum3 < (sint32)sum4);
    branch = (operand0 != 0u);
    shifted0 = (sum1 << 7u);
    if (branch)
        goto height_uv1_u_divide;
    if (sum2 == 0u)
        component = (sint32)shifted0 < 0 ? 1u : 0xFFFFFFFFu;
    else if (shifted0 == 0x80000000u && sum2 == 0xFFFFFFFFu)
        component = 0x80000000u;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum2);
    goto height_uv1_u_apply;
height_uv1_u_divide:;
    shifted0 = (sum2 << 7u);
    if (sum1 == 0u)
        component = (sint32)shifted0 < 0 ? 1u : 0xFFFFFFFFu;
    else if (shifted0 == 0x80000000u && sum1 == 0xFFFFFFFFu)
        component = 0x80000000u;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum1);
height_uv1_u_apply:;
    u = component + 0x80u;
    if ((~(component ^ 0x80u) & (component ^ u) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C9B8u);
    poly_ft3->p[1].uv.u = u;
    branch = ((sint32)sum0 >= 0);
    sum2 = sum0 + 0u;
    if (branch)
        goto height_uv1_v_depth;
    difference = -sum2;
    if (((0u ^ sum2) & (0u ^ difference) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C9C8u);
    sum2 = difference;
height_uv1_v_depth:;
    branch = ((sint32)sum1 >= 0);
    sum3 = sum1 + 0u;
    if (branch)
        goto height_uv1_v_test;
    difference = -sum3;
    if (((0u ^ sum3) & (0u ^ difference) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001C9D4u);
    sum3 = difference;
height_uv1_v_test:;
    operand0 = ((sint32)sum2 < (sint32)sum3);
    branch = (operand0 != 0u);
    shifted0 = (sum1 << 7u);
    if (branch)
        goto height_uv1_v_divide;
    if (sum0 == 0u)
        component = (sint32)shifted0 < 0 ? 1u : 0xFFFFFFFFu;
    else if (shifted0 == 0x80000000u && sum0 == 0xFFFFFFFFu)
        component = 0x80000000u;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum0);
    goto height_uv1_v_scale;
height_uv1_v_divide:;
    shifted0 = (sum0 << 7u);
    if (sum1 == 0u)
        component = (sint32)shifted0 < 0 ? 1u : 0xFFFFFFFFu;
    else if (shifted0 == 0x80000000u && sum1 == 0xFFFFFFFFu)
        component = 0x80000000u;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum1);
height_uv1_v_scale:;
    tex_v_bits = (((const MODEL_SOURCE_HEIGHT *)prim)->base_v | (((const MODEL_SOURCE_HEIGHT *)prim)->height << 8u));
    shifted0 = (tex_v_bits >> 8u);
    operand0 = shifted0 - component;
    if (((shifted0 ^ component) & (shifted0 ^ operand0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CA00u);
    branch = ((sint32)operand0 >= 0);
    bits = tex_v_bits & 0x00FFu;
    if (branch)
        goto height_uv1_v_apply;
    operand0 = 0u + 0u;
height_uv1_v_apply:;
    v = operand0 + bits;
    if ((~(operand0 ^ bits) & (operand0 ^ v) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CA10u);
    poly_ft3->p[1].uv.v = v;
    vector_offset0 = ((const MODEL_SOURCE_MULTI_INDEX *)prim)->extra_idx[2];
    mac_x0 = xport_gte_read_data(25u);
    mac_y0 = xport_gte_read_data(26u);
    mac_z0 = xport_gte_read_data(27u);
    model_load_vector(n_base, model->n_count, vector_offset0, 0u);
    xport_gte_mvmva(0x486012u);
    mac_x1 = xport_gte_read_data(25u);
    product0 = mac_x1 * mac_x0;
    mac_y1 = xport_gte_read_data(26u);
    product1 = mac_y1 * mac_y0;
    sum0 = product0 + product1;
    mac_z1 = xport_gte_read_data(27u);
    product0 = mac_z1 * mac_z0;
    sum0 = sum0 + product0;
    shifted0 = ((sint32)sum0 >> 11u);
    mac_x1 = xport_gte_read_data(25u);
    product0 = shifted0 * mac_x1;
    shifted1 = ((sint32)product0 >> 12u);
    sum2 = mac_x0 + shifted1;
    mac_y1 = xport_gte_read_data(26u);
    product0 = shifted0 * mac_y1;
    shifted1 = ((sint32)product0 >> 12u);
    sum0 = mac_y0 + shifted1;
    mac_z1 = xport_gte_read_data(27u);
    product0 = shifted0 * mac_z1;
    shifted0 = ((sint32)product0 >> 12u);
    sum1 = mac_z0 + shifted0;
    branch = ((sint32)sum2 >= 0);
    sum3 = sum2 + 0u;
    if (branch)
        goto height_uv2_u_depth;
    difference = -sum3;
    if (((0u ^ sum3) & (0u ^ difference) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CACCu);
    sum3 = difference;
height_uv2_u_depth:;
    branch = ((sint32)sum1 >= 0);
    sum4 = sum1 + 0u;
    if (branch)
        goto height_uv2_u_test;
    difference = -sum4;
    if (((0u ^ sum4) & (0u ^ difference) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CAD8u);
    sum4 = difference;
height_uv2_u_test:;
    operand0 = ((sint32)sum3 < (sint32)sum4);
    branch = (operand0 != 0u);
    shifted0 = (sum1 << 7u);
    if (branch)
        goto height_uv2_u_divide;
    if (sum2 == 0u)
        component = (sint32)shifted0 < 0 ? 1u : 0xFFFFFFFFu;
    else if (shifted0 == 0x80000000u && sum2 == 0xFFFFFFFFu)
        component = 0x80000000u;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum2);
    goto height_uv2_u_apply;
height_uv2_u_divide:;
    shifted0 = (sum2 << 7u);
    if (sum1 == 0u)
        component = (sint32)shifted0 < 0 ? 1u : 0xFFFFFFFFu;
    else if (shifted0 == 0x80000000u && sum1 == 0xFFFFFFFFu)
        component = 0x80000000u;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum1);
height_uv2_u_apply:;
    u = component + 0x80u;
    if ((~(component ^ 0x80u) & (component ^ u) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CAFCu);
    poly_ft3->p[2].uv.u = u;
    branch = ((sint32)sum0 >= 0);
    sum2 = sum0 + 0u;
    if (branch)
        goto height_uv2_v_depth;
    difference = -sum2;
    if (((0u ^ sum2) & (0u ^ difference) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CB0Cu);
    sum2 = difference;
height_uv2_v_depth:;
    branch = ((sint32)sum1 >= 0);
    sum3 = sum1 + 0u;
    if (branch)
        goto height_uv2_v_test;
    difference = -sum3;
    if (((0u ^ sum3) & (0u ^ difference) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CB18u);
    sum3 = difference;
height_uv2_v_test:;
    operand0 = ((sint32)sum2 < (sint32)sum3);
    branch = (operand0 != 0u);
    shifted0 = (sum1 << 7u);
    if (branch)
        goto height_uv2_v_divide;
    if (sum0 == 0u)
        component = (sint32)shifted0 < 0 ? 1u : 0xFFFFFFFFu;
    else if (shifted0 == 0x80000000u && sum0 == 0xFFFFFFFFu)
        component = 0x80000000u;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum0);
    goto height_uv2_v_scale;
height_uv2_v_divide:;
    shifted0 = (sum0 << 7u);
    if (sum1 == 0u)
        component = (sint32)shifted0 < 0 ? 1u : 0xFFFFFFFFu;
    else if (shifted0 == 0x80000000u && sum1 == 0xFFFFFFFFu)
        component = 0x80000000u;
    else
        component = (uint32)(((sint32)shifted0) / (sint64)(sint32)sum1);
height_uv2_v_scale:;
    tex_v_bits = (((const MODEL_SOURCE_HEIGHT *)prim)->base_v | (((const MODEL_SOURCE_HEIGHT *)prim)->height << 8u));
    shifted0 = (tex_v_bits >> 8u);
    operand0 = shifted0 - component;
    if (((shifted0 ^ component) & (shifted0 ^ operand0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CB44u);
    branch = ((sint32)operand0 >= 0);
    bits = tex_v_bits & 0x00FFu;
    if (branch)
        goto height_uv2_v_apply;
    operand0 = 0u + 0u;
height_uv2_v_apply:;
    poly_ft3 = (POLY_FT3 *)poly_data;
    v = operand0 + bits;
    if ((~(operand0 ^ bits) & (operand0 ^ v) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CB54u);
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
    sum0 = packet_offset + 0x20u;
    if ((~(packet_offset ^ 0x20u) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CB90u);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0x14u;
    if ((~(src_offset ^ 0x14u) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CB98u);
    src_offset = sum0;
    if (branch)
    {
        branch = model_clip_triangle(MODEL_CLIP_FT3, model, prim, poly_data, rgbc_word0, vector_offset0, ordering_base, ordering_shift, host_ordering);
        if (branch)
            goto reload_vector_streams;
        goto load_prim;
    }
    psx_gte_snapshot(&snapshot);
    (void)NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    gte_mac0 = snapshot.mac0;
    branch = (gte_mac0 <= 0);
    if (branch)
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
    sum0 = packet_offset + 0x20u;
    if ((~(packet_offset ^ 0x20u) & (packet_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CBDCu);
    packet_offset = sum0;
    branch = (gte_flags < 0);
    sum0 = src_offset + 0x14u;
    if ((~(src_offset ^ 0x14u) & (src_offset ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CBE4u);
    src_offset = sum0;
    if (branch)
        goto load_prim;
    psx_gte_snapshot(&snapshot);
    (void)NormalClip(snapshot.sxy[0], snapshot.sxy[1], snapshot.sxy[2]);
    psx_gte_snapshot(&snapshot);
    gte_mac0 = snapshot.mac0;
    branch = (gte_mac0 <= 0);
    if (branch)
        goto load_prim;
    poly_ft3 = (POLY_FT3 *)poly_data;
    material_bits = ((const MODEL_SOURCE_TEXTURED *)prim)->material;
    bits = material_bits & 0x3FFFu;
    XASSERT(bits < model->material_count);
    if (bits >= model->material_count || model->materials[bits] == NULL)
        game_fatal("Invalid model material");
    tex = model->materials[bits];
    bits = material_bits & 0xC000u;
    tex_attrs = (tex->page | ((uint32)tex->clut << 16u));
    shifted0 = (bits >> 9u);
    tex_attr0 = (tex_attrs >> 16u);
    tex_attr1 = tex_attrs | shifted0;
    poly_ft3->p[1].attr = tex_attr1;
    poly_ft3->p[0].attr = tex_attr0;
    base_uv = tex->uv.uv;
    uv3 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[0].uv;
    uv2 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[1].uv;
    uv0 = ((const MODEL_SOURCE_TEXTURED *)prim)->uv[2].uv;
    uv1 = uv3 + base_uv;
    if ((~(uv3 ^ base_uv) & (uv3 ^ uv1) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CC40u);
    uv3 = uv2 + base_uv;
    if ((~(uv2 ^ base_uv) & (uv2 ^ uv3) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CC44u);
    uv2 = uv0 + base_uv;
    if ((~(uv0 ^ base_uv) & (uv0 ^ uv2) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CC48u);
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
    (void)AverageZ3(snapshot.sz[1], snapshot.sz[2], snapshot.sz[3]);
    psx_gte_snapshot(&snapshot);
    ot_depth = snapshot.otz & 0xFFFFu;
link_prim_and_prefetch:;
    branch = (remaining_count == 0u);
    rgbc_word0 = (ot_depth >> (ordering_shift & 31u));
    if (branch)
        goto link_last_prim;
    shifted0 = (rgbc_word0 << 2u);
    sum0 = ordering_base + shifted0;
    if ((~(ordering_base ^ shifted0) & (ordering_base ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CC80u);
    next_prim = model_src_at(model, src_offset);
    memcpy(&packed_offsets0, next_prim->vertex, sizeof(uint32));
    memcpy(&packed_offsets1, &next_prim->vertex[2], sizeof(uint32));
    vector_offset1 = (packed_offsets0 >> 16u);
    vector_offset2 = packed_offsets0 & 0xFFFFu;
    vector_offset0 = (packed_offsets1 >> 16u);
    vector_offset3 = packed_offsets1 & 0xFFFFu;
    model_load_vector(vertex_base, model->vertex_count, vector_offset2, 0u);
    model_load_vector(vertex_base, model->vertex_count, vector_offset1, 2u);
    model_load_vector(vertex_base, model->vertex_count, vector_offset3, 4u);
    rgbc_word0 = next_prim->color.rgbc;
    sum1 = remaining_count + 0xffffffffu;
    if ((~(remaining_count ^ 0xffffffffu) & (remaining_count ^ sum1) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CCC4u);
    remaining_count = sum1;
    xport_gte_execute(0x280030u);
    operand0 = *tag;
    old_link = *video_ordering_slot(host_ordering, (sint32)sum0 / 4);
    shifted0 = (operand0 >> 24u);
    shifted0 = (shifted0 << 24u);
    link_tag = shifted0 | old_link;
    *tag = link_tag;
    packet_link = gpu_packet_link((uintptr)poly_data);
    (void)(*video_ordering_slot(host_ordering, (sint32)sum0 / 4) = packet_link);
    prim = next_prim;
    src_step = model_prim_formats[(rgbc_word0 >> 26u) & 15u].src_size;
    packet_step = model_prim_formats[(rgbc_word0 >> 26u) & 15u].packet_size;
    if (((rgbc_word0 >> 26u) & 15u) == 10u)
    {
        src_step += prim->argument.run_count * 4u;
        packet_step += prim->argument.run_count * 40u;
    }
    if (src_step > model->prim_bytes - src_offset || packet_offset > model->packet_capacity || packet_step > model->packet_capacity - packet_offset)
        game_fatal("Invalid model draw stream span");
    poly_data = packet_data + packet_offset;
    tag = (uint32 *)poly_data;
    poly_f3 = (POLY_F3 *)poly_data;
    switch (model_prim_formats[(rgbc_word0 >> 26u) & 15u].build)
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
            if (alternate_draw != 0u)
                goto draw_f3;
            goto draw_f3_special;
        case MODEL_BUILD_FT3_MATERIAL_SPECIAL:
            if (alternate_draw != 0u)
                goto draw_ft3_uv;
            goto draw_ft3_material_special;
        case MODEL_BUILD_LINE_F2:
            goto draw_line_f2;
        case MODEL_BUILD_FT3_SPECIAL:
            if (alternate_draw != 0u)
                goto draw_ft3;
            goto draw_ft3_special;
        case MODEL_BUILD_G3_SPECIAL:
            if (alternate_draw != 0u)
                goto draw_g3_special_alt;
            goto draw_g3_special;
        case MODEL_BUILD_GT3_MATERIAL_SPECIAL:
            if (alternate_draw != 0u)
                goto draw_gt3_material_alt;
            goto draw_gt3_material_special;
        case MODEL_BUILD_FT4_RUN:
            goto queue_ft4_run;
        case MODEL_BUILD_GT3_SPECIAL:
            if (alternate_draw != 0u)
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
    shifted0 = (rgbc_word0 << 2u);
    sum0 = ordering_base + shifted0;
    if ((~(ordering_base ^ shifted0) & (ordering_base ^ sum0) & 0x80000000u) != 0u)
        xport_mips_overflow_exception(0x8001CD10u);
    operand0 = *tag;
    old_link = *video_ordering_slot(host_ordering, (sint32)sum0 / 4);
    shifted0 = (operand0 >> 24u);
    shifted0 = (shifted0 << 24u);
    link_tag = shifted0 | old_link;
    *tag = link_tag;
    packet_link = gpu_packet_link((uintptr)poly_data);
    (void)(*video_ordering_slot(host_ordering, (sint32)sum0 / 4) = packet_link);
finish_draw:;
    return;
}

void model_draw(MODEL *model, const MATRIX *matrix, uint32 *ordering)
{
    FUNCTION_MARKER(0x8001BE5Cu, "SLUS_005.10");
    XASSERT(ordering != NULL);
    if (ordering == NULL)
        game_fatal("Missing native model ordering table");
    model_draw_packets(model, matrix, ordering);
}

void model_destroy(MODEL *model)
{
    uint32 idx;
    uint8 *packets;
    FUNCTION_MARKER(0x8001BDDCu, "SLUS_005.10");
    if (model == NULL)
        return;
    idx = video_state.ot_buffer_idx;
    XASSERT(idx < 2u);
    if (idx >= 2u)
        abort();
    packets = model->packets[idx];
    if (packets != NULL)
        video_defer_packets(packets);
    idx = video_state.ot_buffer_idx;
    XASSERT(idx < 2u);
    if (idx >= 2u)
        abort();
    packets = model->packets[1u - idx];
    if (packets != NULL)
        gpu_packet_free(packets);
    free(model->materials);
    free(model);
}
