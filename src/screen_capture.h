#ifndef SCREEN_CAPTURE_H
#define SCREEN_CAPTURE_H

#include "psx.h"
#include "vram.h"

typedef struct SCREEN_CAPTURE
{
    sint32 src_x;
    sint32 src_y;
    uint32 viewport_x;
    uint32 viewport_y;
    VRAM_NODE *working;
    VRAM_NODE *saved;
    DR_ENV environment;
} SCREEN_CAPTURE;

SCREEN_CAPTURE *scr_capture_create(const PSX_RECT *rect, uint32 x, uint32 y, uint32 color);
void scr_capture_draw(SCREEN_CAPTURE *capture, uint32 disp);
uint32 scr_capture_restore(const SCREEN_CAPTURE *capture);
uint32 scr_capture_destroy(SCREEN_CAPTURE *capture, uint32 result);

#endif
