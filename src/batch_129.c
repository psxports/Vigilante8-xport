#include "xport.h"
#include "batch.h"
#include "game_diagnostics.h"
#include "psx_press.h"
#include <stdlib.h>

uint32 sub_8010E330(uint32 output, uint32 words)
{
    uint32 transfer_words;
    FUNCTION_MARKER(0x0000E330, "SHELL.DLL");
    transfer_words = words & ~31u;
    if (transfer_words > 0x80000u) {
        V8_DEBUG_FPRINTF(stderr, "MDEC output exceeds guest memory: words=%u\n", words);
        abort();
    }
    DecDCTout(psx_addr(output, (size_t)transfer_words * 4), (sint32)words);
    return 0x1F801098;
}

uint32 sub_8010E350(uint32 mode)
{
    FUNCTION_MARKER(0x0000E350, "SHELL.DLL");
    if (mode != 0) return (sub_8010E744() >> 29) & 1;
    return (uint32)DecDCTinSync(0);
}

uint32 sub_8010E38C(uint32 mode)
{
    FUNCTION_MARKER(0x0000E38C, "SHELL.DLL");
    if (mode != 0) return (sub_8010E744() >> 24) & 1;
    return (uint32)DecDCToutSync(0);
}

uint32 sub_8010E744(void)
{
    FUNCTION_MARKER(0x0000E744, "SHELL.DLL");
    return mdec_psyq_status();
}
