#ifndef V8_DIAGNOSTICS_H
#define V8_DIAGNOSTICS_H

#include <stdio.h>

#ifndef NDEBUG
#define V8_DEBUG_PRINTF(...) printf(__VA_ARGS__)
#define V8_DEBUG_FPRINTF(...) fprintf(__VA_ARGS__)
#define V8_DEBUG_PUTS(...) puts(__VA_ARGS__)
#else
#define V8_DEBUG_PRINTF(...) ((void)0)
#define V8_DEBUG_FPRINTF(...) ((void)0)
#define V8_DEBUG_PUTS(...) ((void)0)
#endif

#endif
