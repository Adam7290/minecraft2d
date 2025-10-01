#pragma once

#include "direction.h"

typedef struct world_t world_t;
typedef struct chunk_t chunk_t;

void lighting_calculate(world_t* world, chunk_t* chunk, chunk_t* neighbours[DIRECTION_COUNT]);
void lighting_calculate_dirty(world_t* world);
