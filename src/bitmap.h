#ifndef BITMAP_H
#define BITMAP_H

#include "psx.h"

uint32 bitmap_draw(const void *asset, uint32 bytes_available, const PSX_RECT *src, const PSX_RECT *clip, uint32 flags);
uint32 bitmap_draw_img(const void *asset, uint32 bytes, uint32 x, uint32 y, const PSX_RECT *clip, uint32 flags);

void video_setup_bitmap_draw(void);
void video_setup_bitmap_disp(uint32 flags);

#endif
