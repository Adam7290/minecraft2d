#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <SDL3/SDL_rect.h>

typedef SDL_Point pos_t;
typedef SDL_FPoint tileposf_t;

typedef pos_t chunkpos_t;
typedef pos_t tilepos_t;
typedef pos_t localtilepos_t;

typedef SDL_FRect tilefrect_t;

pos_t pos_add(pos_t p0, pos_t p1);
pos_t pos_sub(pos_t p0, pos_t p1);
pos_t pos_mul(pos_t p0, pos_t p1);
pos_t pos_div(pos_t p0, pos_t p1);
bool pos_eq(pos_t p0, pos_t p1);

tileposf_t tileposf_add(tileposf_t p0, tileposf_t p1);
tileposf_t tileposf_sub(tileposf_t p0, tileposf_t p1);
tileposf_t tileposf_mul(tileposf_t p0, tileposf_t p1);
tileposf_t tileposf_div(tileposf_t p0, tileposf_t p1);

uint64_t pos_to_hash(pos_t pos);
tilepos_t tileposf_to_tilepos(tileposf_t tileposf);
tileposf_t tilepos_to_tileposf(tilepos_t tilepos);
tilepos_t chunkpos_to_tilepos(chunkpos_t pos);
chunkpos_t tilepos_to_chunkpos(tilepos_t tilepos);
chunkpos_t tileposf_to_chunkpos(tileposf_t tileposf);
localtilepos_t tilepos_to_localtilepos(tilepos_t pos, chunkpos_t chunkpos);
