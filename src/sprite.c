#include "sprite.h"

uint32 spr_build_packet(SPRITE_PACKET *packet, const TEXTURE *tex)
{
    uint32 val;
    packet->page.tag = 0x01000000u;
    val = tex->page;
    packet->spr.tag = 0x04000000u;
    packet->spr.rgbc.code = 101u;
    packet->page.code[0] = (val & 0x9FFu) | 0xE1000400u;
    val = tex->clut;
    packet->spr.p[0].attr = (uint16)val;
    val = tex->width;
    packet->spr.w = (sint16)val;
    val = tex->height;
    packet->spr.h = (sint16)val;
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
