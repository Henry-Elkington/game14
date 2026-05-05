#include <stdbool.h>

#include "framework.h"
#include "hud.h"
#include "raylib.h"

static void GameInit(void);
static void GameUpdate(void);
static void GameDraw(void);

int main(void) {
    const int screen_width = 1920;
    const int screen_height = 1080;

    InitWindow(screen_width, screen_height, "movement slice");
    SetExitKey(KEY_NULL);
    SetTargetFPS(120);

    GameInit();
    while (!WindowShouldClose()) {
        GameUpdate();
        GameDraw();
    }

    CloseWindow();

    return 0;
}

static void GameInit(void) {
    WorldInit();
    PlayerInit();
    GameCameraInit();
    HudInit();
    GameCameraSetCapture(true);
}

static void GameUpdate(void) {
    if (IsKeyPressed(KEY_ESCAPE)) {
        GameCameraSetCapture(!game_camera.capture_enabled);
    }

    if (!game_camera.capture_enabled && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        GameCameraSetCapture(true);
    }

    WorldUpdate();
    GameCameraUpdate();
    PlayerUpdate();
    HudUpdate();

    GameCameraResolve();
}

static void GameDraw(void) {
    BeginDrawing();

    ClearBackground((Color){178, 214, 255, 255});

    BeginMode3D(game_camera.camera);

    DrawGrid(40, 1.0f);
    WorldDraw();
    PlayerDraw();
    GameCameraDraw();

    EndMode3D();

    HudDraw();

    EndDrawing();
}
