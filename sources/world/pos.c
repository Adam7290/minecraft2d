#include "pos.h"
#include "constants.h"

#include <SDL3/SDL_assert.h>
#include <SDL3/SDL_stdinc.h>
#include <string.h>

#define _IMPL_OP_FUNC(type, suffix, op) \
	type##_t type##suffix(type##_t p0, type##_t p1) { \
		return (type##_t){ p0.x op p1.x, p0.y op p1.y }; \
	}

_IMPL_OP_FUNC(pos, _add, +);
_IMPL_OP_FUNC(pos, _sub, -);
_IMPL_OP_FUNC(pos, _mul, *);
_IMPL_OP_FUNC(pos, _div, /);

_IMPL_OP_FUNC(tileposf, _add, +);
_IMPL_OP_FUNC(tileposf, _sub, -);
_IMPL_OP_FUNC(tileposf, _mul, *);
_IMPL_OP_FUNC(tileposf, _div, /);

bool pos_eq(pos_t p0, pos_t p1) {
	return memcmp(&p0, &p1, sizeof(pos_t)) == 0;
}

uint64_t pos_to_hash(pos_t pos) {
	// Reinterpret bytes of pos_t to hashmap_hash_t 
	return *(uint64_t*)(&pos);
}

tilepos_t tileposf_to_tilepos(tileposf_t tileposf) {
	return (tilepos_t){ (int)SDL_floorf(tileposf.x), (int)SDL_floorf(tileposf.y) };
}

tileposf_t tilepos_to_tileposf(tilepos_t tilepos) {
	return (tileposf_t){ (float)tilepos.x, (float)tilepos.y };
}

chunkpos_t tilepos_to_chunkpos(tilepos_t tilepos) {
	chunkpos_t pos = {
		SDL_floorf((float)tilepos.x / CHUNK_SIZE),
		SDL_floorf((float)tilepos.y / CHUNK_SIZE),
	};

	return pos;
}

tilepos_t chunkpos_to_tilepos(chunkpos_t pos) {
	return pos_mul(pos, (pos_t){ CHUNK_SIZE, CHUNK_SIZE });
}

chunkpos_t tileposf_to_chunkpos(tileposf_t tileposf) {
	return tilepos_to_chunkpos((tilepos_t){ SDL_floorf(tileposf.x), SDL_floorf(tileposf.y) }); 
}

localtilepos_t tilepos_to_localtilepos(tilepos_t pos) {
	localtilepos_t result = (localtilepos_t){ pos.x % CHUNK_SIZE, pos.y % CHUNK_SIZE };

	if (result.x < 0) {
		result.x = CHUNK_SIZE + result.x;
	}

	if (result.y < 0) {
		result.y = CHUNK_SIZE + result.y;
	}

	SDL_assert(result.x >= 0 && result.x < CHUNK_SIZE);
	SDL_assert(result.y >= 0 && result.y < CHUNK_SIZE);

	return result;
}
