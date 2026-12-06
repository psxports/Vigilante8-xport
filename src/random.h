#ifndef RANDOM_H
#define RANDOM_H

#include "xport.h"

void random_seed(uint32 seed);
uint32 random_next(void);
uint32 random_next_word(void);

#endif
