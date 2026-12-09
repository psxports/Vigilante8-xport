#ifndef VIDEO_H
#define VIDEO_H

#include "psx.h"
#include "vram.h"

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
uint32 *video_ordering_try_slot(uint32 *origin, sint64 displacement);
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

typedef struct FRAME_CALLBACKS
{
    PsxInterruptCallback flip_prev;
    PsxInterruptCallback transition_prev;
    DISPENV *disp;
    uint32 *ordering;
    uint32 flipped;
    uint32 drawn;
} FRAME_CALLBACKS;

extern FRAME_CALLBACKS frame_callbacks;

void frame_flip(void);
uint32 frame_wait_for_flip(void);
void frame_submit(DISPENV *disp, DRAWENV *draw, uint32 *ordering, uint32 *end);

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

uint32 bitmap_draw(const void *asset, uint32 bytes_available, const PSX_RECT *src, const PSX_RECT *clip, uint32 flags);
uint32 bitmap_draw_img(const void *asset, uint32 bytes, uint32 x, uint32 y, const PSX_RECT *clip, uint32 flags);

void video_setup_bitmap_draw(void);
void video_setup_bitmap_disp(uint32 flags);

#endif
