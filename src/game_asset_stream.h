#ifndef V8_GAME_ASSET_STREAM_H
#define V8_GAME_ASSET_STREAM_H

#include "psx.h"

uint8 *v8_asset_file_read(const char *filename, uint32 *bytes);
uint32 v8_asset_load_file(const char *filename);
uint32 v8_asset_load_file_guest(uint32 filename);
sint32 v8_asset_stream_open(const char *filename);
sint32 v8_asset_stream_open_guest(uint32 filename);
sint32 v8_asset_stream_active(void);
sint32 v8_asset_stream_read_host(void *destination, uint32 bytes);
sint32 v8_asset_stream_read_guest(uint32 destination, uint32 bytes);
sint32 v8_asset_stream_seek(uint32 position, uint32 relative);
void v8_asset_stream_close(void);

#endif
