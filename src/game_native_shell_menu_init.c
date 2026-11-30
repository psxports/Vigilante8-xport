#include "psx.h"

static uint32 sub_8010EDF0(sint32 character)
{
    FUNCTION_MARKER(0x0000EDF0u, "SHELL.DLL");
    uint32 classification = r_u8(0x80065175u + ((uint32)character & 0xFFu));
    sint32 byte = (sint8)character;
    if ((classification & 4u) != 0u)
        return (uint32)(byte - 0x30);
    if ((classification & 3u) != 0u)
    {
        /* Original 80052D18 uses the mutable guest classification table */
        if ((r_u8(0x80065175u + ((uint32)byte & 0xFFu)) & 1u) != 0u)
            byte += 0x20;
        return (uint32)((sint8)byte - 0x57);
    }
    return 0x0098967Fu;
}

static uint32 shell_EC60(uint32 text)
{
    uint32 sign = 1u, radix = 10u, total = 0u, digit;
    sint32 character;
    if (text == 0u)
        return 0u;
    while ((r_u8(0x80065175u + r_u8(text)) & 8u) != 0u)
        ++text;
    character = (sint8)r_u8(text);
    if (character == '-')
    {
        do
        {
            ++text;
            character = (sint8)r_u8(text);
            sign = 0u - sign;
        } while (character == '-');
    }
    if (character == '0')
    {
        ++text;
        character = (sint8)r_u8(text);
        if (character == 'X' || character == 'x')
        {
            ++text;
            radix = 16u;
        }
        else if (character == 'B' || character == 'b')
        {
            ++text;
            radix = 2u;
        }
        else
            radix = 8u;
    }
    for (;;)
    {
        digit = sub_8010EDF0((sint8)r_u8(text));
        ++text;
        if (digit >= radix)
            break;
        total = total * radix + digit;
    }
    return total * sign;
}
