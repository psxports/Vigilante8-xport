#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"

uint32 xport_libsnd_sequence_call(uint32 target, uint32 argc, const uint32 *arguments)
{
    GAME_DEBUG_FPRINTF(stderr, "TODO SDK libsnd sequence callback %08X argc=%u\n", target, argc);
    abort();
}

void level_enter(const char *message, const uint8 *text, uint32 flags)
{
    OBJECT *object;
    FUNCTION_MARKER(0x80022BA8u, "SLUS_005.10");
    level_load(message, text, flags);
    object = level_objects.controller;
    object_event(level_objects.handler, object, 1, NULL);
    object = level_objects.controller;
    if ((object->flags & 0x80) != 0)
        object_list_add(&object_updating, object);
}
