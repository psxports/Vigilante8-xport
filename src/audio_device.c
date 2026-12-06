#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vehicle.h"
#include "game_text.h"
#include "drive_controls.h"
#include "video_state.h"
#include "resource.h"
#include "ground_model.h"
#include "terrain.h"
#include "xport.h"
#include "xport_trace.h"
#include "psx_gpu.h"
#include "psx.h"
#include "psx_spu.h"
#include "audio_device.h"
#include "game.h"
#include "game_diagnostics.h"
#include "asset_stream.h"
#include "game_error.h"

AUDIO_PLAYBACK audio_playback = {0, 0, {0}, 0, 0, 4, NULL};

/* the SDK allocator uses one terminal record in addition to its 16 entries */
static uint32 sample_heap[17][2];

static uint32 audio_key_voices(uint32 enabled, uint32 mask);

static void audio_device_initialize(void)
{
    sint32 initialized;
    spu_bind_transfer(NULL);
    SpuInit();
    (void)SpuSetTransferMode(1);
    memset(sample_heap, 0, sizeof(sample_heap));
    initialized = SpuInitMalloc(16, (char *)sample_heap);
    XASSERT(initialized == 16);
    if (initialized != 16)
        abort();
}

static uint32 audio_upload_samples(const void *src, uint32 bytes)
{
    uint32 written = spu_write_host(src, bytes);
    if (spu_transfer_failed() || written != bytes)
        abort();
    return written;
}

uint32 audio_find_voice(void)
{
    uint32 tick = game_clock.vblank_tick, mask = audio_playback.reserved_voices, idx;
    FUNCTION_MARKER(0x8004410Cu, "SLUS_005.10");
    for (idx = 0u; idx < 24u; ++idx)
    {
        if ((mask & 1u) == 0u)
        {
            SpuVoiceAttr voice = {0};
            voice.voice = 1u << idx;
            SpuGetVoiceAttr(&voice);
            if (voice.envx == 0 && ((tick - audio_playback.voice_started[idx]) & 255u) >= 2u)
                return idx + 1u;
        }
        mask = ((sint32)mask >> 1);
    }
    return 0u;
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
    FUNCTION_MARKER(0x80043FF0u, "SLUS_005.10");
    if (enabled != 0u)
    {
        shadow = audio_playback.keyed_voices;
        SpuSetKey(1, mask & 0xFFFFu);
        SpuSetKey(1, mask & 0xFFFF0000u);
        shadow |= mask;
        audio_playback.keyed_voices = shadow;
        return shadow;
    }
    shadow = audio_playback.keyed_voices;
    shadow &= ~mask;
    audio_playback.keyed_voices = shadow;
    low = (uint16)shadow;
    shadow = (~shadow) >> 16u;
    SpuSetKey(0, shadow << 16u);
    SpuSetKey(0, (uint16)~low);
    return shadow;
}

uint32 audio_set_voice_volume(uint32 channel, uint32 volume, uint32 fallback_result)
{
    uint32 address;
    FUNCTION_MARKER(0x80044574u, "SLUS_005.10");
    if (channel == 0u)
        return fallback_result;
    address = 0x1F801BF0u + (channel << 4);
    SpuSetVoiceVolume((channel - 1u), (sint16)volume, (sint16)(volume >> 16u));
    return address;
}

uint32 audio_initialize_music_catalogue(void)
{
    CdlLOC toc[100];
    sint32 count;
    uint32 skip;
    FUNCTION_MARKER(0x80043A74u, "SLUS_005.10");
    count = CdGetToc2(0, toc);
    XASSERT(count == 13);
    if (count != 13)
    {
        GAME_DEBUG_FPRINTF(stderr, "V8: reviewed MUSIC track catalogue is unavailable\n");
        abort();
    }
    skip = audio_playback.media_format >= 3u ? 1u : 0u;
    audio_playback.music_track_count = (uint8)(count - skip);
    return skip;
}

void audio_play_music(uint32 track)
{
    uint8 mode = 5u;
    sint32 disk_track;
    FUNCTION_MARKER(0x80043CE0u, "SLUS_005.10");
    XASSERT(track < audio_playback.music_track_count);
    if (track >= audio_playback.music_track_count)
        abort();
    audio_playback.music_track = (uint8)track;
    disk_track = (track + (audio_playback.media_format < 3u ? 1u : 2u));
    (void)CdControl(CdlSetmode, &mode, NULL);
    if (!CdPlay(1, &disk_track, 0))
        abort();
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

static void xa_stream_failure(const char *operation)
{
    GAME_DEBUG_FPRINTF(stderr, "V8 XA stream failed: %s\n", operation);
    abort();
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
        filename += 1;
    for (;;)
    {
        character = (uint8)*filename;
        if (character == 0 || character == ';')
            break;
        if (len >= 259 || character == ':')
            xa_stream_failure("filename");
        if (character >= 'a' && character <= 'z')
            character -= 'a' - 'A';
        path[len++] = character == '\\' ? '/' : character;
        filename += 1;
    }
    path[len] = 0;
    if (len == 5)
        xa_stream_failure("empty filename");
    for (len = 5; path[len] != 0; ++len)
        if (path[len] == '.' && path[len + 1] == '.')
            xa_stream_failure("filename");
}

static void xa_stream_complete(uint8 reason, uint8 *result)
{
    sint32 status = xport_xa_stream_status();
    if (status < 0)
        xa_stream_failure("read or decode");
    if (reason == CdlDataEnd && status == 2)
    {
        if (xport_xa_stream_play(0) < 0)
            xa_stream_failure("pause");
        CdReadyCallback(NULL);
        xport_xa_stream_close();
    }
}

void audio_play_speech(const char *filename, sint32 character)
{
    char path[260];
    uint32 first_sector;
    uint32 sectors;
    sint32 opened;
    FUNCTION_MARKER(0x80043DF8, "SLUS_005.10");
    xa_stream_path(filename, path);
    opened = xport_xa_stream_open_file(path, &first_sector, &sectors);
    if (opened < 0)
        xa_stream_failure("open");
    xport_xa_stream_filter(1, character);
    xport_xa_stream_mode(150, 1, 1);
    CdReadyCallback(NULL);
    CdReadyCallback(xa_stream_complete);
    if (xport_xa_stream_play(1) < 0)
    {
        CdReadyCallback(NULL);
        xport_xa_stream_close();
        xa_stream_failure("play");
    }
}

SOUND_BANK *audio_load_bank(const char *filename)
{
    SOUND_BANK *result;
    FUNCTION_MARKER(0x80044360u, "SLUS_005.10");
    if (!asset_stream_open(filename))
        game_fatal(filename);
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
        uint32 voice = audio_find_voice();
        audio_play_voice(voice, bank, sample, volume);
    }
}

void audio_bank_destroy(SOUND_BANK *bank)
{
    FUNCTION_MARKER(0x80044394u, "SLUS_005.10");
    SpuFree(bank->spu_address);
    free(bank->samples);
    free(bank);
}

SOUND_BANK *audio_bank_read_stream(void)
{
    uint16 header[2];
    uint8 transfer_buffer[1024];
    SOUND_BANK *bank;
    uint32 count, spu_address, val, base, idx, remaining, chunk;
    FUNCTION_MARKER(0x800441F8u, "SLUS_005.10");
    asset_read_stream(header, sizeof(header));
    val = header[1];
    spu_address = SpuMalloc((((val << 3u) + 63u) & 0xFFFFFFC0u));
    if (spu_address == 0u)
        game_fatal("Out of SPU RAM");
    if ((sint16)header[0] < 0)
        game_fatal("Invalid sound sample count");
    count = header[0];
    bank = calloc(1, sizeof(*bank));
    if (bank == NULL)
        game_fatal("Cannot allocate sound bank");
    bank->spu_address = ((uint16)(spu_address >> 3u)) << 3u;
    bank->sample_count = count;
    bank->samples = calloc(count, sizeof(*bank->samples));
    if (count != 0 && bank->samples == NULL)
        game_fatal("Cannot allocate sound samples");
    asset_read_stream(bank->samples, count * sizeof(*bank->samples));
    for (idx = 0; idx < count; ++idx)
    {
        val = bank->samples[idx].address;
        base = bank->spu_address >> 3u;
        bank->samples[idx].address = val + base;
    }
    SpuSetTransferStartAddr(spu_address);
    remaining = header[1] << 3u;
    while (remaining != 0u)
    {
        chunk = ((sint32)remaining < 1024) ? remaining : 1024u;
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
    FUNCTION_MARKER(0x800443C8u, "SLUS_005.10");
    if (voice != 0u)
    {
        XASSERT(sample < bank->sample_count);
        if (sample >= bank->sample_count)
            abort();
        entry = &bank->samples[sample];
        val = entry->pitch;
        channel = voice - 1u;
        XASSERT(channel < 24u);
        if (channel >= 24u)
            abort();
        SpuSetVoicePitch(channel, (uint16)val);
        SpuSetVoiceVolume(channel, (sint16)volume, (sint16)(volume >> 16u));
        val = entry->address;
        SpuSetVoiceStartAddr(channel, val << 3u);
        (void)audio_key_voices(1u, 1u << (channel & 31u));
        val = (uint8)game_clock.vblank_tick;
        audio_playback.voice_started[channel] = (uint8)(val);
        fallback_result = 0x800A2FF0u;
    }
    return fallback_result;
}

uint32 audio_start_effect(uint32 voice, const SOUND_BANK *bank, uint32 sample)
{
    uint32 volume, incoming_v0;
    FUNCTION_MARKER(0x8004445Cu, "SLUS_005.10");
    volume = (((sint16)audio_settings.effects_volume));
    incoming_v0 = volume << 16u;
    return audio_start_voice(voice, bank, sample, incoming_v0 + volume, incoming_v0);
}

void audio_play_voice(uint32 voice, const SOUND_BANK *bank, uint32 idx, uint32 volume)
{
    const SOUND_SAMPLE *row;
    uint32 random;
    sint32 product;
    uint32 channel;
    FUNCTION_MARKER(0x80044484u, "SLUS_005.10");
    if (voice == 0u)
        return;
    random = random_next();
    XASSERT(idx < bank->sample_count);
    if (idx >= bank->sample_count)
        abort();
    row = &bank->samples[idx];
    product = (((sint16)row->pitch)) * (random + 0x1C000u);
    channel = voice - 1u;
    XASSERT(channel < 24u);
    if (channel >= 24u)
        abort();
    SpuSetVoicePitch(channel, (uint16)(((product >> 17)) & 0xFFFFu));
    SpuSetVoiceVolume(channel, (sint16)(volume & 0x7FFFu), (sint16)((volume >> 16) & 0x7FFFu));
    SpuSetVoiceStartAddr(channel, row->address << 3);
    audio_key_voices(1u, 1u << (channel & 31u));
    audio_playback.voice_started[channel] = (uint8)game_clock.vblank_tick;
}

void audio_play_effect(uint32 voice, const SOUND_BANK *bank, uint32 idx)
{
    uint32 volume;
    FUNCTION_MARKER(0x8004454Cu, "SLUS_005.10");
    volume = (((sint16)audio_settings.effects_volume));
    audio_play_voice(voice, bank, idx, (volume << 16) + volume);
}

uint32 audio_stop_voice(uint32 channel, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x800441C8u, "SLUS_005.10");
    if (channel == 0u)
        return incoming_v0;
    return audio_key_voices(0u, 1u << ((channel - 1u) & 31u));
}

sint32 audio_init(void)
{
    CdlATV mix = {255u, 0u, 255u, 0u};
    SpuCommonAttr common = {0};
    SpuVoiceAttr voice = {0};
    FUNCTION_MARKER(0x80043EF0u, "SLUS_005.10");
    audio_device_initialize();
    (void)CdMix(&mix);
    common.mask = 0x2C3u;
    common.cd.volume.right = 0x3FFF;
    common.cd.volume.left = 0x3FFF;
    common.mvol.right = 0x3FFF;
    common.mvol.left = 0x3FFF;
    common.cd.mix = 1;
    SpuSetCommonAttr(&common);
    audio_set_settings(0u, 0x2CCCu, 0x2CCCu);
    voice.voice = 0xFFFFFFu;
    voice.mask = 0xFF13u;
    voice.pitch = 0x400u;
    voice.r_mode = 3;
    voice.volume.left = 0x3FFF;
    voice.volume.right = 0x3FFF;
    voice.a_mode = 1;
    voice.s_mode = 1;
    voice.ar = 0u;
    voice.dr = 0u;
    voice.sr = 0u;
    voice.rr = 0u;
    voice.sl = 15u;
    SpuSetVoiceAttr(&voice);
    audio_playback.reserved_voices = 0u;
    return audio_initialize_music_catalogue();
}
