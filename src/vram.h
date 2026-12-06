#ifndef VRAM_H
#define VRAM_H

#include "psx.h"

typedef struct VRAM_NODE
{
    PSX_RECT area;
    uint32 kind;
    struct VRAM_NODE *parent;
    struct VRAM_NODE *child0;
    struct VRAM_NODE *child1;
} VRAM_NODE;

void vram_destroy(void);
void vram_clear(void);
void vram_initialize_playfield(uint32 clear);
void vram_initialize_menu(uint32 optional_split);
VRAM_NODE *vram_allocate(uint32 width, uint32 height, uint32 width_alignment, uint32 height_alignment, uint32 max_width, uint32 max_height);
uint32 vram_release(VRAM_NODE *node, uint32 result);
uint32 vram_release_at(uint32 x, uint32 y);
uint32 vram_release_clut(uint32 clut);
VRAM_NODE *vram_save_region(uint32 x, uint32 y, uint32 width, uint32 height);
VRAM_NODE *vram_save_rect(const PSX_RECT *rect);
uint32 vram_blit(VRAM_NODE *node, uint32 x, uint32 y);

#endif
