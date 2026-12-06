#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "texture.h"
#include "psx_gpu.h"

uint32 tex_rects(const TEXTURE *tex, PSX_RECT *rect, PSX_RECT *pal)
{
    FUNCTION_MARKER(0x800188EC, "SLUS_005.10");
    uint32 result = tex->page;
    uint32 page = result;
    uint32 depth = (page >> 7) & 3;
    if (rect != NULL)
    {
        uint32 u = tex->uv.u;
        uint32 shift = (2 - (page >> 7)) & 31;
        uint32 val = ((page & 15) << 6) + (u >> shift);
        uint32 uv;
        rect->x = val;
        page = tex->page;
        uv = tex->uv.uv;
        val = ((page & 16) << 4) + (uv >> 8);
        rect->y = val;
        val = tex->width >> ((2 - depth) & 31);
        rect->w = val;
        result = tex->height;
        rect->h = result;
    }
    if (pal != NULL)
    {
        uint32 val = (tex->clut & 63) << 4;
        pal->x = val;
        val = tex->clut >> 6;
        pal->y = val;
        val = depth != 0 ? 256 : 16;
        pal->w = val;
        result = 1;
        pal->h = 1;
    }
    return result;
}

TEXTURE fallback_tex;
TEXTURE_UPLOAD tex_upload_state;
TEXTURE_UPLOAD *level_tex_upload;

VRAM_NODE *tex_pal_rect(const TEXTURE_UPLOAD *upload)
{
    XASSERT(upload->pal_rect != NULL);
    if (upload->pal_rect == NULL)
        abort();
    return upload->pal_rect;
}

void tex_parse_data(TIM_IMAGE *parsed, const void *data, size_t bytes)
{
    const uint8 *src = (const uint8 *)data;
    TIM_IMAGE decoded = {0};
    size_t offset = 8u, block_size;
    if (!parsed || !src || bytes < 8u)
        (void)game_fatal("Truncated TIM header");
    memcpy(&decoded.flags, src + 4u, sizeof(decoded.flags));
    if ((decoded.flags & 8u) != 0u)
    {
        if (!gpu_read_tim_block_header(src + offset, bytes - offset, &decoded.pal_rect, &block_size) || block_size > bytes - offset)
            (void)game_fatal("Invalid TIM palette header");
        decoded.pal_pix = src + offset + 12u;
        decoded.pal_bytes = bytes - offset - 12u;
        offset += block_size;
    }
    if (!gpu_read_tim_block_header(src + offset, bytes - offset, &decoded.bitmap_rect, &block_size))
        (void)game_fatal("Invalid TIM bitmap header");
    decoded.bitmap_pix = src + offset + 12u;
    decoded.bitmap_bytes = bytes - offset - 12u;
    *parsed = decoded;
}

static void upload_vram_pix(VRAM_NODE *allocation, const uint8 *pix, size_t bytes)
{
    if (gpu_load_image_span(&allocation->area, pix, bytes) < 0)
        (void)game_fatal("Invalid texture pixel span");
}

void tex_load_image(const TIM_IMAGE *src, TEXTURE *output)
{
    VRAM_NODE *pal = NULL, *bitmap;
    uint32 width, height, stored_width, shift;
    tex_upload_state.flags = src->flags;
    tex_upload_state.pal_pix = src->pal_pix;
    tex_upload_state.bitmap_pix = src->bitmap_pix;
    tex_upload_state.pal_bytes = src->pal_bytes;
    tex_upload_state.bitmap_bytes = src->bitmap_bytes;
    tex_upload_state.pal_rect = NULL;
    tex_upload_state.bitmap_rect = NULL;
    if ((src->flags & 8u) != 0u)
    {
        stored_width = (src->pal_rect.w);
        width = stored_width;
        if ((src->flags & 0x10u) != 0u)
            width = (sint32)stored_width < 17 ? 16u : 256u;
        height = (src->pal_rect.h);
        pal = vram_allocate(width, height, 16u, 1u, stored_width, 1u);
        upload_vram_pix(pal, src->pal_pix, src->pal_bytes);
        output->clut = GetClut(pal->area.x, pal->area.y);
    }
    else
        output->clut = 0u;
    width = (src->bitmap_rect.w);
    height = (src->bitmap_rect.h);
    stored_width = 64u << (src->flags & 3u);
    bitmap = vram_allocate(width, height, 64u, 256u, stored_width, 256u);
    upload_vram_pix(bitmap, src->bitmap_pix, src->bitmap_bytes);
    tex_upload_state.pal_rect = pal;
    tex_upload_state.bitmap_rect = bitmap;
    output->page = GetTPage((src->flags & 3u), 0, bitmap->area.x, bitmap->area.y);
    shift = (2u - (src->flags & 3u)) & 31u;
    output->uv.uv = (uint16)((((uint16)bitmap->area.x & 0x3Fu) << shift) | ((uint32)(uint8)bitmap->area.y << 8u));
    output->width = (uint16)((uint32)(sint32)bitmap->area.w << shift);
    height = (uint16)bitmap->area.h;
    output->ready = 1u;
    output->height = (uint16)height;
}

void tex_load_data(const void *data, size_t bytes, TEXTURE *output)
{
    TIM_IMAGE src;
    tex_parse_data(&src, data, bytes);
    tex_load_image(&src, output);
}

void tex_forget_src(void)
{
    tex_upload_state.pal_pix = NULL;
    tex_upload_state.pal_bytes = 0u;
    tex_upload_state.bitmap_pix = NULL;
    tex_upload_state.bitmap_bytes = 0u;
}

uint32 tex_release(TEXTURE *desc)
{
    uint32 page, pos, shift, x, y, clut;
    FUNCTION_MARKER(0x8001884C, "SLUS_005.10");
    if (desc->ready == 0u)
        return 1u;
    page = desc->page;
    pos = desc->uv.uv;
    shift = (2u - (page >> 7)) & 31u;
    clut = desc->clut;
    x = ((page & 15u) << 6) + ((pos & 255u) >> shift);
    y = ((page & 16u) << 4) + (pos >> 8);
    if (clut != 0u)
        (void)vram_release_clut(clut);
    desc->ready = 0u;
    return vram_release_at(x, y);
}

void tex_shade_pal(const uint8 *src, size_t bytes, sint32 count, uint16 *output, uint32 blend)
{
    FUNCTION_MARKER(0x800189ACu, "SLUS_005.10");
    sint32 idx;
    uint32 color, rgb, channel, packed, shaded;
    if (count > 0 && (!src || !output || (size_t)count > bytes / 2u))
        (void)game_fatal("Invalid palette source span");
    for (idx = 0; idx < count; ++idx)
    {
        color = src[(size_t)idx * 2u] | (src[(size_t)idx * 2u + 1u] << 8u);
        if (color == 0u)
        {
            output[idx] = 0u;
            continue;
        }
        rgb = 0u;
        for (channel = 0u; channel < 3u; ++channel)
            rgb |= ((((color >> (channel * 5u)) & 31u) * 255u) / 31u) << (channel * 8u);
        xport_gte_write_data(6u, rgb);
        xport_gte_write_data(8u, blend);
        xport_gte_execute(0x00780010u);
        shaded = xport_gte_read_data(22u);
        packed = color & 0x8000u;
        for (channel = 0u; channel < 3u; ++channel)
            packed |= (((((shaded >> (channel * 8u)) & 255u) * 31u) + 128u) / 255u) << (channel * 5u);
        output[idx] = (uint16)packed;
    }
}
