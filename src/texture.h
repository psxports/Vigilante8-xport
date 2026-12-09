#ifndef TEXTURE_H
#define TEXTURE_H

#include "psx.h"
#include "vram.h"

typedef struct TEXTURE
{
    uint16 ready;
    uint16 width;
    uint16 height;
    UV uv;
    uint16 page;
    uint16 clut;
} TEXTURE;

typedef struct TIM_IMAGE
{
    uint32 flags;
    PSX_RECT pal_rect;
    const uint8 *pal_pix;
    size_t pal_bytes;
    PSX_RECT bitmap_rect;
    const uint8 *bitmap_pix;
    size_t bitmap_bytes;
} TIM_IMAGE;

typedef struct TEXTURE_UPLOAD
{
    uint32 flags;
    VRAM_NODE *pal_rect;
    const uint8 *pal_pix;
    size_t pal_bytes;
    VRAM_NODE *bitmap_rect;
    const uint8 *bitmap_pix;
    size_t bitmap_bytes;
} TEXTURE_UPLOAD;

extern TEXTURE_UPLOAD tex_upload_state;
extern TEXTURE_UPLOAD *level_tex_upload;

extern TEXTURE fallback_tex;

VRAM_NODE *tex_pal_rect(const TEXTURE_UPLOAD *upload);
void tex_parse_data(TIM_IMAGE *parsed, const void *data, size_t bytes);
void tex_load_data(const void *data, size_t bytes, TEXTURE *output);
void tex_load_image(const TIM_IMAGE *src, TEXTURE *output);
void tex_forget_src(void);
void tex_shade_pal(const uint8 *src, size_t bytes, sint32 count, uint16 *output, uint32 blend);

uint32 tex_rects(const TEXTURE *tex, PSX_RECT *rect, PSX_RECT *pal);
uint32 tex_release(TEXTURE *tex);

typedef struct SPRITE_PACKET
{
    DR_TPAGE page;
    SPRT spr;
} SPRITE_PACKET;

uint32 spr_build_packet(SPRITE_PACKET *packet, const TEXTURE *tex);
uint32 spr_load_image(SPRITE_PACKET *packet, const TIM_IMAGE *image, TEXTURE *output, uint32 x, uint32 y);

#endif
