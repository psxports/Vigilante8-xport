#ifndef TRANSITION_H
#define TRANSITION_H

#include "xport.h"

void transition_reset(void);
void transition_start(uint32 mode);
void transition_render_frame(void);
void transition_poll(void);
void transition_stop(uint32 wait);

#endif
