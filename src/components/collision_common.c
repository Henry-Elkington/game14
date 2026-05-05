#include "collision_internal.h"

#include <math.h>

#include "raymath.h"

// check if two ranges overlap
bool CollisionOverlapRange(float min_a, float max_a, float min_b, float max_b) {
    const float e = 0.0001f;
    return (max_a > min_b + e) && (min_a < max_b - e);
}

// check if two boxes overlap
bool CollisionBoxesOverlap(BoundingBox a, BoundingBox b) {
    return CollisionOverlapRange(a.min.x, a.max.x, b.min.x, b.max.x) && //
           CollisionOverlapRange(a.min.y, a.max.y, b.min.y, b.max.y) && //
           CollisionOverlapRange(a.min.z, a.max.z, b.min.z, b.max.z);
}

// build the player box
BoundingBox CollisionMakePlayerBox(Vector3 position, float radius, float height) {
    BoundingBox box = {
        .min = {position.x - radius, position.y, position.z - radius},
        .max = {position.x + radius, position.y + height, position.z + radius},
    };
    return box;
}

// check one box against the world
bool CollisionWorldBoxCollides(const World *world_ptr, BoundingBox box, int ignore_block_index) {
    for (int i = 0; i < world_ptr->block_count; i++) {
        if (i == ignore_block_index) {
            continue;
        }
        if (CollisionBoxesOverlap(box, world_ptr->blocks[i].bounds)) {
            return true;
        }
    }
    return false;
}

// find the nearest ray hit
bool CollisionRaycastWorld(const World *world_ptr, Ray ray, float max_distance, int *hit_index, RayCollision *hit_collision) {
    bool found = false;
    float best_distance = max_distance;

    if (hit_index != NULL) {
        *hit_index = -1;
    }
    if (hit_collision != NULL) {
        *hit_collision = (RayCollision){0};
    }

    for (int i = 0; i < world_ptr->block_count; i++) {
        RayCollision collision = GetRayCollisionBox(ray, world_ptr->blocks[i].bounds);

        if (!collision.hit || collision.distance > max_distance || collision.distance >= best_distance) {
            continue;
        }

        best_distance = collision.distance;
        found = true;
        if (hit_index != NULL) {
            *hit_index = i;
        }
        if (hit_collision != NULL) {
            *hit_collision = collision;
        }
    }

    return found;
}

// pick the wall face normal
Vector3 CollisionLedgeFaceNormal(BoundingBox block, Vector3 forward, Vector3 hit_point) {
    float dx_min = fabsf(hit_point.x - block.min.x);
    float dx_max = fabsf(hit_point.x - block.max.x);
    float dz_min = fabsf(hit_point.z - block.min.z);
    float dz_max = fabsf(hit_point.z - block.max.z);
    float best = dx_min;
    Vector3 normal = (Vector3){-1.0f, 0.0f, 0.0f};

    if (dx_max < best) {
        best = dx_max;
        normal = (Vector3){1.0f, 0.0f, 0.0f};
    }
    if (dz_min < best) {
        best = dz_min;
        normal = (Vector3){0.0f, 0.0f, -1.0f};
    }
    if (dz_max < best) {
        normal = (Vector3){0.0f, 0.0f, 1.0f};
    }

    if (Vector3DotProduct(normal, forward) > -0.2f) {
        if (fabsf(forward.x) > fabsf(forward.z)) {
            normal = (Vector3){forward.x > 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f};
        } else {
            normal = (Vector3){0.0f, 0.0f, forward.z > 0.0f ? -1.0f : 1.0f};
        }
    }

    return normal;
}
