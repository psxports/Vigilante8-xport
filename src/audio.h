#ifndef AUDIO_H
#define AUDIO_H

#include "xport.h"

typedef struct AUDIO_SETTINGS
{
    uint16 music_volume;
    uint16 effects_volume;
    uint8 mono;
} AUDIO_SETTINGS;

extern AUDIO_SETTINGS audio_settings;
uint32 audio_set_settings(uint32 stereo, uint32 music_volume, uint32 effects_volume);

typedef struct SOUND_SAMPLE
{
    /* relative to the bank base, in eight-byte units */
    uint16 address;
    uint16 pitch;
} SOUND_SAMPLE;

typedef struct SOUND_BANK
{
    uint32 spu_address;
    uint32 sample_count;
    SOUND_SAMPLE *samples;
} SOUND_BANK;

void audio_bank_destroy(SOUND_BANK *bank);
void audio_play_nearby(const SOUND_BANK *bank, uint32 sample, const sint32 *pos);

SOUND_BANK *audio_bank_read_stream(void);
SOUND_BANK *audio_load_bank(const char *filename);
uint32 audio_start_voice(uint32 voice, const SOUND_BANK *bank, uint32 sample, uint32 volume, uint32 fallback_result);
uint32 audio_start_effect(uint32 voice, const SOUND_BANK *bank, uint32 sample);
void audio_play_voice(uint32 voice, const SOUND_BANK *bank, uint32 idx, uint32 volume);
void audio_play_effect(uint32 voice, const SOUND_BANK *bank, uint32 idx);
void audio_play_at_point(uint32 voice, const SOUND_BANK *bank, uint32 sample, const sint32 *pos);
uint32 audio_start_voice_at_point(uint32 voice, const SOUND_BANK *bank, uint32 sample, const sint32 *point);

typedef struct AUDIO_PLAYBACK
{
    uint32 reserved_voices;
    uint32 keyed_voices;
    uint8 voice_started[24];
    uint8 music_track;
    uint8 music_track_count;
    uint32 media_format;
    SOUND_BANK *main_bank;
} AUDIO_PLAYBACK;

extern AUDIO_PLAYBACK audio_playback;

uint32 audio_find_voice(void);
uint32 audio_stop_voices(void);

uint32 audio_set_voice_volume(uint32 channel, uint32 volume, uint32 fallback_result);

uint32 audio_initialize_music_catalogue(void);
void audio_play_music(uint32 track);
uint32 audio_pause_music(void);
uint32 audio_resume_music(void);
void audio_play_speech(const char *filename, sint32 character);
void audio_stop_speech(void);

struct VEHICLE;
uint32 audio_vehicle_effect(const struct VEHICLE *owner, uint32 voice, const SOUND_BANK *bank, uint32 sample);
uint32 audio_pos_volume(const sint32 *pos);
uint32 audio_loop_volume(const sint32 *pos);

uint32 audio_stop_voice(uint32 voice, uint32 incoming_v0);
sint32 audio_init(void);

#endif
