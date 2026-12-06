#ifndef FLARE_H
#define FLARE_H

#include "model_format.h"

void flare_initialize(void);
void flare_discard(void);
void flare_enqueue(uint32 scr, uint32 *ordering, const MODEL_SOURCE_PRIM *src, POLY_FT4 *packets);
void flare_flush(sint32 x, sint32 y, uint32 *ordering);

#endif
