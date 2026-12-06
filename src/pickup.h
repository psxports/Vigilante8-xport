#ifndef PICKUP_H
#define PICKUP_H

#include "object_callback.h"

OBJECT *pickup_spawn_from_src(uint32 mask, OBJECT *src);

OBJECT *pickup_spawn_falling(uint32 mask, const sint32 *pos, const sint32 *velocity);
intptr pickup_handle_destroyed_object(OBJECT *object);
uint32 pickup_fill_weapons(uint32 mask);
uint32 pickup_fill_supplies(void);

extern const OBJECT_FACTORY main_pu_weapon_upgrade_factory;
extern const OBJECT_HANDLER main_pu_weapon_upgrade_handler;

#endif
