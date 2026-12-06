#ifndef MOVIE_H
#define MOVIE_H

#include <stddef.h>

#include "psx.h"

sint32 movie_data_path(const char *path, char *src, size_t capacity);

uint32 game_movie_play(const char *path, uint32 mode, uint32 mask);

#endif
