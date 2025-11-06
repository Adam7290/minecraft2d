#pragma once

#include "direction.h"

typedef struct chunkmap_t chunkmap_t;
typedef struct chunk_t chunk_t;

void lighting_calculate(chunkmap_t* chunkmap, chunk_t* chunk, chunk_t* neighbours[DIRECTION_COUNT]);
void lighting_calculate_dirty(chunkmap_t* chunkmap);
