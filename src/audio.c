#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio.h"
#include "vehicle.h"
#include "text.h"
#include "input.h"
#include "video.h"
#include "resource.h"
#include "model.h"
#include "terrain.h"
#include "xport.h"
#include "xport_trace.h"
#include "psx_gpu.h"
#include "psx.h"
#include "psx_spu.h"
#include "game.h"
#include "online_game.h"
#include "asset_stream.h"

AUDIO_PLAYBACK audio_playback = {0, 0, {0}, 0, 0, 4, NULL};

// online matches keep all vehicle engines resident for late joins
#if USE_NET
enum { SAMPLE_BANK_LIMIT = 16 + VEHICLE_VARIANT_COUNT };
#else
enum { SAMPLE_BANK_LIMIT = 16 };
#endif
static uint32 sample_heap[SAMPLE_BANK_LIMIT + 1][2];

static uint32 audio_key_voices(uint32 enabled, uint32 mask);

static void audio_device_initialize(void)
{
    sint32 initialized;
    spu_bind_transfer(NULL);
    SpuInit();
    SpuSetTransferMode(1);
    memset(sample_heap, 0, sizeof(sample_heap));
    initialized = SpuInitMalloc(SAMPLE_BANK_LIMIT, (char *)sample_heap);
    XASSERT(initialized == SAMPLE_BANK_LIMIT);
}

static uint32 audio_upload_samples(const void *src, uint32 bytes)
{
    uint32 written = spu_write_host(src, bytes);
    if (spu_transfer_failed() || written != bytes)
        XASSERT(0);
    return written;
}

uint32 audio_find_voice(void)
{
    uint32 tick = game_clock.vblank_tick, mask = audio_playback.reserved_voices, idx;
    FUNCTION_MARKER(0x8004410C, "SLUS_005.10");
#if USE_NET
    if (online_game_replaying())
        return 0;
#endif
    for (idx = 0; idx < 24; ++idx)
    {
        if ((mask & 1) == 0)
        {
            SpuVoiceAttr voice = {0};
            voice.voice = 1u << idx;
            SpuGetVoiceAttr(&voice);
            if (voice.envx == 0 && (tick - audio_playback.voice_started[idx] & 255) >= 2)
                return idx + 1;
        }
        mask = (sint32)mask >> 1;
    }
    return 0;
}

uint32 audio_stop_voices(void)
{
    FUNCTION_MARKER(0x80044054, "SLUS_005.10");
    audio_playback.reserved_voices = 0;
    return audio_key_voices(0, 0xFFFFFF);
}

static uint32 audio_key_voices(uint32 enabled, uint32 mask)
{
    uint32 shadow, low;
    FUNCTION_MARKER(0x80043FF0, "SLUS_005.10");
    if (enabled != 0)
    {
        shadow = audio_playback.keyed_voices;
        SpuSetKey(1, mask & 0xFFFF);
        SpuSetKey(1, mask & 0xFFFF0000);
        shadow |= mask;
        audio_playback.keyed_voices = shadow;
        return shadow;
    }
    shadow = audio_playback.keyed_voices;
    shadow &= ~mask;
    audio_playback.keyed_voices = shadow;
    low = (uint16)shadow;
    shadow = ~shadow >> 16;
    SpuSetKey(0, shadow << 16);
    SpuSetKey(0, (uint16)~low);
    return shadow;
}

uint32 audio_set_voice_volume(uint32 channel, uint32 volume, uint32 fallback_result)
{
    uint32 address;
    FUNCTION_MARKER(0x80044574, "SLUS_005.10");
#if USE_NET
    if (online_game_replaying())
        return channel ? 0x1F801BF0u + (channel << 4) : fallback_result;
#endif
    if (channel == 0)
        return fallback_result;
    address = 0x1F801BF0 + (channel << 4);
    SpuSetVoiceVolume(channel - 1, (sint16)volume, (sint16)(volume >> 16));
    return address;
}

uint32 audio_initialize_music_catalogue(void)
{
    CdlLOC toc[100];
    sint32 count;
    uint32 skip;
    FUNCTION_MARKER(0x80043A74, "SLUS_005.10");
    count = CdGetToc2(0, toc);
    XASSERT(count == 13);

    skip = audio_playback.media_format >= 3 ? 1 : 0;
    audio_playback.music_track_count = (uint8)(count - skip);
    return skip;
}

void audio_play_music(uint32 track)
{
    uint8 mode = 5;
    sint32 disk_track;
    FUNCTION_MARKER(0x80043CE0, "SLUS_005.10");
    XASSERT(track < audio_playback.music_track_count);

    audio_playback.music_track = (uint8)track;
    disk_track = track + (audio_playback.media_format < 3 ? 1 : 2);
    CdControl(CdlSetmode, &mode, NULL);
    if (!CdPlay(1, &disk_track, 0))
        XASSERT(0);
    CdReadyCallback(NULL);
}

uint32 audio_pause_music(void)
{
    FUNCTION_MARKER(0x80043BE4, "SLUS_005.10");
    return CdControl(9, NULL, NULL);
}

uint32 audio_resume_music(void)
{
    FUNCTION_MARKER(0x80043C0C, "SLUS_005.10");
    return CdControl(3, NULL, NULL);
}

static void xa_stream_path(const char *filename, char path[260])
{
    uint32 len = 5;
    uint32 character;
    path[0] = 'D';
    path[1] = 'A';
    path[2] = 'T';
    path[3] = 'A';
    path[4] = '/';
    while ((uint8)*filename == '\\' || (uint8)*filename == '/')
    {
        filename += 1;
    }
    for (;;)
    {
        character = (uint8)*filename;
        if (character == 0 || character == ';')
            break;
        if (len >= 259 || character == ':')
            XASSERT(0 && "filename");
        if (character >= 'a' && character <= 'z')
            character -= 'a' - 'A';
        path[len++] = character == '\\' ? '/' : character;
        filename += 1;
    }
    path[len] = 0;
    if (len == 5)
        XASSERT(0 && "empty filename");
    for (len = 5; path[len] != 0; ++len)
    {
        if (path[len] == '.' && path[len + 1] == '.')
            XASSERT(0 && "filename");
    }
}

void audio_stop_speech(void)
{
    CdReadyCallback(NULL);
    xport_xa_stream_close();
}

static void xa_stream_complete(uint8 reason, uint8 *result)
{
    sint32 status = xport_xa_stream_status();
    if (status < 0)
        XASSERT(0 && "read or decode");
    if (reason == CdlDataEnd && status == 2)
    {
        if (xport_xa_stream_play(0) < 0)
            XASSERT(0 && "pause");
        audio_stop_speech();
    }
}

void audio_play_speech(const char *filename, sint32 character)
{
    char path[260];
    uint32 first_sector;
    uint32 sectors;
    FUNCTION_MARKER(0x80043DF8, "SLUS_005.10");
    xa_stream_path(filename, path);
    if (xport_xa_stream_open_file(path, &first_sector, &sectors) < 0)
        XASSERT(0 && "open");
    xport_xa_stream_filter(1, character);
    xport_xa_stream_mode(150, 1, 1);
    CdReadyCallback(NULL);
    CdReadyCallback(xa_stream_complete);
    if (xport_xa_stream_play(1) < 0)
    {
        CdReadyCallback(NULL);
        xport_xa_stream_close();
        XASSERT(0 && "play");
    }
}

SOUND_BANK *audio_load_bank(const char *filename)
{
    SOUND_BANK *result;
    FUNCTION_MARKER(0x80044360, "SLUS_005.10");
    if (!asset_stream_open(filename))
        XASSERT(0);
    result = audio_bank_read_stream();
    asset_stream_close();
    return result;
}

void audio_play_nearby(const SOUND_BANK *bank, uint32 sample, const sint32 *pos)
{
    uint32 volume;
    FUNCTION_MARKER(0x80044AC8, "SLUS_005.10");
    volume = audio_loop_volume(pos);
    if (volume != 0)
    {
        audio_play_voice(audio_find_voice(), bank, sample, volume);
    }
}

void audio_bank_destroy(SOUND_BANK *bank)
{
    FUNCTION_MARKER(0x80044394, "SLUS_005.10");
    SpuFree(bank->spu_address);
    free(bank->samples);
    free(bank);
}

SOUND_BANK *audio_bank_read_stream(void)
{
    uint16 header[2];
    uint8 transfer_buffer[1024];
    SOUND_BANK *bank;
    uint32 count, spu_address, remaining, chunk;
    FUNCTION_MARKER(0x800441F8, "SLUS_005.10");
    asset_read_stream(header, sizeof(header));
    spu_address = SpuMalloc(((uint32)header[1] << 3) + 63 & 0xFFFFFFC0);
    if (spu_address == 0 || spu_address == 0xffffffffu)
        abort();
    XASSERT((sint16)header[0] >= 0);
    count = header[0];
    bank = calloc(1, sizeof(*bank));
    XASSERT(bank != NULL);
    bank->spu_address = (spu_address >> 3) << 3;
    bank->sample_count = count;
    bank->samples = calloc(count, sizeof(*bank->samples));
    XASSERT((count == 0) || (bank->samples != NULL));
    asset_read_stream(bank->samples, count * sizeof(*bank->samples));
    SpuSetTransferStartAddr(spu_address);
    remaining = header[1] << 3;
    while (remaining != 0)
    {
        chunk = ((sint32)remaining < 1024) ? remaining : 1024;
        asset_read_stream(transfer_buffer, chunk);
        SpuSetTransferStartAddr(spu_address);
        audio_upload_samples(transfer_buffer, chunk);
        remaining -= chunk;
        spu_address += chunk;
    }
    return bank;
}

uint32 audio_start_voice(uint32 voice, const SOUND_BANK *bank, uint32 sample, uint32 volume, uint32 fallback_result)
{
    const SOUND_SAMPLE *entry;
    uint32 channel, val;
    FUNCTION_MARKER(0x800443C8, "SLUS_005.10");
#if USE_NET
    if (online_game_replaying())
        return voice ? 0x800A2FF0u : fallback_result;
#endif
    if (voice != 0)
    {
        XASSERT(sample < bank->sample_count);

        entry = &bank->samples[sample];
        val = entry->pitch;
        channel = voice - 1;
        XASSERT(channel < 24u);
        SpuSetVoicePitch(channel, (uint16)val);
        SpuSetVoiceVolume(channel, (sint16)volume, (sint16)(volume >> 16));
        SpuSetVoiceStartAddr(channel, (bank->spu_address + ((uint32)entry->address << 3)) & (SPU_RAM_SIZE - 1u));
        audio_key_voices(1, 1u << (channel & 31));
        val = (uint8)game_clock.vblank_tick;
        audio_playback.voice_started[channel] = (uint8)val;
        fallback_result = 0x800A2FF0;
    }
    return fallback_result;
}

uint32 audio_start_effect(uint32 voice, const SOUND_BANK *bank, uint32 sample)
{
    uint32 volume, incoming_v0;
    FUNCTION_MARKER(0x8004445C, "SLUS_005.10");
    volume = ((sint16)audio_settings.effects_volume);
    incoming_v0 = volume << 16;
    return audio_start_voice(voice, bank, sample, incoming_v0 + volume, incoming_v0);
}

void audio_play_voice(uint32 voice, const SOUND_BANK *bank, uint32 idx, uint32 volume)
{
    const SOUND_SAMPLE *row;
    uint32 random;
    sint32 product;
    uint32 channel;
    FUNCTION_MARKER(0x80044484, "SLUS_005.10");
#if USE_NET
    if (online_game_replaying())
        return;
#endif
    if (voice == 0)
        return;
    random = random_sound();
    XASSERT(idx < bank->sample_count);

    row = &bank->samples[idx];
    product = ((sint16)row->pitch) * (random + 0x1C000);
    channel = voice - 1;
    XASSERT(channel < 24u);
    SpuSetVoicePitch(channel, (uint16)(product >> 17 & 0xFFFF));
    SpuSetVoiceVolume(channel, (sint16)(volume & 0x7FFF), (sint16)(volume >> 16 & 0x7FFF));
    SpuSetVoiceStartAddr(channel, (bank->spu_address + ((uint32)row->address << 3)) & (SPU_RAM_SIZE - 1u));
    audio_key_voices(1, 1u << (channel & 31));
    audio_playback.voice_started[channel] = (uint8)game_clock.vblank_tick;
}

void audio_play_effect(uint32 voice, const SOUND_BANK *bank, uint32 idx)
{
    uint32 volume;
    FUNCTION_MARKER(0x8004454C, "SLUS_005.10");
    volume = ((sint16)audio_settings.effects_volume);
    audio_play_voice(voice, bank, idx, (volume << 16) + volume);
}

uint32 audio_stop_voice(uint32 channel, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x800441C8, "SLUS_005.10");
#if USE_NET
    if (online_game_replaying())
        return channel ? (~(audio_playback.keyed_voices & ~(1u << ((channel - 1) & 31)))) >> 16 : incoming_v0;
#endif
    if (channel == 0)
        return incoming_v0;
    return audio_key_voices(0, 1u << (channel - 1 & 31));
}

sint32 audio_init(void)
{
    CdlATV mix = {255, 0, 255, 0};
    SpuCommonAttr common = {0};
    SpuVoiceAttr voice = {0};
    FUNCTION_MARKER(0x80043EF0, "SLUS_005.10");
    audio_device_initialize();
    CdMix(&mix);
    common.mask = 0x2C3;
    common.cd.volume.right = 0x3FFF;
    common.cd.volume.left = 0x3FFF;
    common.mvol.right = 0x3FFF;
    common.mvol.left = 0x3FFF;
    common.cd.mix = 1;
    SpuSetCommonAttr(&common);
    audio_set_settings(0, 0x2CCC, 0x2CCC);
    voice.voice = 0xFFFFFF;
    voice.mask = 0xFF13;
    voice.pitch = 0x400;
    voice.r_mode = 3;
    voice.volume.left = 0x3FFF;
    voice.volume.right = 0x3FFF;
    voice.a_mode = 1;
    voice.s_mode = 1;
    voice.ar = 0;
    voice.dr = 0;
    voice.sr = 0;
    voice.rr = 0;
    voice.sl = 15;
    SpuSetVoiceAttr(&voice);
    audio_playback.reserved_voices = 0;
    return audio_initialize_music_catalogue();
}

AUDIO_SETTINGS audio_settings;

uint32 audio_set_settings(uint32 stereo, uint32 music_volume, uint32 effects_volume)
{
    SpuCommonAttr cd = {0};
    volatile uint8 local_bytes[4];
    sint32 scaled_volume;
    uint32 result;

    FUNCTION_MARKER(0x80044080, "SLUS_005.10");
    local_bytes[0] = 0xFF;
    local_bytes[1] = stereo == 0 ? 0xFF : 0;
    local_bytes[2] = stereo != 0 ? 0xFF : 0;
    scaled_volume = ((sint16)(uint16)(music_volume << 1));
    local_bytes[3] = 0;
    cd.mask = SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR;
    cd.cd.volume.left = (sint16)scaled_volume;
    cd.cd.volume.right = (sint16)scaled_volume;
    SpuSetCommonAttr(&cd);
    audio_settings.effects_volume = (uint16)effects_volume;
    audio_settings.music_volume = (uint16)music_volume;
    result = stereo == 0;
    audio_settings.mono = (uint8)result;
    return result;
}

/* Bind the reviewed thirteen-track catalogue for extracted MUSIC playback */
sint32 audio_bind_disc_toc(void)
{
    static const CdlLOC toc[14] = {
        {0x57, 0x23, 0x00, 0x00}, /* Leadout */
        {0x00, 0x02, 0x00, 0x00}, /* Track 01 */
        {0x24, 0x22, 0x00, 0x00}, /* Track 02 */
        {0x26, 0x54, 0x00, 0x00}, /* Track 03 */
        {0x29, 0x40, 0x00, 0x00}, /* Track 04 */
        {0x32, 0x25, 0x00, 0x00}, /* Track 05 */
        {0x35, 0x07, 0x00, 0x00}, /* Track 06 */
        {0x37, 0x55, 0x00, 0x00}, /* Track 07 */
        {0x40, 0x32, 0x00, 0x00}, /* Track 08 */
        {0x43, 0x16, 0x00, 0x00}, /* Track 09 */
        {0x46, 0x15, 0x00, 0x00}, /* Track 10 */
        {0x48, 0x55, 0x00, 0x00}, /* Track 11 */
        {0x51, 0x32, 0x00, 0x00}, /* Track 12 */
        {0x54, 0x14, 0x00, 0x00}, /* Track 13 */
    };
    return CdSetToc(toc, 13);
}
