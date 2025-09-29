#include "worldgen.h"

tileid_t worldgen_basic(tilepos_t pos) {
	if (pos.y > 0) {
		return TILEID_NONE;
	}

	if (pos.y == 0) {
		return TILEID_GRASS;
	}

	if (pos.y < 0 && pos.y >= -3) {
		return TILEID_DIRT;
	}

	return TILEID_STONE;
}
