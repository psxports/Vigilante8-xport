#ifndef INPUT_QUEUE_H
#define INPUT_QUEUE_H

#include "xport.h"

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

#endif
