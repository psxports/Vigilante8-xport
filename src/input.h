#ifndef INPUT_H
#define INPUT_H

#include "xport.h"

typedef struct PAD_BUTTON_MAPPING
{
    uint32 low;
    uint32 high;
} PAD_BUTTON_MAPPING;

typedef struct PAD_BINDINGS
{
    PAD_BUTTON_MAPPING buttons[2][6];
    uint16 axes[2][6];
} PAD_BINDINGS;

extern PAD_BINDINGS input_bindings;

typedef struct INPUT_BUTTONS
{
    uint32 held;
    uint32 pad[2];
} INPUT_BUTTONS;

extern INPUT_BUTTONS input_buttons;

typedef union PAD_AXES
{
    uint32 packed;
    uint8 val[4];
} PAD_AXES;

typedef struct PAD_INPUT
{
    sint16 type;
    uint16 repeat_ticks;
    uint32 dir_history;
    uint32 buttons;
    uint32 raw_buttons;
    PAD_AXES axes;
    PAD_AXES prev_axes;
} PAD_INPUT;

extern PAD_INPUT pad_input[2];

// gameplay uses logical slots online and physical ports offline
PAD_INPUT *input_player(uint32 player);
uint32 input_local_port(uint32 player);

#if USE_NET
    #include "net.h"
typedef NET_SESSION_INPUT PLAYER_COMMAND;

sint32 input_players_begin(uint32 local);
sint32 input_players_set_local(uint32 local);
void input_players_end(void);
sint32 input_players_active(void);
PLAYER_COMMAND input_player_sample(void);
// one command for each NET_SESSION_CAPACITY slot, applied once per simulation tick
sint32 input_players_step(const PLAYER_COMMAND *commands);
#endif

typedef struct PAD_RUMBLE
{
    uint8 output[2];
    uint8 init_state;
    uint8 enabled;
    uint8 frames;
    uint8 strength;
    uint8 delay;
    uint8 decay;
} PAD_RUMBLE;

extern PAD_RUMBLE pad_rumble[2];
void input_rumble_start(uint32 port, uint32 frames, uint32 strength, uint32 delay, uint32 decay);
void input_rumble_set_frames(uint32 port, uint8 frames);
void input_rumble_set_decay(uint32 port, uint32 strength, uint32 delay, uint32 decay);

typedef struct PAD_REPORT
{
    uint8 status;
    uint8 id;
    uint8 buttons[2];
    uint8 axes[4];
    uint8 protocol_payload[26];
} PAD_REPORT;

typedef struct PAD_INPUT_QUEUE
{
    PAD_REPORT live[2];
    PAD_REPORT frames[8][2];
    uint8 producer;
    uint8 consumer;
} PAD_INPUT_QUEUE;

extern PAD_INPUT_QUEUE input_queue;
extern uint8 input_axis_curve[2][4][256];
uint32 input_calibrate_axis(uint8 *curve, sint32 minimum, sint32 center, sint32 maximum);
uint32 input_init(void);
void input_sample_pad(void);
uint32 input_pad_type(uint32 port);
uint32 input_poll(void);

typedef struct REPLAY_FRAME
{
    uint16 ticks;
    uint16 buttons;
} REPLAY_FRAME;

typedef struct REPLAY_FILE
{
    uint8 mode;
    uint8 arena;
    uint8 cars[6];
    REPLAY_FRAME frames[];
} REPLAY_FILE;

typedef struct INPUT_REPLAY
{
    REPLAY_FILE *file;
    uint32 frame_count;
    uint32 cursor;
    uint32 mode;
    uint16 remaining;
} INPUT_REPLAY;

extern INPUT_REPLAY input_replay;

uint32 replay_rec(void);
uint32 replay_start(void);
uint32 replay_start_if(uint32 gate);
uint32 replay_stop(void);
uint32 replay_load(const char *path);
void replay_release(void);

typedef struct VEHICLE VEHICLE;

uint32 weapons_apply_controls(VEHICLE *object, PAD_INPUT *input);

#endif
