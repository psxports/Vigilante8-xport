#ifndef VIDEO_STATE_H
#define VIDEO_STATE_H

#include "psx.h"

typedef struct VIDEO_STATE
{
    uint32 ot_buffer_idx;
    uint32 scene_buffer_idx;
    uint32 split_layout;
    uint8 lod_scale;
    DRAWENV draw_env[10];
    DISPENV disp_env[2];
    uint32 *ordering;
    uint32 overlay_ordering;
} VIDEO_STATE;

extern VIDEO_STATE video_state;

void video_ordering_reset(void);
uint32 *video_ordering_slot(uint32 *origin, sint64 displacement);
void video_select_buffer(uint32 idx);
void video_swap_buffer(void);
void video_draw_solid_rect(const PSX_RECT *rect, uint32 color);
void video_draw_blended_rect(const PSX_RECT *rect, uint32 color);
void video_draw_line(uint32 x0, uint32 y0, uint32 x1, uint32 y1, uint32 color);
void video_draw_border(const PSX_RECT *rect, uint32 color);

void video_defer_packets(void *allocation);
void video_release_deferred(uint32 idx);
void video_discard_deferred(void);

#endif
