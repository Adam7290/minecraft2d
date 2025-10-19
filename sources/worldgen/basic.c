#include "basic.h"
#include "util/hash.h"
#include <SDL3/SDL_stdinc.h>

#define STB_PERLIN_IMPLEMENTATION
#include "../external/stb_perlin.h"

worldgen_result_t worldgen_basic(tilepos_t pos) {
	uint64_t white_noise_state = hash_bytes(sizeof(tilepos_t), &pos);
	(void)white_noise_state;

	int terrain_level = stb_perlin_noise3(pos.x * 0.025, 0, 0, 0, 0, 0) * 25 + 32;

	worldgen_result_t result = (worldgen_result_t){ TILEID_STONE, TILEID_STONE };

	if (pos.y > terrain_level) {
		result.fg = TILEID_NONE;
		result.bg = TILEID_NONE;
		return result;
	}

	if (pos.y == terrain_level) {
		result.fg = TILEID_GRASS;
		result.bg = TILEID_DIRT;
	} else if (pos.y >= terrain_level - 3) {
		result.fg = TILEID_DIRT;
		result.bg = TILEID_DIRT;
	} else {
		result.fg = TILEID_STONE;
		result.bg = TILEID_STONE;
	}

	/*
	bool cave = stb_perlin_noise3(pos.x * 0.01, pos.y * 0.01, 0, 0, 0, 0) < 0.025;
	if (cave == true) {
		result.fg = TILEID_NONE;
	}
	*/

	return result;
}
