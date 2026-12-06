#include "random.h"
#include "xport_trace.h"

typedef struct RANDOM_GENERATOR
{
    uint32 state;
    uint8 feedback;
} RANDOM_GENERATOR;

/* original process defaults; explicit seed calls reset both fields */
static RANDOM_GENERATOR generator = {0x31415926u, 0u};

void random_seed(uint32 seed)
{
    FUNCTION_MARKER(0x8001714Cu, "SLUS_005.10");
    generator.state = seed;
    generator.feedback = 0;
}

uint32 random_next(void)
{
    uint32 prev_feedback, prev_state, state;
    FUNCTION_MARKER(0x80017160u, "SLUS_005.10");
    prev_feedback = generator.feedback;
    prev_state = generator.state;
    generator.feedback = (uint8)prev_state;
    state = (prev_state >> 1u) + (prev_feedback << 31u);
    state ^= prev_state << 12u;
    state ^= state >> 20u;
    generator.state = state;
    return state & 0x7FFFu;
}

uint32 random_next_word(void)
{
    uint32 prev_feedback, prev_state, state;
    FUNCTION_MARKER(0x8001719Cu, "SLUS_005.10");
    prev_feedback = generator.feedback;
    prev_state = generator.state;
    generator.feedback = (uint8)prev_state;
    state = (prev_state >> 1u) + (prev_feedback << 31u);
    state ^= prev_state << 12u;
    state ^= state >> 20u;
    generator.state = state;
    return state;
}
