#include "batch.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"
#include "game_movie.h"
#include "psx_press.h"
#include "xport_trace.h"
#include <stdio.h>
#include <stdlib.h>

uint32 sub_800116F4(uint32 bytes);
uint32 sub_8001178C(uint32 count, uint32 size);
void sub_80045088(uint32 allocation);
void sub_80017D5C(void);
uint32 sub_800120D4(void);

sint32 v8_movie_data_path(const char *path, char *source, size_t capacity)
{
    size_t index;
    uint8 character;
    if (path == NULL || source == NULL || capacity < 6)
        return 0;
    source[0] = 'D';
    source[1] = 'A';
    source[2] = 'T';
    source[3] = 'A';
    source[4] = '/';
    for (index = 0; path[index] != 0; ++index)
    {
        if (index >= capacity - 6)
            return 0;
        character = path[index];
        if (character >= 'a' && character <= 'z')
            character -= 'a' - 'A';
        if (character == '\\')
            character = '/';
        source[index + 5] = character;
    }
    source[index + 5] = 0;
    return 1;
}

typedef struct V8_MOVIE_CONTEXT
{
    uint32 mask;
    uint32 prepared;
} V8_MOVIE_CONTEXT;

static void video_game_prepare(V8_MOVIE_CONTEXT *context)
{
    if (!context->prepared)
    {
        (void)sub_80017D5C();
        context->prepared = 1;
    }
}

static sint32 video_game_frame(void *opaque, uint32 number)
{
    video_game_prepare(opaque);
    return 1;
}

static sint32 video_game_tick(void *opaque)
{
    V8_MOVIE_CONTEXT *context = opaque;
    video_game_prepare(context);
    if (context->mask != 0)
        (void)sub_800120D4();
    return 1;
}

static uint32 video_game_buttons(void *opaque, sint32 controller)
{
    V8_MOVIE_CONTEXT *context = opaque;
    uint32 input;
    if (context->mask == 0)
        return 0;
    input = r_u32(0x80065930 + controller * 4);
    return (context->mask & 0xFFFF) != 0 ? input & 0xFFFF : input >> 16;
}

uint32 v8_native_shell_D354(uint32 base, const char *path, uint32 mode, uint32 mask)
{
    V8_MOVIE_CONTEXT context = {0};
    XportFmvPresentation presentation = {0};
    XportFmvPlayback playback = {0};
    uint32 held = mask & 0xFFFF, edges = mask >> 16;
    char source[260];
    sint32 result;
    /* Reviewed callers use RGB24 and either held buttons or rising edges */
    if (mode != 1 || (held != 0 && edges != 0 && held != edges))
    {
        V8_DEBUG_FPRINTF(stderr, "V8: unsupported fullscreen movie arguments mode=%u mask=%08X\n", mode, mask);
        return 0;
    }
    if (!v8_movie_data_path(path, source, sizeof(source)))
    {
        V8_DEBUG_FPRINTF(stderr, "V8: invalid fullscreen movie path\n");
        return 0;
    }
    context.mask = mask;
    presentation.width = 320;
    presentation.height = 240;
    presentation.screen_x = r_s8(0x8006531C);
    presentation.screen_y = r_s8(0x8006531D);
    presentation.controllers = 3;
    presentation.skip_buttons = held | edges;
    presentation.skip_held = held != 0;
    presentation.context = &context;
    presentation.frame = video_game_frame;
    presentation.tick = video_game_tick;
    presentation.read_buttons = video_game_buttons;
    playback.presentation = &presentation;
    playback.preserve_vsync = 1;
    result = xport_fmv_play_configured(source, 0, 0, &playback);
    if (result < 0)
    {
        V8_DEBUG_FPRINTF(stderr, "V8: fullscreen movie playback failed: %s\n", path);
        return 0;
    }
    return result == 1 || result == 2;
}

static uint32 *bitmap_codec_source(uint32 address)
{
    size_t available;
    uint32 *source = psx_addr_available(address, &available);
    if (source == NULL || available < 12)
        abort();
    return source;
}

static void bitmap_upload(PSX_RECT *rectangle, uint32 source)
{
    size_t bytes = 0;
    if (rectangle->w > 0 && rectangle->h > 0)
        bytes = (size_t)rectangle->w * rectangle->h * 2;
    LoadImagePSX(rectangle, psx_addr(source, bytes));
}

static uint32 draw_bitmap(uint32 image, uint32 asset, uint32 source_guest, const PSX_RECT *source_host, uint32 clip_guest, const PSX_RECT *clip_host, uint32 flags)
{
    uint32 workspace, rle, rle_bytes, buffers[2], index = 0;
    uint32 double_buffer = ((flags >> 2) ^ 1) & 1;
    uint32 rgb24 = flags & 1, factor = rgb24 + 2;
    uint32 bytes, skip_bytes, previous, destination, column, row, source, result;
    sint32 source_y, source_height, clip_y, clip_height, bottom;
    sint32 rounded_height, skip, x, width, right, words;
    PSX_RECT rectangle;
    clip_y = clip_host ? clip_host->y : r_s16(clip_guest + 2);
    source_y = source_host ? source_host->y : r_s16(source_guest + 2);
    source_height = source_host ? source_host->h : r_s16(source_guest + 6);
    clip_height = clip_host ? clip_host->h : r_s16(clip_guest + 6);
    bottom = source_y + source_height;
    if (clip_y + clip_height < bottom)
        bottom = clip_y + clip_height;
    rounded_height = (source_height + 15) & ~15;
    workspace = sub_800116F4(0x11000);
    rle_bytes = ((image ? sub_8010638C(asset) : r_u16(asset)) + 64) * 4;
    rle = sub_8001178C(rle_bytes / 4, 4);
    source_y = source_host ? source_host->y : r_s16(source_guest + 2);
    clip_y = clip_host ? clip_host->y : r_s16(clip_guest + 2);
    skip = clip_y - source_y;
    if (skip <= 0)
        skip = 0;
    skip_bytes = (skip * (factor << 4) / 4) << 2;
    ResetCallback();
    DecDCTReset(0);
    bytes = (uint32)rounded_height * (factor << 4);
    DecDCTvlcBuild(psx_addr(workspace, 69632));
    DecDCTvlc2(asset ? bitmap_codec_source(asset) : NULL, psx_addr(rle, rle_bytes), psx_addr(workspace, 69632));
    sub_80045088(workspace);
    DecDCTin(psx_addr(rle, rle_bytes), flags & 3);
    buffers[0] = sub_800116F4(bytes);
    buffers[1] = double_buffer ? sub_800116F4(bytes) : 0;
    x = source_host ? source_host->x : r_s16(source_guest);
    if (rgb24)
        x = x / 2 * 3;
    rectangle.x = x;
    source_y = source_host ? source_host->y : r_s16(source_guest + 2);
    clip_y = clip_host ? clip_host->y : r_s16(clip_guest + 2);
    rectangle.y = source_y < clip_y ? clip_y : source_y;
    rectangle.w = factor << 3;
    rectangle.h = bottom - rectangle.y;
    width = source_host ? source_host->w : r_s16(source_guest + 4);
    if (rgb24)
        width = width / 2 * 3;
    right = rectangle.x + width;
    words = rounded_height * (sint32)(factor << 3) / 2;
    do
    {
        DecDCToutSync(0);
        DecDCTout(psx_addr(buffers[index & 1], bytes), words);
        if (double_buffer)
        {
            ++index;
            if (index == 1)
                continue;
        }
        else
        {
            DecDCToutSync(0);
        }
        DrawSync(0);
        bitmap_upload(&rectangle, buffers[index & 1] + skip_bytes);
        rectangle.x += rectangle.w;
    } while (rectangle.x < right - rectangle.w);
    DecDCToutSync(0);
    if (right - rectangle.x == rectangle.w)
    {
        previous = buffers[(~index) & double_buffer];
        bitmap_upload(&rectangle, previous + skip_bytes);
    }
    else
    {
        previous = buffers[(~index) & 1] + skip_bytes;
        destination = buffers[index & 1];
        rectangle.w = 1;
        column = previous;
        while (rectangle.x < right)
        {
            source = column;
            column += 2;
            for (row = 0; (sint32)row < rectangle.h; ++row)
            {
                w_u16(destination + row * 2, r_u16(source));
                source += 32;
            }
            bitmap_upload(&rectangle, destination);
            ++rectangle.x;
        }
    }
    result = DrawSync(0);
    sub_80045088(rle);
    sub_80045088(buffers[0]);
    sub_80045088(buffers[1]);
    return result;
}

void v8_native_shell_bitmap_draw_rect(uint32 base, uint32 asset, const PSX_RECT *source, const PSX_RECT *clip, uint32 flags)
{
    FUNCTION_MARKER(0x0000D7C4, "SHELL.DLL");
    draw_bitmap(0, asset, 0, source, 0, clip, flags);
}

void v8_native_shell_bitmap_draw(uint32 base, uint32 asset, uint32 source, uint32 clip, uint32 flags)
{
    FUNCTION_MARKER(0x0000D7C4, "SHELL.DLL");
    draw_bitmap(0, asset, source, NULL, clip, NULL, flags);
}

uint32 sub_8010D7C4(uint32 stream, uint32 rectangle, uint32 clip, uint32 flags)
{
    FUNCTION_MARKER(0x0000D7C4, "SHELL.DLL");
    return draw_bitmap(0, stream, rectangle, NULL, clip, NULL, flags);
}

uint32 sub_80105CA4(uint32 stream, uint32 rectangle, uint32 clip, uint32 flags)
{
    FUNCTION_MARKER(0x00005CA4, "LOAD.DLL");
    return draw_bitmap(1, stream, rectangle, NULL, clip, NULL, flags);
}

uint32 v8_native_load_5CA4(uint32 stream, const PSX_RECT *rectangle, uint32 guest_clip, const PSX_RECT *host_clip, uint32 flags)
{
    FUNCTION_MARKER(0x00005CA4, "LOAD.DLL");
    return draw_bitmap(1, stream, 0, rectangle, guest_clip, host_clip, flags);
}

uint32 sub_8010DC18(uint32 base, uint32 asset, uint32 x, uint32 y, uint32 flags)
{
    FUNCTION_MARKER(0x0000DC18, "SHELL.DLL");
    PSX_RECT rectangle;
    rectangle.x = (sint16)x;
    rectangle.y = (sint16)y;
    rectangle.w = (sint16)r_u16(asset);
    rectangle.h = (sint16)r_u16(asset + 2);
    return draw_bitmap(0, asset + 4, 0, &rectangle, 0, &rectangle, flags);
}
