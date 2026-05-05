#include "player.h"

#include <math.h>
#include <stdio.h>

#include "framework.h"
#include "raylib.h"
#include "raymath.h"

// shrink the body when low
static float PlayerVisualHeight(void) {
    if (player.grounded && (player.crouching || player.state == PLAYER_STATE_SLIDE)) {
        return player.height * 0.62f;
    }
    return player.height;
}

// build bounds for draw
static BoundingBox PlayerBounds(void) {
    BoundingBox bounds = {
        .min = {player.position.x - player.radius, player.position.y, player.position.z - player.radius},
        .max = {player.position.x + player.radius, player.position.y + player.height, player.position.z + player.radius},
    };
    return bounds;
}

// name the current state
static const char *PlayerStateName(PlayerState state) {
    switch (state) {
    case PLAYER_STATE_GROUNDED:
        return "grounded";
    case PLAYER_STATE_AIRBORNE:
        return "air";
    case PLAYER_STATE_SLIDE:
        return "slide";
    case PLAYER_STATE_LEDGE_HANG:
        return "hang";
    case PLAYER_STATE_LEDGE_CLIMB:
        return "climb";
    default:
        return "unknown";
    }
}

// pick the body color
static Color PlayerStateColor(void) {
    if (player.state == PLAYER_STATE_GROUNDED) {
        if (player.crouching) {
            return (Color){120, 214, 160, 255};
        }
        if (player.running) {
            return (Color){255, 140, 64, 255};
        }
    }

    switch (player.state) {
    case PLAYER_STATE_GROUNDED:
        return (Color){220, 82, 68, 255};
    case PLAYER_STATE_AIRBORNE:
        return (Color){77, 163, 255, 255};
    case PLAYER_STATE_SLIDE:
        return (Color){255, 196, 64, 255};
    case PLAYER_STATE_LEDGE_HANG:
        return (Color){170, 113, 255, 255};
    case PLAYER_STATE_LEDGE_CLIMB:
        return (Color){88, 208, 144, 255};
    default:
        return (Color){220, 82, 68, 255};
    }
}

// draw the player and debug
void PlayerDraw(void) {
    float draw_height = PlayerVisualHeight();
    Vector3 base = {
        player.position.x,
        player.position.y,
        player.position.z,
    };
    Vector3 center = {
        player.position.x,
        player.position.y + draw_height * 0.5f,
        player.position.z,
    };
    Vector3 top = {
        player.position.x,
        player.position.y + draw_height,
        player.position.z,
    };
    Vector3 forward = {sinf(player.facing_yaw), 0.0f, cosf(player.facing_yaw)};
    Vector3 face = Vector3Add(center, Vector3Scale(forward, player.radius * 0.78f));
    Vector3 nose = Vector3Add(center, Vector3Scale(forward, player.radius * 1.4f));
    BoundingBox bounds = PlayerBounds();
    Color body_color = PlayerStateColor();

    DrawCylinderEx(base, top, player.radius, player.radius, 16, body_color);
    DrawCylinderWiresEx(base, top, player.radius, player.radius, 16, Fade(BLACK, 0.25f));
    DrawLine3D(center, nose, BLACK);
    DrawSphere(face, player.radius * 0.18f, BLACK);
    DrawSphere(nose, player.radius * 0.12f, BLACK);
    DrawBoundingBox(bounds, Fade(BLACK, 0.18f));

    if (!player.grounded || player.state == PLAYER_STATE_LEDGE_HANG || player.state == PLAYER_STATE_LEDGE_CLIMB) {
        DrawLine3D(player.ledge_debug.wall_start, player.ledge_debug.wall_end, SKYBLUE);
        DrawSphere(player.ledge_debug.wall_start, 0.04f, BLUE);
        DrawSphere(player.ledge_debug.wall_end, 0.05f, SKYBLUE);
    }

    if (player.ledge_debug.wall_hit) {
        DrawSphere(player.ledge_debug.wall_hit_point, 0.06f, ORANGE);
    }

    if (!player.grounded || player.state == PLAYER_STATE_LEDGE_HANG || player.state == PLAYER_STATE_LEDGE_CLIMB) {
        DrawLine3D(player.ledge_debug.top_start, player.ledge_debug.top_end, VIOLET);
        DrawSphere(player.ledge_debug.top_start, 0.04f, PURPLE);
        DrawSphere(player.ledge_debug.top_end, 0.04f, VIOLET);
    }

    if (player.ledge_debug.top_hit) {
        DrawSphere(player.ledge_debug.top_hit_point, 0.06f, PINK);
    }

    if (player.ledge_debug.head_clearance_box.max.y > player.ledge_debug.head_clearance_box.min.y) {
        DrawBoundingBox(player.ledge_debug.head_clearance_box, player.ledge_debug.head_blocked ? Fade(RED, 0.8f) : Fade(GREEN, 0.8f));
    }

    if (player.ledge_debug.ledge_found || player.state == PLAYER_STATE_LEDGE_HANG || player.state == PLAYER_STATE_LEDGE_CLIMB) {
        Vector3 hang_top = {
            player.ledge_hang_position.x,
            player.ledge_hang_position.y + player.height,
            player.ledge_hang_position.z,
        };
        Vector3 stand_top = {
            player.ledge_stand_position.x,
            player.ledge_stand_position.y + player.height,
            player.ledge_stand_position.z,
        };

        DrawBoundingBox(player.ledge_debug.stand_box, Fade(LIME, 0.45f));
        DrawSphere(player.ledge_hang_position, 0.07f, ORANGE);
        DrawSphere(hang_top, 0.05f, GOLD);
        DrawSphere(player.ledge_stand_position, 0.06f, GREEN);
        DrawSphere(stand_top, 0.05f, DARKGREEN);
        DrawLine3D(player.ledge_hang_position, player.ledge_stand_position, MAGENTA);
    }
}

// get the camera focus point
Vector3 PlayerGetCameraFocus(void) {
    float focus_height = PlayerVisualHeight();
    Vector3 focus = player.position;
    focus.y += focus_height;
    return focus;
}

// draw debug vars
void PlayerDrawDebug(int x, int y) {
    char line[128];
    float horizontal_speed = sqrtf(player.velocity.x * player.velocity.x + player.velocity.z * player.velocity.z);

    snprintf(line, sizeof(line), "state: %s", PlayerStateName(player.state));
    DrawText(line, x, y, 18, RAYWHITE);

    snprintf(line, sizeof(line), "speed: %.2f  vertical: %.2f", horizontal_speed, player.velocity.y);
    DrawText(line, x, y + 22, 18, RAYWHITE);

    snprintf(line, sizeof(line), "pos: %.2f %.2f %.2f", player.position.x, player.position.y, player.position.z);
    DrawText(line, x, y + 44, 18, RAYWHITE);

    snprintf(line, sizeof(line), "grounded: %s", player.grounded ? "yes" : "no");
    DrawText(line, x, y + 66, 18, RAYWHITE);

    snprintf(line, sizeof(line), "move: %s",
             player.state == PLAYER_STATE_SLIDE ? "slide"
             : player.crouching                 ? "crouch"
             : player.running                   ? "run"
                                                : "walk");
    DrawText(line, x, y + 88, 18, RAYWHITE);
}
