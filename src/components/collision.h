#ifndef COLLISION_H
#define COLLISION_H

#include <stdbool.h>
#include <stddef.h>

#include "raylib.h"
#include "world.h"

typedef struct {
    bool hit_x;
    bool hit_y;
    bool hit_z;
    bool grounded;
    bool ceiling;
} CollisionMoveResult;

typedef struct {
    Vector3 hang_position;
    Vector3 stand_position;
    Vector3 facing;
} CollisionLedgeGrab;

typedef struct {
    Vector3 wall_start;
    Vector3 wall_end;
    Vector3 wall_hit_point;
    Vector3 top_start;
    Vector3 top_end;
    Vector3 top_hit_point;
    BoundingBox head_clearance_box;
    BoundingBox stand_box;
    bool wall_hit;
    bool top_hit;
    bool head_blocked;
    bool ledge_found;
} CollisionLedgeDebug;

BoundingBox CollisionMoveBox(const World *world_ptr, BoundingBox box, Vector3 delta, CollisionMoveResult *result);
bool CollisionSnapBoxToGround(const World *world_ptr, BoundingBox *box, float snap_distance);
float CollisionResolveCameraDistance(const World *world_ptr, Vector3 focus, Vector3 desired_position, float padding);
bool CollisionFindLedgeGrab(const World *world_ptr, Vector3 player_position, float player_radius, float player_height, Vector3 forward,
                            CollisionLedgeGrab *ledge_grab, CollisionLedgeDebug *ledge_debug);

#endif
