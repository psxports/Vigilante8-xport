#ifndef AUDIO_SETTINGS_H
#define AUDIO_SETTINGS_H

#include "xport.h"

typedef struct AUDIO_SETTINGS
{
    uint16 music_volume;
    uint16 effects_volume;
    uint8 mono;
} AUDIO_SETTINGS;

extern AUDIO_SETTINGS audio_settings;
uint32 audio_set_settings(uint32 stereo, uint32 music_volume, uint32 effects_volume);

#endif
