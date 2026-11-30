#include "batch.h"

static uint32 vector_next_word(uint32 address, uint32 pc)
{
    uint32 next = address + 4;
    if ((~(address ^ 4) & (address ^ next) & 0x80000000) != 0)
        xport_mips_overflow_exception(pc);
    return next;
}

uint32 sub_800451F8(void)
{
    uint32 source = 0x80;
    uint32 destination = 0x80045310;
    uint32 word;
    FUNCTION_MARKER(0x800451F8, "SLUS_005.10");
    do {
        word = r_u32(source);
        source = vector_next_word(source, 0x80045208);
        w_u32(destination, word);
        destination = vector_next_word(destination, 0x80045214);
    } while (word != 0);
    source = 0x80045240;
    destination = 0x80;
    do {
        word = r_u32(source);
        source = vector_next_word(source, 0x80045228);
        w_u32(destination, word);
        destination = vector_next_word(destination, 0x80045234);
    } while (word != 0);
    return source;
}
