#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "asset_stream.h"
#include "transition.h"

typedef struct ASSET_STREAM
{
    uint8 *data;
    uint32 size;
    uint32 pos;
} ASSET_STREAM;

static ASSET_STREAM asset_stream;

sint32 asset_read_chunk_header(uint32 *header, uint32 *remaining)
{
    uint32 len, bytes;
    sint32 result;
    FUNCTION_MARKER(0x80022524, "SLUS_005.10");
    asset_read_stream(header, 8);
    len = header[1] >> 24 | header[1] >> 8 & 0xFF00 | (header[1] & 0xFF00) << 8 | header[1] << 24;
    header[1] = len;
    bytes = *remaining;
    result = len + 1 & 0xFFFFFFFE;
    *remaining = bytes - 8 - result;
    if (header[0] == 0x4D524F46)
    {
        asset_read_stream(header, 4);
        result = -1;
        header[1] -= 4;
    }
    return result;
}

uint8 *asset_read_file(const char *filename, uint32 *bytes)
{
    char path[260];
    size_t len, actual, idx;
    uint8 *data;
    uint32 character;
    if (filename == NULL || bytes == NULL)
        return NULL;
    transition_poll();
    for (idx = 0; filename[idx] != 0; ++idx)
    {
        if (idx + 1 >= sizeof(path))
            return NULL;
        character = (uint8)filename[idx];
        if (character >= 'a' && character <= 'z')
            character -= 'a' - 'A';
        path[idx] = (char)character;
    }
    path[idx] = 0;
    if (!xport_cd_file_size_native(path, "DATA", &len) || len > 0xFFFFFFFF)
        return NULL;
    data = (uint8 *)malloc(len != 0 ? len : 1);
    if (data == NULL)
        return NULL;
    if (!xport_cd_file_read_native(path, "DATA", data, len, &actual) || actual != len)
    {
        free(data);
        return NULL;
    }
    *bytes = (uint32)len;
    transition_poll();
    return data;
}

sint32 asset_stream_open(const char *filename)
{
    uint32 bytes;
    uint8 *data;
    if (asset_stream.data != NULL)
        return 0;
    data = asset_read_file(filename, &bytes);
    if (data == NULL)
        return 0;
    asset_stream.data = data;
    asset_stream.size = bytes;
    asset_stream.pos = 0;
    return 1;
}

static sint32 asset_stream_read(void *dst, uint32 bytes)
{
    uint32 pos;
    if (asset_stream.data == NULL || dst == NULL && bytes != 0)
        return 0;
    pos = asset_stream.pos;
    if (pos > asset_stream.size || bytes > asset_stream.size - pos)
        return 0;
    if (bytes != 0)
        memcpy(dst, asset_stream.data + pos, bytes);
    asset_stream.pos = pos + bytes;
    return 1;
}

static sint32 asset_stream_seek(uint32 pos, uint32 relative)
{
    if (asset_stream.data == NULL)
        return 0;
    if (relative != 0)
        pos += asset_stream.pos;
    if (pos > asset_stream.size)
        return 0;
    asset_stream.pos = pos;
    return 1;
}

void asset_stream_close(void)
{
    free(asset_stream.data);
    asset_stream.data = NULL;
    asset_stream.size = 0;
}

uint32 asset_stream_tell(void)
{
    FUNCTION_MARKER(0x80015BE4, "SLUS_005.10");
    return asset_stream.pos;
}

void asset_stream_reset(void)
{
    asset_stream_close();
    asset_stream.pos = 0;
}

uint8 *asset_read_chunk(uint32 *header, uint32 *remaining)
{
    uint32 bytes;
    sint32 result;
    uint8 *output;
    FUNCTION_MARKER(0x800225D4, "SLUS_005.10");
    result = asset_read_chunk_header(header, remaining);
    if (result == -1)
        return NULL;
    bytes = result;
    output = malloc(bytes != 0 ? bytes : 4);
    XASSERT(output != NULL);
    asset_read_stream(output, bytes);
    return output;
}

uint32 asset_open_stream(const char *path)
{
    FUNCTION_MARKER(0x800159B4, "SLUS_005.10");
    if (!asset_stream_open(path))
        XASSERT(0);
    return 1;
}

uint32 asset_close_stream(void)
{
    FUNCTION_MARKER(0x80015A00, "SLUS_005.10");
    asset_stream_close();
    return 1;
}

sint32 asset_seek_stream(uint32 pos, uint32 relative)
{
    FUNCTION_MARKER(0x80015BF0, "SLUS_005.10");
    if (!asset_stream_seek(pos, relative))
    {
        XASSERT(0);
    }
    return -1;
}

void asset_read_stream(void *dst, uint32 bytes)
{
    if (!asset_stream_read(dst, bytes))
    {
        XASSERT(0);
    }
}
