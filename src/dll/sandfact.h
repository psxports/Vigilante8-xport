#ifndef SANDFACT_H
#define SANDFACT_H

#include "object.h"

typedef struct SAND_FACTORY
{
    OBJECT object;
    uint16 *heights;
    sint32 max_height;
} SAND_FACTORY;

extern const OBJECT_TYPE sand_factory_type;

#endif
