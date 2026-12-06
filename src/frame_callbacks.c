#include "game.h"
#include "frame_callbacks.h"
#include "psx.h"
#include "xport_trace.h"

FRAME_CALLBACKS frame_callbacks = {NULL, NULL, NULL, NULL, 1, 1};

static void frame_schedule_after_draw(void)
{
    PsxInterruptCallback prev;

    FUNCTION_MARKER(0x800127F4, "SLUS_005.10");
    frame_callbacks.drawn = 1;
    (void)DrawSyncCallback(NULL);
    prev = psx_bios_vsync_callback(frame_flip);
    frame_callbacks.flip_prev = prev;
    return;
}

void frame_flip(void)
{
    DISPENV *disp;
    PsxInterruptCallback prev;
    FUNCTION_MARKER(0x80012710, "SLUS_005.10");
    disp = frame_callbacks.disp;
    frame_callbacks.flipped = 1;
    (void)PutDispEnv(disp);
    DrawOTag(frame_callbacks.ordering);
    prev = frame_callbacks.flip_prev;
    (void)psx_bios_vsync_callback(prev);
    prev = frame_callbacks.flip_prev;
    if (prev != NULL)
        prev();
}

static void frame_draw_complete(void)
{
    (void)frame_schedule_after_draw();
}

void frame_submit(DISPENV *disp, DRAWENV *draw, uint32 *ordering, uint32 *end)
{
    DR_ENV *packet = &draw->dr_env;
    uint32 prev, submitted;
    FUNCTION_MARKER(0x80012828u, "SLUS_005.10");
    frame_callbacks.drawn = 0;
    submitted = frame_callbacks.drawn;
    frame_callbacks.disp = disp;
    frame_callbacks.ordering = end;
    frame_callbacks.flipped = submitted;
    SetDrawEnv(packet, draw);
    prev = *end;
    *end = gpu_packet_link((uintptr)packet);
    packet->tag = (packet->tag & 0xFF000000u) | prev;
    (void)DrawSyncCallback(frame_draw_complete);
    DrawOTag(ordering);
}

uint32 frame_wait_for_flip(void)
{
    uint32 ready;
    FUNCTION_MARKER(0x800128BCu, "SLUS_005.10");
    while ((ready = frame_callbacks.flipped) == 0u)
    {
        (void)xport_poll();
        (void)VSync(-1);
    }
    return ready;
}
