#ifndef FONT_H
#define FONT_H

#include "texture.h"

typedef struct FONT_GLYPH
{
    uint8 u, v, width, advance;
    sint8 bearing;
} FONT_GLYPH;

typedef struct FONT
{
    uint8 first_character, glyph_count, glyph_height, line_height;
    FONT_GLYPH *glyphs;
    RGBC tint;
    TEXTURE atlas;
} FONT;

typedef struct FONT_PACKET_LIST FONT_PACKET_LIST;
typedef struct FONT_OVERLAY FONT_OVERLAY;

FONT_OVERLAY *font_overlay_create(FONT_PACKET_LIST *src);
void font_overlay_destroy(FONT_OVERLAY *overlay);
void font_overlay_attach(FONT_OVERLAY *overlay, uint32 *ordering);

extern FONT *main_font;
extern FONT *level_font;

extern const uint8 font_control_skip[32];

FONT *font_create_data(const void *data, uint32 bytes, uint32 mode);
uint32 font_wrap_text(FONT *font, const uint8 *input, uint8 *output, uint32 width, uint32 capacity);
FONT *font_load_file(const char *filename, uint32 mode);

uint32 font_set_mode(FONT *object, uint32 mode);
void font_draw_aligned(FONT *object, const uint8 *text, const PSX_RECT *rect, uint32 flags, uint32 incoming_s2, uint32 incoming_s3);
uint32 font_measure(FONT *object, const uint8 *text);

void font_draw(FONT *object, const uint8 *text, uint32 x, uint32 y);
uint32 font_destroy(FONT *object);
uint32 font_word_width(FONT *font, const char *text);
FONT_PACKET_LIST *font_build_text(FONT *font, const uint8 *text, uint32 x, uint32 y);

void font_attach_aligned(FONT *font, const uint8 *text, const PSX_RECT *rect, uint32 flags, uint32 *ordering, uint32 incoming_t0, uint32 incoming_s1);

void font_attach_text(FONT *font, const uint8 *text, uint32 x, uint32 y, uint32 *ordering);

#endif
