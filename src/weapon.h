#ifndef WEAPON_H
#define WEAPON_H

#include "object.h"

typedef struct WEAPON
{
    OBJECT object;
    const OBJECT_TEMPLATE *mount;
} WEAPON;

extern const OBJECT_TYPE weapon_type;

uint32 weapon_update_mount(OBJECT *object, uint32 advance);

const OBJECT_HANDLER *weapon_special_handler(uint32 kind);
extern const OBJECT_HANDLER weapon_type_1_handler;
extern const OBJECT_HANDLER weapon_type_2_handler;
extern const OBJECT_HANDLER weapon_type_3_handler;
extern const OBJECT_HANDLER weapon_type_4_handler;
extern const OBJECT_HANDLER weapon_type_5_handler;
extern const OBJECT_HANDLER weapon_special_0_handler;
extern const OBJECT_HANDLER weapon_special_1_handler;
extern const OBJECT_HANDLER weapon_special_2_handler;
extern const OBJECT_HANDLER weapon_special_3_handler;
extern const OBJECT_HANDLER weapon_special_4_handler;
extern const OBJECT_HANDLER weapon_special_5_handler;
extern const OBJECT_HANDLER weapon_special_6_handler;
extern const OBJECT_HANDLER weapon_special_7_handler;
extern const OBJECT_HANDLER weapon_special_8_handler;
extern const OBJECT_HANDLER weapon_special_9_handler;
extern const OBJECT_HANDLER weapon_special_10_handler;
extern const OBJECT_HANDLER weapon_special_11_handler;
extern const OBJECT_HANDLER weapon_special_12_handler;

extern const OBJECT_HANDLER weapon_primary_handler;

#endif
