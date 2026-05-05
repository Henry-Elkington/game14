#ifndef GAME_CAMERA_H
#define GAME_CAMERA_H

#include <stdbool.h>

#include "raylib.h"

typedef struct {
    Camera3D camera;
    float yaw;
    float pitch;
    float distance;
    bool capture_enabled;
} GameCamera;

void GameCameraInit(void);
void GameCameraUpdate(void);
void GameCameraDraw(void);
void GameCameraSetCapture(bool capture_enabled);
Vector3 GameCameraGetMoveForward(void);
Vector3 GameCameraGetMoveRight(void);
void GameCameraResolve(void);

#endif
