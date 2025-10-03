#pragma once

#include <stdint.h>
#include <stdbool.h>

typedef struct pos_t {
	int32_t x, y;
} pos_t;

typedef pos_t chunkpos_t;
typedef pos_t tilepos_t;
typedef pos_t localtilepos_t;

pos_t pos_add(pos_t p0, pos_t p1);
pos_t pos_sub(pos_t p0, pos_t p1);
pos_t pos_mul(pos_t p0, pos_t p1);
pos_t pos_div(pos_t p0, pos_t p1);
bool pos_eq(pos_t p0, pos_t p1);
uint64_t pos_to_hash(pos_t pos);
chunkpos_t tilepos_to_chunkpos(tilepos_t tilepos);
