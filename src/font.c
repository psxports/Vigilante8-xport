#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "asset_stream.h"
#include "psx_gpu.h"

enum
{
    FONT_GLYPH_BYTES = 5
};

typedef enum FONT_CONTROL
{
    FONT_CONTROL_TINT = 1,
    FONT_CONTROL_OFFSET_X,
    FONT_CONTROL_OFFSET_Y,
    FONT_CONTROL_RULE,
    FONT_CONTROL_CENTER_WORD,
    FONT_CONTROL_RIGHT_WORD,
    FONT_CONTROL_SET_X,
    FONT_CONTROL_SET_Y,
    FONT_CONTROL_TAB,
    FONT_CONTROL_NEWLINE,
    FONT_CONTROL_COUNT
} FONT_CONTROL;

struct FONT_PACKET_LIST
{
    uint32 *tail;
    uint32 bytes;
    uint32 capacity;
    uint32 packets[];
};

struct FONT_OVERLAY
{
    FONT_PACKET_LIST *buffers[2];
};

static const FONT_GLYPH *font_lookup_glyph(const FONT *font, uint32 character);

static uint32 font_packet_capacity(const FONT *font, const uint8 *text)
{
    uint32 bytes = 8, character, code;
    while ((character = *text++) != 0)
    {
        code = character;
        if (character >= font->first_character)
        {
            code = character - font->first_character & 255;
            if (code < font->glyph_count)
            {
                XASSERT(bytes <= 0x00600000u - sizeof(FONT_PACKET_LIST) - 20u);
                bytes += 20;
                continue;
            }
        }
        if (code - 1 < 10)
        {
            if (code == FONT_CONTROL_RULE)
            {
                XASSERT(bytes <= 0x00600000u - sizeof(FONT_PACKET_LIST) - 16u);
                bytes += 16;
            }
            text += font_control_skip[code];
        }
    }
    return bytes;
}

static FONT_PACKET_LIST *font_packet_clone(const FONT_PACKET_LIST *src)
{
    FONT_PACKET_LIST *copy;
    uint32 tail_offset, bytes, tag, word;
    uint32 *cursor, *end, *next;
    FUNCTION_MARKER(0x80018E28, "SLUS_005.10");
    tail_offset = (uint32)((const uint8 *)src->tail - (const uint8 *)src->packets);
    tag = ((const uint8 *)src->tail)[3];
    XASSERT((tail_offset <= src->bytes) && ((tag + 1) * 4 <= src->bytes - tail_offset));
    bytes = tail_offset + ((tag + 1) << 2);
    copy = gpu_packet_alloc(sizeof(*copy) + bytes);
    XASSERT(copy != NULL);
    copy->bytes = bytes;
    copy->capacity = bytes;
    cursor = copy->packets;
    memcpy(cursor, src->packets, bytes);
    end = (uint32 *)((uint8 *)copy->packets + ((uint32)((const uint8 *)src->tail - (const uint8 *)src->packets)));
    copy->tail = end;
    while (cursor != end)
    {
        word = *cursor;
        tag = word >> 24;
        XASSERT((cursor <= end) && (tag + 1u <= (uint32)(end - cursor)));
        next = cursor + tag + 1;
        *cursor = word & 0xFF000000 | gpu_packet_link((uintptr)next);
        end = copy->tail;
        cursor = next;
    }
    return copy;
}

FONT_OVERLAY *font_overlay_create(FONT_PACKET_LIST *src)
{
    FONT_OVERLAY *overlay;
    FUNCTION_MARKER(0x80018EFC, "SLUS_005.10");
    overlay = malloc(sizeof(*overlay));
    XASSERT(overlay != NULL);
    overlay->buffers[0] = src;
    overlay->buffers[1] = font_packet_clone(src);
    return overlay;
}

void font_overlay_destroy(FONT_OVERLAY *overlay)
{
    FUNCTION_MARKER(0x80018F3C, "SLUS_005.10");
    gpu_packet_free(overlay->buffers[0]);
    gpu_packet_free(overlay->buffers[1]);
    free(overlay);
}

void font_overlay_attach(FONT_OVERLAY *overlay, uint32 *ordering)
{
    FONT_PACKET_LIST *list;
    uint32 prev;
    FUNCTION_MARKER(0x80018F7C, "SLUS_005.10");
    XASSERT(video_state.ot_buffer_idx < 2u);
    list = overlay->buffers[video_state.ot_buffer_idx];
    prev = *ordering;
    *ordering = gpu_packet_link((uintptr)list->packets);
    *list->tail = (uint32)((uint8 *)list->tail)[3] << 24 | prev;
}

FONT *main_font;
FONT *level_font;

const uint8 font_control_skip[32] = {0, 3, 1, 1, 1, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

FONT *font_create_data(const void *src_data, uint32 bytes, uint32 mode)
{
    FUNCTION_MARKER(0x80019034, "SLUS_005.10");
    const uint8 *data = src_data;
    FONT *object;
    uint32 offset;
    XASSERT((data) && (bytes >= 8));
    object = (FONT *)calloc(1, sizeof(*object));
    XASSERT(object != NULL);

    memcpy(&offset, data, sizeof(offset));
    XASSERT((offset <= bytes) && (8 + (uint32)data[4] * FONT_GLYPH_BYTES <= offset));
    tex_load_data(data + offset, bytes - offset, &object->atlas);
    object->glyph_count = data[4];
    object->first_character = data[5];
    object->glyph_height = data[6];
    object->line_height = data[7];
    XASSERT(8 + (uint32)object->glyph_count * FONT_GLYPH_BYTES <= offset);
    if (object->glyph_count != 0)
    {
        uint32 idx;
        const uint8 *src = data + 8;
        object->glyphs = malloc((uint32)object->glyph_count * sizeof(*object->glyphs));
        XASSERT(object->glyphs != NULL);
        for (idx = 0; idx < object->glyph_count; ++idx)
        {
            const uint8 *rec = src + idx * FONT_GLYPH_BYTES;
            FONT_GLYPH *glyph = &object->glyphs[idx];
            glyph->u = rec[0];
            glyph->v = rec[1];
            glyph->width = rec[2];
            glyph->advance = rec[3];
            glyph->bearing = rec[4];
        }
    }
    object->tint.r = 0x80;
    object->tint.g = 0x80;
    object->tint.b = 0x80;
    font_set_mode(object, mode);
    return object;
}

uint32 font_set_mode(FONT *object, uint32 mode)
{
    uint32 opcode;
    FUNCTION_MARKER(0x80019010, "SLUS_005.10");
    opcode = mode & 3 ^ 0x65;
    object->tint.code = (uint8)opcode;
    object->atlas.page = (uint16)(object->atlas.page & 0xFF9F | mode & 0x60);
    return opcode;
}

void font_draw_aligned(FONT *object, const uint8 *text, const PSX_RECT *rect, uint32 flags, uint32 incoming_s2, uint32 incoming_s3)
{
    FUNCTION_MARKER(0x80019A58, "SLUS_005.10");
    uint32 x = incoming_s2, y = incoming_s3, mode, width, rect_coord, rect_extent, height, delta, adjusted, color, shadow_x, shadow_y;
    mode = flags & 3;
    if (mode == 1)
    {
        width = font_measure(object, text);
        rect_coord = rect->x;
        rect_extent = rect->w;
        x = rect_coord + rect_extent - width;
    }
    else if (mode == 0)
        x = rect->x;
    else if (mode == 2)
    {
        width = font_measure(object, text);
        rect_extent = rect->w;
        rect_coord = rect->x;
        x = rect_coord + ((rect_extent - width) >> 1);
    }
    mode = flags & 12;
    if (mode == 4)
    {
        rect_coord = rect->y;

        rect_extent = rect->h;
        height = object->glyph_height;
        y = rect_coord + rect_extent - height;
    }
    else if (mode == 0)
        y = rect->y;
    else if (mode == 8)
    {
        rect_extent = rect->h;
        height = object->glyph_height;
        rect_coord = rect->y;
        delta = rect_extent - height;
        adjusted = delta + (delta >> 31);
        y = rect_coord + (adjusted >> 1 | adjusted & 0x80000000);
    }
    if ((flags & 0x40) != 0)
    {
        shadow_x = x + (flags >> 8 & 15);
        color = object->tint.rgbc;
        shadow_y = y + (flags >> 12 & 15);
        object->tint.r = 0;
        object->tint.g = 0;
        object->tint.b = 0;
        font_draw(object, text, shadow_x, shadow_y);
        object->tint.rgbc = color;
    }
    font_draw(object, text, x, y);
    return;
}

uint32 font_measure(FONT *object, const uint8 *text)
{
    FUNCTION_MARKER(0x80019138, "SLUS_005.10");
    uint32 character;
    uint32 total = 0;
    const FONT_GLYPH *glyph = NULL;
    character = *text++;
    while (character != 0)
    {
        if (character >= 32)
        {
            glyph = font_lookup_glyph(object, character);
            total += glyph->advance;
        }
        else
        {
            text += (uint32)font_control_skip[character];
        }
        character = *text++;
    }
    if (glyph != NULL)
        return total - glyph->advance + glyph->bearing + glyph->width;
    return total;
}

static uint32 font_build_glyph(FONT *object, uint8 *packet, uint32 character, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80019370, "SLUS_005.10");
    DR_MODE *mode = (DR_MODE *)packet;
    SPRT *spr = (SPRT *)(packet + 8);
    const FONT_GLYPH *glyph = font_lookup_glyph(object, character & 255);
    uint32 bearing;
    setlen(mode, 1);
    mode->code[0] = object->atlas.page & 0x9FF | 0xE1000400;
    spr->tag = 0x04000000;
    spr->rgbc = object->tint;
    spr->p[0].attr = object->atlas.clut;
    spr->h = object->glyph_height;
    spr->p[0].uv.uv = object->atlas.uv.uv + (glyph->u | (uint32)glyph->v << 8);
    bearing = glyph->bearing;
    spr->p[0].xy.y = (sint16)y;
    spr->p[0].xy.x = (sint16)(x + bearing);
    spr->w = glyph->width;
    MargePrimNative((uint32 *)mode, (uint32 *)spr);
    return x + glyph->advance;
}

void font_draw(FONT *object, const uint8 *text, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80019960, "SLUS_005.10");
    uint32 packet_words[8] = {0};
    uint32 start_x = x, character, height, component;
    character = *text++;
    while (character != 0)
    {
        if (character == FONT_CONTROL_NEWLINE)
        {
            height = object->line_height;
            x = start_x;
            y += height;
        }
        else if (character == FONT_CONTROL_TINT)
        {
            component = text[0];
            object->tint.r = component;
            component = text[1];
            object->tint.g = component;
            component = text[2];
            text += 3u;
            object->tint.b = component;
        }
        else
        {
            x = font_build_glyph(object, (uint8 *)packet_words, character, x, y);
            DrawPrimNative(packet_words, sizeof(packet_words));
        }
        character = *text++;
    }
    return;
}

uint32 font_destroy(FONT *object)
{
    uint32 result;
    FUNCTION_MARKER(0x800190A8, "SLUS_005.10");
    if (main_font == object)
        main_font = NULL;
    if (level_font == object)
        level_font = NULL;
    result = tex_release(&object->atlas);
    free(object->glyphs);
    free(object);
    return result;
}

static FONT_PACKET_LIST *font_build_aligned_text(FONT *font, const uint8 *text, const PSX_RECT *rect, uint32 flags, uint32 incoming_t0, uint32 incoming_s1)
{
    uint32 x = incoming_t0, y = incoming_s1, mode, width, rect_coord, extent, height;
    FUNCTION_MARKER(0x800197F4, "SLUS_005.10");
    mode = flags & 3;
    if (mode == 0)
        x = rect->x;
    else if (mode == 1)
    {
        width = font_measure(font, text);
        rect_coord = rect->x;
        extent = rect->w;
        x = rect_coord + extent - width;
    }
    else if (mode == 2)
    {
        width = font_measure(font, text);
        extent = rect->w;
        rect_coord = rect->x;
        x = rect_coord + ((extent - width) >> 1);
    }
    mode = flags & 12;
    if (mode == 0)
        y = rect->y;
    else if (mode == 4)
    {
        rect_coord = rect->y;

        extent = rect->h;
        height = font->glyph_height;
        y = rect_coord + extent - height;
    }
    else if (mode == 8)
    {
        extent = rect->h;
        height = font->glyph_height;
        rect_coord = rect->y;
        y = rect_coord + ((sint32)extent - (sint32)height) / 2;
    }
    return font_build_text(font, text, x, y);
}

uint32 font_wrap_text(FONT *object, const uint8 *input, uint8 *output, uint32 width, uint32 capacity)
{
    uint8 *last_space = NULL, *end = output + capacity;
    const uint8 *resume = NULL;
    uint32 advance = 0, lines = 1, character, idx;
    FUNCTION_MARKER(0x80019234, "SLUS_005.10");
    for (;;)
    {
        character = *input++;
        if (character == 0)
        {
            if (output == end)
                goto overflow;
            *output = 0;
            return lines;
        }
        if (character == 1)
        {
            if (output == end)
                goto overflow;
            *output++ = 1;
            for (idx = 0; idx < 3; ++idx)
            {
                character = *input++;
                if (output == end)
                    goto overflow;
                *output++ = (uint8)character;
            }
            continue;
        }
        if (character == 10)
        {
            advance = 0;
            ++lines;
        }
        else
        {
            if (character == 32)
            {
                last_space = output;
                resume = input;
            }

            advance += font_lookup_glyph(object, character)->advance;
            if ((sint32)width < (sint32)advance)
            {
                --input;
                if (last_space != NULL)
                {
                    output = last_space;
                    input = resume;
                }
                character = *input;
                advance = 0;
                ++lines;
                while (character == 32)
                {
                    character = *++input;
                }
                character = 10;
            }
        }
        if (output == end)
            goto overflow;
        *output++ = (uint8)character;
    }
overflow:

    XASSERT(0);
    return 0;
}

uint32 font_word_width(FONT *font, const char *text)
{
    uint32 character, total = 0;
    FUNCTION_MARKER(0x800191E0, "SLUS_005.10");
    character = (uint8)*text++;
    while (character >= 32)
    {
        total += font_lookup_glyph(font, character)->advance;
        character = (uint8)*text++;
    }
    return total;
}

static FONT_PACKET_LIST *build_font_packet_list(FONT *font, const uint8 *text, uint32 x, uint32 y)
{
    uint32 color, uv, clut, height, capacity;
    FONT_PACKET_LIST *allocation;
    uint32 *tail;
    uint8 *packet;
    SPRT *spr;
    LINE_F2 *rule;
    uint32 start_x = x, start_y = y, character, first_char, count, code;
    const FONT_GLYPH *glyph;
    uint32 low, high, val, old;
    sint32 glyph_offset;
    color = font->tint.rgbc;
    uv = font->atlas.uv.uv;

    clut = font->atlas.clut;
    height = font->glyph_height;
    capacity = font_packet_capacity(font, text);
    allocation = gpu_packet_alloc(sizeof(*allocation) + capacity);
    XASSERT(allocation != NULL);
    allocation->capacity = capacity;
    tail = allocation->packets;
    *tail = 0x01000000;
    tail[1] = (font->atlas.page | 32) & 0x9FF | 0xE1000400;
    character = text[0];
    ++text;
    packet = (uint8 *)allocation->packets + 8;
    while (character != 0)
    {
        first_char = font->first_character;
        code = character;
        if (character >= first_char)
        {
            count = font->glyph_count;
            code = character - first_char & 255;
            if (code < count)
            {
                spr = (SPRT *)packet;
                spr->rgbc.rgbc = color;
                spr->tag = 0x04000000;
                spr->p[0].attr = clut;
                spr->h = height;
                glyph = &font->glyphs[code];
                high = glyph->v;
                low = glyph->u;
                spr->p[0].uv.uv = uv + (low | high << 8);
                glyph_offset = glyph->bearing;
                spr->p[0].xy.y = y;
                spr->p[0].xy.x = x + glyph_offset;
                spr->w = glyph->width;
                if (MargePrimNative(tail, (uint32 *)packet) < 0)
                {
                    old = *tail;
                    *tail = old & 0xFF000000 | gpu_packet_link((uintptr)packet);
                    tail = (uint32 *)packet;
                }
                packet += 20;
                x += glyph->advance;
                goto next_character;
            }
        }
        if (code - 1 < 10)
        {
            switch (code)
            {
                case FONT_CONTROL_TINT:
                    low = text[0];
                    high = text[1];
                    val = text[2];
                    text += 3;
                    color = color & 0xFF000000 | low | high << 8 | val << 16;
                    break;
                case FONT_CONTROL_OFFSET_X:
                    val = text[0];
                    ++text;
                    x += val;
                    break;
                case FONT_CONTROL_OFFSET_Y:
                    val = text[0];
                    ++text;
                    y += val;
                    break;
                case FONT_CONTROL_RULE:
                    rule = (LINE_F2 *)packet;
                    rule->rgbc.rgbc = color & 0x03FFFFFF | 0x40000000;
                    rule->tag = 0x03000000;
                    rule->p[0].x = x;
                    val = text[0];
                    ++text;
                    rule->p[1].y = y;
                    rule->p[0].y = y;
                    rule->p[1].x = x + val;
                    if (MargePrimNative(tail, (uint32 *)packet) < 0)
                    {
                        old = *tail;
                        *tail = old & 0xFF000000 | gpu_packet_link((uintptr)packet);
                        tail = (uint32 *)packet;
                    }
                    packet += 16;
                    break;
                case FONT_CONTROL_CENTER_WORD:
                    val = font_word_width(font, (const char *)text);
                    x -= val >> 1;
                    break;
                case FONT_CONTROL_RIGHT_WORD:
                    x -= font_word_width(font, (const char *)text);
                    break;
                case FONT_CONTROL_SET_X:
                    val = text[0];
                    ++text;
                    x = start_x + val;
                    break;
                case FONT_CONTROL_SET_Y:
                    val = text[0];
                    ++text;
                    y = start_y + val;
                    break;
                case FONT_CONTROL_TAB:
                    x = start_x + (x - start_x + 64 & 0xFFFFFFC0);
                    break;
                case FONT_CONTROL_NEWLINE:

                    val = font->line_height;
                    x = start_x;
                    y += val;
                    break;
                default:
                    /* native control bytes have no executable-address dispatch */

                    XASSERT(0);
            }
        }
    next_character:
        character = text[0];
        ++text;
    }
    allocation->tail = tail;
    allocation->bytes = (uint32)(packet - (uint8 *)allocation->packets);
    return allocation;
}

FONT_PACKET_LIST *font_build_text(FONT *font, const uint8 *text, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x80019458, "SLUS_005.10");
    return build_font_packet_list(font, text, x, y);
}

static void attach_font_packets(FONT_PACKET_LIST *allocation, uint32 *ordering)
{
    uint32 *tail = allocation->tail;
    uint32 prev = *ordering;
    *ordering = gpu_packet_link((uintptr)allocation->packets);
    *tail = (uint32)((uint8 *)tail)[3] << 24 | prev;
    video_defer_packets(allocation);
}

void font_attach_text(FONT *font, const uint8 *text, uint32 x, uint32 y, uint32 *ordering)
{
    FUNCTION_MARKER(0x80019C0C, "SLUS_005.10");
    attach_font_packets(font_build_text(font, text, x, y), ordering);
}

void font_attach_aligned(FONT *font, const uint8 *text, const PSX_RECT *rect, uint32 flags, uint32 *ordering, uint32 incoming_t0, uint32 incoming_s1)
{
    FUNCTION_MARKER(0x80019C64, "SLUS_005.10");
    attach_font_packets(font_build_aligned_text(font, text, rect, flags, incoming_t0, incoming_s1), ordering);
}

static const FONT_GLYPH *font_lookup_glyph(const FONT *font, uint32 character)
{
    uint32 idx = character - font->first_character;
    XASSERT(idx < font->glyph_count);
    return &font->glyphs[idx];
}

FONT *font_load_file(const char *filename, uint32 mode)
{
    uint32 bytes = 0;
    uint8 *data = asset_read_file(filename, &bytes);
    FONT *font;
    XASSERT(data != NULL);
    font = font_create_data(data, bytes, mode);
    free(data);
    tex_forget_src();
    return font;
}
