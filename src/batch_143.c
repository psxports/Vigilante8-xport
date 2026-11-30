#include "batch.h"
#include <stdlib.h>

static uint32 pad_kernel_offset(uint32 base, uint32 offset, uint32 pc)
{
    uint32 result = base + offset;
    if ((~(base ^ offset) & (base ^ result) & 0x80000000) != 0)
        xport_mips_overflow_exception(pc);
    return result;
}

void sub_80111A88(uint32 incoming_ra)
{
    uint32 base;
    uint32 address;
    uint32 index;
    FUNCTION_MARKER(0x00011A88, "SHELL.DLL");
    w_u32(0x80113580, incoming_ra);
    (void)EnterCriticalSectionPSX();
    base = r_u32(GetB0Table() + 0x16C);
    address = pad_kernel_offset(base, 0x884, 0x80111AB0);
    w_u32(0x80113588, address);
    address = pad_kernel_offset(base, 0x894, 0x80111ABC);
    w_u32(0x8011358C, address);
    for (index = 0; index < 11; ++index) {
        w_u32(base + 0x594, 0);
        base += 4;
    }
    FlushCache();
    if (r_u32(0x80113580) != incoming_ra)
        abort();
}

void sub_80111B00(uint32 incoming_ra)
{
    uint32 base;
    uint32 address;
    uint32 index;
    FUNCTION_MARKER(0x00011B00, "SHELL.DLL");
    w_u32(0x80113590, incoming_ra);
    (void)EnterCriticalSectionPSX();
    base = r_u32(GetB0Table() + 0x16C);
    address = pad_kernel_offset(base, 0x62C, 0x80111B2C);
    for (index = 0; index < 9; ++index) {
        w_u32(address, 0);
        address += 4;
    }
    FlushCache();
    ExitCriticalSection();
    if (r_u32(0x80113590) != incoming_ra)
        abort();
}

uint32 sub_8011173C(uint32 type, uint32 destination, uint32 argument2, uint32 argument3)
{
    FUNCTION_MARKER(0x0001173C, "SHELL.DLL");
    sub_80111B00(0x80111768);
    (void)EnterCriticalSectionPSX();
    sub_80111A88(0x80111778);
    ExitCriticalSection();
    ChangeClearPAD(0);
    (void)sub_801118C4();
    (void)PAD_init2(type, destination);
    w_u32(0x80113374, 1);
    return 1;
}

uint32 sub_801117CC(uint32 buffer0, uint32 size0, uint32 buffer1, uint32 size1)
{
    FUNCTION_MARKER(0x000117CC, "SHELL.DLL");
    sub_80111B00(0x801117F8);
    (void)EnterCriticalSectionPSX();
    sub_80111A88(0x80111808);
    ExitCriticalSection();
    ChangeClearPAD(0);
    (void)sub_801118C4();
    (void)InitPAD(buffer0, size0, buffer1, size1);
    w_u32(0x80113374, 1);
    return 1;
}
