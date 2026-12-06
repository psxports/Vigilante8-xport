#include "input_rumble.h"
#include "xport_trace.h"

PAD_RUMBLE pad_rumble[2];

void input_rumble_start(uint32 port, uint32 frames, uint32 strength, uint32 delay, uint32 decay)
{
    FUNCTION_MARKER(0x80012028u, "SLUS_005.10");
    pad_rumble[port].frames = (uint8)frames;
    pad_rumble[port].strength = (uint8)strength;
    pad_rumble[port].delay = (uint8)delay;
    pad_rumble[port].decay = (uint8)decay;
}

void input_rumble_set_frames(uint32 port, uint8 frames)
{
    FUNCTION_MARKER(0x80012050u, "SLUS_005.10");
    pad_rumble[port].frames = frames;
}

void input_rumble_set_decay(uint32 port, uint32 strength, uint32 delay, uint32 decay)
{
    FUNCTION_MARKER(0x80012068u, "SLUS_005.10");
    pad_rumble[port].strength = (uint8)strength;
    pad_rumble[port].delay = (uint8)delay;
    pad_rumble[port].decay = (uint8)decay;
}
