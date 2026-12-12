#include "gfx/hs_left.h"
#include <stdint.h>
#include <fileioc.h>

#define HSLEFT_HEADER_SIZE 0

unsigned char *HSLEFT_appvar[1] =
{
    (unsigned char*)0,
};

unsigned char HSLEFT_init(void)
{
    uintptr_t data;
    unsigned int i;
    uint8_t appvar;

    appvar = ti_Open("HSLEFT", "r");
    if (appvar == 0)
    {
        return 0;
    }

    data = (uintptr_t)ti_GetDataPtr(appvar) - (uintptr_t)HSLEFT_appvar[0] + HSLEFT_HEADER_SIZE;
    for (i = 0; i < 1; i++)
    {
        HSLEFT_appvar[i] += data;
    }

    ti_Close(appvar);

    return 1;
}

