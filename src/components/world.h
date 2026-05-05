#ifndef WORLD_H
#define WORLD_H

#include "raylib.h"

#define WORLD_MAX_BLOCKS 64

typedef struct {
    BoundingBox bounds;
    Color color;
} WorldBlock;

typedef struct World {
    WorldBlock blocks[WORLD_MAX_BLOCKS];
    int block_count;
} World;

void WorldInit(void);
void WorldUpdate(void);
void WorldDraw(void);

#endif
