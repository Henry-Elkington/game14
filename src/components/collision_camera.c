#include "collision_internal.h"

#include <stddef.h>

#include "raymath.h"

// pull the camera in if blocked
float CollisionResolveCameraDistance(const World *world_ptr, Vector3 focus, Vector3 desired_position, float padding) {
    Vector3 delta = Vector3Subtract(desired_position, focus);
    float desired_distance = Vector3Length(delta);
    Vector3 direction = Vector3Normalize(delta);
    Ray ray = {
        .position = focus,
        .direction = direction,
    };
    RayCollision collision = {0};

    if (desired_distance <= 0.001f) {
        return 0.001f;
    }

    if (!CollisionRaycastWorld(world_ptr, ray, desired_distance, NULL, &collision)) {
        return desired_distance;
    }

    return Clamp(collision.distance - padding, 1.1f, desired_distance);
}
