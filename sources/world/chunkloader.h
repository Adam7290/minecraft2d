#pragma once

#include "world/pos.h"
#include "world/world.h"

void chunkloader_update(world_t* world, chunkpos_t player_chunkpos, int load_dist);
