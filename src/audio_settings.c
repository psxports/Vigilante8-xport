#include "audio_settings.h"
#include "game.h"
#include "xport_trace.h"

AUDIO_SETTINGS audio_settings;

uint32 audio_set_settings(uint32 stereo, uint32 music_volume, uint32 effects_volume)
{
    SpuCommonAttr cd = {0};
    volatile uint8 local_bytes[4];
    sint32 scaled_volume;
    uint32 result;

    FUNCTION_MARKER(0x80044080u, "SLUS_005.10");
    local_bytes[0] = 0xFFu;
    local_bytes[1] = stereo == 0u ? 0xFFu : 0u;
    local_bytes[2] = stereo != 0u ? 0xFFu : 0u;
    scaled_volume = ((sint16)(uint16)(music_volume << 1));
    local_bytes[3] = 0u;
    cd.mask = SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR;
    cd.cd.volume.left = (sint16)scaled_volume;
    cd.cd.volume.right = (sint16)scaled_volume;
    SpuSetCommonAttr(&cd);
    audio_settings.effects_volume = (uint16)effects_volume;
    audio_settings.music_volume = (uint16)music_volume;
    result = stereo == 0u;
    audio_settings.mono = (uint8)result;
    return result;
}
