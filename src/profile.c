#include <string.h>

#include "audio.h"
#include "dll/shell.h"
#include "game.h"
#include "input.h"
#include "profile.h"

enum
{
    PROFILE_PAYLOAD_SIZE = 0x8C,
    PROFILE_HEADER_SIZE = 16,
    PROFILE_FILE_SIZE = PROFILE_HEADER_SIZE + PROFILE_PAYLOAD_SIZE
};

static uint32 profile_crc(const uint8 *payload)
{
    uint32 crc = 0xFFFFFFFF, idx, bit;
    for (idx = 0; idx < PROFILE_PAYLOAD_SIZE; ++idx)
    {
        crc ^= payload[idx];
        for (bit = 0; bit < 8; ++bit)
        {
            crc = crc >> 1 ^ (0 - (crc & 1)) & 0xEDB88320;
        }
    }
    return ~crc;
}

static void profile_pack(uint8 *payload)
{
    memcpy(payload, input_bindings.buttons, sizeof(input_bindings.buttons));
    memcpy(payload + 0x60, input_bindings.axes, sizeof(input_bindings.axes));
    memcpy(payload + 0x78, campaign_progress.stage_bits, sizeof(campaign_progress.stage_bits));
    memcpy(payload + 0x84, &audio_settings.music_volume, sizeof(audio_settings.music_volume));
    memcpy(payload + 0x86, &audio_settings.effects_volume, sizeof(audio_settings.effects_volume));
    payload[0x88] = audio_settings.mono == 0;
    payload[0x89] = game_options.difficulty;
    payload[0x8A] = game_options.scr_x;
    payload[0x8B] = game_options.scr_y;
}

static void profile_unpack(const uint8 *payload)
{
    uint16 music_volume, effects_volume;
    uint32 stereo;
    memcpy(input_bindings.buttons, payload, sizeof(input_bindings.buttons));
    stereo = payload[0x88];
    memcpy(&music_volume, payload + 0x84, sizeof(music_volume));
    memcpy(&effects_volume, payload + 0x86, sizeof(effects_volume));
    memcpy(input_bindings.axes, payload + 0x60, sizeof(input_bindings.axes));
    memcpy(campaign_progress.stage_bits, payload + 0x78, sizeof(campaign_progress.stage_bits));
    audio_set_settings(stereo, music_volume, effects_volume);
    game_options.difficulty = payload[0x89];
    game_options.scr_x = payload[0x8A];
    game_options.scr_y = payload[0x8B];
}

sint32 profile_save(void)
{
    uint32 version;
    uint32 payload_size;
    uint32 crc;

    uint8 file[PROFILE_FILE_SIZE];
    uint8 *payload = file + PROFILE_HEADER_SIZE;
    profile_pack(payload);
    file[0] = 'V';
    file[1] = '8';
    file[2] = 'S';
    file[3] = 'V';
    (version = 1, memcpy(file + 4, &version, sizeof(version)));
    (payload_size = PROFILE_PAYLOAD_SIZE, memcpy(file + 8, &payload_size, sizeof(payload_size)));
    (crc = profile_crc(payload), memcpy(file + 12, &crc, sizeof(crc)));
    return xport_save(file, PROFILE_FILE_SIZE);
}

sint32 profile_load(void)
{
    uint32 version;
    uint32 payload_size;
    uint32 crc;

    uint8 file[PROFILE_FILE_SIZE];
    const uint8 *payload = file + PROFILE_HEADER_SIZE;
    sint32 bytes = xport_load(file, PROFILE_FILE_SIZE);
    if (bytes <= 0)
        return bytes;
    if (bytes != PROFILE_FILE_SIZE || file[0] != 'V' || file[1] != '8' || file[2] != 'S' || file[3] != 'V' || (memcpy(&version, file + 4, sizeof(version)), version) != 1 || (memcpy(&payload_size, file + 8, sizeof(payload_size)), payload_size) != PROFILE_PAYLOAD_SIZE || (memcpy(&crc, file + 12, sizeof(crc)), crc) != profile_crc(payload) || payload[0x88] > 1 || payload[0x89] >= 3)
        return -1;
    profile_unpack(payload);
    return bytes;
}
