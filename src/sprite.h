#ifndef SPRITE_H
#define SPRITE_H

#include "texture.h"

typedef struct SPRITE_PACKET
{
    DR_TPAGE page;
    SPRT spr;
} SPRITE_PACKET;

uint32 spr_build_packet(SPRITE_PACKET *packet, const TEXTURE *tex);
uint32 spr_load_image(SPRITE_PACKET *packet, const TIM_IMAGE *image, TEXTURE *output, uint32 x, uint32 y);

#endif
