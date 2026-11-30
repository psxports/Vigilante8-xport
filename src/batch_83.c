#include "batch.h"
#include "psx_spu.h"
#include "game_diagnostics.h"
#include <stdio.h>
#include <stdlib.h>

static void xa_stream_failure(const char *operation)
{
    V8_DEBUG_FPRINTF(stderr, "V8 XA stream failed: %s\n", operation);
    abort();
}

static void xa_stream_path(uint32 filename, char path[260])
{
    uint32 length = 5;
    uint32 character;
    path[0] = 'D';
    path[1] = 'A';
    path[2] = 'T';
    path[3] = 'A';
    path[4] = '/';
    while (r_u8(filename) == '\\' || r_u8(filename) == '/') filename += 1;
    for (;;) {
        character = r_u8(filename);
        if (character == 0 || character == ';') break;
        if (length >= 259 || character == ':') xa_stream_failure("filename");
        if (character >= 'a' && character <= 'z') character -= 'a' - 'A';
        path[length++] = character == '\\' ? '/' : character;
        filename += 1;
    }
    path[length] = 0;
    if (length == 5) xa_stream_failure("empty filename");
    for (length = 5; path[length] != 0; ++length)
        if (path[length] == '.' && path[length + 1] == '.') xa_stream_failure("filename");
}

static void xa_stream_complete(uint8 reason, uint8 *result)
{
    sint32 status = xport_xa_stream_status();
    if (status < 0) xa_stream_failure("read or decode");
    if (reason == CdlDataEnd && status == 2) {
        if (xport_xa_stream_play(0) < 0) xa_stream_failure("pause");
        CdReadyCallback(NULL);
        xport_xa_stream_close();
    }
}

void sub_80043DF8(uint32 filename, sint32 character)
{
    char path[260];
    uint32 first;
    uint32 sectors;
    sint32 opened;
    FUNCTION_MARKER(0x80043DF8, "SLUS_005.10");
    xa_stream_path(filename, path);
    opened = xport_xa_stream_open_file(path, &first, &sectors);
    w_u32(0x80065BF8, 0);
    w_u32(0x80065BF0, 0);
    w_u32(0x80065BEC, 0);
    if (opened < 0) xa_stream_failure("open");
    w_u8(0x80065BE3, 255);
    w_u32(0x80065BE4, first + sectors - 2);
    xport_xa_stream_filter(1, character);
    xport_xa_stream_mode(150, 1, 1);
    v8_native_cd_ready_register(0);
    CdReadyCallback(xa_stream_complete);
    if (xport_xa_stream_play(1) < 0) {
        CdReadyCallback(NULL);
        xport_xa_stream_close();
        xa_stream_failure("play");
    }
}
