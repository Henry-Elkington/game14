#ifndef COLLISION_INTERNAL_H
#define COLLISION_INTERNAL_H

#include "collision.h"

bool CollisionOverlapRange(float min_a, float max_a, float min_b, float max_b);
bool CollisionBoxesOverlap(BoundingBox a, BoundingBox b);
BoundingBox CollisionMakePlayerBox(Vector3 position, float radius, float height);
bool CollisionWorldBoxCollides(const World *world_ptr, BoundingBox box, int ignore_block_index);
bool CollisionRaycastWorld(const World *world_ptr, Ray ray, float max_distance, int *hit_index, RayCollision *hit_collision);
Vector3 CollisionLedgeFaceNormal(BoundingBox block, Vector3 forward, Vector3 hit_point);

#endif
