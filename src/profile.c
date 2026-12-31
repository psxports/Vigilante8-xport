#include <string.h>

#include "audio.h"
#include "dll/shell.h"
#include "game.h"
#include "input.h"
#include "profile.h"

enum
{
    PROFILE_LEGACY_SIZE = 0x8C,
    PROFILE_PAYLOAD_SIZE = PROFILE_LEGACY_SIZE + PROFILE_NICKNAME_LIMIT + 1,
    PROFILE_ROOM_SIZE = 41,
    PROFILE_HEADER_SIZE = 16,
    PROFILE_FILE_SIZE = PROFILE_HEADER_SIZE + PROFILE_PAYLOAD_SIZE + PROFILE_ROOM_SIZE
};

static uint8 profile_committed[PROFILE_PAYLOAD_SIZE];
static sint32 profile_ready, profile_writable, profile_room_dirty;

static struct
{
    char id[37];
    uint32 token;
} profile_room;

static uint32 profile_crc(const uint8 *payload, uint32 size)
{
    uint32 crc = 0xFFFFFFFF, idx, bit;
    for (idx = 0; idx < size; ++idx)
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
    memcpy(payload + PROFILE_LEGACY_SIZE, game_options.nickname, sizeof(game_options.nickname));
}

static sint32 profile_name_valid(const char *name)
{
    uint32 index;
    for (index = 0; index <= PROFILE_NICKNAME_LIMIT; ++index)
    {
        uint8 character = (uint8)name[index];
        if (character == 0)
            return 1;
        if (!(character == ' ' || (character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z') || (character >= '0' && character <= '9')))
            return 0;
    }
    return 0;
}

const char *profile_player_name(uint32 character)
{
    if (game_options.nickname[0] != '\0')
        return game_options.nickname;
    return character < SHELL_CHARACTER_COUNT ? (const char *)shell_characters[character].name : "PLAYER";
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

static sint32 profile_room_valid(const char *room)
{
    uint32 index;
    if (room == NULL)
        return 0;
    for (index = 0; index < 36; ++index)
    {
        uint8 character = (uint8)room[index];
        if (index == 8 || index == 13 || index == 18 || index == 23)
        {
            if (character != '-')
                return 0;
        }
        else if (!(character >= '0' && character <= '9') && !(character >= 'a' && character <= 'f'))
            return 0;
    }
    return room[36] == 0;
}

static sint32 profile_write(const uint8 *settings)
{
    uint32 version = profile_room.token ? 3 : 2;
    uint32 payload_size = PROFILE_PAYLOAD_SIZE + (profile_room.token ? PROFILE_ROOM_SIZE : 0);
    uint32 crc;
    uint8 file[PROFILE_FILE_SIZE];
    uint8 *payload = file + PROFILE_HEADER_SIZE;
    memcpy(payload, settings, PROFILE_PAYLOAD_SIZE);
    if (profile_room.token)
    {
        memcpy(payload + PROFILE_PAYLOAD_SIZE, profile_room.id, sizeof(profile_room.id));
        memcpy(payload + PROFILE_PAYLOAD_SIZE + sizeof(profile_room.id), &profile_room.token, sizeof(profile_room.token));
    }
    file[0] = 'V';
    file[1] = '8';
    file[2] = 'S';
    file[3] = 'V';
    memcpy(file + 4, &version, sizeof(version));
    memcpy(file + 8, &payload_size, sizeof(payload_size));
    crc = profile_crc(payload, payload_size);
    memcpy(file + 12, &crc, sizeof(crc));
    return xport_save(file, PROFILE_HEADER_SIZE + payload_size);
}

sint32 profile_save(void)
{
    uint8 payload[PROFILE_PAYLOAD_SIZE];
    sint32 result;
    if (!profile_name_valid(game_options.nickname))
        return -1;
    profile_pack(payload);
    result = profile_write(payload);
    if (result > 0)
    {
        memcpy(profile_committed, payload, sizeof(profile_committed));
        profile_ready = profile_writable = 1;
        profile_room_dirty = 0;
    }
    return result;
}

sint32 profile_load(void)
{
    uint32 version;
    uint32 payload_size;
    uint32 crc;

    uint8 file[PROFILE_FILE_SIZE];
    const uint8 *payload = file + PROFILE_HEADER_SIZE;
    sint32 bytes;
    if (!profile_ready)
    {
        profile_pack(profile_committed);
        profile_ready = 1;
    }
    bytes = xport_load(file, PROFILE_FILE_SIZE);
    if (bytes <= 0)
    {
        profile_writable = bytes == 0;
        profile_room_dirty = 1;
        return bytes;
    }
    if (bytes < PROFILE_HEADER_SIZE || file[0] != 'V' || file[1] != '8' || file[2] != 'S' || file[3] != 'V')
        goto invalid;
    memcpy(&version, file + 4, sizeof(version));
    memcpy(&payload_size, file + 8, sizeof(payload_size));
    memcpy(&crc, file + 12, sizeof(crc));
    if ((version < 1 || version > 3) || payload_size != (version == 1 ? PROFILE_LEGACY_SIZE : PROFILE_PAYLOAD_SIZE + (version == 3 ? PROFILE_ROOM_SIZE : 0)) || (uint32)bytes != PROFILE_HEADER_SIZE + payload_size || crc != profile_crc(payload, payload_size) || payload[0x88] > 1 || payload[0x89] >= 3 || (version >= 2 && !profile_name_valid((const char *)payload + PROFILE_LEGACY_SIZE)))
        goto invalid;
    if (version == 3)
    {
        uint32 token;
        memcpy(&token, payload + PROFILE_PAYLOAD_SIZE + 37, sizeof(token));
        if (!token || !profile_room_valid((const char *)payload + PROFILE_PAYLOAD_SIZE))
            goto invalid;
    }
    profile_unpack(payload);
    memset(game_options.nickname, 0, sizeof(game_options.nickname));
    if (version >= 2)
        memcpy(game_options.nickname, payload + PROFILE_LEGACY_SIZE, sizeof(game_options.nickname));
    memcpy(profile_committed, payload, PROFILE_LEGACY_SIZE);
    memcpy(profile_committed + PROFILE_LEGACY_SIZE, game_options.nickname, sizeof(game_options.nickname));
    memset(&profile_room, 0, sizeof(profile_room));
    if (version == 3)
    {
        memcpy(profile_room.id, payload + PROFILE_PAYLOAD_SIZE, sizeof(profile_room.id));
        memcpy(&profile_room.token, payload + PROFILE_PAYLOAD_SIZE + sizeof(profile_room.id), sizeof(profile_room.token));
    }
    profile_writable = 1;
    profile_room_dirty = 0;
    return bytes;
invalid:
    profile_writable = 0;
    profile_room_dirty = 1;
    return -1;
}

#if USE_NET
uint32 profile_room_token(const char *room)
{
    return room != NULL && !strcmp(room, profile_room.id) ? profile_room.token : 0;
}

sint32 profile_remember_room(const char *room, uint32 token)
{
    sint32 result;
    if (!token || !profile_room_valid(room))
        return -1;
    if (profile_room.token != token || strcmp(profile_room.id, room))
    {
        memcpy(profile_room.id, room, sizeof(profile_room.id));
        profile_room.token = token;
        profile_room_dirty = 1;
    }
    if (!profile_ready || !profile_writable)
        return -1;
    if (!profile_room_dirty)
        return 1;
    result = profile_write(profile_committed);
    if (result > 0)
        profile_room_dirty = 0;
    return result;
}
#endif
