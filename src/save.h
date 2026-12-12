#ifndef SAVE_H
#define SAVE_H

#include <stdbool.h>

typedef struct {
    bool ascended_menu;
    bool radiant_menu;
    bool thanks_menu;
} SaveData;

void Save_Game(void);
void Load_Game(void);

#endif