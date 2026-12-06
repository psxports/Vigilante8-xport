#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "asset_stream.h"
#include "game_error.h"
#include "game_diagnostics.h"

typedef struct ASSET_STREAM
{
    uint8 *data;
    uint32 size;
    uint32 pos;
} ASSET_STREAM;

static ASSET_STREAM asset_stream;

uint32 asset_read_chunk_header(uint32 *header, uint32 *remaining)
{
    uint32 val, len, result, bytes, tag;
    FUNCTION_MARKER(0x80022524u, "SLUS_005.10");
    asset_read_stream(header, 8u);
    val = header[1];
    len = (val >> 24) | ((val >> 8) & 0xFF00u) | ((val & 0xFF00u) << 8) | (val << 24);
    header[1] = len;
    bytes = *remaining;
    result = (len + 1u) & 0xFFFFFFFEu;
    *remaining = bytes - 8u - result;
    tag = header[0];
    if (tag == 0x4D524F46u)
    {
        asset_read_stream(header, 4u);
        len = header[1];
        result = 0xFFFFFFFFu;
        header[1] = len - 4u;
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
    for (idx = 0; filename[idx] != 0; ++idx)
    {
        if (idx + 1u >= sizeof(path))
            return NULL;
        character = (uint8)filename[idx];
        if (character >= 'a' && character <= 'z')
            character -= 'a' - 'A';
        path[idx] = (char)character;
    }
    path[idx] = 0;
    if (!xport_cd_file_size_native(path, "DATA", &len) || len > 0xFFFFFFFFu)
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
    asset_stream.pos = 0u;
    return 1;
}

static sint32 asset_stream_read(void *dst, uint32 bytes)
{
    uint32 pos;
    if (asset_stream.data == NULL || (dst == NULL && bytes != 0))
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
    FUNCTION_MARKER(0x80015BE4u, "SLUS_005.10");
    return asset_stream.pos;
}

void asset_stream_reset(void)
{
    asset_stream_close();
    asset_stream.pos = 0u;
}

uint8 *asset_read_chunk(uint32 *header, uint32 *remaining)
{
    uint32 bytes;
    uint8 *output;
    FUNCTION_MARKER(0x800225D4u, "SLUS_005.10");
    bytes = asset_read_chunk_header(header, remaining);
    if (bytes == 0xFFFFFFFFu)
        return NULL;
    output = malloc(bytes != 0u ? bytes : 4u);
    if (output == NULL)
        game_fatal("Cannot allocate asset chunk");
    asset_read_stream(output, bytes);
    return output;
}

uint32 asset_open_stream(const char *path)
{
    FUNCTION_MARKER(0x800159B4u, "SLUS_005.10");
    if (!asset_stream_open(path))
        game_fatal(path);
    return 1u;
}

uint32 asset_close_stream(void)
{
    FUNCTION_MARKER(0x80015A00u, "SLUS_005.10");
    asset_stream_close();
    return 1;
}

uint32 asset_seek_stream(uint32 pos, uint32 relative)
{
    FUNCTION_MARKER(0x80015BF0u, "SLUS_005.10");
    if (!asset_stream_seek(pos, relative))
    {
        GAME_DEBUG_FPRINTF(stderr, "Asset stream seek failed: position=%u relative=%u\n", pos, relative);
        abort();
    }
    return 0xFFFFFFFFu;
}

void asset_read_stream(void *dst, uint32 bytes)
{
    if (!asset_stream_read(dst, bytes))
    {
        GAME_DEBUG_FPRINTF(stderr, "Asset stream host read failed: bytes=%u\n", bytes);
        abort();
    }
}
