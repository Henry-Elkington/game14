#include "game_camera.h"

#include <math.h>

#include "collision.h"
#include "framework.h"
#include "raymath.h"

static const float CAMERA_MIN_PITCH = -1.45f;
static const float CAMERA_MAX_PITCH = 1.45f;
static const float CAMERA_MIN_DISTANCE = 2.5f;
static const float CAMERA_MAX_DISTANCE = 8.0f;
static const float CAMERA_MOUSE_SENSITIVITY = 0.0008f;

static float ClampPitch(float pitch) {
    return Clamp(pitch, CAMERA_MIN_PITCH, CAMERA_MAX_PITCH);
}

void GameCameraInit(void) {
    game_camera.yaw = 0.0f;
    game_camera.pitch = 0.0f;
    game_camera.distance = 4.0f;
    game_camera.capture_enabled = false;
    game_camera.camera = (Camera3D){
        .position = (Vector3){0.0f, 5.0f, -6.0f},
        .target = (Vector3){0.0f, 1.2f, 0.0f},
        .up = (Vector3){0.0f, 1.0f, 0.0f},
        .fovy = 70.0f,
        .projection = CAMERA_PERSPECTIVE,
    };
}

void GameCameraUpdate(void) {
    if (game_camera.capture_enabled) {
        Vector2 mouse_delta = GetMouseDelta();
        game_camera.yaw -= mouse_delta.x * CAMERA_MOUSE_SENSITIVITY;
        game_camera.pitch -= mouse_delta.y * CAMERA_MOUSE_SENSITIVITY;
        game_camera.pitch = ClampPitch(game_camera.pitch);
    }

    game_camera.distance -= GetMouseWheelMove() * 0.6f;
    game_camera.distance = Clamp(game_camera.distance, CAMERA_MIN_DISTANCE, CAMERA_MAX_DISTANCE);
}

void GameCameraDraw(void) {
}

void GameCameraSetCapture(bool capture_enabled) {
    game_camera.capture_enabled = capture_enabled;
    if (capture_enabled) {
        DisableCursor();
    } else {
        EnableCursor();
    }
}

Vector3 GameCameraGetMoveForward(void) {
    Vector3 forward = {sinf(game_camera.yaw), 0.0f, cosf(game_camera.yaw)};
    return Vector3Normalize(forward);
}

Vector3 GameCameraGetMoveRight(void) {
    Vector3 forward = GameCameraGetMoveForward();
    Vector3 right = {-forward.z, 0.0f, forward.x};
    return Vector3Normalize(right);
}

void GameCameraResolve(void) {
    Vector3 focus = PlayerGetCameraFocus();
    float horizontal = cosf(game_camera.pitch);
    Vector3 back = {
        sinf(game_camera.yaw) * horizontal,
        sinf(game_camera.pitch),
        cosf(game_camera.yaw) * horizontal,
    };
    Vector3 desired_position = Vector3Subtract(focus, Vector3Scale(Vector3Normalize(back), game_camera.distance));
    float resolved_distance = CollisionResolveCameraDistance(&world, focus, desired_position, 0.2f);
    Vector3 direction = Vector3Normalize(Vector3Subtract(desired_position, focus));

    game_camera.camera.target = focus;
    game_camera.camera.position = Vector3Add(focus, Vector3Scale(direction, resolved_distance));
    game_camera.camera.up = (Vector3){0.0f, 1.0f, 0.0f};
}
