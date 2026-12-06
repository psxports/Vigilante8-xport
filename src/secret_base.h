#ifndef SECRET_BASE_H
#define SECRET_BASE_H

#include "xport.h"

typedef struct SECRET_BASE_STATE
{
    uint32 rocket_active;
} SECRET_BASE_STATE;

extern SECRET_BASE_STATE secret_base_state;

typedef struct OBJECT OBJECT;
typedef struct VEHICLE VEHICLE;

#endif
