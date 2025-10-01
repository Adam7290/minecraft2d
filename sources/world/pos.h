#pragma once

#include <stdint.h>
#include <SDL3/SDL_rect.h>
#include "constants.h"

typedef struct pos_t {
	int32_t x, y;
} pos_t;

typedef pos_t chunkpos_t;
typedef pos_t tilepos_t;
typedef pos_t localtilepos_t;

static inline pos_t pos_add(pos_t p0, pos_t p1) {
	return (pos_t){ p0.x + p1.x, p0.y + p1.y };
}

static inline pos_t pos_sub(pos_t p0, pos_t p1) {
	return (pos_t){ p0.x - p1.x, p0.y - p1.y };
}

static inline pos_t pos_mul(pos_t p0, pos_t p1) {
	return (pos_t){ p0.x * p1.x, p0.y * p1.y };
}

static inline pos_t pos_div(pos_t p0, pos_t p1) {
	return (pos_t){ p0.x / p1.x, p0.y / p1.y };
}

static inline bool pos_eq(pos_t p0, pos_t p1) {
	return memcmp(&p0, &p1, sizeof(pos_t)) == 0;
}

static inline uint64_t pos_to_hash(pos_t pos) {
	// Reinterpret bytes of pos_t to hashmap_hash_t 
	return *(uint64_t*)(&pos);
}

static inline chunkpos_t tilepos_to_chunkpos(tilepos_t tilepos) {
	chunkpos_t pos = {
		(float)tilepos.x / CHUNK_SIZE,
		(float)tilepos.y / CHUNK_SIZE,
	};
	
	// Prevent negative tilepos from rounding incorrectly
	if (tilepos.x < 0) { pos.x--; }
	if (tilepos.y < 0) { pos.y--; }

	return pos;
}
