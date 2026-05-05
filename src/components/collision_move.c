#include "collision_internal.h"

#include <float.h>
#include <math.h>

// move a box on x
static float MoveBoxAxisX(const World *world_ptr, BoundingBox *box, float amount, bool *hit) {
    float allowed = amount;

    if (fabsf(amount) <= 0.00001f) {
        return 0.0f;
    }

    for (int i = 0; i < world_ptr->block_count; i++) {
        BoundingBox block = world_ptr->blocks[i].bounds;
        if (!CollisionOverlapRange(box->min.y, box->max.y, block.min.y, block.max.y) ||
            !CollisionOverlapRange(box->min.z, box->max.z, block.min.z, block.max.z)) {
            continue;
        }

        if (amount > 0.0f && box->max.x <= block.min.x) {
            float distance = block.min.x - box->max.x;
            if (distance < allowed) {
                allowed = distance;
            }
        } else if (amount < 0.0f && box->min.x >= block.max.x) {
            float distance = block.max.x - box->min.x;
            if (distance > allowed) {
                allowed = distance;
            }
        }
    }

    if (hit != NULL) {
        *hit = fabsf(allowed - amount) > 0.0001f;
    }

    box->min.x += allowed;
    box->max.x += allowed;
    return allowed;
}

// move a box on y
static float MoveBoxAxisY(const World *world_ptr, BoundingBox *box, float amount, bool *hit, bool *grounded, bool *ceiling) {
    float allowed = amount;

    if (fabsf(amount) <= 0.00001f) {
        return 0.0f;
    }

    for (int i = 0; i < world_ptr->block_count; i++) {
        BoundingBox block = world_ptr->blocks[i].bounds;
        if (!CollisionOverlapRange(box->min.x, box->max.x, block.min.x, block.max.x) ||
            !CollisionOverlapRange(box->min.z, box->max.z, block.min.z, block.max.z)) {
            continue;
        }

        if (amount > 0.0f && box->max.y <= block.min.y) {
            float distance = block.min.y - box->max.y;
            if (distance < allowed) {
                allowed = distance;
            }
        } else if (amount < 0.0f && box->min.y >= block.max.y) {
            float distance = block.max.y - box->min.y;
            if (distance > allowed) {
                allowed = distance;
            }
        }
    }

    if (hit != NULL) {
        *hit = fabsf(allowed - amount) > 0.0001f;
    }
    if (grounded != NULL) {
        *grounded = amount < 0.0f && fabsf(allowed - amount) > 0.0001f;
    }
    if (ceiling != NULL) {
        *ceiling = amount > 0.0f && fabsf(allowed - amount) > 0.0001f;
    }

    box->min.y += allowed;
    box->max.y += allowed;
    return allowed;
}

// move a box on z
static float MoveBoxAxisZ(const World *world_ptr, BoundingBox *box, float amount, bool *hit) {
    float allowed = amount;

    if (fabsf(amount) <= 0.00001f) {
        return 0.0f;
    }

    for (int i = 0; i < world_ptr->block_count; i++) {
        BoundingBox block = world_ptr->blocks[i].bounds;
        if (!CollisionOverlapRange(box->min.x, box->max.x, block.min.x, block.max.x) ||
            !CollisionOverlapRange(box->min.y, box->max.y, block.min.y, block.max.y)) {
            continue;
        }

        if (amount > 0.0f && box->max.z <= block.min.z) {
            float distance = block.min.z - box->max.z;
            if (distance < allowed) {
                allowed = distance;
            }
        } else if (amount < 0.0f && box->min.z >= block.max.z) {
            float distance = block.max.z - box->min.z;
            if (distance > allowed) {
                allowed = distance;
            }
        }
    }

    if (hit != NULL) {
        *hit = fabsf(allowed - amount) > 0.0001f;
    }

    box->min.z += allowed;
    box->max.z += allowed;
    return allowed;
}

// move a box one step
BoundingBox CollisionMoveBox(const World *world_ptr, BoundingBox box, Vector3 delta, CollisionMoveResult *result) {
    if (result != NULL) {
        *result = (CollisionMoveResult){0};
    }

    MoveBoxAxisX(world_ptr, &box, delta.x, result != NULL ? &result->hit_x : NULL);
    MoveBoxAxisZ(world_ptr, &box, delta.z, result != NULL ? &result->hit_z : NULL);
    MoveBoxAxisY(world_ptr, &box, delta.y, result != NULL ? &result->hit_y : NULL, result != NULL ? &result->grounded : NULL,
                 result != NULL ? &result->ceiling : NULL);

    return box;
}

// snap a box down to ground
bool CollisionSnapBoxToGround(const World *world_ptr, BoundingBox *box, float snap_distance) {
    float best_top = -FLT_MAX;
    bool found = false;

    for (int i = 0; i < world_ptr->block_count; i++) {
        BoundingBox block = world_ptr->blocks[i].bounds;
        if (!CollisionOverlapRange(box->min.x, box->max.x, block.min.x, block.max.x) ||
            !CollisionOverlapRange(box->min.z, box->max.z, block.min.z, block.max.z)) {
            continue;
        }

        if (box->min.y >= block.max.y) {
            float gap = box->min.y - block.max.y;
            if (gap <= snap_distance && block.max.y > best_top) {
                best_top = block.max.y;
                found = true;
            }
        }
    }

    if (!found) {
        return false;
    }

    float offset = best_top - box->min.y;
    box->min.y += offset;
    box->max.y += offset;
    return true;
}
