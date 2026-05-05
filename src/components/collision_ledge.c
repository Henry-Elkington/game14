#include "collision_internal.h"

#include <math.h>

#include "raymath.h"

// clear outputs
static void ResetLedgeOutputs(CollisionLedgeGrab *ledge_grab, CollisionLedgeDebug *ledge_debug) {
    if (ledge_grab != NULL) {
        *ledge_grab = (CollisionLedgeGrab){0};
    }
    if (ledge_debug != NULL) {
        *ledge_debug = (CollisionLedgeDebug){0};
    }
}

// flatten and normalize forward
static bool NormalizeLedgeForward(Vector3 forward, Vector3 *flat_forward) {
    *flat_forward = (Vector3){forward.x, 0.0f, forward.z};
    if (Vector3LengthSqr(*flat_forward) <= 0.0001f) {
        return false;
    }

    *flat_forward = Vector3Normalize(*flat_forward);
    return true;
}

// save wall probe for debug
static void SetWallProbeDebug(CollisionLedgeDebug *ledge_debug, Vector3 wall_start, Vector3 wall_end) {
    if (ledge_debug == NULL) {
        return;
    }

    ledge_debug->wall_start = wall_start;
    ledge_debug->wall_end = wall_end;
}

// probe forward for a wall
static bool FindLedgeWall(const World *world_ptr, Vector3 player_position, float player_height, float player_radius, Vector3 flat_forward,
                          float wall_probe_distance, int *wall_block_index, RayCollision *wall_hit, CollisionLedgeDebug *ledge_debug) {
    Vector3 wall_start = {player_position.x, player_position.y + player_height * 0.72f, player_position.z};
    Vector3 wall_end = Vector3Add(wall_start, Vector3Scale(flat_forward, player_radius + wall_probe_distance));
    Ray wall_ray = {.position = wall_start, .direction = flat_forward};

    SetWallProbeDebug(ledge_debug, wall_start, wall_end);
    return CollisionRaycastWorld(world_ptr, wall_ray, player_radius + wall_probe_distance, wall_block_index, wall_hit);
}

// save wall hit for debug
static void SetWallHitDebug(CollisionLedgeDebug *ledge_debug, RayCollision wall_hit) {
    if (ledge_debug == NULL) {
        return;
    }

    ledge_debug->wall_hit = true;
    ledge_debug->wall_hit_point = wall_hit.point;
}

// pick a stand spot on top
static bool ComputeStandPosition(BoundingBox wall_block, Vector3 inward, Vector3 player_position, float player_radius, float stand_inset,
                                 Vector3 *stand_position) {
    if (fabsf(inward.x) > 0.0f) {
        stand_position->x =
            inward.x > 0.0f ? wall_block.min.x + player_radius + stand_inset : wall_block.max.x - player_radius - stand_inset;
        stand_position->z =
            Clamp(player_position.z, wall_block.min.z + player_radius + stand_inset, wall_block.max.z - player_radius - stand_inset);
    } else {
        stand_position->x =
            Clamp(player_position.x, wall_block.min.x + player_radius + stand_inset, wall_block.max.x - player_radius - stand_inset);
        stand_position->z =
            inward.z > 0.0f ? wall_block.min.z + player_radius + stand_inset : wall_block.max.z - player_radius - stand_inset;
    }

    return isfinite(stand_position->x) && isfinite(stand_position->z);
}

// save top probe for debug
static void SetTopProbeDebug(CollisionLedgeDebug *ledge_debug, Vector3 top_start, float top_probe_depth) {
    if (ledge_debug == NULL) {
        return;
    }

    ledge_debug->top_start = top_start;
    ledge_debug->top_end = Vector3Add(top_start, (Vector3){0.0f, -top_probe_depth, 0.0f});
}

// probe down to find the top
static bool FindLedgeTop(const World *world_ptr, BoundingBox wall_block, int wall_block_index, Vector3 stand_position,
                         float top_probe_height, float top_probe_depth, RayCollision *top_hit, CollisionLedgeDebug *ledge_debug) {
    Vector3 top_start = {stand_position.x, wall_block.max.y + top_probe_height, stand_position.z};
    Ray top_ray = {.position = top_start, .direction = (Vector3){0.0f, -1.0f, 0.0f}};
    int top_block_index = -1;

    SetTopProbeDebug(ledge_debug, top_start, top_probe_depth);
    if (!CollisionRaycastWorld(world_ptr, top_ray, top_probe_depth, &top_block_index, top_hit)) {
        return false;
    }

    return top_block_index == wall_block_index;
}

// save top hit for debug
static void SetTopHitDebug(CollisionLedgeDebug *ledge_debug, RayCollision top_hit) {
    if (ledge_debug == NULL) {
        return;
    }

    ledge_debug->top_hit = true;
    ledge_debug->top_hit_point = top_hit.point;
}

// make sure the top is in range
static bool IsLedgeHeightValid(RayCollision top_hit, Vector3 player_position, float player_height, float top_min, float top_max) {
    return top_hit.point.y >= player_position.y + player_height * top_min && top_hit.point.y <= player_position.y + player_height * top_max;
}

// build the stand clearance box
static BoundingBox BuildLedgeClearanceBox(Vector3 stand_position, float head_clearance_lift, float player_radius, float player_height) {
    return CollisionMakePlayerBox((Vector3){stand_position.x, stand_position.y + head_clearance_lift, stand_position.z}, player_radius,
                                  player_height);
}

// save clearance box for debug
static void SetClearanceDebug(CollisionLedgeDebug *ledge_debug, BoundingBox clearance_box) {
    if (ledge_debug == NULL) {
        return;
    }

    ledge_debug->head_clearance_box = clearance_box;
    ledge_debug->stand_box = clearance_box;
}

// check if there is room to stand
static bool HasLedgeClearance(const World *world_ptr, BoundingBox clearance_box, int wall_block_index, CollisionLedgeDebug *ledge_debug) {
    if (!CollisionWorldBoxCollides(world_ptr, clearance_box, wall_block_index)) {
        return true;
    }

    if (ledge_debug != NULL) {
        ledge_debug->head_blocked = true;
    }
    return false;
}

// save the final ledge result
static void SetLedgeResult(CollisionLedgeGrab *ledge_grab, CollisionLedgeDebug *ledge_debug, Vector3 hang_position, Vector3 stand_position,
                           Vector3 inward) {
    if (ledge_grab != NULL) {
        ledge_grab->hang_position = hang_position;
        ledge_grab->stand_position = stand_position;
        ledge_grab->facing = inward;
    }
    if (ledge_debug != NULL) {
        ledge_debug->ledge_found = true;
    }
}

// test if this ledge can be grabbed
bool CollisionFindLedgeGrab(const World *world_ptr, Vector3 player_position, float player_radius, float player_height, Vector3 forward,
                            CollisionLedgeGrab *ledge_grab, CollisionLedgeDebug *ledge_debug) {
    const float hang_height = 0.68f;
    const float stand_inset = 0.08f;
    const float hang_gap = 0.5f;
    const float wall_probe_distance = 0.48f;
    const float head_clearance_lift = 0.02f;
    const float top_probe_height = 0.75f;
    const float top_probe_depth = 2.0f;
    const float top_min = 0.2f;
    const float top_max = 1.15f;
    Vector3 flat_forward;
    RayCollision wall_hit = {0};
    int wall_block_index = -1;
    BoundingBox wall_block;
    Vector3 wall_normal;
    Vector3 inward;
    Vector3 stand_position;
    Vector3 hang_position;
    RayCollision top_hit = {0};
    BoundingBox clearance_box;

    ResetLedgeOutputs(ledge_grab, ledge_debug);
    if (!NormalizeLedgeForward(forward, &flat_forward)) {
        return false;
    }
    if (!FindLedgeWall(world_ptr, player_position, player_height, player_radius, flat_forward, wall_probe_distance, &wall_block_index,
                       &wall_hit, ledge_debug)) {
        return false;
    }

    wall_block = world_ptr->blocks[wall_block_index].bounds;
    wall_normal = CollisionLedgeFaceNormal(wall_block, flat_forward, wall_hit.point);
    inward = Vector3Scale(wall_normal, -1.0f);
    SetWallHitDebug(ledge_debug, wall_hit);

    if (!ComputeStandPosition(wall_block, inward, player_position, player_radius, stand_inset, &stand_position)) {
        return false;
    }
    if (!FindLedgeTop(world_ptr, wall_block, wall_block_index, stand_position, top_probe_height, top_probe_depth, &top_hit, ledge_debug)) {
        return false;
    }
    SetTopHitDebug(ledge_debug, top_hit);

    if (!IsLedgeHeightValid(top_hit, player_position, player_height, top_min, top_max)) {
        return false;
    }

    stand_position.y = top_hit.point.y;
    hang_position = Vector3Add(stand_position, Vector3Scale(wall_normal, player_radius + hang_gap));
    hang_position.y = top_hit.point.y - player_height * hang_height;

    clearance_box = BuildLedgeClearanceBox(stand_position, head_clearance_lift, player_radius, player_height);
    SetClearanceDebug(ledge_debug, clearance_box);
    if (!HasLedgeClearance(world_ptr, clearance_box, wall_block_index, ledge_debug)) {
        return false;
    }

    SetLedgeResult(ledge_grab, ledge_debug, hang_position, stand_position, inward);
    return true;
}
