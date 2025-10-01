#include "worldgen.h"

#include <stdlib.h>

#define STB_PERLIN_IMPLEMENTATION
#include "../external/stb_perlin.h"

tileid_t worldgen_basic(tilepos_t pos) {
	pos.y = -pos.y;
	int terrain_level = stb_perlin_noise3(pos.x * 0.025f, 0, 0, 0, 0, 0) * 25 + 32;

	if (pos.y > terrain_level) {
		return TILEID_NONE;
	}

	if (pos.y == terrain_level) {
		return TILEID_GRASS;
	}

	if (pos.y >= terrain_level - 3) {
		return TILEID_DIRT;
	}

	return TILEID_STONE;
}
