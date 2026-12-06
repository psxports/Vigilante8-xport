#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "psx.h"
#include "bitmap.h"
#include "game_diagnostics.h"
#include "psx_press.h"
#include "psx_gpu.h"

static void bitmap_upload(const PSX_RECT *rect, const void *src, uint32 bytes)
{
    if (gpu_load_image_span(rect, src, bytes) < 0)
        game_fatal("Invalid bitmap output span");
}

uint32 bitmap_draw(const void *asset, uint32 bytes_available, const PSX_RECT *src, const PSX_RECT *clip, uint32 flags)
{
    const uint32 *data = asset;
    uint16 *workspace;
    uint32 *rle, *encoded, *buffers[2];
    uint32 table_bytes = sizeof(DECDCTTAB), encoded_bytes;
    uint8 *prev, *dst;
    uint32 rle_bytes, idx = 0;
    uint32 double_buffer = ((flags >> 2) ^ 1) & 1;
    uint32 rgb24 = flags & 1, factor = rgb24 + 2;
    uint32 bytes, skip_bytes, column, src_offset, row, result;
    uint16 rle_words, pixel;
    sint32 src_y, src_height, clip_y, clip_height, bottom;
    sint32 rounded_height, skip, x, width, right, words;
    PSX_RECT rect;
    FUNCTION_MARKER(0x0000D7C4u, "SHELL.DLL");
    FUNCTION_MARKER(0x00005CA4u, "LOAD.DLL");
    if (asset == NULL || bytes_available < 12u || ((uintptr)asset & 3u) != 0u)
        game_fatal("Invalid bitmap source span");
    clip_y = clip->y;
    src_y = src->y;
    src_height = src->h;
    clip_height = clip->h;
    bottom = src_y + src_height;
    if (clip_y + clip_height < bottom)
        bottom = clip_y + clip_height;
    rounded_height = (src_height + 15) & ~15;
    encoded_bytes = bytes_available & ~1u;
    if (encoded_bytes > 0xFFFFFFFFu - table_bytes - 2u)
        game_fatal("Bitmap decoder workspace is too large");
    workspace = malloc(table_bytes + encoded_bytes + 2u);
    memcpy(&rle_words, data, sizeof(rle_words));
    rle_bytes = (rle_words + 64) * 4;
    rle = calloc(rle_bytes / 4, 4);
    if (workspace == NULL || rle == NULL)
        game_fatal("Cannot allocate bitmap decoder workspace");
    src_y = src->y;
    clip_y = clip->y;
    skip = clip_y - src_y;
    if (skip <= 0)
        skip = 0;
    skip_bytes = (skip * (factor << 4) / 4) << 2;
    ResetCallback();
    DecDCTReset(0);
    bytes = rounded_height * (factor << 4);
    DecDCTvlcBuild(workspace);
    /* the VLC reader prefetches one halfword beyond the logical bitstream */
    encoded = (uint32 *)((uint8 *)workspace + table_bytes);
    memcpy(encoded, data, encoded_bytes);
    memset((uint8 *)encoded + encoded_bytes, 0, 2u);
    if (mdec_vlc_decode_span(encoded, encoded_bytes + 2u, rle, rle_bytes / 4u, workspace) != 0)
        game_fatal("Invalid compressed bitmap span");
    free(workspace);
    DecDCTin(rle, flags & 3);
    buffers[0] = malloc(bytes);
    buffers[1] = double_buffer ? malloc(bytes) : NULL;
    if (buffers[0] == NULL || (double_buffer && buffers[1] == NULL) || skip_bytes > bytes)
        game_fatal("Invalid bitmap output buffers");
    x = src->x;
    if (rgb24)
        x = x / 2 * 3;
    rect.x = x;
    src_y = src->y;
    clip_y = clip->y;
    rect.y = src_y < clip_y ? clip_y : src_y;
    rect.w = factor << 3;
    rect.h = bottom - rect.y;
    width = src->w;
    if (rgb24)
        width = width / 2 * 3;
    right = rect.x + width;
    words = rounded_height * (sint32)(factor << 3) / 2;
    do
    {
        DecDCToutSync(0);
        DecDCTout(buffers[idx & 1], words);
        if (double_buffer)
        {
            ++idx;
            if (idx == 1)
                continue;
        }
        else
        {
            DecDCToutSync(0);
        }
        DrawSync(0);
        bitmap_upload(&rect, (uint8 *)buffers[idx & 1] + skip_bytes, bytes - skip_bytes);
        rect.x += rect.w;
    } while (rect.x < right - rect.w);
    DecDCToutSync(0);
    if (right - rect.x == rect.w)
    {
        prev = (uint8 *)buffers[(~idx) & double_buffer];
        bitmap_upload(&rect, prev + skip_bytes, bytes - skip_bytes);
    }
    else
    {
        XASSERT(buffers[(~idx) & 1] != NULL);
        if (buffers[(~idx) & 1] == NULL)
            game_fatal("Missing bitmap column buffer");
        prev = (uint8 *)buffers[(~idx) & 1];
        dst = (uint8 *)buffers[idx & 1];
        rect.w = 1;
        column = 0u;
        while (rect.x < right)
        {
            for (row = 0; (sint32)row < rect.h; ++row)
            {
                src_offset = skip_bytes + column + row * 32u;
                if (src_offset > bytes || bytes - src_offset < sizeof(pixel) || row >= bytes / 2u)
                    game_fatal("Invalid bitmap column span");
                memcpy(&pixel, prev + src_offset, sizeof(pixel));
                memcpy(dst + row * 2, &pixel, sizeof(pixel));
            }
            column += 2u;
            bitmap_upload(&rect, dst, bytes);
            ++rect.x;
        }
    }
    result = DrawSync(0);
    free(rle);
    free(buffers[0]);
    free(buffers[1]);
    return result;
}

uint32 bitmap_draw_img(const void *asset, uint32 bytes, uint32 x, uint32 y, const PSX_RECT *clip, uint32 flags)
{
    const uint8 *data = asset;
    uint16 dimensions[2];
    PSX_RECT rect;
    FUNCTION_MARKER(0x0000DC18u, "SHELL.DLL");
    if (data == NULL || bytes < 16u || ((uintptr)data & 3u) != 0u)
        game_fatal("Invalid bitmap image span");
    memcpy(dimensions, data, sizeof(dimensions));
    rect.x = (sint16)x;
    rect.y = (sint16)y;
    rect.w = dimensions[0];
    rect.h = dimensions[1];
    return bitmap_draw(data + 4u, bytes - 4u, &rect, clip != NULL ? clip : &rect, flags);
}

void video_setup_bitmap_disp(uint32 flags)
{
    uint32 wide = (flags >> 1u) & 1u;
    sint8 offset_x, offset_y;
    DISPENV disp;
    DRAWENV draw;
    FUNCTION_MARKER(0x80019E7Cu, "SLUS_005.10");
    (void)vram_initialize_menu(flags & 1u);
    (void)SetDefDispEnv(&disp, 0, 0, wide != 0u ? 960 : 640, 480);
    (void)SetDefDrawEnv(&draw, 0, 0, 640, 480);
    offset_x = ((uint8)game_options.scr_x);
    offset_y = ((uint8)game_options.scr_y);
    disp.screen.h = 240;
    draw.dfe = 1;
    disp.isrgb24 = (uint8)wide;
    draw.tpage = 32;
    disp.screen.x = offset_x;
    disp.screen.y = offset_y;
    (void)PutDrawEnvNative(&draw);
    (void)PutDispEnv(&disp);
}

void video_setup_bitmap_draw(void)
{
    DRAWENV environment = {0};
    FUNCTION_MARKER(0x80019E20, "SLUS_005.10");
    (void)SetDefDrawEnv(&environment, 0, 0, 640, 480);
    environment.dfe = 1;
    environment.tpage = GetTPage(0, 1, 0, 0);
    (void)PutDrawEnvNative(&environment);
}
