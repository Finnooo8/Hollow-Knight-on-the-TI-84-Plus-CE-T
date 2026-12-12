#include "gfx/background_right.h"
#include <stdint.h>
#include <fileioc.h>

#define BGRIGHT_HEADER_SIZE 0

unsigned char *BGRIGHT_appvar[1] =
{
    (unsigned char*)0,
};

unsigned char BGRIGHT_init(void)
{
    uintptr_t data;
    unsigned int i;
    uint8_t appvar;

    appvar = ti_Open("BGRIGHT", "r");
    if (appvar == 0)
    {
        return 0;
    }

    data = (uintptr_t)ti_GetDataPtr(appvar) - (uintptr_t)BGRIGHT_appvar[0] + BGRIGHT_HEADER_SIZE;
    for (i = 0; i < 1; i++)
    {
        BGRIGHT_appvar[i] += data;
    }

    ti_Close(appvar);

    return 1;
}

