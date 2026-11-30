#include "batch.h"
#include "psx.h"
#include <stdio.h>
#include <stdlib.h>


void sub_8001714C(uint32 seed);
uint32 sub_80017160(void);
uint32 sub_8001719C(void);
uint32 v8_shell_lzc(uint32 flags);



static uint32 sub_801014D0_SHELL(uint32 base,uint32 record)
{
    uint64 packed=0u,remaining;
    uint32 index,sum=0u,checksum,first,second;
    FUNCTION_MARKER(0x000014D0u, "SHELL.DLL");
    for(index=0u;index<12u;++index)
        packed=(packed<<5u)|r_u8(0x80065950u+index);
    remaining=packed;
    for(index=0u;index<13u;++index)
    {
        sum+=(uint32)(remaining%26u);
        remaining/=26u;
    }
    checksum=sum%26u;
    sub_8001714C(0x31415926u);
    for(index=0u;index<checksum;++index)
        (void)sub_80017160();
    first=sub_8001719C()>>3u;
    second=sub_8001719C();
    packed^=((uint64)first<<32u)|second;
    w_u8(record,checksum);
    for(index=1u;index<14u;++index)
    {
        w_u8(record+index,(uint32)(packed%26u));
        packed/=26u;
    }
    return record;
}

void sub_8010C690(uint32 base)
{
    uint32 previous,character,slot,flags,stage,changed,value;
    FUNCTION_MARKER(0x0000C690u, "SHELL.DLL");
    previous=sub_801012F8(base);
    character=(uint32)r_s8(0x80065674u);
    slot=0x80065950u+character;
    flags=r_u8(slot);
    stage=(uint32)r_s8(0x80065904u);
    value=31u-v8_shell_lzc(flags);
    if(stage==value)
    {
        stage=(uint32)r_s8(0x80065904u);
        value=(flags & ~(1u<<(stage&31u))) | (2u<<(stage&31u));
        w_u8(slot,value);
    }
    sub_801014D0_SHELL(base,0x80065C08u);
    stage=(uint32)r_s8(0x80065904u);
    value=r_u8(slot)|(1u<<(stage&31u));
    w_u8(slot,value);
    sub_801014D0_SHELL(base,0x80065C16u);
    changed=previous^sub_801012F8(base);
    value=31u-v8_shell_lzc(changed);
    w_u8(0x80065920u,value);
    w_u8(slot,flags);
}

uint32 sub_801016B4(uint32 record)
{
    uint32 index;
    FUNCTION_MARKER(0x000016B4, "SHELL.DLL");
    sub_801014D0_SHELL(0, record);
    for (index = 0; index < 14; ++index) {
        uint32 character = r_u8(record + index);
        w_u8(record + index, character + 65);
    }
    w_u8(record + 14, 0);
    return record;
}
