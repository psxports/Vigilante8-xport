#ifndef SCENE_BACKGROUND_H
#define SCENE_BACKGROUND_H

#include "psx.h"
#include "texture.h"

typedef struct BACKGROUND_PACKETS
{
    POLY_FT4 backdrop[2][2];
    POLY_F4 horizon[2][2];
    uint32 flash[6];
} BACKGROUND_PACKETS;

extern BACKGROUND_PACKETS background_packets;
extern TEXTURE background_tex;
extern uint32 scene_flash_color;
extern SVECTOR background_vertices[2][3];

void scene_draw_background(void);

void scene_initialize_flash(void);
void scene_link_flash(uint32 *ordering);

#endif
