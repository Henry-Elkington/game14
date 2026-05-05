#ifndef HUD_H
#define HUD_H

#include <stdbool.h>

typedef struct {
    bool show_hud;
} GameUi;

void HudInit(void);
void HudUpdate(void);
void HudDraw(void);

#endif
