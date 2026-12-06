#include <stdlib.h>
#include <stddef.h>
#include <string.h>

#include "game_text.h"
#include "object_lifecycle.h"
#include "game.h"

const uint8 *object_disp_name(const VEHICLE *object)
{
    sint32 kind;
    uint32 character;
    FUNCTION_MARKER(0x8002B940, "SLUS_005.10");
    kind = object->rigid.object.id;
    if (kind == -1)
        return game_player_one;
    if (kind == -2)
        return game_player_two;
    character = object->variant;
    XASSERT(character < GAME_CHARACTER_COUNT);
    if (character >= GAME_CHARACTER_COUNT)
        abort();
    return game_characters[character].vehicle;
}
