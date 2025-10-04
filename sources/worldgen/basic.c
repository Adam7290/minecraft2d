#include "worldgen.h"
#include "util/hash.h"
#include <SDL3/SDL_stdinc.h>

#define STB_PERLIN_IMPLEMENTATION
#include "../external/stb_perlin.h"

tileid_t worldgen_basic(tilepos_t pos) {
	uint64_t white_noise_state = hash_bytes(sizeof(tilepos_t), &pos);

	int terrain_level = stb_perlin_noise3(pos.x * 0.025f, 0, 0, 0, 0, 0) * 25;

	if (pos.y > terrain_level) {
		return TILEID_NONE;
	}

	if (pos.y == terrain_level) {
		return TILEID_GRASS;
	}

	if (pos.y >= terrain_level - 3) {
		return TILEID_DIRT;
	}

	if (terrain_level - pos.y == 50 && SDL_randf_r(&white_noise_state) < 0.1) {
		return TILEID_GLOWSTONE;
	}

	return TILEID_STONE;
}
