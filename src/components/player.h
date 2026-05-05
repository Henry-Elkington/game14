#ifndef PLAYER_H
#define PLAYER_H

#include "collision.h"
#include "raylib.h"

typedef enum {
    PLAYER_STATE_GROUNDED = 0,
    PLAYER_STATE_AIRBORNE,
    PLAYER_STATE_SLIDE,
    PLAYER_STATE_LEDGE_HANG,
    PLAYER_STATE_LEDGE_CLIMB
} PlayerState;

typedef struct {
    Vector3 position;
    Vector3 velocity;
    Vector3 dir;
    Vector3 ledge_hang_position;
    Vector3 ledge_stand_position;
    Vector3 climb_start_position;
    CollisionLedgeDebug ledge_debug;
    float radius;
    float height;
    float facing_yaw;
    float climb_t;
    int crouch_jump_window_frames;
    int ledge_regrab_cooldown_frames;
    bool grounded;
    bool running;
    bool crouching;
    PlayerState state;
} Player;

void PlayerInit(void);
void PlayerUpdate(void);
void PlayerDraw(void);

void PlayerDrawDebug(int x, int y);
Vector3 PlayerGetCameraFocus(void);

#endif
