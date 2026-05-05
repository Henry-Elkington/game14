#include "world.h"

#include "framework.h"
#include "raymath.h"

static void WorldAddBlock(World *world_ptr, Vector3 center, Vector3 size, Color color) {
    if (world_ptr->block_count >= WORLD_MAX_BLOCKS) {
        return;
    }

    WorldBlock *block = &world_ptr->blocks[world_ptr->block_count++];
    Vector3 half = Vector3Scale(size, 0.5f);
    block->bounds = (BoundingBox){
        .min = Vector3Subtract(center, half),
        .max = Vector3Add(center, half),
    };
    block->color = color;
}

void WorldInit(void) {
    world.block_count = 0;

    WorldAddBlock(&world, (Vector3){0.0f, -0.5f, 0.0f}, (Vector3){40.0f, 1.0f, 40.0f}, (Color){133, 184, 116, 255});

    WorldAddBlock(&world, (Vector3){-6.0f, 0.5f, -4.0f}, (Vector3){2.0f, 1.0f, 2.0f}, (Color){222, 180, 88, 255});
    WorldAddBlock(&world, (Vector3){-4.0f, 1.0f, -4.0f}, (Vector3){2.0f, 2.0f, 2.0f}, (Color){222, 180, 88, 255});
    WorldAddBlock(&world, (Vector3){-2.0f, 1.5f, -4.0f}, (Vector3){2.0f, 3.0f, 2.0f}, (Color){222, 180, 88, 255});

    WorldAddBlock(&world, (Vector3){4.5f, 0.75f, 0.0f}, (Vector3){3.0f, 1.5f, 3.0f}, (Color){119, 163, 214, 255});
    WorldAddBlock(&world, (Vector3){8.0f, 1.5f, 0.0f}, (Vector3){3.0f, 3.0f, 3.0f}, (Color){119, 163, 214, 255});
    WorldAddBlock(&world, (Vector3){11.5f, 2.25f, 0.0f}, (Vector3){3.0f, 4.5f, 3.0f}, (Color){119, 163, 214, 255});

    WorldAddBlock(&world, (Vector3){3.0f, 0.6f, 8.0f}, (Vector3){4.0f, 1.2f, 4.0f}, (Color){202, 108, 123, 255});
    WorldAddBlock(&world, (Vector3){9.0f, 0.6f, 8.0f}, (Vector3){4.0f, 1.2f, 4.0f}, (Color){202, 108, 123, 255});

    WorldAddBlock(&world, (Vector3){-8.0f, 1.0f, 7.0f}, (Vector3){3.0f, 2.0f, 3.0f}, (Color){90, 172, 159, 255});
    WorldAddBlock(&world, (Vector3){-8.0f, 2.6f, 10.5f}, (Vector3){3.0f, 5.2f, 3.0f}, (Color){90, 172, 159, 255});

    WorldAddBlock(&world, (Vector3){-1.0f, 1.2f, 10.0f}, (Vector3){3.5f, 2.4f, 3.5f}, (Color){144, 129, 201, 255});
    WorldAddBlock(&world, (Vector3){-1.0f, 3.1f, 11.1f}, (Vector3){3.8f, 0.7f, 1.1f}, (Color){93, 82, 126, 255});

    WorldAddBlock(&world, (Vector3){-12.0f, 0.75f, -1.0f}, (Vector3){4.0f, 1.5f, 10.0f}, (Color){188, 132, 201, 255});
}

void WorldUpdate(void) {
}

void WorldDraw(void) {
    for (int i = 0; i < world.block_count; i++) {
        WorldBlock block = world.blocks[i];
        Vector3 size = {
            block.bounds.max.x - block.bounds.min.x,
            block.bounds.max.y - block.bounds.min.y,
            block.bounds.max.z - block.bounds.min.z,
        };
        Vector3 center = {
            (block.bounds.min.x + block.bounds.max.x) * 0.5f,
            (block.bounds.min.y + block.bounds.max.y) * 0.5f,
            (block.bounds.min.z + block.bounds.max.z) * 0.5f,
        };

        DrawCubeV(center, size, block.color);
        DrawCubeWiresV(center, size, Fade(BLACK, 0.35f));
    }
}
