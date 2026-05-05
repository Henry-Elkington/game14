#include "hud.h"

#include "framework.h"
#include "raylib.h"

void HudInit(void) {
    ui.show_hud = true;
}

void HudUpdate(void) {
}

void HudDraw(void) {
    if (!ui.show_hud) {
        return;
    }

    DrawRectangle(16, 16, 280, 130, Fade(BLACK, 0.45f));
    PlayerDrawDebug(28, 26);
}
