#ifndef LEVEL_H
#define LEVEL_H

#include "xport.h"

uint32 level_release(void);
void level_load(const char *filename, const uint8 *text, uint32 flags);
void level_enter(const char *message, const uint8 *text, uint32 flags);
void level_prepare_resources(uint32 mask);

#endif
