#include <fileioc.h>
#include "save.h"

extern bool ascended_menu;
extern bool radiant_menu;
extern bool thanks_menu;

void Save_Game(void)
{
    SaveData data = {
        ascended_menu,
        radiant_menu,
        thanks_menu
    };

    ti_var_t file = ti_Open("HKSAVE", "w");

    if (!file) return;

    if (ti_Write(&data, sizeof(data), 1, file) == 1) {
        ti_SetArchiveStatus(true, file);
    }

    ti_Close(file);
}

void Load_Game(void)
{
    ti_var_t file = ti_Open("HKSAVE", "r");

    if (!file) return;

    SaveData data;

    if (ti_GetSize(file) == sizeof(data) &&
        ti_Read(&data, sizeof(data), 1, file) == 1) {

        ascended_menu = data.ascended_menu;
        radiant_menu = data.radiant_menu;
        thanks_menu = data.thanks_menu;
    }

    ti_Close(file);
}