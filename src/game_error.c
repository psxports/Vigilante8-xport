#include <stdio.h>
#include <stdlib.h>

#include "psx.h"
#include "game_error.h"

__declspec(noreturn) void game_fatal(const char *message)
{
#ifdef _DEBUG
    fprintf(stderr, "Vigilante 8: %s\n", message != NULL ? message : "fatal error");
    fflush(stderr);
#endif
    abort();
}
