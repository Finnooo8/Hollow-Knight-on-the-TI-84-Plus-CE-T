#include "gfx/hs_right.h"
#include <stdint.h>
#include <fileioc.h>

#define HSRIGHT_HEADER_SIZE 0

unsigned char *HSRIGHT_appvar[1] =
{
    (unsigned char*)0,
};

unsigned char HSRIGHT_init(void)
{
    uintptr_t data;
    unsigned int i;
    uint8_t appvar;

    appvar = ti_Open("HSRIGHT", "r");
    if (appvar == 0)
    {
        return 0;
    }

    data = (uintptr_t)ti_GetDataPtr(appvar) - (uintptr_t)HSRIGHT_appvar[0] + HSRIGHT_HEADER_SIZE;
    for (i = 0; i < 1; i++)
    {
        HSRIGHT_appvar[i] += data;
    }

    ti_Close(appvar);

    return 1;
}

