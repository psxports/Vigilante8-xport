#include <stdlib.h>
#include <string.h>

#include "texture.h"
#include "game.h"
#include "psx_gpu.h"

uint32 tex_rects(const TEXTURE *tex, PSX_RECT *rect, PSX_RECT *pal)
{
    FUNCTION_MARKER(0x800188EC, "SLUS_005.10");
    uint32 result = tex->page;
    uint32 depth = result >> 7 & 3;
    if (rect != NULL)
    {
        rect->x = ((result & 15) << 6) + ((uint32)tex->uv.u >> (2 - (result >> 7) & 31));
        rect->y = (((uint32)tex->page & 16) << 4) + ((uint32)tex->uv.uv >> 8);
        rect->w = (uint32)(tex->width >> (2 - depth & 31));
        result = tex->height;
        rect->h = result;
    }
    if (pal != NULL)
    {
        pal->x = (tex->clut & 63) << 4;
        pal->y = tex->clut >> 6;
        pal->w = (depth != 0 ? 256 : 16);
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

    return upload->pal_rect;
}

void tex_parse_data(TIM_IMAGE *parsed, const void *data, size_t bytes)
{
    const uint8 *src = data;
    TIM_IMAGE decoded = {0};
    size_t offset = 8, block_size;
    XASSERT(((parsed) && (src)) && (bytes >= 8u));
    memcpy(&decoded.flags, src + 4, sizeof(decoded.flags));
    if ((decoded.flags & 8) != 0)
    {
        if (!gpu_read_tim_block_header(src + offset, bytes - offset, &decoded.pal_rect, &block_size) || block_size > bytes - offset)
            XASSERT(0 && "Invalid TIM palette header");
        decoded.pal_pix = src + offset + 12;
        decoded.pal_bytes = bytes - offset - 12u;
        offset += block_size;
    }
    if (!gpu_read_tim_block_header(src + offset, bytes - offset, &decoded.bitmap_rect, &block_size))
        XASSERT(0 && "Invalid TIM bitmap header");
    decoded.bitmap_pix = src + offset + 12;
    decoded.bitmap_bytes = bytes - offset - 12u;
    *parsed = decoded;
}

static void upload_vram_pix(VRAM_NODE *allocation, const uint8 *pix, size_t bytes)
{
    if (gpu_load_image_span(&allocation->area, pix, bytes) < 0)
        XASSERT(0 && "Invalid texture pixel span");
}

void tex_load_image(const TIM_IMAGE *src, TEXTURE *output)
{
    VRAM_NODE *pal = NULL, *bitmap;
    uint32 width, stored_width, shift;
    tex_upload_state.flags = src->flags;
    tex_upload_state.pal_pix = src->pal_pix;
    tex_upload_state.bitmap_pix = src->bitmap_pix;
    tex_upload_state.pal_bytes = src->pal_bytes;
    tex_upload_state.bitmap_bytes = src->bitmap_bytes;
    tex_upload_state.pal_rect = NULL;
    tex_upload_state.bitmap_rect = NULL;
    if ((src->flags & 8) != 0)
    {
        stored_width = src->pal_rect.w;
        width = stored_width;
        if ((src->flags & 0x10) != 0)
            width = (sint32)stored_width < 17 ? 16 : 256;
        pal = vram_allocate(width, src->pal_rect.h, 16, 1, stored_width, 1);
        upload_vram_pix(pal, src->pal_pix, src->pal_bytes);
        output->clut = GetClut(pal->area.x, pal->area.y);
    }
    else
        output->clut = 0;
    bitmap = vram_allocate(src->bitmap_rect.w, src->bitmap_rect.h, 64, 256, 64u << (src->flags & 3), 256);
    upload_vram_pix(bitmap, src->bitmap_pix, src->bitmap_bytes);
    tex_upload_state.pal_rect = pal;
    tex_upload_state.bitmap_rect = bitmap;
    output->page = GetTPage(src->flags & 3, 0, bitmap->area.x, bitmap->area.y);
    shift = 2 - (src->flags & 3) & 31;
    output->uv.uv = (uint16)(((uint16)bitmap->area.x & 0x3Fu) << shift | (uint32)(uint8)bitmap->area.y << 8);
    output->width = (uint16)((uint32)(sint32)bitmap->area.w << shift);
    output->height = bitmap->area.h;
    output->ready = 1;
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
    tex_upload_state.pal_bytes = 0;
    tex_upload_state.bitmap_pix = NULL;
    tex_upload_state.bitmap_bytes = 0;
}

uint32 tex_release(TEXTURE *desc)
{
    uint32 x, y, clut;
    FUNCTION_MARKER(0x8001884C, "SLUS_005.10");
    if (desc->ready == 0)
        return 1;
    clut = desc->clut;
    x = (((uint32)desc->page & 15) << 6) + (((uint32)desc->uv.uv & 255) >> (2 - ((uint32)desc->page >> 7) & 31));
    y = (((uint32)desc->page & 16) << 4) + ((uint32)desc->uv.uv >> 8);
    if (clut != 0)
        vram_release_clut(clut);
    desc->ready = 0;
    return vram_release_at(x, y);
}

void tex_shade_pal(const uint8 *src, size_t bytes, sint32 count, uint16 *output, uint32 blend)
{
    FUNCTION_MARKER(0x800189AC, "SLUS_005.10");
    sint32 idx;
    uint32 color, rgb, channel, packed, shaded;
    XASSERT((count <= 0) || (((src) && (output)) && ((size_t)count <= bytes / 2u)));
    for (idx = 0; idx < count; ++idx)
    {
        color = src[(size_t)idx * 2u] | src[(size_t)idx * 2u + 1u] << 8;
        if (color == 0)
        {
            output[idx] = 0;
            continue;
        }
        rgb = 0;
        for (channel = 0; channel < 3; ++channel)
        {
            rgb |= ((color >> (channel * 5) & 31) * 255 / 31) << (channel * 8);
        }
        xport_gte_write_data(6, rgb);
        xport_gte_write_data(8, blend);
        xport_gte_execute(0x00780010);
        shaded = xport_gte_read_data(22);
        packed = color & 0x8000;
        for (channel = 0; channel < 3; ++channel)
        {
            packed |= (((shaded >> (channel * 8) & 255) * 31 + 128) / 255) << (channel * 5);
        }
        output[idx] = (uint16)packed;
    }
}

uint32 spr_build_packet(SPRITE_PACKET *packet, const TEXTURE *tex)
{
    uint32 val;
    packet->page.tag = 0x01000000;
    packet->page.code[0] = tex->page & 0x9FF | 0xE1000400;
    packet->spr.tag = 0x04000000;
    packet->spr.rgbc.code = 101;
    val = tex->clut;
    packet->spr.p[0].attr = (uint16)val;
    packet->spr.w = tex->width;
    packet->spr.h = tex->height;
    val = tex->uv.uv;
    packet->spr.p[0].uv.uv = (uint16)val;
    return MargePrimNative(&packet->page.tag, &packet->spr.tag);
}

uint32 spr_load_image(SPRITE_PACKET *packet, const TIM_IMAGE *image, TEXTURE *output, uint32 x, uint32 y)
{
    uint32 result;
    tex_load_image(image, output);
    result = spr_build_packet(packet, output);
    packet->spr.p[0].xy.x = (sint16)x;
    packet->spr.p[0].xy.y = (sint16)y;
    return result;
}
