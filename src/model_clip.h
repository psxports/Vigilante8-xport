#ifndef MODEL_CLIP_H
#define MODEL_CLIP_H

#include "model.h"

typedef enum MODEL_CLIP_MODE
{
    MODEL_CLIP_F3_LIT,
    MODEL_CLIP_F3,
    MODEL_CLIP_F3_UNCULLED,
    MODEL_CLIP_G3_LIT,
    MODEL_CLIP_G3,
    MODEL_CLIP_FT3_LIT,
    MODEL_CLIP_FT3,
    MODEL_CLIP_FT3_UNCULLED,
    MODEL_CLIP_GT3_LIT,
    MODEL_CLIP_GT3,
    MODEL_CLIP_MODE_COUNT
} MODEL_CLIP_MODE;

uint32 model_draw_prepare(void);

/* recursive SDK scratch remains a temporary boundary */
uint32 model_clip_triangle(MODEL_CLIP_MODE mode, const MODEL *model, const MODEL_SOURCE_PRIM *prim, const uint8 *packet, uint32 color, uint32 n_offset, uint32 ordering_base, uint32 ordering_shift, uint32 *host_ordering);

#endif
