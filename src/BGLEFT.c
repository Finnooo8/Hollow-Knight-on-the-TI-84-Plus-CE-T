#include "gfx/background_left.h"
#include <stdint.h>
#include <fileioc.h>

#define BGLEFT_HEADER_SIZE 0

unsigned char *BGLEFT_appvar[1] =
{
    (unsigned char*)0,
};

unsigned char BGLEFT_init(void)
{
    uintptr_t data;
    unsigned int i;
    uint8_t appvar;

    appvar = ti_Open("BGLEFT", "r");
    if (appvar == 0)
    {
        return 0;
    }

    data = (uintptr_t)ti_GetDataPtr(appvar) - (uintptr_t)BGLEFT_appvar[0] + BGLEFT_HEADER_SIZE;
    for (i = 0; i < 1; i++)
    {
        BGLEFT_appvar[i] += data;
    }

    ti_Close(appvar);

    return 1;
}

