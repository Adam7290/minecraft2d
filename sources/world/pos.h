#pragma once

#include <stdint.h>
#include <SDL3/SDL_rect.h>

typedef struct pos_t {
	int32_t x, y;
} pos_t;

typedef pos_t chunkpos_t;
typedef pos_t tilepos_t;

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

