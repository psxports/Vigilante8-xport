#ifndef PROFILE_H
#define PROFILE_H

#include "xport.h"

enum
{
    PROFILE_NICKNAME_LIMIT = 16
};

sint32 profile_save(void);
sint32 profile_load(void);
const char *profile_player_name(uint32 character);
#if USE_NET
uint32 profile_room_token(const char *room);
sint32 profile_remember_room(const char *room, uint32 token);
#endif

#endif
