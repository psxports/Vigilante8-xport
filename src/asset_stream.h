#ifndef ASSET_STREAM_H
#define ASSET_STREAM_H

#include "psx.h"

uint8 *asset_read_file(const char *filename, uint32 *bytes);
sint32 asset_stream_open(const char *filename);

uint32 asset_read_chunk_header(uint32 *header, uint32 *remaining);
uint8 *asset_read_chunk(uint32 *header, uint32 *remaining);
uint32 asset_open_stream(const char *path);
uint32 asset_close_stream(void);
uint32 asset_seek_stream(uint32 pos, uint32 relative);
void asset_read_stream(void *dst, uint32 bytes);

void asset_stream_close(void);
uint32 asset_stream_tell(void);
void asset_stream_reset(void);

#endif
